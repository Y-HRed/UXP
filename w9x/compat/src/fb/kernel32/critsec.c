/* TryEnterCriticalSection for Windows 98/Me, where the export is a stub.
   Adapted from KernelEx (C) Xeno86 and contributors, GPL v2 or later. */
#include "w9xutil.h"

typedef struct {
    BYTE  Type;            /* 4 = K32 critical section */
    int   RecursionCount;  /* +04 */
    void *OwningThread;    /* +08 TDBX */
    DWORD un3;             /* +0C */
    int   LockCount;       /* +10 1 = free, decremented on lock */
} K32_CRIT_SECT;

typedef struct {
    BYTE Type;
    K32_CRIT_SECT *crit;
} WIN9X_CS;

static DWORD tdbx_offset;   /* TIB-relative offset of the current TDBX pointer */

static BOOL try_enter(K32_CRIT_SECT *c)
{
    LONG prev;
    void *me;
    DWORD tib;
    __asm__ volatile("movl %%fs:0x18, %0" : "=r"(tib));
    me = *(void **)(tib + tdbx_offset);
    prev = InterlockedCompareExchange((LONG *)&c->LockCount, 0, 1);
    if (prev == 1) {
        c->OwningThread = me;
        c->RecursionCount++;
        return TRUE;
    }
    if (c->OwningThread == me) {
        InterlockedDecrement((LONG *)&c->LockCount);
        c->RecursionCount++;
        return TRUE;
    }
    return FALSE;
}

BOOL WINAPI w9x_TryEnterCriticalSection(LPCRITICAL_SECTION cs)
{
    WIN9X_CS *w = (WIN9X_CS *)cs;
    if (!tdbx_offset) {
        DWORD v = GetVersion();
        if (v == 0xc0000a04) tdbx_offset = 0x58 - 0x8;        /* 98 */
        else if (v == 0xc0005a04) tdbx_offset = 0x88 - 0x8;   /* Me */
        else {
            /* 95 or unknown: never claim the lock without blocking. */
            EnterCriticalSection(cs);
            return TRUE;
        }
    }
    if (w->Type != 4)
        RaiseException(STATUS_ACCESS_VIOLATION, 0, 0, 0);
    return try_enter(w->crit);
}

/* On 95/98/Me this export exists but returns nothing (VOID), so callers that
   check for TRUE fail. Spin counts don't matter on single-CPU 9x. */
BOOL WINAPI w9x_InitializeCriticalSectionAndSpinCount(LPCRITICAL_SECTION cs, DWORD spin)
{
    (void)spin;
    InitializeCriticalSection(cs);
    return TRUE;
}
