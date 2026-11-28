/* crt.c — see crt.h. */
#include "crt.h"

/* FUN_004fbf30 (_swap) */
static void swap(uint8_t *a, uint8_t *b, uint32_t width)
{
    if (a == b) return;
    while (width--) { uint8_t t = *a; *a++ = *b; *b++ = t; }
}

/* FUN_004fbf60 (_shortsort): selection sort, the largest to the end */
static void shortsort(uint8_t *lo, uint8_t *hi, uint32_t width, crt_cmp cmp)
{
    while (hi > lo) {
        uint8_t *max = lo;
        for (uint8_t *p = lo + width; p <= hi; p += width)
            if (cmp(p, max) > 0) max = p;
        swap(max, hi, width);
        hi -= width;
    }
}

/* FUN_004fbff0 (_qsort, VC 2005+): median of three, the middle element tracked through the
 * partition, ranges of at most 8 by shortsort, the smaller side first via an explicit stack.
 * Retail's invalid-parameter paths (NULL base with elements, zero width, no comparator) return. */
void crt_qsort(void *base, uint32_t num, uint32_t width, crt_cmp cmp)
{
    uint8_t *lostk[30], *histk[30];
    int sp = 0;
    if ((!base && num) || !width || !cmp || num < 2) return;
    uint8_t *lo = base, *hi = (uint8_t *)base + width * (num - 1);
    for (;;) {
        uint32_t size = (uint32_t)(hi - lo) / width + 1;
        if (size <= 8) {
            shortsort(lo, hi, width, cmp);
        } else {
            uint8_t *mid = lo + (size >> 1) * width;
            if (cmp(lo, mid) > 0) swap(lo, mid, width);
            if (cmp(lo, hi) > 0) swap(lo, hi, width);
            if (cmp(mid, hi) > 0) swap(mid, hi, width);
            uint8_t *loguy = lo, *higuy = hi;
            for (;;) {
                if (mid > loguy)
                    do loguy += width; while (loguy < mid && cmp(loguy, mid) <= 0);
                if (mid <= loguy)
                    do loguy += width; while (loguy <= hi && cmp(loguy, mid) <= 0);
                do higuy -= width; while (higuy > mid && cmp(higuy, mid) > 0);
                if (higuy < loguy) break;
                swap(loguy, higuy, width);
                if (mid == higuy) mid = loguy;
            }
            higuy += width;
            if (mid < higuy)
                do higuy -= width; while (higuy > mid && cmp(higuy, mid) == 0);
            if (mid >= higuy)
                do higuy -= width; while (higuy > lo && cmp(higuy, mid) == 0);
            if ((int32_t)(higuy - lo) >= (int32_t)(hi - loguy)) {
                if (lo < higuy) { lostk[sp] = lo; histk[sp] = higuy; sp++; }
                if (loguy < hi) { lo = loguy; continue; }
            } else {
                if (loguy < hi) { lostk[sp] = loguy; histk[sp] = hi; sp++; }
                if (lo < higuy) { hi = higuy; continue; }
            }
        }
        if (--sp < 0) return;
        lo = lostk[sp]; hi = histk[sp];
    }
}

/* 0x4f8ded (_stricmp; its full port: crt_ctype.c crt_stricmp_x — NULL checks, the locale paths) for non-NULL strings: with the locale changed (WinMain's setlocale(LC_ALL, "jpn")) _stricmp_l, whose CP932 tolower
 * maps only A..Z — the same as __ascii_stricmp: bytes lowered A..Z → a..z, compared to the first difference or NUL */
int crt_stricmp(const char *a, const char *b)
{
    int f, l;
    do {
        f = (unsigned char)*a++;
        if (f >= 'A' && f <= 'Z') f += 'a' - 'A';
        l = (unsigned char)*b++;
        if (l >= 'A' && l <= 'Z') l += 'a' - 'A';
    } while (f && f == l);
    return f - l;
}

/* FUN_004fb33a (_CIatan2 → __cintrindisp2 → __trandisp2, table 0x56d040): at the control word 0x133F (64-bit precision,
 * round to nearest, all masked), finite non-zero arguments (0x50e52c): fpatan(|y|, |x|), π − it for a negative x, negated
 * for a negative y; the caller's word restored (the result's exponent is checked, nothing changes it).
 * PORT-DEBT(atan2-special, simplified, 0x50ba97): zeros, infinities, NaNs and denormals take other handlers of the class
 * table; here they go through the same fpatan */
long double crt_atan2(long double y, long double x)
{
    const uint16_t w = 0x133f;
    uint16_t cw;
    const int xn = __builtin_signbit(x) != 0, yn = __builtin_signbit(y) != 0;
    long double r;
    __asm__ volatile("fnstcw %[cw]\n\t"
                     "fldcw %[w]\n\t"
                     "fabs\n\t"
                     "fxch %%st(1)\n\t"
                     "fabs\n\t"
                     "fxch %%st(1)\n\t"
                     "fpatan\n\t"
                     "test %[xn], %[xn]\n\t"
                     "jz 1f\n\t"
                     "fldpi\n\t"
                     "fsub %%st(1), %%st\n\t"
                     "fstp %%st(1)\n"
                     "1:\n\t"
                     "test %[yn], %[yn]\n\t"
                     "jz 2f\n\t"
                     "fchs\n"
                     "2:\n\t"
                     "fldcw %[cw]"
                     : "=t"(r), [cw] "=m"(cw)
                     : "0"(x), "u"(y), [w] "m"(w), [xn] "r"(xn), [yn] "r"(yn)
                     : "st(1)", "cc");
    return r;
}

/* FUN_004fbd4a (_CIfmod → __cintrindisp2, table 0x56c3b0), for the normal divisors its callers pass: x mod y — a normal x
 * through fprem until C2 clears (0x4fbd54: exact, whatever the precision control); a zero (or an 80-bit denormal) x: +0
 * (0x50bb34); a NaN: it, quieted (y + it, 0x50bb6d); ±inf: the indefinite (0x50bbd6; errno EDOM not mirrored).
 * PORT-DEBT(fmod-special, simplified, 0x50bb34): a zero, infinite, NaN or denormal divisor takes the class table's other
 * handlers; here only the dividend's class is told apart */
long double crt_fmod(long double x, long double y)
{
    if (__builtin_isnan(x)) return y + x;
    if (__builtin_isinf(x)) return -__builtin_nanl("");
    if (!__builtin_isnormal(x)) return 0.0L;
    long double r = x;
    __asm__("1:\n\t"
            "fprem\n\t"
            "fnstsw %%ax\n\t"
            "testb $4, %%ah\n\t"
            "jnz 1b"
            : "+t"(r)
            : "u"(y)
            : "ax", "cc");
    return r;
}
