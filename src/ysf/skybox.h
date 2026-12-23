/* ysf/skybox.h — GoSkyBox and GoWndDemo of Felghana (object/go_skybox.cpp, 0x4be5b0 ..): the sky's destructor, the title / movie window's constructor,
 * destructor, end, and the title menu's picks. GoWndDemo's layout is Ys VI's (gwnddemo.h). */
#pragma once
#include <stdint.h>
#include "../gobj.h"
#include "../gwnddemo.h"
#include "../rfx.h"
#include "../rtitle.h"
#include "../rinput.h"
#include "../rsprite.h"
#include "../gwndzzz.h"
#include "../gmisc.h"
#include <stdio.h>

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
    const uint8_t *whole, *follow, *paused;   /* 0x594761, 0x594760, 0x59373b */
    const int32_t *no_sky;                /* 0x5c56fc */
    const float *subj;                    /* 0x5c407c [3] the camera's subject */
    const int32_t *overlay;               /* 0x605b3c [2] either: the sky goes through the draw list */
    const float *faces;                   /* 0x590488 [2][24][3] the unit box: two faces (a sky of two layers), all six */
    const void *cb_sky, *cb_title, *cb_movie;   /* 0x4bf180, 0x4c0b10, 0x4c1420 the draw records' callbacks */
    uint8_t *const *maps;                 /* 0x59475c */
    const int32_t *map;                   /* 0x5c4238 */
    const uint8_t *cleared;               /* 0x5bdc93 */
    const uint8_t *no_video;              /* 0x59614e */
    const char *const *movies;            /* 0x55d60c [6] */
    const int32_t *movie_bgm;             /* .rdata 0x55d624 [6] */
    const int32_t *bgm_pack;              /* 0x57d4c4 */
    void *const *board;                   /* 0x595340 */
    const void *steam_key2;               /* 0x5916c8 */
    const void *file_vt;                  /* 0x554cc4 */
    const int32_t *in_idx;                /* 0x5b6498 */
    const ginput *in_slots;               /* 0x5b6430 */
    const void *cb_diff0, *cb_diff1, *cb_diff2, *cb_diff3, *cb_diff4, *cb_diff5;   /* 0x4bf750 .. the picks by their address (dialog_add) */
    const void *cb_ta_story, *cb_back, *cb_new, *cb_load, *cb_ta, *cb_ach, *cb_opt, *cb_quit;
    int32_t *m2_state;                    /* 0x590980 the pause menu's page */
    uint8_t *m2_on;                       /* 0x590a34 */
    uint32_t *m2_mode;                    /* 0x5909ec */
    volatile int *movie_lock;             /* the bench's: raised while the movie's texture is locked (NULL without it) */
    uint8_t *menu;                        /* 0x5ec4f8 the menu's sprites (YSF_004c3ab0) */
} ysky_refs;
extern ysky_refs g_ysky;
typedef struct ysky_calls {
    void (*op_delete)(void *p);           /* 0x52f0b2 (the CRT's) */
    void (*achieve)(int32_t id);          /* 0x4bf719 → 0x502900 (platform) */
    BOOL (WINAPI *PostMessageA)(HWND w, UINT m, WPARAM a, LPARAM b);
    DWORD (WINAPI *GetModuleFileNameA)(HMODULE m, LPSTR out, DWORD n);
    void *(*fopen)(const char *path, const char *mode);   /* 0x52fdc0 (the CRT's) */
    int (*fclose)(void *f);               /* 0x52fe4e */
    void *(*op_new)(uint32_t n);          /* 0x52fee5 */
    void (*pics_free)(void);              /* 0x4c05bd -> 0x4eb7e0 */
    void *(*zzz_new)(void *o);            /* 0x4c0740 -> 0x4df720 */
    void (*zzz_open)(void *o);            /* 0x4c0759 -> 0x4df820 */
    void (*rank)(const void *w);          /* 0x4c0f4c -> 0x4e1f20 */
    void (*m2_a)(void);                   /* 0x4bfacd -> 0x4c4a00; the pages' set-ups, one call site each */
    void (*m2_b)(void);                   /* -> 0x4c5c90 */
    void (*m2_c)(void);                   /* -> 0x4c7730 */
    void (*m2_d)(void);                   /* -> 0x4c8b60 */
    void (*m2_e)(void);                   /* -> 0x4cb250 */
    void (*m2_f)(int32_t n, int32_t x, int32_t y);   /* -> 0x4cc420 */
    void (*m2_g)(int32_t a);              /* -> 0x4cd690 */
    void (*m2_h)(void);                   /* -> 0x4cf3b0 */
    void (*m2_i)(void);                   /* -> 0x4cfc90 */
    void (*m2_j)(int32_t state);          /* -> 0x4ceb80 */
    void (*m2_k)(void);                   /* -> 0x4d1340 */
    void (*m2_l)(void);                   /* -> 0x4d2f10 */
    void (*m2_m)(void);                   /* -> 0x4d35b0 */
    void (*m2_n)(void);                   /* -> 0x4d3e50 */
    void (*m2_o)(void);                   /* -> 0x4d5490 */
    void (*m2_p)(void);                   /* -> 0x4d7520 */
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

typedef struct ysky {                     /* GoSkyBox */
    uint8_t unk_000[0x20];
    D3DMATRIX world;                      /* +0x020 */
    uint8_t unk_060[0x100];
    float size;                           /* +0x160 the file's record: half the box's edge, */
    uint32_t vd[2];                       /* +0x164 every vertex's 4th and 5th dwords */
    uint32_t unk_16c;
    uint32_t n;                           /* +0x170 layers drawn */
    uint32_t box;                         /* +0x174 0: the two flat faces, moving; else all six */
    void *tex[6];                         /* +0x178 */
    float face[6][4][3];                  /* +0x190 */
    char name[0x50];                      /* +0x2B0 its .sbx */
    float scroll[6], speed[6];            /* +0x300, +0x318 u by layer, a sub-step's */
} ysky;
_Static_assert(sizeof(ysky) == 0x330 || sizeof(void *) != 4, "ysky");
void ysky_setup(void *o, const char *name);   /* YSF_004be6e0 (stdcall) */
void ysky_layers(uint32_t box, uint32_t n, void *o, float a, float b, float c, float d, float e, float f);   /* YSF_004beb50 */
void ysky_update(ysky *s);                /* YSF_004bf000 (thiscall) */
void ysky_draw(void *rec, ysky *s);       /* YSF_004bf180 (cdecl) */
void ydemo_update(gwnddemo *w);           /* YSF_004bf5f0 (thiscall) */
void ytitle_load(void);                   /* YSF_004bfa10 */
void ytitle_options(void);                /* YSF_004bfb70 */
void ytitle_start(gwnddemo *w);           /* YSF_004bfd30 (ESI) */
void ytitle_step(gwnddemo *w);            /* YSF_004c0680 (stdcall) */
void ymovie_start(gwnddemo *w, const char *dir, int32_t k);   /* YSF_004c0f60 (ECX dir, w, k) */
void ymovie_step(gwnddemo *w);            /* YSF_004c12c0 (ESI) */
void ymenu_sprites_init(void);            /* YSF_004c3ab0 */
