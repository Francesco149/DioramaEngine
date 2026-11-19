/* gwndzzz.h — GoWndZzz's update (0x4a0ad0: its virtual update, vtable 0x533e30 slot 2; the game update's GU_WNDZZZ site):
 * the title's time attack menu (created by 0x499cb0, opened by 0x49ebb0). Three levels: 0 the stages (0 the boss rush,
 * 1..17 a boss; with Steam row 18 the leaderboards; then back), 1 the leaderboards' stages (18 back), 2 a stage's Steam
 * leaderboard (15 rows a page; with more than 15 entries prev / next, then the board's kind, then back). A whole sub-step
 * steps the row (the keys' repeat, or the mouse while it steers) and the buttons: 0x12000 picks (a stage: the time attack
 * starts and the window dies; an entry: Steam's overlay on that user), 0x4000 goes back (from level 0: the window dies);
 * drawing with a row, its record on layer 13 (the cursor bar 0x49f0b0). Retail globals behind pointers; tools/rhost binds
 * them. Also the time attack's stage advance 0x4a0a20 and its end 0x4a0980 (the game update calls the advance). */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gframe.h"
#include "rdialog.h"
#include "rfx.h"

typedef struct gwndzzz {                  /* GoWndZzz (pool 0x55a050, operator new 0x180; the constructor 0x49ead0 zeroes
                                           * +0x160..+0x174) */
    uint8_t unk_000[0x160];               /* GoBase (gobj: +0x11 state, +0xa0 flags) */
    int32_t unk_160;
    int32_t row;                          /* +0x164 the cursor's row (−1: none, no record; −2 a pick's transient) */
    int32_t level;                        /* +0x168 0 the stages, 1 the leaderboards' stages, 2 a leaderboard */
    int32_t fetched;                      /* +0x16C the page's entries requested (the overlay 0x49f300 requests them at 0) */
    int32_t board;                        /* +0x170 the leaderboard's request (0 global: one page fetched, the board's
                                           * count; 1 around the user, 2 friends: every entry fetched, paged here) */
    int32_t page;                         /* +0x174 15 rows a page */
    uint8_t unk_178[8];
} gwndzzz;

typedef struct gleader_entry {            /* 52 bytes: a downloaded entry (0x4c0d00 resets 300) */
    uint32_t id[2];                       /* +0x00 the user's CSteamID (low, high) */
    uint8_t unk_08[0x20];                 /* +0x08 the name ("UNKNOWN"), … */
    int32_t rank;                         /* +0x28 its global rank (0x49f300: "%d") */
    uint32_t score;                       /* +0x2C its time (ms; 0x49ee00) */
    uint8_t unk_30[4];
} gleader_entry;
typedef struct gleaderboard {             /* Steam's leaderboards (retail's object at *0x5b955c, made by 0x408180 with Steam) */
    int32_t got;                          /* +0x0000 the entries downloaded (0x4c1350) */
    uint8_t unk_0004[0x2a34];
    int32_t err;                          /* +0x2A38 1 the find failed (0x4c0be0), 2 the upload, 3 the download (0: none) */
    uint8_t ready;                        /* +0x2A3C the entries downloaded */
    uint8_t unk_2a3d[0x17];
    int32_t total;                        /* +0x2A54 the board's entry count */
    gleader_entry entry[300];             /* +0x2A58 */
    uint8_t unk_6748[0xa0];
    uint32_t handle[2];                   /* +0x67E8 the found board (SteamLeaderboard_t; 0: none — 0x49f300 requests a page
                                           * only with one) */
} gleaderboard;

typedef struct ta_record {                /* 12 bytes: a time attack's record (difficulty × 18 + stage; stage 0 the boss rush) */
    uint32_t ms;                          /* +0x0 the best time (ms; 0: none) */
    uint8_t unk_4[6];
    uint8_t fresh;                        /* +0xA a new best (0x49eef0 / 0x49efa0 set it) */
    uint8_t unk_b;
} ta_record;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gwndzzz, row) == 0x164 && __builtin_offsetof(gwndzzz, board) == 0x170 &&
               __builtin_offsetof(gwndzzz, page) == 0x174 && sizeof(gwndzzz) == 0x180, "gwndzzz");
_Static_assert(sizeof(gleader_entry) == 0x34 && __builtin_offsetof(gleaderboard, err) == 0x2a38 &&
               __builtin_offsetof(gleaderboard, ready) == 0x2a3c && __builtin_offsetof(gleaderboard, total) == 0x2a54 &&
               __builtin_offsetof(gleaderboard, entry) == 0x2a58 && __builtin_offsetof(gleaderboard, handle) == 0x67e8 &&
               __builtin_offsetof(gleader_entry, rank) == 0x28, "gleaderboard");
_Static_assert(sizeof(ta_record) == 12 && __builtin_offsetof(ta_record, fresh) == 0xa, "ta_record");
#endif

typedef struct gwndzzz_refs {             /* its inputs (retail addresses in the comments) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    const int32_t *in_idx;                /* 0x5db224 the current input slot */
    const ginput *in_slots;               /* 0x5db228 [2] */
    const int32_t *mouse;                 /* 0x578c24 the mouse steers (the cursor 0x578c18 +0x0C, rcursor.h): rows by it */
    gleaderboard *const *lb;              /* 0x5b955c Steam's leaderboards (0: no Steam) */
    int8_t *stage;                        /* 0x578c12 the time attack's stage (0 the boss rush, 1..17 a boss; rhud.h's
                                           * ta_unset: non-zero, no run total) */
    uint8_t *title_mode;                  /* 0x577cf7 the title's mode: 6 a stage picked, 5 back out of the menu */
    const char *const *stage_map;         /* .rdata 0x533d48 [18] the stages' map directories (0x498440's argument) */
    const char *steamid;                  /* .rdata 0x534038 "steamid" (the overlay's dialog) */
    ta_record *rec;                       /* 0x577a50 [54] the records (0x49eeb0) … */
    ta_record *rec_cat;                   /* 0x5777c8 [54] … Catastrophe's */
    void (*cb)(drawrec *r, uint32_t arg); /* the record's callback: retail 0x49f0b0 (rtitle.c wndzzz_draw) */
} gwndzzz_refs;
extern gwndzzz_refs g_gwndzzz;
typedef struct gwndzzz_calls {            /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*se_entry)(int32_t id, int32_t b);   /* 0x4a0c0d → 0x4432a0 (gs_play, ported — every se_* is; cdecl: the sound
                                               * effect; (0, 0x400)): an entry */
    void *(*friends)(void);               /* 0x4a0c15 → 0x498650 (ISteamFriends: SteamInternal_ContextInit(0x557710) +8) */
    void (*overlay)(void *friends, const char *dialog, uint32_t id_lo, uint32_t id_hi);   /* 0x4a0c47 → [[friends] + 0x74]
                                           * (thiscall, ECX friends; ActivateGameOverlayToUser(dialog, CSteamID); pops 12) */
    void (*se_prev)(int32_t id, int32_t b);    /* 0x4a0c5c → 0x4432a0 (0, 0x400) */
    void (*se_next)(int32_t id, int32_t b);    /* 0x4a0cb5 → 0x4432a0 (0, 0x400) */
    void (*se_board)(int32_t id, int32_t b);   /* 0x4a0d06 → 0x4432a0 (0, 0x400) */
    void (*se_empty)(int32_t id, int32_t b);   /* 0x4a0d2d → 0x4432a0 (0, 0x400) */
    void (*lb_retry)(int32_t stage);      /* 0x4a0d57 → 0x49ebe0 (cdecl: the stage's leaderboard found; (int8) 0x578c12) */
    void (*se_lbstage)(int32_t id, int32_t b); /* 0x4a0db1 → 0x4432a0 (0, 0x400; its 8 bytes stay pushed over 0x4a0dde) */
    void (*lb_find)(int32_t stage);       /* 0x4a0dde → 0x49ebe0 (the row) */
    void (*se_stage)(int32_t id, int32_t b);   /* 0x4a0e0c → 0x4432a0 (0, 0x400) */
    void (*demo_map)(void *demo, const char *map);   /* 0x4a0e85 → 0x498440 (thiscall, ECX GoWndDemo's live[0]: the map's
                                           * id (0x440b30) into +0x2BC; pops 4) */
    void (*ta_begin)(void);               /* 0x4a0e8f → 0x4989e0 (0x42f400(0, 0) with 0x57a014 kept; GoWndDemo's 0x498940;
                                           * the music's fade 0x4d4e30(1500)) */
    void (*se_back0)(int32_t id, int32_t b);   /* 0x4a11ab → 0x4432a0 (1, 0x400) */
    void (*se_back1)(int32_t id, int32_t b);   /* 0x4a11db → 0x4432a0 (1, 0x400) */
    void (*se_back2)(int32_t id, int32_t b);   /* 0x4a1205 → 0x4432a0 (1, 0x400) */
} gwndzzz_calls;
extern gwndzzz_calls g_gwndzzz_calls;

void wndzzz_update(gwndzzz *w);           /* FUN_004a0ad0 (thiscall: GoWndZzz's virtual update) */

typedef struct gwndzzz_class_refs {       /* GoWndZzz's class (retail addresses) */
    uint32_t *seq;                        /* 0x5b8e88 its id sequence */
    const struct gobj_vt *vt;             /* .rdata 0x533e30 its vtable (0x426bf0, 0x49f040, 0x4a0ad0) */
    const uint8_t *story;                 /* 0x577cf6 the run started from the story: the menu opens on row 0 */
} gwndzzz_class_refs;
extern gwndzzz_class_refs g_gwndzzz_class;
gwndzzz *wndzzz_new(void *o);             /* FUN_0049ead0 (thiscall: the constructor; EAX o) */
void wndzzz_open(gwndzzz *w);             /* FUN_0049ebb0 (thiscall; EAX 0, read by no caller) */
struct gobj *wndzzz_delete(struct gobj *o, int32_t f);   /* FUN_0049f040 (thiscall, retn 4: the scalar deleting destructor) */
void ta_clear_new(void);                  /* FUN_0049eeb0 (no arguments): both tables' new-best flags cleared */

/* the time attack's stage advance 0x4a0a20 (the game update's call 0x438300 while 0x579cf0 == 2) and its end 0x4a0980 */
typedef struct gta_refs {                 /* their inputs (retail addresses in the comments) */
    const uint8_t *no_exit;               /* 0x577d05 the exits off (the game over): the run ends */
    const int32_t *sword;                 /* 0x579c48 the worn sword (pstate +0x278) … */
    uint8_t *ta_sword;                    /* 0x577cf5 … its low byte: the sword the next stage starts with */
    int32_t *stage_n;                     /* 0x579cf8 the run's stage (17: the boss rush's last) */
    float *gauge;                         /* 0x57a0c8 [3] the swords' boost gauges (the fourth kept) */
    float *exp;                           /* 0x579a7c pstate stats.exp */
    float *f_579abc;                      /* 0x579abc pstate +0xEC */
    float *exp_base;                      /* 0x57a11c the Exp the level started at */
    int32_t *level;                       /* 0x579a94 pstate stats.level */
    int32_t *gold;                        /* 0x579a90 pstate stats.gold */
    const char *const *stage_map1;        /* .rdata 0x533d4c: the stages' map directories from stage 1 (0x533d48 + 4) */
    rflash *flash;                        /* 0x579628 the transition's fade (its entrance record +0x78) */
    const int32_t *title_map;             /* 0x577cdc the title's map */
    const int32_t *catastrophe;           /* 0x57a014 > 0: Catastrophe's records */
    const uint32_t *ta_time;              /* 0x577cf8 [2] the stage's time (frames), the run's total (the boss rush) */
    const int32_t *difficulty;            /* 0x579c2c pstate +0x25c: the records' table (18 a difficulty) */
} gta_refs;
extern gta_refs g_gta;
typedef struct gta_calls {                /* the unported callees, one per retail call site (rhost: retail call gates) */
    void (*rec_stage)(void);              /* 0x4a0a38 → 0x49eef0 (the stage's time into its record; Steam's upload) */
    void (*rec_run)(void);                /* 0x4a0a54 → 0x49efa0 (the boss rush's total into stage 0's record) */
    const uint16_t *(*map_find)(const char *dir, int32_t b);   /* 0x4a0ab4 → 0x440b30 (cdecl: the map record by directory;
                                           * its 8 bytes over status_cure's 4 still pushed) */
    void (*map_go)(int32_t map, int32_t b);    /* 0x4a0ac6 → 0x43dcb0 (cdecl: the map change's start, (id, 0)) */
    void (*save_cata)(void);              /* 0x4a09ee → 0x441e10 (the records' file, Catastrophe's) */
    void (*save)(void);                   /* 0x4a0a02 → 0x441b40 (the records' file) */
    void (*lb_stage)(void *lb, uint32_t ms, int32_t *zero);   /* 0x49ef45 → 0x4c1230 (thiscall on Steam's leaderboards:
                                           * the stage's time uploaded; its third argument the caller's ECX slot, zeroed) */
    void (*lb_run)(void *lb, uint32_t ms, int32_t *zero);     /* 0x49efe8 → 0x4c12c0 (the boss rush's total) */
} gta_calls;
extern gta_calls g_gta_calls;

void ta_start(void);                      /* FUN_004a0a20 (ECX unread) */
void ta_end(void);                        /* FUN_004a0980 (reached by 0x4a0a20's tail jumps only) */
void ta_rec_stage(void);                  /* FUN_0049eef0 (thiscall, ECX unread: its push is a scratch slot) */

/* the title's mode picker 0x499bb0 (Standard / Catastrophe / Cancel: GoWndDialog) */
typedef struct gtpick_refs {
    const int32_t *catastrophe;           /* 0x57a014 > 0: the cursor starts on Catastrophe Mode */
    uint32_t cb_standard, cb_cata, cb_cancel;   /* the picks: retail 0x499200, 0x499250, 0x499410 */
} gtpick_refs;
extern gtpick_refs g_gtpick;
typedef struct gtpick_calls {
    void (*layout)(rdialog *w);           /* 0x499c73 → 0x49a500 (dialog_layout: its text object's set-up is retail's) */
} gtpick_calls;
extern gtpick_calls g_gtpick_calls;
void title_mode_pick(void);               /* FUN_00499bb0 (cdecl; AL — dialog_input's — read by no caller) */
void ta_rec_run(void);                    /* FUN_0049efa0 (likewise) */
