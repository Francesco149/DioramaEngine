/* rsprite.h — the 2D screen channels (retail's 172-byte channel objects; 35 callers: the HUD,
 * the menus, the title): a textured, coloured screen rectangle — or a line of text through the
 * glyph cache 0x573468 — drawn at once as a pre-transformed strip in vertex buffer 6.
 * Positions are in a virtual 640×480 screen: 0x4d9460 scales them to the backbuffer, or, for a
 * channel anchored to an edge or the centre (+0xA4 / +0xA8), the 4:3 fit 0x4d71e0 places them
 * (anchor 573: neither). The fit's modes: 0 stretch over the backbuffer, 1 the 4:3 area's
 * left / top, 2 its centre, 3 the right / bottom edge; `cover` fills the backbuffer instead of
 * fitting inside it. docs/findings/engine-quirks.md #16 (y-anchored quads on tall screens).
 *
 * The screen-scale globals keep retail's layout behind pointers (tools/rhost binds 0x569fd8 /
 * 0x5e2898); the fit reads the device block (rdevice.h: StretchAspect, the aspect factors, the
 * backbuffer size). The text path is still retail (g_rsprite_calls). */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rscreen {                  /* retail 0x569fd8, set by 0x4d9210 */
    float sx, sy;                         /* backbuffer / 640×480 */
    float isx, isy;                       /* 640×480 / backbuffer (0x4d9300) */
} rscreen;

typedef struct rtlvert {                  /* XYZRHW | DIFFUSE | SPECULAR | TEX1, 32 bytes */
    float x, y, z, rhw;
    uint32_t diffuse, specular;
    float u, v;
} rtlvert;

typedef struct rchannel {                 /* 0xAC bytes */
    float x, y, w, h;                     /* +0x00 the rectangle drawn (virtual pixels) */
    float x0, y0, w0, h0;                 /* +0x10 as set (0x424630) */
    uint8_t unk_20[8];
    uint32_t diffuse, specular;           /* +0x28 / +0x2C */
    uint8_t unk_30[0xc];
    uint8_t text;                         /* +0x3C draw the text line +0x68 instead */
    uint8_t unk_3d[0x13];
    float u0, v0, u1, v1;                 /* +0x50 (0x424860) */
    IDirect3DBaseTexture9 *tex;           /* +0x60 by index from the table 0x573388 (0x424880) */
    uint32_t mode;                        /* +0x64 render mode (rs_select; 0x4248b0) */
    uint8_t textobj[0x3c];                /* +0x68 the text line (0x4dfcd0 / 0x4e0720) */
    int32_t anchor_x, anchor_y;           /* +0xA4 / +0xA8 the fit modes (0x424630); 573: unscaled */
} rchannel;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rchannel, text) == 0x3c && __builtin_offsetof(rchannel, u0) == 0x50, "rchannel");
_Static_assert(__builtin_offsetof(rchannel, textobj) == 0x68 && sizeof(rchannel) == 0xac, "rchannel");
_Static_assert(sizeof(rtlvert) == 32, "rtlvert");
#endif

#define RCH_UNSCALED 573

extern rscreen *g_rscreen;
extern uint8_t *g_rscreen_on;             /* retail 0x5e2898: the backbuffer is not 640×480 */

/* Retail functions the channel still reaches, one pointer per RETAIL CALL SITE (tools/rhost: retail
 * call gates, rflush.h). The port's defaults: PORT-DEBT stubs. */
typedef struct rsprite_calls {
    void (*glyphs)(void *textobj);                                   /* 0x4258ba → 0x4dfcd0 (thiscall, 0x573468) */
    uint32_t (*text)(const float pos[2], void *textobj, const float scale[2], uint32_t color,
                     uint32_t shadow, int32_t anchor_x, int32_t anchor_y);    /* 0x42590f → 0x4e0720 (thiscall, 0x573468) */
} rsprite_calls;
extern rsprite_calls g_rsprite_calls;

void rs_screen_scale(int32_t n, float *xy, int32_t stride);          /* FUN_004d9460 */
double rs_aspect_x(uint8_t wide);                                    /* FUN_004d7110 */
double rs_aspect_y(uint8_t wide);                                    /* FUN_004d7130 */
double rs_fit(double v, int32_t axis, int32_t mode, uint8_t cover);  /* FUN_004d71e0 (axis 0 x, 1 y; 2 / 3: by orientation) */
double rs_fit_x(double v, int32_t mode, uint8_t cover);              /* FUN_004d74d0 */
double rs_fit_y(double v, int32_t mode, uint8_t cover);              /* FUN_004d74f0 */
uint32_t rs_channel_draw(rchannel *c);                               /* FUN_00425500 (thiscall) */
