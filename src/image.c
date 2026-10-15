/* image.c — see image.h. */
#include "image.h"

static int32_t sub(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
static void add(int32_t *a, int32_t d) { *a = (int32_t)((uint32_t)*a + (uint32_t)d); }

/* FUN_004c2120 */
int rect_clip(const int32_t *clip, int32_t *w, int32_t *h, int32_t *rect, int32_t *acc)
{
    if (clip) {
        int32_t d = sub(clip[0], rect[0]);
        if (d > 0) { add(&rect[0], d); if (acc) add(&acc[0], d); }
        d = sub(clip[2], rect[2]);
        if (d < 0) { add(&rect[2], d); if (acc) add(&acc[2], d); }
        *w = sub(rect[2], rect[0]);
        if (*w <= 0) return 0;
        d = sub(clip[1], rect[1]);
        if (d > 0) { add(&rect[1], d); if (acc) add(&acc[1], d); }
        d = sub(clip[3], rect[3]);
        if (d < 0) { add(&rect[3], d); if (acc) add(&acc[3], d); }
    } else {
        *w = sub(rect[2], rect[0]);
        if (*w <= 0) return 0;
    }
    *h = sub(rect[3], rect[1]);
    return *h > 0;
}
