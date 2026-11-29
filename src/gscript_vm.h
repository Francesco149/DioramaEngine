/* gscript_vm.h — GoScript's event-script interpreter (retail 0x491660, thiscall, .\object\go_script.cpp): run by the class
 * update while unfrozen on a whole sub-step (0x494700, gdispatch.c) and once right after a start (0x43e070, gscript.c),
 * from pc until a wait, a yield or an end. Halted (0x5a1d40) nothing runs; a sleep (wait) counts down first.
 *
 * Bytecode — an .xso (GoScript +0x160, a gmot_tab: entry 0 = the code, its unk_10 = the string table's dwords), the
 * AniScript's encoding (gmotion.h): dwords, the top byte an opcode —
 *   0 nop · 1 end: the busy counter released (0x490db0), the script dead (+0x11 |= 2, +0xA0 &= ~0x80) · 2 a call: bits
 *   12..23 the funcid, bits 0..11 its operands' dwords d[] (pc set past them first) · 3 / 11 pc = [pc] · 4 skip a dword ·
 *   5..10 pc = [pc] when reg < 0, == 0, ≤ 0, > 0, != 0, ≥ 0 (signed), else past it · 12 reg = 0 · 14..19 reg =, +=, −=,
 *   &=, |=, ^= [pc] · 13, ≥ 20 RuntimeError "Undefined instruction [%d]%s" (line 1646, E_FAIL).
 * pc past the code: the busy counter released (0x490db0 inlined), dead. Operands: an int, a float (moved through fld /
 * fstp), a string (an index into the entry's string table, 0x490a80; −1 NULL) or a variable (0x490af0: below 0x180 the
 * global flags 0x579ac8 [0x180] — pstate.count on —, from 0x180 the locals +0x1C0, unchecked).
 * Funcids (table .text 0x494274, 291 entries; 1..39, 78, 280..289 RuntimeError line 1534, 0x80FF0008; 50 51 59 140 nop):
 *   0 a named event ("ResetBossHurt", "Beat<boss>": Steam / Galaxy stats) · 40..46 the map's files / placements by name ·
 *   47 the view's clip range · 48 the lantern (d0 1: on) · 49 the scene path, then end · 52..54, 61, 64..67 the game's
 *   helpers · 55 a script started (len − 1 locals from d[1]) · 56 / 75 / 246 a map change by name · 57 / 58 busy held /
 *   released · 60 the music · 62 / 63 sounds · 68 / 69, 79..94, 218, 224 the dialog / window commands · 70..74 the
 *   screen flash (alpha / target clamped to [0, 1], colours, speed 1 / n) · 75 / 76 the layer-12 fade, the radial blur ·
 *   77 the camera shake ·
 *   95 yield · 96, 98..109, 221, 260 waits (unmet: pc back onto the call — retried next run) · 97 sleep d0 − 1 runs, yield
 *   · 110..139, 145, 220, 223, 230, 234, 236, 237, 254, 255, 269, 270, 274 the actors by id · 141..149, 222, 229, 238,
 *   239, 244, 267, 275 by name · 150..217 the register / variable arithmetic (as AniScript's: div unsigned, by a variable
 *   idiv; 164..167 / 196..199 a 0 divisor → RuntimeError; 197 / 199 test the index, not the value) · 225..279 the game's
 *   state (the transition, items, stats, effects, the GoXx makers 227 250 251 256..258 261, the stopwatch 259 / 260) ·
 *   290 a menu flag.
 * Retail globals behind pointers (also g_ps 0x5799d0, g_gload.visit 0x5798cc, g_gmapload.maps 0x578bfc, g_gobj's GoXx
 * pool 0x559f78); the unported callees and the ported ones reaching gates through g_gscript_vm_calls; tools/rhost binds
 * them (rh_gscript_vm.inc). */
#pragma once
#include <stdint.h>
#include "gregion.h"
#include "gscr_flow.h"
#include "gxx.h"
#include "rfx.h"

/* GoScript: gscr_flow.h gscr, the one definition (0x210 bytes, pool GP_SCRIPT; vtable .rdata 0x53361c: 0x426bf0, 0x491640,
 * 0x494700; the constructor 0x490b30 zeroes +0x160..+0x20B, lock −1; the set-up 0x490bf0 copies the name, opens the file,
 * copies ≤ 16 arguments into args). The interpreter's fields: +0x160 file (its image +0xC: the code — gregion.h gmot_tab's
 * view: +4 the header, +8 the entries), +0x164 name, +0x1B4 pc (the next dword, unsigned against the entry's len), +0x1B8
 * wait (runs left asleep: funcid 97), +0x1BC reg (tests, jumps 5..10), +0x1C0 args (variables 0x180..0x18F), +0x200 lock
 * (the busy counter it holds, 0x5a1d38 [lock]; −1 none); GoBase's state +0x11 bit 1 dead, flags +0xA0 bit 7 */
typedef gscr gscript;

typedef struct gscript_vm_refs {          /* its inputs (retail addresses in the comments) */
    const uint8_t *halt;                  /* 0x5a1d40 non-zero: no script runs (gload.h unk_5a1d40) */
    int32_t *flags;                       /* 0x579ac8 [0x180] the global flags: variables 0..0x17F (0x490af0's base) */
    int32_t *busy;                        /* 0x5a1d38 [2] the busy counters (busy_a / busy_b elsewhere) */
    int32_t *busy_any;                    /* 0x579cd4 either non-zero */
    rflash *flash;                        /* 0x579628 the screen flash (70..74; 96 waits for alpha == target) */
    uint32_t *fade_key;                   /* 0x573590 (gfade.h key: 73) */
    float *fade;                          /* 0x579948 [4] the layer-12 fade, its rate, the radial blur, its rate (gupdate.h) */
    uint32_t *overlay;                    /* 0x5e62a4 (rscene.h overlay: 75 sets it) */
    uint8_t *loaded;                      /* 0x577cf4 (gload.h loaded: 75 clears it) */
    uint32_t *clamp;                      /* 0x5799bc [4] the player's bounds, as floats (gactor.h clamp: 264) */
    const uint8_t *ta_unset;              /* 0x578c12 (rhud.h: 182) */
    const uint8_t *scene_on;              /* 0x578c0c non-zero: 245 / 246 take the map record's scene (+0x84) */
    const int32_t *ending;                /* 0x57a018 246's scene by it (0x411910 sets it) … */
    const int32_t *unk_579d5c;            /* 0x579d5c … ending 1 with it: "s_06\s_0699" */
    int32_t *hurt;                        /* 0x57a01c (gdamage.h hurt) … */
    int32_t *hp_at_level;                 /* 0x57a020 … both cleared by "ResetBossHurt" */
    float *diff_mul;                      /* 0x57a144 (gload.h diff_mul: 276) */
    uint8_t *menu_flags;                  /* 0x57a16c (rmenu.h g_rm_flags: 290, unchecked) */
    gplayer *const *players;              /* 0x578a80 [3] */
    const char *const *scenes;            /* .rdata 0x5335dc [15] 246's scene by ending ("s_05\s_0500" …) */
    const char *s0699;                    /* .rdata 0x5336a4 "s_06\s_0699" */
    const int32_t *gems;                  /* .rdata 0x53367c [10] 247's pickups (200..204, 275..279) */
} gscript_vm_refs;
extern gscript_vm_refs g_gscript_vm;

#define GSV_SCENES 15
extern const char *const gscript_vm_scenes[GSV_SCENES];   /* .rdata 0x5335dc (checked = retail at rhost startup) */
extern const int32_t gscript_vm_gems[10];                 /* .rdata 0x53367c (checked) */

typedef void *gsv_script_fn(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw);   /* 0x43e070 (cdecl) */
typedef struct gscript_vm_calls {         /* the callees (one per callee; one per ESP depth where its sites differ: the frame
                                           * below the body before the site's argument pushes): the ported ones (gscr_*.c: the
                                           * port's own build calls them, adapters where the types differ; rhost: the port, its
                                           * entry context where it has gates), the two unported (rhost: retail call gates) and
                                           * below the earlier ported ones reaching gates. Thiscall on the script:
                                           * ECX = it, its operands from the stack */
    const char *(*u490a80_0)(const gscr_file *f, const gmot_ent *e, int32_t i); /* 28 sites (rh_gscript_vm.sites) → 0x490a80
                                           * (xso_ptr, ported gscr_flow.c; thiscall on its file; a string operand: entry e's
                                           * string i (−1: NULL)) */
    const char *(*u490a80_4)(const gscr_file *f, const gmot_ent *e, int32_t i); /* 14 sites (rh_gscript_vm.sites) → 0x490a80
                                           * (xso_ptr, ported gscr_flow.c; thiscall on its file, ESP − 0x4; … one argument pushed
                                           * before it) */
    const char *(*u490a80_8)(const gscr_file *f, const gmot_ent *e, int32_t i); /* 0x492238 0x4922e2 → 0x490a80 (xso_ptr, ported
                                           * gscr_flow.c; thiscall on its file, ESP − 0x8; … two) */
    const char *(*u490a80_c)(const gscr_file *f, const gmot_ent *e, int32_t i); /* 0x492289 0x492316 → 0x490a80 (xso_ptr, ported
                                           * gscr_flow.c; thiscall on its file, ESP − 0xc; … three) */
    const char *(*u490a80_10)(const gscr_file *f, const gmot_ent *e, int32_t i); /* 0x4918cf 0x491d5f → 0x490a80 (xso_ptr, ported
                                           * gscr_flow.c; thiscall on its file, ESP − 0x10; … four) */
    int32_t *(*u490af0_0)(gscript *s, int32_t *flags, uint32_t i); /* 62 sites (rh_gscript_vm.sites) → 0x490af0 (scr_var, ported
                                           * gscr_flow.c; thiscall on the script; variable i: below 0x180 the global flag, else
                                           * the local i − 0x180 (unchecked)) */
    int32_t *(*u490af0_4)(gscript *s, int32_t *flags, uint32_t i); /* 0x492721 0x492758 0x49278f 0x492ac3 0x492aec 0x492b15 →
                                           * 0x490af0 (scr_var, ported gscr_flow.c; thiscall on the script, ESP − 0x4; … one
                                           * argument pushed before it) */
    int32_t *(*u490af0_8)(gscript *s, int32_t *flags, uint32_t i); /* 0x4923b4 0x4923f0 0x492420 → 0x490af0 (scr_var, ported
                                           * gscr_flow.c; thiscall on the script, ESP − 0x8; … two) */
    void (*u4c01c0)(void);                /* 0x4934eb 0x49350e 0x493536 0x49355e 0x493586 0x4935ae 0x4935d6 0x4935fe 0x49362a →
                                           * 0x4c01c0 (ach_hp, ported gscr_env.c, rhost GC_SC_ACH; cdecl; 0: a boss beaten (Steam
                                           * / Galaxy)) */
    void (*u4c0220)(void);                /* 0x493513 → 0x4c0220 (achv_0, ported gscr_sys.c, rhost GC_SS_ACHV; cdecl; 0:
                                           * BeatDemiGalba) */
    void (*u4c0250)(void);                /* 0x49353b → 0x4c0250 (ach_1, ported gscr_env.c, rhost GC_SC_ACH; cdecl; 0:
                                           * BeatGeis) */
    void (*u4c0280)(void);                /* 0x493563 → 0x4c0280 (achv_2, ported gscr_sys.c, rhost GC_SS_ACHV; cdecl; 0:
                                           * BeatZonplas) */
    void (*u4c02b0)(void);                /* 0x49358b → 0x4c02b0 (ach_3, ported gscr_env.c, rhost GC_SC_ACH; cdecl; 0:
                                           * BeatUdMeiyu) */
    void (*u4c02e0)(void);                /* 0x4935b3 → 0x4c02e0 (achv_4, ported gscr_sys.c, rhost GC_SS_ACHV; cdecl; 0:
                                           * BeatOrjugan) */
    void (*u4c0310)(void);                /* 0x4935db → 0x4c0310 (ach_5, ported gscr_env.c, rhost GC_SC_ACH; cdecl; 0:
                                           * BeatErnst) */
    void (*u4c0340)(void);                /* 0x493603 → 0x4c0340 (achv_6, ported gscr_sys.c, rhost GC_SS_ACHV; cdecl; 0:
                                           * BeatNapishtim) */
    void (*u4c0390)(void);                /* 0x49362f → 0x4c0390 (achv_7, ported gscr_sys.c, rhost GC_SS_ACHV; cdecl; 0:
                                           * BeatMajuunun) */
    void (*u43ecd0)(const char *name);    /* 0x491775 → 0x43ecd0 (map_objs_load, ported gscr_scene.c, rhost GC_SC_SOB; cdecl;
                                           * 40) */
    void (*u43f110)(const char *name);    /* 0x491796 → 0x43f110 (map_fx_load, ported gscr_scene.c, rhost GC_SC_SEF; cdecl; 41:
                                           * the map's .sef) */
    void (*u43f2e0)(const char *name);    /* 0x4917b7 → 0x43f2e0 (map_sfo, ported gscr_sys.c, rhost GC_SS_SFO; cdecl; 42: the
                                           * map's .sfo) */
    void (*u440940)(const char *name);    /* 0x4917d8 → 0x440940 (map_scm, ported gscr_sys.c, rhost GC_SS_SCM; cdecl; 43) */
    void (*u4402c0)(const char *name);    /* 0x4917f9 → 0x4402c0 (map_exits_load, ported gscr_scene.c, rhost GC_SC_SEN; cdecl;
                                           * 44) */
    void (*u43f980)(const char *name);    /* 0x49183b → 0x43f980 (map_sbe, ported gscr_sys.c, rhost GC_SS_SBE; cdecl; 46) */
    void (*u43d560)(float znear, float zfar); /* 0x491857 → 0x43d560 (clip_set, ported gscr_env.c; cdecl; 47: the clip range) */
    void (*u43d540)(int32_t a, float b);  /* 0x49186e → 0x43d540 (lantern_set, ported gscr_env.c; cdecl; 48 (b pushed, never
                                           * read)) */
    void (*u43d460)(const char *name);    /* 0x493d4a → 0x43d460 (scene_chain, ported gscr_sys.c; cdecl; 49: the scene path (then
                                           * the script ends)) */
    void (*u43d410)(int32_t a);           /* 0x49187e → 0x43d410 (set_57a118, ported gscr_sys.c; cdecl; 52) */
    void (*u446d10)(int32_t a, const int32_t *d); /* 0x491892 → 0x446d10 (light_dir_set, ported gscr_env.c; cdecl; 53) */
    void (*u4458a0)(int32_t a, int32_t b, const int32_t *d); /* 0x4918aa → 0x4458a0 (light_amb_set, ported gscr_env.c; cdecl;
                                           * 54) */
    void (*u490df0)(gscript *s, const char *name, int32_t a); /* 0x4918fc 0x491b60 0x493aca 0x493af0 0x493b06 → 0x490df0
                                           * (map_goto, ported gscr_sys.c, rhost GC_SS_GOTO; thiscall on the script; 56 75 246:
                                           * the map change to name (0x440b30 → 0x43dcb0; ECX unread)) */
    void (*u491020)(gscript *s, int32_t k); /* 0x49190b → 0x491020 (scr_lock, ported gscr_wnd.c; thiscall on the script; 57: busy
                                           * counter k held (the previous released; the first holder stops the player)) */
    void (*u490db0)(gscript *s);          /* 0x491917 0x493d54 → 0x490db0 (scr_unlock, ported gscr_flow.c; thiscall on the script;
                                           * 58, 1 / 49: the busy counter released) */
    void (*u43d430)(int32_t a);           /* 0x491936 → 0x43d430 (bgm_stop, ported gscr_sys.c; cdecl; 61) */
    void (*u443e10)(int32_t a, int32_t b, float x, float y, float z); /* 0x491982 → 0x443e10 (sa_se, ported gscr_act.c; cdecl; 64
                                           * (x y z 0)) */
    void (*u443340)(int32_t a, int32_t b); /* 0x491996 → 0x443340 (gs_fade_out, ported gscr_env.c; cdecl; 65) */
    void (*u43d450)(int32_t a, int32_t b); /* 0x4919aa → 0x43d450 (music_cmd, ported gscr_sys.c; cdecl; 66) */
    void (*u443350)(int32_t a, int32_t b, int32_t c); /* 0x4919c2 → 0x443350 (se_cmd7, ported gscr_sys.c; cdecl; 67) */
    void (*u490e20)(gscript *s, const int32_t *d, int32_t a, int32_t b); /* 0x4919da → 0x490e20 (cam_lerp_to, ported gscr_env.c;
                                           * thiscall on the script; 68 (d, d[3], d[4])) */
    void (*u490e60)(gscript *s, int32_t a, int32_t b); /* 0x4919ed → 0x490e60 (cam_lerp_back, ported gscr_env.c; thiscall on the
                                           * script; 69) */
    void (*u4914a0)(gscript *s, const char *name); /* 0x491bbd → 0x4914a0 (xx_banner_by_name, ported gscr_xx.c, rhost
                                           * GC_SC_BANNER; thiscall on the script; 79) */
    void (*u496d90)(gscript *s);          /* 0x491bc9 → 0x496d90 (wnd_drop, ported gscr_wnd.c; thiscall on the script; 80) */
    void (*u497190)(gscript *s, int32_t a, int32_t b, const char *s1, const char *s2); /* 0x491c02 → 0x497190 (wnd_text, ported
                                           * gscr_wnd.c, rhost GC_SW_TEXT; thiscall on the script; 81) */
    void (*u497590)(gscript *s, const int32_t *d, uint32_t n, const gmot_ent *e); /* 0x491c15 → 0x497590 (wnd_dialog, ported
                                           * gscr_wnd.c, rhost GC_SW_DIALOG; thiscall on the script; 82 (the operands, their
                                           * count, the entry)) */
    void (*u497490)(gscript *s, const int32_t *d, int32_t a, const char *name); /* 0x491c3b → 0x497490 (scr_msg, ported
                                           * gscr_win.c, rhost GC_SC_MSG; thiscall on the script; 83) */
    void (*u497770)(gscript *s);          /* 0x491c47 → 0x497770 (scr_ask, ported gscr_win.c, rhost GC_SC_ASK; thiscall on the
                                           * script; 84) */
    void (*u496eb0)(gscript *s, const char *s1, const char *s2); /* 0x491c78 → 0x496eb0 (wnd_choice, ported gscr_wnd.c; thiscall
                                           * on the script; 85) */
    void (*u496ee0)(gscript *s, const char *name); /* 0x491c98 → 0x496ee0 (wnd_msg, ported gscr_wnd.c, rhost GC_SW_MSG; thiscall
                                           * on the script; 86) */
    void (*u496f90)(gscript *s, const char *name); /* 0x491cb8 → 0x496f90 (scr_wnd_cancel, ported gscr_win.c; thiscall on the
                                           * script; 224) */
    void (*u496fc0)(gscript *s, int32_t a); /* 0x491cc7 → 0x496fc0 (scr_shop, ported gscr_win.c, rhost GC_SC_SHOP; thiscall on the
                                           * script; 87) */
    void (*u496fd0)(gscript *s);          /* 0x491cd3 → 0x496fd0 (scr_menu, ported gscr_win.c, rhost GC_SC_MENU; thiscall on the
                                           * script; 88) */
    void (*u496fe0)(gscript *s, const char *name); /* 0x491cf3 → 0x496fe0 (menu_open, ported gscr_wnd.c, rhost GC_SW_MENU;
                                           * thiscall on the script; 89) */
    void (*u4979e0)(gscript *s, const char *name, const int32_t *d); /* 0x491d17 → 0x4979e0 (sx_picture, ported gscr_obj.c, rhost
                                           * GC_SO_PICTURE; thiscall on the script; 90) */
    void (*u4978c0)(gscript *s, const char *name); /* 0x491d37 → 0x4978c0 (sx_fade_out, ported gscr_obj.c; thiscall on the script;
                                           * 91) */
    void (*u4978e0)(gscript *s, const char *name, const int32_t *d, int32_t a, int32_t b, int32_t c);
                                          /* 0x491d67 → 0x4978e0 (pic_move, ported gscr_xx.c; thiscall on the script; 92) */
    void (*u497960)(gscript *s, const char *name, const int32_t *d); /* 0x491d8b → 0x497960 (sx_colors, ported gscr_obj.c;
                                           * thiscall on the script; 93) */
    void (*u4979a0)(gscript *s, const char *name, int32_t a); /* 0x491daf → 0x4979a0 (pic_order, ported gscr_xx.c; thiscall on the
                                           * script; 94) */
    uint8_t (*u490a50)(const float *fl);  /* 0x491dbe → 0x490a50 (flash_at_target, ported gscr_flow.c; thiscall on the flash; 96:
                                           * the flash at its target (AL; thiscall on rflash)) */
    uint8_t (*u4973c0)(gscript *s);       /* 0x491ddf → 0x4973c0 (wnd_wait, ported gscr_wnd.c; thiscall on the script; 98 (AL)) */
    uint8_t (*u496de0)(gscript *s);       /* 0x491dfe → 0x496de0 (scr_wnd_opening, ported gscr_win.c; thiscall on the script; 99
                                           * (AL)) */
    uint8_t (*u497470)(gscript *s);       /* 0x491e1d → 0x497470 (no_window, ported gscr_flow.c; thiscall on the script; 100
                                           * (AL)) */
    uint8_t (*u495400)(gscript *s, int32_t a, const int32_t *at, float r); /* 0x491e4a 0x491fc0 → 0x495400 (sa_near, ported
                                           * gscr_act.c; thiscall on the script; 101 117 (AL)) */
    uint8_t (*u495470)(gscript *s, int32_t a, const int32_t *at, float r, float h); /* 0x491e6a 0x491fec → 0x495470 (sa_near_cyl,
                                           * ported gscr_act.c; thiscall on the script; 102 118 (AL)) */
    uint8_t (*u495500)(gscript *s, int32_t a, const int32_t *lo, const int32_t *hi); /* 0x491e7e 0x49200c → 0x495500
                                           * (scr_actor_in_box, ported gscr_actor.c; thiscall on the script; 103 119 (AL)) */
    uint8_t (*u496e80)(gscript *s, int32_t a, int32_t b); /* 0x491e8e → 0x496e80 (se_done, ported gscr_sys.c; thiscall on the
                                           * script; 104 (AL)) */
    uint8_t (*u491140)(gscript *s, const char *name); /* 0x491eae → 0x491140 (scr_name_free, ported gscr_flow.c; thiscall on the
                                           * script; 105 (AL)) */
    uint8_t (*u494b90)(gscript *s, int32_t id); /* 0x491ebd 0x492024 → 0x494b90 (scr_actor_walking, ported gscr_actor.c; thiscall
                                           * on the script; 106 120 (AL: actor id still moving)) */
    uint8_t (*u496660)(gscript *s);       /* 0x491f08 → 0x496660 (boss_idle, ported gscr_flow.c; thiscall on the script; 108
                                           * (AL)) */
    uint8_t (*u496700)(gscript *s);       /* 0x491f14 → 0x496700 (sb_idle, ported gscr_obj.c; thiscall on the script; 109 (AL)) */
    void (*u4952a0)(gscript *s, int32_t a, int32_t b, const int32_t *at, float r); /* 0x491f32 → 0x4952a0 (scr_actor_new, ported
                                           * gscr_actor.c, rhost GC_SC_ANEW; thiscall on the script; 110) */
    void (*u4947d0)(gscript *s, int32_t id); /* 0x491f41 → 0x4947d0 (scr_actor_kill, ported gscr_actor.c; thiscall on the script;
                                           * 111: actor id killed) */
    void (*u494900)(gscript *s, int32_t id, float yaw); /* 0x491f57 → 0x494900 (sa_heading, ported gscr_act.c; thiscall on the
                                           * script; 112: its yaw (degrees)) */
    void (*u494940)(gscript *s, int32_t id, int32_t to); /* 0x491f6a → 0x494940 (sa_head_to, ported gscr_act.c; thiscall on the
                                           * script; 113: it faces actor to) */
    void (*u494820)(gscript *s, int32_t id, int32_t to); /* 0x491f7d → 0x494820 (sa_look_obj, ported gscr_act.c; thiscall on the
                                           * script; 114: it looks at actor to (0: none)) */
    void (*u494870)(gscript *s, int32_t id, const int32_t *at); /* 0x491f90 → 0x494870 (sa_look_at, ported gscr_act.c; thiscall on
                                           * the script; 115: … at a point) */
    void (*u4948b0)(gscript *s, int32_t id, float yaw); /* 0x491fa6 → 0x4948b0 (sa_look_yaw, ported gscr_act.c; thiscall on the
                                           * script; 116: … toward a yaw) */
    void (*u494a70)(gscript *s, int32_t id, const int32_t *at, float r, float speed); /* 0x492050 → 0x494a70 (sa_walk_to, ported
                                           * gscr_act.c; thiscall on the script; 121: it walks to a point) */
    void (*u494c10)(gscript *s, int32_t id, int32_t on); /* 0x492063 → 0x494c10 (sa_exits, ported gscr_act.c; thiscall on the
                                           * script; 122: its flag 0x20) */
    void (*u4947f0)(gscript *s, int32_t id, const char *name); /* 0x492087 → 0x4947f0 (scr_actor_talk, ported gscr_actor.c;
                                           * thiscall on the script; 123: its talk script) */
    void (*u494bd0)(gscript *s, int32_t id, int32_t on); /* 0x49209a → 0x494bd0 (scr_actor_flag10, ported gscr_actor.c; thiscall
                                           * on the script; 124: its flag 0x10) */
    void (*u494c50)(gscript *s, int32_t id, int32_t a); /* 0x4920ad → 0x494c50 (sa_motion, ported gscr_act.c, rhost GC_SA_MOTION;
                                           * thiscall on the script; 125) */
    void (*u494cd0)(gscript *s, int32_t id, int32_t a, float b); /* 0x4920c7 → 0x494cd0 (sa_emotion, ported gscr_act.c; thiscall
                                           * on the script; 126) */
    void (*u494d00)(gscript *s, int32_t id, int32_t a); /* 0x4920da → 0x494d00 (scr_actor_flag40, ported gscr_actor.c; thiscall on
                                           * the script; 127) */
    void (*u494d40)(gscript *s, int32_t id, int32_t a, int32_t b); /* 0x4920f1 → 0x494d40 (scr_actor_pose, ported gscr_actor.c;
                                           * thiscall on the script; 128) */
    void (*u4949a0)(gscript *s, int32_t id, float v); /* 0x492107 → 0x4949a0 (scr_actor_jump, ported gscr_actor.c; thiscall on the
                                           * script; 129: its jump) */
    void (*u494a00)(gscript *s, int32_t id, const int32_t *v); /* 0x49211a → 0x494a00 (sa_place, ported gscr_act.c; thiscall on
                                           * the script; 130) */
    void (*u494a30)(gscript *s, int32_t id, int32_t on); /* 0x49212d → 0x494a30 (sa_shadow, ported gscr_act.c; thiscall on the
                                           * script; 131: its flag 1 (cleared when on)) */
    void (*u494d70)(gscript *s, int32_t id, int32_t a); /* 0x492140 → 0x494d70 (sa_steps, ported gscr_act.c; thiscall on the
                                           * script; 132) */
    void (*u494da0)(gscript *s, int32_t id, int32_t a); /* 0x492153 → 0x494da0 (scr_actor_attack, ported gscr_actor.c; thiscall on
                                           * the script; 133) */
    void (*u494dd0)(gscript *s, int32_t id, int32_t a); /* 0x492166 → 0x494dd0 (sa_no_hit, ported gscr_act.c; thiscall on the
                                           * script; 134) */
    void (*u491190)(gscript *s, int32_t a, float b, int32_t c, const int32_t *d); /* 0x492184 → 0x491190 (fx_moving, ported
                                           * gscr_xx.c, rhost GC_SC_FXMV; thiscall on the script; 135) */
    void (*u491240)(gscript *s, int32_t a, const int32_t *d, float b); /* 0x49219e → 0x491240 (fx_at, ported gscr_xx.c, rhost
                                           * GC_SC_FXAT; thiscall on the script; 136) */
    void (*u4912b0)(gscript *s, int32_t a, int32_t b, float c, float d, float e, float g, int32_t h);
                                          /* 0x4921d3 → 0x4912b0 (sa_effect, ported gscr_act.c, rhost GC_SA_FX; thiscall on the
                                           * script; 137) */
    void (*u490ed0)(gscript *s, int32_t a, int32_t b); /* 0x4921e6 → 0x490ed0 (set_5797b0, ported gscr_sys.c; thiscall on the
                                           * script; 138) */
    void (*u490f00)(gscript *s, int32_t a); /* 0x4921f5 → 0x490f00 (cam_force_blend, ported gscr_env.c; thiscall on the script;
                                           * 139) */
    void (*u495b50)(gscript *s, const char *name); /* 0x492215 → 0x495b50 (scr_mesh_kill, ported gscr_mesh.c; thiscall on the
                                           * script; 141) */
    void (*u495bb0)(gscript *s, const char *name, float a, int32_t b); /* 0x492240 → 0x495bb0 (scr_mesh_fade, ported gscr_mesh.c;
                                           * thiscall on the script; 142) */
    void (*u495c00)(gscript *s, const char *name, float a); /* 0x492267 → 0x495c00 (scr_mesh_alpha, ported gscr_mesh.c; thiscall
                                           * on the script; 143) */
    void (*u495c20)(gscript *s, const char *name, int32_t a, int32_t b, int32_t c); /* 0x492291 → 0x495c20 (sm_anim, ported
                                           * gscr_obj.c; thiscall on the script; 144 (c 0), 253) */
    void (*u494e70)(gscript *s, int32_t a, int32_t b); /* 0x492331 → 0x494e70 (sa_solid, ported gscr_act.c; thiscall on the
                                           * script; 145) */
    void (*u495d70)(gscript *s, const char *name, int32_t a); /* 0x4922b5 → 0x495d70 (scr_mesh_coll, ported gscr_mesh.c; thiscall
                                           * on the script; 146) */
    void (*u496590)(gscript *s, const char *s1, const char *s2, int32_t a); /* 0x4922ea → 0x496590 (sm_node_fx, ported gscr_obj.c,
                                           * rhost GC_SO_NODEFX; thiscall on the script; 147) */
    void (*u495cb0)(gscript *s, const char *name, const int32_t *d, float a, float b); /* 0x49231e → 0x495cb0 (scr_mesh_home,
                                           * ported gscr_mesh.c; thiscall on the script; 148) */
    void (*u4967a0)(gscript *s, uint32_t n, const int32_t *d); /* 0x49233f → 0x4967a0 (sb_cmd, ported gscr_obj.c, rhost GC_SB_CMD;
                                           * thiscall on the script; 149 (the operands' count, the operands)) */
    void (*u4c03c0)(void);                /* 0x49244f 0x4924b3 0x4924e2 0x492f6b 0x493771 0x493813 → 0x4c03c0 (cdecl; 155 158 159
                                           * 229 235 262: Steam / Galaxy stats (rhost: whited out)) */
    void (*u496f60)(gscript *s);          /* 0x492c83 → 0x496f60 (scr_wnd_pick, ported gscr_win.c; thiscall on the script; 218) */
    void (*u43d000)(const char *name);    /* 0x492ca1 → 0x43d000 (label_set, ported gscr_sys.c; cdecl; 219) */
    void (*u4951d0)(gscript *s, int32_t a, const int32_t *d); /* 0x492cb7 → 0x4951d0 (sa_new, ported gscr_act.c, rhost GC_SA_NEW;
                                           * thiscall on the script; 220) */
    uint8_t (*u495da0)(gscript *s, const char *name); /* 0x492cd7 → 0x495da0 (scr_mesh_still, ported gscr_mesh.c; thiscall on the
                                           * script; 221 (AL)) */
    void (*u495b80)(gscript *s, const char *name, int32_t a); /* 0x492cfb → 0x495b80 (sm_collides, ported gscr_obj.c; thiscall on
                                           * the script; 222) */
    void (*u494fb0)(gscript *s, int32_t a, float b, float c, int32_t d); /* 0x492d1e → 0x494fb0 (sa_fade, ported gscr_act.c;
                                           * thiscall on the script; 223) */
    const void *(*u440b30)(const char *name, int32_t slash); /* 0x492d69 → 0x440b30 (map_find, ported gscr_scene.c; cdecl; 226: a
                                           * map's record by directory (+0: its index, uint16)) */
    void (*u4a4070)(gxx *x, const void *rec); /* 0x49302d → 0x4a4070 (xx_climb_setup, ported gscr_xx.c; thiscall on the GoXx; 250:
                                           * GoXx sub 22's set-up (11 dwords)) */
    void (*u4a1f30)(gxx *x);              /* 0x493079 → 0x4a1f30 (xx_wakes_setup, ported gscr_obj.c; thiscall on the GoXx; 251:
                                           * sub 23's) */
    void (*u4a1f90)(gxx *x, const void *rec); /* 0x49316c → 0x4a1f90 (xx_s24_setup, ported gscr_xx.c; thiscall on the GoXx; 256:
                                           * sub 24's (11 dwords)) */
    void (*u4a1ff0)(gxx *x, const char *name); /* 0x4931ce → 0x4a1ff0 (xx_shade_setup, ported gscr_xx.c, rhost GC_SC_SHADE;
                                           * thiscall on the GoXx; 257: sub 25's) */
    void (*u4a7a30)(gxx *x);              /* 0x49321a → 0x4a7a30 (xx_mirror_setup, ported gscr_xx.c, rhost GC_SC_MIRROR; thiscall
                                           * on the GoXx; 258: sub 26's) */
    void (*u4a1730)(gxx *x, const void *rec); /* 0x4932c6 → 0x4a1730 (xx_flare_setup, ported gscr_xx.c; thiscall on the GoXx; 261:
                                           * sub 5's (9 dwords)) */
    void (*u495d40)(gscript *s, int32_t a, int32_t b, const char *name); /* 0x492f66 → 0x495d40 (scr_mesh_drop, ported
                                           * gscr_mesh.c; thiscall on the script; 229) */
    void (*u494e00)(gscript *s, int32_t a, const int32_t *p, const int32_t *q, float b); /* 0x49364d → 0x494e00 (sa_wander, ported
                                           * gscr_act.c; thiscall on the script; 230) */
    void (*u4504c0)(gplayer *p, int32_t place); /* 0x4936a1 → 0x4504c0 (pl_reset, ported gscr_actor.c; thiscall on the player;
                                           * 232: the player reset (thiscall on players[0]; place 0: the dword 0 pushed, its low
                                           * byte read)) */
    void (*u44e9c0)(void);                /* 0x4936ba → 0x44e9c0 (pl_auras_off, ported gscr_act.c; cdecl; 233 (0): the statuses'
                                           * auras off) */
    void (*u494ed0)(gscript *s, int32_t a, float b); /* 0x4936d0 → 0x494ed0 (scr_actor_turn, ported gscr_actor.c; thiscall on the
                                           * script; 234) */
    void (*u494ad0)(gscript *s, int32_t id, const int32_t *at, float r, float speed); /* 0x49384c → 0x494ad0 (sa_walk3_to, ported
                                           * gscr_act.c; thiscall on the script; 236) */
    void (*u494ef0)(gscript *s, int32_t d0, int32_t d1, int32_t d2, int32_t d3, int32_t d4, int32_t d5, int32_t d6, int32_t d7,
        int32_t d8, float d9, float d10, float d11, float d12, float d13, int32_t d14, int32_t d15, int32_t d16, float d17,
        float d18, float d19, float d20, float d21);
                                          /* 0x4938e3 → 0x494ef0 (sa_shot, ported gscr_act.c, rhost GC_SA_SHOT; thiscall on the
                                           * script; 237 (22 arguments: the operands)) */
    void (*u4979c0)(gscript *s, const char *name, float a); /* 0x49390a → 0x4979c0 (sx_fade_speed, ported gscr_obj.c; thiscall on
                                           * the script; 238) */
    void (*u495730)(gscript *s, int32_t a, const char *s1, const char *s2); /* 0x49393f → 0x495730 (xx_node_sprite, ported
                                           * gscr_xx.c, rhost GC_SC_NODE; thiscall on the script; 239) */
    void (*u42f310)(int32_t a);           /* 0x49394c → 0x42f310 (pl_level_set, ported gscr_actor.c, rhost GC_SC_LEVEL; cdecl;
                                           * 240) */
    void (*u42f3e0_0)(int32_t k, int32_t a); /* 0x493989 → 0x42f3e0 (sword_level, ported gscr_sys.c, rhost GC_SS_SWORD; cdecl; 241
                                           * (k 0)) */
    void (*u42f3e0_8)(int32_t k, int32_t a); /* 0x493993 → 0x42f3e0 (sword_level, ported gscr_sys.c, rhost GC_SS_SWORD; cdecl, ESP
                                           * − 0x8; 241 (k 1: the first call's arguments not yet popped)) */
    void (*u42f3e0_10)(int32_t k, int32_t a); /* 0x49399d → 0x42f3e0 (sword_level, ported gscr_sys.c, rhost GC_SS_SWORD; cdecl,
                                           * ESP − 0x10; 241 (k 2: both)) */
    void (*u495d10)(gscript *s, const char *name, const int32_t *d); /* 0x4939e2 → 0x495d10 (scr_mesh_move, ported gscr_mesh.c;
                                           * thiscall on the script; 244) */
    void (*u40c2b0)(void);                /* 0x493ba7 → 0x40c2b0 (game_cleared, ported gscr_sys.c, rhost GC_SS_CLEAR; cdecl;
                                           * 259) */
    void (*u495020)(gscript *s, int32_t a, int32_t b); /* 0x493095 → 0x495020 (scr_actor_mode400, ported gscr_actor.c; thiscall on
                                           * the script; 254) */
    void (*u495060)(gscript *s, int32_t a, float b); /* 0x4930ab → 0x495060 (sa_unk394, ported gscr_act.c; thiscall on the script;
                                           * 255) */
    void (*u4950e0)(int32_t kind);        /* 0x493309 → 0x4950e0 (scr_kind_preload, ported gscr_actor.c, rhost GC_SC_PRELOAD;
                                           * cdecl; 265: actor kind's archives preloaded) */
    void (*u495650)(gscript *s, const char *name); /* 0x49332c → 0x495650 (img_bind, ported gscr_obj.c, rhost GC_SO_IMG; thiscall
                                           * on the script; 267) */
    void (*u4958c0)(int32_t a, const int32_t *d); /* 0x49333d → 0x4958c0 (sx_sub9, ported gscr_obj.c; cdecl; 268) */
    void (*u495080)(gscript *s, int32_t a); /* 0x49334f → 0x495080 (scr_actor_plain, ported gscr_actor.c; thiscall on the script;
                                           * 269) */
    uint8_t (*u494b50)(gscript *s, int32_t id); /* 0x49335e → 0x494b50 (sa_alive, ported gscr_act.c; thiscall on the script; 270
                                           * (AL)) */
    void (*u4950b0)(gscript *s, int32_t a, int32_t b); /* 0x493424 → 0x4950b0 (sa_tint, ported gscr_act.c; thiscall on the script;
                                           * 274) */
    void (*u495580)(gscript *s, int32_t a, int32_t b, const char *name); /* 0x49344c → 0x495580 (scr_actor_popup, ported
                                           * gscr_actor.c; thiscall on the script; 275) */
    void (*u42e4f0)(void);                /* 0x493463 → 0x42e4f0 (scr_warp, ported gscr_scene.c, rhost GC_SC_WARP; cdecl; 277) */
    void (*u42e600)(void);                /* 0x49346d → 0x42e600 (cdecl; 278: gscrini.c ini_sukumizu) */
    /* the ported callees with gates of their own (default: the port; rhost: their entry contexts) */
    gsv_script_fn *script_start;          /* 0x4918d5 → 0x43e070 (gscript.c script_start; 55: ESP − 0x14 at the call) */
    void (*bgm_play)(int32_t id, int32_t a);   /* 0x491926 → 0x43df10 (gload.c; 60: − 8) */
    int32_t (*map_place)(const char *name);    /* 0x49181a → 0x43f670 (gactnew.c; 45: − 4) */
    void (*ps_update)(void);              /* 0x49368c → 0x42ecf0 (pstats.c; 232: − 0) */
    void (*ps_auras)(void);               /* 0x4936b0 → 0x44f1b0 (pstats.c; 233: − 0) */
    uint8_t (*xx_blood)(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                        int32_t keep, int32_t white);   /* 0x493b6d → 0x4aaa60 (gxxnew.c; 248: − 0x28; AL unread) */
} gscript_vm_calls;
extern gscript_vm_calls g_gscript_vm_calls;

void script_run(gscript *s);              /* FUN_00491660 (thiscall) */
