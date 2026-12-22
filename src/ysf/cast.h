/* ysf/cast.h — the draws the linker left between Felghana's casts and its pools: the HUD's task, the frame rate. */
#pragma once
#include <stdint.h>
#include "d3dbuf.h"
#include "rhud.h"
struct drawrec;
typedef struct ycast_refs {
    const uint8_t *show_fps;              /* 0x57d4c9 the ini's ShowFPS (1: the number alone) */
    IDirect3DBaseTexture9 *const *tex;    /* 0x593b50 the HUD's texture */
    const rhud *objs;                     /* 0x57ef88 [4] (Ys VI: 3) */
    const int32_t *hidden;                /* 0x58edf8 not 0: only the enemy's bar */
} ycast_refs;
extern ycast_refs g_ycast;
void yhud_task(struct drawrec *r, uint32_t arg);        /* YSF_0041d290 (a draw record's callback) */
void yfps_draw(struct drawrec *r, uint32_t arg);        /* FUN_00437440 / YSF_0041d1b0 (the same) */
