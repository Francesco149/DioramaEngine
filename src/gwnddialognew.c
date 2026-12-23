/* gwnddialognew.c — GoWndDialog creation. See gwnddialognew.h. x87: each retail `fstp dword` forced (xf32); the set-up's
 * point copied through fld / fstp too; an unsigned → x87 conversion is retail's fild + 2^32 (.rdata 0x52dd58) when negative. */
#include "gwnddialognew.h"
#include "gdtor.h"
#include <stdio.h>
#include <string.h>
#include "geffect.h"
#include "gwnddialog.h"
#include "pacer.h"
#include "rsprite.h"
#include "rterror.h"

#ifdef DE_GAME_YSF
#include "gres.h"
gwnddialognew_refs g_gwnddialognew;
#else
/* the port's own GoWndDialog vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x49a9d0
 * (gdtor.c dialog_delete); the update 0x49b390 (gwnddialog.c) */
static uint8_t vt_get10(gobj *o) { return gobj_get10(o); }
static gobj *vt_del_dialog(gobj *o, int32_t f) { return dialog_delete(o, f); }
static void vt_up_dialog(gobj *o) { dialog_update((rdialog *)o); }
static const gobj_vt s_vt_dialog = { vt_get10, vt_del_dialog, vt_up_dialog };
static uint32_t s_seq;
static uint8_t s_hires = 1;               /* .data 0x5676b1's initial value (the ini may clear it) */
gwnddialognew_refs g_gwnddialognew = { &s_seq, &s_vt_dialog, &s_hires };

/* PORT-DEBT(dialog-new-calls, stub, 0x4df590): a text object's texture and DC (0x4df590: D3D CreateTexture, its clear
 * 0x4df2a0, CreateCompatibleDC) are not created — the port's own build reports success and measures without them */
static int32_t no_text_init(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires) { return 0; }
gwnddialognew_calls g_gwnddialognew_calls = { no_text_init };
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;                                 /* fadd dword .rdata 0x52dd58 */
    return v;
}

/* FUN_004df220 / YSF_0051d430: a text object's constructor — its texture, font, size, the bytes +0x20 / +0x21, the DC, its font, the
 * metrics, the space advances and the cached layout's size, key and string's first byte zero (the clip, `scaled` and the
 * cached count left as the memory had them) */
rtext *rt_init(rtext *t)
{
    t->tex = 0;
    t->font = 0;
    t->w = 0;
    t->h = 0;
    t->unk_20 = 0;
    t->cache_done = 0;
    t->cache_w = 0;
    t->cache_h = 0;
    t->cache_key = 0;
    t->cache_str[0] = 0;
    t->dc = 0;
    memset(&t->tm, 0, sizeof t->tm);
    t->space_full = 0;
    t->space_half = 0;
    t->font_sel = 0;
    return t;
}

/* FUN_0049a7e0 / YSF_004c19f0: GoWndDialog's constructor — GoBase class 21, id (++0x5a1da0 & 0xFFFFFF) | 0x15000000; its vtable; the 17 text
 * objects constructed (0x4fb1ed: the CRT's vector constructor, its unwind 0x424ae0 unreachable); +0x160..+0x18DB zero; the
 * size 192 × 64 (.rdata 0x52d5f4 / 0x52d668), no icon (−1), one line, line 1 selected, no cancel line (−1) */
rdialog *dialog_new(void *o)
{
    rdialog *w = o;
    const uint32_t n = ++*g_gwnddialognew.seq;
    gobase_init(o, 0x15, (n & 0xffffffu) | 0x15000000u);
    ((gobj *)o)->vt = g_gwnddialognew.vt;
    for (int i = 0; i < RDIALOG_LINES; i++) rt_init(&w->text[i]);
    memset((uint8_t *)o + 0x160, 0, 0x177c);
    w->w = 192.0f;
    w->h = 64.0f;
    w->icon = -1;
    w->lines = 1;
    w->sel = 1;
    w->cancel = -1;
    return w;
}

/* FUN_0049a2f0 / YSF_004c1db0: the message — choices off (no_select 0), the first line's text (empty for NULL), one line, the text area at
 * `at` (two floats), no icon, the reveal's tick sound by `tick` bit 0, the first layout clearing the texture */
uint8_t dialog_setup(rdialog *w, const float *at, const char *s, uint8_t tick)
{
    w->no_select = 0;
    w->line[0].str[0] = 0;
    if (s) {
        char *d = w->line[0].str;
        while ((*d++ = *s++)) {}
    }
    w->lines = 1;
    w->x = xf32(at[0]);
    w->y = xf32(at[1]);
    w->icon = -1;
    w->tick_se = tick & 1u;
    w->clear = 1;
    return tick & 1u;
}

/* FUN_0049a4a0 / YSF_004c1f60: a line (below 17 lines; else nothing): its text, its pick's callback `fn` (a retail address: the pick
 * 0x49a750 calls it), no label */
void dialog_add(rdialog *w, const char *s, uint32_t fn)
{
    if (w->lines >= RDIALOG_LINES) return;
    char *d = w->line[w->lines].str;
    while ((*d++ = *s++)) {}
    w->line[w->lines].fn = fn;
    w->line[w->lines].label[0] = 0;
    w->lines++;
}

/* FUN_0049a500 / YSF_004c1fc0: the layout — h and the cursor's width 0; each line (unsigned count): its text object (0x4df590: font
 * 0x577790 [0], 256 × 28, HighResoText; failed: RuntimeError, go_wnddialog.cpp:204, the status's text) measured (0x4df680:
 * gap 8, no font table; retail leaves the line's other fields uninitialized — the measure reads none): the first line's
 * glyphs → glyphs, grew 1; the others' heights + 4 summed into h (int → float, each a float); x = the width (a float), the
 * cursor's width its maximum (ordered: NaN kept). An empty first line: glyphs 0x7FFF0000. Then w = cursor_w + 32, h + 8
 * (qwords 0x52d030 / 0x52dad0), each line's x × −0.5 (qword 0x532860), y −28 (.rdata 0x5339f0) for the first, 4 + 24 (k − 1)
 * for line k (unsigned) */
void dialog_layout(rdialog *w)
{
    w->h = 0.0f;
    w->cursor_w = 0.0f;
    rtextline l;
    memset(&l, 0, sizeof l);
    l.gap = 8;
    for (uint32_t i = 0; i < w->lines; i++) {
        rtext *t = &w->text[i];
#ifdef DE_GAME_YSF
        const int32_t hr = rt_setup(t, g_rs_channel_fonts[0], 0x100, 0x1c, *g_gwnddialognew.hires);
#else
        const int32_t hr = g_gwnddialognew_calls.text_init(t, g_rs_channel_fonts[0], 0x100, 0x1c, *g_gwnddialognew.hires);
#endif
        if (hr < 0) {
            char msg[300];
            rt_format(msg, sizeof msg, hr, 0, 0);                      /* 0x4c3f70: the code alone */
            rt_throw(204, ".\\object\\go_wnddialog.cpp", msg);
        }
        l.str = w->line[i].str;
        rt_measure(t, &l);
        if (i == 0) {
            w->glyphs = (int32_t)l.done;
            w->grew = 1;
        } else {
            w->h = xf32((long double)(int32_t)((uint32_t)l.vh + 4u) + w->h);
        }
        const float x = xf32((long double)l.vw);
        w->line[i].x = x;
        if (w->cursor_w < x) w->cursor_w = x;                           /* fcomp; test ah,5 jp */
    }
    if (!w->line[0].str[0]) w->glyphs = 0x7fff0000;
    w->w = xf32((long double)w->cursor_w + 32.0L);
    w->h = xf32((long double)w->h + 8.0L);
    w->line[0].x = xf32((long double)w->line[0].x * -0.5L);
    w->line[0].y = -28.0f;
    uint32_t k = 4;
    for (uint32_t j = 1; j < w->lines; j++, k += 24u) {
        w->line[j].x = xf32((long double)w->line[j].x * -0.5L);
        w->line[j].y = xf32(u2ld(k));
    }
}

/* FUN_0049a7b0 / YSF_004c19d0 (Felghana: only on): input on / off; switched on, t_open = the pacer's last_ms (0x5e6514) */
void dialog_input(rdialog *w, uint8_t on)
{
    if (w->input == on) return;
    w->input = on;
    if (on) w->t_open = g_pacer->last_ms;
}
