/* gscr_wnd.h — GoScript's own methods the interpreter 0x491660 calls: its lock on the game (0x491020: the locks 0x5a1d38 [2],
 * the player stopped at the first), its window — a GoWndText line (0x497190: the window 0x49d800 / 0x49d700, the speaker's
 * face, the text 0x49dbc0), a GoWndDialog message with choices (0x497590 → 0x49a3d0) or the message alone (0x496ee0), a
 * choice added (0x496eb0), let go (0x496d90), waited on (0x4973c0) — and the menu opened at a page (0x496fe0); with the text
 * helpers: the escapes (0x49d960: \r \n \t, the player's names \a \c \x0..\x4). Retail layouts (GoScript: gscr_flow.h gscr;
 * its image's entries gregion.h gmot_ent); retail globals behind pointers (also gscr_flow.h g_gscr_flow — the busy locks —,
 * gobj.h g_gobj — the window pools —, gactnew.h g_gactnew.player, gwnddialognew.h g_gwnddialognew.hires, rsprite.h
 * g_rs_channel_fonts, gwndtext.h g_gwndtext's input slots); the unported callee and the ported ones reaching gates one pointer
 * per retail call site; tools/rhost binds both (rh_gscra.inc). */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "gregion.h"
#include "gscr_flow.h"
#include "rdialog.h"
#include "rtext.h"
#include "rwndtext.h"


typedef struct gscr_wnd_refs {            /* retail addresses in the comments */
    char *menu_page;                      /* 0x577d10 the page the menu opens at */
    uint32_t *wt_seq;                     /* 0x5b8e84 GoWndText's id sequence */
    const gobj_vt *wt_vt;                 /* .rdata 0x533b64 its vtable (0x426bf0, 0x49ddc0, 0x49e700) */
    char *name_full, *name_first, *name_last, *name_x4;   /* .data 0x5676b4 "Adol Christin" [32], 0x5676d4 "Adol" [12],
                                           * 0x5676e0 "Christin" [20], 0x5676f4 " " [4]: the escapes' names */
#ifdef DE_GAME_YSF
    const int32_t *lang;                  /* 0x57e7ec 1: Japanese */
#endif
} gscr_wnd_refs;
extern gscr_wnd_refs g_gscr_wnd;

typedef struct gscr_wnd_calls {           /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context: the running function's entry ESP − the frame there − its arguments − 4) */
    /* 0x496ee0: esi (4) */
    void (*msg_layout)(rdialog *w);       /* 0x496f1c → 0x49a500 (gwnddialognew.c dialog_layout, ported; its entry − 8) */
    /* 0x497590: push −1 / handler / fs:0; sub esp 10h; 4 pushes; the cookie (0x30) */
    void (*dlg_layout)(rdialog *w);       /* 0x497751 → 0x49a500 (its entry − 0x34) */
    /* 0x496fe0: no frame */
    void (*menu)(int32_t a);              /* 0x496ffc → 0x446380 (gframe.c pause_toggle, ported; its entry − 8) */
    /* 0x49d700: push ebp; and esp, ~7; sub esp 538h; esi edi — its body ((entry − 4) & ~7) − 0x540 */
    int32_t (*text_init)(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires);   /* 0x49d738 → 0x4df590 (thiscall,
                                           * retn 10h: the texture, the DC; HRESULT) */
} gscr_wnd_calls;
extern gscr_wnd_calls g_gscr_wnd_calls;

void scr_lock(gscr *s, int32_t k);        /* FUN_00491020 (thiscall, retn 4) */
void wnd_drop(gscr *s);                   /* FUN_00496d90 (thiscall) */
void wnd_choice(gscr *s, const char *text, const char *label);   /* FUN_00496eb0 (thiscall, retn 8) */
void wnd_msg(gscr *s, const char *text);  /* FUN_00496ee0 (thiscall, retn 4) */
uint8_t wnd_wait(gscr *s);                /* FUN_004973c0 (thiscall; AL) */
void wnd_text(gscr *s, int32_t sid, int32_t expr, const char *name, const char *text);   /* FUN_00497190 (thiscall,
                                           * retn 10h) */
void wnd_dialog(gscr *s, const uint32_t *ops, uint32_t n, const gmot_ent *e);   /* FUN_00497590 (thiscall, retn 0Ch) */
void menu_open(const char *page);         /* FUN_00496fe0 (stdcall, retn 4) */
void dialog_entry(rdialog *w, const char *text, const char *label);   /* FUN_0049a3d0 (thiscall, retn 8) */
char *str_escapes(char *s);               /* FUN_0049d960 (cdecl) */
rwndtext *wndtext_new(void *o);           /* FUN_0049d800 (thiscall: GoWndText's constructor; EAX o) */
int32_t wndtext_init(rwndtext *w);        /* FUN_0049d700 (thiscall: its text object; RuntimeError when that fails) */
uint32_t wndtext_set(rwndtext *w, const char *text, const char *name);   /* FUN_0049dbc0 (thiscall, retn 8; EAX the
                                           * measure's) */
#ifdef DE_GAME_YSF
char *ystr_escapes(char *s, int32_t sp);  /* YSF_004dee10 (cdecl) */
void ywndtext_set(const char *text, const char *name, rwndtext *w);   /* YSF_004df090 */
#endif
