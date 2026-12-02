/* user32 fallbacks for Windows 9x. */
#include "w9xutil.h"

BOOL WINAPI w9x_GetLastInputInfo(PLASTINPUTINFO pli)
{
    if (!pli || pli->cbSize != sizeof(LASTINPUTINFO)) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    /* No idle tracking on 9x: report input "just now". */
    pli->dwTime = GetTickCount();
    return TRUE;
}

/* gdi32 is called through GetProcAddress: libuser32.a may be searched
   after libgdi32.a on the link line. */
int WINAPI w9x_GetWindowRgnBox(HWND hwnd, LPRECT rc)
{
    typedef HRGN (WINAPI *CRR)(int, int, int, int);
    typedef int (WINAPI *GRB)(HRGN, LPRECT);
    typedef BOOL (WINAPI *DO)(HGDIOBJ);
    CRR crr = (CRR)w9xu_real("gdi32.dll", "CreateRectRgn");
    GRB grb = (GRB)w9xu_real("gdi32.dll", "GetRgnBox");
    DO dobj = (DO)w9xu_real("gdi32.dll", "DeleteObject");
    HRGN rgn;
    int r;
    if (!crr || !grb || !dobj || !(rgn = crr(0, 0, 0, 0)))
        return ERROR;
    r = GetWindowRgn(hwnd, rgn);
    if (r != ERROR)
        r = grb(rgn, rc);
    dobj(rgn);
    return r;
}
