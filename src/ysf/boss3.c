/* ysf/boss3.c — GoBoss3 (two bodies: the second waits aside), see ysf/boss.h. Its AI is boss3a.c; its update (0x490d80) is not ported yet. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crt.h"
#include "gcache.h"
#include "gdamage.h"
#include "gboss2.h"
#include "gmath.h"
#include "gmodel.h"
#include "geffect.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rinput.h"
#include "rstate.h"
#include "rterror.h"
#include "rxform.h"
#include "sysapi.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/scene.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PI_D 0x1.921fb6p+1
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };

static const char *const s_mdl[4] = { "data\\enemy\\boss3\\boss3.ymo", "data\\enemy\\boss3\\boss3s.ymo", "data\\enemy\\boss3\\l\\boss3_l.ymo",
                                      "data\\enemy\\boss3\\l\\boss3s_l.ymo" };                                    /* .rdata 0x55c6d0 */
YSF_TABLE(0x55a138, const uint16_t, s_se, [26]) = { 128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 86, 140, 141, 142, 143, 144, 145, 146, 147, 148, 449,
                                   150, 151, 152 };                                                              /* 0x55a138 */

/* YSF_00487160, YSF_004871c0: the members' constructor and destructor (o + 0x160): two controllers */
void yboss3_parts_new(void *m)
{
    for (int i = 0; i < 2; i++) anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x20 + 0xa0 * i));
}
void yboss3_parts_dtor(void *m)
{
    for (int i = 1; i >= 0; i--) anim_ctl_reset((ranim_ctl *)(void *)((uint8_t *)m + 0x20 + 0xa0 * i));
}

/* YSF_00487090 */
void *yboss3_new(void *o)
{
    uint8_t *p = o;
    const uint32_t id = ++*G.seq4;
    gobase_init(o, 4, (id & 0xffffffu) | 0x4000000u);
    *(const void **)o = G.vt3;
    yboss3_parts_new(p + 0x160);
    memset(p + 0x10f0, 0, 16);
    memset(p + 0x160, 0, 0xf50);
    return o;
}

/* YSF_00487010: the next number of an attack */
uint32_t yboss3_seq(void) { return ++*G.seq4 & 0xffffffu; }

/* YSF_00487030 (EAX o): at the fight's pace */
float yboss3_paced(const yboss3 *o, float v) { return xf32((long double)o->pace * v); }

static void mat_unit(float *m)
{
    memset(m, 0, 64);
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

/* both bodies' points as volumes in one chain: the first's, then the second's */
static void volumes(yboss3 *o)
{
    o->h.ncontact = 10;
    o->h.contacts = o->contact;
    o->h.coll.flags = 0x88;
    o->h.coll.mask = 3;
    for (int b = 0; b < 2; b++) {
        gcoll *c = &o->body[b];
        c->flags = 0x88;
        c->mask = 3;
        const uint32_t n = o->mdl[b]->npts;
        o->nvol[b] = n;
        if (n <= 1) continue;
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);
        o->vols[b] = v;
        memset(v, 0, (o->nvol[b] - 1) * 44u);
        c->next = o->vols[b];
        for (uint32_t i = 0; i < o->nvol[b] - 2; i++) o->vols[b][i].next = &o->vols[b][i + 1];
        const ranim_pt *pt = o->mdl[b]->pts;
        for (; c; c = c->next, pt++) {
            c->flags = o->body[b].flags;
            c->mask = o->body[b].mask;
            c->cyl = 0;
            c->r = pt->on;
        }
    }
    o->h.coll.next = &o->body[0];
    gcoll *c = &o->body[0];
    while (c->next) c = c->next;
    c->next = &o->body[1];
}

static void part(yboss3 *o, int32_t i)
{
    static const uint8_t k_n[6] = { 51, 4, 4, 5, 2, 8 };
    YSF_TABLE(0x55a0d8, const float, k_res, [6][4]) = { { 0.5f, 0.5f, 0.5f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.75f, 0.8f, 0.8f, 0.75f },
                                       { 0.0f, 0.2f, 0.4f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } };                  /* .rdata 0x55a0d8 */
    static const float k_rush[4] = { -1.75f, -1.7f, -1.7f, -1.75f };
    o->part_n[i] = k_n[i] - 1;
    gxx *x = o->parts[i] = yboss_part((yboss *)(void *)o, 0, i, 0.5f, i <= 2, k_n[i], 10.0f);
    for (int j = 0; j < 4; j++) {
        float *r = &F(float, x, 0xf4 + 4 * j);
        *r = i == 3 && g_ps->rush ? k_rush[j] : k_res[i][j];
        if (j < 3 && g_ps->difficulty >= 1) *r = xf32((long double)*r + 0x1.eb851ep-7);
    }
    if (i < 5) F(float, x, 0xe8) = 999.0f;
}

/* YSF_00487420 (EDI o, handed back; the stack argument the same) */
yboss3 *yboss3_setup(yboss3 *o)
{
    for (int i = 0; i < 4; i++) {
        o->mdl[i] = (rmesh_ctx *)(void *)mdl_get(s_mdl[i], 1, 2);
        if (!o->mdl[i]) {
            char msg[300];
            rt_format(msg, 300, *g_rc.hr, s_mdl[i], 0);
            rt_throw(166, ".\\object\\go_boss3.cpp", msg);
        }
        if (i < 2) mdl_mats_flag((mdl_ctx *)(void *)o->mdl[i]);
        float *r = &F(float, o->mdl[i], 0xa0);
        *r = xf32((long double)*r * 100.0f);
    }
    o->alpha[0] = 1.0f;
    o->alpha[1] = 1.0f;
    o->unk_588 = o->unk_58c = 0.0f;
    o->yaw = 0.0f;
    pstats *s = &o->h.stats;
    ystats_by_kind(2, s);
    const int32_t n = g_ps->tries;
    if (!g_ps->ta_on && !g_ps->difficulty && g_ps->rush == 1 && n > 9) {
        s->str = xf32((long double)s->str - 0.75f * (long double)n);
        s->def = xf32((long double)s->def - (long double)(n - 3) * 1.25f);
    }
    if (!g_ps->rush) {
        s->str = xf32((long double)s->str + 1.0f);
        s->def = xf32((long double)s->def + 3.0f);
    } else {
        s->str = xf32((long double)s->str - 8.0f);
        s->def = xf32((long double)s->def - 5.0f);
    }
    for (int b = 0; b < 2; b++) {
        o->state[b] = b;
        anim_ctl_init(&o->ctl[b], o->mdl[b], 13);
        anim_set(&o->ctl[b], b, 0, 0, 0xffffffffu);
        o->prev[b] = 0;
        memset(&o->q[b], 0, sizeof o->q[b]);
    }
    volumes(o);
    for (int32_t i = 0; i < 6; i++) part(o, i);
    yboss_mirror(&o->mirror, 0x1.010102p-1f, 0x1.010102p-1f, 0x1.010102p-1f);
    o->flash = 0.0f;
    mat_unit(o->xform2);
    mat_unit(o->local2);
    o->xform2[12] = 23.935f;
    o->xform2[13] = -5.5f;
    o->xform2[14] = 5.0f;
    D3DXMatrixRotationY((D3DXMATRIX *)(void *)o->local2, 1.5708f);
    o->act2 = 7;
    memset(o->bolt_t, 0, sizeof o->bolt_t);
    memset(o->drop_t, 0, sizeof o->drop_t);
    o->t2 = 0.0f;
    o->t = 0.0f;
    o->accel_k = 1.0f;
    o->glow_a = 1.0f;
    o->struck = 0;
    o->act2_was = 0;
    o->fx[0] = o->fx[1] = 0;
    o->glow_b = 0.0f;
    o->since = 0;
    o->unk_494 = 0;
    o->pace = 0.0f;
    o->clock = 0.0f;
    o->act_next = 0;
    o->started = 0;
    memset(o->drift, 0, sizeof o->drift);
    memset(o->unk_590, 0, sizeof o->unk_590);
    for (int k = 0; k < 26; k++) yfx_preload(s_se[k]);
    return o;
}

/* YSF_00487220 */
void yboss3_dtor(yboss3 *o)
{
    ((gobj *)(void *)o)->vt = G.vt3;
    for (int b = 0; b < 2; b++)
        if (o->vols[b]) {
            g_sys.delete_arr(o->vols[b]);
            o->vols[b] = 0;
        }
    for (int i = 0; i < 4; i++) rc_release(o->mdl[i], 1);
    for (int i = 0; i < 6; i++) {
        gobj *x = (gobj *)(void *)o->parts[i];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    mirror_release(&o->mirror);
    mirror_release(&o->mirror);
    yboss3_parts_dtor((uint8_t *)o + 0x160);
    ((gobj *)(void *)o)->vt = g_fxnew.vt_base;
}

/* YSF_00487140 (YSF_00495710 is pool_free) */
gobj *yboss3_delete(gobj *o, int32_t f)
{
    yboss3_dtor((yboss3 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS3], o);
    return o;
}

/* YSF_00486fe0 */
void yboss3_cam(float rate)
{
    *G.cam_blend = -2;
    *G.cam_rate = rate;
}

/* YSF_00488050 (ECX d, EDI o): a command of the script: 127 / 126 the elephant's place and way, the rest every boss's */
void yboss3_cmd(const int32_t *d, yboss3 *o, uint32_t n)
{
    const float *p = &o->h.xform._41;
    if (d[0] == 127) {
        gobj *m = ymesh_find("zou02");
        if (!m) return;
        float *mp = &F(float, m, 0x50);
        memcpy(mp, p, 12);
        mp[1] = xf32((long double)mp[1] + 3.5f);
        const float at[3] = { mp[0], mp[1], mp[2] };
        fx_spawn(279, at, s_o, s_i, 0, 0, &o->h.stats, 0.0f, 1.0f, 0, 0, -1);
    } else if (d[0] == 126) {
        gobj *m = ymesh_find("zou02");
        if (!m) return;
        const float to[3] = { p[0], F(const float, d, 4), p[2] };
        ymesh_send((uint8_t *)m, to, F(const float, d, 8), F(const float, d, 0xc));
    } else boss_script_cmd(&o->q[0], d, n, (gobj *)(void *)o);
}

static void chain_set(gcoll *c, uint32_t flags, uint32_t mask)
{
    for (; c; c = c->next) {
        c->flags = flags;
        c->mask = mask;
    }
}

/* YSF_00488210: what of the first body can be touched: all, or (one) its volumes 4 .. 53 and the first part, the rest and the next two not */
void yboss3_touch(yboss3 *o, uint8_t one)
{
    const uint32_t fa = one ? 8 : 0x88, ma = one ? 1 : 3, fb = one ? 0 : 0x88, mb = one ? 0 : 3;
    int32_t i = 0;
    for (gcoll *c = o->body[0].next; c && i < 60; c = c->next, i++) {   /* .rdata 0x55c700: 4 .. 59 */
        if (i < 4) continue;
        c->flags = i > 53 ? fb : fa;
        c->mask = i > 53 ? mb : ma;
    }
    chain_set(&o->parts[0]->coll, fa, ma);
    chain_set(&o->parts[1]->coll, fb, mb);
    chain_set(&o->parts[2]->coll, fb, mb);
}

/* YSF_00488310 (EAX o): is the player ahead of the second body (75 degrees to each side)? */
uint8_t yboss3_ahead(const yboss3 *o)
{
    const float *t = (*G.player)->pos;
    const float dz = xf32((long double)t[2] - o->xform2[14]), dx = xf32((long double)t[0] - o->xform2[12]);
    const float a = xf32(x87_rt(-0x1.921fb6p+0) - xf32(crt_atan2(dz, dx)));
    float d = xf32((long double)o->yaw2 - a);
    while (d > PI_D) d = xf32((long double)d - 0x1.921fb6p+2);
    while (d < -PI_D) d = xf32((long double)d + 0x1.921fb6p+2);
    return xf32((long double)d * d) < 1.71f;
}

/* YSF_00495460 (cdecl: the draw record's): both bodies, each with a light of its own; the first's glowing materials */
void yboss3_draw(drawrec *r, yboss3 *o)
{
    (void)r;
    float keep[4];
    memcpy(keep, G.light_dir, 16);
    const uint8_t on = !(0.0f == o->glow);
    if (on) rs_upload_glow(o->glow);
    if (!(0.0f == o->flash)) {
        for (int k = 0; k < 4; k++) g_glow[k] = o->flash;
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 23, g_glow, 1);
    }
    for (int b = 0; b < 2; b++) {
        if (0.01f > o->alpha[b]) continue;
        if (b == 1 && o->xform2[12] < -1000.0f) continue;
        const float a = b ? 0x1.41b2f8p-4f : -0x1.921fb6p+0f;
        G.light_dir[1] = b ? 1.25f : 0.75f;
        G.light_dir[0] = input_fcos(a);
        G.light_dir[2] = input_fsin(a);
        G.light_dir[3] = 0.0f;
        D3DXVec4Normalize((D3DXVECTOR4 *)(void *)G.light_dir, (const D3DXVECTOR4 *)(const void *)G.light_dir);
        const uint32_t fl = *g_dp3bump ? 0x300u : 0x100u;
        rmesh_ctx *x = o->mdl[b];
        x->alpha = o->alpha[b];
        if (b == 0) {
            uint8_t *m = F(uint8_t *, x, 0x1b4);
            F(float, m, 0xaa8) = xf32((long double)o->glow_a * 0.75f);
            F(float, m, 0xdb0) = xf32((long double)o->glow_a * 0.8f);
            F(float, m, 0x924) = xf32((long double)o->glow_b * 0.675f);
        }
        rs_draw_tree_morphed(x, fl, 0);
        if (!(0.0f == o->flash)) rs_upload_glow(0.0f);
        if (on) rs_upload_glow(0.0f);
    }
    memcpy(G.light_dir, keep, 16);
}
