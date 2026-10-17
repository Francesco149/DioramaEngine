/* genemy_b.c — per-enemy AI routines of GoActor. See genemy_b.h. x87: each retail `fstp dword` forced (xf32); compares
 * as retail orders them (each one's NaN case noted). Retail's fsin / fcos wrappers FUN_00455cc0 / FUN_00455cd0 (stdcall,
 * retn 4: fld the float, fsin / fcos; ECX kept) are inlined as x87_fsin / x87_fcos (gmath.h). The random draws
 * (random_u15, `cdq; idiv`: signed) in retail's order and count. */
#include "genemy_b.h"
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gmath.h"
#include "rview.h"

static uint32_t s_equip_flags;
genemy_b_refs g_genemy_b = { &s_equip_flags };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */

static inline int32_t rnd(void) { return (int32_t)random_u15(); }

/* |the heading's turn to the target| (0x4e5b90 = ang_delta(heading, atan2(vec z, vec x) as a float)), a float (the
 * frame's var_4 spills) */
static float aim_err(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    return xf32(__builtin_fabsl(ang_delta(a->heading, t)));
}

/* hit (touch bit 1): mode 16, unk_694 0, the cooldown 0 then m + random % m, hit_left 0 (0x461850, 0x466890 / 0x466d70) */
static void hit_react(gplayer *a, int32_t m)
{
    if (!(a->touch & 2u)) return;
    a->ai.unk_690 = 16;
    a->ai.unk_694 = 0;
    a->ai.unk_680 = 0;
    a->ai.unk_680 = rnd() % m + m;
    a->hit_left = 0;
}

/* FUN_00461520 (thiscall; EAX junk): record 11. AI state 2: no mode yet — random % 10 < 1 and farther than 5.5 (fcomp:
 * test 5 jp, NaN not): mode 2 for 30 + random % 30, else mode 0x400 for 60. Beyond 15 (fcomp test 41h jnz; NaN stays):
 * 0x453700 (a tail call). Within 2.25 (test 41h jz), cooldown 0, on the ground, random % 1000 < 90, facing it within π/4
 * (test 5 jp): motion 7 (0x403b10), mode 1 for 80, the cooldown 120 + random % 60. From 2.25 on, the 0.9 test (fcom st(1):
 * test 41h jz) and its re-test (fcompp: test 5 jp) never pass: returns (retail's dead path kept as written) */
void enemy_ai14(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 11);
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
        if (rnd() % 10 < 1 && 5.5f < a->ai.unk_6bc) {                 /* .rdata 0x531328 */
            a->ai.unk_690 = 2;
            a->ai.unk_694 = rnd() % 30 + 30;
        } else {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = 60;
        }
    }
    if (a->ai.unk_6bc > 15.0) {                                       /* .rdata 0x52bf50 */
        ai_reset(a);                                                  /* jmp */
        return;
    }
    if (2.25f > a->ai.unk_6bc) goto roll;                             /* .rdata 0x531318 */
    if (0x1.ccccccp-1 > a->ai.unk_6bc) goto roll;                     /* .rdata 0x530f80: (double)0.9f */
    if (!(a->ai.unk_6bc < 0x1.ccccccp-1)) return;                     /* dead: never below after the test above */
    if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
    goto aim;
roll:
    if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
    if (rnd() % 1000 >= 90) return;
aim:
    if (!(aim_err(a) < PI4)) return;
    chan_motion(&a->spr, 7, 0);
    const int32_t r = rnd() % 60;
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 80;
    a->ai.unk_680 = r + 120;
}

/* FUN_00461850 (thiscall; EAX junk): record 12. Hit (touch bit 1): mode 16, cooldown 35 + random % 35. AI state 2: no
 * mode: mode 16, hit_left 0. Beyond 15: 0x453700 (a tail call). Within 7.5 (fcomp test 5 jp; NaN: the far side):
 * random % 1000 < 150, cooldown 0, on the ground, facing within π/4: mode 0x800, unk_694 and the cooldown −1. Farther:
 * random % 1000 < 7, not mode 0x800, cooldown 0: mode 2, unk_694 = the cooldown = 30 + random % 60, hit_left 0 */
void enemy_ai15(gplayer *a)
{
    if (a->unk_590) return;
    hit_react(a, 35);
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 12);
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
        a->ai.unk_690 = 16;
        a->hit_left = 0;
    }
    if (a->ai.unk_6bc > 15.0) {
        ai_reset(a);                                                  /* jmp */
        return;
    }
    if (a->ai.unk_6bc < 7.5) {                                        /* .rdata 0x5312e0 */
        if (rnd() % 1000 >= 150) return;
        if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
        if (!(aim_err(a) < PI4)) return;                              /* test 5 jp */
        a->ai.unk_690 = 0x800;
        a->ai.unk_694 = -1;
        a->ai.unk_680 = -1;
        return;
    }
    if (rnd() % 1000 >= 7) return;
    if (a->ai.unk_690 == 0x800 || a->ai.unk_680 != 0) return;
    a->ai.unk_690 = 2;
    const int32_t t = rnd() % 60 + 30;
    a->ai.unk_694 = t;
    a->ai.unk_680 = t;
    a->hit_left = 0;
}

/* FUN_00461b30 / FUN_00469480 (thiscall; EAX junk; byte-identical but the record, 13 / 0x29): AI state 0 also idle 2.
 * State 2: no mode: mode 2. Beyond 15: 0x453700 (a tail call). Within 8.5 (fcomp test 41h jnz; NaN not), cooldown 0,
 * random % 1000 < 150, facing within π/4: motion 7 (0x403b10), cooldown and wait 120, mode 1 for 90 */
static void pounce(gplayer *a, int32_t rec)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, rec);
        a->ai.idle = 2;
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) a->ai.unk_690 = 2;
    if (a->ai.unk_6bc > 15.0) {
        ai_reset(a);                                                  /* jmp */
        return;
    }
    if (!(8.5f > a->ai.unk_6bc)) return;                              /* .rdata 0x531468 */
    if (a->ai.unk_680 != 0) return;
    if (rnd() % 1000 >= 150) return;
    if (!(aim_err(a) < PI4)) return;                                  /* test 5 jp */
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_680 = 120;
    a->ai.wait = 120;
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 90;
}

void enemy_ai16(gplayer *a) { pounce(a, 13); }   /* FUN_00461b30 */
void enemy_ai44(gplayer *a) { pounce(a, 0x29); }   /* FUN_00469480 */

/* the charge (AI state 2 of 0x461d80, 0x466890, 0x466d70): no mode: mode 16 for 60 + random % 240, hit_left 0. Beyond 15
 * (fcomp test 41h jnz; NaN stays): 0x453700 (a call). Within 7.5 (test 5 jp; NaN: the far side): random % 1000 < 100,
 * cooldown 0, on the ground, facing within π/4 (test 5 jp): mode 0x800, unk_694 and the cooldown −1. Farther:
 * random % 1000 < 7 and (not mode 0x800) cooldown 0: mode 2, unk_694 = the cooldown = 30 + random % 60, hit_left 0. Then
 * in mode 0x800, not facing within π/4 (test 5 jnp: NaN too): mode, unk_694, the cooldown, hit_left 0 */
static void charge(gplayer *a)
{
    if (a->ai.unk_690 == 0) {
        a->ai.unk_690 = 16;
        a->ai.unk_694 = rnd() % 240 + 60;
        a->hit_left = 0;
    }
    if (a->ai.unk_6bc > 15.0) ai_reset(a);
    else if (a->ai.unk_6bc < 7.5) {
        if (rnd() % 1000 < 100 && a->ai.unk_680 == 0 && a->on_ground == 1 && aim_err(a) < PI4) {
            a->ai.unk_690 = 0x800;
            a->ai.unk_694 = -1;
            a->ai.unk_680 = -1;
        }
    } else if (rnd() % 1000 < 7) {
        if (a->ai.unk_690 == 0x800) goto turn;                        /* jz 0x466be2: past the mode test */
        if (a->ai.unk_680 == 0) {
            a->ai.unk_690 = 2;
            const int32_t t = rnd() % 60 + 30;
            a->ai.unk_694 = t;
            a->ai.unk_680 = t;
            a->hit_left = 0;
        }
    }
    if (a->ai.unk_690 != 0x800) return;
turn:
    if (!(aim_err(a) < PI4)) {
        a->ai.unk_690 = 0;
        a->ai.unk_694 = 0;
        a->ai.unk_680 = 0;
        a->hit_left = 0;
    }
}

/* the ride (AI state 4 of 0x461d80, 0x466890, 0x466d70) — phase 0: the record's walk parameters, the volume's flags 8
 * (not live), no gravity (+0x46F), motion 301 (0x403b10), phase 1. Phase 1 with a parent: its heading, at its point
 * moved 0.2 along the view's direction (.rdata 0x52feb8: (double)0.2f; g_view->dir) and down by unk_408 + 0.2 (each
 * step a float); the parent below 1 HP (fld1, fcomp: test 41h jz; NaN: the next test) or in its phase 1: dropped —
 * spawn the point, AI state 0, the volume live (0x88), gravity, motion 0 */
static void ride(gplayer *a, int32_t rec)
{
    if (a->ai.phase == 0) {
        ai_move_params(a, rec);
        a->coll.flags = 8;
        a->unk_46f = 1;
        chan_motion(&a->spr, 301, 0);
        a->ai.phase = 1;
        return;
    }
    if (a->ai.phase != 1 || !a->ai.parent) return;
    a->heading = a->ai.parent->heading;
    const gplayer *p = a->ai.parent;
    const float px = p->pos[0], py = p->pos[1], pz = p->pos[2];
    const long double k = 0x1.99999ap-3;
    const float y = xf32((long double)py - ((long double)a->unk_408 + k));   /* fadd st(1), st; fsubr */
    const float ox = xf32(g_view->dir[0] * k);
    const float oy = xf32(g_view->dir[1] * k);
    const float oz = xf32(k * g_view->dir[2]);
    const float x = xf32((long double)ox + px);
    a->pos[0] = x;
    const float yy = xf32((long double)oy + y);
    a->pos[1] = yy;
    const float z = xf32((long double)pz + oz);
    a->pos[2] = z;
    p = a->ai.parent;
    if (1.0f > p->stats.hp || p->ai.phase == 1) {
        a->spawn[0] = x;
        a->spawn[1] = yy;
        a->spawn[2] = z;
        a->ai.state = 0;
        a->coll.flags = 0x88;
        a->unk_46f = 0;
        chan_motion(&a->spr, 0, 0);
    }
}

/* FUN_00461d80 (thiscall; EAX junk): record 14. flags16c bit 6 follows motion 1 (set while the motion id is 1, else
 * clear; written only when it changes). AI state (unsigned; the jump table .text 0x462130) 0: inits, flags16c bit 24
 * cleared; 1: idles (a tail call); 2: the charge; 4: the ride; else nothing */
void enemy_ai17(gplayer *a)
{
    if (a->unk_590) return;
    const uint32_t f = a->flags16c;
    if (a->spr.id == 1) {
        if (!(f & 0x40u)) a->flags16c = f | 0x40u;
    } else if (f & 0x40u)
        a->flags16c = f ^ 0x40u;
    switch ((uint32_t)a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 14);
        if (a->flags16c & 0x1000000u) a->flags16c ^= 0x1000000u;
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        charge(a);
        return;
    case 4:
        ride(a, 14);
        return;
    default:
        return;
    }
}

/* FUN_00466890 / FUN_00466d70 (thiscall; EAX junk; byte-identical but the record 0x1C / 0x1D and the hit's cooldown
 * 15 / 30, jump tables .text 0x466c58 / 0x467138): hit (touch bit 1): mode 16, cooldown m + random % m. AI state as
 * 0x461d80's (0: inits, flags16c bit 24 cleared; 1 idles; 2 the charge; 4 the ride) */
static void charger(gplayer *a, int32_t rec, int32_t m)
{
    if (a->unk_590) return;
    hit_react(a, m);
    switch ((uint32_t)a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, rec);
        if (a->flags16c & 0x1000000u) a->flags16c ^= 0x1000000u;
        return;
    case 1:
        ai_idle(a);                                                   /* jmp */
        return;
    case 2:
        charge(a);
        return;
    case 4:
        ride(a, rec);
        return;
    default:
        return;
    }
}

void enemy_ai31(gplayer *a) { charger(a, 0x1c, 15); }   /* FUN_00466890 */
void enemy_ai32(gplayer *a) { charger(a, 0x1d, 30); }   /* FUN_00466d70 */

/* FUN_004675c0 (thiscall; EAX junk): record 0x21. unk_470 set; hit (touch bit 1): hit_left 0. AI state 0: inits, idle 1;
 * 1: the heading turned by mv.turn × 0.1 (.rdata 0x52fde0: (double)0.1f; a float), dir x, z its cos, sin, then idles
 * (a tail call). 2: no mode: mode 0x20 for 10 + random % (30 beyond 7 (fcomp test 41h jnz), else (NaN too) 50). Beyond
 * 15: 0x453700 (a tail call). Within 10 (test 41h jnz; NaN not), cooldown 0, on the ground, facing within 0.1308997f
 * (.rdata 0x531510, dword; test 5 jp): mode 0x800, the cooldown 45 + random % 50, unk_694 45 + random % 50, wait
 * unk_694 + random % 15 */
void enemy_ai36(gplayer *a)
{
    if (a->unk_590) return;
    const uint32_t hit = a->touch & 2u;
    a->unk_470 = 1;
    if (hit) a->hit_left = 0;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x21);
        a->ai.idle = 1;
        return;
    case 1: {
        const float h = xf32((long double)a->ai.mv.turn * 0x1.99999ap-4 + a->heading);   /* var_4 */
        a->heading = h;
        a->ai.dir[0] = xf32(x87_fcos(h));
        a->ai.dir[2] = xf32(x87_fsin(a->heading));
        ai_idle(a);                                                   /* jmp */
        return;
    }
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        const int32_t m = a->ai.unk_6bc > 7.0 ? 30 : 50;              /* .rdata 0x52d6b0 */
        a->ai.unk_690 = 0x20;
        a->ai.unk_694 = rnd() % m + 10;
    }
    if (a->ai.unk_6bc > 15.0) {
        ai_reset(a);                                                  /* jmp */
        return;
    }
    if (!(10.0f > a->ai.unk_6bc)) return;                             /* .rdata 0x52ec60 */
    if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
    if (!(aim_err(a) < 0x1.0c1524p-3f)) return;
    a->ai.unk_690 = 0x800;
    a->ai.unk_680 = rnd() % 50 + 45;
    a->ai.unk_694 = rnd() % 50 + 45;
    a->ai.wait = rnd() % 15 + a->ai.unk_694;
}

/* the hover's height jittered: + (random % 50) / 100 (signed, so always 0: fild, fadd — a −0 offset becomes +0) */
static void hover_jitter(gplayer *a)
{
    a->ai.hv.off = xf32((long double)(rnd() % 50 / 100) + a->ai.hv.off);
}

/* FUN_004680e0 (thiscall; EAX junk): record 0x24, a hovering enemy. Hit (touch bits 1 or 6): hit_left 0; in AI state 1:
 * 0x453730; hovering (+0x46F): motion 4 (0x403b10), down, mode 1 — else down; unk_694 100, the cooldown 100 + random %
 * 100 (the one draw after the motion). AI state 0: inits, the record's walk and hover parameters, the hover jittered,
 * hovering. 1: unless equip bit 11, within 10 (.rdata 0x52ec60; fcomp test 41h jnz, NaN not): 0x453730; down; stops
 * (0x453a20, wait 1). 2: no mode: the hover parameters (jittered), hovering; random % 50 < 30 with wait 0: mode, n =
 * 5 + random % 12, wait n + 1 — else mode, n = 10 + random % 40 (mode 0x20 with equip bit 11, else 0x800); unk_694 n;
 * the attack 0x453a50(n, 40, 0, 1, 0.35, hz −0.25, 0, 0, 0, 0). Then beyond 20 (.rdata 0x52eccc; fcomp test 5 jp):
 * 0x453700 (a tail call) */
void enemy_ai39(gplayer *a)
{
    if (a->unk_590) return;
    if (a->touch & 0x42u) {
        a->hit_left = 0;
        if (a->ai.state == 1) ai_reset2(a);
        int32_t r;
        if (a->unk_46f) {
            chan_motion(&a->spr, 4, 0);
            a->unk_46f = 0;
            r = rnd();
            a->ai.unk_690 = 1;
        } else {
            a->unk_46f = 0;
            r = rnd();
        }
        a->ai.unk_694 = 100;
        a->ai.unk_680 = r % 100 + 100;
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x24);
        ai_hover_params(a, 0x24);
        hover_jitter(a);
        a->unk_46f = 1;
        return;
    case 1:
        if (!(*g_genemy_b.equip_flags & 0x800u) && 10.0f > a->ai.unk_6bc) ai_reset2(a);
        a->unk_46f = 0;
        ai_stop(a, 1);
        return;
    case 2:
        break;
    default:
        return;
    }
    if (a->ai.unk_690 == 0) {
        ai_hover_params(a, 0x24);
        hover_jitter(a);
        a->unk_46f = 1;
        int32_t n;
        if (rnd() % 50 < 30 && a->ai.wait == 0) {
            a->ai.unk_690 = (*g_genemy_b.equip_flags & 0x800u) ? 0x20 : 0x800;
            n = rnd() % 12 + 5;
            a->ai.wait = n + 1;
        } else {
            a->ai.unk_690 = (*g_genemy_b.equip_flags & 0x800u) ? 0x20 : 0x800;
            n = rnd() % 40 + 10;
        }
        a->ai.unk_694 = n;
        ai_attack(a, n, 40.0f, 0.0f, 1.0f, 0.35f, -0.25f, 0.0f, 0.0f, 0, 0);   /* .rdata 0x52ddbc, 0x52c658, 0x5311b8 */
    }
    if (20.0f < a->ai.unk_6bc) {
        ai_reset(a);                                                  /* jmp */
        return;
    }
}
