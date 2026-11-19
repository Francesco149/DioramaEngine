/* rtitle.h — the title screen's draw (a render task): the background picture over the whole backbuffer
 * (its 4:3 fit and side channels on wide screens), then two overlays faded in and out by flags — 0x49f300
 * (the time attack's records / leaderboards: title_extra) and the ranking (record times by difficulty) —,
 * and the time attack menu's cursor bar (0x49f0b0). Retail layout; tools/rhost binds the port to retail's
 * globals. */
#pragma once
#include <stdint.h>
#include "rtext.h"

typedef struct rtitle_fx {                /* retail 0x577d00 */
    uint8_t rank_on;                      /* 0x577d00: fade the ranking in (else out) */
    uint8_t extra_on;                     /* 0x577d01: … the other overlay (0x49f300) */
    uint8_t unk_2[6];
    float rank;                           /* 0x577d08 0..1 */
    float extra;                          /* 0x577d0c 0..1 */
} rtitle_fx;

typedef struct rtitle_refs {
    rtitle_fx *fx;
    IDirect3DBaseTexture9 **rank_tex;     /* 0x5780cc */
    const uint32_t *records;              /* 0x5777ac: by difficulty, 8 bytes apart (ms) */
    const uint32_t *records_cata;         /* 0x577794: … in Catastrophe mode */
    rtlvert1 *rank_quad;                  /* 0x5b8f08: a function-static quad … */
    uint32_t *rank_quad_init;             /* 0x5b8f78: … and its guard (bit 0) */
    void (*extra)(const void *wnd);       /* the call 0x498d75 → 0x49f300 (thiscall on the window) */
} rtitle_refs;
extern rtitle_refs g_title;
extern const char *const title_diff_names[3];   /* retail 0x533e20 (the same strings as 0x530b30) */

void fmt_time(char *buf, uint32_t ms);              /* FUN_004459a0 */
void ta_fmt_time(char *buf, uint32_t ms);           /* FUN_0049ee00 (ECX buf, EAX ms): no hours field under an hour */

typedef struct rtitle_extra_refs {        /* the time attack overlay's and cursor bar's inputs (retail addresses) */
    rtlvert1 *quad;                       /* 0x5b8e90: 0x49f300's function-static quad … */
    uint32_t *quad_init;                  /* 0x5b8f00: … and its guard (bit 0) */
    const uint8_t *difficulty;            /* 0x578c0f the title's difficulty choice (0 Normal, 1 Hard, 2 Nightmare) */
    const uint8_t *story;                 /* 0x577cf6 the run started from the story (a leaderboard's "Story Mode") */
    const int32_t *catastrophe;           /* 0x57a014 > 0: Catastrophe's records and names */
    IDirect3DBaseTexture9 *const *bar_tex;   /* 0x57894c the cursor bar's texture */
} rtitle_extra_refs;
extern rtitle_extra_refs g_title_extra;
typedef struct rtitle_extra_calls {       /* Steam (0x5b955c non-zero only): one per retail call site */
    void (*lb_request)(void *lb, int32_t board, int32_t start);   /* 0x49f602 → 0x4c17b0 (thiscall on the leaderboards:
                                           * download a page: the board's kind, its first entry) */
    const char *(*persona)(uint32_t id_lo, uint32_t id_hi);       /* 0x49fde3 / 0x49fe10: SteamInternal_ContextInit(0x557710)
                                           * +8 = ISteamFriends, its slot 7 GetFriendPersonaName(CSteamID) */
} rtitle_extra_calls;
extern rtitle_extra_calls g_title_extra_calls;
extern const char *const title_stage_names[18];   /* retail 0x533d90 (= 0x533dd8): "Boss Rush", the 17 bosses */
extern const int32_t title_diff_x[3];             /* retail 0x533fac: the difficulty names' x (+ 212) */
void title_extra(const void *wnd);                  /* FUN_0049f300 (cdecl; title_draw's call 0x498d75 holds ECX: the window) */
void wndzzz_draw(void *rec, const void *wnd);       /* FUN_0049f0b0 (a draw callback: GoWndZzz's cursor bar) */
void title_rank(const void *wnd);                   /* FUN_004a0590 (ECX: the window, unused) */
void title_draw(void *rec, const void *wnd);        /* FUN_00498a20 (a render task) */

typedef struct rtexobj {                  /* a loaded picture (0x4018f0) */
    uint8_t unk_00[0x30];
    IDirect3DBaseTexture9 *tex;           /* +0x30 */
} rtexobj;
typedef struct rtitle_load {              /* the title's load window (0x499520 queues its preview) */
    uint8_t unk_000[0x2c4];
    const rtexobj *pic;                   /* +0x2c4 the selected save's picture */
    uint32_t w, h;                        /* +0x2c8 its size in its power-of-two texture */
} rtitle_load;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rtitle_load, pic) == 0x2c4 && __builtin_offsetof(rtexobj, tex) == 0x30, "rtitle_load");
#endif
void title_preview_draw(void *rec, const rtitle_load *l);   /* FUN_00499010 (a draw callback) */
