/* ysf/main2.h — GoWndMain2, the camp menu (yoshi/go_wndmain2.cpp): its update, its end, the tab bar (Ys VI: gmisc.c, rmenu.c
 * rm_tabs, gdtor.c main2_dtor). Its input (0x4c3f80), its draw (0x4c48d0) and the pages are not ported. */
#pragma once
#include <stdint.h>
#include "../gmisc.h"
#include "../rsprite.h"

typedef struct ym2_refs {                 /* retail addresses in the comments */
    float *cursor_at;                     /* 0x5c22b4 [2] the cursor's place */
    void **infobar_tex, **page_tex, **flags_tex, **load_tex;   /* 0x5f55ec, 0x5f56a0, 0x5fa0fc, 0x5fd8d0 */
    int32_t *tab;                         /* 0x5ec504 the open tab (0 .. 7) */
    const uint8_t *tabs;                  /* 0x5ec508 the tab bar's channels: the bar, the sides 0x5ec5b4 / 0x5ec660, eight tabs 0x5ec70c, .. */
    uint32_t *dirty;                      /* 0x5c5488 */
    const uint8_t *whole, *follow;        /* 0x594761, 0x594760 */
    const void *cb_draw;                  /* 0x4c48d0 */
} ym2_refs;
extern ym2_refs g_ym2;

typedef struct ym2_calls {                /* the pages, not ported */
    int32_t (*step)(void *w);             /* 0x4c3ef8 -> 0x4c3f80 (0: closed) */
    void (*load_free)(void);              /* 0x4c3d51 -> 0x4d5430 */
} ym2_calls;
extern ym2_calls g_ym2_calls;

void ymain2_dtor(gobj *o);                /* YSF_004c3c50 (s0) */
gobj *ymain2_delete(gobj *o, int32_t f);  /* YSF_004c3c30 (ECX, s0) */
void ymain2_update(wg_main2 *w);          /* YSF_004c3ed0 (ECX) */
void ym2_tabs_draw(void);                 /* YSF_004c5950 */
