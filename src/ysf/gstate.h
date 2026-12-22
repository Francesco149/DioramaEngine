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
    int32_t *shake;                       /* 0x5c5d24 item 60: 3 */
    float *col_100;                       /* 0x606b90 {0, -1, 0}, made at the first item's use, */
    float *scale_8;                       /* 0x606b84 {0.8, 0.8, 0.8}, at the first item 61's on an actor: */
    uint32_t *made;                       /* 0x606b9c bits 0, 1 */
} ygstate_refs;
extern ygstate_refs g_ygstate;
typedef struct ygstate_calls {            /* the unported callees */
    void *(*main2_alloc)(void);                                                    /* 0x42c1e0 */
    void *(*main2_new)(void *o);                                                   /* 0x4c3b90 */
    void (*main2_open)(void *o, int32_t mode);                                     /* 0x4c3da0 */
    void *(*shop_new)(void *o);                                                    /* 0x4d8030 */
    void (*shop_open)(void *o, int32_t mode);                                      /* 0x4d82e0 */
    void (*pl_reset)(gplayer *p, float a);                                         /* 0x438c10 */
    /* yitem_use */
    void *(*popup_new)(void *o);                                                   /* 0x4b5680 */
    void (*popup_set)(void *o, const char *s, uint32_t rgb, float scale);          /* 0x4b57b0 */
    void *(*fx_spawn)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side, const void *stats,
                      float h, float i, int32_t j, int32_t k, int32_t l);          /* 0x4107b0 */
    void (*fx_attach)(void *fx, const void *m, const float *pos, const float *rot, const float *scale, int32_t d);   /* 0x4119f0 */
    uint8_t (*hp_add)(float v);                                                    /* 0x47a390 */
    void *(*fx_alloc)(void);                                                       /* 0x411d50 */
    void *(*fx_new)(void *o);                                                      /* 0x4116b0 */
    void (*fx_place)(void *fx, const float *pos, const float *rot, const float *scale);   /* 0x411890 */
    void (*fx_start)(void *fx, const void *stats, int32_t id, int32_t a, int32_t layer);   /* 0x4117d0 */
    void *(*script)(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* 0x424a20 */
    void (*hp_hud)(void);                                                          /* 0x47a290 */
} ygstate_calls;
extern ygstate_calls g_ygstate_calls;

void ypause_toggle(int32_t mode);                                      /* YSF_0042afa0 */
void yshop_toggle(int32_t mode);                                       /* YSF_0042b0a0 */
uint8_t yitem_worn(int32_t id);                                        /* YSF_0042bbe0 */
void ycheckpoint(void);                                                /* YSF_0042bc70 */
uint32_t yitem_price(int32_t id);                                      /* YSF_0042be60 */
void ypl_revive(void);                                                 /* YSF_0042bf20 */
void yitem_use(int32_t id);                                            /* YSF_0042b190 */
