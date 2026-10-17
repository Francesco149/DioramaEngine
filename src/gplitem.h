/* gplitem.h — the player's statuses, items and end: a status inflicted (0x44f620: its timer, aura and sound) and cured
 * (0x44e990), the revival by the worn accessory 45 (0x44ef90: the white flash, effect 251, the accessory used up, HP full),
 * an item's use (0x446590: the heals 16..21 — the companions' too, 21 also every sword's boost gauge —, the cures 25..27, the
 * stat raises 22..24; its effect 100 and a popup), and the game over (0x437790: the screen dimmed, the banner
 * "gameover.dds" — a GoXx sub 14 set up by 0x4b7180 —, the "Retry" / "Return to Title" dialog whose picks are 0x437710 /
 * 0x436480, the music). Retail globals behind pointers (also pstate g_ps 0x5799d0 — the equipment's flags +0x3C, item
 * counts, accessories, the bonuses, the worn sword —, the item table g_ps_items 0x57dc08 and the Catastrophe count
 * g_ps_catastrophe 0x57a014); the unported callees and the ported ones reaching gates one pointer per retail call site;
 * tools/rhost binds both (rh_gplitem.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gxx.h"
#include "rdialog.h"
#include "rfx.h"

typedef struct gplitem_refs {             /* retail addresses in the comments */
    gplayer *const *players;              /* 0x578a80 [3] (1, 2: the companions an item heals) */
    uint32_t *status;                     /* 0x57a0f8 the statuses (1 poison, 8, 0x10, 0x20) */
    int32_t *status_t;                    /* 0x57a0fc [4] their frames left */
    const int32_t *spring;                /* 0x579ce8 the player stands in a spring (gxx.h inside): no status takes */
    float *rv_at;                         /* 0x5a09a4 [3] the revival's effect point (0, −1, 0): a function static … */
    uint32_t *rv_guard;                   /* 0x5a09b0 … bit 0 its guard */
    float *it_at;                         /* 0x5a0880 [3] an item's effect point (0, −1, 0) … */
    uint32_t *it_guard;                   /* 0x5a088c … bit 0 */
    uint8_t *no_exit;                     /* 0x577d05 the exits off (gload.h): set by the game over, which shows once */
    rflash *flash;                        /* 0x579628 the screen flash / the transition's fade (gfade.h) */
    const int32_t *ta_on;                 /* 0x579cf0 time attack: no banner, no music */
    const int32_t *map;                   /* 0x579930 gvisit.map: Retry's map */
    const int32_t *title_map;             /* 0x577cdc the title's map (0x445db0 sets it): Return to Title's */
    uint32_t *ta_now, *ta_split;          /* 0x577cfc / 0x577cf8 the time attack's times (Return to Title zeroes them) */
    uint8_t *fade_bgm;                    /* 0x577d04 the music fades out with the map change */
    uint32_t *banners;                    /* 0x5b8fe0 the banners' set-up count (nothing reads it) */
    void (*cb_retry)(void);               /* the dialog lines' pick callbacks (retail addresses the pick 0x49a750 calls): retail
                                           * 0x437710 (game_retry) … */
    void (*cb_title)(void);               /* … 0x436480 (game_title) */
} gplitem_refs;
extern gplitem_refs g_gplitem;

typedef struct gxx_banner_spec {          /* 0x58 bytes: 0x4b7180's */
    char path[0x50];                      /* +0x00 the image (data\image\…; map_name00..21: render mode 0x4042) */
    uint32_t hold;                        /* +0x50 → +0x164 */
    uint32_t alt;                         /* +0x54 → +0x168 */
} gxx_banner_spec;

typedef void *pli_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                        const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (cdecl) */
typedef void pli_num_fn(int32_t v, const float *at, int32_t rgb);                                 /* 0x46cd10 (cdecl) */
typedef struct gplitem_calls {            /* one per retail call site (rhost: its entry ESP − the frame there = the ESP before
                                           * the site's argument pushes) */
    /* 0x44f620 (sub esp 24h; esi, ebx: every site at entry − 0x2C) */
    pli_fx_fn *st_fx1;                    /* 0x44f723 → 0x429a20 (fx_spawn: poison's aura, 137) */
    pli_fx_fn *st_fx8;                    /* 0x44f853 → 0x429a20 (140) */
    pli_fx_fn *st_fx10;                   /* 0x44f983 → 0x429a20 (138) */
    pli_fx_fn *st_fx20;                   /* 0x44fab3 → 0x429a20 (139) */
    /* 0x44ef90 (push −1 / handler / fs:0, sub esp 30h, esi, the cookie: entry − 0x44) */
    pli_fx_fn *rv_fx;                     /* 0x44f0d1 → 0x429a20 (251) */
    /* 0x446590 (push −1 / handler / fs:0, sub esp 64h, ebx ebp esi edi, the cookie: entry − 0x84) */
    pli_fx_fn *it_fx;                     /* 0x4466b2 → 0x429a20 (100) */
    void (*it_boost)(float v, int32_t scaled);   /* 0x44677d → 0x44fea0 (boost_add; its entry − 0x84 − 0xC) */
    pli_num_fn *it_num1;                  /* 0x446817 → 0x46cd10 (dmg_number: companion 1's heal; − 0x84 − 0x10) */
    pli_num_fn *it_num2;                  /* 0x4468a5 → 0x46cd10 (companion 2's) */
    void (*it_stats)(void);               /* 0x446a6e → 0x42ecf0 (ps_update; − 0x84 − 4) */
    /* 0x437790 (push −1 / handler / fs:0, sub esp 64h, esi, the cookie: entry − 0x78) */
    void (*go_banner)(gxx *x, const gxx_banner_spec *s);   /* 0x4378a6 → 0x4b7180 (banner_setup; − 0x78 − 8) */
    void (*go_layout)(rdialog *w);        /* 0x43792e → 0x49a500 (dialog_layout; − 0x78 − 4) */
    void (*go_bgm)(int32_t id, int32_t a);   /* 0x437949 → 0x43df10 (bgm_play; − 0x78 − 0xC) */
    /* 0x4b7180 (esi, edi: entry − 8) */
    uint32_t (*banner_tex)(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c);   /* 0x4b7396 →
                                           * 0x4de640 (cdecl: an image texture loaded; EAX it, 0 failed) */
} gplitem_calls;
extern gplitem_calls g_gplitem_calls;

void status_add(int32_t bits);            /* FUN_0044f620 (cdecl) */
void status_cure(int32_t k);              /* FUN_0044e990 (cdecl; EAX unread) */
uint8_t pl_revive(void);                  /* FUN_0044ef90 (cdecl; AL) */
void item_use(int32_t id, int32_t quiet); /* FUN_00446590 (cdecl) */
void game_over(void);                     /* FUN_00437790 (cdecl) */
void game_retry(void);                    /* FUN_00437710 (cdecl: the game over's "Retry") */
void game_title(void);                    /* FUN_00436480 (cdecl: its "Return to Title"; EAX unread) */
void flash_out(rflash *f);                /* FUN_004426e0 (thiscall: value 0, target 1) */
void banner_setup(gxx *x, const gxx_banner_spec *s);   /* FUN_004b7180 (thiscall, retn 4; EAX the texture, unread) */
char *crt_itoa(int32_t v, char *buf, int32_t radix);   /* FUN_004fb86c (_itoa) */
