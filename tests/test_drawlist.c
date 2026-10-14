/* test_drawlist.c — src/drawlist.c: the layer allocators and the two record sorts. Retail
 * equality (incl. unstable tie order) is the rhost shadow's job; here: ordering, the wrapping
 * comparison, allocator clamping and headers. */
#include "t.h"
#include "drawlist.h"
#include <stdlib.h>

static uint8_t buf[256];
static drawlayer layers[DRAW_LAYERS];

static void setup(uint32_t cap)
{
    memset(buf, 0xAA, sizeof buf);
    memset(layers, 0, sizeof layers);
    layers[3] = (drawlayer){ buf, cap, 0, 1 };
    g_drawlayers = layers;
}

TEST(drawlist_alloc)
{
    setup(64);
    uint8_t *a = draw_alloc(3, 2, 24);
    CHECK(a == buf);
    CHECK_EQ(layers[3].used, 24);
    CHECK_EQ(a[8], 24); CHECK_EQ(a[9], 2); CHECK_EQ(a[10], 0); CHECK_EQ(a[11], 0);
    CHECK(draw_alloc(3, 0, 40) == buf + 24);    /* exactly full */
    CHECK(draw_alloc(3, 0, 1) == NULL);
    CHECK_EQ(layers[3].used, 64);
}

TEST(drawlist_alloc_n_clamps)
{
    setup(100);
    int32_t n = 3;
    uint8_t *a = draw_alloc_n(3, 1, 16, &n);
    CHECK(a == buf); CHECK_EQ(n, 3); CHECK_EQ(layers[3].used, 48);
    CHECK_EQ(a[16 + 8], 16); CHECK_EQ(a[16 + 9], 1);
    n = 10;                                     /* 52 bytes left: 3 fit */
    a = draw_alloc_n(3, 1, 16, &n);
    CHECK(a == buf + 48); CHECK_EQ(n, 3); CHECK_EQ(layers[3].used, 96);
    n = 1;                                      /* 4 left: none */
    CHECK(draw_alloc_n(3, 1, 16, &n) == NULL);
    CHECK_EQ(n, 1); CHECK_EQ(layers[3].used, 96);
}

static int sorted_desc(drawrec **a, int n, int depth_first)
{
    for (int i = 1; i < n; i++) {
        int32_t p1 = depth_first ? a[i - 1]->key1 : a[i - 1]->key0, c1 = depth_first ? a[i]->key1 : a[i]->key0;
        int32_t p2 = depth_first ? a[i - 1]->key0 : a[i - 1]->key1, c2 = depth_first ? a[i]->key0 : a[i]->key1;
        if (p1 < c1 || (p1 == c1 && p2 < c2)) return 0;
    }
    return 1;
}

TEST(drawlist_sorts_descending)
{
    enum { N = 200 };
    static drawrec r[N]; static drawrec *a[N];
    srand(7);
    for (int depth = 0; depth < 2; depth++)
        for (int n = 1; n <= N; n += 13) {
            for (int i = 0; i < n; i++) { r[i].key0 = rand() % 5; r[i].key1 = rand() % 50; a[i] = &r[i]; }
            if (n > 1) (depth ? draw_sort_depth : draw_sort_batch)(a, n);
            CHECK(sorted_desc(a, n, depth));
            for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) CHECK(a[i] != a[j]);   /* a permutation */
        }
}

TEST(drawlist_sort_wraps)
{
    /* sign of the wrapping difference: INT32_MAX - INT32_MIN = -1 < 0, so INT32_MIN counts as the
     * greater key and sorts first (a signed compare would put INT32_MAX first) */
    static drawrec r[2] = { { 0, 0x7fffffff, 0, 0, 0 }, { 0, (int32_t)0x80000000, 0, 0, 0 } };
    drawrec *a[2] = { &r[0], &r[1] };
    draw_sort_depth(a, 2);
    CHECK(a[0] == &r[1]);
}
