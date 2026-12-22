/* ysf/gstate.h — game/g_state.cpp's toggles, the checkpoint, prices (the frame: gframe.c; the lights: gscr_env.c). */
#pragma once
#include "win32.h"
#include "gactor.h"
#include "gobj.h"

typedef struct ygstate_refs {
    uint8_t *block, *ckpt;                /* 0x5c4118, 0x5c2300 */
    uint32_t *flags;                      /* 0x594768 bit 0 the main menu is open, bit 1 the shop */
    float *flash_target;                  /* 0x5c3f2c */
    uint8_t *no_exit, *fade_bgm;          /* 0x593739, 0x593738 */
} ygstate_refs;
extern ygstate_refs g_ygstate;
typedef struct ygstate_calls {            /* the unported callees */
    void *(*main2_alloc)(void);                                                    /* 0x42c1e0 */
    void *(*main2_new)(void *o);                                                   /* 0x4c3b90 */
    void (*main2_open)(void *o, int32_t mode);                                     /* 0x4c3da0 */
    void *(*shop_new)(void *o);                                                    /* 0x4d8030 */
    void (*shop_open)(void *o, int32_t mode);                                      /* 0x4d82e0 */
    void (*pl_reset)(gplayer *p, float a);                                         /* 0x438c10 */
} ygstate_calls;
extern ygstate_calls g_ygstate_calls;

void ypause_toggle(int32_t mode);                                      /* YSF_0042afa0 */
void yshop_toggle(int32_t mode);                                       /* YSF_0042b0a0 */
uint8_t yitem_worn(int32_t id);                                        /* YSF_0042bbe0 */
void ycheckpoint(void);                                                /* YSF_0042bc70 */
uint32_t yitem_price(int32_t id);                                      /* YSF_0042be60 */
void ypl_revive(void);                                                 /* YSF_0042bf20 */
