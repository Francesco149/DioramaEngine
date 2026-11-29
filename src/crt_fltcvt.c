/* crt_fltcvt.c — the MSVC 2008 CRT's float conversion for printf (docs/findings/msvc-crt.md "printf's floats"): the
 * _cfltcvt_tab entries (_cfltcvt_l / _cfltcvt, _cropzeros(_l), _forcdecpt(_l), _positive), the %e / %f / %g / %a
 * converters (_cftoe(_l) / _cftoe2_l, _cftof(_l) / _cftof2_l, _cftog(_l), _cftoa(_l)), _fltout2 / _fptostr / __dtold and
 * $I10_OUTPUT (the 80-bit → 17-digit decimal conversion: __multtenpow12 / __ld12mul inlined, integer arithmetic only).
 * The power-of-ten tables are retail's .data (g_crtflt, rhost binds them); the plain build has none (NULL: no retail
 * bytes in source) — PORT-DEBT(crt-plain-defaults) covers it. */
#include "crt_stdio.h"

#include <string.h>

crt_fltcvt_refs g_crtflt = {
    NULL, NULL,   /* _pow10pos / _pow10neg: retail's (bound) */
    NULL,         /* _outputformat (bound; NULL = three-digit exponents) */
    "1#SNAN", "1#IND", "1#INF", "1#QNAN", "e+000",
};

/* ---- _LDBL12 helpers (12 bytes: a 16-bit extension word, the 64-bit mantissa, the 16-bit sign | exponent) ---- */
static inline uint16_t g16(const uint8_t *p, int o) { uint16_t v; memcpy(&v, p + o, 2); return v; }
static inline uint32_t g32(const uint8_t *p, int o) { uint32_t v; memcpy(&v, p + o, 4); return v; }
static inline void s16(uint8_t *p, int o, uint16_t v) { memcpy(p + o, &v, 2); }
static inline void s32(uint8_t *p, int o, uint32_t v) { memcpy(p + o, &v, 4); }
static void shl12(uint8_t *p)   /* __shl_12 (inlined) */
{
    uint32_t lo = g32(p, 0), md = g32(p, 4), hi = g32(p, 8);
    s32(p, 0, lo << 1);
    s32(p, 4, md << 1 | lo >> 31);
    s32(p, 8, hi << 1 | md >> 31);
}
static void shr12(uint8_t *p)   /* __shr_12 (inlined) */
{
    uint32_t lo = g32(p, 0), md = g32(p, 4), hi = g32(p, 8);
    s32(p, 8, hi >> 1);
    s32(p, 4, md >> 1 | hi << 31);
    s32(p, 0, lo >> 1 | md << 31);
}
static void add12(uint8_t *x, const uint8_t *y)   /* __add_12 (inlined): 96-bit, the top carry dropped */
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
static void put_inf12(uint8_t *x, uint16_t sign)
{
    s32(x, 8, sign ? 0xffff8000u : 0x7fff8000u);
    s32(x, 4, 0);
    s32(x, 0, 0);
}
static void put_zero12(uint8_t *x)
{
    s32(x, 8, 0);
    s32(x, 4, 0);
    s32(x, 0, 0);
}
static int iszero12(const uint8_t *x) { return (g32(x, 8) & 0x7fffffffu) == 0 && g32(x, 4) == 0 && g32(x, 0) == 0; }

/* __ld12mul (inlined twice into $I10_OUTPUT): x *= y, the 5×5 16-bit partial products of the 80-bit operands into a
 * 96-bit mantissa, normalized, round-half-even on the extension word, exponent over- / underflow → ±INF / 0 */
static void ld12mul(uint8_t *x, const uint8_t *y)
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

/* __multtenpow12 (inlined, mult12 = 1): x *= 10^pow, the table rows of 7 per octal digit of |pow|; an entry whose
 * extension word is ≥ 0x8000 is used with its low mantissa dword less one (the "unround" copy) */
static void multtenpow12(uint8_t *x, int32_t pow)
{
    const uint8_t *tab = g_crtflt.pow10pos;
    if (pow == 0) return;
    if (pow < 0) {
        pow = -pow;
        tab = g_crtflt.pow10neg;
    }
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

static void fos_zero(crt_fos *fos, uint16_t sign)
{
    fos->exp = 0;
    fos->manlen = 1;
    fos->sign = sign != 0x8000u ? ' ' : '-';
    fos->man[0] = '0';
    fos->man[1] = 0;
}

/* FUN_00520592 ($I10_OUTPUT): ld (by value) → fos: sign, decimal exponent, up to 21 rounded significant digits (flags
 * bit 0 = SO_FFORMAT: ndigits counts after the point). Returns 1 a number, 0 INF / IND / NaN ("1#INF" …, exp 1). */
int32_t crt_i10_output(uint32_t manlo, uint32_t manhi, uint16_t expw, int32_t ndigits, uint32_t flags, crt_fos *fos)
{
    static const uint8_t tenth[12] = { 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xfb, 0x3f };   /* 0.1 */
    const uint16_t sign = (uint16_t)(expw & 0x8000u), expn = (uint16_t)(expw & 0x7fffu);
    fos->sign = sign ? '-' : ' ';
    if (expn == 0 && manhi == 0 && manlo == 0) {
        fos_zero(fos, sign);
        return 1;
    }
    if (expn == 0x7fffu) {
        const char *s;
        int len;
        fos->exp = 1;
        if ((manhi != 0x80000000u || manlo != 0) && !(manhi & 0x40000000u)) {
            s = g_crtflt.snan, len = 6;
        } else if (sign && manhi == 0xc0000000u) {
            if (manlo == 0) s = g_crtflt.ind, len = 5;
            else s = g_crtflt.qnan, len = 6;
        } else if (manhi == 0x80000000u && manlo == 0) {
            s = g_crtflt.inf, len = 5;
        } else {
            s = g_crtflt.qnan, len = 6;
        }
        if (crt_strcpy_s(fos->man, 22, s) != 0) crt_invoke_watson();
        fos->manlen = (char)len;
        return 0;
    }
    int16_t nexp10 = (int16_t)(((int32_t)(((uint32_t)expn >> 8) + (manhi >> 24) * 2u) * 77 + (int32_t)expn * 0x4d10 -
                                0x134312f4) >> 16);
    uint8_t ld[12];
    s16(ld, 0, 0);
    s32(ld, 2, manlo);
    s32(ld, 6, manhi);
    s16(ld, 10, expn);
    multtenpow12(ld, -nexp10);
    if (g16(ld, 10) >= 0x3fffu) {
        nexp10++;
        ld12mul(ld, tenth);
    }
    fos->exp = nexp10;
    if (flags & 1) {
        ndigits += nexp10;
        if (ndigits <= 0) {
            fos_zero(fos, sign);
            return 1;
        }
    }
    if (ndigits > 21) ndigits = 21;
    int32_t shift = (int32_t)g16(ld, 10) - 0x3ffe;
    s16(ld, 10, 0);
    for (int i = 0; i < 8; i++) shl12(ld);
    if (shift < 0) {
        for (int32_t n = (uint8_t)-shift; n > 0; n--) shr12(ld);
    }
    char *const man = fos->man;
    char *p = man;
    for (int32_t k = ndigits + 1; k > 0; k--) {   /* ld *= 10: the integer part lands in the top byte */
        uint8_t tmp[12];
        memcpy(tmp, ld, 12);
        shl12(ld);
        shl12(ld);
        add12(ld, tmp);
        shl12(ld);
        *p++ = (char)(ld[11] + '0');
        ld[11] = 0;
    }
    p--;
    if (*p >= '5') {
        for (p--; p >= man && *p == '9'; p--) *p = '0';
        if (p < man) {
            p++;
            fos->exp++;
        }
        ++*p;
    } else {
        for (p--; p >= man && *p == '0'; p--) {}
        if (p < man) {
            fos_zero(fos, sign);
            return 1;
        }
    }
    fos->manlen = (char)(p - man + 1);
    man[(uint8_t)fos->manlen] = 0;
    return 1;
}

/* FUN_0051c1e0 (__dtold): a double → the 80-bit layout (explicit integer bit; a denormal normalized, its exponent from
 * 0x3c01 down; ±0 keeps the sign) */
void crt_dtold(uint32_t *ld, const uint32_t *dbl)
{
    const uint16_t top = (uint16_t)(dbl[1] >> 16);
    const uint16_t exp = (uint16_t)((top >> 4) & 0x7ffu), sign = (uint16_t)(top & 0x8000u);
    const uint32_t manhi = dbl[1] & 0xfffffu, manlo = dbl[0];
    uint32_t msb = 0x80000000u;
    uint16_t ldexp;
    if (exp == 0) {
        if (manhi == 0 && manlo == 0) {
            ld[1] = 0;
            ld[0] = 0;
            memcpy((uint8_t *)ld + 8, &sign, 2);
            return;
        }
        ldexp = 0x3c01u;
        msb = 0;
    } else if (exp == 0x7ffu) {
        ldexp = 0x7fffu;
    } else {
        ldexp = (uint16_t)(exp + 0x3c00u);
    }
    uint32_t hi = msb | manhi << 11 | manlo >> 21, lo = manlo << 11;
    for (;;) {
        ld[0] = lo;
        ld[1] = hi;
        if (hi & 0x80000000u) break;
        hi = hi << 1 | lo >> 31;
        lo <<= 1;
        ldexp--;
    }
    const uint16_t w = (uint16_t)(ldexp | sign);
    memcpy((uint8_t *)ld + 8, &w, 2);
}

/* FUN_0051c298 (_fltout2): the double's 17 significant digits ($I10_OUTPUT, no F format) → flt, the digits copied into
 * resultstr (strcpy_s: _invoke_watson on failure) */
crt_strflt *crt_fltout2(uint32_t lo, uint32_t hi, crt_strflt *flt, char *resultstr, uint32_t size)
{
    const uint32_t x[2] = { lo, hi };
    uint32_t ld[3] = { 0, 0, 0 };
    crt_fos fos;
    crt_dtold(ld, x);
    flt->flag = crt_i10_output(ld[0], ld[1], (uint16_t)ld[2], 17, 0, &fos);
    flt->sign = (int8_t)fos.sign;
    flt->decpt = fos.exp;
    if (crt_strcpy_s(resultstr, size, fos.man) != 0) crt_invoke_watson();
    flt->mantissa = resultstr;
    return flt;
}

/* FUN_0051c121 (_fptostr): '0' + `digits` digits of the mantissa (zeros past its end) into buf, rounded half up on the
 * next digit; a carry into the leading '0' bumps decpt, else the '0' is dropped. EINVAL / ERANGE (too small) reported. */
int32_t crt_fptostr(char *buf, uint32_t size, int32_t digits, crt_strflt *pflt)
{
    const char *mantissa = pflt->mantissa;
    int32_t err;
    if (buf == NULL || size == 0) {
        err = CRT_EINVAL;
        goto fail;
    }
    *buf = 0;
    if (size <= (uint32_t)((digits > 0 ? digits : 0) + 1)) {
        err = CRT_ERANGE;
        goto fail;
    }
    char *p = buf;
    *p++ = '0';
    while (digits > 0) {
        *p++ = *mantissa ? *mantissa++ : '0';
        digits--;
    }
    *p = 0;
    if (digits >= 0 && *mantissa >= '5') {
        while (*--p == '9') *p = '0';
        ++*p;
    }
    if (*buf == '1') pflt->decpt++;
    else crt_memcpy(buf, buf + 1, crt_strlen(buf + 1) + 1);
    return 0;
fail:
    *crt_errno() = err;
    crt_invalid_parameter();
    return err;
}

/* FUN_00501b9e (_shift; usercall EAX s, EDI n): s moved n bytes up (memmove, its NUL included) */
static void shift(char *s, int32_t n)
{
    if (n) crt_memcpy(s + n, s, crt_strlen(s) + 1);
}
static char decimal_point(const crt_locupd *lu) { return *lu->loc.locinfo->lconv[0]; }

/* FUN_00501be3 (_cftoe2_l; usercall EAX buf): the digits _fptostr left at buf (+ sign / point room) laid out as
 * d.ddde+XXX (g_fmt: a %g call, the digits not yet shifted); _outputformat bit 0 drops the exponent's leading 0 */
static int32_t cftoe2_l(char *buf, uint32_t size, int32_t ndec, int32_t caps, crt_strflt *pflt, int8_t g_fmt,
                        const crt_localeinfo *loc)
{
    crt_locupd lu;
    int32_t err;
    crt_locale_update(&lu, loc);
    if (buf == NULL || size == 0) {
        err = CRT_EINVAL;
        goto fail;
    }
    if (size <= (uint32_t)((ndec > 0 ? ndec : 0) + 9)) {
        err = CRT_ERANGE;
        goto fail;
    }
    if (g_fmt) shift(&buf[pflt->sign == '-'], ndec > 0);
    char *p = buf;
    if (pflt->sign == '-') {
        *buf = '-';
        p = buf + 1;
    }
    if (ndec > 0) {
        *p = p[1];
        p++;
        *p = decimal_point(&lu);
    }
    p += ndec + (g_fmt == 0);
    if (crt_strcpy_s(p, size == 0xffffffffu ? 0xffffffffu : (uint32_t)(buf + size - p), g_crtflt.exp0) != 0)
        crt_invoke_watson();
    char *const q = p + 2;
    if (caps) *p = 'E';
    p++;
    if (*pflt->mantissa != '0') {
        int32_t e = pflt->decpt - 1;
        if (e < 0) {
            e = -e;
            *p = '-';
        }
        p++;
        if (e >= 100) {
            *p = (char)(*p + e / 100);
            e %= 100;
        }
        p++;
        if (e >= 10) {
            *p = (char)(*p + e / 10);
            e %= 10;
        }
        p[1] = (char)(p[1] + e);
    }
    if (g_crtflt.outputformat && (*g_crtflt.outputformat & 1) && *q == '0') crt_memcpy(q, q + 1, 3);
    crt_locale_update_end(&lu);
    return 0;
fail:
    *crt_errno() = err;
    crt_invalid_parameter();
    crt_locale_update_end(&lu);
    return err;
}

/* FUN_00501d52 (_cftoe_l): %e — ndec + 1 significant digits */
int32_t crt_cftoe_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps, const crt_localeinfo *loc)
{
    crt_strflt flt;
    char mant[24];
    crt_fltout2(dbl[0], dbl[1], &flt, mant, 22);
    if (buf == NULL || size == 0) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    const int32_t neg = flt.sign == '-', pt = ndec > 0;
    const int32_t r = crt_fptostr(&buf[neg + pt], size == 0xffffffffu ? 0xffffffffu : size - (uint32_t)neg - (uint32_t)pt,
                                  ndec + 1, &flt);
    if (r != 0) {
        *buf = 0;
        return r;
    }
    return cftoe2_l(buf, size, ndec, caps, &flt, 0, loc);
}
int32_t crt_cftoe(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps)   /* FUN_00501e22 */
{
    return crt_cftoe_l(dbl, buf, size, ndec, caps, NULL);
}

/* FUN_005021d5 (_cftof2_l; usercall EAX pflt, ECX buf): the digits _fptostr left at buf laid out as ddd.ddd (leading
 * "0." and zeros for a value below 1; g_fmt: a %g call) */
static int32_t cftof2_l(crt_strflt *pflt, char *buf, uint32_t size, int32_t ndec, int8_t g_fmt, const crt_localeinfo *loc)
{
    crt_locupd lu;
    const int32_t decpt = pflt->decpt - 1;
    crt_locale_update(&lu, loc);
    if (buf == NULL || size == 0) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        crt_locale_update_end(&lu);
        return CRT_EINVAL;
    }
    if (g_fmt && decpt == ndec) {
        char *z = &buf[decpt + (pflt->sign == '-')];
        z[0] = '0';
        z[1] = 0;
    }
    char *p = buf;
    if (pflt->sign == '-') {
        *buf = '-';
        p = buf + 1;
    }
    if (pflt->decpt > 0) {
        p += pflt->decpt;
    } else {
        shift(p, 1);
        *p++ = '0';
    }
    if (ndec > 0) {
        shift(p, 1);
        *p++ = decimal_point(&lu);
        if (pflt->decpt < 0) {
            const int32_t n = -pflt->decpt;
            if (g_fmt || ndec >= n) ndec = n;
            shift(p, ndec);
            crt_memset(p, '0', (uint32_t)ndec);
        }
    }
    crt_locale_update_end(&lu);
    return 0;
}

/* FUN_005022cc (_cftof_l): %f — ndec digits after the point */
int32_t crt_cftof_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, const crt_localeinfo *loc)
{
    crt_strflt flt;
    char mant[24];
    crt_fltout2(dbl[0], dbl[1], &flt, mant, 22);
    if (buf == NULL || size == 0) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    const int32_t neg = flt.sign == '-';
    const int32_t r = crt_fptostr(&buf[neg], size == 0xffffffffu ? size : size - (uint32_t)neg, ndec + flt.decpt, &flt);
    if (r != 0) {
        *buf = 0;
        return r;
    }
    return cftof2_l(&flt, buf, size, ndec, 0, loc);
}
int32_t crt_cftof(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec)   /* FUN_00502387 */
{
    return crt_cftof_l(dbl, buf, size, ndec, NULL);
}

/* FUN_005023a4 (_cftog_l): %g — ndec significant digits; exponent form below 1e-4 or from 10^ndec (after rounding),
 * else fixed (one digit dropped when the rounding carried into a new leading digit) */
int32_t crt_cftog_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps, const crt_localeinfo *loc)
{
    crt_strflt flt;
    char mant[24];
    crt_fltout2(dbl[0], dbl[1], &flt, mant, 22);
    if (buf == NULL || size == 0) {
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    const int32_t magnitude = flt.decpt - 1, neg = flt.sign == '-';
    char *p = buf + neg;
    const int32_t r = crt_fptostr(p, size == 0xffffffffu ? size : size - (uint32_t)neg, ndec, &flt);
    if (r != 0) {
        *buf = 0;
        return r;
    }
    const int32_t m = flt.decpt - 1;
    const int round_expansion = magnitude < m;
    if (m < -4 || m >= ndec) return cftoe2_l(buf, size, ndec, caps, &flt, 1, loc);
    if (round_expansion) p[crt_strlen(p) - 1] = 0;
    return cftof2_l(&flt, buf, size, ndec, 1, loc);
}
int32_t crt_cftog(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps)   /* FUN_0050249e */
{
    return crt_cftog_l(dbl, buf, size, ndec, caps, NULL);
}

/* FUN_00501e42 (_cftoa_l): %a — 0x1.hhhp±d (a denormal 0x0.hhh with exponent −1022, zero p+0), ndec hex digits rounded
 * up on a dropped nibble above 8; INF / NaN through _cftoe(…, 0) re-headed "0x…p" */
int32_t crt_cftoa_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps, const crt_localeinfo *loc)
{
    crt_locupd lu;
    int32_t bias = 1023, err;
    int16_t bitshift = 48;
    crt_locale_update(&lu, loc);
    if (ndec < 0) ndec = 0;
    char *p = buf;
    if (buf == NULL || size == 0) {
        err = CRT_EINVAL;
        goto fail;
    }
    *buf = 0;
    if (size <= (uint32_t)(ndec + 11)) {
        err = CRT_ERANGE;
        goto fail;
    }
    const uint64_t bits = (uint64_t)dbl[1] << 32 | dbl[0];
    if (((dbl[1] >> 20) & 0x7ffu) == 0x7ffu) {
        const int32_t r = crt_cftoe(dbl, buf + 2, size == 0xffffffffu ? size : size - 2u, ndec, 0);
        if (r != 0) {
            *buf = 0;
            crt_locale_update_end(&lu);
            return r;
        }
        if (buf[2] == '-') {
            *buf = '-';
            p = buf + 1;
        }
        *p++ = '0';
        *p = caps ? 'X' : 'x';
        char *e = crt_strrchr(p + 1, 'e');
        if (e != NULL) {
            *e = caps ? 'P' : 'p';
            e[3] = 0;
        }
        crt_locale_update_end(&lu);
        return 0;
    }
    if ((int32_t)dbl[1] < 0) {
        *buf = '-';
        p = buf + 1;
    }
    *p++ = '0';
    *p++ = caps ? 'X' : 'x';
    if (dbl[1] & 0x7ff00000u) {
        *p++ = '1';
    } else {
        *p++ = '0';
        bias = ((dbl[1] & 0xfffffu) | dbl[0]) ? 1022 : 0;
    }
    char *const pt = p++;
    *pt = ndec ? decimal_point(&lu) : 0;
    if ((dbl[1] & 0xfffffu) || dbl[0]) {
        uint64_t mask = 0xf000000000000ull;
        do {
            if (ndec <= 0) break;
            uint16_t d = (uint16_t)(((mask & bits & 0xfffffffffffffull) >> (uint8_t)bitshift) + '0');
            if (d > '9') d = (uint16_t)(d + (caps ? 7 : 39));
            bitshift = (int16_t)(bitshift - 4);
            *p++ = (char)d;
            --ndec;
            mask >>= 4;
        } while (bitshift >= 0);
        if (bitshift >= 0 && (uint16_t)((mask & bits & 0xfffffffffffffull) >> (uint8_t)bitshift) > 8u) {
            char *i = p - 1;
            for (; *i == 'f' || *i == 'F'; --i) *i = '0';
            if (i == pt) ++*(i - 1);
            else if (*i == '9') *i = caps ? 'A' : 'a';
            else ++*i;
        }
    }
    if (ndec > 0) {
        crt_memset(p, '0', (uint32_t)ndec);
        p += ndec;
    }
    if (*pt == 0) p = pt;
    *p++ = caps ? 'P' : 'p';
    int64_t e = (int64_t)((bits >> 52) & 0x7ffu) - (uint32_t)bias;
    if (e < 0) {
        *p++ = '-';
        e = -e;
    } else {
        *p++ = '+';
    }
    char *const pexp = p;
    *p = '0';
    if (e >= 1000) {
        *p++ = (char)(e / 1000 + '0');
        e %= 1000;
    }
    if (p != pexp || e >= 100) {
        *p++ = (char)(e / 100 + '0');
        e %= 100;
    }
    if (p != pexp || e >= 10) {
        *p++ = (char)(e / 10 + '0');
        e %= 10;
    }
    *p = (char)(e + '0');
    p[1] = 0;
    crt_locale_update_end(&lu);
    return 0;
fail:
    *crt_errno() = err;
    crt_invalid_parameter();
    crt_locale_update_end(&lu);
    return err;
}
int32_t crt_cftoa(const uint32_t *dbl, char *buf, uint32_t size, int32_t ndec, int32_t caps)   /* FUN_005021b5 */
{
    return crt_cftoa_l(dbl, buf, size, ndec, caps, NULL);
}

/* FUN_005024be (_cfltcvt_l, _cfltcvt_tab[6]: _output_l's converter) */
int32_t crt_cfltcvt_l(const uint32_t *dbl, char *buf, uint32_t size, int32_t fmt, int32_t prec, int32_t caps,
                      const crt_localeinfo *loc)
{
    switch (fmt) {
    case 'e':
    case 'E': return crt_cftoe_l(dbl, buf, size, prec, caps, loc);
    case 'f': return crt_cftof_l(dbl, buf, size, prec, loc);
    case 'a':
    case 'A': return crt_cftoa_l(dbl, buf, size, prec, caps, loc);
    default: return crt_cftog_l(dbl, buf, size, prec, caps, loc);
    }
}
int32_t crt_cfltcvt(const uint32_t *dbl, char *buf, uint32_t size, int32_t fmt, int32_t prec, int32_t caps)   /* FUN_00502546 */
{
    return crt_cfltcvt_l(dbl, buf, size, fmt, prec, caps, NULL);
}

/* FUN_004fd1a2 (tolower): the ASCII map until setlocale ran (__locale_changed), then _tolower_l(c, NULL) */
int32_t crt_tolower(int32_t c)
{
    if (*g_crtloc.locale_changed) return crt_tolower_l(c, NULL);
    return (uint32_t)(c - 'A') <= 25u ? c + 32 : c;
}

/* FUN_00501a31 (_forcdecpt_l, _cfltcvt_tab[9]: '#' with precision 0): the locale's decimal point inserted after the
 * leading digits (before an 'e'; past a "0x" prefix) */
void crt_forcdecpt_l(char *buf, const crt_localeinfo *loc)
{
    crt_locupd lu;
    crt_locale_update(&lu, loc);
    if (crt_tolower(*buf) != 'e') {
        do buf++;
        while (crt_isdigit((uint8_t)*buf));
    }
    if (crt_tolower(*buf) == 'x') buf += 2;
    char hold = *buf;
    *buf = decimal_point(&lu);
    buf++;
    char c;
    do {
        c = *buf;
        *buf = hold;
        hold = c;
    } while (*buf++ != 0);
    crt_locale_update_end(&lu);
}
void crt_forcdecpt(char *buf) { crt_forcdecpt_l(buf, NULL); }   /* FUN_00501bbd */

/* FUN_00501aa4 (_cropzeros_l, _cfltcvt_tab[8]: %g without '#'): trailing zeros after the decimal point removed (the
 * point too when nothing is left), an exponent part kept */
void crt_cropzeros_l(char *buf, const crt_localeinfo *loc)
{
    crt_locupd lu;
    crt_locale_update(&lu, loc);
    const char dp = decimal_point(&lu);
    while (*buf && *buf != dp) buf++;
    if (*buf++) {
        while (*buf && *buf != 'e' && *buf != 'E') buf++;
        char *stop = buf;
        buf--;
        while (*buf == '0') buf--;
        if (*buf == dp) buf--;
        char c;
        do {
            c = *stop++;
            *++buf = c;
        } while (c != 0);
    }
    crt_locale_update_end(&lu);
}
void crt_cropzeros(char *buf) { crt_cropzeros_l(buf, NULL); }   /* FUN_00501bd0 */

/* FUN_00501b26 (_positive, _cfltcvt_tab[4]): fldz; fcomp — 1 for +x and ±0, 0 for −x and NaN */
int32_t crt_positive(const double *d) { return *d >= 0.0; }
