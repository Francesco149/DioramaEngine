/* gxxnew.c — GoXx creation. See gxxnew.h. x87: each retail `fstp dword` forced (xf32), the float copies retail moves
 * through fld / fstp too; compares as retail orders them (each one's NaN case noted). Retail's fsin / fcos wrappers
 * FUN_004a12c0 / FUN_004a12d0 / FUN_004ae760 / FUN_004ae770 / FUN_0041f710 / FUN_0041f720 (stdcall, retn 4: fld the float,
 * fsin / fcos) are inlined as x87_fsin / x87_fcos (gmath.h); the 256-step angles go through __ftol2_sse (crt_ftol) into
 * .rdata 0x5377d0 (rtext.h g_cos256: cos k, sin = cos (k − 64)). Random draws in retail's order and count (the inlined
 * generator draws = crandom_next). An unsigned → x87 conversion is retail's fild + 2^32 (.rdata 0x52dd58) when negative
 * (u2ld). Every `new` is the pool's alloc (0x403680) + the constructor; retail's catch (the pool's free 0x403a60) cannot
 * run. */
#include "gxxnew.h"
#include "gdtor.h"
#include "crandom.h"
#include "crt.h"
#include "crtm.h"
#include "gcast.h"
#include "gdispatch.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "genemy_e.h"
#include "gmath.h"
#include "gshadow.h"
#include "gupdate.h"
#include "pstats.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rlocus.h"
#include "rsprite.h"
#include "rtext.h"
#include "sysapi.h"
#include <d3dx9math.h>
#include <string.h>
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
/* a constant gcc must not fold (x × −1.0 is no fchs: a NaN keeps its sign through fmul) */
static inline long double opaque(long double x) { __asm__("" : "+t"(x)); return x; }
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}
/* an `fst qword` temporary retail reloads */
static inline double d64(long double x) { volatile double v = (double)x; return v; }
/* GoBase's object matrix (+0x20; its fourth row the position +0x50) */
#ifndef DE_GAME_YSF   /* Felghana: mat_aim */
static inline float *xx_frame(gxx *x) { return (float *)((uint8_t *)x + 0x20); }

#define TWO_PI 0x1.921fb6p+2              /* .rdata 0x52c0a0 (double)(float)2π */
#define HALF_PI 0x1.921fb6p+0             /* .rdata 0x52c0a8 (double)(float)(π/2) */
#define PI_D 0x1.921fb6p+1                /* .rdata 0x5311f8 (double)(float)π */
#define QUARTER_PI 0x1.921fb6p-1          /* .rdata 0x52fda8 (double)(float)(π/4) */
#define K256 0x1.45f306p+5                /* .rdata 0x52f8c0 (double)(float)(256 / 2π) */
#define RSQRT2 0x1.6a09e6p-1              /* .rdata 0x532a60 (double)(float)√½ */
#define K035 0x1.666666p-2                /* .rdata 0x52f938 (double)0.35f */

/* the port's own GoXx vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x4a47a0
 * (gdtor.c xx_delete → gmisc.c xx_dtor 0x4a2a00); the update 0x4ae610 (gdispatch.c) */
static uint8_t vt_get10(gobj *o) { return gobj_get10(o); }
static gobj *vt_del_xx(gobj *o, int32_t f) { return xx_delete(o, f); }
static void vt_up_xx(gobj *o) { xx_update(o); }
static const gobj_vt s_vt_xx = { vt_get10, vt_del_xx, vt_up_xx };

static uint32_t s_xx_seq, s_floor_guard, s_light_guard;
static int32_t s_flip_a, s_flip_b;
static float s_floor_down[3];
RETAIL_STATIC(0x569ab8, const float, s_uv_full, [4]) = { 0.0f, 0.0f, 1.0f, 1.0f };      /* .data 0x569ab8 */
RETAIL_STATIC(0x568d60, gxx_lightrec, s_light_rec, ) = { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.1f, 0.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 }, { 0, 0 }, 0, 0 };
RETAIL_STATIC(0x568cd4, const uint16_t, s_sway_tex, [27]) = { 0x44, 0x48, 0x4a, 0x5d, 0x5e, 0x62, 0x63, 0xa3, 0xa4, 0xa5, 0xb5, 0xb8, 0xba, 0xd0,
                                         0x103, 0x105, 0x158, 0x15a, 0x164, 0x166, 0x167, 0x168, 0x169, 0x16a, 0x16b, 0x16c,
                                         0x16d };   /* .data 0x568cd4 */
static uint8_t s_blood = 2;               /* the ini's default */
static gxx *s_proj_head;
RETAIL_STATIC(0x569aac, const float, s_zneg, [3]) = { 0.0f, 0.0f, -1.0f };              /* .data 0x569aac */
static uint32_t s_wade_guard;
RETAIL_STATIC(0x568d10, gxx_lightrec, s_wade_rec, ) = { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.5f, 0.75f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 }, { 0, 0 }, 0,
                                   0 };   /* .data 0x568d10 */
gxxnew_refs g_gxxnew = { &s_xx_seq, &s_vt_xx, s_uv_full, &s_blood, &s_floor_guard, s_floor_down, xx_decal_tris, &s_light_guard,
                         &s_light_rec, &s_flip_a, &s_flip_b, s_sway_tex, &s_proj_head, s_zneg, &s_wade_guard, &s_wade_rec };

gxxnew_calls g_gxxnew_calls = { xx_proj_setup, mesh_decal, xx_floor_setup, xx_floor_setup, xx_floor_setup, fx_spawn, fx_spawn };

/* a GoXx: the pool's slot (0x403680; NULL when full) constructed */
static gxx *xx_alloc(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}

static inline void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }

#else
#define K256 0x1.45f306p+5
#define TWO_PI 0x1.921fb6p+2
#define HALF_PI 0x1.921fb6p+0
#define PI_D 0x1.921fb6p+1
#define QUARTER_PI 0x1.921fb6p-1
#define RSQRT2 0x1.6a09e6p-1
#define K035 0x1.666666p-2
gxxnew_refs g_gxxnew;
gxxnew_calls g_gxxnew_calls;
static inline void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }
static gxx *xx_alloc(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}
#endif
/* FUN_004a12e0 / YSF_004e25a0: GoXx's constructor — GoBase class 19, id (++0x5b902c & 0xFFFFFF) | 0x13000000; its vtable; +0x160..+0x25F
 * zero */
gxx *xx_new(void *o)
{
    const uint32_t n = ++*g_gxxnew.xx_seq;
    gobase_init(o, 0x13, (n & 0xffffffu) | 0x13000000u);
    ((gobj *)o)->vt = g_gxxnew.vt_xx;
    memset((uint8_t *)o + 0x160, 0, 0x100);
    return o;
}

/* FUN_0047e840: the generator's next word (the draw inlined) halved, modulo m (unsigned; m 0 faults as retail's div) */
uint32_t random_mod(uint32_t m) { return (crandom_next(g_crandom) >> 1) % m; }

/* FUN_00449bb0 / YSF_00431460: a random 256-step direction — the next word's top byte k (retail skips the tempering's last step, which
 * leaves it alone) — r × cos k into x, r × cos (k − 64) into z, each a float */
void rand_dir_xz(float *x, float *z, float r)
{
    const uint32_t k = crandom_next(g_crandom) >> 24;
    *x = xf32((long double)g_cos256[k & 0xffu] * r);
    *z = xf32((long double)r * g_cos256[(k - 64u) & 0xffu]);
}

/* FUN_00449c30 / YSF_004314a0: 0x449bb0 at random_range(lo, hi) (0x429130's arithmetic inlined: the difference, product and sum each a
 * float) */
void rand_ring_xz(float *x, float *z, float lo, float hi) { rand_dir_xz(x, z, random_range(lo, hi)); }

/* FUN_004a2720 / YSF_004f2f60: the rotation by ang about the unit axis (c = fcos, s = fsin, each a float; t = 1 − c kept in st): rows
 * (x·t·x + c, x·t·y + s·z, x·t·z − y·s, 0), (x·t·y − s·z, y·t·y + c, x·s − y·t·z, 0), (y·s − x·t·z, y·t·z − s·x, t·z·z + c,
 * 0), (0, 0, 0, 1) — each product left to right as retail's fmuls, each element a float */
void mat_axis_angle(float *m, const float *a, float ang)
{
    const float c = xf32(x87_fcos(ang));                                /* var_8 */
    const float s = xf32(x87_fsin(ang));                                /* var_4 */
    const long double t = 1.0L - (long double)c;                        /* fld1; fsubrp */
    m[0] = xf32((long double)a[0] * t * a[0] + c);
    m[1] = xf32((long double)a[0] * t * a[1] + (long double)s * a[2]);
    m[2] = xf32((long double)a[0] * t * a[2] - (long double)a[1] * s);
    m[3] = 0.0f;
    m[4] = xf32((long double)a[0] * t * a[1] - (long double)s * a[2]);
    m[5] = xf32((long double)a[1] * t * a[1] + c);
    m[6] = xf32((long double)a[0] * s - (long double)a[1] * t * a[2]);
    m[7] = 0.0f;
    m[8] = xf32((long double)a[1] * s - (long double)a[0] * t * a[2]);
    m[9] = xf32((long double)a[1] * t * a[2] - (long double)s * a[0]);
    m[10] = xf32((long double)c + t * a[2] * a[2]);
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
}

/* FUN_004a1390 / YSF_004e28e0: sub 0 (the drift) from its spec, counted ([0]) — the point and velocity (dwords), key / mode / layer, the
 * colour's low 24 bits, the delay, t 0, drag / depth / end, the turn's cos / sin (the angle × 256 / 2π through ftol), the
 * keys, the alpha keys × the colour's alpha byte (a float), the sizes, the strip's uv from the spec's rectangle (its NULL:
 * .data 0x569ab8); EAX that rectangle */
const float *xx_drift_setup(gxx *x, const gxx_drift_spec *s)
{
    gxx_drift *d = &x->u.drift;
    x->sub = 0;
    g_fxnew.xx_live[0]++;
    memcpy(x->pos, s->pos, 12);
    memcpy(x->vel, s->vel, 12);
    d->key = s->key;
    d->mode = s->mode;
    d->layer = s->layer;
    d->rgb = s->rgba & 0xffffffu;
    d->t = 0.0f;
    d->delay = s->delay;
    d->drag = xf32(s->drag);
    d->end = xf32(s->end);
    d->depth = xf32(s->depth);
    const uint32_t k = (uint32_t)crt_ftol((long double)s->angle * K256);
    d->sx = xf32(g_cos256[k & 0xffu]);
    d->sy = xf32(g_cos256[(k - 64u) & 0xffu]);
    d->k1 = xf32(s->k1);
    d->k2 = xf32(s->k2);
    const float m = xf32((long double)(int32_t)(s->rgba >> 24));       /* fild the byte, fstp arg_0 */
    d->alpha[0] = xf32((long double)s->alpha[0] * m);
    d->size[0] = xf32(s->size[0]);
    d->alpha[1] = xf32((long double)s->alpha[1] * m);
    d->size[1] = xf32(s->size[1]);
    d->alpha[2] = xf32((long double)s->alpha[2] * m);
    d->size[2] = xf32(s->size[2]);
    d->alpha[3] = xf32((long double)m * s->alpha[3]);
    d->size[3] = xf32(s->size[3]);
    const float *uv = s->uv ? s->uv : g_gxxnew.uv_full;
    d->v[0].u = xf32(uv[0]);
    d->v[0].v = xf32(uv[1]);
    d->v[1].u = xf32(uv[0]);
    d->v[1].v = xf32(uv[3]);
    d->v[2].u = xf32(uv[2]);
    d->v[2].v = xf32(uv[1]);
    d->v[3].u = xf32(uv[2]);
    d->v[3].v = xf32(uv[3]);
    return uv;
}

/* FUN_004a1540 / YSF_004e7ed0: sub 3 (the bouncing trail) from its spec, counted ([3]) — the point; the velocity (dwords) or (fcos(angle)
 * × speed, vy, fsin(angle) × speed); tex / mode, the colour's low 24 bits, the delay byte, end, width × 0.5; the 11 history
 * entries the point (dwords); EAX: pos z's bits (its last copy) */
uint32_t xx_trail_setup(gxx *x, const gxx_trail_spec *s)
{
    gxx_trail *t = &x->u.trail;
    x->sub = 3;
    g_fxnew.xx_live[3]++;
    memcpy(x->pos, s->pos, 12);
    if (s->vel)
        memcpy(x->vel, s->vel, 12);
    else {
        x->vel[0] = xf32(x87_fcos(s->angle) * s->speed);
        x->vel[2] = xf32(x87_fsin(s->angle) * s->speed);
        x->vel[1] = xf32(s->vy);
    }
    t->tex = s->tex;
    t->mode = s->mode;
    t->rgb = s->rgb & 0xffffffu;
    t->delay = s->delay;
    t->end = xf32(s->end);
    t->width = xf32((long double)s->width * 0.5);                      /* .rdata 0x52dab8 */
    for (int i = 0; i < 11; i++) memcpy(t->hist[i], x->pos, 12);
    uint32_t r;
    memcpy(&r, &x->pos[2], 4);
    return r;
}

/* FUN_004a1d30 / YSF_004eda00: sub 19 (the puff) from its spec, counted ([19]) — the point and velocity (dwords), key / mode, the colour's
 * low 24 bits, the delay, t 0, drag / end / depth, fcos / fsin of the angle (each a float), the keys, the alpha keys × the
 * colour's alpha byte, the sizes, the strip's uv (as sub 0, 24-byte vertices); EAX the spec's rectangle pointer (NULL as
 * given) */
const float *xx_puff_setup(gxx *x, const gxx_puff_spec *s)
{
    gxx_puff *d = &x->u.puff;
    x->sub = 0x13;
    g_fxnew.xx_live[19]++;
    memcpy(x->pos, s->pos, 12);
    memcpy(x->vel, s->vel, 12);
    d->key = s->key;
    d->mode = s->mode;
    d->rgb = s->rgba & 0xffffffu;
    d->t = 0.0f;
    d->delay = s->delay;
    d->drag = xf32(s->drag);
    d->end = xf32(s->end);
    d->depth = xf32(s->depth);
    d->sx = xf32(x87_fcos(s->angle));
    d->sy = xf32(x87_fsin(s->angle));
    d->k1 = xf32(s->k1);
    d->k2 = xf32(s->k2);
    const float m = xf32((long double)(int32_t)(s->rgba >> 24));       /* fild the byte, fstp arg_0 */
    d->alpha[0] = xf32((long double)s->alpha[0] * m);
    d->size[0] = xf32(s->size[0]);
    d->alpha[1] = xf32((long double)s->alpha[1] * m);
    d->size[1] = xf32(s->size[1]);
    d->alpha[2] = xf32((long double)s->alpha[2] * m);
    d->size[2] = xf32(s->size[2]);
    d->alpha[3] = xf32((long double)m * s->alpha[3]);
    d->size[3] = xf32(s->size[3]);
    const float *uv = s->uv ? s->uv : g_gxxnew.uv_full;
    d->v[0].u = xf32(uv[0]);
    d->v[0].v = xf32(uv[1]);
    d->v[1].u = xf32(uv[0]);
    d->v[1].v = xf32(uv[3]);
    d->v[2].u = xf32(uv[2]);
    d->v[2].v = xf32(uv[1]);
    d->v[3].u = xf32(uv[2]);
    d->v[3].v = xf32(uv[3]);
    return s->uv;
}

/* FUN_004aa2c0 / YSF_004e95f0: sub 4 (a ground decal) from its spec, counted ([4]) — a ray from the spec's point down 5 (the function
 * static 0x5b9040, set once under the guard 0x5b904c) cast at the meshes' col_c (0x437bd0); none: dead (state bit 1, flags
 * bit 7 cleared). Else at the hit: list / mode / colour / delay / keep / white / hits, end, the ground's normal; alpha the
 * colour's alpha byte / 255 (.rdata 0x5373d0); a new[] block of 0xEC4 (135 24-byte vertices, then 135 weights), radius.
 * With a live GoMesh: the frame — scaling by the radius × the turn by the angle about −normal (0x4a2720), translated to the
 * centre (the hit − the angle + π/4's cos / sin × radius × √½, a float each), inverted (D3DX) — and the first mesh's query
 * (0x48ece0: a segment from 1.5 above the hit down 1.5, radius, the triangle callback 0x4a2dd0, this) that writes the
 * vertices; none written: dead; ntri = vertices / 3. EAX: the vertices × 0xAAAAAAAB (the division's low half), 0 without a
 * mesh, the cast's AL (0) without a hit */
uint32_t xx_floor_setup(gxx *x, const gxx_floor_spec *s)
{
    gxx_floor *f = &x->u.floor;
    gray g;                                                             /* var_D8 */
    x->sub = 4;
    g_fxnew.xx_live[4] += 1;
    if (!(*g_gxxnew.floor_guard & 1)) {
        *g_gxxnew.floor_guard |= 1;
        g_gxxnew.floor_down[0] = 0.0f;
        g_gxxnew.floor_down[1] = -5.0f;                                 /* .rdata 0x531368 */
        g_gxxnew.floor_down[2] = 0.0f;
    }
    ray_init(&g, s->at, g_gxxnew.floor_down);
    if (!ray_cast_c(&g)) {
        xx_dies(x);
        return 0;
    }
    memcpy(x->pos, g.hit, 12);
    f->list = s->list;
    f->mode = s->mode;
    f->rgb = s->rgba & 0xffffffu;
    f->delay = s->delay;
    f->n[0] = g.n[0];
    f->n[1] = g.n[1];
    f->end = xf32(s->end);
    f->n[2] = g.n[2];
    f->keep = s->keep;
    f->white = s->white;
    f->hits = s->hits;
    f->cap = 0x87;
    f->alpha = xf32(g_u8f[s->rgba >> 24]);
    uint8_t *blk = g_sys.new_arr(0xec4);
    f->block = blk;
    f->verts = blk;
    f->weight = (float *)(blk + f->cap * 24u);
    f->radius = xf32(s->radius);
    void *mesh = g_gobj.pool[GP_MESH].live[0];                          /* .data 0x559ef0 */
    if (!mesh) return 0;
    const uint32_t k = (uint32_t)crt_ftol(((long double)s->angle + QUARTER_PI) * K256);
    float c[3];                                                         /* var_18C */
    c[1] = x->pos[1];
    c[0] = x->pos[0];
    c[2] = x->pos[2];
    c[0] = xf32((long double)c[0] - (long double)g_cos256[k & 0xffu] * s->radius * RSQRT2);
    c[2] = xf32((long double)c[2] - (long double)g_cos256[(k - 64u) & 0xffu] * s->radius * RSQRT2);
    D3DXMatrixScaling((D3DXMATRIX *)f->m, s->radius, s->radius, s->radius);
    float nn[3];                                                        /* var_180 */
    nn[0] = xf32(-(long double)f->n[0]);
    nn[1] = xf32(-(long double)f->n[1]);
    nn[2] = xf32(-(long double)f->n[2]);
    D3DXMATRIX r __attribute__((aligned(16)));                          /* var_170 */
    mat_axis_angle(&r._11, nn, s->angle);
    D3DXMatrixMultiply((D3DXMATRIX *)f->m, (D3DXMATRIX *)f->m, &r);
    f->m[12] = c[0];
    f->m[13] = c[1];
    f->m[14] = c[2];
    D3DXMatrixInverse((D3DXMATRIX *)f->m, NULL, (D3DXMATRIX *)f->m);
    c[1] = xf32((long double)g.hit[1] + 1.5);                           /* .rdata 0x52fde8 */
    c[0] = g.hit[0];
    nn[0] = 0.0f;
    c[2] = g.hit[2];
    nn[1] = -1.5f;                                                      /* .rdata 0x5332b4 */
    nn[2] = 0.0f;
    gdecal_q q __attribute__((aligned(16)));                            /* var_130 */
    area_ray_init(&q, c, nn, s->radius, (int32_t)(uintptr_t)g_gxxnew.floor_tris, (int32_t)(uintptr_t)x);
    g_gxxnew_calls.floor_query(mesh, &q);
    if (!f->nvert) xx_dies(x);
    f->ntri = f->nvert / 3u;
    return f->nvert * 0xaaaaaaabu;
}

/* a decal vertex's weight: a = (y − y0) × 2 (a float) within ±1.25 (each compare jnz / jp on unordered: NaN kept), w = 1 −
 * |a| (a float) within [0, 1] (NaN kept), × k (a float) */
static float decal_weight(float y, float y0, float k)
{
    float a = xf32(((long double)y - y0) * 2.0);                        /* fmul qword .rdata 0x52e900 */
    if (a > 1.25f) a = 1.25f;                                           /* .rdata 0x531084 */
    else if (a < -1.25f) a = -1.25f;                                    /* .rdata 0x534a98 */
    a = xf32(__builtin_fabsl(a));
    float w = xf32(1.0L - (long double)a);
    if (w > 1.0f) w = 1.0f;
    else if (w < 0.0f) w = 0.0f;
    return xf32((long double)w * k);
}

/* FUN_004a2dd0 / YSF_004e9130 (cdecl; the decal query's callback, x = 0x4aa2c0's GoXx): with room for 3 vertices (cap − nvert, signed),
 * every listed triangle's mark cleared, then each one not yet marked marked and kept when (pos y + 0.75, a float) − its
 * centre's y lies in [−2, 2] (fcom test 5 jnp / test 41h jz: NaN kept) and its corners through the decal's frame (D3DX; x, z
 * its u, v) are neither all u < 0 nor all u > 1, nor all v (each compare jnz / jp on unordered: a NaN never culls): at nvert
 * its corners (dwords), u, v and weights (decal_weight about pos y, k 0.8745 — 0.4824 with +0x1AD); nvert + 3, done below
 * room for 3 more. Retail's EAX (the GoXx without room at the start, nvert when the room runs out, else n) goes back through
 * 0x48ece0 to 0x4aa2c0, which ignores it */
void xx_decal_tris(const gcpair *pairs, uint32_t n, void *user)
{
    gxx *x = user;
    gxx_floor *f = &x->u.floor;
    if ((int32_t)(f->cap - f->nvert) < 3) return;
    const float h = xf32((long double)x->pos[1] + 0.75);               /* var_44 (.rdata 0x52f928) */
    const float y0 = x->pos[1];                                         /* var_54 (fld / fstp) */
    const float k = f->faint ? 0x1.ededeep-2f : 0x1.bfbfc0p-1f;        /* var_60: .rdata 0x534a9c / 0x534aa0 */
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t j = 0; j < pairs[i].n; j++) pairs[i].tris[j]->mark = 0;
    const D3DXMATRIX *M = (const D3DXMATRIX *)f->m;
    for (uint32_t i = 0; i < n; i++) {
        gtri *const *T = pairs[i].tris;
        const uint32_t cnt = pairs[i].n;
        for (uint32_t j = 0; j < cnt; j++) {
            gtri *t = T[j];
            if (t->mark) continue;
            t->mark = 1;
            const float d = xf32((long double)h - t->center[1]);
            if (d < -2.0f) continue;                                    /* .rdata 0x532360 */
            if (d > 2.0f) continue;                                     /* .rdata 0x52eb18 */
            const float *cn[3] = { t->v[0], t->v[1], t->pl.p };
            D3DXVECTOR3 p[3];                                           /* var_24 / var_18 / var_C */
            for (int q = 0; q < 3; q++) D3DXVec3TransformCoord(&p[q], (const D3DXVECTOR3 *)cn[q], M);
            if (p[0].x < 0.0f && p[1].x < 0.0f && p[2].x < 0.0f) continue;
            if (p[0].x > 1.0f && p[1].x > 1.0f && p[2].x > 1.0f) continue;
            if (p[0].z < 0.0f && p[1].z < 0.0f && p[2].z < 0.0f) continue;
            if (p[0].z > 1.0f && p[1].z > 1.0f && p[2].z > 1.0f) continue;
            rvert24 *v = (rvert24 *)f->verts + f->nvert;
            float *w = f->weight + f->nvert;
            for (int q = 0; q < 3; q++) {
                memcpy(&v[q].x, cn[q], 12);
                w[q] = decal_weight(v[q].y, y0, k);
                memcpy(&v[q].u, &p[q].x, 4);
                memcpy(&v[q].v, &p[q].z, 4);
            }
            f->nvert += 3;
            if ((int32_t)(f->cap - f->nvert) < 3) return;
        }
    }
}

/* FUN_004a8250 / YSF_004e3600: sub 1 (a dropped item) from its spec, counted ([1]) and airborne (0x5b8fa0) — the point (dwords); the
 * velocity: the angle × 256 / 2π through ftol, cos / sin × speed, vy; tex / mode, shadow colour 0, the colour's low 24 bits,
 * delay / bits / drop colour / id / slot, end, ground 0, spin, size × 0.315; kind — 1 (swaying): the velocity's x / z × 0.35;
 * bits 0x10: landed; a 15-bit draw: bit 14 spin × −1, the blink phase its bits 8..9; base and prev the point; the strip
 * zeroed (0x60), its colours white, uv (0,0) (0,1) (1,0) (1,1); the drop colour 0 for a swaying drop, a zero colour or
 * blood below 2 */
void xx_item_setup(gxx *x, const gxx_item_spec *s)
{
    gxx_item *it = &x->u.item;
    x->sub = 1;
    g_fxnew.xx_live[1] += 1;
    *g_gxx.airborne += 1;
    memcpy(x->pos, s->pos, 12);
    const uint32_t k = (uint32_t)crt_ftol((long double)s->angle * K256);
    x->vel[0] = xf32((long double)g_cos256[k & 0xffu] * s->speed);
    x->vel[2] = xf32((long double)g_cos256[(k - 64u) & 0xffu] * s->speed);
    x->vel[1] = xf32(s->vy);
    it->tex = s->tex;
    it->mode = s->mode;
    it->shadow_color = 0;
    it->color = s->color & 0xffffffu;
    it->delay = s->delay;
    it->bits = s->bits;
    it->drop_arg = s->drop_arg;
    it->id = s->id;
    it->slot = s->slot;
    it->end = xf32(s->end);
    it->ground = 0.0f;
    it->spin = xf32(s->spin);
    it->size = xf32((long double)s->size * 0x1.428f5cp-2);             /* .rdata 0x534c38 (double)0.315f */
    it->kind = s->kind;
    if (it->kind == 1) {
        x->vel[0] = xf32((long double)x->vel[0] * K035);
        x->vel[2] = xf32(K035 * (long double)x->vel[2]);
    }
    if (it->bits & 0x10) it->landed = 1;
    const uint32_t r = random_u15();
    if (r & 0x4000) it->spin = xf32((long double)it->spin * opaque(-1.0L));   /* .rdata 0x52ff68 */
    it->blink = (uint8_t)(((int32_t)r >> 8) & 3);
    memcpy(it->base, x->pos, 12);
    memcpy(it->prev, x->pos, 12);
    memset(it->v, 0, 0x60);
    it->v[1].v = 1.0f;
    it->v[2].u = 1.0f;
    it->v[3].u = 1.0f;
    it->v[3].color = 0xffffffffu;
    it->v[3].v = 1.0f;
    it->v[2].color = 0xffffffffu;
    it->v[1].color = 0xffffffffu;
    it->v[0].color = 0xffffffffu;
    if (it->kind == 1 || !(it->drop_arg & 0xffffffu) || *g_gxxnew.blood < 2) it->drop_arg = 0;
}
/* FUN_004a7dd0: n drifting particles (dust; sub 0, 0x4a1390) — the image texture tex, mode 0x46C1 when add else 0x4641,
 * layer 9 under water (else 11), colour rgba, depth −0.25 × size, keys 5 / 18, sizes size/2, size, 0.75 size, size/2, alpha
 * keys 0.5, 1, 0.5, 0, drag. Each: an angle random_f × 2π − π/2 (each a float) through ftol into the table (c, s); a
 * distance q + random_f × (spread − q), q = spread/4 (each a float); the point at + distance × (c, 0, s), y at's; the
 * velocity (c, 0, s) × speed; the turn random_f × 2π; end random_mod(life + 1) + 24; then the delay + step. None made
 * when the pool is full (stops). EAX: the last 0x4a1390's, 0 at a full pool, the layer with n 0 */
void *xx_dust(uint32_t n, int32_t tex, uint32_t rgba, int32_t add, int32_t step, int32_t life, const float *at, float size,
              float spread, float speed, float drag, int32_t under)
{
    gxx_drift_spec sp;                                                  /* var_78 */
    memset(&sp, 0, sizeof sp);
    sp.key = (uint32_t)(uintptr_t)g_imgtex[tex];
    sp.mode = add ? 0x46c1u : 0x4641u;
    sp.rgba = rgba;
    sp.depth = xf32(-0.25 * (long double)size);                        /* .rdata 0x5334a0 */
    sp.k1 = 5.0f;                                                       /* .rdata 0x5312dc */
    sp.k2 = 18.0f;                                                      /* .rdata 0x532a44 */
    sp.layer = under == 0 ? 11u : 9u;
    const float h = xf32(0.5 * (long double)size);                     /* arg_4 (.rdata 0x52dab8) */
    sp.size[0] = h;
    sp.size[1] = xf32(size);
    sp.size[2] = xf32((long double)size * 0.75);                       /* .rdata 0x52f928 */
    sp.size[3] = h;
    sp.alpha[0] = 0.5f;                                                 /* .rdata 0x52c64c */
    sp.alpha[1] = 1.0f;
    sp.alpha[2] = 0.5f;
    sp.drag = xf32(drag);
    void *ret = (void *)(uintptr_t)sp.layer;
    for (uint32_t i = 0; i < n; i++) {
        gxx *x = xx_alloc();
        if (!x) return 0;
        const float a0 = xf32((long double)random_f() * TWO_PI);       /* arg_4 */
        const float a1 = xf32((long double)a0 - HALF_PI);
        const uint32_t k = (uint32_t)crt_ftol((long double)a1 * K256);
        sp.vel[0] = xf32(g_cos256[k & 0xffu]);
        sp.vel[2] = xf32(g_cos256[(k - 64u) & 0xffu]);
        sp.vel[1] = 0.0f;
        const float q = xf32((long double)spread * 0.25);              /* .rdata 0x52ec78 */
        const long double r = random_f();
        const float d = xf32((long double)spread - q);
        const float p = xf32(r * d);
        const float dist = xf32((long double)q + p);
        sp.pos[0] = xf32((long double)dist * sp.vel[0] + at[0]);
        sp.pos[2] = xf32((long double)dist * sp.vel[2] + at[2]);
        sp.pos[1] = xf32(at[1]);
        sp.vel[0] = xf32((long double)sp.vel[0] * speed);
        sp.vel[2] = xf32((long double)sp.vel[2] * speed);
        sp.angle = xf32((long double)random_f() * TWO_PI);
        sp.end = xf32(u2ld(random_mod((uint32_t)life + 1u)) + 24.0);  /* .rdata 0x52fbb0 */
        ret = (void *)(uintptr_t)xx_drift_setup(x, &sp);
        sp.delay += (uint32_t)step;
    }
    return ret;
}
/* FUN_004a80b0 / YSF_004e3400: a sparkle (sub 0, 0x4a1390) — image texture 0x1D0 (.data 0x5787a0), mode 0x46C1, colour 0xFFFFFF80, layer
 * 9 under water (else 11), depth −0.09, keys 5 / 12, sizes 0.18, 0.36, 0.27, 0.18, alpha keys 0.5, 1, 0.5, drag 0.001; the
 * velocity (fcos(ang), 0, fsin(ang)) × speed; at, y + 0.3; the turn random_f × 2π; end 18 */
#ifdef DE_GAME_YSF
void xx_sparkle(const float *at, float ang, float speed, int32_t water, int32_t item)   /* its colour by the item's number */
#else
void xx_sparkle(const float *at, float ang, float speed, int32_t water)
#endif
{
    gxx *x = xx_alloc();
    if (!x) return;
    gxx_drift_spec sp;                                                  /* var_78 */
    memset(&sp, 0, sizeof sp);
    sp.depth = -0.09f;                                                  /* .rdata 0x534c34 */
#ifdef DE_GAME_YSF
    sp.key = (uint32_t)(uintptr_t)g_imgtex[0x208];
#else
    sp.key = (uint32_t)(uintptr_t)g_imgtex[0x1d0];
#endif
    sp.k1 = 5.0f;                                                       /* .rdata 0x5312dc */
    sp.k2 = 12.0f;                                                      /* .rdata 0x52faa8 */
    sp.size[0] = 0.18f;                                                 /* .rdata 0x531088 */
    sp.mode = 0x46c1u;
#ifdef DE_GAME_YSF
    sp.rgba = (uint32_t)item - 24u <= 5 ? 0xff96e164u : (uint32_t)item - 30u <= 3 ? 0xffdcdcffu : (uint32_t)item - 34u <= 5 ? 0xff78ffffu : 0xffffff80u;
#else
    sp.rgba = 0xffffff80u;
#endif
    sp.size[1] = 0.36f;                                                 /* .rdata 0x534c30 */
    sp.size[2] = 0.27f;                                                 /* .rdata 0x534c2c */
    sp.size[3] = 0.18f;
    sp.layer = water == 0 ? 11u : 9u;
    sp.alpha[0] = 0.5f;
    sp.alpha[1] = 1.0f;
    sp.alpha[2] = 0.5f;
    sp.drag = 0.001f;                                                   /* .rdata 0x5311f0 */
    sp.vel[0] = xf32(x87_fcos(ang) * speed);
    sp.vel[2] = xf32(x87_fsin(ang) * speed);
    sp.vel[1] = 0.0f;
    memcpy(sp.pos, at, 12);
    sp.pos[1] = xf32((long double)sp.pos[1] + 0x1.333334p-2);           /* .rdata 0x5311d8 (double)0.3f */
    sp.angle = xf32((long double)random_f() * TWO_PI);
    sp.end = 18.0f;                                                     /* .rdata 0x532a44 */
    xx_drift_setup(x, &sp);
}

#ifndef DE_GAME_YSF
/* FUN_004a9f90: n bouncing trails (sub 3, 0x4a1540) — mode 0x146C1, colour 0xFFFFFFFF, width; each: the image texture tex,
 * end random_mod(life + 1) + 35, at, the angle / speed / vy random_range(a_lo, a_hi) / (sp_lo, sp_hi) / (vy_lo, vy_hi) in
 * that order, then the delay byte + step. Stops at a full pool. EAX: the last 0x4a1540's, 0 at a full pool; with n 0
 * retail's is its own spec's stack address (the memset's), the port's 0 */
void *xx_bounce_burst(uint32_t n, int32_t step, int32_t life, int32_t tex, float width, const float *at, float sp_lo, float sp_hi,
                      float vy_lo, float vy_hi, float a_lo, float a_hi)
{
    gxx_trail_spec sp;                                                  /* var_40 */
    memset(&sp, 0, sizeof sp);
    sp.width = xf32(width);
    sp.mode = 0x146c1u;
    sp.rgb = 0xffffffffu;
    void *ret = 0;
    for (uint32_t i = 0; i < n; i++) {
        gxx *x = xx_alloc();
        if (!x) return 0;
        sp.tex = (uint32_t)(uintptr_t)g_imgtex[tex];
        sp.end = xf32(u2ld(random_mod((uint32_t)life + 1u)) + 35.0);  /* .rdata 0x5316e8 */
        memcpy(sp.pos, at, 12);
        sp.angle = random_range(a_lo, a_hi);
        sp.speed = random_range(sp_lo, sp_hi);
        sp.vy = random_range(vy_lo, vy_hi);
        ret = (void *)(uintptr_t)xx_trail_setup(x, &sp);
        sp.delay += (uint8_t)step;
    }
    return ret;
}

#endif
/* FUN_004aa710 / YSF_004e9e20: a splash where `at` is over the map's water — only with the map's water (0x579944 == 1): a ray from at
 * (y + 20.05) down 50 (.data 0x5677cc) at col_b (0x437970); no hit: AL 0. The same ray at col_c (0x437bd0): a hit above
 * the water's (the col_b hit's y below col_c's — fcompp test 5 jp: equal / NaN still splash): AL 0. Else n drifting
 * particles (sub 0, 0x4a1390): image texture 0x192 (.data 0x5786a8), mode 0x4641, layer 9, colour rgba; each a size s =
 * random_range(lo, hi) inlined, t = 0.75 s (sizes t/2, 0.75 t, t, 1.25 t; keys 35 / 158; alpha 0.5, 1, 0.05), at + the
 * ring 0x449c30 (0 .. 2r), y at's but at most the water's − 0.35 (fcom test 5 jp: not below / NaN keep y), the turn
 * random_f × 2π, end random_mod(4 life + 1) + 254, then the delay + 4 step. AL: the col_b cast's (1 at a full pool) */
uint8_t xx_splash(uint32_t n, uint32_t rgba, int32_t step, int32_t life, float lo, float hi, const float *at, float r)
{
    gray g1, g2;                                                        /* var_190, var_D0 */
    float v[3];                                                         /* var_20C */
    if (*g_map_z != 1) return 0;
    v[1] = at[1];
    v[1] = xf32((long double)v[1] + 0x1.40ccccp+4);                     /* .rdata 0x534c90 (double)20.05f */
    v[0] = at[0];
    v[2] = at[2];
    ray_init(&g1, v, g_gxx.down);
    const uint8_t res = ray_cast_b(&g1);                                /* var_211 */
    if (!res) return 0;
    ray_init(&g2, v, g_gxx.down);
    if (ray_cast_c(&g2) && g1.hit[1] < g2.hit[1]) return 0;            /* fcompp test 5 jp: NaN splashes */
    gxx_drift_spec sp;                                                  /* var_1FC */
    memset(&sp, 0, sizeof sp);
    const float r2 = xf32((long double)r + r);                          /* arg_1C */
#ifdef DE_GAME_YSF
    sp.key = (uint32_t)(uintptr_t)g_imgtex[0x1ca];
#else
    sp.key = (uint32_t)(uintptr_t)g_imgtex[0x192];
#endif
    sp.mode = 0x4641u;
    sp.layer = 9;
    const uint32_t m = (uint32_t)life * 4u + 1u;                        /* ebp */
    sp.unk_14 = 1;
    for (uint32_t i = 0; i < n; i++) {
        gxx *x = xx_alloc();
        if (!x) return 1;
        const long double rr = random_f();
        sp.rgba = rgba;
        const float d = xf32((long double)hi - lo);
        const float p = xf32(rr * d);
        const float s = xf32((long double)lo + p);
        const float t = xf32((long double)s * 0.75);                   /* .rdata 0x52f928 */
        sp.k1 = 35.0f;                                                  /* .rdata 0x52ff88 */
        sp.k2 = 158.0f;                                                 /* .rdata 0x534c88 */
        sp.size[0] = xf32(0.5 * (long double)t);                       /* .rdata 0x52dab8 */
        sp.size[1] = xf32((long double)t * 0.75);
        sp.size[2] = t;
        sp.size[3] = xf32((long double)t * 1.25);                      /* .rdata 0x534c08 */
        sp.alpha[0] = 0.5f;
        sp.alpha[1] = 1.0f;
        sp.alpha[2] = 0.05f;                                            /* .rdata 0x5307f4 */
        rand_ring_xz(&sp.pos[0], &sp.pos[2], 0.0f, r2);
        sp.pos[0] = xf32((long double)at[0] + sp.pos[0]);
        sp.pos[2] = xf32((long double)at[2] + sp.pos[2]);
        sp.pos[1] = xf32(at[1]);
        const float w = xf32((long double)g1.hit[1] - K035);           /* var_210 */
        if (w < sp.pos[1]) sp.pos[1] = w;                               /* fcom test 5 jp: NaN keeps y */
        sp.angle = xf32((long double)random_f() * TWO_PI);
        sp.end = xf32(u2ld(random_mod(m)) + 254.0);                    /* .rdata 0x534c80 */
        xx_drift_setup(x, &sp);
        sp.delay += (uint32_t)step * 4u;
    }
    return res;
}

/* FUN_004aaa60 / YSF_004ea160: blood — first the splash 0x4aa710 (n, rgb, step, life, lo, hi, at, r): it made one (AL): that. Else n
 * decals (sub 4, 0x4aa2c0): mode 0x24641, colour rgb, keep / white (bit 0 of each); each: list (the next word >> 16) % 3,
 * end random_mod(life + 1) + 250; white: list 0, end + 450, hits; else hits for list < 3 with rgb & 0xF0F0F0 and blood
 * above 1, and blood ≥ 2: end + 120; at + 0x449bb0's direction × random_range(0, r) (inlined), y + 0.25; the turn random_f
 * × 2π − π (each a float); radius random_range(lo, hi); then the delay byte + step. Stops at a full pool (AL 0). AL n's
 * low byte (the counter) — with n 0 retail's is its spec's stack address's (the memset's EAX), the port's 0 */
uint8_t xx_blood(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r, int32_t keep,
                 int32_t white)
{
    const uint8_t al = xx_splash(n, rgb, step, life, lo, hi, at, r);
    if (al) return al;
    gxx_floor_spec sp;                                                  /* var_38 */
    memset(&sp, 0, sizeof sp);
    sp.keep = (uint8_t)(keep & 1);
    sp.white = (uint8_t)(white & 1);
    if (!n) return 0;
    for (uint32_t i = 0; i < n; i++) {                                  /* var_40 */
        gxx *x = xx_alloc();
        if (!x) return 0;
        const uint32_t list = (random_u32() >> 16) % 3u;
        sp.mode = 0x24641u;
        sp.list = list;
        sp.rgba = rgb;
        sp.end = xf32(u2ld(random_mod((uint32_t)life + 1u)) + 250.0);  /* .rdata 0x52ebc8 */
        if (sp.white) {
            sp.list = 0;
#ifndef DE_GAME_YSF
            sp.end = xf32((long double)sp.end + 450.0);                /* .rdata 0x534ca0 */
#endif
            sp.hits = 1;
        } else {
            const uint8_t b = *g_gxxnew.blood;
            sp.hits = 0;
            if (list < 3 && (rgb & 0xf0f0f0u) && b > 1) sp.hits = 1;
            if (b >= 2) sp.end = xf32((long double)sp.end + 120.0);    /* .rdata 0x534c98 */
        }
        rand_dir_xz(&sp.at[0], &sp.at[2], random_range(0.0f, r));
        sp.at[0] = xf32((long double)at[0] + sp.at[0]);
        sp.at[1] = xf32((long double)at[1] + 0.25);                    /* .rdata 0x52ec78 */
        sp.at[2] = xf32((long double)at[2] + sp.at[2]);
        const float a = xf32((long double)random_f() * TWO_PI);        /* var_3C */
        sp.angle = xf32((long double)a - PI_D);
        sp.radius = random_range(lo, hi);
        g_gxxnew_calls.blood_floor(x, &sp);
        sp.delay += (uint8_t)step;
    }
    return (uint8_t)n;
}

/* FUN_004aace0 / YSF_004ea390: a drip of blood — the splash 0x4aa710 (1, rgb, 0, life, lo, hi, at, 0.2): AL. Else a decal (sub 4,
 * 0x4aa2c0): list 1 + bit 16 of the next word, mode 0x24641, colour rgb, end (random_mod(life + 1) + 250, + 120 with blood
 * ≥ 2) × 0.75, at, the turn random_f × 2π − π, radius random_range(lo, hi). AL 0 at a full pool; after the decal retail's
 * is 0x4aa2c0's EAX (here its low byte; callers ignore it) */
uint8_t xx_drip(uint32_t rgb, int32_t life, float lo, float hi, const float *at)
{
    const uint8_t al = xx_splash(1, rgb, 0, life, lo, hi, at, 0.2f);   /* .rdata 0x531350 */
    if (al) return al;
    gxx_floor_spec sp;                                                  /* var_38 */
    memset(&sp, 0, sizeof sp);
    gxx *x = xx_alloc();
    if (!x) return 0;
    sp.list = ((random_u32() >> 16) & 1u) + 1u;
    sp.mode = 0x24641u;
    sp.rgba = rgb;
    float e = xf32(u2ld(random_mod((uint32_t)life + 1u)) + 250.0);     /* var_10 (.rdata 0x52ebc8) */
    if (*g_gxxnew.blood >= 2) e = xf32((long double)e + 120.0);        /* .rdata 0x534c98 */
    sp.end = xf32((long double)e * 0.75);                              /* .rdata 0x52f928 */
    memcpy(sp.at, at, 12);
    const float a = xf32((long double)random_f() * TWO_PI);            /* var_3C */
    sp.angle = xf32((long double)a - PI_D);
    sp.radius = random_range(lo, hi);
    return (uint8_t)g_gxxnew_calls.drip_floor(x, &sp);
}

/* FUN_004aae70 / YSF_004ea510: a footprint (sub 4, 0x4aa2c0): keep bit 0 of `keep`; list foot + 5, mode 0x24641, colour rgba, end 250, at
 * pos (+ 0, + 0.25, + 0: each a float), the turn angle + π/2, radius scale */
void xx_footprint(int32_t foot, uint32_t rgba, float scale, const float *pos, float angle, int32_t keep)
{
    gxx_floor_spec sp;                                                  /* var_38 */
    memset(&sp, 0, sizeof sp);
    sp.keep = (uint8_t)(keep & 1);
    gxx *x = xx_alloc();
    if (!x) return;
    sp.end = 250.0f;                                                    /* .rdata 0x534ca8 */
    sp.list = (uint32_t)foot + 5u;
    sp.rgba = rgba;
    sp.at[0] = xf32((long double)pos[0] + sp.at[0]);
    sp.mode = 0x24641u;
    sp.at[1] = xf32((long double)pos[1] + 0.25);                       /* .rdata 0x52ec78 */
    sp.at[2] = xf32((long double)pos[2] + sp.at[2]);
    sp.angle = xf32((long double)angle + HALF_PI);
    sp.radius = xf32(scale);
    g_gxxnew_calls.print_floor(x, &sp);
}

/* FUN_004a8460 / YSF_004e52e0 (no slots; 49 swaying images; no faster ids): `count` dropped items (sub 1, 0x4a8250) of the ids[0..n) — mode 0x14641, colour white, bits, drop colour
 * rgb, slot −1, spin, size; the end's base 90 (bits 4: 690; else blood ≥ 2: 105). The ids copied onto the stack (alloca) and
 * shuffled each time the cursor is back at 0: n swaps of [r % n] with [(r % n >> 16) % n] (r the next word: the second
 * index derived from the first, 0 below 65536 ids). Each item: id = the next id, its image texture base + id, kind 1 when
 * base + id is one of .data 0x568cd4's 27 (swaying), the slot slots[i] when given, at, end random_mod(life + 1) + the base,
 * the angle / speed / vy random_range (a_lo, a_hi) / (sp_lo, sp_hi) / (vy_lo, vy_hi) in that order — ids 0x10E..0x112: the
 * speed × 3, y + 0.35 —; then the delay byte + step, the cursor wrapped at n. Stops at a full pool. (With n 0 retail reads
 * the stack word under its empty copy, its EH cookie, as the id; the port's buffer holds a 0 there.) */
void xx_items(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at,
#ifdef DE_GAME_YSF
              float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb)
#else
              float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb,
              const int32_t *slots)
#endif
{
    gxx_item_spec sp;                                                   /* var_64 */
    memset(&sp, 0, sizeof sp);
    sp.spin = xf32(spin);
    sp.size = xf32(size);
    float end0 = 90.0f;                                                 /* var_20 (.rdata 0x5304cc) */
    sp.mode = 0x14641u;
    sp.color = 0xffffffffu;
    sp.bits = (uint8_t)bits;
    sp.drop_arg = rgb;
    sp.slot = -1;
    if (bits & 4)
        end0 = 690.0f;                                                  /* .rdata 0x534c44 */
    else if (*g_gxxnew.blood >= 2)
        end0 = 105.0f;                                                  /* .rdata 0x534c40 */
    uint32_t cur = 0;                                                   /* var_18 */
    int32_t buf[n ? n : 1];                                             /* the alloca */
    buf[0] = 0;
    for (uint32_t i = 0; i < count; i++) {                              /* var_24 */
        gxx *x = xx_alloc();
        if (!x) return;
        if (cur == 0 && n > 0) {
            memcpy(buf, ids, n * 4u);
            for (uint32_t left = n; left; left--) {
                const uint32_t a = crandom_next(g_crandom) % n;
                const uint32_t b = (a >> 16) % n;
                const int32_t t = buf[a];
                buf[a] = buf[b];
                buf[b] = t;
            }
        }
        const int32_t id = buf[cur++];
        const uint32_t tx = (uint32_t)base + (uint32_t)id;
        sp.tex = g_imgtex[tx];
        sp.id = (uint32_t)id;
        sp.kind = 0;
#ifdef DE_GAME_YSF
        for (int k = 0; k < 49; k++)
#else
        if (slots) sp.slot = slots[i];
        for (int k = 0; k < 27; k++)
#endif
            if (tx == g_gxxnew.sway_tex[k]) {
                sp.kind = 1;
                break;
            }
        const uint32_t u = (crandom_next(g_crandom) >> 1) % ((uint32_t)life + 1u);
        sp.pos[0] = at[0];
        sp.pos[1] = at[1];
        sp.end = xf32(u2ld(u) + end0);
        sp.pos[2] = at[2];
        sp.angle = random_range(a_lo, a_hi);
        sp.speed = random_range(sp_lo, sp_hi);
        sp.vy = random_range(vy_lo, vy_hi);
#ifndef DE_GAME_YSF
        if ((uint32_t)id - 0x10eu <= 4u) {
            sp.speed = xf32((long double)sp.speed * 3.0);              /* .rdata 0x52ddc0 */
            sp.pos[1] = xf32((long double)sp.pos[1] + K035);
        }
#endif
        xx_item_setup(x, &sp);
        sp.delay += (uint8_t)step;
        if (cur >= n) cur = 0;
    }
}

/* FUN_004a87a0 / YSF_004e56e0 (from 0x270): `count` pickups of ids[0..n) at `at` (0x4a8460: image textures from 0x238, delay step 2, life 1, bits 5 —
 * 0xD with c — | 0x10 with d, size 0.9, spin 0.45 with `spin` (else 0), speed 0.01..0.045, vy 0.04..0.065, angle −π..π,
 * no drop colour, no slots) */
void xx_pickups(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t spin, int32_t c, int32_t d)
{
    int32_t bits = c ? 0xd : 5;
    if (d) bits |= 0x10;
    const float s = spin ? 0.45f : 0.0f;                                /* .rdata 0x52c0bc, written over arg_14 */
#ifdef DE_GAME_YSF
    xx_items(ids, n, 0x270, count, 2, 1, bits, at, 0.9f, s, 0.01f, 0.045f, 0.04f, 0.065f, -0x1.921fb6p+1f, 0x1.921fb6p+1f, 0);
#else
    xx_items(ids, n, 0x238, count, 2, 1, bits, at, 0.9f, s, 0.01f, 0.045f, 0.04f, 0.065f, -0x1.921fb6p+1f, 0x1.921fb6p+1f, 0, 0);
#endif
}

/* FUN_004a8850 / YSF_004e5790 (from 0x31): the same from image textures 0x35 (bits 8 with c, | 0x10 with d; size 1, speed 0.02..0.09, vy 0.04..0.09) with
 * the drop colour rgb */
void xx_pickups_rgb(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t spin, int32_t c, int32_t d, uint32_t rgb)
{
    int32_t bits = c ? 8 : 0;
    if (d) bits |= 0x10;
    const float s = spin ? 0.45f : 0.0f;                                /* .rdata 0x52c0bc, written over arg_14 */
#ifdef DE_GAME_YSF
    xx_items(ids, n, 0x31, count, 2, 1, bits, at, 1.0f, s, 0.02f, 0.09f, 0.04f, 0.09f, -0x1.921fb6p+1f, 0x1.921fb6p+1f, rgb);
#else
    xx_items(ids, n, 0x35, count, 2, 1, bits, at, 1.0f, s, 0.02f, 0.09f, 0.04f, 0.09f, -0x1.921fb6p+1f, 0x1.921fb6p+1f, rgb, 0);
#endif
}

#ifndef DE_GAME_YSF
/* 0x4ab970's shared spec: colour, depth −1 × size, keys, sizes size/2, size, 0.75 size, size/2, alpha keys 0.5, 1, 0.5, 0,
 * drag; flip (modes 0 / 1): its static toggled */
static void puffs_spec(gxx_puff_spec *sp, int32_t rgba, float size, float drag, float k1, float k2, int32_t *flip)
{
    sp->rgba = (uint32_t)rgba;
    sp->depth = xf32(opaque(-1.0L) * size);                            /* .rdata 0x52ff68 */
    if (flip) *flip = *flip == 0;
    sp->k1 = k1;
    sp->k2 = k2;
    const float h = xf32(0.5 * (long double)size);                     /* arg_8 */
    sp->size[0] = h;
    sp->size[1] = xf32(size);
    sp->size[2] = xf32((long double)size * 0.75);
    sp->size[3] = h;
    sp->alpha[0] = 0.5f;
    sp->alpha[1] = 1.0f;
    sp->alpha[2] = 0.5f;
    sp->drag = xf32(drag);
}

/* one puff of 0x4ab970: the velocity (fcos(a), 0, fsin(a)) × speed, the point at + it (y + 0.0: .rdata 0x52d028, a double),
 * end random_mod(life + 1) + 30, sub 19 (0x4a1d30) */
static void puff_one(gxx *x, gxx_puff_spec *sp, float a, const float *at, float speed, int32_t life)
{
    sp->vel[0] = xf32(x87_fcos(a) * speed);
    sp->vel[2] = xf32(x87_fsin(a) * speed);
    memcpy(sp->pos, at, 12);
    sp->vel[1] = 0.0f;
    sp->pos[0] = xf32((long double)sp->pos[0] + sp->vel[0]);
    sp->pos[1] = xf32((long double)sp->pos[1] + 0.0);
    sp->pos[2] = xf32((long double)sp->pos[2] + sp->vel[2]);
    sp->end = xf32(u2ld(random_mod((uint32_t)life + 1u)) + 30.0);     /* .rdata 0x530988 */
    xx_puff_setup(x, sp);
}

/* FUN_004ab970: n puffs (sub 19, 0x4a1d30) of image texture tex, mode 0x46C1, around yaw by mode — 0 (keys 3 / 6; toggles
 * 0x5b9054): a fan, k = 1 + the 15-bit draw % 4, the i-th at yaw + deg((n/2 − i)·k), the sign flipped while the static is 0;
 * 1 (keys 5 / 18; toggles 0x5b9050, unread): all at yaw + deg(10 − draw % 20); 2 (keys 5 / 18): each at yaw + deg(60 − its
 * own draw % 120); others none (deg: 0x446eb0); each then the delay + step. Stops at a full pool */
void xx_puffs(int32_t mode, uint32_t n, int32_t tex, int32_t rgba, int32_t step, int32_t life, const float *at, float yaw, float size,
              float speed, float drag)
{
    gxx_puff_spec sp;                                                   /* var_70 */
    memset(&sp, 0, sizeof sp);
    sp.key = (uint32_t)(uintptr_t)g_imgtex[tex];
    sp.mode = 0x46c1u;
    if (mode == 0) {
        puffs_spec(&sp, rgba, size, drag, 3.0f, 6.0f, g_gxxnew.flip_a); /* .rdata 0x531298, 0x53116c */
        const int32_t k = (int32_t)random_u15() % 4 + 1;                /* arg_0 */
        for (uint32_t i = 0; i < n; i++) {
            gxx *x = xx_alloc();
            if (!x) return;
            uint32_t d = ((n >> 1) - i) * (uint32_t)k;
            if (*g_gxxnew.flip_a == 0) d = 0u - d;
            const float a = xf32((long double)ang_from_deg((int32_t)d) + yaw);   /* arg_8 */
            puff_one(x, &sp, a, at, speed, life);
            sp.delay += (uint32_t)step;
        }
    } else if (mode == 1) {
        puffs_spec(&sp, rgba, size, drag, 5.0f, 18.0f, g_gxxnew.flip_b);
        const float dd = xf32(-(long double)ang_from_deg(10 - (int32_t)random_u15() % 20));   /* arg_0 */
        for (uint32_t i = 0; i < n; i++) {
            gxx *x = xx_alloc();
            if (!x) return;
            const float a = xf32((long double)yaw - dd);              /* arg_8 */
            puff_one(x, &sp, a, at, speed, life);
            sp.delay += (uint32_t)step;
        }
    } else if (mode == 2) {
        puffs_spec(&sp, rgba, size, drag, 5.0f, 18.0f, 0);
        for (uint32_t i = 0; i < n; i++) {
            gxx *x = xx_alloc();
            if (!x) return;
            const float a = xf32((long double)ang_from_deg(60 - (int32_t)random_u15() % 120) + yaw);   /* arg_8 */
            puff_one(x, &sp, a, at, speed, life);
            sp.delay += (uint32_t)step;
        }
    }
}

#endif
#ifdef DE_GAME_YSF
void yxx_light_init(void *x, const void *rec);      /* YSF_004edf40 (ysf/effect.c) */
#define xx_light_init yxx_light_init
#define WADE_MOTION 0x10d
#else
#define WADE_MOTION 0x105
#endif
/* FUN_004ae9d0 / YSF_004f34c0: sub 10 (a blow) from genemy_e.h's 13-dword spec, counted ([10]) — the spec copied to +0x160, the point,
 * c / s = fcos / fsin(ang) (floats), n = i10 · i12 + 1, atk_add = f5, the owner's stats (+0xD4, 0x34) when there is one;
 * then the point + (i12 >> 1) × f3 along (c, s) (a float), y − 0.75, kept at +0x1AC. The owner (no NULL check) in motion
 * 0x10C: a light GoXx (sub 20, 0x4a1ec0) at the point from the static keys .data 0x568d60 — set only on the first call
 * (guard 0x5b905c): a = b = (v, 1 + v, v) with v 0 / 0.75 / 1.5 / 5 by the third sword's level (0x579ccc: ≥ 2 / 6 / 10),
 * durations 3 and n − 3, light 0, no loop. EAX: the light + 0x160 (0x4a1ec0's), 0 at a full pool, the owner without it */
void *xx_blow_setup(void *xx, const struct gee_xspec *spec)
{
    gxx *x = xx;
    gxx_blow *b = &x->u.blow;
    x->sub = 10;
    g_fxnew.xx_live[10]++;
    memcpy(b, spec, 0x34);
    memcpy(x->pos, spec->pos, 12);
    b->c = xf32(x87_fcos(b->ang));
    b->s = xf32(x87_fsin(b->ang));
    b->n = (uint32_t)b->i10 * (uint32_t)b->i12 + 1u;
    x->atk_add = xf32(b->f5);
#ifdef DE_GAME_YSF
    if (b->owner) memcpy((uint8_t *)x + 0xd4, (const uint8_t *)b->owner + 0xd4, 0x3c);
#else
    if (b->owner) memcpy((uint8_t *)x + 0xd4, (const uint8_t *)b->owner + 0xd4, 0x34);
#endif
    const float h = xf32(u2ld((uint32_t)b->i12 >> 1) * b->f3);         /* arg_0 */
    x->pos[0] = xf32((long double)b->c * h + x->pos[0]);
    x->pos[2] = xf32((long double)h * b->s + x->pos[2]);
    x->pos[1] = xf32((long double)x->pos[1] - 0.75);                   /* .rdata 0x52f928 */
    memcpy(b->at, x->pos, 12);
    const gplayer *own = spec->owner;
#ifdef DE_GAME_YSF
    if (own->spr.id != 0x10c) return (void *)own;
    float v = 0.0f;                                                     /* (no sword levels here) */
#else
    if (own->spr.id != 0x10c) return (void *)own;
    float v = 0.0f;                                                     /* arg_0 */
    const int32_t lv = g_ps_update.sword_lv[2];
    if (lv >= 2) v = 0.75f;                                             /* .rdata 0x52dd54 */
    if (lv >= 6) v = 1.5f;                                              /* .rdata 0x52c0b8 */
    if (lv >= 10) v = 5.0f;                                             /* .rdata 0x5312dc */
#endif
    gxx *l = xx_alloc();
    if (!l) return 0;
    b->light = l;
    if (!(*g_gxxnew.light_guard & 1)) {
        *g_gxxnew.light_guard |= 1;
        gxx_lightrec *r = g_gxxnew.light_rec;
        r->a[0] = v;
        r->dur[0] = 3;
        const float w = xf32(1.0 + (long double)v);                    /* .rdata 0x52c080 */
        r->a[1] = w;
        r->b[1] = w;
        r->a[2] = v;
        r->b[0] = v;
        r->b[2] = v;
        r->dur[1] = b->n - 3u;
        r->light = 0;
        r->loop = 0;
    }
    memcpy(l->pos, x->pos, 12);
    xx_light_init(l, g_gxxnew.light_rec);
    return (uint8_t *)l + 0x160;
}

/* FUN_004ae810 / YSF_004f3140: sub 12 (ripples where its owner wades) from its 1-dword spec, the owner, counted ([12]) — h 2.25, the
 * owner, frames 37, n 0, the owner's point (dwords). The owner in motion 0x105: h 10, frames 110, and a light GoXx (sub 20,
 * 0x4a1ec0) at the point from the static keys .data 0x568d10 — set only on the first call (guard 0x5b9058): a = b = (v,
 * 1 + v, v) with v 0 / 3 / 4 / 5 by the second sword's level (0x579cc8: ≥ 2 / 6 / 10), durations 25 and 40, light 0, no
 * loop. EAX: the owner's z bits (its last copy), 0 at a full pool, the light + 0x160 (0x4a1ec0's) */
void *xx_wade_setup(gxx *x, gplayer *const *owner)
{
    gxx_wade *w = &x->u.wade;
    x->sub = 12;
    g_fxnew.xx_live[12] += 1;
    gplayer *o = *owner;
    w->h = 2.25f;                                                       /* .rdata 0x531318 */
    w->owner = o;
    w->frames = 0x25;
    w->n = 0;
    memcpy(x->pos, o->pos, 12);
    uint32_t z;
    memcpy(&z, &o->pos[2], 4);
    if (w->owner->spr.id != WADE_MOTION) return (void *)(uintptr_t)z;
    w->h = 10.0f;                                                       /* .rdata 0x52ec60 */
    w->frames = 0x6e;
    gxx *l = xx_alloc();
    if (!l) return 0;
    float v = 0.0f;                                                     /* arg_0 */
#ifndef DE_GAME_YSF
    const int32_t lv = g_ps_update.sword_lv[1];
    if (lv >= 2) v = 3.0f;                                              /* .rdata 0x531298 */
    if (lv >= 6) v = 4.0f;                                              /* .rdata 0x52fbc8 */
    if (lv >= 10) v = 5.0f;                                             /* .rdata 0x5312dc */
#endif
    w->light = l;
    if (!(*g_gxxnew.wade_guard & 1)) {
        *g_gxxnew.wade_guard |= 1;
        gxx_lightrec *r = g_gxxnew.wade_rec;
        r->a[0] = v;
        r->dur[0] = 25;
        r->dur[1] = 40;
        r->light = 0;
        r->loop = 0;
        const float u = xf32(1.0 + (long double)v);                    /* .rdata 0x52c080 */
        r->a[1] = u;
        r->b[1] = u;
        r->a[2] = v;
        r->b[0] = v;
        r->b[2] = v;
    }
    memcpy(l->pos, x->pos, 12);
    xx_light_init(l, g_gxxnew.wade_rec);
    return (uint8_t *)l + 0x160;
}

/* FUN_0041fad0 / YSF_0040ac60: the rotation turning `axis` toward to − from — d = to − from (each a float), c = d × axis (each a float),
 * both normalised (0x4039a0); the angle acos(axis · d) (__CIacos: crtm.h; the dot and angle floats), s / c its fsin / fcos
 * (FUN_0041f710 / FUN_0041f720 inlined, floats), t = 1 − c kept in st; about c: rows (x·x·t + c, y·x·t − z·s, y·s + z·x·t, 0), (y·x·t + z·s,
 * y·y·t + c, y·z·t − x·s, 0), (z·x·t − y·s, y·z·t + x·s, t·z·z + c, 0), (0, 0, 0, 1) — each product left to right as retail's
 * fmuls, z·s, z·x·t and y·s through `fst qword` temporaries where retail reloads them; each element a float. EAX m */
float *mat_aim(float *m, const float *from, const float *axis, const float *to)
{
    float d[3], c[3];                                                   /* var_18 / var_C */
    d[0] = xf32((long double)to[0] - from[0]);
    d[1] = xf32((long double)to[1] - from[1]);
    d[2] = xf32((long double)to[2] - from[2]);
    c[0] = xf32((long double)d[1] * axis[2] - (long double)axis[1] * d[2]);
    c[1] = xf32((long double)d[2] * axis[0] - (long double)d[0] * axis[2]);
    c[2] = xf32((long double)d[0] * axis[1] - (long double)d[1] * axis[0]);
    vec3_normalize(c, c);
    vec3_normalize(d, d);
    const float dot = xf32((long double)axis[1] * d[1] + (long double)axis[0] * d[0] + (long double)d[2] * axis[2]);
    const float ang = xf32(crt_ci_acos(dot));                           /* __CIacos 0x4fa710 */
    const float s = xf32(x87_fsin(ang));                                /* arg_C */
    const float co = xf32(x87_fcos(ang));                               /* arg_4 */
    const long double t = 1.0L - (long double)co;                       /* fld1; fsubrp */
    const long double yxt = (long double)c[1] * c[0] * t;
    const long double yzt = (long double)c[1] * c[2] * t;
    const long double xs = (long double)c[0] * s;
    const long double zs = (long double)c[2] * s;
    const long double ys = (long double)c[1] * s;
    const double q1 = d64(zs);                                          /* var_18 */
    const double q2 = d64((long double)c[2] * c[0] * t);                /* var_24 */
    const double q3 = d64(ys);                                          /* var_C */
    m[0] = xf32((long double)c[0] * c[0] * t + co);
    m[1] = xf32(yxt - zs);
    m[2] = xf32(ys + q2);
    m[3] = 0.0f;
    m[4] = xf32(yxt + q1);
    m[5] = xf32((long double)c[1] * c[1] * t + co);
    m[6] = xf32(yzt - xs);
    m[7] = 0.0f;
    m[8] = xf32((long double)q2 - q3);
    m[9] = xf32(yzt + xs);
    m[10] = xf32(t * ((long double)c[2] * c[2]) + co);
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[15] = 1.0f;
    return m;
}
#ifdef DE_GAME_YSF
#define HIT_NEXT(x) (*(gcoll **)(void *)((uint8_t *)(x) + 0x138))   /* gxx.h's hit fields 8 bytes further on */
#else
#define HIT_NEXT(x) ((x)->hit_next)
#endif

/* FUN_004b75f0 / YSF_00501720: sub 16 (an attack area / a weak spot) from its 5-dword spec, counted ([16]) — boss, one, quiet; the contact
 * list's 10 slots at +0x17C; its volume live (0x88), mask 3, a sphere, radius r (a float); nvol: above 1 a new[] block of
 * nvol − 1 more (size × 44, 0xFFFFFFFF when that overflows; zeroed) linked after its own, then the chain from its own
 * through each: flags its own's, mask its own's, radius 0.5, a sphere (r lost to its own too); the hit volume's next
 * (+0x130) its own's next (0 with one). EAX: nvol up to 1, else the block */
uint32_t xx_attack_setup(gxx *x, const gxx_atk_spec *s)
{
    gxx_attack *a = &x->u.attack;
    x->sub = 0x10;
    g_fxnew.xx_live[16] += 1;
    a->boss = s->boss;
    a->one = s->one;
    a->quiet = s->quiet;
    x->ncontact = 10;
    x->contacts = a->contacts;
    x->coll.flags = 0x88;
    x->coll.mask = 3;
    x->coll.cyl = 0;
    x->coll.r = xf32(s->r);
    const uint32_t n = s->nvol;
    a->nvol = n;
    if (n <= 1) {
        HIT_NEXT(x) = x->coll.next;
        return n;
    }
    const uint64_t sz = (uint64_t)(n - 1u) * 0x2cu;                    /* mul; seto: −1 on overflow */
    gcoll *b = g_sys.new_arr(sz >> 32 ? 0xffffffffu : (uint32_t)sz);
    a->vols = b;
    memset(b, 0, (n - 1u) * 0x2cu);
    x->coll.next = a->vols;
    for (uint32_t i = 0; i < a->nvol - 2u; i++) a->vols[i].next = &a->vols[i + 1];
    for (gcoll *v = &x->coll; v; v = v->next) {
        v->flags = x->coll.flags;
        v->r = 0.5f;                                                    /* .rdata 0x52c64c */
        v->mask = x->coll.mask;
        v->cyl = 0;
    }
    HIT_NEXT(x) = x->coll.next;
    return (uint32_t)(uintptr_t)x->coll.next;
}
#ifndef DE_GAME_YSF

/* FUN_004b1a10: sub 17 (the projectile) from its 26-dword spec, counted ([17]) — the spec copied to +0x160, +0x1BC / +0x1C4
 * zero, the frame (+0x20) the identity (.data 0x569ae0), the point the spec's (dwords); the effect's turn 0 and scale 1 —
 * kind 78: each turn random_f × 2π (+ 0.0), each scale random_f × 0.7 + 0.3 (each step a float, the draws in that order);
 * kind 69: scale (3, 2, 3). b 11: the chain's head (0x5b9094) it; b 12: +0x1C4 the old head, the head it. b 7 / 8: a GoXx
 * of sub 16 (0x4b75f0: boss 8, one 0, r 0.5, quiet 1, one volume) — none: it dies (EAX it) —, atk_add 1, def 999, at the
 * point, its volume's centre the point + (0.0, 0.3, 0.0) (each a float), radius 0.5: the spec's owner (+0x160) it. The
 * effect (0x429a20): kind, the point, the turn, the scale, kinds 120 / 111: 1 (else 0), 1, the owner's stats (+0xD4), f13,
 * f14, kind 115: 2 (else 0), b 11 / 12: 57 (else 0), −1; b 14: a second one (ftol(f19), the same but 0, 2, 0) replaces it
 * (the first kept alive). With one: attached (0x4283c0: the frame, origin 0, the turn, the scale, 1), kept at +0x1C0, the
 * frame = (0, 0, −1) turned toward d (0x41fad0) × it. None: it dies, and the sub-16 GoXx with it (+0x160 0). EAX: the
 * product's address (retail's own frame: here the port's), it, the sub-16 GoXx or b */
uint32_t xx_proj_setup(gxx *x, const gxx_proj_spec *s)
{
    gxx_proj *p = &x->u.proj;
    float rot[3], scale[3];                                             /* var_B0, var_C8 */
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    x->sub = 0x11;
    g_fxnew.xx_live[17] += 1;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    scale[2] = 1.0f;
    memcpy(p, s, sizeof *p);
    p->n = 0;
    p->prev = 0;
    float *fr = xx_frame(x);
    memcpy(fr, g_identity, 64);
    memcpy(x->pos, p->at, 12);
    if (p->kind == 0x4e) {
        const float span = 0x1.921fb6p+2f;                              /* var_B8: .rdata 0x52c0a0 − 0x52d028 (0.0) */
        for (int i = 0; i < 3; i++) rot[i] = xf32((long double)xf32((long double)random_f() * span) + 0.0);
        for (int i = 0; i < 3; i++)
            scale[i] = xf32((long double)xf32((long double)random_f() * 0x1.666666p-1) + 0x1.333334p-2);   /* .rdata 0x530fe8
                                                                         * / 0x5311d8 ((double)0.7f / 0.3f) */
    }
    if (p->kind == 0x45) {
        scale[0] = 3.0f;                                                /* .rdata 0x531298 */
        scale[1] = 2.0f;                                                /* .rdata 0x52eb18 */
        scale[2] = 3.0f;
    }
    const int32_t b = p->b;
    if (b == 11) *g_gxxnew.proj_head = x;
    if (b == 12) {
        p->prev = *g_gxxnew.proj_head;
        *g_gxxnew.proj_head = x;
    }
    if (b == 8 || b == 7) {
        const gxx_atk_spec as = { 8, 0, 0.5f, 1, 1 };                   /* var_A4 (.rdata 0x52c64c) */
        gxx *h = xx_alloc();
        if (!h) {
            xx_dies(x);
            return (uint32_t)(uintptr_t)x;
        }
        xx_attack_setup(h, &as);
        h->atk_add = 1.0f;
        h->def = 999.0f;                                                /* .rdata 0x52fbec */
        memcpy(h->pos, p->at, 12);
        h->coll.at[0] = xf32((long double)p->at[0] + 0.0);
        h->coll.at[1] = xf32((long double)p->at[1] + 0x1.333334p-2);   /* .rdata 0x5311d8 */
        h->coll.at[2] = xf32(0.0 + (long double)p->at[2]);
        h->coll.r = 0.5f;
        p->owner = h;
    }
    const int32_t kind = p->kind;
    const int32_t under = kind == 0x78 || kind == 0x6f;
    const int32_t j = kind == 0x73 ? 2 : 0;
    const int32_t k = p->b == 11 || p->b == 12 ? 0x39 : 0;
    void *fx = g_gxxnew_calls.proj_fx(kind, p->at, rot, scale, under, 1, (const void *)((uintptr_t)p->owner + 0xd4), p->f13, p->f14,
                                      j, k, -1);
    if (p->b == 14)
        fx = g_gxxnew_calls.proj_fx14(crt_ftol(p->f19), p->at, rot, scale, 0, 1, (const void *)((uintptr_t)p->owner + 0xd4), p->f13,
                                      p->f14, 2, 0, -1);
    if (fx) {
        const float o0[3] = { 0.0f, 0.0f, 0.0f };                       /* .rdata 0x537390 .. 0x537398 */
        fx_attach(fx, fr, o0, rot, scale, 1);
        p->fx = fx;
        const float o1[3] = { 0.0f, 0.0f, 0.0f };
        D3DXMATRIX r __attribute__((aligned(16))), t __attribute__((aligned(16)));   /* var_90, var_50 */
        mat_aim(&r._11, o1, g_gxxnew.zneg, p->d);
        const uint32_t ret = (uint32_t)(uintptr_t)D3DXMatrixMultiply(&t, &r, (const D3DXMATRIX *)fr);
        memcpy(fr, &t, 64);
        return ret;
    }
    xx_dies(x);
    if (p->b == 8 || p->b == 7) {
        gxx *h = p->owner;
        xx_dies(h);
        p->owner = 0;
        return (uint32_t)(uintptr_t)h;
    }
    return (uint32_t)p->b;
}

/* FUN_004b1fd0: the projectile — a GoXx (none: EAX 0) set up by 0x4b1a10 from the 22 arguments as a 26-dword spec (the
 * first nine and the three ints dword copies, the floats through fld / fstp, the last four dwords zero); EAX its */
void *xx_projectile(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                    float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20,
                    float f21, float f22)
{
    gxx *o = xx_alloc();
    if (!o) return 0;
    gxx_proj_spec sp;                                                   /* var_74 */
    memset(&sp, 0, sizeof sp);
    sp.f10 = xf32(f10);
    sp.f11 = xf32(f11);
    sp.owner = owner;
    sp.f12 = xf32(f12);
    sp.b = b;
    sp.kind = kind;
    sp.f13 = xf32(f13);
    memcpy(&sp.pos[0], &x, 4);
    sp.f14 = xf32(f14);
    memcpy(&sp.d[0], &dx, 4);
    memcpy(&sp.pos[1], &y, 4);
    sp.f18 = xf32(f18);
    memcpy(&sp.pos[2], &z, 4);
    sp.f19 = xf32(f19);
    memcpy(&sp.d[1], &dy, 4);
    sp.f20 = xf32(f20);
    memcpy(&sp.d[2], &dz, 4);
    sp.f21 = xf32(f21);
    sp.i15 = i15;
    sp.f22 = xf32(f22);
    sp.i16 = i16;
    sp.i17 = i17;
    return (void *)(uintptr_t)g_gxxnew_calls.proj_setup(o, &sp);
}

#endif
/* FUN_004a89f0 / YSF_004e5920: sub 2 (a homing shot leaving a trail) from its 17-dword spec, counted ([2]) — pos, n, segs, the texture,
 * +0x164, the colour (dwords); end, radius, speed (floats); turn 0.075 (.rdata 0x531540); +0x1A8.. the spec's point. The
 * ring new[] (16 · n; mul, seto: −1 on overflow) zeroed (n << 4), its points at pos, z from pos z up by 1.5 a point (each
 * a float; .rdata 0x52fde8); nverts 4 · n · (segs + 1), the vertices new[] (24 · nverts, the same) zeroed, each quad's
 * colour the spec's and uv (0, 0) (0, 1) (1, 0) (1, 1). The velocity: x, y, z each 2 · random_f() − 1 (a float, then the
 * double 1.0 off, a float; .rdata 0x52c080), drawn x, y, z; normalized as 0x4039a0 inlined (the table root of (y² + x²) +
 * z², a float; fucom 0, test 44h jp: equal → x, y unscaled, z 1; else the reciprocal a float, each component × it a float)
 * × speed (each a float). Then the target and its point. The SEH frame only covers the two new[] (no unwind). EAX the
 * spec's +0x40 */
uint32_t xx_homing_setup(gxx *x, const gxx_homing_spec *s)
{
    gxx_homing *h = &x->u.homing;
    x->sub = 2;
    g_fxnew.xx_live[2] += 1;
    memcpy(x->pos, s->pos, 12);
    h->n = s->n;
    h->segs = s->segs;
    h->tex = s->tex;
    h->mode = s->unk_04;
    h->color = s->color;
    h->end = s->end;
    h->radius = s->radius;
    h->speed = s->speed;
    h->turn = 0x1.333334p-4f;                                           /* .rdata 0x531540: 0.075f */
    memcpy(h->unk_1a8, s->p, 12);
    const uint64_t rb = (uint64_t)h->n * 16u;
    h->ring = g_sys.new_arr(rb >> 32 ? 0xffffffffu : (uint32_t)rb);   /* 0x4f5c68 */
    memset(h->ring, 0, h->n << 4);
    const uint32_t q = (h->segs + 1u) * h->n;                           /* ebp: the quads */
    h->nverts = 4u * q;
    const uint64_t vb = (uint64_t)h->nverts * 24u;
    h->verts = g_sys.new_arr(vb >> 32 ? 0xffffffffu : (uint32_t)vb);
    memset(h->verts, 0, h->nverts * 24u);
    float px, py, z;                                                    /* var_24 / var_20 / var_1C (dwords) */
    memcpy(&px, &x->pos[0], 4);
    memcpy(&py, &x->pos[1], 4);
    memcpy(&z, &x->pos[2], 4);
    for (uint32_t i = 0; i < h->n; i++) {
        gxx_trailpt *t = &h->ring[i];
        const float z0 = z;
        z = xf32((long double)z + 1.5);                                 /* .rdata 0x52fde8 */
        memcpy(&t->pos[0], &px, 4);
        memcpy(&t->pos[1], &py, 4);
        memcpy(&t->pos[2], &z0, 4);
    }
    rvert24 *v = h->verts;                                              /* the unrolled loop (4 quads a pass) and its tail */
    for (uint32_t i = 0; i < q; i++) {
        rvert24 *e = &v[4 * i];
        e[0].color = h->color; e[0].u = 0.0f; e[0].v = 0.0f;
        e[1].color = h->color; e[1].u = 0.0f; e[1].v = 1.0f;
        e[2].color = h->color; e[2].u = 1.0f; e[2].v = 0.0f;
        e[3].color = h->color; e[3].u = 1.0f; e[3].v = 1.0f;
    }
#ifdef DE_GAME_YSF
    h->aimed = s->aimed;
    if (h->aimed == 1) {                                                /* level towards the target's point; on it: no speed */
        const float *t = s->target_at;
        const float ax = xf32((long double)t[0] - s->pos[0]), az = xf32((long double)t[2] - s->pos[2]);
        const float l = sqrt_tab(xf32((long double)ax * ax + 0.0L + (long double)az * az));
        float vx = 0.0f, vy = 0.0f, vz = 0.0f;
        if (!(l == 0.0f)) {
            const float inv = xf32(1.0L / (long double)l);
            vx = xf32((long double)inv * ax);
            vy = xf32((long double)inv * 0.0f);
            vz = xf32((long double)inv * az);
        }
        x->vel[0] = xf32((long double)h->speed * vx);
        x->vel[1] = xf32((long double)h->speed * vy);
        x->vel[2] = xf32((long double)h->speed * vz);
        h->target_at = s->target_at;
        h->target = s->target;
        return (uint32_t)(uintptr_t)s->target_at;
    }
#endif
    const long double r0 = random_f();
    const float dx = xf32((long double)xf32(r0 + r0) - 1.0);           /* .rdata 0x52c080 */
    const long double r1 = random_f();
    const float dy = xf32((long double)xf32(r1 + r1) - 1.0);
    const long double r2 = random_f();
    const float dz = xf32((long double)xf32(r2 + r2) - 1.0L);          /* fld1; fsub st(1), st */
    const float d2 = xf32((long double)dy * dy + (long double)dx * dx + (long double)dz * dz);
    const float len = sqrt_tab(d2);
    long double ux, uy;
    float uz;
    if (len == 0.0f) {                                                  /* fucom: test 44h jp (unordered divides) */
        ux = dx;
        uy = dy;
        uz = 1.0f;
    } else {
        const float inv = xf32(1.0L / (long double)len);
        ux = xf32((long double)dx * inv);
        uy = xf32((long double)dy * inv);
        uz = xf32((long double)inv * dz);
    }
    const float sp = h->speed;
    x->vel[0] = xf32(ux * sp);
    x->vel[1] = xf32(uy * sp);
    x->vel[2] = xf32((long double)sp * uz);
    h->target_at = s->target_at;
    h->target = s->target;
    uint32_t r;
    memcpy(&r, &s->target_at, 4);
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_004a1530 (cdecl): qsort's comparator — *a − *b (dwords, wrapping) */
int xx_homing_key_cmp(const void *a, const void *b)
{
    uint32_t x, y;
    memcpy(&x, a, 4);
    memcpy(&y, b, 4);
    return (int32_t)(x - y);
}

/* FUN_004a96e0 (cdecl; a SEH frame for the GoXx news, a stack cookie; two alloca blocks): n homing shots (sub 2) from
 * `from` (none: nothing). Each live actor of kind 13 (the players) but from with HP at least 1 (fcom 1.0 test 41h jp: NaN
 * not) keys (its squared distance — the difference a float a component, (dy² + dx²) + dz² a float — clamped to 65535 above
 * it (.rdata 0x531688 / 0x534c70; test 41h jne), truncated (fistp at chop)) << 16 | its index in the actor list; the keys
 * sorted (crt_qsort, 0x4a1530); the first min(n, keyed) actors, then repeated in order to fill n (none: all NULL). Each
 * shot: a GoXx (the pool's slot, constructed; full: none) from a zeroed spec — the image texture 23 (from of kind 72;
 * .data 0x5780bc) else 24 (0x5780c0), +0x04 0x144c1, n 48, segs 3, colour 0xffffffff, end 120, radius 0.6, speed 0.275
 * (.rdata 0x52e7d8 / 0x5313f4 / 0x534c64), at from's point (dwords; kind 72: y + (double)2.7f, a float — .rdata 0x534c68);
 * its target and the target's point, or without one a point about from: radius random × 10 + 20 (a float, the double 20
 * added, a float — .rdata 0x52eb30 / 0x52fbd8) by 0x449bb0 (x, z), y random × 2.5 + 0.5 (the same; 0x530cb0 / 0x52dab8),
 * each + from's (a float); then 0x4a89f0 */
void xx_homing_shots(uint32_t n, gplayer *from)
{
    if (!from) return;
    gplayer *const *live = (gplayer *const *)g_gobj.pool[GP_ACTOR].live;   /* .data 0x559d40 (var_28) */
    const uint32_t cnt = g_gobj.pool[GP_ACTOR].n;                       /* .data 0x559d44 */
    gplayer *tgt[n ? n : 1];                                            /* the first alloca (var_24) */
    uint32_t key[cnt ? cnt : 1];                                        /* the second (var_18) */
    uint32_t m = 0;
    for (uint32_t i = 0; i < cnt; i++) {
        const gplayer *p = live[i];
        if (p->kind != 13 || p == from) continue;
        if (!(1.0f <= p->stats.hp)) continue;
        const float dx = xf32((long double)p->pos[0] - from->pos[0]);   /* var_2C */
        const float dy = xf32((long double)p->pos[1] - from->pos[1]);   /* var_14 */
        const float dz = xf32((long double)p->pos[2] - from->pos[2]);   /* var_1C */
        float d = xf32((long double)dy * dy + (long double)dx * dx + (long double)dz * dz);
        if (d > 65535.0) d = 65535.0f;
        key[m++] = (uint32_t)(int64_t)d << 16 | i;
    }
    crt_qsort(key, m, 4, xx_homing_key_cmp);
    if (m > n) m = n;
    if (m) {
        for (uint32_t i = 0; i < m; i++) tgt[i] = live[key[i] & 0xffffu];
        for (uint32_t j = m, c = 0; j < n; j++, c++) tgt[j] = tgt[c % m];
    } else
        for (uint32_t j = 0; j < n; j++) tgt[j] = 0;
    for (uint32_t i = 0; i < n; i++) {
        gxx *o = xx_alloc();
        if (!o) continue;
        gxx_homing_spec s;                                              /* var_70 */
        memset(&s, 0, sizeof s);
        const int32_t k = from->kind;
        s.tex = (uint32_t)(uintptr_t)g_imgtex[k == 0x48 ? 23 : 24];
        memcpy(s.pos, from->pos, 12);
        s.unk_04 = 0x144c1u;
        if (k == 0x48) s.pos[1] = xf32((long double)s.pos[1] + 0x1.59999ap+1);   /* .rdata 0x534c68: (double)2.7f */
        s.end = 120.0f;                                                 /* .rdata 0x52e7d8 */
        s.color = 0xffffffffu;
        s.radius = 0x1.333334p-1f;                                      /* .rdata 0x5313f4: 0.6f */
        s.n = 0x30;
        s.segs = 3;
        s.speed = 0x1.19999ap-2f;                                       /* .rdata 0x534c64: 0.275f */
        s.target = tgt[i];
        if (tgt[i])
            s.target_at = tgt[i]->pos;
        else {
            const float r = xf32((long double)xf32((long double)random_f() * 10.0) + 20.0);   /* .rdata 0x52eb30, 0x52fbd8 */
            rand_dir_xz(&s.p[0], &s.p[2], r);
            s.p[1] = xf32((long double)xf32((long double)random_f() * 2.5) + 0.5);         /* .rdata 0x530cb0, 0x52dab8 */
            s.p[0] = xf32((long double)from->pos[0] + s.p[0]);
            s.p[1] = xf32((long double)from->pos[1] + s.p[1]);
            s.p[2] = xf32((long double)from->pos[2] + s.p[2]);
        }
        (void)xx_homing_setup(o, &s);
    }
}
#endif
