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
    uint8_t (*eq_frames)(int32_t id);                       /* 0x402976 -> 0x42bbe0 (ps_equipped) */
    uint8_t (*eq_step)(int32_t id);                         /* 0x403b53 */
    int32_t (*sword)(void);                                 /* 0x404ad3 -> 0x438630 (the element by the player's motion) */
    void (*hit)(void *a, int32_t side, int32_t n, int32_t tag, float b, float c, float r, int32_t id, int32_t e, int32_t f, int32_t elem);
                                                            /* 0x404b0b -> 0x432140 (hit_start) */
    int32_t (*se_load)(int32_t id);                         /* 0x404dbb -> 0x428390 (gs_effect_load) */
    void (*se_play)(int32_t id, int32_t loop, int32_t vol);    /* 0x404dd0 -> 0x515380 (gs_queue_play) */
} ymot_calls;
extern ymot_calls g_ymot_calls;

typedef struct ymo_refs { const int32_t *shot_fast; } ymo_refs;   /* 0x5c5648 (mot_shot: kind 0xB's speed) */
extern ymo_refs g_ymo;
struct gxx;
struct geffect;
struct gee_xspec;
typedef struct ymo_calls {                                  /* the object handlers' (gmotobj.c) callees, one site stands for all of a kind */
    struct gxx *(*xnew)(void *o);                           /* 0x404796, 0x4047e6, 0x404914 -> 0x4e25a0 (xx_new) */
    void (*blow)(struct gxx *x, const struct gee_xspec *s); /* 0x4049b9 -> 0x4f34c0 (xx_blow_setup) */
    float (*aim)(const struct gxx *x);                      /* 0x4048e1 -> 0x4f4e90 (xx_aim) */
    uint8_t (*attach)(struct geffect *fx, const void *parent, const float *at, const float *rot, const float *scale, uint8_t attach);
                                                            /* 0x404d46 -> 0x4119f0 (fx_attach) */
    int32_t (*sword)(void);                                 /* 0x404b74 -> 0x438630 */
} ymo_calls;
extern ymo_calls g_ymo_calls;
typedef struct yactse_refs {
    int32_t *nearer;                                         /* 0x5c5708 > 0: the actors' sounds nearer to the player by tenths (at most 10) */
} yactse_refs;
extern yactse_refs g_yactse;
void yact_se(gplayer *a, int32_t id);                       /* YSF_00430aa0 */
void *ysf_5c4118(void);                                     /* YSF_00401e30 */
