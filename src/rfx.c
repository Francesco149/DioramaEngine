/* rfx.c — effect and sky box draw callbacks. See rfx.h. */
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "rfx.h"
#include "fild.h"
#include "gobj.h"
#include "gregion.h"
#include "rgoxx.h"
#include "pacer.h"
#include "crt.h"
#include "rscene.h"
#include "drawlist.h"
#include "rflush.h"
#include "rstate.h"
#include "rxform.h"
#include "rview.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "gmath.h"
#include "gload.h"
#ifdef DE_GAME_YSF
#include "ysf/sound.h"
#endif

static IDirect3DBaseTexture9 *s_imgtex[0x284];   /* 0x578060..0x578a70 (unloaded by 0x443fd0) */
IDirect3DBaseTexture9 **g_imgtex = s_imgtex;

#define DEV (g_rd->dev)

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* FUN_004b7b10 / YSF_00501560: a quad facing the camera at the effect's position (the billboard matrix's translation),
 * render mode 0x44C1, spun by `angle` with half-diagonal 3 (sin / cos through 0x4b73b0 / 0x4b73c0), its
 * vertex colours black with alpha fade / 10 (the float-bits factor) or white past 10; one strip from VB 1 */
void fx_spin_draw(drawrec *r, rfx_spin *e)
{
    (void)r;
    memcpy(&g_view->billboard._41, e->pos, 12);
    rs_upload_world(&g_view->billboard);
    if (g_rs->mode != 0x44c1u) rs_select(0x44c1u);
    set_tex0(e->tex);
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    uint32_t col = 0xFFFFFFFFu;
    if (e->fade <= 10) {
        const float f = (double)(int32_t)e->fade / 10.0;
        col = rs_alpha_factor(f) & 0xFF000000u;
    }
    e->v[3].color = col;
    e->v[2].color = col;
    e->v[1].color = col;
    e->v[0].color = col;
    const float c = x87_fcos(e->angle) * 3.0;
    const float s = x87_fsin(e->angle) * 3.0;
    const float nc = -c, ns = -s;
    e->v[0].x = nc - ns;
    e->v[0].y = s + c;
    const float a = nc - s;
    e->v[1].x = a;
    e->v[1].y = s - c;
    e->v[2].x = c - ns;
    const float b = c - s;
    e->v[2].y = b;
    e->v[3].x = b;
    e->v[3].y = a;
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, 4, &start, 24 * vb->pos, 0x60);
    if (!p) return;
    memcpy(p, e->v, 0x60);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

#ifndef DE_GAME_YSF   /* Felghana: the spinning shot, the flash and the transition */
/* FUN_004bb280: a ribbon — render mode 0x56C1, the texture factor's alpha from `alpha` (white), an image
 * texture, the camera constants; 3n + 2 vertices into VB 1 and 12n indices into IB 0, one triangle list */
void fx_ribbon_draw(drawrec *r, rfx_ribbon *e)
{
    (void)r;
    const uint32_t tf = rs_alpha_factor(e->alpha);
    if (g_rs->mode != 0x56c1u) rs_select(0x56c1u);
    rs_set_rs_cached(D3DRS_TEXTUREFACTOR, tf);
    set_tex0(g_imgtex[e->tex]);
    rs_upload_camera();
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    const uint32_t nv = 3 * e->n + 2, nt = 4 * e->n;
    uint32_t vstart, istart;
    void *p = d3dvbuf_lock_ring(vb, nv, &vstart, 24 * vb->pos, 24 * nv);
    if (!p) return;
    memcpy(p, e->verts, 24 * nv);
    d3dvbuf_unlock(vb);
    d3dibuf *ib = rs_set_indices_0();
    p = d3dibuf_lock_ring(ib, 3 * nt, &istart, 2 * ib->pos, 6 * nt);
    if (!p) return;
    memcpy(p, e->idx, 6 * nt);
    d3dibuf_unlock(ib);
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)vstart, 0, nv, istart, nt);
}

/* FUN_00498010: the sky box — render mode 0x28401, its world matrix, shader pair 3 + VB 2; per face (image
 * textures 41..46) a strip of its four corners with uv (0,0) (0,1) (1,0) (1,1), every vertex's 4th / 5th dwords
 * the box's, through IB 1 */
void sky_draw(drawrec *r, rsky *s)
{
    (void)r;
    uint32_t v[4][7];
    static const uint32_t uv[4][2] = { { 0, 0 }, { 0, 0x3f800000u }, { 0x3f800000u, 0 }, { 0x3f800000u, 0x3f800000u } };
    for (int i = 0; i < 4; i++) {
        v[i][3] = s->vd[0];
        v[i][4] = s->vd[1];
        v[i][5] = uv[i][0];
        v[i][6] = uv[i][1];
    }
    if (g_rs->mode != 0x28401u) rs_select(0x28401u);
    rs_upload_world(&s->world);
    d3dvbuf *vb = rs_bind_vb_quads_vs3();
    for (int k = 0; k < 6; k++) {
        for (int i = 0; i < 4; i++) memcpy(v[i], s->face[k][i], 12);
        set_tex0(g_imgtex[IMGTEX_SKY + k]);
        uint32_t start;
        void *p = d3dvbuf_lock_ring(vb, 4, &start, 28 * vb->pos, 0x70);
        if (!p) continue;
        memcpy(p, v, 0x70);
        d3dvbuf_unlock(vb);
        rs_set_indices_1();
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLESTRIP, (INT)start, 0, 4, 0, 2);
    }
}

#endif
/* FUN_004a2c90 / YSF_004e2a80 (thiscall): the particle's quad at scale s — every vertex's colour rgb | (int64)floor(alpha) << 24,
 * corners ±(sx·s, sy·s) as 0x4b7b10's */
static void particle_quad(rfx_particle *p, float s, float alpha)
{
    const float fl = floor(alpha);
    const uint32_t col = (uint32_t)(int64_t)fl << 24 | p->rgb;
    p->v[3].d0 = col;
    p->v[2].d0 = col;
    p->v[1].d0 = col;
    p->v[0].d0 = col;
    const float A = p->sx * s;
    const float B = s * p->sy;
    const float nA = -A, nB = -B;
    p->v[0].x = nA - nB;
    const float m = nA - B;
    p->v[1].x = m;
    p->v[2].x = A - nB;
    const float q = A - B;
    p->v[3].x = q;
    p->v[0].y = B + A;
    p->v[1].y = B - A;
    p->v[2].y = q;
    p->v[3].y = m;
}

/* FUN_004a47c0 / YSF_004e2d50: a particle — the phase by its time (k1 / k2 compares taking the later phase when unordered: 0x4a47e4,
 * 0x4a4803), alpha and size interpolated between the phase's keys, the quad (0x4a2c90) at its position + depth × the
 * camera's forward, facing the camera (the billboard) or turned by the view's yaw; its render mode and texture, VB 2
 * with the material shader for the mode's additive bit, one strip */
void fx_particle_draw(drawrec *r, rfx_particle *p)
{
    (void)r;
    uint32_t ph;
    float f;
    if (!(p->k1 > p->t)) {
        if (!(p->k2 > p->t)) {
            f = (p->t - p->k2) / (p->k_end - p->k2);
            ph = 2;
        } else {
            f = (p->t - p->k1) / (p->k2 - p->k1);
            ph = 1;
        }
    } else {
        f = p->t / p->k1;
        ph = 0;
    }
    const float a0 = p->alpha[ph], s0 = p->size[ph];
    const float w = a0 + (p->alpha[ph + 1] - a0) * f;
    const float sz = s0 + f * (p->size[ph + 1] - s0);
    particle_quad(p, sz, w);
    const float d = p->depth;
    float off[3], at[3];
    off[0] = g_view->view_t._31 * d;
    off[1] = g_view->view_t._32 * d;
    off[2] = d * g_view->view_t._33;
    at[0] = p->pos[0] + off[0];
    at[1] = p->pos[1] + off[1];
    at[2] = p->pos[2] + off[2];
    if (p->yawed) {
        D3DXMATRIX m;
        D3DXMatrixTranslation(&m, at[0], at[1], at[2]);
        D3DXMatrixMultiply(&m, (const D3DXMATRIX *)&g_view->yaw_rot, &m);
        rs_upload_world(&m);
    } else {
        memcpy(&g_view->billboard._41, at, 12);
        rs_upload_world(&g_view->billboard);
    }
    if (g_rs->mode != p->mode) rs_select(p->mode);
    set_tex0(p->tex);
    d3dvbuf *vb = rs_bind_vb_quads();
    rs_material_shader(p->mode & 0x80);
    uint32_t start;
    if (d3dvbuf_put2(vb, p->v, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* FUN_004905b0 / YSF_004b5ca0: GoPopup's band — per pair of triangles the heights base + s, s = sin(t · π/32) below t 16 (0x4901a0), else 1
 * rising as 2 − cos((t − (n + 30)) · 3π/72) (0x4901b0) once t reaches n + 30 (unordered: 0x490647 the cosine branch,
 * 0x490679 keeps 1); t falls by 2 a pair. Every vertex coloured rgb under the alpha factor's byte; at its position
 * facing the camera, render mode 0x41, image texture 7, 3n vertices through VB 1, a triangle list */
void popup_draw(drawrec *r, rpopup *w)
{
    (void)r;
    rvert24 *v = w->verts;
    float t = w->t;
    const uint32_t pairs = w->n >> 1;
    const float len = (uint32_t)(w->n + 30);
    const uint32_t col = (rs_alpha_factor(w->alpha) & 0xFF000000u) | w->rgb;
    for (uint32_t k = 0; k < pairs; k++, v += 6) {
        float s;
        if (!(t < 16.0f)) {
            s = 1.0f;
            if (t >= len) {
                const float a = (t - len) * 0.13089969754219055;
                s = (1.0 - x87_fcos(a)) + 1.0;
            }
        } else {
            const float a = t * 0.09817477315664291;
            s = x87_fsin(a);
        }
        const float y0 = w->y[k][0] + s;
        v[0].y = y0;
        v[1].y = y0;
        v[3].y = y0;
        const float y1 = s + w->y[k][1];
        v[5].color = col;
        v[4].color = col;
        v[3].color = col;
        v[2].color = col;
        v[1].color = col;
        v[0].color = col;
        v[5].y = y1;
        v[4].y = y1;
        v[2].y = y1;
        t = t - 2.0;
    }
    memcpy(&g_view->billboard._41, w->pos, 12);
    rs_upload_world(&g_view->billboard);
    if (g_rs->mode != 0x41u) rs_select(0x41u);
    set_tex0(g_imgtex[IMGTEX_POPUP]);
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    const uint32_t n = w->n;
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, 3 * n, &start, 24 * vb->pos, 72 * n);
    if (!p) return;
    memcpy(p, w->verts, 72 * n);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLELIST, start, n);
}

/* FUN_004a4a00 / YSF_004e4ee0: the standing sprite — at its position lifted 0.1 (nearer the camera by 0.15 of its forward unless
 * `back`; back and not `lit`: RGB halved) and 0.075 of the camera's up, facing the camera; corners' heights as y, z 0;
 * the render mode through the material shader, VB 2, one strip */
void fx_bill_draw(drawrec *r, rfx_bill *b)
{
    (void)r;
    float p[3];
    memcpy(&p[0], &b->pos[0], 4);
    p[1] = b->pos[1] + 0.10000000149011612;
    memcpy(&p[2], &b->pos[2], 4);
    uint32_t col = b->color;
    if (!b->back) {
        float o[3];
        o[0] = g_view->view_t._31 * -0.15000000596046448;
        o[1] = g_view->view_t._32 * -0.15000000596046448;
        o[2] = -0.15000000596046448 * g_view->view_t._33;
        p[0] = o[0] + p[0];
        p[1] = o[1] + p[1];
        p[2] = p[2] + o[2];
    } else if (b->lit != 1) {
        col = ((col >> 1) & 0x7F7F7Fu) | (col & 0xFF000000u);
    }
    float u[3];
    u[0] = g_view->view_t._21 * 0.07500000298023224;
    u[1] = g_view->view_t._22 * 0.07500000298023224;
    u[2] = 0.07500000298023224 * g_view->view_t._23;
    for (int i = 3; i >= 0; i--) b->v[i].d0 = col;
    for (int i = 3; i >= 0; i--) b->v[i].d1 = b->d1;
    p[0] = u[0] + p[0];
    p[1] = u[1] + p[1];
    p[2] = u[2] + p[2];
    for (int i = 3; i >= 0; i--) b->v[i].z = 0.0f;
    for (int i = 0; i < 4; i++) b->v[i].y = b->h[i];
    memcpy(&g_view->billboard._41, p, 12);
    rs_upload_world(&g_view->billboard);
    const uint32_t mode = rs_material_shader(b->mode);
    if (g_rs->mode != mode) rs_select(mode);
    set_tex0(b->tex);
    d3dvbuf *vb = rs_bind_vb_quads();
    uint32_t start;
    if (d3dvbuf_put2(vb, b->v, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* FUN_004a4c20 / YSF_004e5130: its shadow — the quad laid flat (y 0, the corners' heights as z, the shadow colour, 5th dword 0) at
 * (x, ground, z) nearer the camera by 0.15 of its forward; render mode 0x4646, shader pair 3 + VB 2, one strip */
void fx_bill_shadow_draw(drawrec *r, rfx_bill *b)
{
    (void)r;
    for (int i = 3; i >= 0; i--) b->v[i].y = 0.0f;
    for (int i = 3; i >= 0; i--) b->v[i].d0 = b->shadow_color;
    for (int i = 0; i < 4; i++) b->v[i].z = b->h[i];
    for (int i = 3; i >= 0; i--) b->v[i].d1 = 0;
    float p[3], o[3];
    p[0] = b->pos[0];
    p[1] = b->ground;
    p[2] = b->pos[2];
    o[0] = g_view->view_t._31 * -0.15000000596046448;
    o[1] = g_view->view_t._32 * -0.15000000596046448;
    o[2] = -0.15000000596046448 * g_view->view_t._33;
    p[0] = o[0] + p[0];
    p[1] = o[1] + p[1];
    p[2] = o[2] + p[2];
    D3DXMATRIX m;
    D3DXMatrixTranslation(&m, p[0], p[1], p[2]);
    rs_upload_world(&m);
    if (g_rs->mode != 0x4646u) rs_select(0x4646u);
    set_tex0(b->tex);
    d3dvbuf *vb = rs_bind_vb_quads_vs3();
    uint32_t start;
    if (d3dvbuf_put2(vb, b->v, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* FUN_004429d0 / YSF_00427410: a screen flash — diffuse and specular RGB under the alpha factor's byte; render mode 0x40, no texture,
 * the fixed-function path (vertex shader off, FVF 0xC4), VB 4, one pre-transformed strip */
void flash_draw(drawrec *r, rflash *f)
{
    (void)r;
    const uint32_t a = rs_alpha_factor(f->alpha) & 0xFF000000u;
    const uint32_t d = f->rgb | a;
    for (int i = 3; i >= 0; i--) f->v[i].diffuse = d;
    const uint32_t sp = f->rgb2 | a;
    for (int i = 3; i >= 0; i--) f->v[i].specular = sp;
    if (g_rs->mode != 0x40u) rs_select(0x40u);
    set_tex0(NULL);
    if (g_rs->fvf != 0xC4u) {
        g_rs->vs = 0;
        IDirect3DDevice9_SetVertexShader(DEV, NULL);
        g_rs->fvf = 0xC4u;
        IDirect3DDevice9_SetFVF(DEV, 0xC4u);
    }
    d3dvbuf *vb = rs_bind_vb_tl_ds();
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, 4, &start, 24 * vb->pos, 0x60);
    if (!p) return;
    memcpy(p, f->v, 0x60);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* FUN_00442af0 / YSF_00427510: the map transition's tint (script funcid 225: gvisit unk_981 / unk_97c) — first the layer-12 overlay copy
 * (0x5e27a4, stage 0) over image slot 2 (0x578068, stage 1), dotted with TEXTUREFACTOR 0xA6CA8D, render mode 2: the scene's
 * ring quad (0x5e6350: 4 × 28 bytes, xyzw / diffuse / uv) as VB 7's XYZRHW | DIFFUSE | SPECULAR | TEX2 strip (diffuse
 * 0x80FFFFFF, specular 0, both uv pairs the quad's), stages 0 / 1's colour / alpha ops saved (0x4e2890) and put back after
 * (0x4e29a0, its stage-1 ALPHAARG1 quirk), stage 2 disabled; then the fade's own strip (VB 4, mode 0x40, no texture) in the
 * tint's colour (0x57997c), specular 0 */
void transition_draw(drawrec *r, rflash *f)
{
    (void)r;
    if (g_rs->fvf != 0x2C4u) {
        g_rs->vs = 0;
        IDirect3DDevice9_SetVertexShader(DEV, NULL);
        g_rs->fvf = 0x2C4u;
        IDirect3DDevice9_SetFVF(DEV, 0x2C4u);
    }
    uint32_t v[40];                                                  /* esp+0x14: 4 × {x y z rhw, diffuse, specular, u0 v0 u1 v1} */
    const uint32_t *q = (const uint32_t *)(const void *)g_scene->quad2;   /* 4 × {x y z rhw, diffuse, u v} (fld / fstp copies) */
    for (int i = 0; i < 4; i++) {
        const uint32_t *s = q + 7 * i;
        uint32_t *d = v + 10 * i;
        d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; d[3] = s[3];
        d[4] = 0x80FFFFFFu;
        d[5] = 0;
        d[6] = s[5]; d[7] = s[6]; d[8] = s[5]; d[9] = s[6];
    }
    set_tex0((IDirect3DBaseTexture9 *)(uintptr_t)g_rspecial->overlay_tex);
    rs_set_texture(1, g_imgtex[2]);
    if (g_rs->mode != 2u) rs_select(2u);
    rs_set_rs_cached(D3DRS_TEXTUREFACTOR, 0xA6CA8Du);
    uint32_t saved[12];
    rs_tss_save(saved, 2);                                           /* 0x442d50 → 0x4e2890 */
    rs_set_tss(0, D3DTSS_COLOROP, 12);                               /* D3DTOP_BLENDDIFFUSEALPHA */
    rs_set_tss(0, D3DTSS_COLORARG1, 2);                              /* D3DTA_TEXTURE */
    rs_set_tss(0, D3DTSS_COLORARG2, 0);                              /* D3DTA_DIFFUSE */
    rs_set_tss(1, D3DTSS_COLOROP, 24);                               /* D3DTOP_DOTPRODUCT3: a grey tone by the factor */
    rs_set_tss(1, D3DTSS_COLORARG1, 1);                              /* D3DTA_CURRENT */
    rs_set_tss(1, D3DTSS_COLORARG2, 3);                              /* D3DTA_TFACTOR */
    rs_set_tss(0, D3DTSS_ALPHAOP, 2);                                /* D3DTOP_SELECTARG1 */
    rs_set_tss(0, D3DTSS_ALPHAARG1, 3);                              /* D3DTA_TFACTOR */
    rs_set_tss(0, D3DTSS_ALPHAARG2, 0);
    rs_set_tss(1, D3DTSS_ALPHAOP, 2);
    rs_set_tss(1, D3DTSS_ALPHAARG1, 1);
    rs_set_tss(1, D3DTSS_ALPHAARG2, 1);
    rs_set_tss(2, D3DTSS_COLOROP, 1);                                /* D3DTOP_DISABLE */
    d3dvbuf *vb = rs_bind_vb_tl_ds_t2();                             /* 0x442f1a → 0x4d9780 */
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, 4, &start, 40 * vb->pos, 0xA0);
    if (p) {
        memcpy(p, v, 0xA0);
        d3dvbuf_unlock(vb);
        IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
    }
    rs_tss_restore(saved, 2);                                        /* 0x442f80 → 0x4e29a0 */
#ifdef DE_GAME_YSF
    const uint32_t c = *g_ysound.tint;
#else
    const uint32_t c = g_gload.visit->unk_97c;
#endif
    f->v[3].diffuse = c;
    f->v[2].diffuse = c;
    f->v[1].diffuse = c;
    f->v[0].diffuse = c;
    f->v[3].specular = 0;
    f->v[2].specular = 0;
    f->v[1].specular = 0;
    f->v[0].specular = 0;
    if (g_rs->mode != 0x40u) rs_select(0x40u);
    set_tex0(NULL);
    if (g_rs->fvf != 0xC4u) {
        g_rs->vs = 0;
        IDirect3DDevice9_SetVertexShader(DEV, NULL);
        g_rs->fvf = 0xC4u;
        IDirect3DDevice9_SetFVF(DEV, 0xC4u);
    }
    vb = rs_bind_vb_tl_ds();                                         /* 0x44301d → 0x4d9600 */
    p = d3dvbuf_lock_ring(vb, 4, &start, 24 * vb->pos, 0x60);
    if (!p) return;
    memcpy(p, f->v, 0x60);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

#ifndef DE_GAME_YSF
static void sky_cb(drawrec *r, uint32_t arg) { sky_draw(r, (rsky *)(uintptr_t)arg); }
static int32_t s_579ce0;
static uint8_t s_follow;
static float s_subj[3];
rsky_refs g_rsky = { &s_579ce0, &s_follow, s_subj, sky_cb };

#endif
static inline float sf32(long double x) { volatile float v = (float)x; return v; }
#ifndef DE_GAME_YSF

/* FUN_004981a0: following the camera (and 0x579ce0 clear), the box moves to the camera's subject; with the layer-12 overlay
 * (or the scene's unk_2a8) it queues its draw on layer 5 — the sequence's key, 10000 × its squared distance to the eye
 * the depth key —, else draws now */
void sky_update(rsky *s)
{
    if (*g_rsky.unk_579ce0 || !*g_rsky.follow) return;
    s->world._41 = g_rsky.subj[0];
    s->world._42 = g_rsky.subj[1];
    s->world._43 = g_rsky.subj[2];
    if (!(g_scene->overlay | g_scene->unk_2a8)) { sky_draw(0, s); return; }
    drawrec_cb *r = draw_alloc(5, 0, 36);
    if (!r) return;
    const float dx = sf32((long double)g_view->eye[0] - s->world._41);
    const float dy = sf32((long double)g_view->eye[1] - s->world._42);
    const float dz = sf32((long double)g_view->eye[2] - s->world._43);
    r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
    r->h.key1 = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
    r->fn = g_rsky.cb;
    r->arg = (uint32_t)(uintptr_t)s;
}

/* PORT-DEBT(effect-calls, stub, 0x426e10): an effect's one-time check (0x426e10; its id 0x9B spawns 0x4aaa60, gxxnew.c
 * xx_blood, ported) is not ported — the port's own build skips it */
static void no_check(geffect *e) {}
geffect_calls g_geffect_calls = { no_check };
static gplayer *s_fx_player;
gplayer *const *g_geffect_player = &s_fx_player;
#endif

static void effect_dies(geffect *e) { e->state |= 2; e->flags &= ~0x80u; }

/* FUN_004284b0 / YSF_00411ae0: dead unless alive; attached: its transform from its local one — × the parent (1), plus the parent's
 * translation (2) or the player's position (3); moving: t += rate × step, dying at 1, the position a + (b − a) · t; the
 * one-time check; with a speed, dir = speed × the unit vector from the eye (vec3_normalize) */
void effect_update(geffect *e)
{
    if (!e->alive) { effect_dies(e); return; }
    const float *p = e->parent;
    if (p) {
        float *pos = &e->xform._41;
        switch (e->attach) {
        case 1: {
            D3DXMATRIX m;
            D3DXMatrixMultiply(&m, (const D3DXMATRIX *)&e->local, (const D3DXMATRIX *)p);
            memcpy(&e->xform, &m, sizeof m);
            break;
        }
        case 2:
            e->xform = e->local;
            pos[0] = sf32((long double)pos[0] + p[12]);
            pos[1] = sf32((long double)p[13] + pos[1]);
            pos[2] = sf32((long double)p[14] + pos[2]);
            break;
        case 3: {
            e->xform = e->local;
            const gplayer *pl = *g_geffect_player;
            pos[0] = sf32((long double)pl->pos[0] + pos[0]);
            pos[1] = sf32((long double)pl->unk_380 + pos[1]);
            pos[2] = sf32((long double)pl->pos[2] + pos[2]);
            break;
        }
        }
    }
    if (0.0f != e->rate) {
        const float v = sf32((long double)e->rate * g_pacer_cfg->step);
        const float t = sf32((long double)v + e->t);
        e->t = t;
        if (t >= 1.0f) { effect_dies(e); return; }
        e->xform._41 = sf32(((long double)e->b[0] - e->a[0]) * t + e->a[0]);
        e->xform._42 = sf32(((long double)e->b[1] - e->a[1]) * t + e->a[1]);
        e->xform._43 = sf32(((long double)e->b[2] - e->a[2]) * t + e->a[2]);
    }
#ifdef DE_GAME_YSF
    if (e->check && !e->checked) e->checked = 1;
#else
    if (e->check && !e->checked) g_geffect_calls.check_state(e);
#endif
    if (0.0f != e->speed) {
        e->dir[0] = sf32((long double)e->xform._41 - g_view->eye[0]);
        e->dir[1] = sf32((long double)e->xform._42 - g_view->eye[1]);
        e->dir[2] = sf32((long double)e->xform._43 - g_view->eye[2]);
        vec3_normalize(e->dir, e->dir);                                /* 0x4039a0 */
        const float s = e->speed;
        e->dir[0] = sf32((long double)s * e->dir[0]);
        e->dir[1] = sf32((long double)e->dir[1] * s);
        e->dir[2] = sf32((long double)s * e->dir[2]);
    }
}

#ifndef DE_GAME_YSF
static void popup_cb(drawrec *r, uint32_t arg) { popup_draw(r, (rpopup *)(uintptr_t)arg); }
static uint8_t s_pp_paused, s_pp_whole, s_pp_follow;
rpopup_refs g_rpopup = { &s_pp_paused, &s_pp_whole, &s_pp_follow, popup_cb };

#endif
#ifdef DE_GAME_YSF
rpopup_refs g_rpopup;
#endif
/* FUN_00490800 / YSF_004b5b20: unfrozen: on its owner (0.75 above); a whole sub-step ages it — alpha age / 14 for the first 14, held
 * until n + 35, then (n + 43 − age) / 8, dead at n + 43 —; its phase advances by the step. Drawing with triangles: its
 * record on layer 13 (key 0x0C000007, 10000 × its squared distance to the eye) */
void popup_update(rpopup *w)
{
    const rpopup_refs *g = &g_rpopup;
    if (!*g->paused) {
        if (w->owner) {
            memcpy(w->pos, w->owner->pos, 12);
            w->pos[1] = sf32((long double)w->pos[1] + 0.75);                   /* .rdata 0x52f928 */
        }
        if (*g->whole) {
            const uint32_t a = ++w->age;
            if (a < 14) w->alpha = sf32(fild_u32(a) / 14.0);                 /* 0x52daf8 */
            else {
                const uint32_t e = w->n + 35;
                if (a >= e) {
                    if (a >= e + 8) {
                        gobj *o = (gobj *)w;
                        o->state |= 2;
                        o->flags &= ~0x80u;
                        return;
                    }
                    w->alpha = sf32((long double)(e - a + 8) * 0.125);          /* 0x52ce60 */
                }
            }
        }
        w->t = sf32((long double)w->t + g_pacer_cfg->step);
    }
    if (!*g->follow || !w->n) return;
    const float dx = sf32((long double)g_view->eye[0] - w->pos[0]);
    const float dy = sf32((long double)g_view->eye[1] - w->pos[1]);
    const float dz = sf32((long double)g_view->eye[2] - w->pos[2]);
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x0c000007;
    r->h.key1 = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
    r->fn = g->cb;
    r->arg = (uint32_t)(uintptr_t)w;
}
#ifndef DE_GAME_YSF
#endif
