/* crt_ld12.h — the MSVC 2008 CRT's _LDBL12 arithmetic (12 bytes: a 16-bit extension word, the 64-bit mantissa, the 16-bit
 * sign | exponent), shared by printf's $I10_OUTPUT (crt_fltcvt.c) and atof's __strgtold12_l (crt_fltin.c): retail inlines
 * __shl_12 / __shr_12 / __add_12 / __ld12mul / __multtenpow12 into both (the two inlined __ld12mul copies are the same
 * code: 0x520592's and 0x50fbbf's). Integer arithmetic only. Pure C (host tests include it). */
#pragma once
#include <stdint.h>
#include <string.h>

static inline uint16_t g16(const uint8_t *p, int o) { uint16_t v; memcpy(&v, p + o, 2); return v; }
static inline uint32_t g32(const uint8_t *p, int o) { uint32_t v; memcpy(&v, p + o, 4); return v; }
static inline void s16(uint8_t *p, int o, uint16_t v) { memcpy(p + o, &v, 2); }
static inline void s32(uint8_t *p, int o, uint32_t v) { memcpy(p + o, &v, 4); }
static inline void shl12(uint8_t *p)   /* __shl_12 (inlined) */
{
    uint32_t lo = g32(p, 0), md = g32(p, 4), hi = g32(p, 8);
    s32(p, 0, lo << 1);
    s32(p, 4, md << 1 | lo >> 31);
    s32(p, 8, hi << 1 | md >> 31);
}
static inline void shr12(uint8_t *p)   /* __shr_12 (inlined) */
{
    uint32_t lo = g32(p, 0), md = g32(p, 4), hi = g32(p, 8);
    s32(p, 8, hi >> 1);
    s32(p, 4, md >> 1 | hi << 31);
    s32(p, 0, lo >> 1 | md << 31);
}
static inline void add12(uint8_t *x, const uint8_t *y)   /* __add_12 (inlined): 96-bit, the top carry dropped */
{
    uint32_t a = g32(x, 0), b = g32(y, 0), r = a + b;
    s32(x, 0, r);
    if (r < a || r < b) {
        uint32_t m = g32(x, 4) + 1u;
        s32(x, 4, m);
        if (m == 0) s32(x, 8, g32(x, 8) + 1u);
    }
    a = g32(x, 4), b = g32(y, 4), r = a + b;
    s32(x, 4, r);
    if (r < a || r < b) s32(x, 8, g32(x, 8) + 1u);
    s32(x, 8, g32(x, 8) + g32(y, 8));
}
static inline void put_inf12(uint8_t *x, uint16_t sign)
{
    s32(x, 8, sign ? 0xffff8000u : 0x7fff8000u);
    s32(x, 4, 0);
    s32(x, 0, 0);
}
static inline void put_zero12(uint8_t *x)
{
    s32(x, 8, 0);
    s32(x, 4, 0);
    s32(x, 0, 0);
}
static inline int iszero12(const uint8_t *x) { return (g32(x, 8) & 0x7fffffffu) == 0 && g32(x, 4) == 0 && g32(x, 0) == 0; }

/* __ld12mul (inlined twice into $I10_OUTPUT): x *= y, the 5×5 16-bit partial products of the 80-bit operands into a
 * 96-bit mantissa, normalized, round-half-even on the extension word, exponent over- / underflow → ±INF / 0 */
static inline void ld12mul(uint8_t *x, const uint8_t *y)
{
    uint8_t t[16] = { 0 };   /* tempman (12 bytes; the carry word of the last row lands at +12: never set) */
    uint16_t ex = g16(x, 10), ey = g16(y, 10);
    const uint16_t sign = (uint16_t)((ex ^ ey) & 0x8000u);
    ex &= 0x7fffu;
    ey &= 0x7fffu;
    uint16_t es = (uint16_t)(ex + ey);
    if (ex == 0x7fffu || ey == 0x7fffu || es > 0xbffdu) {
        put_inf12(x, sign);
        return;
    }
    if (es <= 0x3fbfu) {
        put_zero12(x);
        return;
    }
    if (ex == 0) {
        es++;
        if (iszero12(x)) {
            s16(x, 10, 0);
            return;
        }
    }
    if (ey == 0) {
        es++;
        if (iszero12(y)) {
            put_zero12(x);
            return;
        }
    }
    for (int i = 0, roffs = 0; i < 5; i++, roffs += 2)
        for (int j = 5 - i, poffs = 2 * i, qoffs = 8; j > 0; j--, poffs += 2, qoffs -= 2) {
            const uint32_t prod = (uint32_t)g16(x, poffs) * g16(y, qoffs);
            const uint32_t r = g32(t, roffs), s = r + prod;
            s32(t, roffs, s);
            if (s < r || s < prod) s16(t, roffs + 4, (uint16_t)(g16(t, roffs + 4) + 1u));
        }
    int16_t e = (int16_t)(es - 0x3ffeu);
    while (e > 0 && !(g32(t, 8) & 0x80000000u)) {
        shl12(t);
        e--;
    }
    if (e <= 0) {
        e--;
        int sticky = 0;
        while (e < 0) {
            if (t[0] & 1) sticky++;
            shr12(t);
            e++;
        }
        if (sticky) t[0] |= 1;
    }
    if (g16(t, 0) > 0x8000u || (g32(t, 0) & 0x1ffffu) == 0x18000u) {
        if (g32(t, 2) == 0xffffffffu) {
            s32(t, 2, 0);
            if (g32(t, 6) == 0xffffffffu) {
                s32(t, 6, 0);
                if (g16(t, 10) == 0xffffu) {
                    s16(t, 10, 0x8000u);
                    e++;
                } else {
                    s16(t, 10, (uint16_t)(g16(t, 10) + 1u));
                }
            } else {
                s32(t, 6, g32(t, 6) + 1u);
            }
        } else {
            s32(t, 2, g32(t, 2) + 1u);
        }
    }
    if ((uint16_t)e < 0x7fffu) {
        s16(x, 0, g16(t, 2));
        s32(x, 2, g32(t, 4));
        s32(x, 6, g32(t, 8));
        s16(x, 10, (uint16_t)((uint16_t)e | sign));
    } else {
        put_inf12(x, sign);
    }
}

/* __multtenpow12 (inlined): x *= 10^pow, the table rows of 7 per octal digit of |pow| (pos / neg: retail's _pow10pos
 * 0x56d508 / _pow10neg 0x56d668; base − 96 + 84·k + 12·digit); mult12 = 0 clears x's extension word first (atof's
 * call; printf's passes 1). An entry whose extension word is ≥ 0x8000 is used with its low mantissa dword less one (the
 * "unround" copy) */
static inline void ld12_multtenpow12(uint8_t *x, int32_t pow, int32_t mult12, const uint8_t *pos, const uint8_t *neg)
{
    const uint8_t *tab = pos;
    if (pow == 0) return;
    if (pow < 0) {
        pow = -pow;
        tab = neg;
    }
    if (!mult12) s16(x, 0, 0);
    int32_t row = -96;
    while (pow != 0) {
        row += 84;
        const int32_t last3 = pow & 7;
        pow >>= 3;
        if (last3 == 0) continue;
        const uint8_t *py = tab + row + 12 * last3;
        uint8_t unround[12];
        if (g16(py, 0) >= 0x8000u) {
            memcpy(unround, py, 12);
            s32(unround, 2, g32(unround, 2) - 1u);
            py = unround;
        }
        ld12mul(x, py);
    }
}
