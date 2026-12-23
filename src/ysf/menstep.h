/* ysf/menstep.h — the camp menu's step: its input and the pages' updates (Ys VI: gmenu.c, gmpanel.c, gmgrid.c). The pages' objects: menu.h. */
#pragma once
#include <stdint.h>
#include "../gframe.h"
#include "../gmisc.h"
#include "../gmitem.h"
#include "../gmlist.h"
#include "ysf/menu.h"

typedef struct ymstep_refs {
    int32_t *wheel_wait;                  /* 0x606664 polls the wheel stays deaf after a notch */
    float *cursor_at;                     /* 0x5c22b4 [2] */
    int32_t *hold_a, *hold_b;             /* 0x59372c, 0x593730 cleared at the close */
    const int32_t *lang;                  /* 0x57e7ec 1: English */
    const char *const *tab_en, *const *tab_jp;      /* 0x559354, 0x5592c8 a tab's line in the bar */
    const char *const *equip_en, *const *equip_jp;  /* 0x559378, 0x5592e8 a slot's */
    const char *del_jp, *def_jp, *str_jp;           /* 0x55f1f0, 0x55f234, 0x55f218 */
    const char *item;                     /* 0x5c8a08 [][184]: the name, +0x4C the description */
    const char *const *item_pic;          /* 0x559160 by item */
    const char *const *key_pic;           /* 0x559144 [4] */
    const int32_t *flag_rows;             /* 0x55f1a0 [2][2] the places' two answers (x, y) */
    const int32_t *ask_c_rows;            /* 0x55f31c [2][2] */
    const int32_t *ask_rows;              /* 0x55f32c [3][2] */
    IDirect3DBaseTexture9 *const *map_tex;   /* 0x5bdd28 */
    uint8_t *const *maps;                 /* 0x59475c */
    const int32_t *here;                  /* 0x5c4238 */
    const int32_t *no_wing;               /* 0x5c568c set: items 60, 61 do not work */
    int32_t *place;                       /* 0x5c562c the place picked */
    uint8_t *const *player;               /* 0x5945dc */
    uint8_t *opt;                         /* 0x57d4cd [4] the four switches: the pad's digital walk, .. */
    uint8_t *digital;                     /* 0x5c1f7e */
    uint8_t *auto_run;                    /* 0x5c5d20 */
    int32_t *bgm_pack;                    /* 0x57d4c4 */
    const int32_t *bgm_now;               /* 0x5c1f80 */
    const int32_t *row_uv;          /* 0x5593f0 [14] */
    const int32_t *mouse;                 /* 0x5c226c */
    int32_t *vol_music, *vol_se, *vol_voice;   /* 0x57c7cc, 0x57c784, 0x57c7d0 */
    void *const *ds;                      /* 0x5b89c4 */
    const int32_t *pic_uv;          /* 0x559478 [32] */
    const char *const *pic_tex;           /* 0x559aac [1 + 3] the chapters' sheets: the first table's one, the second's three */
    int32_t no_text;                      /* 0x555baa the empty string's address, as the pictures' table has it */
} ymstep_refs;
extern ymstep_refs g_yms;

typedef struct ymstep_calls {
    void *(*fopen)(const char *path, const char *mode);   /* 0x52fdc0 (the CRT's) */
    int (*fclose)(void *f);               /* 0x52fe4e */
    void (*book_fill)(int32_t saved_edi); /* 0x4d635f -> 0x4d6690 the pages' texts and pictures */
    void (*book_turn)(int32_t saved_edi); /* 0x4d65f7 -> 0x4d6690 */
} ymstep_calls;
extern ymstep_calls g_yms_calls;

int32_t ym_step(wg_main2 *w);                               /* YSF_004c3f80 (s0) */
void ym_tabs_step(ginput in, int32_t *mode);                /* YSF_004c5360 */
void ym_equip_step(ginput in, int32_t *mode);               /* YSF_004c6530 */
float *ym_equip_rect(float *out);                           /* YSF_004c7530 (EAX) */
void ym_items_step(ginput in, int32_t *mode);               /* YSF_004c7b70 */
float *ym_items_rect(float *out);                           /* YSF_004c8890 (EAX) */
void ym_wing(void);                                         /* YSF_004c9bd0 */
void ym_map_free(void);                                     /* YSF_004c9da0 */
void ym_flags_step(ginput in, int32_t *mode, const float *anchor, int32_t id);   /* YSF_004c9dd0 (mode ECX) */
void ym_info_step(int32_t slot, int32_t mode, int32_t tab, int32_t item);        /* YSF_004cb770 (EAX, s0 ..) */
void ysh_info_step(int32_t item, int32_t mode, int32_t up);                      /* YSF_004cb9c0 (EAX, s0, s1) */
void ym_info_item(int32_t item);                            /* YSF_004cbae0 (s0) */
void ym_saves_step(ginput in, int32_t *mode);               /* YSF_004ce2c0 */
void ym_slider_step(rm_slider *s, ginput in, int32_t *mode);   /* YSF_004d0d60 (EAX) */
void ym_slider_default(rm_slider *s);                       /* YSF_004d1000 (ESI) */
void ym_marks_uv(void);                                     /* YSF_004d1a70 */
void ym_config_step(ginput in, int32_t *mode);              /* YSF_004d1b20 */
void ym_extra_step(ginput in, int32_t *mode);               /* YSF_004d31b0 */
void ym_extra2_step(ginput in, int32_t *mode);              /* YSF_004d38f0 */
void ym_pics_open(void);                                    /* YSF_004d3e00 */
void ym_pics_chapter(int32_t d);                            /* YSF_004d48c0 (s0) */
void ym_pics_move(int32_t d);                               /* YSF_004d4bd0 (s0) */
void ym_pics_step(ginput in, int32_t *mode);                /* YSF_004d4380 */
void ym_book_step(ginput in, int32_t *mode);                /* YSF_004d6290 (mode ECX) */
void ym_help_step(ginput in, int32_t *mode);                /* YSF_004d7a10 */
