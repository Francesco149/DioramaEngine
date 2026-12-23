/* ysf/gstats.h — game/g_stats.cpp in Felghana: the new game's state, the enemies' and the player's stats (the level: gscr_actor.c
 * pl_level_set; the tint: gscr_act.c; the felled: gaistep.c). */
#pragma once
#include "win32.h"
#include "gactor.h"
#include "pstats.h"

typedef struct ygstats_refs {
    uint8_t *block;                       /* 0x5c4118 the game block (YG_BLOCK bytes) */
    uint8_t *ckpt;                        /* 0x5c2300 the checkpoint: its copy, enciphered */
    const uint8_t *clear_rank;            /* 0x5bdc94 [4] the difficulties cleared; +1, +2 more marks; +3 the difficulty picked */
    const int32_t *ach_any;               /* 0x5c1f74 */
    const uint8_t *modes;                 /* 0x5c1f78 [6] set at the title: rush, half, 0x5c5730, the time attack; +5 its stage */
    uint8_t *unk_57d4d2;                  /* 0x57d4d2 */
    float *hud_alpha;                     /* 0x5945d0 */
    uint32_t *hud_color;                  /* 0x5945d4 */
    uint32_t *ta_now, *ta_split;          /* 0x593730, 0x59372c */
    const int32_t *title_map;             /* 0x593710 */
    const char *const *ach;               /* 0x58e0f8 [6] the achievements' names */
    const uint32_t *fx_cap, *fx_n;        /* 0x58ed28, 0x58ed20 the effects' pool */
    void *ci_pow;                         /* 0x545730 __CIpow (x87 stack in, st0 out) */
    const float *diff_k;                  /* .rdata 0x55aa28 the max HP's factor by difficulty (1: 1.25, 2: 1.5; read above 0) */
    const float *diff_k0;                 /* .rdata 0x55ba68 the same for kind 0 of 0x42ba40 */
    uint8_t *const *kind_recs;            /* 0x5945f8 (gdata.h eex) */
} ygstats_refs;
extern ygstats_refs g_ygstats;

typedef struct ygstats_calls {            /* the unported callees */
    uint8_t (*ach_get)(const char *name, uint8_t *got);                            /* 0x502560 */
    void (*ach_level)(int32_t level);                                              /* 0x503600 */
    void *(*popup_new)(void *o);                                                   /* 0x4b5680 */
    void (*popup_set)(void *o, const char *s, uint32_t rgb, float scale);          /* 0x4b57b0 */
    void *(*fx_alloc)(void);                                                       /* 0x411d50 */
    void *(*fx_new)(void *o);                                                      /* 0x4116b0 */
    void (*fx_place)(void *fx, const float *a, const float *b, const float *c);    /* 0x411890 */
    void (*fx_start)(void *fx, const void *stats, int32_t id, int32_t a, int32_t layer);   /* 0x4117d0 */
    void (*fx_attach)(void *fx, const void *m, const float *a, const float *b, const float *c, int32_t d);   /* 0x4119f0 */
    uint8_t (*heal)(float v);                                                      /* 0x47a390 */
    void (*hp_hud)(void);                                                          /* 0x47a290 */
} ygstats_calls;
extern ygstats_calls g_ygstats_calls;

enum { YG_BLOCK = 0x1c28 };
void enemy_sheet(const void *rec, float *out);
void ystats_by_kind(int32_t k, pstats *s);                             /* YSF_0042ba40 */
void ygame_reset(void);                                                /* YSF_00413e70 */
