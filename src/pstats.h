/* pstats.h — the player's state block (retail 0x5799d0..0x579c78: equipment, stats, item counts) and
 * the stat calculation from the equipment (0x42e870). Retail layout: tools/rhost binds the port to
 * retail's block, its item table 0x57dc08 and the Catastrophe flag 0x57a014. */
#pragma once
#include <stdint.h>

#ifdef DE_GAME_YSF
#include "ysf/pstate.h"
#else
typedef struct pstats {                   /* 13 dwords (+0x98): what the status panel shows */
    float max_hp, hp, str, def;           /* +0x00 */
    float unk_10;                         /* +0x10 the equipment adds fx[3] to it */
    float exp;                            /* +0x14 */
    uint32_t unk_18[4];
    int32_t gold;                         /* +0x28 */
    int32_t level;                        /* +0x2C */
    uint32_t unk_30;
} pstats;

typedef struct pequip {                   /* 152 bytes (+0x00): what is worn */
    uint8_t unk_0[0x40];
    int32_t acc[5];                       /* +0x40 the accessories (−1: none; pstate.nacc of them count) */
    int32_t active;                       /* +0x54 (0x579a24: the menu frames the slot with this id) */
    struct { float atk; uint8_t unk_4[8]; int32_t level; } sword[4];   /* +0x58 (+0xC: the sword's level, 1..11) */
} pequip;

typedef struct pstate {                   /* retail 0x5799d0 */
    pequip equip;                         /* +0x000 */
    pstats stats;                         /* +0x098 */
    float base_max_hp, base_str, base_def, base_unk;   /* +0x0CC the stats before equipment */
    float bonus[3];                       /* +0x0DC added to the floored base max HP, STR, DEF (0x42ecf0) */
    float unk_e8;                         /* +0x0E8 (× pcurve.unk_mul + unk_add: base_unk) */
    float next_exp;                       /* +0x0EC */
    uint32_t dirty;                       /* +0x0F0 what 0x42ecf0 recomputes: 0x10 the swords' attack, 1 the level from the Exp,
                                           * 4 the base stats from the level, 0x20 the stats from the equipment, 0x40 the
                                           * player's copy (the map load sets 0x75) */
    uint8_t unk_f4[4];
    int32_t count[89];                    /* +0x0F8 items held, by id */
    int32_t difficulty;                   /* +0x25C 0..2 */
    uint8_t unk_260[0x18];
    int32_t sword, armor, shield;         /* +0x278 worn ids (−1: none) */
    int32_t nacc;                         /* +0x284 accessory slots in use */
    uint8_t unk_288[4];
    int32_t exp_cut;                      /* +0x28C non-zero: a flags16c bit-26 actor's Exp × 0.1 (0x46db80) */
    uint8_t unk_290[0xc];
    int32_t unk_29c;                      /* +0x29C the spawn argument as the map load keeps it (0x5798dc) */
    int32_t no_boost;                     /* +0x2A0 non-zero: the boost gauge doesn't fill (0x44fea0) */
    int32_t emel;                         /* +0x2A4 the second counter on the status panel */
} pstate;

#endif

typedef struct pitem {                    /* 184 bytes: an item's record (retail 0x57dc08) */
    char name[0x20];                      /* +0x00 (the upgrade window shows it as a channel's text) */
    int32_t price;                        /* +0x20 */
    int32_t power;                        /* +0x24 */
    float param;                          /* +0x28 */
    uint8_t unk_2c[0x8c];
} pitem;

#ifndef DE_GAME_YSF
typedef struct pequip_fx {                /* 16 dwords: the equipment's effects (0x42e870) */
    float hp_mul;                         /* [0] max HP multiplier (1.0) */
    float str, def, unk3;                 /* [1] [2] [3] added to the stats */
    float mul[4];                         /* [4]..[7] (1.0) */
    float unk8[6];
    float unk14;                          /* [14] */
    uint32_t flags;                       /* [15] */
} pequip_fx;
#endif

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(pitem, price) == 0x20 && __builtin_offsetof(pitem, power) == 0x24 && sizeof(pitem) == 184, "pitem");
#ifndef DE_GAME_YSF
_Static_assert(sizeof(pequip) == 152 && sizeof(pstats) == 0x34 && sizeof(pequip_fx) == 0x40, "pstats");
_Static_assert(__builtin_offsetof(pstate, next_exp) == 0xec && __builtin_offsetof(pstate, count) == 0xf8, "pstate");
_Static_assert(__builtin_offsetof(pstate, difficulty) == 0x25c && __builtin_offsetof(pstate, sword) == 0x278, "pstate");
_Static_assert(__builtin_offsetof(pstate, emel) == 0x2a4 && __builtin_offsetof(pstate, unk_29c) == 0x29c, "pstate");
_Static_assert(__builtin_offsetof(pstate, exp_cut) == 0x28c && __builtin_offsetof(pstate, no_boost) == 0x2a0, "pstate");
#endif
#endif

typedef struct pcurve {                   /* retail 0x578aa0: the status curves (the game's data; 0x440c00) */
    uint8_t unk_00[0xc];
    float unk_mul;                        /* +0x0C */
    uint8_t unk_10[4];
    float unk_add;                        /* +0x14 */
    float exp_dn, exp_up;                 /* +0x18 a kill's Exp ÷ exp_dn^(levels below the player) or × exp_up^(above, ≤ 3)
                                           * (0x46c8d0) */
    uint8_t unk_20[0x30];
    float hp[2], str[2], def[2];          /* +0x50 at level 1 / 60: lerped by (level − 1) / 59, floored */
    uint8_t unk_68[8];
    float exp[2];                         /* +0x70 a level's Exp: lo + (hi − lo) · l / 59, summed over l < level */
    uint8_t unk_78[0x14];
    float atk[3][12];                     /* +0x8C the swords' attack by level */
    uint8_t unk_11c[4];
    float atk3;                           /* +0x120 the fourth sword's */
} pcurve;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(pcurve, hp) == 0x50 && __builtin_offsetof(pcurve, atk) == 0x8c && sizeof(pcurve) == 0x124, "pcurve");
_Static_assert(__builtin_offsetof(pcurve, exp_dn) == 0x18 && __builtin_offsetof(pcurve, exp_up) == 0x1c, "pcurve");
#endif

extern pstate *g_ps;                      /* retail 0x5799d0 */
extern pitem *g_ps_items;                 /* retail 0x57dc08 */
extern int32_t *g_ps_catastrophe;         /* retail 0x57a014: > 0 in Catastrophe mode */

void ps_equip_fx(pstats *s, const pequip *e, pequip_fx *fx);     /* FUN_0042e870 */
void ps_stats_with(pstats *s, const pequip *e, pequip_fx *fx);   /* FUN_0042eca0 */
int32_t ps_item_price(int32_t id);                                 /* FUN_00445960 */
int32_t ps_item_cap(void);                                         /* FUN_00445990: items held at most, by difficulty */

typedef struct ps_update_refs {           /* the stats update's state outside pstate (retail addresses in the comments) */
    const pcurve *curve;                  /* 0x578aa0 */
    int32_t *sword_lv;                    /* 0x579cc4 [3] the swords' levels as last applied */
    int32_t *hp_at_level;                 /* 0x57a020 the HP (truncated) at the last level-up */
    float *exp_base;                      /* 0x57a11c the Exp the level started at (rhud.h) */
    struct gplayer *const *player;        /* 0x578a80 */
} ps_update_refs;
extern ps_update_refs g_ps_update;
typedef struct ps_update_calls {          /* the unported callees, one per retail call site (rhost: retail call gates) */
    void *(*popup_new)(void *o);          /* 0x42eee3 → 0x490520 (gpopup.c popup_new; thiscall) */
    void *(*fx_spawn)(int32_t id, const float *a, const float *b, const float *c, int32_t e, int32_t f, int32_t g, float h,
                      float i, int32_t j, int32_t k, int32_t l);   /* 0x42efce → 0x429a20 (the level-up's effect) */
    void (*fx_xform)(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d);   /* 0x42f03b →
                                           * 0x4283c0 (fx_attach, ported; thiscall) */
    void (*popup_text)(void *o, int32_t a, const char *s, uint32_t rgb, float scale);   /* 0x42f088 → 0x4901f0 (popup_set) */
    void (*se_play)(int32_t a, int32_t b);   /* 0x42f094 → 0x4432a0 (gs_play, ported) */
    void (*heal)(struct gplayer *pl, float v);   /* 0x42f2a8 → 0x46c7a0 (hp_add, ported; ECX the player) */
    void (*u46c760)(void);                /* 0x42f2e5 → 0x46c760 (hp_hud, ported) */
} ps_update_calls;
extern ps_update_calls g_ps_update_calls;
void ps_update(void);                                              /* FUN_0042ecf0 (cdecl): pstate's dirty parts recomputed */

typedef struct ps_aura_calls {            /* the status auras' unported callees (rhost: retail call gates at 8 sites) */
    void *(*fx_spawn)(int32_t id, const float *a, const float *b, const float *c, int32_t e, int32_t f, const void *g, float h,
                      float i, int32_t j, int32_t k, int32_t l);   /* 0x44f25f 0x44f374 0x44f489 0x44f59e → 0x429a20 */
    void (*fx_xform)(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d);   /* 0x44f2d2
                                           * 0x44f3e7 0x44f4fc 0x44f611 → 0x4283c0 (fx_attach, ported; thiscall) */
} ps_aura_calls;
extern ps_aura_calls g_ps_aura_calls;
extern const uint32_t *g_ps_status;       /* retail 0x57a0f8: the player's status bits (1, 8, 0x10, 0x20: an aura each) */
void ps_auras(void);                                               /* FUN_0044f1b0: a status without its aura gets one */
extern const int32_t ps_cap_tab[3];                                /* .rdata 0x530b44 (checked = retail at rhost startup) */
extern const int32_t ps_price_hard[2];   /* retail 0x530b3c: item 22's price on Hard, Nightmare */
