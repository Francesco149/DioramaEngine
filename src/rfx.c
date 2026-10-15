/* rfx.c — effect and sky box draw callbacks. See rfx.h. */
#include <string.h>
#include "rfx.h"
#include "rstate.h"
#include "rxform.h"
#include "rview.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "gmath.h"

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

/* FUN_004b7b10: a quad facing the camera at the effect's position (the billboard matrix's translation),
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
