/* rh_gdi.c — deterministic GDI handle values for retail.
 *
 * GDI numbers handles per session, so handle values retail keeps in memory (the glyph
 * rasterizer's font + memory DC — CreateFontA / CreateCompatibleDC / GetGlyphOutlineA —, the
 * window class brush) would differ run-to-run. Every GDI-handle-RETURNING retail import yields a
 * fake, sequence-numbered handle; every consuming import translates back; SelectObject's return
 * (the previously selected object) maps back to the fake retail gave it. Handles retail never
 * got from us (stock objects, the window DC of BeginPaint) pass through unchanged.
 * (OpenSummoners origin, re-targeted to ys6's GDI imports.) */
#include "rhost.h"
#include <d3d9.h>

#define GFAKE_BASE 0x7D000000u
#define GFAKE_MAX  16384
static HANDLE g_real[GFAKE_MAX];
static uint32_t g_next;

static HANDLE gf(HANDLE real)
{
    if (!real) return real;
    for (uint32_t k = 0; k < g_next; k++) if (g_real[k] == real) return (HANDLE)(uintptr_t)(GFAKE_BASE + 4u * k);
    if (g_next >= GFAKE_MAX) rh_fatal("rh_gdi: more than %d GDI handles", GFAKE_MAX);
    uint32_t k = g_next++;
    g_real[k] = real;
    return (HANDLE)(uintptr_t)(GFAKE_BASE + 4u * k);
}
static HANDLE gr(HANDLE h)
{
    uint32_t v = (uint32_t)(uintptr_t)h;
    if (v < GFAKE_BASE || v >= GFAKE_BASE + 4u * GFAKE_MAX || (v & 3)) return h;
    return g_real[(v - GFAKE_BASE) >> 2];
}
static HANDLE gback(HANDLE real)
{
    if (!real) return real;
    for (uint32_t k = 0; k < g_next; k++) if (g_real[k] == real) return (HANDLE)(uintptr_t)(GFAKE_BASE + 4u * k);
    return real;
}
static void gforget(HANDLE h)
{
    uint32_t v = (uint32_t)(uintptr_t)h;
    if (v < GFAKE_BASE || v >= GFAKE_BASE + 4u * GFAKE_MAX || (v & 3)) return;
    g_real[(v - GFAKE_BASE) >> 2] = (HANDLE)(uintptr_t)0xDEADDEADu;   /* never reused */
}
#define R(h) ((void *)gr((HANDLE)(h)))

static HFONT WINAPI g_CreateFontA(int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q, DWORD pf, LPCSTR f)
{
    HFONT r = CreateFontA(h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, f);
    rh_glyph_font(r, h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, f);
    return gf(r);
}
#ifdef DE_GAME_YSF
/* Felghana's text font "Felghana" is a TrueType file of its own, release\im02.dt. Its init (0x42a870) deletes Release\im02.fot, has
 * GDI write it anew (CreateScalableFontResourceA) and adds it to the SESSION's font table (AddFontResourceA). Here the .fot goes
 * to the run dir and the font is added to this process only, from the .dt itself: nothing is written to the game dir, parallel
 * runs share nothing. Without it retail falls back to MS Gothic / Verdana. */
static char g_fot[MAX_PATH], g_ttf[MAX_PATH];
static BOOL WINAPI g_CreateScalableFontResourceA(DWORD hidden, LPCSTR fot, LPCSTR ttf, LPCSTR path)
{
    char fb[MAX_PATH], tb[MAX_PATH], tf[MAX_PATH];
    if (path) { rh_log("gdi: CreateScalableFontResourceA with a path: not handled\n"); return FALSE; }
    const char *f = rh_files_resolve(fot, 1, fb, sizeof fb), *t = rh_files_resolve(ttf, 0, tb, sizeof tb);
    if (!GetFullPathNameA(t, sizeof tf, tf, NULL)) return FALSE;
    BOOL r = CreateScalableFontResourceA(hidden, f, tf, NULL);
    if (r) { snprintf(g_fot, sizeof g_fot, "%s", fot); snprintf(g_ttf, sizeof g_ttf, "%s", tf); }
    rh_log("gdi: CreateScalableFontResourceA(%s, %s) = %d\n", f, tf, r);
    return r;
}
static int WINAPI g_AddFontResourceA(LPCSTR fot)
{
    int n = g_fot[0] && !_stricmp(fot, g_fot) ? AddFontResourceExA(g_ttf, FR_PRIVATE, NULL) : 0;
    rh_log("gdi: AddFontResourceA(%s) = %d (private to this process)\n", fot, n);
    return n;
}
static HFONT WINAPI g_CreateFontW(int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q, DWORD pf, LPCWSTR f)
{
    HFONT r = CreateFontW(h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, f);
    rh_log("gdi: CreateFontW(%d, \"%ls\", charset %lu) = %s\n", h, f ? f : L"", (unsigned long)cs, r ? "ok" : "NULL");
    rh_glyph_font_w(r, h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, f);
    return gf(r);
}
#endif
static HBRUSH WINAPI g_CreateSolidBrush(COLORREF c) { return gf(CreateSolidBrush(c)); }
static HDC WINAPI g_CreateCompatibleDC(HDC dc) { return gf(CreateCompatibleDC(R(dc))); }
/* --headless (savestates): deletes are deferred to exit — a restore to before one must find the object */
static BOOL WINAPI g_DeleteDC(HDC dc) { BOOL r = O.headless ? TRUE : DeleteDC(R(dc)); gforget(dc); return r; }
static BOOL WINAPI g_DeleteObject(HGDIOBJ o) { BOOL r = O.headless ? TRUE : DeleteObject(R(o)); gforget(o); return r; }
static HGDIOBJ WINAPI g_SelectObject(HDC dc, HGDIOBJ o) { return gback(SelectObject(R(dc), R(o))); }
/* --glyphs: answered from the reference machine's recording (rh_glyph.c) */
static BOOL WINAPI g_GetTextMetricsA(HDC dc, LPTEXTMETRICA tm) { return rh_glyph_text_metrics(R(dc), tm) ? TRUE : GetTextMetricsA(R(dc), tm); }
static DWORD WINAPI g_GetGlyphOutlineA(HDC dc, UINT c, UINT f, LPGLYPHMETRICS gm, DWORD n, LPVOID b, const MAT2 *m)
{
    DWORD r;
    return rh_glyph_outline(R(dc), c, f, gm, n, b, m, &r) ? r : GetGlyphOutlineA(R(dc), c, f, gm, n, b, m);
}
/* HORZRES / VERTRES (the screenshot 0x430410 sizes its front-buffer copy by the screen): the reference display mode
 * (rh_dev_ref.h, as GetAdapterDisplayMode answers), not this box's monitor */
static int WINAPI g_GetDeviceCaps(HDC dc, int i)
{
    if (!O.live && (i == HORZRES || i == VERTRES)) {
        D3DDISPLAYMODE dm;
        if (rh_dev_ref_display_mode(0, &dm) == 0) return (int)(i == HORZRES ? dm.Width : dm.Height);
    }
    return GetDeviceCaps(R(dc), i);
}
static HDC WINAPI g_GetDC(HWND w) { return gf(GetDC(w)); }
static int WINAPI g_ReleaseDC(HWND w, HDC dc) { int r = ReleaseDC(w, R(dc)); gforget(dc); return r; }
static int WINAPI g_FillRect(HDC dc, const RECT *r, HBRUSH b) { return FillRect(R(dc), r, R(b)); }

void rh_gdi_install(void)
{
    rh_glyph_open();
    iat_try("CreateFontA", g_CreateFontA);
#ifdef DE_GAME_YSF
    iat_try("CreateFontW", g_CreateFontW);
    iat_override("CreateScalableFontResourceA", g_CreateScalableFontResourceA);
    iat_override("AddFontResourceA", g_AddFontResourceA);
#endif
    iat_try("CreateSolidBrush", g_CreateSolidBrush);
    iat_try("CreateCompatibleDC", g_CreateCompatibleDC);
    iat_try("DeleteDC", g_DeleteDC);
    iat_try("DeleteObject", g_DeleteObject);
    iat_try("SelectObject", g_SelectObject);
    iat_try("GetTextMetricsA", g_GetTextMetricsA);
    iat_try("GetGlyphOutlineA", g_GetGlyphOutlineA);
    iat_try("GetDeviceCaps", g_GetDeviceCaps);
    iat_try("GetDC", g_GetDC);
    iat_try("ReleaseDC", g_ReleaseDC);
    iat_try("FillRect", g_FillRect);
}
void *rh_gdi_real(void *h) { return gr((HANDLE)h); }

/* rh_snap.c */
void rh_gdi_snapreg(void) { rh_snap_register("gdi_next", &g_next, sizeof g_next); rh_snap_register("gdi_real", g_real, sizeof g_real); }
