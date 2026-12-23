/* gxx17.c — GoXx sub 17, the projectile. See gxx17.h. x87: each retail `fstp dword` forced (xf32); values kept on the
 * x87 stack long double; operand orders as retail's (its sums are not reassociated); compares as retail orders them, each
 * one's NaN case noted where it decides; __ftol2_sse is crt_ftol, the inline `fldcw | 0C00h; fistp` truncation trunc64 /
 * trunc32; the qword constants are the doubles of floats (hex, .rdata VA beside). Every `new` is the pool's alloc
 * (0x403680) + the constructor (0x4a12e0); retail's catch (the pool's free 0x403a60) cannot run: the constructor cannot
 * throw. Only b 5 and 6 (and the shared head and tail) run in the corpus (leg-04a); the rest is read from the asm. */
#include "gxx17.h"
#include "retail_data.h"
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gaim.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "ghit.h"
#include "gmath.h"
#include "gobj.h"
#include "gregion.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "pstats.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rtext.h"
#ifdef DE_GAME_YSF        /* the pieces and most behaviours are Felghana's too (sub 17's update there: ysf/xx5.c), under the names of ysf/proj17.h */
#include "ysf/proj17.h"
#else
#define G17 static
#define G17_SIDE(p) 1                     /* the effects' side */
#define G17_DOWN03 2u                     /* the statics' guard bits */
#define G17_GROW 4u
#define G17_DUST 0x192                    /* the dust's image */
#define G17_SKIM 20                       /* what the burst's sixteen do */
#define G17_WATER 0x1.29999ap+2f          /* the ripples' height */
#define G17_TINT 22                       /* the behaviour that tints instead of healing */
#define G17_HEAL 88                       /* the heal's sound */
#define G17_LIGHT(p)                      /* kind 133 there brakes less */
#define G17_LATER 0                       /* an actor's fields past its volume */
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
/* `fldcw | 0C00h; fistp qword`: truncated toward 0, the low dword (the values here fit) */
static inline uint32_t trunc64(long double x) { return (uint32_t)(int64_t)x; }
/* `fistp dword` under the truncating word */
static inline int32_t trunc32(long double x) { return (int32_t)x; }
/* fild of a dword read unsigned (+ 2^32 below 0: .rdata 0x52dd58) */
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}

#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define K256 0x1.45f306p+5                /* qword 0x52f8c0: (double)(float)(256 / 2π) */
#define KDEG 0x1.ca5dcp+5                 /* qword 0x534dc0: 57.2957763671875 */
#define C995 0x1.fd70a4p-1                /* qword 0x532470: (double)0.995f */
#define C001 0x1.47ae14p-7                /* qword 0x531588: (double)0.01f */
#define C03 0x1.333334p-2                 /* qword 0x5311d8: (double)0.3f */
#define NEG_HALF_PI (-0x1.921fb6p+0)      /* qword 0x52ff08 */
#define DEG2RAD_N (-0x1.1df46ap-6)        /* qword 0x534d90: (double)(float)(−π / 180) */

const uint8_t g_gxx17_caps[4] = { 7, 11, 15, 0 };   /* .rdata 0x534d98 (rhost checks it): b 8's actors of a kind at most,
                                                     * by difficulty */

static uint8_t s_paused, s_whole, s_follow;
static gplayer *s_players[3];
static int32_t s_held;
static uint32_t s_xx_live[33], s_guard;
static float s_down3[3], s_down03[3], s_grow[3];
RETAIL_STATIC(0x569a88, const float, s_up, [3]) = { 0.0f, 1.0f, 0.0f };
RETAIL_STATIC(0x569aac, const float, s_fwd, [3]) = { 0.0f, 0.0f, -1.0f };
RETAIL_STATIC(0x569b10, const float, s_last, [4]) = { 0.0f, 0.0f, 0.0f, 1.0f };
gxx17_refs g_gxx17 = { &s_paused, &s_whole, &s_follow, s_players, &s_held, s_xx_live, &s_guard, s_down3, s_down03, s_grow,
                       s_up, s_fwd, s_last };
gxx17_calls g_gxx17_calls = { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, hit_object, hit_object,
                              actor_spawn, actor_spawn, ps_update, xx_projectile, dmg_number, dmg_number, shadow_put,
                              xx_floor_setup };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */

static void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }
static float *frame(gxx *o) { return (float *)((uint8_t *)o + 0x20); }
/* the frame the identity (.data 0x569ae0), its point the projectile's (dword copies) */
G17 void frame_at(gxx *o)
{
    memcpy(frame(o), g_identity, 64);
    memcpy(o->pos, o->u.proj.at, 12);
}
static gplayer *player(void) { return g_gxx17.players[0]; }
static const void *owner_stats(const gxx_proj *p) { return (const uint8_t *)p->owner + 0xd4; }

/* v = d × f10 (s a float), v.y − f12; f10 = |v| (0x403940); d = v / |v| (1 / |v| a float; 0 when |v| is 0) */
G17 void fall(gxx_proj *p, float *v)
{
    const float s = p->f10;
    v[0] = xf32((long double)s * p->d[0]);
    v[1] = xf32((long double)p->d[1] * s);
    v[2] = xf32((long double)s * p->d[2]);
    v[1] = xf32((long double)v[1] - p->f12);
    const float len = vec3_length(v);
    p->f10 = len;
    float u[3];
    if (0.0f == len) u[0] = u[1] = u[2] = 0.0f;                         /* (NaN: divides) */
    else {
        const float inv = xf32(1.0L / len);
        u[0] = xf32((long double)inv * v[0]);
        u[1] = xf32((long double)inv * v[1]);
        u[2] = xf32((long double)inv * v[2]);
    }
    memcpy(p->d, u, 12);
}
/* v = d × f10 (s a float) */
G17 void step_v(const gxx_proj *p, float *v)
{
    const float s = p->f10;
    v[0] = xf32((long double)s * p->d[0]);
    v[1] = xf32((long double)p->d[1] * s);
    v[2] = xf32((long double)s * p->d[2]);
}
G17 void at_add(gxx_proj *p, const float *v)
{
    p->at[0] = xf32((long double)p->at[0] + v[0]);
    p->at[1] = xf32((long double)p->at[1] + v[1]);
    p->at[2] = xf32((long double)p->at[2] + v[2]);
}
/* a hit's n · v, retail's grouping at every cast (x87: (n.x v.x + n.y v.y) + n.z v.z), a float */
G17 float hit_dot(const gray *r, const float *v)
{
    return xf32(((long double)r->n[0] * v[0] + (long double)r->n[1] * v[1]) + (long double)r->n[2] * v[2]);
}
/* a hit from behind (dot < 0): the point 99.5 % of the way to the hit; v += n × (dot × −2) (each a float); d = unit(v) */
G17 void reflect(gxx_proj *p, const gray *r, float *v, float dot)
{
    p->at[0] = xf32(((long double)r->hit[0] - p->at[0]) * C995 + p->at[0]);
    p->at[1] = xf32(((long double)r->hit[1] - p->at[1]) * C995 + p->at[1]);
    p->at[2] = xf32(C995 * ((long double)r->hit[2] - p->at[2]) + p->at[2]);
    const float k = xf32((long double)dot * -2.0);                       /* .rdata 0x531488 */
    const float w0 = xf32((long double)r->n[0] * k), w1 = xf32((long double)r->n[1] * k), w2 = xf32((long double)k * r->n[2]);
    v[0] = xf32((long double)w0 + v[0]);
    v[1] = xf32((long double)w1 + v[1]);
    v[2] = xf32((long double)v[2] + w2);
    vec3_normalize(p->d, v);
}
/* f10 × factor (a float), v = d × it */
G17 void slow(gxx_proj *p, float *v, long double factor)
{
    const float s = xf32((long double)p->f10 * factor);
    p->f10 = s;
    v[0] = xf32((long double)s * p->d[0]);
    v[1] = xf32((long double)p->d[1] * s);
    v[2] = xf32((long double)s * p->d[2]);
}
/* the corkscrew's turn (b 3 11 16 18): a = (n × trunc(f19) + 90) mod 360 (unsigned); c = cos256[(−64 − ftol(a × π / 180 ×
 * −256 / 2π)) & 255]; k = ftol(c × f20 × 256 / 2π); the yaw matrix by k (cos256 / sin from the table) turning d → out */
G17 void corkscrew(const gxx_proj *p, D3DXVECTOR4 *out)
{
    float m[16];
    memcpy(m, g_identity, 64);
    const uint32_t a = (p->n * trunc64(p->f19) + 90u) % 360u;
    const int32_t i = crt_ftol(u2ld(a) * PI_D / 180.0 * -K256);          /* .rdata 0x52ec48, 0x534dd0 */
    const int32_t k = crt_ftol((long double)g_cos256[(uint8_t)(-64 - i)] * p->f20 * K256);
    m[0] = g_cos256[(uint8_t)k];
    m[2] = g_cos256[(uint8_t)(k - 64)];
    m[8] = -m[2];
    m[10] = m[0];
    D3DXVec3Transform(out, (const D3DXVECTOR3 *)p->d, (const D3DXMATRIX *)m);
}
/* the weave (b 4 / 10): w = unit(d × up); its amplitude f20 × sin(((n × trunc(f19)) mod 360) × π / 180) (the angle a float;
 * fsin: 0x4b19a0); the frame the identity at the point + w (each a float) */
G17 void weave(gxx *o)
{
    gxx_proj *p = &o->u.proj;
    const float *up = g_gxx17.up;
    float w[3];
    w[0] = xf32((long double)p->d[2] * up[1] - (long double)p->d[1] * up[2]);
    w[1] = xf32((long double)up[2] * p->d[0] - (long double)p->d[2] * up[0]);
    w[2] = xf32((long double)up[0] * p->d[1] - (long double)up[1] * p->d[0]);
    vec3_normalize(w, w);
    const uint32_t a = p->n * trunc64(p->f19) % 360u;
    const float ang = xf32((long double)(int32_t)a * PI_D / 180.0);
    const float sn = xf32(x87_fsin(ang));                               /* 0x4b19a0's st0, stored a float */
    const float amp = xf32((long double)p->f20 * sn);
    w[0] = xf32((long double)amp * w[0]);
    w[1] = xf32((long double)amp * w[1]);
    w[2] = xf32((long double)amp * w[2]);
    w[0] = xf32((long double)p->at[0] + w[0]);
    w[1] = xf32((long double)p->at[1] + w[1]);
    w[2] = xf32((long double)p->at[2] + w[2]);
    memcpy(frame(o), g_identity, 64);
    memcpy(o->pos, w, 12);
}
/* b 9 / 17: the frame turned about d by f21 degrees (back, a float), then f21 += 8 (qword 0x52dad0) */
G17 void tumble(gxx *o)
{
    gxx_proj *p = &o->u.proj;
    const float zero[3] = { 0.0f, 0.0f, 0.0f };
    float t[3];
    const float ang = xf32((long double)p->f21 * DEG2RAD_N);
    aim_turn(t, zero, p->d, g_gxx17.up, ang);
    D3DXMATRIX m, m2;
    const float zero2[3] = { 0.0f, 0.0f, 0.0f };
    mat_aim((float *)&m, zero2, p->d, t);
    D3DXMatrixMultiply(&m2, &m, (const D3DXMATRIX *)frame(o));
    memcpy(frame(o), &m2, 64);
    p->f21 = xf32((long double)p->f21 + 8.0);
}
/* the bomb (b 7 / 8): its sub-16 GoXx (+0x160) follows: its point, its volume's centre 0.3 above (each a float), radius 0.5 */
G17 void bomb_volume(gxx_proj *p)
{
    gxx *h = (gxx *)p->owner;
    memcpy(h->pos, p->at, 12);
    h->coll.at[0] = xf32((long double)p->at[0] + 0.0);
    h->coll.at[1] = xf32((long double)p->at[1] + C03);
    h->coll.at[2] = xf32((long double)p->at[2] + 0.0);
    h->coll.r = 0.5f;
}
/* the bomb carried and thrown (b 7 / 8 after the player's attack hits its volume): d = toward the player's facing (the
 * attack volume a cylinder: from the player, else the heading through cos256), flat (0x41f810), lerped toward up by t,
 * unit; the speed (r + base) / 60 (r a draw mod 4; qword constants), the fall 0.011333333 (dword 0x534db8); one fall step
 * with the fall's qword (0x534db0) and the point advanced; the volume follows */
static void bomb_throw(gxx *o, long double t_cyl, long double base_cyl, long double t_turn, long double base_turn, int32_t mod)
{
    gxx_proj *p = &o->u.proj;
    const gplayer *pl = player();
    const float *up = g_gxx17.up;
    long double base, t_lo;
    if (pl->hit.cyl == 1) {
        p->d[0] = xf32((long double)p->at[0] - pl->pos[0]);
        p->d[1] = xf32((long double)p->at[1] - pl->pos[1]);
        p->d[2] = xf32((long double)p->at[2] - pl->pos[2]);
        base = base_cyl;
        t_lo = t_cyl;
    } else {
        const int32_t k = crt_ftol((long double)pl->heading * K256);
        p->d[0] = g_cos256[(uint8_t)k];
        p->d[2] = g_cos256[(uint8_t)(k - 64)];
        base = base_turn;
        t_lo = t_turn;
    }
    vec_xz_unit(p->d, p->d);
    const float t = xf32((long double)((int32_t)random_u15() % mod) * C001 + t_lo);
    p->d[0] = xf32(((long double)up[0] - p->d[0]) * t + p->d[0]);
    p->d[1] = xf32(((long double)up[1] - p->d[1]) * t + p->d[1]);
    p->d[2] = xf32((long double)t * ((long double)up[2] - p->d[2]) + p->d[2]);
    vec3_normalize(p->d, p->d);
    const int32_t r = (int32_t)random_u15() % 4;
    p->f10 = xf32(((long double)r + base) / 60.0);                        /* .rdata 0x52ebe0 */
    p->f12 = 0x1.735ee4p-7f;                                             /* .rdata 0x534db8: 0.011333333 */
    const float s = p->f10;
    float v[3];
    v[0] = xf32((long double)p->d[0] * s);
    v[1] = xf32((long double)p->d[1] * s);
    v[2] = xf32((long double)s * p->d[2]);
    v[1] = xf32((long double)v[1] - 0x1.735ee4p-7);                       /* qword 0x534db0 */
    const float len = vec3_length(v);
    p->f10 = len;
    float u[3];
    if (0.0f == len) u[0] = u[1] = u[2] = 0.0f;
    else {
        const float inv = xf32(1.0L / len);
        u[0] = xf32((long double)inv * v[0]);
        u[1] = xf32((long double)inv * v[1]);
        u[2] = xf32((long double)inv * v[2]);
    }
    memcpy(p->d, u, 12);
    p->at[0] = xf32((long double)v[0] + p->at[0]);
    p->at[1] = xf32((long double)v[1] + p->at[1]);
    p->at[2] = xf32((long double)v[2] + p->at[2]);
    frame_at(o);
    bomb_volume(p);
}
/* the bomb's time (b 7 / 8): an actor of kind trunc(f20) at the point facing the player (atan2(dx, dz) of the floats, × 180
 * / π, truncated), level `lv`; its sub-16 GoXx dies */
static void bomb_hatch(gxx_proj *p, gplayer *(*spawn)(int32_t, uint32_t, uint32_t, uint32_t, int32_t, uint32_t), uint32_t lv)
{
    const gplayer *pl = player();
    const float dx = xf32((long double)pl->pos[0] - p->at[0]);
    const float dz = xf32((long double)pl->pos[2] - p->at[2]);
    const float a = xf32(crt_atan2(dx, dz));
    const int32_t deg = (int32_t)trunc64((long double)a * KDEG);
    spawn((int32_t)trunc64(p->f20), fbits(p->at[0]), fbits(p->at[1]), fbits(p->at[2]), deg, lv);
    gxx *h = (gxx *)p->owner;
    if (h) {
        xx_dies(h);
        p->owner = 0;
    }
}

/* the behaviours (each ends at the tail unless it returns 0: retail's jumps past the frame's turn are the tail's own tests) */
G17 void b_fall_bounce(gxx *o, int homing)           /* b 1 / 2 (0x4b2603 / 0x4b254d) */
{
    gxx_proj *p = &o->u.proj;
    if (homing) {
        if (p->i17) p->phase = (uint32_t)p->i17;
        const float t = xf32(u2ld(p->n));
        p->i17 = p->f20 <= (long double)t ? (int32_t)p->phase : 0;        /* (NaN: 0) */
        if (p->f21 < (long double)t) {
            p->i17 = 0;
            p->phase = 0;
        }
    }
    float v[3];
    fall(p, v);
    if (!(0.0f == p->f19)) {
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
#ifdef DE_GAME_YSF
            if (p->i15 == 73) lands73(p);
            else {
#endif
            const float dot = hit_dot(&r, v);
            if (dot < 0.0f) {
                reflect(p, &r, v, dot);
                slow(p, v, 0.75);                                         /* .rdata 0x52f928 */
            }
#ifdef DE_GAME_YSF
            }
#endif
        }
    }
#ifdef DE_GAME_YSF
    if (p->kind == 20 || p->kind == 21) fire_spreads(p, v);
#endif
    at_add(p, v);
    frame_at(o);
}
G17 void b_corkscrew(gxx *o)                         /* b 3 (0x4b288a) */
{
    gxx_proj *p = &o->u.proj;
    D3DXVECTOR4 w;
    corkscrew(p, &w);
    const float s = p->f10;
    const float v[3] = { xf32((long double)w.x * s), xf32((long double)s * w.y), xf32((long double)s * w.z) };
    at_add(p, v);
    frame_at(o);
}
G17 void b_weave(gxx *o)                             /* b 4 (0x4b2a21) */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    step_v(p, v);
    at_add(p, v);
    weave(o);
    fall(p, v);
}
#ifndef DE_GAME_YSF   /* Felghana's own: ysf/xx5.c */
static void b_hug(gxx *o)                               /* b 5 (0x4b2cbc): along the floor, bursting where it rises */
{
    gxx_proj *p = &o->u.proj;
    geffect *fx = p->fx;
    if (fx->check == 0) {
        const float s = p->f10;
        float v0 = xf32((long double)s * p->d[0]);
        const float v1 = xf32((long double)p->d[1] * s);
        const float v2 = xf32((long double)s * p->d[2]);
        const float v1b = xf32((long double)v1 - (long double)p->f12 * C001);
        p->at[0] = xf32((long double)p->at[0] + v0);
        p->at[1] = xf32((long double)v1b + p->at[1]);
        p->at[2] = xf32((long double)p->at[2] + v2);
    }
    D3DXMatrixTranslation((D3DXMATRIX *)frame(o), p->at[0], p->at[1], p->at[2]);
    p->d[1] = 0.0f;
    if (p->fx->check != 0) return;
    if (!(*g_gxx17.guard & 1)) {
        *g_gxx17.guard |= 1;
        g_gxx17.down3[0] = 0.0f;
        g_gxx17.down3[1] = -3.0f;                                         /* .rdata 0x53129c */
        g_gxx17.down3[2] = 0.0f;
    }
    const float *up = g_gxx17.up;
    const float from[3] = { xf32((long double)p->at[0] + up[0]), xf32((long double)p->at[1] + up[1]), xf32((long double)p->at[2] + up[2]) };
    gray r;
    ray_init(&r, from, g_gxx17.down3);
    if (ray_cast_c(&r)) {
        const long double ny = r.n[1];
        const float c = xf32(ny * up[1] + (long double)r.n[0] * up[0] + (long double)r.n[2] * up[2]);
        if (!((long double)c > 0.5)) {                                    /* qword 0x52dab8: ≤ 0.5 (NaN too) — it lands */
            p->fx->check = 1;
            g_gxx17_calls.fx_land(75, p->at, s_zero3, s_ones3, 0, 1, owner_stats(p), p->f13, p->f14, 0, 0, -1);
            p->at[1] = xf32((long double)p->at[1] - 10.0);                 /* qword 0x52eb30 */
        } else {
            const float h = p->f19;
            const float lift = xf32(ny * h);
            p->at[1] = xf32((long double)r.hit[1] + lift);
        }
    }
    if (!(p->tick & 3)) {
        const float from2[3] = { p->at[0], xf32((long double)p->at[1] + 0.5), p->at[2] };   /* qword 0x52dab8 */
        const float down[3] = { 0.0f, -1.0f, 0.0f };
        gray r2;
        ray_init(&r2, from2, down);
        if (ray_cast_b(&r2)) {
            const float at[3] = { r2.hit[0], xf32((long double)r2.hit[1] + 0x1.333334p-3), r2.hit[2] };   /* qword 0x52fe98 */
            const float a = xf32(crt_atan2(p->d[2], p->d[0]));
            ripple_spawn_turned(at, 1.55f, a, 0x100);                       /* .rdata 0x531360 */
        }
    }
    p->tick++;
}
static void b_lob(gxx *o)                               /* b 6 (0x4b3017): out, braking to a stop, a wait, back home */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    step_v(p, v);
    at_add(p, v);
    frame_at(o);
    switch (p->phase) {
    case 0:
        p->phase = 1;
        p->f11 = xf32(-(long double)p->f10 * p->f10 / ((long double)p->f19 + p->f19));
        break;
    case 1:
        if ((long double)p->f11 * p->f11 > (long double)p->f10 * p->f10) {   /* (NaN: no) */
            p->f11 = 0.0f;
            p->f10 = 0.0f;
            p->phase = 2;
            p->f19 = xf32(u2ld(p->n));
        }
        break;
    case 2:
        if (u2ld(p->n) - p->f19 > (long double)p->f20) p->phase = 3;
        break;
    case 3: {
        p->f11 = p->f21;
        const float *h = ((const gxx *)p->owner)->pos;
        const float dx = xf32((long double)h[0] - p->at[0]), dy = xf32((long double)h[1] - p->at[1]),
                    dz = xf32((long double)h[2] - p->at[2]);
        const float d2 = xf32((long double)dy * dy + (long double)dx * dx + (long double)dz * dz);
        if (d2 < 1.0f) p->fx->check = 1;                                  /* (NaN: no) */
        break;
    }
    }
}
#endif
G17 void b_bomb(gxx *o)                               /* b 7 (0x4b3209): bounces, carried by the player's attack, hatches */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    if (!(0.0f == p->f10)) {
        fall(p, v);
        gray rb;
        ray_init(&rb, p->at, v);
        if (ray_cast_b(&rb)) {
            const float dot = hit_dot(&rb, v);
            if (dot < 0.0f) {                                             /* water: a splash */
                ripple_spawn(p->at, 2.5f, 0x100);                         /* .rdata 0x530cb8 */
                g_gxx17_calls.fx_bomb(166, p->at, s_zero3, s_ones3, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
                p->phase = 1;
            }
        }
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
            const float dot = hit_dot(&r, v);
            if (dot < 0.0f) {
#ifdef DE_GAME_YSF
                if (p->kind != 133)
#endif
                xx_dust(7, G17_DUST, 0xc0bda684u, 0, 2, 1, o->pos, 0x1.666666p-2f, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
                reflect(p, &r, v, dot);
                slow(p, v, G17_LIGHT(p) p->phase ? (long double)0x1.99999ap-3f : (long double)0x1.333334p-1f);   /* 0.2 / 0.6 (.rdata 0x531350
                                                                         * / 0x5313f4) */
                if ((long double)p->f10 < 0x1.99999ap-4) {                /* qword 0x52fde0 */
                    p->f10 = 0.0f;
                    float f[3];
                    vec_xz_unit(f, p->d);
                    const float q0 = xf32((long double)f[0] * C03), q1 = xf32((long double)f[1] * C03), q2 = xf32(C03 * f[2]);
                    const float q[3] = { xf32((long double)p->at[0] + q0), xf32((long double)p->at[1] + q1),
                                         xf32((long double)p->at[2] + q2) };
                    if (!(*g_gxx17.guard & G17_DOWN03)) {
                        *g_gxx17.guard |= G17_DOWN03;
                        g_gxx17.down03[0] = 0.0f;
                        g_gxx17.down03[1] = -0.3f;                        /* .rdata 0x534dcc */
                        g_gxx17.down03[2] = 0.0f;
                    }
                    gray r3;
                    ray_init(&r3, q, g_gxx17.down03);
                    if (!ray_cast_c(&r3)) {                               /* over a ledge: it rolls off */
                        vec_xz_unit(p->d, p->d);
                        p->f10 = 0x1.111112p-5f;                          /* .rdata 0x534dc8: 0.033333335 */
                    }
                }
            }
        }
        at_add(p, v);
        frame_at(o);
    }
    if (trunc64(p->f19) == p->n && p->phase == 0 && p->at[1] > 0.0f && (long double)p->at[1] < 0x1.99999ap-4 &&
        0.0f == p->f10 && crt_ftol(p->f20) >= 0) {
        bomb_hatch(p, g_gxx17_calls.spawn7, 0);
        return;
    }
    if (!p->owner) return;
    bomb_volume(p);
    gplayer *pl = player();
    if (pl->hit_left && g_gxx17_calls.hit_bomb7((ghit_src *)pl, (ghit_tgt *)p->owner, 0)) {
#ifndef DE_GAME_YSF
        gs_play(113, 0x400);
#endif
        bomb_throw(o, C03, 15.0, C03, 15.0, 40);                          /* qword 0x52bf50 */
    }
    return;
}
G17 void b_bomb8(gxx *o)                              /* b 8 (0x4b3c21): the boss's bomb: rests, then hatches if room */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    if (p->phase < 2) {
        fall(p, v);
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
            const float dot = hit_dot(&r, v);
            if (dot < 0.0f) {
                reflect(p, &r, v, dot);
                slow(p, v, p->phase ? (long double)0x1.99999ap-2f : (long double)0x1.333334p-1f);   /* 0.4 / 0.6 */
                if (p->f10 < 0x1.111112p-4f) {                            /* .rdata 0x532450: 0.06666667 */
                    const float *up = g_gxx17.up;
                    const float c = xf32((long double)r.n[1] * up[1] + (long double)r.n[0] * up[0] + (long double)r.n[2] * up[2]);
                    if ((long double)c > 0x1.bb67ap-1) p->phase = 2;        /* qword 0x534da0: 0.866 */
                }
            }
        }
        p->at[0] = xf32((long double)p->at[0] + v[0]);
        p->at[1] = xf32((long double)v[1] + p->at[1]);
        p->at[2] = xf32((long double)p->at[2] + v[2]);
        frame_at(o);
    } else if (p->phase == 2) {
        p->d[0] = 0.0f;
        p->d[1] = 0.0f;
        p->d[2] = -1.0f;
        p->f10 = 0.0f;
        p->f22 = 0.0f;
        frame_at(o);
        float q[3] = { xf32((long double)p->at[0] - x87_rt(0.0)), xf32((long double)p->at[1] - x87_rt(0.0)), xf32((long double)p->at[2] - 3.0) };
        const float d2 = xf32((long double)q[1] * q[1] + (long double)q[0] * q[0] + (long double)q[2] * q[2]);
        if (d2 > 92.16f) {                                                /* .rdata 0x534dac */
            vec3_normalize(p->d, q);
            p->f10 = 0x1.111112p-6f;                                      /* .rdata 0x534da8: 0.016666668 */
            p->phase = 1;
        }
    }
    if (trunc64(p->f19) == p->n && p->f10 < 0x1.111112p-3f && crt_ftol(p->f20) >= 0) {   /* .rdata 0x533288: 0.13333334 */
        const uint32_t kind = trunc64(p->f20);
#ifdef DE_GAME_YSF
        const uint8_t *rec = *g_gobj.actor_kinds + 512u * kind;
        const int32_t cap = g_gxx17.caps[*g_yxx.difficulty];
#else
        const uint8_t *rec = *g_gobj.actor_kinds + 128u * kind;
        /* PORT-DEBT(proj-caps-range, simplified, 0x4b409d): a difficulty past 3 makes retail read the .rdata after its
         * 4-byte table (movsx) */
        const int32_t cap = (uint32_t)g_ps->difficulty < 4u ? (int32_t)(int8_t)g_gxx17_caps[g_ps->difficulty] : 0;
#endif
        if (*(const int32_t *)(rec + 0x70) < cap) {
#ifndef DE_GAME_YSF
            gs_play(112, 0x400);
#endif
            bomb_hatch(p, g_gxx17_calls.spawn8, 0x15);
            const float q[3] = { o->pos[0], xf32((long double)o->pos[1] + C03), o->pos[2] };
            xx_dust(7, G17_DUST, 0x80800080u, 0, 2, 1, q, 0.5f, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
        }
    }
    if (!p->owner) return;
    bomb_volume(p);
    gplayer *pl = player();
    if (!pl->hit_left || !g_gxx17_calls.hit_bomb8((ghit_src *)pl, (ghit_tgt *)p->owner, 0)) return;
    p->phase = 1;
#ifndef DE_GAME_YSF
    gs_play(113, 0x400);
#endif
    bomb_throw(o, 0x1.99999ap-2, 25.0, 0.25, 21.0, 20);                /* qwords 0x52fee0 / 0x52dd18; 0x52ec78 / 0x52db28 */
    return;
}
G17 void b_skip(gxx *o)                              /* b 9 (0x4b44ee): bounces three times, then lies still */
{
    gxx_proj *p = &o->u.proj;
    if (p->phase >= 3) {
        if (p->phase == 3) {
            p->d[0] = 0.0f;
            p->phase = 4;
            p->d[1] = 0.0f;
            p->d[2] = -1.0f;
            p->f10 = 0.0f;
            p->f12 = 0.0f;
            p->f22 = 0.0f;
            frame_at(o);
        }
        return;
    }
    float v[3];
    fall(p, v);
    gray r;
    ray_init(&r, p->at, v);
    if (ray_cast_c(&r)) {
        const float dot = hit_dot(&r, v);
        if (dot < 0.0f) {
            reflect(p, &r, v, dot);
            slow(p, v, 0.75);
            p->phase++;
            xx_dust(7, G17_DUST, 0xc0bda684u, 0, 2, 1, o->pos, 0x1.666666p-2f, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
        }
    }
    at_add(p, v);
    frame_at(o);
    tumble(o);
}
G17 void b_weave_pull(gxx *o)                        /* b 10 (0x4b48d9): weaves; near the attacking player, drawn to it */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    step_v(p, v);
    at_add(p, v);
    weave(o);
    fall(p, v);
    const gplayer *pl = player();
    if (!pl->hit_left || pl->hit.cyl != 1) return;
    step_v(p, v);
    float q[3] = { xf32((long double)p->at[0] - pl->pos[0]), p->at[1], xf32((long double)p->at[2] - pl->pos[2]) };   /* (y: its own
                                                                         * height, quirk #70) */
    float t = xf32((long double)q[1] * q[1] + (long double)q[0] * q[0] + (long double)q[2] * q[2]);
    if (!(t < 16.0f)) return;                                             /* .rdata 0x52ce58 (NaN: out) */
    t = inv_sqrt(t);
    q[0] = xf32((long double)t * q[0]);
    q[1] = xf32((long double)t * q[1]);
    q[2] = xf32((long double)t * q[2]);
    t = xf32((long double)t * 0x1.47ae14p-6);                             /* qword 0x52ff80 */
    q[0] = xf32((long double)t * q[0]);
    q[1] = xf32((long double)t * q[1]);
    q[2] = xf32((long double)t * q[2]);
    t = xf32((long double)q[1] * q[1] + (long double)q[0] * q[0] + (long double)q[2] * q[2]);
    if ((long double)t > 0x1.0c6f78p-14) {                                /* qword 0x534d88 */
        vec3_normalize(q, q);
        q[0] = xf32((long double)q[0] * 0x1.0624dcp-7);                   /* qword 0x534d80 */
        q[1] = xf32((long double)q[1] * 0x1.0624dcp-7);
        q[2] = xf32(0x1.0624dcp-7 * (long double)q[2]);
    }
    v[0] = xf32((long double)q[0] + v[0]);
    v[1] = xf32((long double)q[1] + v[1]);
    v[2] = xf32((long double)q[2] + v[2]);
    const float len = vec3_length(v);
    p->f10 = len;
    if (0.0f == len) p->d[0] = p->d[1] = p->d[2] = 0.0f;
    else {
        const float inv = xf32(1.0L / len);
        const float u0 = xf32((long double)inv * v[0]), u1 = xf32((long double)inv * v[1]), u2 = xf32((long double)inv * v[2]);
        p->d[0] = u0;
        p->d[1] = u1;
        p->d[2] = u2;
    }
}
/* b 11 / 12's growth: f21 toward 3 by 1/60 (qword 0x531590), the frame's diagonal it */
static void grow(gxx *o)
{
    gxx_proj *p = &o->u.proj;
    float *m = frame(o);
    if (p->f21 < 3.0f) p->f21 = xf32((long double)p->f21 + 0x1.111112p-6);   /* .rdata 0x531298 */
    m[0] = p->f21;
    m[5] = p->f21;
    m[10] = p->f21;
}
G17 void b_spiral(gxx *o)                            /* b 11 (0x4b4d97): the chain's head, widening, slowing its turn */
{
    gxx_proj *p = &o->u.proj;
    p->fx->check = 0;
    D3DXVECTOR4 w;
    corkscrew(p, &w);
    const float s = p->f10;
    const float v[3] = { xf32((long double)w.x * s), xf32((long double)s * w.y), xf32((long double)s * w.z) };
    at_add(p, v);
    memcpy(frame(o), g_identity, 64);
    grow(o);
    memcpy(o->pos, p->at, 12);
    p->f19 = xf32((long double)p->f19 + C001);
    const float f20 = xf32((long double)p->f20 - 0x1.7d43d6p-7);          /* qword 0x534d78 */
    p->f20 = f20;
    if (f20 < 0x1.1df46ap-6f) p->f20 = 0x1.1df46ap-6f;                    /* .rdata 0x531448: π / 180 */
    const gplayer *pl = player();
    const float dx = xf32((long double)pl->pos[0] - p->at[0]), dy = xf32((long double)pl->pos[1] - p->at[1]),
                dz = xf32((long double)pl->pos[2] - p->at[2]);
    if (xf32((long double)dx * dx + (long double)dy * dy + (long double)dz * dz) < 9.0f) p->i17 = 0;   /* .rdata 0x5308f0 */
}
G17 void b_chain(gxx *o)                             /* b 12 (0x4b5027): follows the chain's head */
{
    gxx_proj *p = &o->u.proj;
    p->fx->check = 0;
    float v[3];
    fall(p, v);
    p->at[0] = xf32((long double)v[0] + p->at[0]);
    p->at[1] = xf32((long double)v[1] + p->at[1]);
    p->at[2] = xf32((long double)v[2] + p->at[2]);
    memcpy(frame(o), g_identity, 64);
    grow(o);
    memcpy(o->pos, p->at, 12);
    if (crt_ftol(p->f19) != 0) {
        const uint32_t k = trunc64(p->f19);
        if (p->n % k == 0) aim_turn(p->d, p->at, p->d, p->prev->pos, p->f20);
    }
}
G17 void b_crack(gxx *o)                             /* b 13 (0x4b5209): falls, bursts on the floor, shrinks sinking */
{
    gxx_proj *p = &o->u.proj;
    if (p->phase) {
        p->at[1] = xf32((long double)p->at[1] - 0x1.0624dep-6);           /* qword 0x534d70 */
        frame_at(o);
        const float s = xf32((long double)p->f19 - 0x1.47ae14p-6);        /* qword 0x52ff80 */
        p->f19 = s;
        if (s < 0.0f) p->f19 = 0.0f;
        float *m = frame(o);
        m[0] = p->f19;
        m[5] = p->f19;
        m[10] = p->f19;
        return;
    }
    float v[3];
    fall(p, v);
    p->at[0] = xf32((long double)v[0] + p->at[0]);
    p->at[1] = xf32((long double)v[1] + p->at[1]);
    p->at[2] = xf32((long double)v[2] + p->at[2]);
    frame_at(o);
    gray r;
    ray_init(&r, p->at, v);
    if (!ray_cast_c(&r)) return;
    const float dot = hit_dot(&r, v);
    if (!(dot < 0.0f)) return;
    p->fx->check = 1;
    p->at[0] = xf32(((long double)r.hit[0] - p->at[0]) * C995 + p->at[0]);
    p->at[1] = xf32(((long double)r.hit[1] - p->at[1]) * C995 + p->at[1]);
    p->at[2] = xf32(C995 * ((long double)r.hit[2] - p->at[2]) + p->at[2]);
    const float a = xf32(crt_atan2(p->d[2], p->d[0]));
    const float rot[3] = { 0.0f, xf32(NEG_HALF_PI - (long double)a), 0.0f };
    if (!(*g_gxx17.guard & G17_GROW)) {
        *g_gxx17.guard |= G17_GROW;
        g_gxx17.grow[0] = 1.5f;                                           /* .rdata 0x52c0b8 */
        g_gxx17.grow[1] = 1.0f;
        g_gxx17.grow[2] = 1.5f;
    }
    g_gxx17_calls.fx_crack(145, o->pos, rot, g_gxx17.grow, 0, G17_SIDE(p), owner_stats(p), 0.0f, 0.0f, 0, 0, -1);
    p->f19 = 1.0f;
    p->phase = 1;
}
G17 void b_face(gxx *o)                              /* b 14 (0x4b5572): stays, facing the player */
{
    gxx_proj *p = &o->u.proj;
    const gplayer *pl = player();
    frame_at(o);
    p->d[0] = xf32((long double)pl->pos[0] - p->at[0]);
    p->d[2] = xf32((long double)pl->pos[2] - p->at[2]);
    vec_xz_unit(p->d, p->d);
}
G17 void b_heal(gxx *o)                              /* b 15 / 22 (0x4b55d9): a pickup homing on its owner or the player */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    fall(p, v);
    if (!(0.0f == p->f19)) {
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
            const float dot = hit_dot(&r, v);
            if (dot < 0.0f) p->fx->check = 1;
        }
    }
    p->at[0] = xf32((long double)p->at[0] + v[0]);
    p->at[1] = xf32((long double)p->at[1] + v[1]);
    p->at[2] = xf32((long double)v[2] + p->at[2]);
    frame_at(o);
    gplayer *ow = (gplayer *)p->owner;
    float q0 = xf32((long double)ow->pos[0] - p->at[0]), q1 = xf32((long double)ow->pos[1] - p->at[1]),
          q2 = xf32((long double)ow->pos[2] - p->at[2]);
    if (xf32((long double)q0 * q0 + (long double)q1 * q1 + (long double)q2 * q2) >= 0.25f) {   /* .rdata 0x52d66c (NaN: the
                                                                         * owner's branch) */
        gplayer *pl = player();
        q0 = xf32((long double)pl->pos[0] - p->at[0]);
        q1 = xf32((long double)pl->pos[1] - p->at[1]);
        q2 = xf32((long double)pl->pos[2] - p->at[2]);
        if (!(xf32((long double)q0 * q0 + (long double)q1 * q1 + (long double)q2 * q2) < 1.0f)) return;
        if (g_ps->stats.hp >= 1.0f) {
            if (p->b == G17_TINT) {
#ifndef DE_GAME_YSF
                gs_play_at(211, o->pos);
#endif
                pl->tint_n = (uint16_t)trunc32(p->f21);
            } else {
                gs_play_at(G17_HEAL, pl->pos);
                g_gxx17_calls.num_pl(crt_ftol(p->f21), pl->pos, (int32_t)0xff00ff00u);
                if (hp_add(p->f21)) {
                    hp_hud();
                    g_ps->dirty |= 0x75u;
                    g_gxx17_calls.stats();
                }
            }
        }
    } else if (ow->stats.hp >= 1.0f) {
        if (p->b == G17_TINT) {
#ifndef DE_GAME_YSF
            gs_play_at(211, o->pos);
#endif
            if (((const ghit_src *)ow)->cls == 1) {                       /* vtable slot 0 (0x426bf0, every class): +0x10 */
                const uint8_t tint = ((const uint8_t *)ow)[0x105 + G17_LATER];
                if (tint == 0xff || tint == 3) ow->tint_n = (uint16_t)trunc32(p->f20);
            }
        } else {
            gs_play_at(G17_HEAL, o->pos);
            g_gxx17_calls.num_own(crt_ftol(p->f20), o->pos, (int32_t)0xff00ff00u);
            ow->stats.hp = xf32((long double)p->f20 + ow->stats.hp);
            if ((long double)ow->stats.hp > ow->stats.max_hp) ow->stats.hp = ow->stats.max_hp;
        }
    }
    p->fx->check = 1;
    xx_dies(o);
}
G17 void b_burst(gxx *o)                             /* b 16 (0x4b5a29): a corkscrew that bursts into 16 at its time */
{
    gxx_proj *p = &o->u.proj;
    D3DXVECTOR4 w;
    corkscrew(p, &w);
    const float s = p->f10;
    float v[3] = { xf32((long double)w.x * s), xf32((long double)w.y * s), xf32((long double)s * w.z) };
    at_add(p, v);
    frame_at(o);
    fall(p, v);
    gray r;
    ray_init(&r, p->at, v);
    if (ray_cast_c(&r)) {
        const float dot = hit_dot(&r, v);
        if (dot < 0.0f) {
            reflect(p, &r, v, dot);
            slow(p, v, 0.75);
        }
    }
    if (trunc64(p->f21) == p->n) {
        p->f11 = 0.0f;
        p->f10 = 0.0f;
        for (int i = 0; i < 16; i++) {
            float q[3];
            q[0] = (float)((int32_t)random_u15() % 40 - 20);
            q[2] = (float)((int32_t)random_u15() % 40 - 20);
            q[1] = (float)((int32_t)random_u15() % 40 - 20);
            vec3_normalize(q, q);
            g_gxx17_calls.shot((gplayer *)p->owner, G17_SKIM, 111, p->at[0], p->at[1], p->at[2], q[0], q[1], q[2], 0x1.555556p-3f,
                               -0.001f, 0x1.3cc1ep-8f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);   /* .rdata 0x534d64 /
                                                                         * 0x531450 / 0x534d68 */
        }
    }
    xx_proj_waterline(o, v);
}
G17 void b_splash(gxx *o)                            /* b 17 (0x4b5f3a): a lob splashing in water, bursting on the floor */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    fall(p, v);
    gray rb;
    ray_init(&rb, p->at, v);
    if (ray_cast_b(&rb)) {
        const float dot = hit_dot(&rb, v);
        if (dot < 0.0f) {
            p->f12 = xf32((long double)p->f12 * 0.5);                     /* qword 0x52dab8 */
            p->f10 = xf32(0.5 * (long double)p->f10);
            ripple_spawn(p->at, 2.5f, 0x100);
            g_gxx17_calls.fx_splash(166, p->at, s_zero3, s_ones3, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
            p->phase = 1;
            if (2.0f == p->f19) p->fx->check = 1;
        }
    }
    gray r;
    ray_init(&r, p->at, v);
    if (ray_cast_c(&r)) {
        const float dot = hit_dot(&r, v);
        if (dot < 0.0f) {
            p->f12 = 0.0f;
            p->f10 = 0.0f;
            p->f11 = 0.0f;
            if (1.0f == p->f19) {
                if (p->phase == 0 && p->fx->check != 1) {
#ifndef DE_GAME_YSF
                    gs_play_at(120, p->at);
#endif
                    g_gxx17_calls.fx_burst(crt_ftol(p->f20), p->at, s_zero3, s_ones3, 0, G17_SIDE(p), owner_stats(p), 0.0f, 1.0f, -1, 0, -1);
                    const uint8_t *pt = particle_find(p->fx);
                    if (pt) {
                        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
                        gxx *x = slot ? xx_new(slot) : 0;
                        if (x) {
                            float m1[16], m2[16];
                            memcpy(m1, g_identity, 48);
                            memcpy(&m1[12], pt + 0x50, 16);                /* its point and +0x5C */
                            memcpy(m2, pt + 0x20, 48);
                            memcpy(&m2[12], g_gxx17.last_row, 16);
                            const void *spec[4] = { m1, m2, (const void *)(uintptr_t)56, (const void *)(uintptr_t)32 };
                            xx_sub30_setup(x, spec);
                        }
                    }
                }
                p->fx->check = 1;
            } else if (2.0f == p->f19 && p->tick == 0) {
                p->tick = 1;
                xx_scorch(0xffff7f3fu, 180, 2.0f, p->at, 0);              /* .rdata 0x52eb18 */
            }
        }
    }
    at_add(p, v);
    frame_at(o);
    if (1.0f == p->f19) tumble(o);
}
G17 void b_pop(gxx *o)                               /* b 18 (0x4b657b): a corkscrew to the player, then a falling pop */
{
    gxx_proj *p = &o->u.proj;
    if (p->phase) {
        float v[3];
        fall(p, v);
        p->at[0] = xf32((long double)v[0] + p->at[0]);
        p->at[1] = xf32((long double)v[1] + p->at[1]);
        p->at[2] = xf32((long double)v[2] + p->at[2]);
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
            const float dot = hit_dot(&r, v);
            if (dot < 0.0f) {
                p->f12 = 0.0f;
                p->f10 = 0.0f;
                p->f11 = 0.0f;
                if (p->fx->check != 1) {
#ifndef DE_GAME_YSF
                    gs_play_at(145, p->at);
#endif
                    g_gxx17_calls.fx_pop(crt_ftol(p->f21), p->at, s_zero3, s_ones3, 0, G17_SIDE(p), owner_stats(p), 0.0f, 1.0f, -1, 0, -1);
                }
                p->fx->check = 1;
            }
        }
    } else {
        D3DXVECTOR4 w;
        corkscrew(p, &w);
        const float s = p->f10;
        const float v[3] = { xf32((long double)s * w.x), xf32((long double)s * w.y), xf32((long double)s * w.z) };
        at_add(p, v);
        const gplayer *pl = player();
        const float q0 = xf32((long double)pl->pos[0] - p->at[0]), q2 = xf32((long double)pl->pos[2] - p->at[2]);
        const float t = xf32((long double)q0 * q0 + 0.0L * 0.0L + (long double)q2 * q2);
        if (t < 2.25f) p->i17 = 0;                                        /* .rdata 0x531318 */
        if (t < 0.25f) {
            p->phase = 1;
            p->f10 = 0.0f;
        }
    }
    frame_at(o);
}
G17 void b_seek(gxx *o)                              /* b 19 (0x4b69af): straight, homing a while when ahead of it */
{
    gxx_proj *p = &o->u.proj;
    if (p->i17) p->phase = (uint32_t)p->i17;
    const float t = xf32(u2ld(p->n));
    p->i17 = p->f19 <= (long double)t ? (int32_t)p->phase : 0;
    if (p->f20 < (long double)t) {
        p->i17 = 0;
        p->phase = 0;
    }
    const gplayer *pl = player();
    float q[3] = { xf32((long double)pl->pos[0] - p->at[0]), xf32((long double)pl->pos[1] - p->at[1]),
                   xf32((long double)pl->pos[2] - p->at[2]) };
    vec3_normalize(q, q);
    const float c = xf32((long double)p->d[1] * q[1] + (long double)q[0] * p->d[0] + (long double)p->d[2] * q[2]);
    if (c < 0x1.6a09e6p-1f) {                                             /* .rdata 0x532a68 */
        p->i17 = 0;
        p->phase = 0;
    }
    float v[3];
    step_v(p, v);
    p->at[0] = xf32((long double)v[0] + p->at[0]);
    p->at[1] = xf32((long double)p->at[1] + v[1]);
    p->at[2] = xf32((long double)p->at[2] + v[2]);
    frame_at(o);
}
G17 void b_skim(gxx *o)                              /* b 20 (0x4b22b2): bounces, rippling at the water line */
{
    gxx_proj *p = &o->u.proj;
    float v[3];
    fall(p, v);
    if (!(0.0f == p->f19)) {
        gray r;
        ray_init(&r, p->at, v);
        if (ray_cast_c(&r)) {
            const float dot = hit_dot(&r, v);
            if (dot < 0.0f) {
                reflect(p, &r, v, dot);
                slow(p, v, 0.75);
            }
        }
    }
    p->at[0] = xf32((long double)v[0] + p->at[0]);
    p->at[1] = xf32((long double)v[1] + p->at[1]);
    p->at[2] = xf32((long double)p->at[2] + v[2]);
    frame_at(o);
    xx_proj_waterline(o, v);
}
G17 void b_grab(gxx *o)                              /* b 21 (0x4b6b35): a spinning ring that closes on the player, holds it */
{
    gxx_proj *p = &o->u.proj;
    const gplayer *pl = player();
    const float q0 = xf32((long double)pl->pos[0] - p->at[0]);
    const float q1 = xf32(0.0L - p->at[1]);                               /* (the player's y read, then overwritten) */
    const float q2 = xf32((long double)pl->pos[2] - p->at[2]);
    if (p->n > 100u) {
        const float t = xf32((long double)q0 * q0 + (long double)q1 * q1 + (long double)q2 * q2);
        if (t >= 12.25f || p->phase != 0 || pl->on_ground == 0) {        /* .rdata 0x534d60 */
            if (t < 0.25f && p->phase == 1) {
#ifndef DE_GAME_YSF
                gs_play_at(279, pl->pos);
#endif
                p->phase = 2;
                p->fx->check = 1;
            }
        } else p->phase = 1;
    }
    if (p->phase == 2) {
#ifndef DE_GAME_YSF
        *g_gxx17.held = 1;
#endif
        const float s = xf32((long double)p->f19 - 0x1.89374cp-9);         /* qword 0x534d58 */
        p->i17 = 0;
        memcpy(p->at, pl->pos, 12);
        p->f19 = s;
        if ((long double)s < 0x1.99999ap-2) p->f19 = 0x1.99999ap-2f;       /* qword 0x52fee0 / .rdata 0x530f90 */
        p->f20 = xf32((long double)p->f20 - 0x1.47ae14p-5);               /* qword 0x532688 */
    }
    const int32_t ph = (int32_t)p->phase;
    if (ph == 1) {
        p->i17 = 1;
        p->f18 = 0x1.921fb6p+2f;                                          /* .rdata 0x5310e8: 2π */
        p->f10 = 0x1.99999ap-4f;                                          /* .rdata 0x530fa0 */
    }
    if (ph == 0) {
        p->f20 = 10.0f;                                                   /* .rdata 0x52ec60 */
        p->f19 = 1.0f;
    }
    if (ph <= 1 && p->n > 100u) {
        float v[3];
        step_v(p, v);
        at_add(p, v);
    }
    p->at[1] = 0.0f;
    if (p->n > 100u) p->f21 = xf32((long double)p->f20 * PI_D / 180.0 + p->f21);
    if (p->phase == 2 && (long double)p->f21 >= 0x1.921fb6p+2 && (long double)p->f21 < (long double)p->f20 + 0x1.921fb6p+2)
        p->f21 = 0.0f;                                                    /* qword 0x52c0a0 */
    float *m = frame(o);
    memcpy(m, g_identity, 64);
    m[0] = xf32((long double)p->f19 * m[0]);
    m[10] = xf32((long double)p->f19 * m[10]);
    D3DXMATRIX r, m2;
    mat_rot_y((float *)&r, p->f21);
    D3DXMatrixMultiply(&m2, (const D3DXMATRIX *)m, &r);
    memcpy(m, &m2, 64);
    memcpy(o->pos, p->at, 12);
}

#ifndef DE_GAME_YSF
/* FUN_004b2150: frozen → only the shadow; the effect gone (+0x178 0) → it dies (b 7 / 8: the sub-16 GoXx too; b 21: the
 * player let go), nothing more; a whole sub-step → the behaviour, then the tail: the homing turn toward its target (b 15 /
 * 22 the owner's point; 18 / 19 the player's at its own height; else the player's, 21 at height 0) every i17 whole
 * sub-steps (0x41f8a0, by f18); n + 1; f10 += f11 — landed (+0x194 1): f10 0, nothing more —; the trail's effect (i15)
 * every i16 at its point turned −π/2 − atan2_f(d.z, d.x) about y, the dust (f22 ≠ 0, NaN too) every other one; but for b 7
 * 8 17 21, the frame turned from −z toward d (0x41fad0) × it. Drawn: b 7 / 8's shadow (0x426b50: list 3, 0xA0000000, 0.4 /
 * 0.1, fade, up, no blob) */
void xx_proj_update(gxx *o)
{
    const gxx17_refs *g = &g_gxx17;
    gxx_proj *p = &o->u.proj;
    if (!*g->paused) {
        if (p->fx->alive == 0) {
            xx_dies(o);
            if (p->b == 8 || p->b == 7) {
                gxx *h = (gxx *)p->owner;
                if (h) {
                    xx_dies(h);
                    p->owner = 0;
                }
            }
            if (p->b == 21) *g->held = 0;
            return;
        }
        if (*g->whole) {
            switch ((uint32_t)p->b) {
            case 0: frame_at(o); break;
            case 1: b_fall_bounce(o, 0); break;
            case 2: b_fall_bounce(o, 1); break;
            case 3: b_corkscrew(o); break;
            case 4: b_weave(o); break;
            case 5: b_hug(o); break;
            case 6: b_lob(o); break;
            case 7: b_bomb(o); break;
            case 8: b_bomb8(o); break;
            case 9: b_skip(o); break;
            case 10: b_weave_pull(o); break;
            case 11: b_spiral(o); break;
            case 12: b_chain(o); break;
            case 13: b_crack(o); break;
            case 14: b_face(o); break;
            case 15: case 22: b_heal(o); break;
            case 16: b_burst(o); break;
            case 17: b_splash(o); break;
            case 18: b_pop(o); break;
            case 19: b_seek(o); break;
            case 20: b_skim(o); break;
            case 21: b_grab(o); break;
            default: break;
            }
            const uint32_t per = (uint32_t)p->i17;
            if (per) {
                float to[3];
                const int32_t b = p->b;
                if (b == 15 || b == 22) memcpy(to, ((const gxx *)p->owner)->pos, 12);
                else if (b == 18 || b == 19) {
                    memcpy(to, player()->pos, 12);
                    to[1] = p->at[1];
                } else {
                    memcpy(to, player()->pos, 12);
                    if (b == 21) to[1] = 0.0f;
                }
                if (p->n % per == 0) aim_turn(p->d, p->at, p->d, to, p->f18);
            }
            const float sp = xf32((long double)p->f11 + p->f10);
            p->n++;
            p->f10 = sp;
            const uint32_t n = p->n;
            if (p->fx->check == 1) p->f10 = 0.0f;
            else {
                const uint32_t tp = (uint32_t)p->i16;
                if (tp && n % tp == 0) {
                    const float a = atan2_f(p->d[2], p->d[0]);
                    const float rot[3] = { 0.0f, xf32(NEG_HALF_PI - (long double)a), 0.0f };
                    g_gxx17_calls.fx_trail(p->i15, o->pos, rot, s_ones3, 0, 1, owner_stats(p), 0.0f, 0.0f, 0, 0, -1);
                }
                if (!(0.0f == p->f22) && !(n & 1))
                    xx_dust(7, G17_DUST, 0xc0ffffffu, 0, 2, 1, o->pos, 0x1.666666p-2f, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
            }
            const int32_t b = p->b;
            if (b != 8 && b != 7 && b != 17 && b != 21) {
                D3DXMATRIX m, m2;
                mat_aim((float *)&m, s_zero3, g->fwd, p->d);
                D3DXMatrixMultiply(&m2, &m, (const D3DXMATRIX *)frame(o));
                memcpy(frame(o), &m2, 64);
            }
        }
    }
    if (*g->follow && (p->b == 8 || p->b == 7))
        g_gxx17_calls.shadow(3, 0xa0000000u, p->at, 0.4f, 0.1f, 1, g->up, 0);   /* .rdata 0x530f90 / 0x530fa0 */
}

#endif
/* FUN_004b1ea0 / YSF_00500b50: a wait (+0x1B8) counted down; else within 0.35 of the water line (y 4.5: .rdata 0x53132c, qword 0x531408;
 * the distance a float, fabs, .rdata 0x52c658): wait 8; a point 0..0.6 off it (0x449c30) at y 4.65 (.rdata 0x534d50); its
 * side of the line changed (y ≥ 4.5, NaN under): ripples (1.5, 0x43bcf0); always turned ripples by atan2(v.z, v.x) (2.25,
 * 0x43bbc0) */
void xx_proj_waterline(gxx *o, const float *v)
{
    gxx_proj *p = &o->u.proj;
    if (p->tick) {
        p->tick--;
        return;
    }
    const uint8_t above = p->at[1] >= 4.5f;                              /* (NaN: 0) */
    const float off = xf32(fabsl((long double)xf32((long double)p->at[1] - 4.5)));
    if (!(off < 0x1.666666p-2f)) return;
    p->tick = 8;
    float pt[3];
    rand_ring_xz(&pt[0], &pt[2], 0.0f, 0x1.333334p-1f);                 /* .rdata 0x5313f4 */
    pt[0] = xf32((long double)p->at[0] + pt[0]);
    pt[2] = xf32((long double)p->at[2] + pt[2]);
    pt[1] = G17_WATER;
    if (p->side != above) {
        p->side = above;
        ripple_spawn(pt, 1.5f, 0x100);
    }
    const float a = xf32(crt_atan2(v[2], v[0]));
    ripple_spawn_turned(pt, 2.25f, a, 0x100);
}

/* FUN_004aa610 / YSF_004e9d40: a scorch decal (a sub-4 GoXx: list 9, mode 0x24641, the colour, keep, 0.25 above the point (qword
 * 0x52ec78), turn 0, the radius, ending at `frames` (unsigned → float)) */
void xx_scorch(uint32_t rgba, uint32_t frames, float radius, const float *at, uint8_t keep)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = slot ? xx_new(slot) : 0;
    if (!x) return;
    gxx_floor_spec s;
    memset(&s, 0, sizeof s);
    s.list = 9;
    s.mode = 0x24641;
    s.rgba = rgba;
    s.end = xf32(u2ld(frames));
    s.at[0] = at[0];
    s.at[1] = xf32((long double)at[1] + 0.25);
    s.at[2] = at[2];
    s.keep = keep & 1;
    s.radius = radius;
#ifdef DE_GAME_YSF
    xx_floor_setup(x, &s);
#else
    g_gxx17_calls.floor(x, &s);
#endif
}

/* FUN_004a2650 / YSF_004f10a0 (sub 34 there): sub 30 (+0x12), counted ([30]); +0x160 / +0x164 the spec's third / fourth dwords; the frame (+0x20) and
 * +0x60 its two matrices */
gxx *xx_sub30_setup(gxx *x, const void *const *spec)
{
#ifdef DE_GAME_YSF
    x->sub = 34;
    g_fxnew.xx_live[34] += 1;
#else
    x->sub = 30;
    g_gxx17.xx_live[30] += 1;
#endif
    memcpy(&x->u.raw[0], &spec[2], 4);
    memcpy(&x->u.raw[4], &spec[3], 4);
    memcpy((uint8_t *)x + 0x20, spec[0], 64);
    memcpy((uint8_t *)x + 0x60, spec[1], 64);
    return x;
}

/* FUN_00420050 / YSF_0040aeb0: the y rotation by a (fcos / fsin of the float: 0x41f720 / 0x41f710, each kept a float) */
void mat_rot_y(float *m, float a)
{
    const float c = xf32(x87_fcos(a));
    const float s = xf32(x87_fsin(a));
    m[0] = c;
    m[1] = 0.0f;
    m[2] = s;
    m[3] = 0.0f;
    m[4] = 0.0f;
    m[5] = 1.0f;
    m[6] = 0.0f;
    m[7] = 0.0f;
    m[8] = -s;
    m[9] = 0.0f;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[10] = c;
    m[15] = 1.0f;
}
