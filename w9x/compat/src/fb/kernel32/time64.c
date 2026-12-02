#include "w9xutil.h"
/* GetTickCount64: Vista+. Extend the 32-bit tick count, tracking wraps. */
ULONGLONG WINAPI w9x_GetTickCount64(void)
{
    static volatile LONG lock;
    static DWORD last;
    static ULONGLONG high;
    DWORD now;
    ULONGLONG r;
    while (InterlockedExchange((LONG *)&lock, 1)) Sleep(0);
    now = GetTickCount();
    if (now < last) high += 0x100000000ULL;
    last = now;
    r = high + now;
    lock = 0;
    return r;
}
