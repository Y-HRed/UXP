/* System information fallbacks for Windows 9x. */
#include "w9xutil.h"

BOOL WINAPI w9x_GlobalMemoryStatusEx(LPMEMORYSTATUSEX m)
{
    MEMORYSTATUS s;
    if (!m || m->dwLength < sizeof(MEMORYSTATUSEX)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    s.dwLength = sizeof s;
    GlobalMemoryStatus(&s);
    m->dwMemoryLoad = s.dwMemoryLoad;
    m->ullTotalPhys = s.dwTotalPhys;
    m->ullAvailPhys = s.dwAvailPhys;
    m->ullTotalPageFile = s.dwTotalPageFile;
    m->ullAvailPageFile = s.dwAvailPageFile;
    m->ullTotalVirtual = s.dwTotalVirtual;
    m->ullAvailVirtual = s.dwAvailVirtual;
    m->ullAvailExtendedVirtual = 0;
    return TRUE;
}

void WINAPI w9x_GetNativeSystemInfo(LPSYSTEM_INFO si)
{
    GetSystemInfo(si);
}

BOOL WINAPI w9x_GetSystemTimes(LPFILETIME idle, LPFILETIME kernel, LPFILETIME user)
{
    /* No per-CPU accounting on 9x. Report all-idle so callers see no load. */
    FILETIME z = {0, 0};
    if (idle) *idle = z;
    if (kernel) *kernel = z;
    if (user) *user = z;
    return TRUE;
}

DWORD WINAPI w9x_GetProcessId(HANDLE h)
{
    if (h == GetCurrentProcess())
        return GetCurrentProcessId();
    SetLastError(ERROR_INVALID_HANDLE);
    return 0;
}

DWORD WINAPI w9x_GetThreadId(HANDLE h)
{
    if (h == GetCurrentThread())
        return GetCurrentThreadId();
    SetLastError(ERROR_INVALID_HANDLE);
    return 0;
}

BOOL WINAPI w9x_GetModuleHandleExW(DWORD flags, LPCWSTR name, HMODULE *out);
BOOL WINAPI w9x_GetModuleHandleExA(DWORD flags, LPCSTR name, HMODULE *out)
{
    HMODULE m = 0;
    if (!out) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (flags & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery(name, &mbi, sizeof mbi))
            m = (HMODULE)mbi.AllocationBase;
    } else {
        m = GetModuleHandleA(name);
    }
    if (!m) {
        *out = 0;
        SetLastError(ERROR_MOD_NOT_FOUND);
        return FALSE;
    }
    if (!(flags & GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT)) {
        char path[MAX_PATH];
        /* Take a reference like the real API. PIN is treated the same. */
        if (GetModuleFileNameA(m, path, MAX_PATH))
            LoadLibraryA(path);
    }
    *out = m;
    return TRUE;
}

BOOL WINAPI w9x_GetModuleHandleExW(DWORD flags, LPCWSTR name, HMODULE *out)
{
    char a[MAX_PATH];
    if (flags & GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS)
        return w9x_GetModuleHandleExA(flags, (LPCSTR)name, out);
    if (name && !WideCharToMultiByte(CP_ACP, 0, name, -1, a, MAX_PATH, 0, 0)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    return w9x_GetModuleHandleExA(flags, name ? a : 0, out);
}

HMODULE WINAPI w9x_GetModuleHandleW(LPCWSTR name)
{
    char a[MAX_PATH];
    if (!name)
        return GetModuleHandleA(0);
    if (!WideCharToMultiByte(CP_ACP, 0, name, -1, a, MAX_PATH, 0, 0))
        return 0;
    return GetModuleHandleA(a);
}
