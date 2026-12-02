/* LockFileEx/UnlockFileEx for 9x, where they are stubs. SQLite (3.54) no longer
   has a Win9x path and always uses them.

   9x LockFile has no shared locks. A shared lock over a range is emulated the
   way old SQLite did it on 9x: lock one random byte inside the range. Readers
   then rarely collide with each other, and an exclusive lock over the whole
   range still conflicts with every reader. The chosen byte is remembered so the
   matching UnlockFileEx releases it. */
#include "w9xutil.h"

#define NSLOT 256
static struct { HANDLE h; DWORD off, offhi, len, byte; } slots[NSLOT];
static volatile LONG spin;
static DWORD seed;

static void lock_table(void) { while (InterlockedExchange((LONG *)&spin, 1)) Sleep(0); }
static void unlock_table(void) { InterlockedExchange((LONG *)&spin, 0); }

static DWORD rnd(void)
{
    if (!seed) seed = GetTickCount() ^ GetCurrentThreadId();
    seed = seed * 1103515245 + 12345;
    return seed >> 8;
}

static BOOL try_lock(HANDLE h, DWORD flags, DWORD lenlo, DWORD lenhi, DWORD off, DWORD offhi)
{
    int i;
    if (!(flags & LOCKFILE_EXCLUSIVE_LOCK) && !lenhi && lenlo > 1) {
        for (i = 0; i < 4; i++) {
            DWORD b = off + rnd() % lenlo;
            if (LockFile(h, b, offhi, 1, 0)) {
                int k;
                lock_table();
                for (k = 0; k < NSLOT; k++)
                    if (!slots[k].h) {
                        slots[k].h = h; slots[k].off = off; slots[k].offhi = offhi;
                        slots[k].len = lenlo; slots[k].byte = b;
                        break;
                    }
                unlock_table();
                return TRUE;
            }
        }
        return FALSE;
    }
    return LockFile(h, off, offhi, lenlo, lenhi);
}

BOOL WINAPI w9x_LockFileEx(HANDLE h, DWORD flags, DWORD reserved, DWORD lenlo, DWORD lenhi,
                           LPOVERLAPPED ov)
{
    DWORD off = ov ? ov->Offset : 0, offhi = ov ? ov->OffsetHigh : 0;
    (void)reserved;
    for (;;) {
        if (try_lock(h, flags, lenlo, lenhi, off, offhi))
            return TRUE;
        if (flags & LOCKFILE_FAIL_IMMEDIATELY)
            break;
        Sleep(10);
    }
    SetLastError(ERROR_LOCK_VIOLATION);
    return FALSE;
}

BOOL WINAPI w9x_UnlockFileEx(HANDLE h, DWORD reserved, DWORD lenlo, DWORD lenhi, LPOVERLAPPED ov)
{
    DWORD off = ov ? ov->Offset : 0, offhi = ov ? ov->OffsetHigh : 0;
    int k;
    (void)reserved;
    lock_table();
    for (k = 0; k < NSLOT; k++)
        if (slots[k].h == h && slots[k].off == off && slots[k].offhi == offhi && slots[k].len == lenlo && !lenhi) {
            DWORD b = slots[k].byte;
            slots[k].h = 0;
            unlock_table();
            return UnlockFile(h, b, offhi, 1, 0);
        }
    unlock_table();
    return UnlockFile(h, off, offhi, lenlo, lenhi);
}
