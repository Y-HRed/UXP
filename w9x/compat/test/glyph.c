/* Probe how Win9x GDI handles glyph-index text and outlines. Draws rows in a
   window and writes C:\GLYPH.TXT. */
#include <windows.h>
#include <stdio.h>
static WORD g[5] = {43, 72, 79, 79, 82}; /* "Hello" in Arial */
static FILE *out;
typedef DWORD (WINAPI *GGOW)(HDC, UINT, UINT, LPGLYPHMETRICS, DWORD, LPVOID, const MAT2 *);
static void probe(HDC dc)
{
    MAT2 m = {{0,1},{0,0},{0,0},{0,1}};
    GLYPHMETRICS gm;
    DWORD r;
    HMODULE gdi = GetModuleHandleA("gdi32.dll"), uc = LoadLibraryA("unicows.dll");
    GGOW nat = (GGOW)GetProcAddress(gdi, "GetGlyphOutlineW");
    GGOW uni = uc ? (GGOW)GetProcAddress(uc, "GetGlyphOutlineW") : 0;
    WORD gi[5];
    SetLastError(0);
    r = GetGlyphOutlineA(dc, 43, GGO_GLYPH_INDEX | GGO_GRAY8_BITMAP, &gm, 0, 0, &m);
    fprintf(out, "GGO_A idx43 gray8: %ld err=%ld bbox=%u x %u\n", (long)r, GetLastError(), gm.gmBlackBoxX, gm.gmBlackBoxY);
    r = GetGlyphOutlineA(dc, 'H', GGO_GRAY8_BITMAP, &gm, 0, 0, &m);
    fprintf(out, "GGO_A char H gray8: %ld bbox=%u x %u\n", (long)r, gm.gmBlackBoxX, gm.gmBlackBoxY);
    r = GetGlyphOutlineA(dc, 43, GGO_GLYPH_INDEX | GGO_NATIVE, &gm, 0, 0, &m);
    fprintf(out, "GGO_A idx43 native: %ld\n", (long)r);
    if (nat) { SetLastError(0); r = nat(dc, 43, GGO_GLYPH_INDEX | GGO_GRAY8_BITMAP, &gm, 0, 0, &m);
        fprintf(out, "GGO_W native idx43: %ld err=%ld\n", (long)r, GetLastError()); }
    if (uni) { SetLastError(0); r = uni(dc, 43, GGO_GLYPH_INDEX | GGO_GRAY8_BITMAP, &gm, 0, 0, &m);
        fprintf(out, "GGO_W unicows idx43: %ld err=%ld bbox=%u x %u\n", (long)r, GetLastError(), gm.gmBlackBoxX, gm.gmBlackBoxY);
        r = uni(dc, 0x0414, GGO_GRAY8_BITMAP, &gm, 0, 0, &m);
        fprintf(out, "GGO_W unicows char U+0414: %ld\n", (long)r); }
    fprintf(out, "GetGlyphIndicesA=%p GetFontUnicodeRanges=%p GetCharacterPlacementW=%p GetCharABCWidthsI=%p GetTextExtentPointI=%p\n",
        (void*)GetProcAddress(gdi, "GetGlyphIndicesA"), (void*)GetProcAddress(gdi, "GetFontUnicodeRanges"),
        (void*)GetProcAddress(gdi, "GetCharacterPlacementW"), (void*)GetProcAddress(gdi, "GetCharABCWidthsI"),
        (void*)GetProcAddress(gdi, "GetTextExtentPointI"));
    {
        typedef DWORD (WINAPI *GGIA)(HDC, LPCSTR, int, LPWORD, DWORD);
        GGIA f = (GGIA)GetProcAddress(gdi, "GetGlyphIndicesA");
        if (f) { r = f(dc, "Hello", 5, gi, 0); fprintf(out, "GetGlyphIndicesA: %ld -> %u %u %u %u %u\n", (long)r, gi[0], gi[1], gi[2], gi[3], gi[4]); }
    }
    {
        GCP_RESULTSA gr; char o[8]; WORD gl[8]; memset(&gr, 0, sizeof gr); gr.lStructSize = sizeof gr; gr.lpGlyphs = (LPWSTR)gl; gr.nGlyphs = 8; gr.lpOutString = o;
        r = GetCharacterPlacementA(dc, "Hello", 5, 0, &gr, GCP_GLYPHSHAPE);
        fprintf(out, "GetCharacterPlacementA: %lx glyphs=%u -> %u %u %u\n", (unsigned long)r, gr.nGlyphs, gl[0], gl[1], gl[2]);
    }
    fflush(out);
}
static LRESULT CALLBACK wp(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        HFONT f = CreateFontA(-24, 0, 0, 0, 400, 0, 0, 0, 0, 0, 0, 0, 0, "Arial"), of = SelectObject(dc, f);
        BYTE gb[5] = {43, 72, 79, 79, 82};
        BOOL r;
        TextOutA(dc, 5, 5, "1 ExtTextOutW idx:", 18);  r = ExtTextOutW(dc, 260, 5, ETO_GLYPH_INDEX, 0, (LPCWSTR)g, 5, 0);
        fprintf(out, "ETO_W idx: %d\n", r);
        TextOutA(dc, 5, 40, "2 ExtTextOutA idx words:", 24); r = ExtTextOutA(dc, 260, 40, ETO_GLYPH_INDEX, 0, (LPCSTR)g, 5, 0);
        fprintf(out, "ETO_A idx words: %d\n", r);
        TextOutA(dc, 5, 75, "3 ExtTextOutA idx bytes:", 24); r = ExtTextOutA(dc, 260, 75, ETO_GLYPH_INDEX, 0, (LPCSTR)gb, 5, 0);
        fprintf(out, "ETO_A idx bytes: %d\n", r);
        TextOutA(dc, 5, 110, "4 ExtTextOutA idx words n*2:", 28); r = ExtTextOutA(dc, 300, 110, ETO_GLYPH_INDEX, 0, (LPCSTR)g, 10, 0);
        TextOutA(dc, 5, 145, "5 ExtTextOutW chars:", 20); ExtTextOutW(dc, 260, 145, 0, 0, L"Hello \x0414\x0436", 8, 0);
        probe(dc);
        {
            MAT2 m = {{0,1},{0,0},{0,0},{0,1}}; GLYPHMETRICS gm; DWORD r;
            HMODULE uc = LoadLibraryA("unicows.dll");
            GGOW uni = uc ? (GGOW)GetProcAddress(uc, "GetGlyphOutlineW") : 0;
            UINT idx[3] = {72, 300, 600};
            int k;
            for (k = 0; k < 3; k++) {
                r = GetGlyphOutlineA(dc, idx[k], GGO_GLYPH_INDEX | GGO_NATIVE, &gm, 0, 0, &m);
                fprintf(out, "A native idx %u: %ld\n", idx[k], (long)r);
                if (uni) { r = uni(dc, idx[k], GGO_GLYPH_INDEX | GGO_NATIVE, &gm, 0, 0, &m);
                    fprintf(out, "unicows native idx %u: %ld\n", idx[k], (long)r); }
            }
        }
        fclose(out); out = fopen("NUL", "w");
        PostQuitMessage(0);
        SelectObject(dc, of); DeleteObject(f);
        EndPaint(h, &ps);
        return 0;
    }
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcA(h, msg, w, l);
}
int WINAPI WinMain(HINSTANCE hi, HINSTANCE p, LPSTR c, int s)
{
    WNDCLASSA wc = {0}; MSG m; HWND h;
    out = fopen("C:\\GLYPH.TXT", "w");
    wc.lpfnWndProc = wp; wc.hInstance = hi; wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); wc.lpszClassName = "glyph"; wc.hCursor = LoadCursor(0, IDC_ARROW);
    RegisterClassA(&wc);
    h = CreateWindowA("glyph", "glyph test", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, 0, 640, 260, 0, 0, hi, 0);
    while (GetMessageA(&m, 0, 0, 0)) { TranslateMessage(&m); DispatchMessageA(&m); }
    fclose(out);
    return 0;
}
