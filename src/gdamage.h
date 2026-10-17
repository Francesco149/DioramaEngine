/* gdamage.h — what a landed hit does (the hit tests' callees, ghit.h): the damage rolls (0x46ce00 against a volume's owner
 * or an actor, 0x46cfd0 against the player, 0x46d1e0 against a player-side ally), the player-side hurt 0x46e930 (the
 * critical by difficulty, armor 15's block, statuses, the reaction motion and hold, sweat, blood, knock-back, the number)
 * and the actor hurt 0x46db80 (the critical, the player's hit-stop and aimed knock-back, the guard, the lift, the kinds'
 * immunities, the kill's heal, Exp and gold), the worn sword's boost gauge 0x44fea0, the popups (0x46cc50 a text over an
 * object, 0x46cd10 the damage number), the pad's rumble 0x4d3dc0, a particle's own hit 0x48fb20 and their small leaves.
 * Retail globals behind pointers (pstate through g_ps); tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gactpush.h"
#include "ghit.h"

struct IDirectInputEffect;
typedef struct gpad_fx {                  /* 0x74 bytes: a rumble cue's record (retail 0x5dae28 [..], by cue) */
    uint8_t unk_00[0x70];
    struct IDirectInputEffect *fx;        /* +0x70 its effect (0: none) */
} gpad_fx;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gpad_fx) == 0x74, "gpad_fx");
#endif

typedef struct gdamage_refs {             /* its inputs (retail addresses in the comments; pstate: g_ps, the pools: g_gobj) */
    gplayer *const *players;              /* 0x578a80 [3] */
    const int32_t *crit_tab;              /* .data 0x567ebc [diff]: a player hurt is critical when (rand32 & 0xFFFF) %
                                           * (floor(crit rate) + 100) ≤ it (difficulty 1: 2, 2: 5; [0] unread) */
    const int32_t *no_crit;               /* 0x579cf0 non-zero: no critical against the player side */
    int32_t *hurt;                        /* 0x57a01c set when the player loses HP */
    const float *dmg_mul;                 /* 0x57a144 difficulty above 0: the player side's damage × it + 1 */
    int32_t *hits;                        /* 0x579d10 the player's own hits on actors, counted */
    const int32_t *boss_on;               /* 0x579bf4 zero: kinds 72..78 (75 aside) take no damage */
    uint8_t *const *kinds;                /* 0x578a9c the actor kinds' 0x108-byte records from kind 14 (+0xE0 the sweat's
                                           * colour) */
    const uint8_t *blood;                 /* 0x5676b3 the ini's BloodyEffectLevel: above 1 a player-side hurt bleeds */
    uint32_t *crit_once;                  /* 0x5a0ae0 bit 0: crit_rgb built (0x46db80's function-local static) */
    float *crit_rgb;                      /* 0x5a0ad4 [3] 0.5 each */
    const char *critical;                 /* .rdata 0x531660 "CRITICAL" */
    float *gauge;                         /* 0x57a0c8 [4] the swords' boost gauges (rhud.h charge) */
    int32_t *full;                        /* 0x57a0d8 [4] … reached their max (rhud.h charged) */
    const int32_t *boost_fx;              /* .rdata 0x531174 [4] the full gauge's effect by sword (16, 26, 37; 0: none) */
    uint32_t *at_once;                    /* 0x5a09c0 bit 0: at built (0x44fea0's static) */
    float *at;                            /* 0x5a09b4 [3] 0, −1, −0: the full gauge's effect under the player */
    int32_t *cue;                         /* 0x569dc4 the rumble cue playing (−1: none) */
    const uint8_t *pad_on;                /* 0x569dc0 the pad is read (rinput.h) */
    const uint8_t *fx_on;                 /* 0x569dc1 the pad's rumble on (config) */
    gpad_fx *pad_fx;                      /* 0x5dae28 the cues' records */
} gdamage_refs;
extern gdamage_refs g_gdamage;

typedef void *gdm_fx_fn(int32_t id, const float *at, const float *rot, const float *scale, int32_t a5, int32_t a6,
                        const void *a7, float a8, float a9, int32_t a10, int32_t a11, int32_t a12);   /* 0x429a20 (cdecl;
                                           * a6 a10 a12 char; EAX the effect) */
typedef void *gdm_burst_fn(uint32_t a1, int32_t a2, int32_t a3, int32_t a4, float a5, const float *at, float a7, float a8,
                           float a9, float a10, float a11, float a12);   /* 0x4a9f90 (cdecl; a2 char) */

typedef struct gdamage_calls {            /* one per retail call site (rhost: retail call gates; the port-to-port ones push
                                           * their callee's entry context) */
    /* __CIpow 0x4fa9e0 (st1 the base, st0 the exponent; st0 the result, both popped) (crtm.c crt_ci_pow) */
    double (*pow_roll)(double x, double y);   /* 0x46ce60 → 0x4fa9e0 (STR, 0.66; 0x46ce00's entry − 8) */
    double (*pow_pl)(double x, double y);     /* 0x46d03a → 0x4fa9e0 (0x46cfd0's entry − 8) */
    double (*pow_ally)(double x, double y);   /* 0x46d23e → 0x4fa9e0 (0x46d1e0's entry − 8) */
    double (*pow_dn)(double x, double y);     /* 0x46c8f8 → 0x4fa9e0 (exp_dn, levels below; 0x46c8d0's entry − 8 =
                                               * 0x46c980's − 0x18) */
    double (*pow_up)(double x, double y);     /* 0x46c92f → 0x4fa9e0 (exp_up, levels above ≤ 3) */
    /* 0x46e930 (sub esp 20h; esi, edi, ebx, ebp: its call sites at entry − 0x30; 0x48fb20's at − 0x28) */
    int32_t (*pl_roll)(ghit_src *a, float atk_add, float dmg_min, int32_t crit);   /* 0x46e9e6 → 0x46cfd0 (port: entry
                                               * − 0x44) */
    int32_t (*ally_roll)(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t crit);   /* 0x46ea09 → 0x46d1e0
                                               * (port: − 0x48) */
    void (*pl_text)(ghit_tgt *t, const char *s, int32_t rgb);   /* 0x46eac1 → 0x46cc50 (port: − 0x3c) */
    void (*status_add)(int32_t bit);      /* 0x46eb96 → 0x44f620 (gplitem.c status_add; cdecl; port: entry − 0x38) */
    uint8_t (*revive)(void);              /* 0x46ec20 → 0x44ef90 (gplitem.c pl_revive; AL; port: − 0x34) */
    void (*pl_boost)(float v, int32_t scaled);   /* 0x46ec7f → 0x44fea0 (port: − 0x3c) */
    void (*pl_sweat)(gplayer *t, float ang, uint32_t rgb);   /* 0x46ed3b → 0x46cb00 (port: − 0x3c) */
    uint8_t (*pl_blood)(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                        int32_t a9, int32_t a10);   /* 0x46ed88 → 0x4aaa60 (xx_blood, ported; cdecl; a9, a10
                                           * char) */
    void (*pl_number)(int32_t v, const float *at, int32_t rgb);   /* 0x46ee32 → 0x46cd10 (port: − 0x40) */
    int32_t (*pl_phit)(void *o, int32_t a, const void *b, const void *c);   /* 0x46ee79 → 0x48fb20 (port: − 0x38) */
    /* 0x46db80 (SEH; sub esp 50h; ebx, ebp, esi, edi; the cookie: its call sites at entry − 0x70) */
    int32_t (*act_roll)(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t element, int32_t crit);
                                          /* 0x46dc38 → 0x46ce00 (port: entry − 0x8c) */
    gdm_fx_fn *guard_fx;                  /* 0x46e0c4 → 0x429a20 (fx_spawn, ported) */
    gdm_burst_fn *guard_burst;            /* 0x46e110 → 0x4a9f90 (xx_bounce_burst, ported) */
    gdm_fx_fn *guard_fx72;                /* 0x46e195 → 0x429a20 (fx_spawn, ported) */
    gdm_fx_fn *lift_fx;                   /* 0x46e2b0 → 0x429a20 (fx_spawn, ported) */
    gdm_fx_fn *float_fx;                  /* 0x46e35a → 0x429a20 (fx_spawn, ported) */
    gdm_fx_fn *crit_fx;                   /* 0x46e580 → 0x429a20 (fx_spawn, ported) */
    void (*act_text)(ghit_tgt *t, const char *s, int32_t rgb);   /* 0x46e59a → 0x46cc50 (port: − 0xb4) */
    float (*act_exp)(float exp, int32_t plv, int32_t tlv);   /* 0x46e63d → 0x46c980 (port: − 0x80) */
    void (*act_stats)(void);              /* 0x46e698 → 0x42ecf0 (pstats.c ps_update: its context − 0x74) */
    void (*act_boost)(float v, int32_t scaled);   /* 0x46e73d → 0x44fea0 (port: − 0x7c) */
    void (*act_sweat)(gplayer *t, float ang, uint32_t rgb);   /* 0x46e7b9 → 0x46cb00 (port: − 0x7c) */
    gdm_burst_fn *block_burst;            /* 0x46e86c → 0x4a9f90 (xx_bounce_burst, ported) */
    void (*act_number)(int32_t v, const float *at, int32_t rgb);   /* 0x46e8da → 0x46cd10 (port: − 0x80) */
    int32_t (*act_phit)(void *o, int32_t a, const void *b, const void *c);   /* 0x46e908 → 0x48fb20 (port: − 0x80) */
    /* 0x44fea0 (SEH; sub esp 34h; ebx, ebp, esi, edi; the cookie: entry − 0x54) */
    gdm_fx_fn *boost_fx;                  /* 0x45004c → 0x429a20 (fx_spawn, ported) */
    /* the leaves (their entry contexts) */
    void *(*text_new)(void *o);           /* 0x46cc94 → 0x490520 (gpopup.c popup_new; thiscall; 0x46cc50's entry − 0x20) */
    void (*text_set)(void *o, int32_t a, const char *s, uint32_t rgb, float scale);   /* 0x46ccf1 → 0x4901f0 (popup_set;
                                           * − 0x20) */
    void *(*num_new)(void *o);            /* 0x46cd65 → 0x490520 (popup_new; 0x46cd10's entry − 0x4c) */
    void (*num_set)(void *o, int32_t a, const char *s, uint32_t rgb, float scale);   /* 0x46cdd8 → 0x4901f0 (popup_set; − 0x4c) */
    void *(*sweat_burst)(uint32_t a1, int32_t a2, uint32_t rgb, int32_t a4, int32_t a5, int32_t a6, const float *at, float a8,
                         float a9, float a10, float a11, int32_t a12);   /* 0x46cba8 → 0x4a7dd0 (xx_dust, ported; cdecl;
                                           * 0x46cb00's entry − 0xc) */
    int32_t (*phit_start)(void *self, void *o, int32_t a, const void *b, const void *c);   /* 0x48fb39 → 0x42a260 (thiscall
                                           * on o + 0x160; 0x48fb20's entry − 4) */
} gdamage_calls;
extern gdamage_calls g_gdamage_calls;

int32_t dmg_roll(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t element, int32_t crit);   /* FUN_0046ce00
                                           * (cdecl) */
int32_t dmg_player(ghit_src *a, float atk_add, float dmg_min, int32_t crit);   /* FUN_0046cfd0 (cdecl; dmg_min unread) */
int32_t dmg_ally(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t crit);   /* FUN_0046d1e0 (cdecl) */
int32_t hurt_player(ghit_src *a, gplayer *t, gcoll_hit *h);   /* FUN_0046e930 (cdecl; 1) */
int32_t hurt_actor(ghit_src *a, gplayer *t, gcoll_hit *h);    /* FUN_0046db80 (cdecl; 0 / 1) */
void boost_add(float v, int32_t scaled);  /* FUN_0044fea0 (cdecl; scaled a char) */
void dmg_text(ghit_tgt *t, const char *s, int32_t rgb);   /* FUN_0046cc50 (usercall: t in ESI, s and rgb on the stack) */
void dmg_number(int32_t v, const float *at, int32_t rgb);   /* FUN_0046cd10 (cdecl) */
void pad_cue(int32_t k);                  /* FUN_004d3dc0 (cdecl; EAX: unread by its callers) */
int32_t particle_hit(void *o, int32_t a, const void *b, const void *c);   /* FUN_0048fb20 (thiscall, retn 0Ch) */
void sweat(gplayer *t, float ang, uint32_t rgb);   /* FUN_0046cb00 (usercall: t in ESI, ang and rgb on the stack) */
float exp_award(float exp, int32_t plv, int32_t tlv);   /* FUN_0046c980 (cdecl; st0) */
uint8_t hp_add(float d);                  /* FUN_0046c7a0 (cdecl; AL) */
void hp_hud(void);                        /* FUN_0046c760 (cdecl) */
void hit_stop(gplayer *a, int32_t d);     /* FUN_00449ac0 (thiscall, retn 4) */
struct gxx;
float xx_aim(const struct gxx *o);        /* FUN_004ae7a0 (thiscall; st0: GoXx sub 11's aim) */
