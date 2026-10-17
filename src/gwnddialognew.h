/* gwnddialognew.h — GoWndDialog creation (the message / choice window, rdialog.h): the constructor 0x49a7e0 (GoBase class 21
 * from the pool 0x559fc0, vtable .rdata 0x5339f8, 17 text objects 0x4df220, +0x160..+0x18DB zero), the message set-up
 * 0x49a2f0, a choice line 0x49a4a0, the layout 0x49a500 (each line's text object 0x4df590 and its measure 0x4df680: the
 * window's size, the lines' offsets) and the input switch 0x49a7b0. Its update: gwnddialog.c; its draw: rdialog.c. Retail
 * globals behind pointers; the unported callee one pointer per call site; tools/rhost binds both (rh_gplitem.inc). */
#pragma once
#include <stdint.h>
#include "gobj.h"
#include "rdialog.h"
#include "rtext.h"

typedef struct gwnddialognew_refs {       /* retail addresses in the comments (also the pacer's last_ms g_pacer 0x5e6514 and the
                                           * channels' fonts g_rs_channel_fonts 0x577790) */
    uint32_t *seq;                        /* 0x5a1da0 GoWndDialog's id sequence */
    const gobj_vt *vt;                    /* .rdata 0x5339f8 its vtable (0x426bf0, 0x49a9d0, 0x49b390) */
    const uint8_t *hires;                 /* 0x5676b1 the ini's [kernel] HighResoText: text objects sized for the backbuffer */
} gwnddialognew_refs;
extern gwnddialognew_refs g_gwnddialognew;

typedef struct gwnddialognew_calls {      /* the unported callee, one per retail call site (rhost: a retail call gate) */
    int32_t (*text_init)(rtext *t, HFONT font, uint32_t w, uint32_t h, uint8_t hires);   /* 0x49a597 → 0x4df590 (thiscall,
                                           * retn 10h: the texture (w × h, the backbuffer's share with hires; power-of-two
                                           * sides) and the DC; HRESULT; 0x49a500's body ((entry − 4) & ~7) − 0x570) */
} gwnddialognew_calls;
extern gwnddialognew_calls g_gwnddialognew_calls;

rtext *rt_init(rtext *t);                 /* FUN_004df220 (thiscall: a text object's constructor; EAX t) */
rdialog *dialog_new(void *o);             /* FUN_0049a7e0 (thiscall: GoWndDialog's constructor; EAX o) */
uint8_t dialog_setup(rdialog *w, const float *at, const char *s, uint8_t tick);   /* FUN_0049a2f0 (thiscall, retn 0Ch; AL tick
                                           * & 1) */
void dialog_add(rdialog *w, const char *s, uint32_t fn);   /* FUN_0049a4a0 (thiscall, retn 8; EAX unread) */
void dialog_layout(rdialog *w);           /* FUN_0049a500 (thiscall) */
void dialog_input(rdialog *w, uint8_t on);   /* FUN_0049a7b0 (thiscall, retn 4; AL unread) */
