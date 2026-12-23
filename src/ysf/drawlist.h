/* ysf/drawlist.h — the pacer's and the flush's Felghana side. */
#pragma once
#include <stdint.h>
#include "d3dbuf.h"

typedef struct dly_refs {                                   /* the input devices' state (the input area's) */
    uint8_t *dev;                                           /* 0x5b64a0 [0x2c0] */
    uint8_t *slots;                                         /* 0x5b6430 [0x68] */
    uint32_t *rep_n;                                        /* 0x5b639c */
} dly_refs;
extern dly_refs g_dly;

void pacer_lag_reset(void);                                 /* inlined at 0x5176a9 */
uint8_t yibuf_put(struct d3dibuf *b, const uint16_t *src, uint32_t n, uint32_t *start);   /* YSF_004c3a50 (s0, s1, ECX, EAX; AL) */
