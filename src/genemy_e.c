/* genemy_e.c — per-enemy AI routines of GoActor, group E. See genemy_e.h. x87: each retail `fstp dword` forced (xf32),
 * the rest kept in long double as retail keeps it in st; compares as retail orders them (each one's NaN case noted).
 * Retail's fsin / fcos wrappers FUN_00455cc0 / FUN_00455cd0 (stdcall, retn 4: fld the float, fsin / fcos) are inlined as
 * x87_fsin / x87_fcos (gmath.h). The random draws (random_u15, `cdq; idiv`: signed remainders) in retail's order and
 * count. 0x455d20, 0x455f70, 0x45beb0, 0x45c560, 0x45cc60 and 0x45ee60 carry an SEH frame (a function static's init;
 * 0x45c560's GoXx allocation) and a stack cookie: nothing observable outside their frames. */
#include "genemy_e.h"
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gcast.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmath.h"
#include "gobj.h"
#include "rgoxx.h"
#include "rview.h"
#include <string.h>

static uint32_t s_fx33_once, s_fx48_once, s_fx65_once, s_fx66_once, s_fx67_once, s_fx4_once;
static float s_fx33_scale[3], s_fx48_at[3], s_fx65_scale[3], s_fx66_scale[3], s_fx67_scale[3], s_fx4_scale[3];
static const int32_t s_formation, s_sword, s_item81;
genemy_e_refs g_genemy_e = { &s_fx33_once, s_fx33_scale, &s_fx48_once, s_fx48_at, &s_fx65_once, s_fx65_scale, &s_fx66_once,
                             s_fx66_scale, &s_fx67_once, s_fx67_scale, &s_fx4_once, s_fx4_scale, &s_formation, &s_sword,
                             &s_item81 };

/* PORT-DEBT(enemy-e-calls, stub, 0x429a20): the effects (0x429a20), the sounds (0x4432f0, 0x4432a0), the blood
 * (0x4aaa60), the actor spawn (0x453e80), GoXx's construction and setup (0x4a12e0, 0x4ae9d0) and the projectiles
 * (0x4b1fd0) are not ported — the port's own build spawns and plays nothing */
static void *no_fx(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                   float h, float i, int32_t j, int32_t k, int32_t l) { return 0; }
static void no_se(int32_t id, const float *at) {}
static void no_se2(int32_t id, int32_t b) {}
static uint8_t no_blood(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                        int32_t a9, int32_t a10) { return 0; }
static gplayer *no_spawn(gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t level) { return 0; }
static void *no_xxnew(void *o) { return o; }
static void *no_xxset(void *xx, const gee_xspec *s) { return 0; }
static void *no_xx(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                   float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18,
                   float f19, float f20, float f21, float f22) { return 0; }
genemy_e_calls g_genemy_e_calls = { no_se, no_fx, no_blood, no_se, no_fx, no_se2, no_fx, no_fx, no_fx, no_se, no_fx, no_fx,
                                    no_xxnew, no_xxset, no_se, no_fx, no_fx, no_se, no_xx, no_fx, no_fx, no_se2, no_fx,
                                    no_spawn, no_spawn, no_spawn, no_spawn, no_spawn, no_spawn, enemy_stats, enemy_stats,
                                    enemy_stats };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */
#define PI8 0x1.921fb6p-2                 /* .rdata 0x52c098: (double)(float)(π/8) */
#define PI12F 0x1.0c1524p-2f              /* .rdata 0x531358: (float)(π/12), compared as a dword */
#define NHALFPI (-0x1.921fb6p+0)          /* .rdata 0x52ff08: (double)(float)(−π/2) */
#define TWOPIF 0x1.921fb6p+2f             /* .rdata 0x5310e8: (float)2π */
#define M03 (-0x1.333334p-2)              /* .rdata 0x5313c0: (double)(−0.3f) */

static inline int32_t rnd(void) { return (int32_t)random_u15(); }
static inline int32_t fbits(float x) { int32_t b; memcpy(&b, &x, 4); return b; }
static inline void fx_set_ptr(void *fx, uint32_t off, const void *p) { memcpy((uint8_t *)fx + off, &p, sizeof p); }

/* |the heading's turn to the target| (0x4e5b90 = ang_delta(heading, atan2(vec z, vec x) as a float)), a float — inlined
 * in each routine (the frame's spills round nothing more) */
static float aim_err(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, t)));
}

/* the hover's height jittered: + (random % 50) / 100 (signed, so always 0: fild, fadd — a −0 offset becomes +0) */
static void hover_jitter(gplayer *a)
{
    a->ai.hv.off = xf32((long double)(rnd() % 50 / 100) + a->ai.hv.off);
}

/* the kind record's dword at `ofs` of the kinds' table (0x578bf0: 128-byte records) */
static int32_t kind_dword(uint32_t ofs)
{
    int32_t v;
    memcpy(&v, *g_gobj.actor_kinds + ofs, 4);
    return v;
}

static const gplayer *target_of(const gplayer *a) { return a->ai.target ? a->ai.target : *g_gai.player; }

/* FUN_00455d20 (thiscall; EAX junk): record 0x1e, a bomb. Every call spr.unk_bc 1, unk_ba 1, can_jump 0. AI state 0:
 * inits; 1: idles, the fuse (timer) by difficulty (.rdata 0x5312cc: 200, 175, 150); 2: no sub: 0x800 for 1. Past 15 (test
 * 41h jnz: NaN not): the AI reset (and on). The fuse runs down by one a call; out: the sound 0xb0 at its point, the static
 * scale (2.3 each, set once), the blast 0xaa (pos, rot 0; that scale; under, 1, its stats, 0, 1, 2, 0, −1), the blood
 * (0x4aaa60: 3, 0xff101010, 2, 0x18, 1.3, 1.9, pos, 1.3, 0, 0), motion 5, killed */
void enemy_ai33(gplayer *a)
{
    static const uint8_t fuse[4] = { 200, 175, 150, 0 };              /* .rdata 0x5312cc by pstate.difficulty (0..2) */
    const genemy_e_refs *R = &g_genemy_e;
    if (a->unk_590) return;
    a->spr.unk_bc = 1;
    a->spr.unk_ba = 1;
    a->spr.can_jump = 0;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x1e);
        return;
    case 1:
        ai_idle(a);
        a->ai.timer = fuse[*g_genemy_c.difficulty];
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        a->ai.unk_690 = 0x800;
        a->ai.unk_694 = 1;
    }
    if (a->ai.unk_6bc > 15.0) ai_reset(a);                            /* .rdata 0x52bf50 */
    if (a->ai.timer != 0) {
        a->ai.timer = (int32_t)((uint32_t)a->ai.timer - 1u);
        return;
    }
    g_genemy_e_calls.se33(0xb0, a->pos);
    if (!(*R->fx33_once & 1u)) {
        *R->fx33_once |= 1u;
        R->fx33_scale[0] = 0x1.266666p+1f;                            /* .rdata 0x5312d4: 2.3f */
        R->fx33_scale[1] = 0x1.266666p+1f;
        R->fx33_scale[2] = 0x1.266666p+1f;
    }
    float rot[3];
    rot[0] = 0.0f;                                                    /* .rdata 0x537390.. */
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    g_genemy_e_calls.fx33(0xaa, a->pos, rot, R->fx33_scale, a->under, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
    g_genemy_e_calls.blood33(3, 0xff101010u, 2, 0x18, 0x1.4cccccp+0f, 0x1.e66666p+0f, a->pos, 0x1.4cccccp+0f, 0, 0);
                                                                      /* .rdata 0x52f81c: 1.3f, 0x5312d0: 1.9f */
    chan_motion(&a->spr, 5, 0);
    actor_kill((gobj *)a);
}

/* FUN_00455f70 (thiscall; EAX junk): record 0x2d, a spinner. AI state 0: inits; 1: idles; 2: no sub — the heading
 * turned by mv.turn × (double)0.4f (.rdata 0x52fee0; a float), dir x, z its cos, sin; sub 1 for 1. Past 15 (fcom st(1)
 * test 5 jp: NaN the next test): off cooldown, the AI reset. Within 15 (fcompp test 5 jp: NaN none), not in motion 7,
 * off cooldown: the sound 0xdb at its point, cooldown 30, the effect 0xae (pos, rot 0, −π/2 − yaw, 0; scale 1; under, 1,
 * its stats, 0, 1, 0, 0, −1) — given: placed on the actor's matrix (at the static (0, 0.65, 0), set once; rot 0; scale 1;
 * attach 1) */
void enemy_ai48(gplayer *a)
{
    const genemy_e_refs *R = &g_genemy_e;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x2d);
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
        const float h = xf32((long double)a->ai.mv.turn * 0x1.99999ap-2 + a->heading);   /* var_40 */
        a->heading = h;
        a->ai.dir[0] = xf32(x87_fcos(h));
        a->ai.dir[2] = xf32(x87_fsin(a->heading));
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 1;
    }
    if (15.0 < a->ai.unk_6bc) {                                       /* .rdata 0x52bf50 */
        if (a->ai.unk_680 == 0) ai_reset(a);
        return;
    }
    if (!(a->ai.unk_6bc < 15.0)) return;
    if (a->spr.id == 7 || a->ai.unk_680 != 0) return;
    g_genemy_e_calls.se48(0xdb, a->pos);
    a->ai.unk_680 = 30;
    const float yr = xf32(NHALFPI - (long double)a->yaw);
    float rot[3], scale[3];
    rot[0] = 0.0f;
    rot[1] = yr;
    rot[2] = 0.0f;
    scale[0] = 1.0f;                                                  /* .rdata 0x537380.. */
    scale[1] = 1.0f;
    scale[2] = 1.0f;
    geffect *fx = g_genemy_e_calls.fx48(0xae, a->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    if (!fx) return;
    if (!(*R->fx48_once & 1u)) {
        *R->fx48_once |= 1u;
        R->fx48_at[0] = 0.0f;
        R->fx48_at[1] = 0x1.4ccccc0p-1f;                              /* .rdata 0x52f824: 0.65f */
        R->fx48_at[2] = 0.0f;
    }
    float s1[3], r0[3];
    s1[0] = s1[1] = s1[2] = 1.0f;                                     /* .rdata 0x537380.. */
    r0[0] = r0[1] = r0[2] = 0.0f;                                     /* 0x537390.. */
    fx_attach(fx, a->rot, R->fx48_at, r0, s1, 1);
}

/* FUN_0045ee60 (thiscall; EAX junk): record 1, a hopper. On the ground with its motion's cue (spr.cue): the cue
 * cleared, the effect 0x17 at (x + cos yaw × (double)0.6f, ground_y + (double)0.2f, z + sin yaw × 0.6) (each a float;
 * .rdata 0x5311d0, 0x52feb8; rot 0; the static scale 1.5 each, set once; under, 1, its stats, 0, 1, 0, 0, −1). AI state 0:
 * inits; 1: idles; 2: no sub — on the ground: 1 in 2 with no wait, within 10 (fld 10.0f test 41h jnz: NaN not), off
 * cooldown: aim 0, sub 0x20 for 55, wait 61, motion 7, cooldown 50..59; else 3 in 5 with no wait: aim 1 (4 in 5: 0), a
 * random heading (0x446eb0 of random % 360), sub 0x800 for 50, wait 56, motion 3; else (or airborne) sub 2 for 6..35,
 * wait 0, motion 2. Past 15 (test 41h jnz: NaN not): the AI reset */
void enemy_ai4(gplayer *a)
{
    const genemy_e_refs *R = &g_genemy_e;
    if (a->unk_590) return;
    if (a->on_ground != 0 && a->spr.cue != 0) {
        float p[3];                                                   /* var_24 */
        p[0] = xf32(a->pos[0]);
        a->spr.cue = 0;
        p[2] = xf32(a->pos[2]);
        p[1] = xf32((long double)a->ground_y + 0x1.99999ap-3);
        p[0] = xf32(x87_fcos(a->yaw) * 0x1.333334p-1 + p[0]);
        p[2] = xf32(x87_fsin(a->yaw) * 0x1.333334p-1 + p[2]);
        if (!(*R->fx4_once & 1u)) {
            *R->fx4_once |= 1u;
            R->fx4_scale[0] = 1.5f;                                   /* .rdata 0x52c0b8 */
            R->fx4_scale[1] = 1.5f;
            R->fx4_scale[2] = 1.5f;
        }
        float rot[3];
        rot[0] = rot[1] = rot[2] = 0.0f;                              /* .rdata 0x537390.. */
        g_genemy_e_calls.fx4(0x17, p, rot, R->fx4_scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 1);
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
        if (a->on_ground != 0) {
            if (rnd() % 2 != 0 && a->ai.wait == 0 && 10.0f > a->ai.unk_6bc && a->ai.unk_680 == 0) {   /* .rdata 0x52ec60 */
                a->ai.aim = 0;
                a->ai.unk_690 = 0x20;
                a->ai.unk_694 = 55;
                a->ai.wait = 61;
                chan_motion(&a->spr, 7, 0);
                a->ai.unk_680 = rnd() % 10 + 50;
                goto check;
            }
            if (rnd() % 50 < 30 && a->ai.wait == 0) {
                a->ai.aim = 1;
                if (rnd() % 5 != 0) a->ai.aim = 0;
                a->heading = ang_from_deg(rnd() % 360);
                a->ai.unk_690 = 0x800;
                a->ai.unk_694 = 50;
                a->ai.wait = 56;
                chan_motion(&a->spr, 3, 0);
                goto check;
            }
        }
        a->ai.unk_690 = 2;
        const int32_t r = rnd() % 30;
        a->ai.wait = 0;
        a->ai.unk_694 = r + 6;
        chan_motion(&a->spr, 2, 0);
    }
check:
    if (a->ai.unk_6bc > 15.0) ai_reset(a);                            /* .rdata 0x52bf50 */
}

/* the thieves' routine (0x45fa20 / 0x45b670, byte-alike but the purse — gold 0x579a90 / Emel 0x579c74 —, the take's
 * field — gai.gold / gai.emel, what its death pays back —, its counter's add, the effect and the record): t =
 * gai.target or the player. Touched (touch bit 5):
 * the sound (4, 0x400), a quarter of the purse taken (fild, × .rdata 0x52ec78, fistp qword: chop; its low dword kept),
 * AI state 2 phase 5, sub −1, hover off 20, rise 0.01, the effect (at t; rot 0; scale 1; under, 1, its stats, 0, 1, 0, 0,
 * −1), motion 300. State 0: inits, walk and hover records, unk_46f 1, off 20, state 1. 1: idles; every 16th tick t in
 * sight (0x4541c0: 400, 2π, 20): off 4, state 2, fall 0.05, phase 0. 2, by phase (sub −1 in 0, 2, 3, 5) — 0: every 16th
 * tick the chase (0x454310), aim 0, hover, turn to dir; its height over the ground (pos y − ground_y in st) below 5 (fld
 * 5.0 fcomp st(1) test 41h jnz: NaN the next test): the hover record, phase 1, sub 0; else below 7.5 (test 5 jp: NaN not)
 * fall 0.04. 1: no sub — the hover record jittered, 3 in 5 with no wait: sub 0x20 for n = 10..39, wait n + 1, else 0x20
 * for 10..39 (unk_46f 1 each); then beyond 4.5 and within 7.5 (both test 5 jp: NaN not), off at least 5 (fld 5.0f fcomp
 * test 41h jp: NaN not), off cooldown, facing within π/4: unk_46f 1, phase 2, off 6.5, fall 0.165, sub's time 0, rise
 * 0.05. 2: aim 2, turn, hover, stop (wait 0); its height above 6.4 (test 41h jnz: NaN not): phase 3, off 1.65, cooldown
 * 40. 3: aim 2, turn, hover, walk (0, 0); within 3.5 (test 5 jp: NaN not), not in motion 7, facing within π/4: motion 7;
 * off cooldown: phase 1, sub 0, cooldown 120, wait 30..59. 5: the flight off — hover, turn away from vec, walk (0, 1);
 * rise by its height (beyond 9.5 / 7.5 / 5.5: 0.12 / 0.07 / 0.045, above 3.5: 0.025; NaN none); its height beyond off −
 * 1 (fcompp test 5 jp: NaN not): killed */
static void thief(gplayer *a, const int32_t *purse, int32_t *taken, uint8_t (*take)(int32_t), int32_t fx_id, int32_t rec,
                  gee_se2_fn *se, gee_fx_fn *fx)
{
    if (a->unk_590) return;
    const gplayer *t = target_of(a);
    if (a->touch & 0x20u) {
        se(4, 0x400);
        const int32_t n = (int32_t)(int64_t)((long double)*purse * 0.25);
        *taken = n;
        take((int32_t)(0u - (uint32_t)n));
        a->ai.state = 2;
        a->ai.unk_690 = -1;
        a->ai.phase = 5;
        a->ai.hv.off = 20.0f;                                         /* .rdata 0x52eccc */
        a->ai.hv.rise = 0x1.47ae14p-7f;                               /* 0x52fe50: 0.01f */
        float scale[3], rot[3];
        scale[0] = scale[1] = scale[2] = 1.0f;                        /* .rdata 0x537380.. */
        rot[0] = rot[1] = rot[2] = 0.0f;                              /* 0x537390.. */
        fx(fx_id, t->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
        chan_motion(&a->spr, 300, 0);
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, rec);
        ai_hover_params(a, rec);
        a->unk_46f = 1;
        a->ai.hv.off = 20.0f;
        a->ai.state = 1;
        return;
    case 1:
        ai_idle(a);
        if (a->ai.tick & 0xfu) return;
        if (!ai_sees(a, target_of(a), 400.0f, TWOPIF, 20.0f)) return;   /* .rdata 0x5313b4, 0x5310e8, 0x52eccc */
        a->ai.hv.off = 4.0f;                                          /* 0x52fbc8 */
        a->ai.state = 2;
        a->ai.hv.fall = 0x1.99999ap-5f;                               /* 0x5307f4: 0.05f */
        a->ai.phase = 0;
        return;
    case 2:
        break;
    default:
        return;
    }
    switch ((uint32_t)a->ai.phase) {                                  /* the table 0x45fb99 (above 5: none) */
    case 0: {
        a->ai.unk_690 = -1;
        if (!(a->ai.tick & 0xfu)) ai_chase(a, target_of(a), fbits(400.0f), fbits(TWOPIF), fbits(20.0f));
        ai_aim(a, 0);
        ai_hover(a, a->ai.unk_6a0);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        const long double d = (long double)a->pos[1] - a->ground_y;
        if (5.0 > d) {                                                /* .rdata 0x52ebe8 */
            ai_hover_params(a, rec);
            a->ai.phase += 1;
            a->ai.unk_690 = 0;
            return;
        }
        if (d < 7.5) a->ai.hv.fall = 0x1.47ae14p-5f;                  /* 0x5312e0; 0x5313b0: 0.04f */
        return;
    }
    case 1:
        if (a->ai.unk_690 == 0) {
            ai_hover_params(a, rec);
            hover_jitter(a);
            if (rnd() % 50 < 30 && a->ai.wait == 0) {
                a->unk_46f = 1;
                a->ai.unk_690 = 0x20;
                const int32_t n = rnd() % 30 + 10;
                a->ai.unk_694 = n;
                a->ai.wait = n + 1;
            } else {
                a->unk_46f = 1;
                a->ai.unk_690 = 0x20;
                a->ai.unk_694 = rnd() % 30 + 10;
            }
        }
        if (!(4.5f < a->ai.unk_6bc) || !(a->ai.unk_6bc < 7.5)) return;   /* .rdata 0x53132c, 0x5312e0 */
        if (!(a->ai.hv.off >= 5.0f) || a->ai.unk_680 != 0) return;     /* 0x5312dc */
        if (!(aim_err(a) < PI4)) return;
        a->unk_46f = 1;
        a->ai.phase += 1;
        a->ai.hv.off = 6.5f;                                          /* .rdata 0x5313ac */
        a->ai.hv.fall = 0x1.51eb86p-3f;                               /* 0x5313a8: 0.165f */
        a->ai.unk_694 = 0;
        a->ai.hv.rise = 0x1.99999ap-5f;                               /* 0x5307f4: 0.05f */
        return;
    case 2:
        a->ai.unk_690 = -1;
        ai_aim(a, 2);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_hover(a, a->ai.unk_6a0);
        ai_stop(a, 0);
        if (!((long double)a->pos[1] - a->ground_y > 0x1.99999ap+2)) return;   /* .rdata 0x5313a0: (double)6.4f */
        a->ai.phase += 1;
        a->ai.hv.off = 0x1.a66666p+0f;                                /* 0x530ff0: 1.65f */
        a->ai.unk_680 = 40;
        return;
    case 3:
        a->ai.unk_690 = -1;
        ai_aim(a, 2);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_hover(a, a->ai.unk_6a0);
        ai_walk(a, 0, 0);
        if (a->ai.unk_6bc < 3.5 && a->spr.id != 7 && aim_err(a) < PI4) chan_motion(&a->spr, 7, 0);   /* .rdata 0x52ff20 */
        if (a->ai.unk_680 != 0) return;
        {
            const int32_t r = rnd() % 30;
            a->ai.phase = 1;
            a->ai.unk_690 = 0;
            a->ai.unk_680 = 120;
            a->ai.wait = r + 30;
        }
        return;
    case 5: {
        a->ai.unk_690 = -1;
        ai_hover(a, a->ai.unk_6a0);
        float v[3];                                                   /* var_C */
        v[0] = xf32(-(long double)a->ai.vec[0]);
        v[1] = xf32(-(long double)a->ai.vec[1]);
        v[2] = xf32(-(long double)a->ai.vec[2]);
        ai_face(a, v, a->ai.mv.turn);
        ai_walk(a, 0, 1);
        const long double d = (long double)a->pos[1] - a->ground_y;
        if (9.5 < d)                                                  /* .rdata 0x531398 */
            a->ai.hv.rise = 0x1.eb851ep-4f;                           /* 0x5310c0: 0.12f */
        else if (7.5 < d)                                             /* 0x5312e0 */
            a->ai.hv.rise = 0x1.1eb852p-4f;                           /* 0x531390: 0.07f */
        else if (5.5 < d)                                             /* 0x52fe88 */
            a->ai.hv.rise = 0x1.70a3d8p-5f;                           /* 0x53138c: 0.045f */
        else if (d > 3.5)                                             /* 0x52ff20: test 41h jnz */
            a->ai.hv.rise = 0x1.99999ap-6f;                           /* 0x52fee8: 0.025f */
        if ((long double)a->ai.hv.off - 1.0 < (long double)a->pos[1] - a->ground_y) actor_kill((gobj *)a);   /* 0x52c080 */
        return;
    }
    default:
        return;
    }
}

/* FUN_0045fa20 (thiscall; EAX junk): record 5, the gold thief (pstate.stats.gold 0x579a90 → gai.gold, 0x46c880; effect
 * 0xa5) */
void enemy_ai8(gplayer *a)
{
    thief(a, g_genemy_c.gold, &a->ai.gold, gold_add, 0xa5, 5, g_genemy_e_calls.se8, g_genemy_e_calls.fx8);
}

/* FUN_0045b670 (thiscall; EAX junk): record 0x3d, the Emel thief (pstate.emel 0x579c74 → gai.emel, 0x46c840; effect
 * 0x94) */
void enemy_ai64(gplayer *a)
{
    thief(a, g_genemy_c.emel, &a->ai.emel, emel_add, 0x94, 0x3d, g_genemy_e_calls.se64, g_genemy_e_calls.fx64);
}

/* FUN_00463770 (thiscall; EAX junk — a /GS frame, its cookie inside): record 0x13, a spawner. AI state 0: inits; 1:
 * idles; 2: no sub — beyond 6 (fld 6.0f test 5 jp: NaN the next test) sub 0x400 for 1..30; within 4.5 (test 41h jnz: NaN
 * the else) 3 in 10: aim 3, sub 0x400 for 30..89; else sub 2 for 1. Fewer than 20 of kind 35 alive (its record's +0x70),
 * within 7.5 (test 5 jp: NaN not), not in motion 7, off cooldown, on the ground, 1 in 20, facing within π/8 (test 5 jp):
 * a ray (0x429160, 0x437aa0) from (x − cos × 0.25, y − (double)0.685f, z − sin × 0.25) along (cos, 0, sin) × 2.5 of the
 * heading hitting nothing — motion 7, sub 1 for 80, cooldown 150. In motion 7 the cooldown 91..111 (unsigned) on every
 * fourth: the child (0x453e80: kind 0x23 at (cos × 2.15, −0.685, sin × 2.15) of the heading, level 0). Not in motion 3,
 * walking, every eighth tick, a heading not 0 (fcomp test 44h jnp: NaN on), on the ground, a step ahead to climb
 * (0x454570 0.25, 2.5): motion 3 */
void enemy_ai22(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x13);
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
        if (6.0f < a->ai.unk_6bc) {                                   /* .rdata 0x53116c */
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 1;
        } else if (4.5f > a->ai.unk_6bc) {                            /* 0x53132c */
            if (rnd() % 100 < 30) {
                a->ai.aim = 3;
                a->ai.unk_690 = 0x400;
                a->ai.unk_694 = rnd() % 60 + 30;
            }
        } else {
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 1;
        }
    }
    if (kind_dword(0x11f0u) < 20 && a->ai.unk_6bc < 7.5 && a->spr.id != 7 && a->ai.unk_680 == 0 && a->on_ground == 1 &&
        rnd() % 1000 < 50 && aim_err(a) < PI8) {                      /* in motion 7: straight to its test below */
        float dir[3], from[3];                                        /* var_D0, var_E4 */
        dir[0] = xf32(x87_fcos(a->heading) * 2.5);                    /* .rdata 0x530cb0 */
        dir[2] = xf32(x87_fsin(a->heading) * 2.5);
        dir[1] = 0.0f;
        from[1] = xf32((long double)a->pos[1] - 0x1.5eb852p-1);       /* 0x5314c8: (double)0.685f */
        from[0] = xf32((long double)a->pos[0] - x87_fcos(a->heading) * 0.25);   /* 0x52ec78; x a double temporary */
        from[2] = xf32((long double)a->pos[2] - x87_fsin(a->heading) * 0.25);
        gray ray;                                                     /* var_C4 */
        ray_init(&ray, from, dir);
        if (!ray_cast_a(&ray)) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 80;
            a->ai.unk_680 = 150;
        }
    }
    if (a->spr.id == 7) {
        const uint32_t f = (uint32_t)a->ai.unk_680;
        if (f < 0x70 && f > 0x5a && (f & 3) == 0) {
            const float dx = xf32(x87_fcos(a->heading) * 0x1.133334p+1);   /* .rdata 0x5314c0: (double)2.15f */
            const float dz = xf32(x87_fsin(a->heading) * 0x1.133334p+1);
            g_genemy_e_calls.spawn22(a, 0x23, dx, -0x1.5eb852p-1f, dz, 0);   /* 0x5314bc: −0.685f */
        }
    }
    if (a->spr.id == 3 || a->ai.move == 0 || (a->ai.tick & 7u) || 0.0f == a->heading || a->on_ground != 1) return;
    if (ai_step_ahead(a, 0.25f, 2.5f)) chan_motion(&a->spr, 3, 0);    /* .rdata 0x52d66c, 0x530cb8 */
}

/* the drop from above (0x463c50's, inlined twice): pos += the view's direction × (double)0.2f (.rdata 0x52feb8; each a
 * float), the fuse (timer) random % 600 */
static void drop_in(gplayer *a)
{
    const float o0 = xf32((long double)g_view->dir[0] * 0x1.99999ap-3);   /* var_C */
    const float o1 = xf32((long double)g_view->dir[1] * 0x1.99999ap-3);   /* var_8 */
    const float o2 = xf32(0x1.99999ap-3 * (long double)g_view->dir[2]);   /* var_4 */
    a->pos[0] = xf32((long double)o0 + a->pos[0]);
    a->pos[1] = xf32((long double)a->pos[1] + o1);
    a->pos[2] = xf32((long double)a->pos[2] + o2);
    a->ai.timer = rnd() % 600;
}

/* FUN_00463c50 (thiscall; EAX junk): record 0x14, a spawner riding high (flags16c bit 0 while up). AI state 0: inits,
 * walk and hover records, pos y + 25, state 1, phase 0, hover off 25, bit 0, unk_46f 1, the drop in. 1: idle mode 2,
 * idles; the fuse runs down by one a call; out, every 16th tick, fewer than 3 children (0x453fe0), t (gai.target or the
 * player) in sight (0x4541c0: 900, 2π, 25): bit 0, state 2, off 1.5, phase 0, fall 0.09, and a child by r = random % 1000
 * (unsigned) and pstate.count[81]: 0 — 0x2b below 990, 1 — 0x2a, 2 — 0x1c, else 0x2b below 500, 0x2a below 800, 0x1c below
 * 990; otherwise 0x3d (0x453e80 at its point, level 0). 2 (sub −1), by phase — 0: bit 0, aim 0, every 16th tick the chase
 * (0x454310: 900, 2π, 25) lost: aim 2; hover, turn to dir; vec's xz length² (vec z² + vec x², a float) beyond 9 (fcomp
 * 9.0f test 41h jnz: NaN stops) walk (0, 1), else stop (wait 0); fall by its height (below 3.5 / 5.5 / 7.5: 0.03 / 0.04 /
 * 0.05; NaN none); its height below off + 0.5 (test 41h jnz: NaN not) or hit (touch bit 1): phase 1, off 25, rise 0.015.
 * 1: bit 0 off, hover, turn away from vec, walk (0, 0); rise by its height (beyond 9.5 / 7.5 / 5.5: 0.12 / 0.08 / 0.05,
 * above 3.5: 0.03); its height beyond off − 1 (test 5 jp: NaN not): bit 0, state 1, phase 0, home y + (double)0.1f
 * (.rdata 0x52fde0), pos = home (dwords), y + 25, the drop in */
void enemy_ai23(gplayer *a)
{
    const genemy_e_refs *R = &g_genemy_e;
    const genemy_e_calls *C = &g_genemy_e_calls;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x14);
        ai_hover_params(a, 0x14);
        a->pos[1] = xf32((long double)a->pos[1] + 25.0);              /* .rdata 0x52dd18 */
        a->ai.state = 1;
        a->ai.phase = 0;
        a->ai.hv.off = 25.0f;                                         /* 0x53146c */
        a->flags16c |= 1u;
        a->unk_46f = 1;
        drop_in(a);
        return;
    case 1: {
        a->ai.idle = 2;
        ai_idle(a);
        if (a->ai.timer != 0) {
            a->ai.timer = (int32_t)((uint32_t)a->ai.timer - 1u);
            return;
        }
        if (a->ai.tick & 0xfu) return;
        if (ai_children(a) >= 3) return;
        if (!ai_sees(a, target_of(a), 900.0f, TWOPIF, 25.0f)) return;   /* .rdata 0x5314d0, 0x5310e8, 0x53146c */
        if (!(a->flags16c & 1u)) a->flags16c ^= 1u;
        a->ai.state = 2;
        a->ai.hv.off = 1.5f;                                          /* 0x52c0b8 */
        a->ai.phase = 0;
        a->ai.hv.fall = 0x1.70a3d8p-4f;                               /* 0x5313dc: 0.09f */
        const uint32_t r = (uint32_t)(rnd() % 1000);
        const float x = a->pos[0], y = a->pos[1], z = a->pos[2];
        switch (*R->item81) {
        case 0:
            if (r < 990u) C->spawn23a(a, 0x2b, x, y, z, 0);
            else C->spawn23e(a, 0x3d, x, y, z, 0);
            return;
        case 1:
            if (r < 990u) C->spawn23d(a, 0x2a, x, y, z, 0);
            else C->spawn23e(a, 0x3d, x, y, z, 0);
            return;
        case 2:
            break;
        default:
            if (r < 500u) {
                C->spawn23a(a, 0x2b, x, y, z, 0);
                return;
            }
            if (r < 800u) {
                C->spawn23b(a, 0x2a, x, y, z, 0);
                return;
            }
            break;
        }
        if (r < 990u) C->spawn23c(a, 0x1c, x, y, z, 0);
        else C->spawn23e(a, 0x3d, x, y, z, 0);
        return;
    }
    case 2:
        break;
    default:
        return;
    }
    const int32_t ph = a->ai.phase;
    a->ai.unk_690 = -1;
    if (ph == 0) {
        a->flags16c |= 1u;
        ai_aim(a, 0);
        if (!(a->ai.tick & 0xfu) && !ai_chase(a, target_of(a), fbits(900.0f), fbits(TWOPIF), fbits(25.0f))) ai_aim(a, 2);
        ai_hover(a, a->ai.unk_6a0);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        const float s = xf32((long double)a->ai.vec[2] * a->ai.vec[2] + (long double)a->ai.vec[0] * a->ai.vec[0]);   /* var_1C */
        if (s > 9.0f)                                                 /* .rdata 0x5308f0 */
            ai_walk(a, 0, 1);
        else
            ai_stop(a, 0);
        const long double d = (long double)a->pos[1] - a->ground_y;
        if (3.5 > d)                                                  /* .rdata 0x52ff20: test 41h jnz */
            a->ai.hv.fall = 0x1.eb851ep-6f;                           /* 0x5314d4: 0.03f */
        else if (5.5 > d)                                             /* 0x52fe88 */
            a->ai.hv.fall = 0x1.47ae14p-5f;                           /* 0x5313b0: 0.04f */
        else if (d < 7.5)                                             /* 0x5312e0: test 5 jp */
            a->ai.hv.fall = 0x1.99999ap-5f;                           /* 0x5307f4: 0.05f */
        if ((long double)a->ai.hv.off + 0.5 > (long double)a->pos[1] - a->ground_y) {   /* 0x52dab8 */
            a->ai.phase = 1;
            a->ai.hv.off = 25.0f;
            a->ai.hv.rise = 0x1.eb851ep-7f;                           /* 0x52fefc: 0.015f */
        }
        if (!(a->touch & 2u)) return;
        a->ai.phase = 1;
        a->ai.hv.off = 25.0f;
        a->ai.hv.rise = 0x1.eb851ep-7f;
        return;
    }
    if (ph != 1) return;
    a->flags16c &= ~1u;
    ai_hover(a, a->ai.unk_6a0);
    float v[3];                                                       /* var_18 */
    v[0] = xf32(-(long double)a->ai.vec[0]);
    v[1] = xf32(-(long double)a->ai.vec[1]);
    v[2] = xf32(-(long double)a->ai.vec[2]);
    ai_face(a, v, a->ai.mv.turn);
    ai_walk(a, 0, 0);
    const long double d = (long double)a->pos[1] - a->ground_y;
    if (9.5 < d)                                                      /* .rdata 0x531398 */
        a->ai.hv.rise = 0x1.eb851ep-4f;                               /* 0x5310c0: 0.12f */
    else if (7.5 < d)
        a->ai.hv.rise = 0x1.47ae14p-4f;                               /* 0x531388: 0.08f */
    else if (5.5 < d)
        a->ai.hv.rise = 0x1.99999ap-5f;                               /* 0x5307f4: 0.05f */
    else if (d > 3.5)
        a->ai.hv.rise = 0x1.eb851ep-6f;                               /* 0x5314d4: 0.03f */
    if (!((long double)a->ai.hv.off - 1.0 < (long double)a->pos[1] - a->ground_y)) return;
    a->flags16c |= 1u;
    a->ai.state = 1;
    a->ai.phase = 0;
    a->spawn[1] = xf32((long double)a->spawn[1] + 0x1.99999ap-4);
    memcpy(a->pos, a->spawn, 12);
    a->pos[1] = xf32((long double)a->pos[1] + 25.0);
    drop_in(a);
}

/* the heads (0x45beb0 / 0x45c560 / 0x45cc60): .rdata 0x567b50, the three heads' points by formation (dwords) */
static const uint32_t s_head_at[7][9] = {
    { 0xc0d4624eu, 0x00000000u, 0xc1266666u, 0x00000000u, 0x00000000u, 0x40b9999au, 0x40d4624eu, 0x00000000u, 0xc1266666u },
    { 0x40d4624eu, 0x00000000u, 0xc1266666u, 0xc0d4624eu, 0x00000000u, 0xc1266666u, 0x00000000u, 0x00000000u, 0x40b9999au },
    { 0x00000000u, 0x00000000u, 0x40b9999au, 0x40d4624eu, 0x00000000u, 0xc1266666u, 0xc0d4624eu, 0x00000000u, 0xc1266666u },
    { 0xc0d33333u, 0x00000000u, 0x40133333u, 0x00000000u, 0x00000000u, 0xc1500000u, 0x40d33333u, 0x00000000u, 0x40133333u },
    { 0x40d33333u, 0x00000000u, 0x40133333u, 0xc0d33333u, 0x00000000u, 0x40133333u, 0x00000000u, 0x00000000u, 0xc1500000u },
    { 0x00000000u, 0x00000000u, 0xc1500000u, 0x40d33333u, 0x00000000u, 0x40133333u, 0xc0d33333u, 0x00000000u, 0x40133333u },
    { 0x40400000u, 0x00000000u, 0xc0c40000u, 0x00000000u, 0x00000000u, 0xbfa00000u, 0xc0400000u, 0x00000000u, 0xc0c40000u },
};

/* a head's state 0: its stats (0x42f5e0, the kind record's +0x60 − 14), coll flags 0x88 / mask 0x2f, no footsteps,
 * flags16c 0x1100104, init, def_keep = DEF, the walk and hover records, unk_46f 1 */
static void head_init(gplayer *a, uint32_t kofs, int32_t rec, gee_stats_fn *stats)
{
    stats(a, (uint32_t)(kind_dword(kofs) - 14), 0);
    a->coll.flags = 0x88;
    a->coll.mask = 0x2f;
    a->steps = 0;
    a->flags16c = 0x1100104u;
    ai_init(a);
    a->ai.def_keep = xf32(a->stats.def);
    ai_move_params(a, rec);
    ai_hover_params(a, rec);
    a->unk_46f = 1;
}

/* a head's state 2: no sub — at2 = its point of the formation (dwords), its squared distance ((dy² + dx²) + dz², dy =
 * at2 y − (double)0, each a float) beyond (double)0.0225f (.rdata 0x5313c8; test 41h jnz: NaN near): aim 4, sub 0x400, else
 * aim 2, sub 2 (sub's time 1 either way). In sub 2, formation not 6, 1 in 100, off cooldown, facing within lim: frames 0,
 * state 4 (the turn attack) */
static void head_pick(gplayer *a, int col, int wide)
{
    const int32_t sub = a->ai.unk_690;
    if (sub == 0) {
        const uint32_t *p = &s_head_at[*g_genemy_e.formation][3 * col];
        memcpy(&a->ai.at2[0], &p[0], 4);
        memcpy(&a->ai.at2[1], &p[1], 4);
        memcpy(&a->ai.at2[2], &p[2], 4);
        const float dx = xf32((long double)a->ai.at2[0] - a->pos[0]);
        const float dy = xf32((long double)a->ai.at2[1] - 0.0);         /* .rdata 0x52d028 */
        a->ai.unk_694 = 1;
        const float dz = xf32((long double)a->ai.at2[2] - a->pos[2]);
        const float s = xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz);
        if (s > 0x1.70a3d8p-6) {
            a->ai.aim = 4;
            a->ai.unk_690 = 0x400;
        } else {
            a->ai.aim = 2;
            a->ai.unk_690 = 2;
        }
        return;
    }
    if (*g_genemy_e.formation == 6 || sub != 2) return;
    if (rnd() % 1000 >= 10 || a->ai.unk_680 != 0) return;
    const float e = aim_err(a);
    if (wide ? !(e < PI4) : !(e < PI12F)) return;                     /* test 5 jp: NaN not */
    a->ai.frames = 0;
    a->ai.state = 4;
}

/* a head's state 3 (risen again): motion 0x100; at its first call the effect 0x8a (pos, rot 0, −π/2 − yaw, 0; the static
 * scale 0.8 each, set once; under, 1, its stats, 0, 1, 0, 0, −1) — given: on the actor's matrix (+0x160), attach 1,
 * fx_on; past 600 calls (unsigned): coll bit 7, motion 2, HP = max HP, death_t 0, off 1.4, state 2, count 0, its
 * effects ended (0x4286d0) with fx_on; the count + 1 */
static void head_rise(gplayer *a, uint32_t *once, float *scale, gee_fx_fn *fx_fn)
{
    chan_motion(&a->spr, 0x100, 0);
    if (a->ai.cnt3 == 1) {
        const float yr = xf32(NHALFPI - (long double)a->yaw);
        float rot[3];
        rot[0] = 0.0f;
        rot[1] = yr;
        rot[2] = 0.0f;
        if (!(*once & 1u)) {
            *once |= 1u;
            scale[0] = 0x1.99999ap-1f;                                /* .rdata 0x52fe70: 0.8f */
            scale[1] = 0x1.99999ap-1f;
            scale[2] = 0x1.99999ap-1f;
        }
        geffect *fx = fx_fn(0x8a, a->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
        if (fx) {
            fx_set_ptr(fx, 0x160, a->rot);
            fx->attach = 1;
            a->ai.fx_on = 1;
        }
    }
    if ((uint32_t)a->ai.cnt3 > 0x258u) {
        a->coll.flags |= 0x80u;
        chan_motion(&a->spr, 2, 0);
        a->stats.hp = xf32(a->stats.max_hp);
        a->death_t = 0;
        a->ai.hv.off = 0x1.666666p+0f;                                /* .rdata 0x5313b8: 1.4f */
        a->ai.state = 2;
        a->ai.cnt3 = 0;
        if (a->ai.fx_on) fx_end_owned(a->rot);
    }
    a->ai.cnt3 = (int32_t)((uint32_t)a->ai.cnt3 + 1u);
}

/* a head's state 4 (the turn attack): aim 2, turn to dir, stop (wait 0); every eighth frame the effect fx_id (pos, rot 0,
 * −π/2 − yaw, 0; scale 1; under, 1, its stats, 0, 1, 0, 0, −1) — given: on the actor's matrix, attach 1, fx_on. At frame
 * 60: frames 0, cooldown 180, the recoil move_v x, z = cos, sin of (heading − the view's yaw, a float) × (double)−0.3f —
 * 1: the head's own blow follows */
static int head_turn(gplayer *a, int32_t fx_id, gee_fx_fn *fx_fn)
{
    ai_aim(a, 2);
    ai_face(a, a->ai.dir, a->ai.mv.turn);
    ai_stop(a, 0);
    if (!(a->ai.frames & 7)) {
        const float yr = xf32(NHALFPI - (long double)a->yaw);
        float rot[3], scale[3];
        rot[0] = 0.0f;
        rot[1] = yr;
        rot[2] = 0.0f;
        scale[0] = scale[1] = scale[2] = 1.0f;                        /* .rdata 0x537380.. */
        geffect *fx = fx_fn(fx_id, a->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
        if (fx) {
            fx_set_ptr(fx, 0x160, a->rot);
            fx->attach = 1;
            a->ai.fx_on = 1;
        }
    }
    if (a->ai.frames != 60) return 0;
    a->ai.frames = 0;
    a->ai.unk_680 = 180;
    const float h = xf32((long double)a->heading - g_view->yaw);      /* var_34 */
    a->move_v[0] = xf32(x87_fcos(h) * M03);
    a->move_v[2] = xf32(x87_fsin(h) * M03);
    return 1;
}

/* every call's end: DEF 999 (.rdata 0x52fbec) while the worn sword is `sword`, else def_keep */
static void head_def(gplayer *a, int32_t sword)
{
    a->stats.def = xf32(*g_genemy_e.sword == sword ? 999.0f : a->ai.def_keep);
}

/* FUN_0045beb0 (thiscall; EAX junk): a head (record 0x3e; kind record 0x2660; formation column 0; DEF 999 but under
 * sword 2). State 0: head_init; 1: state 2; 2: head_pick (π/12); 3: head_rise; 4: head_turn (effect 0xdf), its blow: the
 * effect 0x2b at t (gai.target or the player; rot 0, −π/2 − yaw, 0; scale 1; under, 1, its stats, 0, 1, 0, 0, −1), state
 * 2, the sound 0xb5 at t. Then head_def */
void enemy_ai65(gplayer *a)
{
    const genemy_e_refs *R = &g_genemy_e;
    const genemy_e_calls *C = &g_genemy_e_calls;
    if (a->unk_590) return;
    const gplayer *t = target_of(a);
    switch ((uint32_t)a->ai.state) {                                  /* the table 0x45bf0c */
    case 0:
        head_init(a, 0x2660u, 0x3e, C->stats65);
        break;
    case 1:
        a->ai.state = 2;
        break;
    case 2:
        head_pick(a, 0, 0);
        break;
    case 3:
        head_rise(a, R->fx65_once, R->fx65_scale, C->fx65c);
        break;
    case 4:
        if (head_turn(a, 0xdf, C->fx65a)) {
            const float yr = xf32(NHALFPI - (long double)a->yaw);
            float rot[3], scale[3];
            rot[0] = 0.0f;
            rot[1] = yr;
            rot[2] = 0.0f;
            scale[0] = scale[1] = scale[2] = 1.0f;
            C->fx65b(0x2b, t->pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
            a->ai.state = 2;
            C->se65(0xb5, t->pos);
        }
        break;
    default:
        break;
    }
    head_def(a, 2);
}

/* FUN_0045c560 (thiscall; EAX junk): a head (record 0x3f; kind record 0x26e0; column 1; sword 1). As 0x45beb0 (effects
 * 0xdd / 0x8a); its blow: a GoXx (the pool 0x559f78's alloc 0x403680, 0x4a12e0 when given) set up as sub 10 (0x4ae9d0:
 * its point, 0.28, heading − the view's yaw, 5, 1, 1, the actor, a new attack id (0x56ec80 + 1, | 0x1000000), 0x19, 0x14,
 * 2), state 2, the sound 0xdb at its point */
void enemy_ai66(gplayer *a)
{
    const genemy_e_refs *R = &g_genemy_e;
    const genemy_e_calls *C = &g_genemy_e_calls;
    if (a->unk_590) return;
    switch ((uint32_t)a->ai.state) {                                  /* the table 0x45c5aa */
    case 0:
        head_init(a, 0x26e0u, 0x3f, C->stats66);
        break;
    case 1:
        a->ai.state = 2;
        break;
    case 2:
        head_pick(a, 1, 0);
        break;
    case 3:
        head_rise(a, R->fx66_once, R->fx66_scale, C->fx66c);
        break;
    case 4:
        if (head_turn(a, 0xdd, C->fx66a)) {
            void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
            void *xx = o ? C->xxnew66(o) : 0;                         /* var_5C; the SEH state 0 around it */
            if (xx) {
                gee_xspec s;                                          /* var_40 */
                memset(&s, 0, sizeof s);
                s.f5 = 5.0f;                                          /* .rdata 0x5312dc */
                s.f6 = 1.0f;
                s.f7 = 1.0f;
                memcpy(&s.pos[2], &a->pos[2], 4);
                const uint32_t seq = *g_gai.atk_seq + 1u;
                s.f3 = 0x1.1eb852p-2f;                                /* 0x5313d0: 0.28f */
                memcpy(&s.pos[0], &a->pos[0], 4);
                *g_gai.atk_seq = seq;
                s.ang = xf32((long double)a->heading - g_view->yaw);
                s.i10 = 0x19;
                memcpy(&s.pos[1], &a->pos[1], 4);
                s.owner = a;
                s.atk_id = (seq & 0xffffffu) | 0x1000000u;
                s.i11 = 0x14;
                s.i12 = 2;
                C->xxset66(xx, &s);
            }
            a->ai.state = 2;
            C->se66(0xdb, a->pos);
        }
        break;
    default:
        break;
    }
    head_def(a, 1);
}

/* FUN_0045cc60 (thiscall; EAX junk): a head (record 0x40; kind record 0x2760; column 2; sword 0; its turn attack within
 * π/4). As 0x45beb0 (effects 0xde / 0x8a); its blow: the first live actor (pool order; the list and count read once) of
 * kind 0x48 other than itself, hurt (max HP > HP: fcompp test 41h jnz, NaN not) and alive (HP ≥ 1: fcom test 41h jnp,
 * NaN not) — given: the sound 0xb1 at its point and the heal (0x4b1fd0 owned by that one: 0xf, kind 0x11 from its point
 * along (cos yaw, 0, sin yaw) normalized, 0.05, 0.0001, 0, 0, 1, 0x16, 6, 2, π/20, 1, 100, 10, 0); state 2 */
void enemy_ai67(gplayer *a)
{
    const genemy_e_refs *R = &g_genemy_e;
    const genemy_e_calls *C = &g_genemy_e_calls;
    if (a->unk_590) return;
    switch ((uint32_t)a->ai.state) {                                  /* the table 0x45cca8 */
    case 0:
        head_init(a, 0x2760u, 0x40, C->stats67);
        break;
    case 1:
        a->ai.state = 2;
        break;
    case 2:
        head_pick(a, 2, 1);
        break;
    case 3:
        head_rise(a, R->fx67_once, R->fx67_scale, C->fx67c);
        break;
    case 4:
        if (head_turn(a, 0xde, C->fx67a)) {
            const uint32_t n = g_gobj.pool[GP_ACTOR].n;               /* .data 0x559d44 */
            void *const *live = g_gobj.pool[GP_ACTOR].live;           /* .data 0x559d40 */
            gplayer *b = 0;
            for (uint32_t i = 0; i < n; i++) {
                gplayer *o = live[i];
                if (o->kind == 0x48 && o != a && o->stats.max_hp > o->stats.hp && 1.0f <= o->stats.hp) {
                    b = o;
                    break;
                }
            }
            if (b) {
                C->se67(0xb1, a->pos);
                float v[3];                                           /* var_24 */
                v[0] = xf32(x87_fcos(a->yaw));
                v[1] = 0.0f;
                v[2] = xf32(x87_fsin(a->yaw));
                vec3_normalize(v, v);
                C->xx67(b, 0xf, 0x11, a->pos[0], a->pos[1], a->pos[2], v[0], v[1], v[2], 0x1.99999ap-5f, 0x1.a36e2ep-14f,
                        0.0f, 0.0f, 1.0f, 0x16, 6, 2, 0x1.41b2f8p-3f, 1.0f, 100.0f, 10.0f, 0.0f);
                                           /* .rdata 0x5307f4, 0x5313d4; 0x5313d8, 0x52f934, 0x52ec60 */
            }
            a->ai.state = 2;
        }
        break;
    default:
        break;
    }
    head_def(a, 0);
}
