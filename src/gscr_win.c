/* gscr_win.c — the event scripts' window handlers. See gscr_win.h. Every `new` is the pool's alloc + the constructor; retail's
 * catch (the pool's free 0x436470) cannot run: the constructor cannot throw here (as gxxnew.c's). */
#include "gscr_win.h"
#include <string.h>
#include "crt.h"
#include "gframe.h"
#include "gload.h"
#include "gscr_wnd.h"
#include "gwnddialognew.h"
#include "rwndtext.h"

#ifndef DE_GAME_YSF   /* Felghana: the two label searches */
/* PORT-DEBT(scrwin-calls, stub, 0x49a0f0): the message's set-up (0x49a0f0: its text substituted, the text object 0x4df590 and
 * the layout) and the shop window (0x446490) are not ported — the port's own build opens an empty window and no shop (the
 * script's busy lock 0x491020: gscr_wnd.c scr_lock) */
static void no_msg(rdialog *w, const float *at, int32_t icon, const char *s) {}
static void no_shop(int32_t k) {}
gscr_win_calls g_gscr_win_calls = { scr_lock, no_msg, scr_lock, no_shop, pause_toggle };

/* FUN_00496de0 (thiscall): the script's window — none: 0; a GoWndDialog (class 0x15) or a GoWndText (0x16) still fading in
 * (its fade below 1; fcomp: NaN too): 1, faded in: 0; another class: 1 (the class read twice, as retail's two virtual calls) */
uint8_t scr_wnd_opening(const gscr *s)
{
    const gobj *w = s->wnd;
    if (!w) return 0;
    if (gobj_cls(w) == 0x15) return !(((const rdialog *)(const void *)w)->fade >= 1.0f);
    if (gobj_cls(w) == 0x16) return !(((const rwndtext *)(const void *)w)->fade >= 1.0f);
    return 1;
}

#endif
/* (0x49a0a0 / YSF_004c1970, GoWndDialog's: the tail of 0x496f60) with a label in 0x5a1d50: the first choice (lines 1..) whose label it is
 * (_stricmp) selected */
void dialog_pick_label(rdialog *w)
{
    const char *label = g_gload.label;
    if (!label[0]) return;
    for (uint32_t i = 1; i < w->lines; i++)
        if (!crt_stricmp(label, w->line[i].label)) {
            w->sel = (int32_t)i;
            return;
        }
}

#ifndef DE_GAME_YSF
/* FUN_00496f60 (thiscall): the script's window a GoWndDialog: the choice by the label (its tail 0x49a0a0) — quirk: no check
 * for a missing window (retail faults on NULL) */
void scr_wnd_pick(gscr *s)
{
    if (gobj_cls(s->wnd) == 0x15) dialog_pick_label((rdialog *)(void *)s->wnd);
}

#endif
/* FUN_0049a360 / YSF_004c1e20 (thiscall): the first choice (lines 1..) whose label is `label` (strcmp) the cancel line */
void dialog_cancel_label(rdialog *w, const char *label)
{
    for (uint32_t i = 1; i < w->lines; i++)
        if (!strcmp(w->line[i].label, label)) {
            w->cancel = (int32_t)i;
            return;
        }
}

#ifndef DE_GAME_YSF
/* FUN_00496f90 (thiscall): the script's window a GoWndDialog: its cancel line by the label (0x49a360) — no check for a missing
 * window (as 0x496f60) */
void scr_wnd_cancel(gscr *s, const char *label)
{
    if (gobj_cls(s->wnd) == 0x15) dialog_cancel_label((rdialog *)(void *)s->wnd, label);
}

/* FUN_0049a950 (thiscall): the prompt — the message "\p" (.rdata 0x533a04) at (320, 176) (.rdata 0x52fe30 / 0x52ecf0), tick on
 * (0x49a2f0) */
void dialog_prompt(rdialog *w)
{
    const float at[2] = { 320.0f, 176.0f };
    dialog_setup(w, at, "\\p", 1);
}

/* the script's window let go (a GoWndDialog / GoWndText dismissed: +0x18A5 / +0x2B0), then a new GoWndDialog (the pool 0x559fc0's
 * slot, 0x49a7e0) its window — taking the busy counter 0 when it holds none */
static void wnd_new(gscr *s, void (*lock)(gscr *s, int32_t k))
{
    gobj *w = s->wnd;
    if (w) {
        if (gobj_cls(w) == 0x15) ((rdialog *)(void *)w)->dismiss = 1;
        else if (gobj_cls(s->wnd) == 0x16) ((rwndtext *)(void *)s->wnd)->dismiss = 1;
        s->wnd = 0;
    }
    if (s->wnd) return;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);         /* 0x435d20 */
    s->wnd = o ? (gobj *)(void *)dialog_new(o) : 0;
    if (s->lock == -1) lock(s, 0);
}

/* FUN_00497490 (thiscall): a message — a new window (wnd_new), +0x204 zero, its text at `at` with the icon (0x49a0f0) */
void scr_msg(gscr *s, const float *at, int32_t icon, const char *text)
{
    wnd_new(s, g_gscr_win_calls.msg_lock);
    s->wnd_wait = 0;
    g_gscr_win_calls.msg_set((rdialog *)(void *)s->wnd, at, icon, text);
}

/* FUN_00497770 (thiscall): the prompt — a new window (wnd_new), +0x204 zero, "\p" (0x49a950) */
void scr_ask(gscr *s)
{
    wnd_new(s, g_gscr_win_calls.ask_lock);
    s->wnd_wait = 0;
    dialog_prompt((rdialog *)(void *)s->wnd);
}

/* FUN_00496fc0 (stdcall): the shop window k (0x446490) */
void scr_shop(int32_t k) { g_gscr_win_calls.shop(k); }

/* FUN_00496fd0: the main menu toggled (0x446380(0)) */
void scr_menu(void) { g_gscr_win_calls.menu(0); }
#endif
