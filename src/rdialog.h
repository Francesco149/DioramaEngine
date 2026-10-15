/* rdialog.h — GoWndDialog's draw (the message / choice window: its update 0x49b390 queues 0x49a9f0 on layer 13
 * each frame, the record's argument the object, 0x49b8df). A 9-slice frame (image texture dialog0.dds, 4×4
 * vertices in VB 5, 18 triangles through IB 0) 32 px left / right, 48 above and 16 below the text area; an item
 * icon left of the text; the advance cue (0x49dde0, facewin0.dds) bottom-right while the reader may go on; one
 * text object per line (the first line's reveal; the others, choices, once it is complete), the unselected
 * choices dimmed; the cursor (menucursor.dds) behind the selected one. Retail layout; tools/rhost binds the
 * globals to retail's. The window's logic (0x49b390, 0x49a750 …) is not ported. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "rtext.h"
#include "rsprite.h"

#define RDIALOG_LINES 17

typedef struct rdialog_line {             /* 0x15C bytes */
    char str[0x104];                      /* +0x000 marked-up text (SJIS); empty: not drawn */
    float x, y;                           /* +0x104 offset from the text origin */
    uint8_t unk_10c[0x50];                /* a string the update copies to 0x5a1d50 when the line is picked */
} rdialog_line;

typedef struct rdialog {                  /* GoWndDialog (ctor 0x49a7e0; 0x160..0x18DC zeroed there) */
    uint8_t unk_000[0x160];               /* GoBase */
    rdialog_line line[RDIALOG_LINES];     /* +0x160 [0] the message, 1.. the choices */
    int32_t no_select;                    /* +0x187C 0: lines 1.. are choices (dimmed unless selected, the cursor) */
    uint8_t unk_1880[4];                  /* lines (the update wraps the selection in 1..n − 1) */
    float fade;                           /* +0x1884 0..1: the alpha (as the float-bits factor) */
    uint32_t reveal;                      /* +0x1888 the first line's reveal (rtextline.reveal) */
    uint8_t unk_188c[0xc];
    int32_t cue_t;                        /* +0x1898 the advance cue's frames (0: none) */
    uint8_t unk_189c[4];
    uint8_t revealed;                     /* +0x18A0 the first line complete: the choices drawn too */
    uint8_t input;                        /* +0x18A1 takes input: the cursor drawn */
    uint8_t unk_18a2[4];
    uint8_t focus;                        /* +0x18A6 0: dimmed (rgb 0x7F7F7F, choices 0x586868), no cue */
    uint8_t unk_18a7[4];
    uint8_t frameless;                    /* +0x18AB no frame drawn */
    uint8_t clear;                        /* +0x18AC the first line's layout clears the texture; the draw resets it
                                           * after the first line once revealed */
    uint8_t unk_18ad[3];
    float x, y;                           /* +0x18B0 the text area's centre x and top y (+0.5) */
    float w, h;                           /* +0x18B8 its size */
    float cursor_w;                       /* +0x18C0 */
    int32_t icon;                         /* +0x18C4 item icon (0x578940) left of the text: −1 none (no cue either),
                                           * 255 its room only */
    uint8_t unk_18c8[4];
    int32_t sel;                          /* +0x18CC the selected line */
    uint8_t unk_18d0[0xc];
    rtext text[RDIALOG_LINES];            /* +0x18DC one text object per line */
} rdialog;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rdialog_line) == 0x15c && __builtin_offsetof(rdialog_line, x) == 0x104, "rdialog_line");
_Static_assert(__builtin_offsetof(rdialog, line) == 0x160 && __builtin_offsetof(rdialog, no_select) == 0x187c, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, fade) == 0x1884 && __builtin_offsetof(rdialog, reveal) == 0x1888, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, cue_t) == 0x1898 && __builtin_offsetof(rdialog, revealed) == 0x18a0, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, input) == 0x18a1 && __builtin_offsetof(rdialog, focus) == 0x18a6, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, frameless) == 0x18ab && __builtin_offsetof(rdialog, clear) == 0x18ac, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, x) == 0x18b0 && __builtin_offsetof(rdialog, h) == 0x18bc, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, cursor_w) == 0x18c0 && __builtin_offsetof(rdialog, icon) == 0x18c4, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, sel) == 0x18cc && __builtin_offsetof(rdialog, text) == 0x18dc, "rdialog");
_Static_assert(sizeof(rdialog) == 0x2558, "rdialog");
#endif

/* image texture slots (g_imgtex, rfx.h; retail .data 0x578060 + 4 × slot) */
#define IMGTEX_FACEWIN 9                  /* 0x578084 data\image\facewin0.dds: the advance cue */
#define IMGTEX_DIALOG 10                  /* 0x578088 dialog0.dds: the frame */
#define IMGTEX_CURSOR 12                  /* 0x578090 menucursor.dds */

extern rtlvert dialog_cue_tmpl0[4];       /* the port's transcription of it */
extern rtlvert *g_dialog_cue_tmpl;        /* retail .data 0x5687d0: the cue's strip (z, rhw, uv kept; only reader 0x49dde0) */
extern const uint16_t dialog_frame_idx[54];   /* .rdata 0x533a08: the frame's 18 triangles over the 4×4 grid */

void dialog_cue_draw(int32_t t, uint32_t color, float x, float y, uint8_t fit);   /* FUN_0049dde0 (also 0x49e040's) */
void dialog_draw(drawrec *r, rdialog *w);                                       /* FUN_0049a9f0 */
