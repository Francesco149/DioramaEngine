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
