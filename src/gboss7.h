/* gboss7.h — GoBoss7 (Galba-Roa, the dragon knight of the Ark's lift — map 199, leg-17): its virtual update 0x4831c0 (vtable
 * 0x532950 slot 2), the AI's pick 0x482e50 with the leap's aim 0x482c80, the shot 0x481f50, the walk's point near the player
 * 0x482ab0, the melt 0x481e50 and the node walk 0x481de0 (recursive, by name), the fsin / fcos thunks 0x481db0 / 0x481dc0 and
 * the axis rotation 0x4200d0 it calls (src/gboss7.c). Its set-up 0x482310, constructor / destructors, draw 0x482930 and
 * script command 0x495af0 are src/gboss7s.c's.
 *
 * The object (pool GP_BOSS7, 0x850 bytes) is read by offset (B7_*): no struct yet; the set-up (0x482310) gives the layout:
 * ctx[3] +0x1E0 (ctx[0] the body, ctx[2] the mirror's pose), the controller +0x1F0 (t +0x260, flags +0x280), the script's
 * queue +0x2A8 (gmisc.h wg_bqueue), the volumes +0x304 (new[] the points − 1, chained after +0xA0), the six spots +0x358
 * (GoXx sub 16), the ribbons +0x7F4 (new[] 3 × 20), the mirror +0x800.
 *
 * The fight (the motion +0x2A0 = its act; +0x370 the whole sub-steps in it; the AI picks a move +0x390 at a motion's end and
 * waits +0x394: tables .rdata 0x5328ec (act) / 0x532914 (wait)): phase +0x398 0 the knight (HP 2000 Normal), at HP 0 → phase 1
 * the dragon (refilled by 0x446af0(9): 1000 HP), at HP 0 again it dies (+0x7AC the death clock, the fade +0x464, then the
 * melt +0x468 / +0x78C). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "gmisc.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rfx.h"
#include "rmesh.h"
#include "gboss1.h"   /* bs1_spin_spec */

struct rhud;

typedef struct bs7_boss { uint8_t raw[0x850]; } bs7_boss;   /* GoBoss7 (B7_* offsets in gboss7.c) */

typedef struct bs7_refs {                   /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    struct rhud *hud;                     /* 0x567788 the boss's HUD object */
    int32_t *ta_run;                      /* 0x579cf4 the time attack's clock runs */
    int32_t *won;                         /* 0x579ebc flag 253: Galba-Roa beaten */
    int32_t *boss_on;                     /* 0x579c5c a boss fight */
    float *shake_amp;                     /* 0x579960 [3] */
    int32_t *shake_n;                     /* 0x579978 */
    float *sc_death;                      /* 0x5a1310 [3] a function static: 1.5 × 3 (guard 0x5a131c bit 0) */
    float *sc_fire;                       /* 0x5a1304 [3] a function static: 2 × 3 (guard bit 1) */
    uint32_t *sc_guard;                   /* 0x5a131c */
    const float *eye;                     /* 0x5daa98 [3] the view's eye */
    uint32_t *draw_seq;                   /* 0x5e27b4 the special records' sequence */
    const float *up;                      /* .data 0x569a88 (0, 1, 0) */
    const float *fwd;                     /* .data 0x569aac (0, 0, 1) */
    const D3DMATRIX *identity;            /* .data 0x569ae0 */
    void (*draw_cb)(drawrec *r, uint32_t arg);     /* the body's record callback: retail 0x482930 (gboss7s.c) */
    void (*ribbon_cb)(drawrec *r, uint32_t arg);   /* a ribbon's: retail 0x4bb280 (rfx.c fx_ribbon_draw) */
} bs7_refs;
extern bs7_refs g_bs7;

typedef void *bs7_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                        const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (fx_spawn) */
typedef void *bs7_shot_fn(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                          float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18,
                          float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (xx_projectile) */
typedef struct bs7_calls {                  /* one per retail call site (the update aligns its frame to 16) */
    bs7_fx_fn *fx_death;                    /* 0x483ddc → 0x429a20 (208 at f_0005; depth 0x2a4) */
    void (*award)(const pstats *s);         /* 0x483dec → 0x46c9e0 (boss_award; depth 0x2a8) */
    bs7_shot_fn *shot_breath;               /* 0x484d53 → 0x4b1fd0 (act 6: kinds 86 / 87 / 88; depth 0x2cc) */
    bs7_shot_fn *shot_fire;                 /* 0x48523b → 0x4b1fd0 (acts 5 / 8: kind 144; depth 0x2cc) */
    bs7_fx_fn *fx_fire;                     /* 0x4852d5 → 0x429a20 (146; depth 0x2a4) */
    bs7_fx_fn *fx_burst;                    /* 0x485f7e → 0x429a20 (64 dying; depth 0x2a4) */
    bs7_fx_fn *fx_melt[4];                  /* 0x4863e7 (64) 0x4864eb (147) 0x486558 (149) 0x486e5c (206) → 0x429a20 (0x2a4) */
    void (*shot)(bs7_boss *o, int k);       /* 0x48447c (k 0) / 0x48543e (k 1) → 0x481f50 (boss7_shot; depth 0x274) */
    int32_t (*decal)(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind);   /* 0x4879da →
                                           * 0x431990 (shadow_decal; depth 0x28c) */
    bs7_shot_fn *shot_spit;                 /* 0x482077 → 0x4b1fd0 (in boss7_shot: kind 121; depth 0x80) */
} bs7_calls;
extern bs7_calls g_bs7_calls;

void boss7_update(bs7_boss *o);            /* FUN_004831c0 (thiscall: GoBoss7's vf8) */
void boss7_think(bs7_boss *o);             /* FUN_00482e50 (thiscall) */
void boss7_leap(bs7_boss *o);              /* FUN_00482c80 (thiscall) */
void boss7_shot(bs7_boss *o);              /* FUN_00481f50 (thiscall; EAX the projectile, unread) */
void boss7_near(bs7_boss *o);              /* FUN_00482ab0 (thiscall) */
void *boss7_melt(void *ctx, const char *name, float dy, float above, float *h, int32_t *i);   /* FUN_00481e50 (cdecl; EAX) */
void *boss7_hier(void *ctx, const char *name, const D3DMATRIX *m);   /* FUN_00481de0 (cdecl; EAX the last 0x4e67d0's: 0) */
long double boss7_fsin(float x);           /* FUN_00481db0 (stdcall, retn 4; st0) */
long double boss7_fcos(float x);           /* FUN_00481dc0 (stdcall, retn 4; st0) */
const float *mat_rot_axis(float *m, const float *v, float a);   /* FUN_004200d0 (cdecl; EAX v) */
