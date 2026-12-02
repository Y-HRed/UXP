#include <windows.h>
#include <stdio.h>
static FILE *out;
static void t(const char *name, HDC dc, int cs, int outp, int clip, int q, UINT g, UINT fmt)
{
    MAT2 m = {{0,1},{0,0},{0,0},{0,1}};
    GLYPHMETRICS gm;
    LOGFONTA lf;
    HFONT f, o;
    DWORD r;
    memset(&lf, 0, sizeof lf);
    lf.lfHeight = -11; lf.lfWeight = 400; lf.lfCharSet = cs; lf.lfOutPrecision = outp;
    lf.lfClipPrecision = clip; lf.lfQuality = q; strcpy(lf.lfFaceName, name);
    f = CreateFontIndirectA(&lf); o = SelectObject(dc, f);
    memset(&gm, 0, sizeof gm);
    SetLastError(0);
    r = GetGlyphOutlineA(dc, g, fmt, &gm, 0, 0, &m);
    fprintf(out, "%-8s cs=%d out=%d clip=%d q=%d g=%x fmt=%x -> %ld err=%lu bb=%ux%u inc=%d\n", name, cs, outp, clip, q, g, fmt,
            (long)r, GetLastError(), gm.gmBlackBoxX, gm.gmBlackBoxY, gm.gmCellIncX);
    SelectObject(dc, o); DeleteObject(f);
}
int WINAPI WinMain(HINSTANCE a, HINSTANCE b, LPSTR c, int d)
{
    HDC mem = CreateCompatibleDC(0), scr = GetDC(0);
    UINT fm[] = {GGO_METRICS | GGO_GLYPH_INDEX, GGO_NATIVE | GGO_GLYPH_INDEX, GGO_BITMAP | GGO_GLYPH_INDEX, GGO_GRAY8_BITMAP | GGO_GLYPH_INDEX, GGO_METRICS};
    UINT gl[] = {0x48, 0x2b, 0x3, 0x0};
    int i, j;
    out = fopen("C:\\GGO.TXT", "w");
    for (i = 0; i < 5; i++) for (j = 0; j < 3; j++) t("Tahoma", mem, 1, 7, 64, 0, gl[j], fm[i]);
    for (i = 0; i < 5; i++) t("Tahoma", scr, 1, 7, 64, 0, 0x48, fm[i]);
    t("Tahoma", mem, 0, 0, 0, 0, 0x48, fm[0]);
    t("Tahoma", mem, 1, 0, 0, 0, 0x48, fm[0]);
    t("Tahoma", mem, 0, 7, 0, 0, 0x48, fm[0]);
    t("Tahoma", mem, 0, 0, 64, 0, 0x48, fm[0]);
    t("Arial", mem, 1, 7, 64, 0, 0x48, fm[0]);
    t("Arial", mem, 0, 0, 0, 0, 0x48, fm[0]);
    t("Times New Roman", mem, 1, 7, 64, 0, 0x48, fm[0]);
    fclose(out);
    return 0;
}
