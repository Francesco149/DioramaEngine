/* gactidle.c — GoActor's motion select, idle, wander, hover. See gactidle.h. x87: each retail `fstp dword` forced (xf32),
 * register values kept long double; qword constants are the doubles of floats (hex floats, .rdata VAs noted), dword ones
 * floats. Each compare's NaN branch is noted where it is not the plain C one. */
#include "gactidle.h"
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactmove.h"
#include "gai.h"
#include "gmotion.h"
#include "gmath.h"
#include "gobj.h"
#include "pacer.h"
#include "rtext.h"
#include "rview.h"
#ifdef DE_GAME_YSF
#include "gactpl.h"
#include "ysf/plstate.h"
#endif

static gplayer *s_players[3];
static const float s_zero3[3];
gactidle_refs g_gactidle = { s_players, s_zero3 };

static void p_start(gchan *c, gplayer *a, int32_t k) { mot_start(c, a, k); }   /* EAX unread */
static void p_step(gchan *c, gplayer *a) { mot_step(c, a); }
gactidle_calls g_gactidle_calls = { p_start, p_start, p_step, act_motion, act_motion, act_motion, act_motion };
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
/* −1.0 for retail's `fmul` by the qword 0x52ff68: kept opaque, as gcc folds `x * -1.0` into a sign flip (a NaN keeps its
 * sign under the fmul) */
static inline long double neg1(void) { long double m = -1.0L; __asm__("" : "+t"(m)); return m; }
#define STEP ((long double)g_pacer_cfg->step)   /* flt_56A030 */
#define PI_F 0x1.921fb6p+1                      /* qword 0x5311f8 (double)(float)π */
#define TWO_PI_F 0x1.921fb6p+2                  /* qword 0x52c0a0 */
#ifdef DE_GAME_YSF
#define WET_KEEP 0x1.e66666p-1                  /* (double)0.95f */
#define WET_NEW 0x1.99999ap-5
#define RAND_1() random_scaled(1.0f)
#define VIEW_YAW (*g_ypl.view_yaw)
#else
#define WET_KEEP 0x1.f33334p-1
#define WET_NEW 0x1.99999ap-6
#define RAND_1() random_f()
#define VIEW_YAW (g_view->yaw)
#endif

/* .rdata 0x5310cc: the motion by mode (0 still, 1 walk, 2 run, 3 airborne) */
static const uint16_t s_mode_mot[4] = { 2, 0, 1, 3 };

/* FUN_0044cf40 / FUN_0044cf50: this function's sine / cosine wrappers (stdcall: fld the float, fsin / fcos, retn 4; st0 at
 * full precision) — gmath.h's x87_fsin / x87_fcos */

/* FUN_0044ec80 / YSF_00438bb0: the object matrix's rotation about y by yaw — i = ftol((3π/2 − yaw) · 128/π) (fsubr / fmul qword 0x531160,
 * 0x52f8c0; __ftol2_sse), c = cos256[i & 0xff], s = cos256[(i − 64) & 0xff]: _11 c, _13 −s, _22 1, _31 s, _33 c (in that
 * order). Retail stores c into its own argument's slot (entry ESP + 4); EAX: (i − 64) & 0xff */
uint32_t act_rot_y(gplayer *a, float yaw)
{
    const int32_t i = crt_ftol((0x1.2d97c8p+2 - (long double)yaw) * 0x1.45f306p+5);
    const float c = g_cos256[(uint32_t)i & 0xff];
    const uint32_t k = ((uint32_t)i - 64u) & 0xff;
    const float s = g_cos256[k];
    a->rot[0][0] = c;
    a->rot[0][2] = -s;                                                /* fchs */
    a->rot[1][1] = 1.0f;
    a->rot[2][0] = s;
    a->rot[2][2] = c;
    return k;
}
/* FUN_004e5f10 / YSF_00523af0 (cdecl): cur turned toward target by rate — c = ang_norm(cur) (stored; rate 0: c), t = ang_norm(target)
 * (stored), both as 14-bit steps i = ftol((x + π) · 8192/π) & 0x3fff (qword 0x539360), d = (ic − it) & 0x3fff. snap with
 * ic 0 and it 0x2000: c + rate; else with ir = ftol(rate · 8192/π): the long way round (d > 0x4000 − d) t when ir passes
 * 0x4000 − d, else c + rate; the short way t when ir passes d, else c − rate (the negation stored into retail's own
 * argument slot, entry ESP + 4). The sum (stored) above π less 2π, below π plus 2π (both stored) — retail compares with π
 * twice (a quirk: a turned yaw lands in (π − rate, 3π)) */
float ang_toward(float rate, float cur, float target, uint8_t snap)
{
    const float c = xf32(ang_norm(cur));                          /* E − 8 */
    if (rate == 0.0f) return c;                                       /* fcomp 0: test 44h jp (unequal / NaN: on) */
    const float t = xf32(ang_norm(target));                       /* E − 4 */
    const int32_t ic = crt_ftol(((long double)c + PI_F) * 0x1.45f306p+11) & 0x3fff;   /* edi */
    const int32_t it = crt_ftol(((long double)t + PI_F) * 0x1.45f306p+11) & 0x3fff;   /* eax */
    const int32_t d = (ic - it) & 0x3fff;                             /* esi */
    float r = rate;                                                   /* E + 4 */
    if (!(snap && ic == 0 && it == 0x2000)) {
        const int32_t ir = crt_ftol((long double)rate * 0x1.45f306p+11);
        const int32_t e = 0x4000 - d;                                 /* ecx; the compares signed (jle) */
        if (d > e) {
            if (ir > e) return t;
        } else {
            if (ir > d) return t;
            r = xf32((long double)rate * neg1());                     /* fmul qword 0x52ff68 */
        }
    }
    const float v = xf32((long double)c + r);                         /* E − 8 */
    if (v > PI_F) return xf32(v - TWO_PI_F);                          /* fcom π: test 41h jne (below / equal / NaN: next) */
    if (v < PI_F) return xf32(v + TWO_PI_F);                          /* fcom π: test 5 jp (below only) */
    return v;
}

/* FUN_0044fdb0 / YSF_00435d30 (AL): near the ground — 1 within 0.7 radius of the last ground position (the height difference doubled;
 * fmul qword 0x530fe8 (double)0.7f; the sum (Δx² + (2Δy)²) + Δz² stored, against r² unstored), else falling (vy < 0) with
 * the height over the ground (pos y − unk_408 − ground_y, stored) within 0.01 (under water) or 0.4 */
uint8_t act_near_ground(const gplayer *a)
{
    const float dx = xf32((long double)a->safe[0] - a->pos[0]);      /* E − 0xC */
    float dy = xf32((long double)a->safe[1] - a->pos[1]);            /* E − 0x8 */
    const float dz = xf32((long double)a->safe[2] - a->pos[2]);      /* E − 0x4 */
    dy = xf32((long double)dy + dy);
    const float r = xf32((long double)a->radius * 0x1.666666p-1);    /* E − 0x14 */
    const float l = xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz);
    if (l < (long double)r * r) return 1;                             /* fcompp: test 5 jnp (below only) */
    if (!(a->vy < 0.0f)) return 0;                                    /* fcom 0: test 41h jne (0 < vy, equal, NaN: 0) */
    const float h = xf32(((long double)a->pos[1] - a->unk_408) - a->ground_y);   /* E − 0x10 */
    float lim = 0x1.47ae14p-7f;                                       /* 0x52fe50 0.01f */
    if (!a->under && a->vy <= 0.0f) lim = 0x1.99999ap-2f;             /* fcomp 0: test 1 jne (0 < vy / NaN: kept); 0x530f90 */
    return lim >= __builtin_fabsf(h);                                 /* fcompp: test 1 jne (below / NaN: 0) */
}

/* FUN_0044cfd0 / YSF_004326e0: the hover (flying actors, unk_46f) — walking to a point (unk_448 non-zero; NaN too), the height eased
 * toward (unk_4d8 + ground_y) + unk_408 (stored) by d = pos y − it (stored): beyond 0.35 by min(|d| × 0.05, 0.016) (fmul
 * qword 0x52fea0, both stored; 0x531008), up × 2.1 (qword 0x531000), down × 1; always the sprite's bob sin(bob_t) × 0.15
 * (qword 0x52fe98), bob_t up 0.065 (qword 0x530ff8). Retail calls 0x44cf40 once more (after the target) and drops its
 * result; across both calls it keeps the actor in ECX (0x44cf40 leaves it) */
void act_hover(gplayer *a)
{
    if (a->unk_448 != 0.0f) {                                         /* fcomp 0: test 44h jnp (equal skips; NaN: on) */
        const float t = xf32(((long double)a->unk_4d8 + a->ground_y) + a->unk_408);   /* E − 4 */
        const float d = xf32((long double)a->pos[1] - t);             /* E − 4 */
        const float ad = __builtin_fabsf(d);                          /* E − 4 (stored twice) */
        if (ad > 0x1.666666p-2f) {                                    /* fcom 0.35f (0x52c658): test 41h jne (NaN: kept) */
            const float m = xf32((long double)ad * 0x1.99999ap-5);
            const float k = m > 0x1.0624dep-6f ? 0x1.0624dep-6f : m;  /* fcom: test 41h jne (at or below / NaN: m) */
            if (d < 0.0f)                                             /* fcomp 0 vs d: test 41h jne (0 ≤ d / NaN: down) */
                a->pos[1] = xf32((long double)k * 0x1.0cccccp+1 + a->pos[1]);
            else
                a->pos[1] = xf32((long double)a->pos[1] - k);         /* fsubr */
        }
    }
    a->spr_y = xf32(x87_fsin(a->bob_t) * 0x1.333334p-3);              /* 0x44cf40 */
    a->bob_t = xf32((long double)a->bob_t + 0x1.0a3d70p-4);
}

/* FUN_0044e320 / YSF_00433440: the wander (flags16c bit 4; wander not 1) in turns of 90..329 calls (random_u15 / 256 % 240 + 90, signed):
 * a new turn toggles wander_on; walking (wander_on 1) with wander 0 it picks a point (home's, x and z random in the box:
 * (max − min) · random_f + min, each stored), moving; other wander values move on that call only; standing, still. Within a
 * walking turn of wander 0: toward the point (heading atan2, speed unk_44c × 0.035, qword 0x5310d8) until within 0.3
 * (Δz² + Δx² below the qword 0x5310e0 (double)0.09f ends the turn, still) */
void act_wander(gplayer *a)
{
    if (!(a->flags16c & 0x10)) return;
    const int32_t w = a->wander.stand;                                      /* ecx */
    if (w == 1) return;
    if (a->wander.timer == 0) {
        a->wander.walking ^= 1;
        a->wander.timer = (uint32_t)((int32_t)random_u15() / 256 % 240 + 90);   /* cdq; sar 8; idiv 240 */
        if (a->wander.walking != 1) {
            a->moving = 0;
            return;
        }
        if (a->wander.stand != 0) {                                         /* re-read */
            a->moving = 1;
            return;
        }
        memcpy(a->wander.to, a->spawn, 12);                            /* dwords */
        const float u1 = xf32(RAND_1());                                  /* E − 4 */
        const float lo = a->wander.box2[0];                            /* E − 8 */
        a->wander.to[0] = xf32(((long double)a->wander.box2[3] - lo) * u1 + lo);
        const float u2 = xf32(RAND_1());                                  /* E − 8 */
        a->moving = 1;
        const float lo2 = a->wander.box2[2];                           /* E − 4 */
        a->wander.to[2] = xf32(((long double)a->wander.box2[5] - lo2) * u2 + lo2);
        return;
    }
    a->wander.timer--;
    if (a->wander.walking != 1 || w != 0) return;
    const float dx = xf32((long double)a->wander.to[0] - a->pos[0]); /* E − 8 */
    const float dz = xf32((long double)a->wander.to[2] - a->pos[2]); /* E − 4 */
    if ((long double)dz * dz + (long double)dx * dx < 0x1.70a3d8p-4) {   /* fcomp: test 5 jp (below only) */
        a->wander.timer = (uint32_t)w;                                 /* ecx: 0 */
        a->moving = 0;
        return;
    }
    a->heading = xf32(crt_atan2(dz, dx));                             /* _CIatan2 0x4fb33a (st1 dz, st0 dx); stored twice */
    a->speed = xf32((long double)a->unk_44c * 0x1.1eb852p-5);
    a->moving = 1;
}

/* FUN_0044d380 / YSF_00432830: see gactidle.h. Felghana: an achievement's spots on two maps first; the flash's kind 10 lasts 60 calls
 * more (flash_in) and flags16c bit 29 is safe from it. Frame: sub esp 4Ch, push ebx, ebp, esi (entry ESP − 0x58); edi pushed from 0x44d407 to
 * 0x44d88a (− 0x5C) — every call site's depth is in gactidle_calls. Locals (entry ESP −): 0x4B run, 0x4A spd, 0x49 fell /
 * wet, 0x48 blend / the yaw's target, 0x44 accel, 0x40 mode, 0x3C scale / h, 0x38 pitch / nb, 0x34 vx_t, 0x30 vz_t /
 * sp, 0x2C vscale / k, 0x28 vy_t / L / the turn's factor, 0x24 p, 0xC vel's x, y, z on entry. x87: retail keeps a zero
 * on the stack throughout (fldz) for its compares */
void act_motion(gplayer *a)
{
    const gactidle_refs *R = &g_gactidle;
    const gactidle_calls *C = &g_gactidle_calls;
    gchan *ch = &a->spr;
    int32_t sel = 0;                                                  /* ebp: the channel's mode */
    int32_t mode = 0;                                                 /* the moving mode: 0 still, 1 walk, 2 run */
#ifdef DE_GAME_YSF
    ypl_ach_spot(a);
#endif
    const uint8_t spd = ch->speed != 0.0f;                           /* fcom 0: test 44h jp (unequal / NaN: 1) */
    uint8_t jump = ch->can_jump;                                      /* bl */
    uint8_t fell = 0;

    if (jump && (a->unk_478 == 3 || !a->on_ground)) {
        jump = 0;
        if (a->under)
            jump = a->vy <= 0x1.99999ap-5;                            /* fcomp qword 0x52fea0: test 41h jp (NaN: 0) */
        else if (!a->on_ground && act_near_ground(a))
            jump = fell = 1;
    }

    float scale = 1.0f;                                               /* the walk's speed scale */
    float pitch = 0.0f;
    if (a->unk_448 != 0.0f) {                                         /* fcom 0: test 44h jnp (equal skips; NaN: on) */
        scale = a->unk_44c;
        const float dx = xf32((long double)a->walk_to[0] - a->pos[0]);
        const float dz = xf32((long double)a->walk_to[1] - a->pos[2]);
        const long double d2 = (long double)dz * dz + (long double)dx * dx;
        if (!(a->unk_448 >= d2)) {                                    /* fcomp: test 1 jne (below / NaN: on its way) */
            a->heading = xf32(crt_atan2(dz, dx));                     /* _CIatan2 0x4fb33a (st1 dz, st0 dx); stored twice */
        } else {
            a->heading = a->yaw;
            a->unk_448 = 0.0f;
        }
        a->moving = 1;
        if (a->flags16c & 0x20) a->ai_flags &= ~0x20u;
    }
    if (a->walk3_r2 != 0.0f) {                                        /* the same in 3D */
        scale = a->unk_44c;
        const float dx = xf32((long double)a->walk3_to[0] - a->pos[0]);
        const float dy = xf32((long double)a->walk3_to[1] - a->pos[1]);
        const float dz = xf32((long double)a->walk3_to[2] - a->pos[2]);
        const long double dx2 = (long double)dx * dx, dz2 = (long double)dz * dz;
        if (!(a->walk3_r2 >= ((long double)dy * dy + dx2) + dz2)) {   /* fcompp: test 1 jne */
            const float h2 = xf32(dx2 + dz2);
            const float s = actor_sqrt(&h2);                          /* 0x402460's table root, inlined */
            a->heading = s != 0.0f ? xf32(crt_atan2(dz, dx)) : a->yaw;   /* fcomp 0: test 44h jp (unequal / NaN: atan2) */
            pitch = xf32(crt_atan2(dy, s));
        } else {
            a->heading = a->yaw;
            a->walk3_r2 = 0.0f;
        }
        a->moving = 1;
        if (a->flags16c & 0x20) a->ai_flags &= ~0x20u;
    }

    uint8_t run = 0;
    if (a->moving) {
        run = !(a->ai_flags & 0x20);
        sel = mode = run + 1;
    }
    if (!a->on_ground && !ch->unk_ba) sel = 3;
    if (jump && (a->ai_req & 2)) {
        if (!fell) {
            a->jump_wait = (uint32_t)mot_frames(ch, 3, 0, 0) + 1u;
            a->unk_480 = 0;
        } else {
            a->jump_wait = 0;
            a->unk_480 = 1;
        }
        sel = 3;
        if (a->under) a->unk_478 = -1;                                /* retail's store, overwritten at once */
        a->unk_478 = 3;
        chan_motion(ch, 3, 0);
    }
    const int32_t m = s_mode_mot[sel];
    ch->unk_7c = m;
    ch->unk_80 = s_mode_mot[mode];
    if (spd && a->unk_478 != sel) {
        a->unk_478 = sel;
        if (ch->id != 3) chan_motion(ch, m, 0);
    }
    if (a->jump_wait != 0 && --a->jump_wait == 0) {                   /* the take-off */
        a->vy = a->jump_v;
        a->pos[1] = xf32((long double)a->jump_v + a->pos[1]);
        a->unk_480 = 1;
        if (!a->wading && !a->under) a->unk_494 |= 1;
    }
    if (ch->id == 3 && a->unk_480 <= 3) {                             /* ja (unsigned); table 0x44de8c */
        switch (a->unk_480) {
        case 0:
            ch->unk_a4 = -1;
            break;
        case 1:
            ch->unk_a4 = 2;
            if (a->vy >= 0.0f) break;                                 /* fcomp 0: test 41h jnp (0 < vy / equal; NaN: falls) */
            a->unk_480 = 2;
            C->mot_rise(ch, a, 2);
            /* fall through */
        case 2:
            ch->unk_a4 = 3;
            if (a->on_ground) {
                a->unk_480 = 3;
                C->mot_land(ch, a, 3);
                ch->unk_a4 = -1;
            }
            break;
        case 3:
            ch->unk_a4 = -1;
            break;
        }
    }
    if (ch->id == 6) {
        if (a->unk_488 != 3) {
            if (a->ai_flags & 4) {
                ch->unk_a4 = 1;
                a->unk_488 = 2;
            } else {
                a->unk_488 = 3;
                ch->unk_a4 = -1;
            }
        }
    } else
        a->unk_488 = 0;
    C->mot_run(ch, a);

    const float ovx = a->vel[0], ovz = a->vel[2];
    a->vel[0] = 0.0f;
    a->vel[2] = 0.0f;
    float vscale = 1.0f;
    float accel = 0x1.147ae2p-3f;                                     /* 0x5310c8 0.135f */
    if (a->nudge) {
        vscale = 0.75f;                                               /* 0x52dd54 */
        accel = 0x1.147ae2p-4f;                                       /* 0x5310c4 0.0675f */
    }
    const uint8_t gnd = a->on_ground;                                 /* al */
    if (!gnd) accel = xf32(x87_rt(accel) * 0.75);                /* fmul qword 0x52f928 */
    float blend = 1.0f;
    uint8_t wet = 0;
    float vx_t = 0.0f, vy_t = 0.0f, vz_t = 0.0f;
    int walk = 1;
#ifdef DE_GAME_YSF
    const uint8_t lit = a->ground_kind == 10 && (!(a->flags16c & 0x20000000) || *g_gactpl.busy_a + *g_gactpl.busy_b);
    if (lit) a->flash_in = 60;
    else if (a->ground_kind != 10 && a->flash_in) {
        a->flash_in--;
        wet = 1;
    } else if (gnd && !a->unk_46f && !spd) walk = 0;
    if (lit) {
#else
    if (a->ground_kind == 10) {
#endif
        blend = 0x1.666666p-2f;                                       /* 0x52c658 0.35f */
        wet = 1;
    }
#ifndef DE_GAME_YSF
    else if (gnd && !a->unk_46f && !spd)
        walk = 0;
#endif
    if (walk) {
        if (mode) {
            const float sp = xf32((long double)a->speed * scale * ch->speed);
            const float h = xf32(x87_fcos(pitch) * sp);                /* 0x44cf50 */
            vy_t = xf32(x87_fsin(pitch) * sp);                        /* 0x44cf40 */
            vx_t = xf32(x87_fcos(a->heading) * h);
            vz_t = xf32(x87_fsin(a->heading) * h);
            if (!a->on_ground) blend = 0x1.eb851ep-4f;                /* 0x5310c0 0.12f */
            a->walk_t = xf32((long double)a->walk_t + STEP);
        } else {
            a->walk_t = 0.0f;
            if (!gnd) blend = 0x1.99999ap-5f;                         /* 0x5307f4 0.05f: retail skips the compare below */
        }
        if (blend == 1.0f) {                                          /* fucom: test 44h jp (unequal / NaN: eased) */
            a->move_x = vx_t;
            a->move_z = vz_t;
        } else {
            const float nb = xf32(1.0L - x87_rt(blend));
            const float x = xf32((long double)a->move_x * nb + (long double)vx_t * blend);
            a->move_x = x;
            const float z = xf32((long double)nb * a->move_z + (long double)vz_t * blend);
            a->move_z = z;
            /* 0x5310bc 0.005f: fcom test 41h jne each (NaN: kept) */
            if (0x1.47ae14p-8f > __builtin_fabsf(x) && 0x1.47ae14p-8f > __builtin_fabsf(z)) {
                a->move_x = 0.0f;
                a->move_z = 0.0f;
            }
        }
        a->vel[0] = xf32((long double)a->move_x * vscale);
        if (a->unk_46f) {
            a->vy = vy_t;
            a->vy_prev = vy_t;
            a->vel[1] = xf32((long double)vy_t * vscale);
        }
        a->vel[2] = xf32((long double)vscale * a->move_z);
    }

    float p[3] = { 0.0f, 0.0f, 0.0f };
    uint8_t stop = 0;                                                 /* bl */
    if (!(a->flags16c & 0x40)) {
        p[0] = xf32((long double)a->move_v[0] + a->push_v[0]);
        p[1] = xf32((long double)a->push_v[1] + a->move_v[1]);
        p[2] = xf32((long double)a->push_v[2] + a->move_v[2]);
    } else if (!(a->flags16c & 0x2000000))
        memcpy(p, a->push_v, 12);                                     /* dwords */
    const float l = xf32(((long double)p[0] * p[0] + (long double)p[1] * p[1]) + (long double)p[2] * p[2]);
    if (l > 0x1.096bbap-3f) {                                         /* 0x5310b8 0.1296f: test 41h jne (NaN: kept) */
        const float k = xf32((long double)inv_sqrt(l) * 0x1.70a3d8p-2);   /* 0x4e2e10; qword 0x5310b0 (double)0.36f */
        p[0] = xf32((long double)p[0] * k);
        p[1] = xf32((long double)p[1] * k);
        p[2] = xf32((long double)k * p[2]);
    }
    if (!a->nudge && l < 0x1.d7dbf4p-13) stop = 1;                    /* qword 0x5310a8: test 5 jp (below only) */
    if (a->on_ground && l >= 0x1.8c7e28p-7f) a->unk_494 |= 1;         /* 0x5310a0 0.0121f: test 1 jne (below / NaN: not) */
    const float f = xf32(1.0L - 0x1.e66666p-1 * (long double)accel);  /* qword 0x531098 (double)0.95f */
    a->move_v[0] = xf32((long double)a->move_v[0] * f);
    a->move_v[1] = xf32((long double)a->move_v[1] * f);
    a->move_v[2] = xf32((long double)f * a->move_v[2]);
    const float g = xf32(1.0L - (long double)accel * 5.0);            /* qword 0x52ebe8 */
    a->push_v[0] = xf32((long double)a->push_v[0] * g);
    a->push_v[1] = xf32((long double)g * a->push_v[1]);
    a->push_v[2] = xf32((long double)g * a->push_v[2]);
    a->vel[0] = xf32((long double)p[0] + a->vel[0]);
    a->vel[1] = xf32((long double)p[1] + a->vel[1]);
    a->vel[2] = xf32((long double)p[2] + a->vel[2]);
    if (wet) {                                                        /* the velocity eased from its entry value (qword
                                                                       * 0x52fd50 (double)0.025f, 0x531090 (double)0.975f) */
        const float x = xf32((long double)ovx * WET_KEEP + (long double)a->vel[0] * WET_NEW);
        a->move_x = x;
        const float z = xf32((long double)a->vel[2] * WET_NEW + (long double)ovz * WET_KEEP);
        a->move_z = z;
        a->vel[2] = z;
        a->vel[0] = x;
    }
    if (stop) {
        a->move_v[0] = R->zero3[0];
        a->move_v[1] = R->zero3[1];
        a->move_v[2] = R->zero3[2];
        a->push_v[0] = R->zero3[0];
        a->push_v[1] = R->zero3[1];
        a->push_v[2] = R->zero3[2];
    }

    float tgt = a->heading;                                           /* the yaw's target */
    const uint8_t look = a->look;
    if (look == 0) {
        if (a == *R->players) tgt = xf32((long double)tgt - VIEW_YAW);
    } else if (look == 3) {
        tgt = a->look_yaw;
    } else {
        const gobj *o = a->look_obj;
        if (o) {
            a->look_at[0] = o->pos[0];
            a->look_at[1] = o->pos[2];
        }
        const float dz = xf32((long double)a->look_at[1] - a->pos[2]);
        const float dx = xf32((long double)a->look_at[0] - a->pos[0]);
        tgt = xf32(crt_atan2(dz, dx));                                /* _CIatan2 0x4fb33a (st1 dz, st0 dx) */
    }
    if (tgt != a->yaw) {                                              /* fucomp: test 44h jnp (equal keeps; NaN: turns) */
        const float c = run ? 0x1.666666p-2f : 0x1.70a3d8p-3f;        /* 0x52c658 0.35f / 0x531088 0.18f */
        const float r = xf32((long double)a->turn_rate * c);
        a->yaw = ang_toward(r, a->yaw, tgt, 1);
    }
    act_rot_y(a, a->yaw);
}

/* FUN_0044e4c0 / YSF_004327d0: the idle — not moving, the wander (0x44e320); with look set none of it (moving, +0x5AC, ai_req, ai_flags
 * cleared); flying (unk_46f) the hover (0x44cfd0); walking (ai_flags bit 5); then the motion select (a tail jump) */
void act_idle(gplayer *a)
{
    const gactidle_calls *C = &g_gactidle_calls;
    a->moving = 0;
    act_wander(a);
    if (a->look) {
        a->moving = 0;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        a->ai_flags = 0;
    }
    if (a->unk_46f) act_hover(a);
    a->ai_flags |= 0x20;
    C->idle_motion(a);                                                /* jmp */
}

/* FUN_00453b60 / YSF_0043b4b0: the AI's move by ai_move — 2 running, 1 walking (ai_flags bit 5), else still; the requests cleared; then the
 * motion select (a tail jump each) */
void act_ai_move(gplayer *a)
{
    const gactidle_calls *C = &g_gactidle_calls;
    const int32_t m = a->ai.move;
    if (m == 2) {
        a->moving = 1;
        a->ai_req = 0;
        a->ai_flags = 0;
        C->run_motion(a);                                             /* jmp */
    } else if (m == 1) {
        a->moving = 1;
        a->ai_flags = 0x20;
        a->ai_req = 0;
        C->walk_motion(a);                                            /* jmp */
    } else {
        a->moving = 0;
        a->ai_req = 0;
        a->ai_flags = 0;
        C->still_motion(a);                                           /* jmp */
    }
}
