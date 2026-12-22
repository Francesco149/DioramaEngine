/* ysf/region.c — see ysf/region.h. */
#include "ysf/region.h"
#include <string.h>
#include "gmath.h"
#include "gobj.h"
#include "gscr_scene.h"
#include "pstats.h"
#include "rinput.h"

yregion_refs g_yregion;
yregion_calls g_yregion_calls;

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* YSF_0041f950 (Ys VI 0x43aa20): the first free entry of 32 taken (on), n raised past it; none: −1 */
int32_t gentry_slot(gentries *m)
{
    int32_t i = 0;
    while (m->e[i].on)
        if (++i >= 32) return -1;
    m->e[i].on = 1;
    if (m->n < (uint32_t)(i + 1)) m->n = (uint32_t)(i + 1);
    return i;
}

/* YSF_0041fbb0 (stdcall): the point inside an entry in use */
uint8_t gentry_at(float x, float y, float z)
{
    const gentries *m = g_genv.entries;
    for (uint32_t i = 0; i < m->n; i++) {
        const gentry *e = &m->e[i];
        if (!e->on) continue;
        const float d[3] = { f32((long double)x - e->shape.origin[0]), f32((long double)y - e->shape.origin[1]), f32((long double)z - e->shape.origin[2]) };
        if (box_test_rot(d, e->shape.box, e->shape.angle)) return 1;
    }
    return 0;
}

/* YSF_0041ee10 (stdcall; Ys VI 0x439200): a camera region from the map's record: both specs to the rate (0x3E0 bytes), keep, its bounds, the
 * specs' boxes ordered */
gcam *ycam_add(const uint8_t *rec)
{
    gcams *m = g_genv.cams;
    const int32_t i = gcams_slot(m);
    gcam *r = &m->r[i];
    memcpy(&r->spec_at, rec, 0x3e0);
    r->keep = rec[0x3a8] & 1;
    float ang;
    memcpy(&ang, rec + 0x408, 4);
    region_bounds(r, (const float *)(const void *)(rec + 0x3e0), (const float *)(const void *)(rec + 0x3ec), (const float *)(const void *)(rec + 0x3f8), ang);
    box_order(r->spec_at.shape.box);
    box_order(r->spec_eye.shape.box);
    return r;
}

/* YSF_00420360 (stdcall; Ys VI 0x43b370, gscr_sys.c's fog_zone_new) */
gzone *yfog_zone_new(const float *param, const float *lo, const float *hi, const float *origin, float angle, uint8_t keep)
{
    gfog *m = g_genv.fog;
    if (!m->zone[0].on) fog_slot(m);
    const int32_t i = fog_slot(m);
    if (i == -1) return NULL;
    gzone *z = &m->zone[i];
    memcpy(z->param, param, 28);
    z->keep = keep;
    region_bounds(z, lo, hi, origin, f32(angle));
    return z;
}

/* YSF_0041f740 (EDX; Ys VI 0x43acd0): an exit — unless a map change is pending or locked: the fade, the next map and the entrance record; the
 * boss rush's kill zone with 0x57d4d2 set: the same map, its point the player's own spawn, scripted from then on. With the player: the
 * script "dummy", locked (kind 1), or the walk 100 along the heading */
void gentry_exit(gentry *e)
{
    if (*g_genv.next_map || *g_genv.exit_lock) return;
    g_genv.fade[0] = 0.0f;
    g_genv.fade[1] = 1.0f;
    if (*g_yregion.rush_exit && e->kill && g_ps->rush == 1) {
        *g_genv.exit_map = *g_yregion.here_map;                        /* the entrance record: copied onto itself */
        memcpy(g_yregion.rush_at, (*g_gcams.player)->spawn, 12);
        g_yregion.rush_at[3] = -0x1.921fb6p+0f;                        /* .rdata 0x5634c8 */
        e->kind = 1;
        *g_yregion.rush_exit = 2;
    } else {
        *g_genv.exit_map = e->next_map;
        memcpy(g_genv.spawn, e->spawn, sizeof e->spawn);
        *g_genv.next_map = e->next_map;
    }
    gplayer *pl = *g_gcams.player;
    if (!pl) return;
    if (e->kind == 1) {
        void *o = pool_alloc(&g_gobj.pool[GP_SCRIPT], 0);
        if (o) o = g_yregion_calls.script_new(o);
        if (!o) return;
        memcpy((uint8_t *)o + 0x164, "dummy", 6);
        gobj *g = o;
        g->hold += 1;
        g->state |= 2;
        g->flags &= ~0x80u;
        g_yregion_calls.script_lock(o, 0);
        return;
    }
    pl->walk_to[0] = f32(x87_fcos(pl->heading) * 100.0 + pl->pos[0]);
    pl->flags16c &= ~0x20u;
    const uint32_t fl = pl->flags16c;
    pl->walk_to[1] = f32(x87_fsin(pl->heading) * 100.0 + pl->pos[2]);
    pl->unk_448 = 0x1.f5c28ep-4f;
    pl->unk_44c = 1.0f;
    if (pl->unk_58e) pl->flags16c = fl | 0x20u;
}

/* FUN_00436200 / YSF_0041de80 (EAX): the input state put back into the current slot */
void yinput_put(const void *in) { memcpy((uint8_t *)g_rinput.slots + 0x34u * (uint32_t)*g_rinput.idx, in, 0x34); }
