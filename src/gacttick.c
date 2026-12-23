/* gacttick.c — GoActor's whole-sub-step upkeep. See gacttick.h. x87: each retail `fstp dword` forced (xf32); compares as
 * retail orders them (each one's NaN case noted); the bubble's direction index is __ftol2_sse (crt_ftol). */
#include "gacttick.h"
#ifdef DE_GAME_YSF
#include "gupdate.h"
#include "ysf/effect.h"
#include "ysf/motion.h"
#endif
#include "gactmove.h"
#include "gcast.h"
#include "geffect.h"
#include "genemy_d.h"
#include "crandom.h"
#include "crt.h"
#include "gmath.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "gxx.h"
#include "gxxnew.h"
#include "rlocus.h"
#include "rtext.h"
#include "rview.h"
#include <string.h>
#include "retail_data.h"

static uint8_t s_whole, s_flash;
static gplayer *s_player;
RETAIL_STATIC(0x5677d8, const float, s_probe, [3]) = { 0.0f, 50.0f, 0.0f };                 /* retail .data 0x5677d8 */
static float s_fade;
static int32_t s_ta_hold, s_hud_on, s_map;
static uint32_t s_flash_rgb;
RETAIL_STATIC(0x55a260, const gstep_se, s_steps, [15]) = {   /* retail .data 0x55a260 */
#ifdef DE_GAME_YSF   /* 0x58dcb8 */
    { 0, 10, 10, 0, 0 }, { 44, 20, 13, 0, 3 }, { 28, 20, 13, 1, 3 }, { 48, 20, 13, 2, 3 }, { 60, 20, 13, 0, 3 },
    { 24, 20, 13, 0, 3 }, { 32, 20, 13, 2, 3 }, { 36, 20, 13, 0, 3 }, { 40, 20, 13, 1, 3 }, { 20, 20, 13, 0, 3 },
    { 28, 20, 13, 0, 3 }, { 52, 20, 13, 0, 3 }, { 56, 20, 13, 2, 3 }, { 40, 20, 13, 0, 3 }, { 64, 20, 13, 0, 3 },
#else
    { 0, 10, 10, 0, 0 }, { 44, 20, 13, 0, 3 }, { 28, 20, 13, 1, 3 }, { 48, 20, 13, 2, 3 }, { 48, 20, 13, 2, 3 },
    { 24, 20, 13, 0, 3 }, { 32, 20, 13, 2, 3 }, { 36, 20, 13, 0, 3 }, { 40, 20, 13, 1, 3 }, { 20, 20, 13, 0, 3 },
    { 28, 20, 13, 0, 0 }, { 52, 20, 13, 0, 3 }, { 56, 20, 13, 2, 3 }, { 44, 20, 13, 0, 0 }, { 44, 20, 13, 0, 0 },
#endif
};
static int32_t s_alt_steps;
gact_tick_refs g_gact_tick = { &s_whole, &s_player, s_probe, &s_fade, &s_ta_hold, &s_hud_on, &s_map, &s_flash, &s_flash_rgb,
                               s_steps, &s_alt_steps };
#ifdef DE_GAME_YSF
static int32_t s_yaw_off;
gact_tick_yrefs g_gact_tick_y = { &s_yaw_off, &s_flash };
static void fx_attach_v(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d)
{ yfx_attach(fx, m, a, b, c, (uint8_t)d); }
#else
static void fx_attach_v(void *fx, const void *m, const float *a, const float *b, const float *c,
                        int32_t d)   /* fx_attach for the pointer's untyped effect and int flag (AL unread) */
{ fx_attach(fx, m, a, b, c, (uint8_t)d); }
#endif
static void ripple_spawn_i(const float *pos, float scale, int32_t flags)   /* ripple_spawn for the pointer's int alpha */
{ ripple_spawn(pos, scale, (uint16_t)flags); }
static void ripple_spawn_turned_i(const float *pos, float scale, float angle, int32_t flags)   /* … and the turned one's */
{ ripple_spawn_turned(pos, scale, angle, (uint16_t)flags); }
#ifdef DE_GAME_YSF   /* the footprint and the dust: gates (0x4ea510, 0x4e2fb0) */
gact_tick_calls g_gact_tick_calls = { fx_spawn, NULL, NULL, fx_spawn, fx_spawn, fx_attach_v, rand_ring_xz, ripple_spawn_i,
                                      ripple_spawn_turned_i, act_step_se, NULL, NULL };
#else
static void xx_dust_v(uint32_t n, int32_t tex, int32_t rgba, int32_t add, int32_t step, int32_t life, const float *at,
                      float size, float spread, float speed, float drag,
                      int32_t under)   /* xx_dust for the pointer's int colour (EAX unread) */
{ xx_dust(n, tex, (uint32_t)rgba, add, step, life, at, size, spread, speed, drag, under); }
gact_tick_calls g_gact_tick_calls = { fx_spawn, map_find, gs_play_at, fx_spawn, fx_spawn, fx_attach_v, rand_ring_xz,
                                      ripple_spawn_i, ripple_spawn_turned_i, act_step_se, xx_footprint, xx_dust_v };
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline void put_f32(uint32_t *d, float v) { memcpy(d, &v, 4); }

/* FUN_00448de0 / FUN_00448df0: this function's sine / cosine wrappers (stdcall: fld the float, fsin / fcos, retn 4; st0 at
 * full precision) — gmath.h's x87_fsin / x87_fcos */


#ifdef DE_GAME_YSF
#define WATER_UP 0x1.333334p-2            /* .rdata 0x563840 (double)0.3f */
#else
#define WATER_UP 0x1.333334p-3            /* .rdata 0x52fe98 (double)0.15f */
#endif
/* a bubble's beat: (t & (t > 15 ? 3 : 7)) == 1 (cmp 15, t; sbb — unsigned) */
static int beat(uint8_t t) { return (t & (t > 15 ? 3 : 7)) == 1; }

/* 0x44b8a9..0x44bfe4: the map's water (0x579944 == 1), on a whole sub-step without flags16c bit 15. The probe from the feet
 * less 0.25 up 50: no hit, out of it; else the depth d = the hit − that start: under past 1.1 (a change caps vy at 0.1 and
 * restarts the bubbles' beat), wading at 0.35..2. Either changing: a splash (15 sub-steps apart, not culled: effect 166 / the
 * player's 156 on the surface + 0.15 at the yaw, heard (48) below the fade's 0.8 unless in s_0550 without a time attack or
 * HUD), and walking out (not wading, not under, coll bits 0 / 2) wet footprints. Under and alive: bubbles (67, 0.25 ahead)
 * on the beats with d ≥ 1.6. Wading and alive (not culled, no flags16c bit 10): every 8th whole sub-step (the player moving:
 * 4th) a ripple (0..0.3 about it, the surface + 0.15); moving (more than 0.025 since the last call): the player's effect
 * 161 (25 apart; none for kind 18) and a wake along the motion.
 * Felghana: on ground kind 14 the water is lava — effects 263 (the player's 262), 260, 261, the wet prints' colour 0x804010; a splash's
 * sound goes by the fade alone */
static void water(gplayer *a)
{
#ifdef DE_GAME_YSF
    const int lava = a->ground_kind == 14;
#define FX_WATER(y6, ysf) (lava ? (ysf) : (y6))
#define RGB_WET (lava ? 0x804010u : 0x101820u)
#else
#define FX_WATER(y6, ysf) (y6)
#define RGB_WET 0x101820
#endif
    const gact_tick_refs *R = &g_gact_tick;
    const gact_tick_calls *C = &g_gact_tick_calls;
    gray ray;                             /* retail's at E − 0xC4 */
    float pt[3];                          /* retail's E − 0x148: the probe's start, then the splash's turn, each point */
    pt[0] = a->pos[0];
    pt[2] = a->pos[2];
    pt[1] = xf32((long double)a->pos[1] - a->unk_408 - 0.25);         /* .rdata 0x52ec78 */
    ray_init(&ray, pt, R->probe);                                     /* 0x429160 */
    if (a->splash_wait) a->splash_wait--;
    if (a->wade_wait) a->wade_wait--;
    if (a->bubble_t) a->bubble_t--;
    if (a->bubble_cyc) a->bubble_cyc--;
    if (!ray_cast_b(&ray)) {               /* 0x44b93b → 0x437970; 0x44bcd5 (wading 0: the rest skipped) */
        a->under = 0;
        a->wading = 0;
        a->wet_n = 0;
        return;
    }
    const float hy = ray.hit[1];
    a->water_y = hy;
    const float d = xf32((long double)hy - pt[1]);
    const uint8_t under = d > 0x1.19999ap+0;                            /* fcom (double)1.1f .rdata 0x530fe0 (NaN: no) */
    uint8_t edge = 0;
    if (a->under != under) {
        if (a->vy > 0x1.99999ap-4) {                                    /* fcomp (double)0.1f 0x52fde0 (NaN: kept) */
            a->vy = 0.1f;                                               /* 0x530fa0 */
            a->vy_prev = 0.1f;
        }
        a->under = under;
        a->bubble_t = a->flags16c & 0x800 ? 25 : 90;
        edge = 1;
    }
    const uint8_t wade = 0.35f < d && 2.0f > d;                         /* 0x52c658, 0x52eb18 (NaN: no) */
    if (a->wading != wade) {
        a->wading = wade;
        edge = 1;
    }
    if (edge) {
        if (!a->splash_wait) {
            const uint8_t culled = a->culled;
            float at[3];
            at[0] = a->pos[0];
            a->splash_wait = 15;
            at[2] = a->pos[2];
            at[1] = xf32((long double)hy + WATER_UP);              /* (double)0.15f .rdata 0x52fe98 */
            pt[0] = 0.0f;
            pt[1] = a->yaw;
            pt[2] = 0.0f;
            if (!culled) {
                float scale[3] = { 1.0f, 1.0f, 1.0f };                  /* .rdata 0x537380 */
                C->splash(a->kind == 13 ? FX_WATER(156, 262) : FX_WATER(166, 263), at, pt, scale, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
#ifdef DE_GAME_YSF
                if (!(*R->fade >= 0x1.99999ap-1)) yact_se(a, 48);     /* 0x5632e0; test ah, 1 */
#else
                const void *rec;
                if (!(*R->fade >= 0x1.99999ap-1)                        /* fcomp (double)0.8f 0x52f8c8; test ah, 1 (NaN: heard) */
                    && (*R->ta_hold || *R->hud_on || !(rec = C->map_find("s_05\\s_0550\\", 1))   /* .rdata 0x530fd0 */
                        || *(const uint16_t *)rec != *R->map)
                    && !a->culled)
                    C->splash_se(48, a->pos);
#endif
            }
        }
        if (!a->wading && !a->under && (a->coll.flags & 5)) {
            a->prints = 45;
            *R->flash_rgb = RGB_WET;
        }
    }
    if (a->under && a->stats.hp >= 1.0f) {                            /* fld1; fcom hp; jp (NaN: dead) */
        uint8_t bubble = beat(a->bubble_t);
        const uint8_t t = a->bubble_cyc;
        if (t <= 29) {
            if (!(a->flags16c & 0x800) && beat(t)) bubble = 1;
            if (!t) a->bubble_cyc = 125;
        }
        if (bubble && d >= 0x1.99999ap+0) {                             /* fcomp (double)1.6f 0x530fc8; test ah, 1 (NaN: no) */
            const int32_t i = crt_ftol((long double)a->yaw * 256.0 / 0x1.921fb6p+2);   /* 0x530980; (double)2π as a float 0x52c0a0 */
            pt[0] = a->pos[0];
            pt[1] = a->pos[1];
            pt[2] = a->pos[2];
            pt[0] = xf32((long double)g_cos256[(uint32_t)i & 0xff] * 0.25 + pt[0]);
            pt[2] = xf32(0.25L * g_cos256[(uint32_t)(i - 64) & 0xff] + pt[2]);
            float scale[3] = { 1.0f, 1.0f, 1.0f }, rot[3] = { 0.0f, 0.0f, 0.0f };   /* 0x537380, 0x537390 */
            C->bubble(FX_WATER(67, 260), pt, rot, scale, 1, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        }
    }
    if (a->under || a->wading) a->wet_n++;
    else a->wet_n = 0;

    if (!(a->stats.hp >= 1.0f) || !a->wading || a->culled || (a->flags16c & 0x400)) return;   /* jp (NaN: dead) */
    const int32_t kind = a->kind;
    const uint8_t n = a->wet_n;
    if (n & (kind == 13 ? 3 : 7)) return;
    const float dx = xf32((long double)a->pos[0] - a->last_pos[0]);
    const float dz = xf32((long double)a->pos[2] - a->last_pos[2]);
    uint8_t moving = 0;
    if (!((long double)dx * dx + (long double)dz * dz > 0x1.47ae16p-11)) {   /* fcomp 0x530fc0; test ah, 41h (NaN: still) */
        if (n & 7) return;
    } else {
        moving = 1;
        if (!a->wade_wait && kind != 18) {
            a->wade_wait = 25;
            if (kind == 13) {
                float at[3] = { 0.0f, 0.0f, 0.0f }, rot[3] = { 0.0f, 0.0f, 0.0f }, scale[3] = { 1.0f, 1.0f, 1.0f };
                void *fx = C->wade(FX_WATER(161, 261), at, rot, scale, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
                if (fx) {
                    const float t = xf32((long double)a->yaw - g_lens->yaw);
                    const float s = xf32(x87_fsin(t));                  /* 0x448de0 */
                    float z = -0.2f;                                    /* .rdata 0x530fb8 */
                    if (s > 0.0f) z = xf32((long double)s * 0.5 - 0x1.99999ap-3);   /* fcom 0 (NaN: −0.2); 0x52dab8, 0x52feb8 */
                    float ofs[3], orot[3] = { 0.0f, 0.0f, 0.0f }, oscale[3] = { 1.0f, 1.0f, 1.0f };
                    ofs[1] = xf32((long double)a->water_y + WATER_UP - a->pos[1]);
                    ofs[0] = 0.0f;
                    ofs[2] = z;
                    C->wade_xform(fx, (const uint8_t *)a + 0x20, ofs, orot, oscale, 1);
                }
            }
        }
    }
    C->ripple_ofs(&pt[0], &pt[2], 0.0f, 0.3f);                          /* .rdata 0x52be3c */
    pt[0] = xf32((long double)a->pos[0] + pt[0]);
    pt[2] = xf32((long double)pt[2] + a->pos[2]);
    pt[1] = xf32((long double)a->water_y + WATER_UP);
    C->ripple(pt, 1.5f, 0x100);                                         /* .rdata 0x52c0b8 */
    if (moving) {
        pt[0] = a->pos[0];
        pt[2] = a->pos[2];
        const float ang = xf32(crt_atan2(dz, dx));
        C->wake(pt, 2.0f, ang, 0x100);                                  /* .rdata 0x52eb18 */
    }
}

/* FUN_0044b710 / YSF_00430970 (thiscall, retn 4): a footstep's sound — none culled (+0x3AC), with unk_46f, off the ground or under water;
 * the entry (s_steps) for 3 wading, else k (0: the ground's kind; above 14: 0); a silent one (se 0) does nothing: se +
 * (step_n & mask) (step_n bumped; script flag 80: from 0x2C up + 8) at pos (0x4432f0), step_wait (a byte) the entry's wait
 * (wait1 for the sprite's motion 1) + (random_u15() >> 9) mod rnd.
 * Felghana (YSF_00430970; ESI the actor, EAX k): wading on kind 14 entry 14; no script flag; the player in motion 0x10A waits half wait1
 * (signed), kind 0x50 in 0x10B wait1 */
void act_step_se(gplayer *a, uint32_t k)
{
    if (a->culled || a->unk_46f || !a->on_ground || a->under) return;
#ifdef DE_GAME_YSF
    uint32_t i = a->ground_kind == 14 ? 14 : 3;
#else
    uint32_t i = 3;
#endif
    if (!a->wading) {
        i = k ? k : a->ground_kind;
        if (i > 14) i = 0;
    }
    const gstep_se *e = &g_gact_tick.steps[i];
    if (!e->se) return;
    const uint8_t n = a->step_n;
    uint32_t id = e->se + (uint32_t)(e->mask & n);
    a->step_n = (uint8_t)(n + 1);
#ifdef DE_GAME_YSF
    yact_se(a, (int32_t)id);
#else
    if (*g_gact_tick.alt_steps && id >= 0x2c) id += 8;
    gs_play_at((int32_t)id, a->pos);
#endif
    a->step_wait = (uint8_t)(a->spr.id == 1 ? e->wait1 : e->wait);
#ifdef DE_GAME_YSF
    if (a->kind == 13 && a->spr.id == 0x10a) a->step_wait = (uint8_t)((int16_t)e->wait1 / 2);
    if (a->kind == 80 && a->spr.id == 0x10b) a->step_wait = (uint8_t)e->wait1;
#endif
    if (e->rnd) a->step_wait = (uint8_t)(a->step_wait + ((int32_t)random_u15() >> 9) % e->rnd);
}

/* FUN_0044b810 / YSF_0042fba0 (thiscall): an actor's whole-sub-step upkeep. Its contacts' tags count down; the water by 0x579944 (0: out,
 * 2: under; 1: water() above on a whole sub-step); pos kept as last_pos. Footsteps on: a wait counts down, then moving
 * (moving) in motion 0 or 1 a footstep (0x44b710 with unk_584), still the variant reset. 0x579984 set: ground kind 10 and
 * prints for 2× it in 0x40ff00. Prints left (prints) or on ground kind 8, on a whole sub-step: they count down; each 10th
 * (the player's 8th) sub-step on the ground, moving (no unk_46f, no flags16c bit 16), the other foot's print — grey on kind 8,
 * else 0x579988 under an alpha by the prints left — at the heading in view space. The alpha steps toward alpha_to (rate 0:
 * none), clamped there and stopped. A push along the heading (the player's in view space) while nudge counts down. A landing
 * (unk_494 bit 0, taken) out of the water: dust (402) on the ground + 0.18, 5 calls apart. unk_47c counts down; tinted (stats
 * byte +0x31 not 0xFF) the pulse steps 4; tint_n counting down holds tint 3 and stats +0x18..+0x24 at 1, at its end 0xFF, 0.
 * Felghana (YSF_0042fba0): footsteps by the kind's own motions too (13: 0x10A, 80: 0x10A..0x10C, 130: 0x12C); prints on ground kind 13 (0x40808080), the
 * view's yaw left out while 0x5c5900; on the ground but not on kind 10 the flash, the prints left and +0x5E2 go; kind 13's dust its own
 * colour, additive; +0x41C + 4 and +0x5E4 + 1 a call */
void act_tick(gplayer *a)
{
    const gact_tick_refs *R = &g_gact_tick;
    const gact_tick_calls *C = &g_gact_tick_calls;
#ifdef DE_GAME_YSF
    obj_dec_counts(a);
#else
    for (uint32_t i = 0; i < a->ncontact; i++)
        if (a->contacts[i].tag) a->contacts[i].tag--;
#endif
    const int32_t mode = *g_map_z;
    if (mode == 0) {
        a->under = 0;
        a->wading = 0;
    } else if (mode == 1) {
        if (*R->whole && !(a->flags16c & 0x8000)) water(a);
    } else if (mode == 2) {
        a->under = 1;
        a->wading = 0;
    }
    a->last_pos[0] = a->pos[0];
    a->last_pos[1] = a->pos[1];
    a->last_pos[2] = a->pos[2];
    if (a->steps) {
        if (a->step_wait) a->step_wait--;
        else if (!a->moving) a->step_n = 0;
#ifdef DE_GAME_YSF
        else if ((uint32_t)a->spr.id <= 1 || (a->kind == 13 && a->spr.id == 0x10a) || (a->kind == 80 && (uint32_t)a->spr.id - 0x10au <= 2u)
                 || (a->kind == 130 && a->spr.id == 0x12c))   /* 0x430339: Adol's dash, 80 and 130 their own motions */
            act_step_se(a, a->unk_584);
#else
        else if ((uint32_t)a->spr.id <= 1) C->step(a, a->unk_584);   /* +0x8E8: the sprite channel's motion id (spr.id) */
#endif
    }
    if (*R->flash) {
        a->ground_kind = 10;
        a->prints = (uint8_t)(*R->flash * 2);
        *R->flash_rgb = 0x40ff00;
    }
    const uint8_t pr = a->prints;
#ifdef DE_GAME_YSF
    if ((pr || a->ground_kind == 8 || a->ground_kind == 13) && *R->whole) {
#else
    if ((pr || a->ground_kind == 8) && *R->whole) {
#endif
        if (pr) a->prints = pr - 1;
        if (a->print_wait) a->print_wait--;
        else if (!a->unk_46f && a->on_ground && a->moving && !(a->flags16c & 0x10000)) {
            a->print_foot ^= 1;
            const uint8_t g = a->ground_kind, foot = a->print_foot;
            a->print_wait = a->kind != 13 ? 10 : 8;
            uint32_t rgba;
            if (g == 8) rgba = 0x40404000;
#ifdef DE_GAME_YSF
            else if (g == 13) rgba = 0x40808080;
#endif
            else if (g == 10) rgba = (uint32_t)(124 * a->prints / 110 + 4) << 24 | *R->flash_rgb;
            else rgba = (uint32_t)(a->prints + 4) << 26 | *R->flash_rgb;
#ifdef DE_GAME_YSF
            const float vy = *g_gact_tick_y.yaw_off ? 0.0f : xf32(g_lens->yaw);
            const float ang = xf32((long double)a->heading - vy);
#else
            const float ang = xf32((long double)a->heading - g_lens->yaw);
#endif
            C->print(foot, rgba, 1.0f, a->pos, ang, 0);
        }
    }
#ifdef DE_GAME_YSF
    if (a->on_ground && a->ground_kind != 10) {
        *g_gact_tick_y.flash_w = 0;
        a->prints = 0;
        a->flash_in = 0;
    }
#endif
    if (!(0.0f == a->alpha_rate)) {                                     /* fcom; test ah, 44h; jnp (NaN: steps) */
        const float v = xf32((long double)a->alpha + a->alpha_rate);
        a->alpha = v;
        /* rate > 0 (jp on 0 vs it: below or NaN the other way): to ≤ v; else to ≥ v (either NaN: neither) */
        if (0.0f < a->alpha_rate ? a->alpha_to <= v : a->alpha_to >= v) {
            a->alpha = a->alpha_to;
            a->alpha_rate = 0.0f;
        }
    }
    if (a->nudge) {
        a->nudge--;
        float h = a->heading;
        if (a == *R->player) h = xf32((long double)h - g_lens->yaw);
        a->move_v[0] = xf32(x87_fcos(h) * 0x1.47ae14p-6 + a->move_v[0]);   /* 0x448df0; (double)0.02f .rdata 0x52ff80 */
        a->move_v[2] = xf32(x87_fsin(h) * 0x1.47ae14p-6 + a->move_v[2]);   /* 0x448de0 */
    }
    if (a->dust_wait) a->dust_wait--;
    else if (a->unk_494 & 1) {
        a->unk_494 ^= 1;
        if (!a->wading && !a->under) {
            float at[3];
            at[0] = a->pos[0];
            at[2] = a->pos[2];
            a->dust_wait = 5;
            at[1] = xf32((long double)a->ground_y + 0x1.70a3d8p-3);      /* +0x400 the ground (ground_y); (double)0.18f 0x530fb0 */
#ifdef DE_GAME_YSF
            if (a->ground_kind == 13) C->dust(5, 0xa0606060u, 1, at, 0.35f, 0.32f, 0.012f, 0.0f, 0);
            else C->dust(5, 0xc0bda684u, 0, at, 0.35f, 0.32f, 0.012f, 0.0f, 0);
#else
            C->dust(5, 402, (int32_t)0xc0bda684u, 0, 2, 1, at, 0.35f, 0.32f, 0.012f, 0.0f, 0);   /* 0x52c658 0x530fa8 0x530fac */
#endif
        }
    }
    if (a->unk_47c) a->unk_47c--;
    uint8_t *const tint = (uint8_t *)&a->stats.unk_30 + 1;              /* +0x105 */
    if (*tint != 0xff) a->pulse += 4;
#ifdef DE_GAME_YSF
    a->pulse2 += 4;
    a->ticks++;
#endif
    if (a->tint_n) {
        float v = 0.0f;
        if (--a->tint_n) {
            *tint = 3;
            v = 1.0f;
        } else {
            *tint = 0xff;
            a->pulse = 0;
        }
        put_f32(&a->stats.unk_18[3], v);                                /* +0xF8, +0xF4, +0xF0, +0xEC */
        put_f32(&a->stats.unk_18[2], v);
        put_f32(&a->stats.unk_18[1], v);
        put_f32(&a->stats.unk_18[0], v);
    }
}
