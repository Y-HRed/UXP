/* SystemParametersInfoW for Windows 9x: through unicows.dll, plus fixes for
   structures that grew after 9x (NONCLIENTMETRICS on Vista+) and settings
   9x doesn't know. Partly after KernelEx (GPL v2). */
#include "w9xutil.h"

typedef BOOL (WINAPI *SPIW)(UINT, UINT, PVOID, UINT);

/* NONCLIENTMETRICSW before Vista added iPaddedBorderWidth */
#define NCM_OLD_SIZE (sizeof(NONCLIENTMETRICSW) - sizeof(int))

BOOL WINAPI w9x_SystemParametersInfoW(UINT act, UINT param, PVOID pv, UINT ini)
{
    static SPIW spi;
    BOOL r;
    if (!spi) {
        unsigned short cw = w9xu_getcw();
        HMODULE u = LoadLibraryA("unicows.dll");
        w9xu_setcw(cw);
        spi = u ? (SPIW)GetProcAddress(u, "SystemParametersInfoW") : 0;
        if (!spi) {
            SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
            return FALSE;
        }
    }
    if ((act == SPI_GETNONCLIENTMETRICS || act == SPI_SETNONCLIENTMETRICS) && pv) {
        NONCLIENTMETRICSW *m = (NONCLIENTMETRICSW *)pv;
        UINT want = m->cbSize;
        if (want > NCM_OLD_SIZE) {
            m->cbSize = NCM_OLD_SIZE;
            r = spi(act, NCM_OLD_SIZE, pv, ini);
            m->cbSize = want;
            if (r && act == SPI_GETNONCLIENTMETRICS)
                ((int *)((char *)m + NCM_OLD_SIZE))[0] = 0;   /* iPaddedBorderWidth */
            return r;
        }
    }
    if (act == SPI_GETHIGHCONTRAST && param == 0)
        param = sizeof(HIGHCONTRASTW);
    r = spi(act, param, pv, ini);
    if (!r && pv) {
        switch (act) {
        case SPI_GETHIGHCONTRAST:
            ((HIGHCONTRASTW *)pv)->dwFlags = 0;
            ((HIGHCONTRASTW *)pv)->lpszDefaultScheme = 0;
            return TRUE;
        case SPI_GETCLEARTYPE:          /* XP+: no ClearType on 9x */
        case SPI_GETFONTSMOOTHINGTYPE:
        case SPI_GETCLIENTAREAANIMATION:
        case SPI_GETFOCUSBORDERWIDTH:
        case SPI_GETFOCUSBORDERHEIGHT:
            *(DWORD *)pv = (act == SPI_GETFOCUSBORDERWIDTH || act == SPI_GETFOCUSBORDERHEIGHT) ? 1 :
                           (act == SPI_GETFONTSMOOTHINGTYPE) ? 1 /* FE_FONTSMOOTHINGSTANDARD */ : 0;
            return TRUE;
        case SPI_GETWHEELSCROLLCHARS:
            *(UINT *)pv = 3;
            return TRUE;
        }
    }
    if (r && act == SPI_GETCARETWIDTH && *(DWORD *)pv == 0)
        *(DWORD *)pv = 1;
    return r;
}
