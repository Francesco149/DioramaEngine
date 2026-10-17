/* genemy_c.h — per-enemy AI routines of GoActor, group C (each one kind's AI state, thiscall on the actor; the template
 * state's update calls it through a gate, gactor.c g_actor_shells: named here by that actor state), and the helpers they
 * and their kin share: an enemy's stats from its record and level (0x42f5e0: the curves, the difficulty, the champion
 * roll), the actor's placement on the ground (0x44a590, with its water probes), the take-off hop, the degrees → radians
 * of the scripts, the counters (Emel, gold), the effects' end by owner, the XZ unit vector, the children count. Retail
 * globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct gestat_rec {               /* an enemy record (gai.h gai_rec, 0x108 bytes: the table 0x578a9c) as 0x42f5e0
                                           * reads it */
    uint8_t unk_000[0x20];
    float atk_mul, atk_add;               /* +0x20 stats.unk_10 = mul × level + add */
    uint8_t unk_028[0x14];
    float res[4];                         /* +0x3C → stats.unk_18[0..3] (a champion: 1, its element's −0.05) */
    uint8_t unk_04c[3];
    uint8_t b4f;                          /* +0x4F → stats byte +0x104 */
    uint8_t unk_050[0x78];
    float hp_k, str_k, def_k;             /* +0xC8 the curves' scale: 2^((k − 50) / 20) (50: ×1; also gai_rec.hv's tail) */
    uint8_t unk_0d4[4];
    float gold_k, exp_k;                  /* +0xD8 */
    uint8_t unk_0e0[8];
    uint32_t level;                       /* +0xE8 the level when the caller passes 0 */
    uint8_t unk_0ec[0x1c];
} gestat_rec;

typedef struct gestat_curve {             /* retail 0x578ac0 (inside pcurve 0x578aa0): the enemies' stats at level 1 / 60 */
    float hp[2], str[2], def[2];          /* +0x00 */
    float unk[2];                         /* +0x18 (unread) */
    float exp[2];                         /* +0x20 */
} gestat_curve;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gestat_rec) == 0x108 && __builtin_offsetof(gestat_rec, res) == 0x3c && __builtin_offsetof(gestat_rec, b4f) == 0x4f &&
               __builtin_offsetof(gestat_rec, hp_k) == 0xc8 && __builtin_offsetof(gestat_rec, gold_k) == 0xd8 &&
               __builtin_offsetof(gestat_rec, level) == 0xe8, "gestat_rec");
_Static_assert(sizeof(gestat_curve) == 0x28 && __builtin_offsetof(gestat_curve, exp) == 0x20, "gestat_curve");
#endif

typedef struct genemy_c_refs {            /* their other inputs (retail addresses in the comments; the records 0x578a9c and
                                           * the player 0x578a80 through g_gai, the pools / kinds / 0x579bfc through g_gobj) */
    const uint8_t *no_exit;               /* 0x577d05 (genv_refs.no_exit): the twins and 63 stand still (wait 1) */
    gplayer *const *players;              /* 0x578a80 [3] */
    int32_t *near_a, *near_b;             /* 0x579c14 / 0x579c18 the twins' (71 / 72): their sub action a close one (0x10, 2) */
    float *carry_a, *carry_b;             /* 0x57a120 / 0x57a124 the twins' HP, taken back at a re-init (≥ 1) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (62's init; 0x42f5e0's boss terms) */
    int32_t *c68;                         /* 0x579c68 (62's init sets 1) */
    const int32_t *bf4;                   /* 0x579bf4 (gactor's AS_BF4 flag): 62's z clamped */
    const int32_t *difficulty;            /* 0x579c2c pstate.difficulty (0..2; 0: no difficulty terms) */
    const int32_t *map;                   /* 0x579930 gvisit.map (89: record 12 at level 26) */
    const int32_t *flags;                 /* 0x579ac8 [3] the scripts' flags 0..2 (each > −1: a champion element) */
    const gestat_curve *curve;            /* 0x578ac0 */
    int32_t *emel;                        /* 0x579c74 pstate.emel */
    int32_t *gold;                        /* 0x579a90 pstate.stats.gold */
    const float *down;                    /* 0x5677cc (.data: 0, −50, 0) the ground probe */
    const float *probe;                   /* 0x5677d8 (.data: 0, 50, 0) the water probe's offset */
} genemy_c_refs;
extern genemy_c_refs g_genemy_c;

typedef struct genemy_c_calls {           /* the unported callee, one per retail call site (rhost: retail call gates): __CIpow
                                           * 0x4fa9e0 (st1 the base, st0 the exponent; st0 the result, both popped) in
                                           * 0x42f5e0, every site at ESP = ((entry ESP − 4) & ~0x3F) − 0x40 (push ebp; the
                                           * frame aligned to 64; sub esp 34h; push ebx, esi, edi). (crtm.c crt_ci_pow) */
    double (*pow_hp)(double x, double y);    /* 0x42f6a8 → 0x4fa9e0 (2, (hp_k − 50) / 20) */
    double (*pow_str)(double x, double y);   /* 0x42f719 → 0x4fa9e0 */
    double (*pow_def)(double x, double y);   /* 0x42f78a → 0x4fa9e0 */
    double (*pow_exp)(double x, double y);   /* 0x42f7fb → 0x4fa9e0 */
    double (*pow_lv)(double x, double y);    /* 0x42f875 → 0x4fa9e0 (5, level / 15) */
    double (*pow_gold)(double x, double y);  /* 0x42f8ca → 0x4fa9e0 */
    /* the enemy stats' port, reaching those gates (rhost: its entry context — the caller's entry ESP − the call's depth) */
    void (*stats_twin)(gplayer *a, uint32_t rec, uint32_t level);   /* 0x4564b6 / 0x456816 → 0x42f5e0 (the twins' entry − 0x30) */
    void (*stats_62)(gplayer *a, uint32_t rec, uint32_t level);     /* 0x45b190 → 0x42f5e0 (0x45aca0's entry − 0x24) */
    void (*stats_63)(gplayer *a, uint32_t rec, uint32_t level);     /* 0x45b519 → 0x42f5e0 (0x45b370's entry − 0x1C) */
} genemy_c_calls;
extern genemy_c_calls g_genemy_c_calls;

void ai_take_off(gplayer *a, float v);    /* FUN_004539f0 (thiscall, retn 4) */
int32_t ai_children(const gplayer *a);    /* FUN_00453fe0 (thiscall; EAX) */
float ang_from_deg(int32_t deg);          /* FUN_00446eb0 (cdecl; st0) */
void enemy_stats(gplayer *a, uint32_t rec, uint32_t level);   /* FUN_0042f5e0 (cdecl) */
uint8_t emel_add(int32_t d);              /* FUN_0046c840 (cdecl; AL) */
uint8_t gold_add(int32_t d);              /* FUN_0046c880 (cdecl; AL) */
void fx_end_owned(const void *m);         /* FUN_004286d0 (cdecl) */
void vec_xz_unit(float *out, const float *in);   /* FUN_0041f810 (cdecl) */
uint8_t actor_place(gplayer *a, const float *p, float yaw);   /* FUN_0044a590 (thiscall, retn 8; EAX 0 / 1) */

void enemy_ai12(gplayer *a);              /* FUN_00460e80 (thiscall) */
void enemy_ai13(gplayer *a);              /* FUN_00461160 (thiscall) */
void enemy_ai19(gplayer *a);              /* FUN_00462cd0 (thiscall) */
void enemy_ai24(gplayer *a);              /* FUN_00464360 (thiscall) */
void enemy_ai25(gplayer *a);              /* FUN_00464680 (thiscall) */
void enemy_ai40(gplayer *a);              /* FUN_00468450 (thiscall) */
void enemy_ai62(gplayer *a);              /* FUN_0045aca0 (thiscall) */
void enemy_ai63(gplayer *a);              /* FUN_0045b370 (thiscall) */
void enemy_ai71(gplayer *a);              /* FUN_004563c0 (thiscall) */
void enemy_ai72(gplayer *a);              /* FUN_00456720 (thiscall) */
