/* rfont.h — the bitmap fonts: a texture of glyph cells for the printable ASCII range (33..131;
 * any byte from 0x84 up draws glyph 9, '*'), each with an advance and texture coordinates. Text
 * is built into two triangles per glyph — screen vertices (FVF 0x144, the text drawn at once by
 * 0x42e360 in VB 5 under render mode 0x41) or 24-byte vertices for the caller to place — and
 * measured by 0x42e200. The menus, the HUD's numbers, the dialogue name plates use it.
 *
 * Inline codes: `#>D` / `#<D` move the pen D (one hex digit) pixels right / left, `#$AARRGGBB`
 * switches the colour (`#$-`: back to the call's). Advances are the glyph's minus 2, times the
 * scale; a space or tab is half the font's space width. Retail layout (rhost runs the port on
 * retail's font objects).
 *
 * The system font (0x42c9d0, the menus' counts and prices): one 128 × 256 texture of 8 × 12 cells, 16
 * to a row — bytes 33..127 at cell byte − 32, from 0x80 at byte + 64, or byte − 32 after a 0x9F (0x9E
 * switches back); advances from a 320-byte table (+ 1), a space or tab 5. No inline codes. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rbmglyph { float adv, u0, v0, u1, v1; } rbmglyph;   /* 20 bytes */

typedef struct rbmfont {                  /* 0x7CC bytes */
    rbmglyph g[99];                       /* +0x000 characters 33..131 */
    float line_h;                         /* +0x7BC */
    float space;                          /* +0x7C0 a space advances half of it */
    uint32_t unk_7c4;
    IDirect3DBaseTexture9 *tex;           /* +0x7C8 */
} rbmfont;

typedef struct rbmvert {                  /* the non-screen layout: 24 bytes */
    float x, y, z;
    uint32_t diffuse;
    float u, v;
} rbmvert;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rbmglyph) == 20 && sizeof(rbmvert) == 24, "rbm");
_Static_assert(__builtin_offsetof(rbmfont, line_h) == 0x7bc && __builtin_offsetof(rbmfont, tex) == 0x7c8, "rbmfont");
#endif

uint32_t rf_build(uint32_t fvf, void *out, const char *str, float x, float y, uint32_t color, const rbmfont *f,
                  float *size, int32_t screen, float scale, int32_t anchor_x, int32_t anchor_y);   /* FUN_0042dae0 */
void rf_measure(const char *str, const rbmfont *f, float *size);                              /* FUN_0042e200 */
void rf_draw(const char *str, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, const rbmfont *f,
             float *size, int32_t screen, float scale);                                         /* FUN_0042e360 */

#ifdef DE_GAME_YSF
int markup(float *x, uint32_t *c, const uint8_t **s, uint32_t *color, const uint32_t *def);
#endif
extern IDirect3DBaseTexture9 **g_rf_sys_tex;   /* retail 0x578074 */
extern const int8_t rf_sys_widths[320];       /* retail 0x52f968 */
void rf_sys_measure(const char *str, float *size);                                             /* FUN_0042c860 */
void rf_sys_draw(const char *str, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color,
                 float *size);                                                                 /* FUN_0042c9d0 */
