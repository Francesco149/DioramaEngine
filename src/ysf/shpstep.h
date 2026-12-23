/* ysf/shpstep.h — GoWndShop2, the shop (yoshi/go_wndshop2.cpp): its window, its opening, its step and the pages' set-ups and updates (Ys VI: gshop.c,
 * gshopp.c, gshopu.c; the window's layout is Ys VI's, sh_wnd). Its pages' objects: menu.h (`sh_*`); its draw: shpdraw.c. */
#pragma once
#include "../gobj.h"
#include "../gshop.h"
#include "ysf/menu.h"

typedef struct ysh_refs {                 /* retail addresses in the comments */
    uint32_t *seq;                        /* 0x6066b0 the windows made */
    const void *vt;                       /* 0x55f4f8 GoWndShop2's vtable */
    int32_t *wheel_wait;                  /* 0x606668 polls the wheel stays deaf after a notch */
    IDirect3DBaseTexture9 **back, **panel;   /* 0x5c1f88, 0x5c1f84 */
    IDirect3DBaseTexture9 **bar_tex, **item_tex;   /* 0x5f55ec, 0x5f56a0 the description bar's */
    const char *const *path;              /* 0x57d45c by mode, two each: the panels' sheet, the back's */
    const int32_t *n;                     /* 0x57cebc by mode: the goods on the list */
    const int32_t *const *goods;          /* 0x57d32c by mode: their items */
    const int32_t *cap;                   /* 0x55ba74 by difficulty: how many of items 62, 63 there are */
    int32_t *bought23, *bought60, *bought61, *bought63;   /* 0x5c56f8, 0x5c565c, 0x5c5658, 0x5c56f4 */
    const uint8_t *whole, *follow;        /* 0x594761, 0x594760 */
    const void *cb_draw;                  /* 0x4d9010 */
} ysh_refs;
extern ysh_refs g_ysh;

typedef struct ysh_calls {
    void (*forged)(void);                 /* 0x4dd26a -> 0x5038b0 (Steam: a piece at its last level) */
} ysh_calls;
extern ysh_calls g_ysh_calls;

void *ysh_new(void *o);                                     /* YSF_004d8030 (s0) */
gobj *ysh_delete(gobj *o, int32_t f);                       /* YSF_004d8140 (ECX, s0) */
void ysh_dtor(gobj *o);                                     /* YSF_004d8160 (s0) */
void ysh_open(void *o, int32_t mode);                       /* YSF_004d82e0 (ECX, s0) */
void ysh_update(sh_wnd *w);                                 /* YSF_004d8d30 (ECX) */
int32_t ysh_step(sh_wnd *w);                                /* YSF_004d8e10 (s0; EAX 0: closed) */
void ysh_shade(const float *qty, int32_t mode, const float *list, const float *up, const float *ask);   /* YSF_004d2ac0 (EAX, s0 ..) */
void ysh_cmd_reset(void);                                   /* YSF_004d9170 */
void ysh_cmd_step(ginput in, int32_t *mode);                /* YSF_004d93f0 (mode EAX) */
void ysh_list_reset(int32_t n, const int32_t *ids);         /* YSF_004d9aa0 (EAX, s0) */
void ysh_list_step(ginput in, int32_t *mode);               /* YSF_004da1a0 */
void ysh_list_tint(uint8_t on, uint8_t fading);             /* YSF_004da8a0 (CL, s0) */
void ysh_qty_reset(void);                                   /* YSF_004daa90 */
void ysh_qty_step(ginput in, int32_t *mode, const float *row, int32_t item, int32_t *stock);   /* YSF_004dac40 */
void ysh_up_reset(void);                                    /* YSF_004dba80 */
void ysh_up_step(ginput in, int32_t *mode);                 /* YSF_004dbe20 */
void ysh_up_tint(uint8_t on, uint8_t fading);               /* YSF_004dc380 (CL, s0) */
float *ysh_up_rect(float *out);                             /* YSF_004dcad0 (EAX) */
void ysh_ask_reset(void);                                   /* YSF_004dcbe0 */
void ysh_ask_step(ginput in, int32_t *mode, const float *at);   /* YSF_004dcd30 */
