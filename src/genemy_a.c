/* genemy_a.c — per-enemy AI routines of GoActor, group A. See genemy_a.h. x87: each retail `fstp dword` forced (xf32);
 * compares as retail orders them (each one's NaN case noted where it decides). RNG draws (random_u15, cdq / idiv: signed
 * remainders) in retail's order and count. */
#include "genemy_a.h"
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gmath.h"
#include "rhud.h"
#include "rview.h"

static uint32_t s_equip_flags;
static int32_t s_boss_on;
genemy_a_refs g_genemy_a = { &s_equip_flags, &s_boss_on };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define QUARTER_PI_F 0x1.921fb6p-1        /* .rdata 0x52fda8: (double)(float)(π/4) */

static inline int32_t rnd(int32_t m) { return (int32_t)random_u15() % m; }

/* the player ahead (inlined in each): |0x4e5b90(heading, atan2(vec z, vec x))| — the angle, the delta, its fabs each stored
 * as a float — below π/4 (fcomp test 5: NaN not ahead) */
static int facing(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    const float d = __builtin_fabsf(ang_delta(a->heading, t));
    return d < QUARTER_PI_F;
}

/* hit (touch bit 1; inlined in 0x457400, 0x457b00 with m 30, 0x4587d0 with 35): sub 0x10 untimed, the cooldown m +
 * random % m, hit_left 0 */
static void hurt(gplayer *a, int32_t m)
{
    if (!(a->touch & 2u)) return;
    a->ai.unk_690 = 0x10;
    a->ai.unk_694 = 0;
    a->ai.unk_680 = 0;
    a->ai.unk_680 = rnd(m) + m;
    a->hit_left = 0;
}

/* state 2 of 0x457400 and 0x457b00 (inlined in each, byte-alike): no sub: 0x10 for 60..299 frames (hit_left 0). Past 15
 * (fcomp test 41h: NaN stays) the AI resets (0x453700); within 7.5 (test 5 jp: NaN the far side) 1 in 10 (random % 1000 <
 * 100), off cooldown, on the ground, the player ahead: sub 0x800 untimed, cooldown −1; else 7 in 1000, not in 0x800, off
 * cooldown: sub 2 for 30..89 frames (the cooldown alike, hit_left 0). In 0x800, the player no longer ahead (NaN too): sub,
 * timer, cooldown, hit_left 0 */
static void watch(gplayer *a)
{
    if (a->ai.unk_690 == 0) {
        a->ai.unk_690 = 0x10;
        a->ai.unk_694 = rnd(240) + 60;
        a->hit_left = 0;
    }
    if (a->ai.unk_6bc > 15.0)                                         /* .rdata 0x52bf50 */
        ai_reset(a);
    else if (a->ai.unk_6bc < 7.5) {                                   /* 0x5312e0 */
        if (rnd(1000) < 100 && a->ai.unk_680 == 0 && a->on_ground == 1 && facing(a)) {
            a->ai.unk_690 = 0x800;
            a->ai.unk_694 = -1;
            a->ai.unk_680 = -1;
        }
    } else if (rnd(1000) < 7 && a->ai.unk_690 != 0x800 && a->ai.unk_680 == 0) {   /* in 0x800: straight to the check */
        a->ai.unk_690 = 2;
        const int32_t t = rnd(60) + 30;
        a->ai.unk_694 = t;
        a->ai.unk_680 = t;
        a->hit_left = 0;
    }
    if (a->ai.unk_690 != 0x800 || facing(a)) return;                  /* test 5 jnp */
    a->ai.unk_690 = 0;
    a->ai.unk_694 = 0;
    a->ai.unk_680 = 0;
    a->hit_left = 0;
}

/* the hover's height jittered: off += (random % 50) / 100 (fild: always 0 — the integer division) */
static void hover_jitter(gplayer *a)
{
    a->ai.hv.off = xf32((long double)(rnd(50) / 100) + a->ai.hv.off);
}

/* FUN_00457400 (thiscall): record 47; hit and state 2 as watch(). State 0: init, flags16c bit 24 cleared. State 4 rides
 * `parent`: phase 0 sets up (record 47, coll flags 8, unk_46f 1, motion 301, phase 1); phase 1 takes the parent's heading,
 * pos = its pos + view dir × 0.2 (.rdata 0x52feb8: (double)0.2f), y less (unk_408 + 0.2) — then, the parent dying (hp below
 * 1: fld1 fcomp test 41h jz; NaN: the phase test) or in its own phase 1, drops off: spawn = pos, state 0, coll flags 0x88,
 * unk_46f 0, motion 0, flags16c bit 24 toggled. States above 4 (unsigned) / 3: nothing */
void enemy50_ai(gplayer *a)
{
    if (a->unk_590) return;
    hurt(a, 30);
    switch ((uint32_t)a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 47);
        if (a->flags16c & 0x1000000u) a->flags16c ^= 0x1000000u;
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        watch(a);
        return;
    case 4:
        break;
    default:
        return;
    }
    if (a->ai.phase == 0) {
        ai_move_params(a, 47);
        a->coll.flags = 8;
        a->unk_46f = 1;
        chan_motion(&a->spr, 301, 0);
        a->ai.phase = 1;
        return;
    }
    if (a->ai.phase != 1 || !a->ai.parent) return;
    a->heading = a->ai.parent->heading;
    const gplayer *l = a->ai.parent;
    const float lx = l->pos[0], ly = l->pos[1], lz = l->pos[2];
    const long double k = 0x1.99999ap-3;
    const float y1 = xf32((long double)ly - ((long double)a->unk_408 + k));
    const float cx = xf32((long double)g_view->dir[0] * k);
    const float cy = xf32((long double)g_view->dir[1] * k);
    const float cz = xf32(k * g_view->dir[2]);
    const float x = xf32((long double)cx + lx);
    a->pos[0] = x;
    const float y = xf32((long double)cy + y1);
    a->pos[1] = y;
    const float z = xf32((long double)lz + cz);
    a->pos[2] = z;
    l = a->ai.parent;
    if (!(1.0f > l->stats.hp) && l->ai.phase != 1) return;
    a->spawn[0] = x;
    a->spawn[1] = y;
    a->spawn[2] = z;
    a->ai.state = 0;
    a->coll.flags = 0x88;
    a->unk_46f = 0;
    chan_motion(&a->spr, 0, 0);
    a->flags16c ^= 0x1000000u;
}

/* FUN_004578f0 (thiscall): record 48. State 2, no sub: beyond 5 (fld 5.0f fcomp test 5 jp; NaN: the next test) sub 0x400
 * for 1..30 frames; within 3 (fld 3.0f test 41h jnz; NaN: none) 1 in 50 (random % 1000 < 20) sub 0x400 aiming 3 (away from
 * the player) for 30..89 frames, else sub 2 for 1 frame. Past 15 (test 41h jnz: NaN stays): the AI reset (a tail call) */
void enemy51_ai(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 48);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        if (5.0f < a->ai.unk_6bc) {                                   /* .rdata 0x5312dc */
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd(30) + 1;
        } else if (3.0f > a->ai.unk_6bc) {                            /* 0x531298 */
            if (rnd(1000) < 20) {
                a->ai.aim = 3;
                a->ai.unk_690 = 0x400;
                a->ai.unk_694 = rnd(60) + 30;
            } else {
                a->ai.unk_690 = 2;
                a->ai.unk_694 = 1;
            }
        }
    }
    if (a->ai.unk_6bc > 15.0) ai_reset(a);                            /* jmp */
}

/* FUN_00457b00 (thiscall): record 49; hit and state 2 as watch(); unk_470 = (the motion is 1), every call before the
 * state */
void enemy52_ai(gplayer *a)
{
    if (a->unk_590) return;
    hurt(a, 30);
    a->unk_470 = a->spr.id == 1;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 49);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        watch(a);
        return;
    default:
        return;
    }
}

/* FUN_00457e70 (thiscall): a hoverer (unk_46f), records 52 (hover 36 in state 2). State 0: init, the hover jittered,
 * unk_46f 1. State 1: unless calmed (equip bit 11), within 10 (fld 10.0f test 41h jnz: NaN not) alerted (0x453730); unk_46f
 * 0, stops (wait 1). State 2, no sub: hover 36 jittered, unk_46f 1, sub 0x800 (calmed: 0x20) — 3 in 5 (random % 50 < 30)
 * with no wait: for 5..16 frames, the wait one more; else 10..49 — and the attack (0x453a50: that many, 40, 0, 1, r 0.35,
 * orbit −0.25, 0, 0). Past 20 (fld 20.0f test 5 jp: NaN stays): the AI reset (a tail call) */
void enemy55_ai(gplayer *a)
{
    const genemy_a_refs *R = &g_genemy_a;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 52);
        ai_hover_params(a, 52);
        hover_jitter(a);
        a->unk_46f = 1;
        return;
    case 1:
        if (!(*R->equip_flags & 0x800u) && 10.0f > a->ai.unk_6bc) ai_reset2(a);   /* .rdata 0x52ec60 */
        a->unk_46f = 0;
        ai_stop(a, 1);
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        ai_hover_params(a, 36);
        hover_jitter(a);
        int32_t n;
        if (rnd(50) < 30 && a->ai.wait == 0) {
            a->unk_46f = 1;
            a->ai.unk_690 = (*R->equip_flags & 0x800u) ? 0x20 : 0x800;
            n = rnd(12) + 5;
            a->ai.wait = n + 1;
        } else {
            a->unk_46f = 1;
            a->ai.unk_690 = (*R->equip_flags & 0x800u) ? 0x20 : 0x800;
            n = rnd(40) + 10;
        }
        a->ai.unk_694 = n;
        ai_attack(a, n, 40.0f, 0.0f, 1.0f, 0.35f, -0.25f, 0.0f, 0.0f, 0, 0);   /* .rdata 0x52ddbc, 0x52c658, 0x5311b8 */
    }
    if (20.0f < a->ai.unk_6bc) ai_reset(a);                           /* 0x52eccc; jmp */
}

/* FUN_004587d0 (thiscall): record 57; hit with m 35. State 2: no sub: 0x10 untimed (hit_left 0). Past 15 (test 41h: NaN
 * stays): the AI reset (a tail call); within 7.5 (test 5 jp: NaN the far side) 15 in 100, off cooldown, on the ground, the
 * player ahead: sub 0x800 untimed, cooldown −1; else 7 in 1000, not in 0x800, off cooldown: sub 2 for 30..89 frames */
void enemy60_ai(gplayer *a)
{
    if (a->unk_590) return;
    hurt(a, 35);
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 57);
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        a->ai.unk_690 = 0x10;
        a->hit_left = 0;
    }
    if (a->ai.unk_6bc > 15.0) {
        ai_reset(a);                                                  /* jmp */
        return;
    }
    if (a->ai.unk_6bc < 7.5) {
        if (rnd(1000) < 150 && a->ai.unk_680 == 0 && a->on_ground == 1 && facing(a)) {
            a->ai.unk_690 = 0x800;
            a->ai.unk_694 = -1;
            a->ai.unk_680 = -1;
        }
        return;
    }
    if (rnd(1000) < 7 && a->ai.unk_690 != 0x800 && a->ai.unk_680 == 0) {
        a->ai.unk_690 = 2;
        const int32_t t = rnd(60) + 30;
        a->ai.unk_694 = t;
        a->ai.unk_680 = t;
        a->hit_left = 0;
    }
}

/* FUN_0045f270 (thiscall): a boss (record 2). Hit: timer 60; while it runs (down by one) spr.unk_bc 1, else 0. State 0:
 * init, idle 2 (stands), the boss fight on. State 2: no sub: 0x400 for 30..59 frames. On the ground and on either of two
 * spots (within 0.5 of (0.234, −9.825) or (1.474, −10.206): squared distances as floats, fcom 0.25 test 1 jz; NaN not) or
 * the player's ground 0.75 or more above its own (test 1 jnz: NaN not): 3 in 100 a hop (vy 0.25, pos y + 0.25, off the
 * ground, spr.unk_ba 1). Past 15: the AI reset; within 2 (test 41h jnz: NaN not), off cooldown, not in motion 7 / 8, 3 in
 * 100, the player ahead: frames 0, motion 8, cooldown 45, sub 2 for 45 frames. Then (every state) in state 2 with hp changed
 * (fucompp test 44h jnp: NaN changed): bar_hp = hp, the boss bar (HUD objs[2]: owner id, flags 6, hp, max) */
void enemy5_ai(gplayer *a)
{
    const genemy_a_refs *R = &g_genemy_a;
    if (a->unk_590) return;
    if (a->touch & 2u) a->ai.timer = 60;
    if (a->ai.timer) {
        a->ai.timer--;
        a->spr.unk_bc = 1;
    } else
        a->spr.unk_bc = 0;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 2);
        a->ai.idle = 2;
        *R->boss_on = 1;
        break;
    case 1:
        ai_idle(a);
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd(30) + 30;
        }
        if (a->on_ground) {
            const float x1 = xf32(0x1.df3b64p-3 - (long double)a->pos[0]);    /* .rdata 0x531438: (double)0.234f */
            const float z1 = xf32(-0x1.3a6666p+3 - (long double)a->pos[2]);   /* 0x531430: (double)−9.825f */
            const float x2 = xf32(0x1.795810p+0 - (long double)a->pos[0]);    /* 0x531428: (double)1.474f */
            const float z2 = xf32(-0x1.46978ep+3 - (long double)a->pos[2]);   /* 0x531420: (double)−10.206f */
            int hop;
            const float d1 = xf32((long double)z1 * z1 + (long double)x1 * x1);
            if (d1 <= 0.25f)                                          /* .rdata 0x52d66c */
                hop = 1;
            else {
                const float d2 = xf32((long double)z2 * z2 + (long double)x2 * x2);
                if (d2 <= 0.25f)
                    hop = 1;
                else {
                    const float dy = xf32((long double)(*g_gai.player)->ground_y - a->ground_y);
                    hop = dy >= 0.75f;                                /* 0x52dd54 */
                }
            }
            if (hop && rnd(1000) < 30) {
                a->vy = 0.25f;
                a->pos[1] = xf32((long double)a->pos[1] + 0.25);      /* 0x52ec78 */
                a->on_ground = 0;
                a->spr.unk_ba = 1;
            }
        }
        if (a->ai.unk_6bc > 15.0)
            ai_reset(a);
        else if (2.0f > a->ai.unk_6bc && a->ai.unk_680 == 0 && a->spr.id != 7 && a->spr.id != 8 && rnd(1000) < 30 &&
                 facing(a)) {                                         /* 0x52eb18 */
            a->ai.frames = 0;
            chan_motion(&a->spr, 8, 0);
            a->ai.unk_680 = 45;
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 45;
        }
        break;
    default:
        break;
    }
    if (a->ai.state != 2 || a->stats.hp == a->ai.bar_hp) return;
    a->ai.bar_hp = a->stats.hp;
    hud_set(&g_hud.objs[2], a->id, 6, a->stats.hp, a->stats.max_hp);   /* retail 0x567788 */
}

/* FUN_00460a30 (thiscall): a hoverer, record 8. Hit or touch bit 6 (0x42): hit_left 0, alerted from state 1 (0x453730);
 * hovering: motion 4 then unk_46f 0, cooldown 180, timer 100, sub 1; else unk_46f 0, cooldown 180, timer 100, motion 300.
 * State 0: init (records 8), the hover jittered, unk_46f 1. State 2, no sub: hover 8 jittered, unk_46f 1, sub 0x20 — 3 in
 * 5 with no wait: for 10..34 frames, the wait one more; else 10..49. Past 20 (test 5 jp: NaN stays): the AI reset; beyond
 * 2.5 and within 6.5 (test 5 jp each: NaN not), off cooldown, 1 in 10, the player ahead: the dive — hover off 1.25, fall
 * 0.15, unk_46f 1, sub 0x800 for 90..99 frames, cooldown 100..199, the attack (0x453a50: the timer − 5, 30, 0, 1, r 0.4,
 * orbit 0, 0.25, 0). Then (state 2) in motion 1 at mark 1: wait 1 */
void enemy11_ai(gplayer *a)
{
    if (a->unk_590) return;
    if (a->touch & 0x42u) {
        a->hit_left = 0;
        if (a->ai.state == 1) ai_reset2(a);
        if (a->unk_46f) {
            chan_motion(&a->spr, 4, 0);
            a->unk_46f = 0;
            a->ai.unk_680 = 180;
            a->ai.unk_694 = 100;
            a->ai.unk_690 = 1;
        } else {
            a->unk_46f = 0;
            a->ai.unk_680 = 180;
            a->ai.unk_694 = 100;
            chan_motion(&a->spr, 300, 0);
        }
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 8);
        ai_hover_params(a, 8);
        hover_jitter(a);
        a->unk_46f = 1;
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        ai_hover_params(a, 8);
        hover_jitter(a);
        if (rnd(50) < 30 && a->ai.wait == 0) {
            a->unk_46f = 1;
            a->ai.unk_690 = 0x20;
            const int32_t n = rnd(25) + 10;
            a->ai.unk_694 = n;
            a->ai.wait = n + 1;
        } else {
            a->unk_46f = 1;
            a->ai.unk_690 = 0x20;
            a->ai.unk_694 = rnd(40) + 10;
        }
    }
    if (20.0f < a->ai.unk_6bc)                                        /* .rdata 0x52eccc */
        ai_reset(a);
    else if (2.5f < a->ai.unk_6bc && a->ai.unk_6bc < 6.5 && a->ai.unk_680 == 0 && rnd(1000) < 100 && facing(a)) {
        a->ai.hv.off = 1.25f;                                         /* 0x530cb8, 0x531460, 0x531084 */
        a->ai.hv.fall = 0.15f;                                        /* 0x531440 */
        a->unk_46f = 1;
        a->ai.unk_690 = 0x800;
        a->ai.unk_694 = rnd(10) + 90;
        a->ai.unk_680 = rnd(100) + 100;
        ai_attack(a, a->ai.unk_694 - 5, 30.0f, 0.0f, 1.0f, 0.4f, 0.0f, 0.25f, 0.0f, 0, 0);   /* 0x5313f8, 0x530f90, 0x52d66c */
    }
    if (a->spr.id == 1 && a->spr.mark == 1) a->ai.wait = 1;
}
