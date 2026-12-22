/* ysf/sprite.h — yoshi/cSprite.cpp where Felghana's differs from Ys VI's (rsprite.c has the channels themselves): the sprite
 * textures' sets, the text object's buffers, the 32-byte vertices' append; and the flat direction the menus' models use. */
#pragma once
#include <stdint.h>
#include "d3dbuf.h"

typedef struct yspr_def {                                   /* 12 bytes, .rdata 0x55a448 [58], 0x55a700 [13] (Ys VI: su_sprite_def) */
    const char *path;
    uint8_t in_set[4];                                      /* +4 loaded by set 0 / 1 / 2 / 4 */
    uint32_t fmt;
} yspr_def;
typedef struct yspr_refs {
    const yspr_def *defs;                                   /* 0x55a448 */
    const yspr_def *defs3;                                  /* 0x55a700: set 3 */
    uint8_t *yield;                                         /* 0x5b67c7, 0 while a set loads */
    const uint8_t *hires;                                   /* 0x57d4cc HighResoText */
} yspr_refs;
extern yspr_refs g_yspr;

void yspr_dir_flat(const float *v, float *out);             /* YSF_0040af20 */
void yspr_text_init(void);                                  /* YSF_0040afb0 */
void yspr_load(uint32_t set);                               /* YSF_0040b060 */
uint8_t yspr_put4(d3dvbuf *b, const void *q, uint32_t *start);   /* YSF_0040bf30 */
