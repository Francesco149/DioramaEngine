/* gwnddemo.h — GoWndDemo (GoBase class 20, pool 0x559d38 + 17·0x24 = GP_WNDDEMO, 0x3d0 bytes): the window the map load
 * 0x43fac0 makes for the title map ("title\\": 0x499520, state 0) and for the six demo maps (0x498da0, state 1: a movie
 * "release\\opening.avi" / im01.dt … / logo.avi with its music). Its virtual update 0x49a050 (gdispatch.c demo_update)
 * runs state 0 0x499cb0 (the title: its menus — GoWndDialog main menu / difficulty / mode picker, GoWndZzz time attack —
 * and its draw 0x498a20) or state 1 0x499a80 (the movie: a skip, its end, its frame upload and its draw 0x499010).
 * 0x498940 ends either: the transition's fade to the map +0x2BC (s_05\s_0563\ fades from white). Also GoMesh's set-up
 * 0x48f1c0 (written generally: the title's backdrop mesh here, the scene file's meshes 0x43ecd0, 0x475dc0), the title's
 * picture release 0x4a3bc0, the time attack's unlock 0x42e760 and the Steam accessor 0x498670.
 * The movie object (0x425940..0x426770: DirectShow), the File class (0x4c18f0..), the texture / model / collision
 * caches and Steam / Galaxy stay retail: one pointer per call site in dw_calls. Retail globals behind dw_refs. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gframe.h"
#include "gobj.h"
#include "rfx.h"
#include "rmesh.h"
#include "ranimstep.h"
#include "rdialog.h"
#include "rsprite.h"
#include "rtitle.h"

typedef struct gwnddemo {                 /* GoWndDemo (0x3d0 bytes; the constructor 0x498350 zeroes +0x2B8..+0x3C3) */
    uint8_t unk_000[0x160];               /* GoBase (gobj: +0x11 state, +0xa0 flags) */
    rchannel side_l;                      /* +0x160 the title's left side channel on a wide screen (title_draw) */
    rchannel side_r;                      /* +0x20C … and right */
    uint8_t end_req;                      /* +0x2B8 end it on the next update (0x498940) — nothing here sets it */
    uint8_t ended;                        /* +0x2B9 0x498940 ran: the fade to +0x2BC is under way */
    uint8_t released;                     /* +0x2BA the movie: the skip buttons (0x1001) seen up */
    uint8_t unk_2bb;
    int32_t map;                          /* +0x2BC the map 0x498940 fades to (the map record's id, 0x440b30) */
    int32_t state;                        /* +0x2C0 0 the title (0x499cb0), 1 a movie (0x499a80) */
    void *pic;                            /* +0x2C4 the title: its picture's texture (0x4de640, title_draw); a movie: the
                                           * movie object (0x425940, 0x40 bytes: +0x18 / +0x1C, +0x20 width, +0x24 height,
                                           * +0x30 its texture — title_preview_draw) */
    int32_t w;                            /* +0x2C8 the title: 0 (1: a 1024×768 picture); a movie: its width */
    int32_t h;                            /* +0x2CC the title: non-zero holds the menus off; a movie: its height */
    int32_t unk_2d0;
    int32_t k;                            /* +0x2D4 a movie: the demo (0..5, the tables 0x53387c / 0x533864); the title:
                                           * its draws (the backdrop mesh dies after the second) */
    uint32_t t0;                          /* +0x2D8 a movie: timeGetTime at its start; the title: its backdrop mesh
                                           * (a GoMesh pointer, 0: none) */
    uint8_t unk_2dc[8];
    int32_t mv_18, mv_1c;                 /* +0x2E4 / +0x2E8 the movie object's +0x18 / +0x1C */
    uint8_t unk_2ec[0xe4];
} gwnddemo;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gwnddemo, side_r) == 0x20c && __builtin_offsetof(gwnddemo, end_req) == 0x2b8 &&
               __builtin_offsetof(gwnddemo, map) == 0x2bc && __builtin_offsetof(gwnddemo, state) == 0x2c0 &&
               __builtin_offsetof(gwnddemo, pic) == 0x2c4 && __builtin_offsetof(gwnddemo, k) == 0x2d4 &&
               __builtin_offsetof(gwnddemo, mv_18) == 0x2e4 && sizeof(gwnddemo) == 0x3d0, "gwnddemo");
#endif

typedef struct dw_file {                  /* retail's File (0x14 bytes, constructed inline: vtable .rdata 0x52bdc0, −1, 0, 0, 0) */
    const void *vt;
    int32_t handle;
    uint32_t unk_8[3];
} dw_file;

typedef struct dw_refs {                  /* retail globals (addresses in the comments) */
    /* GoWndDemo */
    uint32_t *seq;                        /* 0x5a1d4c its id sequence */
    const gobj_vt *vt;                    /* .rdata 0x533830 its vtable */
    int32_t *demo_on;                     /* 0x579940 (gload.h gvisit.unk_940): 1 while a demo / title window lives */
    rtitle_fx *fx;                        /* 0x577d00 the title's overlays (rtitle.h) */
    rflash *flash;                        /* 0x579628 the transition's fade (rfx.h; +0xC rgb, +0x74 map, +0x78 entrance) */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    const int32_t *in_idx;                /* 0x5db224 the current input slot */
    const ginput *in_slots;               /* 0x5db228 [2] */
    const int32_t *map;                   /* 0x579930 gvisit.map */
    uint8_t *const *maps;                 /* 0x578bfc the map records (232 bytes; +4 the directory) */
    const uint8_t *cleared;               /* 0x578c0d the game cleared (gscr_sys.h): the opening may be skipped */
    const uint8_t *clear_rank;            /* 0x578c0e the difficulties cleared (0x42e760: the time attack unlocked) */
    const char *const *movies;            /* .data 0x53387c [6] "release\\opening.avi", im01.dt, im02.dt, im03a.dt,
                                           * im03b.dt, logo.avi */
    const int32_t *movie_bgm;             /* .data 0x533864 [6] their music (31 26 27 28 29 0) */
    const void *vt_file;                  /* .rdata 0x52bdc0 File's vtable */
    /* the title */
    uint8_t *story;                       /* 0x577cf6 the run started from the story */
    uint8_t *title_mode;                  /* 0x577cf7 the title's mode: 1 difficulty, 2 time attack, 5 mode picker, 3 / 6
                                           * back from a time attack (0x499520), else the main menu */
    uint8_t *main_row;                    /* 0x578c11 the main menu's row (0 New Game, 1 Load Game: a save exists) */
    uint8_t *lift;                        /* 0x578c10 (rhud.h: 1 moves the counters down 48) */
    const uint8_t *difficulty;            /* 0x578c0f the title's difficulty choice (the difficulty menu's row − 1) */
    const uint32_t *bb_height;            /* 0x5da4e4 D3DPRESENT_PARAMETERS.BackBufferHeight */
    const uint8_t *profile_here;          /* 0x56ed8c the ini's UserProfileHere (0x4c72b0's second argument) */
    const uint8_t *steam_on, *steam_off;  /* 0x56eeac / 0x56eeae (gframe.h) */
    const void *steam_key;                /* .data 0x557710 SteamInternal_ContextInit's context */
    const char *const *diff_names;        /* .rdata 0x530b30 [3] "Normal", "Hard", "Nightmare" */
    void **pics;                          /* 0x5b8f80 [8] the script's v200..v207 pictures (gscr_obj.h pic_tex) */
    const char *const *ach_boss;          /* 0x559c70 → "BOSS_NAPISHTIM"-style achievement API names (0x4bfc80's) */
    const char *const *ach_nightmare;     /* 0x559c84 */
    const char *const *ach_cata;          /* 0x559c88 */
    void (*title_cb)(drawrec *r, uint32_t arg);   /* the title's record callback: retail 0x498a20 (rtitle.c title_draw) */
    void (*movie_cb)(drawrec *r, uint32_t arg);   /* the movie's: retail 0x499010 (rtitle.c title_preview_draw) */
    uint32_t cb_diff[3];                  /* the difficulty picks: retail 0x4993b0, 0x4993d0, 0x4993f0 */
    uint32_t cb_cancel;                   /* 0x498470 */
    uint32_t cb_new, cb_load, cb_ta, cb_ach, cb_opt, cb_exit;   /* the main menu's: 0x498490, 0x4987d0, 0x4984b0, 0x498770,
                                           * 0x498860, 0x4984d0 */
    /* GoMesh's set-up */
    const int32_t *load_code;             /* 0x5e64cc the status a failed load reports (rterror.h rt_format) */
    uint8_t *wave_on;                     /* 0x579982 gvisit.wave_on: a material with the wind bit (0x40) */
} dw_refs;
extern dw_refs g_dw;

typedef struct dw_calls {                 /* the callees that stay retail, one per call site (depth: spdelta.py) */
    /* 0x498350 the constructor */
    void (*snd_fade)(int32_t ms, int32_t all);     /* 0x4983dd → 0x4d54f0 (cdecl: (1500, 1); depth 0x2c — memset's 3
                                           * arguments still pushed) */
    /* 0x498da0 a movie's start */
    uint8_t (*no_video)(void);            /* 0x498e08 → 0x4d6fe0 (cdecl, AL: the byte 0x5da36d; depth 0x140) */
    void *(*movie_alloc)(uint32_t n);     /* 0x498e2d → 0x4f87fa (cdecl operator new(0x40); depth 0x144) */
    void *(*movie_new)(void *o);          /* 0x498e46 → 0x425940 (thiscall: the movie object's constructor; EAX o; depth
                                           * 0x140) */
    int32_t (*f_open_mv)(dw_file *f, const char *name, uint32_t flags);   /* 0x498ebd → 0x4c18f0 (thiscall, retn 8:
                                           * File::OpenRead (name, 0x8000000); HRESULT; depth 0x148) */
    int32_t (*f_read_mv)(dw_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x498ed1 → 0x4c1aa0 (thiscall, retn 0Ch:
                                           * (scratch, 0x100000, NULL); depth 0x14c) */
    void (*f_close_mv)(dw_file *f);       /* 0x498eda → 0x4c19b0 (thiscall; depth 0x140) */
    int32_t (*f_open_ogg)(dw_file *f, const char *name, uint32_t flags);   /* 0x498f1a → 0x4c18f0 (depth 0x148) */
    int32_t (*f_read_ogg)(dw_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x498f2e → 0x4c1aa0 (depth 0x14c) */
    void (*f_close_ogg)(dw_file *f);      /* 0x498f37 → 0x4c19b0 (depth 0x140) */
    int32_t (*movie_open)(void *mv, const char *name, int32_t a);   /* 0x498f5a → 0x426770 (thiscall, retn 8: (name, 0);
                                           * HRESULT; depth 0x148) */
    void (*movie_play)(void *mv);         /* 0x498f80 → 0x425a10 (thiscall; depth 0x140) */
    void (*f_dtor)(dw_file *f);           /* 0x498fdd → 0x4c1da0 (thiscall: File's destructor; depth 0x140) */
    /* 0x499a80 the movie's step */
    uint8_t (*movie_done)(void *mv);      /* 0x499b30 → 0x425a60 (thiscall, AL: the graph's state is 0 — stopped; depth 4) */
    void (*movie_step)(void *mv);         /* 0x499b4f → 0x425ab0 (thiscall; depth 4) */
    void (*movie_tex)(void *mv);          /* 0x499b5a → 0x425e00 (thiscall: the frame into its texture; depth 4) */
    /* 0x499cb0 the title's step */
    void (*layout_diff)(rdialog *w);      /* 0x499e66 → 0x49a500 (dialog_layout, ported — gated: its text objects' set-up is
                                           * retail's; depth 0x30) */
    uint8_t (*ach_avail)(void *stats);    /* 0x499ecb → [[stats] + 0x44] (thiscall, AL; stats = 0x498670's; depth 0x30) */
    void (*layout_main)(rdialog *w);      /* 0x499fb2 → 0x49a500 (dialog_layout; depth 0x30) */
    /* 0x499520 the title's set-up (and esp, ~0x3F: depths below the aligned base) */
    void *(*pic_load)(const char *name, int32_t a, int32_t b, int32_t c, void *d, int32_t e);   /* 0x49959f → 0x4de640
                                           * (cdecl: ("data\\image\\title_000.dds", 23, 1, 2, NULL, 1); the texture; depth
                                           * 0x2dc) */
    void (*save_dir)(char *out, uint32_t here);    /* 0x499931 → 0x4c72b0 (cdecl: the profile's save directory, (out,
                                           * (uint8) 0x56ed8c); EAX unread; depth 0x2cc) */
    void (*mem_trim)(void);               /* 0x499988 → 0x4cfc60 (cdecl: GlobalMemoryStatus → the working set / HeapCompact;
                                           * depth 0x2c4) */
    void (*store_stub)(void);             /* 0x499a53 → 0x4bb5b0 (an empty function in the Steam / Galaxy range; depth
                                           * 0x2c4) */
    /* 0x498670 */
    void *(*steam_ctx)(const void *key);  /* 0x498675 → SteamInternal_ContextInit (import [0x56ec48], cdecl: (0x557710); depth
                                           * 4) */
    /* 0x4a3bc0 */
    void (*pic_free)(void *tex, int32_t list);     /* 0x4a3bd0 → 0x4dc450 (cdecl: (pics[i], 0); depth 0xc) */
    /* 0x42e760 */
    uint8_t (*ach_get_boss)(const char *name, uint8_t *got);   /* 0x42e77f → 0x4bfc80 (cdecl: the achievement's state into
                                           * *got (Steam, then Galaxy); AL unread; depth 0xc) */
    uint8_t (*ach_get_nm)(const char *name, uint8_t *got);     /* 0x42e79e → 0x4bfc80 (depth 0xc) */
    uint8_t (*ach_get_cata)(const char *name, uint8_t *got);   /* 0x42e7be → 0x4bfc80 (depth 0xc) */
    /* 0x48f1c0 GoMesh's set-up (and esp, ~0xF: depths below the aligned base) */
    rmesh_ctx *(*model_load)(const char *path, int32_t a, int32_t b);   /* 0x48f224 → 0x4e7f80 (cdecl: (+0x20C, 15, 2); 0:
                                           * none; depth 0x83c) */
    void (*model_flags)(rmesh_ctx *ctx);  /* 0x48f29d → 0x4e6870 (thiscall: its materials' flags |= 0x100000; depth 0x830) */
    int32_t (*col_load_c)(void *col, const char *path, int32_t b);   /* 0x48f57d → 0x4eb2c0 (thiscall on +0x438, retn 8:
                                           * the collision object from "<dir><+0xBC>.z", 2; HRESULT; depth 0x838) */
    int32_t (*col_load_b)(void *col, const char *path, int32_t b);   /* 0x48f635 → 0x4eb2c0 (on +0x424; depth 0x838) */
    int32_t (*col_load_a)(void *col, const char *path, int32_t b);   /* 0x48f689 → 0x4eb2c0 (on +0x410; depth 0x838) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x48f6d3 → 0x4e8b10 (thiscall, retn 8: (model,
                                           * (nseqs != 0) | 4); depth 0x838) */
    /* ported callees with contexts of their own (rhost: pushed at the entry a retail call would have) */
    void (*bgm)(int32_t id, int32_t a);   /* 0x498fbe → 0x43df10 (bgm_play; depth 0x148) */
    void (*pick_title)(void);             /* 0x4995d8 → 0x499bb0 (title_mode_pick; depth 0x2c4 below 0x499520's base) */
    void (*pick_step)(void);              /* 0x499e95 → 0x499bb0 (depth 0x30) */
    uintptr_t (*sprites)(uint32_t set);   /* 0x499628 → 0x424af0 (sh_sprite_load; depth 0x2c8 below the base) */
    void *(*scratch_take)(uint32_t n);    /* 0x498e94 → 0x4cf8f0 (system.c scratch_take: its globals 0x5dab8c.. are retail's under
                                           * rhost, the port's own in its build) */
    void *(*scratch_give)(void *p);       /* 0x498f3d → 0x4cf920 */
    int (*exists)(const char *path, uint32_t share);   /* 0x499962 → 0x4c1cf0 (unpack.c file_exists: the OS file system —
                                           * under rhost retail's, through its hermetic file layer) */
} dw_calls;
extern dw_calls g_dw_calls;

gwnddemo *demo_new(void *o);              /* FUN_00498350 (thiscall: GoWndDemo's constructor; EAX o) */
void demo_end(gwnddemo *w);               /* FUN_00498940 (thiscall) */
void demo_start(gwnddemo *w, const char *map, int32_t k);   /* FUN_00498da0 (thiscall, retn 8) */
void title_start(gwnddemo *w, const char *map);             /* FUN_00499520 (thiscall, retn 4; EAX junk, unread) */
void demo_movie_step(gwnddemo *w);        /* FUN_00499a80 (thiscall: state 1; no IDA function — 0x49a060's jmp target) */
void demo_title_step(gwnddemo *w);        /* FUN_00499cb0 (thiscall: state 0) */
void *steam_stats(void);                  /* FUN_00498670 (SteamInternal_ContextInit(0x557710) + 0xC) */
uint8_t ta_unlocked(void);                /* FUN_0042e760 (ECX unread; AL) */
void title_pics_free(void);               /* FUN_004a3bc0 */
void mesh_setup(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d);   /* FUN_0048f1c0 (thiscall,
                                           * retn 28h; EAX mesh_xform's, read by no caller) */

void store_stub(void);                    /* FUN_004bb5b0: an empty function (`retn`) */
