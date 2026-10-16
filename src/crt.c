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

/* FUN_004f8ded (_stricmp): with the locale changed (WinMain's setlocale(LC_ALL, "jpn")) _stricmp_l, whose CP932 tolower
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
