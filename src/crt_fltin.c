/* crt_fltin.c — atof's string → double core (crt_fltin.h; docs/findings/msvc-crt.md "atof"). Transcribed from the asm /
 * IDA pseudocode of the four functions; the _LDBL12 arithmetic is crt_ld12.h's (the same inlined __ld12mul as printf's). */
#include "crt_fltin.h"
#include "crt_ld12.h"

int32_t *crt_errno(void);             /* crt_core.h (FUN_00501280) */
void crt_invalid_parameter(void);     /* crt_core.h (FUN_004fbee8) */

/* retail's tables (rhost binds them); the plain build has none — PORT-DEBT(crt-plain-defaults) covers it */
crt_fltin_refs g_crtfltin = { NULL, NULL, NULL };

/* FUN_0051fc33 / YSF_00543851 (__mtold12): manlen decimal digits (values, not characters; a rounded one may be 10) → ld12: ×10 + digit
 * on the 96-bit mantissa (__shl_12 ×2, __add_12, __shl_12, __add_12), then normalized: whole 16-bit words while the top
 * dword is 0, then bit by bit until bit 15 of the top dword (the 80-bit mantissa's MSB) is set; exponent 0x404e − shifts */
void crt_mtold12(const char *man, uint32_t manlen, uint8_t *ld12)
{
    uint16_t expn = 0x404eu;   /* LD_BIASM1 + 80 */
    s32(ld12, 0, 0);
    s32(ld12, 4, 0);
    s32(ld12, 8, 0);
    for (; manlen != 0; manlen--, man++) {
        uint8_t tmp[12];
        memcpy(tmp, ld12, 12);
        shl12(ld12);
        shl12(ld12);
        add12(ld12, tmp);
        shl12(ld12);
        s32(tmp, 0, (uint32_t)(int32_t)*man);   /* movsx */
        s32(tmp, 4, 0);
        s32(tmp, 8, 0);
        add12(ld12, tmp);
    }
    while (g32(ld12, 8) == 0) {
        const uint32_t md = g32(ld12, 4), lo = g32(ld12, 0);
        s32(ld12, 8, md >> 16);
        s32(ld12, 4, md << 16 | lo >> 16);
        s32(ld12, 0, lo << 16);
        expn = (uint16_t)(expn - 16u);
    }
    while (!(g32(ld12, 8) & 0x8000u)) {
        shl12(ld12);
        expn--;
    }
    s16(ld12, 10, expn);
}

/* _RoundMan (inlined twice into _ld12cvt): man = 3 dwords, MSB first; the round bit = bit `prec` (0 = the MSB of man[0]).
 * Set, with any bit below it set too (an exact tie is NOT rounded up: half down), → +1 at bit prec − 1, carried up through
 * the dwords. The bits below the round bit are cleared (the round bit itself stays: the caller shifts it out). Returns
 * the carry out of man[0] */
static int32_t round_man(uint32_t *man, int32_t prec)
{
    int32_t carry = 0;
    const int32_t w = prec / 32, sh = 31 - prec % 32;
    if ((1u << sh) & man[w]) {
        int32_t k = w;
        int tail_zero = (~(0xffffffffu << sh) & man[k]) == 0;
        while (tail_zero) {
            if (++k >= 3) goto done;
            tail_zero = man[k] == 0;
        }
        const int32_t b = prec - 1;
        int32_t i = b / 32;
        const uint32_t add = 1u << (31 - b % 32);
        uint32_t *p = &man[i];
        uint32_t s = *p + add;
        int c = s < *p || s < add;
        *p = s;
        while (--i >= 0 && c) {
            p = &man[i];
            s = *p + 1u;
            c = s < *p || *p == 0xffffffffu;
            *p = s;
        }
        carry = c;
    }
done:
    man[w] &= 0xffffffffu << sh;
    for (int32_t k = w + 1; k < 3; k++) man[k] = 0;
    return carry;
}

/* _ShrMan (inlined): man >>= n across the 3 dwords (n < 96), whole dwords first */
static void shr_man(uint32_t *man, int32_t n)
{
    const int32_t words = n / 32, bits = n % 32;
    uint32_t in = 0;
    for (int32_t k = 0; k < 3; k++) {
        const uint32_t v = man[k];
        const uint32_t out = ~(0xffffffffu << bits) & v;
        man[k] = in | (bits ? v >> bits : v);
        in = bits ? out << (32 - bits) : 0;
    }
    for (int32_t k = 2; k >= 0; k--) man[k] = k < words ? 0 : man[k - words];
}

/* FUN_0051f078 / YSF_00542dc9 (_ld12tod = _ld12cvt on the double's FpFormatDescriptor, .data 0x56d4d4): the 80-bit value's 64-bit
 * mantissa + the extension word (man[2] = ext << 16) rounded to 53 bits (round_man); zero exponent: 0 (a nonzero
 * mantissa flushed to 0: underflow); exponent below min − precision: 0 (underflow); ≤ min: a denormal (the unrounded
 * mantissa shifted by min − the exponent BEFORE the rounding's carry, rounded again, shifted by exp_width + 1:
 * underflow); ≥ max: INF (overflow); else normal. d[0] = the low dword, d[1] = the sign | exponent | high mantissa */
int32_t crt_ld12tod(const uint8_t *ld12, uint32_t *d)
{
    const int32_t *fmt = g_crtfltin.dblfmt;
    const int32_t f_max = fmt[0], f_min = fmt[1], f_prec = fmt[2], f_ew = fmt[3], f_width = fmt[4], f_bias = fmt[5];
    const uint16_t ew = g16(ld12, 10);
    const uint32_t sign = ew & 0x8000u;
    int32_t e = (int32_t)(ew & 0x7fffu) - 0x3fff;
    uint32_t man[3] = { g32(ld12, 6), g32(ld12, 2), (uint32_t)g16(ld12, 0) << 16 };
    uint32_t bexp;
    int32_t r;
    if (e == -0x3fff) {
        bexp = 0;
        if (man[0] == 0 && man[1] == 0 && man[2] == 0) {
            r = 0;
        } else {
            man[0] = man[1] = man[2] = 0;
            r = 2;
        }
    } else {
        const uint32_t saved[3] = { man[0], man[1], man[2] };
        const int32_t e0 = e;
        if (round_man(man, f_prec)) e++;
        if (e < f_min - f_prec) {
            man[0] = man[1] = man[2] = 0;
            bexp = 0;
            r = 2;
        } else if (e <= f_min) {
            man[0] = saved[0], man[1] = saved[1], man[2] = saved[2];
            shr_man(man, f_min - e0);
            round_man(man, f_prec);
            shr_man(man, f_ew + 1);
            bexp = 0;
            r = 2;
        } else if (e < f_max) {
            man[0] &= 0x7fffffffu;
            shr_man(man, f_ew);
            bexp = (uint32_t)(e + f_bias);
            r = 0;
        } else {
            man[0] = 0x80000000u, man[1] = 0, man[2] = 0;
            shr_man(man, f_ew);
            bexp = (uint32_t)(f_max + f_bias);
            r = 1;
        }
    }
    const uint32_t msw = man[0] | (sign ? 0x80000000u : 0) | bexp << (31 - f_ew);
    if (f_width == 64) {
        d[1] = msw;
        d[0] = man[1];
    } else if (f_width == 32) {
        d[0] = msw;
    }
    return r;
}

static inline int is19(char c) { return (uint8_t)(c - '1') <= 8u; }
static inline int is09(char c) { return c >= '0' && c <= '9'; }

/* FUN_0050fbbf / YSF_0053cad4 (__strgtold12_l): " \t\n\r" skipped, then retail's state machine — 0 start, 1 leading zeros, 2 after the
 * sign, 3 integer digits, 4 fraction digits, 5 a point first (a digit must follow), 6 after D / d / E / e, 7 the exponent's
 * sign, 8 its leading zeros, 9 its digits (capped at 5201), 11 a sign after the mantissa (the implicit E, when asked).
 * Up to 25 significant digits are kept (more: integer digits bump the exponent, fraction digits are dropped); with 25 the
 * 24th digit is bumped when IT is ≥ 5 (retail's quirk, not the 25th) and the 25th dropped; trailing zeros dropped. *end:
 * the first character not used (the start when nothing parsed, the D / E when its exponent is invalid). Decimal exponent
 * > 5200: INF (2); < −5200: 0 (1); else 10^exp by the tables. No digits: 4 (a zero with the sign seen) */
int32_t crt_strgtold12_l(uint8_t *ld12, const char **end, const char *s, int32_t mult12, int32_t scale, int32_t decpt,
                         int32_t implicit_e, const crt_localeinfo *loc)
{
    char man[25];
    char *mp = man;
    uint16_t sign = 0, mexp = 0;
    int32_t esign = 1, mlen = 0, found = 0, fracpt = 0, expfound = 0, eval = 0, exp = 0, r = 0;
    uint32_t w0, w2;
    uint16_t xw;
    if (loc == NULL) {
        *crt_errno() = 22;
        crt_invalid_parameter();
        return 0;
    }
    const char dp = crt_fltin_decpt(loc);
    const char *p = s, *start = s, *stop;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    int32_t st = 0;
    for (;;) {
        char c = *p++;
        switch (st) {
        case 0:
            if (is19(c)) { st = 3; p--; continue; }
            if (c == dp) { st = 5; continue; }
            if (c == '+') { sign = 0; st = 2; continue; }
            if (c == '-') { sign = 0x8000u; st = 2; continue; }
            if (c == '0') { st = 1; continue; }
            stop = p - 1;
            goto out;
        case 1:
            found = 1;
            if (is19(c)) { st = 3; p--; continue; }
            if (c == dp) { st = 4; continue; }
            if (c == '+' || c == '-') { p--; st = 11; continue; }
            if (c == '0') { st = 1; continue; }
            goto exp_letter;
        case 2:
            if (is19(c)) { st = 3; p--; continue; }
            if (c == dp) { st = 5; continue; }
            if (c == '0') { st = 1; continue; }
            stop = start;
            goto out;
        case 3:
            found = 1;
            while (is09(c)) {
                if (mlen >= 25) exp++;
                else {
                    mlen++;
                    *mp++ = (char)(c - '0');
                }
                c = *p++;
            }
            if (c == dp) { st = 4; continue; }
            goto sign_or_letter;
        case 4:
            found = 1;
            fracpt = 1;
            if (mlen == 0) {
                while (c == '0') {
                    exp--;
                    c = *p++;
                }
            }
            while (is09(c)) {
                if (mlen < 25) {
                    mlen++;
                    *mp++ = (char)(c - '0');
                    exp--;
                }
                c = *p++;
            }
        sign_or_letter:
            if (c == '+' || c == '-') { p--; st = 11; continue; }
        exp_letter:
            if (c == 'D' || c == 'E' || c == 'd' || c == 'e') { st = 6; continue; }
            stop = p - 1;
            goto out;
        case 5:
            fracpt = 1;
            if (!is09(c)) { stop = start; goto out; }
            st = 4;
            p--;
            continue;
        case 6:
            start = p - 2;
            if (is19(c)) { st = 9; p--; continue; }
            if (c == '+') { st = 7; continue; }
            if (c == '-') { esign = -1; st = 7; continue; }
            if (c == '0') { st = 8; continue; }
            stop = start;
            goto out;
        case 7:
            if (is19(c)) { st = 9; p--; continue; }
            if (c == '0') { st = 8; continue; }
            stop = start;
            goto out;
        case 8:
            expfound = 1;
            while (c == '0') c = *p++;
            if (!is19(c)) { stop = p - 1; goto out; }
            st = 9;
            p--;
            continue;
        case 9:
            expfound = 1;
            eval = 0;
            while (is09(c)) {
                eval = 10 * eval + c - '0';
                if (eval > 5200) {
                    eval = 5201;
                    break;
                }
                c = *p++;
            }
            while (is09(c)) c = *p++;
            stop = p - 1;
            goto out;
        case 11:
            if (implicit_e) {
                start = p - 1;
                if (c == '+') { st = 7; continue; }
                if (c == '-') { esign = -1; st = 7; continue; }
            }
            stop = p - 1;
            goto out;
        default:
            continue;
        }
    }
out:
    *end = stop;
    if (!found) {
        r = 4;
        goto zero;
    }
    if (mlen > 24) {
        if (man[23] >= 5) man[23]++;
        mp--;
        exp++;
        mlen = 24;
    }
    if (mlen == 0) goto zero;
    while (*--mp == 0) {
        mlen--;
        exp++;
    }
    crt_mtold12(man, (uint32_t)mlen, ld12);
    int32_t e = exp + (esign < 0 ? -eval : eval);
    if (!expfound) e += scale;
    if (!fracpt) e -= decpt;
    if (e > 5200) {
        xw = 0, w0 = 0, w2 = 0x80000000u, mexp = 0x7fffu;
        r = 2;
        goto store;
    }
    if (e < -5200) {
        r = 1;
        goto zero;
    }
    ld12_multtenpow12(ld12, e, mult12, g_crtfltin.pow10pos, g_crtfltin.pow10neg);
    xw = g16(ld12, 0), w0 = g32(ld12, 2), w2 = g32(ld12, 6), mexp = g16(ld12, 10);
    goto store;
zero:
    xw = 0, w0 = 0, w2 = 0, mexp = 0;
store:
    s16(ld12, 0, xw);
    s16(ld12, 10, (uint16_t)(sign | mexp));
    s32(ld12, 2, w0);
    s32(ld12, 6, w2);
    return r;
}

/* FUN_0050f425 / YSF_0053c975 (_fltin2): __strgtold12_l (mult12 0, implicit E off) then _ld12tod; flags 0x200 no digits (dval +0), 0x80
 * overflow (either step), 0x100 underflow (either step); nbytes = the characters used. len is not used (retail's too) */
crt_flt *crt_fltin2(crt_flt *flt, const char *s, int32_t len, int32_t scale, int32_t decpt, const crt_localeinfo *loc)
{
    (void)len, (void)scale, (void)decpt;   /* _fltin2 passes 0, 0 to __strgtold12_l whatever it is given */
    uint8_t ld12[12];
    const char *e;
    uint32_t d[2];
    int32_t fl = 0;
    const int32_t r = crt_strgtold12_l(ld12, &e, s, 0, 0, 0, 0, loc);
    if (r & 4) {
        fl = 0x200;
        d[0] = d[1] = 0;
    } else {
        const int32_t c = crt_ld12tod(ld12, d);
        if ((r & 2) || c == 1) fl = 0x80;
        if ((r & 1) || c == 2) fl |= 0x100;
    }
    flt->nbytes = (int32_t)(e - s);
    memcpy(&flt->dval, d, 8);
    flt->flags = fl;
    return flt;
}
