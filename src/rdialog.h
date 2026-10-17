/* rdialog.h — GoWndDialog's draw (the message / choice window: its update 0x49b390 queues 0x49a9f0 on layer 13
 * each frame, the record's argument the object, 0x49b8df). A 9-slice frame (image texture dialog0.dds, 4×4
 * vertices in VB 5, 18 triangles through IB 0) 32 px left / right, 48 above and 16 below the text area; an item
 * icon left of the text; the advance cue (0x49dde0, facewin0.dds) bottom-right while the reader may go on; one
 * text object per line (the first line's reveal; the others, choices, once it is complete), the unselected
 * choices dimmed; the cursor (menucursor.dds) behind the selected one. Retail layout; tools/rhost binds the
 * globals to retail's. Its update: gwnddialog.c; its creation and set-ups: gwnddialognew.c; the pick (0x49a750) is not
 * ported. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "rtext.h"
#include "rsprite.h"

#define RDIALOG_LINES 17

typedef struct rdialog_line {             /* 0x15C bytes */
    char str[0x100];                      /* +0x000 marked-up text (SJIS); empty: not drawn */
    uint32_t fn;                          /* +0x100 the pick's callback (0x49a750 calls it; 0: none) */
    float x, y;                           /* +0x104 offset from the text origin */
    char label[0x50];                     /* +0x10C a script label: picked, the update copies it (non-empty) to 0x5a1d50,
                                           * the pick runs it (0x43e070) */
} rdialog_line;

typedef struct rdialog {                  /* GoWndDialog (ctor 0x49a7e0; 0x160..0x18DC zeroed there) */
    uint8_t unk_000[0x160];               /* GoBase */
    rdialog_line line[RDIALOG_LINES];     /* +0x160 [0] the message, 1.. the choices */
    int32_t no_select;                    /* +0x187C 0: lines 1.. are choices (dimmed unless selected, the cursor) */
    uint32_t lines;                       /* +0x1880 the lines (the update wraps the selection in 1..lines − 1) */
    float fade;                           /* +0x1884 0..1: the alpha (as the float-bits factor); ± 0.075 a whole sub-step */
    uint32_t reveal;                      /* +0x1888 the first line's reveal (rtextline.reveal) */
    int32_t glyphs;                       /* +0x188C the first line's glyphs << 16 (0x7FFF0000: empty): the reveal's end */
    uint32_t t_open;                      /* +0x1890 the pacer's last_ms when it last took input (0x49a7b0): the game
                                           * update's order */
    int32_t order;                        /* +0x1894 its record's key0 (1 − it) & 0xFFFFFF | 0x03000000 (no writer found:
                                           * 0 from the ctor) */
    int32_t cue_t;                        /* +0x1898 the advance cue's frames (0: none) */
    int32_t tick;                         /* +0x189C the reveal's sub-steps since its last tick sound */
    uint8_t revealed;                     /* +0x18A0 the first line complete: the choices drawn too */
    uint8_t input;                        /* +0x18A1 takes input: the cursor drawn (0x49a7b0 sets it, t_open) */
    uint8_t pausable;                     /* +0x18A2 frozen while the update is (0x577d07; no writer found) */
    uint8_t grew;                         /* +0x18A3 the revealed glyphs' count changed (the setters set it too) */
    uint8_t fast;                         /* +0x18A4 the reveal at 3 glyphs a sub-step (else 7/16) */
    uint8_t dismiss;                      /* +0x18A5 the script let it go: revealed fast, closed once shown */
    uint8_t focus;                        /* +0x18A6 0: dimmed (rgb 0x7F7F7F, choices 0x586868), no cue; the game update
                                           * sets it on the first dialog in its order, clears it on the others */
    uint8_t hover;                        /* +0x18A7 the mouse picked the selection (button 0x10000 confirms it); no_select:
                                           * always */
    uint8_t released;                     /* +0x18A8 the confirm keys (0x12000, 0x16000 with a cancel line) seen up while
                                           * taking input */
    uint8_t closing;                      /* +0x18A9 picked / cancelled / dismissed: it fades out and dies (the script's
                                           * wait 0x496d40 reads it) */
    uint8_t tick_se;                      /* +0x18AA the reveal's tick sound (the setter's flag, 0x49a34a) */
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
    uint8_t unk_18d0[4];
    int32_t cancel;                       /* +0x18D4 the line button 0x4000 picks (−1: none) */
    uint8_t took;                         /* +0x18D8 it took input at the previous whole sub-step */
    uint8_t unk_18d9[3];
    rtext text[RDIALOG_LINES];            /* +0x18DC one text object per line */
} rdialog;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rdialog_line) == 0x15c && __builtin_offsetof(rdialog_line, x) == 0x104, "rdialog_line");
_Static_assert(__builtin_offsetof(rdialog_line, fn) == 0x100 && __builtin_offsetof(rdialog_line, label) == 0x10c, "rdialog_line");
_Static_assert(__builtin_offsetof(rdialog, line) == 0x160 && __builtin_offsetof(rdialog, no_select) == 0x187c, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, fade) == 0x1884 && __builtin_offsetof(rdialog, reveal) == 0x1888, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, cue_t) == 0x1898 && __builtin_offsetof(rdialog, revealed) == 0x18a0, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, input) == 0x18a1 && __builtin_offsetof(rdialog, focus) == 0x18a6, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, frameless) == 0x18ab && __builtin_offsetof(rdialog, clear) == 0x18ac, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, x) == 0x18b0 && __builtin_offsetof(rdialog, h) == 0x18bc, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, cursor_w) == 0x18c0 && __builtin_offsetof(rdialog, icon) == 0x18c4, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, sel) == 0x18cc && __builtin_offsetof(rdialog, text) == 0x18dc, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, lines) == 0x1880 && __builtin_offsetof(rdialog, glyphs) == 0x188c, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, t_open) == 0x1890 && __builtin_offsetof(rdialog, order) == 0x1894, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, tick) == 0x189c && __builtin_offsetof(rdialog, pausable) == 0x18a2, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, grew) == 0x18a3 && __builtin_offsetof(rdialog, dismiss) == 0x18a5, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, hover) == 0x18a7 && __builtin_offsetof(rdialog, closing) == 0x18a9, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, tick_se) == 0x18aa && __builtin_offsetof(rdialog, cancel) == 0x18d4, "rdialog");
_Static_assert(__builtin_offsetof(rdialog, took) == 0x18d8, "rdialog");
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
