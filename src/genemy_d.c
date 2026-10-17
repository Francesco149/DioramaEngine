/* genemy_d.c — per-enemy AI routines of GoActor, group D. See genemy_d.h. x87: each retail `fstp dword` forced (xf32);
 * compares as retail orders them (each one's NaN case noted). Retail's fsin / fcos wrappers FUN_00455cc0 / FUN_00455cd0
 * (stdcall, retn 4: fld the float, fsin / fcos) are inlined as x87_fsin / x87_fcos (gmath.h). The random draws
 * (random_u15, `cdq; idiv`: signed) in retail's order and count. 0x45e990 and 0x464c50 carry an SEH frame (their function
 * static's init) and a stack cookie: nothing observable outside their frames. */
#include "genemy_d.h"
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gmath.h"
#include "gupdate.h"
#include "rgoxx.h"
#include <d3dx9math.h>
#include <string.h>

static uint32_t s_fx3_once, s_fx26_once;
static float s_fx3_scale[3], s_fx26_scale[3];
genemy_d_refs g_genemy_d = { &s_fx3_once, s_fx3_scale, &s_fx26_once, s_fx26_scale };

/* PORT-DEBT(enemy-d-calls, stub, 0x4b1fd0): the projectiles (GoXx, 0x4b1fd0), the effects (0x429a20) and the sounds
 * (0x4432f0) are not ported — the port's own build spawns and plays nothing */
static void *no_fx(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                   float h, float i, int32_t j, int32_t k, int32_t l) { return 0; }
static void *no_xx(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                   float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18,
                   float f19, float f20, float f21, float f22) { return 0; }
static void no_se(int32_t id, const float *at) {}
genemy_d_calls g_genemy_d_calls = { no_fx, no_xx, no_se, no_se, no_fx, no_se, no_xx, no_xx, no_fx, no_xx, no_xx, no_xx };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define PI4 0x1.921fb6p-1                 /* .rdata 0x52fda8: (double)(float)(π/4) */
#define UP065 0x1.4ccccc0p-1              /* .rdata 0x52ff70: (double)0.65f */

static inline int32_t rnd(void) { return (int32_t)random_u15(); }

/* the target faced (inlined in each): |0x4e5b90(heading, atan2(vec z, vec x) as a float)| as a float, below π/4 (fcomp
 * test 5 jp: NaN not); the spills between (vec, the angle twice, the delta) round nothing more */
static int facing(const gplayer *a)
{
    const float t = xf32(crt_atan2(a->ai.vec[2], a->ai.vec[0]));
    const float d = xf32(__builtin_fabsl(ang_delta(a->heading, t)));
    return d < PI4;
}

/* the hover's height jittered: + (random % 50) / 100 (signed, so always 0: fild, fadd — a −0 offset becomes +0) */
static void hover_jitter(gplayer *a)
{
    a->ai.hv.off = xf32((long double)(rnd() % 50 / 100) + a->ai.hv.off);
}

/* the effect's own fields set here outside geffect's (retail offsets) */
static inline void fx_set_ptr(void *fx, uint32_t off, const void *p) { memcpy((uint8_t *)fx + off, &p, sizeof p); }
static inline void fx_set_u32(void *fx, uint32_t off, uint32_t v) { memcpy((uint8_t *)fx + off, &v, 4); }

/* FUN_004283c0 (thiscall on the effect, retn 14h; AL attach, EAX's upper bytes D3DXMatrixMultiply's): places it relative
 * to a matrix — local = identity (g_identity), its translation `at` (dwords, when given), × the yaw-pitch-roll of rot (y,
 * x, z; none: identity) × the scaling (when given), each by D3DX as retail (16-aligned temporaries); then parent (+0x164),
 * +0x160 its own transform (+0x20), attach */
uint8_t fx_attach(geffect *fx, const void *parent, const float *at, const float *rot, const float *scale, uint8_t attach)
{
    D3DXMATRIX r __attribute__((aligned(16)));
    D3DXMATRIX s __attribute__((aligned(16)));
    memcpy(&fx->local, g_identity, 64);
    if (at) memcpy(&fx->local._41, at, 12);
    if (rot)
        D3DXMatrixRotationYawPitchRoll(&r, rot[1], rot[0], rot[2]);
    else
        memcpy(&r, g_identity, 64);
    if (scale) {
        D3DXMatrixScaling(&s, scale[0], scale[1], scale[2]);
        D3DXMatrixMultiply(&r, &r, &s);
    }
    D3DXMatrixMultiply((D3DXMATRIX *)&fx->local, (const D3DXMATRIX *)&fx->local, &r);
    fx->parent = (const float *)parent;
    fx_set_ptr(fx, 0x160, &fx->xform);
    fx->attach = attach;
    return attach;
}

/* FUN_0045e990 (thiscall; EAX junk): record 0. Touch bit 6 (0x40): the effect 0x95 at its point (rot 0, −π/2 − yaw
 * (.rdata 0x52ff08, fsubr; a float), 0; the static scale, 0.8 each set once; under, 1, its stats, 0, 1, 0, 0, −1) — given:
 * drawn by the actor's matrix (fx +0x160), attach 1, fx_on — then AI state 3 held (stun) for 150, motion 307. AI state 0:
 * inits; 1: idles; 2: no sub: 0x400 for 30..59, 7 in 100 beyond 5 (fcomp test 5 jp: NaN not) sub 2 for 30..59. Past 15
 * (test 41h jnz: NaN stays): the AI reset. Within 0.75 (test 41h jnz: NaN the far test) unless in motion 7: off cooldown,
 * on the ground, facing: motion 7, sub 1 for 80, cooldown 80. Else within 3.25 (.rdata 0x531418; test 5 jp: NaN none), not
 * in motion 7, off cooldown, on the ground, 9 in 100, facing: motion 7, sub 1 for 80, cooldown 80 + random % 30 */
void enemy_ai3(gplayer *a)
{
    const genemy_d_refs *R = &g_genemy_d;
    if (a->unk_590) return;
    if (a->touch & 0x40u) {
        float v[3];
        const float yr = xf32(-0x1.921fb6p+0 - (long double)a->yaw);
        v[0] = 0.0f;
        v[1] = yr;
        v[2] = 0.0f;
        if (!(*R->fx3_once & 1u)) {
            *R->fx3_once |= 1u;
            R->fx3_scale[0] = 0.8f;                                   /* .rdata 0x52fe70 */
            R->fx3_scale[1] = 0.8f;
            R->fx3_scale[2] = 0.8f;
        }
        void *fx = g_genemy_d_calls.fx3(0x95, a->pos, v, R->fx3_scale, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
        if (fx) {
            fx_set_ptr(fx, 0x160, a->rot);
            ((geffect *)fx)->attach = 1;
            a->ai.fx_on = 1;
        }
        a->ai.state = 3;
        a->ai.unk_694 = 150;
        a->ai.stun = 1;
        chan_motion(&a->spr, 307, 0);
    }
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0);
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
        a->ai.unk_690 = 0x400;
        a->ai.unk_694 = rnd() % 30 + 30;
        if (rnd() % 100 < 7 && 5.0f < a->ai.unk_6bc) {                /* .rdata 0x5312dc */
            a->ai.unk_690 = 2;
            a->ai.unk_694 = rnd() % 30 + 30;
        }
    }
    if (a->ai.unk_6bc > 15.0) {                                       /* .rdata 0x52bf50 */
        ai_reset(a);
        return;
    }
    if (0.75f > a->ai.unk_6bc && a->spr.id != 7) {                    /* .rdata 0x52dd54 */
        if (a->ai.unk_680 != 0 || a->on_ground != 1) return;
        if (!facing(a)) return;
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 80;
        a->ai.unk_680 = 80;
        return;
    }
    if (!(a->ai.unk_6bc < 3.25)) return;
    if (a->spr.id == 7 || a->ai.unk_680 != 0 || a->on_ground != 1) return;
    if (rnd() % 1000 >= 90) return;
    if (!facing(a)) return;
    chan_motion(&a->spr, 7, 0);
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 80;
    a->ai.unk_680 = rnd() % 30 + a->ai.unk_694;
}

/* FUN_0045f660 (thiscall; EAX junk): record 4, a swimmer (under water, hovering at −0.75). spr.unk_bc set every call; t =
 * gai.target or the player. AI state 0: inits (walk and hover records 4), hover off −0.75 (.rdata 0x52fd60), unk_46f 1,
 * under 1, wading 0. 1: wanders, floats (0x453920); within 8 (fld 8.0f test 41h jnz: NaN not) state 4. 4: t below 1 HP
 * (fld1 fcomp test 41h jnz: NaN not): state 1, tick 0. Else in motion 7: aims (2), turns to dir by mv.turn, stops (wait
 * 0); else wanders; floats. Within 12.5 (.rdata 0x5312b8, double; test 5 jp: NaN not), not in motion 7, off cooldown, 1 in
 * 10: the leap — rebound 0, on the ground, motion 7, hover rise 0.125, cooldown 200, frames 0, fall 0.14, off 2.5. In
 * motion 7: frames 36..49 (unsigned) every third the spit (0x4b1fd0: kind 0x9b along vec normalized, 0.15, 0.001,
 * 0.0015, 0, 1, 0, 0, 6, π/180, 0 …); at frame 45 hover off −0.75 again */
void enemy_ai7(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    a->spr.unk_bc = 1;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 4);
        ai_hover_params(a, 4);
        a->ai.hv.off = -0.75f;
        a->unk_46f = 1;
        a->under = 1;
        a->wading = 0;
        return;
    case 1:
        ai_wander(a);
        ai_float(a);
        if (8.0f > a->ai.unk_6bc) a->ai.state = 4;                    /* .rdata 0x52d628 */
        return;
    case 4:
        break;
    default:
        return;
    }
    if (1.0f > t->stats.hp) {
        a->ai.state = 1;
        a->ai.tick = 0;
        return;
    }
    if (a->spr.id == 7) {
        ai_aim(a, 2);
        ai_face(a, a->ai.dir, a->ai.mv.turn);
        ai_stop(a, 0);
    } else
        ai_wander(a);
    ai_float(a);
    if (a->ai.unk_6bc < 12.5 && a->spr.id != 7 && a->ai.unk_680 == 0 && rnd() % 1000 < 100) {   /* id 7: on to the spit */
        a->rebound = 0;
        a->on_ground = 1;
        chan_motion(&a->spr, 7, 0);
        a->ai.hv.rise = 0.125f;                                       /* .rdata 0x52d670 */
        a->ai.unk_680 = 200;
        a->ai.frames = 0;
        a->ai.hv.fall = 0x1.1eb852p-3f;                               /* 0x53144c: 0.14f */
        a->ai.hv.off = 2.5f;                                          /* 0x530cb8 */
    }
    if (a->spr.id != 7) return;
    const uint32_t f = (uint32_t)a->ai.frames;
    if (f > 0x23 && f < 0x32 && f % 3 == 0) {
        float v[3];
        v[0] = a->ai.vec[0];
        v[1] = a->ai.vec[1];
        v[2] = a->ai.vec[2];
        vec3_normalize(v, v);
        g_genemy_d_calls.xx7(a, 1, 0x9b, a->pos[0], a->pos[1], a->pos[2], v[0], v[1], v[2], 0x1.333334p-3f,
                             0x1.0624dep-10f, 0x1.89374cp-10f, 0.0f, 1.0f, 0, 0, 6, 0x1.1df46ap-6f, 0.0f, 0.0f, 0.0f, 0.0f);
                                           /* .rdata 0x531440, 0x5311f0, 0x531444; 0x531448 */
    }
    if (a->ai.frames == 45) a->ai.hv.off = -0.75f;
}

/* FUN_00460260 (thiscall; EAX junk): record 6. AI state 0: inits, fx_on. 1: idles. 2: no sub: at frame 120 the sounds
 * 0xb5, 0xb6 at its point; sub 1 for frames 121..184 (unsigned), else 2, for 1 frame. Past 15 (fcom st(1) test 5 jp: NaN
 * the next test): off cooldown, the AI reset. Within 15 (fcompp test 5 jp: NaN none), not in motion 7, off cooldown, 1 in
 * 5, facing: frames 0, cooldown 200 and the effect 0xaf (pos, rot 0; scale 1; under, 1, its stats, 0, 1, 2, 0, −1) —
 * given: placed on the actor's matrix (at 0, 0.55, −0; rot 0; scale 1; attach 1), its +0x1cc 1 */
void enemy_ai9(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 6);
        a->ai.fx_on = 1;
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
        if (a->ai.frames == 120) {
            g_genemy_d_calls.se9a(0xb5, a->pos);
            g_genemy_d_calls.se9b(0xb6, a->pos);
        }
        const uint32_t f = (uint32_t)a->ai.frames;
        a->ai.unk_690 = f >= 0xb9 || f <= 0x78 ? 2 : 1;
        a->ai.unk_694 = 1;
    }
    if (15.0 < a->ai.unk_6bc) {
        if (a->ai.unk_680 == 0) ai_reset(a);
        return;
    }
    if (!(a->ai.unk_6bc < 15.0)) return;
    if (a->spr.id == 7 || a->ai.unk_680 != 0) return;
    if (rnd() % 1000 >= 200) return;
    if (!facing(a)) return;
    a->ai.frames = 0;
    a->ai.unk_680 = 200;
    float scale[3], rot[3], pos[3];
    scale[0] = 1.0f;                                                  /* .rdata 0x537380.. */
    scale[1] = 1.0f;
    scale[2] = 1.0f;
    rot[0] = pos[0] = 0.0f;                                           /* 0x537390.. */
    rot[1] = pos[1] = 0.0f;
    rot[2] = pos[2] = 0.0f;
    geffect *fx = g_genemy_d_calls.fx9(0xaf, pos, rot, scale, a->under, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
    if (!fx) return;
    float at[3], r0[3], s1[3];
    at[0] = 0.0f;
    at[1] = 0x1.19999ap-1f;                                           /* .rdata 0x530f64: 0.55f */
    at[2] = -0.0f;                                                    /* 0x531170 */
    r0[0] = r0[1] = r0[2] = 0.0f;
    s1[0] = s1[1] = s1[2] = 1.0f;
    fx_attach(fx, a->rot, at, r0, s1, 1);
    ((uint8_t *)fx)[0x1cc] = 1;
}

/* FUN_004605f0 (thiscall; EAX junk): record 7. AI state 0: inits; 1: idles; 2: no sub: beyond 8 (fld 8.0f test 5 jp: NaN
 * the next test) aim 0, sub 0x400 for 1..30; within 6 (fld 6.0f test 41h jnz: NaN none) 1 in 50 aim 3 (away), sub 0x400
 * for 30..89, else aim 0, sub 2 for 1. Past 15 (fcom st(1) test 5 jp: NaN the next test): the AI reset; within 15 (fcompp
 * test 5 jp: NaN none), not in motion 7, off cooldown, 9 in 100, facing: motion 7, sub 2 for 40, aim 1, the spin timer 40,
 * cooldown 120..179. Then (every state) while the timer runs (down by one): the heading turned by mv.turn × 1.75
 * (.rdata 0x531458, double; a float), dir x, z its cos, sin; every fifth (unsigned) the sound 0xdf at its point and the
 * spit (0x4b1fd0: kind 0x71 along (cos, 0, sin) of yaw, 0.15, −0.001, 0, 0, 1, 0x26, 9, 0, 0 …) */
void enemy_ai10(gplayer *a)
{
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 7);
        break;
    case 1:
        ai_idle(a);
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            if (8.0f < a->ai.unk_6bc) {                               /* .rdata 0x52d628 */
                a->ai.aim = 0;
                a->ai.unk_690 = 0x400;
                a->ai.unk_694 = rnd() % 30 + 1;
            } else if (6.0f > a->ai.unk_6bc) {                        /* 0x53116c */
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
        if (15.0 < a->ai.unk_6bc)
            ai_reset(a);
        else if (a->ai.unk_6bc < 15.0 && a->spr.id != 7 && a->ai.unk_680 == 0 && rnd() % 1000 < 90 && facing(a)) {
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 2;
            a->ai.unk_694 = 40;
            const int32_t r = rnd() % 60;
            a->ai.aim = 1;
            a->ai.timer = 40;
            a->ai.unk_680 = r + 120;
        }
        break;
    default:
        break;
    }
    if (a->ai.timer == 0) return;
    a->ai.timer = (int32_t)((uint32_t)a->ai.timer - 1u);
    const float h = xf32((long double)a->ai.mv.turn * 1.75 + a->heading);
    a->heading = h;
    a->ai.dir[0] = xf32(x87_fcos(h));
    a->ai.dir[2] = xf32(x87_fsin(a->heading));
    if ((uint32_t)a->ai.timer % 5 != 0) return;
    const float yaw = a->yaw;
    const float c = xf32(x87_fcos(yaw));
    const float s = xf32(x87_fsin(yaw));
    g_genemy_d_calls.se10(0xdf, a->pos);
    g_genemy_d_calls.xx10(a, 1, 0x71, a->pos[0], a->pos[1], a->pos[2], c, 0.0f, s, 0x1.333334p-3f, -0x1.0624dep-10f, 0.0f,
                          0.0f, 1.0f, 0x26, 9, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);   /* .rdata 0x531440, 0x531450 */
}

/* FUN_004632e0 (thiscall; EAX junk): record 0x12. AI state 0: inits; 1: idles; 2: no sub: 0x400 for 30..59, 7 in 100
 * beyond 5 (test 5 jp: NaN not) sub 2 for 30..59. Past 15 (test 41h jnz: NaN not): the AI reset (a call: on). Not in
 * motion 300 / 4: within 0.75 (test 41h jnz: NaN the far test) unless in motion 7: off cooldown, on the ground, facing:
 * motion 7, sub 1 for 80, cooldown 80, frames 0. Else within 4.5 (.rdata 0x53132c; test 41h jnz: NaN none), not in motion
 * 7, off cooldown, on the ground, 9 in 100, facing: motion 7, sub 1 for 80, frames 0, cooldown 80 + random % 30. Then
 * (every state) in motion 7 before frame 30 (unsigned), airborne, at frames 8 / 12 / 16 / 24 (.rdata 0x5314ac): the drop
 * (0x4b1fd0: 0x11, kind 0x51 along (0, −1, 0) normalized, 0.2, 0, 0.016333334, 0, 1, 0, 0, 0, 0, 2, 0, 0, 0) */
void enemy_ai21(gplayer *a)
{
    static const uint32_t at[4] = { 8, 12, 16, 24 };                  /* .rdata 0x5314ac */
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x12);
        break;
    case 1:
        ai_idle(a);
        break;
    case 2: {
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 0x400;
            a->ai.unk_694 = rnd() % 30 + 30;
            if (rnd() % 100 < 7 && 5.0f < a->ai.unk_6bc) {            /* .rdata 0x5312dc */
                a->ai.unk_690 = 2;
                a->ai.unk_694 = rnd() % 30 + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0) ai_reset(a);
        const int32_t id = a->spr.id;
        if (id == 300 || id == 4) break;
        if (0.75f > a->ai.unk_6bc && id != 7) {                       /* .rdata 0x52dd54 */
            if (a->ai.unk_680 != 0 || a->on_ground != 1 || !facing(a)) break;
            chan_motion(&a->spr, 7, 0);
            a->ai.unk_690 = 1;
            a->ai.unk_694 = 80;
            a->ai.unk_680 = 80;
            a->ai.frames = 0;
            break;
        }
        if (!(4.5f > a->ai.unk_6bc) || id == 7 || a->ai.unk_680 != 0 || a->on_ground != 1) break;
        if (rnd() % 1000 >= 90 || !facing(a)) break;
        chan_motion(&a->spr, 7, 0);
        a->ai.unk_690 = 1;
        a->ai.unk_694 = 80;
        const int32_t r = rnd() % 30;
        a->ai.frames = 0;
        a->ai.unk_680 = r + a->ai.unk_694;
        break;
    }
    default:
        break;
    }
    if (a->spr.id != 7 || (uint32_t)a->ai.frames >= 30) return;
    for (int i = 0; i < 4; i++) {
        if (a->on_ground != 0 || (uint32_t)a->ai.frames != at[i]) continue;
        float v[3];
        v[0] = 0.0f;
        v[1] = -1.0f;                                                 /* .rdata 0x52f828 */
        v[2] = 0.0f;
        vec3_normalize(v, v);
        g_genemy_d_calls.xx21(a, 0x11, 0x51, a->pos[0], a->pos[1], a->pos[2], v[0], v[1], v[2], 0x1.99999ap-3f, 0.0f,
                              0x1.0b9af8p-6f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f);
                                           /* .rdata 0x531350, 0x5314a8; 0x52eb18 */
    }
}

/* FUN_00464c50 (thiscall; EAX junk): record 0x17, a hoverer. AI state 0: inits (walk and hover records), the hover
 * jittered, unk_46f 1, fx_on. 1: idles. 2: no sub: hover 0x17 jittered; 3 in 10 with no wait: sub 0x20, else 15 in 100
 * with no wait: sub 2 — either for 10..34, the wait one more; else sub 0x20 for 10..49 (unk_46f 1 in each). Past 20 (fld
 * 20.0f test 5 jp: NaN the next test): the AI reset; within 8.5 (fld 8.5f test 41h jnz: NaN none), off cooldown, 1 in 10,
 * facing: the dive — hover off 1, fall 0.01, unk_46f 1, sub 0x800 for 90..99, cooldown 100..199, the wait the sub's
 * time; the static scale (0.4 each, set once) and the effect 0xb2 (pos, rot 0; that scale; under, 1, its stats, 0, 1, 2,
 * 0, −1) — given: placed on the actor's matrix (at 0, −0.1, 0.7; rot 0, π, 0; that scale; attach 1), its +0x1cc 1, its
 * +0x190 80. Then (state 2) in motion 1 at mark 1: wait 1 */
void enemy_ai26(gplayer *a)
{
    const genemy_d_refs *R = &g_genemy_d;
    if (a->unk_590) return;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x17);
        ai_hover_params(a, 0x17);
        hover_jitter(a);
        a->unk_46f = 1;
        a->ai.fx_on = 1;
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
        ai_hover_params(a, 0x17);
        hover_jitter(a);
        int timed;
        if (rnd() % 100 < 30 && a->ai.wait == 0) {
            a->unk_46f = 1;
            a->ai.unk_690 = 0x20;
            timed = 1;
        } else if (rnd() % 100 < 15 && a->ai.wait == 0) {
            a->unk_46f = 1;
            a->ai.unk_690 = 2;
            timed = 1;
        } else {
            a->unk_46f = 1;
            a->ai.unk_690 = 0x20;
            a->ai.unk_694 = rnd() % 40 + 10;
            timed = 0;
        }
        if (timed) {
            const int32_t n = rnd() % 25 + 10;
            a->ai.unk_694 = n;
            a->ai.wait = n + 1;
        }
    }
    if (20.0f < a->ai.unk_6bc)                                        /* .rdata 0x52eccc */
        ai_reset(a);
    else if (8.5f > a->ai.unk_6bc && a->ai.unk_680 == 0 && rnd() % 1000 < 100 && facing(a)) {   /* 0x531468 */
        a->ai.hv.off = 1.0f;
        a->ai.hv.fall = 0x1.47ae14p-7f;                               /* .rdata 0x52fe50: 0.01f */
        a->unk_46f = 1;
        a->ai.unk_690 = 0x800;
        a->ai.unk_694 = rnd() % 10 + 90;
        a->ai.unk_680 = rnd() % 100 + 100;
        a->ai.wait = a->ai.unk_694;
        if (!(*R->fx26_once & 1u)) {
            *R->fx26_once |= 1u;
            R->fx26_scale[0] = 0x1.99999ap-2f;                        /* .rdata 0x530f90: 0.4f */
            R->fx26_scale[1] = 0x1.99999ap-2f;
            R->fx26_scale[2] = 0x1.99999ap-2f;
        }
        float rot[3], pos[3];
        rot[0] = pos[0] = 0.0f;                                       /* .rdata 0x537390.. */
        rot[1] = pos[1] = 0.0f;
        rot[2] = pos[2] = 0.0f;
        geffect *fx = g_genemy_d_calls.fx26(0xb2, pos, rot, R->fx26_scale, a->under, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
        if (fx) {
            float at[3], r[3];
            at[0] = 0.0f;
            at[1] = -0x1.99999ap-4f;                                  /* .rdata 0x5314e8: −0.1f */
            at[2] = 0x1.666666p-1f;                                   /* 0x52fe6c: 0.7f */
            r[0] = 0.0f;
            r[1] = 0x1.921fb6p+1f;                                    /* 0x5312b4: (float)π */
            r[2] = 0.0f;
            fx_attach(fx, a->rot, at, r, R->fx26_scale, 1);
            ((uint8_t *)fx)[0x1cc] = 1;
            fx_set_u32(fx, 0x190, 80);
        }
    }
    if (a->spr.id == 1 && a->spr.mark == 1) a->ai.wait = 1;
}

/* the spit toward t (0x4663c0's at frame 90, 0x467250's at 55, inlined alike): v = (t x − x, y − y, t z − z) (each a
 * float; y from the actor's own, so 0 — or NaN), normalized; from (x, y + 0.65 (a float), z) */
static void spit_at(const gplayer *a, const gplayer *t, float *v, float *y)
{
    const float ay = a->pos[1];
    v[0] = xf32((long double)t->pos[0] - a->pos[0]);
    v[1] = xf32((long double)ay - a->pos[1]);
    v[2] = xf32((long double)t->pos[2] - a->pos[2]);
    vec3_normalize(v, v);
    *y = xf32((long double)a->pos[1] + UP065);
}

/* FUN_004663c0 (thiscall; EAX junk): record 0x1b, armoured but in motion 7 (stats.def 50, else 999.9, every call); t =
 * gai.target or the player. AI state 0: inits, turn0 = mv.turn, def0 = def. 1: idles. 2: no sub: within 4 (fld 4.0f test
 * 41h jnz: NaN 0x400) sub 0x10, else 0x400, for 1 frame; not in motion 7, 7 in 1000 beyond 7.5 (test 41h jnz: NaN not):
 * sub 2 for 30..89. Past 15: the AI reset; within 0.75 (test 41h jnz: NaN the far test) unless in motion 7: off cooldown,
 * on the ground, facing: motion 7, frames 0. Else within 10 (test 41h jnz: NaN none), not in motion 7, off cooldown, on
 * the ground, 5 in 100, facing: motion 7, frames 0. Then (every state) in motion 7 at frame 90 the spit (0x4b1fd0: 6, kind
 * 6 toward t, 0.25, 0.01, 0, 0, 1, 7, 10, 0, 0, 10, 0, −0.005, 0); cooldown 200, sub 1 for 200 */
void enemy_ai30(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    a->stats.def = a->spr.id == 7 ? 50.0f : 0x1.f3f334p+9f;          /* .rdata 0x531508 / 0x531410: 999.9f */
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x1b);
        a->ai.turn0 = a->ai.mv.turn;
        a->ai.def0 = a->stats.def;
        break;
    case 1:
        ai_idle(a);
        break;
    case 2:
        if (a->ai.unk_690 == 0) {
            a->ai.unk_690 = 4.0f > a->ai.unk_6bc ? 0x10 : 0x400;      /* .rdata 0x52fbc8 */
            a->ai.unk_694 = 1;
            if (a->spr.id != 7 && rnd() % 1000 < 7 && a->ai.unk_6bc > 7.5) {   /* 0x5312e0 */
                a->ai.unk_690 = 2;
                a->ai.unk_694 = rnd() % 60 + 30;
            }
        }
        if (a->ai.unk_6bc > 15.0) {
            ai_reset(a);
            break;
        }
        if (0.75f > a->ai.unk_6bc && a->spr.id != 7) {                /* .rdata 0x52dd54 */
            if (a->ai.unk_680 != 0 || a->on_ground != 1 || !facing(a)) break;
            chan_motion(&a->spr, 7, 0);
            a->ai.frames = 0;
            break;
        }
        if (!(10.0f > a->ai.unk_6bc) || a->spr.id == 7) break;       /* .rdata 0x52ec60; id 7: on to the spit's test */
        if (a->ai.unk_680 != 0 || a->on_ground != 1 || rnd() % 1000 >= 50 || !facing(a)) break;
        chan_motion(&a->spr, 7, 0);
        a->ai.frames = 0;
        break;
    default:
        break;
    }
    if (a->spr.id != 7 || a->ai.frames != 90) return;
    float v[3], y;
    spit_at(a, t, v, &y);
    g_genemy_d_calls.xx30(a, 6, 6, a->pos[0], y, a->pos[2], v[0], v[1], v[2], 0.25f, 0x1.47ae14p-7f, 0.0f, 0.0f, 1.0f, 7,
                          10, 0, 0.0f, 10.0f, 0.0f, -0x1.47ae14p-8f, 0.0f);   /* .rdata 0x52d66c, 0x52fe50; 0x52ec60, 0x531504 */
    a->ai.unk_680 = 200;
    a->ai.unk_690 = 1;
    a->ai.unk_694 = 200;
}

/* FUN_00467250 (thiscall; EAX junk): record 0x20; t = gai.target or the player. AI state 0: inits; 1: idles (a tail
 * call); 2: no sub: sub 2 for 1. Past 15 (fcom st(1) test 5 jp: NaN the next test): off cooldown, the AI reset. Within 15
 * (fcompp test 5 jp: NaN none), not in motion 7, off cooldown, 9 in 100, facing: motion 7, frames 0, cooldown 80..109.
 * Then at frame 55 the spit (0x4b1fd0: 6, kind 0xb3 toward t, 0.175, 0, 0, 0, 1, 0, 0, 0, 0, 12.5, 15, −0.001, 0) */
void enemy_ai35(gplayer *a)
{
    if (a->unk_590) return;
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
    switch (a->ai.state) {
    case 0:
        ai_init(a);
        ai_move_params(a, 0x20);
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
        a->ai.unk_690 = 2;
        a->ai.unk_694 = 1;
    }
    if (15.0 < a->ai.unk_6bc) {
        if (a->ai.unk_680 == 0) ai_reset(a);
    } else if (a->ai.unk_6bc < 15.0 && a->spr.id != 7 && a->ai.unk_680 == 0 && rnd() % 1000 < 90 && facing(a)) {
        chan_motion(&a->spr, 7, 0);
        const int32_t r = rnd() % 30;
        a->ai.frames = 0;
        a->ai.unk_680 = r + 80;
    }
    if (a->ai.frames != 55) return;
    float v[3], y;
    spit_at(a, t, v, &y);
    g_genemy_d_calls.xx35(a, 6, 0xb3, a->pos[0], y, a->pos[2], v[0], v[1], v[2], 0x1.666666p-3f, 0.0f, 0.0f, 0.0f, 1.0f, 0,
                          0, 0, 0.0f, 12.5f, 15.0f, -0x1.0624dep-10f, 0.0f);   /* .rdata 0x531330; 0x53150c, 0x52ff04, 0x531450 */
}

/* FUN_00469210 (thiscall; EAX junk): a turret (no AI state). Not in motion 7: within 12.5 (.rdata 0x5312b8, double; test 5
 * jp: NaN not), off cooldown: motion 7, frames 0, cooldown 180..239. In motion 7 at frame 32 the shot (0x4b1fd0: 0x10,
 * kind 0x78 from 0.55 (.rdata 0x531530: (double)0.55f) above its point along (cos, 0, sin) of yaw, 0.1, 0, −0.0002, 0, 1,
 * 0, 0, 3, π/30, 16, π/16, 100, 0) */
void enemy_ai42(gplayer *a)
{
    if (a->unk_590) return;
    if (a->spr.id != 7) {
        if (a->ai.unk_6bc < 12.5 && a->ai.unk_680 == 0) {
            chan_motion(&a->spr, 7, 0);
            a->ai.frames = 0;
            a->ai.unk_680 = rnd() % 60 + 180;
        }
        if (a->spr.id != 7) return;
    }
    if (a->ai.frames != 32) return;
    const float y = xf32((long double)a->pos[1] + 0x1.19999a0p-1);
    const float c = xf32(x87_fcos(a->yaw));
    const float s = xf32(x87_fsin(a->yaw));
    g_genemy_d_calls.xx42(a, 0x10, 0x78, a->pos[0], y, a->pos[2], c, 0.0f, s, 0x1.99999ap-4f, 0.0f, -0x1.a36e2ep-13f, 0.0f,
                          1.0f, 0, 0, 3, 0x1.aceea0p-4f, 16.0f, 0x1.921fb6p-3f, 100.0f, 0.0f);
                                           /* .rdata 0x530fa0, 0x531524; 0x531364, 0x52ce58, 0x531528, 0x52f934 */
}
