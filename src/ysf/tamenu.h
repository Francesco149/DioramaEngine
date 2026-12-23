/* ysf/tamenu.h — the time attack of Felghana's title: what GoWndZzz has beyond Ys VI's (gwndzzz.c), its overlay and the ranking
 * (Ys VI: rtitle.c title_extra, title_rank), the end of a run and its records (gwndzzz.c ta_start). */
#pragma once
#include <stdint.h>
#include "../gwndzzz.h"
#include "ysave.h"

typedef struct ytam_refs {                /* retail addresses in the comments */
    /* the state's difficulty */
    int32_t *very_easy, *easy, *difficulty, *inferno;   /* 0x5c5738, 0x5c5644, 0x5c5648 (0..2), 0x5c5730 */
    uint8_t *title_diff;                  /* 0x5bdc97 the title's choice (0 Normal, 1 Hard, 2 Nightmare) */
    uint8_t *title_row;                   /* 0x5c1f7c */
    uint8_t *rank_on, *extra_on;          /* 0x593734, 0x593735 */
    /* a run */
    const uint32_t *time;                 /* 0x59372c [2] the stage's frames, the run's */
    const int32_t *sword;                 /* 0x5c5664 */
    uint8_t *ta_sword;                    /* 0x593729 */
    const uint8_t *no_exit;               /* 0x593739 */
    int32_t *stage_n;                     /* 0x5c5714 */
    const int32_t *no_upload;             /* 0x5c5724 */
    int32_t *run_on;                      /* 0x5c570c 0 once Nightmare's rush is over (its map s_test0) */
    const int32_t *title_map;             /* 0x593710 */
    float *flash;                         /* 0x5c3f2c the transition's target; +8, +0xC its colours, +0x70 the map, +0x74 its entrance */
    uint8_t *gi;                          /* 0x5c4118 the game block */
    const uint8_t *persona_key;           /* 0x5916bc */
    ysteam_ctx_fn **steam_ctx;            /* 0x592750 SteamInternal_ContextInit */
} ytam_refs;
extern ytam_refs g_ytam;

typedef struct ytam_calls {               /* Steam's: not ported */
    void (*lb_total)(const char *name);   /* 0x4df947 -> 0x506400 */
    void (*lb_name)(const char *name);    /* 0x4df9f0 -> 0x506340 */
    void (*lb_story)(const char *name);   /* 0x4dfcba -> 0x506340 */
    void (*lb_page)(int32_t first, int32_t board);   /* 0x4e1044 -> 0x506710 */
    const char *(*persona)(void **friends, uint32_t lo, uint32_t hi);   /* 0x4e1809 -> its table's 7th */
    void (*ach_rush)(void);               /* 0x4e23ac -> 0x503af0 */
    void (*lb_stage)(uint32_t ms, int32_t *zero);    /* 0x4e2379 -> 0x506520 */
    void (*lb_run)(uint32_t ms, int32_t *zero);      /* 0x4e23fb -> 0x5065f0 */
} ytam_calls;
extern ytam_calls g_ytam_calls;

int yzzz_extra(void);                     /* the demo window's +0x2BB: Very Easy (and Inferno) are there */
int yzzz_story_pick(gwndzzz *w);          /* parts of YSF_004dfa10 */
void yzzz_story_row(gwndzzz *w, const ginput *in);
void yzzz_story_back(void);
void yzzz_find(int32_t stage);            /* YSF_004df870 (ESI) */
void yta_rec_stage(void);                 /* YSF_004e2320 */
void yta_rec_run(void);                   /* YSF_004e23a0 */
void yta_end(void);                       /* YSF_004e2290 */
void yta_next(void);                      /* YSF_004e2420 */
