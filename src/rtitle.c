/* rtitle.c — the title screen's draw. See rtitle.h. x87: retail's operand order. */
#include <stdio.h>
#include <string.h>
#include "rtitle.h"
#include "rsprite.h"
#include "rstate.h"
#include "rxform.h"
#include "rdevice.h"
#include "rfont.h"
#include "rmenu.h"
#include "pacer.h"
#include "gmath.h"
#include "d3dbuf.h"

#define DEV (g_rd->dev)

static rtitle_fx s_fx;
static IDirect3DBaseTexture9 *s_rank_tex;
static uint32_t s_records[6], s_records_cata[6], s_rank_init;
static rtlvert1 s_rank_quad[4];
/* PORT-DEBT(title-extra, stub, 0x49f300): the title's second overlay (4.7 KB) is not ported; the port draws
 * nothing for it (rhost runs retail's through a call gate) */
static void no_extra(const void *wnd) { (void)wnd; }
rtitle_refs g_title = { &s_fx, &s_rank_tex, s_records, s_records_cata, s_rank_quad, &s_rank_init, no_extra };
const char *const title_diff_names[3] = { "Normal", "Hard", "Nightmare" };

/* FUN_004459a0: milliseconds as "h:mm:ss:mmm" (hours at most 9999); 0 as a dashed placeholder in the bitmap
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
        static const rtlvert1 init[4] = {
            { 0.5f, -0.5f, 0.0f, 1.0f, 0xffffffu, 0.07000000029802322f, 0.0f },
            { 0.5f, 479.5f, 0.0f, 1.0f, 0xffffffu, 0.07000000029802322f, 1.0f },
            { 639.5f, -0.5f, 0.0f, 1.0f, 0xffffffffu, 1.0f, 0.0f },
            { 639.5f, 479.5f, 0.0f, 1.0f, 0xffffffffu, 1.0f, 1.0f } };
        memcpy(g_title.rank_quad, init, sizeof init);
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

/* a texture size's power of two (the size's lowest set bit doubled until it reaches the size) */
static uint32_t pow2_up(uint32_t v)
{
    uint32_t p = v & (0u - v);
    while (p < v) p += p;
    return p;
}

/* FUN_00498a20: the title — on a wide screen the window's side channels (+0x160, +0x20C) and the picture fitted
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
    float x1 = (double)(uint32_t)g_rd->pp.BackBufferWidth - 0.5;
    const float y1 = (double)(uint32_t)g_rd->pp.BackBufferHeight - 0.5;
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

/* FUN_00499010: the load window's preview — the selected save's picture across the whole backbuffer width, between
 * the 2:1 area's y of 0 and of 320 (0x4d7850, centred), uv up to its size in its power-of-two texture; render mode
 * 1, VB 5, one pre-transformed strip */
void title_preview_draw(void *rec, const rtitle_load *l)
{
    (void)rec;
    const float W = (uint32_t)g_rd->pp.BackBufferWidth;
    const float u = (double)(int32_t)l->w / (double)pow2_from(l->w);
    const float v = (double)(int32_t)l->h / (double)pow2_from(l->h);
    const float y0 = rs_fit_wide_y(0.0, 2, 0);
    const float y1 = rs_fit_wide_y(320.0, 2, 0);
    rtlvert1 q[4] = {
        { 0.0f, y0, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
        { 0.0f, y1, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, v },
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
