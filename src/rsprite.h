/* rsprite.h — the 2D screen channels (retail's 172-byte channel objects; 35 callers: the HUD,
 * the menus, the title): a textured, coloured screen rectangle — or a line of text through the
 * text object 0x573468 (rtext.h) — drawn at once as a pre-transformed strip in vertex buffer 6.
 * Positions are in a virtual 640×480 screen: 0x4d9460 scales them to the backbuffer, or, for a
 * channel anchored to an edge or the centre (+0xA4 / +0xA8), the 4:3 fit 0x4d71e0 places them
 * (anchor 573: neither). The fit's modes: 0 stretch over the backbuffer, 1 the 4:3 area's
 * left / top, 2 its centre, 3 the right / bottom edge; `cover` fills the backbuffer instead of
 * fitting inside it. docs/findings/engine-quirks.md #16 (y-anchored quads on tall screens).
 *
 * The screen-scale globals keep retail's layout behind pointers (tools/rhost binds 0x569fd8 /
 * 0x5e2898); the fit reads the device block (rdevice.h: StretchAspect, the aspect factors, the
 * backbuffer size). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "rtext.h"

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
    uint32_t diffuse_to, specular_to;     /* +0x30 / +0x34 fade targets (the channel update moves toward them) */
    float fade;                           /* +0x38 fade speed */
    uint8_t text;                         /* +0x3C draw the text line +0x68 instead (g_rtext_channel) */
    uint8_t unk_3d[0x13];
    float u0, v0, u1, v1;                 /* +0x50 (0x424860) */
    IDirect3DBaseTexture9 *tex;           /* +0x60 by index from the table 0x573388 (0x424880) */
    uint32_t mode;                        /* +0x64 render mode (rs_select; 0x4248b0) */
    rtextline line;                       /* +0x68 the text line (0x4dfcd0 / 0x4e0720) */
    int32_t anchor_x, anchor_y;           /* +0xA4 / +0xA8 the fit modes (0x424630); 573: unscaled */
} rchannel;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rchannel, text) == 0x3c && __builtin_offsetof(rchannel, u0) == 0x50, "rchannel");
_Static_assert(__builtin_offsetof(rchannel, line) == 0x68 && sizeof(rchannel) == 0xac, "rchannel");
_Static_assert(sizeof(rtlvert) == 32, "rtlvert");
#endif

#define RCH_UNSCALED 573

extern rscreen *g_rscreen;
extern uint8_t *g_rscreen_on;             /* retail 0x5e2898: the backbuffer is not 640×480 */

void rs_screen_scale(int32_t n, float *xy, int32_t stride);          /* FUN_004d9460 */
double rs_aspect_x(uint8_t wide);                                    /* FUN_004d7110 */
double rs_aspect_y(uint8_t wide);                                    /* FUN_004d7130 */
double rs_fit(double v, int32_t axis, int32_t mode, uint8_t cover);  /* FUN_004d71e0 (axis 0 x, 1 y; 2 / 3: by orientation) */
double rs_fit_x(double v, int32_t mode, uint8_t cover);              /* FUN_004d74d0 */
double rs_fit_y(double v, int32_t mode, uint8_t cover);              /* FUN_004d74f0 */
double rs_fit_wide(double v, int32_t axis, int32_t mode, uint8_t cover);   /* FUN_004d7570: the 2:1 area */
double rs_fit_wide_y(double v, int32_t mode, uint8_t cover);         /* FUN_004d7850 */
uint32_t rs_channel_draw(rchannel *c);                               /* FUN_00425500 (thiscall) */
uint32_t rs_channel_colors(rchannel *c, uint32_t diffuse, uint32_t specular);              /* FUN_004247c0 (thiscall) */
uint32_t rs_channel_fade(rchannel *c, uint32_t diffuse, uint32_t specular, float speed);   /* FUN_004247e0 (thiscall) */
extern const float g_u8f[256];            /* retail 0x5373d0: a byte as a unit float, 6-decimal literals */
uint32_t rs_color_mul(uint32_t a, uint32_t b);                       /* FUN_00416da0 */
int32_t rs_channel_rect(rchannel *c, float x, float y, float w, float h, int32_t anchor_x, int32_t anchor_y);   /* FUN_00424630 (thiscall) */
void rs_channel_target(rchannel *c, float x, float y, float f20, float w, float h, float f24, int32_t anchor_x, int32_t anchor_y);   /* FUN_00424670 (thiscall) */
void rs_channel_offset(rchannel *c, float dx, float dy, float dw, float dh);                   /* FUN_004246e0 (thiscall) */
void rs_channel_retarget(rchannel *c, float dx, float dy, float f20, float dw, float dh, float f24);   /* FUN_00424740 (thiscall) */
void rs_channel_blink(rchannel *c, uint8_t on, uint8_t rate);                                  /* FUN_00424800 (thiscall) */
void rs_channel_flash(rchannel *c, uint8_t on, uint8_t rate);                                  /* FUN_00424830 (thiscall) */
int rs_channel_step(rchannel *c);                                     /* FUN_00424ee0 (thiscall; AL) */
int rs_channel_hit(const rchannel *c, int32_t px, int32_t py);        /* FUN_00424940 (thiscall; AL) */
void rs_channel_uv(rchannel *c, float u0, float v0, float u1, float v1);                       /* FUN_00424860 (thiscall) */
rchannel *rs_channel_reset(rchannel *c);                                                       /* FUN_004245d0 (thiscall) */
#ifdef DE_GAME_YSF
#define RS_NSPRITE_TEX 58
#else
#define RS_NSPRITE_TEX 55
#endif
extern IDirect3DBaseTexture9 **g_rs_sprite_tex;   /* retail 0x573388: the cSprite textures (0x424af0 loads the list
                                                   * .rdata 0x52f400, data\menu\*.dds; 30..53 the pillar-box panels) */
uint32_t rs_channel_tex_id(rchannel *c, uint32_t id);                                          /* FUN_00424880 (thiscall) */
IDirect3DBaseTexture9 *rs_channel_tex(rchannel *c, IDirect3DBaseTexture9 *t);                  /* FUN_004248a0 (thiscall) */
uint32_t rs_channel_mode(rchannel *c, uint32_t mode);                                          /* FUN_004248b0 (thiscall) */
extern HFONT *g_rs_channel_fonts;         /* retail 0x577790: the screen channels' two fonts (<font:N>) */
rtextline *rs_channel_text(rchannel *c, const char *str, uint32_t color);                      /* FUN_004248c0 (thiscall) */
rtlvert1 *rs_quad(rtlvert1 *out, const float *rect, uint32_t color, const float *uv, int32_t anchor_x, int32_t anchor_y);   /* FUN_004e5480 */
