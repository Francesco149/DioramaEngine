/* gscr_wnd.c — GoScript's lock and window methods, GoWndText's creation and text. See gscr_wnd.h. x87: each retail `fstp
 * dword` forced (xf32), the float copies retail moves through fld / fstp too (xf32); an unsigned → x87 conversion is retail's
 * fild + 2^32 (.rdata 0x52dd58) when negative. The class of a window is its +0x10 (every class's virtual slot 0, 0x426bf0).
 * Every `new` is the pool's alloc + the constructor; retail's catch (the pool's free 0x497180 / 0x436470) cannot run. */
#include "gscr_wnd.h"
#include "gdtor.h"
#include <stdio.h>
#include <string.h>
#include "gactnew.h"
#include "geffect.h"
#include "gframe.h"
#include "gscr_act.h"
#include "gsound.h"
#include "gwnddialognew.h"
#include "gwndtext.h"
#include "rsprite.h"
#include "rterror.h"
#include "strutil.h"
#ifdef DE_GAME_YSF
#include <stdlib.h>
#include "gres.h"
#include "ysf/scene.h"
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32f;                                 /* fadd dword .rdata 0x52dd58 */
    return v;
}
static inline uint8_t wnd_class(const gobj *w) { return ((const uint8_t *)w)[0x10]; }
enum { WND_DIALOG = 21, WND_TEXT = 22 };

#ifdef DE_GAME_YSF   /* Felghana: a choice's set-up and the escapes so far */
gscr_wnd_refs g_gscr_wnd;
#else
/* the port's own GoWndText vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x49ddc0
 * (gdtor.c wndtext_delete); the update 0x49e700 (gwndtext.c) */
static uint8_t vt_get10(gobj *o) { return gobj_get10(o); }
static gobj *vt_del_wndtext(gobj *o, int32_t f) { return wndtext_delete(o, f); }
static void vt_up_wndtext(gobj *o) { wndtext_update((rwndtext *)(void *)o); }
static const gobj_vt s_vt_wndtext = { vt_get10, vt_del_wndtext, vt_up_wndtext };
static char s_menu_page[0x50];
static uint32_t s_wt_seq;
static char s_name_full[32] = "Adol Christin", s_name_first[12] = "Adol", s_name_last[20] = "Christin", s_name_x4[4] = " ";
gscr_wnd_refs g_gscr_wnd = { s_menu_page, &s_wt_seq, &s_vt_wndtext, s_name_full, s_name_first, s_name_last,
                             s_name_x4 };

/* PORT-DEBT(dialog-new-calls, stub, 0x4df590): GoWndText's text object's texture and DC (0x4df590) are not created — the
 * port's own build reports success (as gwnddialognew.c's) */
static int32_t no_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires) { return 0; }
gscr_wnd_calls g_gscr_wnd_calls = { dialog_layout, dialog_layout, pause_toggle, no_text_init };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */

/* the either-lock flag (0x579cd4) from the two locks (0x5a1d38: gscr_flow.h g_gscr_flow) */
static inline void locks_note(void) { *g_gscr_flow.busy_on = (g_gscr_flow.busy[0] | g_gscr_flow.busy[1]) != 0; }

/* FUN_00491020 (thiscall, retn 4): the lock it holds let go (its count down when above 0, the flag 0x579cd4), then lock k
 * taken (its count up); the first holder of k stops the player (vel and move_v zero through fld / fstp temporaries, heading
 * its yaw); the flag again */
void scr_lock(gscr *s, int32_t k)
{
    int32_t *L = g_gscr_flow.busy;
    if (s->lock != -1) {
        if (L[s->lock] > 0) L[s->lock]--;
        locks_note();
        s->lock = -1;
    }
    s->lock = k;
    L[k] += 1;
    if (L[s->lock] == 1) {
        gplayer *p = *g_gactnew.player;
        if (p) {
            p->vel[0] = xf32(s_zero3[0]);
            p->vel[1] = xf32(s_zero3[1]);
            p->vel[2] = xf32(s_zero3[2]);
            p->move_v[0] = xf32(s_zero3[0]);
            p->move_v[1] = xf32(s_zero3[1]);
            p->move_v[2] = xf32(s_zero3[2]);
            p->heading = xf32(p->yaw);
        }
    }
    locks_note();
}

/* FUN_00496d90 (thiscall): its window let go — a dialog's or a text window's dismiss set — and dropped */
void wnd_drop(gscr *s)
{
    gobj *w = s->wnd;
    if (!w) return;
    if (wnd_class(w) == WND_DIALOG) ((rdialog *)(void *)w)->dismiss = 1;
    if (wnd_class(w) == WND_TEXT) ((rwndtext *)(void *)w)->dismiss = 1;
    s->wnd = 0;
}

/* FUN_00496eb0 (thiscall, retn 8): a dialog window (the window read unchecked) gets a choice (0x49a3d0) */
void wnd_choice(gscr *s, const char *text, const char *label)
{
    if (wnd_class(s->wnd) == WND_DIALOG) dialog_entry((rdialog *)(void *)s->wnd, text, label);
}

/* FUN_00496ee0 (thiscall, retn 4): a dialog window (read unchecked): its message text (when given), laid out (0x49a500),
 * centred — x 320, y (480 − h) / 2 (the doubles .rdata 0x52d038, 0x52dab8) — and taking input (0x49a7b0) */
void wnd_msg(gscr *s, const char *text)
{
    if (wnd_class(s->wnd) != WND_DIALOG) return;
    rdialog *w = (rdialog *)(void *)s->wnd;
    if (text) strcpy(w->line[0].str, text);
    g_gscr_wnd_calls.msg_layout(w);
    w->x = 320.0f;                                                    /* .rdata 0x52fe30 */
    w->y = xf32((480.0 - (long double)w->h) * 0.5);
    dialog_input(w, 1);
}

/* FUN_004973c0 (thiscall; AL): the script's wait on its window — none: an advance press (0x12000 in the current slot's
 * presses) plays sound 0 (0x4432a0, volume 0x400) and ends it; a dialog: armed once (0x49a7b0 on), its closing; a text
 * window: armed once (its wait), its end; another class: done */
uint8_t wnd_wait(gscr *s)
{
    gobj *w = s->wnd;
    if (!w) {
        if (!(g_gwndtext.in_slots[*g_gwndtext.in_idx].pressed & 0x12000u)) return 0;
        gs_play(0, 0x400);
        return 1;
    }
    if (wnd_class(w) == WND_DIALOG) {
        rdialog *d = (rdialog *)(void *)w;
        if (!s->wnd_wait) {
            s->wnd_wait = 1;
            dialog_input(d, 1);
        }
        return d->closing;
    }
    if (wnd_class(w) != WND_TEXT) return 1;
    rwndtext *t = (rwndtext *)(void *)w;
    if (!s->wnd_wait) {
        s->wnd_wait = 1;
        t->wait = 1;
    }
    return t->done;
}

/* the speaker's face for an actor kind (0x497190's switch): a few kinds map to their own faces, the rest kind − 86 (signed:
 * kinds below 86 give negative faces), above 59 none (−1) */
static int32_t face_of(int32_t kind)
{
    switch (kind) {
    case 72: return 3;
    case 73: return 12;
    case 74: return 59;
    case 82: case 163: return 2;
    case 83: return 13;
    case 76: return 10;
    case 77: return 9;
    case 78: return 11;
    case 162: return 84;
    }
    const int32_t f = kind - 86;
    return f > 59 ? -1 : f;
}

/* FUN_00497190 (thiscall, retn 10h): a text window line — a dialog window let go and dropped (a text window kept); without
 * a window the live GoWndText (0x55a02c's first), else a new one (0x49d800, its text object 0x49d700); no lock held: lock 0
 * (0x491020). Its wait disarmed. The speaker sid: an actor's kind, or sid itself as a kind (1..165; another: nothing more);
 * its name the kind's (+0x10 of its record) unless given. Face: none without a speaker or with expr −1, else the kind's,
 * expr given; the text ("" for none) set (0x49dbc0) */
void wnd_text(gscr *s, int32_t sid, int32_t expr, const char *name, const char *text)
{
    gobj *w0 = s->wnd;
    if (w0 && wnd_class(w0) != WND_TEXT && wnd_class(w0) == WND_DIALOG) {
        ((rdialog *)(void *)w0)->dismiss = 1;
        s->wnd = 0;
    }
    if (!s->wnd) {
        s->wnd = g_gobj.pool[GP_WNDTEXT].live[0];
        if (!s->wnd) {
            void *o = pool_alloc(&g_gobj.pool[GP_WNDTEXT], 0x540);
            rwndtext *t = o ? wndtext_new(o) : 0;
            s->wnd = (gobj *)(void *)t;
            wndtext_init(t);
        }
        if (s->lock == -1) scr_lock(s, 0);
    }
    rwndtext *w = (rwndtext *)(void *)s->wnd;
    s->wnd_wait = 0;
    int32_t kind = 0;
    const char *nm = name;
    if (sid) {
        const gplayer *a = actor_by_sid(sid);
        if (a) kind = a->kind;
        else {
            if ((uint32_t)(sid - 1) > 0xa4u) return;
            kind = sid;
        }
        if (!nm) nm = (const char *)(*g_gobj.actor_kinds + ((uint32_t)kind << 7) + 0x10);
    }
    const char *tx = text ? text : "";                               /* .rdata 0x52c549 */
    int32_t face = -1;
    if (!kind) w->expr = -1;
    else if (expr == -1) w->expr = expr;
    else {
        face = face_of(kind);
        w->expr = expr;
    }
    w->face = face;
    wndtext_set(w, tx, nm);
}

/* the string idx of the script's table (the image + the entry's offset + 4 × its length: dword offsets, then 4 × its +0x10
 * more); −1: NULL — gscr_flow.c xso_ptr's arithmetic (0x490a80), which retail inlines at its three sites here (0x497698,
 * 0x4976f2, 0x49771b: no call), so inlined here too */
static const char *scr_str(const gscr *s, const gmot_ent *e, uint32_t idx)
{
    if (idx == 0xffffffffu) return 0;
    const uint8_t *t = s->file->image + e->ofs + 4u * e->len;
    uint32_t o;
    memcpy(&o, t + 4u * idx, 4);
    return (const char *)(t + o + 4u * (uint32_t)e->unk_10);
}

/* FUN_00497590 (thiscall, retn 0Ch): a dialog window — the window let go (a dialog's or a text window's dismiss) and a new
 * GoWndDialog (0x559fc0's, 0x49a7e0); no lock held: lock 0. Its wait disarmed. The operands: x, y (unsigned ints to floats),
 * the message's string (−1 none) set up (0x49a2f0, the tick sound), then (n − 3) / 2 choices (text, label strings; 0x49a3d0);
 * laid out (0x49a500) */
void wnd_dialog(gscr *s, const uint32_t *ops, uint32_t n, const gmot_ent *e)
{
    gobj *w0 = s->wnd;
    if (w0) {
        if (wnd_class(w0) == WND_DIALOG) ((rdialog *)(void *)w0)->dismiss = 1;
        else if (wnd_class(w0) == WND_TEXT) ((rwndtext *)(void *)w0)->dismiss = 1;
        s->wnd = 0;
    }
    if (!s->wnd) {
        void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);
        s->wnd = o ? (gobj *)(void *)dialog_new(o) : 0;
        if (s->lock == -1) scr_lock(s, 0);
    }
    rdialog *d = (rdialog *)(void *)s->wnd;
    s->wnd_wait = 0;
    const float y = xf32(u2ld(ops[1]));
    const float x = xf32(u2ld(ops[0]));
    const float at[2] = { xf32(x), xf32(y) };
    dialog_setup(d, at, scr_str(s, e, ops[2]), 1);
    const uint32_t *p = ops + 3;
    for (uint32_t k = (n - 3) >> 1; k; k--, p += 2) {
        const char *label = scr_str(s, e, p[1]);
        const char *txt = scr_str(s, e, p[0]);
        dialog_entry(d, txt, label);
    }
    g_gscr_wnd_calls.dlg_layout(d);
}

/* FUN_00496fe0 (stdcall, retn 4): the menu's page (0x577d10) ← page; the menu opened (0x446380, 1) */
void menu_open(const char *page)
{
    strcpy(g_gscr_wnd.menu_page, page);
    g_gscr_wnd_calls.menu(1);
}

#endif
/* FUN_0049a3d0 / YSF_004c1e90 (thiscall, retn 8): below 17 lines: the next line's text (copied; its escapes 0x49d960, the substitutions
 * 0x447270 at most 0x100), no callback, its label (empty, or copied); one line more */
void dialog_entry(rdialog *w, const char *text, const char *label)
{
    if (w->lines >= RDIALOG_LINES) return;
    rdialog_line *l = &w->line[w->lines];
    strcpy(l->str, text);
#ifdef DE_GAME_YSF
    ystr_escapes(l->str, 0);
#else
    str_escapes(l->str);
#endif
    str_subst_apply(l->str, 0x100);
    l->fn = 0;
    l->label[0] = 0;
    if (label) strcpy(l->label, label);
    w->lines++;
}

/* FUN_0049d960 / YSF_004dee10 (cdecl; Felghana: with `sp`, a space after an LF unless the game is Japanese): s rewritten in place from a copy (alloca) by the game's lead bytes (a pair copied whole; a lead
 * byte last ends it — retail reads past the end): \r → CR, \n → LF, \t → a space, \a the first name, \c the last; \x / \f
 * then 4 the fourth name (0x5676f4), 3 the full name, 1 the first, 2 the last, 0 the first name's first character then a NUL
 * (the rest written after it); any other escape: its character alone. Then the trailing CR / LF / spaces cleared (never the
 * first byte). EAX where the trim stopped */
#ifdef DE_GAME_YSF
char *ystr_escapes(char *s, int32_t sp)
#else
char *str_escapes(char *s)
#endif
{
    const gscr_wnd_refs *R = &g_gscr_wnd;
    char c0[strlen(s) + 1];
    strcpy(c0, s);
    const char *p = c0;
    char *o = s;
    while (*p) {
        const char c = *p;
        if (str_sjis_lead((uint8_t)c)) {
            *o++ = c;
            if (!p[1]) {                                              /* retail copies the NUL and walks on */
                p++;
                *o = 0;
                break;
            }
            *o++ = p[1];
            p += 2;
            continue;
        }
        if (c != '\\') {
            *o++ = c;
            p++;
            continue;
        }
        const char d = *++p;
        if (d == 'r') *o++ = '\r';
#ifdef DE_GAME_YSF
        else if (d == 'n') {
            *o++ = '\n';
            if (*R->lang != 1 && sp) *o++ = ' ';
        }
#else
        else if (d == 'n') *o++ = '\n';
#endif
        else if (d == 't') *o++ = ' ';
        else if (d == 'x' || d == 'f') {
            const char *nm = 0;
            switch (p[1]) {
            case '4': nm = R->name_x4; break;
            case '3': nm = R->name_full; break;
            case '1': nm = R->name_first; break;
            case '2': nm = R->name_last; break;
            case '0':
                *o++ = R->name_first[0];
                if (str_sjis_lead((uint8_t)R->name_first[0])) *o++ = R->name_first[1];
                *o++ = 0;
                p += 2;
                continue;
            default:
                *o++ = d;
                p++;
                continue;
            }
            strcpy(o, nm);
            o += strlen(nm);
            p += 2;
            continue;
        } else if (d == 'a' || d == 'c') {
            const char *nm = d == 'a' ? R->name_first : R->name_last;
            strcpy(o, nm);
            o += strlen(nm);
            p++;
            continue;
        } else {
            *o++ = d;
        }
        p++;
    }
    *o = 0;
    char *e = o - 1;
    while (s < e && (*e == '\r' || *e == '\n' || *e == ' ')) *e-- = 0;
    return e;
}

/* FUN_0049d800 / YSF_004dd480: GoWndText's constructor — GoBase class 22, id (++0x5b8e84 & 0xFFFFFF) | 0x16000000; its vtable; its text
 * object constructed (0x4df220); +0x274..+0x53B and the face's textures (+0x21C, 0x58 bytes) zero; the face, the texture's
 * face and entry −1 */
rwndtext *wndtext_new(void *o)
{
    rwndtext *w = o;
    const uint32_t n = ++*g_gscr_wnd.wt_seq;
    gobase_init(o, 0x16, (n & 0xffffffu) | 0x16000000u);
    ((gobj *)o)->vt = g_gscr_wnd.wt_vt;
    rt_init(&w->text);
    memset((uint8_t *)o + 0x274, 0, 0x2c8);
    memset(w->tex, 0, 0x58);
    w->face_cur = -1;
    w->expr_cur = -1;
    w->face = -1;
    return w;
}

/* FUN_0049d700 / YSF_004dd6a0 (thiscall): its text object's texture, 512 × 112 in the channels' first font (0x577790), sized for the
 * backbuffer by HighResoText (0x4df590); a failure: RuntimeError (go_wndtext.cpp line 79, the code's text). EAX the HRESULT */
int32_t wndtext_init(rwndtext *w)
{
#ifdef DE_GAME_YSF
    const int32_t hr = rt_setup(&w->text, g_rs_channel_fonts[0], 0x200, 0x70, *g_gwnddialognew.hires);
#else
    const int32_t hr = g_gscr_wnd_calls.text_init(&w->text, g_rs_channel_fonts[0], 0x200, 0x70, *g_gwnddialognew.hires);
#endif
    if (hr < 0) {
        char msg[300];
        rt_format(msg, sizeof msg, hr, 0, 0);
#ifdef DE_GAME_YSF
        rt_throw(80, ".\\object\\go_wndtext.cpp", msg);
#else
        rt_throw(79, ".\\object\\go_wndtext.cpp", msg);              /* .rdata 0x533b48 */
#endif
    }
    return hr;
}

static const char s_wt_fmt[] = "<nocount><scale:.8><y:-4><color:0xfff0e0c0>%s<count>\n<y:8><scale:1.0><y:0><color:0xffffffff>";
                                          /* .rdata 0x533b78 */
#ifndef DE_GAME_YSF

/* FUN_0049dbc0 (thiscall, retn 8): a new line — the text's alpha 1, its flags and counts cleared, the next layout clears the
 * texture; a non-empty text in an open window (fade 1: fcomp, test ah, 44h) revealed from its first glyph (0x10000). The
 * string: the name's header (the name "" for none) then the text (with a name its leading <scale:…> tags moved over one by
 * one first — the same bytes either way); its escapes (0x49d960), the substitutions (0x447270, at most 0x280); no font: state
 * bit 0 cleared; its glyphs measured (0x4df680, gap 8), grew set. EAX the measure's */
uint32_t wndtext_set(rwndtext *w, const char *text, const char *name)
{
    w->text_alpha = 1.0f;
    w->released = 0;
    w->wait = 0;
    w->done = 0;
    w->shown = 0;
    w->fast = 0;
    w->reveal = 0;
    w->tick = 0;
    w->cue_t = 0;
    w->clear = 1;
    if (text[0] && w->fade == 1.0f) w->reveal = 0x10000;
    char *str = w->str;
    str[0] = 0;
    snprintf(str, sizeof w->str, s_wt_fmt, name ? name : "");
    if (name) {
        char *e = strchr(str, 0);
        const char *t = text;
        while (*t) {
            if (*t != '<' || str_prefix_nocase(t + 1, "scale:")) break;   /* .rdata 0x533b70 */
            const char *g = strchr(t, '>');
            if (!g) break;
            const size_t n = (size_t)(g - t) + 1;
            memcpy(e, t, n);
            e += n;
            t += n;
            *e = 0;
        }
        if (*t) strcat(e, t);
        else *e = 0;
    } else {
        strcat(str, text);
    }
    str_escapes(str);
    str_subst_apply(str, 0x280);
    if (!w->text.font) ((gobj *)(void *)w)->state &= ~1u;
    rtextline l;
    memset(&l, 0, sizeof l);
    l.str = str;
    l.gap = 8;
    const uint32_t r = rt_measure(&w->text, &l);
    w->glyphs = (int32_t)l.done;
    w->grew = 1;
    return r;
}
#endif
#ifdef DE_GAME_YSF

/* the number of a <voice:N> / <narration:N> tag at t (its digits from t + skip) said, once a line; 0: no '>' */
static int say_tag(rwndtext *w, const char *t, uint32_t skip)
{
    const char *g = strchr(t, '>');
    if (!g) return 0;
    char num[256] = { 0 }, name[64] = { 0 };   /* retail: 8 or 24 bytes, a byte short for a narration of 5 digits */
    const size_t n = (size_t)(g - t) - 7;     /* (for a narration too: four too many, atoi stops at the '>') */
    strncpy(num, t + skip, n < sizeof num ? n : sizeof num - 1);
    snprintf(name, sizeof name, "vo_%05d", atoi(num));
    yvoice_say(name, 0x400);
    w->voiced = 1;
    return 1;
}

/* YSF_004df090 (ECX text, EDX name, s0 the window): a new line, as Ys VI's 0x49dbc0. The text's leading tags: <scale:..> moved
 * over one by one, the first <voice:N> or <narration:N> said (vo_%05d) with the voices on and left in the text; the rest after
 * them. With a name the text goes in brackets (0x8175 / 0x8176) unless the game is Japanese (nothing but tags: the closing one alone). Without
 * one the leading tags are there twice: the whole text is appended to them. */
void ywndtext_set(const char *text, const char *name, rwndtext *w)
{
    w->text_alpha = 1.0f;
    w->released = 0;
    w->wait = 0;
    w->done = 0;
    w->shown = 0;
    w->fast = 0;
    w->reveal = 0;
    w->tick = 0;
    w->cue_t = 0;
    w->clear = 1;
    if (text[0] && w->fade == 1.0f) w->reveal = 0x10000;
    char *str = w->str;
    str[0] = 0;
    sprintf(str, s_wt_fmt, name ? name : "");
    char *e = strchr(str, 0);
    const char *t = text;
    int rest = 0;                                                      /* 1 a break at a plain character, 2 a tag without its '>' */
    if (!*t) *e = 0;
    while (*t) {
        if (*t != '<') { rest = 1; break; }
        if (!str_prefix_nocase(t + 1, "scale:")) {
            const char *g = strchr(t, '>');
            if (!g) { rest = 2; break; }
            const size_t n = (size_t)(g - t) + 1;
            memcpy(e, t, n);
            e += n;
            t += n;
            *e = 0;
            continue;
        }
        const int on = !w->voiced && *g_yscene.voice_vol && *g_yscene.voice_on;
        if (!str_prefix_nocase(t + 1, "voice:") && on) {
            if (!say_tag(w, t, 7)) { rest = 2; break; }
        } else if (!str_prefix_nocase(t + 1, "narration:") && on) {
            if (!say_tag(w, t, 11)) { rest = 2; break; }
        } else { rest = 1; break; }
    }
    if (name) {
        if (rest == 1 && *g_gscr_wnd.lang != 1) strcat(e, "\x81\x75");
        if (rest) strcat(e, t);
        ystr_escapes(str, 1);
        if (*g_gscr_wnd.lang != 1) strcat(str, "\x81\x76");
    } else {
        if (rest == 2) strcat(e, t);
        strcat(str, text);
        ystr_escapes(str, 0);
    }
    str_subst_apply(str, 0x280);
    if (!w->text.font) ((gobj *)(void *)w)->state &= ~1u;
    rtextline l;
    memset(&l, 0, sizeof l);
    l.str = str;
    l.gap = 8;
    rt_measure(&w->text, &l);
    w->glyphs = (int32_t)l.done;
    w->grew = 1;
}
#endif
