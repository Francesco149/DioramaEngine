/* ysf/hud.h — Felghana's HUD where it is its own (the numbers, colours and the bosses' bar: rhud.c): the left block with HP, MP and Exp,
 * the bracelet's charge, the boost gauge, the worn items with their levels, the boosts' texts, the time attack's and the boss rush's lines. */
#pragma once
#include <stdint.h>
#include "rhud.h"

typedef struct yhud_refs {
    const float *next_exp, *exp;          /* 0x5c5484, 0x5c4398 */
    const float *mp, *max_mp;             /* 0x5c4388, 0x5c4384 */
    const float *mp_trail;                /* 0x5c5cf8 */
    const float *boost;                   /* 0x5c5d18: 30000 full */
    const int32_t *magic;                 /* 0x5c4330 the worn bracelet's item: 72..74 */
    const int32_t *gold;                  /* 0x5c43ac */
    const int32_t *ravals;                /* 0x5c5690 the second counter */
    const int32_t *worn[4];               /* 0x5c5664, 0x5c566c, 0x5c5668, 0x5c4328: the four icons' items */
    const int32_t *count;                 /* 0x5c5490 by item */
    const int32_t *level;                 /* 0x5c4334 by item */
    const int32_t *timer[4];              /* 0x5c5d00 STR, 0x5c5d04 DEF, 0x5c5d08 MP, 0x5c5d14 the hits (frames left) */
    const uint32_t *boosts;               /* 0x5c5cfc 1 STR, 8 DEF, 0x10 MP */
    const float *boost_mp, *boost_def, *boost_str;   /* 0x5c5474, 0x5c547c, 0x5c5478 */
    const int32_t *hits;                  /* 0x5c5d0c */
    const int32_t *charge;                /* 0x5c5cac 2: the bracelet charged */
    const int16_t *cost;                  /* .rdata 0x55a2e0 the MP by bracelet */
    const int32_t *difficulty;            /* 0x5c5648 */
    float *gold_quad, *raval_quad;        /* .data 0x5912f4, 0x591314: {rect, uv}, x and u rewritten */
    const uint8_t *show_fps;              /* 0x57d4c9 */
    const uint32_t *frames;               /* 0x5c5728 the play time */
    const int32_t *rush;                  /* 0x5c5644 */
    const int32_t *quick, *quick_on;      /* 0x5c5738, 0x5c5734: both set, the quick save's lines */
    const int32_t *fell;                  /* 0x5c5678 not 0: no No-Fall line */
    const uint8_t *no_fall;               /* 0x57d4d2 */
} yhud_refs;
extern yhud_refs g_yhud;

typedef struct yhud_calls {
    int32_t (*magic_kind)(void);          /* 0x4295ed, 0x4297d8, 0x4299bd → 0x438500 (area gstate): the bracelet 0..2, 3 none */
    int32_t (*magic_kind_a)(void);
    int32_t (*magic_kind_b)(void);
    void (*time_text)(char *buf, uint32_t ms);   /* 0x42a265 → 0x42bfd0 (area dialog: fmt_time) */
    void (*play_stat)(uint32_t ms);       /* 0x42a2c2 → 0x502d40 (area platform) */
} yhud_calls;
extern yhud_calls g_yhud_calls;

void yhud_text(const char *s, float x, float y, int32_t anchor, uint32_t color);   /* YSF_004287d0 */
void yhud_main(const rhud *h, rtlvert1 *out, int32_t *n);                /* YSF_00428dc0 */
void yhud_mp(rtlvert1 *out, int32_t *n);                                 /* YSF_004295d0 */
void yhud_mp_ready(rtlvert1 *out, int32_t *n);                           /* YSF_004297c0 */
void yhud_boost(rtlvert1 *out, int32_t *n);                              /* YSF_00429ae0 */
void yhud_draw(const rhud *h);                                           /* YSF_00429c80 */
