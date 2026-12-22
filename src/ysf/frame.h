/* ysf/frame.h — the frame pump and the device's reset (Ys VI: gframe.c, gdevice.c; here with other state between the same calls), the
 * window procedure's keys. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gregion.h"
#include "rinput.h"
#include "gfade.h"
#include "rcursor.h"

typedef struct yxx_spec {                 /* 0x4eaf80's: the marker of a quick-saved position */
    uint32_t pos[3], yaw, v90c, v910, act, v94c, v3a0, v3a4, v43c, v430, v184;
} yxx_spec;

typedef void *yframe_get_fn(void);
typedef void yframe_run_fn(void);
typedef struct yframe_refs {
    uint8_t *yield, *windowed;            /* 0x5b67c7, 0x593376 */
    uint8_t *mode;                        /* 0x5b67c4 rd_reset's argument */
    const HWND *hwnd, *eng_hwnd;          /* 0x593488, 0x5b67c8 */
    rcursor *cursor;                      /* 0x5c2260 */
    uint32_t *iter;                       /* 0x59347c */
    float *acc;                           /* 0x594764 the sub-steps' sum */
    uint8_t *whole;                       /* 0x594761 */
    const uint8_t *follow;                /* 0x594760 this sub-step draws */
    const int32_t *ta_on;                 /* 0x5c570c the time attack */
    const int32_t *boss_on;               /* 0x5c5678 */
    const int32_t *busy;                  /* 0x5948a0 [2] */
    const rflash *fade;                   /* 0x5c3f28 */
    const int32_t *pause_n, *shop_n, *third_n;   /* 0x58edf8, 0x58ee1c, 0x58edb0: windows open */
    int32_t *cd_on;                       /* 0x5c5bd0 a clock of a second, from … */
    uint32_t *cd_from;                    /* 0x5c5bdc … ms */
    const uint32_t *frames60;             /* 0x5c5728 the play time (1/60 s) */
    const uint8_t *steam_on, *steam_off, *galaxy_on, *galaxy_ok;   /* 0x5bdc90, 0x5bdc92, 0x5bdc91, 0x57cb11 */
    yframe_run_fn *const *steam_run;      /* 0x59276c SteamAPI_RunCallbacks */
    yframe_get_fn *const *galaxy_get;     /* 0x592740 */
    /* 0x408c70 */
    uint8_t *show_fps;                    /* 0x57d4c9 */
    uint8_t *f1, *f2_5;                   /* 0x57d4d2; 0x57d4d3 [4] F2 .. F5 */
    const uint8_t *cheats, *cheats_lv;    /* 0x5bdc95 > 0, 0x5bdc94 == 3 */
    const int32_t *in_game, *k5738, *k5734, *k5654, *k5700;   /* 0x5c5644, 0x5c5738, 0x5c5734, 0x5c5654, 0x5c5700 */
    gplayer *const *player;               /* 0x5945dc */
    void **const *xx_live;                /* 0x58ed88 */
    const int32_t *xx_n;                  /* 0x58ed8c */
} yframe_refs;
extern yframe_refs g_yframe;
typedef struct yframe_calls {
    void (*step)(void);                                                            /* 0x41bb30 */
    void (*sweep)(void);                                                           /* 0x41bb70 */
    void (*ach)(int32_t id);                                                       /* 0x502900 (the stores' glue) */
    void *(*xx_new)(void *o);                                                      /* 0x4e25a0 */
    void (*xx_mark)(void *x, const yxx_spec *s);                                   /* 0x4eaf80 */
} yframe_calls;
extern yframe_calls g_yframe_calls;

ginput *yinput_slot(void);                                             /* YSF_0040a9a0 */
int32_t ypump_frame(void);                                             /* YSF_0040a5d0 */
int32_t ygd_post_init(void);                                           /* YSF_0040a8f0 */
void ygd_reset(void);                                                  /* YSF_0040a910 */
int32_t ykey_down(int32_t vk);                                         /* YSF_00408c70 */
