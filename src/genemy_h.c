/* genemy_h.c — per-enemy AI routines of GoActor, group H. See genemy_h.h. x87: each retail `fstp dword` forced (xf32),
 * qword temporaries kept as doubles (d64), the rest in long double as retail keeps it in st; compares as retail orders
 * them (each one's NaN case noted). Retail's fsin / fcos wrappers FUN_00455cc0 / FUN_00455cd0 (stdcall, retn 4: fld the
 * float, fsin / fcos) are inlined as x87_fsin / x87_fcos (gmath.h). The random draws (random_u15, `cdq; idiv`: signed
 * remainders) in retail's order and count. 0x458ab0 carries an SEH frame (six GoXx news — the constructor cannot throw —
 * and seven function statics' inits) and a stack cookie: nothing observable outside its frame. */
#include "genemy_h.h"
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gactnew.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gsound.h"
#include "rfx.h"
#include "rgoxx.h"
#include <string.h>
#include "retail_data.h"

static int32_t s_volley, s_boss_on, s_boss_on2, s_shake_n;
static uint32_t s_once;
static float s_shake_amp[3], s_shot_from[3];
/* the light keys (gxxnew.h gxx_lightrec): retail's .data colours; the rest set by the first use (s_once's bits) */
RETAIL_STATIC(0x567de0, gxx_lightrec, s_lt304a, ) = { { { 0.0f, 0.0f, 0.0f }, { 0.25f, 0.15f, 1.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                     { 0, 0 }, 0, 0 };   /* .data 0x567de0 */
RETAIL_STATIC(0x567d90, gxx_lightrec, s_lt304b, ) = { { { 0.0f, 0.0f, 0.0f }, { 0.25f, 0.15f, 1.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                     { 0, 0 }, 0, 0 };   /* .data 0x567d90 */
RETAIL_STATIC(0x567d40, gxx_lightrec, s_lt302, ) = { { { 0.0f, 0.0f, 0.0f }, { 0.5f, 0.1f, 1.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                    { 0, 0 }, 0, 0 };    /* .data 0x567d40 */
RETAIL_STATIC(0x567cf0, gxx_lightrec, s_lt303, ) = { { { 0.0f, 0.0f, 0.0f }, { 0.5f, 0.1f, 1.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                    { 0, 0 }, 0, 0 };    /* .data 0x567cf0 */
RETAIL_STATIC(0x567ca0, gxx_lightrec, s_lt300, ) = { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                    { 0, 0 }, 0, 0 };    /* .data 0x567ca0 */
RETAIL_STATIC(0x567c50, gxx_lightrec, s_lt301, ) = { { { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                    { 0, 0 }, 0, 0 };    /* .data 0x567c50 */
RETAIL_STATIC(0x531334, const int32_t, s_fan, [7]) = { 0, 15, -15, 30, -30, 45, -45 };   /* .rdata 0x531334: motion 303's fan
                                                                                        * (degrees) */
genemy_h_refs g_genemy_h = { &s_volley, &s_boss_on, &s_boss_on2, s_shake_amp, &s_shake_n, &s_once, s_shot_from, &s_lt304a,
                             &s_lt304b, &s_lt302, &s_lt303, &s_lt300, &s_lt301 };
genemy_h_calls g_genemy_h_calls = { fx_spawn, xx_projectile, actor_spawn_child, enemy_stats, actor_spawn_child, actor_spawn_child,
                                    xx_projectile, xx_projectile, fx_spawn };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline double d64(long double x) { volatile double v = (double)x; return v; }
static inline int32_t rnd(void) { return (int32_t)random_u15(); }
static inline void fx_set_ptr(void *fx, uint32_t off, const void *p) { memcpy((uint8_t *)fx + off, &p, sizeof p); }

/* a uint32 as fild loads it, with retail's fix-up for the sign bit (fadd 2^32 as a float: .rdata 0x52dd58) */
static long double u2ld(uint32_t v)
{
    long double f = (int32_t)v;
    if ((int32_t)v < 0) f += 0x1p32f;
    return f;
}

#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */
#define PI12F 0x1.0c1524p-2f              /* .rdata 0x531358: (float)(π/12), compared as a dword */
#define NHALFPI (-0x1.921fb6p+0)          /* .rdata 0x52ff08: (double)(float)(−π/2) */
#define TWOPI 0x1.921fb6p+2               /* .rdata 0x52c0a0: (double)(float)(2π) */
#define DEG 0x1.1df46ap-6                 /* .rdata 0x52c010: (double)(float)(π/180) */
#define PI60F 0x1.aceea0p-5f              /* .rdata 0x531354: (float)(π/60) */
#define DIST5 5.0f                         /* .rdata 0x5312dc */

/* |the heading's turn to the target| (0x4e5b90 = ang_delta(heading, atan2(vec z, vec x) as a float)), a float — each
 * site's sequence (vec z, x through float spills; the angle, the delta, the fabs each a float) */
static float aim_err(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, t)));
}

static const gplayer *target_of(const gplayer *a) { return a->ai.target ? a->ai.target : *g_gai.player; }

/* the kind record's dword at `ofs` of the kinds' table (0x578bf0: 128-byte records) */
static int32_t kind_dword(uint32_t ofs)
{
    int32_t v;
    memcpy(&v, *g_gobj.actor_kinds + ofs, 4);
    return v;
}

/* a fairy (kinds 76..78) not dead (motion 0x100) */
static int is_fairy(const gplayer *p)
{
    const int32_t k = p->kind;
    return (k == 0x4c || k == 0x4d || k == 0x4e) && p->spr.id != 0x100;
}

/* an attack's start: frames 0, the motion, sub `sub` for t, cooldown t */
static void act_start(gplayer *a, int32_t mot, int32_t sub, int32_t t)
{
    a->ai.frames = 0;
    chan_motion(&a->spr, mot, 0);
    a->ai.unk_690 = sub;
    a->ai.unk_694 = t;
    a->ai.unk_680 = t;
}

/* an attack's gate: not in motion `mot` nor 6 (the guard), off cooldown, on the ground */
static int act_ready(const gplayer *a, int32_t mot)
{
    const int32_t m = a->spr.id;
    return m != mot && m != 6 && a->ai.unk_680 == 0 && a->on_ground == 1;
}

/* a GoXx light (sub 20, 0x4a1ec0) at the actor's point from the keys r — set on the first use only (guard bit): a = (lo,
 * hi, lo), b = (lo, hi, lo), durations d0, d1, light 1, no loop. The pool full: nothing (the keys untouched) */
static void light_xx(const gplayer *a, gxx_lightrec *r, uint32_t bit, float lo, float hi, uint32_t d0, uint32_t d1)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);                   /* 0x403680 */
    gxx *x = o ? xx_new(o) : 0;                                         /* 0x4a12e0 */
    if (!x) return;
    uint32_t *once = g_genemy_h.once;
    if (!(*once & bit)) {
        *once |= bit;
        r->a[0] = lo;
        r->dur[0] = d0;
        r->dur[1] = d1;
        r->a[1] = hi;
        r->light = 1;
        r->b[1] = hi;
        r->loop = 0;
        r->a[2] = lo;
        r->b[0] = lo;
        r->b[2] = lo;
    }
    memcpy(x->pos, a->pos, 12);
    xx_light_init(x, r);
}

/* the dash (0x458f6d.., 0x459273.., 0x4593e3..): stance 3, no collision mask, a ghost (kind 0x48 riding it at (0, 0, 0),
 * level 0 — .rdata 0x537390; given: collision flags 8, mask 0), motion 3, sub 1 for 8, cooldown 8, the sound 0x6a */
static void dash(gplayer *a, gee_spawn_fn *spawn)
{
    a->ai.stance = 3;
    a->coll.mask = 0;
    gplayer *g = spawn(a, 0x48, 0.0f, 0.0f, 0.0f, 0);
    if (g) {
        g->coll.flags = 8;
        g->coll.mask = 0;
    }
    chan_motion(&a->spr, 3, 0);
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 8;
    a->ai.unk_680 = 8;
    gs_play_at(0x6a, a->pos);
}

/* 0x458b08..0x458e1f, formation 6: every 8th clock tick in 180..239 of each 300 — each live fairy (not motion 0x100) the
 * effect 0xdf at its point ((0, (double)(−π/2) − its yaw, 0), scale 1, its water flag, 1, its stats, 0, 1, 0, 0, −1;
 * given: on its matrix, attach 1, this one's fx_on); not three of them (or no actors at all): formation 0. At tick 240:
 * three fairies live — the sound 0x87 at its point and a shot (0x4b1fd0: 21, kind 252) from the static (0, 1, −5) (set
 * once; .rdata 0x531368) toward the target (gai.target or the player; the difference a float a component, normalized in
 * place by 0x4039a0), 0.01, 0.001, 0, 0, 1, 0, 0, 6, π/30, 0 × 4 (.rdata 0x52fe50 / 0x5311f0 / 0x531364); else
 * formation 0 */
static void formation6(gplayer *a, const gplayer *t)
{
    const genemy_h_refs *R = &g_genemy_h;
    const genemy_h_calls *C = &g_genemy_h_calls;
    int32_t *form = (int32_t *)(uintptr_t)g_genemy_e.formation;
    const uint32_t clk = a->ai.clock;
    if (!(clk & 7u) && clk % 300u >= 0xb4u && clk % 300u < 0xf0u) {
        const uint32_t n = g_gobj.pool[GP_ACTOR].n;                     /* .data 0x559d44 */
        gplayer *const *live = (gplayer *const *)g_gobj.pool[GP_ACTOR].live;   /* .data 0x559d40 */
        if (!n)
            *form = 0;
        else {
            int32_t lit = 0;                                            /* var_6C */
            for (uint32_t i = 0; i < n; i++) {
                const gplayer *h = live[i];
                if (!is_fairy(h)) continue;
                float at[3], rot[3], scale[3];
                memcpy(at, h->pos, 12);
                const float yr = xf32(NHALFPI - (long double)h->yaw);
                rot[0] = 0.0f;
                rot[1] = yr;
                rot[2] = 0.0f;
                scale[0] = 1.0f;                                        /* .rdata 0x537380 */
                scale[1] = 1.0f;
                scale[2] = 1.0f;
                geffect *fx = C->fx_f6(0xdf, at, rot, scale, h->under, 1, &h->stats, 0.0f, 1.0f, 0, 0, -1);
                if (fx) {
                    fx_set_ptr(fx, 0x160, live[i]->rot);
                    fx->attach = 1;
                    a->ai.fx_on = 1;
                }
                lit++;
            }
            if (lit != 3) *form = 0;
        }
    }
    if (a->ai.clock % 300u != 0xf0u) return;
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;
    int32_t live3 = 0;
    for (uint32_t i = 0; i < n; i++)
        if (is_fairy(((gplayer *const *)g_gobj.pool[GP_ACTOR].live)[i])) live3++;
    if (!n || live3 != 3) {
        *form = 0;
        return;
    }
    gs_play_at(0x87, a->pos);
    float *p = R->shot_from;
    if (!(*R->once & 1u)) {
        *R->once |= 1u;
        p[0] = 0.0f;
        p[1] = 1.0f;
        p[2] = -5.0f;                                                   /* .rdata 0x531368 */
    }
    float v[3];                                                         /* var_44 */
    v[0] = xf32((long double)t->pos[0] - p[0]);
    v[1] = xf32((long double)t->pos[1] - p[1]);
    v[2] = xf32((long double)t->pos[2] - p[2]);
    (void)vec3_normalize(v, v);
    C->xx_f6(a, 21, 252, p[0], p[1], p[2], v[0], v[1], v[2], 0x1.47ae14p-7f, 0x1.0624dep-10f, 0.0f, 0.0f, 1.0f, 0, 0, 6,
             0x1.aceea0p-4f, 0.0f, 0.0f, 0.0f, 0.0f);
}

/* 0x458e8e..0x459023: hit (touch bit 1) — hits + 1 and, out of motions 7, 8, 300, 301, 304, random % 100 below 6 × hits
 * (unsigned): the guard — hits6, hits 0, stance 6, motion 6, sub 2 for 60. Touched (bit 2) not hit in motion 6: hits6 +
 * 1, the sub's time + 1, random % 100 below 4 × hits6 (unsigned): hits6 0, the sub's time 0, the dash */
static void guard_roll(gplayer *a)
{
    if (a->touch & 2u) {
        a->ai.hits += 1;
        const int32_t m = a->spr.id;
        if (m != 7 && m != 8 && m != 300 && m != 301 && m != 304) {
            const int32_t r = rnd() % 100;
            if ((uint32_t)r < (uint32_t)a->ai.hits * 6u) {
                a->ai.hits6 = 0;
                a->ai.hits = 0;
                a->ai.stance = 6;
                chan_motion(&a->spr, 6, 0);
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 60;
            }
        }
    }
    const uint32_t tc = a->touch;
    if ((tc & 2u) || !(tc & 4u) || a->spr.id != 6) return;
    a->ai.hits6 += 1;
    a->ai.unk_694 += 1;
    const int32_t r = rnd() % 100;
    if ((uint32_t)r >= (uint32_t)a->ai.hits6 * 4u) return;
    a->ai.hits6 = 0;
    a->ai.unk_694 = 0;
    dash(a, g_genemy_h_calls.spawn_g);
}

/* 0x4590d6..0x45918f: no sub — out of the dash (stance 3) the collision mask 0x2f back; out of the guard (stance 6)
 * motion 305, sub 2 for 11 — both then overwritten: sub 0x400 for 30 + random % 30; 3 in 100 beyond 5 (test 5 jp: NaN
 * not) sub 2 for 15 + random % 15; stance 0 */
static void sub_pick(gplayer *a)
{
    if (a->ai.unk_690 != 0) return;
    if (a->ai.stance == 3) a->coll.mask = 0x2f;
    if (a->ai.stance == 6) {
        chan_motion(&a->spr, 305, 0);
        a->ai.unk_690 = 2;
        a->ai.unk_694 = 11;
    }
    a->ai.unk_690 = 0x400;
    a->ai.unk_694 = rnd() % 30 + 30;
    if (rnd() % 100 < 3 && DIST5 < a->ai.unk_6bc) {
        a->ai.unk_690 = 2;
        a->ai.unk_694 = rnd() % 15 + 15;
    }
    a->ai.stance = 0;
}

/* 0x45918f..0x459473: within 0.75 (.rdata 0x52dd54; test 41h jne: NaN not), out of motions 7, 8, 300, 301, 304, 3, 4,
 * 1 in 4 (random & 0x80000003: the signed remainder 0), facing within π/4: the dash; then 3 in 1000 within 5 (test 1 jne:
 * NaN not), out of motions 7, 8, 300, 301, 304, 3, facing within π/4: the dash */
static void dodges(gplayer *a)
{
    const genemy_h_calls *C = &g_genemy_h_calls;
    if (a->ai.unk_6bc < 0.75f) {
        const int32_t m = a->spr.id;
        if (m != 7 && m != 8 && m != 300 && m != 301 && m != 304 && m != 3 && m != 4 && rnd() % 4 == 0 && aim_err(a) < PI4)
            dash(a, C->spawn_c);
    }
    if (rnd() % 1000 < 3 && a->ai.unk_6bc <= DIST5) {
        const int32_t m = a->spr.id;
        if (m != 7 && m != 8 && m != 300 && m != 301 && m != 304 && m != 3 && aim_err(a) < PI4) dash(a, C->spawn_r);
    }
}

/* motion 304's start (0x459746.., 0x45a04a..): the pad's cue 3, motion 304, sub 1 for 120, cooldown 120, a light */
static void start304(gplayer *a, gxx_lightrec *r, uint32_t bit)
{
    pad_cue(3);
    act_start(a, 304, 1, 120);
    light_xx(a, r, bit, 0x1.8cccccp+0f, 0x1.466666p+1f, 20, 35);       /* .rdata 0x531360: 1.55f, 0x53135c: 2.55f */
}

/* 0x459473..0x459a27: beyond 5 (test 5 jp: NaN near) — 30 in 1000 still beyond 5, ready (not 302), facing within π/4:
 * motion 302, sub 2 for 40; 7 in 1000 the same: 303, sub 1 for 80; 25 in 1000 ready (not 304), facing within π/4: 304
 * (light .data 0x567de0). Else (near) 200 in 1000 ready (not 7), facing within π/12: motion 7, sub 1 for 36; 175 in 1000
 * ready (not 8), facing within π/12: motion 8, sub 1 for 70 */
static void range_attacks(gplayer *a)
{
    if (DIST5 < a->ai.unk_6bc) {
        if (rnd() % 1000 < 30 && DIST5 < a->ai.unk_6bc && act_ready(a, 302) && aim_err(a) < PI4) act_start(a, 302, 2, 40);
        if (rnd() % 1000 < 7 && DIST5 < a->ai.unk_6bc && act_ready(a, 303) && aim_err(a) < PI4) act_start(a, 303, 1, 80);
        if (rnd() % 1000 < 25 && act_ready(a, 304) && aim_err(a) < PI4) start304(a, g_genemy_h.lt304a, 2u);
        return;
    }
    if (rnd() % 1000 < 200 && act_ready(a, 7) && aim_err(a) < PI12F) act_start(a, 7, 1, 36);
    if (rnd() % 1000 < 175 && act_ready(a, 8) && aim_err(a) < PI12F) act_start(a, 8, 1, 70);
}

/* 0x459a27..0x45a156: at any range — 10 in 1000 motion 7 (π/12; sub 1 for 36), 10 motion 8 (π/12; 70), 30 beyond 5
 * motion 302 (π/4; sub 2 for 40), 30 beyond 5 motion 303 (π/4; 80), 10 motion 300 (π/4; 160), 10 motion 301 (π/4; 240;
 * its ring count 0), 15 motion 304 (π/4; light .data 0x567d90) — each ready (not its own motion) */
static void any_attacks(gplayer *a)
{
    if (rnd() % 1000 < 10 && act_ready(a, 7) && aim_err(a) < PI12F) act_start(a, 7, 1, 36);
    if (rnd() % 1000 < 10 && act_ready(a, 8) && aim_err(a) < PI12F) act_start(a, 8, 1, 70);
    if (rnd() % 1000 < 30 && DIST5 < a->ai.unk_6bc && act_ready(a, 302) && aim_err(a) < PI4) act_start(a, 302, 2, 40);
    if (rnd() % 1000 < 30 && DIST5 < a->ai.unk_6bc && act_ready(a, 303) && aim_err(a) < PI4) act_start(a, 303, 1, 80);
    if (rnd() % 1000 < 10 && act_ready(a, 300) && aim_err(a) < PI4) act_start(a, 300, 1, 160);
    if (rnd() % 1000 < 10 && act_ready(a, 301) && aim_err(a) < PI4) {
        act_start(a, 301, 1, 240);
        *g_genemy_h.volley = 0;
    }
    if (rnd() % 1000 < 15 && act_ready(a, 304) && aim_err(a) < PI4) start304(a, g_genemy_h.lt304b, 4u);
}

/* 0x45a156..0x45a4d7: motion 302 at frame 20 — the pad's cue 0, a shot (0x4b1fd0: 2, kind 0xbc from its point along
 * (cos, 0, sin) of the yaw (each a float), 0.2, 0.01, 0, 0, 1, 0, 0, 4, π/60, 1, 6, 24, 0; .rdata 0x531350 / 0x52fe50 /
 * 0x531354 / 0x53116c / 0x52dd24), a light (.data 0x567d40: 1, 2; 3, 6). Motion 303 at frame 20: the pad's cue 0, seven
 * such shots fanned by .rdata 0x531334 (degrees × (double)(float)(π/180) + the yaw, a float; 0.175, 0.01, 0, 1, 1 …;
 * .rdata 0x531330), a light (.data 0x567cf0: 1.5, 2.5; 4, 8) */
static void shots(gplayer *a)
{
    const genemy_h_calls *C = &g_genemy_h_calls;
    if (a->spr.id == 302 && a->ai.frames == 20) {
        pad_cue(0);
        const float c = xf32(x87_fcos(a->yaw));                        /* var_44 */
        const float s = xf32(x87_fsin(a->yaw));                        /* var_3C */
        C->xx302(a, 2, 0xbc, a->pos[0], a->pos[1], a->pos[2], c, 0.0f, s, 0x1.99999ap-3f, 0x1.47ae14p-7f, 0.0f, 0.0f, 1.0f, 0, 0,
                 4, PI60F, 1.0f, 6.0f, 24.0f, 0.0f);
        light_xx(a, g_genemy_h.lt302, 8u, 1.0f, 2.0f, 3, 6);           /* .rdata 0x52eb18: 2.0f */
    }
    if (a->spr.id == 303 && a->ai.frames == 20) {
        pad_cue(0);
        for (int k = 0; k < 7; k++) {
            const float ang = xf32((long double)s_fan[k] * DEG + a->yaw);   /* var_6C */
            const float c = xf32(x87_fcos(ang));
            const float s = xf32(x87_fsin(ang));
            C->xx303(a, 2, 0xbc, a->pos[0], a->pos[1], a->pos[2], c, 0.0f, s, 0x1.666666p-3f, 0x1.47ae14p-7f, 0.0f, 1.0f, 1.0f, 0,
                     0, 4, PI60F, 1.0f, 6.0f, 24.0f, 0.0f);
        }
        light_xx(a, g_genemy_h.lt303, 0x10u, 1.5f, 2.5f, 4, 8);        /* .rdata 0x52c0b8, 0x530cb8 */
    }
}

/* 0x45a4d7..0x45a5fb: motion 300 past frame 40, cooldown below 90, at frame 90 (all unsigned) — the pad's cue 1, 12
 * homing bolts (0x4a96e0), a light (.data 0x567ca0: 4.5, 5.5; 12, 22; .rdata 0x53132c / 0x531328) */
static void bolts(gplayer *a)
{
    if (a->spr.id != 300) return;
    const uint32_t f = (uint32_t)a->ai.frames;
    if (f <= 0x28u || (uint32_t)a->ai.unk_680 >= 0x5au || f != 0x5au) return;
    pad_cue(1);
    xx_homing_shots(12, a);
    light_xx(a, g_genemy_h.lt300, 0x20u, 4.5f, 5.5f, 12, 22);
}

/* 0x45a5fb..0x45a8ec: motion 301 at frames 100, 120, 140 (unsigned) — the pad's cue 5; ring k (the count 0x57a140: 0 → 6
 * effects, 1 → 9 turned 180°, 2 → 12, else 6) of radius 2k + 3.75 (fild with the unsigned fix-up, doubled, + .rdata
 * 0x531320; a float): effect 0xba (186) at its point + (cos, 0 (+ the double 0.0), sin) × radius of i × (double)(2π / n)
 * + yaw + (double)(deg × π/180) (a float; each sum a float), rot 0, scale 1, 0, 1, its stats, 2.25, 1.05, 2, 0, −1
 * (.rdata 0x531318 / 0x53131c); a light (.data 0x567c50, its keys from the radius r × 1.85 (.rdata 0x531310) once: a =
 * (k, 1 + k, k), b the same — the first ring's for good; 8, 16); the count + 1; the shake 6 frames of (0.1, 0.1, 0.05)
 * (.rdata 0x530fa0 / 0x5307f4) */
static void rings(gplayer *a)
{
    const genemy_h_refs *R = &g_genemy_h;
    if (a->spr.id != 301) return;
    const uint32_t f = (uint32_t)a->ai.frames;
    if (f < 0x64u || f > 0x8cu || f % 20u) return;
    pad_cue(5);
    const uint32_t v = (uint32_t)*R->volley;
    uint32_t deg = 0;
    int32_t n = 6;
    if (v == 1) {
        n = 9;
        deg = 180;
    } else if (v == 2)
        n = 12;
    /* the fild'ed counts kept opaque: on a path where gcc knows n / deg / v (v == 1: 9, 180) it would fold the division and
     * the product at compile time in full precision — retail does them at run time under the game's 24-bit x87 precision
     * (cw 007f): step 0.69813174 (24-bit) vs 0.6981317202 (folded); boss-rush f71810, Ernst's 9-ring */
    long double lv = u2ld(v), ln = (long double)n, ldeg = u2ld(deg);
    __asm__("" : "+t"(lv));
    __asm__("" : "+t"(ln));
    __asm__("" : "+t"(ldeg));
    const float r = xf32(lv + lv + 3.75);                              /* var_64 */
    if (n > 0) {
        const double step = d64(TWOPI / ln);                           /* var_60 (qword): fild n; fdivr qword 0x52c0a0 */
        const double off = d64(ldeg * DEG);                            /* var_50 (qword): fild deg; fmul qword 0x52c010 */
        for (int32_t i = 0; i < n; i++) {
            const float ang = xf32((long double)i * step + a->yaw + off);   /* var_6C */
            const float cx = xf32(x87_fcos(ang) * r);                  /* var_40 */
            const float sz = xf32(x87_fsin(ang) * r);                  /* var_38 */
            float scale[3], rot[3], at[3];
            scale[0] = 1.0f;                                            /* .rdata 0x537380 */
            scale[1] = 1.0f;
            scale[2] = 1.0f;
            rot[0] = 0.0f;                                              /* .rdata 0x537390 */
            rot[1] = 0.0f;
            rot[2] = 0.0f;
            const float px = xf32((long double)cx + a->pos[0]);
            const float py = xf32((long double)a->pos[1] + 0.0);       /* .rdata 0x52d028 */
            const float pz = xf32((long double)sz + a->pos[2]);
            at[0] = px;
            at[1] = py;
            at[2] = pz;
            g_genemy_h_calls.fx301(0xba, at, rot, scale, 0, 1, &a->stats, 2.25f, 0x1.0cccccp+0f, 2, 0, -1);
        }
    }
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = o ? xx_new(o) : 0;
    if (x) {
        const float k = xf32((long double)r * 1.85);                    /* var_58 */
        gxx_lightrec *L = R->lt301;
        if (!(*R->once & 0x40u)) {
            *R->once |= 0x40u;
            L->a[0] = k;
            L->dur[0] = 8;
            L->dur[1] = 16;
            L->light = 1;
            L->loop = 0;
            const float k1 = xf32(1.0 + (long double)k);               /* .rdata 0x52c080 */
            L->a[1] = k1;
            L->b[1] = k1;
            L->a[2] = k;
            L->b[0] = k;
            L->b[2] = k;
        }
        memcpy(x->pos, a->pos, 12);
        xx_light_init(x, L);
    }
    *R->volley += 1;
    R->shake_amp[0] = 0x1.99999ap-4f;
    *R->shake_n = 6;
    R->shake_amp[1] = 0x1.99999ap-4f;
    R->shake_amp[2] = 0x1.99999ap-5f;
}

/* 0x45a8ec..0x45a9b4: the lunges — motion 7 at frame 16 move_v x, z = cos, sin of the heading × (the distance ×
 * (double)0.11f + (double)0.1f, a float; .rdata 0x531308 / 0x52fde0); motion 8 at frame 17 the same with (double)0.14f
 * (.rdata 0x531300) */
static void lunges(gplayer *a)
{
    if (a->spr.id == 7 && a->ai.frames == 16) {
        const float k = xf32((long double)a->ai.unk_6bc * 0x1.c28f5cp-4 + 0x1.99999ap-4);
        const float h = a->heading;
        a->move_v[0] = xf32(x87_fcos(h) * k);
        a->move_v[2] = xf32(x87_fsin(h) * k);
    }
    if (a->spr.id == 8 && a->ai.frames == 17) {
        const float k = xf32((long double)a->ai.unk_6bc * 0x1.1eb852p-3 + 0x1.99999ap-4);
        const float h = a->heading;
        a->move_v[0] = xf32(x87_fcos(h) * k);
        a->move_v[2] = xf32(x87_fsin(h) * k);
    }
}

/* FUN_00458ab0 (thiscall; EAX junk; the jump table 0x45aaf0): record 0x3a (state 61's), the boss body of the three
 * fairies (65 / 66 / 67). Nothing while +0x590. Every call: formation 6's effects and shot (formation6), at clock tick
 * 299 of each 300 the formation + 1 (7 → 0), flags16c bit 6 set in motions 300 / 301 and cleared out of them, the guard
 * roll. AI state 0: the boss fight on (0x579c64, 0x579c5c), the enemy stats (the kinds' record 72's +0x60 − 14, level 0),
 * collision flags 0x88 / mask 0x2f, no footsteps, flags16c 0x1100100, inits, the record's walk parameters, cooldown 60,
 * formation 0; 1: the state-2 reset 0x453730; 2: the sub pick, the dodges, the range and common attack rolls, then the
 * attacks' frames (shots, bolts, rings, lunges); 3: nothing; 4 (a ghost, spawned riding it): phase 0 inits, the record's
 * walk parameters, the diffuse 0xffffffff, the added colour from (0, 0, 0) to (128, 0, 255) at 0.25 a step, held (0x402320;
 * .rdata 0x537390, 0x52da70, 0x531168, 0x52d66c), phase 1, state 4, frames 0; phase 1 aims (1), faces dir at mv.turn,
 * stops (0), alpha (255 − 8 × frames, killed below 0 — signed) / 255 (.rdata 0x52ff58) */
void enemy_ai61(gplayer *a)
{
    const genemy_h_refs *R = &g_genemy_h;
    const genemy_h_calls *C = &g_genemy_h_calls;
    if (a->unk_590) return;
    const gplayer *t = target_of(a);                                    /* var_68 (ebp) */
    int32_t *form = (int32_t *)(uintptr_t)g_genemy_e.formation;
    if (*form == 6) formation6(a, t);
    if (a->ai.clock % 300u == 0x12bu) {                                 /* 0x458e21 */
        *form += 1;
        if ((uint32_t)*form >= 7u) *form = 0;
    }
    if (a->spr.id == 300 || a->spr.id == 301)                           /* 0x458e58 */
        a->flags16c |= 0x40u;
    else
        a->flags16c &= ~0x40u;
    guard_roll(a);
    switch ((uint32_t)a->ai.state) {
    case 0:                                                             /* 0x459039 */
        *R->boss_on2 = 1;
        *R->boss_on = 1;
        C->stats(a, (uint32_t)(kind_dword(0x2460u) - 14), 0);
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        a->flags16c = 0x1100100u;
        ai_init(a);
        ai_move_params(a, 0x3a);
        a->ai.unk_680 = 60;
        *form = 0;
        return;
    case 1:                                                             /* 0x4590bb */
        ai_reset2(a);
        return;
    case 2:                                                             /* 0x4590d6 */
        sub_pick(a);
        dodges(a);
        range_attacks(a);
        any_attacks(a);
        shots(a);
        bolts(a);
        rings(a);
        lunges(a);
        return;
    case 4:                                                             /* 0x45a9c8 */
        if (a->ai.phase == 0) {
            ai_init(a);
            ai_move_params(a, 0x3a);
            a->d0 = 0xffffffffu;
            float from[3], to[3];
            from[0] = 0.0f;                                             /* .rdata 0x537390 */
            from[1] = 0.0f;
            from[2] = 0.0f;
            to[0] = 128.0f;                                             /* .rdata 0x52da70 */
            to[1] = 0.0f;
            to[2] = 255.0f;                                             /* .rdata 0x531168 */
            act_blend(a, from, to, 0.25f, 0xffffffffu);                 /* .rdata 0x52d66c */
            a->ai.phase += 1;
            a->ai.state = 4;
            a->ai.frames = 0;
        } else if (a->ai.phase == 1) {
            ai_aim(a, 1);
            ai_face(a, a->ai.dir, a->ai.mv.turn);
            ai_stop(a, 0);
            int32_t v = (int32_t)(0xffu - (uint32_t)a->ai.frames * 8u);  /* var_68 */
            if (v < 0) {
                v = 0;
                actor_kill((gobj *)a);
            }
            a->alpha = xf32((long double)v * 0x1.010102p-8);
        }
        return;
    default:
        return;
    }
}
