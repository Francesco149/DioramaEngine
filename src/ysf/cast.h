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
typedef struct ycast_calls {              /* the HUD's (area hud), the system font's */
    void (*sys_draw)(const char *s, int32_t anchor, float x, float y, uint32_t color);   /* 0x41d26e -> 0x4122c0 (rf_sys_draw) */
    void (*gauge)(rtlvert1 *v, int32_t *n);             /* 0x41d38f -> 0x429ae0 */
    void (*quads1)(rtlvert1 *v, int32_t *n);            /* 0x41d425 -> 0x4295d0 */
    void (*quads0)(const rhud *o, rtlvert1 *v, int32_t *n);   /* 0x41d445 -> 0x428dc0 */
    void (*gauge1)(rtlvert1 *v, int32_t *n);            /* 0x41d4de -> 0x4297c0 */
    void (*draw)(const rhud *o);                        /* 0x41d551 -> 0x429c80 */
    void (*bar)(const rhud *o);                         /* 0x41d564 -> 0x428ae0 (hud_bar) */
} ycast_calls;
extern ycast_calls g_ycast_calls;
void yhud_task(struct drawrec *r, uint32_t arg);        /* YSF_0041d290 (a draw record's callback) */
void yfps_draw(struct drawrec *r, uint32_t arg);        /* FUN_00437440 / YSF_0041d1b0 (the same) */
