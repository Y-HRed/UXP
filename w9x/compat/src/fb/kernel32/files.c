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
