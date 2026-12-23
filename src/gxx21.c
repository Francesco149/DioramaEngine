/* gxx21.c — GoXx sub 21, the ribbon behind an actor's sprite. See gxx21.h. x87: each retail `fstp dword` forced (xf32);
 * values kept on the x87 stack long double; operand orders as retail's (its sums are not reassociated); its one compare's NaN
 * case noted; __ftol2_sse is crt_ftol; the qword constants are exact doubles (.rdata VA beside). Read from the asm (show.py
 * --raw); campaign leg 9 (Limewater Cave) runs it. */
#include "gxx21.h"
#include <string.h>
#include <d3dx9math.h>
#include "crt.h"
#include "d3dbuf.h"
#include "rdevice.h"
#include "rfx.h"
#include "rflush.h"
#include "rstate.h"
#include "rview.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#ifdef DE_GAME_YSF
#define IMGTEX_RIBBON 29                  /* .data 0x593b0c */
#else
#define IMGTEX_RIBBON 28                  /* .data 0x5780d0 (g_imgtex[28]): the ribbon's texture */
#endif
#define DEV (g_rd->dev)

/* .rdata 0x534100..0x534580: by the channel's motion id (+0x78) — 0 [8 × 8], 1 [8 × 8], 2 and 3 [8 × 8], 4 [8 × 4], 7
 * [8 × 8] — each [facing × stride + frame] a dword of two 16-bit points (the high word block 0's, the low block 1's; 0 none):
 * bits 7..13 x, 0..6 y of the sprite texture, bit 7 (x's low bit as well) the wide spread */
RETAIL_GLOBAL(0x534100, const uint32_t, g_xx21_pts, [XX21_PTS_N]) = {
    /* 0x534100 motion 0 */
    0x0000e5b3, 0x0000e5b0, 0x0000e52e, 0x0000e530, 0x0000e5b2, 0x0000e5b0, 0x0000e52e, 0x0000e5b0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0xda320000, 0xda300000, 0xdaae0000, 0xdab00000, 0xda320000, 0xda300000, 0xdaae0000, 0xdab00000,
    0xddb659b2, 0xddb459b0, 0xde315a2d, 0xde335a2f, 0xddb65a32, 0xde335a30, 0xde315aad, 0xddb35a2f,
    0xdd36e236, 0xdd33e233, 0xdd31e231, 0xdd33e233, 0xddb6e2b6, 0xddb3e2b3, 0xdd31e2b1, 0xdd33e233,
    0x65b3e236, 0x65b0e233, 0x65aee1b1, 0x65afe1b3, 0x6632e236, 0x6630e233, 0x65aee1b1, 0x65b0e1b3,
    /* 0x534200 motion 1 */
    0x0000ee36, 0x0000edb6, 0x0000ef33, 0x0000efb3, 0x0000ee36, 0x0000edb5, 0x0000ef33, 0x0000ef33,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0xd1b40000, 0xd2340000, 0xd0b10000, 0xd0320000, 0xd1b50000, 0xd1b40000, 0xd0b10000, 0xd0310000,
    0xd6be5339, 0xd73d53ba, 0xd63c52b7, 0xd5bd5238, 0xd73e53ba, 0xd73e53ba, 0xd63c52b8, 0xd5bc5237,
    0xdc40e141, 0xdcc0e1c0, 0xdc3ee13f, 0xdc3fe1c0, 0xdcc1e1c1, 0xdcc0e1c1, 0xdc3ee1bf, 0xdbbfe140,
    0x6b3ce73f, 0x6b3be73e, 0x0000e83c, 0x6cbbe8bd, 0x6bbce7bf, 0x6bbbe7be, 0x6c39e83d, 0x6bbbe7bd,
    /* 0x534300 motions 2 / 3 */
    0x0000e52f, 0x0000e52f, 0x0000e52f, 0x0000e52e, 0x0000e52e, 0x0000e52e, 0x0000e52f, 0x0000e52f,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0xdaae0000, 0xdaae0000, 0xdaae0000, 0xdaae0000, 0xdaae0000, 0xdaae0000, 0xdaae0000, 0xdaae0000,
    0xde315a2e, 0xde315a2d, 0xde315a2e, 0xde315a2e, 0xde315a2d, 0xde315a2e, 0xde315a2e, 0xde315a2e,
    0xdd31e231, 0xdd31e231, 0xdd31e231, 0xdd31e231, 0xdd31e231, 0xdd31e231, 0xdd31e231, 0xdd31e231,
    0x65aee1b1, 0x65aee1b1, 0x65aee1b1, 0x652ee1b1, 0x652ee1b1, 0x652ee1b1, 0x65aee1b1, 0x65aee1b1,
    /* 0x534400 motion 4 (stride 4) */
    0xd8acd633, 0xd4afd237, 0x0000db34, 0x0000e431, 0xdbb80000, 0xd8400000, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0xe72e0000, 0xeb320000, 0x642ee533, 0xdb2e0000, 0xe5a96426, 0xe8a96728, 0xe52f612c, 0xde315a2e,
    0x5ca6e126, 0x5ca6e125, 0xdd2de1ac, 0xdcb2e1b1, 0xdba7d72b, 0xd8a8d42c, 0x5dacdab0, 0x64afe0b3,
    /* 0x534480 motion 7 */
    0x0000ebb3, 0x0000eb2d, 0, 0, 0x00007038, 0, 0x000070b6, 0x0000ee31,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x000053aa, 0x000051ae, 0x000050b0, 0x000050ae, 0x0000522c, 0x00005429,
    0xd4b10000, 0xd52b0000, 0xd2b40000, 0xd0b90000, 0xd03c0000, 0xcfbb0000, 0xd0370000, 0xd2320000,
    0xd8b85535, 0xd93255af, 0xd93c553a, 0xd8c254c1, 0xd8c654c5, 0xd8455444, 0xd741533f, 0xd83b5438,
    0xdc3be13b, 0xdc34e134, 0xdf3fe43d, 0xe0466544, 0xe0c96646, 0xe04864c7, 0xdec5e3c4, 0xddbde2bd,
    0x0000e5ba, 0x0000e534, 0x0000e93b, 0x0000eb41, 0x0000ec44, 0x0000ebc3, 0x0000eac1, 0x0000e8ba,
};

static void draw_cb(drawrec *r, uint32_t arg) { xx_ribbon_draw(r, (gxx *)(uintptr_t)arg); }
gxx21_refs g_gxx21 = { g_xx21_pts, draw_cb };
gxx21_calls g_gxx21_calls = { ani_get };

/* FUN_004040d0 / YSF_004051d0 (cdecl): the point (px, py) of the actor's sprite texture (its archive's header tex_w × tex_h) on screen —
 * the sprite quad's four corners through its world matrix (D3DXVec3TransformCoord), each pushed by the view's direction ×
 * push; the left edge corner 0 → 2 and the right 1 → 3 at v = py / tex_h, between them at u = px / tex_w (each a float);
 * through the view-projection m880 (D3DXVec3Transform) into out [4]: x, y, z × 1 / w, w → 1 / w. AL 1 (0, out untouched:
 * no actor) */
uint8_t spr_point(float *out, const gplayer *a, float px, float py, float push)
{
    if (!a) return 0;
    const ani_file *f = g_gxx21_calls.ani(a->spr.ani);                 /* 0x4040ed */
    const ani_hdr *h = (const ani_hdr *)(const void *)f->data;
    const float u = xf32((long double)px / (int32_t)h->tex_w);         /* var_58: movzx, fild dword */
    const float v = xf32((long double)py / (int32_t)h->tex_h);         /* var_5C */
    const rview *vw = g_view;
    const float ox = xf32((long double)vw->dir[0] * push);             /* var_54 (0x5da674) */
    const float oy = xf32((long double)vw->dir[1] * push);             /* var_50 */
    const float oz = xf32((long double)push * vw->dir[2]);             /* var_4C */
    float p[4][3];                                                      /* var_30 */
    for (int k = 0; k < 4; k++) {
        D3DXVec3TransformCoord((D3DXVECTOR3 *)p[k], (const D3DXVECTOR3 *)&a->quad[k].x, (const D3DXMATRIX *)&a->world);
        p[k][0] = xf32((long double)ox + p[k][0]);
        p[k][1] = xf32((long double)p[k][1] + oy);
        p[k][2] = xf32((long double)p[k][2] + oz);
    }
    float l[3], r[3], q[3];                                             /* var_54 / var_48 / var_3C */
    for (int i = 0; i < 3; i++) l[i] = xf32((long double)p[0][i] + ((long double)p[2][i] - p[0][i]) * v);
    for (int i = 0; i < 3; i++) r[i] = xf32((long double)p[1][i] + ((long double)p[3][i] - p[1][i]) * v);
    for (int i = 0; i < 3; i++) q[i] = xf32((long double)l[i] + ((long double)r[i] - l[i]) * u);
    D3DXVec3Transform((D3DXVECTOR4 *)out, (const D3DXVECTOR3 *)q, (const D3DXMATRIX *)&vw->m880);
    const float w = xf32(1.0L / out[3]);                                /* fld1; fdivrp */
    out[3] = w;
    out[0] = xf32((long double)w * out[0]);
    out[1] = xf32((long double)w * out[1]);
    out[2] = xf32((long double)w * out[2]);
    return 1;
}

/* block b of the ribbon */
static gxx21_strip *strip(const gxx_ribbon *s, uint32_t b) { return (gxx21_strip *)(void *)(s->block + 0x1f94u * b); }

static void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }

/* arg 0: both blocks bare; the owner dead — the ribbon dies (1) —; with the owner drawn (culled 0), alive (hp ≥ 1, NaN
 * not) and a table for its motion: the frame's dword, its words naming each block's point and spread */
static int aim_points(gxx *o, gxx_ribbon *s)
{
    strip(s, 0)->bare = 1;
    strip(s, 1)->bare = 1;
    const gplayer *a = s->owner;
    if (((const uint8_t *)a)[0x11] & 2) { xx_dies(o); return 1; }   /* GoBase +0x11 bit 1: dead */
    const uint32_t *tab = NULL;
    uint32_t stride = 8;
    switch ((uint32_t)a->spr.id) {                                      /* the jump table .text 0x4ac6d4 (ja past 7) */
    case 0: tab = g_gxx21.pts; break;                                   /* 0x534100 */
    case 1: tab = g_gxx21.pts + 0x40; break;                            /* 0x534200 */
    case 2: case 3: tab = g_gxx21.pts + 0x80; break;                    /* 0x534300 */
    case 4: tab = g_gxx21.pts + 0xc0; stride = 4; break;                /* 0x534400 */
    case 7: tab = g_gxx21.pts + 0xe0; break;                            /* 0x534480 */
    default: break;
    }
    uint32_t w;
    if (!a->culled && a->stats.hp >= 1.0f && tab                        /* fld1; fcomp: test ah, 41h; jp (NaN: none) */
        && (w = tab[a->spr.dir * stride + a->spr.frame]) != 0) {       /* (retail's index unchecked) */
        const uint16_t hw[2] = { (uint16_t)(w >> 16), (uint16_t)w };   /* var_40 / var_3E */
        for (uint32_t b = 0; b < s->n; b++) {                           /* (n is 2: the set-up's, arg 0) */
            const uint16_t p = hw[b];
            if (!p) continue;
            gxx21_strip *t = strip(s, b);
            t->bare = 0;
            t->px = (p >> 7) & 0x7f;
            t->py = p & 0x7f;
            t->half = (p & 0x80) ? 2.5f : 1.5f;                         /* .rdata 0x530cb8 / 0x52c0b8 */
        }
    } else {
        for (uint32_t b = 0; b < s->n; b++) strip(s, b)->half = 0.0f;
    }
    return 0;
}

/* FUN_004abff0 / YSF_004ee180 (thiscall: GoXx sub 21; sub esp, 40h, 4 pushes): unfrozen on a whole sub-step — arg 0: the points
 * (aim_points; the owner dead ends it here) —; each block's point on screen (0x4040d0, its sprite point, 0.25 toward the
 * eye: .rdata 0x5311b8 −0.25); the first time every vertex of each block takes it; on a whole sub-step (re-read) the 12
 * groups of 6 segments shift one back; segment 0 = the point (not bare: corners 0..3 at (−h, −h), (−h, +h), (+h, −h),
 * (+h, +h)), segments 1..5 = segment 0 + (segment 6 − segment 0) × j / 6 (x, y, z, rhw); the drawn count + 24 below 288.
 * Then, drawing: a type-0 record on layer 11 (the image slot 28; 10000 × |eye − owner + 0.75 × the view's direction|²
 * truncated; the callback 0x4a7860 with the object) */
void xx_ribbon_update(gxx *o)
{
    gxx_ribbon *s = (gxx_ribbon *)(void *)o->u.raw;
    if (!*g_gxx.paused && *g_gxx.whole) {
        if (!s->arg && aim_points(o, s)) return;
        float pt[2][4];                                                 /* var_20: [n] (n ≤ 2) */
        for (uint32_t b = 0; b < s->n; b++) {
            const gxx21_strip *t = strip(s, b);
            (void)spr_point(pt[b], s->owner, (float)t->px, (float)t->py, -0.25f);   /* 0x4ac1ca; fild → fstp dword */
        }
        if (!s->primed) {
            s->primed = 1;
            for (uint32_t b = 0; b < s->n; b++)
                for (int k = 0; k < 288; k++) memcpy(&strip(s, b)->v[k].x, pt[b], 16);
        }
        if (*g_gxx.whole) {
            for (uint32_t b = 0; b < s->n; b++) {
                rtlvert1 *v = strip(s, b)->v;
                for (int g = 11; g > 0; g--)                            /* groups 11..1 ← 10..0 (x, y, z, rhw) */
                    for (int k = 0; k < 24; k++) memcpy(&v[24 * g + k].x, &v[24 * (g - 1) + k].x, 16);
            }
        }
        const long double six = 6.0;                                    /* qword .rdata 0x52dd80 */
        for (uint32_t b = 0; b < s->n; b++) {
            gxx21_strip *t = strip(s, b);
            rtlvert1 *v = t->v;
            for (int k = 0; k < 4; k++) memcpy(&v[k].x, pt[b], 16);
            if (!t->bare) {
                v[0].x = xf32((long double)v[0].x - t->half);
                v[0].y = xf32((long double)v[0].y - t->half);
                v[1].x = xf32((long double)v[1].x - t->half);
                v[1].y = xf32((long double)t->half + v[1].y);
                v[2].x = xf32((long double)t->half + v[2].x);
                v[2].y = xf32((long double)v[2].y - t->half);
                v[3].x = xf32((long double)v[3].x + t->half);
                v[3].y = xf32((long double)t->half + v[3].y);
            }
            for (int j = 1; j < 6; j++) {
                const float f = xf32((long double)j / six);             /* fild; fdiv st, st(1) */
                for (int k = 0; k < 4; k++) {
                    const float *a = &v[k].x, *e = &v[24 + k].x;        /* segment 0, segment 6 */
                    float *d = &v[4 * j + k].x;
                    for (int c = 0; c < 4; c++) d[c] = xf32((long double)a[c] + ((long double)e[c] - a[c]) * f);
                }
            }
            if (t->nvert < 288) t->nvert += 24;
        }
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    const float *at = s->owner->pos;
    const rview *vw = g_view;
    float d[3], k[3];                                                   /* var_28 / var_1C */
    d[0] = xf32((long double)vw->eye[0] - at[0]);
    d[1] = xf32((long double)vw->eye[1] - at[1]);
    d[2] = xf32((long double)vw->eye[2] - at[2]);
    const long double c75 = 0.75;                                       /* qword .rdata 0x52f928 */
    k[0] = xf32((long double)vw->dir[0] * c75);
    k[1] = xf32((long double)vw->dir[1] * c75);
    k[2] = xf32(c75 * vw->dir[2]);
    r->h.key0 = (int32_t)(uintptr_t)g_imgtex[IMGTEX_RIBBON];
    d[0] = xf32((long double)k[0] + d[0]);
    d[1] = xf32((long double)k[1] + d[1]);
    d[2] = xf32((long double)k[2] + d[2]);
    const long double x = d[0], y = d[1], z = d[2];
    r->h.key1 = crt_ftol(((x * x + y * y) + z * z) * 10000.0L);       /* qword .rdata 0x531250 */
    r->fn = g_gxx21.cb_draw;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004a7860 / YSF_004ee890 (cdecl: sub 21's record callback): stage 0 the image slot 28 (retail's inline compare-then-set), the
 * render mode 0x4C1, VB 5 (XYZRHW | DIFFUSE | TEX1, 0x4d9680); each block its nvert vertices ring-locked, copied, unlocked,
 * index buffer 2 (0x4d99c0: quads as triangle pairs) and DrawIndexedPrimitive(TRIANGLELIST, start, 0, nvert, 0, nvert / 2)
 * (a failed lock: nothing for the block) */
void xx_ribbon_draw(drawrec *r, gxx *o)
{
    (void)r;
    IDirect3DBaseTexture9 *tex = g_imgtex[IMGTEX_RIBBON];
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tex) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tex;
        IDirect3DDevice9_SetTexture(DEV, 0, tex);
    }
    if (g_rs->mode != 0x4c1u) rs_select(0x4c1u);
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    const gxx_ribbon *s = (const gxx_ribbon *)(const void *)o->u.raw;
    for (uint32_t b = 0; b < s->n; b++) {
        const gxx21_strip *t = strip(s, b);
        const int32_t nv = t->nvert;
        uint32_t start = 0;               /* var_4: retail's is never written before the lock (stale stack) */
        void *p = d3dvbuf_lock_ring(vb, (uint32_t)nv, &start, 28u * vb->pos, 28u * (uint32_t)nv);
        if (!p) continue;
        memcpy(p, t->v, 28u * (uint32_t)nv);
        d3dvbuf_unlock(vb);
        rs_set_indices_2();
        IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, (UINT)nv, 0, (UINT)(nv / 2));
    }
}
