/* image.h — retail's software image views (the ImageHandler family: Image8 / Image16 / Image32,
 * vtables 0x5392c4 / 0x52be08 …): a pointer to pixels with a pitch and a size, optionally owning a
 * heap block (+0x14, freed by 0x4c2270). The text pass keeps two on its stack (the locked text
 * texture, a glyph bitmap); only the fields are read. Retail layout. */
#pragma once
#include <stdint.h>

typedef struct rimage {                   /* 0x18 bytes */
    const void *vtbl;
    uint8_t *bits;                        /* +0x04 */
    int32_t pitch;                        /* +0x08 bytes per row */
    int32_t w, h;                         /* +0x0C */
    void *owned;                          /* +0x14 a new[] block the view frees */
} rimage;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rimage) == 0x18, "rimage");
#endif

/* FUN_004c2120: clip `rect` {l, t, r, b} to `clip` (none: only measure), moving `acc`'s edges (the
 * source rectangle, when given) by as much; *w, *h = the clipped size. Nonzero when both are > 0
 * (*h is not written when the width is empty). Edge tests are on the wrapped differences. */
int rect_clip(const int32_t *clip, int32_t *w, int32_t *h, int32_t *rect, int32_t *acc);

/* the views' rectangle clears and the sprite-animation frames' RLE decoders (retail's Image32 / Image16 methods, the
 * texture upload 0x401ef0's): `rect` {l, t, r, b}, NULL the whole view; signed extents, nothing when either is ≤ 0 */
void img32_clear(rimage *m, const int32_t *rect);                                   /* FUN_004c24c0 (thiscall) */
void img16_clear(rimage *m, const int32_t *rect);                                   /* FUN_004c4750 (thiscall) */
/* decode one frame into the view (bits, pitch, w × h): per row, big-endian 16-bit run headers until the row's count
 * reaches w (runs may overshoot it — the next row starts pitch − w pixels on regardless); returns the stream's end */
const uint8_t *img32_rle(rimage *m, const uint32_t *pal, const uint8_t *src);      /* FUN_00401960 (thiscall) */
const uint8_t *img16_rle(rimage *m, const uint32_t *pal, const uint8_t *src);      /* FUN_00401ab0 (thiscall) */
