/* geffect.c — the effect spawner. See geffect.h. x87: each retail `fstp dword` forced (xf32), the float copies retail moves
 * through fld / fstp too; compares as retail orders them (each one's NaN case noted). Retail's fsin / fcos wrappers
 * FUN_00426cc0 / FUN_00426cd0 (stdcall, retn 4: fld the float, fsin / fcos) are inlined as x87_fsin / x87_fcos (gmath.h).
 * The random draws (random_u32 / random_f) in retail's order and count. D3DX as retail (d3dx9_43), its matrices and
 * quaternions 16-aligned as retail's frames place them. Retail's `new` (the pool allocs) wraps each constructor in an SEH
 * try whose catch only frees the slot (0x4277d0 / 0x4277f0 / 0x403a60) on a constructor throw — the constructors here
 * cannot throw: no unwind; their stack cookies and SEH links stay inside their frames. */
#include "geffect.h"
#include "gdtor.h"
#include "retail_data.h"
#include "crandom.h"
#include "gcast.h"
#include "ghit.h"
#include "gmath.h"
#include "gscr_obj.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "sysapi.h"
#include <d3dx9math.h>
#include <string.h>

#define FXM(T, fx, off) (*(T *)((uint8_t *)(fx) + (off)))           /* a GoEffect / GoParticle field by retail offset */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#ifdef DE_GAME_YSF                        /* the effect's id is a word: what follows it lies 1 byte further on; a definition: from +0x20 on, 8 */
#define DO(off) ((off) >= 0x20 ? (off) + 8 : (off))
#define FX_MODE 0x19a
#define FX_J 0x19b
#define FX_TAIL 0x78
#define ST_SIZE 0x3c
#define DEF_CHILD(d) (*(const int16_t *)((d) + 2))
#define DEF_N(d) ((d)[4])
#else
#define DO(off) (off)
#define FX_MODE 0x199
#define FX_J 0x19a
#define FX_TAIL 0x70
#define ST_SIZE 0x34
#define DEF_CHILD(d) D8(d, 2)
#define DEF_N(d) D8(d, 3)
#endif
#define D8(d, off) (*(const uint8_t *)((d) + DO(off)))               /* a definition record's fields (Ys VI's offsets) */
#define D16(d, off) (*(const int16_t *)((d) + DO(off)))
#define D32(d, off) (*(const int32_t *)((d) + DO(off)))
#define DF(d, off) (*(const float *)((d) + DO(off)))
#define DFP(d, off) ((const float *)((d) + DO(off)))

#define RSYM 0x1.0002p-15                 /* .rdata 0x52f8e0: (double)(1.0f / 32767) */
#define TWO_PI 0x1.921fb6p+2              /* .rdata 0x52c0a0: (double)(float)2π */
#define THIRD 0x1.555556p-2               /* .rdata 0x52f920: (double)(1.0f / 3) */
#define K17 0x1.b33334p+0                 /* .rdata 0x52f8f0: (double)1.7f */

#ifndef DE_GAME_YSF
/* the port's own vtables (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructors 0x429030 /
 * 0x48fd90: gdtor.c effect_delete / particle_delete (GoBase's own: never deleted through this table) */
static uint8_t vt_get10(gobj *o) { return gobj_get10(o); }
static gobj *vt_del_base(gobj *o, int32_t f) { (void)f; return o; }
static gobj *vt_del_effect(gobj *o, int32_t f) { return effect_delete(o, f); }
static gobj *vt_del_particle(gobj *o, int32_t f) { return particle_delete(o, f); }
static void vt_up_none(gobj *o) {}
static void vt_up_effect(gobj *o) { effect_update((geffect *)o); }
static void vt_up_particle(gobj *o) { particle_update(o); }
static const gobj_vt s_vt_base = { vt_get10, vt_del_base, vt_up_none };
static const gobj_vt s_vt_effect = { vt_get10, vt_del_effect, vt_up_effect };
static const gobj_vt s_vt_particle = { vt_get10, vt_del_particle, vt_up_particle };

static uint8_t *s_table;
static uint32_t s_fx_seq, s_pt_seq, s_xx_live[48];
static const float s_zaxis[3] = { 0.0f, 0.0f, 1.0f };               /* .data 0x569aa0 */
typedef struct { float color[3][3], a[3], b[3]; uint32_t dur[2], light, loop; } ge_light_rec;
RETAIL_STATIC(0x559bc8, const ge_light_rec, s_light_rec, ) = {   /* .data 0x559bc8 */
    { { 0.0f, 0.0f, 0.3f }, { 0.0f, 0.25f, 0.2f }, { 0.0f, 0.0f, 0.3f } }, { 4.0f, 5.0f, 4.0f }, { 2.0f, 2.5f, 2.0f }, { 70, 60 }, 2, 1 };
fxnew_refs g_fxnew = { &s_table, &s_fx_seq, &s_pt_seq, g_gobj_hits, s_xx_live, s_zaxis, &s_light_rec, &s_vt_base, &s_vt_effect,
                       &s_vt_particle };

static void xx_floor_setup_v(gxx *x, const void *spec)   /* xx_floor_setup for the pointer's untyped spec (EAX unread) */
{ xx_floor_setup(x, spec); }
fxnew_calls g_fxnew_calls = { sx_sub9, xx_new, xx_new, xx_new, xx_new, xx_floor_setup_v, fx_spawn, fx_spawn };

#else
fxnew_refs g_fxnew;
#endif

/* the signed draw of 0x429440 / 0x4294c0: (r >> 17) − ((r >> 2) & 0x7FFF), in [−32767, 32767] */
static inline int32_t rnd_sym(void)
{
    const uint32_t r = random_u32();
    return (int32_t)((r >> 17) - ((r >> 2) & 0x7fffu));
}

#ifdef DE_GAME_YSF
#define GOB_HIT 0x110                     /* the stats are 8 bytes longer */
#else
#define GOB_HIT 0x108
#endif
/* FUN_0046c310 / YSF_00479e20: GoBase's constructor — class cls, id, its vtable; state 1, hold 0, sub 0; both matrices (+0x20, +0x60)
 * identity (g_identity); +0xA0..+0xCB, +0xCC, +0xD0 zero; the stats (+0xD4, 0x34 bytes) zero but +0xD4 / +0xD8 1.0 and
 * +0x105 0xFF; +0x108..+0x157 zero (+0x158..+0x15F untouched) */
gobj *gobase_init(gobj *o, uint8_t cls, uint32_t id)
{
    uint8_t *b = (uint8_t *)o;
    memcpy(b + 0x14, &id, 4);
    b[0x10] = cls;
    o->vt = g_fxnew.vt_base;
    o->state = 1;
    o->hold = 0;
    o->sub = 0;
    memcpy(b + 0x20, g_identity, 64);
    memcpy(b + 0x60, g_identity, 64);
    memset(b + 0xa0, 0, 0x2c);
    FXM(uint32_t, b, 0xcc) = 0;
    FXM(uint32_t, b, 0xd0) = 0;
    memset(b + 0xd4, 0, GOB_HIT - 0xd4);
    FXM(float, b, 0xd4) = 1.0f;
    FXM(float, b, 0xd8) = 1.0f;
    b[GOB_HIT - 3] = 0xff;
    memset(b + GOB_HIT, 0, 0x50);
    return o;
}

/* FUN_00428fa0 / YSF_004116b0: GoEffect's constructor — GoBase class 9, id (++0x573524 & 0xFFFFFF) | 0x09000000; its vtable; +0x160..+0x1CF
 * zero */
geffect *effect_new(void *o)
{
    const uint32_t n = ++*g_fxnew.fx_seq;
    gobase_init(o, 9, (n & 0xffffffu) | 0x9000000u);
    ((gobj *)o)->vt = g_fxnew.vt_effect;
    memset((uint8_t *)o + 0x160, 0, FX_TAIL);
    return o;
}

/* FUN_0048fdc0 / YSF_004b5170: GoParticle's constructor — GoBase class 14, id (++0x5a1d30 & 0xFFFFFF) | 0x0E000000; its vtable; the system
 * (+0x160..+0x26F) zero */
void *particle_new(void *o)
{
    const uint32_t n = ++*g_fxnew.pt_seq;
    gobase_init(o, 14, (n & 0xffffffu) | 0xe000000u);
    ((gobj *)o)->vt = g_fxnew.vt_particle;
    memset((uint8_t *)o + 0x160, 0, 0x110);
    return o;
}

/* FUN_004281f0 / YSF_00411890: the scale copied to +0x16C (dwords); the transform = scaling × yaw-pitch-roll (rot y, x, z) × translation,
 * each by D3DX as retail (16-aligned temporaries), copied to +0x20; +0x160 points at it */
float *fx_place(geffect *fx, const float *pos, const float *rot, const float *scale)
{
    D3DXMATRIX m __attribute__((aligned(16)));                          /* var_80 */
    D3DXMATRIX t __attribute__((aligned(16)));                          /* var_40 */
    memcpy((uint8_t *)fx + 0x16c, scale, 12);
    D3DXMatrixScaling(&m, scale[0], scale[1], scale[2]);
    D3DXMatrixRotationYawPitchRoll(&t, rot[1], rot[0], rot[2]);
    D3DXMatrixMultiply(&m, &m, &t);
    D3DXMatrixTranslation(&t, pos[0], pos[1], pos[2]);
    D3DXMatrixMultiply(&m, &m, &t);
    memcpy(&fx->xform, &m, 64);
    FXM(void *, fx, 0x160) = &fx->xform;
    return &fx->xform._11;
}

/* FUN_00429440 / YSF_0040d250: a random scale about 1 — a 0 spread 1.0 (fcomp test 44h jnp: equal only; NaN draws); else 1 + the signed
 * draw / 32767 × a (each a float); below 0 (or NaN: fcom test 1 je) its reciprocal as a float */
float fx_rscale(float a)
{
    if (0.0f == a) return 1.0f;
    const float t = xf32((long double)rnd_sym() * RSYM * a);
    const float u = xf32((long double)t + 1.0L);
    if (!(u >= 0.0f)) return xf32(1.0L / u);
    return u;
}

/* FUN_00427830 / YSF_0040ced0: a frame about a: up (0, 1, 0) — or with a.x and a.z both 0 (fcomp test 44h jp: unequal / NaN keep it)
 * (−1, 0, 0) when −a.y < 0 (fcompp test 5 jp: NaN +1), else (+1, 0, 0); a normalised in place (0x4039a0); b = (a.z·up.y −
 * a.y·0, 0·a.x − a.z·up.x, up.x·a.y − up.y·a.x) normalised; c = a × b — each component a float */
float *basis_from(float *a, float *b, float *c)
{
    float ux = 0.0f, uy = 1.0f;                                         /* var_18, var_14 */
    if (0.0f == a[0] && 0.0f == a[2]) {
        uy = 0.0f;
        ux = -(long double)a[1] < 0.0L ? -1.0f : 1.0f;                  /* .rdata 0x52f828 */
    }
    vec3_normalize(a, a);
    const float b0 = xf32((long double)a[2] * uy - (long double)a[1] * 0.0L);
    const float b1 = xf32(0.0L * a[0] - (long double)a[2] * ux);
    const float b2 = xf32((long double)ux * a[1] - (long double)uy * a[0]);
    b[0] = b0;
    b[1] = b1;
    b[2] = b2;
    vec3_normalize(b, b);
    const float c0 = xf32((long double)a[1] * b[2] - (long double)a[2] * b[1]);
    const float c1 = xf32((long double)a[2] * b[0] - (long double)b[2] * a[0]);
    const float c2 = xf32((long double)b[1] * a[0] - (long double)a[1] * b[0]);
    c[0] = c0;
    c[1] = c1;
    c[2] = c2;
    return c;
}

/* FUN_00427a20 / YSF_0040cff0: the rotation by the quaternion az(z) · ax(x) · ay(y) (D3DXQuaternionRotationAxis about each axis, multiplied
 * in that order; 16-aligned as retail's two locals fall) */
D3DMATRIX *rot_axes(D3DMATRIX *out, float x, float y, float z, const float *ax, const float *ay, const float *az)
{
    D3DXQUATERNION q __attribute__((aligned(16)));                      /* esp+0 */
    D3DXQUATERNION r __attribute__((aligned(16)));                      /* esp+0x10 */
    D3DXQuaternionRotationAxis(&q, (const D3DXVECTOR3 *)az, z);
    D3DXQuaternionRotationAxis(&r, (const D3DXVECTOR3 *)ax, x);
    D3DXQuaternionMultiply(&q, &q, &r);
    D3DXQuaternionRotationAxis(&r, (const D3DXVECTOR3 *)ay, y);
    D3DXQuaternionMultiply(&q, &q, &r);
    return (D3DMATRIX *)D3DXMatrixRotationQuaternion((D3DXMATRIX *)out, &q);
}

/* FUN_00427b10 / YSF_0040d1d0: v turned in its own frame (0x427830: a = v's copy, b, c) by ang (x about b, y about c, z about a: 0x427a20),
 * D3DXVec3TransformCoord in place */
float *vec_turn(float *v, const float *ang)
{
    float a[3], c[3], b[3];                                             /* var_64, var_58, var_4C */
    D3DXMATRIX m __attribute__((aligned(16)));                          /* var_40 */
    memcpy(a, v, 12);
    basis_from(a, b, c);
    rot_axes((D3DMATRIX *)&m, ang[0], ang[1], ang[2], b, c, a);
    return (float *)D3DXVec3TransformCoord((D3DXVECTOR3 *)v, (const D3DXVECTOR3 *)v, &m);
}

/* FUN_00429270 / YSF_0040d070: a random direction in the cone about axis — its frame (0x427830 on a copy), half the extents (× 0.5: .rdata
 * 0x52dab8), each angle −h + random_f() × (h − −h) (the negation, the difference, the product, the sum each a float; x, y,
 * z in that order), turned by them (0x427a20); the frame's c when the extents are (0, 0, non-zero) (fcom test 44h jp:
 * NaN takes a; the third jnp: NaN takes c), else a, through the rotation (D3DXVec3TransformCoord); × lo + random_f() ×
 * (hi − lo) (as 0x429130) */
float *rand_cone(float *out, const float *axis, const float *ext, float lo, float hi)
{
    float a[3], c[3], b[3];                                             /* var_64, var_58, var_4C */
    D3DXMATRIX m __attribute__((aligned(16)));                          /* var_40 */
    memcpy(a, axis, 12);
    basis_from(a, b, c);
    const float hx = xf32((long double)ext[0] * 0.5);
    const float hy = xf32((long double)ext[1] * 0.5);
    const float hz = xf32(0.5 * (long double)ext[2]);
    float ang[3];
    const float h[3] = { hx, hy, hz };
    for (int k = 0; k < 3; k++) {
        const float n = xf32(-(long double)h[k]);
        const long double r = random_f();
        const float d = xf32((long double)h[k] - n);
        const float p = xf32(r * d);
        ang[k] = xf32((long double)n + p);
    }
    rot_axes((D3DMATRIX *)&m, ang[0], ang[1], ang[2], b, c, a);
    const float *src = (0.0f == ext[0] && 0.0f == ext[1] && !(0.0f == ext[2])) ? c : a;
    memcpy(out, src, 12);
    D3DXVec3TransformCoord((D3DXVECTOR3 *)out, (const D3DXVECTOR3 *)out, &m);
    const long double r = random_f();
    const float d = xf32((long double)hi - lo);
    const float p = xf32(r * d);
    const float s = xf32((long double)lo + p);
    out[0] = xf32((long double)out[0] * s);
    out[1] = xf32((long double)s * out[1]);
    out[2] = xf32((long double)s * out[2]);
    return out;
}

/* FUN_00427c80 / YSF_0040d390: the ring — 2n + 2 28-byte vertices (n: definition +0x8F0; retail's new[] of 28 × that, −1 on overflow) — for
 * i = 0..n (re-read each pass; none when n < 0): at the angle i × (2π / n) (a float) its cosine and sine (each a float), an
 * inner vertex (c·ri − ri·s, +h, c·ri + ri·s) (ri +0x8F8, h half of +0x8FC) and an outer one (c·ro − s·ro, −h, c·ro + s·ro)
 * (ro +0x8F4), both colour 0xFFFFFFFF, 0, u = the row's +0 then + 1.0 a pass, v the row's +4 / +0xC */
void psys_ring(gpsys *s)
{
    const uint32_t cnt = (uint32_t)D32(s->def, 0x8f0) * 2u + 2u;
    const uint64_t sz = (uint64_t)cnt * 28u;
    s->verts = g_sys.new_arr(sz >> 32 ? 0xffffffffu : (uint32_t)sz);
    const uint8_t *d = s->def;
    const float ro = DF(d, 0x8f4);                                      /* var_34 */
    const int32_t n = D32(d, 0x8f0);
    const float ri = DF(d, 0x8f8);                                      /* var_3C */
    const uint32_t row = s->row;
    const float step = xf32(TWO_PI / (long double)n);                  /* var_44 (fild, fdivr) */
    const float h = xf32((long double)DF(d, 0x8fc) * 0.5);             /* var_4C (.rdata 0x52dab8) */
    float u = DF(d, 0x84 + 16u * row);                                  /* var_48 */
    const float va = DF(d, 0x88 + 16u * row);                           /* var_38 */
    const float vb = DF(d, 0x90 + 16u * row);                           /* var_2C */
    if (n < 0) return;
    const float nh = -h;                                                /* var_30 */
    uint32_t off = 0;
    int32_t i = 0;
    do {
        const float ang = xf32((long double)i * step);
        const float c = xf32(x87_fcos(ang));
        const float sn = xf32(x87_fsin(ang));
        i++;
        rvert28 v;                                                      /* var_28 */
        const long double cri = (long double)c * ri, ris = (long double)ri * sn;
        v.x = xf32(cri - ris);
        v.y = h;
        v.z = xf32(cri + ris);
        v.d0 = 0xffffffffu;
        v.d1 = 0;
        v.u = u;
        v.v = va;
        memcpy((uint8_t *)s->verts + off, &v, 28);
        const long double cro = (long double)c * ro, sro = (long double)sn * ro;
        v.x = xf32(cro - sro);
        v.y = nh;
        v.z = xf32(cro + sro);
        v.d0 = 0xffffffffu;
        v.d1 = 0;
        v.u = u;
        v.v = vb;
        memcpy((uint8_t *)s->verts + off + 0x1c, &v, 28);
        off += 0x38;
        u = xf32((long double)u + 1.0);                                /* .rdata 0x52c080 */
    } while (i <= D32(s->def, 0x8f0));
}

/* FUN_004294c0 / YSF_0040d590: a particle system from template t for effect fx — t copied (0xF0), hold, owner, fx's mode; the vertices (flags
 * & 7: bit 3 the ring 0x427c80, else inl); left + the signed draw % +0x8CC (non-zero; idiv), total = left; hold + random %
 * (unsigned)(int16)+0x20 (non-zero; div); +0x64 × a random scale; the rotation + draw / 32767 × +0x900 / 904 / 908 each
 * when non-zero (fcomp test 44h jnp: NaN draws); the scale × the random scales of +0x8D0 (y, z: below 0 x's, fcom test 5
 * jp: NaN draws); the direction turned by (draw × +0x90C, draw × +0x910, 0) (each 0 when its spread is: test 44h jnp, NaN
 * draws); the position + the cone 0x429270 about (0, 0, 1) (non-zero +0x8EC: test 44h jnp, NaN draws), + the effect's
 * position (+0x8C1, follow, an owner). A parent (a GoParticle): its pointer; by +0x35 of t's definition: 0x10 its own
 * position (+0x90) not its system's (+0x1A8), 2 that added (and another cone), 4 the direction + the parent's (+0x19C)
 * turned by +0x24 then by the angles again, 8 the direction through the parent's local rotation (+0x60, D3DX) */
void psys_init(gpsys *s, geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent)
{
    float v[3];                                                         /* var_4C */
    memcpy(s, t, 0xf0);
    const uint8_t fl = D8(s->def, 0);
    s->hold = (uint8_t)hold;
    s->owner = fx;
    s->mode = FXM(uint8_t, fx, FX_MODE);
    if (fl & 7) {
        if (fl & 8) psys_ring(s);
        else s->verts = (rvert28 *)s->inl;
    }
    const int32_t m = D32(s->def, 0x8cc);
    if (m) s->left = (int32_t)((uint32_t)s->left + (uint32_t)(rnd_sym() % m));
    s->total = s->left;
    if (D16(s->def, 0x20)) {
        const uint32_t r = random_u32();
        s->hold += (uint8_t)(r % (uint32_t)(int32_t)D16(s->def, 0x20));
    }
    s->f64 = fx_rscale(s->f64);
    for (int k = 0; k < 3; k++) {
        if (0.0f == DF(s->def, 0x900 + 4 * k)) continue;
        const float w = DF(s->def, 0x900 + 4 * k);                      /* var_58 */
        const float x = xf32((long double)rnd_sym() * RSYM * w);        /* var_54 */
        s->rot[k] = xf32((long double)x + s->rot[k]);
    }
    v[0] = DF(s->def, 0x8d0);
    v[1] = DF(s->def, 0x8d4);
    v[2] = DF(s->def, 0x8d8);
    v[0] = fx_rscale(v[0]);
    s->scale[0] = xf32((long double)s->scale[0] * v[0]);
    v[1] = v[1] < 0.0f ? v[0] : fx_rscale(v[1]);
    s->scale[1] = xf32((long double)s->scale[1] * v[1]);
    v[2] = v[2] < 0.0f ? v[0] : fx_rscale(v[2]);
    s->scale[2] = xf32((long double)s->scale[2] * v[2]);
    float ax = 0.0f, ay = 0.0f;                                         /* var_58, var_54 */
    if (!(0.0f == DF(s->def, 0x90c))) {
        const float w = DF(s->def, 0x90c);                              /* var_50 */
        ax = xf32((long double)rnd_sym() * RSYM * w);
    }
    if (!(0.0f == DF(s->def, 0x910))) {
        const float w = DF(s->def, 0x910);
        ay = xf32((long double)rnd_sym() * RSYM * w);
    }
    v[0] = ax;
    v[1] = ay;
    v[2] = 0.0f;
    vec_turn(s->dir, v);
    if (!(0.0f == DF(s->def, 0x8ec))) {
        const float *r = rand_cone(v, g_fxnew.zaxis, DFP(s->def, 0x8dc), DF(s->def, 0x8e8), DF(s->def, 0x8ec));
        s->pos[0] = xf32((long double)r[0] + s->pos[0]);
        s->pos[1] = xf32((long double)r[1] + s->pos[1]);
        s->pos[2] = xf32((long double)r[2] + s->pos[2]);
    }
    if (D8(s->def, 0x8c1) && s->follow && s->owner) {
        const float *p = FXM(const float *, s->owner, 0x160) + 12;    /* its transform's translation */
        s->pos[0] = xf32((long double)s->pos[0] + p[0]);
        s->pos[1] = xf32((long double)s->pos[1] + p[1]);
        s->pos[2] = xf32((long double)s->pos[2] + p[2]);
    }
    if (!parent) return;
    s->parent = parent;
    memcpy(v, parent + 0x1a8, 12);
    const uint8_t pf = D8(t->def, 0x35);
    if (pf & 0x10) memcpy(v, parent + 0x90, 12);
    if (pf & 2) {
        s->pos[0] = xf32((long double)v[0] + s->pos[0]);
        s->pos[1] = xf32((long double)v[1] + s->pos[1]);
        s->pos[2] = xf32((long double)v[2] + s->pos[2]);
        if (!(0.0f == DF(s->def, 0x8ec))) {
            const float *r = rand_cone(v, g_fxnew.zaxis, DFP(s->def, 0x8dc), DF(s->def, 0x8e8), DF(s->def, 0x8ec));
            s->pos[0] = xf32((long double)r[0] + s->pos[0]);
            s->pos[1] = xf32((long double)r[1] + s->pos[1]);
            s->pos[2] = xf32((long double)r[2] + s->pos[2]);
        }
    }
    if (D8(t->def, 0x35) & 4) {
        const float *pd = (const float *)(parent + 0x19c);
        s->dir[0] = xf32((long double)pd[0] + s->dir[0]);
        s->dir[1] = xf32((long double)pd[1] + s->dir[1]);
        s->dir[2] = xf32((long double)pd[2] + s->dir[2]);
        vec_turn(s->dir, DFP(s->def, 0x24));
        v[0] = ax;
        v[1] = ay;
        v[2] = 0.0f;
        vec_turn(s->dir, v);
    }
    if (D8(t->def, 0x35) & 8) {
        D3DXMATRIX r __attribute__((aligned(16)));                      /* var_40 */
        memcpy(&r, parent + 0x60, 0x30);
        r._41 = 0.0f;
        r._42 = 0.0f;
        r._43 = 0.0f;
        r._44 = 1.0f;
        D3DXVec3TransformNormal((D3DXVECTOR3 *)s->dir, (const D3DXVECTOR3 *)s->dir, &r);
    }
}

/* FUN_0048fd10: its hit record — an 8-byte slot of the side's pool (0x48fb60; 0x573548 + 0x24 · side) at +0x264: [0] the
 * particle, [1] the side */
void particle_side(void *p, int32_t side)
{
    uint32_t *r = pool_alloc(&g_fxnew.sides[side], 8);
    FXM(uint32_t *, p, 0x264) = r;
    if (r) {
        r[1] = (uint32_t)side;
        FXM(uint32_t *, p, 0x264)[0] = (uint32_t)(uintptr_t)p;
    }
}

/* FUN_0048fb00: +0x250 1, +0x254 v */
void particle_set254(void *p, float v)
{
    FXM(uint8_t, p, 0x250) = 1;
    FXM(float, p, 0x254) = xf32(v);
}

/* FUN_0048fd50 / YSF_004b5560: the first live GoParticle whose system's owner (+0x160) is fx, or 0 */
void *particle_find(const geffect *fx)
{
    const gpool *pp = &g_gobj.pool[GP_PARTICLE];
    const uint32_t n = pp->n;
    void *const *live = (void *const *)pp->live;
    for (uint32_t i = 0; i < n; i++)
        if (FXM(const geffect *, live[i], 0x160) == fx) return live[i];
    return 0;
}

/* FUN_0042a370 / YSF_004104b0: one (template, delay) pair of an effect — none under a stopped parent (+0x175); definition flags bit 4: the
 * child effect +2 at the parent's system position / rotation (+0x1A8 / +0x1B4) and the template's scale, else at 0 / 0 / 1
 * (.rdata 0x537390 / 0x537380), mode 9 → 1, the effect's side and stats, 0.0, 1.0, 0, 0, −1; else +3 GoParticles (each
 * slot tried, the pool full or not): at the effect's position (+0x90 of the local matrix), the system (0x4294c0); with an
 * attack (+0x88C): the owner's stats, the hit record (0x48fd10), +0x250 / +0x254 (+0x88D bit 0), the hit volume
 * (0x44c3c0: the side, +0x888, +0x88E, the effect's +0x184 / +0x188, radius +0x87C × the template scale's mean (y + x + z,
 * × 1/3, a float), +0x17C, +0x19A, +0x180, +0x196), its height +0x880 × the mean, a cylinder of half-height mean × +0x884
 * (non-zero: test 44h jnp, NaN too); each made one counted (+0x178) */
void fx_child(geffect *fx, const gpsys *t, int32_t hold, const uint8_t *parent)
{
    const fxnew_calls *C = &g_fxnew_calls;
    if (parent && parent[0x175]) return;
    const uint8_t *def = t->def;
    if (D8(def, 0) & 0x10) {
        const int32_t e = FXM(uint8_t, fx, FX_MODE) == 9;
        if (parent) {
            C->child_a(DEF_CHILD(def), (const float *)(parent + 0x1a8), (const float *)(parent + 0x1b4), t->scale, e,
                       FXM(uint8_t, fx, 0x197), (uint8_t *)fx + 0xd4, 0.0f, 1.0f, 0, 0, -1);
        } else {
            const float one[3] = { 1.0f, 1.0f, 1.0f };                  /* var_30 */
            const float rot[3] = { 0.0f, 0.0f, 0.0f };                  /* var_24 */
            const float pos[3] = { 0.0f, 0.0f, 0.0f };                  /* var_18 */
            C->child_b(DEF_CHILD(def), pos, rot, one, e, FXM(uint8_t, fx, 0x197), (uint8_t *)fx + 0xd4, 0.0f, 1.0f, 0, 0, -1);
        }
        return;
    }
    int32_t n = DEF_N(def);                                             /* var_38 */
    if (n <= 0) return;
    do {
        void *o = pool_alloc(&g_gobj.pool[GP_PARTICLE], 0x270);        /* 0x4270e0 */
        uint8_t *p = o ? particle_new(o) : 0;
        if (p) {
            memcpy(p + 0x90, (uint8_t *)fx + 0x50, 12);
            gpsys *s = (gpsys *)(p + 0x160);
            psys_init(s, fx, t, hold, parent);
            if (D8(t->def, 0x88c)) {
                const geffect *own = s->owner;
                if (own) memcpy(p + 0xd4, (const uint8_t *)own + 0xd4, ST_SIZE);
                particle_side(p, FXM(uint8_t, fx, 0x197));
                if (D8(t->def, 0x88d) & 1) particle_set254(p, 0.0f);
                const float mean = xf32(((long double)t->scale[1] + t->scale[0] + t->scale[2]) * THIRD);   /* var_3C */
                const float r = xf32((long double)DF(t->def, 0x87c) * mean);                                /* var_34 */
                hit_start(p, FXM(uint8_t, fx, 0x197), D32(t->def, 0x888), D8(t->def, 0x88e), FXM(float, fx, 0x184),
                          FXM(float, fx, 0x188), r, FXM(int32_t, fx, 0x17c), FXM(uint8_t, fx, FX_J), FXM(int32_t, fx, 0x180),
                          FXM(uint8_t, fx, 0x196));
                ghit_src *h = (ghit_src *)p;
                h->orbit_h = xf32((long double)DF(t->def, 0x880) * mean);
                if (!(0.0f == DF(t->def, 0x884))) {
                    h->hit.cyl = 1;
                    h->hit.h = xf32((long double)mean * DF(t->def, 0x884));
                }
            }
            fx->alive = (int32_t)((uint32_t)fx->alive + 1u);
        }
    } while (--n);
}

#ifndef DE_GAME_YSF
/* FUN_0042a680: the effect from its table record (0x578a70 + 20·id) — the stats copied (given), side, scale 1, 1, 1, id
 * (byte), mode; id byte 0x5E at a height of 1 or more (fcomp test 41h jp: NaN not) or 0x3B: mode 12; speed = the first
 * template's definition +8; each pair (signed template index, signed delay; count +0x10 re-read each pass) → 0x42a370 */
void fx_setup(geffect *fx, int32_t id, int32_t side, const void *stats, int32_t mode)
{
    const uint8_t *rec = *g_fxnew.table + (uint32_t)id * 20u;
    const uint8_t *base = *(const uint8_t *const *)(rec + 4);
    const int8_t *pairs = *(const int8_t *const *)(rec + 8);
    if (stats) memcpy((uint8_t *)fx + 0xd4, stats, 0x34);
    FXM(uint8_t, fx, 0x197) = (uint8_t)side;
    FXM(float, fx, 0x16c) = 1.0f;
    FXM(float, fx, 0x170) = 1.0f;
    FXM(float, fx, 0x174) = 1.0f;
    fx->id = (uint8_t)id;
    FXM(uint8_t, fx, 0x199) = (uint8_t)mode;
    if ((uint8_t)id == 0x5e) {
        if (1.0f <= fx->xform._42) FXM(uint8_t, fx, 0x199) = 12;
    } else if ((uint8_t)id == 0x3b)
        FXM(uint8_t, fx, 0x199) = 12;
    fx->speed = xf32(DF(*(const uint8_t *const *)(base + 8), 8));
    for (uint32_t i = 0; i < *(const uint32_t *)(rec + 0x10); i++)
        fx_child(fx, (const gpsys *)(base + 0xf0 * pairs[2 * i]), pairs[2 * i + 1], 0);
}

/* FUN_004a19c0: GoXx sub 18 (the spring), counted (0x5b8fa8 [18]) */
void xx_spring_init(gxx *x)
{
    x->sub = 0x12;
    g_fxnew.xx_live[18]++;
}

/* FUN_004a1ec0: GoXx sub 20 (the light), counted ([20]); its keys copied from rec (0x4C bytes), start[1] = end[0] = dur[0],
 * end[1] = dur[0] + dur[1] (read from rec) */
void xx_light_init(gxx *x, const void *rec)
{
    const uint32_t *r = rec;
    x->sub = 0x14;
    g_fxnew.xx_live[20]++;
    memcpy(&x->u.light, rec, 0x4c);
    x->u.light.start[1] = r[0xf];
    x->u.light.end[0] = r[0xf];
    x->u.light.end[1] = r[0x10] + r[0xf];
}

/* FUN_004ad1c0: GoXx sub 29 (the target marker), counted ([29]); +0x160 the actor, its position, +0x168 random_f() × 2π */
void xx_target_init(gxx *x, void *actor)
{
    x->sub = 0x1d;
    g_fxnew.xx_live[29]++;
    FXM(void *, x, 0x160) = actor;
    memcpy(x->pos, (const uint8_t *)actor + 0x50, 12);
    FXM(float, x, 0x168) = xf32((long double)random_f() * TWO_PI);
}

#endif
/* FUN_0042fff0 / YSF_00417080: a segment query (0x429160's sibling; GoXx's attack area) — the head from a along d (dwords), unit / ud / len
 * 0 and the flags cleared; +0x30 a, +0x3C a + d (each a float), +0x48 f, +0x4C g, +0x50 h */
void *area_ray_init(void *r, const float *a, const float *d, float f, int32_t g, int32_t h)
{
    gseg *q = r;
    memcpy(q->from, a, 12);
    memcpy(q->dir, d, 12);
    q->unit[0] = 0.0f;
    q->unit[1] = 0.0f;
    q->unit[2] = 0.0f;
    q->unit_ok = 0;
    q->ud = 0.0f;
    q->len_ok = 0;
    q->len = 0.0f;
    q->ud_ok = 0;
    memcpy((uint8_t *)r + 0x30, a, 12);
    const float e0 = xf32((long double)a[0] + d[0]);
    const float e1 = xf32((long double)a[1] + d[1]);
    const float e2 = xf32((long double)a[2] + d[2]);
    FXM(float, r, 0x3c) = e0;
    FXM(float, r, 0x40) = e1;
    FXM(float, r, 0x44) = e2;
    FXM(float, r, 0x48) = xf32(f);
    FXM(int32_t, r, 0x4c) = g;
    FXM(int32_t, r, 0x50) = h;
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_00429a20: an effect — ids 110 / 200 a GoXx (0x4958c0) and none; id 236 takes the player's `under` (when there is one)
 * for the 5th; none while GoParticle's pool is full (cap ≤ n, unsigned); a GoEffect (pool 0x559e7c, 0x1D0; 0x428fa0) with
 * +0x184 h, +0x188 i, +0x19A j, +0x180 k, +0x196 l, placed (0x4281f0), set up (0x42a680: mode 11 when not under, else 9).
 * Then by id: 198 two GoXx — sub 18 at pos (0x4a19c0), sub 20 at pos from the light keys (0x4a1ec0); 240 for the first live
 * actor whose stats (+0xD4) are `stats`, a GoXx sub 29 on it (0x4ad1c0); 12 / 60 with its first GoParticle (0x48fd50) a
 * GoXx attack area (0x4aa2c0) from an 11-dword spec: 3, 0x24641, 0xFF000000, 0, 0, pos x, 0.25 (over pos y), pos z, 0,
 * 2·k, 150 with k = owner +0x16C × (system scale x × 1.7) (a float, kept in retail's first-argument slot) */
void *fx_spawn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side, const void *stats,
               float h, float i, int32_t j, int32_t k, int32_t l)
{
    const fxnew_calls *C = &g_fxnew_calls;
    if (id == 110 || id == 200) {
        C->xx_spawn(id, pos);
        return 0;
    }
    int32_t u = under;                                                  /* ebp */
    if (id == 236 && *g_geffect_player) u = (*g_geffect_player)->under;
    const gpool *pp = &g_gobj.pool[GP_PARTICLE];
    if (pp->cap <= pp->n) return 0;
    void *o = pool_alloc(&g_gobj.pool[GP_EFFECT], 0x1d0);              /* 0x426f80 */
    geffect *fx = o ? effect_new(o) : 0;
    if (!fx) return 0;
    FXM(float, fx, 0x184) = xf32(h);
    FXM(float, fx, 0x188) = xf32(i);
    FXM(uint8_t, fx, 0x19a) = (uint8_t)j;
    FXM(int32_t, fx, 0x180) = k;
    FXM(uint8_t, fx, 0x196) = (uint8_t)l;
    fx_place(fx, pos, rot, scale);
    fx_setup(fx, id, side, stats, u == 0 ? 11 : 9);
    if (id == 198) {
        o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);                     /* 0x403680 */
        gxx *x = o ? C->xx_new198a(o) : 0;
        if (x) {
            memcpy(x->pos, pos, 12);
            xx_spring_init(x);
        }
        o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        x = o ? C->xx_new198b(o) : 0;
        if (x) {
            memcpy(x->pos, pos, 12);
            xx_light_init(x, g_fxnew.light_rec);
        }
    } else if (id == 240) {
        const gpool *ap = &g_gobj.pool[GP_ACTOR];
        const uint32_t n = ap->n;                                       /* eax */
        uint8_t *const *live = (uint8_t *const *)ap->live;             /* ebx */
        for (uint32_t a = 0; a < n; a++) {
            if (live[a] + 0xd4 != (const uint8_t *)stats) continue;
            o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
            gxx *x = o ? C->xx_new240(o) : 0;
            if (x) xx_target_init(x, live[a]);
            break;
        }
    } else if (id == 12 || id == 60) {
        const uint8_t *pt = particle_find(fx);
        if (pt) {
            o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
            gxx *x = o ? C->xx_new12(o) : 0;
            if (x) {
                const gpsys *s = (const gpsys *)(pt + 0x160);
                const float kk = xf32((long double)FXM(float, s->owner, 0x16c) * ((long double)s->scale[0] * K17));   /* arg_0 */
                uint32_t spec[11];                                      /* var_38 */
                memset(spec, 0, sizeof spec);
                const float quarter = 0.25f, reach = 150.0f;              /* .rdata 0x52d66c, 0x52f8e8 */
                const float k2 = xf32((long double)kk + kk);
                memcpy(&spec[5], &pos[0], 4);
                memcpy(&spec[6], &quarter, 4);
                memcpy(&spec[7], &pos[2], 4);
                memcpy(&spec[10], &reach, 4);
                spec[0] = 3;
                memcpy(&spec[9], &k2, 4);
                spec[1] = 0x24641u;
                spec[2] = 0xff000000u;
                C->xx_setup12(x, spec);
            }
        }
    }
    return fx;
}
#endif
