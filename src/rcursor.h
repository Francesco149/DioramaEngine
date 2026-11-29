/* rcursor.h — the mouse cursor (retail object 0x578c18, updated once per game update by 0x4352c0 from 0x438230): the menu /
 * busy flags from the windows' pools, the mouse's position clamped and scaled (0x434d00), its move / idle / button timers,
 * the cursor's two fades (0x4c63e0), its angles (about the screen centre (320, 216), about the player's screen point, and
 * from the player's projection toward it), the stick's direction from it while button 0x1000 holds (0x4d3f00, into the
 * input slot: 0x434e50), then its draw record on layer 13 (0x435040: a 23-pixel quad of image texture 8, turned to the
 * player unless a menu is up). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "gframe.h"

struct gplayer;

typedef struct rcursor {                  /* retail 0x578c18, 0x9c bytes (its static constructor 0x434f80) */
    float scr[3];                         /* +0x00 the player's screen point (virtual 640×480; z): 0x452c10 */
    int32_t mouse;                        /* +0x0C the mouse steers: set by a move with a menu up or button 0x1000 held, cleared
                                           * by a still mouse with a direction (some 20 readers: the menus, 0x450ad0) */
    int32_t moved;                        /* +0x10 it moved over 1 pixel on an axis this update */
    int32_t shown;                        /* +0x14 the cursor fades in (idle 62 updates or the demo window: out) */
    int32_t aim;                          /* +0x18 the second fade in: button 0x1000 held, no menu, not busy (37 updates on) */
    int32_t menu;                         /* +0x1C a GoWndZzz / GoWndDialog / GoWndShop2 / GoWndMain2 is live */
    int32_t busy;                         /* +0x20 0x5a1d38 + 0x5a1d3c non-zero, or a GoWndText live */
    uint32_t color2;                      /* +0x24 the second fade's colour (0: none) */
    uint32_t color;                       /* +0x28 the cursor's (0: no draw) */
    float alpha2;                         /* +0x2C */
    float alpha;                          /* +0x30 */
    float angle;                          /* +0x34 about the screen centre; drawn: from the player's projection toward the
                                           * cursor (0x450ad0 / 0x452550 read it) */
    float angle_scr;                      /* +0x38 about scr (the draw turns the quad by it) */
    float spin;                           /* +0x3C + 0.1 a frame; the projection's angle overwrites it */
    uint32_t hold;                        /* +0x40 3 while button 0x1000 is held, then down to 0 (the stick follows the cursor) */
    uint32_t idle;                        /* +0x44 updates since a stick / button input (0: none yet) */
    uint32_t aim_t;                       /* +0x48 */
    float scale[2];                       /* +0x4C the configured back buffer / the client area (0x434e80) */
    float m[2];                           /* +0x54 the mouse (client pixels: the input slot's cursor), clamped */
    float b[2];                           /* +0x5C × scale */
    float rect[4];                        /* +0x64 floor(b) − 0.5; w, h 40 (rs_quad reads them; the draw rewrites the corners) */
    float clip[4];                        /* +0x74 x, y, w, h the mouse's limits (0x434f10; −48, −48, 736, 576 .rdata 0x52fd90) */
    float lo[2], hi[2];                   /* +0x84 / +0x8C clip / scale: x, x + w; y, y + h */
    int32_t last[2];                      /* +0x94 the input slot's cursor at the previous update */
} rcursor;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rcursor, mouse) == 0x0c && __builtin_offsetof(rcursor, color2) == 0x24 &&
               __builtin_offsetof(rcursor, angle) == 0x34 && __builtin_offsetof(rcursor, hold) == 0x40, "rcursor");
_Static_assert(__builtin_offsetof(rcursor, scale) == 0x4c && __builtin_offsetof(rcursor, rect) == 0x64 &&
               __builtin_offsetof(rcursor, lo) == 0x84 && __builtin_offsetof(rcursor, last) == 0x94 && sizeof(rcursor) == 0x9c,
               "rcursor");
#endif

typedef struct rcursor_refs {             /* where its inputs live (retail addresses in the comments) */
    const int32_t *in_idx;                /* 0x5db224 the current input slot … */
    ginput *in_slots;                     /* 0x5db228 [2] … (0x434e50 writes its stick) */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step: the mouse is read */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws (no record without it) */
    const int32_t *busy_a, *busy_b;       /* 0x5a1d38 / 0x5a1d3c (their sum non-zero: busy) */
    struct gplayer *const *player;        /* 0x578a80 */
    void (*cb_draw)(drawrec *r, uint32_t arg);   /* the record's callback: retail 0x435040 (cursor_draw) */
} rcursor_refs;
extern rcursor_refs g_rcursor;
extern rcursor rcursor_obj;               /* the port's own build's object (retail: 0x578c18) */

void cursor_update(rcursor *o);           /* FUN_004352c0 (thiscall) */
void cursor_place(rcursor *o);            /* FUN_00434d00 (thiscall) */
rcursor *cursor_ctor(rcursor *o);         /* the body at 0x434f80 (thiscall; the CRT initializer FUN_00529930 tail-jumps in) */
void cursor_stick(float angle, float mag, int32_t dir);   /* FUN_00434e50 (cdecl) */
uint8_t add_clamp01(float *v, float d);   /* FUN_004c63e0 (cdecl; AL) */
void cursor_draw(drawrec *r, rcursor *o); /* FUN_00435040 (a draw callback) */
long double cursor_fcos(float x);         /* FUN_00434be0 (stdcall; st0) */
long double cursor_fsin(float x);         /* FUN_00434bd0 (stdcall; st0) */
