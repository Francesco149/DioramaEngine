/* image.c — see image.h. */
#include "image.h"
#include <string.h>

static int32_t sub(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
static void add(int32_t *a, int32_t d) { *a = (int32_t)((uint32_t)*a + (uint32_t)d); }

/* FUN_004c2120 / YSF_00508d70 */
int rect_clip(const int32_t *clip, int32_t *w, int32_t *h, int32_t *rect, int32_t *acc)
{
    if (clip) {
        int32_t d = sub(clip[0], rect[0]);
        if (d > 0) { add(&rect[0], d); if (acc) add(&acc[0], d); }
        d = sub(clip[2], rect[2]);
        if (d < 0) { add(&rect[2], d); if (acc) add(&acc[2], d); }
        *w = sub(rect[2], rect[0]);
        if (*w <= 0) return 0;
        d = sub(clip[1], rect[1]);
        if (d > 0) { add(&rect[1], d); if (acc) add(&acc[1], d); }
        d = sub(clip[3], rect[3]);
        if (d < 0) { add(&rect[3], d); if (acc) add(&acc[3], d); }
    } else {
        *w = sub(rect[2], rect[0]);
        if (*w <= 0) return 0;
    }
    *h = sub(rect[3], rect[1]);
    return *h > 0;
}

static inline void st32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static inline void st16(uint8_t *p, uint16_t v) { memcpy(p, &v, 2); }

/* FUN_004c24c0 / YSF_00508e80 */
void img32_clear(rimage *m, const int32_t *rect)
{
    int32_t l = 0, t = 0, r = m->w, b = m->h;
    if (rect) { l = rect[0]; t = rect[1]; r = rect[2]; b = rect[3]; }
    const int32_t w = sub(r, l), h = sub(b, t);
    if (w <= 0 || h <= 0) return;
    uint8_t *p = m->bits + t * m->pitch + 4 * l;
    for (int32_t y = h; y > 0; y--, p += m->pitch) memset(p, 0, 4 * (size_t)w);
}

/* FUN_004c4750 / YSF_00509080 */
void img16_clear(rimage *m, const int32_t *rect)
{
    int32_t l = 0, t = 0, r = m->w, b = m->h;
    if (rect) { l = rect[0]; t = rect[1]; r = rect[2]; b = rect[3]; }
    const int32_t w = sub(r, l), h = sub(b, t);
    if (w <= 0 || h <= 0) return;
    uint8_t *p = m->bits + t * m->pitch + 2 * l;
    for (int32_t y = h; y > 0; y--, p += m->pitch) memset(p, 0, 2 * (size_t)w);
}

/* FUN_00401960 / YSF_00401900. A run header's bit 15: n & 0xFFF palette indices (pixels = the palette's ARGB); else bit 14:
 * n & 0xFFF (alpha, index) pairs — the palette colour with its alpha ANDed by (alpha << 24 | 0xFFFFFF); else n
 * (14 bits) pixels left as they are. */
const uint8_t *img32_rle(rimage *m, const uint32_t *pal, const uint8_t *s)
{
    uint8_t *d = m->bits;
    const int32_t w = m->w, skip = m->pitch - 4 * w;
    for (int32_t y = m->h; y > 0; y--, d += skip) {
        if (w <= 0) continue;
        int32_t x = 0;
        do {
            const uint8_t b0 = s[0];
            int32_t n = b0 << 8 | s[1];
            s += 2;
            if (b0 & 0x80) {
                n &= 0xfff;
                x += n;
                if (n & 1) { st32(d, pal[s[0]]); s++; d += 4; n ^= 1; }
                if (n & 2) { st32(d, pal[s[0]]); st32(d + 4, pal[s[1]]); s += 2; d += 8; n ^= 2; }
                for (; n > 0; n -= 4, s += 4, d += 16) {
                    st32(d, pal[s[0]]);
                    st32(d + 4, pal[s[1]]);
                    st32(d + 8, pal[s[2]]);
                    st32(d + 12, pal[s[3]]);
                }
            } else if (b0 & 0x40) {
                n &= 0xfff;
                x += n;
                for (; n > 0; n--, s += 2, d += 4) st32(d, (((uint32_t)s[0] << 24) + 0xffffffu) & pal[s[1]]);
            } else {
                x += n;
                d += 4 * n;
            }
        } while (x < w);
    }
    return s;
}

/* FUN_00401ab0 / YSF_00401a50: the same runs into 16-bit pixels — the palette's low words (A4R4G4B4 after the load's conversion);
 * literal pairs stored as one dword (pal[second] << 16) + pal[first]; an alpha pair keeps the alpha byte's high
 * nibble over the palette's low 12 bits */
const uint8_t *img16_rle(rimage *m, const uint32_t *pal, const uint8_t *s)
{
    uint8_t *d = m->bits;
    const int32_t w = m->w, skip = m->pitch - 2 * w;
    for (int32_t y = m->h; y > 0; y--, d += skip) {
        if (w <= 0) continue;
        int32_t x = 0;
        do {
            const uint8_t b0 = s[0];
            int32_t n = b0 << 8 | s[1];
            s += 2;
            if (b0 & 0x80) {
                n &= 0xfff;
                x += n;
                if (n & 1) { st16(d, (uint16_t)pal[s[0]]); s++; d += 2; n ^= 1; }
                if (n & 2) { st32(d, (pal[s[1]] << 16) + pal[s[0]]); s += 2; d += 4; n ^= 2; }
                for (; n > 0; n -= 4, s += 4, d += 8) {
                    st32(d, (pal[s[1]] << 16) + pal[s[0]]);
                    st32(d + 4, (pal[s[3]] << 16) + pal[s[2]]);
                }
            } else if (b0 & 0x40) {
                n &= 0xfff;
                x += n;
                for (; n > 0; n--, s += 2, d += 2) {
                    const uint16_t a = (uint16_t)(s[0] << 8);
                    st16(d, (uint16_t)((((uint16_t)pal[s[1]] ^ a) & 0xfffu) ^ a));
                }
            } else {
                x += n;
                d += 2 * n;
            }
        } while (x < w);
    }
    return s;
}
