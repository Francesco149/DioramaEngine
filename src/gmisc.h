/* gmisc.h — retail functions several ported callers still reach through retail call gates:
 *   GoWndMain2 (the pause / main menu window): its constructor 0x49ba10 and its opening 0x49bb60 (gframe.c pause_toggle's
 *     gates menu_new / menu_open): the cursor at the open, the panels' state by the opening's tab, every panel's reset
 *     (rmenu.h objects, g_rm_menu + RM_*), the shade channel, Steam's items stat;
 *   GoScript: its constructor 0x490b30, its set-up 0x490bf0 (gscript.c script_start's gates: the name, the .xso image
 *     opened, the start's arguments) and the scripted exit's dummy 0x490bc0 (gregion.c's gate: named "dummy", held, dead).
 *     (0x491020, the busy lock, is ported already: gscr_wnd.c scr_lock — the gates there can call it directly);
 *   the bosses' script command queue 0x48d520 (called by 0x495a50 .. 0x495b30 and 0x4967a0: a command's dwords into the
 *     queue a boss reads);
 *   the map change's start 0x43dcb0 (Steam's rich presence first, then the next map and the flags);
 *   GoXx sub 31 0x4ad210 (the plunge attack's trail: while the player who made it (0x4501a0 → 0x4a26a0) is in the air, a
 *     drifting particle by its sword each whole sub-step; it dies on landing) and GoXx's destructor body 0x4a2a00 (the
 *     subs' blocks freed / textures released, the live count down, GoBase's vtable).
 * Retail globals behind g_wg (or the ported headers' refs: g_gxx, g_gxxnew, g_fxnew, g_gobj, g_rm_menu, g_imgtex,
 * g_cos256); the callees that stay retail (or are ported but have contexts of their own) one pointer per call site in
 * g_wg_calls (depth = spdelta.py's ESP depth at the call). */
#pragma once
#include <stdint.h>
#include "gframe.h"
#include "gobj.h"
#include "gload.h"
#include "gscr_flow.h"
#include "gxx.h"

/* ---------------------------------------------------------------- GoWndMain2 */
typedef struct wg_main2 {                 /* GoWndMain2 (pool 0x559fe4 GP_WNDMAIN2, operator new 0x180; vtable .rdata 0x533a84: 0x426bf0,
                                           * 0x49bb40, 0x49c730) */
    uint8_t base[0x160];                  /* GoBase (gobj: +0x11 state, +0xA0 flags) */
    int32_t close;                        /* +0x160 asked to close (pause_toggle sets the byte) */
    int32_t tab;                          /* +0x164 the opening's argument (0x49bb60) */
    int32_t cur_x, cur_y;                 /* +0x168 the cursor at the open (the input slot's [0] [1]) */
    int32_t state;                        /* +0x170 the panels' shared state (gmenu.c rm_menu_step's `st`) */
    uint32_t steps;                       /* +0x174 steps run (rm_menu_step clears the input for the first two) */
    uint8_t unk_178[8];
} wg_main2;

/* ---------------------------------------------------------------- the bosses' script queue */
typedef struct wg_bqueue {                /* 0x48 bytes inside a boss (the third boss's +0x23C: gboss3.h scripted ..; the first's
                                           * +0x2D8, the second's +0x228) */
    int32_t on;                           /* +0x00 command 2 (non-zero: the boss's own update stops) */
    int32_t act, blend;                   /* +0x04 / +0x08 command 3 */
    uint32_t ofs, stop;                   /* +0x0C 0 when the command has under 4 dwords; +0x10 −1 under 5 */
    float alpha_rate, alpha;              /* +0x14 / +0x18 command 4 */
    float to[3];                          /* +0x1C command 5: the point */
    float vel[3];                         /* +0x28 command 5: toward it from the boss, normalized, × the speed */
    float r;                              /* +0x34 command 5 */
    float yaw;                            /* +0x38 command 6: the angle (degrees) wrapped, in radians, less π */
    float f_3c;                           /* +0x3C command 6 */
    float f_40;                           /* +0x40 command 9 */
    int32_t i_44;                         /* +0x44 command 7 */
} wg_bqueue;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(wg_main2) == 0x180 && __builtin_offsetof(wg_main2, state) == 0x170, "wg_main2");
_Static_assert(__builtin_offsetof(wg_bqueue, to) == 0x1c && __builtin_offsetof(wg_bqueue, vel) == 0x28 &&
               __builtin_offsetof(wg_bqueue, yaw) == 0x38 && sizeof(wg_bqueue) == 0x48, "wg_bqueue");
#endif

/* ---------------------------------------------------------------- refs */
typedef struct wg_refs {                  /* retail globals (addresses in the comments) */
    /* GoWndMain2 */
    uint32_t *main2_seq;                  /* 0x5a1da4 its id sequence */
    const struct gobj_vt *main2_vt;       /* .rdata 0x533a84 its vtable */
    const int32_t *in_idx;                /* 0x5db224 the current input slot */
    const ginput *in_slots;               /* 0x5db228 [2] */
    /* GoScript */
    uint32_t *script_seq;                 /* 0x5a1d44 its id sequence */
    const struct gobj_vt *script_vt;      /* .rdata 0x53361c its vtable */
    /* the map change's start */
    const uint8_t *steam_on, *steam_off;  /* 0x56eeac / 0x56eeae (gframe.h) */
    const void *steam_key;                /* .data 0x557710 SteamInternal_ContextInit's context */
    void *const *lb;                      /* 0x5b955c Steam's leaderboards object (gwndzzz.h gleaderboard; 0: no Steam) */
    const uint8_t *ta_mode;               /* 0x578c10 1: a time attack (gsave.h) */
    /* also the ported headers' refs: g_gload.visit (0x5798cc: next_map 0x579934, mode 0x5798e0), g_gload.unk_5a1d40
     * (0x5a1d40: the scripts halted), g_gframe.flags (0x578bf4), g_ps_catastrophe (0x57a014), g_ps->difficulty
     * (0x579c2c) */
} wg_refs;
extern wg_refs g_wg;

/* ---------------------------------------------------------------- calls */
uint32_t top_set0(void *top, int32_t st);   /* FUN_0040b180 (thiscall, retn 4) */

typedef struct wg_calls {                 /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context) */
    /* 0x49bb60 (push esi only: depth = 4 + the arguments) */
    uintptr_t (*sprites)(uint32_t set);   /* 0x49bbdd → 0x424af0 (sh_sprite_load, ported; cdecl: (tab); depth 0x8) */
    int32_t (*font_buf)(void);            /* 0x49bbe5 → 0x424500 (sh_chantext_init, ported; ECX junk (the tab); throws on
                                           * failure; depth 0x4) */
    uint32_t (*infobar_reset)(void *bar); /* 0x49bc97 → 0x416ab0 (thiscall, ECX g_rm_menu + RM_INFOBAR (0x5b4730): its three
                                           * channels' rects, the third's mode / uv / colours, +0xA68 0.0; depth 0x4) */
    uint32_t (*top_set0)(void *top, int32_t st);   /* 0x49bca8 → 0x40b180 (thiscall, retn 4, ECX g_rm_menu + RM_TOP
                                           * (0x5b51a0): +0 st, +0xB4 1, 0x4248b0(0x24041) on +8 (its ECX); depth 0x8) */
    void (*stat_items)(void);             /* 0x49bd24 → 0x4c03c0 (no arguments: Steam / Galaxy — the items-held stat; depth
                                           * 0x8) */
    /* 0x490bf0 (and esp, ~7 below the frame pointer: depths below the aligned base ((entry − 4) & ~7)) */
    void *(*file_new)(uint32_t n);        /* 0x490c5c → 0x4f87fa (cdecl operator new(0x10); depth 0x568) */
    int32_t (*file_open)(gscr_file *f, const char *path);   /* 0x490c9a → 0x4017b0 (gactnew.c aso_open, ported — but it
                                           * reads through the port's unpack / scratch globals: REVIEW, the demo LESSON;
                                           * thiscall, retn 4; < 0 failed; depth 0x568) */
    /* 0x43dcb0 (sub esp, 0E4h; esi) */
    void *(*steam_ctx)(const void *key);  /* 0x43dceb → SteamInternal_ContextInit (import [0x56ec48], cdecl: (0x557710); depth
                                           * 0xec) */
    void (*presence_clear)(void *iface);  /* 0x43dcfc → [[ctx + 0x14] + 0x28] (thiscall, ECX ctx + 0x14's interface;
                                           * ISteamFriends' slot 10; depth 0xe8) */
    int32_t (*map_board)(int32_t map);    /* 0x43dd39 → 0x43d080 (cdecl: the map's time-attack stage (a switch); depth 0xec) */
    void (*lb_find)(int32_t stage);       /* 0x43dd3f → 0x49ebe0 (cdecl: the stage's leaderboard found; depth 0xf0) */
    void (*presence_set)(void *lb, const char *text);   /* 0x43de63 → 0x4c10d0 (thiscall, ECX *0x5b955c, retn 4: the rich
                                           * presence's text; depth 0xec) */
    /* 0x4a2a00 (push −1 / handler / fs:0; ecx ebx ebp esi edi; the cookie: 0x24 + the arguments) */
    void (*op_delete)(void *p);           /* 0x4a2aeb → 0x4f5f4d (cdecl operator delete: sub 7's +0x19C channel; depth 0x28) */
    void (*release8)(void *res, int32_t list);     /* 0x4a2b2b → 0x4dc450 (gcache.c rc_release, ported: its own gates;
                                           * cdecl: sub 8's +0x1B8, 0; depth 0x2c) */
    void (*release14)(void *res, int32_t list);    /* 0x4a2ba5 → 0x4dc450 (sub 14's +0x170, 0; depth 0x2c) */
    void (*release25)(void *res, int32_t list);    /* 0x4a2bf8 → 0x4dc450 (sub 25's +0x160, 1; depth 0x2c) */
    void (*mirror_free)(void *m);         /* 0x4a2c0e → 0x4b9cc0 (thiscall on sub 26's +0x160 (gxx_mirror): its surfaces
                                           * +0x44 / +0x40 released; depth 0x24) */
} wg_calls;
extern wg_calls g_wg_calls;

/* ---------------------------------------------------------------- ported here */
wg_main2 *main2_new(void *o);             /* FUN_0049ba10 (thiscall: GoWndMain2's constructor; EAX o) */
void main2_open(wg_main2 *w, int32_t tab);   /* FUN_0049bb60 (thiscall, retn 4; EAX 0x4c03c0's, unread) */

gscr *script_new(void *o);                /* FUN_00490b30 (thiscall: GoScript's constructor; EAX o) */
void script_setup(gscr *s, const char *path, const char *name, uint32_t n, const uint32_t *args);
                                          /* FUN_00490bf0 (thiscall, retn 10h; EAX junk, unread. REVIEW: gscript.h's gate
                                           * types n / args as int32_t a, b — script_start's a, b) */
void script_dummy(gscr *s);               /* FUN_00490bc0 (thiscall; EAX 0x6d6d7564 ("dumm"), unread) */

void boss_script_cmd(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss);   /* FUN_0048d520 (thiscall, retn 0Ch) */

int32_t map_change_start(int32_t map, int32_t force);   /* FUN_0043dcb0 (cdecl; 0, or E_FAIL (0x80004005) when a change
                                           * is pending and force is 0) */

void xx_plunge_update(gxx *o);            /* FUN_004ad210 (thiscall: GoXx sub 31) */
uint32_t xx_dtor(gxx *o);                 /* FUN_004a2a00 (thiscall: GoXx's destructor body (0x4a47a0 frees the slot after it);
                                           * EAX the sub) */
