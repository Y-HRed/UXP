/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

/*
 * Darkside: a small-block allocator for Windows 9x.
 *
 * The browser is built without jemalloc, so malloc is the MSVCRT one, which
 * on Windows 98/Me sits on the 9x kernel heap: a malloc/free pair costs
 * thousands of cycles (serialised through kernel32's system lock), and
 * blocks over the small-block threshold are only 4-byte aligned. Profiles of
 * news and video sites showed a fifth of the main thread inside it.
 *
 * The w9xcompat layer (w9x/compat, src/fb/msvcrt/alloc.c) routes malloc,
 * free, realloc, calloc and _msize of every Darkside module here on 9x.
 * Requests up to 2 KB are served from size-classed free lists carved out of
 * 64 KB runs of VirtualAlloc'ed memory (8- or 16-byte aligned); bigger ones
 * and blocks we did not allocate go to MSVCRT as before. A 64 KB-granular
 * ownership table tells the two apart, so memory MSVCRT hands out itself
 * (strdup, getcwd, ...) can still be freed through here.
 *
 * Small runs are kept for reuse and never returned to the system.
 */

#include <windows.h>
#include <string.h>
#include <errno.h>

#define RUN_SHIFT     16
#define RUN_SIZE      (1u << RUN_SHIFT)
#define RUN_HEADER    16
#define REGION_SIZE   (4u << 20)
#define MAX_SMALL     2048
#define NUM_CLASSES   64
#define RUN_MAGIC     0x57394131u /* 'W9A1' */

typedef void *(__cdecl *malloc_fn)(size_t);
typedef void (__cdecl *free_fn)(void *);
typedef void *(__cdecl *realloc_fn)(void *, size_t);
typedef size_t (__cdecl *msize_fn)(void *);

typedef struct {
    DWORD magic;
    DWORD size;    /* block size of this run's class */
    DWORD cls;
    DWORD pad;
} RunHeader;

static unsigned char sOwned[1u << (32 - RUN_SHIFT)];   /* 64 KB */
static void *sFreeList[NUM_CLASSES];
static char *sBump[NUM_CLASSES];
static char *sBumpEnd[NUM_CLASSES];
static char *sRegion, *sRegionEnd;
static CRITICAL_SECTION sLock;
static volatile LONG sState;   /* 0 = not set up, 1 = setting up, 2 = ready */

static malloc_fn sRealMalloc;
static free_fn sRealFree;
static realloc_fn sRealRealloc;
static msize_fn sRealMsize;

static void
Setup(void)
{
    if (InterlockedCompareExchange((LONG *)&sState, 1, 0) == 0) {
        HMODULE crt = GetModuleHandleA("msvcrt.dll");
        sRealMalloc = (malloc_fn)GetProcAddress(crt, "malloc");
        sRealFree = (free_fn)GetProcAddress(crt, "free");
        sRealRealloc = (realloc_fn)GetProcAddress(crt, "realloc");
        sRealMsize = (msize_fn)GetProcAddress(crt, "_msize");
        InitializeCriticalSection(&sLock);
        InterlockedExchange((LONG *)&sState, 2);
    } else {
        while (sState != 2) {
            Sleep(0);
        }
    }
}

/* size classes: 8..128 by 8, 144..512 by 16, 576..2048 by 64 */
static int
ClassOf(size_t n, DWORD *size)
{
    if (n <= 128) {
        size_t s = (n + 7) & ~(size_t)7;
        if (!s) s = 8;
        *size = (DWORD)s;
        return (int)(s / 8) - 1;                 /* 0..15 */
    }
    if (n <= 512) {
        size_t s = (n + 15) & ~(size_t)15;
        *size = (DWORD)s;
        return 16 + (int)((s - 144) / 16);       /* 16..39 */
    }
    {
        size_t s = (n + 63) & ~(size_t)63;
        *size = (DWORD)s;
        return 40 + (int)((s - 576) / 64);       /* 40..63 */
    }
}

/* lock held */
static int
NewRun(int cls, DWORD size)
{
    char *run;
    RunHeader *h;
    if (sRegion == sRegionEnd) {
        char *r = (char *)VirtualAlloc(NULL, REGION_SIZE, MEM_RESERVE, PAGE_READWRITE);
        if (!r) {
            return 0;
        }
        sRegion = r;
        sRegionEnd = r + REGION_SIZE;
    }
    run = (char *)VirtualAlloc(sRegion, RUN_SIZE, MEM_COMMIT, PAGE_READWRITE);
    if (!run) {
        return 0;
    }
    sRegion += RUN_SIZE;
    h = (RunHeader *)run;
    h->magic = RUN_MAGIC;
    h->size = size;
    h->cls = (DWORD)cls;
    h->pad = 0;
    /* 16-byte classes start 16-aligned; 8-byte ones 8-aligned */
    sBump[cls] = run + RUN_HEADER;
    sBumpEnd[cls] = run + RUN_SIZE;
    sOwned[(size_t)run >> RUN_SHIFT] = 1;
    return 1;
}

static int
Owned(const void *p)
{
    return sOwned[(size_t)p >> RUN_SHIFT] != 0;
}

static RunHeader *
RunOf(const void *p)
{
    return (RunHeader *)((size_t)p & ~(size_t)(RUN_SIZE - 1));
}

__declspec(dllexport) void * __cdecl
w9xalloc_malloc(size_t n)
{
    DWORD size;
    int cls;
    void *p;
    if (sState != 2) {
        Setup();
    }
    if (n > MAX_SMALL) {
        return sRealMalloc(n);
    }
    cls = ClassOf(n, &size);
    EnterCriticalSection(&sLock);
    p = sFreeList[cls];
    if (p) {
        sFreeList[cls] = *(void **)p;
    } else {
        if (sBump[cls] + size > sBumpEnd[cls] && !NewRun(cls, size)) {
            LeaveCriticalSection(&sLock);
            return sRealMalloc(n);
        }
        p = sBump[cls];
        sBump[cls] += size;
    }
    LeaveCriticalSection(&sLock);
    return p;
}

__declspec(dllexport) void __cdecl
w9xalloc_free(void *p)
{
    RunHeader *h;
    if (!p) {
        return;
    }
    if (sState != 2) {
        Setup();
    }
    if (!Owned(p)) {
        sRealFree(p);
        return;
    }
    h = RunOf(p);
    EnterCriticalSection(&sLock);
    *(void **)p = sFreeList[h->cls];
    sFreeList[h->cls] = p;
    LeaveCriticalSection(&sLock);
}

__declspec(dllexport) size_t __cdecl
w9xalloc_msize(void *p)
{
    if (sState != 2) {
        Setup();
    }
    if (p && Owned(p)) {
        return RunOf(p)->size;
    }
    return sRealMsize(p);
}

__declspec(dllexport) void * __cdecl
w9xalloc_realloc(void *p, size_t n)
{
    void *q;
    size_t old;
    if (!p) {
        return w9xalloc_malloc(n);
    }
    if (sState != 2) {
        Setup();
    }
    if (!n) {
        w9xalloc_free(p);
        return NULL;
    }
    if (!Owned(p)) {
        return sRealRealloc(p, n);
    }
    old = RunOf(p)->size;
    if (n <= old && n > old / 2) {
        return p;
    }
    q = w9xalloc_malloc(n);
    if (!q) {
        return NULL;
    }
    memcpy(q, p, n < old ? n : old);
    w9xalloc_free(p);
    return q;
}

__declspec(dllexport) void * __cdecl
w9xalloc_calloc(size_t count, size_t n)
{
    size_t total;
    void *p;
    if (n && count > (size_t)-1 / n) {
        errno = ENOMEM;
        return NULL;
    }
    total = count * n;
    p = w9xalloc_malloc(total);
    if (p) {
        memset(p, 0, total ? total : 1);
    }
    return p;
}
