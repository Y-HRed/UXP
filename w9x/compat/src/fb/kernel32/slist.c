/* Interlocked singly-linked lists (SList) for Windows 9x, using cmpxchg8b on
   the 8-byte header {Next, Depth, Sequence}. Needs a Pentium or newer. */
#include "w9xutil.h"

typedef union {
    unsigned long long v;
    struct { SLIST_ENTRY *next; WORD depth; WORD seq; } s;
} HDR;

static unsigned long long cas64(volatile unsigned long long *p, unsigned long long old, unsigned long long nw)
{
    return __sync_val_compare_and_swap(p, old, nw);
}

void WINAPI w9x_InitializeSListHead(PSLIST_HEADER h)
{
    *(volatile unsigned long long *)h = 0;
}

PSLIST_ENTRY WINAPI w9x_InterlockedPushEntrySList(PSLIST_HEADER h, PSLIST_ENTRY e)
{
    volatile unsigned long long *p = (volatile unsigned long long *)h;
    HDR o, n;
    for (;;) {
        o.v = *p;
        e->Next = o.s.next;
        n.s.next = e;
        n.s.depth = o.s.depth + 1;
        n.s.seq = o.s.seq + 1;
        if (cas64(p, o.v, n.v) == o.v)
            return o.s.next;
    }
}

PSLIST_ENTRY WINAPI w9x_InterlockedPopEntrySList(PSLIST_HEADER h)
{
    volatile unsigned long long *p = (volatile unsigned long long *)h;
    HDR o, n;
    for (;;) {
        o.v = *p;
        if (!o.s.next)
            return 0;
        n.s.next = o.s.next->Next;
        n.s.depth = o.s.depth - 1;
        n.s.seq = o.s.seq + 1;
        if (cas64(p, o.v, n.v) == o.v)
            return o.s.next;
    }
}

PSLIST_ENTRY WINAPI w9x_InterlockedFlushSList(PSLIST_HEADER h)
{
    volatile unsigned long long *p = (volatile unsigned long long *)h;
    HDR o, n;
    for (;;) {
        o.v = *p;
        if (!o.s.next)
            return 0;
        n.v = 0;
        n.s.seq = o.s.seq + 1;
        if (cas64(p, o.v, n.v) == o.v)
            return o.s.next;
    }
}
