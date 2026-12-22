/* ysf/motion.c — see motion.h. */
#include "ysf/motion.h"
#include "gmotion.h"
#include "gsound.h"
#include <string.h>

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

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

/* YSF_00430aa0 (EAX the actor, ECX the effect; Ys VI's act_se and gs_play_at): its sound at its position, moved toward the player's by
 * 0x5c5708 tenths; not while its sprite is culled (+0x3BC) */
yactse_refs g_yactse;
void yact_se(gplayer *a, int32_t id)
{
    if (*((const uint8_t *)a + 0x3bc)) return;
    float at[3];
    memcpy(at, a->pos, 12);
    if (*g_yactse.nearer > 0) {
        if (*g_yactse.nearer > 10) *g_yactse.nearer = 10;
        const float k = xf32((long double)*g_yactse.nearer * 0x1.99999ap-4);   /* .rdata 0x5632c8 (double)0.1f */
        const gplayer *p = *g_gmotion.players;
        if (p)
            for (int i = 0; i < 3; i++) at[i] = xf32(((long double)p->pos[i] - at[i]) * k + at[i]);
    }
    const gs_effect *e = &(*g_gsound.effects)[id];
    if (!(e->flags & GS_FX_LOADED)) {
        if (!*g_gsound.play_effect) return;
        if (gs_effect_load(id) < 0) return;
    }
    gs_queue_play_at(id, (int32_t)(e->flags & GS_FX_LOOP), at);
}
