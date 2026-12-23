/* rdialog.c — GoWndDialog's draw. See rdialog.h. x87: retail's operand order; long double where retail keeps a
 * value on the x87 stack, f32() where it stores a float (fstp dword) and later reloads it. Flag tests: the
 * `fcomp 1.0; fnstsw; test ah, 44h; jnp skip` after 0x4d7110 skips only on equal: `!= 1.0` (unordered fits). */
#include <math.h>
#include <string.h>
#include "rdialog.h"
#include "rstate.h"
#include "rsprite.h"
#include "rtext.h"
#include "rfx.h"
#include "rhud.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "retail_data.h"

/* .data 0x5687d0 (the port's copy; rhost checks it against retail's at startup) */
RETAIL_GLOBAL(0x5687d0, rtlvert, dialog_cue_tmpl0, [4]) = {
    { 573.5f, 465.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0, 0.875f, 0.73828125f },
    { 573.5f, 444.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0, 0.875f, 0.65625f },
    { 596.5f, 465.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0, 0.96484375f, 0.73828125f },
    { 596.5f, 444.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0, 0.96484375f, 0.65625f },
};
rtlvert *g_dialog_cue_tmpl = dialog_cue_tmpl0;

RETAIL_GLOBAL(0x533a08, const uint16_t, dialog_frame_idx, [54]) = {
    1, 0, 4, 1, 4, 5, 2, 1, 5, 2, 5, 6, 3, 2, 6, 3, 6, 7,
    5, 4, 8, 5, 8, 9, 6, 5, 9, 6, 9, 10, 7, 6, 10, 7, 10, 11,
    9, 8, 12, 9, 12, 13, 10, 9, 13, 10, 13, 14, 11, 10, 14, 11, 14, 15,
};

#define DEV (g_rd->dev)

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* FUN_0049dde0 / YSF_004ddb20: the advance cue — a 23×21 strip at (x, y) from the template 0x5687d0 (facewin0.dds), VB 6; t × 12
 * below 255 is its alpha (else `color`'s), the specular a pulse 0xFF'q'q'k>>4, k the triangle wave of t × 6 over
 * 0..256, q = k / 3. `fit`: x by the 4:3 fit (mode 2) where the aspect factor is not 1 (0x49def9 / 0x49df0d). */
void dialog_cue_draw(int32_t t, uint32_t color, float x, float y, uint8_t fit)
{
    set_tex0(g_imgtex[IMGTEX_FACEWIN]);
    uint32_t k = (uint32_t)t * 12u;
    uint32_t diffuse = color;
    if (k < 0xFFu) diffuse = (color & 0xFFFFFFu) + (k << 24);            /* 0x49de26 jnb: unsigned */
    k = (k >> 1) & 0x1FFu;
    if (k >= 0x100u) k = 0x200u - k;
    const uint32_t q = k / 3u;
    const uint32_t spec = ((((q | 0xFFFFFF00u) << 8) | (q & 0xFFu)) << 8) | ((k >> 4) & 0xFFu);
    rtlvert v[4];
    memcpy(v, g_dialog_cue_tmpl, sizeof v);
    v[0].x = x;
    v[0].y = y;
    v[1].x = x;
    const float y1 = f32((long double)y + 21.0);                           /* var_8C */
    v[1].y = y1;
    const float x1 = f32((long double)x + 23.0);                           /* var_8C again */
    v[2].x = x1;
    v[3].x = x1;
    v[2].y = y;
    v[3].y = y1;
    rs_screen_scale(4, &v[0].x, sizeof *v);
    if (rs_aspect_x(0) != 1.0 && fit) {
        v[0].x = x;                                                       /* 0x49df1c: the unscaled x back */
        v[1].x = x;
        v[2].x = x1;
        v[3].x = x1;
        v[0].x = (float)rs_fit_x(x, 2, 0);
        v[1].x = (float)rs_fit_x(v[1].x, 2, 0);
        v[2].x = (float)rs_fit_x(v[2].x, 2, 0);
        v[3].x = (float)rs_fit_x(v[3].x, 2, 0);
    }
    d3dvbuf *vb = rs_bind_vb_tl_ds_t1();
    for (int i = 0; i < 4; i++) {
        v[i].diffuse = diffuse;
        v[i].specular = spec;
    }
    uint32_t start = 0;   /* retail's slot var_84 is stale stack (only a failed lock that maps leaves it) */
    void *p = d3dvbuf_lock_ring(vb, 4, &start, 32 * vb->pos, 0x80);
    if (!p) return;
    memcpy(p, v, 0x80);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* a 4-vertex strip (x0, y0) (x0, y1) (x1, y0) (x1, y1), uv the unit square, into v[0..3] (z, rhw, colour kept),
 * scaled, x fitted (mode 2) where the aspect factor is not 1. Retail inlines it twice (0x49adb2..0x49aed6 the icon,
 * 0x49b1cc..0x49b2e4 the cursor; the fit reloads x0 / x1 from their float slots). */
static void strip4(rtlvert1 *v, float x0, float y0, float x1, float y1)
{
    v[0].x = x0; v[0].y = y0; v[0].u = 0.0f; v[0].v = 0.0f;
    v[1].x = x0; v[1].y = y1; v[1].u = 0.0f; v[1].v = 1.0f;
    v[2].x = x1; v[2].y = y0; v[2].u = 1.0f; v[2].v = 0.0f;
    v[3].x = x1; v[3].y = y1; v[3].u = 1.0f; v[3].v = 1.0f;
    rs_screen_scale(4, &v[0].x, sizeof *v);
    if (rs_aspect_x(0) != 1.0) {                                         /* 0x49ae52 / 0x49b260 */
        v[0].x = (float)rs_fit_x(x0, 2, 0);
        v[1].x = (float)rs_fit_x(x0, 2, 0);
        v[2].x = (float)rs_fit_x(x1, 2, 0);
        v[3].x = (float)rs_fit_x(x1, 2, 0);
    }
}

/* FUN_0049a9f0 / YSF_004c29e0: render mode 0x24041, VB 5, every vertex coloured (fade's float-bits alpha | focus ? white : 0x7F7F7F).
 * The text origin (x − 0.5, y − 0.5); the frame's columns left − 32, left, left + w, left + w + 32 with left the origin
 * less floor(w / 2), rows top − 48, top, top + h, top + h + 16; u 0, 1/8, 7/8, 1, v 0, 3/8, 7/8, 1; unless frameless,
 * dialog0.dds through IB 0. An icon (not −1): the origin moves to `left`; a 32² icon 12 right of it, centred in h
 * (not 255); the cue (focus, cue_t) 24 left of the right edge, 28 below line 0. Each non-empty line through its text
 * object (0x4dfcd0, 0x4e0720 anchor 2 / 0, scale 1, shadow its alpha), line 0 only until revealed; a choice
 * (no_select 0, revealed, input, line ≠ 0, ≠ sel) in 0x586868 (focus: 0xB0D0D0). Then, choosing, the cursor: render
 * mode 0x40C1, cursor_w wide centred on the text origin, 20 high at the selected line. */
void dialog_draw(drawrec *r, rdialog *w)
{
    (void)r;
    static const float us[4] = { 0.0f, 0.125f, 0.875f, 1.0f };           /* fldz, flt_52D670, flt_52D5E8, fld1 */
    static const float vs[4] = { 0.0f, 0.375f, 0.875f, 1.0f };           /* fldz, flt_52EACC, flt_52D5E8, fld1 */
    if (g_rs->mode != 0x24041u) rs_select(0x24041u);
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    const uint32_t col = (rs_alpha_factor(w->fade) & 0xFF000000u) | (w->focus ? 0xFFFFFFu : 0x7F7F7Fu);
    rtlvert1 v[16];
    for (int i = 0; i < 16; i++) {
        v[i].diffuse = col;
        v[i].z = 0.0f;
        v[i].rhw = 1.0f;
    }
    const float ox = f32((long double)w->x - 0.5);                       /* var_23C */
    const float oy = f32((long double)w->y - 0.5);                       /* var_220 */
    float half = f32(0.5 * (long double)w->w);                           /* var_240 */
    half = f32(floor(half));
    float xs[4], ys[4];                                                  /* var_21C.., var_234.. */
    const long double left = (long double)ox - half;                    /* 0x49aae5 */
    xs[0] = f32(left - 32.0);
    xs[1] = f32(left);
    const long double right = left + w->w;
    xs[2] = f32(right);
    xs[3] = f32(32.0 + right);                                           /* 0x49ab09 faddp */
    ys[0] = f32((long double)oy - 48.0);                                 /* 0x49ab19 fsubr */
    ys[1] = oy;
    const long double bottom = (long double)oy + w->h;
    ys[2] = f32(bottom);
    ys[3] = f32(bottom + 16.0);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            rtlvert1 *q = &v[4 * i + j];
            q->x = xs[j];
            q->y = ys[i];
            q->u = us[j];
            q->v = vs[i];
        }
    rs_screen_scale(16, &v[0].x, sizeof *v);
    /* retail's slot var_240 (the index lock's start): the floored half, 0 after the fit loop's row counter */
    uint32_t s240 = fbits(half);
    if (rs_aspect_x(0) != 1.0) {                                         /* 0x49ac1a */
        rtlvert1 *q = v;
        for (s240 = 4; s240 != 0; s240--)
            for (uint32_t j = 0; j < 4; j++, q++) q->x = (float)rs_fit_x(xs[j], 2, 0);
    }
    if (!w->frameless) {
        set_tex0(g_imgtex[IMGTEX_DIALOG]);
        uint32_t vstart = (uint32_t)(uintptr_t)vb;                       /* var_238 held the VB (0x49aa2e) */
        void *p = d3dvbuf_lock_ring(vb, 16, &vstart, 28 * vb->pos, 0x1c0);
        if (p) {
            memcpy(p, v, 0x1c0);
            d3dvbuf_unlock(vb);
            d3dibuf *ib = rs_set_indices_0();
            uint32_t istart = s240;
            p = d3dibuf_lock_ring(ib, 54, &istart, 2 * ib->pos, 0x6c);
            if (p) {
                memcpy(p, dialog_frame_idx, 0x6c);
                d3dibuf_unlock(ib);
                IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)vstart, 0, 16, istart, 18);
            }
        }
    }
    float ox2 = ox;                                                      /* var_240: the text origin x (0x49ad50) */
    if (w->icon != -1) {
        ox2 = xs[1];                                                     /* 0x49ad61 */
        const float ix0 = f32((long double)xs[1] + 12.0);               /* var_238 */
        const float ix1 = f32((long double)ix0 + 32.0);                 /* var_23C: fadd st(1), st */
        const float iy0 = f32(((long double)w->h - 32.0) * 0.5 + oy);   /* var_234 */
        const float iy1 = f32(32.0 + (long double)iy0);                 /* var_234: faddp st(2), st */
        if (w->icon != 0xff) {
            strip4(v, ix0, iy0, ix1, iy1);
            set_tex0(g_hud.icons[w->icon]);
            uint32_t start = fbits(iy1);                                 /* var_234's prior content */
            void *p = d3dvbuf_lock_ring(vb, 4, &start, 28 * vb->pos, 0x70);
            if (p) {
                memcpy(p, v, 0x70);
                d3dvbuf_unlock(vb);
                IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
            }
        }
        if (w->focus) {
            const int32_t t = w->cue_t;
            if (t) {
                const float cy = f32((((long double)w->line[0].y + oy) + 20.0) + 8.0);
                const float cx = f32((long double)xs[2] - 24.0);
                dialog_cue_draw(t, col, cx, cy, 0);
            }
        }
    }
    rtextline line;
    memset(&line, 0, sizeof line);
    line.reveal = w->reveal;
    line.color = 0xFFFFFFFFu;
    line.clear = w->clear;
    line.gap = 8;
    line.fonts = g_rs_channel_fonts;
    line.nfonts = 2;
    line.cache = 1;
    uint32_t i = 0;                                                      /* var_238 */
    for (;;) {
        rdialog_line *e = &w->line[i];
        if (e->str[0]) {
            uint32_t c = col;
            if (w->no_select == 0 && w->revealed && w->input && i != 0 && i != (uint32_t)w->sel)
                c = (w->focus ? 0xB0D0D0u : 0x586868u) | (col & 0xFF000000u);   /* 0x49b06b: 0x586868 + 0x586868 */
            line.str = e->str;
            rt_layout(&w->text[i], &line);
            const float scale[2] = { 1.0f, 1.0f };                       /* flt_537380, flt_537384 */
            float pos[2];
            pos[0] = (long double)e->x + ox2;
            pos[1] = (long double)e->y + oy;
            rt_draw(&w->text[i], pos, &line, scale, c, c & 0xFF000000u, 2, 0);
        }
        if (!w->revealed) break;
        i++;
        w->clear = 0;
        line.reveal = 0x7FFF0000u;
        if (i >= RDIALOG_LINES) break;
    }
    if (w->no_select != 0 || !w->revealed || !w->input) return;
    d3dvbuf *vb2 = rs_bind_vb_tl_d_t1();
    const int32_t sel = w->sel;
    const float kx0 = f32((long double)ox2 - w->cursor_w * 0.5);        /* var_240: fsubp */
    const float kx1 = f32((long double)w->cursor_w + kx0);              /* var_23C: faddp st(2), st */
    const float ky0 = f32((long double)w->line[sel].y + oy);            /* var_234 */
    const float ky1 = f32(20.0 + (long double)ky0);                     /* var_234: fld 20; fadd st, st(1) */
    strip4(v, kx0, ky0, kx1, ky1);
    set_tex0(g_imgtex[IMGTEX_CURSOR]);
    if (g_rs->mode != 0x40c1u) rs_select(0x40c1u);
    uint32_t start = i;                              /* var_238's prior content (a failed lock that maps leaves it): i */
    void *p = d3dvbuf_lock_ring(vb2, 4, &start, 28 * vb2->pos, 0x70);
    if (!p) return;
    memcpy(p, v, 0x70);
    d3dvbuf_unlock(vb2);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}
