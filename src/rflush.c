/* rflush.c — the frame's draw-list flush. See rflush.h. */
#include <string.h>
#include "rflush.h"
#include "rstate.h"
#include "rxform.h"
#include "rscene.h"
#include "d3dbuf.h"

static rbatch s_rbatch;
static rquads s_rquads;
rbatch *g_rbatch = &s_rbatch;
rquads *g_rquads = &s_rquads;

static int no_mesh_material(rmesh_ctx *ctx, uint32_t model, uint32_t *mat, uint32_t flags, float f)
{
    (void)ctx; (void)model; (void)mat; (void)flags; (void)f;
    /* PORT-DEBT(mesh-material, stub, 0x4e3e80): a mesh's material setup (vertex streams, textures,
     * render mode, shader, c2) is not ported — rhost gates retail's */
    return 0;
}
static void no_resolve(void)
{
    /* PORT-DEBT(resolve, stub, 0x4f17f0): the resolve pass (clear + a second flush 0x4f1330 into
     * the resolve targets) is not ported — rhost gates retail's */
}
static void call_cb(void (*fn)(drawrec *, uint32_t), drawrec *r, uint32_t arg) { fn(r, arg); }
rflush_calls g_rflush_calls = { call_cb, no_mesh_material, no_mesh_material, no_resolve };

#define DEV (g_rd->dev)

/* the flush's inline render-state compare-then-set */
static void rs_cached(D3DRENDERSTATETYPE st, uint32_t v)
{
    if (g_rs->rs[st] == v) return;
    g_rs->rs[st] = v;
    IDirect3DDevice9_SetRenderState(DEV, st, v);
}

static float mat_f(const uint32_t *mat) { float f; memcpy(&f, mat + 3, 4); return f; }

/* FUN_004e4aa0: one submesh: object-space lights, transforms, the material, the draw, the end.
 * Returns the mesh end's result, or the draw's when the end had nothing to reset (retail's EAX). */
int rs_draw_mesh_rec(drawrec_mesh *r)
{
    rs_upload_lights(r->world);
    rs_upload_world(r->world);
    g_rflush_calls.material_mesh(r->ctx, r->model, r->mat, r->h.flags, mat_f(r->mat));
    const rsubmesh *s = r->sub;
    HRESULT hr = IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, 0, s->min_index, s->num_verts,
                                                       3 * s->first_tri, s->tris);
    int set = r->ctx->c2_set != 0;
    HRESULT e = rs_mesh_end(r->ctx);
    return set ? e : hr;
}

/* type 2: the run of quads sharing key0 (at most 128) through VB 2 and the quad index pattern.
 * Returns the index of the last record consumed. */
static uint32_t draw_quads(uint32_t k, uint32_t n)
{
    drawrec_quad *r = (drawrec_quad *)g_rbatch->recs[k];
    memcpy(g_rquads->quad[0], r->verts, 0x70);
    uint32_t cnt = 1;
    for (uint32_t j = k + 1; j < n; j++) {
        drawrec_quad *q = (drawrec_quad *)g_rbatch->recs[j];
        if (q->h.key0 != r->h.key0) break;
        memcpy(g_rquads->quad[cnt++], q->verts, 0x70);
        if (cnt >= RQ_QUADS) break;
    }
    rs_select_cached(rs_material_shader(r->mode));
    rs_cached(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
    rs_set_texture(0, (IDirect3DBaseTexture9 *)(uintptr_t)r->tex);
    rs_upload_world(r->world);
    d3dvbuf *vb = rs_bind_vb_quads();
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, 4 * cnt, &start, 28 * vb->pos, 112 * cnt);
    if (p) {
        memcpy(p, g_rquads->quad, 112 * cnt);
        d3dvbuf_unlock(vb);
        rs_set_indices_2();
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, start, 0, 4 * cnt, 0, 2 * cnt);
    }
    return k + cnt - 1;
}

/* type 3: the run of triangles sharing key0 through the dynamic index buffer. The staging holds
 * 682 triangles; the record that fills the last slot is not counted — it starts the next batch.
 * Returns the index of the last record consumed. */
static uint32_t draw_tris(uint32_t k, uint32_t n)
{
    rbatch *b = g_rbatch;
    drawrec_tri *r = (drawrec_tri *)b->recs[k];
    memcpy(b->tri[0], r->idx, 6);
    uint32_t j = k + 1, slot = 1;
    for (; j < n; j++) {
        drawrec_tri *t = (drawrec_tri *)b->recs[j];
        if (t->h.key0 != r->h.key0) break;
        memcpy(b->tri[slot++], t->idx, 6);
        if (slot >= RB_TRIS) break;
    }
    uint32_t cnt = j - k;
    rs_upload_lights(r->world);
    rs_upload_world(r->world);
    g_rflush_calls.material_tris(r->ctx, r->model, r->mat, r->h.flags, mat_f(r->mat));
    d3dibuf *ib = rs_set_indices_0();
    uint32_t start;
    void *p = d3dibuf_lock_ring(ib, 3 * cnt, &start, 2 * ib->pos, 6 * cnt);
    if (p) {
        memcpy(p, b->tri, 6 * cnt);
        d3dibuf_unlock(ib);
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, 0, r->sub->min_index, r->sub->num_verts, start, cnt);
    }
    rs_mesh_end(r->ctx);
    return k + cnt - 1;
}

/* after layer 5: the scene's 10 triangle lists (24-byte vertices in VB 1), through the second
 * projection; list 9 with shader 17 */
static void layer5_lists(void)
{
    rs_upload_camera2();
    rs_bind_shader(rs_vs_for(g_scene->alt_lights ? RS_VS_DT_S : RS_VS_DT_L));
    d3dvbuf *vb = &g_vbufs[1];
    if (g_rs->stream_vb[0] != (uint32_t)(uintptr_t)vb->vb) {
        g_rs->stream_vb[0] = (uint32_t)(uintptr_t)vb->vb;
        IDirect3DDevice9_SetStreamSource(DEV, 0, vb->vb, 0, 24);
    }
    for (uint32_t e = 0; e < 10; e++) {
        if (e == 9) rs_bind_shader(17);
        rtrilist *t = &g_rquads->lists[e];
        if (!t->count) continue;
        rs_set_texture(0, (IDirect3DBaseTexture9 *)(uintptr_t)t->tex);
        rs_select_cached(t->mode);
        uint32_t start;
        void *p = d3dvbuf_lock_ring(vb, 3 * t->count, &start, 24 * vb->pos, 72 * t->count);
        if (p) {
            memcpy(p, t->verts, 72 * t->count);
            d3dvbuf_unlock(vb);
            IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLELIST, start, t->count);
        }
    }
    rs_upload_camera();
}

/* the fade / blur strengths turn into the texture factor's alpha: the mantissa bits of (s + 1),
 * saturated at 2 (x87: the sum rounds to a float) */
static uint32_t factor_of(float s)
{
    float v = s + 1.0;
    uint32_t b;
    memcpy(&b, &v, 4);
    return -(b >> 30) | (b << 9) | 0xFFFFFFu;
}

/* the screen quad of the scene (VB 5, strip) */
static void draw_screen_quad(d3dvbuf *vb, const void *quad)
{
    uint32_t start;
    void *p = d3dvbuf_lock_ring(vb, 4, &start, 28 * vb->pos, 112);
    if (!p) return;
    memcpy(p, quad, 112);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* the smallest power of two >= v that is a multiple of v's lowest set bit (retail's loop: it never
 * ends for v >= 2^31 with more than one bit set) */
static uint32_t pow2_at_least(uint32_t v)
{
    uint32_t p = v & -v;
    while (p < v) p += p;
    return p;
}

typedef struct vert28 { float x, y, z, rhw; uint32_t diffuse; float u, v; } vert28;

/* the radial blur: a fan around the centre (u, v = centre / power-of-two back buffer) over up to 8
 * rings of the blur quad, each scaled about the centre by 1 + k·step (k = 1..n) */
static void draw_blur(d3dvbuf *vb)
{
    rscene *S = g_scene;
    uint32_t n = S->blur_n > 8 ? 8 : S->blur_n;
    float cx = S->blur_cx, cy = S->blur_cy;
    vert28 v[1 + 4 * 8];
    v[0].x = cx; v[0].y = cy; v[0].z = 0; v[0].rhw = 1;
    v[0].diffuse = 0xFFFFFFFFu;
    v[0].u = (float)(cx / (double)pow2_at_least(g_rd->pp.BackBufferWidth));
    v[0].v = (float)(cy / (double)pow2_at_least(g_rd->pp.BackBufferHeight));
    const vert28 *q = (const vert28 *)S->quad2;
    for (uint32_t k = 0; k < n; k++) memcpy(&v[1 + 4 * k], q, 0x70);
    float dx[4], dy[4];
    for (int i = 0; i < 4; i++) { dx[i] = q[i].x - cx; dy[i] = q[i].y - cy; }
    float s = 1.0f;
    for (uint32_t k = 0; k < n; k++) {
        s = s + S->blur_step;
        for (int i = 0; i < 4; i++) {
            v[1 + 4 * k + i].x = s * dx[i] + cx;
            v[1 + 4 * k + i].y = s * dy[i] + cy;
        }
    }
    uint32_t nv = 4 * n + 1, start;
    void *p = d3dvbuf_lock_ring(vb, nv, &start, 28 * vb->pos, 28 * nv);
    if (!p) return;
    memcpy(p, v, 28 * nv);
    d3dvbuf_unlock(vb);
    rs_set_indices_3();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLEFAN, start, 0, nv, 0, 4 * n);
}

/* after layer 12: stage 1 unbound, multisampling off, stage-0 filtering made bilinear without
 * mips; then the overlay (into its own target), the fade quad, the radial blur; then multisampling
 * and the stage-0 filters as they were */
static void layer12_effects(int overlay)
{
    rscene *S = g_scene;
    rspecial *X = g_rspecial;
    if (g_rs->tex[1]) {
        g_rs->tex[1] = 0;
        IDirect3DDevice9_SetTexture(DEV, 1, NULL);
    }
    int toggle = (g_rd->caps.RasterCaps & D3DPRASTERCAPS_MULTISAMPLE_TOGGLE) != 0;
    uint32_t msaa = 0;
    if (toggle) {
        msaa = g_rs->rs[D3DRS_MULTISAMPLEANTIALIAS];
        if (msaa) {
            g_rs->rs[D3DRS_MULTISAMPLEANTIALIAS] = 0;
            IDirect3DDevice9_SetRenderState(DEV, D3DRS_MULTISAMPLEANTIALIAS, 0);
        }
    }
    uint32_t minf = g_rs->samp[0][D3DSAMP_MINFILTER], magf = g_rs->samp[0][D3DSAMP_MAGFILTER];
    uint32_t mipf = g_rs->samp[0][D3DSAMP_MIPFILTER];
    if (minf == D3DTEXF_ANISOTROPIC) rs_set_sampler(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    if (magf == D3DTEXF_ANISOTROPIC) rs_set_sampler(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    rs_set_sampler(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    if (overlay) {
        IDirect3DDevice9_SetRenderTarget(DEV, 0, (IDirect3DSurface9 *)(uintptr_t)X->overlay_rt);
        IDirect3DDevice9_SetDepthStencilSurface(DEV, (IDirect3DSurface9 *)(uintptr_t)X->overlay_ds);
        g_rbatch->rt_state = 4;
        rs_select_cached(1);
        rs_cached(D3DRS_TEXTUREFACTOR, 0xFFFFFFFF);
        rs_set_texture(0, (IDirect3DBaseTexture9 *)(uintptr_t)X->overlay_tex);
        draw_screen_quad(vb, S->quad);
    }
    if (S->fade != 0) {
        uint32_t f = factor_of(S->fade);
        rs_select_cached(0x1041);
        rs_cached(D3DRS_TEXTUREFACTOR, f);
        rs_set_texture(0, (IDirect3DBaseTexture9 *)(uintptr_t)X->overlay_tex);
        draw_screen_quad(vb, S->quad);
    }
    if (S->blur != 0 && S->blur_n) {
        uint32_t f = factor_of(S->blur);
        rs_select_cached(0x5041);
        rs_cached(D3DRS_TEXTUREFACTOR, f);
        rs_set_texture(0, (IDirect3DBaseTexture9 *)(uintptr_t)X->overlay_tex);
        draw_blur(vb);
    }
    if (toggle && g_rs->rs[D3DRS_MULTISAMPLEANTIALIAS] != msaa) {
        g_rs->rs[D3DRS_MULTISAMPLEANTIALIAS] = msaa;
        IDirect3DDevice9_SetRenderState(DEV, D3DRS_MULTISAMPLEANTIALIAS, msaa);
    }
    rs_set_sampler(0, D3DSAMP_MINFILTER, minf);
    rs_set_sampler(0, D3DSAMP_MAGFILTER, magf);
    rs_set_sampler(0, D3DSAMP_MIPFILTER, mipf);
}

/* FUN_004dd9b0: the 14 layers in order. Each is walked by the records' size bytes (at most 4096),
 * sorted (depth-first or batch-first by the layer's flag) and dispatched: 0 callback, 1 submesh,
 * 2 quads, 3 mesh triangles (2 and 3 batch runs of equal key0). The overlay flag is read before
 * anything is drawn; the flush ends by clearing it and the dword after it. Returns 1. */
uint8_t rs_flush(void)
{
    int overlay = g_scene->overlay != 0;
    if (g_scene->resolve) g_rflush_calls.resolve();
    for (uint32_t i = 0; i < DRAW_LAYERS; i++) {
        drawlayer *L = &g_drawlayers[i];
        uint32_t used = L->used, n = 0;
        if (used) {
            uint32_t off = 0;
            do {
                drawrec *r = (drawrec *)(L->base + off);
                g_rbatch->recs[n++] = r;
                if (n >= RB_RECS) break;
                off += r->size;
            } while (off < used);
        }
        if (n) {
            if (L->by_depth) { if (n > 1) draw_sort_depth(g_rbatch->recs, (int32_t)n); }
            else if (n > 1) draw_sort_batch(g_rbatch->recs, (int32_t)n);
            for (uint32_t k = 0; k < n; k++) {
                drawrec *r = g_rbatch->recs[k];
                switch (r->type) {
                case 0: { drawrec_cb *c = (drawrec_cb *)r; g_rflush_calls.draw_cb(c->fn, r, c->arg); break; }
                case 1: rs_draw_mesh_rec((drawrec_mesh *)r); break;
                case 2: k = draw_quads(k, n); break;
                case 3: k = draw_tris(k, n); break;
                default: break;
                }
            }
        }
        if (i == 5) layer5_lists();
        else if (i == 12) layer12_effects(overlay);
    }
    g_scene->overlay = 0;
    g_scene->unk_2a8 = 0;
    return 1;
}
