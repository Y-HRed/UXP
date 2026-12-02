/* Helpers for fallback implementations. Header-only so each library stays
   self-contained. */
#ifndef W9XUTIL_H
#define W9XUTIL_H
#include <windows.h>

static inline int w9xu_is9x(void) { return (GetVersion() & 0x80000000) != 0; }

/* The real export, bypassing our thunks. */
static inline FARPROC w9xu_real(const char *dll, const char *name)
{
    HMODULE m = GetModuleHandleA(dll);
    if (!m) m = LoadLibraryA(dll);
    return m ? GetProcAddress(m, name) : 0;
}
#endif
