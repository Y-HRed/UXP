/* CreateFontIndirectW and ExtTextOutW for 9x, with diagnostics.
   CreateFontIndirectW converts to CreateFontIndirectA (as unicows does).
   ExtTextOutW calls the native one (it works on 9x, glyph indices too) and,
   for the first calls, logs when glyph indices are drawn with a font that
   isn't TrueType, where 9x treats them as character codes. */
#include "w9xutil.h"
#include <stdio.h>
#include <stddef.h>

static LONG nfont, ntext;

HFONT WINAPI w9x_CreateFontIndirectW(const LOGFONTW *w)
{
    LOGFONTA a;
    HFONT f;
    if (!w) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return 0;
    }
    memcpy(&a, w, offsetof(LOGFONTA, lfFaceName));
    if (!WideCharToMultiByte(CP_ACP, 0, w->lfFaceName, -1, a.lfFaceName, LF_FACESIZE, 0, 0))
        a.lfFaceName[0] = 0;
    a.lfFaceName[LF_FACESIZE - 1] = 0;
    f = CreateFontIndirectA(&a);
    if (InterlockedIncrement(&nfont) <= 60) {
        char d[200];
        snprintf(d, sizeof d, "'%s' h=%ld w=%ld cs=%d out=%d clip=%d q=%d pf=%d esc=%ld -> %p",
                 a.lfFaceName, a.lfHeight, a.lfWeight, a.lfCharSet, a.lfOutPrecision,
                 a.lfClipPrecision, a.lfQuality, a.lfPitchAndFamily, a.lfEscapement, (void *)f);
        w9xu_logf("CreateFontIndirectW", d, GetLastError());
    }
    return f;
}

BOOL WINAPI w9x_ExtTextOutW(HDC dc, int x, int y, UINT opts, const RECT *rc, LPCWSTR s, UINT n,
                            const INT *dx)
{
    typedef BOOL (WINAPI *F)(HDC, int, int, UINT, const RECT *, LPCWSTR, UINT, const INT *);
    static F real;
    BOOL r;
    if (!real) real = (F)w9xu_real("gdi32.dll", "ExtTextOutW");
    r = real(dc, x, y, opts, rc, s, n, dx);
    if (ntext < 400 && InterlockedIncrement(&ntext) <= 400) {
        TEXTMETRICA tm;
        char face[64], d[300];
        int k, o;
        face[0] = 0;
        GetTextFaceA(dc, sizeof face, face);
        GetTextMetricsA(dc, &tm);
        o = snprintf(d, sizeof d, "r=%d opts=%x n=%u face='%s' tt=%d h=%ld mm=%d gm=%d xy=%d,%d dx=%p s=",
                     r, opts, n, face, (tm.tmPitchAndFamily & TMPF_TRUETYPE) != 0, tm.tmHeight,
                     GetMapMode(dc), GetGraphicsMode(dc), x, y, (void *)dx);
        for (k = 0; k < (int)n && k < 12 && o < 280; k++)
            o += snprintf(d + o, sizeof d - o, "%x ", s[k]);
        w9xu_logf("ExtTextOutW", d, 0);
    }
    return r;
}
