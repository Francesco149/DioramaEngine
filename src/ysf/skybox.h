/* ysf/skybox.h — GoSkyBox and GoWndDemo of Felghana (object/go_skybox.cpp, 0x4be5b0 ..): the sky's destructor, the title / movie window's constructor,
 * destructor, end, and the title menu's picks. GoWndDemo's layout is Ys VI's (gwnddemo.h). */
#pragma once
#include <stdint.h>
#include "../gobj.h"
#include "../gwnddemo.h"
#include "../rfx.h"

typedef void *ysky_ctx_fn(const void *key);
typedef struct ysky_refs {
    uint32_t *demo_seq;                   /* 0x606658 */
    const gobj_vt *vt_demo;               /* 0x55d654 */
    const gobj_vt *vt_base;               /* 0x55a91c */
    int32_t *demo_on;                     /* 0x5c4248 */
    rtitle_fx *fx;                        /* 0x593734 */
    rflash *flash;                        /* 0x5c3f28 */
    uint8_t *story;                       /* 0x59372a */
    uint8_t *title_mode;                  /* 0x59372b 0 the main menu, 1 difficulty, 2 time attack */
    uint8_t *diff;                        /* 0x5bdc97 the difficulty picked: 0 (normal and below), 1, 2 */
    uint8_t *rush, *very_easy, *inferno;  /* 0x5c1f78, 0x5c1f79, 0x5c1f7a the picks beside it (pstate.h) */
    uint8_t *attack;                      /* 0x5c1f7b 1: a time attack is being chosen */
    uint8_t *row;                         /* 0x5c1f7c the main menu's row */
    int32_t *ps_rush, *ps_half, *ps_inferno;   /* 0x5c5644, 0x5c5738, 0x5c5730 */
    const uint8_t *steam_on, *galaxy_on, *steam_off;   /* 0x5bdc90, 0x5bdc91, 0x5bdc92 */
    const void *steam_key;                /* 0x5916bc */
    ysky_ctx_fn *const *steam_ctx;      /* 0x592750 */
    HWND *hwnd;                           /* 0x593488 */
} ysky_refs;
extern ysky_refs g_ysky;
typedef struct ysky_calls {
    void (*op_delete)(void *p);           /* 0x52f0b2 (the CRT's) */
    void (*achieve)(int32_t id);          /* 0x4bf719 → 0x502900 (platform) */
    BOOL (WINAPI *PostMessageA)(HWND w, UINT m, WPARAM a, LPARAM b);
} ysky_calls;
extern ysky_calls g_ysky_calls;

void ysky_dtor(gobj *s);                  /* YSF_004be660 (stdcall) */
gobj *ysky_delete(gobj *s, int32_t f);    /* YSF_004be640 (thiscall) */
void *ysteam_first(void);                 /* YSF_004bf3f0 */
gwnddemo *ydemo_new(void *o);             /* YSF_004bf440 (stdcall) */
void ydemo_dtor(gwnddemo *w);             /* YSF_004bf530 (stdcall) */
gobj *ydemo_delete(gobj *o, int32_t f);   /* YSF_004bf510 (thiscall) */
void ydemo_map_set(gwnddemo *w, const char *map);   /* YSF_004bf620 (ECX map, w) */
void ydemo_end(gwnddemo *w);              /* YSF_004bf640 (ECX) */
void ytitle_run(void);                    /* YSF_004bf6e0 */
void ytitle_diff0(void);
void ytitle_diff1(void);
void ytitle_diff2(void);
void ytitle_diff3(void);
void ytitle_diff4(void);
void ytitle_diff5(void);
void ytitle_back(void);
void ytitle_new(void);
void ytitle_ta(void);
void ytitle_ta_story(void);
void ytitle_ach(void);
void ytitle_quit(void);
