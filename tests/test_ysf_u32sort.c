/* test_ysf_u32sort.c — src/ysf/u32sort.c (Felghana's std::sort<uint32_t *>): the branches no run of the game reaches (partition, medians,
 * heap sort) against qsort, with few and with many equal values. */
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "ysf/u32sort.h"

static int cmp(const void *a, const void *b)
{
    const uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

TEST(ysf_u32sort)
{
    static uint32_t a[600], b[600];
    uint32_t seed = 1;
    int bad = 0, part = 0;
    for (int round = 0; round < 3000; round++) {
        const int n = round % 600;
        for (int i = 0; i < n; i++) {
            seed = seed * 1103515245u + 12345u;
            a[i] = b[i] = round % 3 ? (seed >> 8) * 0x101u : (seed >> 16) % 7u;
        }
        qsort(b, (size_t)n, sizeof *b, cmp);
        if (n > 1 && round % 5 == 1) {                       /* one partition: < | = | > */
            dc_pair p;
            dc_partition(&p, a, a + n);
            const uint32_t v = *p.first;
            for (uint32_t *q = a; q < a + n; q++) part += q < p.first ? *q >= v : q < p.last ? *q != v : *q <= v;
        }
        dc_sort(a, a + n, round % 4 == 0 ? 0 : round % 4 == 1 ? 3 : n);   /* 0: the heap sort at once; 3: after two rounds */
        bad += memcmp(a, b, (size_t)n * sizeof *a) != 0;
    }
    CHECK_EQ(part, 0);
    CHECK_EQ(bad, 0);
}
