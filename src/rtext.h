/* rtext.h — the text renderer: a text object owns one A4R4G4B4 texture, a GDI memory DC and a
 * font. The layout pass 0x4dfcd0 reads a line of marked-up SJIS text, rasterizes each glyph
 * (GetGlyphOutlineA, 17 grey levels) through a cache of glyph bitmaps, and blits it into the
 * texture in the line's colour; the text quads 0x4e0720 then put that texture on screen twice —
 * a drop shadow one scale step left / down, then the text — as one 12-vertex triangle list in VB 5.
 * Instances: the screen channels' 0x573468 (rsprite.c), 0x57db48 (the HUD callers 0x417200,
 * 0x41d700) and objects' own (0x49a9f0, 0x49e040).
 *
 * The measure pass 0x4df680 walks the same markup without a texture or a reveal stop: size and
 * glyph count only (advances widened by the aspect factor for a `scaled` object).
 *
 * Markup: `<x:N>` / `<y:N>` move the pen, `<color:ARGB>` (no value: the line's colour), `<rot:deg>`,
 * `<scale:N>` (16.16, or a whole number < 256), `<stpos>` / `<ldpos>` save and restore the pen,
 * `<code:N>` a character by code, `<font:N>` from the line's font table, `<ruby:dx,dy>` …
 * `<endruby>` small text above the last glyph, `<count>` / `<nocount>` whether glyphs count against
 * the reveal. Tag names match case-insensitively by prefix; values parse with str_parse_ints.
 *
 * All structs and globals keep retail's layout (tools/rhost binds the port to retail's own:
 * the tables 0x5e6aa0, the glyph cache 0x5e6b2c, the alpha key 0x56a084, the GDI imports). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "image.h"

typedef struct rtext {                    /* 0xBC bytes, set up by 0x4df590 */
    IDirect3DTexture9 *tex;               /* +0x00 A4R4G4B4, managed, power-of-two sides (none: nothing drawn) */
    HFONT font;                           /* +0x04 the font a layout starts in */
    int32_t w, h;                         /* +0x08 the texture's size, texels */
    int32_t clip[4];                      /* +0x10 the glyph blit's clip {0, 0, w, h} */
    uint8_t unk_20;
    uint8_t cache_done;                   /* +0x21 the cached layout's `done` */
    uint8_t scaled;                       /* +0x22 the texture is sized for the backbuffer: texels are pixels, positions
                                           * snap to them (0x4d93c0), markup offsets are virtual 640×480 pixels */
    uint8_t unk_23;
    HDC dc;                               /* +0x24 a memory DC */
    HFONT font_sel;                       /* +0x28 the font selected into it */
    TEXTMETRICA tm;                       /* +0x2C its metrics */
    int32_t space_full, space_half;       /* +0x64 / +0x68 the advance of SJIS 0x8140 / ' ' (0x4df1b0) */
    int32_t cache_w, cache_h;             /* +0x6C the last cached layout: its size, */
    uint32_t cache_key;                   /* +0x74 … its line's `reveal`, */
    int32_t cache_count;                  /* +0x78 … the glyphs already in the texture, */
    char cache_str[64];                   /* +0x7C … the first 63 bytes of its string */
} rtext;

typedef struct rtextline {                /* 0x3C bytes (a channel's +0x68) */
    int32_t w, h;                         /* +0x00 out: the laid-out text, texels */
    int32_t vw, vh;                       /* +0x08 out: … in virtual 640×480 pixels for a `scaled` object (else = w, h) */
    uint32_t done;                        /* +0x10 out: the layout: 1 when the reveal stopped at the last character;
                                           * the measure pass: the counted glyphs << 16 (a reveal showing all) */
    const char *str;                      /* +0x14 the marked-up text (SJIS) */
    int32_t gap;                          /* +0x18 extra space between lines */
    HFONT *fonts;                         /* +0x1C the <font:N> table */
    uint32_t nfonts;                      /* +0x20 */
    uint32_t reveal;                      /* +0x24 glyphs shown (high 16 bits) and the next one's alpha (low 16) */
    uint32_t color;                       /* +0x28 ARGB */
    uint32_t clear;                       /* +0x2C clear the texture first */
    uint32_t unk_30;
    int32_t y_off;                        /* +0x34 */
    uint32_t cache;                       /* +0x38 reuse the object's layout for the same string and reveal; draw only
                                           * the glyphs past the cached count */
} rtextline;

typedef struct rglyph {                   /* 52 bytes: one cached glyph bitmap */
    GLYPHMETRICS gm;                      /* +0x00 */
    MAT2 mat;                             /* +0x14 the transform it was rasterized with */
    uint16_t ch;                          /* +0x24 the character (0: free) */
    uint16_t age;                         /* +0x26 lookups since it was last used */
    uint32_t hash;                        /* +0x28 the sort key (0x4ec920) */
    uint32_t size;                        /* +0x2C the bitmap's bytes */
    uint8_t *bits;                        /* +0x30 its slot in the pool */
} rglyph;

typedef struct rglyphs {                  /* retail 0x5e6b2c, set up by 0x4ec970 */
    int32_t count;                        /* records in use, sorted by hash */
    uint8_t *pool;                        /* cap slots of slot_bytes */
    rglyph *recs;
    int32_t cap;
    int32_t slot_bytes;                   /* slot_w · slot_h: a bigger bitmap is not cached */
    int32_t slot_h, slot_w;
    uint32_t need;                        /* 0x5e6b48: the last uncached glyph's size (−1: none) */
} rglyphs;

#ifdef DE_GAME_YSF
typedef struct rtext_tabs {               /* 0x6066a0 */
    int32_t unk_00, zero;                 /* 0x6066a4 */
    uint32_t unk_08[5];
    uint16_t pix[17];                     /* 0x6066bc */
    uint16_t unk_3e;
    uint32_t alpha[17];                   /* 0x6066e0 */
} rtext_tabs;
#define RT_TAGS 13
#else
#define RT_TAGS 11
typedef struct rtext_tabs {               /* retail 0x5e6aa0 */
    int32_t objects;                      /* live text objects (0x4df590 / 0x4df270) */
    int32_t zero;                         /* 0x5e6aa4 the unrotated MAT2's off-diagonal (never written) */
    uint16_t pix[17];                     /* 0x5e6aa8 the A4R4G4B4 pixel by grey level (2-16 written) */
    uint16_t unk_aca[3];
    uint32_t alpha[17];                   /* 0x5e6ad0 alpha << 12 by grey level ([0] unused) */
} rtext_tabs;
#endif

typedef struct rtlvert1 {                 /* XYZRHW | DIFFUSE | TEX1, 28 bytes */
    float x, y, z, rhw;
    uint32_t diffuse;
    float u, v;
} rtlvert1;

/* the GDI calls (rhost: retail's import slots) */
typedef struct rtext_gdi {
    HGDIOBJ (WINAPI *SelectObject)(HDC, HGDIOBJ);
    BOOL (WINAPI *GetTextMetricsA)(HDC, LPTEXTMETRICA);
    DWORD (WINAPI *GetGlyphOutlineA)(HDC, UINT, UINT, LPGLYPHMETRICS, DWORD, LPVOID, const MAT2 *);
} rtext_gdi;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rtext, scaled) == 0x22 && __builtin_offsetof(rtext, tm) == 0x2c, "rtext");
_Static_assert(__builtin_offsetof(rtext, space_full) == 0x64 && sizeof(rtext) == 0xbc, "rtext");
_Static_assert(sizeof(rtextline) == 0x3c && __builtin_offsetof(rtextline, cache) == 0x38, "rtextline");
_Static_assert(sizeof(rglyph) == 52 && __builtin_offsetof(rglyph, hash) == 0x28, "rglyph");
_Static_assert(sizeof(rglyphs) == 0x20, "rglyphs");
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(rtext_tabs, pix) == 0x1c && __builtin_offsetof(rtext_tabs, alpha) == 0x40, "rtext_tabs");
#else
_Static_assert(__builtin_offsetof(rtext_tabs, alpha) == 0x30 && sizeof(rtext_tabs) == 0x74, "rtext_tabs");
#endif
_Static_assert(sizeof(rtlvert1) == 28, "rtlvert1");
#endif

extern rtext *g_rtext_channel;            /* retail 0x573468: the screen channels' text object */
extern rtext_tabs *g_rt_tabs;
extern rglyphs *g_rglyphs;
extern int32_t *g_rt_alpha_key;           /* retail 0x56a084 (−1): the alpha the table was built for */
extern rtext_gdi g_rt_gdi;
extern const char *const rt_tag_names[RT_TAGS];   /* retail 0x56a040 */
extern const float g_cos256[256];         /* retail 0x5377d0: cos(2πi/256), 6-decimal literals */

void rt_mat2(int32_t angle, MAT2 *m, int32_t size);                  /* FUN_004df100 (usercall: eax, edi) */
int32_t rt_fixed(int32_t v);                                         /* FUN_004df190 (usercall: eax) */
uint32_t rt_glyph_hash(const MAT2 *m, uint32_t ch);                  /* FUN_004ec920 (fastcall) */
rglyph *rt_glyph_find(uint32_t ch, const MAT2 *m);                   /* FUN_004ecab0 */
rglyph *rt_glyph_slot(void);                                         /* FUN_004ecbb0 */
void rt_glyph_compact(void);                                         /* FUN_004ecc10 */
rglyph *rt_glyph(HDC dc, uint32_t ch, const MAT2 *m);                /* FUN_004ecc90 */
uint32_t rt_measure_spaces(rtext *t, const MAT2 *m);                 /* FUN_004df1b0 (thiscall) */
uint32_t rt_set_font(rtext *t, HFONT f, const MAT2 *m);              /* FUN_004df550 (thiscall) */
int32_t rt_tag(const char **p);                                      /* FUN_004df470 */
uint32_t rt_blit(const rimage *dst, const rimage *src, uint32_t color, int32_t x, int32_t y,
                 const int32_t *clip);                               /* FUN_004df2f0 (thiscall on dst) */
void rt_layout(rtext *t, rtextline *l);                              /* FUN_004dfcd0 (thiscall) */
uint32_t rt_measure(rtext *t, rtextline *l);                         /* FUN_004df680 (thiscall) */
void rt_snap(int32_t n, float *xy, int32_t stride);                  /* FUN_004d93c0 */
uint32_t rt_draw(rtext *t, const float pos[2], const rtextline *l, const float scale[2], uint32_t color,
                 uint32_t shadow, int32_t anchor_x, int32_t anchor_y); /* FUN_004e0720 (thiscall) */
#ifdef DE_GAME_YSF
extern int32_t *g_rt_objects;            /* 0x5bdb5c: live text objects (Ys VI: rtext_tabs.objects) */
int cmp_hash(const void *a, const void *b);                          /* YSF_00527c90 */
#endif
