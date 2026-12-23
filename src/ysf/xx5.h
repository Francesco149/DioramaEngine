/* ysf/xx5.h — GoXx sub 17's update in Felghana: 40 behaviours (Ys VI has 23; those the two share are gxx17.c's, through ysf/proj17.h). Felghana's
 * number → Ys VI's: 0 1 2 → 0 1 2, 4 5 → 3 4, 9 10 → 7 8 (the bombs), 11 .. 24 → 9 .. 22 but 22 → 20, 23 → 21, 24 → 22. */
#pragma once
#include "gxx.h"


typedef struct yxx5_refs {
    const uint8_t *paused, *whole, *draws;   /* 0x59373b, 0x594761, 0x594760 */
    float *down100;                       /* 0x606abc [3] (0, -100, 0): behaviour 7's ray (guard bit 2) */
    gxx_light *spark, *blast;             /* 0x5918c8, 0x591918 behaviour 36's lights (their first 19 dwords; bits 16, 32) */
    const uint32_t *aim_late;             /* .rdata 0x5600bc [3] by the difficulty: behaviour 30 aims until 46 less this */
    const char *const *nodes;             /* .rdata 0x5600c8 [2] the seventh boss's: its own, its hands' */
    const float *orb_r, *orb_speed;       /* .rdata 0x5600d0, 0x5600dc [3] behaviour 36: the volume's radius over 2.25, the speed after a stroke */
    int32_t *shake_t;                     /* 0x5c428c */
    float *shake;                         /* 0x5c4274 [3] */
} yxx5_refs;
extern yxx5_refs g_yxx5;

void yxx_proj_update(gxx *o);             /* YSF_004f7fd0 (s0) */
void yxx_image_setup(void *xx, const void *spec);   /* YSF_00500c80 (ESI, EAX) sub 14 by a gxx_banner_spec, a picture before everything */
