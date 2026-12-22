/* ysf/region.h — game/g_region.cpp's functions only Felghana has (the rest: gregion.c, gscr_scene.c, gtables.c). */
#pragma once
#include "win32.h"
#include "gregion.h"

typedef struct yregion_refs {
    uint8_t *rush_exit;                   /* 0x57d4d2 not 0: an exit of the rush restarts here; 2 once taken */
    const int32_t *here_map;              /* 0x5c4238 */
    float *rush_at;                       /* 0x5c5cb0 [4] the player's spawn point, −π/2 */
} yregion_refs;
extern yregion_refs g_yregion;
typedef struct yregion_calls {            /* the unported callees */
    void (*follow)(float fovy, float sway, const float *base, const float *target, const float *ofs);   /* 0x41dfc0 (rview.c rv_follow) */
    void *(*script_new)(void *o);                                                  /* 0x4b60a0 */
    void (*script_lock)(void *o, int32_t a);                                       /* 0x4ba300 */
    void (*fx_end_owned)(const void *m);                                           /* 0x411d00 */
    void (*actor_kill)(void *a);                                                   /* 0x42d6e0 */
} yregion_calls;
extern yregion_calls g_yregion_calls;

int32_t gentry_slot(gentries *m);                                      /* YSF_0041f950 */
uint8_t gentry_at(float x, float y, float z);                          /* YSF_0041fbb0 */
gcam *ycam_add(const uint8_t *rec);                                    /* YSF_0041ee10 */
gzone *yfog_zone_new(const float *param, const float *lo, const float *hi, const float *origin, float angle, uint8_t keep);   /* YSF_00420360 */
void yinput_put(const void *in);                                            /* YSF_0041de80 */
