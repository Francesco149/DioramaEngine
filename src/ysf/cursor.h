/* ysf/cursor.h — the mouse cursor's small parts (rcursor.c has the cursor: the object 0x5c2260 as Ys VI's). */
#pragma once
#include <stdint.h>
#include "rcursor.h"

typedef struct ycursor_refs {
    uint32_t *flash_a, *flash_b;                            /* 0x5c3f34, 0x5c3f38 (rfx.h rflash's colours) */
} ycursor_refs;
extern ycursor_refs g_ycursor;
typedef struct ycursor_calls {
    void (*subject)(const struct gplayer *a, float *out);   /* 0x419a25 → 0x42e320 (area region: gcam_subject) */
} ycursor_calls;
extern ycursor_calls g_ycursor_calls;

void ycursor_turn(rcursor *o, float yaw);                   /* YSF_00419c90 */
void ycursor_limits(rcursor *o);                            /* YSF_00419d80 */
rcursor *ycursor_ctor(rcursor *o);                          /* YSF_00419400 */
float yatan2(float y, float x);                             /* YSF_0041a0c0 */
void yflash_colors(uint32_t a, uint32_t b);                 /* YSF_0041a0e0 */
