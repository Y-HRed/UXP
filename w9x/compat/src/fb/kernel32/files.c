/* File API fallbacks for Windows 9x. */
#include "w9xutil.h"

BOOL WINAPI w9x_GetFileSizeEx(HANDLE h, PLARGE_INTEGER size)
{
    DWORD hi = 0, lo = GetFileSize(h, &hi);
    if (lo == INVALID_FILE_SIZE && GetLastError() != NO_ERROR)
        return FALSE;
    size->LowPart = lo;
    size->HighPart = (LONG)hi;
    return TRUE;
}

BOOL WINAPI w9x_SetFilePointerEx(HANDLE h, LARGE_INTEGER dist, PLARGE_INTEGER newpos, DWORD method)
{
    LONG hi = dist.HighPart;
    DWORD lo;
    SetLastError(NO_ERROR);
    lo = SetFilePointer(h, (LONG)dist.LowPart, &hi, method);
    if (lo == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR)
        return FALSE;
    if (newpos) {
        newpos->LowPart = lo;
        newpos->HighPart = hi;
    }
    return TRUE;
}

/* MoveFileExW via the ANSI calls. MOVEFILE_DELAY_UNTIL_REBOOT isn't
   supported (9x does that through WININIT.INI). */
BOOL WINAPI w9x_MoveFileExW(LPCWSTR from, LPCWSTR to, DWORD flags)
{
    char a[MAX_PATH], b[MAX_PATH];
    if (!from || !WideCharToMultiByte(CP_ACP, 0, from, -1, a, MAX_PATH, 0, 0)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (flags & MOVEFILE_DELAY_UNTIL_REBOOT) {
        SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
        return FALSE;
    }
    if (!to)
        return DeleteFileA(a);
    if (!WideCharToMultiByte(CP_ACP, 0, to, -1, b, MAX_PATH, 0, 0)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    if (MoveFileA(a, b))
        return TRUE;
    if (GetLastError() == ERROR_ALREADY_EXISTS || GetLastError() == ERROR_FILE_EXISTS) {
        DWORD attr = GetFileAttributesA(b);
        if (!(flags & MOVEFILE_REPLACE_EXISTING) || attr == INVALID_FILE_ATTRIBUTES ||
            (attr & FILE_ATTRIBUTE_DIRECTORY))
            return FALSE;
        /* Replace: move the old target aside, then swap, then delete it. */
        {
            char tmp[MAX_PATH + 8];
            lstrcpynA(tmp, b, MAX_PATH);
            lstrcatA(tmp, ".~mv");
            DeleteFileA(tmp);
            if (!MoveFileA(b, tmp))
                return FALSE;
            if (!MoveFileA(a, b)) {
                DWORD e = GetLastError();
                MoveFileA(tmp, b);
                SetLastError(e);
                return FALSE;
            }
            DeleteFileA(tmp);
            return TRUE;
        }
    }
    if ((flags & MOVEFILE_COPY_ALLOWED) && GetLastError() == ERROR_NOT_SAME_DEVICE) {
        if (!CopyFileA(a, b, !(flags & MOVEFILE_REPLACE_EXISTING)))
            return FALSE;
        return DeleteFileA(a);
    }
    return FALSE;
}
