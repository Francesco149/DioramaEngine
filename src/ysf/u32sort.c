/* ysf/u32sort.c — see ysf/u32sort.h */
#include "ysf/u32sort.h"
#include <stddef.h>
#include <string.h>

static void swp(uint32_t *a, uint32_t *b)
{
    const uint32_t v = *a;
    *a = *b;
    *b = v;
}

/* YSF_00529090: quicksort while more than 32 are left and `ideal` (× 3/4 a round) lasts, the smaller half by recursion; the rest a heap
 * sort (`ideal` used up) or an insertion sort */
void dc_sort(uint32_t *first, uint32_t *last, int32_t ideal)
{
    int32_t n;
    while ((n = (int32_t)(last - first)) > 32 && ideal > 0) {
        dc_pair m;
        dc_partition(&m, first, last);
        ideal /= 2;
        ideal += ideal / 2;
        if (m.first - first < last - m.last) {
            dc_sort(first, m.first, ideal);
            first = m.last;
        } else {
            dc_sort(m.last, last, ideal);
            last = m.first;
        }
    }
    if (n > 32) {
        dc_make_heap(first, last);
        dc_sort_heap(first, last);
    } else if (n > 1 && first != last) {
        dc_insertion(first, last);
    }
}

/* YSF_00529150: around the median, the run of elements equal to it grown in the middle → [first, last) of that run */
dc_pair *dc_partition(dc_pair *out, uint32_t *first, uint32_t *last)
{
    uint32_t *mid = first + (int32_t)(last - first) / 2;
    dc_median(first, mid, last - 1);
    uint32_t *pf = mid, *pl = mid + 1;
    while (first < pf && pf[-1] == *pf) pf--;
    while (pl < last && *pl == *pf) pl++;
    uint32_t *gf = pl, *gl = pf;
    for (;;) {
        for (; gf < last; gf++) {
            if (*gf > *pf) continue;
            if (*gf < *pf) break;
            swp(pl++, gf);
        }
        for (; gl > first; gl--) {
            if (*pf > gl[-1]) continue;
            if (*pf < gl[-1]) break;
            swp(--pf, gl - 1);
        }
        if (gl == first) {
            if (gf == last) break;
            if (pl != gf) swp(pf, pl);
            pl++;
            swp(pf++, gf++);
        } else if (gf == last) {
            if (--gl != --pf) swp(gl, pf);
            swp(pf, --pl);
        } else {
            swp(gf++, --gl);
        }
    }
    out->first = pf;
    out->last = pl;
    return out;
}

static void med3(uint32_t *a, uint32_t *b, uint32_t *c)
{
    if (*b < *a) swp(b, a);
    if (*c < *b) swp(c, b);
    if (*b < *a) swp(b, a);
}

/* YSF_00529300: the median of three (of nine from 42 elements on) to `mid`; `last` inclusive */
void dc_median(uint32_t *first, uint32_t *mid, uint32_t *last)
{
    const int32_t n = (int32_t)(last - first);
    if (n > 40) {
        const int32_t s = (n + 1) / 8;
        med3(first, first + s, first + 2 * s);
        med3(mid - s, mid, mid + s);
        med3(last - 2 * s, last - s, last);
        med3(first + s, mid, last - s);
    } else {
        med3(first, mid, last);
    }
}

/* YSF_00529500: the hole down to the bottom along the larger children, then up to v's place */
void dc_adjust_heap(uint32_t *first, int32_t hole, int32_t bottom, uint32_t v)
{
    const int32_t top = hole;
    int32_t i = 2 * hole + 2;
    for (; i < bottom; i = 2 * i + 2) {
        if (first[i] < first[i - 1]) i--;
        first[hole] = first[i];
        hole = i;
    }
    if (i == bottom) {
        first[hole] = first[bottom - 1];
        hole = bottom - 1;
    }
    for (i = (hole - 1) / 2; top < hole && first[i] < v; i = (hole - 1) / 2) {
        first[hole] = first[i];
        hole = i;
    }
    first[hole] = v;
}

/* YSF_005292c0 */
void dc_make_heap(uint32_t *first, uint32_t *last)
{
    const int32_t n = (int32_t)(last - first);
    if (n <= 1) return;
    for (int32_t h = n / 2; h > 0;) {
        h--;
        dc_adjust_heap(first, h, n, first[h]);
    }
}

/* YSF_00529450 */
void dc_sort_heap(uint32_t *first, uint32_t *last)
{
    for (; last - first > 1; last--) {
        const uint32_t v = last[-1];
        last[-1] = *first;
        dc_adjust_heap(first, 0, (int32_t)(last - first) - 1, v);
    }
}

/* YSF_00529490 */
void dc_insertion(uint32_t *first, uint32_t *last)
{
    for (uint32_t *next = first + 1; next != last; next++) {
        const uint32_t v = *next;
        if (v < *first) {
            memmove(first + 1, first, (size_t)((uint8_t *)next - (uint8_t *)first));
            *first = v;
        } else {
            uint32_t *f = next;
            for (; v < f[-1]; f--) *f = f[-1];
            *f = v;
        }
    }
}
