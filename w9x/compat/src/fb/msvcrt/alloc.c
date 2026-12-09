/* malloc, free, realloc, calloc and _msize for Windows 9x (mode F): route
   them to the small-block allocator in mozglue.dll (mozglue/build/
   W9xAlloc.c), which is shared by every module of the process. Until
   mozglue is loaded (or in programs without it) MSVCRT serves them; the
   allocator hands blocks it does not own back to MSVCRT, so either side
   can free what the other allocated. All cdecl. */
#include <windows.h>
#include <stddef.h>

typedef void *(__cdecl *malloc_fn)(size_t);
typedef void (__cdecl *free_fn)(void *);
typedef void *(__cdecl *realloc_fn)(void *, size_t);
typedef void *(__cdecl *calloc_fn)(size_t, size_t);
typedef size_t (__cdecl *msize_fn)(void *);

typedef struct {
    malloc_fn m;
    free_fn f;
    realloc_fn r;
    calloc_fn c;
    msize_fn s;
} AllocTable;

static AllocTable sTable;
static volatile LONG sReady;

/* Fill t from mozglue if it is loaded (returns 1 and caches it), else from
   MSVCRT for this one call (returns 0, so the next call looks again). */
static int lookup(AllocTable *t)
{
    HMODULE g;
    if (sReady) {
        *t = sTable;
        return 1;
    }
    g = GetModuleHandleA("mozglue.dll");
    if (g) {
        AllocTable n;
        n.m = (malloc_fn)GetProcAddress(g, "w9xalloc_malloc");
        n.f = (free_fn)GetProcAddress(g, "w9xalloc_free");
        n.r = (realloc_fn)GetProcAddress(g, "w9xalloc_realloc");
        n.c = (calloc_fn)GetProcAddress(g, "w9xalloc_calloc");
        n.s = (msize_fn)GetProcAddress(g, "w9xalloc_msize");
        if (n.m && n.f && n.r && n.c && n.s) {
            sTable = n;
            InterlockedExchange((LONG *)&sReady, 1);
            *t = n;
            return 1;
        }
    }
    g = GetModuleHandleA("msvcrt.dll");
    t->m = (malloc_fn)GetProcAddress(g, "malloc");
    t->f = (free_fn)GetProcAddress(g, "free");
    t->r = (realloc_fn)GetProcAddress(g, "realloc");
    t->c = (calloc_fn)GetProcAddress(g, "calloc");
    t->s = (msize_fn)GetProcAddress(g, "_msize");
    return 0;
}

void *__cdecl w9x_malloc(size_t n)
{
    AllocTable t;
    if (sReady) return sTable.m(n);
    lookup(&t);
    return t.m(n);
}

void __cdecl w9x_free(void *p)
{
    AllocTable t;
    if (sReady) { sTable.f(p); return; }
    lookup(&t);
    t.f(p);
}

void *__cdecl w9x_realloc(void *p, size_t n)
{
    AllocTable t;
    if (sReady) return sTable.r(p, n);
    lookup(&t);
    return t.r(p, n);
}

void *__cdecl w9x_calloc(size_t c, size_t n)
{
    AllocTable t;
    if (sReady) return sTable.c(c, n);
    lookup(&t);
    return t.c(c, n);
}

size_t __cdecl w9x__msize(void *p)
{
    AllocTable t;
    if (sReady) return sTable.s(p);
    lookup(&t);
    return t.s(p);
}
