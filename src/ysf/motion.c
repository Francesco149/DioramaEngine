/* ysf/motion.c — see motion.h. */
#include "ysf/motion.h"
#include <string.h>

void *g_ysf_5c4118;
ymot_refs g_ymot;
ymot_calls g_ymot_calls;
ymo_refs g_ymo;
ymo_calls g_ymo_calls;

/* YSF_00401e30 */
void *ysf_5c4118(void) { return g_ysf_5c4118; }

/* YSF_00401eb0 (from EDX, to ECX, retn 0Ch): act_blend (0x401e50) for the second colour (funcid 1) */
void act_blend_col(gplayer *a, const float *from, const float *to, float rate, uint32_t hold)
{
    memcpy(a->col_from, from, 12);
    memcpy(a->col_to, to, 8);
    a->col_k = 0.0f;
    a->col_rate = rate;
    memcpy(&a->col_to[2], &to[2], 4);
    a->col_hold = hold;
}
