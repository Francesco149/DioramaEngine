/* ysf/sound.c — see ysf/sound.h. */
#include "ysf/sound.h"
#include <string.h>
#include "gsound.h"
#include "rfx.h"
#include "rscene.h"
#include "ysf/audio.h"

ysound_refs g_ysound;
ysound_calls g_ysound_calls;
uint32_t g_ysound_esp;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rscene, quad2) == 0x9c8 && __builtin_offsetof(rspecial, overlay_tex) == 0x24 && __builtin_offsetof(rflash, v) == 0x14, "transition_draw's");
#endif

/* _alloca(n) rounded down to 16 (__alloca_probe_16) from the frame's ESP, `frame` below the entry's */
static void token_out(uint32_t frame, uint32_t off, uint32_t size)
{
    const uint32_t buf = (g_ysound_esp - frame - (size + 1)) & ~15u;
    *(uint32_t *)(void *)(g_ysound_calls.getptd() + 0x18) = buf + off;
}
void ybgm_token_out(uint32_t off, uint32_t size) { token_out(0x69c, off, size); }
void yfx_token_out(uint32_t off, uint32_t size) { token_out(0x574, off, size); }

/* YSF_00427b40 (EAX vb; stack): four pre-transformed vertices into the ring: its Lock failed: 0 */
uint8_t flash_put(d3dvbuf *vb, const void *v, uint32_t *start)
{
    void *p = d3dvbuf_lock_ring(vb, 4, start, 24 * vb->pos, 0x60);               /* 0x427b5c */
    if (!p) return 0;
    memcpy(p, v, 0x60);
    d3dvbuf_unlock(vb);
    return 1;
}

/* YSF_004284f0 (ECX; Ys VI 0x443270, gactnew.c's fx_preload): the effect loaded unless it is */
void yfx_preload(int32_t id)
{
    if ((*g_gsound.effects)[id].flags & GS_FX_LOADED) return;
    if (!*g_gsound.play_effect) return;
    gs_effect_load(id);
}

/* YSF_004285a0 (EAX id, stack; Ys VI 0x443e10, gscr_act.c's sa_se): the effect from actor sid — 3D: at the actor, else queued at full volume.
 * Retail also takes the sine and cosine of deg · π/180 + yaw and drops both */
void ysa_se(int32_t id, int32_t sid)
{
    const gs_effect *e = &(*g_gsound.effects)[id];
    if (!(e->flags & GS_FX_LOADED)) {
        if (!*g_gsound.play_effect) return;
        if (gs_effect_load(id) < 0) return;
    }
    const uint32_t n = *g_ysound.n_actors;
    gplayer *const *l = *g_ysound.actors;
    for (uint32_t i = 0; i < n; i++) {
        gplayer *a = l[i];
        int32_t s;
        memcpy(&s, (const uint8_t *)a + 0x168, 4);
        if (s != sid) continue;
        if (!a) return;
        if (e->ds_flags & 0x10u) g_ysound_calls.act_se(a, id);                   /* 0x428652 */
        else gs_queue_play(id, (int32_t)(e->flags & GS_FX_LOOP), 0x400);
        return;
    }
}

/* YSF_00428670 (ECX id, EAX ms): the effect fades out, with ini PlayEffect */
void yse_fade(int32_t id, int32_t ms)
{
    if (*g_gsound.play_effect) ybank_fade(id, ms);
}
