/* rwndtext.h — GoWndText's draw (the talk window: a 640×140 band along the screen's bottom (facewin0.dds), the
 * speaker's face left of the text (a frame of the sprite-animation archive 154 + face, decoded into the window's own
 * texture when the face or its entry changes), the advance cue bottom-right while no GoWndDialog is up, the text
 * (one text object) at (51.5, 355.5), or (163.5, 355.5) beside a face). Its update 0x49e700 queues 0x49e040 as a
 * draw callback, the record's argument the object. Retail layout; tools/rhost binds the globals to retail's. The
 * window's logic is not ported. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "rtext.h"
#include "rani.h"

typedef struct rwndtext {                 /* GoWndText (ctor 0x49d800: tex zeroed, 0x274..0x53C zeroed, face_cur, frame_cur
                                           * and face −1; pool 0x55a02c) */
    uint8_t unk_000[0x160];               /* GoBase */
    rtext text;                           /* +0x160 */
    anitex tex[2];                        /* +0x21C the face; [1] created for paired archives (flags bit 0), not uploaded here */
    uint8_t unk_274[0x10];
    float fade;                           /* +0x284 0..1: the alpha (as the float-bits factor) */
    float text_alpha;                     /* +0x288 the text's alpha, × the window's */
    uint32_t reveal;                      /* +0x28C the text's reveal (rtextline.reveal; 0: no text) */
    uint8_t unk_290[4];
    int32_t face;                         /* +0x294 the face: archive 154 + face (−1: none) */
    int32_t expr;                         /* +0x298 its entry (−1: the quad drawn without an upload, the text not moved) */
    int32_t face_cur, expr_cur;           /* +0x29C what the texture holds */
    int32_t cue_t;                        /* +0x2A4 the advance cue's frames (0: none) */
    uint8_t unk_2a8[0xc];
    uint8_t clear;                        /* +0x2B4 the next layout clears the text's texture (reset after it) */
    uint8_t unk_2b5;
    char str[0x286];                      /* +0x2B6 the marked-up text (SJIS), to the object's end */
} rwndtext;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rwndtext, tex) == 0x21c && __builtin_offsetof(rwndtext, fade) == 0x284, "rwndtext");
_Static_assert(__builtin_offsetof(rwndtext, reveal) == 0x28c && __builtin_offsetof(rwndtext, face) == 0x294, "rwndtext");
_Static_assert(__builtin_offsetof(rwndtext, cue_t) == 0x2a4 && __builtin_offsetof(rwndtext, clear) == 0x2b4, "rwndtext");
_Static_assert(__builtin_offsetof(rwndtext, str) == 0x2b6 && sizeof(rwndtext) == 0x53c, "rwndtext");
#endif

#define WNDTEXT_FACE_ANI 154              /* the faces' first archive (f200 …) */

extern const rtlvert1 wndtext_band_tmpl[8];  /* .data 0x5686f0: the band's strip (checked = retail at rhost startup) */
extern const rtlvert1 wndtext_face_tmpl[4];  /* .data 0x568680: the face's quad (ditto) */
extern uint32_t *g_dialog_count;          /* retail 0x559fcc: live GoWndDialog windows (pool 0x559fc0's count) */

void wndtext_draw(drawrec *r, rwndtext *w);   /* FUN_0049e040 (a draw callback) */
