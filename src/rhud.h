/* rhud.h — the field HUD: its render task 0x437d30 draws the HUD's quads (0x4444e0: the HP and Exp bars,
 * the sword ring, the gold and Emel counters; 0x444c10: a second object's gauge) through the shared quad
 * index buffer, then the overlay (0x4450b0: the sword frame and the active item's icon with its count
 * bottom-right, the HP numbers, the time-attack timers) and a third object's bar (0x444d60, with its
 * numbers). Its globals are retail's (tools/rhost binds them). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "d3dbuf.h"
#include "rfont.h"
#include "rtext.h"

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
    IDirect3DBaseTexture9 **tex_quads;    /* 0x578124: the HUD task's quads */
    IDirect3DBaseTexture9 **tex_bar;      /* 0x578128: the third object's bar */
    struct rhud *objs;                    /* 0x567700: three HUD objects, 0x44 apart */
    struct rhud_dyn *dyn;                 /* 0x567628 */
    const int32_t *charged;               /* 0x57a0d8: by worn sword; 1 picks render mode 0xC1 and pulses the gauge */
    int32_t *pulse;                       /* 0x57a128: the pulse's counter (Felghana: three) */
    int32_t *ring;                        /* 0x57a12c: three ring angles (0: not shown) */
    float *ring_rot;                      /* 0x57a138: the ring's rotation */
    const float *exp_base;                /* 0x57a11c: the Exp the level started at */
    const uint8_t *lift;                  /* 0x578c10: 1 moves the counters down 48 */
    struct gplayer *const *player;        /* 0x578a80 (its sword switch's direction turns the ring) */
} rhud_refs;
extern rhud_refs g_hud;

typedef struct rhud {                     /* 0x44 bytes: a HUD object (thiscall) */
    uint32_t kind;                        /* +0x00 0: the main one (its update also turns the sword ring) */
    int32_t on;                           /* +0x04 its owner's id (0: off; the same owner keeps the trail) */
    uint32_t flags;                       /* +0x08 bit 2: show the HP numbers */
    uint32_t unk_c;                       /* +0x0C (0x444270 clears it) */
    uint8_t unk_10[8];
    float unk_18;                         /* +0x18 (− 2, / max_hp → unk_3c) */
    uint8_t unk_1c[4];
    uint32_t color_lo, color_hi;          /* +0x20 / +0x24 the bar's colour at 0 / at max_hp (0x444190) */
    uint8_t unk_28[4];
    float rate;                           /* +0x2C the trail's step: × max_hp per update */
    float hp;                             /* +0x30 */
    float hp_trail;                       /* +0x34 the bar's trailing value (its own quad while it differs) */
    float max_hp;                         /* +0x38 */
    float unk_3c;                         /* +0x3C */
    uint32_t color;                       /* +0x40 */
} rhud;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rhud) == 0x44 && __builtin_offsetof(rhud, rate) == 0x2c && __builtin_offsetof(rhud, color) == 0x40, "rhud");
#endif

typedef struct rhud_dyn {                 /* retail .data 0x567628: quads the HUD rewrites as it builds them */
    float emel_uv[4];                     /* 0x567628 an Emel digit's (u written) */
    float gold_uv[4];                     /* 0x567638 a gold digit's (u written) */
    float ring_rect[4];                   /* 0x567648 (x, y written) */
    float ring_uv[3][4];                  /* 0x567658 (v written) */
    float gauge_rect[4];                  /* 0x567688 (y, h written) */
    float gauge_uv[4];                    /* 0x567698 (v, dv written) */
} rhud_dyn;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rhud) == 0x44 && __builtin_offsetof(rhud, hp) == 0x30, "rhud");
_Static_assert(sizeof(rhud_dyn) == 0x80, "rhud_dyn");
#endif

/* .rdata, transcribed (tools/rhost checks them = retail) */
extern const float hud_quad_tab[36];      /* 0x5309d8: four (rect, uv) pairs, drawn last to first; then the gauge's u by sword */
extern const float hud_sword_tab[20];     /* 0x530920: the sword icon's rect, then its uv by sword (0..3) */
extern const float hud_gold_uv[4];        /* 0x530908 */
extern const float hud_emel_uv[4];        /* 0x5308d0 */
extern const float hud_bar_uv[4];         /* 0x530aa0 */

void hud_text(const char *s, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, float *size,
              float scale);                                                       /* FUN_00444040 */
float hud_time(uint32_t t, float x, float y, float scale, int32_t frames);        /* FUN_00444090 (st0: x) */
void hud_draw(rhud *h, d3dvbuf *vb);                                              /* FUN_004450b0 (thiscall) */
void hud_quads(rhud *h, rtlvert1 *out, int32_t *n);                               /* FUN_004444e0 (thiscall) */
void hud_gauge(rhud *h, rtlvert1 *out, int32_t *n);                               /* FUN_00444c10 (thiscall) */
void hud_bar(rhud *h);                                                            /* FUN_00444d60 (thiscall) */
void hud_task(void *rec, uint32_t arg);                                           /* FUN_00437d30 (the HUD's render task) */
void fps_draw(void *rec, uint32_t arg);                                           /* FUN_00437440 (ShowFPS's record) */
void hud_color(rhud *h);                                                          /* FUN_00444190 (thiscall) */
void hud_update(rhud *h);                                                         /* FUN_004442c0 (thiscall) */
void hud_set(rhud *h, int32_t owner, uint32_t flags, float hp, float max_hp);    /* FUN_00444270 (thiscall) */
typedef struct rhud_gauge_refs {          /* the sword gauge's inputs (the HUD's second object, objs[1]) */
    const float *charge;                  /* 0x57a0c8 [4] by sword */
    const int16_t *const *charge_tab;     /* .data 0x567a70 [4] → .rdata 0x5310f4: the charge's levels by sword … */
    const int16_t *charge_n;              /* .rdata 0x531104 [4] … their counts (the last + 1: the gauge's max) */
} rhud_gauge_refs;
extern rhud_gauge_refs g_hud_gauge;
extern const int16_t hud_charge_tab[4][2], hud_charge_n[4];        /* the port's copies (checked = retail at rhost startup) */
void hud_gauge_set(void);                                          /* FUN_0044ea80: objs[1] ← the worn sword's charge */

typedef struct rbanner {                  /* a screen banner (its update 0x4b7d00 counts `count` down from 150 and queues
                                             the draw on layer 13) */
    uint8_t unk_000[0x160];
    uint32_t count;                       /* +0x160 150 → 0: fading in over 150..105, out over 45..0 */
    uint8_t unk_164[4];
    uint32_t alt;                         /* +0x168 non-zero: at (63.5, 111.5) and x fitted centred */
#ifndef DE_GAME_YSF
    uint32_t blend2;                      /* +0x16c non-zero: render mode 0x4042 (else 0x40C1) */
#endif
    IDirect3DBaseTexture9 *tex;           /* +0x170 */
} rbanner;
#ifdef DE_GAME_YSF
#define RBANNER_TEX 0x16c
#else
#define RBANNER_TEX 0x170
#endif
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rbanner, count) == 0x160 && __builtin_offsetof(rbanner, tex) == RBANNER_TEX, "rbanner");
#endif
void banner_draw(void *rec, rbanner *b);                                          /* FUN_004b7780 (a draw callback) */
