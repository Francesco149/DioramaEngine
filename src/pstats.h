/* pstats.h — the player's state block (retail 0x5799d0..0x579c78: equipment, stats, item counts) and
 * the stat calculation from the equipment (0x42e870). Retail layout: tools/rhost binds the port to
 * retail's block, its item table 0x57dc08 and the Catastrophe flag 0x57a014. */
#pragma once
#include <stdint.h>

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
    uint8_t unk_dc[0x10];
    float next_exp;                       /* +0x0EC */
    uint32_t unk_f0_flags;                /* +0x0F0 (0x579ac0: the map load sets 0x75) */
    uint8_t unk_f4[4];
    int32_t count[89];                    /* +0x0F8 items held, by id */
    int32_t difficulty;                   /* +0x25C 0..2 */
    uint8_t unk_260[0x18];
    int32_t sword, armor, shield;         /* +0x278 worn ids (−1: none) */
    int32_t nacc;                         /* +0x284 accessory slots in use */
    uint8_t unk_288[0x14];
    int32_t unk_29c;                      /* +0x29C the spawn argument as the map load keeps it (0x5798dc) */
    uint8_t unk_2a0[4];
    int32_t emel;                         /* +0x2A4 the second counter on the status panel */
} pstate;

typedef struct pitem {                    /* 184 bytes: an item's record (retail 0x57dc08) */
    char name[0x20];                      /* +0x00 (the upgrade window shows it as a channel's text) */
    int32_t price;                        /* +0x20 */
    int32_t power;                        /* +0x24 */
    float param;                          /* +0x28 */
    uint8_t unk_2c[0x8c];
} pitem;

typedef struct pequip_fx {                /* 16 dwords: the equipment's effects (0x42e870) */
    float hp_mul;                         /* [0] max HP multiplier (1.0) */
    float str, def, unk3;                 /* [1] [2] [3] added to the stats */
    float mul[4];                         /* [4]..[7] (1.0) */
    float unk8[6];
    float unk14;                          /* [14] */
    uint32_t flags;                       /* [15] */
} pequip_fx;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(pequip) == 152 && sizeof(pstats) == 0x34 && sizeof(pequip_fx) == 0x40, "pstats");
_Static_assert(__builtin_offsetof(pstate, next_exp) == 0xec && __builtin_offsetof(pstate, count) == 0xf8, "pstate");
_Static_assert(__builtin_offsetof(pstate, difficulty) == 0x25c && __builtin_offsetof(pstate, sword) == 0x278, "pstate");
_Static_assert(__builtin_offsetof(pstate, emel) == 0x2a4 && __builtin_offsetof(pstate, unk_29c) == 0x29c && sizeof(pitem) == 184,
               "pstate");
_Static_assert(__builtin_offsetof(pitem, price) == 0x20 && __builtin_offsetof(pitem, power) == 0x24, "pitem");
#endif

extern pstate *g_ps;                      /* retail 0x5799d0 */
extern pitem *g_ps_items;                 /* retail 0x57dc08 */
extern int32_t *g_ps_catastrophe;         /* retail 0x57a014: > 0 in Catastrophe mode */

void ps_equip_fx(pstats *s, const pequip *e, pequip_fx *fx);     /* FUN_0042e870 */
void ps_stats_with(pstats *s, const pequip *e, pequip_fx *fx);   /* FUN_0042eca0 */
int32_t ps_item_price(int32_t id);                                 /* FUN_00445960 */
int32_t ps_item_cap(void);                                         /* FUN_00445990: items held at most, by difficulty */
extern const int32_t ps_cap_tab[3];                                /* .rdata 0x530b44 (checked = retail at rhost startup) */
extern const int32_t ps_price_hard[2];   /* retail 0x530b3c: item 22's price on Hard, Nightmare */
