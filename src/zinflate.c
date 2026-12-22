/* zinflate.c — retail's zlib 1.1.4 inflate (0x4f2900..0x4f5260). See zinflate.h; per-function evidence: NOTES.md.
 * Locals follow zlib's infutil.h macros (b / k bit buffer, p / n input, q / m window output) because retail's
 * MSVC build keeps exactly those; every state store a retail path makes is made on the same path here. */
#include "zinflate.h"
#include <stdlib.h>
#include <string.h>
#include "retail_data.h"

/* ---- the port's copies of retail's tables (zlib 1.1.4's published constants; retail .rdata / .data match:
 * NOTES.md §tables) ---- */
RETAIL_STATIC(0x53b160, const uint32_t, s_border, [19]) = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
RETAIL_STATIC(0x53b1e0, const uint32_t, s_cplens, [31]) = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83,
                                       99, 115, 131, 163, 195, 227, 258, 0, 0 };
RETAIL_STATIC(0x53b260, const uint32_t, s_cplext, [31]) = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5,
                                       5, 0, 112, 112 };
RETAIL_STATIC(0x53b2e0, const uint32_t, s_cpdist, [30]) = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769,
                                       1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
RETAIL_STATIC(0x53b358, const uint32_t, s_cpdext, [30]) = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11,
                                       12, 12, 13, 13 };
RETAIL_STATIC(0x56bfb8, const uint32_t, s_mask, [17]) = { 0x0000, 0x0001, 0x0003, 0x0007, 0x000f, 0x001f, 0x003f, 0x007f, 0x00ff, 0x01ff,
                                     0x03ff, 0x07ff, 0x0fff, 0x1fff, 0x3fff, 0x7fff, 0xffff };
static const uint32_t s_fixed_bl = 9, s_fixed_bd = 5;
/* inffixed.h: huft_build over the fixed code lengths (288: 8 × 144, 9 × 112, 7 × 24, 8 × 8; 30 × 5) — {exop, bits,
 * pad 0, base} */
#define H(e, b, v) { e, b, 0, v }
RETAIL_STATIC(0x56adc8, zi_huft, s_fixed_tl, [512]) = {
    H(96, 7, 256), H(0, 8, 80), H(0, 8, 16), H(84, 8, 115), H(82, 7, 31), H(0, 8, 112),
    H(0, 8, 48), H(0, 9, 192), H(80, 7, 10), H(0, 8, 96), H(0, 8, 32), H(0, 9, 160),
    H(0, 8, 0), H(0, 8, 128), H(0, 8, 64), H(0, 9, 224), H(80, 7, 6), H(0, 8, 88),
    H(0, 8, 24), H(0, 9, 144), H(83, 7, 59), H(0, 8, 120), H(0, 8, 56), H(0, 9, 208),
    H(81, 7, 17), H(0, 8, 104), H(0, 8, 40), H(0, 9, 176), H(0, 8, 8), H(0, 8, 136),
    H(0, 8, 72), H(0, 9, 240), H(80, 7, 4), H(0, 8, 84), H(0, 8, 20), H(85, 8, 227),
    H(83, 7, 43), H(0, 8, 116), H(0, 8, 52), H(0, 9, 200), H(81, 7, 13), H(0, 8, 100),
    H(0, 8, 36), H(0, 9, 168), H(0, 8, 4), H(0, 8, 132), H(0, 8, 68), H(0, 9, 232),
    H(80, 7, 8), H(0, 8, 92), H(0, 8, 28), H(0, 9, 152), H(84, 7, 83), H(0, 8, 124),
    H(0, 8, 60), H(0, 9, 216), H(82, 7, 23), H(0, 8, 108), H(0, 8, 44), H(0, 9, 184),
    H(0, 8, 12), H(0, 8, 140), H(0, 8, 76), H(0, 9, 248), H(80, 7, 3), H(0, 8, 82),
    H(0, 8, 18), H(85, 8, 163), H(83, 7, 35), H(0, 8, 114), H(0, 8, 50), H(0, 9, 196),
    H(81, 7, 11), H(0, 8, 98), H(0, 8, 34), H(0, 9, 164), H(0, 8, 2), H(0, 8, 130),
    H(0, 8, 66), H(0, 9, 228), H(80, 7, 7), H(0, 8, 90), H(0, 8, 26), H(0, 9, 148),
    H(84, 7, 67), H(0, 8, 122), H(0, 8, 58), H(0, 9, 212), H(82, 7, 19), H(0, 8, 106),
    H(0, 8, 42), H(0, 9, 180), H(0, 8, 10), H(0, 8, 138), H(0, 8, 74), H(0, 9, 244),
    H(80, 7, 5), H(0, 8, 86), H(0, 8, 22), H(192, 8, 0), H(83, 7, 51), H(0, 8, 118),
    H(0, 8, 54), H(0, 9, 204), H(81, 7, 15), H(0, 8, 102), H(0, 8, 38), H(0, 9, 172),
    H(0, 8, 6), H(0, 8, 134), H(0, 8, 70), H(0, 9, 236), H(80, 7, 9), H(0, 8, 94),
    H(0, 8, 30), H(0, 9, 156), H(84, 7, 99), H(0, 8, 126), H(0, 8, 62), H(0, 9, 220),
    H(82, 7, 27), H(0, 8, 110), H(0, 8, 46), H(0, 9, 188), H(0, 8, 14), H(0, 8, 142),
    H(0, 8, 78), H(0, 9, 252), H(96, 7, 256), H(0, 8, 81), H(0, 8, 17), H(85, 8, 131),
    H(82, 7, 31), H(0, 8, 113), H(0, 8, 49), H(0, 9, 194), H(80, 7, 10), H(0, 8, 97),
    H(0, 8, 33), H(0, 9, 162), H(0, 8, 1), H(0, 8, 129), H(0, 8, 65), H(0, 9, 226),
    H(80, 7, 6), H(0, 8, 89), H(0, 8, 25), H(0, 9, 146), H(83, 7, 59), H(0, 8, 121),
    H(0, 8, 57), H(0, 9, 210), H(81, 7, 17), H(0, 8, 105), H(0, 8, 41), H(0, 9, 178),
    H(0, 8, 9), H(0, 8, 137), H(0, 8, 73), H(0, 9, 242), H(80, 7, 4), H(0, 8, 85),
    H(0, 8, 21), H(80, 8, 258), H(83, 7, 43), H(0, 8, 117), H(0, 8, 53), H(0, 9, 202),
    H(81, 7, 13), H(0, 8, 101), H(0, 8, 37), H(0, 9, 170), H(0, 8, 5), H(0, 8, 133),
    H(0, 8, 69), H(0, 9, 234), H(80, 7, 8), H(0, 8, 93), H(0, 8, 29), H(0, 9, 154),
    H(84, 7, 83), H(0, 8, 125), H(0, 8, 61), H(0, 9, 218), H(82, 7, 23), H(0, 8, 109),
    H(0, 8, 45), H(0, 9, 186), H(0, 8, 13), H(0, 8, 141), H(0, 8, 77), H(0, 9, 250),
    H(80, 7, 3), H(0, 8, 83), H(0, 8, 19), H(85, 8, 195), H(83, 7, 35), H(0, 8, 115),
    H(0, 8, 51), H(0, 9, 198), H(81, 7, 11), H(0, 8, 99), H(0, 8, 35), H(0, 9, 166),
    H(0, 8, 3), H(0, 8, 131), H(0, 8, 67), H(0, 9, 230), H(80, 7, 7), H(0, 8, 91),
    H(0, 8, 27), H(0, 9, 150), H(84, 7, 67), H(0, 8, 123), H(0, 8, 59), H(0, 9, 214),
    H(82, 7, 19), H(0, 8, 107), H(0, 8, 43), H(0, 9, 182), H(0, 8, 11), H(0, 8, 139),
    H(0, 8, 75), H(0, 9, 246), H(80, 7, 5), H(0, 8, 87), H(0, 8, 23), H(192, 8, 0),
    H(83, 7, 51), H(0, 8, 119), H(0, 8, 55), H(0, 9, 206), H(81, 7, 15), H(0, 8, 103),
    H(0, 8, 39), H(0, 9, 174), H(0, 8, 7), H(0, 8, 135), H(0, 8, 71), H(0, 9, 238),
    H(80, 7, 9), H(0, 8, 95), H(0, 8, 31), H(0, 9, 158), H(84, 7, 99), H(0, 8, 127),
    H(0, 8, 63), H(0, 9, 222), H(82, 7, 27), H(0, 8, 111), H(0, 8, 47), H(0, 9, 190),
    H(0, 8, 15), H(0, 8, 143), H(0, 8, 79), H(0, 9, 254), H(96, 7, 256), H(0, 8, 80),
    H(0, 8, 16), H(84, 8, 115), H(82, 7, 31), H(0, 8, 112), H(0, 8, 48), H(0, 9, 193),
    H(80, 7, 10), H(0, 8, 96), H(0, 8, 32), H(0, 9, 161), H(0, 8, 0), H(0, 8, 128),
    H(0, 8, 64), H(0, 9, 225), H(80, 7, 6), H(0, 8, 88), H(0, 8, 24), H(0, 9, 145),
    H(83, 7, 59), H(0, 8, 120), H(0, 8, 56), H(0, 9, 209), H(81, 7, 17), H(0, 8, 104),
    H(0, 8, 40), H(0, 9, 177), H(0, 8, 8), H(0, 8, 136), H(0, 8, 72), H(0, 9, 241),
    H(80, 7, 4), H(0, 8, 84), H(0, 8, 20), H(85, 8, 227), H(83, 7, 43), H(0, 8, 116),
    H(0, 8, 52), H(0, 9, 201), H(81, 7, 13), H(0, 8, 100), H(0, 8, 36), H(0, 9, 169),
    H(0, 8, 4), H(0, 8, 132), H(0, 8, 68), H(0, 9, 233), H(80, 7, 8), H(0, 8, 92),
    H(0, 8, 28), H(0, 9, 153), H(84, 7, 83), H(0, 8, 124), H(0, 8, 60), H(0, 9, 217),
    H(82, 7, 23), H(0, 8, 108), H(0, 8, 44), H(0, 9, 185), H(0, 8, 12), H(0, 8, 140),
    H(0, 8, 76), H(0, 9, 249), H(80, 7, 3), H(0, 8, 82), H(0, 8, 18), H(85, 8, 163),
    H(83, 7, 35), H(0, 8, 114), H(0, 8, 50), H(0, 9, 197), H(81, 7, 11), H(0, 8, 98),
    H(0, 8, 34), H(0, 9, 165), H(0, 8, 2), H(0, 8, 130), H(0, 8, 66), H(0, 9, 229),
    H(80, 7, 7), H(0, 8, 90), H(0, 8, 26), H(0, 9, 149), H(84, 7, 67), H(0, 8, 122),
    H(0, 8, 58), H(0, 9, 213), H(82, 7, 19), H(0, 8, 106), H(0, 8, 42), H(0, 9, 181),
    H(0, 8, 10), H(0, 8, 138), H(0, 8, 74), H(0, 9, 245), H(80, 7, 5), H(0, 8, 86),
    H(0, 8, 22), H(192, 8, 0), H(83, 7, 51), H(0, 8, 118), H(0, 8, 54), H(0, 9, 205),
    H(81, 7, 15), H(0, 8, 102), H(0, 8, 38), H(0, 9, 173), H(0, 8, 6), H(0, 8, 134),
    H(0, 8, 70), H(0, 9, 237), H(80, 7, 9), H(0, 8, 94), H(0, 8, 30), H(0, 9, 157),
    H(84, 7, 99), H(0, 8, 126), H(0, 8, 62), H(0, 9, 221), H(82, 7, 27), H(0, 8, 110),
    H(0, 8, 46), H(0, 9, 189), H(0, 8, 14), H(0, 8, 142), H(0, 8, 78), H(0, 9, 253),
    H(96, 7, 256), H(0, 8, 81), H(0, 8, 17), H(85, 8, 131), H(82, 7, 31), H(0, 8, 113),
    H(0, 8, 49), H(0, 9, 195), H(80, 7, 10), H(0, 8, 97), H(0, 8, 33), H(0, 9, 163),
    H(0, 8, 1), H(0, 8, 129), H(0, 8, 65), H(0, 9, 227), H(80, 7, 6), H(0, 8, 89),
    H(0, 8, 25), H(0, 9, 147), H(83, 7, 59), H(0, 8, 121), H(0, 8, 57), H(0, 9, 211),
    H(81, 7, 17), H(0, 8, 105), H(0, 8, 41), H(0, 9, 179), H(0, 8, 9), H(0, 8, 137),
    H(0, 8, 73), H(0, 9, 243), H(80, 7, 4), H(0, 8, 85), H(0, 8, 21), H(80, 8, 258),
    H(83, 7, 43), H(0, 8, 117), H(0, 8, 53), H(0, 9, 203), H(81, 7, 13), H(0, 8, 101),
    H(0, 8, 37), H(0, 9, 171), H(0, 8, 5), H(0, 8, 133), H(0, 8, 69), H(0, 9, 235),
    H(80, 7, 8), H(0, 8, 93), H(0, 8, 29), H(0, 9, 155), H(84, 7, 83), H(0, 8, 125),
    H(0, 8, 61), H(0, 9, 219), H(82, 7, 23), H(0, 8, 109), H(0, 8, 45), H(0, 9, 187),
    H(0, 8, 13), H(0, 8, 141), H(0, 8, 77), H(0, 9, 251), H(80, 7, 3), H(0, 8, 83),
    H(0, 8, 19), H(85, 8, 195), H(83, 7, 35), H(0, 8, 115), H(0, 8, 51), H(0, 9, 199),
    H(81, 7, 11), H(0, 8, 99), H(0, 8, 35), H(0, 9, 167), H(0, 8, 3), H(0, 8, 131),
    H(0, 8, 67), H(0, 9, 231), H(80, 7, 7), H(0, 8, 91), H(0, 8, 27), H(0, 9, 151),
    H(84, 7, 67), H(0, 8, 123), H(0, 8, 59), H(0, 9, 215), H(82, 7, 19), H(0, 8, 107),
    H(0, 8, 43), H(0, 9, 183), H(0, 8, 11), H(0, 8, 139), H(0, 8, 75), H(0, 9, 247),
    H(80, 7, 5), H(0, 8, 87), H(0, 8, 23), H(192, 8, 0), H(83, 7, 51), H(0, 8, 119),
    H(0, 8, 55), H(0, 9, 207), H(81, 7, 15), H(0, 8, 103), H(0, 8, 39), H(0, 9, 175),
    H(0, 8, 7), H(0, 8, 135), H(0, 8, 71), H(0, 9, 239), H(80, 7, 9), H(0, 8, 95),
    H(0, 8, 31), H(0, 9, 159), H(84, 7, 99), H(0, 8, 127), H(0, 8, 63), H(0, 9, 223),
    H(82, 7, 27), H(0, 8, 111), H(0, 8, 47), H(0, 9, 191), H(0, 8, 15), H(0, 8, 143),
    H(0, 8, 79), H(0, 9, 255)
};
RETAIL_STATIC(0x56bdc8, zi_huft, s_fixed_td, [32]) = {
    H(80, 5, 1), H(87, 5, 257), H(83, 5, 17), H(91, 5, 4097), H(81, 5, 5), H(89, 5, 1025),
    H(85, 5, 65), H(93, 5, 16385), H(80, 5, 3), H(88, 5, 513), H(84, 5, 33), H(92, 5, 8193),
    H(82, 5, 9), H(90, 5, 2049), H(86, 5, 129), H(192, 5, 24577), H(80, 5, 2), H(87, 5, 385),
    H(83, 5, 25), H(91, 5, 6145), H(81, 5, 7), H(89, 5, 1537), H(85, 5, 97), H(93, 5, 24577),
    H(80, 5, 4), H(88, 5, 769), H(84, 5, 49), H(92, 5, 12289), H(82, 5, 13), H(90, 5, 3073),
    H(86, 5, 193), H(192, 5, 24577)
};
#undef H

zinf_refs g_zinf = {
    zi_zcalloc, zi_zcfree, zi_adler32,
    s_border, s_cplens, s_cplext, s_cpdist, s_cpdext, s_mask, &s_fixed_bl, &s_fixed_bd, s_fixed_tl, s_fixed_td,
    "need dictionary", "incorrect data check", "incorrect header check", "invalid window size",
    "unknown compression method", "invalid bit length repeat", "too many length or distance symbols",
    "invalid stored block lengths", "invalid block type", "invalid literal/length code", "invalid distance code",
    "incomplete dynamic bit lengths tree", "oversubscribed dynamic bit lengths tree", "incomplete literal/length tree",
    "oversubscribed literal/length tree", "empty distance tree with lengths", "incomplete distance tree",
    "oversubscribed distance tree",
};

/* the port's call-site defaults: retail's indirect call itself */
static void *zi_calloc(uint32_t n, uint32_t size) { return calloc(n, size); }
static void zi_free(void *p) { free(p); }
static void *call_a(zi_alloc_fn fn, void *opaque, uint32_t n, uint32_t size) { return fn(opaque, n, size); }
static void call_f(zi_free_fn fn, void *opaque, void *p) { fn(opaque, p); }
static uint32_t call_c(zi_check_fn fn, uint32_t adler, const uint8_t *buf, uint32_t len) { return fn(adler, buf, len); }

zinf_calls g_zinf_calls = {
    zi_calloc, zi_free,
    call_a, call_f,
    call_f, call_c,
    call_a, call_a, call_f, call_a, call_f, call_f,
    call_a, call_f, call_f, call_f, call_f,
    call_f, call_f, call_f,
    call_a, call_f,
    call_a, call_f, call_f,
    call_a, call_f, call_f,
    call_c, call_c,
};

static void huft_r0_zero(zi_huft *r) { r->exop = 0; r->bits = 0; r->pad = 0; r->base = 0; }
zinf_edges g_zinf_edges = {
    zi_inflateInit2_, zi_blocks_new, zi_inflateEnd, zi_inflateReset, zi_inflateEnd,
    zi_blocks_reset, zi_blocks_free, zi_inflate_blocks, zi_blocks_reset, zi_codes_free, zi_blocks_reset,
    zi_codes_new, zi_trees_bits, zi_trees_dynamic, zi_codes_new, zi_codes_free, zi_blocks_reset,
    zi_huft_build, zi_huft_build, zi_huft_build,
    huft_r0_zero,
};
#define E g_zinf_edges

#define ZALLOC(site, z, n, sz) g_zinf_calls.site((z)->zalloc, (z)->opaque, (n), (sz))
#define ZFREE(site, z, p) g_zinf_calls.site((z)->zfree, (z)->opaque, (p))

/* ===== inflate.c ===== */

enum { I_METHOD, I_FLAG, I_DICT4, I_DICT3, I_DICT2, I_DICT1, I_DICT0, I_BLOCKS, I_CHECK4, I_CHECK3, I_CHECK2, I_CHECK1,
       I_DONE, I_BAD };

/* FUN_004f2900 / YSF_0052c510: inflateReset — totals and msg cleared, METHOD (BLOCKS when nowrap), the blocks reset */
int32_t zi_inflateReset(zi_stream *z)
{
    if (z == NULL || z->state == NULL) return ZI_STREAM_ERROR;
    z->total_in = z->total_out = 0;
    z->msg = NULL;
    z->state->mode = z->state->nowrap ? I_BLOCKS : I_METHOD;
    E.reset_breset(z->state->blocks, z, NULL);                  /* 0x4f292d (depth 0x10) */
    return ZI_OK;
}

/* FUN_004f2940 / YSF_0052c550: inflateEnd — the blocks state freed, then the internal state */
int32_t zi_inflateEnd(zi_stream *z)
{
    if (z == NULL || z->state == NULL || z->zfree == NULL) return ZI_STREAM_ERROR;
    if (z->state->blocks != NULL) E.end_bfree(z->state->blocks, z);       /* 0x4f2960 (depth 0xc) */
    ZFREE(f_state, z, z->state);
    z->state = NULL;
    return ZI_OK;
}

/* FUN_004f2990 / YSF_0052c5a0: inflateInit2_ — version[0] == '1' (0x56ac08 "1.1.4") and stream_size 56 or Z_VERSION_ERROR; msg
 * cleared, NULL zalloc / zfree → zcalloc / zcfree (opaque cleared with zalloc only); w < 0 = nowrap; 8..15 */
int32_t zi_inflateInit2_(zi_stream *z, int32_t w, const char *version, int32_t stream_size)
{
    if (version == NULL || version[0] != '1' || stream_size != (int32_t)sizeof(zi_stream))   /* 56 */
        return ZI_VERSION_ERROR;
    if (z == NULL) return ZI_STREAM_ERROR;
    z->msg = NULL;
    if (z->zalloc == NULL) {
        z->zalloc = g_zinf.zcalloc;
        z->opaque = NULL;
    }
    if (z->zfree == NULL) z->zfree = g_zinf.zcfree;
    zi_state *st = (zi_state *)ZALLOC(a_state, z, 1, sizeof(zi_state));   /* (1, 24) */
    z->state = st;
    if (st == NULL) return ZI_MEM_ERROR;
    st->blocks = NULL;
    st->nowrap = 0;
    if (w < 0) {
        w = -w;
        st->nowrap = 1;
    }
    if (w < 8 || w > 15) {
        E.init2_end_w(z);                                        /* 0x4f2a72 (depth 0xc) */
        return ZI_STREAM_ERROR;
    }
    st->wbits = (uint32_t)w;
    zi_blocks *b = E.init2_bnew(z, st->nowrap ? NULL : g_zinf.adler32, 1u << w);   /* 0x4f2a41 (depth 0x14) */
    z->state->blocks = b;
    if (b == NULL) {
        E.init2_end_mem(z);                                     /* 0x4f2a54 (depth 0xc) */
        return ZI_MEM_ERROR;
    }
    E.init2_reset(z);                                           /* 0x4f2a64 (depth 0xc) */
    return ZI_OK;
}

/* FUN_004f2a90 / YSF_0052c6a0: inflateInit_ = inflateInit2_(z, 15, …) (0x4f2aa1, depth 0x10) */
int32_t zi_inflateInit_(zi_stream *z, const char *version, int32_t stream_size)
{
    return E.init2(z, 15, version, stream_size);
}

#define NEEDBYTE { if (z->avail_in == 0) return r; r = f; }
#define NEXTBYTE (z->avail_in--, z->total_in++, *z->next_in++)

/* FUN_004f2ab0 / YSF_0052c6c0: inflate — the zlib header, the blocks, the adler32 trailer; f == Z_FINISH turns progress into
 * Z_BUF_ERROR (retail: setnz / dec / and 0xFFFFFFFB) */
int32_t zi_inflate(zi_stream *z, int32_t f)
{
    int32_t r;
    uint32_t b;
    if (z == NULL || z->state == NULL || z->next_in == NULL) return ZI_STREAM_ERROR;
    f = f == ZI_FINISH ? ZI_BUF_ERROR : ZI_OK;
    r = ZI_BUF_ERROR;
    for (;;) switch (z->state->mode) {
    case I_METHOD:
        NEEDBYTE
        if (((z->state->sub.method = NEXTBYTE) & 0xf) != 8) {
            z->state->mode = I_BAD;
            z->msg = g_zinf.msg_method;
            z->state->sub.marker = 5;
            break;
        }
        if ((z->state->sub.method >> 4) + 8 > z->state->wbits) {
            z->state->mode = I_BAD;
            z->msg = g_zinf.msg_window_size;
            z->state->sub.marker = 5;
            break;
        }
        z->state->mode = I_FLAG;
        /* fall through */
    case I_FLAG:
        NEEDBYTE
        b = NEXTBYTE;
        if (((z->state->sub.method << 8) + b) % 31) {
            z->state->mode = I_BAD;
            z->msg = g_zinf.msg_header_check;
            z->state->sub.marker = 5;
            break;
        }
        if (!(b & 0x20)) {
            z->state->mode = I_BLOCKS;
            break;
        }
        z->state->mode = I_DICT4;
        /* fall through */
    case I_DICT4:
        NEEDBYTE
        z->state->sub.check.need = (uint32_t)NEXTBYTE << 24;
        z->state->mode = I_DICT3;
        /* fall through */
    case I_DICT3:
        NEEDBYTE
        z->state->sub.check.need += (uint32_t)NEXTBYTE << 16;
        z->state->mode = I_DICT2;
        /* fall through */
    case I_DICT2:
        NEEDBYTE
        z->state->sub.check.need += (uint32_t)NEXTBYTE << 8;
        z->state->mode = I_DICT1;
        /* fall through */
    case I_DICT1:
        NEEDBYTE
        z->state->sub.check.need += (uint32_t)NEXTBYTE;
        z->adler = z->state->sub.check.need;
        z->state->mode = I_DICT0;
        return ZI_NEED_DICT;
    case I_DICT0:
        z->state->mode = I_BAD;
        z->msg = g_zinf.msg_need_dict;
        z->state->sub.marker = 0;
        return ZI_STREAM_ERROR;
    case I_BLOCKS:
        r = E.inf_blocks(z->state->blocks, z, r);                  /* 0x4f2bd7 (depth 0x1c) */
        if (r == ZI_DATA_ERROR) {
            z->state->mode = I_BAD;
            z->state->sub.marker = 0;
            break;
        }
        if (r == ZI_OK) r = f;
        if (r != ZI_STREAM_END) return r;
        r = f;
        E.inf_breset(z->state->blocks, z, &z->state->sub.check.was);   /* 0x4f2c18 (depth 0x1c) */
        if (z->state->nowrap) {
            z->state->mode = I_DONE;
            break;
        }
        z->state->mode = I_CHECK4;
        /* fall through */
    case I_CHECK4:
        NEEDBYTE
        z->state->sub.check.need = (uint32_t)NEXTBYTE << 24;
        z->state->mode = I_CHECK3;
        /* fall through */
    case I_CHECK3:
        NEEDBYTE
        z->state->sub.check.need += (uint32_t)NEXTBYTE << 16;
        z->state->mode = I_CHECK2;
        /* fall through */
    case I_CHECK2:
        NEEDBYTE
        z->state->sub.check.need += (uint32_t)NEXTBYTE << 8;
        z->state->mode = I_CHECK1;
        /* fall through */
    case I_CHECK1:
        NEEDBYTE
        z->state->sub.check.need += (uint32_t)NEXTBYTE;
        if (z->state->sub.check.was != z->state->sub.check.need) {
            z->state->mode = I_BAD;
            z->msg = g_zinf.msg_data_check;
            z->state->sub.marker = 5;
            break;
        }
        z->state->mode = I_DONE;
        /* fall through */
    case I_DONE:
        return ZI_STREAM_END;
    case I_BAD:
        return ZI_DATA_ERROR;
    default:
        return ZI_STREAM_ERROR;
    }
}
#undef NEEDBYTE
#undef NEXTBYTE

/* ===== infutil.h macros (infblock.c / infcodes.c / inffast.c) ===== */
#define UPDBITS { s->bitb = b; s->bitk = k; }
#define UPDIN { z->avail_in = n; z->total_in += (uint32_t)(p - z->next_in); z->next_in = p; }
#define UPDOUT { s->write = q; }
#define UPDATE { UPDBITS UPDIN UPDOUT }
#define LEAVE { UPDATE return zi_flush(s, z, r); }
#define LOADIN { p = z->next_in; n = z->avail_in; b = s->bitb; k = s->bitk; }
#define WAVAIL (uint32_t)(q < s->read ? s->read - q - 1 : s->end - q)
#define LOADOUT { q = s->write; m = WAVAIL; }
#define LOAD { LOADIN LOADOUT }
#define NEEDBYTE { if (n) r = ZI_OK; else LEAVE }
#define NEXTBYTE (n--, *p++)
#define NEEDBITS(j) { while (k < (j)) { NEEDBYTE; b |= ((uint32_t)NEXTBYTE) << k; k += 8; } }
#define DUMPBITS(j) { b >>= (j); k -= (j); }
#define WRAP { if (q == s->end && s->read != s->window) { q = s->window; m = WAVAIL; } }
#define FLUSH { UPDOUT r = zi_flush(s, z, r); LOADOUT }
#define NEEDOUT { if (m == 0) { WRAP if (m == 0) { FLUSH WRAP if (m == 0) LEAVE } } r = ZI_OK; }
#define OUTBYTE(a) { *q++ = (uint8_t)(a); m--; }

enum { B_TYPE, B_LENS, B_STORED, B_TABLE, B_BTREE, B_DTREE, B_CODES, B_DRY, B_DONE, B_BAD };

/* FUN_004f2fe0 / YSF_0052ca70: inflate_blocks_reset — *c = check; the BTREE / DTREE blens or the CODES state freed; TYPE, empty bit
 * buffer, read = write = window; check = checkfn(0, NULL, 0) (→ z->adler) */
void zi_blocks_reset(zi_blocks *s, zi_stream *z, uint32_t *c)
{
    if (c != NULL) *c = s->check;
    if (s->mode == B_BTREE || s->mode == B_DTREE) ZFREE(f_reset_blens, z, s->sub.trees.blens);
    if (s->mode == B_CODES) E.breset_cfree(s->sub.decode.codes, z);   /* 0x4f301d (depth 0x10) */
    s->mode = B_TYPE;
    s->bitk = 0;
    s->bitb = 0;
    s->read = s->write = s->window;
    if (s->checkfn != NULL) z->adler = s->check = g_zinf_calls.c_reset(s->checkfn, 0, NULL, 0);
}

/* FUN_004f3060 / YSF_0052caf0: inflate_blocks_new — the state (64), the hufts (8 × 1440), the window (w); each failure frees what
 * came before (no window: hufts, then s) */
zi_blocks *zi_blocks_new(zi_stream *z, zi_check_fn c, uint32_t w)
{
    zi_blocks *s = (zi_blocks *)ZALLOC(a_blocks, z, 1, sizeof(zi_blocks));   /* (1, 64) */
    if (s == NULL) return s;
    if ((s->hufts = (zi_huft *)ZALLOC(a_hufts, z, sizeof(zi_huft), ZI_MANY)) == NULL) {   /* (8, 1440) */
        ZFREE(f_new_blocks0, z, s);
        return NULL;
    }
    if ((s->window = (uint8_t *)ZALLOC(a_window, z, 1, w)) == NULL) {
        ZFREE(f_new_hufts, z, s->hufts);
        ZFREE(f_new_blocks1, z, s);
        return NULL;
    }
    s->end = s->window + w;
    s->checkfn = c;
    s->mode = B_TYPE;
    E.bnew_breset(s, z, NULL);                                 /* 0x4f30f1 (depth 0x1c) */
    return s;
}

/* FUN_004f3100 / YSF_0052cb90: inflate_blocks — block headers, stored blocks, the dynamic tables; CODES hands off to inflate_codes.
 * Every exit = LEAVE (bits, input, write pointer stored, then inflate_flush) */
int32_t zi_inflate_blocks(zi_blocks *s, zi_stream *z, int32_t r)
{
    uint32_t t, b, k, n, m;
    const uint8_t *p;
    uint8_t *q;
    LOAD
    for (;;) switch (s->mode) {
    case B_TYPE:
        NEEDBITS(3)
        t = b & 7;
        s->last = t & 1;
        switch (t >> 1) {
        case 0:                                                 /* stored */
            DUMPBITS(3)
            t = k & 7;
            DUMPBITS(t)
            s->mode = B_LENS;
            break;
        case 1: {                                               /* fixed */
            uint32_t bl, bd;
            zi_huft *tl, *td;
            zi_trees_fixed(&bl, &bd, &tl, &td);                 /* 0x4f31e6 (depth 0x60) */
            s->sub.decode.codes = E.blk_cnew_fixed(bl, bd, tl, td, z);   /* 0x4f3204 (depth 0x74) */
            if (s->sub.decode.codes == NULL) {
                r = ZI_MEM_ERROR;
                LEAVE
            }
            DUMPBITS(3)
            s->mode = B_CODES;
            break;
        }
        case 2:                                                 /* dynamic */
            DUMPBITS(3)
            s->mode = B_TABLE;
            break;
        case 3:
            DUMPBITS(3)
            s->mode = B_BAD;
            z->msg = g_zinf.msg_block_type;
            r = ZI_DATA_ERROR;
            LEAVE
        }
        break;
    case B_LENS:
        NEEDBITS(32)
        if (((~b >> 16) & 0xffff) != (b & 0xffff)) {
            s->mode = B_BAD;
            z->msg = g_zinf.msg_stored;
            r = ZI_DATA_ERROR;
            LEAVE
        }
        s->sub.left = b & 0xffff;
        b = k = 0;
        s->mode = s->sub.left ? B_STORED : (s->last ? B_DRY : B_TYPE);
        break;
    case B_STORED:
        if (n == 0) LEAVE
        NEEDOUT
        t = s->sub.left;
        if (t > n) t = n;
        if (t > m) t = m;
        memcpy(q, p, t);
        p += t; n -= t;
        q += t; m -= t;
        if ((s->sub.left -= t) != 0) break;
        s->mode = s->last ? B_DRY : B_TYPE;
        break;
    case B_TABLE:
        NEEDBITS(14)
        s->sub.trees.table = t = b & 0x3fff;
        if ((t & 0x1f) > 29 || ((t >> 5) & 0x1f) > 29) {
            s->mode = B_BAD;
            z->msg = g_zinf.msg_too_many;
            r = ZI_DATA_ERROR;
            LEAVE
        }
        t = 258 + (t & 0x1f) + ((t >> 5) & 0x1f);
        if ((s->sub.trees.blens = (uint32_t *)ZALLOC(a_blens, z, t, 4)) == NULL) {
            r = ZI_MEM_ERROR;
            LEAVE
        }
        DUMPBITS(14)
        s->sub.trees.index = 0;
        s->mode = B_BTREE;
        /* fall through */
    case B_BTREE:
        while (s->sub.trees.index < 4 + (s->sub.trees.table >> 10)) {
            NEEDBITS(3)
            s->sub.trees.blens[g_zinf.border[s->sub.trees.index++]] = b & 7;
            DUMPBITS(3)
        }
        while (s->sub.trees.index < 19) s->sub.trees.blens[g_zinf.border[s->sub.trees.index++]] = 0;
        s->sub.trees.bb = 7;
        t = (uint32_t)E.blk_tbits(s->sub.trees.blens, &s->sub.trees.bb, &s->sub.trees.tb, s->hufts, z);  /* 0x4f3548
                                                                                                   * (depth 0x60) */
        if (t != ZI_OK) {
            r = (int32_t)t;
            if (r == ZI_DATA_ERROR) {
                ZFREE(f_blens_bits, z, s->sub.trees.blens);
                s->mode = B_BAD;
            }
            LEAVE
        }
        s->sub.trees.index = 0;
        s->mode = B_DTREE;
        /* fall through */
    case B_DTREE:
        while (t = s->sub.trees.table, s->sub.trees.index < 258 + (t & 0x1f) + ((t >> 5) & 0x1f)) {
            zi_huft *h;
            uint32_t i, j, c;
            t = s->sub.trees.bb;
            NEEDBITS(t)
            h = s->sub.trees.tb + (b & g_zinf.mask[t]);
            t = h->bits;
            c = h->base;
            if (c < 16) {
                DUMPBITS(t)
                s->sub.trees.blens[s->sub.trees.index++] = c;
            } else {                                            /* c == 16..18 */
                i = c == 18 ? 7 : c - 14;
                j = c == 18 ? 11 : 3;
                NEEDBITS(t + i)
                DUMPBITS(t)
                j += b & g_zinf.mask[i];
                DUMPBITS(i)
                i = s->sub.trees.index;
                t = s->sub.trees.table;
                if (i + j > 258 + (t & 0x1f) + ((t >> 5) & 0x1f) || (c == 16 && i < 1)) {
                    ZFREE(f_blens_repeat, z, s->sub.trees.blens);
                    s->mode = B_BAD;
                    z->msg = g_zinf.msg_bl_repeat;
                    r = ZI_DATA_ERROR;
                    LEAVE
                }
                c = c == 16 ? s->sub.trees.blens[i - 1] : 0;
                do {
                    s->sub.trees.blens[i++] = c;
                } while (--j);
                s->sub.trees.index = i;
            }
        }
        s->sub.trees.tb = NULL;
        {
            uint32_t bl = 9, bd = 6;
            zi_huft *tl, *td;
            zi_codes *c;
            t = s->sub.trees.table;
            t = (uint32_t)E.blk_tdyn(257 + (t & 0x1f), 1 + ((t >> 5) & 0x1f), s->sub.trees.blens, &bl, &bd, &tl,
                                           &td, s->hufts, z);   /* 0x4f3774 (depth 0x70) */
            if (t != ZI_OK) {
                if (t == (uint32_t)ZI_DATA_ERROR) {
                    ZFREE(f_blens_dyn, z, s->sub.trees.blens);
                    s->mode = B_BAD;
                }
                r = (int32_t)t;
                LEAVE
            }
            if ((c = E.blk_cnew_dyn(bl, bd, tl, td, z)) == NULL) {   /* 0x4f379d (depth 0x60) */
                r = ZI_MEM_ERROR;
                LEAVE
            }
            s->sub.decode.codes = c;
        }
        ZFREE(f_blens_done, z, s->sub.trees.blens);             /* +0x0C: codes (+0x04) leaves it */
        s->mode = B_CODES;
        /* fall through */
    case B_CODES:
        UPDATE
        if ((r = zi_inflate_codes(s, z, r)) != ZI_STREAM_END) return zi_flush(s, z, r);   /* 0x4f37fd (depth 0x58) */
        r = ZI_OK;
        E.blk_cfree(s->sub.decode.codes, z);                   /* 0x4f381b (depth 0x54) */
        LOAD
        if (!s->last) {
            s->mode = B_TYPE;
            break;
        }
        s->mode = B_DRY;
        /* fall through */
    case B_DRY:
        FLUSH
        if (s->read != s->write) LEAVE
        s->mode = B_DONE;
        /* fall through */
    case B_DONE:
        r = ZI_STREAM_END;
        LEAVE
    case B_BAD:
        r = ZI_DATA_ERROR;
        LEAVE
    default:
        r = ZI_STREAM_ERROR;
        LEAVE
    }
}

/* FUN_004f3d30 / YSF_0052d7c0: inflate_blocks_free — reset, then window, hufts, the state */
int32_t zi_blocks_free(zi_blocks *s, zi_stream *z)
{
    E.bfree_breset(s, z, NULL);                                /* 0x4f3d3f (depth 0x18) */
    ZFREE(f_free_window, z, s->window);
    ZFREE(f_free_hufts, z, s->hufts);
    ZFREE(f_free_blocks, z, s);
    return ZI_OK;
}

/* FUN_004f3dc0 / YSF_0052d800: adler32 (BASE 65521, NMAX 5552, 16-byte unrolled); NULL buf → 1 */
uint32_t zi_adler32(uint32_t adler, const uint8_t *buf, uint32_t len)
{
    uint32_t s1 = adler & 0xffff, s2 = (adler >> 16) & 0xffff;
    int32_t k;
    if (buf == NULL) return 1;
    while (len > 0) {
        k = len < 5552 ? (int32_t)len : 5552;
        len -= (uint32_t)k;
        while (k >= 16) {
            for (int i = 0; i < 16; i++) { s1 += buf[i]; s2 += s1; }
            buf += 16;
            k -= 16;
        }
        if (k != 0) do {
            s1 += *buf++;
            s2 += s1;
        } while (--k);
        s1 %= 65521;
        s2 %= 65521;
    }
    return (s2 << 16) | s1;
}

/* FUN_004f3f10 / YSF_0052d920: zcalloc — calloc(items, size) (opaque unused) */
void *zi_zcalloc(void *opaque, uint32_t items, uint32_t size)
{
    return g_zinf_calls.crt_calloc(items, size);
}

/* FUN_004f3f30 / YSF_0052d940: zcfree */
void zi_zcfree(void *opaque, void *p)
{
    g_zinf_calls.crt_free(p);
}

/* ===== infcodes.c ===== */

enum { C_START, C_LEN, C_LENEXT, C_DIST, C_DISTEXT, C_COPY, C_LIT, C_WASH, C_END, C_BADCODE };

/* FUN_004f3f40 / YSF_0052d950: inflate_codes_new — calloc(1, 28): START, the bits and trees */
zi_codes *zi_codes_new(uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_stream *z)
{
    zi_codes *c = (zi_codes *)ZALLOC(a_codes, z, 1, sizeof(zi_codes));   /* (1, 28) */
    if (c != NULL) {
        c->lbits = (uint8_t)bl;
        c->dbits = (uint8_t)bd;
        c->mode = C_START;
        c->ltree = tl;
        c->dtree = td;
    }
    return c;
}

/* FUN_004f3f80 / YSF_0052d990: inflate_codes — literal / length / distance decode with the window copy; inflate_fast whenever
 * m >= 258 and n >= 10 at START */
int32_t zi_inflate_codes(zi_blocks *s, zi_stream *z, int32_t r)
{
    uint32_t j, e, b, k, n, m;
    zi_huft *t;
    const uint8_t *p;
    uint8_t *q, *f;
    zi_codes *c = s->sub.decode.codes;
    LOAD
    for (;;) switch (c->mode) {
    case C_START:
        if (m >= 258 && n >= 10) {
            UPDATE
            r = zi_fast(c->lbits, c->dbits, c->ltree, c->dtree, s, z);   /* 0x4f4028 (depth 0x38) */
            LOAD
            if (r != ZI_OK) {
                c->mode = r == ZI_STREAM_END ? C_WASH : C_BADCODE;
                break;
            }
        }
        c->sub.code.need = c->lbits;
        c->sub.code.tree = c->ltree;
        c->mode = C_LEN;
        /* fall through */
    case C_LEN:
        j = c->sub.code.need;
        NEEDBITS(j)
        t = c->sub.code.tree + (b & g_zinf.mask[j]);
        DUMPBITS(t->bits)
        e = t->exop;
        if (e == 0) {
            c->sub.lit = t->base;
            c->mode = C_LIT;
            break;
        }
        if (e & 16) {
            c->sub.copy.get = e & 15;
            c->len = t->base;
            c->mode = C_LENEXT;
            break;
        }
        if ((e & 64) == 0) {
            c->sub.code.need = e;
            c->sub.code.tree = t + t->base;
            break;
        }
        if (e & 32) {
            c->mode = C_WASH;
            break;
        }
        c->mode = C_BADCODE;
        z->msg = g_zinf.msg_lit_code;
        r = ZI_DATA_ERROR;
        LEAVE
    case C_LENEXT:
        j = c->sub.copy.get;
        NEEDBITS(j)
        c->len += b & g_zinf.mask[j];
        DUMPBITS(j)
        c->sub.code.need = c->dbits;
        c->sub.code.tree = c->dtree;
        c->mode = C_DIST;
        /* fall through */
    case C_DIST:
        j = c->sub.code.need;
        NEEDBITS(j)
        t = c->sub.code.tree + (b & g_zinf.mask[j]);
        DUMPBITS(t->bits)
        e = t->exop;
        if (e & 16) {
            c->sub.copy.get = e & 15;
            c->sub.copy.dist = t->base;
            c->mode = C_DISTEXT;
            break;
        }
        if ((e & 64) == 0) {
            c->sub.code.need = e;
            c->sub.code.tree = t + t->base;
            break;
        }
        c->mode = C_BADCODE;
        z->msg = g_zinf.msg_dist_code;
        r = ZI_DATA_ERROR;
        LEAVE
    case C_DISTEXT:
        j = c->sub.copy.get;
        NEEDBITS(j)
        c->sub.copy.dist += b & g_zinf.mask[j];
        DUMPBITS(j)
        c->mode = C_COPY;
        /* fall through */
    case C_COPY:
        /* q - dist below the window: wrapped by whole window sizes ("while": invalid distances too) — pointer
         * arithmetic as retail's (an address below the window, then added to) */
        f = (uint8_t *)((uintptr_t)q - c->sub.copy.dist);
        while ((uintptr_t)f < (uintptr_t)s->window) f = (uint8_t *)((uintptr_t)f + (uintptr_t)(s->end - s->window));
        while (c->len) {
            NEEDOUT
            OUTBYTE(*f++)
            if (f == s->end) f = s->window;
            c->len--;
        }
        c->mode = C_START;
        break;
    case C_LIT:
        NEEDOUT
        OUTBYTE(c->sub.lit)
        c->mode = C_START;
        break;
    case C_WASH:
        if (k > 7) {                                            /* return the unused byte */
            k -= 8;
            n++;
            p--;
        }
        FLUSH
        if (s->read != s->write) LEAVE
        c->mode = C_END;
        /* fall through */
    case C_END:
        r = ZI_STREAM_END;
        LEAVE
    case C_BADCODE:
        r = ZI_DATA_ERROR;
        LEAVE
    default:
        r = ZI_STREAM_ERROR;
        LEAVE
    }
}

/* FUN_004f4650 / YSF_0052e060: inflate_codes_free */
void zi_codes_free(zi_codes *c, zi_stream *z)
{
    ZFREE(f_codes, z, c);
}

/* ===== inftrees.c ===== */

/* FUN_004f4670 / YSF_0052e080: inflate_trees_bits — the code-length code (19 symbols, all simple) into hp */
int32_t zi_trees_bits(uint32_t *c, uint32_t *bb, zi_huft **tb, zi_huft *hp, zi_stream *z)
{
    int32_t r;
    uint32_t hn = 0;
    uint32_t *v = (uint32_t *)ZALLOC(a_bits_v, z, 19, 4);
    if (v == NULL) return ZI_MEM_ERROR;
    r = E.tbits_huft(c, 19, 19, NULL, NULL, tb, bb, hp, &hn, v);   /* 0x4f46c0 (depth 0x3c) */
    if (r == ZI_DATA_ERROR) {
        z->msg = g_zinf.msg_bl_over;
        ZFREE(f_bits_v_over, z, v);
        return r;
    }
    if (r == ZI_BUF_ERROR || *bb == 0) {
        z->msg = g_zinf.msg_bl_incomplete;
        r = ZI_DATA_ERROR;
    }
    ZFREE(f_bits_v, z, v);
    return r;
}

/* FUN_004f4720 / YSF_0052e130: huft_build — the decoding tables for code lengths b[0..n-1] (s simple values, then bases d / extra
 * bits e), into hp from *hn on (at most 1440 entries: else Z_DATA_ERROR); Z_BUF_ERROR for an incomplete code (unless
 * the longest is 1 bit). The table entry r is a local copied whole into each slot: its two pad bytes and (until the
 * first value) its base are never set — retail's stale stack (NOTES.md §huft pad); the port: 0 */
int32_t zi_huft_build(const uint32_t *b, uint32_t n, uint32_t s, const uint32_t *d, const uint32_t *e, zi_huft **t,
                      uint32_t *m, zi_huft *hp, uint32_t *hn, uint32_t *v)
{
    uint32_t a, c[16], f, i, j, mask, x[16], z;
    int32_t g, h, k, l, w, y;
    const uint32_t *p;
    uint32_t *vp, *xp;
    zi_huft *q, r, *u[15];

    E.huft_r0(&r);                                              /* retail's stale stack slots [esp+34h] / +38h */
    memset(c, 0, sizeof c);
    p = b; i = n;
    do {
        c[*p++]++;
    } while (--i);
    if (c[0] == n) {                                            /* all zero lengths */
        *t = NULL;
        *m = 0;
        return ZI_OK;
    }
    l = (int32_t)*m;
    for (j = 1; j <= 15; j++)
        if (c[j]) break;
    k = (int32_t)j;
    if ((uint32_t)l < j) l = (int32_t)j;
    for (i = 15; i; i--)
        if (c[i]) break;
    g = (int32_t)i;
    if ((uint32_t)l > i) l = (int32_t)i;
    *m = (uint32_t)l;

    for (y = 1 << j; j < i; j++, y <<= 1)
        if ((y -= (int32_t)c[j]) < 0) return ZI_DATA_ERROR;
    if ((y -= (int32_t)c[i]) < 0) return ZI_DATA_ERROR;
    c[i] += (uint32_t)y;

    x[1] = j = 0;
    p = c + 1; xp = x + 2;
    while (--i) *xp++ = (j += *p++);

    p = b; i = 0;
    do {
        if ((j = *p++) != 0) v[x[j]++] = i;
    } while (++i < n);
    n = x[g];

    x[0] = i = 0;
    vp = v;
    h = -1;
    w = -l;
    u[0] = NULL;
    q = NULL;
    z = 0;

    for (; k <= g; k++) {
        a = c[k];
        while (a--) {
            while (k > w + l) {                                 /* the tables up to this code's level */
                h++;
                w += l;
                z = (uint32_t)(g - w);
                z = z > (uint32_t)l ? (uint32_t)l : z;
                if ((f = 1u << (j = (uint32_t)(k - w))) > a + 1) {
                    f -= a + 1;
                    xp = c + k;
                    if (j < z)
                        while (++j < z) {
                            if ((f <<= 1) <= *++xp) break;
                            f -= *xp;
                        }
                }
                z = 1u << j;
                if (*hn + z > ZI_MANY) return ZI_DATA_ERROR;
                u[h] = q = hp + *hn;
                *hn += z;
                if (h) {                                        /* the link from the previous table */
                    x[h] = i;
                    r.bits = (uint8_t)l;
                    r.exop = (uint8_t)j;
                    j = i >> (w - l);
                    r.base = (uint32_t)(q - u[h - 1] - j);
                    u[h - 1][j] = r;
                } else
                    *t = q;
            }
            r.bits = (uint8_t)(k - w);
            if (vp >= v + n)
                r.exop = 128 + 64;                              /* out of values: invalid (r.base kept) */
            else if (*vp < s) {
                r.exop = (uint8_t)(*vp < 256 ? 0 : 32 + 64);
                r.base = *vp++;
            } else {
                r.exop = (uint8_t)(e[*vp - s] + 16 + 64);
                r.base = d[*vp++ - s];
            }
            f = 1u << (k - w);
            for (j = i >> w; j < z; j += f) q[j] = r;
            for (j = 1u << (k - 1); i & j; j >>= 1) i ^= j;
            i ^= j;
            mask = (1u << w) - 1;
            while ((i & mask) != x[h]) {
                h--;
                w -= l;
                mask = (1u << w) - 1;
            }
        }
    }
    return y != 0 && g != 1 ? ZI_BUF_ERROR : ZI_OK;
}

/* FUN_004f4bd0 / YSF_0052e5e0: inflate_trees_dynamic — literal/length then distance tables into hp (work area calloc(288, 4)) */
int32_t zi_trees_dynamic(uint32_t nl, uint32_t nd, uint32_t *c, uint32_t *bl, uint32_t *bd, zi_huft **tl,
                         zi_huft **td, zi_huft *hp, zi_stream *z)
{
    int32_t r;
    uint32_t hn = 0;
    uint32_t *v = (uint32_t *)ZALLOC(a_dyn_v, z, 288, 4);
    if (v == NULL) return ZI_MEM_ERROR;
    r = E.tdyn_huft_l(c, nl, 257, g_zinf.cplens, g_zinf.cplext, tl, bl, hp, &hn, v);   /* 0x4f4c31 (depth 0x3c) */
    if (r != ZI_OK || *bl == 0) {
        if (r == ZI_DATA_ERROR)
            z->msg = g_zinf.msg_ll_over;
        else if (r != ZI_MEM_ERROR) {
            z->msg = g_zinf.msg_ll_incomplete;
            r = ZI_DATA_ERROR;
        }
        ZFREE(f_dyn_v, z, v);
        return r;
    }
    r = E.tdyn_huft_d(c + nl, nd, 0, g_zinf.cpdist, g_zinf.cpdext, td, bd, hp, &hn, v);   /* 0x4f4c79 (depth 0x3c) */
    if (r != ZI_OK || (*bd == 0 && nl > 257)) {
        if (r == ZI_DATA_ERROR)
            z->msg = g_zinf.msg_d_over;
        else if (r == ZI_BUF_ERROR) {
            z->msg = g_zinf.msg_d_incomplete;
            r = ZI_DATA_ERROR;
        } else if (r != ZI_MEM_ERROR) {
            z->msg = g_zinf.msg_d_empty;
            r = ZI_DATA_ERROR;
        }
        ZFREE(f_dyn_v, z, v);
        return r;
    }
    ZFREE(f_dyn_v_ok, z, v);
    return ZI_OK;
}

/* FUN_004f4d30 / YSF_0052e740: inflate_trees_fixed — retail's .data tables (no z argument in retail's build: 4 pushed) */
int32_t zi_trees_fixed(uint32_t *bl, uint32_t *bd, zi_huft **tl, zi_huft **td)
{
    *bl = *g_zinf.fixed_bl;
    *bd = *g_zinf.fixed_bd;
    *tl = g_zinf.fixed_tl;
    *td = g_zinf.fixed_td;
    return ZI_OK;
}

/* ===== infutil.c ===== */

/* FUN_004f4d60 / YSF_0052e770: inflate_flush — window bytes read..write (or ..end, then from the window's start) to next_out, the
 * check over each part; Z_BUF_ERROR → Z_OK when anything moved */
int32_t zi_flush(zi_blocks *s, zi_stream *z, int32_t r)
{
    uint32_t n;
    uint8_t *p = z->next_out, *q = s->read;
    n = (uint32_t)((q <= s->write ? s->write : s->end) - q);
    if (n > z->avail_out) n = z->avail_out;
    if (n && r == ZI_BUF_ERROR) r = ZI_OK;
    z->avail_out -= n;
    z->total_out += n;
    if (s->checkfn != NULL) z->adler = s->check = g_zinf_calls.c_flush0(s->checkfn, s->check, q, n);
    memcpy(p, q, n);
    p += n;
    q += n;
    if (q == s->end) {
        q = s->window;
        if (s->write == s->end) s->write = s->window;
        n = (uint32_t)(s->write - q);
        if (n > z->avail_out) n = z->avail_out;
        if (n && r == ZI_BUF_ERROR) r = ZI_OK;
        z->avail_out -= n;
        z->total_out += n;
        if (s->checkfn != NULL) z->adler = s->check = g_zinf_calls.c_flush1(s->checkfn, s->check, q, n);
        memcpy(p, q, n);
        p += n;
        q += n;
    }
    z->next_out = p;
    s->read = q;
    return r;
}

/* ===== inffast.c ===== */

#define GRABBITS(j) { while (k < (j)) { b |= ((uint32_t)NEXTBYTE) << k; k += 8; } }
#define UNGRAB { cc = z->avail_in - n; cc = (k >> 3) < cc ? k >> 3 : cc; n += cc; p -= cc; k -= cc << 3; }

/* FUN_004f4e90 / YSF_0052e8a0: inflate_fast — the decode loop while m >= 258 and n >= 10 (no input / output checks inside); unused
 * whole bytes handed back (UNGRAB) on every exit */
int32_t zi_fast(uint32_t bl, uint32_t bd, zi_huft *tl, zi_huft *td, zi_blocks *s, zi_stream *z)
{
    zi_huft *t;
    uint32_t e, b, k, n, m, ml, md, cc, d;
    const uint8_t *p;
    uint8_t *q, *r;
    LOAD
    ml = g_zinf.mask[bl];
    md = g_zinf.mask[bd];
    do {
        GRABBITS(20)
        if ((e = (t = tl + (b & ml))->exop) == 0) {
            DUMPBITS(t->bits)
            *q++ = (uint8_t)t->base;
            m--;
            continue;
        }
        for (;;) {
            DUMPBITS(t->bits)
            if (e & 16) {
                e &= 15;
                cc = t->base + (b & g_zinf.mask[e]);
                DUMPBITS(e)
                GRABBITS(15)
                e = (t = td + (b & md))->exop;
                for (;;) {
                    DUMPBITS(t->bits)
                    if (e & 16) {
                        e &= 15;
                        GRABBITS(e)
                        d = t->base + (b & g_zinf.mask[e]);
                        DUMPBITS(e)
                        m -= cc;
                        r = (uint8_t *)((uintptr_t)q - d);
                        if ((uintptr_t)r < (uintptr_t)s->window) {
                            do {
                                r = (uint8_t *)((uintptr_t)r + (uintptr_t)(s->end - s->window));
                            } while ((uintptr_t)r < (uintptr_t)s->window);
                            e = (uint32_t)(s->end - r);
                            if (cc > e) {                       /* wrapped copy */
                                cc -= e;
                                do {
                                    *q++ = *r++;
                                } while (--e);
                                r = s->window;
                                do {
                                    *q++ = *r++;
                                } while (--cc);
                            } else {
                                *q++ = *r++; cc--;
                                *q++ = *r++; cc--;
                                do {
                                    *q++ = *r++;
                                } while (--cc);
                            }
                        } else {
                            *q++ = *r++; cc--;
                            *q++ = *r++; cc--;
                            do {
                                *q++ = *r++;
                            } while (--cc);
                        }
                        break;
                    } else if ((e & 64) == 0) {
                        t += t->base;
                        e = (t += (b & g_zinf.mask[e]))->exop;
                    } else {
                        z->msg = g_zinf.msg_dist_code;
                        UNGRAB
                        UPDATE
                        return ZI_DATA_ERROR;
                    }
                }
                break;
            }
            if ((e & 64) == 0) {
                t += t->base;
                if ((e = (t += (b & g_zinf.mask[e]))->exop) == 0) {
                    DUMPBITS(t->bits)
                    *q++ = (uint8_t)t->base;
                    m--;
                    break;
                }
            } else if (e & 32) {
                UNGRAB
                UPDATE
                return ZI_STREAM_END;
            } else {
                z->msg = g_zinf.msg_lit_code;
                UNGRAB
                UPDATE
                return ZI_DATA_ERROR;
            }
        }
    } while (m >= 258 && n >= 10);
    UNGRAB
    UPDATE
    return ZI_OK;
}
