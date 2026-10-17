/* gscr_win.h — the event scripts' window handlers (GoScript's methods on its window +0x208, the interpreter 0x491660's): the
 * window still opening (0x496de0), a choice picked by the label 0x5a1d50 (0x496f60 → its tail 0x49a0a0) or the cancel line
 * by label (0x496f90 → 0x49a360), a message (0x497490: a new GoWndDialog, the old window let go; its set-up 0x49a0f0 a retail
 * call gate) or the prompt "\p" (0x497770 → 0x49a950), the shop (0x496fc0 → 0x446490, a gate) and the main menu (0x496fd0 →
 * 0x446380). Retail globals behind pointers (also gload.h g_gload.label, gobj.h's pools); the callees with retail call gates
 * under rhost one pointer per call site; tools/rhost binds them (rh_gscrb.inc). */
#pragma once
#include <stdint.h>
#include "gscr_flow.h"
#include "rdialog.h"

typedef struct gscr_win_calls {           /* one per retail call site (rhost: gates / the ported callee's context; frame: the
                                           * function's entry ESP − it = the ESP before the site's argument pushes) */
    /* 0x497490 / 0x497770 (SEH, push ecx, esi, cookie: 0x18) */
    void (*msg_lock)(gscr *s, int32_t k); /* 0x49754a → 0x491020 (thiscall, retn 4: the busy counter k taken; − 0x18) */
    void (*msg_set)(rdialog *w, const float *at, int32_t icon, const char *s);   /* 0x49756e → 0x49a0f0 (thiscall, retn 0Ch:
                                           * the message's text, place, icon and layout; − 0x18) */
    void (*ask_lock)(gscr *s, int32_t k); /* 0x49782a → 0x491020 (− 0x18) */
    /* 0x496fc0 / 0x496fd0 (no frame) */
    void (*shop)(int32_t k);              /* 0x496fc5 → 0x446490 (cdecl: the shop window; − 0) */
    void (*menu)(int32_t a);              /* 0x496fd2 → 0x446380 (gframe.c pause_toggle; − 0) */
} gscr_win_calls;
extern gscr_win_calls g_gscr_win_calls;

uint8_t scr_wnd_opening(const gscr *s);                                /* FUN_00496de0 (thiscall; AL) */
void dialog_pick_label(rdialog *w);                                    /* (0x49a0a0: 0x496f60's tail; thiscall) */
void scr_wnd_pick(gscr *s);                                            /* FUN_00496f60 (thiscall) */
void dialog_cancel_label(rdialog *w, const char *label);               /* FUN_0049a360 (thiscall, retn 4) */
void scr_wnd_cancel(gscr *s, const char *label);                       /* FUN_00496f90 (thiscall, retn 4) */
void dialog_prompt(rdialog *w);                                        /* FUN_0049a950 (thiscall; AL unread) */
void scr_msg(gscr *s, const float *at, int32_t icon, const char *text);   /* FUN_00497490 (thiscall, retn 0Ch) */
void scr_ask(gscr *s);                                                 /* FUN_00497770 (thiscall) */
void scr_shop(int32_t k);                                              /* FUN_00496fc0 (stdcall, retn 4) */
void scr_menu(void);                                                   /* FUN_00496fd0 */
