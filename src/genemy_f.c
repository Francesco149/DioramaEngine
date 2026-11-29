/* genemy_f.c — per-enemy AI routines of GoActor, group F. See genemy_f.h. x87: each retail `fstp dword` forced (xf32),
 * the rest kept in long double as retail keeps it in st; compares as retail orders them (each one's NaN case noted).
 * Retail's fsin / fcos wrappers FUN_00455cc0 / FUN_00455cd0 (stdcall, retn 4: fld the float, fsin / fcos) are inlined as
 * x87_fsin / x87_fcos (gmath.h). The random draws (random_u15: `cdq; idiv` signed, `div` unsigned where noted) in
 * retail's order and count. 0x45d3d0, 0x468910 and 0x465eb0 carry an SEH frame (their function static's init) and a
 * stack cookie, 0x462250 and 0x4696d0 a cookie: nothing observable outside their frames. */
#include "genemy_f.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gactnew.h"
#include "gai.h"
#include "gaim.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "rhud.h"
#include <string.h>
#include "retail_data.h"

static uint32_t s_equip_flags, s_fx68_once, s_off29_once, s_fx41_once;
static int32_t s_boss_on, s_difficulty, s_shake_n;
RETAIL_STATIC(0x569a88, const float, s_up, [3]) = { 0.0f, 1.0f, 0.0f };                   /* retail .data 0x569a88 */
static float s_fx68_scale[3], s_off29[3], s_shake_amp[3], s_fx41_scale[3];
static uint32_t s_fx46_once;
static float s_fx46_scale[3], s_blur, s_blur_rate;
RETAIL_STATIC(0x567e30, gxx_lightrec, s_light46, ) = { { { 0.0f, 0.0f, 0.0f }, { 0.5f, 0.5f, 0.5f }, { 0.0f, 0.0f, 0.0f } }, { 0 }, { 0 },
                                                    { 0, 0 }, 0, 0 };   /* retail .data 0x567e30 */
genemy_f_refs g_genemy_f = { &s_equip_flags, &s_boss_on, &s_difficulty, s_up, &s_fx68_once, s_fx68_scale, &s_off29_once, s_off29,
                             s_shake_amp, &s_shake_n, &s_fx41_once, s_fx41_scale, &s_fx46_once, s_fx46_scale, &s_light46,
                             &s_blur, &s_blur_rate };

/* PORT-DEBT(majunun-beams, stub, 0x4a96e0): Majunun's homing beams (0x4a96e0 → GoXx sub 2's set-up 0x4a89f0, 2.5 KB; also
 * state 61's AI 0x458ab0's) are not ported — the port's own build spawns none */
static void no_beams(uint32_t n, gplayer *a, float f) { (void)n; (void)a; (void)f; }
#define SPAWN actor_spawn_child                                       /* 0x453e80 (gactnew.c) */
genemy_f_calls g_genemy_f_calls = { aim_turn, xx_projectile, fx_spawn, fx_spawn, SPAWN, SPAWN, SPAWN, xx_projectile,
                                    xx_projectile, SPAWN, gs_play_at, xx_projectile, aim_turn, xx_projectile, aim_throw,
                                    xx_dust, xx_dust, fx_spawn, SPAWN, gs_play_at, xx_projectile, SPAWN, aim_throw,
                                    SPAWN, SPAWN, xx_projectile, fx_spawn, fx_spawn, SPAWN, SPAWN, SPAWN, xx_projectile,
                                    xx_projectile, gs_play_at, xx_projectile, fx_spawn, xx_projectile, mot_start, mot_start,
                                    fx_spawn, { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn },
                                    fx_spawn, no_beams, xx_projectile, xx_projectile };
#undef SPAWN

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */
#define PI180 0x1.1df46ap-6               /* .rdata 0x52c010: (double)(float)(π/180) */

static inline int32_t rnd(void) { return (int32_t)random_u15(); }
static const volatile double s_neg1 = -1.0;                         /* read, so gcc keeps retail's fmul (no fchs) */

static void put_f(uint32_t *d, float v) { memcpy(d, &v, 4); }

/* a uint32 as fild loads it, with retail's fix-up for the sign bit (fadd 2^32 as a float: .rdata 0x52dd58) */
static long double u2ld(uint32_t v)
{
    long double f = (int32_t)v;
    if ((int32_t)v < 0) f += 0x1p32f;
    return f;
}

/* an actor kind's live count (the kinds' table 0x578bf0: 128-byte records, +0x70) */
static uint32_t kind_live(uint32_t k)
{
    uint32_t v;
    memcpy(&v, *g_gobj.actor_kinds + (k << 7) + 0x70, 4);
    return v;
}

/* |the heading's turn to the target| (0x4e5b90 = ang_delta(heading, atan2(vec z, vec x) as a float)), a float (the
 * spills between round nothing more) — inlined in each */
static float aim_err(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, t)));
}
/* … below π/4 (fcomp test 5 jp: NaN not) */
static int facing(const gplayer *a) { return aim_err(a) < PI4; }

/* the hover's height jittered: + (random % 50) / 100 (signed, so always 0: fild, fadd — a −0 offset becomes +0) */
static void hover_jitter(gplayer *a)
{
    a->ai.hv.off = xf32((long double)(rnd() % 50 / 100) + a->ai.hv.off);
}

/* the boss bar (inlined in the bosses, every state): hp changed (fucompp test 44h jnp: NaN changed) — bar_hp = hp, HUD
 * objs[2] (retail 0x567788): owner id, flags 6, hp, max */
static void boss_bar(gplayer *a)
{
    if (a->stats.hp == a->ai.bar_hp) return;
    a->ai.bar_hp = xf32(a->stats.hp);
    hud_set(&g_hud.objs[2], a->id, 6, a->stats.hp, a->stats.max_hp);
}

/* the spinners 0x458170 / 0x45e310 (byte-alike but these) */
typedef struct spin_k {
    int32_t hurt;                         /* the timer a hit sets: 60 / 90 */
    int32_t odds;                         /* the attack's in 1000: 30 / 40 */
    double reach;                         /* the far reach: 10 (fld 10.0f fcomp test 41h jnz) / 12.5 (fcomp double, test 5
                                           * jp) — both: within it, NaN not */
    int32_t t7;                           /* motion 7's time: 70 / 60 */
    int32_t rec;                          /* 0x38 / 0x43 */
    int res;                              /* 0x45e310: the resistances 0..2 0.5 at init */
} spin_k;

static void spin7(gplayer *a, const spin_k *k)
{
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    a->ai.wait = k->t7;
    a->ai.unk_680 = k->t7;
    a->ai.unk_694 = k->t7;
}

/* the spinners: a hit (touch bit 1) sets the timer; while it runs (down by one) spr.unk_bc 1, else 0. AI state 0: inits,
 * idle 2 (stands), the boss fight on. 1: idles. 2: n = the live kinds 27 + 31 + 41 + 55; no sub: 0x400 for 30..59, with
 * n below 10 (unsigned) 1 in 3 sub 2 for 30..59. Past 15 (test 41h jnz: NaN not): the AI reset; within 3 (fld 3.0f test
 * 41h jnz: NaN the far reach), off cooldown, not in motion 7 / 8, odds, facing: frames 0 — in sub 2 the spin (motion 7,
 * sub 1, wait / cooldown / timer t7), else motion 8, sub 2, cooldown and timer 45. Within the far reach, the same tests
 * and sub 2: frames 0, the spin. Then (state 2) in motion 7 at frame 24 six shots (0x4b1fd0: 7, kind 0x4d from 0.6 above
 * its point along the heading ± 15° (each axis its own draw), flattened (0x41f810), turned up (0x41f8a0 toward (0, 1, 0)
 * by 45° + random % 16 °, as floats), speed (18..21) / 60, 0, 0.023333333, 0, 1, 0, 0, 0, 0, 360, the kind it carries
 * (27 / 31 / 41 / 55 by random % 4, as a float), 0, 0). Then (every state) the boss bar */
static void spinner(gplayer *a, const spin_k *k, gef_turn_fn *turn, ged_xx_fn *xx)
{
    const genemy_f_refs *R = &g_genemy_f;
    if (a->unk_590) return;
    if (a->touch & 2u) a->ai.timer = k->hurt;
    if (a->ai.timer) {
        a->ai.timer--;
        a->spr.unk_bc = 1;
    } else
        a->spr.unk_bc = 0;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, k->rec);
        a->ai.idle = 2;
        *R->boss_on = 1;
        if (k->res) {
            put_f(&a->stats.unk_18[0], 0.5f);                         /* .rdata 0x52c64c */
            put_f(&a->stats.unk_18[1], 0.5f);
            put_f(&a->stats.unk_18[2], 0.5f);
        }
        break;
    case 1:
        ai_idle(a);
        break;
    case 2: {
        const uint32_t n = kind_live(55) + kind_live(41) + kind_live(31) + kind_live(27);   /* +0x1BF0, 0x14F0, 0xFF0, 0xDF0 */
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 30;
            if (n < 10u && rnd() % 3 == 0) {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = rnd() % 30 + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0)                                     /* .rdata 0x52bf50 */
            ai_reset(a);
        else if (3.0f > a->ai.unk_6bc) {                              /* 0x531298 */
            const int32_t id = a->spr.id;
            if (a->ai.unk_680 == 0 && id != 7 && id != 8 && rnd() % 1000 < k->odds && facing(a)) {
                a->ai.frames = 0;
                if (a->ai.unk_690 == 2)
                    spin7(a, k);
                else {
                    chan_motion(&a->spr, 8, 0);
                    a->ai.unk_690 = 2;
                    a->ai.unk_680 = 45;
                    a->ai.unk_694 = 45;
                }
            }
        } else if (a->ai.unk_6bc < k->reach && a->ai.unk_680 == 0) {   /* .rdata 0x52ec60 (10.0f) / 0x5312b8 (12.5) */
            const int32_t id = a->spr.id;
            if (id != 7 && id != 8 && rnd() % 1000 < k->odds && facing(a) && a->ai.unk_690 == 2) {
                a->ai.frames = 0;
                spin7(a, k);
            }
        }
        if (a->spr.id != 7 || a->ai.frames != 24) break;
        for (int i = 6; i; i--) {
            int32_t kind = 0;
            switch (rnd() % 4) {
            case 0: kind = 27; break;
            case 1: kind = 31; break;
            case 2: kind = 41; break;
            case 3: kind = 55; break;
            default: break;
            }
            float v[3], z[3];
            const float h0 = xf32((long double)(rnd() % 30 - 15) * PI180 + a->heading);
            v[0] = xf32(x87_fcos(h0));
            v[1] = 0.0f;                                              /* (retail leaves it: 0x41f810 writes it first) */
            const float h2 = xf32((long double)(rnd() % 30 - 15) * PI180 + a->heading);
            v[2] = xf32(x87_fsin(h2));
            vec_xz_unit(v, v);
            z[0] = 0.0f;                                              /* .rdata 0x537390.. */
            z[1] = 0.0f;
            z[2] = 0.0f;
            const float m = xf32((long double)(rnd() % 16) * 0x1.1df406p-6 + 0x1.921f28p-1);   /* 0x5312f8, 0x5312f0 */
            turn(v, z, v, R->up, m);
            const float x = xf32((long double)a->pos[0] + 0.0);
            const float y = xf32((long double)a->pos[1] + 0x1.333334p-1);   /* .rdata 0x5311d0: (double)0.6f */
            const float zz = xf32(0.0 + (long double)a->pos[2]);
            const float spd = xf32((long double)(rnd() % 4 + 18) / 60.0);  /* 0x52ebe0 */
            xx(a, 7, 0x4d, x, y, zz, v[0], v[1], v[2], spd, 0.0f, 0x1.7e4b18p-6f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 360.0f,
               xf32(u2ld((uint32_t)kind)), 0.0f, 0.0f);               /* 0x5312e8, 0x5308c0 */
        }
        break;
    }
    default:
        break;
    }
    boss_bar(a);
}

/* FUN_00458170 (thiscall; EAX junk): record 0x38, a spinner — the hit timer 60, odds 30 in 1000, the far reach 10, the
 * spin 70 (see spinner) */
void enemy_ai59(gplayer *a)
{
    static const spin_k k = { 60, 30, 10.0, 70, 0x38, 0 };
    spinner(a, &k, g_genemy_f_calls.turn59, g_genemy_f_calls.xx59);
}

/* FUN_0045e310 (thiscall; EAX junk): record 0x43, a spinner — the hit timer 90, odds 40, the far reach 12.5, the spin 60,
 * the resistances 0..2 0.5 at init (see spinner) */
void enemy_ai70(gplayer *a)
{
    static const spin_k k = { 90, 40, 12.5, 60, 0x43, 1 };
    spinner(a, &k, g_genemy_f_calls.turn70, g_genemy_f_calls.xx70);
}

RETAIL_STATIC(0x5312c0, const uint16_t, s_kinds68, [6]) = { 0x33, 0x40, 0x41, 0x43, 0x44, 0x45 };   /* .rdata 0x5312c0 */

/* the ring of 8 (0x45d3d0's, at timer2 / timer3 40): from the yaw, 45° (ang_from_deg) further each (as floats); the
 * direction (cos, 1.5, sin) — or (cos, 0, sin) + up — normalized, each component a float; 0x4b1fd0: 1, kind 0xab from its
 * point (dwords), the given speeds, 0, 1, 0x62, 3, k, the given spin, 1, 0, 0, 0 */
static void ring68(gplayer *a, int up, ged_xx_fn *xx, float f10, float f11, float f12, int32_t i17, float f18)
{
    const genemy_f_refs *R = &g_genemy_f;
    float h = a->yaw;
    for (int i = 8; i; i--) {
        h = xf32((long double)ang_from_deg(45) + h);
        float v[3];
        v[0] = xf32(x87_fcos(h));
        if (!up) v[1] = 1.5f;                                         /* .rdata 0x52c0b8 */
        v[2] = xf32(x87_fsin(h));
        if (up) {
            v[0] = xf32((long double)v[0] + R->up[0]);
            v[1] = xf32((long double)R->up[1] + 0.0);                 /* .rdata 0x52d028 */
            v[2] = xf32((long double)v[2] + R->up[2]);
        }
        vec3_normalize(v, v);
        xx(a, 1, 0xab, a->pos[0], a->pos[1], a->pos[2], v[0], v[1], v[2], f10, f11, f12, 0.0f, 1.0f, 0x62, 3, i17, f18, 1.0f,
           0.0f, 0.0f, 0.0f);
    }
}

/* the summoners 0x45d3d0 / 0x468910 (byte-alike but the record, the summons' level, the init's resistances and their own
 * function statics): their parameters and call sites */
typedef struct summon_k {
    int32_t rec;                          /* the record: 0x41 / 0x26 */
    uint32_t lvl;                         /* the summons' level: 0x2b / 0x26 */
    int res;                              /* the init's resistances 0..2 0.65: 0x45d3d0 only */
    uint32_t *once;                       /* the landing effects' scale guard (0x5a0a4c / 0x5a0a9c) … */
    float *scale;                         /* … and the scale (0x5a0a40 / 0x5a0a90 [3]) */
    ged_fx_fn *fxa, *fxb;
    gef_spawn_fn *spa, *spb, *spc;
    ged_xx_fn *xxa, *xxb;
} summon_k;

/* the summoners (a boss); t = gai.target or the player. On the ground with spr.cue set (the motion's signal): var8 0, the
 * static scale (7.5 each, set once), the effects 0xa1 and 0x9c (0x429a20 at 0.6 ahead along the yaw (cos / sin ×
 * (double)0.6f + x / z), the ground + 0.2 + 1; rot 0; that scale; 0, 1, its stats, 0, 1, 2, 0, −1). n = the live kinds
 * 0x45 + 0x44 + 0x43 + 0x41 + 0x40 + 0x33 (signed); 3 in 1000 with n below 10: a summons (0x453e80: kind
 * 0x5312c0[random % 6, unsigned], level lvl) at (random_range(−6, 6), 15, random_range(−6, 6)) — odd draws: at (t x − x,
 * 15, t z − z). AI state 0: inits (record rec), the boss fight on, (res) the resistances 0..2 0.65. 1: 0x453730. 2: off
 * cooldown, on the ground, 3 in 100: within 5 (fld 5.0f test 41h jnz: NaN beyond) — n below 5 and an odd draw: motion 7
 * (timer 120, cooldown 180..239) — else motion 3 (timer3 120, cooldown 120..179), sub 1 for 30 either; beyond: timer3 1
 * (0 within 8: fld 8.0f test 41h jnz, NaN 1), motion 7, sub 1 for 30, cooldown and timer2 120. Then (state 2) each timer
 * down by one when running: timer 11..59 (unsigned) with the cooldown a multiple of 12 (unsigned): kind 0x33 and a random
 * one summoned at (0, 1.5, 0) (that one's AI phase 1); timer2 at 40: the ring (0.1, 0.001, 0.001; 2, π/90); timer3 at 40:
 * the ring with up (0.09, −0.0015, 0.01; 3, π/60). Then (every state) the boss bar */
static void summoner(gplayer *a, const summon_k *k)
{
    const genemy_f_refs *R = &g_genemy_f;
    if (a->unk_590) return;
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    if (a->on_ground && a->spr.cue) {
        a->spr.cue = 0;
        float p[3], r[3];
        p[0] = xf32(x87_fcos(a->yaw) * 0x1.333334p-1 + a->pos[0]);      /* .rdata 0x5311d0: (double)0.6f */
        p[2] = xf32(x87_fsin(a->yaw) * 0x1.333334p-1 + a->pos[2]);
        p[1] = xf32((long double)a->ground_y + 0x1.99999ap-3 + 1.0);     /* 0x52feb8: (double)0.2f; 0x52c080 */
        if (!(*k->once & 1u)) {
            *k->once |= 1u;
            k->scale[0] = 7.5f;                                       /* .rdata 0x5313ec */
            k->scale[1] = 7.5f;
            k->scale[2] = 7.5f;
        }
        r[0] = r[1] = r[2] = 0.0f;                                    /* .rdata 0x537390.. */
        k->fxa(0xa1, p, r, k->scale, 0, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
        r[0] = r[1] = r[2] = 0.0f;
        k->fxb(0x9c, p, r, k->scale, 0, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
    }
    const int32_t n = (int32_t)(kind_live(0x45) + kind_live(0x44) + kind_live(0x43) + kind_live(0x41) + kind_live(0x40) +
                                kind_live(0x33));                    /* +0x22F0, 0x2270, 0x21F0, 0x20F0, 0x2070, 0x19F0 */
    if (rnd() % 1000 < 3 && n < 10) {
        float d[3];
        d[0] = random_range(-6.0f, 6.0f);                             /* .rdata 0x5313e8, 0x53116c */
        d[1] = 15.0f;                                                 /* 0x52ff04 */
        d[2] = random_range(-6.0f, 6.0f);
        if (rnd() % 2 != 0) {
            d[0] = xf32((long double)t->pos[0] - a->pos[0]);
            d[1] = 15.0f;
            d[2] = xf32((long double)t->pos[2] - a->pos[2]);
        }
        k->spa(a, s_kinds68[random_u15() % 6u], d[0], d[1], d[2], k->lvl);
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, k->rec);
        *R->boss_on = 1;
        if (k->res) {
            put_f(&a->stats.unk_18[0], 0x1.4ccccc0p-1f);               /* .rdata 0x52f824: 0.65f */
            put_f(&a->stats.unk_18[1], 0x1.4ccccc0p-1f);
            put_f(&a->stats.unk_18[2], 0x1.4ccccc0p-1f);
        }
        break;
    case 1:
        ai_reset2(a);
        break;
    case 2:
        if (a->ai.unk_680 == 0 && a->on_ground == 1 && rnd() % 1000 < 30) {
            if (5.0f > a->ai.unk_6bc) {                               /* .rdata 0x5312dc */
                if (n < 5 && rnd() % 2 != 0) {
                    chan_motion(&a->spr, 7, 0);
                    a->ai.unk_690 = 1;
                    a->ai.unk_694 = 30;
                    const int32_t r = rnd() % 60;
                    a->ai.timer = 120;
                    a->ai.unk_680 = r + 180;
                } else {
                    chan_motion(&a->spr, 3, 0);
                    a->ai.unk_690 = 1;
                    a->ai.unk_694 = 30;
                    const int32_t r = rnd() % 60;
                    a->ai.timer3 = 120;
                    a->ai.unk_680 = r + 120;
                }
            } else {
                a->ai.timer3 = 8.0f > a->ai.unk_6bc ? 0 : 1;          /* .rdata 0x52d628 */
                chan_motion(&a->spr, 7, 0);
                a->ai.unk_690 = 1;
                a->ai.unk_694 = 30;
                a->ai.unk_680 = 120;
                a->ai.timer2 = 120;
            }
        }
        if (a->ai.timer) a->ai.timer--;
        if ((uint32_t)a->ai.timer > 10u && (uint32_t)a->ai.timer < 60u && (uint32_t)a->ai.unk_680 % 12u == 0) {
            k->spb(a, 0x33, 0.0f, 1.5f, 0.0f, k->lvl);                /* .rdata 0x52c0b8 */
            gplayer *c = k->spc(a, s_kinds68[random_u15() % 6u], 0.0f, 1.5f, 0.0f, k->lvl);
            if (c) c->ai.phase = 1;
        }
        if (a->ai.timer2) a->ai.timer2--;
        if (a->ai.timer2 == 40)
            ring68(a, 0, k->xxa, 0x1.99999ap-4f, 0x1.0624dep-10f, 0x1.0624dep-10f, 2, 0x1.1df46ap-5f);
                                           /* .rdata 0x530fa0, 0x5311f0, 0x5313e4 */
        if (a->ai.timer3) a->ai.timer3--;
        if (a->ai.timer3 == 40)
            ring68(a, 1, k->xxb, 0x1.70a3d8p-4f, -0x1.89374cp-10f, 0x1.47ae14p-7f, 3, 0x1.aceea0p-5f);
                                           /* .rdata 0x5313dc, 0x5313e0, 0x52fe50, 0x531354 */
        break;
    default:
        break;
    }
    boss_bar(a);
}

/* FUN_0045d3d0 (thiscall; EAX junk): record 0x41, a summoner — its summons at level 0x2b, the resistances 0.65 (see
 * summoner) */
void enemy_ai68(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    const summon_k k = { 0x41, 0x2b, 1, R->fx68_once, R->fx68_scale, C->fx68a, C->fx68b, C->sp68a, C->sp68b, C->sp68c,
                         C->xx68a, C->xx68b };
    summoner(a, &k);
}

/* FUN_00468910 (thiscall; EAX junk; GoActor state 41's AI: Noodollon, kind 52): record 0x26, a summoner — its summons
 * at level 0x26, no resistances (see summoner) */
void enemy_ai41(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    const summon_k k = { 0x26, 0x26, 0, R->fx41_once, R->fx41_scale, C->fx41a, C->fx41b, C->sp41a, C->sp41b, C->sp41c,
                         C->xx41a, C->xx41b };
    summoner(a, &k);
}

/* the wardens 0x45dc50 / 0x4657f0 (byte-alike but the record and the summons' level): kind 36 alive — timer 0, hover off
 * 5, DEF 999.9 (sealed); else timer up by one, hover off 1.25, DEF the one kept at init (turn0's slot +0x728) unless that
 * is 0 (fcomp test 44h jnp: NaN copies). Timer past 360 (unsigned): eight kind 36 summoned (level lvl) each at the point
 * (random × 9 − 4.5, random × 4 + 8, random × 9 − 4.5) less its own — the first draw the z, the third the x (each step a
 * float). AI state 0: inits (walk and hover records), the hover jittered, unk_46f 1, DEF kept, the boss fight on. 1:
 * idles. 2: no sub: the hover record again, jittered; south of z −10 (fld −10.0f fcomp z, test 41h jnz: NaN not) aim 1,
 * heading = yaw = random_range(65, 115) × π/180 (a float), unk_46f 1, sub 0x20 for 60..119, the wait one more; else 3 in 5
 * with no wait: aim 1, heading a random direction (ang_from_deg(random % 360)), unk_46f 1, sub 0x20 for 10..69, the wait
 * one more; else unk_46f 1 and 2 in 5 sub 2 (wait 0), else sub 0x20, for 10..69. Past 20 (fld 20.0f test 5 jp: NaN
 * not): the AI reset; within 12.5 (test 5 jp: NaN not), off cooldown, 1 in 10, |the turn| below π/3 (a float; NaN not):
 * kind 36 alive — cooldown 120..179, the sound 0xe1 and the shot (0x4b1fd0: 4, kind 0x73 from its point up (0x569a88,
 * dwords), 0.25, 0, 0, 0, 1, 0x2c, 1, 4, π/15, 8, 0.6, 0, 0); else the dive: aim 0, hover off 1, fall 0.01, unk_46f 1,
 * sub 0x800 for 60..69 (the wait the same), cooldown 70..129, the attack (0x453a50: the sub's time − 5, 30, 0, 1, r 0.4,
 * orbit 0, 0.25, 0; 0, 8). Then (state 2) in motion 1 at mark 1: wait 1. Then (every state) the boss bar */
static void warden(gplayer *a, int32_t rec, uint32_t lvl, gef_spawn_fn *sp, ged_se_fn *se, ged_xx_fn *xx)
{
    const genemy_f_refs *R = &g_genemy_f;
    if (a->unk_590) return;
    const uint32_t k = kind_live(36);                                 /* +0x1270 */
    if (k) {
        a->ai.timer = 0;
        a->ai.hv.off = 5.0f;                                          /* .rdata 0x5312dc */
        a->stats.def = 0x1.f3f334p+9f;                                /* 0x531410: 999.9f */
    } else {
        a->ai.timer = (int32_t)((uint32_t)a->ai.timer + 1u);
        a->ai.hv.off = 1.25f;                                         /* 0x531084 */
        if (!(0.0f == a->ai.turn0)) a->stats.def = xf32(a->ai.turn0);
    }
    if ((uint32_t)a->ai.timer > 360u) {
        for (int i = 8; i; i--) {
            const float z = xf32(xf32((long double)random_f() * 9.0) - 4.5);   /* .rdata 0x52bf28, 0x531408 */
            const float y = xf32(xf32((long double)random_f() * 4.0) + 8.0);   /* 0x52e8e8, 0x52dad0 */
            const float x = xf32(xf32((long double)random_f() * 9.0) - 4.5);
            sp(a, 36, xf32((long double)x - a->pos[0]), xf32((long double)y - a->pos[1]), xf32((long double)z - a->pos[2]), lvl);
        }
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, rec);
        ai_hover_params(a, rec);
        hover_jitter(a);
        a->unk_46f = 1;
        a->ai.turn0 = xf32(a->stats.def);
        *R->boss_on = 1;
        break;
    case 1:
        ai_idle(a);
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            ai_hover_params(a, rec);
            hover_jitter(a);
            if (-10.0f > a->pos[2]) {                                 /* .rdata 0x52f960 */
                a->ai.aim = 1;
                const float r = random_range(65.0f, 115.0f);          /* 0x52da68, 0x531400 */
                a->unk_46f = 1;
                const float h = xf32((long double)r * PI180);
                a->heading = h;
                a->yaw = h;
                a->ai.unk_690 = 0x20;
                const int32_t m = rnd() % 60 + 60;
                a->ai.unk_694 = m;
                a->ai.wait = m + 1;
            } else if (rnd() % 50 < 30 && a->ai.wait == 0) {
                a->ai.aim = 1;
                a->heading = ang_from_deg(rnd() % 360);
                a->unk_46f = 1;
                a->ai.unk_690 = 0x20;
                const int32_t m = rnd() % 60 + 10;
                a->ai.unk_694 = m;
                a->ai.wait = m + 1;
            } else {
                const int32_t r = rnd() % 50;
                a->unk_46f = 1;
                int32_t m;
                if (r < 20) {
                    a->ai.unk_690 = 2;
                    m = rnd();
                    a->ai.wait = 0;
                } else {
                    a->ai.unk_690 = 0x20;
                    m = rnd();
                }
                a->ai.unk_694 = m % 60 + 10;
            }
        }
        if (20.0f < a->ai.unk_6bc)                                    /* .rdata 0x52eccc */
            ai_reset(a);
        else if (a->ai.unk_6bc < 12.5 && a->ai.unk_680 == 0 && rnd() % 1000 < 100 &&
                 aim_err(a) < 0x1.0c1524p+0f) {                       /* 0x5312b8; 0x5313fc: (float)(π/3) */
            if (k) {
                a->ai.unk_680 = rnd() % 60 + 120;
                se(0xe1, a->pos);
                xx(a, 4, 0x73, a->pos[0], a->pos[1], a->pos[2], R->up[0], R->up[1], R->up[2], 0.25f, 0.0f, 0.0f, 0.0f, 1.0f,
                   0x2c, 1, 4, 0x1.aceea0p-3f, 8.0f, 0x1.333334p-1f, 0.0f, 0.0f);   /* .rdata 0x52d66c; 0x5313f0, 0x52d628,
                                                                                    * 0x5313f4 */
            } else {
                a->ai.aim = 0;
                a->ai.hv.off = 1.0f;
                a->ai.hv.fall = 0x1.47ae14p-7f;                       /* .rdata 0x52fe50: 0.01f */
                a->unk_46f = 1;
                a->ai.unk_690 = 0x800;
                a->ai.unk_694 = rnd() % 10 + 60;
                const int32_t r = rnd() % 60;
                a->ai.wait = a->ai.unk_694;
                a->ai.unk_680 = r + 70;
                ai_attack(a, (int32_t)((uint32_t)a->ai.unk_694 - 5u), 30.0f, 0.0f, 1.0f, 0x1.99999ap-2f, 0.0f, 0.25f, 0.0f, 0, 8);
                                           /* .rdata 0x5313f8, 0x530f90, 0x52d66c */
            }
        }
        if (a->spr.id == 1 && a->spr.mark == 1) a->ai.wait = 1;
        break;
    default:
        break;
    }
    boss_bar(a);
}

/* FUN_0045dc50 (thiscall; EAX junk): record 0x42, a warden — its summons at level 0x30 (see warden) */
void enemy_ai69(gplayer *a)
{
    warden(a, 0x42, 0x30, g_genemy_f_calls.sp69, g_genemy_f_calls.se69, g_genemy_f_calls.xx69);
}

/* FUN_00465160 (thiscall; state 27's AI: the rider thrown off its parent, record 0x18). Lifted (unk_590): nothing. Motion 8
 * (spr.id) clears coll.flags, and at its mark 1 the actor dies (0x448ed0). By ai.state: 0 — ai_init, record 0x18, state 2,
 * unk_690 −1; 2 — phase 0: stop (wait 1), and 5 > unk_6bc (.rdata 0x5312dc: fcomp, NaN no): motion 7, phase 1; phase 1:
 * stop; 4 — phase 0: record 0x18, coll.flags 8, unk_46f 1, phase 1; 1: no shadow (flags16c bit 0), the parent's heading and
 * position, y + 0.7 (qword 0x530fe8; a float); the parent below 1 HP (fcomp: NaN lives): unk_46f 0, state 0, coll.flags 0x88;
 * else its motion 7 at mark 1: unk_46f 0, coll.flags 0x88, phase 2 — and the parent in phase 4: unk_46f 0, state 0, coll.flags
 * 0x88, stepped back 0.1 along the heading (x − cos h · 0.1, z − sin h · 0.1: qword 0x52fde0, through the stored doubles);
 * 2: the shadow back, unk_46f 1, vel × 0.41666666 (qword 0x5314f8), phase 3; 3: vel += (0, −0.016333334 (qword 0x5314f0),
 * 0); 1 > unk_6bc (fcomp: NaN no): phase 4, motion 8 — else a ray from pos along (vel, y − 0.1): a hit reflects vel off the
 * normal (k = −2 (vel · n), each term a float), × 0.3 (qword 0x5311d8), the bounce counter (ai.timer) past 2: phase 4,
 * motion 8; no hit: pos += vel; 4: walks (wait 1, aim 1, face ai.vec at mv.turn, walk 0, 0) */
void enemy_ai27(gplayer *a)
{
    if (a->unk_590) return;
    if (a->spr.id == 8) {
        a->coll.flags = 0;
        if (a->spr.mark == 1) actor_kill((gobj *)a);
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x18);
        a->ai.state = 2;
        a->ai.unk_690 = -1;
        return;
    case 2:
        if (a->ai.phase == 0) {
            ai_stop(a, 1);
            if (!(5.0f > a->ai.unk_6bc)) return;
            chan_motion(&a->spr, 7, 0);
            a->ai.phase++;
        } else if (a->ai.phase == 1) ai_stop(a, 1);
        return;
    case 4:
        break;
    default:
        return;
    }
    float *v = a->ai.vel;
    switch ((uint32_t)a->ai.phase) {
    case 0:
        ai_move_params(a, 0x18);
        a->coll.flags = 8;
        a->unk_46f = 1;
        a->ai.phase++;
        return;
    case 1: {
        a->flags16c |= 1u;
        gplayer *p = a->ai.parent;
        if (!p) return;
        a->heading = p->heading;
        memcpy(&a->pos[0], &p->pos[0], 4);
        a->pos[1] = xf32((long double)p->pos[1] + 0x1.666666p-1);   /* qword 0x530fe8: (double)0.7f */
        memcpy(&a->pos[2], &p->pos[2], 4);
        if (1.0f > p->stats.hp) {
            a->unk_46f = 0;
            a->ai.state = 0;
            a->coll.flags = 0x88;
            return;
        }
        if (p->spr.id == 7 && p->spr.mark == 1) {
            a->unk_46f = 0;
            a->coll.flags = 0x88;
            a->ai.phase++;
        }
        if (p->ai.phase != 4) return;
        a->unk_46f = 0;
        a->ai.state = 0;
        a->coll.flags = 0x88;
        const double x = a->pos[0];                                     /* fstp qword */
        a->pos[0] = xf32((long double)x - x87_fcos(a->heading) * 0x1.99999ap-4);   /* 0x455cd0; qword 0x52fde0 */
        const double z = a->pos[2];
        a->pos[2] = xf32((long double)z - x87_fsin(a->heading) * 0x1.99999ap-4);   /* 0x455cc0 */
        return;
    }
    case 2: {
        a->flags16c &= ~1u;
        a->unk_46f = 1;
        const long double k = 0x1.aaaaaap-2;                            /* qword 0x5314f8: (double)0.41666666f */
        const float v0 = xf32((long double)v[0] * k);
        const float v1 = xf32((long double)v[1] * k);
        const float v2 = xf32(k * v[2]);
        a->ai.phase++;
        v[0] = v0;
        v[1] = v1;
        v[2] = v2;
        return;
    }
    case 3: {
        v[0] = xf32((long double)v[0] + 0.0);
        v[1] = xf32((long double)v[1] - 0x1.0b9af8p-6);                 /* qword 0x5314f0 */
        v[2] = xf32(0.0 + (long double)v[2]);
        if (1.0f > a->ai.unk_6bc) {
            a->ai.phase = 4;
            chan_motion(&a->spr, 8, 0);
            return;
        }
        float d[3];
        memcpy(&d[0], &v[0], 4);
        d[1] = xf32((long double)v[1] - 0x1.99999ap-4);                 /* qword 0x52fde0 */
        memcpy(&d[2], &v[2], 4);
        gray ray;
        ray_init(&ray, a->pos, d);
        if (!ray_cast_c(&ray)) {
            a->pos[0] = xf32((long double)a->pos[0] + v[0]);
            a->pos[1] = xf32((long double)v[1] + a->pos[1]);
            a->pos[2] = xf32((long double)v[2] + a->pos[2]);
            return;
        }
        const float dot = xf32(((long double)v[1] * ray.n[1] + (long double)v[0] * ray.n[0]) + (long double)v[2] * ray.n[2]);
        const float k = xf32((long double)dot * -2.0);                  /* qword 0x531488 */
        const float r0 = xf32((long double)ray.n[0] * k);
        const float r1 = xf32((long double)ray.n[1] * k);
        const float r2 = xf32((long double)k * ray.n[2]);
        v[0] = xf32((long double)v[0] + r0);
        v[1] = xf32((long double)v[1] + r1);
        v[2] = xf32((long double)v[2] + r2);
        v[0] = xf32((long double)v[0] * 0x1.333334p-2);                 /* qword 0x5311d8: (double)0.3f */
        v[1] = xf32((long double)v[1] * 0x1.333334p-2);
        v[2] = xf32(0x1.333334p-2 * (long double)v[2]);
        a->ai.timer = (int32_t)((uint32_t)a->ai.timer + 1u);
        if ((uint32_t)a->ai.timer > 2u) {
            a->ai.phase = 4;
            chan_motion(&a->spr, 8, 0);
        }
        return;
    }
    case 4:
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.vec, a->ai.mv.turn);
        ai_walk(a, 0, 0);
        return;
    }
}

/* FUN_004657f0 (thiscall; EAX junk): record 0x19, a warden — its summons at level 0x22 (see warden) */
void enemy_ai28(gplayer *a)
{
    warden(a, 0x19, 0x22, g_genemy_f_calls.sp28, g_genemy_f_calls.se28, g_genemy_f_calls.xx28);
}

/* 0x462250's blast's tail: touch bit 4, hp 0 (fldz), motion 5 */
static void blast_end(gplayer *a)
{
    a->touch |= 0x10u;
    a->stats.hp = 0.0f;
    chan_motion(&a->spr, 5, 0);
}

/* FUN_00462250 (thiscall; EAX junk): record 0xf, the homing bomb (vel: gai +0x738; turn0's slot +0x728 a float counter,
 * def0's +0x72C a speed); t = gai.target or the player. AI state 0: inits (walk and hover records), unk_46f 1, state 2,
 * coll.mask bit 0 toggled, flags16c | 6, +0x728 25. 1: d0 = alpha_n << 24 | 0xffffff, state 2. 2 by AI phase (above 3:
 * nothing; each: sub −1): 0 / 1 face t (heading = atan2 of vec, a float; wait 1, aim 1, the turn, stop 0); 0 fades in
 * (alpha_n + 3, past 255 (unsigned) held there, phase 1; d0's alpha). 1: aim = pos + (t pos − pos) × 0.935 (each a float);
 * the countdown out: speed = +0x728 / 60 (a float, kept in +0x72C) — 0x41fdc0 (vel, speed, 0.020833334, pos, aim, low)
 * reachable: phase 2, vel × speed (each a float), motion 7, countdown 600; +0x728 + 1. 2: vel y less 0.020833334 (x, z
 * + 0); a ray (0x437bd0) from 0.75 below its point along vel — a hit: vel reflected off the hit's normal (vel − 2 (vel ·
 * n) n, the dot and its × −2 floats), × 0.3, the bounce count (timer) up, past 3 (unsigned) the countdown 0; none: the
 * trail (0x4a7dd0: 2 of 0x192, 0xff777777, at its point, 0.35, 0.32, 0.012) every other call (timer2 bit 0 clear), pos +=
 * vel, timer2 up. Then within 0.4 (test 5 jnp: NaN not) or the countdown out: the blast (0x429a20: 0xaa at its point, rot
 * 0, scale 1, under, 1, its stats, 0, 1, 2, 0, −1; the tail); else hit (touch bit 1): phase 3, +0x728..+0x730 0,
 * countdown 120, coll flags 1 / mask 60, vel = −vel (its y kept up: fldz fcomp test 41h jnz — NaN as is) halfway to t's
 * heading (cos, 0, sin) normalized, yaw = heading = atan2(vel z, vel x). 3: vec = (0, 6.5, 96.5) − pos (each a float),
 * its length the distance; vel and u = vec normalized; w = vel + (u − vel) × +0x728 (each a float); +0x728 + 0.006 (≥ 1:
 * 1; fcom test 41h jp, NaN not); the turn toward w at 0.12, w normalized; a ray from pos along vel (0x437bd0: its hit
 * kept); pos += w × (+0x72C + 0.05) (each a float); +0x72C + 0.005; the trail (0xffffffff) every other call; timer2 up;
 * within 1.5 (fld 1.5f test 41h jz: NaN not), the countdown out or the ray's hit: the camera shake (0.2, 0.2, 0; 8
 * frames) and the blast (0x429a20 as above but 0 and t's stats; the tail) */
void enemy_ai18(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    if (a->unk_590) return;
    gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0xf);
        ai_hover_params(a, 0xf);
        a->unk_46f = 1;
        a->ai.state = 2;
        a->coll.mask ^= 1u;
        a->flags16c |= 6u;
        a->ai.turn0 = 25.0f;                                          /* .rdata 0x53146c */
        return;
    case 1:
        a->d0 = a->ai.alpha_n << 24 | 0xffffffu;
        a->ai.state = 2;
        return;
    case 2:
        break;
    default:
        return;
    }
    float *v = a->ai.vel;
    switch ((uint32_t)a->ai.phase) {
    case 0:
        a->ai.unk_690 = -1;
        a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_stop(a, 0);
        a->ai.alpha_n += 3u;
        if (a->ai.alpha_n > 0xffu) {
            a->ai.phase++;
            a->ai.alpha_n = 0xff;
        }
        a->d0 = a->ai.alpha_n << 24 | 0xffffffu;
        return;
    case 1: {
        a->ai.unk_690 = -1;
        a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_stop(a, 0);
        const int32_t ttl = a->ai.unk_69c;
        float aim[3];
        aim[0] = xf32((long double)a->pos[0] + ((long double)t->pos[0] - a->pos[0]) * 0x1.deb852p-1);   /* .rdata 0x5314a0 */
        aim[1] = xf32((long double)a->pos[1] + ((long double)t->pos[1] - a->pos[1]) * 0x1.deb852p-1);
        aim[2] = xf32(0x1.deb852p-1 * ((long double)t->pos[2] - a->pos[2]) + a->pos[2]);
        if (ttl != 0) return;
        const float spd = xf32((long double)a->ai.turn0 / 60.0);      /* 0x52ebe0 */
        a->ai.def0 = spd;
        if (C->aim18(v, spd, 0x1.555556p-6f, a->pos, aim, 0)) {       /* 0x531498 */
            a->ai.phase++;
            const float s = a->ai.def0;
            const float v0 = xf32((long double)v[0] * s);
            const float v1 = xf32((long double)v[1] * s);
            const float v2 = xf32((long double)s * v[2]);
            v[0] = v0;
            v[1] = v1;
            v[2] = v2;
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_69c = 600;
        }
        a->ai.turn0 = xf32((long double)a->ai.turn0 + 1.0);           /* 0x52c080 */
        return;
    }
    case 2: {
        a->ai.unk_690 = -1;
        v[0] = xf32((long double)v[0] + 0.0);
        v[1] = xf32((long double)v[1] - 0x1.555556p-6);               /* .rdata 0x531490 */
        v[2] = xf32(0.0 + (long double)v[2]);
        float from[3];
        memcpy(&from[0], &a->pos[0], 4);
        from[1] = xf32((long double)a->pos[1] - 0.75);                /* 0x52f928 */
        memcpy(&from[2], &a->pos[2], 4);
        gray ray;
        ray_init(&ray, from, v);
        if (ray_cast_c(&ray)) {
            const float dot = xf32(((long double)v[1] * ray.n[1] + (long double)ray.n[0] * v[0]) + (long double)v[2] * ray.n[2]);
            const float k = xf32((long double)dot * -2.0);            /* 0x531488 */
            const float r0 = xf32((long double)ray.n[0] * k);
            const float r1 = xf32((long double)ray.n[1] * k);
            const float r2 = xf32((long double)ray.n[2] * k);
            v[0] = xf32((long double)v[0] + r0);
            v[1] = xf32((long double)r1 + v[1]);
            v[2] = xf32((long double)r2 + v[2]);
            v[0] = xf32((long double)v[0] * 0x1.333334p-2);           /* 0x5311d8: (double)0.3f */
            v[1] = xf32((long double)v[1] * 0x1.333334p-2);
            v[2] = xf32(0x1.333334p-2 * (long double)v[2]);
            a->ai.timer = (int32_t)((uint32_t)a->ai.timer + 1u);
            if ((uint32_t)a->ai.timer > 3u) a->ai.unk_69c = 0;
        } else {
            if (!(a->ai.timer2 & 1))
                C->pt18a(2, 0x192, 0xff777777u, 0, 2, 1, a->pos, 0x1.666666p-2f, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
                                           /* .rdata 0x52c658, 0x530fa8, 0x530fac */
            a->pos[0] = xf32((long double)a->pos[0] + v[0]);
            a->pos[1] = xf32((long double)v[1] + a->pos[1]);
            a->pos[2] = xf32((long double)v[2] + a->pos[2]);
            a->ai.timer2 = (int32_t)((uint32_t)a->ai.timer2 + 1u);
        }
        if (!(a->ai.unk_6bc < 0x1.99999ap-2) && a->ai.unk_69c != 0) {    /* .rdata 0x52fee0: (double)0.4f */
            if (!(a->touch & 2u)) return;
            a->ai.phase++;
            a->ai.turn0 = 0.0f;
            a->ai.def0 = 0.0f;
            a->ai.unk_730 = 0.0f;
            a->ai.unk_69c = 120;
            a->coll.flags = 1;
            a->coll.mask = 60;
            float h[3];
            h[0] = xf32(x87_fcos(t->heading));
            h[1] = 0.0f;
            h[2] = xf32(x87_fsin(t->heading));
            vec3_normalize(h, h);
            const long double m1 = s_neg1;                            /* .rdata 0x52ff68: an fmul, not fchs (a NaN's sign) */
            v[0] = xf32((long double)v[0] * m1);
            v[1] = xf32((long double)v[1] * m1);
            v[2] = xf32((long double)v[2] * m1);
            if (0.0f > v[1]) v[1] = xf32(m1 * v[1]);
            v[0] = xf32(((long double)h[0] - v[0]) * 0.5 + v[0]);      /* 0x52dab8 */
            v[1] = xf32(((long double)h[1] - v[1]) * 0.5 + v[1]);
            v[2] = xf32(((long double)h[2] - v[2]) * 0.5 + v[2]);
            const float yw = xf32(crt_atan2(v[2], v[0]));
            a->yaw = yw;
            a->heading = yw;
            return;
        }
        float scale[3], rot[3];
        scale[0] = scale[1] = scale[2] = 1.0f;                        /* .rdata 0x537380.. */
        rot[0] = rot[1] = rot[2] = 0.0f;                              /* 0x537390.. */
        C->fx18(0xaa, a->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
        blast_end(a);
        return;
    }
    case 3: {
        a->ai.unk_690 = -1;
        const float vx = xf32(0.0 - (long double)a->pos[0]);
        const float vy = xf32(0x1.ap+2 - (long double)a->pos[1]);     /* .rdata 0x531460: 6.5 */
        const float vz = xf32(0x1.82p+6 - (long double)a->pos[2]);    /* 0x531480: 96.5 */
        a->ai.vec[0] = vx;
        a->ai.vec[1] = vy;
        a->ai.vec[2] = vz;
        a->ai.unk_6bc = vec3_length(a->ai.vec);
        vec3_normalize(v, v);
        float u[3], w[3];
        vec3_normalize(u, a->ai.vec);
        const float k = a->ai.turn0;
        w[0] = xf32(((long double)u[0] - v[0]) * k + v[0]);
        w[1] = xf32(((long double)u[1] - v[1]) * k + v[1]);
        w[2] = xf32(((long double)u[2] - v[2]) * k + v[2]);
        const float k2 = xf32((long double)a->ai.turn0 + 0x1.89374cp-8);   /* .rdata 0x531478: (double)0.006f */
        a->ai.turn0 = k2;
        if (k2 >= 1.0f) a->ai.turn0 = 1.0f;
        ai_face(a, w, 0x1.eb851ep-4f);                                /* 0x5310c0: 0.12f */
        vec3_normalize(w, w);
        gray ray;
        ray_init(&ray, a->pos, v);
        const uint8_t hit = ray_cast_c(&ray) ? 1 : 0;
        const float s = xf32((long double)a->ai.def0 + 0x1.99999ap-5);    /* 0x52fea0: (double)0.05f */
        const float m0 = xf32((long double)w[0] * s);
        const float m1 = xf32((long double)w[1] * s);
        const float m2 = xf32((long double)s * w[2]);
        a->pos[0] = xf32((long double)m0 + a->pos[0]);
        a->pos[1] = xf32((long double)m1 + a->pos[1]);
        a->pos[2] = xf32((long double)m2 + a->pos[2]);
        const int odd = a->ai.timer2 & 1;
        a->ai.def0 = xf32((long double)a->ai.def0 + 0x1.47ae14p-8);    /* 0x531470: (double)0.005f */
        if (!odd)
            C->pt18b(2, 0x192, 0xffffffffu, 0, 2, 1, a->pos, 0x1.666666p-2f, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);
        a->ai.timer2 = (int32_t)((uint32_t)a->ai.timer2 + 1u);
        if (!(1.5f > a->ai.unk_6bc) && a->ai.unk_69c != 0 && !hit) return;   /* .rdata 0x52c0b8 */
        R->shake_amp[0] = 0.2f;                                       /* 0x531350 */
        R->shake_amp[1] = 0.2f;
        R->shake_amp[2] = 0.0f;
        *R->shake_n = 8;
        float scale[3], rot[3];
        scale[0] = scale[1] = scale[2] = 1.0f;
        rot[0] = rot[1] = rot[2] = 0.0f;
        C->fx18(0xaa, a->pos, rot, scale, a->under, 0, &t->stats, 0.0f, 1.0f, 2, 0, -1);
        blast_end(a);
        return;
    }
    default:
        return;
    }
}

/* FUN_00465eb0 (thiscall; EAX junk): record 0x1a, the thrower; t = gai.target or the player. AI state 0: inits. 1: idle
 * 2, idles, state 2, phase 4, countdown 90..209. 2 by AI phase (above 4: nothing; each: sub −1): 0 — the static offset
 * (0, 0.5, 0; set once), the child (0x453e80: kind 0x26 there, level 0): none — state 1; else heading ang_from_deg(180),
 * wait 1, aim 1, the turn, the walk (0, 1), phase 1, countdown 120. 1: the same walk; countdown out: phase 2, countdown
 * 10. 2: heading atan2 of vec (a float), wait 1, aim 1, the turn, stop 0; countdown out and 0x41fdc0 (vel, 0.41666666,
 * 0.016333334, the child's point, t's point, high) reachable: phase 3, the child's vel = vel (dwords), motion 7,
 * countdown 50. 3: wait 1, aim 1, the turn, stop 1; countdown out: phase 4, countdown 120..239. 4: heading
 * ang_from_deg(0), wait 1, aim 1, the turn, the walk (0, 0); countdown out: phase 0 */
void enemy_ai29(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    if (a->unk_590) return;
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x1a);
        return;
    case 1: {
        a->ai.idle = 2;
        ai_idle(a);
        a->ai.state = 2;
        const int32_t r = rnd() % 120;
        a->ai.phase = 4;
        a->ai.unk_69c = r + 90;
        return;
    }
    case 2:
        break;
    default:
        return;
    }
    a->ai.unk_690 = -1;
    switch ((uint32_t)a->ai.phase) {
    case 0:
        if (!(*R->off29_once & 1u)) {
            *R->off29_once |= 1u;
            R->off29[0] = 0.0f;
            R->off29[1] = 0.5f;                                       /* .rdata 0x52c64c */
            R->off29[2] = 0.0f;
        }
        a->ai.child = C->sp29(a, 0x26, R->off29[0], R->off29[1], R->off29[2], 0);
        if (!a->ai.child) {
            a->ai.state = 1;
            return;
        }
        a->heading = ang_from_deg(180);
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_walk(a, 0, 1);
        a->ai.phase++;
        a->ai.unk_69c = 120;
        return;
    case 1:
        a->heading = ang_from_deg(180);
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_walk(a, 0, 1);
        if (a->ai.unk_69c != 0) return;
        a->ai.phase++;
        a->ai.unk_69c = 10;
        return;
    case 2:
        a->heading = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_stop(a, 0);
        if (a->ai.unk_69c != 0) return;
        if (!C->aim29(a->ai.vel, 0x1.aaaaaap-2f, 0x1.0b9af8p-6f, a->ai.child->pos, t->pos, 1)) return;   /* .rdata 0x531500,
                                                                                                         * 0x5314a8 */
        {
            gplayer *c = a->ai.child;
            a->ai.phase++;
            memcpy(c->ai.vel, a->ai.vel, 12);
        }
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_69c = 50;
        return;
    case 3:
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_stop(a, 1);
        if (a->ai.unk_69c != 0) return;
        a->ai.phase++;
        a->ai.unk_69c = rnd() % 120 + 120;
        return;
    case 4:
        a->heading = ang_from_deg(0);
        a->ai.wait = 1;
        ai_aim(a, 1);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_walk(a, 0, 0);
        if (a->ai.unk_69c != 0) return;
        a->ai.unk_69c = 0;
        a->ai.phase = 0;
        return;
    default:
        return;
    }
}

/* state 2's no-sub pick of 0x467d10 and 0x4696d0 (inlined in each): 0x400 for 30..59, 7 in 100 beyond 5 (fld 5.0f test
 * 5 jp: NaN not) sub 2 for 30..59 */
static void sub_pick(gplayer *a)
{
    if (a->ai.unk_690 != 0) return;
    a->ai.unk_690 = 0x400;
    a->ai.unk_694 = rnd() % 30 + 30;
    if (rnd() % 100 < 7 && 5.0f < a->ai.unk_6bc) {                    /* .rdata 0x5312dc */
        a->ai.unk_690 = 2;
        a->ai.unk_694 = rnd() % 30 + 30;
    }
}

/* FUN_00467d10 (thiscall; EAX junk): record 0x23. Equipment flag bit 8 set and not in motion 7: kind 0x38 spawned at its
 * point (0x453e80: level 0), itself killed (0x448ed0, a tail jump). AI state 0: inits; 1: idles (a tail jump); 4: state 0;
 * 2: the sub pick; past 15 (test 41h jnz: NaN not): the AI reset (a tail jump); within 0.75 (test 41h jnz: NaN the far
 * test) unless in motion 7: off cooldown, on the ground, facing; else within 3.25 (.rdata 0x531418; test 5 jp: NaN none),
 * not in motion 7, off cooldown, on the ground, 9 in 100, facing — either: motion 7, sub 1 for 30..59, cooldown that +
 * 30..89 */
void enemy_ai38(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    if (a->unk_590) return;
    if ((*R->equip_flags & 0x100u) && a->spr.id != 7) {
        g_genemy_f_calls.sp38(a, 0x38, 0.0f, 0.0f, 0.0f, 0);          /* .rdata 0x537390.. */
        actor_kill((gobj *)a);
        return;
    }
    switch ((uint32_t)a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x23);
        return;
    case 1:
        ai_idle(a);
        return;
    case 2:
        break;
    case 4:
        a->ai.state = 0;
        return;
    default:
        return;
    }
    sub_pick(a);
    if (a->ai.unk_6bc > 15.0) {                                       /* .rdata 0x52bf50 */
        ai_reset(a);
        return;
    }
    if (0.75f > a->ai.unk_6bc && a->spr.id != 7) {                    /* .rdata 0x52dd54 */
        if (a->ai.unk_680 != 0 || a->on_ground != 1 || !facing(a)) return;
    } else {
        if (!(a->ai.unk_6bc < 3.25) || a->spr.id == 7 || a->ai.unk_680 != 0 || a->on_ground != 1) return;
        if (rnd() % 1000 >= 90 || !facing(a)) return;
    }
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    a->ai.unk_694 = rnd() % 30 + 30;
    const int32_t r = rnd() % 60;
    a->ai.unk_680 = (int32_t)((uint32_t)r + (uint32_t)a->ai.unk_694 + 30u);
}

/* FUN_004696d0 (thiscall; EAX junk): record 0x2a; t = gai.target or the player. Equipment flag bit 8 clear and not in
 * motion 7: kind 0x31 spawned at its point (0x453e80: level 0), itself killed (0x448ed0). In motion 7 (either flag) at
 * mark 1: the warp — from t's point raised to t's ground + random_range(1, 3) (a float), up to 30 rays (0x437aa0) along
 * (random × 20 − 10, −5 − random × 5, random × 20 − 10) (the draws z, y, x; each step a float) until one hits a triangle
 * of non-zero kind: placed there (0x44a590, the heading) and the motion run to mark 2 (0x405d30); then (always) placed at
 * its own point and run to mark 2 again. AI state 0: inits; 1: idles; 4: state 0; 2: the sub pick; past 15 (test 41h jnz:
 * NaN not): the AI reset; not in motion 7, off cooldown, on the ground, facing: motion 7, sub 1 and cooldown 120..179 */
void enemy_ai45(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    if (a->unk_590) return;
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    int warp;
    if (!(*R->equip_flags & 0x100u)) {
        if (a->spr.id != 7) {
            C->sp45(a, 0x31, 0.0f, 0.0f, 0.0f, 0);                    /* .rdata 0x537390.. */
            actor_kill((gobj *)a);
            return;
        }
        warp = 1;
    } else
        warp = a->spr.id == 7;
    if (warp && a->spr.mark == 1) {
        float from[3];
        memcpy(from, t->pos, 12);
        from[1] = xf32((long double)random_range(1.0f, 3.0f) + t->ground_y);   /* .rdata 0x531298 */
        gray ray;
        int i;
        for (i = 0; i < 30; i++) {
            const float zc = xf32(xf32((long double)random_f() * 20.0) - 10.0);   /* .rdata 0x52fbd8, 0x52eb30 */
            const float yc = xf32(-5.0 - (long double)xf32((long double)random_f() * 5.0));   /* 0x531538, 0x52ebe8 */
            float d[3];
            d[0] = xf32(xf32((long double)random_f() * 20.0) - 10.0);
            d[1] = yc;
            d[2] = zc;
            ray_init(&ray, from, d);
            if (ray_cast_a(&ray) && ray.kind != 0) break;
        }
        if (i < 30) {
            actor_place(a, ray.hit, a->heading);
            C->start45a(&a->spr, a, 2);
        }
        actor_place(a, a->pos, a->heading);
        C->start45b(&a->spr, a, 2);
    }
    switch ((uint32_t)a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x2a);
        return;
    case 1:
        ai_idle(a);
        return;
    case 2:
        break;
    case 4:
        a->ai.state = 0;
        return;
    default:
        return;
    }
    sub_pick(a);
    if (a->ai.unk_6bc > 15.0) {                                       /* .rdata 0x52bf50 */
        ai_reset(a);
        return;
    }
    if (a->spr.id == 7 || a->ai.unk_680 != 0 || a->on_ground != 1 || !facing(a)) return;
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    const int32_t r = rnd() % 60 + 120;
    a->ai.unk_694 = r;
    a->ai.unk_680 = r;
}

RETAIL_STATIC(0x531634, const int32_t, s_odds49, [3]) = { 0x5a, 0x96, 0xd2 };             /* .rdata 0x531634, by difficulty */
RETAIL_STATIC(0x531628, const int32_t, s_heal49, [3]) = { 100, 200, 300 };                /* .rdata 0x531628 */

/* 0x46b910's nearest: c's squared distance (dx, dy, dz floats; (dy² + dx²) + dz², a float) below best (fcomp test 41h
 * jnz: NaN not) — best and pick taken */
static void nearest(const gplayer *a, gplayer *c, float *best, gplayer **pick)
{
    const float dx = xf32((long double)c->pos[0] - a->pos[0]);
    const float dy = xf32((long double)c->pos[1] - a->pos[1]);
    const float dz = xf32((long double)c->pos[2] - a->pos[2]);
    const float s = xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz);
    if (*best > s) {
        *best = s;
        *pick = c;
    }
}

/* FUN_0046b910 (thiscall; EAX junk): record 0x2e, the healer. AI state 0: inits; 1: idles (a tail jump); 2: no sub:
 * beyond 8 (fld 8.0f test 5 jp: NaN the next test) aim 0, sub 0x400 for 1..30; within 6 (fld 6.0f test 41h jnz: NaN
 * none) 1 in 50 aim 3 (away), sub 0x400 for 30..89, else aim 0, sub 2 for 1. Past 15 (test 41h jnz: NaN not): the AI
 * reset (and on). Within 10 (test 41h jnz: NaN not), not in motion 7, off cooldown, on the ground, the difficulty's odds
 * in 1000 (90 / 150 / 210): the nearest wounded (the live actors in pool order: not kind 13, not itself, max HP above HP
 * (fcompp test 41h jnz) and HP at least 1 (fld1 fcom test 41h jp; NaN neither) within 20 (best 400)); with a difficulty
 * (> 0) and none, the nearest untinted (byte +0x105 0xff) — none at all: cooldown 30. Else the heal shot (0x4b1fd0 owned
 * by the one picked: 15 / 22 (the untinted), kind 0x11 / 0xb6 from its point along (cos, 0, sin) of the yaw, 0.05,
 * 0.0001, 0, 0, 1, 0x16, 3, 2, π/20, 1, 100 / 200 / 300 by difficulty (the untinted: 256), 50 (128), 0), motion 7, sub 1
 * for 80, cooldown 80..109 */
void enemy_ai49(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x2e);
        return;
    case 1:
        ai_idle(a);
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        if (8.0f < a->ai.unk_6bc) {                                   /* .rdata 0x52d628 */
            a->ai.aim = 0;
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 1;
        } else if (6.0f > a->ai.unk_6bc) {                            /* 0x53116c */
            if (rnd() % 1000 < 20) {
                a->ai.aim = 3;
                a->ai.unk_690 = 0x400;
                a->ai.unk_694 = rnd() % 60 + 30;
            } else {
                a->ai.aim = 0;
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 1;
            }
        }
    }
    if (a->ai.unk_6bc > 15.0) ai_reset(a);                            /* .rdata 0x52bf50 */
    if (!(10.0f > a->ai.unk_6bc)) return;                             /* 0x52ec60 */
    if (a->spr.id == 7 || a->ai.unk_680 != 0 || a->on_ground != 1) return;
    if (rnd() % 1000 >= s_odds49[*R->difficulty]) return;
    void *const *live = g_gobj.pool[GP_ACTOR].live;                   /* .data 0x559d40 */
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;                       /* .data 0x559d44 */
    float best = 400.0f;                                              /* .rdata 0x5313b4 */
    gplayer *pick = 0;
    int32_t b = 15;
    for (uint32_t i = 0; i < n; i++) {
        gplayer *c = live[i];
        if (c->kind == 13 || c == a) continue;
        if (!(c->stats.max_hp > c->stats.hp) || !(c->stats.hp >= 1.0f)) continue;
        nearest(a, c, &best, &pick);
    }
    if (*R->difficulty > 0 && !pick) {
        b = 22;
        for (uint32_t i = 0; i < n; i++) {
            gplayer *c = live[i];
            if (c->kind == 13 || c == a || ((const uint8_t *)&c->stats.unk_30)[1] != 0xff) continue;
            nearest(a, c, &best, &pick);
        }
    }
    if (!pick) {
        a->ai.unk_680 = 30;
        return;
    }
    int32_t f19 = s_heal49[*R->difficulty], f20 = 50, kind = 0x11;
    if (b == 22) {
        kind = 0xb6;
        f19 = 256;
        f20 = 128;
    }
    const float c = xf32(x87_fcos(a->yaw));
    const float s = xf32(x87_fsin(a->yaw));
    g_genemy_f_calls.xx49(pick, b, kind, a->pos[0], a->pos[1], a->pos[2], c, 0.0f, s, 0x1.99999ap-5f, 0x1.a36e2ep-14f, 0.0f,
                          0.0f, 1.0f, 0x16, 3, 2, 0x1.41b2f8p-3f, 1.0f, (float)f19, (float)f20, 0.0f);
                                           /* .rdata 0x5307f4, 0x5313d4, 0x5313d8 */
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 80;
    a->ai.unk_680 = rnd() % 30 + a->ai.unk_694;
}

/* FUN_004678b0 (thiscall; EAX junk): record 0x22 (state 37's). AI state 0: inits, the record's walk parameters; 1: idles;
 * 2: no sub — beyond 8 (fld 8.0f fcomp, test 5 jp: NaN not) aim 0, sub 0x400 for 1 + random % 30; else within 6 (test
 * 41h jnz: NaN not) 30 in 1000 aim 3, sub 0x400 for 30 + random % 60, the rest aim 0, sub 2 for 1. Beyond 15 (test 5 jp)
 * the AI reset; within 15 (fcompp test 5 jp; NaN neither), not in motion 7, off cooldown, 90 in 1000, facing within π/4:
 * motion 7, sub 2 for 40, aim 1, the spin's timer 40, the cooldown 120 + random % 60. Then (every state) while the timer
 * runs (down by one): the heading + mv.turn × 1.75 (.rdata 0x531458; a float), dir x, z its cos, sin; every 4th call
 * (timer's low 2 bits 0) sound 0xe0 at its point and a shot (0x4b1fd0: 1, kind 0x72 from its point along the yaw's
 * (cos, 0, sin), 0.15, −0.001, 0, 0, 1, 39, 9, 0, 0 × 5; .rdata 0x531440, 0x531450) */
void enemy_ai37(gplayer *a)
{
    const genemy_f_calls *C = &g_genemy_f_calls;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x22);
        break;
    case 1:
        ai_idle(a);
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            if (8.0f < a->ai.unk_6bc) {                                   /* .rdata 0x52d628 */
                a->ai.aim = 0;
                a->ai.unk_690 = 0x400;
                a->ai.unk_694 = rnd() % 30 + 1;
            } else if (6.0f > a->ai.unk_6bc) {                            /* .rdata 0x53116c */
                if (rnd() % 1000 < 30) {
                    a->ai.aim = 3;
                    a->ai.unk_690 = 0x400;
                    a->ai.unk_694 = rnd() % 60 + 30;
                } else {
                    a->ai.aim = 0;
                    a->ai.unk_690 = 2;
                    a->ai.unk_694 = 1;
                }
            }
        }
        if (a->ai.unk_6bc > 15.0) {                                       /* .rdata 0x52bf50 */
            ai_reset(a);
            break;
        }
        if (!(a->ai.unk_6bc < 15.0) || a->spr.id == 7 || a->ai.unk_680 != 0) break;
        if (rnd() % 1000 >= 90 || !facing(a)) break;
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_690 = 2;
        a->ai.unk_694 = 40;
        {
            const int32_t r = rnd() % 60;
            a->ai.aim = 1;
            a->ai.timer = 40;
            a->ai.unk_680 = r + 120;
        }
        break;
    default:
        break;
    }
    if (!a->ai.timer) return;
    const float h = xf32((long double)a->ai.mv.turn * 1.75 + a->heading);   /* var_c */
    a->ai.timer -= 1;
    a->heading = h;
    a->ai.dir[0] = xf32(x87_fcos(h));
    a->ai.dir[2] = xf32(x87_fsin(a->heading));
    if (a->ai.timer & 3) return;
    const float y = a->yaw;
    const float c = xf32(x87_fcos(y)), sn = xf32(x87_fsin(y));
    C->se37(0xe0, a->pos);
    C->xx37(a, 1, 0x72, a->pos[0], a->pos[1], a->pos[2], c, 0.0f, sn, 0x1.333334p-3f, -0x1.0624dep-10f, 0.0f, 0.0f, 1.0f, 39, 9, 0,
            0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
}

static const volatile double s_zero = 0.0;                          /* .rdata 0x52d028, added (gcc keeps retail's fadd) */

/* FUN_0046af10 (thiscall; EAX junk; a stack cookie): Kishcarin, record 0x2c (state 47's). Hit (touch bit 1): hits + 1
 * and, out of motions 7 / 8, random % 100 below 6 × hits (unsigned): the guard — hits6, hits 0, stance 6, motion 6, sub 2
 * for 60. Touch bit 2 (not hit) in motion 6: hits6 + 1, the sub's time + 5, random % 100 below 4 × hits6: out of it
 * (stance 0, motion 8, sub 1 for 28). AI state 0: inits, the record's walk parameters, yaw 3π/4 (.rdata 0x53155c), idle 2,
 * the boss fight on; 1: idles, yaw 3π/4. 2: no sub — the guard ended (stance 0, motion 301, the sub's time 11) or aim 2;
 * sub 2. Beyond 15 (test 41h jnz: NaN not) the AI reset; within 12.5 (.rdata 0x5312b8; test 5 jp: NaN not), off
 * cooldown, 50 in 1000, facing within π/4: motion 7, cooldown and wait 120, sub 1 for 90, frames 0. Then (every state) in
 * motion 7: at frame 60 effect 0xf2 1.5 ahead along the yaw and 1.5 down ((0, −π/2 − yaw, 0), scale 1, its water flag, 1,
 * its stats, 0, 2, 2, 0, −1); at frame 70 the shake (60 frames of 0.2, 0.2, 0.01) and the rocks: n by the HP left — above
 * 0.8, 0.7 … 0.1, 0 of the max (each max × k at the precision control, fcompp test 5 jp: NaN not) 4 … 12, else 3; each
 * from a point (random × 10 − 5, random × 10 + 15, random × 10 − 3; drawn z, y, x) whose ray (0, −100, 0) hits the meshes
 * (0x437aa0; else drawn again), a shot (0x4b1fd0: 17, kind 12, along (random × 0.02 − 0.01, −1, random × 0.02 − 0.01)
 * normalized (drawn z, x), speed random × (1/30 − 0) + 0 + 1/60, 0, 0.0040833335, 0, 1, 0, 0, 0, 0, 1, 13, 0, 0). Then the
 * boss bar */
void enemy_ai47(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    if (a->unk_590) return;
    if (a->touch & 2u) {
        a->ai.hits += 1;
        const int32_t m = a->spr.id;
        if (m != 7 && m != 8) {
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
    if (!(tc & 2u) && (tc & 4u) && a->spr.id == 6) {
        a->ai.hits6 += 1;
        a->ai.unk_694 += 5;
        const int32_t r = rnd() % 100;
        if ((uint32_t)r < (uint32_t)a->ai.hits6 * 4u) {
            a->ai.hits6 = 0;
            a->ai.stance = 0;
            chan_motion(&a->spr, 8, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 28;
        }
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x2c);
        a->yaw = 0x1.2d97c8p+1f;                                          /* .rdata 0x53155c */
        a->ai.idle = 2;
        *R->boss_on = 1;
        break;
    case 1:
        ai_idle(a);
        a->yaw = 0x1.2d97c8p+1f;
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            if (a->ai.stance == 6) {
                a->ai.stance = 0;
                chan_motion(&a->spr, 301, 0);
                a->ai.unk_694 = 11;
            } else
                a->ai.aim = 2;
            a->ai.unk_690 = 2;
        }
        if (a->ai.unk_6bc > 15.0) {                                       /* .rdata 0x52bf50 */
            ai_reset(a);
            break;
        }
        if (!(a->ai.unk_6bc < 12.5) || a->ai.unk_680 != 0) break;
        if (rnd() % 1000 >= 50 || !facing(a)) break;
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_680 = 120;
        a->ai.wait = 120;
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 90;
        a->ai.frames = 0;
        break;
    default:
        break;
    }
    if (a->spr.id == 7) {
        if (a->ai.frames == 60) {
            float at[3], rot[3], scale[3] = { 1.0f, 1.0f, 1.0f };           /* .rdata 0x537380 */
            memcpy(at, a->pos, 12);
            at[0] = xf32(x87_fcos(a->yaw) * 1.5 + at[0]);                   /* .rdata 0x52fde8 */
            at[2] = xf32(x87_fsin(a->yaw) * 1.5 + at[2]);
            at[1] = xf32((long double)at[1] - 1.5);
            rot[0] = 0.0f;
            rot[1] = xf32(-0x1.921fb6p+0 - (long double)a->yaw);            /* .rdata 0x52ff08 */
            rot[2] = 0.0f;
            C->fx47(0xf2, at, rot, scale, a->under, 1, &a->stats, 0.0f, 2.0f, 2, 0, -1);   /* 0x52eb18 */
        } else if (a->ai.frames == 70) {
            *R->shake_n = 60;
            R->shake_amp[0] = 0.2f;                                       /* .rdata 0x531350 */
            R->shake_amp[1] = 0.2f;
            R->shake_amp[2] = 0.01f;                                      /* 0x52fe50 */
            const long double hp = a->stats.hp, mx = a->stats.max_hp;
            uint32_t n = 3;
            if (mx * 0.8 < hp) n = 4;                                     /* .rdata 0x5315d8 … 0x5315a8 */
            else if (mx * 0.7 < hp) n = 5;
            else if (mx * 0.6 < hp) n = 6;
            else if (mx * 0.5 < hp) n = 7;
            else if (mx * 0.4 < hp) n = 8;
            else if (mx * 0.3 < hp) n = 9;
            else if (mx * 0.2 < hp) n = 10;
            else if (mx * 0.1 < hp) n = 11;
            else if (mx * s_zero < hp) n = 12;                            /* fmul st, st(2): the fldz */
            const float down[3] = { 0.0f, -100.0f, 0.0f };                 /* .rdata 0x5315a0 */
            const float spread = xf32(0x1.111112p-5 - (long double)s_zero);   /* .rdata 0x531598 − the fldz */
            do {
                float from[3];
                gray ray;
                do {
                    const float z = xf32(xf32((long double)random_f() * 10.0) - 3.0);   /* .rdata 0x52eb30, 0x52ddc0 */
                    const float y = xf32(xf32((long double)random_f() * 10.0) + 15.0);  /* 0x52bf50 */
                    const float x = xf32(xf32((long double)random_f() * 10.0) - 5.0);   /* 0x52ebe8 */
                    from[0] = x;
                    from[1] = y;
                    from[2] = z;
                    ray_init(&ray, from, down);
                } while (!ray_cast_a(&ray));
                const float sp = xf32(xf32(xf32((long double)random_f() * spread) + (long double)s_zero) + 0x1.111112p-6);   /* 0x531590 */
                float v[3];
                v[2] = xf32(xf32((long double)random_f() * 0x1.47ae14p-6) - 0x1.47ae14p-7);   /* .rdata 0x52ff80, 0x531588 */
                v[0] = xf32(xf32((long double)random_f() * 0x1.47ae14p-6) - 0x1.47ae14p-7);
                v[1] = -1.0f;                                             /* 0x52f828 */
                (void)vec3_normalize(v, v);
                C->xx47(a, 17, 12, from[0], from[1], from[2], v[0], v[1], v[2], sp, 0.0f, 0x1.0b9af8p-8f, 0.0f, 1.0f, 0, 0, 0, 0.0f,
                        1.0f, 13.0f, 0.0f, 0.0f);                         /* 0x53157c, 0x531580 */
            } while (--n);
        }
    }
    boss_bar(a);
}

/* the shake (gvisit: 0x579978 frames, 0x579960 [3] the amplitude) */
static void shake46(int32_t n, float amp, float z)
{
    const genemy_f_refs *R = &g_genemy_f;
    *R->shake_n = n;
    R->shake_amp[0] = amp;
    R->shake_amp[1] = amp;
    R->shake_amp[2] = z;
}

/* FUN_00469bb0 (thiscall; EAX junk; an SEH frame for its function statics, a stack cookie): Majunun, record 0x2b (state
 * 46's). AI state 0: inits, the record's walk and hover parameters, unk_46f (no gravity), the boss fight on; 1: idles.
 * 2: no sub — 0x400 for 30..59, 7 in 100 beyond 5 (test 5 jp: NaN not) sub 2 for 30..59. Beyond 40 (.rdata 0x52ddbc; test
 * 5 jp) the AI reset (and on). The attacks, each off cooldown (unk_680 0) with no attack running (timer2 0), in order:
 * within 40 (test 41h jnz: NaN not) 5 in 1000: attack 0 (the quakes) for 180, sub 2; within 6.5 (qword 0x531460, test 5
 * jp) 5 in 1000: attack 1 (sub 0x400) for 400 — sound 0xe3, effect 0xf0 at its point turned (0, −π/2 − yaw, 0) drawn by
 * its matrix (fx +0x160, attach 1); within 40, 23 in 1000, facing (π/4): attack 2 (the spin) for 40, cooldown and sub 2
 * for 60, aim 1. With the difficulty (0x579c2c) above 0: within 40, 7 in 1000, facing: attack 3 (the ring) for 200, sub
 * 2 — effects 0xaf (scale 1) attached at (0, −0.125, −0.15) turned 0, ±20°, ±40° (.rdata 0x53156c …), above 1 also π,
 * 3π/4, 5π/4; within 40, 10 in 1000, facing: attack 4 (the hover) for 100, sub 0x800 — the speed 0.089 (above 1: 0.099),
 * mv.turn × 1.275 (qword 0x531548), the hover 5 / 0.1 / 0.1, effect 0xb2 (the static scale 0.4) attached at (0, −0.1, 0.7)
 * turned π, +0x190 80. Every state: an attack's timer2 down by one (t its new value) — 0: every 30 (t % 30 == 29) sound
 * 0x77, the beams (0x4a96e0: 1 / 2 / 3 / 5 by the HP above 0.75 / 0.5 / 0.25 of the max, fcompp test 5 jp: NaN the
 * last), rumble 1, a shake (8, 0.075, 0.005); 1: at 340 sound 0xe4 and sub 2; 340 ≥ t ≥ 120 every 30: rumble 3, sound
 * 0xe4, a shake (25, 0.1, 0.005); 2: the heading + mv.turn × 1.75 (a float), dir x, z its cos, sin; every 3rd sound 0xdf
 * and a shot (0x4b1fd0: 1, kind 0xfd along the yaw's (cos, 0, sin), 0.15, −0.001, 0, 0, 1, 38, 9, 0, 0 × 5) and a light
 * GoXx at its point (sub 20, the keys .data 0x567e30 set once); 3: at 80 rumble 3, sub 1, sounds 0xb5 0xb6, a shake (8,
 * 0.15, 0.01), the blur 1 at −0.1; 4: every 6th a shot (17, kind 0x51 along (0, −1, 0) normalized, 0.2, 0, 0.016333334,
 * 0, 1, 0, 0, 0, 0, 2, 0, 0, 0), at 10 the record's walk and hover again, every 30 sound 0xda. Then the boss bar */
void enemy_ai46(gplayer *a)
{
    const genemy_f_refs *R = &g_genemy_f;
    const genemy_f_calls *C = &g_genemy_f_calls;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x2b);
        ai_hover_params(a, 0x2b);
        a->unk_46f = 1;
        *R->boss_on = 1;
        break;
    case 1:
        ai_idle(a);
        break;
    case 2: {
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 30;
            if (rnd() % 100 < 7 && 5.0f < a->ai.unk_6bc) {                 /* .rdata 0x5312dc */
                a->ai.unk_690 = 2;
                a->ai.unk_694 = rnd() % 30 + 30;
            }
        }
        if (40.0f < a->ai.unk_6bc) ai_reset(a);                           /* .rdata 0x52ddbc */
        if (40.0f > a->ai.unk_6bc && rnd() % 1000 < 5 && a->ai.unk_680 == 0 && a->ai.timer2 == 0) {
            a->ai.timer = 0;
            a->ai.timer2 = 180;
            a->ai.unk_680 = 180;
            a->ai.unk_694 = 180;
            a->ai.unk_690 = 2;
        }
        if (a->ai.unk_6bc < 6.5 && rnd() % 1000 < 5 && a->ai.unk_680 == 0 && a->ai.timer2 == 0) {   /* qword 0x531460 */
            a->ai.unk_690 = 0x400;
            a->ai.timer = 1;
            a->ai.timer2 = 400;
            a->ai.unk_680 = 400;
            a->ai.unk_694 = 400;
            float rot[3], scale[3];
            const float ry = xf32(-0x1.921fb6p+0 - (long double)a->yaw);  /* qword 0x52ff08, fsubr */
            rot[0] = 0.0f;
            rot[1] = ry;
            rot[2] = 0.0f;
            gs_play_at(0xe3, a->pos);
            scale[0] = 1.0f;                                              /* .rdata 0x537380.. */
            scale[1] = 1.0f;
            scale[2] = 1.0f;
            void *fx = C->fx46a(0xf0, a->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
            if (fx) {
                const void *m = a->rot;
                memcpy((uint8_t *)fx + 0x160, &m, sizeof m);
                ((geffect *)fx)->attach = 1;
            }
        }
        if (40.0f > a->ai.unk_6bc && rnd() % 1000 < 23 && a->ai.unk_680 == 0 && a->ai.timer2 == 0 && facing(a)) {
            a->ai.timer = 2;
            a->ai.timer2 = 40;
            a->ai.unk_694 = 60;
            a->ai.unk_680 = 60;
            a->ai.unk_690 = 2;
            a->ai.aim = 1;
        }
        if (*R->difficulty <= 0) break;
        if (40.0f > a->ai.unk_6bc && rnd() % 1000 < 7 && a->ai.unk_680 == 0 && a->ai.timer2 == 0 && facing(a)) {
            static const float ring[8] = { 0.0f, 0x1.657184p-2f, -0x1.657184p-2f, 0x1.657184p-1f, -0x1.657184p-1f,   /* .rdata 0x53156c
                                                                                                * 0x531568 0x531564 0x531560 */
                                           0x1.921fb6p+1f, 0x1.2d97c8p+1f, 0x1.f6a7a2p+1f };   /* 0x5312b4 0x53155c 0x531558 */
            float scale[3];
            scale[0] = 1.0f;                                              /* fld1, fst × 3 */
            a->ai.timer2 = 200;
            scale[1] = 1.0f;
            a->ai.unk_694 = 200;
            scale[2] = 1.0f;
            a->ai.unk_680 = 200;
            a->ai.timer = 3;
            a->ai.unk_690 = 2;
            const int n = *R->difficulty > 1 ? 8 : 5;
            for (int i = 0; i < n; i++) {
                float pos[3] = { 0.0f, 0.0f, 0.0f }, rot[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390.. */
                void *fx = C->fx46b[i](0xaf, pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
                if (!fx) continue;
                float at[3], r[3];
                at[0] = 0.0f;
                at[1] = -0.125f;                                          /* .rdata 0x531574 */
                at[2] = -0x1.333334p-3f;                                  /* 0x531570: −0.15f */
                r[0] = 0.0f;
                r[1] = ring[i];
                r[2] = 0.0f;
                fx_attach(fx, a->rot, at, r, scale, 1);
                ((uint8_t *)fx)[0x1cc] = 1;
            }
        }
        if (40.0f > a->ai.unk_6bc && rnd() % 1000 < 10 && a->ai.unk_680 == 0 && a->ai.timer2 == 0 && facing(a)) {
            a->ai.mv.base = 0x1.6c8b44p-4f;                               /* .rdata 0x531554: 0.089f */
            a->ai.timer = 4;
            a->ai.timer2 = 100;
            a->ai.unk_694 = 100;
            a->ai.unk_680 = 100;
            a->ai.unk_690 = 0x800;
            if (*R->difficulty > 1) a->ai.mv.base = 0x1.958106p-4f;      /* 0x531550: 0.099f */
            a->ai.mv.turn = xf32((long double)a->ai.mv.turn * 0x1.466666p+0);   /* qword 0x531548 */
            a->ai.hv.off = 5.0f;                                          /* 0x5312dc */
            a->ai.hv.rise = 0x1.99999ap-4f;                               /* 0x530fa0: 0.1f */
            a->ai.hv.fall = 0x1.99999ap-4f;
            if (!(*R->fx46_once & 1u)) {
                *R->fx46_once |= 1u;
                R->fx46_scale[0] = 0x1.99999ap-2f;                        /* .rdata 0x530f90: 0.4f */
                R->fx46_scale[1] = 0x1.99999ap-2f;
                R->fx46_scale[2] = 0x1.99999ap-2f;
            }
            float pos[3] = { 0.0f, 0.0f, 0.0f }, rot[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390.. */
            void *fx = C->fx46c(0xb2, pos, rot, R->fx46_scale, a->under, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
            if (fx) {
                float at[3], r[3];
                at[0] = 0.0f;
                at[1] = -0x1.99999ap-4f;                                  /* .rdata 0x5314e8: −0.1f */
                at[2] = 0x1.666666p-1f;                                   /* 0x52fe6c: 0.7f */
                r[0] = 0.0f;
                r[1] = 0x1.921fb6p+1f;                                    /* 0x5312b4: (float)π */
                r[2] = 0.0f;
                fx_attach(fx, a->rot, at, r, R->fx46_scale, 1);
                ((uint8_t *)fx)[0x1cc] = 1;
                const uint32_t v = 80;
                memcpy((uint8_t *)fx + 0x190, &v, 4);
            }
        }
        break;
    }
    default:
        break;
    }
    if (a->ai.timer2) {
        const int32_t k = a->ai.timer;
        const uint32_t t = (uint32_t)--a->ai.timer2;
        switch (k) {
        case 0:
            if (t % 30u != 29u) break;
            gs_play_at(0x77, a->pos);
            {
                const long double hp = a->stats.hp, mx = a->stats.max_hp;
                uint32_t n;
                if (mx * 0.75 < hp) n = 1;                                /* qword 0x52f928 */
                else if (mx * 0.5 < hp) n = 2;                            /* 0x52dab8 */
                else if (mx * 0.25 < hp) n = 3;                           /* 0x52ec78 */
                else n = 5;
                C->beams46(n, a, 0.0f);
            }
            pad_cue(1);
            shake46(8, 0x1.333334p-4f, 0x1.47ae14p-8f);                   /* .rdata 0x531540 0.075f, 0x5310bc 0.005f */
            break;
        case 1:
            if (t == 340) {
                gs_play_at(0xe4, a->pos);
                a->ai.unk_690 = 2;
            }
            {
                const uint32_t u = (uint32_t)a->ai.timer2;
                if (u > 340u || u < 120u || u % 30u) break;
            }
            pad_cue(3);
            gs_play_at(0xe4, a->pos);
            shake46(25, 0x1.99999ap-4f, 0x1.47ae14p-8f);                  /* .rdata 0x530fa0 0.1f */
            break;
        case 2: {
            const float h = xf32((long double)a->ai.mv.turn * 1.75 + a->heading);   /* qword 0x531458; var_11C */
            a->heading = h;
            a->ai.dir[0] = xf32(x87_fcos(h));
            a->ai.dir[2] = xf32(x87_fsin(a->heading));
            if ((uint32_t)a->ai.timer2 % 3u) break;
            float v[3];
            v[0] = xf32(x87_fcos(a->yaw));
            v[1] = 0.0f;
            v[2] = xf32(x87_fsin(a->yaw));
            gs_play_at(0xdf, a->pos);
            C->xx46a(a, 1, 0xfd, a->pos[0], a->pos[1], a->pos[2], v[0], v[1], v[2], 0x1.333334p-3f, -0x1.0624dep-10f, 0.0f, 0.0f, 1.0f,
                     38, 9, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);             /* .rdata 0x531440, 0x531450 */
            void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);          /* 0x403680 */
            gxx *x = slot ? xx_new(slot) : 0;                             /* 0x4a12e0 (retail's catch cannot run) */
            if (!x) break;
            if (!(*R->fx46_once & 2u)) {
                *R->fx46_once |= 2u;
                gxx_lightrec *r = R->light46;
                r->a[0] = 1.25f;                                          /* .rdata 0x531084 */
                r->dur[0] = 3;
                r->a[1] = 2.25f;                                          /* 0x531318 */
                r->dur[1] = 3;
                r->b[1] = 2.25f;
                r->light = 1;
                r->loop = 0;
                r->a[2] = 1.25f;
                r->b[0] = 1.25f;
                r->b[2] = 1.25f;
            }
            memcpy(x->pos, a->pos, 12);
            xx_light_init(x, R->light46);
            break;
        }
        case 3:
            if (t != 80) break;
            pad_cue(3);
            a->ai.unk_690 = 1;
            gs_play_at(0xb5, a->pos);
            gs_play_at(0xb6, a->pos);
            shake46(8, 0x1.333334p-3f, 0x1.47ae14p-7f);                   /* .rdata 0x531440 0.15f, 0x52fe50 0.01f */
            *R->blur = 1.0f;
            *R->blur_rate = -0x1.99999ap-4f;                              /* 0x5314e8: −0.1f */
            break;
        case 4:
            if (t % 6u == 0) {
                float v[3];
                v[0] = 0.0f;
                v[1] = -1.0f;                                             /* .rdata 0x52f828 */
                v[2] = 0.0f;
                (void)vec3_normalize(v, v);
                C->xx46b(a, 17, 0x51, a->pos[0], a->pos[1], a->pos[2], v[0], v[1], v[2], 0x1.99999ap-3f, 0.0f, 0x1.0b9af8p-6f, 0.0f,
                         1.0f, 0, 0, 0, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f);    /* 0x531350 0.2f, 0x5314a8, 0x52eb18 */
            }
            if (a->ai.timer2 == 10) {
                ai_move_params(a, 0x2b);
                ai_hover_params(a, 0x2b);
            }
            if ((uint32_t)a->ai.timer2 % 30u == 0) gs_play_at(0xda, a->pos);
            break;
        default:
            break;
        }
    }
    boss_bar(a);
}
