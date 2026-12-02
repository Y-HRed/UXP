/* CommandLineToArgvW for Windows 9x (shell32 only has a stub there, and
   unicows.dll doesn't provide it). Same quoting rules as the real API:
   2n backslashes + quote -> n backslashes, toggle quoting;
   2n+1 backslashes + quote -> n backslashes + literal quote;
   "" inside quotes -> literal quote. The result is one LocalAlloc block. */
#include "w9xutil.h"

static int parse(LPCWSTR s, LPWSTR *argv, LPWSTR out)
{
    int argc = 0;
    /* argv[0]: up to the first space, or a quoted string, no escapes */
    if (*s == L'"') {
        s++;
        if (argv) argv[argc] = out;
        while (*s && *s != L'"') { if (out) *out++ = *s; s++; }
        if (*s == L'"') s++;
    } else {
        if (argv) argv[argc] = out;
        while (*s && *s != L' ' && *s != L'\t') { if (out) *out++ = *s; s++; }
    }
    if (out) *out++ = 0;
    argc++;
    for (;;) {
        int inq = 0;
        while (*s == L' ' || *s == L'\t') s++;
        if (!*s) break;
        if (argv) argv[argc] = out;
        while (*s && (inq || (*s != L' ' && *s != L'\t'))) {
            if (*s == L'\\') {
                int n = 0;
                while (*s == L'\\') { n++; s++; }
                if (*s == L'"') {
                    int k;
                    for (k = 0; k < n / 2; k++) if (out) *out++ = L'\\';
                    if (n & 1) { if (out) *out++ = L'"'; s++; }
                } else {
                    int k;
                    for (k = 0; k < n; k++) if (out) *out++ = L'\\';
                }
            } else if (*s == L'"') {
                if (inq && s[1] == L'"') { if (out) *out++ = L'"'; s += 2; }
                else { inq = !inq; s++; }
            } else {
                if (out) *out++ = *s;
                s++;
            }
        }
        if (out) *out++ = 0;
        argc++;
    }
    return argc;
}

LPWSTR * WINAPI w9x_CommandLineToArgvW(LPCWSTR cmd, int *pargc)
{
    LPWSTR *argv;
    int argc, len;
    WCHAR exe[MAX_PATH];
    if (!pargc) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    if (!cmd || !*cmd) {
        char a[MAX_PATH];
        GetModuleFileNameA(0, a, MAX_PATH);
        MultiByteToWideChar(CP_ACP, 0, a, -1, exe, MAX_PATH);
        cmd = exe;
    }
    len = lstrlenW(cmd) + 1;
    argc = parse(cmd, 0, 0);
    argv = (LPWSTR *)LocalAlloc(LMEM_FIXED, (argc + 1) * sizeof(LPWSTR) + len * 2 * sizeof(WCHAR));
    if (!argv)
        return 0;
    parse(cmd, argv, (LPWSTR)(argv + argc + 1));
    argv[argc] = 0;
    *pargc = argc;
    return argv;
}
