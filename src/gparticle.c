/* gparticle.c — GoParticle's step. See gparticle.h. x87: each retail `fstp dword` forced (xf32), values kept on the x87
 * stack long double; compares decoded as retail branches (each one's NaN case noted); the qword constants are doubles (hex,
 * .rdata VA beside). Retail keeps −10.0f and 0.0 on the x87 stack across the curve paths (and t, 1.0, the angle scales across
 * the inlined lerps): register juggling only. D3DX as retail (d3dx9_43), the frame's matrices 16-aligned as retail's (its
 * body ESP ≡ 0xC mod 16: +0x64, +0xA4, +0xE4, +0x124). The random draws (random_u32 / random_range) in retail's order and
 * count. Retail's SEH frame and stack cookie only guard its two local statics' init (no throw): no unwind. */
#include "gparticle.h"
#include "crandom.h"
#include "crt.h"
#include "gcast.h"
#include "gobj.h"
#include "pacer.h"
#include "ractor.h"
#include "rgoxx.h"
#include "rmesh.h"
#include "rsprite.h"
#include "rview.h"
#include <d3dx9math.h>
#include <string.h>

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }

#ifdef DE_GAME_YSF                        /* the ids are words: a definition's fields lie 4, 6, 8 bytes further on (Ys VI's offsets in the code) */
#define DO(off) ((off) >= 0x14 ? (off) + 8 : (off) >= 0x12 ? (off) + 6 : (off) >= 4 ? (off) + 4 : (off))
#else
#define DO(off) (off)
#endif
#define D8(d, off) (*(const uint8_t *)((d) + DO(off)))               /* a definition record's fields */
#define D16(d, off) (*(const uint16_t *)((d) + DO(off)))
#define D32(d, off) (*(const int32_t *)((d) + DO(off)))
#define DU32(d, off) (*(const uint32_t *)((d) + DO(off)))
#define DF(d, off) (*(const float *)((d) + DO(off)))
#define CV(d, i) ((const ptcurve *)((d) + DO(0x194) + 0x68 * (i)))   /* its curves (gparticle.h PTC_*) */
#define FXM(T, fx, off) (*(T *)((uint8_t *)(fx) + (off)))           /* a GoEffect field by retail offset (geffect.c's) */
#define PS(par) ((const gpsys *)((par) + 0x160))                     /* a parent GoParticle's system */

#define TURN_K 0x1.aceeap-2               /* .rdata 0x52f958 (double)(float)(2π / 15) */
#define TURN_H 0x1.aceeap-3               /* .rdata 0x52f950 half that */
#define SPIN_K 0x1.41b2f8p+0              /* .rdata 0x52f948 (double)(float)(2π / 5) */
#define SPIN_H 0x1.41b2f8p-1              /* .rdata 0x52f940 half that */

static uint8_t s_paused, s_whole, s_follow;
static gplayer *s_subject;
static uint32_t s_guard;
static float s_down10[3], s_down1[3];
static void draw_cb(drawrec *r, uint32_t arg) { actor_draw_cb(r, (ractor *)(uintptr_t)arg); }
gpstep_refs g_gpstep = { &s_paused, &s_whole, &s_follow, &s_subject, &s_guard, s_down10, s_down1, draw_cb };
gpstep_calls g_gpstep_calls = { fx_child, fx_child, shadow_put, shadow_put, shadow_decal, shadow_decal };

/* FUN_00426c50 / YSF_0040ce60 (cdecl; st0): k = (hi − lo) × 0.5; x at or above 0.5 (fcom test ah 1: below or NaN the other way): 1 + k ×
 * (x − 0.5); else v = 1 + k × (0.5 − x) and its reciprocal — x itself when v is 0 (fucom test 44h jnp; NaN divides). The
 * constants: .rdata 0x52c64c 0.5f, 0x52dab8 0.5, 0x52c080 1.0 */
float curve_scale(float x, float lo, float hi)
{
    const long double k = ((long double)hi - lo) * 0.5;
    if (x >= 0.5f) return xf32(k * ((long double)x - 0.5) + 1.0);
    const float v = xf32(k * (0.5 - (long double)x) + 1.0);
    if (v == 0.0f) return x;
    return xf32(1.0L / v);
}

/* FUN_00427b90 / YSF_0040d2d0 (cdecl; st0): n ≤ 2 (unsigned): 1 key its value, else k[0].v + (k[1].v − k[0].v) × t; more: the key whose t
 * is the last at or below t by bisection over [0, n − 1) (fcomp test 41h jne: at or below, NaN too, moves lo), u = (t −
 * its t) × its inv, its v + (the next v − its v) × u (lo past n − 2 — never — the last v) */
float ptcurve_at(const ptcurve *c, float t)
{
    const uint32_t n = c->n;
    if (n <= 2) {
        if (n == 1) return c->k[0].v;
        return xf32((long double)c->k[0].v + ((long double)c->k[1].v - c->k[0].v) * t);
    }
    uint32_t lo = 0, hi = n - 1;
    if (hi != 1)
        do {
            const uint32_t mid = (hi + lo) >> 1;
            if (c->k[mid].t > t) hi = mid;
            else lo = mid;
        } while (lo + 1 != hi);
    if (lo >= n - 1) return c->k[n - 1].v;
    const float v = c->k[lo].v;
    const float u = xf32(((long double)t - c->k[lo].t) * c->k[lo].inv);
    return xf32((long double)v + ((long double)c->k[lo + 1].v - v) * u);
}

/* FUN_00427540 (cdecl; EAX; Felghana: inlined at 0x40f7b0): m = a's alpha × b's as unit floats (rsprite.h g_u8f, .rdata 0x5373d0), 1 + m's float bits << 9
 * (−(bits >> 30) saturating from 2.0) as the alpha byte over a's low 24 bits */
uint32_t rgba_alpha_mul(uint32_t a, uint32_t b)
{
    const float m = xf32((long double)g_u8f[a >> 24] * g_u8f[b >> 24]);
    const uint32_t f = fbits(xf32((long double)m + 1.0));               /* .rdata 0x52c080 */
    const uint32_t x = f << 9 | (0u - (f >> 30));
    return ((x ^ a) & 0xffffffu) ^ x;
}

/* 1 + a unit value as float bits → a colour byte (retail's inlined conversion): the top 8 mantissa bits; 0xFF from 2.0 up
 * and for every negative (bits >> 30 non-zero: −1 or −2 shifted fills the mantissa) — in bits 0..7, 8..15, 16..23 */
static inline uint32_t unit_b(uint32_t f) { return ((f | ((0u - (f >> 30)) >> 9)) >> 15) & 0xffu; }
static inline uint32_t unit_g(uint32_t f) { return ((f | ((0u - (f >> 30)) >> 9)) >> 7) & 0xff00u; }
static inline uint32_t unit_r(uint32_t f) { return ((f << 1) | ((0u - (f >> 30)) >> 8)) & 0xff0000u; }
static inline uint32_t one_plus(float v) { return fbits(xf32((long double)v + 1.0)); }   /* fadd qword 1.0 / fld1 */

/* a curve's first two keys inline (flags bits 1 / 2; any key count): 1 key its value, else k[0].v + (k[1].v − k[0].v) × t */
static float lin2(const ptcurve *c, float t)
{
    if (c->n == 1) return c->k[0].v;
    return xf32((long double)c->k[0].v + ((long double)c->k[1].v - c->k[0].v) * t);
}

static rvert28 *vtx(gpsys *s) { return (rvert28 *)s->inl; }

/* the texture frame: every definition +0x3C steps the next, past +0x40 frames back to 0 (+0x38) or held (signed compares
 * of the bytes) */
static void frame_tick(gpsys *s)
{
    const uint8_t *d = s->def;
    if ((int32_t)s->tick >= D32(d, 0x3c)) {
        s->row++;
        s->tick = 0;
        if ((int32_t)s->row >= D32(d, 0x40)) s->row = D32(d, 0x38) ? 0 : (uint8_t)(s->row - 1);
    }
    s->tick++;
}

/* homing (definition +0x8C1) toward the parent's system position (0 without one): the unit vector to it from pos (each
 * difference a float; vec3_normalize 0x4039a0) */
static void to_parent(const gpsys *s, float *v)
{
    v[0] = v[1] = v[2] = 0.0f;
    if (s->parent) memcpy(v, PS(s->parent)->pos, 12);
    v[0] = xf32((long double)v[0] - s->pos[0]);
    v[1] = xf32((long double)v[1] - s->pos[1]);
    v[2] = xf32((long double)v[2] - s->pos[2]);
    vec3_normalize(v, v);
}

/* FUN_0042a760 / YSF_0040dae0 (thiscall on p + 0x160, retn 4; Felghana: a definition's +0x3D bit 0x10 leaves the effect's transform out, the
 * culling is the respawning particles' (flag 0x800) alone). Whole = unpaused (0x577d07) on a whole sub-step (0x578c01). None left: dead
 * (whole). Held: a whole step counts it down, else nothing. A whole step: left − 1; its effect stopping (+0x194) with
 * definition +0x88D bit 1: dying (fade_rate from the effect's +0x190, else 6, unless set); dying: the hit record freed to
 * its side's pool (0x427240's copy), fade + fade_rate — none (rate 0, past 255: fade 255) left. Then by definition flags
 * (word +0): bits 0 / 1 the curves at t = (total − left) / total (each count a float) → speed, colours, turn and spin rates,
 * scales (bit 0 all through 0x427b90; else the alpha's and the scales' — the rest their first two keys inline); vertex 0's
 * d0 = the colour with the alpha byte less fade (negative: 0) or the parent's (+0x35 bit 0), d1 the second colour;
 * unpaused: rot += spin × step (any non-zero, fucom test 44h jp: NaN too), dir turned by the turn angles (any non-zero, NaN
 * too), a whole step's jitter (definition +0x89A & left's low byte, random_u32's top byte below +0x898: random angles in
 * [+0x89C, +0x8A8) each clamped to ±+0x8B4 when that is non-zero), pos += dir × f64 × speed × step, pos.y −= (+0x890 +
 * +0x894 × age) × step (age total − left, negative left: left − total); the transform: scale (cscale × scale) × yaw-pitch-
 * roll (rot y, x, z) + pos, × its effect's (+0x160 → its transform) unless following (+0x18 and not +0x8C1): the parent's —
 * gone (none left): no more following, nothing left; dying: dying too (its fade_rate, else 6) — whole (1), translation (2),
 * rotation at the effect's translation (3); into p + 0x60; a whole step's homing (+0x8C1 1 / 2 / 3) once age reaches +0x8C8,
 * on a random_u32 top byte below +0x8C3, every +0x8C2 left (idiv); flag 0x200: the animation time (unpaused) and uv scroll
 * (unpaused, either rate non-zero, NaN too); whole: the frame, the children (not dying: up to 8 template indices at
 * +0x18C, 0xFF ends; by the template's +0x34: 0 the first step, 1 the last, 2 at age +0x30, 3 the first and every +0x30
 * (unsigned) left); vertices 1..3 take vertex 0's colours. Bit 2 (neither 0 nor 1): the speed, colours and scales inline
 * (the alpha's through 0x427b90), the colours on all four vertices (no parent alpha), the move without f64 (age total −
 * left), the transform pos × the effect's straight into p + 0x60 (D3DX), whole: the frame. A whole step with flag 0x800 and
 * none left: left = total (respawn). Drawing (0x578c00, some left): culled by the frustum (definition +0x10: the sphere at
 * p + 0x90, radius +0xC — while shown tested every 8 steps, while culled every step) or as its parent; shown: flag 0x400 only
 * ends it with its effect (+0x178 0); else a 36-byte type-0 record on its layer (+0x16): key0 the model's material texture
 * (0x200) or the frame's image texture (+0x40 frames), key1 10000 × the squared, by-3-truncated (__ftol2_sse, idiv) offset of
 * p + 0x90 from the eye less its effect's +0x1C0; its shadow (definition +0x914 the size, non-zero: fcomp test 44h jnp, NaN
 * draws) under rgba_alpha_mul(+0x918, d0), at p + 0x90 lowered 0.35, sized scale.x × +0x914 × cscale.x × its effect's +0x16C
 * — +0x8C0 0: the decal (ground at − 0.75); else the blob kind +0x8C0 when the camera's subject (or the eye) is within 10
 * (35: fcompp thr, d²: test 41h jne — NaN: the blob), after a ray 10 down hitting the meshes' col_c with the ground facing
 * up (n · (0, −1, 0) below 0, fcomp test 5 jp: NaN not); list 3 for the colour 0xFF000000, else 9 */
void particle_step(gpsys *s, void *po)
{
    const gpstep_refs *g = &g_gpstep;
    const gpstep_calls *C = &g_gpstep_calls;
    uint8_t *p = po;
    const uint8_t whole = !*g->paused && *g->whole;                    /* body + 0x37 */
    if (!s->left) goto end;
    if (whole) {
        if (s->hold) {
            s->hold--;
            return;
        }
        s->left--;
        geffect *own = s->owner;
        if (own->check && (D8(s->def, 0x88d) & 2)) {
            s->dying = 1;
            if (!s->fade_rate) {
                const int32_t r = FXM(int32_t, own, 0x190);
                s->fade_rate = r ? r : 6;
            }
        }
        if (s->dying) {
            uint32_t *atk = *(uint32_t **)(p + 0x264);                   /* its hit record: [0] p, [1] its side */
            if (atk) {
                pool_free(&g_fxnew.sides[atk[1]], atk);                 /* 0x427240 */
                *(uint32_t **)(p + 0x264) = 0;
            }
            if (!s->fade_rate) {
                s->left = 0;
                goto end;
            }
            s->fade += s->fade_rate;
            if (s->fade > 0xff) {                                       /* signed */
                s->fade = 0xff;
                s->left = 0;
                goto end;
            }
        }
    } else if (s->hold) return;

    const uint8_t *d = s->def;                                          /* esi */
    const uint16_t fl = D16(d, 0);
    geffect *own = s->owner;
    D3DXMATRIX M __attribute__((aligned(16)));                          /* body + 0x64 */
    uint32_t cb, cg, cr, cb2, cg2, cr2, a8;
    float t;
    if (fl & 3) {
        float ang[3], spin[3], speed;                                   /* body + 0x28, + 0x4C, + 0x24 */
        {
            const float lf = xf32((long double)s->left), tf = xf32((long double)s->total);
            t = xf32(((long double)tf - lf) / tf);                        /* body + 0x38 */
        }
        if (fl & 1) {
            speed = curve_scale(ptcurve_at(CV(d, PTC_SPEED), t), -10.0f, 10.0f);   /* .rdata 0x52f960 / 0x52ec60 */
            a8 = unit_b(one_plus(ptcurve_at(CV(d, PTC_ALPHA), t)));
            cr = unit_r(one_plus(ptcurve_at(CV(d, PTC_R), t)));
            cg = unit_g(one_plus(ptcurve_at(CV(d, PTC_G), t)));
            cb = unit_b(one_plus(ptcurve_at(CV(d, PTC_B), t)));
            cr2 = unit_r(one_plus(ptcurve_at(CV(d, PTC_R2), t)));
            cg2 = unit_g(one_plus(ptcurve_at(CV(d, PTC_G2), t)));
            cb2 = unit_b(one_plus(ptcurve_at(CV(d, PTC_B2), t)));
            for (int k = 0; k < 3; k++) ang[k] = xf32((long double)ptcurve_at(CV(d, PTC_TURN + k), t) * TURN_K - TURN_H);
            for (int k = 0; k < 3; k++) spin[k] = xf32((long double)ptcurve_at(CV(d, PTC_SPIN + k), t) * SPIN_K - SPIN_H);
        } else {                                                        /* bit 1 (retail's `test al, 2` here always passes) */
            speed = curve_scale(lin2(CV(d, PTC_SPEED), t), -10.0f, 10.0f);
            a8 = unit_b(one_plus(ptcurve_at(CV(d, PTC_ALPHA), t)));
            cr = unit_r(one_plus(lin2(CV(d, PTC_R), t)));
            cg = unit_g(one_plus(lin2(CV(d, PTC_G), t)));
            cb = unit_b(one_plus(lin2(CV(d, PTC_B), t)));
            cr2 = unit_r(one_plus(lin2(CV(d, PTC_R2), t)));
            cg2 = unit_g(one_plus(lin2(CV(d, PTC_G2), t)));
            cb2 = unit_b(one_plus(lin2(CV(d, PTC_B2), t)));
            for (int k = 0; k < 3; k++) ang[k] = xf32((long double)lin2(CV(d, PTC_TURN + k), t) * TURN_K - TURN_H);
            for (int k = 0; k < 3; k++) spin[k] = xf32((long double)lin2(CV(d, PTC_SPIN + k), t) * SPIN_K - SPIN_H);
        }
        for (int k = 0; k < 3; k++) s->cscale[k] = curve_scale(ptcurve_at(CV(d, PTC_SCALE + k), t), -10.0f, 10.0f);

        uint32_t a = a8 - (uint32_t)s->fade;
        a = (int32_t)a < 0 ? 0 : a << 24;                               /* sub; jns */
        if ((D8(d, 0x35) & 1) && s->parent) a = ((const rvert28 *)PS(s->parent)->inl)[0].d0 & 0xff000000u;
        vtx(s)[0].d0 = cb | cg | cr | a;
        vtx(s)[0].d1 = cb2 | cg2 | cr2;

        if (!*g->paused) {
            if (spin[0] != 0.0f || spin[1] != 0.0f || spin[2] != 0.0f) {
                const long double st = g_pacer_cfg->step;               /* 0x56a030 */
                const float r0 = xf32(spin[0] * st), r1 = xf32(spin[1] * st), r2 = xf32(st * spin[2]);
                s->rot[0] = xf32((long double)r0 + s->rot[0]);
                s->rot[1] = xf32((long double)s->rot[1] + r1);
                s->rot[2] = xf32((long double)r2 + s->rot[2]);
            }
            if (0.0f != ang[0] || 0.0f != ang[1] || 0.0f != ang[2]) vec_turn(s->dir, ang);   /* 0x427b10 */
            if (whole) {
                const uint8_t m = D8(s->def, 0x89a);
                if (m && (m & (uint8_t)s->left)) {
                    const uint8_t *dj = s->def;
                    if (random_u32() >> 24 < D8(dj, 0x898)) {
                        ang[0] = random_range(DF(s->def, 0x89c), DF(s->def, 0x8a8));   /* 0x429130 */
                        ang[1] = random_range(DF(s->def, 0x8a0), DF(s->def, 0x8ac));
                        ang[2] = random_range(DF(s->def, 0x8a4), DF(s->def, 0x8b0));
                        const uint8_t *dc = s->def;
                        for (int k = 0; k < 3; k++) {
                            const float L = DF(dc, 0x8b4 + 4 * k);
                            if (0.0f == L) continue;                    /* fcom test 44h jnp: equal (NaN clamps) */
                            if (L <= ang[k]) ang[k] = L;                /* fcomp test 41h jp: above or NaN the other way */
                            else {
                                const float nl = xf32(-(long double)L);
                                if (nl >= ang[k]) ang[k] = nl;          /* fcom test ah 1: below or NaN kept */
                            }
                        }
                        vec_turn(s->dir, ang);
                    }
                }
            }
            const float a0 = xf32((long double)s->f64 * speed);
            const float am = xf32((long double)a0 * g_pacer_cfg->step);
            const float m0 = xf32((long double)s->dir[0] * am), m1 = xf32((long double)s->dir[1] * am);
            const float m2 = xf32((long double)am * s->dir[2]);
            s->pos[0] = xf32((long double)s->pos[0] + m0);
            s->pos[1] = xf32((long double)s->pos[1] + m1);
            s->pos[2] = xf32((long double)m2 + s->pos[2]);
            const int32_t age = s->left < 0 ? (int32_t)((uint32_t)s->left - (uint32_t)s->total)
                                            : (int32_t)((uint32_t)s->total - (uint32_t)s->left);
            const float gv = xf32((long double)DF(s->def, 0x894) * age + DF(s->def, 0x890));
            const float gs = xf32((long double)gv * g_pacer_cfg->step);
            s->pos[1] = xf32((long double)s->pos[1] - gs);
        }

        D3DXMATRIX R __attribute__((aligned(16)));                      /* body + 0xE4 */
        {
            const float sz = xf32((long double)s->cscale[2] * s->scale[2]);
            const float sy = xf32((long double)s->cscale[1] * s->scale[1]);
            const float sx = xf32((long double)s->cscale[0] * s->scale[0]);
            D3DXMatrixScaling(&M, sx, sy, sz);
        }
        D3DXMatrixRotationYawPitchRoll(&R, s->rot[1], s->rot[0], s->rot[2]);
        D3DXMatrixMultiply(&M, &M, &R);
        M._41 = xf32((long double)M._41 + s->pos[0]);
        M._42 = xf32((long double)s->pos[1] + M._42);
        M._43 = xf32((long double)s->pos[2] + M._43);
        const uint8_t fw = s->follow;
        if (!fw || D8(s->def, 0x8c1)) {
#ifdef DE_GAME_YSF
            if (!(D8(s->def, 0x35) & 0x10))                             /* 0x40e99a */
#endif
            D3DXMatrixMultiply(&M, &M, FXM(const D3DXMATRIX *, s->owner, 0x160));
        }
        else if (s->parent) {
            const uint8_t *par = s->parent;
            if (!PS(par)->left) {
                s->left = 0;
                s->parent = 0;
                s->follow = 0;
                goto end;
            }
            if (PS(par)->dying) {
                s->dying = 1;
                if (!s->fade_rate) s->fade_rate = PS(par)->fade_rate ? PS(par)->fade_rate : 6;
            }
            const float *pm = (const float *)(par + 0x60);              /* its transform */
            if (fw == 1) D3DXMatrixMultiply(&M, &M, (const D3DXMATRIX *)pm);
            else if (fw == 2) {
                M._41 = xf32((long double)M._41 + pm[12]);
                M._42 = xf32((long double)pm[13] + M._42);
                M._43 = xf32((long double)pm[14] + M._43);
            } else if (fw == 3) {
                D3DXMATRIX N __attribute__((aligned(16)));              /* body + 0xA4 */
                D3DXMATRIX T __attribute__((aligned(16)));              /* body + 0x124 */
                const float *ow = FXM(const float *, s->owner, 0x160);
                N._11 = pm[0]; N._12 = pm[1]; N._13 = pm[2]; N._14 = 0.0f;
                N._21 = pm[4]; N._22 = pm[5]; N._23 = pm[6]; N._24 = 0.0f;
                N._31 = pm[8]; N._32 = pm[9]; N._33 = pm[10]; N._34 = 0.0f;
                N._41 = ow[12]; N._42 = ow[13]; N._43 = ow[14]; N._44 = 1.0f;
                D3DXMatrixMultiply(&T, &M, &N);
                memcpy(&M, &T, 64);
            }
        }
        memcpy(p + 0x60, &M, 64);

        d = s->def;
        if (whole && D8(d, 0x8c1) && (int32_t)((uint32_t)s->total - (uint32_t)s->left) >= D32(d, 0x8c8)) {
            const uint8_t *dh = d;
            if (random_u32() >> 24 < D8(dh, 0x8c3) && s->left % (int32_t)D8(dh, 0x8c2) == 0) {   /* idiv (a 0 period faults) */
                float v[3];                                             /* body + 0x28 */
                const uint8_t mode = D8(dh, 0x8c1);
                if (mode == 1) {                                        /* dir turned to the parent */
                    to_parent(s, v);
                    const float len = vec3_length(s->dir);              /* 0x403940 */
                    const float q0 = xf32((long double)v[0] * len), q1 = xf32((long double)len * v[1]);
                    const float q2 = xf32((long double)len * v[2]);
                    s->dir[0] = q0;
                    s->dir[1] = q1;
                    s->dir[2] = q2;
                } else if (mode == 2) {                                 /* a step toward it (no × step) */
                    to_parent(s, v);
                    const float len = vec3_length(s->dir);
                    v[0] = xf32((long double)v[0] * len);
                    v[1] = xf32((long double)len * v[1]);
                    v[2] = xf32((long double)len * v[2]);
                    const float sp = xf32((long double)s->f64 * speed);
                    const float e0 = xf32((long double)v[0] * sp), e1 = xf32((long double)sp * v[1]);
                    const float e2 = xf32((long double)sp * v[2]);
                    const float h = xf32((long double)DF(dh, 0x8c4) + 1.0);   /* .rdata 0x52c080 */
                    const float q0 = xf32((long double)e0 * h), q1 = xf32((long double)e1 * h), q2 = xf32((long double)h * e2);
                    s->pos[0] = xf32((long double)q0 + s->pos[0]);
                    s->pos[1] = xf32((long double)q1 + s->pos[1]);
                    s->pos[2] = xf32((long double)q2 + s->pos[2]);
                } else if (mode == 3) {                                 /* dir blended toward it by left / total, its length kept */
                    const int32_t left = s->left;                        /* body + 0x3C */
                    to_parent(s, v);
                    const float lf = xf32((long double)left), tf = xf32((long double)s->total);
                    const float f = xf32((long double)lf / tf);
                    const float len0 = vec3_length(s->dir);              /* body + 0x48 */
                    const float h = xf32(1.0L - f);
                    const float a0 = xf32((long double)v[0] * h), a1 = xf32((long double)h * v[1]);
                    const float a2 = xf32((long double)h * v[2]);
                    const float b0 = xf32((long double)f * s->dir[0]), b1 = xf32((long double)s->dir[1] * f);
                    const float b2 = xf32((long double)f * s->dir[2]);
                    s->dir[0] = xf32((long double)b0 + a0);
                    s->dir[1] = xf32((long double)b1 + a1);
                    s->dir[2] = xf32((long double)b2 + a2);
                    const float len1 = vec3_length(s->dir);
                    if (len1 != 0.0f) {                                 /* fucom test 44h jnp: NaN scales */
                        const float k = xf32((long double)len0 / len1);
                        s->dir[0] = xf32((long double)k * s->dir[0]);
                        s->dir[1] = xf32((long double)k * s->dir[1]);
                        s->dir[2] = xf32((long double)k * s->dir[2]);
                    }
                }
            }
        }

        d = s->def;
        if (D16(d, 0) & 0x200) {
            if (*g->paused) goto frames;
            const float dt = xf32((long double)DF(d, 0x14) * g_pacer_cfg->step);
            const float tm = xf32((long double)dt + s->time);
            s->time = tm;
            if (DF(d, 0x1c) <= tm) s->time = D8(d, 0x13) ? DF(d, 0x18) : DF(d, 0x1c);   /* fcompp test 41h jp: NaN not */
        }
        if (!*g->paused && (D16(d, 0) & 0x200) && (0.0f != DF(d, 0x184) || 0.0f != DF(d, 0x188))) {
            const float du = xf32((long double)DF(d, 0x184) * g_pacer_cfg->step);
            s->uv[0] = xf32((long double)du + s->uv[0]);
            const float dv = xf32((long double)DF(d, 0x188) * g_pacer_cfg->step);
            s->uv[1] = xf32((long double)dv + s->uv[1]);
        }
    frames:
        if (whole) {
            frame_tick(s);
            if (!s->dying)
                for (uint8_t k = 0; k < 8; k++) {
                    const uint8_t ti = D8(s->def, 0x18c + k);
                    if (ti == 0xff) break;
                    geffect *fx = s->owner;
                    const uint8_t *rec = *g_fxnew.table + 20u * fx->id;
                    const gpsys *tp = (const gpsys *)(*(const uint8_t *const *)(rec + 4) + 0xf0u * ti);
                    const uint8_t *td = tp->def;
                    const int32_t last = (int32_t)((uint32_t)s->total - 1u);
                    switch (D8(td, 0x34)) {
                    case 0:
                        if (s->left == last) C->child_b(fx, tp, 0, p);
                        break;
                    case 1:
                        if (!s->left) C->child_b(fx, tp, 0, p);
                        break;
                    case 2: {
                        const int32_t age = s->left < 0 ? (int32_t)((uint32_t)s->left - (uint32_t)s->total)
                                                        : (int32_t)((uint32_t)s->total - (uint32_t)s->left);
                        if (age == D32(td, 0x30)) C->child_b(fx, tp, 0, p);
                        break;
                    }
                    case 3:
                        if (!s->left) break;
                        if (s->left == last) C->child_a(fx, tp, 0, p);
                        {
                            const uint32_t n = DU32(tp->def, 0x30);
                            if (n && (uint32_t)s->left % n == 0) C->child_b(s->owner, tp, 0, p);   /* div */
                        }
                        break;
                    }
                }
        }
        for (int i = 1; i < 4; i++) vtx(s)[i].d0 = vtx(s)[0].d0;
        for (int i = 1; i < 4; i++) vtx(s)[i].d1 = vtx(s)[0].d1;
    } else if (fl & 4) {
        {
            const float lf = xf32((long double)s->left), tf = xf32((long double)s->total);
            t = xf32(((long double)tf - lf) / tf);
        }
        const float speed = curve_scale(lin2(CV(d, PTC_SPEED), t), -10.0f, 10.0f);   /* body + 0x48 */
        a8 = unit_b(one_plus(ptcurve_at(CV(d, PTC_ALPHA), t)));
        cr = unit_r(one_plus(lin2(CV(d, PTC_R), t)));
        cg = unit_g(one_plus(lin2(CV(d, PTC_G), t)));
        cb = unit_b(one_plus(lin2(CV(d, PTC_B), t)));
        cr2 = unit_r(one_plus(lin2(CV(d, PTC_R2), t)));
        cg2 = unit_g(one_plus(lin2(CV(d, PTC_G2), t)));
        cb2 = unit_b(one_plus(lin2(CV(d, PTC_B2), t)));
        for (int k = 0; k < 3; k++) s->cscale[k] = curve_scale(lin2(CV(d, PTC_SCALE + k), t), -10.0f, 10.0f);
        uint32_t a = a8 - (uint32_t)s->fade;
        a = (int32_t)a < 0 ? 0 : a << 24;
        const uint32_t c0 = cb | cg | cr | a, c1 = cb2 | cg2 | cr2;
        for (int i = 0; i < 4; i++) vtx(s)[i].d0 = c0;
        for (int i = 0; i < 4; i++) vtx(s)[i].d1 = c1;
        if (!*g->paused) {
            const float am = xf32((long double)speed * g_pacer_cfg->step);
            const float m0 = xf32((long double)am * s->dir[0]), m1 = xf32((long double)s->dir[1] * am);
            const float m2 = xf32((long double)am * s->dir[2]);
            s->pos[0] = xf32((long double)m0 + s->pos[0]);
            s->pos[1] = xf32((long double)m1 + s->pos[1]);
            s->pos[2] = xf32((long double)s->pos[2] + m2);
            const int32_t age = (int32_t)((uint32_t)s->total - (uint32_t)s->left);
            const float gv = xf32((long double)age * DF(s->def, 0x894) + DF(s->def, 0x890));
            const float gs = xf32((long double)gv * g_pacer_cfg->step);
            s->pos[1] = xf32((long double)s->pos[1] - gs);
        }
        D3DXMATRIX *L = (D3DXMATRIX *)(p + 0x60);
        D3DXMatrixTranslation(L, s->pos[0], s->pos[1], s->pos[2]);
        D3DXMatrixMultiply(L, L, FXM(const D3DXMATRIX *, own, 0x160));
        if (!whole) goto end;
        frame_tick(s);
    }
    if (whole && (D16(s->def, 0) & 0x800) && !s->left) s->left = s->total;

end:
    if (!s->left) {
        if (whole) {
            ((gobj *)p)->state |= 2;
            ((gobj *)p)->flags &= ~0x80u;
        }
        return;
    }
    if (!*g->follow) return;
    d = s->def;
    const float *at0 = (const float *)(p + 0x90);                      /* its transform's translation */
#ifdef DE_GAME_YSF
    if (!(D16(d, 0) & 0x800)) goto shown;                              /* 0x40f55a */
#endif
    if (D8(d, 0x10)) {
        if (s->stop) {
            if (rs_frustum_sphere(at0, DF(d, 0xc))) {                   /* 0x427720 */
                s->stop = 0;
                s->cull_wait = 8;
            }
        } else if (s->cull_wait) s->cull_wait--;
        else if (!rs_frustum_sphere(at0, DF(d, 0xc))) s->stop = 1;
        else s->cull_wait = 8;
    } else if (s->parent) s->stop = PS(s->parent)->stop;
    if (s->stop) return;
#ifdef DE_GAME_YSF
shown:
#endif
    if (D16(d, 0) & 0x400) {
        if (!s->owner->alive) s->left = 0;
        return;
    }
    drawrec_cb *r = draw_alloc(s->mode, 0, 36);                         /* 0x4dd6b0 */
    if (r) {
        const uint8_t *dr = s->def;
        uint32_t key = 0;                                               /* body + 0x24 */
        if (D16(dr, 0) & 0x200) key = g_models[D8(dr, 0x12)]->materials->tex_a;
        else if (D32(dr, 0x40)) key = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_ACTOR + D32(dr, 0x44 + 4 * s->row)];
        const float e0 = xf32((long double)at0[0] - g_view->eye[0]);
        const float e1 = xf32((long double)at0[1] - g_view->eye[1]);
        const float e2 = xf32((long double)at0[2] - g_view->eye[2]);
        const float *od = s->owner->dir;                                /* its effect's +0x1C0 */
        const float q0 = xf32((long double)e0 - od[0]), q1 = xf32((long double)e1 - od[1]), q2 = xf32((long double)e2 - od[2]);
        const int32_t x = crt_ftol(q0) / 3 * 3, y = crt_ftol(q1) / 3 * 3, z = crt_ftol(q2) / 3 * 3;   /* 0x4f6ad0 */
        r->h.key0 = (int32_t)key;
        r->h.key1 = (int32_t)(((uint32_t)z * (uint32_t)z + (uint32_t)y * (uint32_t)y + (uint32_t)x * (uint32_t)x) * 10000u);
        r->fn = g->cb;
        r->arg = (uint32_t)(uintptr_t)p;
    }

    d = s->def;
    if (0.0f == DF(d, 0x914)) return;
    float at[3];                                                        /* body + 0x4C */
    memcpy(at, at0, 12);
    at[1] = xf32((long double)at[1] - 0x1.666666p-2);                   /* .rdata 0x52f938 (double)0.35f */
    const uint32_t key = DU32(d, 0x918);
    const uint32_t rgba = rgba_alpha_mul(key, vtx(s)[0].d0);
    const float size = xf32((long double)s->scale[0] * DF(d, 0x914) * s->cscale[0] * FXM(float, s->owner, 0x16c));
    if (!D8(d, 0x8c0)) {
        const float ground = xf32((long double)at[1] - 0.75);           /* .rdata 0x52f928 */
        if (key == 0xff000000u) C->decal_a(3, rgba, at, size, ground, 0);
        else C->decal_b(9, rgba, at, size, ground, 0);
        return;
    }
    float thr = 100.0f;                                                 /* .rdata 0x52f934 */
    float v[3];                                                         /* body + 0x28 */
    int32_t blob = 1;
    const gplayer *sj = *g->subject;
    if (sj) {
        v[0] = xf32((long double)at[0] - sj->pos[0]);
        v[1] = xf32((long double)at[1] - sj->pos[1]);
        v[2] = xf32((long double)at[2] - sj->pos[2]);
    } else {
        v[0] = xf32((long double)at[0] - g_view->eye[0]);
        v[1] = xf32((long double)at[1] - g_view->eye[1]);
        v[2] = xf32((long double)at[2] - g_view->eye[2]);
        thr = 1225.0f;                                                  /* .rdata 0x52f930 */
    }
    const float d2 = xf32((long double)v[0] * v[0] + (long double)v[1] * v[1] + (long double)v[2] * v[2]);
    if (thr > d2) blob = 0;
    uint32_t gd = *g->guard;                                            /* the statics, built on first use */
    if (!(gd & 1)) {
        gd |= 1;
        *g->guard = gd;
        g->down10[0] = 0.0f;
        g->down10[1] = -10.0f;                                          /* .rdata 0x52f960 */
        g->down10[2] = 0.0f;
    }
    if (!(gd & 2)) {
        gd |= 2;
        *g->guard = gd;
        g->down1[0] = 0.0f;
        g->down1[1] = -1.0f;                                            /* .rdata 0x52f828 */
        g->down1[2] = 0.0f;
    }
    gray ray;                                                           /* body + 0x16C */
    ray_init(&ray, at, g->down10);                                      /* 0x429160 */
    if (!ray_cast_c(&ray)) return;                                      /* 0x437bd0 */
    const float dot = xf32((long double)ray.n[1] * g->down1[1] + (long double)ray.n[0] * g->down1[0]
                           + (long double)ray.n[2] * g->down1[2]);
    if (!(dot < 0.0f)) return;                                          /* fcomp .rdata 0x52be64 0.0f */
    d = s->def;
    if (DU32(d, 0x918) == 0xff000000u) C->shadow_a(3, rgba, at, size, ray.hit[1], D8(d, 0x8c0), ray.n, blob);
    else C->shadow_b(9, rgba, at, size, ray.hit[1], D8(d, 0x8c0), ray.n, blob);
}
