/* rtitle.c — the title screen's draw. See rtitle.h. x87: retail's operand order. */
#include <stdio.h>
#include <string.h>
#include "rtitle.h"
#include "fild.h"
#include "rsprite.h"
#include "rstate.h"
#include "rxform.h"
#include "rdevice.h"
#include "rfont.h"
#include "rmenu.h"
#include "pacer.h"
#include "gmath.h"
#include "d3dbuf.h"
#include "gobj.h"
#include "gwndzzz.h"

#ifndef DE_GAME_YSF   /* Felghana: only the functions with a YSF_ address so far */
#define DEV (g_rd->dev)

static rtitle_fx s_fx;
static IDirect3DBaseTexture9 *s_rank_tex;
static uint32_t s_records[6], s_records_cata[6], s_rank_init;
static rtlvert1 s_rank_quad[4];
rtitle_refs g_title = { &s_fx, &s_rank_tex, s_records, s_records_cata, s_rank_quad, &s_rank_init, title_extra };
static rtlvert1 s_extra_quad[4];
static uint32_t s_extra_init;
static uint8_t s_difficulty, s_story;
static int32_t s_cata;
static IDirect3DBaseTexture9 *s_bar_tex;
rtitle_extra_refs g_title_extra = { s_extra_quad, &s_extra_init, &s_difficulty, &s_story, &s_cata, &s_bar_tex };
/* the port has no Steam: its leaderboard object (g_gwndzzz.lb) stays 0, so these never run */
static void no_lb_request(void *lb, int32_t board, int32_t start) { (void)lb; (void)board; (void)start; }
/* the full-screen quad both title panels start from (left edge alpha 0, u 0.07), built field by field: as a 112-byte table
 * its last vertex would repeat an unrelated full-screen quad of retail's .data byte for byte (src/retail_data.h's rule) */
static void title_quad_init(rtlvert1 *q)
{
    for (int i = 0; i < 4; i++) {
        q[i].x = i < 2 ? 0.5f : 639.5f;
        q[i].y = (i & 1) ? 479.5f : -0.5f;
        q[i].z = 0.0f;
        q[i].rhw = 1.0f;
        q[i].diffuse = i < 2 ? 0xffffffu : 0xffffffffu;
        q[i].u = i < 2 ? 0.07000000029802322f : 1.0f;
        q[i].v = (i & 1) ? 1.0f : 0.0f;
    }
}
static const char *no_persona(uint32_t lo, uint32_t hi) { (void)lo; (void)hi; return ""; }
rtitle_extra_calls g_title_extra_calls = { no_lb_request, no_persona };
const char *const title_stage_names[18] = { "Boss Rush", "Demi-Galba", "Geis", "Zonplas", "Ud-Meiyu", "Gaposdhala", "Piana-Pius",
    "Noodollon", "Orjugan", "Lanaluna", "Gaposasura", "Kishcarin", "Deadollon", "Piana-Pullus", "Galba-Roa", "Ernst", "Napishtim",
    "Majunun" };
const int32_t title_diff_x[3] = { 126, 232, 314 };
const char *const title_diff_names[3] = { "Normal", "Hard", "Nightmare" };

#endif
/* FUN_004459a0 / YSF_0042bfd0 (ECX, EAX): milliseconds as "h:mm:ss:mmm" (hours at most 9999); 0 as a dashed placeholder in the bitmap
 * font's markup */
void fmt_time(char *buf, uint32_t ms)
{
    if (!ms) {
        memcpy(buf, "-#>3-#>1:#>2-#>3-#>1:#>2-#>3-#>3-#>1", 37);
        return;
    }
    uint32_t s = ms / 1000u, msec = ms - s * 1000u, m = s / 60u, sec = s - m * 60u, h = m / 60u, min = m - h * 60u;
    if (h > 9999u) h = 9999u;
    sprintf(buf, "%d:%02d:%02d:%03d", (int)h, (int)min, (int)sec, (int)msec);
}
#ifndef DE_GAME_YSF

/* FUN_004a0590: the ranking — a full-screen gradient quad (a function-static quad, initialized on the first
 * call; its right edge's alpha from the fade through the float bits of 1 + fade), "* RANKING *", the three
 * difficulties' record times and the Catastrophe ones, 50 apart, all in that colour */
void title_rank(const void *wnd)
{
    (void)wnd;
    char buf[512];
    rtlvert1 q[4];
    if (!(*g_title.rank_quad_init & 1)) {
        *g_title.rank_quad_init |= 1;
        title_quad_init(g_title.rank_quad);
    }
    memcpy(q, g_title.rank_quad, sizeof q);
    const float f = g_title.fx->rank + 1.0;
    uint32_t b;
    memcpy(&b, &f, 4);
    const uint32_t col = (uint32_t)-(int32_t)(b >> 30) | b << 9 | 0xffffffu;
    q[3].diffuse = col;
    q[2].diffuse = col;
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    IDirect3DBaseTexture9 *tx = *g_title.rank_tex;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
    rf_draw("* RANKING *", 2, 0, 360.0f, 22.0f, col, g_rm_font, NULL, 1, 1.0f);
    int32_t y = 72;
    for (int k = 0; k < 3; k++, y += 50) {
        const float fy = (float)y;
        rf_draw(title_diff_names[k], 2, 0, 252.0f, fy, col, g_rm_font, NULL, 1, 1.0f);
        fmt_time(buf, g_title.records[2 * k]);
        rf_draw(buf, 2, 0, 492.0f, fy, col, g_rm_font, NULL, 1, 1.0f);
    }
    y = 222;
    for (int k = 0; k < 3; k++, y += 50) {
        sprintf(buf, "%s (Catastrophe)", title_diff_names[k]);
        const float fy = (float)y;
        rf_draw(buf, 2, 0, 252.0f, fy, col, g_rm_font, NULL, 1, 1.0f);
        fmt_time(buf, g_title.records_cata[2 * k]);
        rf_draw(buf, 2, 0, 492.0f, fy, col, g_rm_font, NULL, 1, 1.0f);
    }
}

#else
#define DEV (g_rd->dev)
rtitle_refs g_title;
rtitle_extra_refs g_title_extra;
#endif
/* a texture size's power of two (the size's lowest set bit doubled until it reaches the size) */
static uint32_t pow2_up(uint32_t v)
{
    uint32_t p = v & (0u - v);
    while (p < v) p += p;
    return p;
}

/* FUN_00498a20 / YSF_004c0b10: the title — on a wide screen the window's side channels (+0x160, +0x20C) and the picture fitted
 * to the 4:3 area (else over the whole backbuffer, half-pixel offset); the window's texture +0x2C4 at its size
 * (640×480, or 1024×768 when +0x2C8 is 1 and the screen is 4:3) in its power-of-two texture; then the two
 * overlays' fades step toward their flags by 0.05 × the pacer's step, each drawn while not 0 */
void title_draw(void *rec, const void *wnd)
{
    (void)rec;
    const uint8_t *w = wnd;
    if (rs_aspect_x(0) != 1.0) {
        rs_channel_draw((rchannel *)(w + 0x160));
        rs_channel_draw((rchannel *)(w + 0x20c));
    }
    float x0 = -0.5f;
    float x1 = fild_u32(g_rd->pp.BackBufferWidth) - 0.5;
    const float y1 = fild_u32(g_rd->pp.BackBufferHeight) - 0.5;
    if (rs_aspect_x(0) != 1.0) {
        x0 = rs_fit_x(0.0, 2, 0) - 0.5;
        x1 = rs_fit_x(640.0, 2, 0) - 0.5;
    }
    int32_t tw = 640, th = 480;
    if (*(const int32_t *)(w + 0x2c8) == 1) {
        tw = 1024;
        th = 768;
    }
    if (rs_aspect_x(0) != 1.0) {
        tw = 640;
        th = 480;
    }
    const float u = (double)tw / (double)pow2_up((uint32_t)tw);
    const float v = (double)th / (double)pow2_up((uint32_t)th);
    const rtlvert1 q[4] = {
        { x0, -0.5f, 0.0f, 1.0f, 0xffffffffu, 0.0f, 0.0f },
        { x0, y1, 0.0f, 1.0f, 0xffffffffu, 0.0f, v },
        { x1, -0.5f, 0.0f, 1.0f, 0xffffffffu, u, 0.0f },
        { x1, y1, 0.0f, 1.0f, 0xffffffffu, u, v } };
    rs_upload_camera();
    if (g_rs->mode != 1) rs_select(1);
    IDirect3DBaseTexture9 *tx = *(IDirect3DBaseTexture9 *const *)(w + 0x2c4);
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
    rtitle_fx *fx = g_title.fx;
    float t = fx->extra_on ? 1.0f : 0.0f;
    float step = g_pacer_cfg->step * 0.05000000074505806;
    approach(&fx->extra, t, step);
    t = fx->rank_on ? 1.0f : 0.0f;
    step = g_pacer_cfg->step * 0.05000000074505806;
    approach(&fx->rank, t, step);
    if (0.0 != fx->extra) g_title.extra(wnd);
    if (0.0 != fx->rank) title_rank(wnd);
}

/* the smallest power of two >= v that is a multiple of v's lowest set bit (0 for 0) */
static uint32_t pow2_from(uint32_t v)
{
    uint32_t p = v & -v;
    while (p < v) p += p;
    return p;
}

/* FUN_00499010 / YSF_004c1420: the load window's preview — the selected save's picture across the whole backbuffer width, between
 * the 2:1 area's y of 0 and of 320 (0x4d7850, centred), uv up to its size in its power-of-two texture; render mode
 * 1, VB 5, one pre-transformed strip */
void title_preview_draw(void *rec, const rtitle_load *l)
{
    (void)rec;
#ifdef DE_GAME_YSF   /* the whole back buffer; off 4:3 the 4:3 area */
    const float H = fild_u32(g_rd->pp.BackBufferHeight);
    const long double sy = (long double)H / x87_rt(480.0L);
    float x0 = -0.5f, y0 = (float)(sy * x87_rt(0.0L) * 0.5 - 0.5);
    float W = (float)((long double)fild_u32(g_rd->pp.BackBufferWidth) / x87_rt(640.0L) * x87_rt(640.0L) - 0.5);
    float y1 = (float)(x87_rt(480.0L) * sy + y0);
    if (rs_aspect_x(0) != 1.0) {
        x0 = rs_fit_x(0.0, 2, 0);
        y0 = 0.0f;
        W = rs_fit_x(640.0, 2, 0);
        y1 = H;
    }
#else
    const float W = (uint32_t)g_rd->pp.BackBufferWidth;
#endif
    const float u = (double)(int32_t)l->w / (double)pow2_from(l->w);
    const float v = (double)(int32_t)l->h / (double)pow2_from(l->h);
#ifndef DE_GAME_YSF
    const float y0 = rs_fit_wide_y(0.0, 2, 0);
    const float y1 = rs_fit_wide_y(320.0, 2, 0);
    const float x0 = 0.0f;
#endif
    rtlvert1 q[4] = {
        { x0, y0, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
        { x0, y1, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, v },
        { W, y0, 0.0f, 1.0f, 0xFFFFFFFFu, u, 0.0f },
        { W, y1, 0.0f, 1.0f, 0xFFFFFFFFu, u, v },
    };
    if (g_rs->mode != 1) rs_select(1);
    IDirect3DBaseTexture9 *t = l->pic->tex;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)t) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)t;
        IDirect3DDevice9_SetTexture(g_rd->dev, 0, t);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(g_rd->dev, D3DPT_TRIANGLESTRIP, start, 2);
}

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* FUN_0049ee00 / YSF_004e0ad0: milliseconds as "h:mm:ss:mmm" (hours at most 9999), without the hours under an hour ("mm:ss:mmm"); 0 as
 * the bitmap font's dashed placeholder (the same 37 bytes as fmt_time's) */
void ta_fmt_time(char *buf, uint32_t ms)
{
    if (!ms) {
        memcpy(buf, "-#>3-#>1:#>2-#>3-#>1:#>2-#>3-#>3-#>1", 37);
        return;
    }
    const uint32_t s = ms / 1000u, msec = ms - s * 1000u, sec = s % 60u, m = s / 60u, min = m % 60u;
    uint32_t h = m / 60u;
    if (h > 9999u) h = 9999u;
    else if (!h) {
        sprintf(buf, "%02d:%02d:%03d", (int)min, (int)sec, (int)msec);
        return;
    }
    sprintf(buf, "%d:%02d:%02d:%03d", (int)h, (int)min, (int)sec, (int)msec);
}

#ifndef DE_GAME_YSF
/* the menus' bitmap font at (x, y), anchor (2, 0), screen-scaled, scale 1 (0x40c330 is this with a size pointer) */
static void text(const char *str, float x, float y, uint32_t col) { rf_draw(str, 2, 0, x, y, col, g_rm_font, NULL, 1, 1.0f); }

/* a header line centred on x 426: x = 426.0 − width × 0.5 (doubles), y 22 */
static void header(const char *str, uint32_t col)
{
    float sz[2];
    rf_measure(str, g_rm_font, sz);
    text(str, xf32(426.0L - (long double)sz[0] * 0.5L), 22.0f, col);
}

/* the leaderboard's mode and difficulty words: "Standard" / "Catastrophe"; "Normal" / "Hard" / "Nightmare" / "Unknown" */
static void mode_words(char *mode, char *diff)
{
    strcpy(mode, *g_title_extra.catastrophe > 0 ? "Catastrophe" : "Standard");
    const uint8_t d = *g_title_extra.difficulty;
    strcpy(diff, d == 0 ? "Normal" : d == 1 ? "Hard" : d == 2 ? "Nightmare" : "Unknown");
}

/* a downloaded leaderboard (level 2, the board downloaded, entries): the column heads, this page's rows (rank, the
 * user's Steam name, the time right-aligned on 584), then (more than 15 entries) previous / next, the board's kind,
 * Cancel — 20 apart from y 72; the cursor's row yellow */
static void lb_rows(const gwndzzz *w, const gleaderboard *lb, int32_t row, uint32_t white, uint32_t yellow)
{
    char num[32], name[64], line[260];   /* (retail: name 256: only short words land there) */
    float sz[2];
    int32_t n = lb->total;
    if (w->board) n = lb->got;
    int32_t rows = n - 15 * w->page;
    if (rows >= 15) rows = 15;
    const int32_t first = w->board ? 15 * w->page : 0;
    int32_t prev = -1, next = -1, kind = 0, back = 1;
    if (n > 15) {
        prev = 0;
        next = 1;
        kind = 2;
        back = 3;
    }
    text("Rank", 212.0f, 42.0f, white);
    text("Name", 312.0f, 42.0f, white);
    text("Time", 512.0f, 42.0f, white);
    int32_t y = 72;
    for (int32_t i = 0; i < rows; i++, y += 20) {
        const uint32_t c = row != i ? white : yellow;
        const gleader_entry *e = &(*g_gwndzzz.lb)->entry[first + i];       /* (0x5b955c re-read for each field) */
        sprintf(num, "%d", e->rank);
        const float fy = xf32((long double)y);
        text(num, 212.0f, fy, c);
        text(g_title_extra_calls.persona(e->id[0], e->id[1]), 312.0f, fy, c);
        ta_fmt_time(num, (*g_gwndzzz.lb)->entry[first + i].score);
        rf_measure(num, g_rm_font, sz);
        text(num, xf32(584.0L - (long double)sz[0]), fy, c);
    }
    if (prev > -1) {
        strcpy(name, w->page ? "Previous Page" : "Last Page");
        text(name, 212.0f, xf32((long double)(20 * (rows + prev) + 72)), row != rows + prev ? white : yellow);
    }
    if (next > -1) {
        const uint32_t c = row != next + rows ? white : yellow;
        strcpy(name, 15 * (w->page + 1) < n - 1 ? "Next Page" : "First Page");
        text(name, 212.0f, xf32((long double)(20 * (next + rows) + 72)), c);
    }
    const uint32_t ck = row != kind + rows ? white : yellow;
    const int32_t b = w->board;
    strcpy(num, "Display Mode");
    strcpy(name, b == 0 ? "Global" : b == 1 ? "Self" : b == 2 ? "Friends" : "Unknown");
    sprintf(line, "%s: %s", num, name);
    text(line, 212.0f, xf32((long double)(20 * (kind + rows) + 72)), ck);
    text("Cancel", 212.0f, xf32((long double)(20 * (rows + back) + 72)), row != rows + back ? white : yellow);
}

/* FUN_0049f300: the time attack's overlay — a full-screen gradient quad (a function-static quad, initialized on the first
 * call; its right edge's alpha from the fade through the float bits of 1 + fade, like the ranking's), then by GoWndZzz's
 * level (its window: the pool's first live one, 0x55a058; none: the records): the header ("* RANKING *", or the
 * leaderboard's "* mode - stage - difficulty *", or "* Select Leaderboard - mode - difficulty *"), the difficulty names
 * (records / no window; past the title's mode 2 the other difficulties grey), then the records table — 18 stages, each
 * difficulty's time right-aligned on 404 / 504 / 604, the new bests pulsing (the pacer's clock), the cursor's row yellow —
 * or a leaderboard (Steam only), then View Leaderboards (Steam) / Cancel. All in the menus' bitmap font, alpha = the
 * fade's. A leaderboard's error line is followed by Cancel twice (0x40c330, then the shared tail) */
void title_extra(const void *wnd)
{
    (void)wnd;
    const rtitle_extra_refs *g = &g_title_extra;
    gleaderboard *lb = *g_gwndzzz.lb;
    const uint8_t steam = lb != 0;
    char line[352], mode[32], diff[32], stage[256], buf[128];   /* (retail: 256 each) */
    float sz[2];
    if (!(*g->quad_init & 1)) {
        *g->quad_init |= 1;
        title_quad_init(g->quad);
    }
    rtlvert1 q[4];
    memcpy(q, g->quad, sizeof q);
    const float f = xf32((long double)g_title.fx->extra + 1.0L);
    uint32_t bits;
    memcpy(&bits, &f, 4);
    const uint32_t col = bits << 9 | (uint32_t)-(int32_t)(bits >> 30) | 0xffffffu;
    q[2].diffuse = col;
    q[3].diffuse = col;
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    IDirect3DBaseTexture9 *tx = *g_title.rank_tex;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
    const uint32_t a = col & 0xff000000u;
    const uint32_t white = a | 0xffffffu, yellow = a | 0xffff00u, grey = a | 0x586868u;
    const uint32_t p = 255u - ((uint32_t)(g_pacer->last_ms + g_pacer->last_ms) / 3u & 0xffu);
    const uint32_t fresh = ((p << 16 | p) + 0xff00u) | a;
    gwndzzz *w = g_gobj.pool[GP_WNDZZZ].live[0];                                /* 0x55a058 */
    const int32_t row = w ? w->row : -1;
    /* the header */
    if (steam && w && w->level == 2) {
        if (w->fetched <= 0 && (lb->handle[0] | lb->handle[1])) {
            const int32_t board = w->board, first = w->page * 15;
            w->fetched = 1;
            g_title_extra_calls.lb_request(*g_gwndzzz.lb, board, first);
        }
        mode_words(mode, diff);
        const int8_t s = *g_gwndzzz.stage;
        if (s == 0 || (s > 0 && s <= 17)) strcpy(stage, title_stage_names[s]);   /* (0x533dd8: the same names) */
        else strcpy(stage, "Unknown");
        if (*g->story) strcpy(stage, "Story Mode");
        sprintf(line, "* %s - %s - %s *", mode, stage, diff);
        header(line, col);
    } else if (w && w->level == 1) {
        mode_words(mode, diff);
        sprintf(line, "* %s - %s - %s *", "Select Leaderboard", mode, diff);
        header(line, col);
    } else {
        sprintf(buf, "* RANKING%s *", *g->catastrophe > 0 ? " - CATASTROPHE" : "");
        header(buf, col);
    }
    /* the difficulty names: no window, or its stages */
    for (int i = 0; i < 3; i++) {
        if (w && w->level) continue;
        uint32_t c = col;
        if (*g_gwndzzz.title_mode >= 2u && *g->difficulty != (uint32_t)i) c = grey;
        text(title_diff_names[i], xf32((long double)(title_diff_x[i] + 212)), 52.0f, c);
    }
    if (steam && w && w->level == 2) {
        if (lb->ready) {
            if (lb->total <= 0) {
                text("No leaderboard entries found.", 212.0f, 72.0f, row ? white : yellow);
                text("Cancel", 212.0f, 92.0f, row != 1 ? white : yellow);
            } else lb_rows(w, lb, row, white, yellow);
        } else {
            const int32_t e = lb->err;
            if (e == 0) text("Loading leaderboard...", 212.0f, 72.0f, white);
            else {
                text(e == 1 ? "Failed to find leaderboard." : e == 3 ? "Failed to download scores." : "Unknown error.", 212.0f, 72.0f,
                     row ? white : yellow);
                text("Cancel", 212.0f, 92.0f, row != 1 ? white : yellow);
            }
            text("Cancel", 212.0f, 92.0f, row != 1 ? white : yellow);
        }
    } else if (!w || w->level < 2) {
        /* the records: 18 stages × the 3 difficulties */
        const ta_record *rec = *g->catastrophe > 0 ? g_gwndzzz.rec_cat : g_gwndzzz.rec;
        int32_t y = 72;
        for (uint32_t r = 0; r < 18u; r++, y += 20) {
            uint32_t rc = col;
            if (*g_gwndzzz.title_mode >= 2u) rc = row != (int32_t)r ? white : yellow;
            const float fy = xf32((long double)y);
            text(title_stage_names[r], 212.0f, fy, rc);
            int32_t x = 404;
            for (int32_t d = 0; d < 3; d++, x += 100) {
                if (w && w->level) continue;
                uint32_t c = rc;
                if (*g_gwndzzz.title_mode >= 2u && *g->difficulty != (uint32_t)d) c = grey;
                const ta_record *t = &rec[r + 18u * (uint32_t)d];
                if (t->fresh) c = fresh;
                ta_fmt_time(buf, t->ms);
                rf_measure(buf, g_rm_font, sz);
                text(buf, xf32((long double)x - sz[0]), fy, c);
            }
        }
    }
    /* the bottom line */
    if (*g_gwndzzz.title_mode < 2u || (w && w->level)) {
        if (!w || w->level != 1) return;
    } else if (steam) {
        text("View Leaderboards", 212.0f, 432.0f, row != 18 ? white : yellow);
        text("Cancel", 212.0f, 452.0f, row != 19 ? white : yellow);
        return;
    }
    text("Cancel", 212.0f, 432.0f, row != 18 ? white : yellow);
}

#endif
/* FUN_0049f0b0 / YSF_004e0630: GoWndZzz's cursor bar — a 16-pixel-wide quad at x 191.5..207.5 beside its row: y from 20 × row + 80 − 0.5
 * (stored as a float), −8 / +16; texture 0x57894c (set before the mode, unlike the overlays), mode 0x24041, screen-scaled,
 * on a wide screen each x through the 4:3 fit */
void wndzzz_draw(void *rec, const void *wnd)
{
    (void)rec;
    const gwndzzz *w = wnd;
    IDirect3DBaseTexture9 *tx = *g_title_extra.bar_tex;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    if (g_rs->mode != 0x24041u) rs_select(0x24041u);
#ifdef DE_GAME_YSF
    const float y0 = xf32((long double)(20 * w->row) + 42.0L - 0.5L);
    const float y1 = xf32((long double)y0 + 16.0L);
#define ZX0 91.5
#define ZX1 107.5
#else
    const float y = xf32((long double)(20 * w->row) + 80.0L - 0.5L);
    const float y1 = xf32((long double)y + 16.0L);
    const float y0 = xf32((long double)y - 8.0L);
#define ZX0 191.5
#define ZX1 207.5
#endif
    rtlvert1 q[4] = {
        { (float)ZX0, y0, 0.0f, 1.0f, 0xffffffffu, 0.0f, 0.0f },
        { (float)ZX0, y1, 0.0f, 1.0f, 0xffffffffu, 0.0f, 1.0f },
        { (float)ZX1, y0, 0.0f, 1.0f, 0xffffffffu, 1.0f, 0.0f },
        { (float)ZX1, y1, 0.0f, 1.0f, 0xffffffffu, 1.0f, 1.0f } };
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (rs_aspect_x(0) != 1.0) {
        q[0].x = rs_fit_x(ZX0, 2, 0);
        q[1].x = rs_fit_x(ZX0, 2, 0);
        q[2].x = rs_fit_x(ZX1, 2, 0);
        q[3].x = rs_fit_x(ZX1, 2, 0);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}
