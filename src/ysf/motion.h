/* ysf/motion.h — what Felghana's motion area has besides Ys VI's files (gmotion.c, gmotobj.c, gactdraw.c, gactnew.c, gai.c): the
 * scripts' second colour blend; the accessor of a block the frame's update passes on. */
#pragma once
#include "gregion.h"

extern void *g_ysf_5c4118;                                  /* 0x5c4118 (part of the game's block; 0x41aae0 takes it after the update) */

void act_blend_col(gplayer *a, const float *from, const float *to, float rate, uint32_t hold);   /* YSF_00401eb0 */
typedef struct ymot_refs {
    const uint8_t *gauge_on;                                /* 0x5c5cfc bit 5: funcid 24 fills … */
    float *gauge;                                           /* 0x5c5d18 … this (at most 30000) */
    const uint32_t *equip;                                  /* 0x5c4324 the equipment's flags (0x8000: kinds 0x36 / 0x37 drop) */
    const uint8_t *play_effect;                             /* 0x57d4bf */
} ymot_refs;
extern ymot_refs g_ymot;
typedef struct ymot_calls {                                 /* callees of other areas, one per site */
    uint8_t (*eq_frames)(uint32_t id);                      /* 0x402976 -> 0x42bbe0 (ps_equipped) */
    uint8_t (*eq_step)(uint32_t id);                        /* 0x403b53 */
    int32_t (*sword)(void);                                 /* 0x404ad3 -> 0x438630 (the element by the player's motion) */
    void (*hit)(void *a, int32_t side, int32_t n, int32_t tag, float b, float c, float r, int32_t id, int32_t e, int32_t f, int32_t elem);
                                                            /* 0x404b0b -> 0x432140 (hit_start) */
    void (*act_se)(int32_t id, gplayer *a);                 /* 0x404d9e (a jump) -> 0x430aa0 */
    int32_t (*se_load)(int32_t id);                         /* 0x404dbb -> 0x428390 (gs_effect_load) */
    void (*se_play)(int32_t id, uint32_t loop, int32_t vol);   /* 0x404dd0 -> 0x515380 (gs_queue_play) */
} ymot_calls;
extern ymot_calls g_ymot_calls;

void *ysf_5c4118(void);                                     /* YSF_00401e30 */
