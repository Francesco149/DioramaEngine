/* ysf/xx4.h — GoXx's subs only Felghana has, the last of them: the third boss's homing shots (sub 2's second kind), the pillar and the floor of
 * ice of the seventh boss's fight (36), the script's timed commands (37); the dispatcher. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gxx.h"
#include "gxxnew.h"

typedef struct yxx_floe {                 /* sub 36, from +0x160 */
    float at[3];                          /* +0x160 */
    uint32_t unk_16c[3];
    uint8_t *mesh;                        /* +0x178 its GoMesh */
    uint32_t gone;                        /* +0x17C 10 once it breaks */
    uint32_t kind;                        /* +0x180 0, 1: a pillar with HP, 1 breaking by itself after 180; 2: the floor */
    uint32_t n;                           /* +0x184 whole sub-steps */
} yxx_floe;

typedef struct yxx_cue {                  /* sub 37, from +0x160 */
    uint32_t what;                        /* +0x160 0 .. 16 */
    uint32_t n;                           /* +0x164 whole sub-steps */
    uint8_t *fx;                          /* +0x168 its effect */
    float at[3];                          /* +0x16C */
} yxx_cue;

typedef struct yxx4_refs {
    int32_t *counted;                     /* 0x5c5618 counted enemies alive */
    int32_t *cam_blend;                   /* 0x5c40b0 */
    float *cam_rate;                      /* 0x5c40b4 */
    const int32_t *cue_ends;              /* 0x5c58a8 */
    const float *march;                   /* .rdata 0x560090 [3] by difficulty: what the blizzard follows the player by */
    const int32_t *spout_n;               /* .rdata 0x56009c [3] */
    const void *identity;                 /* 0x590f50 [16] */
    float *gauge;                         /* 0x5c5d18 */
    float *partner_hp;                    /* 0x5c5d1c */
    uint8_t *cleared;                     /* 0x5bdc93 [4] */
    int32_t *bar_on;                      /* 0x57f058 */
    struct rhud *bar;                     /* 0x57f054 */
    int32_t *pika;                        /* 0x5c1f74 */
    uint32_t *best;                       /* 0x593498 [6][2] */
    void *const *board;                   /* 0x595340 */
    const uint8_t *here;                  /* 0x593374 */
    int32_t *cheated;                     /* 0x5c5724 */
    const uint32_t *frames60;             /* 0x5c5728 */
    IDirect3DBaseTexture9 *const *sprites;   /* 0x5bdd58 the black corner of the interface's sheet */
    int32_t *boss_on;                     /* 0x5c5610 */
} yxx4_refs;
extern yxx4_refs g_yxx4;
typedef struct yxx4_calls {
    void (*proj)(gxx *o);                 /* 0x4f2d51 -> 0x4f7fd0 sub 17 */
    void (*ach_clear)(void);              /* 0x4f273d -> 0x5039e0 (the platform) */
    void (*ach_time)(uint32_t ms);        /* 0x4f27de -> 0x502e30 */
    void (*lb_time)(uint32_t ms, int32_t *id);   /* 0x4f27fd -> 0x506520 */
} yxx4_calls;
extern yxx4_calls g_yxx4_calls;

void yxx_chase_ends(gxx *o);              /* 0x4e61f0's parts for the second kind: the life's end, */
void yxx_chase(gxx *o, int32_t met);      /* its flight, */
void yxx_chase_reach(gxx *o);             /* its trail against the player */
void yxx_homing_shots(uint32_t n, gplayer *from, const float *at);   /* YSF_004e7840 (s0, s1, s2) */
void yxx_floe_update(gxx *o);             /* YSF_004f1640 (ECX) */
void yxx_cue_update(gxx *o);              /* YSF_004f21c0 (ECX) */
void yxx_pic_draw(drawrec *r, gxx *o);    /* YSF_004ebb30 (cdecl: sub 8's record callback) */
void yxx_update(gxx *o);                  /* YSF_004f2c70 (ECX) */
