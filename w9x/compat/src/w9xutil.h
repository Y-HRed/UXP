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

/* x87 control word. Some 9x DLLs (unicows.dll among them) unmask floating
   point exceptions when they load; Gecko expects them masked, and an
   unmasked overflow in layout math then crashes. Loads are wrapped with these. */
static inline unsigned short w9xu_getcw(void)
{
    unsigned short cw;
    __asm__ volatile ("fnstcw %0" : "=m" (cw));
    return cw;
}
static inline void w9xu_setcw(unsigned short cw)
{
    __asm__ volatile ("fnclex\n\tfldcw %0" : : "m" (cw));
}

/* Nonzero when W9XCOMPAT_LOG is set (checked once). */
static inline int w9xu_logging(void)
{
    static int v = -1;
    char b[4];
    if (v < 0)
        v = GetEnvironmentVariableA("W9XCOMPAT_LOG", b, sizeof b) != 0;
    return v;
}

/* Append "<what> <detail> err=<n>" to w9xcompat.log when W9XCOMPAT_LOG is set.
   Uses GetProcAddress so it never goes through thunked file functions. */
static inline void w9xu_logf(const char *what, const char *detail, DWORD err)
{
    typedef HANDLE (WINAPI *CF)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
    typedef BOOL (WINAPI *WF)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
    char v[4], buf[400];
    int n = 0, k;
    HANDLE h;
    DWORD w;
    CF cf;
    WF wf;
    if (!GetEnvironmentVariableA("W9XCOMPAT_LOG", v, sizeof v))
        return;
    cf = (CF)w9xu_real("kernel32.dll", "CreateFileA");
    wf = (WF)w9xu_real("kernel32.dll", "WriteFile");
    if (!cf || !wf) return;
    while (*what && n < 60) buf[n++] = *what++;
    buf[n++] = ' ';
    while (detail && *detail && n < 360) buf[n++] = *detail++;
    buf[n++] = ' '; buf[n++] = 'e'; buf[n++] = 'r'; buf[n++] = 'r'; buf[n++] = '=';
    for (k = 28; k >= 0; k -= 4) buf[n++] = "0123456789abcdef"[(err >> k) & 15];
    buf[n++] = '\r'; buf[n++] = '\n';
    h = cf("w9xcompat.log", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    SetFilePointer(h, 0, 0, FILE_END);
    wf(h, buf, n, &w, 0);
    CloseHandle(h);
}
#endif
