/* ysf/update.h — the game's update (game/game.cpp's range 0x41a100..0x41c6b8). The object sweeps are gobj.c's; Ys VI's update: gupdate.c. */
#pragma once
#include "gupdate.h"
#include "gobj.h"
#include "gplitem.h"
#include "rcursor.h"
#include "rhud.h"

typedef void ydlg_cb(void);
typedef struct yupd_refs {
    const uint32_t *open;                 /* 0x594768 the open windows (bits; frozen) */
    uint8_t *paused, *paused2;            /* 0x59373b, 0x59373a */
    uint8_t *follow, *active;             /* 0x594760, 0x593736 */
    const uint8_t *whole;                 /* 0x594761 */
    uint8_t *no_exit, *fade_bgm;          /* 0x593739, 0x593738 */
    uint32_t *busy;                       /* 0x5948a4 */
    uint8_t *vis;                         /* 0x5c4238, the visit's block from the map on (YV below) */
    uint32_t *frames;                     /* 0x5c5728 */
    int32_t *ta_on, *ta_run;              /* 0x5c570c, 0x5c5710 */
    const int32_t *fell;                  /* 0x5c5678 a boss fight is on */
    uint32_t *ta_now, *ta_split;          /* 0x593730, 0x59372c */
    uint32_t *ta_wait;                    /* 0x6065c8 frames since the fight's end */
    const uint8_t *fire_blur;             /* 0x57d4d1 */
    const float *hud_dim;                 /* 0x5c5cd4 */
    const int32_t *hud_on;                /* 0x5c56ec */
    float *hud_alpha;                     /* 0x5945d0 */
    uint32_t *hud_color;                  /* 0x5945d4 */
    const uint8_t *lantern_on, *scroll_on;   /* 0x59614a, 0x596149 */
    const uint32_t *equip;                /* 0x5c4324 bit 8: the brighter light */
    gplayer *const *player, *const *subject;   /* 0x5945dc, 0x5945d8 */
    uint32_t *zero3;                      /* 0x593764 */
    const uint8_t *show_fps;              /* 0x57d4c9 */
    rhud *huds;                           /* 0x57ef88 [4] */
    rcursor *cursor;                      /* 0x5c2260 */
    rflash *flash;                        /* 0x5c3f28 */
    const float *grid_amp;                /* .rdata 0x55ac28 [36] */
    const int32_t *map, *title_map;       /* 0x5c4238, 0x593710 */
    const int32_t *hurt_by;               /* 0x5c58e0 [3] what the player died of */
    const int32_t *lang;                  /* 0x57e7ec */
    const char *t_retry, *t_title;        /* .rdata 0x55ac0c, 0x55ac14 the other language's */
    void (*cb_retry)(void);               /* 0x41a400: addresses that go into the dialog and the draw list */
    void (*cb_title)(void);               /* 0x41a490 */
    void (*cb_lantern)(drawrec *r, uint32_t arg);   /* 0x41d570 */
    void (*cb_hud)(drawrec *r, uint32_t arg);       /* 0x41d290 */
    void (*cb_fps)(drawrec *r, uint32_t arg);       /* 0x41d1b0 */
} yupd_refs;
extern yupd_refs g_yupd;
typedef struct yupd_calls {               /* the unported callees */
    void (*ta_end)(void);                                                          /* 0x4e2420 */
    void (*update)(gobj *o);                                                       /* an object's update, its table's +8 */
    void (*del_sweep)(gobj *o, int32_t f);                                         /* its destructor, +4: the sweep's, */
    void (*del_reset)(gobj *o, int32_t f);                                         /* the reset's, */
    void (*del_reset2)(gobj *o, int32_t f);                                        /* its last seven */
    void *(*xx_new)(void *o);                                                      /* 0x4e25a0 */
    void (*xx_image)(void *xx, const void *spec);                                  /* 0x500c80 */
    void *(*dlg_new)(void *o);                                                     /* 0x4c19f0 */
    void (*dlg_setup)(void *d, const char *text, const float *at, int32_t a);      /* 0x4c1db0 */
    void (*dlg_add1)(void *d, const char *text, ydlg_cb *cb);                 /* 0x4c1f60 */
    void (*dlg_add1b)(void *d, const char *text, ydlg_cb *cb);
    void (*dlg_add2)(void *d, const char *text, ydlg_cb *cb);
    void (*dlg_layout)(void *d);                                                   /* 0x4c1fc0 */
} yupd_calls;
extern yupd_calls g_yupd_calls;

void yobjs_destroy(gobj *o, uint32_t site);   /* gobj.c's g_gobj.destroy */
void ymesh_home(gmeshobj *m);             /* YSF_0041a110 */
void yretry(void);                        /* YSF_0041a400 */
void ytitle(void);                        /* YSF_0041a490 */
void ygame_over(void);                    /* YSF_0041a510 */
void ygame_update(void);                  /* YSF_0041aa10 */
void ygstep_update(void);                 /* YSF_0041bb30 */
