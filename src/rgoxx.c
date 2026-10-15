/* rgoxx.c — GoXx state draws (the trail, the lens flare) and the vector helpers. See rgoxx.h. x87: retail's
 * operand order; long double where retail keeps a value on the x87 stack (the in-game 24-bit precision control
 * rounds each operation alike), f32() where it stores a float (fstp dword) and reloads it: gnu11's fast excess
 * precision would otherwise keep the register value. Flag tests: the C form named per site keeps retail's
 * unordered branch. */
#include <string.h>
#include <d3dx9math.h>
#include "rgoxx.h"
#include "rstate.h"
#include "rxform.h"
#include "rview.h"
#include "rdevice.h"
#include "rtext.h"
#include "rfx.h"
#include "d3dbuf.h"

#define DEV (g_rd->dev)
#define IMGTEX_FLARE 37                   /* .data 0x5780f4 (g_imgtex[37]): the flare sprites' sheet */

/* .rdata 0x535f68..0x537368, one block: [0, 256) the root's exponent by the input's exponent (the sign bit
 * included: a negative input indexes on into the next table), [256, 768) the root's mantissa base by the
 * exponent's low bit and the mantissa's top 8 bits, [768, 1280) the slope for the low 15 bits (product >> 17).
 * PORT-DEBT(sqrt-table, stub, 0x535f68): the 1280 dwords are not transcribed — opaque exe data (a piecewise-linear
 * fit; no generator reproduces it: a minimax fit matches 373 of the 512 bases) — the port's copy is empty; rhost binds
 * retail's (owner decision pending: embed, load from the exe, or a generator) */
static uint32_t s_sqrt_tab[1280];
const uint32_t *g_sqrt_tab = s_sqrt_tab;

/* .rdata 0x534ad8: the flare's 19 sprites (flare_sprite: rgoxx.h; checked = retail at rhost startup) */

const flare_sprite goxx_flare_tab[19] = {
    { 0.375f, 0x80ffcf6fu, -0.25f, 8.0f },
    { 0.0f, 0xc0ffa0c0u, 0.0f, 120.0f },
    { 0.125f, 0xa0f06080u, 0.0f, 40.0f },
    { 0.25f, 0xa0e03040u, 0.0f, 100.0f },
    { 0.375f, 0x68f0a090u, 0.27f, 11.5f },
    { 0.5f, 0x781030d0u, 0.45f, 31.5f },
    { 0.5f, 0x704060e0u, 0.6f, 7.5f },
    { 0.5f, 0x8070a0d0u, 0.75f, 15.5f },
    { 0.25f, 0x60f04040u, 0.85f, 4.5f },
    { 0.0f, 0x80f0c0f0u, 1.05f, 6.5f },
    { 0.375f, 0x60f0c0f0u, 1.3f, 6.5f },
    { 0.5f, 0x60f0c0f0u, 1.4f, 11.5f },
    { 0.0f, 0x60706000u, 1.45f, 9.5f },
    { 0.5f, 0x6070a0f0u, 1.7f, 21.5f },
    { 0.375f, 0x6080c0f0u, 1.77f, 44.5f },
    { 0.25f, 0x68106000u, 1.81f, 13.5f },
    { 0.375f, 0x70e06000u, 2.1f, 33.5f },
    { 0.125f, 0x80f06030u, 2.4f, 130.5f },
    { 0.25f, 0x8070a0f0u, 2.8f, 19.5f },
};

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* retail's unsigned dword → x87: fild as signed, + 2^32 (flt_52DD58) when the sign bit is set */
static inline long double fild_u32(uint32_t x)
{
    long double v = (int32_t)x;
    if ((int32_t)x < 0) v += 4294967296.0f;
    return v;
}

/* the table square root on the float's bits (0x403960..0x403998; inlined at 0x4a5710..0x4a5744 and
 * 0x4a5a98..0x4a5acc): t[e] | base[i] + ((low 15 bits × slope[i]) >> 17), i = bits >> 15 & 0x1ff, e = bits >> 23;
 * the product a 32-bit imul's low half, shifted logically */
static inline float sqrt_bits(float s)
{
    uint32_t b;
    memcpy(&b, &s, 4);
    const uint32_t i = b >> 15 & 0x1ffu;
    const uint32_t hi = g_sqrt_tab[b >> 23] | g_sqrt_tab[256 + i];
    b = hi + ((b & 0x7fffu) * g_sqrt_tab[768 + i] >> 17);
    float r;
    memcpy(&r, &b, 4);
    return r;
}

float sqrt_tab(float s) { return sqrt_bits(s); }

/* FUN_00403940 (cdecl): |v| — the squares summed (x² + y²) + z², stored as a float, through the table root */
float vec3_length(const float *v)
{
    return sqrt_bits((long double)v[0] * v[0] + (long double)v[1] * v[1] + (long double)v[2] * v[2]);
}

/* FUN_004039a0 (cdecl; st0): dst = src / |src| — the length compared with 0 (0x4039c8 jp: unequal or unordered
 * divides): equal → dst 0, 0, 0 and returns 0; else the reciprocal stored as a float, each component read after the
 * previous one's store (in place is the same), returns the length. The table root never returns 0 (sqrt 0 is the
 * denormal 0x003504f6): the zero branch is unreachable through it */
float vec3_normalize(float *dst, const float *src)
{
    const float len = vec3_length(src);
    if (len == 0.0f) {
        dst[0] = 0.0f;
        dst[1] = 0.0f;
        dst[2] = 0.0f;
        return 0.0f;
    }
    const float inv = f32(1.0 / (long double)len);
    dst[0] = (long double)src[0] * inv;
    dst[1] = (long double)src[1] * inv;
    dst[2] = (long double)inv * src[2];
    return len;
}

/* retail's inline stage-0 texture compare-then-set */
static void set_tex0(IDirect3DBaseTexture9 *t)
{
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(DEV, 0, t);
}

/* FUN_004a5410: state 3's trail — a strip of three vertex pairs, at hist[1], hist[3] and hist[9], each ± width ×
 * the unit of d × (the camera's forward, view_t row 3: 0x5da7a0), d a step of three history entries: hist[1] −
 * hist[4] at hist[1] (normalized by FUN_004039a0), hist[0] − hist[3] at hist[3] and hist[6] − hist[9] at hist[9]
 * (the same normalize inlined, 0x4a56ea..0x4a5795); u 0 (+) / 1 (−), v 0, 0.5, 1; every colour white under the
 * alpha factor of the fade (1, or (end − t) / 20 over the last 20); the object's render mode and texture, the
 * camera constants, VB 1 with shader pair 17, one strip */
void goxx_trail_draw(drawrec *r, goxx_trail *o)
{
    (void)r;
    float k = 1.0f;                                                             /* var_E4 */
    if (o->t > o->end - 20.0) k = f32(((long double)o->end - o->t) / 20.0);     /* 0x4a5444 test ah,41h; jnz:
                                                                                   unordered keeps 1 */
    const uint32_t col = rs_alpha_factor(k);                                    /* 0x4a545c..0x4a5496 */
    const float c0 = g_view->view_t._31, c1 = g_view->view_t._32, c2 = g_view->view_t._33;
    const float d0 = f32((long double)o->hist[1][0] - o->hist[4][0]);           /* var_CC */
    const float d1 = f32((long double)o->hist[1][1] - o->hist[4][1]);           /* var_C8 */
    const float d2 = f32((long double)o->hist[1][2] - o->hist[4][2]);           /* var_C4 */
    float n[3];                                                                 /* var_F0 */
    n[0] = f32((long double)d1 * c2 - (long double)d2 * c1);
    n[1] = f32((long double)d2 * c0 - (long double)c2 * d0);
    n[2] = f32((long double)c1 * d0 - (long double)d1 * c0);
    vec3_normalize(n, n);
    const float w = f32(o->width);                                              /* var_D4 */
    n[0] = f32((long double)n[0] * w);
    n[1] = f32((long double)n[1] * w);
    n[2] = f32((long double)w * n[2]);
    rvert24 v[6];                                                               /* Src (var_90) */
    v[0].x = (long double)o->hist[1][0] + n[0];
    v[0].y = (long double)o->hist[1][1] + n[1];
    v[0].z = (long double)o->hist[1][2] + n[2];
    v[0].color = col;
    v[0].u = 0.0f;
    v[0].v = 0.0f;
    v[1].x = (long double)o->hist[1][0] - n[0];
    v[1].y = (long double)o->hist[1][1] - n[1];
    v[1].z = (long double)o->hist[1][2] - n[2];
    v[1].color = col;
    v[1].u = 1.0f;
    v[1].v = 0.0f;
    float tv = 0.5f;                                                            /* var_B8 (flt_52C64C) */
    const float w2 = f32(o->width);                                             /* var_BC */
    for (int i = 0; i < 2; i++) {                                               /* 0x4a567b..0x4a589c */
        const float *a = o->hist[6 * i], *b = o->hist[6 * i + 3];
        const float e0 = f32((long double)a[0] - b[0]);                         /* var_E0 */
        const float e1 = f32((long double)a[1] - b[1]);                         /* var_DC */
        const float e2 = f32((long double)a[2] - b[2]);                         /* var_D8 */
        float m[3];                                                             /* var_F0 (var_CC, var_C8, var_C4) */
        m[0] = f32((long double)e1 * c2 - (long double)e2 * c1);
        m[1] = f32((long double)e2 * c0 - (long double)e0 * c2);
        m[2] = f32((long double)e0 * c1 - (long double)e1 * c0);
        vec3_normalize(m, m);                                                   /* inlined: 0x4a56ea..0x4a5795 */
        m[0] = f32((long double)w2 * m[0]);
        m[1] = f32((long double)m[1] * w2);
        m[2] = f32((long double)w2 * m[2]);
        rvert24 *p = &v[2 + 2 * i];
        p[0].x = (long double)b[0] + m[0];
        p[0].y = (long double)b[1] + m[1];
        p[0].z = (long double)m[2] + b[2];
        p[0].u = 0.0f;
        p[0].color = col;
        p[0].v = tv;
        p[1].color = col;
        p[1].x = (long double)b[0] - m[0];
        p[1].y = (long double)b[1] - m[1];
        p[1].z = (long double)b[2] - m[2];
        p[1].u = 1.0f;
        p[1].v = tv;
        tv = f32((long double)tv + 0.5);                                        /* dbl_52DAB8 */
    }
    rs_upload_camera();
    if (g_rs->mode != o->mode) rs_select(o->mode);
    set_tex0(o->tex);
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    uint32_t start;                       /* var_BC: still the width's bits unless the lock succeeds */
    memcpy(&start, &w2, 4);
    void *dst = d3dvbuf_lock_ring(vb, 6, &start, 24 * vb->pos, 24 * 6);
    if (!dst) return;
    memcpy(dst, v, sizeof v);
    d3dvbuf_unlock(vb);
    IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 6 - 2);
}

/* FUN_004a5960: state 5's lens flare — the light through m880 (D3DXVec3Transform, divided by w: backbuffer pixels);
 * onscreen = both coordinates, truncated to 64 bits, below the backbuffer's size as unsigned low dwords. Its distance D
 * from the centre (y scaled by the half width / half height; the table root) gives the strength a = (1.25 − D / (half
 * width × √2)) × intensity: none at a ≤ 0 (0x4a5aff jnp: unordered draws), clamped to 1; the line's scale 2 − D /
 * (width / 8) inside width / 8 of the centre, else 1. The 19 sprites at f = t × 0.8 × scale along the line from the
 * light (f 0) through the centre (f 1): quads ± size, their colours' alpha × a (truncated, the low byte), sheet rows v
 * .. v + 0.125 of image texture 37; render mode 0x40C1, VB 5 (pre-transformed), IB 2, a triangle list */
void goxx_flare_draw(drawrec *r, goxx_flare *o)
{
    (void)r;
    D3DXVECTOR4 h;                                                              /* var_8FC */
    D3DXVec3Transform(&h, (const D3DXVECTOR3 *)o->pos, (const D3DXMATRIX *)&g_view->m880);
    o->onscreen = 0;
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;   /* 0x5da4e0 / 0x5da4e4 */
    const float rw = f32(1.0 / (long double)h.w);
    h.w = rw;
    h.x = f32((long double)rw * h.x);
    h.y = f32((long double)rw * h.y);
    h.z = (long double)rw * h.z;
    const float x = h.x, y = h.y;
    if ((uint32_t)(int64_t)x < bw && (uint32_t)(int64_t)y < bh) o->onscreen = 1;   /* 0x4a59e9 / 0x4a5a16 jnb */
    const float hw = f32(fild_u32(bw >> 1));                                    /* var_904 */
    const float hh = f32(fild_u32(bh >> 1));                                    /* var_900 */
    const float dx = f32((long double)x - hw);                                  /* var_928 */
    const float dy = f32(((long double)y - hh) * hw / hh);                      /* var_924 */
    const float d = sqrt_bits((long double)dx * dx + (long double)dy * dy);     /* var_92C */
    float a = f32((1.25 - (long double)d / ((long double)hw * 1.4142135381698608)) * o->intensity);   /* var_904 */
    if (a <= 0.0f) return;                /* 0x4a5aff test ah,41h; jnp: a < 0 or a = 0 exits, unordered draws */
    if (a > 1.0f) a = 1.0f;               /* 0x4a5b10 test ah,5; jp: unordered keeps a */
    float scale = 1.0f;                                                         /* var_928 */
    const float q = f32((long double)d / fild_u32(bw >> 3));                    /* var_92C */
    if (q < 1.0f) scale = f32((1.0 - (long double)q) + 1.0);                    /* 0x4a5b44 jp: unordered keeps 1 */
    const long double ex = (long double)hw - x, ey = (long double)hh - y;
    float pt[19][2];                                                            /* var_8E8 */
    for (int j = 0; j < 19; j++) {        /* 0x4a5b74 (16, unrolled by 8), 0x4a5c91 (3) */
        const float f = f32((long double)goxx_flare_tab[j].t * 0.800000011920929 * scale);   /* dbl_52F8C8 */
        pt[j][0] = f32(f * ex + x);
        pt[j][1] = f32(f * ey + y);
    }
    if (g_rs->mode != 0x40c1u) rs_select(0x40c1u);
    set_tex0(g_imgtex[IMGTEX_FLARE]);
    rtlvert1 v[76];                                                             /* Src (var_850) */
    for (int j = 0; j < 19; j++) {        /* 0x4a5d28..0x4a5ead */
        const uint32_t c = goxx_flare_tab[j].color;
        const uint32_t col = (uint32_t)(uint8_t)(int32_t)(fild_u32(c >> 24) * a) << 24 | (c & 0xFFFFFFu);
        const float sz = goxx_flare_tab[j].size;
        const float x0 = f32((long double)pt[j][0] - sz), y0 = f32((long double)pt[j][1] - sz);
        const float y1 = f32((long double)pt[j][1] + sz), x1 = f32((long double)sz + pt[j][0]);
        const float v0 = goxx_flare_tab[j].v, v1 = f32((long double)goxx_flare_tab[j].v + 0.125);   /* dbl_52CE60 */
        rtlvert1 *t = &v[4 * j];
        t[0] = (rtlvert1){ x0, y0, 0.0f, 1.0f, col, 0.0f, v0 };
        t[1] = (rtlvert1){ x0, y1, 0.0f, 1.0f, col, 0.0f, v1 };
        t[2] = (rtlvert1){ x1, y0, 0.0f, 1.0f, col, 1.0f, v0 };
        t[3] = (rtlvert1){ x1, y1, 0.0f, 1.0f, col, 1.0f, v1 };
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;                   /* var_8EC: retail's is never written before the lock (stale stack) */
    void *dst = d3dvbuf_lock_ring(vb, 76, &start, 28 * vb->pos, 0x850);
    if (!dst) return;
    memcpy(dst, v, 0x850);
    d3dvbuf_unlock(vb);
    rs_set_indices_2();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, 76, 0, 38);
}
