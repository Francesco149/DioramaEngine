/* ysf/locus.c — see ysf/locus.h. */
#include "ysf/locus.h"
#include "geffect.h"

ylocus_refs g_ylocus;

/* YSF_004b27b0 (Ys VI 0x48d780, gscr_act.c emotion_delete): GoEmotion's vtable, then GoBase's; flags bit 0: back to its pool */
gobj *yemotion_delete(gobj *o, int32_t flags)
{
    o->vt = g_ylocus.vt_emotion;
    o->vt = g_fxnew.vt_base;
    if (flags & 1) pool_free(&g_gobj.pool[GP_EMOTION], o);
    return o;
}
