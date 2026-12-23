/* ysf/xx2.h — GoXx's second half in Felghana (0x4f2c70 .. 0x500d60); so far the projectile's maker (gxxnew.h xx_projectile), its set-up (sub 17) and the
 * hit volume's (sub 16). */
#pragma once
#include "gxx.h"
#include "gxxnew.h"

typedef struct yxx_proj_spec {            /* 31 dwords: Ys VI's and five more */
    gxx_proj_spec s;
    uint8_t more[0x14];
} yxx_proj_spec;
typedef struct yxx_proj {                 /* sub 17's block: the spec copied whole; Ys VI's part, then */
    gxx_proj p;
    int32_t side;                         /* +0x1C8 its effect's: 1; 0 of an owner whose volume lacks flag 8 (the player's party) */
    struct gxx_aim_rec *aim;              /* +0x1CC kinds 20, 21: the target (new[]), or NULL */
    float y0;                             /* +0x1D0 the party's: the height it starts at */
    uint8_t unk_74[4];
    gxx *light;                           /* +0x1D8 kind 21's */
} yxx_proj;
_Static_assert(sizeof(yxx_proj_spec) == 0x7c && __builtin_offsetof(yxx_proj, side) == 0x68 && __builtin_offsetof(yxx_proj, light) == 0x78, "yxx_proj");

typedef struct yxx_refs {
    const int32_t *difficulty;            /* 0x5c5648 */
    struct gplayer *const *player;        /* 0x5945dc */
    const float *zneg;                    /* 0x590f1c (0, 0, -1) */
    uint32_t *light_once;                 /* 0x6068b8 bit 0: a function static, */
    gxx_light *light;                     /* 0x591878 kind 21's light (its first 19 dwords) */
} yxx_refs;
extern yxx_refs g_yxx;

void yxx_attack_setup(gxx *x, const gxx_atk_spec *s);     /* YSF_00501720 */
void yxx_proj_setup(gxx *x, const yxx_proj_spec *s);      /* YSF_004f6090 */
