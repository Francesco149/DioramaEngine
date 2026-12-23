/* ysf/aistep.h — the enemies' hit reaction, death and the AI of state 3 (it hops) in Felghana (0x43b520, 0x43bfb0, 0x43d130); the pre-step and its event are
 * gaistep.c's, the AI's start and idle gai.c's. */
#pragma once
#include "gregion.h"

typedef void yai_state_fn(gplayer *a);

typedef struct yaistep_refs {
    const int32_t *party;                 /* 0x5c58e0 [3] the partners along */
    const int32_t *no_drops;              /* 0x5c5bc8 */
    uint8_t *unk_57d4d2;                  /* 0x57d4d2 0 at kind 0x50's end */
    struct rhud *bar;                     /* 0x57f054 the boss's bar */
    uint32_t *stun_guard;                 /* 0x606aa0 bit 0: the stun's scale made (a function static) */
    yai_state_fn *const *states;          /* .data 0x591350 the actors' updates by state */
    float *stun_scale;                    /* 0x606a94 [3] */
} yaistep_refs;
extern yaistep_refs g_yaistep;

typedef struct yaistep_calls {            /* the unported callees */
    void (*burst)(const float *at, float yaw, float a, float b, float c);          /* 0x4edd50 */
    void (*pickups)(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t spin, int32_t c, int32_t d);   /* 0x4e56e0 */
    void (*items)(const int32_t *ids, uint32_t n, int32_t base, uint32_t count, int32_t step, int32_t life, int32_t bits, const float *at,
                  float size, float spin, float sp_lo, float sp_hi, float vy_lo, float vy_hi, float a_lo, float a_hi, uint32_t rgb);   /* 0x4e52e0 */
    void (*blood_dead)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);   /* 0x4ea160 */
    void (*blood)(const float *at, int32_t a, uint32_t rgb, int32_t n, float b, float c, float d, int32_t e, int32_t f);
    void (*ach_3d)(void);                 /* 0x5033c0 (platform, as the next three) */
    void (*ach_36)(void);                 /* 0x503200 */
    void (*ach_kill)(void);               /* 0x5032c0 */
    void (*ach_34)(void);                 /* 0x5034e0 */
    void (*state)(yai_state_fn *fn, gplayer *a);   /* 0x42e31d jmp -> the state's update, by the table (a tail jump) */
} yaistep_calls;
extern yaistep_calls g_yaistep_calls;

void yactor_update(gplayer *a);           /* YSF_0042e310 */
void yai_die(gplayer *a);                 /* YSF_0043b520 */
void yai_hit(gplayer *a, float lo, float hi);   /* YSF_0043bfb0 */
void yai_stun(gplayer *a);                /* in 0x43c8a0: a hit by the element stuns */
void yai_hop(gplayer *a);                 /* YSF_0043d130 */
