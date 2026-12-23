/* ysf/xx3.h — GoXx's subs only Felghana has: the marker of a quick-saved position (6), the four screen mists (29 .. 32), the healing spring (18),
 * the event picture's set-up (8). */
#pragma once
#include <stdint.h>
#include "gxx.h"
#include "gscr_xx.h"

typedef struct yxx_mist {                 /* subs 29 .. 32, from +0x160 */
    uint32_t unk_160[3];
    uint32_t count;                       /* +0x16C whole sub-steps it runs */
    uint32_t n;                           /* +0x170 run so far */
    uint32_t unk_174;
    union { float k; void *model; gxx *last32; };   /* +0x178 sub 29: the share of the way to the look-at; 30: the first mesh's model; 31, 32: the last particle */
    union { float all; gxx *last; };      /* +0x17C sub 29: added to all three axes; 30: the last particle */
    float off[3];                         /* +0x180 sub 29: from the look-at */
    float rate[3];                        /* +0x18C each whole sub-step … */
    float sum[3];                         /* +0x198 … added up here */
    gxx *child;                           /* +0x1A4 its one particle */
    uint8_t made;                         /* +0x1A8 */
} yxx_mist;

typedef struct yxx_mark {                 /* sub 6: the actor's sprite where he quick-saved; the first 13 dwords ysf/frame.h's yxx_spec */
    float at[3];                          /* +0x160 */
    float yaw;                            /* +0x16C */
    int32_t aso, ani, mot;                /* +0x170 */
    uint32_t frame;                       /* +0x17C */
    float spr_y, unk_184;                 /* +0x180 */
    float base, ground, shadow;           /* +0x188 */
    gchan *chan;                          /* +0x194 */
    rvert28 *verts;                       /* +0x198 */
} yxx_mark;

void yxx_mark_setup(gxx *o, const void *spec);          /* YSF_004eaf80 (s0, EDX) */
void yxx_mark_update(gxx *o);                           /* YSF_004eb0e0 (EDI) */
void yxx_mist29_update(gxx *o);                         /* YSF_004f0010 (EDI) */
void yxx_mist30_update(gxx *o);                         /* YSF_004f0520 (EDI) */
void yxx_mist31_update(gxx *o);                         /* YSF_004f0890 (s0; pops 4) */
void yxx_mist32_update(gxx *o);                         /* YSF_004f0ba0 (s0; pops 4) */
void yxx_spring_update(gxx *o);                         /* YSF_004ed6d0 (ECX) */
int32_t yimg_kind(const char *path);                    /* YSF_004eb750 (EDI) */
void yxx_pic_setup(const void *spec, void *xx);         /* YSF_004eb810 (EDX, s0; pops 4) */
void yxx_pics_free(void);                               /* YSF_004eb7e0 */
void yxx_mirror_release(gxx *o);                 /* YSF_004ef5a0 (the GoXx in ESI) */

typedef struct yxx3_refs {
    int32_t *inside;                      /* 0x5c5704 the player stands in a spring */
    struct gplayer *const *players;       /* 0x5945dc [4] */
    uint32_t *fx_guard;                   /* 0x606ae4 bit 0: a function static, */
    float *fx_at;                         /* 0x606ad8 [3] (0, -1, 0) */
    void **v2_tex;                        /* 0x594e78 [8] */
} yxx3_refs;
extern yxx3_refs g_yxx3;
