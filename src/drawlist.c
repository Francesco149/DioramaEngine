/* drawlist.c — the renderer's per-layer draw lists. See drawlist.h. */
#include "drawlist.h"
#include <string.h>

static drawlayer s_layers[DRAW_LAYERS];
drawlayer *g_drawlayers = s_layers;

static void put_tag(uint8_t *rec, uint32_t type, uint32_t size)
{
    uint32_t t = size + (type << 8);
    memcpy(rec + 8, &t, 4);
}

/* FUN_004dd6b0 / YSF_00517b90: one record of `size` bytes, or NULL when the layer is full */
void *draw_alloc(uint32_t layer, uint32_t type, uint32_t size)
{
    drawlayer *l = &g_drawlayers[layer];
    uint32_t used = l->used;
    if (used + size > l->cap) return NULL;
    uint8_t *rec = l->base + used;
    l->used = used + size;
    put_tag(rec, type, size);
    return rec;
}

/* FUN_004dd6f0 / YSF_00517bd0 (layer 11, type 3, 52 bytes: its one use): *count records of `size` bytes in one block, clamped to what still fits
 * (*count = the number handed out); NULL when not even one fits */
void *draw_alloc_n(uint32_t layer, uint32_t type, uint32_t size, int32_t *count)
{
    drawlayer *l = &g_drawlayers[layer];
    uint32_t n = (uint32_t)*count, bytes = n * size;
    if (l->used + bytes > l->cap) {
        n = (l->cap - l->used) / size;             /* div (unsigned) */
        if ((int32_t)n <= 0) return NULL;          /* test; jg */
        bytes = n * size;
    }
    *count = (int32_t)n;
    uint8_t *rec = l->base + l->used;
    l->used += bytes;
    for (uint8_t *p = rec; n; n--, p += size) put_tag(p, type, size);
    return rec;
}

/* (int32)(a - b): retail compares keys by the sign of the wrapping difference */
static int32_t kdiff(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }

#ifdef DE_GAME_YSF
#define DRAW_ISORT                                           /* rows of their own there */
#else
#define DRAW_ISORT static
#endif
/* The quicksort + insertion-sort pair, once per key order. Pivot = the middle element swapped to
 * the front; one Lomuto pass moves every record whose key is greater to the left; the left part
 * recurses, the right part loops; parts of at most 8 records go to the insertion sort (which
 * inserts after equal keys). K1/K2 = the primary/secondary key fields. */
#define DRAW_SORT(QS, IS, K1, K2)                                                            \
    DRAW_ISORT void IS(drawrec **a, int32_t n)                                               \
    {                                                                                        \
        for (int32_t j = 1; j < n; j++) {                                                    \
            drawrec *x = a[j];                                                               \
            int32_t i = j - 1;                                                               \
            for (; i >= 0; i--) {                                                            \
                int32_t d = kdiff(a[i]->K1, x->K1);                                          \
                if (d > 0) break;                                                            \
                if (d == 0 && kdiff(a[i]->K2, x->K2) >= 0) break;                            \
                a[i + 1] = a[i];                                                             \
            }                                                                                \
            a[i + 1] = x;                                                                    \
        }                                                                                    \
    }                                                                                        \
    void QS(drawrec **a, int32_t n)                                                          \
    {                                                                                        \
        int32_t s;                                                                           \
        for (;;) {                                                                           \
            drawrec *t = a[0];                                                               \
            a[0] = a[n / 2];                                                                 \
            a[n / 2] = t;                                                                    \
            int32_t p1 = a[0]->K1, p2 = a[0]->K2;                                            \
            s = 0;                                                                           \
            for (int32_t v = 1; v < n; v++) {                                                \
                drawrec *c = a[v];                                                           \
                int32_t d = kdiff(p1, c->K1);                                                \
                if (d < 0) { a[v] = a[s + 1]; a[++s] = c; }                                  \
                if (d == 0) {                                                                \
                    c = a[v];                                                                \
                    if (kdiff(p2, c->K2) < 0) { a[v] = a[s + 1]; a[++s] = c; }               \
                }                                                                            \
            }                                                                                \
            t = a[s];                                                                        \
            a[s] = a[0];                                                                     \
            a[0] = t;                                                                        \
            if (s > 8) QS(a, s);                                                             \
            else if (s > 1) IS(a, s);                                                        \
            n = n - s - 1;                                                                   \
            if (n <= 8) break;                                                               \
            a += s + 1;                                                                      \
        }                                                                                    \
        if (n > 1) IS(a + s + 1, n);                                                         \
    }

/* FUN_004dd4d0 / YSF_005179f0 (insertion sort FUN_004dd3d0 / YSF_005178f0) */
DRAW_SORT(draw_sort_depth, isort_depth, key1, key0)
/* FUN_004dd5c0 / YSF_00517ac0 (insertion sort FUN_004dd450 / YSF_00517970) */
DRAW_SORT(draw_sort_batch, isort_batch, key0, key1)
