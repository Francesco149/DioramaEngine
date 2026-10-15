/* rhud.h — the field HUD's overlay (0x4450b0, from the HUD task 0x437d30): the sword frame and the active
 * item's icon with its count bottom-right, the HP numbers, and the time-attack timers. Its globals are
 * retail's (tools/rhost binds them). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "d3dbuf.h"
#include "rfont.h"

typedef struct rhud_refs {                /* where the HUD's inputs live (retail addresses in the comments) */
    int32_t *hidden_a, *hidden_b;         /* 0x559ff0 / 0x55a014: either set hides the overlay */
    uint32_t *color;                      /* 0x578a78: the overlay's colour (its alpha fades it) */
    IDirect3DBaseTexture9 **tex;          /* 0x57812c: the sword frame's texture */
    IDirect3DBaseTexture9 **icons;        /* 0x578940: item icons by id */
    int32_t *ta_on, *ta_hold;             /* 0x579cf0 / 0x579d1c: time attack on, and not held (≤ 0) */
    uint8_t *ta_unset;                    /* 0x578c12: no time yet ("--:--:---") */
    uint32_t *ta_now, *ta_split;          /* 0x577cfc / 0x577cf8: the run's times (frames) */
    int32_t *ta_stage;                    /* 0x579cf8 */
    const uint32_t *ta_records;           /* 0x577a50: record times (ms), 54 per difficulty, 3 per stage */
    rbmfont *timer_font;                  /* 0x57cba8 */
} rhud_refs;
extern rhud_refs g_hud;

typedef struct rhud {                     /* the HUD object (thiscall) */
    uint8_t unk_0[8];
    uint8_t flags;                        /* +0x08 bit 2: show the HP numbers */
    uint8_t unk_9[0x27];
    float hp;                             /* +0x30 */
    uint32_t unk_34;
    float max_hp;                         /* +0x38 */
} rhud;

void hud_text(const char *s, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, float *size,
              float scale);                                                       /* FUN_00444040 */
float hud_time(uint32_t t, float x, float y, float scale, int32_t frames);        /* FUN_00444090 (st0: x) */
void hud_draw(rhud *h, d3dvbuf *vb);                                              /* FUN_004450b0 (thiscall) */
