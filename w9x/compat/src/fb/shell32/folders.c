/* shell32 Unicode functions missing from both 9x and unicows.dll. */
#include "w9xutil.h"
#include <shlobj.h>

BOOL WINAPI w9x_SHGetSpecialFolderPathW(HWND hwnd, LPWSTR path, int csidl, BOOL create)
{
    typedef BOOL (WINAPI *P)(HWND, LPSTR, int, BOOL);
    P p = (P)w9xu_real("shell32.dll", "SHGetSpecialFolderPathA");
    char a[MAX_PATH];
    if (!p || !path || !p(hwnd, a, csidl, create))
        return FALSE;
    return MultiByteToWideChar(CP_ACP, 0, a, -1, path, MAX_PATH) > 0;
}

/* Create a directory and any missing parents. Returns a Win32 error code. */
int WINAPI w9x_SHCreateDirectoryExW(HWND hwnd, LPCWSTR path, const SECURITY_ATTRIBUTES *sa)
{
    char a[MAX_PATH];
    char *p;
    DWORD attr;
    (void)hwnd;
    if (!path || !WideCharToMultiByte(CP_ACP, 0, path, -1, a, MAX_PATH, 0, 0))
        return ERROR_BAD_PATHNAME;
    attr = GetFileAttributesA(a);
    if (attr != INVALID_FILE_ATTRIBUTES)
        return (attr & FILE_ATTRIBUTE_DIRECTORY) ? ERROR_ALREADY_EXISTS : ERROR_FILE_EXISTS;
    /* walk the path, creating each component; skip "X:\" and "\\server\share\" */
    p = a;
    if (p[0] && p[1] == ':') p += 2;
    else if (p[0] == '\\' && p[1] == '\\') {
        int n = 0;
        p += 2;
        while (*p && n < 2) { if (*p == '\\') n++; p++; }
    }
    for (; *p; p++) {
        if ((*p == '\\' || *p == '/') && p > a && p[-1] != ':') {
            char c = *p;
            *p = 0;
            if (GetFileAttributesA(a) == INVALID_FILE_ATTRIBUTES && !CreateDirectoryA(a, (LPSECURITY_ATTRIBUTES)sa)) {
                *p = c;
                return (int)GetLastError();
            }
            *p = c;
        }
    }
    if (!CreateDirectoryA(a, (LPSECURITY_ATTRIBUTES)sa))
        return (int)GetLastError();
    return ERROR_SUCCESS;
}
