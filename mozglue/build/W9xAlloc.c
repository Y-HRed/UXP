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
 * Each run keeps its own free list and count of blocks in use. A run whose
 * blocks are all free again is decommitted (its address space is kept for
 * reuse), except one spare per size class, so memory goes back to the
 * system after a heavy page is closed.
 */

#include <windows.h>
#include <string.h>
#include <errno.h>

#define RUN_SHIFT     16
#define RUN_SIZE      (1u << RUN_SHIFT)
#define RUN_HEADER    32
#define REGION_SIZE   (4u << 20)
#define MAX_SMALL     2048
#define NUM_CLASSES   64
#define RUN_MAGIC     0x57394131u /* 'W9A1' */

typedef void *(__cdecl *malloc_fn)(size_t);
typedef void (__cdecl *free_fn)(void *);
typedef void *(__cdecl *realloc_fn)(void *, size_t);
typedef size_t (__cdecl *msize_fn)(void *);

typedef struct Run {
    DWORD magic;
    DWORD size;        /* block size of this run's class */
    DWORD cls;
    DWORD live;        /* blocks handed out and not yet freed */
    void *freeList;    /* freed blocks of this run */
    char *bump;        /* next never-used block */
    struct Run *next;  /* runs of this class with room, or the spare pool */
    struct Run *prev;
} RunHeader;
typedef char RunHeaderFits[sizeof(RunHeader) <= RUN_HEADER ? 1 : -1];

#define MAX_POOL      4096   /* decommitted runs kept for reuse (256 MB) */

static unsigned char sOwned[1u << (32 - RUN_SHIFT)];   /* 64 KB */
static RunHeader *sAvail[NUM_CLASSES];   /* runs with room, per class */
static char *sPool[MAX_POOL];            /* decommitted, still reserved */
static int sPoolCount;
static char *sRegion, *sRegionEnd;
static CRITICAL_SECTION sLock;
static volatile LONG sState;   /* 0 = not set up, 1 = setting up, 2 = ready */

static malloc_fn sRealMalloc;
static free_fn sRealFree;
static realloc_fn sRealRealloc;
static msize_fn sRealMsize;

/* Testing aids, read once at start-up:
 *   DARKSIDE_SYSALLOC=1     use MSVCRT for everything (to compare)
 *   DARKSIDE_ALLOCLOG=path  every 30 s, append a line to path:
 *     <ms since boot> <runs held, KB> <memory load %> <free RAM KB>
 *     <free page file KB>
 */
static int sPassThrough;
static char sLogPath[MAX_PATH];
static volatile LONG sRuns;

static DWORD WINAPI
LogThread(LPVOID aUnused)
{
    for (;;) {
        MEMORYSTATUS ms;
        char line[128];
        HANDLE f;
        DWORD w;
        ms.dwLength = sizeof(ms);
        GlobalMemoryStatus(&ms);
        wsprintfA(line, "%lu %lu %lu %lu %lu\r\n", GetTickCount(),
                  (unsigned long)sRuns * (RUN_SIZE / 1024),
                  ms.dwMemoryLoad, ms.dwAvailPhys / 1024,
                  ms.dwAvailPageFile / 1024);
        f = CreateFileA(sLogPath, GENERIC_WRITE, FILE_SHARE_READ, NULL,
                        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE) {
            SetFilePointer(f, 0, NULL, FILE_END);
            WriteFile(f, line, lstrlenA(line), &w, NULL);
            CloseHandle(f);
        }
        Sleep(30000);
    }
    return 0;
}

static void
Setup(void)
{
    if (InterlockedCompareExchange((LONG *)&sState, 1, 0) == 0) {
        HMODULE crt = GetModuleHandleA("msvcrt.dll");
        char v[8];
        sRealMalloc = (malloc_fn)GetProcAddress(crt, "malloc");
        sRealFree = (free_fn)GetProcAddress(crt, "free");
        sRealRealloc = (realloc_fn)GetProcAddress(crt, "realloc");
        sRealMsize = (msize_fn)GetProcAddress(crt, "_msize");
        InitializeCriticalSection(&sLock);
        sPassThrough = GetEnvironmentVariableA("DARKSIDE_SYSALLOC", v, sizeof(v)) > 0;
        if (GetEnvironmentVariableA("DARKSIDE_ALLOCLOG", sLogPath, sizeof(sLogPath)) > 0) {
            DWORD tid;
            HANDLE t = CreateThread(NULL, 0, LogThread, NULL, 0, &tid);
            if (t) {
                CloseHandle(t);
            }
        }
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

static int
RunFull(const RunHeader *h)
{
    return !h->freeList && h->bump + h->size > (char *)h + RUN_SIZE;
}

/* lock held */
static void
Unlink(RunHeader *h)
{
    if (h->prev) {
        h->prev->next = h->next;
    } else {
        sAvail[h->cls] = h->next;
    }
    if (h->next) {
        h->next->prev = h->prev;
    }
    h->next = h->prev = NULL;
}

/* lock held */
static void
PushFront(RunHeader *h)
{
    h->prev = NULL;
    h->next = sAvail[h->cls];
    if (h->next) {
        h->next->prev = h;
    }
    sAvail[h->cls] = h;
}

/* lock held */
static RunHeader *
NewRun(int cls, DWORD size)
{
    char *run;
    RunHeader *h;
    if (sPoolCount) {
        run = sPool[--sPoolCount];
    } else {
        if (sRegion == sRegionEnd) {
            char *r = (char *)VirtualAlloc(NULL, REGION_SIZE, MEM_RESERVE,
                                           PAGE_READWRITE);
            if (!r) {
                return NULL;
            }
            sRegion = r;
            sRegionEnd = r + REGION_SIZE;
        }
        run = sRegion;
        sRegion += RUN_SIZE;
    }
    if (!VirtualAlloc(run, RUN_SIZE, MEM_COMMIT, PAGE_READWRITE)) {
        if (sPoolCount < MAX_POOL) {
            sPool[sPoolCount++] = run;
        }
        return NULL;
    }
    h = (RunHeader *)run;
    h->magic = RUN_MAGIC;
    h->size = size;
    h->cls = (DWORD)cls;
    h->live = 0;
    h->freeList = NULL;
    /* 16-byte classes start 16-aligned; 8-byte ones 8-aligned */
    h->bump = run + RUN_HEADER;
    h->next = h->prev = NULL;
    sOwned[(size_t)run >> RUN_SHIFT] = 1;
    sRuns++;
    return h;
}

/* lock held: h has no blocks in use and is not linked */
static void
ReleaseRun(RunHeader *h)
{
    sOwned[(size_t)h >> RUN_SHIFT] = 0;
    sRuns--;
    VirtualFree(h, RUN_SIZE, MEM_DECOMMIT);
    if (sPoolCount < MAX_POOL) {
        sPool[sPoolCount++] = (char *)h;
    }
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
    RunHeader *h;
    if (sState != 2) {
        Setup();
    }
    if (n > MAX_SMALL || sPassThrough) {
        return sRealMalloc(n);
    }
    cls = ClassOf(n, &size);
    EnterCriticalSection(&sLock);
    h = sAvail[cls];
    if (!h) {
        h = NewRun(cls, size);
        if (!h) {
            LeaveCriticalSection(&sLock);
            return sRealMalloc(n);
        }
        PushFront(h);
    }
    if (h->freeList) {
        p = h->freeList;
        h->freeList = *(void **)p;
    } else {
        p = h->bump;
        h->bump += size;
    }
    h->live++;
    if (RunFull(h)) {
        Unlink(h);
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
    if (RunFull(h)) {
        PushFront(h);           /* it has room again */
    }
    *(void **)p = h->freeList;
    h->freeList = p;
    h->live--;
    /* give an empty run back to the system, unless it is the class's only
       run with room (a spare, so a malloc/free loop does not thrash) */
    if (h->live == 0 && (h->next || h->prev)) {
        Unlink(h);
        ReleaseRun(h);
    }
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
