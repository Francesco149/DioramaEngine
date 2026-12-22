/* ysf/pools.h — the object pools' end and the CRT they stand on (the pools: gobj.c), an attack area between two points. */
#pragma once
#include <stdint.h>
#include "gobj.h"

typedef struct ypool_crt {                /* retail's CRT */
    int32_t (*rand)(void);                                                         /* 0x531785 */
    void *(*malloc)(uint32_t n);                                                   /* 0x5317f6 */
    void *(*aligned_malloc)(uint32_t n, uint32_t align);                           /* 0x531988 */
    void (*free)(void *p);                                                         /* 0x53199f */
    void (*aligned_free)(void *p);                                                 /* 0x53196e */
} ypool_crt;
extern ypool_crt g_ypool_crt;

gpool *ypool_init(gpool *p);                                           /* YSF_004187b0 */
void ypool_quit(gpool *p);                                             /* YSF_004187d0 .. */
void ypools_quit(void);                                                /* YSF_004173f0 */
void *yarea_ray_to(void *r, const float *a, const float *b);           /* YSF_00416ff0 */
