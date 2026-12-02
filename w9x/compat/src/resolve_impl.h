/* w9xcompat: resolves APIs on first call. Must not call any thunked API. */
#include "w9xcompat.h"
/* Included once per DLL library so each library is self-contained. */

static int g_is9x = -1;
static HMODULE g_unicows;
static int g_unicows_tried;
static int g_log = -1;

static int w9x_is9x(void)
{
    if (g_is9x < 0)
        g_is9x = (GetVersion() & 0x80000000) != 0;
    return g_is9x;
}

static FARPROC w9x_real(const char *dll, const char *name)
{
    HMODULE m = GetModuleHandleA(dll);
    if (!m)
        m = LoadLibraryA(dll);
    return m ? GetProcAddress(m, name) : 0;
}

static FARPROC from_unicows(const char *name)
{
    if (!g_unicows_tried) {
        g_unicows = LoadLibraryA("unicows.dll");
        g_unicows_tried = 1;
    }
    return g_unicows ? GetProcAddress(g_unicows, name) : 0;
}

/* Set W9XCOMPAT_LOG=1 to append a line per resolved fallback/stub to
   w9xcompat.log in the current directory. */
static void w9x_log(const char *what, const char *name)
{
    char buf[256];
    int n = 0;
    const char *s;
    DWORD w;
    HANDLE h;
    if (g_log < 0) {
        char v[8];
        g_log = GetEnvironmentVariableA("W9XCOMPAT_LOG", v, sizeof v) > 0;
    }
    if (!g_log)
        return;
    for (s = what; *s && n < 100; s++) buf[n++] = *s;
    buf[n++] = ' ';
    for (s = name; *s && n < 250; s++) buf[n++] = *s;
    buf[n++] = '\r';
    buf[n++] = '\n';
    {
        /* through GetProcAddress: CreateFileA/WriteFile may be thunked */
        typedef HANDLE (WINAPI *CF)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
        typedef BOOL (WINAPI *WF)(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
        CF cf = (CF)w9x_real("kernel32.dll", "CreateFileA");
        WF wf = (WF)w9x_real("kernel32.dll", "WriteFile");
        if (!cf || !wf)
            return;
        h = cf("w9xcompat.log", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
               0, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
        if (h != INVALID_HANDLE_VALUE) {
            SetFilePointer(h, 0, 0, FILE_END);
            wf(h, buf, n, &w, 0);
            CloseHandle(h);
        }
    }
}

static void *w9x_resolve_one(const struct w9x_api *a)
{
    void *p = 0;
    const char *how = "real";
    int nine = w9x_is9x();

    if (nine && a->mode == 'u') {
        p = (void *)from_unicows(a->name);
        how = "unicows";
        if (!p && a->fallback) { p = a->fallback; how = "fallback"; }
    } else if (nine && a->mode == 'F') {
        if (a->fallback) { p = a->fallback; how = "fallback"; }
    } else {
        p = (void *)w9x_real(a->dll, a->name);
        if (!p && a->fallback) { p = a->fallback; how = "fallback"; }
    }
    if (!p) {
        p = a->fail;
        how = "STUB";
    }
    if (nine && how[0] != 'r')
        w9x_log(how, a->name);
    *a->slot = p;
    return p;
}
