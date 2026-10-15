/* rtext.c — the text renderer. See rtext.h. x87: retail runs these under the in-game 24-bit
 * precision control (quirk #5); every operation below keeps retail's operand order (from the asm:
 * the decompiler drops the fits' st0 returns). */
#include <math.h>
#include "rtext.h"
#include "rsprite.h"
#include "rstate.h"
#include "rdevice.h"
#include "d3dbuf.h"

static rtext s_rtext_channel;
rtext *g_rtext_channel = &s_rtext_channel;

#define DEV (g_rd->dev)
#define RT_MODE 0x4041u                   /* the text's render mode (rs_select) */

/* FUN_004d93c0: virtual 640×480 positions → backbuffer pixel centres, floor((v + 0.5) · s) − 0.5,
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

/* FUN_004e0720 (thiscall): the laid-out text (0x4dfcd0 left it in the texture's top-left w × h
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
