/* rh_glyph.c — the reference machine's glyphs for a host that rasterises differently (wine's FreeType is not GDI):
 * docs/findings/headless-devices.md §5. Retail's and the port's text goes through GetGlyphOutlineA / GetTextMetricsA
 * only (rh_gdi.c).
 *
 * --glyph-record FILE (on the reference machine, real GDI): for every font the run creates with CreateFontA (Felghana:
 *   CreateFontW; and each --glyph-fonts H:W variant of it) the TEXTMETRICA, and for each transform (--glyph-scales: <scale:…> values as the game
 *   text spells them, plus 1.0, plus any other transform the run asks for) every character code — all single bytes and all
 *   Shift-JIS pairs — in GGO_METRICS and GGO_GRAY4_BITMAP.
 * --glyphs FILE: answers from the recording. A request that is not in it is counted (RESULT glyph_miss=N) and goes to the
 *   host's GDI.
 * The key is what retail asked for (the CreateFontA arguments, the MAT2, the format, the code): nothing of one game.
 * The file holds glyphs of the game's own font: kept in $DIORAMA_EPHE/glyphs/, never committed.
 *
 * File: "DGLYPH01", entries, then per (font, transform, format) a table of 65536 entry offsets, the directory and the
 * footer. */
#include "rhost.h"
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>

typedef struct { int32_t h, w, esc, orient, weight; uint32_t italic, under, strike, charset, outprec, clipprec, quality, pitch; char face[32]; } gkey;
typedef struct { gkey key; uint8_t tm[sizeof(TEXTMETRICA)]; } gfont;
typedef struct { uint32_t font, fmt; MAT2 mat; uint32_t table_off; } gsec;
typedef struct { uint32_t ret, ret_data, flags; GLYPHMETRICS gm; uint32_t n; } gent;   /* + n bitmap bytes */
typedef struct { uint32_t dir_off, nfont, nsec; char magic[4]; } gfoot;
#define GF_NO_GM 1u                                   /* the call left *gm alone */
#define TM_BYTES (offsetof(TEXTMETRICA, tmCharSet) + 1)
#define MAX_FONTS 64
#define MAX_SECS 1024
#define NCODE 65536u

static HANDLE g_file = INVALID_HANDLE_VALUE;
static int g_record;
static gfont g_fonts[MAX_FONTS];
static gsec g_secs[MAX_SECS];
static uint32_t *g_tab[MAX_SECS];                     /* loaded (replay) or being filled (record) */
static uint32_t g_nfont, g_nsec;
static struct { HFONT h; uint32_t font; } g_live[256];
static uint32_t g_nlive;
uint32_t g_glyph_miss, g_glyph_hit;

/* ---------------- file ---------------- */
static void read_at(uint32_t off, void *p, uint32_t n)
{
    OVERLAPPED o = { 0 };
    o.Offset = off;
    DWORD got = 0;
    if (!ReadFile(g_file, p, n, &got, &o) || got != n) rh_fatal("glyphs: short read at %u", off);
}
static uint32_t g_end;                                /* record: the file's length */
static uint32_t append(const void *p, uint32_t n)
{
    DWORD put = 0;
    uint32_t at = g_end;
    if (!WriteFile(g_file, p, n, &put, NULL) || put != n) rh_fatal("glyphs: write failed (%lu)", GetLastError());
    g_end += n;
    return at;
}

/* record: identical entries (a font's default glyph for thousands of codes) are stored once */
typedef struct { uint64_t h; uint32_t off; } dedup_t;
static dedup_t *g_dedup;
static uint32_t g_dcap, g_dn;
static uint32_t store(const uint8_t *e, uint32_t n)
{
    uint64_t h = 1469598103934665603ull;
    for (uint32_t i = 0; i < n; i++) h = (h ^ e[i]) * 1099511628211ull;
    if (!h) h = 1;
    if (2 * (g_dn + 1) > g_dcap) {
        uint32_t cap = g_dcap ? g_dcap * 2 : 1u << 16;
        dedup_t *t = VirtualAlloc(NULL, (SIZE_T)cap * sizeof *t, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!t) rh_fatal("glyphs: out of memory (dedup %u)", cap);
        for (uint32_t i = 0; i < g_dcap; i++)
            if (g_dedup[i].h) { uint32_t j = (uint32_t)g_dedup[i].h & (cap - 1); while (t[j].h) j = (j + 1) & (cap - 1); t[j] = g_dedup[i]; }
        if (g_dedup) VirtualFree(g_dedup, 0, MEM_RELEASE);
        g_dedup = t; g_dcap = cap;
    }
    uint32_t j = (uint32_t)h & (g_dcap - 1);
    for (; g_dedup[j].h; j = (j + 1) & (g_dcap - 1))
        if (g_dedup[j].h == h) return g_dedup[j].off;
    g_dedup[j].h = h; g_dn++;
    return g_dedup[j].off = append(e, n);
}

/* ---------------- record ---------------- */
static uint8_t g_ent[sizeof(gent) + 0x40000];
static uint32_t g_unwritten;                          /* bitmap bytes a call returned but did not write */

static int code_wanted(uint32_t c)
{
    if (c < 0x100) return 1;
    uint32_t lead = c >> 8, trail = c & 0xff;
    return ((lead >= 0x81 && lead <= 0x9f) || (lead >= 0xe0 && lead <= 0xfc)) && trail >= 0x40 && trail <= 0xfc;
}

/* one call twice, over two different fills: what both agree on is what the call wrote */
static DWORD outline2(HDC dc, uint32_t c, uint32_t fmt, const MAT2 *m, GLYPHMETRICS *gm, int *no_gm, DWORD n, uint8_t *bits)
{
    GLYPHMETRICS g2;
    memset(gm, 0x00, sizeof *gm);
    memset(&g2, 0xcc, sizeof g2);
    static uint8_t b2[0x40000];
    if (bits) { memset(bits, 0x00, n); memset(b2, 0xcc, n); }
    DWORD r = GetGlyphOutlineA(dc, c, fmt, gm, n, bits, m), r2 = GetGlyphOutlineA(dc, c, fmt, &g2, n, bits ? b2 : NULL, m);
    if (r != r2) rh_fatal("glyphs: code %04x: two identical calls answered %lu and %lu", c, r, r2);
    *no_gm = 0;
    if (memcmp(gm, &g2, sizeof g2)) {
        static const GLYPHMETRICS zero;
        uint8_t cc[sizeof g2]; memset(cc, 0xcc, sizeof cc);
        if (memcmp(gm, &zero, sizeof zero) || memcmp(&g2, cc, sizeof g2)) rh_fatal("glyphs: code %04x: metrics partly written", c);
        *no_gm = 1;
    }
    if (bits && r != GDI_ERROR && memcmp(bits, b2, r < n ? r : n)) g_unwritten++;
    return r;
}

static uint32_t add_section(HDC dc, uint32_t font, uint32_t fmt, const MAT2 *m)
{
    if (g_nsec >= MAX_SECS) rh_fatal("glyphs: more than %d sections", MAX_SECS);
    uint32_t s = g_nsec++;
    g_secs[s] = (gsec){ font, fmt, *m, 0 };
    g_tab[s] = VirtualAlloc(NULL, NCODE * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_tab[s]) rh_fatal("glyphs: out of memory (section)");
    for (uint32_t c = 1; c < NCODE; c++) {
        if (!code_wanted(c)) continue;
        gent e = { 0 };
        int no_gm, no_gm2 = 0;
        GLYPHMETRICS gm, gm2;
        e.ret = outline2(dc, c, fmt, m, &gm, &no_gm, 0, NULL);
        e.gm = gm;
        if (no_gm) { e.flags |= GF_NO_GM; memset(&e.gm, 0, sizeof e.gm); }
        uint8_t *bits = g_ent + sizeof(gent);
        if (fmt != GGO_METRICS && e.ret != GDI_ERROR && e.ret) {
            if (e.ret > 0x40000) rh_fatal("glyphs: code %04x: %lu bytes", c, (unsigned long)e.ret);
            e.ret_data = outline2(dc, c, fmt, m, &gm2, &no_gm2, e.ret, bits);
            if (no_gm2 != no_gm || (!no_gm && memcmp(&gm, &gm2, sizeof gm))) rh_fatal("glyphs: code %04x: the size query and the data call differ in metrics", c);
            e.n = e.ret_data == GDI_ERROR ? 0 : e.ret;
        }
        memcpy(g_ent, &e, sizeof e);
        g_tab[s][c] = store(g_ent, (uint32_t)sizeof e + e.n);
    }
    return s;
}

/* the transforms every font is recorded under: {s 0; 0 s} for 1.0 and each --glyph-scales value, as rt_layout builds it */
static uint32_t scales(uint32_t *out, uint32_t max)
{
    uint32_t n = 0;
    out[n++] = 0x10000;
    for (const char *p = O.glyph_scales ? O.glyph_scales : ""; *p && n < max; ) {
        char tok[40];
        size_t len = strcspn(p, ",");
        snprintf(tok, sizeof tok, "%.*s", (int)len, p);
        p += len; if (*p) p++;
        /* str_parse_ints (0x4c37a0): with a '.', 16.16 through a float; rt_fixed (0x4df190): below 256 is whole */
        int32_t v = strchr(tok, '.') ? (int32_t)((float)atof(tok) * 65536.0) : atoi(tok);
        v = v <= 0 ? 0x10000 : v < 256 ? v << 16 : v;
        uint32_t i = 0;
        while (i < n && out[i] != (uint32_t)v) i++;
        if (i == n) out[n++] = (uint32_t)v;
    }
    return n;
}

static MAT2 mat_of(uint32_t s)
{
    MAT2 m;
    int32_t v[4] = { (int32_t)s, 0, 0, (int32_t)s };
    memcpy(&m, v, sizeof m);
    return m;
}

static uint32_t find_font(const gkey *k)
{
    for (uint32_t i = 0; i < g_nfont; i++)
        if (!memcmp(&g_fonts[i].key, k, sizeof *k)) return i;
    return ~0u;
}

static void record_font(HFONT f, const gkey *k)
{
    if (find_font(k) != ~0u) return;
    if (g_nfont >= MAX_FONTS) rh_fatal("glyphs: more than %d fonts", MAX_FONTS);
    uint32_t id = g_nfont++;
    g_fonts[id].key = *k;
    HDC dc = CreateCompatibleDC(NULL);
    HGDIOBJ old = SelectObject(dc, f);
    uint8_t tm[2][sizeof(TEXTMETRICA)];
    memset(tm[0], 0x00, sizeof tm[0]); memset(tm[1], 0xcc, sizeof tm[1]);
    if (!GetTextMetricsA(dc, (TEXTMETRICA *)tm[0]) || !GetTextMetricsA(dc, (TEXTMETRICA *)tm[1])) rh_fatal("glyphs: GetTextMetricsA failed");
    if (memcmp(tm[0], tm[1], TM_BYTES)) rh_fatal("glyphs: TEXTMETRICA partly written");
    memcpy(g_fonts[id].tm, tm[0], TM_BYTES);
    char face[64] = "";
    GetTextFaceA(dc, sizeof face, face);
    uint32_t sc[32], n = scales(sc, 32);
    for (uint32_t i = 0; i < n; i++) {
        MAT2 m = mat_of(sc[i]);
        add_section(dc, id, GGO_METRICS, &m);
        add_section(dc, id, GGO_GRAY4_BITMAP, &m);
    }
    SelectObject(dc, old);
    DeleteDC(dc);
    rh_log("glyphs: font %u h=%d w=%d charset=%u quality=%u \"%s\" (drawn as \"%s\"): %u transforms, file %u KB\n", id, k->h, k->w,
           k->charset, k->quality, k->face, face, n, g_end >> 10);
}

/* ---------------- the calls (rh_gdi.c) ---------------- */
/* face: what the key holds; wface (Felghana): the variants are created with the call retail made */
static void glyph_font(HFONT f, int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q,
                       DWORD pf, const char *face, const wchar_t *wface)
{
    if (g_file == INVALID_HANDLE_VALUE || !f) return;
    gkey k = { h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, { 0 } };
    if (face) strncpy(k.face, face, sizeof k.face - 1);
    if (g_record) {
        record_font(f, &k);
        for (const char *p = O.glyph_fonts ? O.glyph_fonts : ""; *p; ) {   /* H:W variants of the game's font */
            int vh = 0, vw = 0;
            if (sscanf(p, "%d:%d", &vh, &vw) != 2) rh_fatal("--glyph-fonts: H:W,...");
            p += strcspn(p, ","); if (*p) p++;
            gkey v = k; v.h = vh; v.w = vw;
            HFONT vf = wface ? CreateFontW(vh, vw, e, o, wt, it, un, so, cs, op, cp, q, pf, wface)
                             : CreateFontA(vh, vw, e, o, wt, it, un, so, cs, op, cp, q, pf, face);
            record_font(vf, &v);
            DeleteObject(vf);
        }
    }
    uint32_t id = find_font(&k);
    uint32_t i = 0;
    while (i < g_nlive && g_live[i].h != f) i++;
    if (i == g_nlive) { if (g_nlive >= 256) rh_fatal("glyphs: more than 256 live fonts"); g_nlive++; }
    g_live[i].h = f;
    g_live[i].font = id;
    if (id == ~0u) rh_log("glyphs: font h=%d w=%d \"%s\" (charset %u) is not in the recording\n", h, w, k.face, cs);
}

void rh_glyph_font(HFONT f, int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q,
                   DWORD pf, const char *face)
{
    glyph_font(f, h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, face, NULL);
}

#ifdef DE_GAME_YSF
/* the key holds the name as UTF-8 (an ASCII name: the same bytes CreateFontA's key would) */
void rh_glyph_font_w(HFONT f, int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q,
                     DWORD pf, const wchar_t *face)
{
    char u[96] = "";
    if (face && !WideCharToMultiByte(CP_UTF8, 0, face, -1, u, sizeof u, NULL, NULL)) rh_fatal("glyphs: face name does not fit");
    glyph_font(f, h, w, e, o, wt, it, un, so, cs, op, cp, q, pf, u, face);
}
#endif

static uint32_t dc_font(HDC dc)
{
    HGDIOBJ f = GetCurrentObject(dc, OBJ_FONT);
    for (uint32_t i = 0; i < g_nlive; i++)
        if (g_live[i].h == f) return g_live[i].font;
    return ~0u;
}

static uint32_t find_sec(uint32_t font, uint32_t fmt, const MAT2 *m)
{
    for (uint32_t s = 0; s < g_nsec; s++)
        if (g_secs[s].font == font && g_secs[s].fmt == fmt && !memcmp(&g_secs[s].mat, m, sizeof *m)) return s;
    return ~0u;
}

static void miss(uint32_t font, UINT c, UINT fmt, const MAT2 *m)
{
    const int32_t *v = (const int32_t *)m;
    if (g_glyph_miss++ < 8)
        rh_log("glyphs: MISS font %d code %04x format %u mat %x %x %x %x (frame %u)\n", (int)font, c, fmt, v[0], v[1], v[2], v[3], g_frame);
}

/* TRUE: answered (*ret) from the recording */
int rh_glyph_outline(HDC dc, UINT c, UINT fmt, GLYPHMETRICS *gm, DWORD n, void *buf, const MAT2 *m, DWORD *ret)
{
    if (g_file == INVALID_HANDLE_VALUE) return 0;
    uint32_t font = dc_font(dc);
    if (g_record) {   /* a transform nobody listed: recorded when first asked */
        if (font != ~0u && m && (fmt == GGO_METRICS || fmt == GGO_GRAY4_BITMAP) && find_sec(font, fmt, m) == ~0u) {
            const int32_t *v = (const int32_t *)m;
            rh_log("glyphs: transform %x %x %x %x not listed: recorded now (font %u, format %u)\n", v[0], v[1], v[2], v[3], font, fmt);
            add_section(dc, font, fmt, m);
        }
        return 0;
    }
    uint32_t s = font == ~0u || !m ? ~0u : find_sec(font, fmt, m);
    uint32_t off = s == ~0u || c >= NCODE ? 0 : g_tab[s][c];
    if (!off) { miss(font, c, fmt, m); return 0; }
    gent e;
    read_at(off, &e, sizeof e);
    if (fmt != GGO_METRICS && buf && n && e.ret != GDI_ERROR && e.ret) {
        if (n < e.n) { miss(font, c, fmt, m); return 0; }   /* a short buffer: GDI's answer was not recorded */
        if (e.n) read_at(off + sizeof e, buf, e.n);
        *ret = e.ret_data;
    } else {
        *ret = e.ret;
    }
    if (gm && !(e.flags & GF_NO_GM)) *gm = e.gm;
    g_glyph_hit++;
    return 1;
}

int rh_glyph_text_metrics(HDC dc, TEXTMETRICA *tm)
{
    if (g_file == INVALID_HANDLE_VALUE || g_record) return 0;
    uint32_t font = dc_font(dc);
    if (font == ~0u) {
        if (g_glyph_miss++ < 8) rh_log("glyphs: MISS GetTextMetricsA of an unrecorded font (frame %u)\n", g_frame);
        return 0;
    }
    memcpy(tm, g_fonts[font].tm, TM_BYTES);
    g_glyph_hit++;
    return 1;
}

/* ---------------- open / close ---------------- */
void rh_glyph_open(void)
{
    if (O.glyph_record) {
        g_record = 1;
        char p[MAX_PATH];
        snprintf(p, sizeof p, "%s\\%s", O.rundir, O.glyph_record);
        g_file = CreateFileA(p, GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (g_file == INVALID_HANDLE_VALUE) rh_fatal("glyphs: cannot write %s", p);
        append("DGLYPH01", 8);
        return;
    }
    if (!O.glyphs) return;
    g_file = CreateFileA(O.glyphs, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_file == INVALID_HANDLE_VALUE) rh_fatal("glyphs: cannot read %s", O.glyphs);
    uint32_t size = GetFileSize(g_file, NULL);
    gfoot ft;
    char magic[8];
    read_at(0, magic, 8);
    read_at(size - sizeof ft, &ft, sizeof ft);
    if (memcmp(magic, "DGLYPH01", 8) || memcmp(ft.magic, "DGLE", 4) || ft.nfont > MAX_FONTS || ft.nsec > MAX_SECS)
        rh_fatal("glyphs: %s: not a complete recording", O.glyphs);
    g_nfont = ft.nfont; g_nsec = ft.nsec;
    read_at(ft.dir_off, g_fonts, g_nfont * sizeof *g_fonts);
    read_at(ft.dir_off + g_nfont * (uint32_t)sizeof *g_fonts, g_secs, g_nsec * sizeof *g_secs);
    uint32_t *t = VirtualAlloc(NULL, (SIZE_T)g_nsec * NCODE * 4, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!t) rh_fatal("glyphs: out of memory (%u sections)", g_nsec);
    for (uint32_t s = 0; s < g_nsec; s++) { g_tab[s] = t + (size_t)s * NCODE; read_at(g_secs[s].table_off, g_tab[s], NCODE * 4); }
    rh_log("glyphs: %s: %u font(s), %u sections\n", O.glyphs, g_nfont, g_nsec);
}

void rh_glyph_close(void)
{
    if (g_file == INVALID_HANDLE_VALUE || !g_record) return;
    for (uint32_t s = 0; s < g_nsec; s++) g_secs[s].table_off = append(g_tab[s], NCODE * 4);
    gfoot ft = { g_end, g_nfont, g_nsec, { 'D', 'G', 'L', 'E' } };
    append(g_fonts, g_nfont * sizeof *g_fonts);
    append(g_secs, g_nsec * sizeof *g_secs);
    append(&ft, sizeof ft);
    CloseHandle(g_file);
    g_file = INVALID_HANDLE_VALUE;
    rh_log("glyphs: recorded %u font(s), %u sections, %u KB; %u bitmaps with unwritten bytes\n", g_nfont, g_nsec, g_end >> 10, g_unwritten);
}
