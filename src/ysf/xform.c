/* ysf/xform.c — see ysf/xform.h. x87: retail's float / double stores forced (f32 / f64), long double between them. */
#include <math.h>
#include <string.h>
#include "ysf/xform.h"
#include "drawlist.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "rgoxx.h"
#include "rtext.h"
#include "gdevice.h"
#include "rdevice.h"
#include "retail_data.h"
#include "rflush.h"
#include "rmesh.h"
#include "rscene.h"
#include "rsprite.h"
#include "rview.h"
#include "sysapi.h"

xform_refs g_xform;
xform_calls g_xform_calls;

static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline double f64(long double x) { volatile double v = (double)x; return v; }

/* a pre-transformed vertex: z 0, rhw 1, white */
static void vert(void *out, float x, float y, float u, float v)
{
    const struct { float x, y, z, rhw; uint32_t c; float u, v; } t = { x, y, 0.0f, 1.0f, 0xFFFFFFFFu, u, v };
    memcpy(out, &t, sizeof t);
}
static void quad4(uint8_t *q, float x1, float y1, float u1, float v1)
{
    vert(q, -0.5f, -0.5f, 0.0f, 0.0f);
    vert(q + 28, -0.5f, y1, 0.0f, v1);
    vert(q + 56, x1, -0.5f, u1, 0.0f);
    vert(q + 84, x1, y1, u1, v1);
}

/* 0x6063b4's values in units of 60 (immediates in 0x51aaf0) */
static const uint8_t s_ofs[72] = {
    0, 2, 1, 6, 4, 3, 2, 1, 6, 4, 3, 0, 0, 3, 4, 6, 1, 2, 3, 4, 6, 1, 2, 0, 0, 2, 1, 6, 4, 3, 2, 1, 6, 4, 3, 0,
    6, 4, 3, 0, 2, 1, 6, 4, 3, 0, 2, 1, 1, 2, 0, 3, 4, 6, 1, 2, 0, 3, 4, 6, 6, 4, 3, 0, 2, 1, 6, 4, 3, 0, 2, 1,
};
RETAIL_STATIC(0x539074, const uint16_t, s_caps, [RQ_LISTS]) = {        /* Felghana 0x5615c4 (Ys VI: ten) */
    0xc00, 0x1000, 0x2000, 0x1000, 0x1000, 0x800, 0x800, 0x800, 0x800, 0x1000, 0x1000,
};

/* YSF_0051aaf0 (Ys VI's 0x4da100, gboot.c renderer_init): the layers, the scales, the viewports, the two full-screen quads; then
 * Felghana's own: the quad cut 3 × 5 as one triangle strip of 36 vertices — column 1 down, 2 up, 3 down; the two turning points
 * doubled 0.01 off; the column step 0.33334 of the width, the row step 0.2 of the height — stored twice, and its offsets */
int32_t xf_renderer_init(const uint32_t *layers)
{
    for (uint32_t i = 0; i < DRAW_LAYERS; i++, layers += 2) {
        drawlayer *l = &g_drawlayers[i];
        l->by_depth = (int32_t)layers[0];
        l->cap = layers[1];
        l->base = g_sys.new_arr(layers[1]);
        if (!l->base) return (int32_t)0x8007000E;
    }
    rs_screen_scales();
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;
    const float wf = f32((long double)bw), hf = f32((long double)bh);
    g_lens->vp.Width = bw;
    g_lens->vp.Height = bh;
    view_vp_matrix();
    g_xform.overlay_vp->Width = (uint32_t)(int64_t)(long double)wf;
    g_xform.overlay_vp->Height = (uint32_t)(int64_t)(long double)hf;
    const long double hw = (long double)wf * 0.5L, hh = (long double)hf * 0.5L;
    const double hwd = f64(hw), hhd = f64(hh);
    g_xform.half_vp->Width = (uint32_t)(int64_t)hw;
    g_xform.half_vp->Height = (uint32_t)(int64_t)hh;
    const float x1 = f32((long double)wf - 0.5L), y1 = f32((long double)hf - 0.5L);
    float pw, ph;
    memcpy(&pw, &g_scene->unk_3c0, 4);
    memcpy(&ph, &g_scene->unk_3c4, 4);
    const float u1 = f32((long double)wf / pw), v1 = f32((long double)hf / ph);
    quad4(g_scene->quad2, x1, y1, u1, v1);
    quad4(g_scene->quad, x1, y1, u1, v1);

    const long double e = (long double)0x1.47ae14p-7;            /* .rdata doubles: (double)0.01f, 0.33334f, 0.2f */
    const double xs = f64((long double)x1 * (long double)0x1.555714p-2), us = f64((long double)u1 * (long double)0x1.555714p-2);
    const long double ys = (long double)y1 * (long double)0.2000000029802322;
    const double vs = f64((long double)v1 * (long double)0x1.99999ap-3);
    float x[4] = { -0.5f, f32(xs), f32((long double)xs + xs), f32((long double)xs * 3.0L) };
    float u[4] = { 0.0f, f32(us), f32((long double)us + us), f32((long double)us * 3.0L) };
    const double y5 = f64(ys * 5.0L), v5 = f64((long double)vs * 5.0L);
    float y[6] = { -0.5f, f32(ys), f32(ys * 2.0L), f32(ys * 3.0L), f32(ys * 4.0L), f32(y5) };
    float v[6] = { 0.0f, f32(vs), f32((long double)vs * 2.0L), f32((long double)vs * 3.0L), f32((long double)vs * 4.0L), f32(v5) };
    uint8_t (*g)[28] = g_scene->grid;
    uint32_t n = 0;
    for (int r = 0; r <= 5; r++) for (int c = 0; c < 2; c++) vert(g[n++], x[c], y[r], u[c], v[r]);
    vert(g[n++], x[1], f32((long double)y5 - e), u[1], f32((long double)v5 - e));
    vert(g[n++], x[2], y[5], u[2], v[5]);
    y[0] = f32(ys * 0.0L);                                              /* columns 2 and 3 start at 0, not −0.5 */
    v[0] = f32((long double)vs * 0.0L);
    for (int r = 4; r >= 0; r--) for (int c = 1; c < 3; c++) vert(g[n++], x[c], y[r], u[c], v[r]);
    vert(g[n++], x[2], f32(ys * 0.0L + e), u[2], f32((long double)vs * 0.0L + e));
    vert(g[n++], x[3], y[0], u[3], v[0]);
    for (int r = 1; r <= 5; r++) for (int c = 2; c < 4; c++) vert(g[n++], x[c], y[r], u[c], v[r]);
    memcpy(g[36], g[0], 36 * 28);
    for (int k = 0; k < 72; k++) g_scene->grid_ofs[k] = 60 * s_ofs[k];

    g_scene->blur_cx = f32((long double)hwd - 0.5L);
    g_scene->blur_cy = f32((long double)hhd - 0.5L);
    for (uint32_t i = 0; i < RQ_LISTS; i++) g_xform_calls.tri_alloc(&g_rquads->lists[i], s_caps[i]);
    g_rquads->lists[9].mode |= 0x80;                                    /* 0x605a6c */
    g_rquads->lists[4].mode = 0x20449;                                  /* 0x605a08 */
    g_rquads->lists[10].mode = 0x20449;                                 /* 0x605a80 */
    return 0;
}

/* YSF_0051b9f0 (Ys VI's 0x4d9060): the triangle lists' vertices and textures (not Released) forgotten, the layers' blocks freed */
void xf_lists_free(void)
{
    for (int i = 0; i < RQ_LISTS; i++) {
        rtrilist *t = &g_rquads->lists[i];
        if (t->verts) {
            g_sys.delete_arr((void *)(uintptr_t)t->verts);
            t->verts = NULL;
        }
        t->tex = 0;
    }
    for (int i = 0; i < DRAW_LAYERS; i++) {
        if (!g_drawlayers[i].base) continue;
        g_sys.delete_arr(g_drawlayers[i].base);
        g_drawlayers[i].base = NULL;
    }
}

/* YSF_00509e20 (ECX; AL): a point through viewproj x m840 between the viewport's MinZ and MaxZ; 0 behind the eye */
uint8_t xf_in_depth(const float *p)
{
    const D3DMATRIX *m = &g_view->m880;
    const float w = f32(((long double)p[0] * m->_14 + (long double)m->_24 * p[1]) + (long double)m->_34 * p[2] + m->_44);
    if (!(w > 0.0f)) return 0;
    const float n = f32(((long double)p[0] * m->_13 + (long double)m->_23 * p[1]) + (long double)m->_33 * p[2] + m->_43);
    const float z = f32((long double)n / w);
    return g_lens->vp.MinZ <= z && g_lens->vp.MaxZ >= z;
}

/* YSF_0050a3c0 (EAX the axis, stack): a random direction about the axis, the radius the chord of ang */
void xf_cone_dir(const float *axis, float *out, float ang)
{
    const int32_t ai = crt_ftol((long double)ang * 0x1.45f306p+5);      /* .rdata 0x562e40 */
    const float a = f32(1.0L - g_cos256[ai & 0xff]);
    const float b = f32(0.0L - g_cos256[(ai - 64) & 0xff]);
    float r = f32((long double)b * b + (long double)a * a);
    r = actor_sqrt(&r);
    const uint32_t i = random_u32() >> 24, j = (i - 64) & 0xff;
    const float q = f32((long double)g_cos256[j] * r);
    float v[3];
    v[2] = f32((long double)g_cos256[i] * q + axis[2]);
    v[1] = f32((long double)q * g_cos256[j] + axis[1]);
    const float x = f32((long double)r * g_cos256[i]);
    v[0] = f32((long double)x + axis[0]);
    vec3_normalize(out, v);
}
