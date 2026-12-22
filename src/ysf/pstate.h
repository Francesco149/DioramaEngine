/* ysf/pstate.h — the player's state as Felghana lays it out (Ys VI's names, pstats.h; included by it in their place): the game block's
 * (0x5c4118, 0x1c28 bytes) part from the equipment on, 0x5c42e4 .. 0x5c5674. */
#pragma once

typedef struct pstats {                   /* 15 dwords (0x5c437c; an actor's at +0xD4) */
    float max_hp, hp;                     /* +0x00 */
    float max_mp, mp;                     /* +0x08 the base 3000, mp clamped to it */
    float str, def;                       /* +0x10 */
    float unk_10;                         /* +0x18 (Ys VI +0x10) */
    float exp;                            /* +0x1C */
    uint32_t unk_18[4];                   /* +0x20 an enemy's resistances; the tint's factors */
    int32_t gold;                         /* +0x30 */
    int32_t level;                        /* +0x34 */
    uint32_t unk_30;                      /* +0x38; byte +0x39 the tint */
} pstats;

typedef struct pequip {                   /* 152 bytes; the first 0x44: pequip_fx */
    uint8_t unk_0[0x44];
    int32_t acc[3];                       /* +0x44 the accessories (−1: none; pstate.nacc of them count) */
    int32_t lv[18];                       /* +0x50 by item: the swords (0..5), shields (6..11), armors (12..17) levels */
} pequip;

typedef struct pequip_fx {                /* 17 dwords */
    float unk0;                           /* [0] 1 (nothing reads it) */
    float unk1;
    float str, def, unk4;                 /* [2] [3] [4] added to the stats */
    float mul[4];                         /* [5]..[8] 1 */
    float unk9[7];
    uint32_t flags;                       /* [16] the accessories' */
} pequip_fx;

typedef struct pstate {                   /* 0x5c42e4 */
    pequip equip;                         /* +0x000 */
    pstats stats;                         /* +0x098 0x5c437c */
    uint8_t unk_0d4[0x1098];
    uint8_t unk_116c[3];                  /* +0x116C 0x5c5450 1 at a new game */
    uint8_t unk_116f[9];
    float base_max_hp, base_max_mp, base_str, base_def, base_unk;   /* +0x1178 0x5c545c */
    float bonus[4];                       /* +0x118C 0x5c5470 max HP, (max MP: unread), STR, DEF */
    float unk_e8;                         /* +0x119C 0x5c5480 (Ys VI's names) */
    float next_exp;                       /* +0x11A0 0x5c5484 */
    uint32_t dirty;                       /* +0x11A4 0x5c5488 1 the level from the Exp, 4 the base stats, 0x20 the stats, 0x40 the player's
                                           * copy (0x10: set, unread) */
    uint32_t unk_f4;                      /* +0x11A8 */
    int32_t count[90];                    /* +0x11AC 0x5c5490 items held */
    uint8_t unk_1314[0x30];
    int32_t cleared;                      /* +0x1344 0x5c5628 the difficulties cleared (0x5bdc94) */
    uint8_t unk_1348[0x10];
    int32_t unk_1358;                     /* +0x1358 0x5c563c */
    uint8_t unk_135c[4];
    int32_t rush;                         /* +0x1360 0x5c5644 (0x5c1f78 = 1): the enemies' STR, DEF moved */
    int32_t difficulty;                   /* +0x1364 0x5c5648 */
    uint8_t unk_1368[0x14];
    int32_t unk_137c;                     /* +0x137C 0x5c5660 */
    int32_t sword, armor, shield;         /* +0x1380 0x5c5664 worn (−1: none) */
    int32_t nacc;                         /* +0x138C 0x5c5670 */
    int32_t unk_288;                      /* +0x1390 0x5c5674 */
    int32_t unk_1394;                     /* +0x1394 0x5c5678 non-zero, record 48: STR, DEF + 5 */
    int32_t unk_1398;                     /* +0x1398 0x5c567c record 66's stats by it */
    uint8_t unk_139c[0x14];
    int32_t unk_13b0, unk_13b4;           /* +0x13B0 0x5c5694 */
    uint8_t unk_13b8[0x40];
    int32_t unk_13f8;                     /* +0x13F8 0x5c56dc */
    uint8_t unk_13fc[0x2c];
    int32_t ta_on;                        /* +0x1428 0x5c570c */
    uint8_t unk_142c[4];
    int32_t stage_n;                      /* +0x1430 0x5c5714 */
    int32_t tries;                        /* +0x1434 0x5c5718 from 20 / 50 on the bosses' STR, DEF − 5 / 10 */
    uint8_t unk_1438[0x14];
    int32_t unk_144c;                     /* +0x144C 0x5c5730 (0x5c1f7a = 1) */
    uint8_t unk_1450[4];
    int32_t half;                         /* +0x1454 0x5c5738 (0x5c1f79 = 1): the enemies' max HP × 0.75 */
} pstate;
#if UINTPTR_MAX == 0xffffffffu
#define PA(f, va) _Static_assert(__builtin_offsetof(pstate, f) == (va) - 0x5c42e4, "ysf pstate." #f)
_Static_assert(sizeof(pstats) == 0x3c && sizeof(pequip) == 0x98 && sizeof(pequip_fx) == 0x44, "ysf pstats");
PA(stats, 0x5c437c); PA(unk_116c, 0x5c5450); PA(base_max_hp, 0x5c545c); PA(bonus, 0x5c5470); PA(dirty, 0x5c5488); PA(count, 0x5c5490);
PA(cleared, 0x5c5628); PA(unk_1358, 0x5c563c); PA(rush, 0x5c5644); PA(difficulty, 0x5c5648); PA(unk_137c, 0x5c5660); PA(sword, 0x5c5664);
PA(unk_1398, 0x5c567c); PA(unk_13b0, 0x5c5694); PA(unk_13f8, 0x5c56dc); PA(ta_on, 0x5c570c); PA(stage_n, 0x5c5714); PA(unk_144c, 0x5c5730);
PA(half, 0x5c5738);
#undef PA
#endif
