/* gmisc2.h — retail functions the corpus runs that ported callers still reach through retail call gates:
 *   the title's menu picks (GoWndDialog line callbacks 0x49a750 calls): New Game 0x498490, Load Game 0x4987d0, Time Attack
 *     0x4984b0, Options 0x498860 (GoWndMain2 opened on tab 2 / 4), the difficulty picks 0x4993b0 / 0x4993d0 / 0x4993f0
 *     (then a mode picker: 0x499bb0 in a time attack, else 0x4992a0 — the same picker without the cursor's Catastrophe
 *     start), the mode picker's Standard Mode 0x499200; GoWndZzz's stage pick 0x498440 (the map's id into GoWndDemo +0x2BC)
 *     and its run start 0x4989e0;
 *   GoWndDialog's pick 0x49a750 (the line's callback, its label's script) and its message set-up 0x49a0f0 (gscr_win.c
 *     scr_msg's gate: the text's escapes / substitutions, the text object, the size by the icon);
 *   GoSkyBox's set-up 0x497bd0 (gscr_scene.c's gate: b_010.sbx's scale and the six faces scaled);
 *   the sword trails' .sl2 archives 0x42fe00 (gtables.c's gate) and one archive's load 0x4ba650;
 *   the device reset's texture re-hook 0x430270 (the scene's triangle lists' textures, the bosses' / GoXx sub 26's mirror
 *     targets); the resource cache's purge of resident records 0x4dc250;
 *   a particle's hit start 0x42a260 (gdamage.c particle_hit's gate); GoBoss2's draw callback 0x473090;
 *   two GoWndMain2 flag thunks 0x49bb30 / 0x49c890 (state bit 0 cleared).
 * Retail globals behind gmisc2_refs (or the ported headers' refs: g_dw, g_gobj, g_ps_catastrophe, g_items52, g_imgtex,
 * g_rquads, g_rc, g_dp3bump, g_gwnddialognew.hires, g_rs_channel_fonts); unported callees (and ported ones with gates of
 * their own) one pointer per retail call site in gmisc2_calls (depth = spdelta.py's ESP depth at the call). */
#pragma once
#include <stdint.h>
#include "gboss2.h"
#include "gcache.h"
#include "geffect.h"
#include "gmisc.h"
#include "gwnddemo.h"
#include "rdialog.h"
#include "rlocus.h"
#include "unpack.h"

typedef struct gmisc2_refs {              /* retail addresses in the comments (also g_dw's story 0x577cf6, title_mode 0x577cf7,
                                           * main_row 0x578c11, lift 0x578c10, fx 0x577d00, steam_on / steam_off / steam_key) */
    uint8_t *diff_pick;                   /* 0x578c0f the difficulty picked (g_dw.difficulty, written here) */
    uint32_t cb_standard, cb_cata, cb_cancel;   /* 0x4992a0's picks: retail 0x499200, 0x499250, 0x499410 */
    uint32_t cb_diff[3], cb_back;         /* 0x499410's picks: retail 0x4993b0, 0x4993d0, 0x4993f0 (the difficulties), 0x498470
                                           * (its Cancel) */
    const float *sky_box;                 /* .data 0x5682d8 [72] the unit sky box's 6 × 4 corners (±1) */
    const char *const *fx_names;          /* .rdata 0x52fcd4 [8] "sword0".."sword5", "sword7", "sword8" */
} gmisc2_refs;
extern gmisc2_refs g_gmisc2;

typedef struct gmisc2_calls {             /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context) */
    /* 0x4987d0 (SEH, push ecx, cookie) */
    void *(*m2_new_load)(void *o);        /* 0x49882b → 0x49ba10 (gmisc.c main2_new; thiscall; depth 0x14) */
    void (*m2_open_load)(wg_main2 *w, int32_t tab);   /* 0x498844 → 0x49bb60 (gmisc.c main2_open, its own gates; (2); depth
                                           * 0x18) */
    /* 0x498860 (SEH, push ecx, cookie) */
    void *(*steam_ctx)(const void *key);  /* 0x498898 → SteamInternal_ContextInit (import [0x56ec48], cdecl: (0x557710);
                                           * depth 0x18) */
    void (*stats_req)(void *stats);       /* 0x4988a9 → [[ctx + 0xC] + 0x44] (thiscall, ECX ctx + 0xC's interface: its slot
                                           * 17; depth 0x14) */
    uint8_t (*ta_unlocked)(void);         /* 0x4988ab → 0x42e760 (gwnddemo.c ta_unlocked, its own gates; AL; depth 0x14) */
    void *(*m2_new_opt)(void *o);         /* 0x4988ef → 0x49ba10 (depth 0x14) */
    void (*m2_open_opt)(wg_main2 *w, int32_t tab);    /* 0x498908 → 0x49bb60 ((4); depth 0x18) */
    /* 0x4993b0 / 0x4993d0 / 0x4993f0 (tail jumps: depth 0, the dialog pick's arguments still on the stack) */
    void (*pick_ta0)(void);               /* 0x4993c0 → 0x499bb0 (gwndzzz.c title_mode_pick; jmp) */
    void (*pick_ta1)(void);               /* 0x4993df → 0x499bb0 */
    void (*pick_ta2)(void);               /* 0x499400 → 0x499bb0 */
    /* 0x4992a0 (SEH, sub 8, esi, cookie) */
    void (*layout)(rdialog *w);           /* 0x49935f → 0x49a500 (dialog_layout: its text objects' set-up is retail's; depth
                                           * 0x1c) */
    /* 0x499200 / 0x4989e0 */
    void (*reset_std)(int32_t keep_ta, int32_t kit);   /* 0x499217 → 0x42f400 (gsave.c game_reset; (0, 0); depth 8) */
    void (*end_std)(gwnddemo *w);         /* 0x499234 → 0x498940 (gwnddemo.c demo_end; thiscall; depth 0) */
    void (*fade_std)(int32_t ms);         /* 0x49923e → 0x4d4e30 (gscr_sys.c music_fade; (1500); depth 4) */
    void (*reset_ta)(int32_t keep_ta, int32_t kit);    /* 0x4989eb → 0x42f400 ((0, 0); depth 0xc) */
    void (*end_ta)(gwnddemo *w);          /* 0x498a05 → 0x498940 (depth 0) */
    void (*fade_ta)(int32_t ms);          /* 0x498a0f → 0x4d4e30 ((1500); depth 4) */
    /* 0x49a750 (push esi) */
    void (*pick_fn)(uint32_t fn, rdialog *w);   /* 0x49a768 → [line + 0x100] (call eax: the line's callback — a retail
                                           * address; ECX the dialog, the pick's (esi, return, line) on the stack; depth 4) */
    void *(*pick_script)(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* 0x49a783 → 0x43e070
                                           * (gscript.c script_start; (label, 0, 0, 0, 0); depth 0x14) */
    /* 0x49a0f0 (push ebp; and esp, ~7; sub 564h; ebx esi edi: depths below the aligned base) */
    int32_t (*text_init)(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires);   /* 0x49a192 → 0x4df590 (thiscall,
                                           * retn 10h: (fonts[0], 256, 60, HighResoText); HRESULT; depth 0x580) */
    /* 0x497bd0 (push ebp; and esp, ~7; SEH; sub 668h; ebx esi edi, cookie: depths below the aligned base) */
    void (*sky_ext)(char *path, const char *ext);     /* 0x497c2d → 0x4c3de0 (cdecl: the extension replaced — _mbsrchr '.';
                                           * (+0x290, ".sbx"); depth 0x68c) */
    void *(*sky_unpack)(unpack_buf *u, const char *name);   /* 0x497c66 → 0x4c1f00 (unpack_load, ported — its scratch block
                                           * is port state (the demo LESSON); thiscall, retn 4; 0: absent; depth 0x688) */
    void (*sky_free)(unpack_buf *u);      /* 0x497cf9 → 0x4c1de0 (thiscall: the scratch block given back; depth 0x684) */
    void (*sky_free2)(unpack_buf *u);     /* 0x497f46 → 0x4c1de0 (the handle's unwind slot: a second release; depth 0x684) */
    /* 0x430270 (no frame) */
    void (*tex_boss1)(void *boss);        /* 0x4302e5 → 0x46f650 (thiscall on GP_BOSS1's live[0]: its mirror target; depth 0) */
    void (*tex_boss2)(void *boss);        /* 0x4302f5 → 0x472a40 (depth 0) */
    void (*tex_boss3)(void *boss);        /* 0x430306 → 0x475650 (depth 0) */
    void (*tex_boss4)(void *boss);        /* 0x430317 → 0x4787c0 (depth 0) */
    void (*tex_boss5)(void *boss);        /* 0x430327 → 0x47da60 (depth 0) */
    void (*tex_boss7)(void *boss);        /* 0x430338 → 0x482090 (depth 0) */
    void (*tex_xx)(void *xx);             /* 0x43035a → 0x4a4550 (thiscall on a GoXx of sub 26; depth 8) */
    /* 0x4dc250 (push ebp; and esp, ~7; sub 10h; 4 pushes) */
    void (*purge_model)(rc_rec *r);       /* 0x4dc30f → 0x4e7fc0 (thiscall: the model record's +4 released; depth 0x20) */
    /* 0x42a260 (sub 0Ch, ebx esi [edi]) */
    void (*hit_se)(int32_t id, const float *at);      /* 0x42a2e4 → 0x4432f0 (gsound.c gs_play_at; (176, o + 0x90); depth
                                           * 0x20) */
    void *(*hit_fx)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                    const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x42a354 → 0x429a20 (geffect.c
                                           * fx_spawn, its own gates; depth 0x48) */
    /* 0x499250 (no frame: 0x499200's twin) */
    void (*reset_cata)(int32_t keep_ta, int32_t kit);  /* 0x499267 → 0x42f400 ((0, 0); depth 8) */
    void (*end_cata)(gwnddemo *w);        /* 0x499284 → 0x498940 (depth 0) */
    void (*fade_cata)(int32_t ms);        /* 0x49928e → 0x4d4e30 ((1500); depth 4) */
    /* 0x499410 (SEH, sub 8, esi, cookie: 0x4992a0's frame) */
    void (*layout_cancel)(rdialog *w);    /* 0x4994e9 → 0x49a500 (depth 0x1c) */
} gmisc2_calls;
extern gmisc2_calls g_gmisc2_calls;

/* ---------------------------------------------------------------- ported here */
/* the title's picks (cdecl, called as GoWndDialog line callbacks: their arguments unread; AL unread) */
void title_pick_new(void);                /* FUN_00498490 (New Game: difficulty menu) */
void title_pick_load(void);               /* FUN_004987d0 (Load Game: GoWndMain2 tab 2) */
void title_pick_ta(void);                 /* FUN_004984b0 (Time Attack: difficulty menu in a time attack) */
void title_pick_opt(void);                /* FUN_00498860 (Options: GoWndMain2 tab 4; ECX unread) */
void title_pick_cata(void);               /* FUN_00499250 (Catastrophe Mode) */
void title_diff_again(void);              /* FUN_00499410 (the mode picker's Cancel: the difficulty picker again) */
uint8_t title_back(void);                 /* FUN_00498470 (that picker's Cancel: back to the main menu; AL 0) */
void title_diff0(void);                   /* FUN_004993b0 */
void title_diff1(void);                   /* FUN_004993d0 */
void title_diff2(void);                   /* FUN_004993f0 */
void title_mode_pick2(void);              /* FUN_004992a0 */
void title_pick_standard(void);           /* FUN_00499200 */
void ta_stage_begin(void);                /* FUN_004989e0 */
void demo_map_set(gwnddemo *w, const char *map);   /* FUN_00498440 (thiscall, retn 4; EAX the record, unread) */

void dialog_pick(rdialog *w, int32_t line);   /* FUN_0049a750 (thiscall, retn 4) */
void dialog_msg(rdialog *w, const float *at, int32_t icon, const char *s);   /* FUN_0049a0f0 (thiscall, retn 0Ch; EAX
                                           * rt_measure's, unread) */
void skybox_setup(void *sky, int32_t a, const uint8_t *rec, const float *scale);   /* FUN_00497bd0 (thiscall, retn 0Ch: its
                                           * arguments unread; EAX 0x4c1de0's, unread) */
int32_t effects_sl2_load(void);           /* FUN_0042fe00 (cdecl; EAX the last load's 0) */
int32_t sl2_load(ritem52 *it, const char *path);   /* FUN_004ba650 (thiscall, retn 4; 0 or the open's HRESULT) */
void tex_rehook(void);                    /* FUN_00430270 (EAX unread) */
void rc_purge(void);                      /* FUN_004dc250 */
int32_t particle_hit_start(gpsys *s, void *o, int32_t a, const void *b, const void *c);   /* FUN_0042a260 (thiscall,
                                           * retn 10h: 1 the hit started) */
void boss2_draw(drawrec *r, bs2_boss *o); /* FUN_00473090 (cdecl draw callback) */
void main2_clear0_a(gobj *o);             /* FUN_0049bb30 (thiscall) */
void main2_clear0_b(gobj *o);             /* FUN_0049c890 (thiscall) */
