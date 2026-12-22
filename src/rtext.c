/* rtext.c — the text renderer. See rtext.h. x87: retail runs these under the in-game 24-bit
 * precision control (quirk #5); every operation below keeps retail's operand order (from the asm:
 * the decompiler drops the fits' st0 returns). */
#include <math.h>
#include <string.h>
#include "rtext.h"
#include "rsprite.h"
#include "rstate.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "crt.h"
#include "ini.h"
#include "mbcs.h"
#include "strutil.h"
#include "sysapi.h"
#include "retail_data.h"

static rtext s_rtext_channel;
static rtext_tabs s_rt_tabs;
static rglyphs s_rglyphs;
static int32_t s_rt_alpha_key = -1;
rtext *g_rtext_channel = &s_rtext_channel;
rtext_tabs *g_rt_tabs = &s_rt_tabs;
rglyphs *g_rglyphs = &s_rglyphs;
int32_t *g_rt_alpha_key = &s_rt_alpha_key;
#ifdef DE_GAME_YSF
int32_t *g_rt_objects;
#endif
rtext_gdi g_rt_gdi = { SelectObject, GetTextMetricsA, GetGlyphOutlineA };

/* DAT_0056a040 / 0x57c710 */
const char *const rt_tag_names[RT_TAGS] = { "color", "rot", "scale", "stpos", "ldpos", "code", "font", "ruby", "endruby",
                                       "count", "nocount",
#ifdef DE_GAME_YSF   /* codes 14 / 15: the passes skip them */
                                       "voice", "narration",
#endif
                                     };
/* DAT_005377d0: a literal table — 13 entries differ in the 6th decimal from cos rounded, 64 is −0 */
RETAIL_GLOBAL(0x5377d0, const float, g_cos256, [256]) = {
    1.000000f, 0.999699f, 0.998795f, 0.997290f, 0.995185f, 0.992480f, 0.989177f, 0.985278f,
    0.980785f, 0.975702f, 0.970031f, 0.963776f, 0.956940f, 0.949528f, 0.941544f, 0.932993f,
    0.923880f, 0.914210f, 0.903989f, 0.893224f, 0.881921f, 0.870087f, 0.857729f, 0.844854f,
    0.831470f, 0.817585f, 0.803208f, 0.788346f, 0.773010f, 0.757209f, 0.740951f, 0.724247f,
    0.707107f, 0.689541f, 0.671559f, 0.653173f, 0.634393f, 0.615232f, 0.595699f, 0.575808f,
    0.555570f, 0.534998f, 0.514103f, 0.492898f, 0.471397f, 0.449611f, 0.427555f, 0.405241f,
    0.382683f, 0.359895f, 0.336890f, 0.313682f, 0.290285f, 0.266713f, 0.242980f, 0.219101f,
    0.195090f, 0.170962f, 0.146730f, 0.122411f, 0.098017f, 0.073564f, 0.049068f, 0.024541f,
    -0.000000f, -0.024541f, -0.049068f, -0.073565f, -0.098017f, -0.122411f, -0.146731f, -0.170962f,
    -0.195090f, -0.219101f, -0.242980f, -0.266713f, -0.290285f, -0.313682f, -0.336890f, -0.359895f,
    -0.382684f, -0.405241f, -0.427555f, -0.449611f, -0.471397f, -0.492898f, -0.514103f, -0.534998f,
    -0.555570f, -0.575808f, -0.595699f, -0.615232f, -0.634393f, -0.653173f, -0.671559f, -0.689541f,
    -0.707107f, -0.724247f, -0.740951f, -0.757209f, -0.773010f, -0.788346f, -0.803208f, -0.817585f,
    -0.831470f, -0.844854f, -0.857729f, -0.870087f, -0.881921f, -0.893224f, -0.903989f, -0.914210f,
    -0.923880f, -0.932993f, -0.941544f, -0.949528f, -0.956940f, -0.963776f, -0.970031f, -0.975702f,
    -0.980785f, -0.985278f, -0.989177f, -0.992480f, -0.995185f, -0.997290f, -0.998795f, -0.999699f,
    -1.000000f, -0.999699f, -0.998795f, -0.997290f, -0.995185f, -0.992480f, -0.989177f, -0.985278f,
    -0.980785f, -0.975702f, -0.970031f, -0.963776f, -0.956940f, -0.949528f, -0.941544f, -0.932993f,
    -0.923880f, -0.914210f, -0.903989f, -0.893224f, -0.881921f, -0.870087f, -0.857729f, -0.844854f,
    -0.831470f, -0.817585f, -0.803208f, -0.788346f, -0.773010f, -0.757209f, -0.740951f, -0.724247f,
    -0.707107f, -0.689541f, -0.671559f, -0.653173f, -0.634393f, -0.615232f, -0.595699f, -0.575808f,
    -0.555570f, -0.534997f, -0.514103f, -0.492898f, -0.471397f, -0.449611f, -0.427555f, -0.405241f,
    -0.382683f, -0.359895f, -0.336890f, -0.313682f, -0.290285f, -0.266713f, -0.242980f, -0.219101f,
    -0.195090f, -0.170962f, -0.146730f, -0.122411f, -0.098017f, -0.073564f, -0.049067f, -0.024541f,
    0.000000f, 0.024541f, 0.049068f, 0.073565f, 0.098017f, 0.122411f, 0.146730f, 0.170962f,
    0.195090f, 0.219101f, 0.242980f, 0.266713f, 0.290285f, 0.313682f, 0.336890f, 0.359895f,
    0.382684f, 0.405242f, 0.427555f, 0.449612f, 0.471397f, 0.492898f, 0.514103f, 0.534998f,
    0.555570f, 0.575808f, 0.595699f, 0.615232f, 0.634393f, 0.653173f, 0.671559f, 0.689541f,
    0.707107f, 0.724247f, 0.740951f, 0.757209f, 0.773011f, 0.788347f, 0.803208f, 0.817585f,
    0.831470f, 0.844854f, 0.857729f, 0.870087f, 0.881921f, 0.893224f, 0.903989f, 0.914210f,
    0.923880f, 0.932993f, 0.941544f, 0.949528f, 0.956940f, 0.963776f, 0.970031f, 0.975702f,
    0.980785f, 0.985278f, 0.989177f, 0.992480f, 0.995185f, 0.997290f, 0.998795f, 0.999699f,
};

#define DEV (g_rd->dev)
#define RT_MODE 0x4041u                   /* the text's render mode (rs_select) */

static int32_t mul32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a * (uint32_t)b); }
static void fixed(FIXED *f, int32_t v) { memcpy(f, &v, 4); }

/* ARGB8888 → A4R4G4B4 (retail's shift-and-mask sequence) */
static uint32_t argb4444(uint32_t c)
{
    return ((((c >> 4 & 0x0f000000u) | (c & 0x00f00000u)) >> 4 | (c & 0xf000u)) >> 4 | (c & 0xf0u)) >> 4;
}

/* FUN_004df100 / YSF_0051d2f0: the glyph transform — `size` (16.16) on the diagonal, rotated by `angle` degrees
 * through the 256-step cosine table (truncated products) */
void rt_mat2(int32_t angle, MAT2 *m, int32_t size)
{
    if (!angle) {
        fixed(&m->eM11, size);
        fixed(&m->eM12, g_rt_tabs->zero);
        fixed(&m->eM21, g_rt_tabs->zero);
        fixed(&m->eM22, size);
        return;
    }
    volatile float s = (float)size;       /* retail: fild, fstp to a float local */
    int32_t k = (int32_t)((uint32_t)angle << 8) / 360;
    int32_t c = (int32_t)(g_cos256[k & 0xff] * s);
    int32_t sn = (int32_t)(s * g_cos256[(k - 64) & 0xff]);
    fixed(&m->eM11, c);
    fixed(&m->eM22, c);
    fixed(&m->eM12, (int32_t)(0u - (uint32_t)sn));
    fixed(&m->eM21, sn);
}

/* FUN_004df190 / YSF_0051d380: a <scale> value as 16.16 — none or negative: 1.0, below 256: whole */
int32_t rt_fixed(int32_t v)
{
    if (v <= 0) return 0x10000;
    if (v < 256) return (int32_t)((uint32_t)v << 16);
    return v;
}

/* FUN_004ec920 / YSF_00527ca0: the glyph cache's sort key from the transform's 16-bit halves and the character */
uint32_t rt_glyph_hash(const MAT2 *m, uint32_t ch)
{
    uint16_t w[8];
    memcpy(w, m, 16);
    uint32_t h = ((uint32_t)w[3] >> 2 ^ (uint32_t)w[4] << 1) | ((uint32_t)w[1] >> 1 ^ (uint32_t)w[2] << 2)
               | ((uint32_t)w[5] >> 3 ^ w[6]) | (uint32_t)w[7] >> 4 | (uint32_t)w[0] << 3;
    return h ^ ch << 15;
}

/* FUN_004ec910 / YSF_00527c90: qsort order (the difference, signed) */
#ifndef DE_GAME_YSF
static
#endif
int cmp_hash(const void *a, const void *b)
{
    return (int32_t)(((const rglyph *)a)->hash - ((const rglyph *)b)->hash);
}

/* FUN_004ecab0 / YSF_00527da0: binary-step to the key, then scan the equal keys for the character and transform */
rglyph *rt_glyph_find(uint32_t ch, const MAT2 *m)
{
    if (!ch) return NULL;
    rglyphs *G = g_rglyphs;
    uint32_t h = rt_glyph_hash(m, ch);
    int32_t i = 0;
    for (int32_t half = G->count / 2; half; half >>= 1)
        if (G->recs[half + i].hash < h) i += half;
    for (; i < G->count; i++) {
        rglyph *r = &G->recs[i];
        if (r->hash == h) {
            if (r->ch == ch && !memcmp(&r->mat, m, sizeof *m)) return r;
        } else if (r->hash > h) return NULL;
    }
    return NULL;
}

/* FUN_004ecbb0 / YSF_00527e50: the next unused record, or (all used) the oldest — the first of equal ages */
rglyph *rt_glyph_slot(void)
{
    rglyphs *G = g_rglyphs;
    if (G->count < G->cap) return &G->recs[G->count++];
    int32_t best = 0;
    uint32_t max = G->recs[0].age;
    for (int32_t i = 1; i < G->cap; i++)
        if (max < G->recs[i].age) { max = G->recs[i].age; best = i; }
    return &G->recs[best];
}

/* FUN_004ecc10 / YSF_00527eb0: drop the free records — the live ones move down whole, so a vacated record keeps
 * the bitmap pointer of the one that moved out of it (two records then share a slot; retail's) */
void rt_glyph_compact(void)
{
    rglyphs *G = g_rglyphs;
    int32_t n = 0;
    for (int32_t i = 0; i < G->cap; i++)
        if (G->recs[i].ch) memmove(&G->recs[n++], &G->recs[i], sizeof(rglyph));
    G->count = n;
    for (int32_t i = n; i < G->cap; i++) G->recs[i].ch = 0;
}

/* FUN_004ecc90 / YSF_00527f30: a glyph's bitmap from the cache, rasterized into it (GGO_GRAY4_BITMAP) on a miss.
 * Every lookup ages the records (a hit: the live ones, the hit to 0; a miss: all). A bitmap of
 * slot_bytes or more is not cached: its size goes to `need` and the caller rasterizes it itself;
 * a failed rasterization frees the record and clears `need`. GDI_ERROR from the size query passes
 * the size test (signed) into the second call. */
rglyph *rt_glyph(HDC dc, uint32_t ch, const MAT2 *m)
{
    rglyphs *G = g_rglyphs;
    rglyph *r = rt_glyph_find(ch, m);
    if (r) {
        for (int32_t i = 0; i < G->cap; i++)
            if (G->recs[i].ch) G->recs[i].age++;
        r->age = 0;
        return r;
    }
    for (int32_t i = 0; i < G->cap; i++) G->recs[i].age++;
    GLYPHMETRICS gm;
    uint32_t n = g_rt_gdi.GetGlyphOutlineA(dc, ch, GGO_GRAY4_BITMAP, &gm, 0, NULL, m);
    if ((int32_t)n >= G->slot_bytes) { G->need = n; return NULL; }
    r = rt_glyph_slot();
    r->age = 0;
    r->ch = (uint16_t)ch;
    r->size = n;
    r->mat = *m;
    if (g_rt_gdi.GetGlyphOutlineA(dc, ch, GGO_GRAY4_BITMAP, &r->gm, n, r->bits, m) == GDI_ERROR) {
        r->ch = 0;
        rt_glyph_compact();
        G->need = 0xffffffffu;
        return NULL;
    }
    r->hash = rt_glyph_hash(m, ch);
    crt_qsort(G->recs, (uint32_t)G->count, sizeof(rglyph), cmp_hash);
    return rt_glyph_find(ch, m);
}

/* FUN_004df1b0 / YSF_0051d3d0: the advances of the full-width (0x8140) and half-width space under `m` (GGO_METRICS;
 * a failed query keeps the previous metrics). Returns the second query's result. */
uint32_t rt_measure_spaces(rtext *t, const MAT2 *m)
{
    GLYPHMETRICS gm;
    memset(&gm, 0, sizeof gm);
    g_rt_gdi.GetGlyphOutlineA(t->dc, 0x8140, GGO_METRICS, &gm, 0, NULL, m);
    t->space_full = gm.gmCellIncX;
    uint32_t r = g_rt_gdi.GetGlyphOutlineA(t->dc, 0x20, GGO_METRICS, &gm, 0, NULL, m);
    t->space_half = gm.gmCellIncX;
    return r;
}

/* FUN_004df550 / YSF_0051d3a0: select a font into the object's DC (when not already), with its metrics and spaces */
uint32_t rt_set_font(rtext *t, HFONT f, const MAT2 *m)
{
    if (t->font_sel == f) return (uint32_t)(uintptr_t)f;
    t->font_sel = f;
    g_rt_gdi.SelectObject(t->dc, f);
    g_rt_gdi.GetTextMetricsA(t->dc, &t->tm);
    return rt_measure_spaces(t, m);
}

/* FUN_004df470 / YSF_0051d710: a tag's code — 'x' 1, 'y' 2, the names 3..13 by prefix, −1 none — and *p past it,
 * its blanks and a ':'. Retail lowers the first byte with the CRT's tolower (sign-extended, under the
 * "jpn" locale); only 'X' / 'Y' can become 'x' / 'y' either way. */
int32_t rt_tag(const char **p)
{
    const char *s = *p;
    int32_t code = -1;
    str_skip_blanks(&s);
    int c = (signed char)*s;
    if (c >= 'A' && c <= 'Z') c += 32;
    if (c == 'x') { s++; code = 1; }
    else if (c == 'y') { s++; code = 2; }
    else
        for (int k = 0; k < RT_TAGS; k++)
            if (!str_prefix_nocase(s, rt_tag_names[k])) { s += strlen(rt_tag_names[k]); code = k + 3; break; }
    str_skip_blanks(&s);
    if (*s == ':') s++;
    *p = s;
    return code;
}

/* FUN_004df2f0 / YSF_0051d5b0 (thiscall on the 16-bit view): an 8-bit grey-level bitmap (GGO_GRAY4: 0..16) into
 * A4R4G4B4 at (x, y), clipped; levels 0 and 1 are skipped. `color` is A4R4G4B4: level L gets
 * alpha (L − 1) for alpha 15, else (L − 1)·alpha / 15, cached by alpha in 0x56a084 / the table;
 * the pixel table is rebuilt every call. Returns retail's EAX (the last row's width). */
uint32_t rt_blit(const rimage *dst, const rimage *src, uint32_t color, int32_t x, int32_t y, const int32_t *clip)
{
    int32_t acc[4] = { 0, 0, src->w, src->h };
    int32_t rect[4] = { x, y, x + src->w, y + src->h };
    int32_t w, h;
    if (!rect_clip(clip, &w, &h, rect, acc)) return 0;
    const uint8_t *s = src->bits + mul32(src->pitch, acc[1]) + acc[0];
    uint8_t *d = dst->bits + mul32(dst->pitch, rect[1]) + rect[0] * 2;
    int32_t a = (int32_t)(color >> 12 & 0xf);
    rtext_tabs *T = g_rt_tabs;
    if (*g_rt_alpha_key != a) {
        *g_rt_alpha_key = a;
        if (a == 15)
            for (uint32_t i = 1; i < 17; i++) T->alpha[i] = (i - 1) << 12;
        else
            for (uint32_t i = 1, k = 0; i < 17; i++, k += (uint32_t)a) T->alpha[i] = k / 15 << 12;
    }
    for (int i = 1; i < 17; i++) T->pix[i] = (uint16_t)(T->alpha[i] | (color & 0xfff));
    const uint16_t *pix = T->pix;         /* indexed by the level byte unchecked, as retail */
    uint32_t r = 0;
    for (; h > 0; h--, d += dst->pitch, s += src->pitch)
        for (r = 0; (int32_t)r < w; r++)
            if (s[r] > 1) ((uint16_t *)d)[r] = pix[s[r]];
    return r;
}

/* FUN_004dfcd0 / YSF_0051ddf0 (thiscall): lay `l` out into the object's texture (locked for the pass), pen from the
 * top-left; the result's size into l->w / h (and vw / vh). See rtext.h for the markup. A newline adds
 * the tallest font's height on that line plus the line gap; a space or tab advances half-width (a
 * line's first: 10). Glyphs past the reveal count stop the pass; the last revealed one is drawn
 * with its alpha scaled by the reveal's low 16 bits. With `cache`, the same string (first 63
 * bytes) and reveal as the object's last layout returns that layout's size without drawing, and an
 * uncleared texture redraws only the glyphs past the cached count. Retail's quirks are kept: an
 * uncachable glyph is drawn even below the cached count, a <ruby> tag with fewer than two values
 * reads the previous tag's second value (retail: an uninitialized local before the first tag; 0
 * here, as rhost's scrubbed stack), a lead byte before the NUL reads past it. */
void rt_layout(rtext *t, rtextline *l)
{
    if (l->cache) {
        char key[64];
        ini_strncpy_mb(key, l->str, 64);
        if (t->cache_key == l->reveal && !strcmp(t->cache_str, key)) {
            l->w = t->cache_w;
            l->h = t->cache_h;
            l->done = t->cache_done;
            return;
        }
        strcpy(t->cache_str, key);
        t->cache_key = l->reveal;
    }
    D3DLOCKED_RECT lr;
    if (FAILED(IDirect3DTexture9_LockRect(t->tex, 0, &lr, NULL, 0))) return;
    if (l->clear) memset(lr.pBits, 0, (uint32_t)mul32(t->h, lr.Pitch));
    rimage dst = { NULL, lr.pBits, lr.Pitch, t->w, t->h, NULL }, src = { NULL, NULL, 0, 0, 0, NULL };
    MAT2 mat;
    fixed(&mat.eM11, 0x10000); fixed(&mat.eM12, 0); fixed(&mat.eM21, 0); fixed(&mat.eM22, 0x10000);
    const MAT2 *pm = &mat;
    rt_set_font(t, t->font, &mat);        /* retail inlines it */
    GLYPHMETRICS gm;
    memset(&gm, 0, sizeof gm);
    int32_t size = 0x10000, ruby_size = 0x10000;
    uint32_t color = argb4444(l->color);
    l->w = l->h = 0;
    int32_t line_h = t->tm.tmHeight;
    uint8_t *buf = NULL;
    uint32_t buf_n = 0;
    int32_t x = 0, y = 0, max_x = 0, max_y = 0, save_x = 0, save_y = 0, angle = 0;
    int32_t ruby_x = 0, ruby_y = 0, last_x = 0, last_y = 0, count = 0, skip = 0;
    int32_t vals[2] = { 0, 0 };
    uint8_t nocount = 0, ruby = 0;
    const int32_t W = g_rd->cfg.bb_width, H = g_rd->cfg.bb_height;
    const uint8_t *str = (const uint8_t *)l->str;
    uint32_t i = 0;
    if (l->cache && !l->clear) skip = t->cache_count;
    else t->cache_count = 0;
    for (;;) {
        uint32_t c = str[i++];
        if (str_sjis_lead((uint8_t)c)) {
            c = c << 8 | str[i++];
            if (c == 0x8140) { x += t->space_full; continue; }
        } else if (c <= 0x20) {
            if (!c) break;
            if (c == ' ' || c == '\t') { x = x ? x + t->space_half : 10; continue; }
            if (c != '\n') continue;
            y += line_h;
            x = 0;
            y += t->scaled ? mul32(l->gap, H) / 480 : l->gap;
            line_h = t->tm.tmHeight;
            continue;
        } else if (c == '<') {
            const char *p = (const char *)str + i;
            const char *q = *p == '<' ? NULL : (const char *)mbcs_chr((const unsigned char *)p, '>');
            if (q) {
                uint32_t n = (uint32_t)(q - p);
                i += n + 1;
                if (n >= 0x100) continue;
                char tag[256];
                ini_strncpy_mb(tag, p, (int)n + 1);
                const char *a = tag;
                int32_t code = rt_tag(&a);
                int32_t got = str_parse_ints(a, vals, 2, 0, 0, ',');
                if (got < 0) continue;
                switch (code) {
                case 1: x += t->scaled ? mul32(vals[0], W) / 640 : vals[0]; continue;
                case 2: y += t->scaled ? mul32(vals[0], H) / 480 : vals[0]; continue;
                case 3: color = argb4444(got ? (uint32_t)vals[0] : l->color); continue;
                case 4: angle = vals[0]; pm = NULL; continue;
                case 5: size = rt_fixed(vals[0]); pm = NULL; continue;
                case 6: save_x = x; save_y = y; continue;
                case 7: y = save_y; x = save_x; continue;
                case 8: c = (uint32_t)vals[0]; break;
                case 9:
                    if (!l->fonts || (uint32_t)vals[0] >= l->nfonts) continue;
                    rt_set_font(t, l->fonts[vals[0]], pm);
                    if (line_h < t->tm.tmHeight) line_h = t->tm.tmHeight;
                    continue;
                case 10:
                    ruby_size = size;
                    size >>= 1;
                    ruby_y = y;
                    ruby_x = x;
                    pm = NULL;
                    if (t->scaled) { x = mul32(vals[0], W) / 640 + last_x; y = last_y + mul32(vals[1] + 1, H) / 480; }
                    else { x = vals[0] + last_x; y = last_y + vals[1] + 1; }
                    ruby = 1;
                    continue;
                case 11: y = ruby_y; size = ruby_size; x = ruby_x; pm = NULL; ruby = 0; continue;
                case 12: nocount = 0; continue;
                case 13: nocount = 1; continue;
                default: continue;
                }
                if (c == ' ' || c == 0x8140) continue;     /* <code> of a space draws nothing */
            }
        }
        /* a glyph */
        int32_t shown = (int32_t)l->reveal >> 16;
        if (shown < count) {
            if (!str[i]) l->done = 1;
            break;
        }
        uint32_t col = color;
        if (shown - 1 >= count) t->cache_count = count;
        else col = ((color & 0xf000) * (l->reveal & 0xffff) >> 16 & 0xf000) | (color & 0xfff);
        if (!pm) {
            rt_mat2(angle, &mat, size);
            pm = &mat;
            rt_measure_spaces(t, &mat);
        }
        rglyph *g = rt_glyph(t->dc, c, pm);
        if (g) {
            last_x = g->gm.gmptGlyphOrigin.x + x;
            last_y = y - t->tm.tmHeight;
            if (skip <= count) {
                src.bits = g->bits;
                src.h = (int32_t)g->gm.gmBlackBoxY;
                src.pitch = (int32_t)(g->size / g->gm.gmBlackBoxY & ~3u);
                src.w = (int32_t)g->gm.gmBlackBoxX;
                rt_blit(&dst, &src, col, last_x, t->tm.tmAscent - g->gm.gmptGlyphOrigin.y + l->y_off + y, t->clip);
            }
            x += g->gm.gmCellIncX;
        } else if (g_rglyphs->need != 0xffffffffu) {
            uint32_t need = g_rglyphs->need;
            if (buf_n < need) {
                buf_n = need * 3 >> 1;
                if (buf) g_sys.delete_arr(buf);
                buf = g_sys.new_arr(buf_n);
            }
            g_rt_gdi.GetGlyphOutlineA(t->dc, c, GGO_GRAY4_BITMAP, &gm, need, buf, pm);
            src.bits = buf;
            src.pitch = (int32_t)(need / gm.gmBlackBoxY & ~3u);
            src.w = (int32_t)gm.gmBlackBoxX;
            src.h = (int32_t)gm.gmBlackBoxY;
            last_x = gm.gmptGlyphOrigin.x + x;
            last_y = y - t->tm.tmHeight;
            rt_blit(&dst, &src, col, last_x, t->tm.tmAscent + l->y_off - gm.gmptGlyphOrigin.y + y, t->clip);
            x += gm.gmCellIncX;
        }
        if (!(ruby | nocount)) count++;
        if (max_x < x) max_x = x;
        if (max_y < y) max_y = y;
    }
    if (buf) g_sys.delete_arr(buf);
    IDirect3DTexture9_UnlockRect(t->tex, 0);
    int32_t w = max_x, h = max_y;
    if (w > 0) {
        h = max_y + line_h;
        if (h < y) h = y;
    }
    l->w = w;
    l->h = h;
    if (t->scaled) {
        l->vw = (int32_t)((uint32_t)w * 640u / (uint32_t)W);
        l->vh = (int32_t)((uint32_t)h * 480u / (uint32_t)H);
    } else {
        l->vw = w;
        l->vh = h;
    }
    if (l->cache) {
        t->cache_done = (uint8_t)(l->done & 1);
        t->cache_w = l->w;
        t->cache_h = l->h;
    }
}

/* FUN_004df680 / YSF_0051d7c0 (thiscall): measure `l` as rt_layout would lay it out, without drawing and without
 * the reveal stop: l->w / h (and vw / vh), and l->done = the counted glyphs << 16. Differences from
 * the layout, all retail's: <color> tags are skipped unparsed; every glyph goes through the cache
 * (result unused) and then advances by its GGO_METRICS cell (none when that fails); for a `scaled`
 * object an advance is widened by the 4:3 aspect factor (x87, truncated to 16 bits) and so are <x>
 * offsets and the <ruby> x offset (from the last glyph's origin). Returns retail's EAX (vh for a
 * scaled object, else w). */
uint32_t rt_measure(rtext *t, rtextline *l)
{
    l->done = 0;
    l->w = l->h = 0;
    MAT2 mat;
    fixed(&mat.eM11, 0x10000); fixed(&mat.eM12, 0); fixed(&mat.eM21, 0); fixed(&mat.eM22, 0x10000);
    const MAT2 *pm = &mat;
    rt_set_font(t, t->font, &mat);        /* retail inlines it */
    int32_t line_h = t->tm.tmHeight;
    GLYPHMETRICS gm;
    memset(&gm, 0, sizeof gm);
    int32_t x = 0, y = 0, max_x = 0, max_y = 0, save_x = 0, save_y = 0, angle = 0;
    int32_t size = 0x10000, ruby_size = 0x10000, ruby_x = 0, ruby_y = 0, last_x = 0, last_y = 0;
    int32_t vals[2] = { 0, 0 };           /* retail: uninitialized locals (see rt_layout) */
    uint8_t nocount = 0, ruby = 0;
    const int32_t W = g_rd->cfg.bb_width, H = g_rd->cfg.bb_height;
    const uint8_t *str = (const uint8_t *)l->str;
#ifdef DE_GAME_YSF
    if (!str) str = (const uint8_t *)"";  /* 0x51d8c1 */
#endif
    uint32_t i = 0;
    for (;;) {
        uint32_t c = str[i++];
        if (str_sjis_lead((uint8_t)c)) {
            c = c << 8 | str[i++];
            if (c == 0x8140) { x += t->space_full; continue; }
        } else if (c <= 0x20) {
            if (!c) break;
            if (c == ' ' || c == '\t') { x = x ? x + t->space_half : 10; continue; }
            if (c != '\n') continue;
            y += line_h;
            x = 0;
            y += t->scaled ? mul32(l->gap, H) / 480 : l->gap;
            line_h = t->tm.tmHeight;
            continue;
        } else if (c == '<') {
            const char *p = (const char *)str + i;
            const char *q = *p == '<' ? NULL : (const char *)mbcs_chr((const unsigned char *)p, '>');
            if (q) {
                uint32_t n = (uint32_t)(q - p);
                i += n + 1;
                if (n >= 0x100) continue;
                char tag[256];
                ini_strncpy_mb(tag, p, (int)n + 1);
                const char *a = tag;
                int32_t code = rt_tag(&a);
                if (code == 3 || str_parse_ints(a, vals, 2, 0, 0, ',') < 0) continue;
                switch (code) {
                case 1:
                    if (t->scaled) x = (int32_t)(rs_aspect_x(0) * (double)(mul32(vals[0], W) / 640) + (double)x);
                    else x += vals[0];
                    continue;
                case 2: y += t->scaled ? mul32(vals[0], H) / 480 : vals[0]; continue;
                case 4: angle = vals[0]; pm = NULL; continue;
                case 5: size = rt_fixed(vals[0]); pm = NULL; continue;
                case 6: save_x = x; save_y = y; continue;
                case 7: x = save_x; y = save_y; continue;
                case 8: c = (uint32_t)vals[0]; break;
                case 9:
                    if (l->fonts && (uint32_t)vals[0] < l->nfonts) {
                        rt_set_font(t, l->fonts[vals[0]], pm);
                        if (line_h < t->tm.tmHeight) line_h = t->tm.tmHeight;
                    }
                    continue;
                case 10:
                    ruby_size = size;
                    size >>= 1;
                    ruby_y = y;
                    y = last_y;
                    ruby_x = x;
                    pm = NULL;
                    if (t->scaled) {
                        x = (int32_t)(rs_aspect_x(0) * (double)(mul32(vals[0], W) / 640) + (double)last_x);
                        y += mul32(vals[1] + 1, H) / 480;
                    } else {
                        x = vals[0] + last_x;
                        y = vals[1] + y + 1;
                    }
                    ruby = 1;
                    continue;
                case 11: size = ruby_size; x = ruby_x; y = ruby_y; pm = NULL; ruby = 0; continue;
                case 12: nocount = 0; continue;
                case 13: nocount = 1; continue;
                default: continue;
                }
                if (c == ' ' || c == 0x8140) continue;
            }
        }
        /* a glyph */
        if (!pm) {
            rt_mat2(angle, &mat, size);
            pm = &mat;
            rt_measure_spaces(t, &mat);
        }
        rt_glyph(t->dc, c, pm);
        if (g_rt_gdi.GetGlyphOutlineA(t->dc, c, GGO_METRICS, &gm, 0, NULL, pm) != GDI_ERROR) {
            int16_t inc = gm.gmCellIncX;
            last_y = y - t->tm.tmHeight;
            last_x = gm.gmptGlyphOrigin.x + x;
            if (t->scaled) inc = (int16_t)(int32_t)(rs_aspect_x(0) * (double)inc);
            x += inc;
        }
        if (!(ruby | nocount)) l->done += 0x10000;
        if (max_x < x) max_x = x;
        if (max_y < y) max_y = y;
    }
    if (max_x > 0) {
        max_y += line_h;
        if (max_y < y) max_y = y;
    }
    l->w = max_x;
    l->h = max_y;
    if (t->scaled) {
        l->vw = (int32_t)((uint32_t)max_x * 640u / (uint32_t)W);
        l->vh = (int32_t)((uint32_t)max_y * 480u / (uint32_t)H);
        return (uint32_t)l->vh;
    }
    l->vw = max_x;
    l->vh = max_y;
    return (uint32_t)max_x;
}

/* FUN_004d93c0 / YSF_0051c790: virtual 640×480 positions → backbuffer pixel centres, floor((v + 0.5) · s) − 0.5,
 * the x, y of n vertices `stride` bytes apart (only when the backbuffer is not 640×480). n is
 * unsigned to retail. */
void rt_snap(int32_t n, float *xy, int32_t stride)
{
    if (!*g_rscreen_on) return;
    for (uint32_t i = 0; i < (uint32_t)n; i++, xy = (float *)((uint8_t *)xy + stride)) {
        float t = (0.5 + xy[0]) * g_rscreen->sx;
        float f = floor(t);
        xy[0] = f - 0.5;
        t = (0.5 + xy[1]) * g_rscreen->sy;
        f = floor(t);
        xy[1] = f - 0.5;
    }
}

/* FUN_004e0720 / YSF_0051e840 (thiscall): the laid-out text (0x4dfcd0 left it in the texture's top-left w × h
 * texels) as two quads — the shadow at (−scale.x, +scale.y) from the text — in one 12-vertex
 * triangle list. `pos` is the top-left in virtual pixels; the text starts scale.y lower. A `scaled`
 * text object's texels are backbuffer pixels: the corner is snapped and the size kept; otherwise the
 * quads are scale·size and the screen scale maps all four corners. An anchored axis is fitted
 * (0x4d71e0) from `pos` instead. Retail's inconsistencies are kept (quirk #17: the shadow's bottom
 * edge +scale.x, a scaled object's anchored corner fitted from the shadow's position, the −0.5 on
 * anchored far edges only). Returns DrawPrimitive's result (0 when the lock fails; no texture:
 * retail leaves the caller's EAX). */
uint32_t rt_draw(rtext *t, const float pos[2], const rtextline *l, const float sc[2], uint32_t color,
                 uint32_t shadow, int32_t anchor_x, int32_t anchor_y)
{
    if (!t->tex) return 0;
    float w = (float)(l->w < t->w ? l->w : t->w), h = (float)(l->h < t->h ? l->h : t->h);
    float u = w / t->w, v = h / t->h;
    float p[8];                           /* the corners: shadow (0, 1) (2, 3), text (4, 5) (6, 7) */
    p[0] = pos[0];
    p[1] = sc[1] + pos[1];
    if (t->scaled) {
        rt_snap(1, p, 8);
        if (anchor_x && rs_aspect_x(0) != 1.0) p[0] = (float)rs_fit_x(pos[0] - sc[0], anchor_x, 0);
        if (anchor_y && rs_aspect_y(0) != 1.0) p[1] = (float)rs_fit_y(sc[1] + pos[1] + sc[1], anchor_y, 0);
        p[2] = p[0] + w;
        p[3] = p[1] + h;
    } else {
        p[2] = w * sc[0] + p[0];
        p[3] = h * sc[1] + p[1];
    }
    p[4] = p[0]; p[5] = p[1]; p[6] = p[2]; p[7] = p[3];
    p[0] = p[0] - sc[0];
    p[1] = p[1] + sc[1];
    p[2] = p[2] - sc[0];
    p[3] = p[3] + sc[0];
    if (!t->scaled) {
        rs_screen_scale(4, p, 8);
        if (anchor_x && rs_aspect_x(0) != 1.0) {
            p[0] = (float)rs_fit_x(pos[0] - sc[0], anchor_x, 0);
            p[2] = (float)rs_fit_x(sc[0] * w + (pos[0] - 0.5) - sc[0], anchor_x, 0);
            p[4] = (float)rs_fit_x(pos[0], anchor_x, 0);
            p[6] = (float)rs_fit_x(sc[0] * w + (pos[0] - 0.5), anchor_x, 0);
        }
        if (anchor_y && rs_aspect_y(0) != 1.0) {
            p[1] = (float)rs_fit_y(sc[1] + pos[1] + sc[1], anchor_y, 0);
            p[3] = (float)rs_fit_y(sc[1] + pos[1] - 0.5 + h * sc[1] + sc[0], anchor_y, 0);
            p[5] = (float)rs_fit_y(sc[1] + pos[1], anchor_y, 0);
            p[7] = (float)rs_fit_y(sc[1] + pos[1] - 0.5 + h * sc[1], anchor_y, 0);
        }
    }
    const rtlvert1 q[12] = {
        { p[0], p[1], 0.0f, 1.0f, shadow, 0.0f, 0.0f }, { p[0], p[3], 0.0f, 1.0f, shadow, 0.0f, v },
        { p[2], p[1], 0.0f, 1.0f, shadow, u, 0.0f },    { p[2], p[1], 0.0f, 1.0f, shadow, u, 0.0f },
        { p[0], p[3], 0.0f, 1.0f, shadow, 0.0f, v },    { p[2], p[3], 0.0f, 1.0f, shadow, u, v },
        { p[4], p[5], 0.0f, 1.0f, color, 0.0f, 0.0f },  { p[4], p[7], 0.0f, 1.0f, color, 0.0f, v },
        { p[6], p[5], 0.0f, 1.0f, color, u, 0.0f },     { p[6], p[5], 0.0f, 1.0f, color, u, 0.0f },
        { p[4], p[7], 0.0f, 1.0f, color, 0.0f, v },     { p[6], p[7], 0.0f, 1.0f, color, u, v },
    };
    if (g_rs->mode != RT_MODE) rs_select(RT_MODE);
    rs_set_texture(0, (IDirect3DBaseTexture9 *)t->tex);
    d3dvbuf *b = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;                   /* retail: an uninitialized local, read only after a successful lock */
    if (!d3dvbuf_put(b, q, 12, &start)) return 0;
    return (uint32_t)IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLELIST, start, 4);
}
