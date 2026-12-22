/* ysf/ggfx.h — gfx/g_gfx.cpp in Felghana, what the bosses' classes make its own: the trails' files, the device reset's textures (the
 * mirrors' targets of five bosses, the last one and the mirror effects). The screenshot is gshot.c, the shadows gshadow.c. */
#pragma once
#include <stdint.h>
#include "image.h"
#include "rlocus.h"

typedef struct yggfx_refs {
    const char *const *trails;                              /* .rdata 0x55a2ec [6] */
    ritem52 *items;                                         /* 0x5c8810 [6] */
    const uint16_t *list_img;                               /* .rdata 0x55aaa4 [11]: the scene triangle lists' image slots */
    const uint8_t *built;                                   /* 0x593377 the pools are there */
} yggfx_refs;
extern yggfx_refs g_yggfx;

struct ymirror;                                             /* +0x40 its texture, +0x44 its depth surface */
typedef int32_t ymirror_make(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);
typedef struct yggfx_calls {
    int32_t (*sl2_load)(ritem52 *it, const char *path);     /* 0x415350 → 0x5072b0 (platform) */
    /* a mirror's target → 0x506ad0 (platform) */
    int32_t (*mk_boss1)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x41544d */
    int32_t (*mk_boss2)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x4154a6 */
    int32_t (*mk_boss3)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x4154fa */
    int32_t (*mk_boss4)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x41554e */
    int32_t (*mk_boss5)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x4155a3 */
    int32_t (*mk_boss8)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x415608 */
    int32_t (*mk_xx)(struct ymirror *m, int32_t w, int32_t h, float vw, float vh, float zn, float zf);   /* 0x415668 */
    void (*mk_boss7)(void *o);                              /* 0x4155c3 → 0x4a7400 (EDI) */
    /* a boss's target released (ESI) */
    void (*lost1)(void *o);                                 /* 0x4156ab → 0x47e160 */
    void (*lost2)(void *o);                                 /* 0x4156bc → 0x4809f0 */
    void (*lost3)(void *o);                                 /* 0x4156cd → 0x487050 */
    void (*lost4)(void *o);                                 /* 0x4156dd → 0x4957a0 */
    void (*lost5)(void *o);                                 /* 0x4156ee → 0x49eab0 */
    void (*lost7)(void *o);                                 /* 0x4156ff → 0x4a74a0 */
    void (*lost8)(void *o);                                 /* 0x41570f → 0x4b1360 */
    void (*blit)(rimage *dst, const int32_t *srect, const rimage *src);   /* 0x4159fb → 0x508ee0 (coreimg: img32_blit at 0, 0, no clip) */
} yggfx_calls;
extern yggfx_calls g_yggfx_calls;

void ytrails_load(void);                                    /* YSF_00415310 */
void ytex_rehook(void);                                     /* YSF_004153e0 */
void ytex_lost(void);                                       /* YSF_00415690 */
