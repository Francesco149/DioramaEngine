/* ysf/boss7.c — GoBoss7 (three bodies: itself, its two hands), see ysf/boss.h: set-up, end, turns, draws. Its AI: boss7a.c. */
#include "ysf/boss.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "crt_locale.h"
#include "gboss2.h"
#include "gcache.h"
#include "geffect.h"
#include "gmath.h"
#include "gres.h"
#include "gscr_scene.h"
#include "ghit.h"
#include "gmodel.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rstate.h"
#include "rterror.h"
#include "rxform.h"
#include "sysapi.h"
#include "ysf/audio.h"
#include "ysf/effect.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/scene.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define G g_yboss
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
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
    o->t = 0;
    o->t2 = 0;
    o->floored = 1;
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

/* ---- the set-up ---- */
static const char *const s_mdl[6] = { "data\\enemy\\boss7\\boss7.ymo", "data\\enemy\\boss7\\boss7r.ymo", "data\\enemy\\boss7\\boss7l.ymo",
                                      "data\\enemy\\boss7\\l\\boss7_l.ymo", "data\\enemy\\boss7\\l\\boss7r_l.ymo", "data\\enemy\\boss7\\l\\boss7l_l.ymo" };   /* .rdata 0x55cbe8 */
YSF_TABLE(0x559e44, const uint16_t, s_se, [28]) = { 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 212, 213, 214, 215, 218, 219, 220, 221, 222, 223, 224, 210, 211,
                                   216, 217, 225, 226, 227 };       /* 0x559e44 */

/* 0x4a7e20 .. 0x4a7fca: a part's volumes */
static uint32_t part_n(int32_t i)
{
    switch (i) {
    case 1: case 2: case 30: case 33: return 6;
    case 3: case 29: case 32: return 10;
    case 5: case 6: case 7: case 15: case 16: case 17: case 23: case 24: case 26: case 27: return 3;
    case 11: case 18: case 19: case 20: case 21: case 22: return 4;
    default: return i >= 8 && i <= 14 ? 2 : 1;
    }
}
static void part(yboss7 *o, int32_t i)
{
    const gxx_atk_spec s = { 6, i, 0.5f, i != 4 && i < 28, part_n(i) };
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = o->parts[i] = slot ? xx_new(slot) : 0;
    float *res = &F(float, x, 0xf4);
    xx_attack_setup(x, &s);
    const uint8_t rush = g_ps->sword == 5 || g_ps->ta_on > 0;
    if (!rush)                                                           /* lost at once: the stats' 15 dwords reach over them (quirk 112) */
        for (int k = 0; k < 4; k++) res[k] = 1.0f;
    memcpy((uint8_t *)x + 0xd4, &o->h.stats, 60);
    F(float, x, 0xd8) = xf32((long double)F(float, x, 0xd8) * 10.0f);
    if (!rush) {
        F(float, x, 0xe8) = 999.0f;
        return;
    }
    for (int k = 0; k < 4; k++) res[k] = 1.0f;
    if (i == 4) res[1] = 0.0f;                                            /* 0x559b70 [35][4] */
    if (i == 28) res[3] = 0.5f;
    F(float, x, 0x13c) = 1.0f;
    if (i == 4) F(float, x, 0xe8) = xf32((long double)F(float, x, 0xe8) + 100.0f);
    else if (i > 28) F(float, x, 0xe8) = xf32((long double)F(float, x, 0xe8) + 30.0f);
}

/* YSF_004a7940 */
void yboss7_setup(yboss7 *o)
{
    pstats *s = &o->h.stats;
    if (!crt_stricmp((const char *)g_yfx.maps[0] + *g_yfx.map * 232 + 4, "s_62\\s_6298\\")) o->mute = 1;
    for (int i = 0; i < 6; i++) {
        o->mdl[i] = (rmesh_ctx *)(void *)mdl_get(s_mdl[i], 1, 2);
        if (!o->mdl[i]) {
            char msg[300];
            rt_format(msg, 300, *g_rc.hr, s_mdl[i], 0);
            rt_throw(316, ".\\yoshi\\go_boss7.cpp", msg);
        }
        if (i == 0) mdl_mats_flag((mdl_ctx *)(void *)o->mdl[0]);
    }
    o->hand_alpha = 1.0f;
    o->alpha = 1.0f;
    for (int i = 0; i < 6; i++) o->face_to[i] = o->face[i] = -0x1.921fb6p+0f;
    ystats_by_kind(6, s);
    if (g_ps->rush) {
        s->str = xf32((long double)s->str - 10.0f);
        s->def = xf32((long double)s->def - 10.0f);
        if (!g_ps->ta_on && g_ps->tries >= 20) {
            const uint8_t many = g_ps->tries >= 50;
            s->str = xf32((long double)s->str - (many ? 10.0f : 5.0f));
            s->def = xf32((long double)s->def - (many ? 10.0f : 5.0f));
            s->max_hp = xf32((long double)s->max_hp - (many ? 1000.0f : 500.0f));
            s->hp = s->max_hp;
        }
    }
    for (int i = 0; i < 3; i++) {
        o->state[i] = 0;
        anim_ctl_init(&o->ctl[i], o->mdl[i], 13);
        anim_set(&o->ctl[i], 0, 0, 0, 0xffffffffu);
        o->prev[i] = 0;
        memset(&o->q[i], 0, sizeof o->q[i]);
    }
    o->h.coll.flags = 0x88;
    o->h.coll.mask = 3;
    o->h.ncontact = 10;
    o->h.contacts = o->contact;
    for (int i = 0; i < 3; i++) {
        gcoll *b = &o->body[i];
        b->flags = 0x88;
        b->mask = 3;
        const uint32_t n = o->nvol[i] = o->mdl[i]->npts;
        if (n <= 1) continue;
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = o->vols[i] = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);
        memset(v, 0, (n - 1) * 44u);
        b->next = v;
        for (uint32_t k = 0; k < n - 2; k++) v[k].next = &v[k + 1];
        const ranim_pt *pt = o->mdl[i]->pts;
        for (gcoll *c = b; c; c = c->next, pt++) {
            c->flags = b->flags;
            c->mask = b->mask;
            c->cyl = 0;
            c->r = pt->on;
        }
    }
    for (int32_t i = 0; i < 35; i++) part(o, i);
    yboss7_mirrors(o);
    o->flash = 0.0f;
    if (*g_dp3bump) {
        G.light[0] = 1.0f;
        G.light[1] = 0.78431374f;
        G.light[2] = 0.7529412f;
        G.light[3] = 1.0f;
    }
    for (uint32_t i = 0; i < 16; i++) {
        char name[260];
        sprintf(name, "data\\image\\flame\\flame%03d.dds", (int)i);
        o->flame[i] = rc_tex_load(name, 25, 1, 2, NULL, 1);
    }
    o->hand_xform = o->h.xform;
    memcpy(o->hand_at, &o->h.xform._41, 12);
    for (int k = 0; k < 28; k++) yfx_preload(s_se[k]);
    if (o->mute) return;
    yvoice_say("vo_11007_c", 1024);                                   /* YSF_00423400 inlined: nothing with the voices off */
}

/* ---- its places ---- */
static void put(float *p, float x, float y, float z)
{
    p[0] = x;
    p[1] = y;
    p[2] = z;
}
/* YSF_004a86f0 (ECX spot, o, k): the body to one of six places, k its speed; the camera with it */
void yboss7_go(yboss7 *o, uint32_t spot, float k)
{
    static const int8_t k_cam[5] = { 1, 3, 2, 0, 1 };
    float (*t)[3] = G.spots;
    const float *h = o->home;
    if (!(*G.spots_set & 1)) {
        *G.spots_set |= 1;
        put(t[0], h[0], h[1], h[2]);
        put(t[1], -20.0f, h[1], 4.5f);
        put(t[2], 20.0f, h[1], 4.5f);
        put(t[3], h[0], h[1], xf32((long double)h[2] + 30.0f));
        put(t[4], h[0], xf32((long double)h[1] + 1.125f), h[2]);
        put(t[5], h[0], xf32((long double)h[1] - 0.4f), h[2]);
    }
    o->spot = spot < 6 ? spot : 0;
    yboss7_way *w = &o->way;
    memcpy(w->to, t[o->spot], 12);
    w->r = xf32((long double)k * 0.375f + (long double)k * 0.375f);
    w->top = xf32((long double)k * 0.75f);
    w->v0 = xf32((long double)k * 0.03f);
    w->acc = xf32((long double)k * 0.006f);
    w->more = 0.0f;
    if (o->spot > 4) return;
    *G.cam_blend = k_cam[o->spot];
    *G.cam_rate = 0.01f;
}
/* YSF_004a8970 (ECX spot, o): the hands to one of four */
void yboss7_go_hand(yboss7 *o, uint32_t spot)
{
    float (*t)[3] = G.spots_h;
    const float *h = o->home;
    if (!(*G.spots_h_set & 1)) {
        *G.spots_h_set |= 1;
        put(t[0], h[0], h[1], h[2]);
        put(t[1], -20.0f, h[1], 4.5f);
        put(t[2], 20.0f, h[1], 4.5f);
        put(t[3], h[0], h[1], xf32((long double)h[2] + 30.0f));
    }
    o->hand_spot = spot < 6 ? spot : 0;
    yboss7_way *w = &o->hand_way;
    memcpy(w->to, t[o->hand_spot], 12);
    w->r = 0.75f;
    w->top = 0.75f;
    w->v0 = 0.03f;
    w->acc = 0.006f;
    w->more = 0.0f;
}

/* YSF_004a8b00, YSF_004a8b30 (EDI): both hands at rest; both lowered (motion 13), their counts 0 */
void yboss7_hands_idle(yboss7 *o)
{
    for (int32_t i = 1; i < 3; i++)
        if (o->state[i] != 0) yboss7_play(o, 0, 1, i);
}
void yboss7_hands_down(yboss7 *o)
{
    for (int32_t i = 1; i < 3; i++)
        if (o->state[i] != 13) yboss7_play(o, 13, 1, i);
    for (int i = 0; i < 2; i++) o->rounds[i] = o->hand_blows[i] = o->hand_n[i] = 0;
}

/* ---- the draws ---- */
static uint8_t flash_on(const yboss7 *o)
{
    const uint8_t on = !(0.0f == o->glow);
    if (on) rs_upload_glow(o->glow);
    if (!(0.0f == o->flash)) {
        for (int k = 0; k < 4; k++) g_glow[k] = o->flash;
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 23, g_glow, 1);
    }
    return on;
}
static uint32_t flags_of(const yboss7 *o) { return (o->mute ? 0u : 0x100u) | (*g_dp3bump ? 0x200u : 0u); }
/* YSF_004b08f0, YSF_004b0a10 (cdecl: the draw records'): the body; the hands */
void yboss7_draw(drawrec *r, yboss7 *o)
{
    (void)r;
    const uint8_t on = flash_on(o);
    yboss_body(o->mdl[0], o->alpha, flags_of(o));
    yboss_flash_off(on, o->flash);
}
void yboss7_draw_hands(drawrec *r, yboss7 *o)
{
    (void)r;
    if (o->mute) return;
    const uint8_t on = flash_on(o);
    for (int i = 1; i < 3; i++) yboss_body(o->mdl[i], o->hand_alpha, flags_of(o));
    yboss_flash_off(on, o->flash);
}
