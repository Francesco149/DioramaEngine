/* rani.h — the textures sprite-animation frames decode into (retail `.\gfx\ani_dat.cpp`'s texture object: GoWndText's
 * face, ChannelSubObj's sprites): one managed level, 32-bit or A4R4G4B4; an upload clears the previous frame's
 * rectangle, then decodes the next frame's RLE stream into its own. Retail layout. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "ani.h"

typedef struct anitex {                   /* 0x2C bytes */
    IDirect3DTexture9 *tex;               /* +0x00 */
    int32_t w, h;                         /* +0x04 */
    float scale;                          /* +0x0C */
    float sw, sh;                         /* +0x10 w × scale, scale × h */
    uint32_t fmt;                         /* +0x18 D3DFMT_A8R8G8B8 (21) or D3DFMT_A4R4G4B4 (26) */
    int32_t rect[4];                      /* +0x1C the last upload's rectangle {x0, y0, x1, y1} */
} anitex;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(anitex) == 0x2c && __builtin_offsetof(anitex, rect) == 0x1c, "anitex");
#endif

HRESULT anitex_create(anitex *t, int32_t w, int32_t h, uint32_t fmt, float scale);                /* FUN_004018f0 */
int32_t anitex_upload(anitex *t, const uint8_t *src, const uint32_t *pal, const ani_frame *fr);   /* FUN_00401ef0 */
