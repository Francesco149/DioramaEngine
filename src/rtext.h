/* rtext.h — the text renderer: a text object owns one texture, a GDI memory DC and a font;
 * 0x4dfcd0 lays a line of marked-up text out and rasterizes its glyphs (GetGlyphOutlineA) into the
 * texture, then the text quads 0x4e0720 put that texture on screen twice — a drop shadow one scale
 * step left / down, then the text — as one 12-vertex triangle list in VB 5.
 * Instances: the screen channels' 0x573468 (rsprite.c), 0x57db48 (the HUD callers 0x417200,
 * 0x41d700) and objects' own (0x49a9f0, 0x49e040).
 *
 * The structs keep retail's layout (tools/rhost runs the port on retail's objects). Fields only
 * the glyph pass reads are named from 0x4dfcd0's use of them, not yet verified. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rtext {                    /* retail: thiscall `this` of 0x4dfcd0 / 0x4e0720 */
    IDirect3DTexture9 *tex;               /* +0x00 the glyph texture (none: nothing drawn) */
    void *font;                           /* +0x04 HFONT to select (0x4dfcd0) */
    int32_t w, h;                         /* +0x08 the texture's size, texels */
    uint8_t unk_10[0x10];                 /* +0x10 (0x4dfcd0: the glyph blit's parameters) */
    uint8_t unk_20;
    uint8_t cached_done;                  /* +0x21 (0x4dfcd0) */
    uint8_t scaled;                       /* +0x22 rasterized at backbuffer resolution: positions are snapped
                                           * to backbuffer pixels (0x4d93c0), the text is not stretched */
    uint8_t unk_23;
    void *dc;                             /* +0x24 HDC (0x4dfcd0) */
    void *font_sel;                       /* +0x28 the HFONT selected into the DC (0x4dfcd0) */
} rtext;

typedef struct rtextline {                /* 0x3C bytes (a channel's +0x68) */
    int32_t w, h;                         /* +0x00 the laid-out text, texels (0x4dfcd0) */
    int32_t vw, vh;                       /* +0x08 … in virtual 640×480 pixels when the text object is `scaled` */
    uint8_t unk_10[0x2c];                 /* +0x10 (0x4dfcd0: the string, fonts, colour, reveal count …) */
} rtextline;

typedef struct rtlvert1 {                 /* XYZRHW | DIFFUSE | TEX1, 28 bytes */
    float x, y, z, rhw;
    uint32_t diffuse;
    float u, v;
} rtlvert1;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rtext, scaled) == 0x22 && __builtin_offsetof(rtext, font_sel) == 0x28, "rtext");
_Static_assert(sizeof(rtextline) == 0x3c, "rtextline");
_Static_assert(sizeof(rtlvert1) == 28, "rtlvert1");
#endif

extern rtext *g_rtext_channel;            /* retail 0x573468: the screen channels' text object */

void rt_snap(int32_t n, float *xy, int32_t stride);                  /* FUN_004d93c0 */
uint32_t rt_draw(rtext *t, const float pos[2], const rtextline *l, const float scale[2], uint32_t color,
                 uint32_t shadow, int32_t anchor_x, int32_t anchor_y); /* FUN_004e0720 (thiscall) */
