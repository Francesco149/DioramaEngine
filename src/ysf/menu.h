/* ysf/menu.h — the camp menu's pages (GoWndMain2) and what the shop shares with them: Ys VI's rmenu.c / gmlist.c / gmitem.c, each
 * page an object of screen channels at a fixed address. Here: the draws (ysf/mendraw.c, ysf/shpdraw.c). */
#pragma once
#include <stdint.h>
#include "../rsprite.h"
#include "ysf/gstats.h"

typedef struct ysaveinfo {                /* 176 bytes (0x5948fc, 8 of them): a slot of the list */
    int32_t level;
    uint8_t unk_04[0x18];
    int32_t difficulty;                   /* +0x1C */
    uint8_t unk_20[4];
    int32_t easy, very_easy, inferno;     /* +0x24 */
    uint32_t frames;                      /* +0x30 the play time */
    char date[11], time[0x39];            /* +0x34, +0x3F */
    int32_t status;                       /* +0x78 0 none, 1 good, else broken */
    char place[0x34];                     /* +0x7C */
} ysaveinfo;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ysaveinfo) == 176 && __builtin_offsetof(ysaveinfo, time) == 0x3f && __builtin_offsetof(ysaveinfo, status) == 0x78, "ysaveinfo");
#endif

typedef int32_t ypic[3];                  /* a picture: the record, .., its text */
typedef struct ymenu_refs {               /* retail addresses in the comments */
    uint8_t *tabs;                        /* 0x5ec4f8 the tab bar (+0xC the open one) */
    uint8_t *equip;                       /* 0x5ecdc8 the equipment: +0 the focus, +4 the slot */
    uint8_t *items;                       /* 0x5efce0 the items */
    uint8_t *flags;                       /* 0x5f21e8 the items' other panel (Ys VI's flags panel): +0 the state */
    uint8_t *info;                        /* 0x5f49d0 the description bar */
    uint8_t *stats;                       /* 0x5906c8 the status panel: x, y, the channels */
    uint8_t *saves;                       /* 0x5f56a8 the save slots' list */
    uint8_t *ask_a, *ask_b, *ask_c;       /* 0x5f62d0, 0x5f6640, 0x5f69b0 the questions: +0x10, .. */
    uint8_t *config;                      /* 0x5f6c78 */
    uint8_t *extra;                       /* 0x5f8330 the extras' first page: +8 the byte that swaps the pictures' tables */
    uint8_t *extra2;                      /* 0x5f85f0 */
    uint8_t *pics;                        /* 0x5f88b0 the pictures' list: +4 the picture, +8 the chapter */
    uint8_t *book;                        /* 0x5fa110 a picture's page */
    uint8_t *help;                        /* 0x5fc6a0 */
    uint8_t *top;                         /* 0x590988 the shade over all; off when +0xAC is set */
    const int32_t *equip_slot;            /* 0x57d94c [30][10]: the item, its count, .. */
    const int32_t *item_slot;             /* 0x57dd84 [45][9]: the item, its count, .. */
    const int32_t *flag_group;            /* 0x57e1dc [21][10] */
    const uint8_t *flag;                  /* 0x5c5c90 */
    const int32_t *orbs;                  /* 0x5c56e0 [3] the three powers' levels */
    const int32_t *key_n;                 /* 0x5c583c */
    void *const *key_tex;                 /* 0x594538 [4] */
    const ysaveinfo *save;                /* 0x5948fc [8] */
    const char *const *diff;              /* 0x55a2d4 the difficulties' names */
    const int32_t *raval;                 /* 0x5c5690 */
    const int32_t *pic_n, *pic_n2;        /* 0x559374, 0x5593e4 a chapter's pictures; when extra[8] is set */
    const ypic *pic, *pic2;               /* 0x559578, 0x5596f8 */
    uint8_t *rec;                         /* 0x5c43b8 [][24] the enemies' records */
    const uint8_t *help_seen;             /* 0x5c5450 */
    uint8_t *sh_back, *sh_cmd, *sh_list, *sh_qty, *sh_up, *sh_ask;   /* 0x590ae0, 0x5fd8dc, 0x5fdce8, 0x5fec38, 0x5ff318, 0x5ff058 */
    const int32_t *up_slot;               /* 0x57d4dc [18][12]: the item, its count, the gold, the raval, .. */
} ymenu_refs;
extern ymenu_refs g_ym;

static inline rchannel *ym_ch(void *o, uint32_t off) { return (rchannel *)(void *)((uint8_t *)o + off); }
static inline void ym_draw(void *o, uint32_t off) { rs_channel_draw(ym_ch(o, off)); }
static inline int ym_shown(void *o, uint32_t off) { return (ym_ch(o, off)->diffuse & 0xff000000u) != 0; }
static inline int32_t ym_i32(const void *o, uint32_t off) { return *(const int32_t *)(const void *)((const uint8_t *)o + off); }
static inline void ym_row(void *o, uint32_t off, int n) { for (int i = 0; i < n; i++) ym_draw(o, off + 0xac * (uint32_t)i); }

void ym_draw_all(void *unused, const void *wnd);   /* YSF_004c48d0 */
void ym_equip_draw(void);                 /* YSF_004c72d0 */
void ym_items_draw(void);                 /* YSF_004c85f0 */
void ym_flags_draw(void);                 /* YSF_004cb060 */
void ym_info_draw(void);                  /* YSF_004cc0a0 */
void ym_stats_draw(const pstats *s);      /* YSF_004cc6a0 (s0 .. s14 the block) */
void ym_stats_equip(uint32_t id, int32_t cat);   /* YSF_004cd2d0 (EAX, s0) */
void ym_stats_shop(int32_t id, int32_t cat);     /* YSF_004cd470 (EAX, s0) */
void ym_saves_draw(void);                 /* YSF_004cda40 */
void ym_ask_c_draw(void);                 /* YSF_004cf2b0 */
void ym_ask_a_draw(void);                 /* YSF_004cfb90 */
void ym_ask_b_draw(void);                 /* YSF_004d0410 */
void ym_config_draw(void);                /* YSF_004d2320 */
void ym_extra_draw(void);                 /* YSF_004d34c0 */
void ym_extra2_draw(void);                /* YSF_004d38b0 */
void ym_pics_draw(void);                  /* YSF_004d4330 */
int32_t ym_pic_first(void);               /* YSF_004d5130 */
const uint8_t *ym_pic_rec(int32_t i);     /* YSF_004d5160 (ESI) */
void ym_book_draw(void);                  /* YSF_004d5b40 */
void ym_help_draw(void);                  /* YSF_004d79b0 */

void ysh_draw(void *unused, const void *wnd);    /* YSF_004d9010 */
void ysh_cmd_draw(void);                  /* YSF_004d9920 */
void ysh_up_draw(void);                   /* YSF_004dc550 */
void ysh_ask_draw(void);                  /* YSF_004dd430 */
