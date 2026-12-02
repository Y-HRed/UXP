/* Glyph-index GDI functions for Windows 9x, built on Uniscribe (usp10.dll,
   which ships with Me and with IE5.5+ on 98). Approach as in KernelEx. */
#include "w9xutil.h"
#include <usp10.h>

typedef HRESULT (WINAPI *PGETCMAP)(HDC, SCRIPT_CACHE *, const WCHAR *, int, DWORD, WORD *);
typedef HRESULT (WINAPI *PGETFP)(HDC, SCRIPT_CACHE *, SCRIPT_FONTPROPERTIES *);
typedef HRESULT (WINAPI *PGETABC)(HDC, SCRIPT_CACHE *, WORD, ABC *);
typedef HRESULT (WINAPI *PFREE)(SCRIPT_CACHE *);

static PGETCMAP pGetCMap;
static PGETFP pGetFP;
static PGETABC pGetABC;
static PFREE pFree;

static int usp(void)
{
    if (!pGetCMap) {
        HMODULE m = LoadLibraryA("usp10.dll");
        if (!m) return 0;
        pGetFP = (PGETFP)GetProcAddress(m, "ScriptGetFontProperties");
        pGetABC = (PGETABC)GetProcAddress(m, "ScriptGetGlyphABCWidth");
        pFree = (PFREE)GetProcAddress(m, "ScriptFreeCache");
        pGetCMap = (PGETCMAP)GetProcAddress(m, "ScriptGetCMap");
    }
    return pGetCMap && pGetFP && pGetABC && pFree;
}

DWORD WINAPI w9x_GetGlyphIndicesW(HDC hdc, LPCWSTR str, int c, LPWORD pgi, DWORD fl)
{
    SCRIPT_CACHE sc = 0;
    HRESULT hr;
    int i;
    if (!hdc || !str || !pgi || c < 0 || !usp())
        return GDI_ERROR;
    if (c == 0)
        return 0;
    hr = pGetCMap(hdc, &sc, str, c, 0, pgi);
    if (hr != S_OK && hr != S_FALSE) {
        pFree(&sc);
        return GDI_ERROR;
    }
    if (hr == S_FALSE && (fl & GGI_MARK_NONEXISTING_GLYPHS)) {
        SCRIPT_FONTPROPERTIES fp;
        fp.cBytes = sizeof fp;
        if (SUCCEEDED(pGetFP(hdc, &sc, &fp))) {
            for (i = 0; i < c; i++)
                if (pgi[i] == fp.wgDefault)
                    pgi[i] = 0xFFFF;
        }
    }
    pFree(&sc);
    return (DWORD)c;
}

static int glyph_width(HDC hdc, SCRIPT_CACHE *sc, WORD g, int *w)
{
    ABC abc;
    if (FAILED(pGetABC(hdc, sc, g, &abc)))
        return 0;
    *w = abc.abcA + (int)abc.abcB + abc.abcC;
    return 1;
}

BOOL WINAPI w9x_GetCharWidthI(HDC hdc, UINT first, UINT cgi, LPWORD pgi, LPINT widths)
{
    SCRIPT_CACHE sc = 0;
    UINT i;
    if (!hdc || !widths || !usp())
        return FALSE;
    for (i = 0; i < cgi; i++)
        if (!glyph_width(hdc, &sc, pgi ? pgi[i] : (WORD)(first + i), &widths[i])) {
            pFree(&sc);
            return FALSE;
        }
    pFree(&sc);
    return TRUE;
}

BOOL WINAPI w9x_GetTextExtentPointI(HDC hdc, LPWORD pgi, int cgi, LPSIZE size)
{
    SCRIPT_CACHE sc = 0;
    TEXTMETRICA tm;
    int i, w, total = 0;
    if (!hdc || !size || cgi < 0 || !usp())
        return FALSE;
    for (i = 0; i < cgi; i++) {
        if (!glyph_width(hdc, &sc, pgi[i], &w)) {
            pFree(&sc);
            return FALSE;
        }
        total += w;
    }
    pFree(&sc);
    GetTextMetricsA(hdc, &tm);
    size->cx = total;
    size->cy = tm.tmHeight;
    return TRUE;
}

/* Newer gdi32 forwards ScriptFreeCache to usp10; binaries may import it from gdi32. */
HRESULT WINAPI w9x_ScriptFreeCache(SCRIPT_CACHE *sc)
{
    if (!usp())
        return E_NOTIMPL;
    return pFree(sc);
}

int WINAPI w9x_AddFontResourceExW(LPCWSTR name, DWORD fl, PVOID res)
{
    char a[MAX_PATH];
    (void)fl; (void)res;  /* FR_PRIVATE / FR_NOT_ENUM can't be honoured on 9x */
    if (!name || !WideCharToMultiByte(CP_ACP, 0, name, -1, a, MAX_PATH, 0, 0))
        return 0;
    return AddFontResourceA(a);
}
