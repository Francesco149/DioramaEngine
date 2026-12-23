/* rwndtext.c — GoWndText's draw. See rwndtext.h. x87: the fit's `!= 1.0` skips only on equal (`fcomp; test ah, 44h;
 * jnp`: unordered fits); the text's alpha a truncating fistp of (alpha byte) × text_alpha. */
#include <stdio.h>
#include <string.h>
#include "rwndtext.h"
#include "rdialog.h"
#include "rstate.h"
#include "rsprite.h"
#include "rtext.h"
#include "rfx.h"
#include "rdevice.h"
#include "rterror.h"
#include "d3dbuf.h"
#include "retail_data.h"

#define DEV (g_rd->dev)

/* .data 0x5686f0 / 0x568680 (read only here) */
RETAIL_GLOBAL(0x5686f0, const rtlvert1, wndtext_band_tmpl, [8]) = {
    { -0.5f, 479.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.625f },
    { -0.5f, 339.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.0f, 0.0f },
    { 95.5f, 479.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.375f, 0.625f },
    { 95.5f, 339.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.375f, 0.0f },
    { 479.5f, 479.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.375f, 0.625f },
    { 479.5f, 339.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.375f, 0.0f },
    { 639.5f, 479.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.625f },
    { 639.5f, 339.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 1.0f, 0.0f },
};
RETAIL_GLOBAL(0x568680, const rtlvert1, wndtext_face_tmpl, [4]) = {
#ifdef DE_GAME_YSF
    { 15.5f, 326.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.21875f, 0.21875f },
    { 159.5f, 326.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.78125f, 0.21875f },
    { 15.5f, 470.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.21875f, 0.78125f },
    { 159.5f, 470.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.78125f, 0.78125f },
#else
    { 15.5f, 342.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.21875f, 0.0f },
    { 159.5f, 342.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.78125f, 0.0f },
    { 15.5f, 470.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.21875f, 1.0f },
    { 159.5f, 470.5f, 0.0f, 1.0f, 0xFFFFFFFFu, 0.78125f, 1.0f },
#endif
};
static uint32_t s_dialog_count;
uint32_t *g_dialog_count = &s_dialog_count;

static inline uint32_t fbits(float f) { uint32_t b; memcpy(&b, &f, 4); return b; }

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* the template scaled; where the aspect factor is not 1 each x the template's through the 4:3 fit (mode 2) */
static void place(rtlvert1 *v, const rtlvert1 *tmpl, int32_t n)
{
    memcpy(v, tmpl, sizeof *v * (size_t)n);
    rs_screen_scale(n, &v[0].x, sizeof *v);
    if (rs_aspect_x(0) != 1.0)
        for (int32_t k = 0; k < n; k++) v[k].x = (float)rs_fit_x(tmpl[k].x, 2, 0);
}

#ifdef DE_GAME_YSF
#define THROW_LINE 312
#else
#define THROW_LINE 306
#endif
/* FUN_0049e040 / YSF_004de000: render mode 0x20041; colour c = the fade's float-bits alpha | white. The band: facewin0.dds, VB 5,
 * 8 vertices as a 6-triangle strip. The cue (cue_t, no GoWndDialog up) at (569.5, 439.5), fitted. A face (≠ −1): with an
 * entry (≠ −1) a face change loads archive 154 + face (0x401cd0) and, the first time only, creates the texture from
 * that archive's header (32-bit or A4R4G4B4 by 0x5da31b; a failure throws, line 306; paired archives a second
 * one), an entry change decodes the entry's first frame into it; then the quad (specular off around it). The text:
 * laid out with the channel fonts, gap 8, cached; drawn at x 163.5 beside a face with an entry, else 51.5, y 355.5,
 * alpha (c's alpha × text_alpha, truncated), shadow its alpha, anchor 2 / 0. */
void wndtext_draw(drawrec *r, rwndtext *w)
{
    (void)r;
    const float f1 = (float)(w->fade + 1.0);                             /* var_628 */
    const uint32_t c = rs_alpha_factor(w->fade);
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    set_tex0(g_imgtex[IMGTEX_FACEWIN]);
    rtlvert1 v[8];
    place(v, wndtext_band_tmpl, 8);
    for (int k = 0; k < 8; k++) v[k].diffuse = c;
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = fbits(f1);                                          /* var_628's prior content */
    void *p = d3dvbuf_lock_ring(vb, 8, &start, 28 * vb->pos, 0xe0);
    if (p) {
        memcpy(p, v, 0xe0);
        d3dvbuf_unlock(vb);
        IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 6);
    }
    if (w->cue_t && !*g_dialog_count) dialog_cue_draw(w->cue_t, c, 569.5f, 439.5f, 1);   /* flt_533C04, flt_533C08 */
    uint8_t beside = 0;                                                  /* var_630+3 */
    if (w->face != -1) {
        if (w->expr != -1) {
            beside = 1;
            if (w->face_cur != w->face) {
                w->face_cur = w->face;
                w->expr_cur = -1;
                ani_file *f = ani_get(w->face + WNDTEXT_FACE_ANI);
                if (!w->tex[0].tex) {
                    const uint32_t fmt = *g_ani.tex32 ? D3DFMT_A8R8G8B8 : D3DFMT_A4R4G4B4;
                    const ani_hdr *h = (const ani_hdr *)f->data;
                    const HRESULT hr = anitex_create(&w->tex[0], h->tex_w, h->tex_h, fmt, h->scale);
                    if (hr < 0) {
                        char msg[300];
                        rt_format(msg, sizeof msg, hr, "GoWndText::OnCreate(2)", 0);   /* 0x4c3f70 */
                        rt_throw(THROW_LINE, ".\\object\\go_wndtext.cpp", msg);
                    }
                    h = (const ani_hdr *)f->data;
                    if (h->flags & 1) anitex_create(&w->tex[1], h->tex_w, h->tex_h, fmt, h->scale);
                }
            }
            if (w->expr_cur != w->expr) {
                ani_file *f = ani_get(w->face + WNDTEXT_FACE_ANI);
                w->expr_cur = w->expr;
                const ani_frame *fr = &f->frame[ani_frame_index(f, w->expr, 0, 0)];
                anitex_upload(&w->tex[0], f->pix + fr->data, (const uint32_t *)((const uint8_t *)f->pal + ((uint32_t)fr->pal << 10)), fr);
            }
        }
        place(v, wndtext_face_tmpl, 4);
        for (int k = 0; k < 4; k++) v[k].diffuse = c;
        set_tex0((IDirect3DBaseTexture9 *)w->tex[0].tex);
        const uint32_t spec = g_rs->rs[D3DRS_SPECULARENABLE];
        if (spec) {
            g_rs->rs[D3DRS_SPECULARENABLE] = 0;
            IDirect3DDevice9_SetRenderState(DEV, D3DRS_SPECULARENABLE, 0);
        }
        vb = rs_bind_vb_tl_d_t1();
        start = 0;                       /* retail's slot var_620 is stale stack (only a failed lock that maps leaves it) */
        p = d3dvbuf_lock_ring(vb, 4, &start, 28 * vb->pos, 0x70);
        if (p) {
            memcpy(p, v, 0x70);
            d3dvbuf_unlock(vb);
            IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
        }
        if (g_rs->rs[D3DRS_SPECULARENABLE] != spec) {
            g_rs->rs[D3DRS_SPECULARENABLE] = spec;
            IDirect3DDevice9_SetRenderState(DEV, D3DRS_SPECULARENABLE, spec);
        }
    }
    if (!w->reveal) return;
    rtextline line;
    memset(&line, 0, sizeof line);
    line.str = w->str;
    line.reveal = w->reveal;
    line.color = 0xFFFFFFFFu;
    line.clear = w->clear;
    line.gap = 8;
    line.fonts = g_rs_channel_fonts;
    line.nfonts = 2;
    line.cache = 1;
    rt_layout(&w->text, &line);
    w->clear = 0;
    const uint32_t a = (uint32_t)(int32_t)((long double)(c >> 24) * w->text_alpha);   /* fild; fmul; fistp (chop) */
    const uint32_t col = a << 24 | (c & 0xFFFFFFu);
    const float pos[2] = { beside ? 163.5f : 51.5f, 355.5f };           /* flt_533BE8 / flt_533BE4, flt_533BE0 */
    const float scale[2] = { 1.0f, 1.0f };                               /* flt_537380, flt_537384 */
    rt_draw(&w->text, pos, &line, scale, col, col & 0xFF000000u, 2, 0);
}
