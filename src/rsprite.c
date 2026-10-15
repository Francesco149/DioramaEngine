/* rsprite.c — the 2D screen channels. See rsprite.h. x87: retail runs these under the in-game
 * 24-bit precision control (quirk #5); every operation below keeps retail's operand order (from
 * the asm: the decompiler reassociates some sums). */
#include <string.h>
#include "rsprite.h"
#include "rstate.h"
#include "rdevice.h"
#include "d3dbuf.h"

static rscreen s_rscreen = { 1.0f, 1.0f, 1.0f, 1.0f };
static uint8_t s_rscreen_on;
rscreen *g_rscreen = &s_rscreen;
uint8_t *g_rscreen_on = &s_rscreen_on;

static void no_glyphs(void *textobj)
{
    /* PORT-DEBT(text-glyphs, stub, 0x4dfcd0): the glyph cache (GDI outlines into the text
     * texture) is not ported — rhost gates retail's */
    (void)textobj;
}
static uint32_t no_text(const float pos[2], void *textobj, const float scale[2], uint32_t color, uint32_t shadow,
                        int32_t anchor_x, int32_t anchor_y)
{
    /* PORT-DEBT(text-quads, stub, 0x4e0720): the text line's quads (and their drop shadow) are not
     * ported — rhost gates retail's */
    (void)pos; (void)textobj; (void)scale; (void)color; (void)shadow; (void)anchor_x; (void)anchor_y;
    return 0;
}
rsprite_calls g_rsprite_calls = { no_glyphs, no_text };

#define DEV (g_rd->dev)

/* __ftol2_sse: truncation toward zero (0x80000000 out of range, as the x87 store) */
static int32_t ftol(double d) { return (int32_t)d; }
static int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }

/* FUN_004d9460: virtual 640×480 positions → backbuffer pixels, the x, y of n vertices `stride`
 * bytes apart (only when the backbuffer is not 640×480). n is unsigned to retail. */
void rs_screen_scale(int32_t n, float *xy, int32_t stride)
{
    if (!*g_rscreen_on) return;
    for (uint32_t i = 0; i < (uint32_t)n; i++, xy = (float *)((uint8_t *)xy + stride)) {
        xy[0] = xy[0] * g_rscreen->sx;
        xy[1] = g_rscreen->sy * xy[1];
    }
}

/* FUN_004d7110 / FUN_004d7130 */
double rs_aspect_x(uint8_t wide) { return wide ? g_rd->cfg.aspect[2] : g_rd->cfg.aspect[0]; }
double rs_aspect_y(uint8_t wide) { return wide ? g_rd->cfg.aspect[3] : g_rd->cfg.aspect[1]; }

/* FUN_004d71e0: a virtual coordinate on `axis` → backbuffer pixels, fitted to the 4:3 content area
 * (`cover`: the area covering the backbuffer). Unchanged with StretchAspect, or when the axis's
 * aspect factor is 1 (and not `cover`). A fitted result is truncated to whole pixels. */
double rs_fit(double v, int32_t axis, int32_t mode, uint8_t cover)
{
    if (g_rd->cfg.stretch_aspect) return v;
    int32_t W = (int32_t)g_rd->pp.BackBufferWidth, H = (int32_t)g_rd->pp.BackBufferHeight;
    double w = W, h = H;
    double cw = (double)((int32_t)((uint32_t)H * 4u) / 3), ch = h;     /* the content area */
    if (!cover) {
        if ((axis == 1 ? g_rd->cfg.aspect[1] : g_rd->cfg.aspect[0]) == 1.0) return v;
        if (w < cw) { ch = h * (w / cw); cw = w; }                       /* narrower than 4:3: letterbox */
    } else if (w > cw) {
        ch = (double)((int32_t)((uint32_t)W * 3u) / 4); cw = w;           /* wider: fill the width */
    }
    int vert = axis == 2 ? H > W : axis == 3 ? H < W : axis != 0;
    int fitted = (mode >= 1 && mode <= 3) || cover;
    double ref = vert ? 480.0 : 640.0;
    double dst = vert ? (fitted ? ch : h) : (fitted ? cw : w);
    if (dst == ref) {
        if (!vert) {
            if (mode == 3) return (double)add32(ftol(v), W) - cw;
            if (mode == 2) return (w - cw) * 0.5 + (double)ftol(v);
            return v;
        }
        if (mode == 3) return (double)add32(ftol(v), H) - ch;
        if (mode == 2) return (h - ch) * 0.5 + (double)ftol(v);
        return v;
    }
    double s = v / ref * dst;
    if (!vert) {
        if (mode == 3) return ftol((w - cw) + s);
        if (mode == 2) return ftol(s + (w - cw) * 0.5);
        return ftol(s);
    }
    if (mode == 3) return ftol(s + (h - ch));
    if (mode == 2) return ftol(s + (h - ch) * 0.5);
    return ftol(s);
}

/* FUN_004d74d0 / FUN_004d74f0 */
double rs_fit_x(double v, int32_t mode, uint8_t cover) { return rs_fit(v, 0, mode, cover); }
double rs_fit_y(double v, int32_t mode, uint8_t cover) { return rs_fit(v, 1, mode, cover); }

/* FUN_00425500 (thiscall): draw the channel now — a 4-vertex strip from VB 6 under its render mode
 * and texture, or its text line. Returns retail's EAX (DrawPrimitive's result; 0 when the lock
 * fails). Retail fits an anchored channel's y into vertices 0, 1, 2, 3 as y0, y0, y1, y1 — vertices
 * 1 and 2 swapped (quirk #16); x and the unanchored layout are x0/y0, x0/y1, x1/y0, x1/y1. */
uint32_t rs_channel_draw(rchannel *c)
{
    float x0 = c->x - 0.5, y0 = c->y - 0.5;
    float x1 = c->w + c->x - 0.5, y1 = c->h + c->y - 0.5;
    rtlvert q[4] = {
        { x0, y0, 0.0f, 1.0f, c->diffuse, c->specular, c->u0, c->v0 },
        { x0, y1, 0.0f, 1.0f, c->diffuse, c->specular, c->u0, c->v1 },
        { x1, y0, 0.0f, 1.0f, c->diffuse, c->specular, c->u1, c->v0 },
        { x1, y1, 0.0f, 1.0f, c->diffuse, c->specular, c->u1, c->v1 },
    };
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (c->anchor_x == RCH_UNSCALED || c->anchor_y == RCH_UNSCALED) {
        q[0].x = x0; q[0].y = y0; q[1].x = x0; q[1].y = y1;
        q[2].x = x1; q[2].y = y0; q[3].x = x1; q[3].y = y1;
    } else {
        if (c->anchor_x && rs_aspect_x(0) != 1.0) {
            q[0].x = (float)rs_fit_x(x0, c->anchor_x, 0);
            q[1].x = (float)rs_fit_x(x0, c->anchor_x, 0);
            q[2].x = (float)rs_fit_x(x1, c->anchor_x, 0);
            q[3].x = (float)rs_fit_x(x1, c->anchor_x, 0);
        }
        if (c->anchor_y && rs_aspect_y(0) != 1.0) {
            q[0].y = (float)rs_fit_y(y0, c->anchor_y, 0);
            q[1].y = (float)rs_fit_y(y0, c->anchor_y, 0);
            q[2].y = (float)rs_fit_y(y1, c->anchor_y, 0);
            q[3].y = (float)rs_fit_y(y1, c->anchor_y, 0);
        }
    }
    if (c->text) {
        g_rsprite_calls.glyphs(c->textobj);
        const float pos[2] = { c->x - 0.5, c->y - 0.5 }, scale[2] = { 1.0f, 1.0f };
        return g_rsprite_calls.text(pos, c->textobj, scale, 0xFFFFFFFFu, 0xFF000000u, c->anchor_x, c->anchor_y);
    }
    if (g_rs->mode != c->mode) rs_select(c->mode);
    rs_set_texture(0, c->tex);
    d3dvbuf *b = rs_bind_vb_tl_ds_t1();
    uint32_t start;
    memcpy(&start, &c->u1, 4);           /* retail's start slot still holds u1 (only a failed lock that maps leaves it) */
    void *p = d3dvbuf_lock_ring(b, 4, &start, b->pos * sizeof *q, sizeof q);
    if (!p) return 0;
    memcpy(p, q, sizeof q);
    d3dvbuf_unlock(b);
    return (uint32_t)IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}
