/* ysf/boss7.c — GoBoss7 (three bodies: itself, its two hands), see ysf/boss.h. Its set-up (0x4a7940), AI and update are not ported yet. */
#include "ysf/boss.h"
#include <string.h>
#include "crt.h"
#include "gboss2.h"
#include "gcache.h"
#include "geffect.h"
#include "gmath.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "sysapi.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/scene.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define G g_yboss
#define PL (*G.player)

/* YSF_004a7600, YSF_004a7660: the members' constructor and destructor (o + 0x160): three controllers */
void yboss7_parts_new(void *m)
{
    for (int i = 0; i < 3; i++) anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x20 + 0xa0 * i));
}
void yboss7_parts_dtor(void *m)
{
    for (int i = 2; i >= 0; i--) anim_ctl_reset((ranim_ctl *)(void *)((uint8_t *)m + 0x20 + 0xa0 * i));
}

/* YSF_004a76c0 */
void yboss7_dtor(yboss7 *o)
{
    ((gobj *)(void *)o)->vt = G.vt7;
    for (int i = 0; i < 3; i++) {
        if (!o->vols[i]) continue;
        g_sys.delete_arr(o->vols[i]);
        o->vols[i] = 0;
    }
    for (int i = 0; i < 6; i++) rc_release(o->mdl[i], 1);
    for (int i = 0; i < 35; i++) {
        gobj *x = (gobj *)(void *)o->parts[i];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    for (int i = 0; i < 16; i++)
        if (o->flame[i]) rc_release(o->flame[i], 0);
    static const uint8_t k_order[4] = { 0, 1, 1, 0 };
    for (int i = 0; i < 4; i++) mirror_release((gxx_mirror *)(void *)o->mirror[k_order[i]]);
    yboss7_parts_dtor(&o->mdl[0]);
    ((gobj *)(void *)o)->vt = g_fxnew.vt_base;
}

/* YSF_004a75e0 (YSF_004b12d0 is pool_free) */
gobj *yboss7_delete(gobj *o, int32_t f)
{
    yboss7_dtor((yboss7 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS7], o);
    return o;
}

/* YSF_004a84a0 (EAX, CL, ESI, the stack: o): a body's motion */
void yboss7_play(yboss7 *o, int32_t motion, uint8_t blend, int32_t body)
{
    o->state[body] = motion;
    anim_set(&o->ctl[body], motion, blend, 0, 0xffffffffu);
    o->atk_id = (++*G.seq7 & 0xffffffu) | 0x7000000u;
    o->prev[body] = o->state[body];
    o->cue[body] = 0;
}

/* YSF_004a8390 (EDI) */
void yboss7_rise(yboss7 *o)
{
    if (0.0f < g_ps->stats.hp && !o->mute) yvoice_say("vo_11014_c", 1024);
    if (o->state[0] != 2) yboss7_play(o, 2, 1, 0);
    o->act = 2;
    o->step = 0;
    o->unk_9a0 = 0;
    o->unk_9a4 = 0;
    o->unk_9e4 = 1;
}

/* YSF_004a8410 (ECX): the motion for where the player stands beside it: 6 / 8 to its right, 7 / 9 to its left, 10 before it */
int32_t yboss7_side(const yboss7 *o)
{
    const float dx = xf32((long double)PL->pos[0] - o->h.xform._41);
    if (dx > 3.5f && 7.0f > dx) return 6;
    if (7.0f <= dx) return 8;
    if (dx < -3.5f && -7.0f > dx) return 7;
    return -7.0f < dx ? 10 : 9;
}

/* toward the player, or (ahead) down the hall; by a rate that grows with the difficulty */
static void turn(const float *p, int32_t ahead, float k, float yaw, wg_bqueue *q, float *rate)
{
    *rate = xf32(((long double)g_ps->difficulty * 0.01f + 0.01f) * k);
    float dx, dz;
    if (ahead == 1) {
        const float z = xf32((long double)p[2] - x87_rt(100.0L));
        dz = xf32((long double)z - p[2]);
        dx = xf32((long double)p[0] - p[0]);
    } else {
        dx = xf32((long double)PL->pos[0] - p[0]);
        dz = xf32((long double)PL->pos[2] - p[2]);
    }
    q->yaw = xf32(x87_rt(-0x1.921fb6p+0) - xf32(crt_atan2(dz, dx)));
    if (yaw == q->yaw) return;
    q->f_3c = xf32((long double)xf32(__builtin_fabsl(ang_delta(q->yaw, yaw))) * *rate);
}
/* YSF_004a8500, YSF_004a85f0 (EAX ahead, ESI o, k): the body, the first hand */
void yboss7_turn(yboss7 *o, int32_t ahead, float k) { turn(&o->h.xform._41, ahead, k, o->yaw, &o->q[0], &o->turn_k); }
void yboss7_turn_hand(yboss7 *o, int32_t ahead, float k) { turn(o->hand_at, ahead, k, o->hand_yaw, &o->q[1], &o->hand_k); }
