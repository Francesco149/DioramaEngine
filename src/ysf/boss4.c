/* ysf/boss4.c — GoBoss4 (stone columns, the climb in the shaft), see ysf/boss.h. Its update is boss4u.c. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gacttick.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rinput.h"
#include "rstate.h"
#include "rxform.h"
#include "sysapi.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/mesh.h"
#include "ysf/plstate.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define STEP (*G.step)
#define PI_D 0x1.921fb6p+1
#define PI2_D 0x1.921fb6p+2
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }

static const char *const s_mdl[2] = { "data\\enemy\\boss4\\boss4.ymo", "data\\enemy\\boss4\\l\\boss4_l.ymo" };     /* .rdata 0x55c87c */
YSF_TABLE(0x55c89c, const uint16_t, s_se, [17]) = { 167, 154, 156, 157, 158, 159, 160, 161, 162, 163, 164, 166, 134, 328, 125, 349, 134 };   /* 0x55c89c */

/* YSF_004957e0 */
void *yboss4_new(void *p)
{
    yboss4 *o = p;
    const uint32_t id = ++*G.seq5;
    gobase_init(p, 5, (id & 0xffffffu) | 0x5000000u);
    *(const void **)p = G.vt4;
    yboss_parts_new((uint8_t *)p + 0x160);
    memset(o->mirror + 0x40, 0, 16);
    memset((uint8_t *)p + 0x160, 0, 0x230);
    o->ahead = 0;
    o->unk_be0 = 0;
    o->fresh = 0;
    o->close = 0;
    o->wish = 0;
    o->fx = 0;
    memset(o->rock, 0, sizeof o->rock);
    return p;
}

/* YSF_004958f0: the members' destructor (o + 0x160) */
void yboss4_parts_dtor(void *m) { anim_ctl_reset((ranim_ctl *)(void *)((uint8_t *)m + 0x10)); }

static void let_go(gobj *m)
{
    m->state |= 2;
    m->flags &= ~0x80u;
}
static void rocks_free(yboss4 *o)
{
    for (int i = 0; i < 512; i++) {
        if (!o->rock[i]) continue;
        let_go(o->rock[i]);
        o->rock[i] = 0;
    }
}

/* YSF_00495940 */
void yboss4_dtor(yboss4 *o)
{
    ((gobj *)(void *)o)->vt = G.vt4;
    rocks_free(o);
    yboss_free(&o->b, 2, &o->vols, o->parts, 9, (gxx_mirror *)(void *)o->mirror);
}

/* YSF_004958d0 (YSF_0049e9e0 is pool_free) */
gobj *yboss4_delete(gobj *o, int32_t f)
{
    yboss4_dtor((yboss4 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS4], o);
    return o;
}

/* YSF_00495c10 */
void yboss4_setup(yboss4 *o)
{
    static const uint8_t k_n[9] = { 2, 8, 7, 7, 3, 3, 14, 9, 9 };
    yboss *b = &o->b;
    pstats *s = &b->stats;
    yboss_models(b, s_mdl, 2, 142, ".\\object\\go_boss4.cpp");
    b->alpha = 1.0f;
    o->face = o->face_to = -0x1.921fb6p+0f;
    ystats_by_kind(3, s);
    o->diff = g_ps->difficulty;
    s->def = xf32((long double)s->def - 5.0f);
    if (!g_ps->difficulty && g_ps->rush == 1 && !g_ps->ta_on && g_ps->tries >= 10) {
        float k = xf32(5 - g_ps->tries);
        if (k < -50.0f) k = -50.0f;
        s->str = xf32((long double)s->str + k);
        s->def = xf32((long double)s->def + k);
    }
    if (g_ps->rush) {
        s->str = xf32((long double)s->str - 20.0f);
        s->def = xf32((long double)s->def - 5.0f);
    }
    if (g_ps->difficulty == 2) s->str = xf32((long double)s->str + 5.0f);
    yboss_volumes(b, &o->nvol, &o->vols, o->contact, 0, 1.0f);
    o->unk_13594 = 0.0f;
    o->shown = 0.0f;
    o->tick = 0.0f;
    o->flash = 0.0f;
    o->asleep = 0;
    o->rises = 0;
    o->shade = 1.0f;
    o->hurt_n = 0;
    o->shade_to = 1.0f;
    o->turns = 0;
    o->dive = 0;
    o->climbs = 0;
    o->shaft = 0;
    o->rise_fx = 0;
    o->was_idle = 0;
    o->close = 0;
    o->wish = 0;
    o->fx = 0;
    o->nlate = 0;
    o->unk_13578 = 0;
    o->dead_n = 0;
    o->wish_wait = 0;
    o->wish_n = 0;
    memset(o->late_t, 0, sizeof o->late_t);
    rocks_free(o);
    o->look_to = o->look = -2.1991148f;
    o->face_to = o->face = -0x1.921fb6p+0f;
    for (int32_t i = 0; i < 9; i++) {
        const uint8_t weak = i == 1 || i >= 7;
        gxx *x = o->parts[i] = yboss_part(b, 3, i, 0.5f, !weak, k_n[i], 10.0f);
        float *r = &F(float, x, 0xf4);
        if (i >= 7) {                                                    /* .rdata 0x55a048 */
            r[0] = r[1] = r[3] = 999.0f;
            r[2] = 0.9f;
        } else {                                                         /* 0x559fb8, 0x559f28 */
            r[0] = i == 0 ? 99.1f : i == 1 ? (g_ps->rush ? 0.0f : 0.9f) : 99.0f;
            r[1] = 999.0f;
            r[2] = r[3] = 0.0f;
        }
        if (!weak) F(float, x, 0xe8) = 999.0f;
    }
    yboss_mirror((gxx_mirror *)(void *)o->mirror, 0.7529412f, 0.7529412f, 1.0f);
    o->flash = 0.0f;
    o->asleep = 1;
    o->fresh = 1;
    for (int k = 0; k < 17; k++) yfx_preload(s_se[k]);
}

/* ---- the rocks ---- */
/* YSF_004964d0: inside the round floor (four boxes)? */
int32_t yboss4_room(float x, float z)
{
    if (x > 28.0 && x < 42.2 && z > 16.1 && z < 42.1) return 1;
    if (x > 25.9 && x < 44.9 && z > 16.6 && z < 33.6) return 1;
    YSF_TABLE(0x562d08, const double, k_x, [1]) = { 21.8 };
    if (x > k_x[0] && x < 48.0 && z > 18.5 && z < 38.5) return 1;
    return x > 19.2 && x < 51.0 && z > 23.6 && z < 29.9;
}

static float rock_size(float s) { return xf32((long double)xf32(((long double)rnd(40) / 20.0f + 3.5f)) * s); }

/* YSF_004965f0: a rock at (x, y, z); late: another one there so many frames from now. 1: it stands */
int32_t yboss4_grow(yboss4 *o, float x, float y, float z, float s, int32_t late, int32_t hard)
{
    if (late > 0) {
        float *q = o->late_at[o->nlate];
        o->late_t[o->nlate] = o->clock + (uint32_t)late;
        q[0] = x;
        q[1] = y;
        q[2] = z;
        q[3] = s;
        if (++o->nlate > 63) o->nlate = 0;
    }
    if (!yboss4_room(x, z)) return 0;
    for (int i = 0; i < 512; i++) {
        if (!o->rock[i]) continue;
        const float *p = &F(float, o->rock[i], 0x50);
        if ((long double)p[0] - 0.5f < x && (long double)p[0] + 0.5f > x && (long double)p[1] - 0.5f < y && (long double)p[1] + 0.5f > y &&
            (long double)p[2] - 0.5f < z && (long double)p[2] + 0.5f > z) return 0;
    }
    int k = 0;
    while (k < 512 && o->rock[k]) k++;
    if (k == 512) return 0;
    void *slot = pool_alloc(&g_gobj.pool[GP_MESH], 0);
    uint8_t *m = slot ? mesh_new(slot) : 0;
    const float at[3] = { x, y, z };
    ymesh_setup(m, s_o, "data\\map\\mapobj\\gil_ashi\\gil_ashi.ymo", at, s_i, 0, 1, 0, "LABEL", 0, 0);
    uint8_t *c = F(uint8_t *, m, 0x338);
    F(float, c, 0x28) = 0.0f;
    F(uint32_t, c, 0) |= 2;
    F(float, c, 0x18) = 0.0f;
    F(float, m, 0x20) = rock_size(s);
    F(float, m, 0x34) = rock_size(s);
    F(float, m, 0x48) = rock_size(s);
    const uint32_t r1 = random_u15(), r2 = random_u15(), r3 = random_u15(), r4 = random_u15(), r5 = random_u15();
    const float roll = xf32((long double)(int32_t)(r1 % 40) / 100.0f - (long double)(int32_t)(r2 % 40) / 100.0f);
    const float pitch = xf32((long double)(int32_t)(r3 % 40) / 100.0f - (long double)(int32_t)(r4 % 40) / 100.0f);
    const float yaw = xf32((long double)(int32_t)(r5 % 620) / 100.0f);
    D3DXMATRIX t, *mm = (D3DXMATRIX *)(void *)(m + 0x20);
    D3DXMatrixRotationYawPitchRoll(&t, yaw, pitch, roll);
    memcpy(o->rock_r[k], &t, 64);
    memcpy(o->rock_m[k], mm, 64);
    D3DXMatrixMultiply(mm, &t, mm);
    F(float, m, 0xe4) = 1.0f;
    F(uint32_t, m, 0xa0) = 160;
    F(float, m, 0xe8) = 1.0f;
    F(uint32_t, m, 0xa4) = 41;
    F(uint32_t, m, 0xbc) = 1;
    F(float, m, 0xd8) = 10.0f;
    F(uint8_t, m, 0x10e) = 1;
    F(float, m, 0xd4) = 10.0f;
    F(float, m, 0x384) = 0.01f;
    F(float, m, 0x388) = 1.0f;
    F(float, m, 0x38c) = 0.033333335f;
    F(float, m, 0x394) = 0.0f;
    F(float, m, 0x398) = 1.75f;
    F(float, m, 0x39c) = 0.0f;
    F(float, m, 0xa8) = 1.0f;
    F(float, m, 0xb8) = 2.25f;
    F(float, m, 0xf4) = 1.0f;
    F(float, m, 0x100) = 1.0f;
    F(float, m, 0xf8) = 0.0f;
    F(float, m, 0xfc) = 0.0f;
    o->rock_kind[k] = (uint8_t)rnd(255);
    o->rock_v[k] = 0.0f;
    o->rock[k] = (gobj *)(void *)m;
    o->rock_st[k] = 0;
    o->rock_hard[k] = (uint8_t)hard;
    return 1;
}

/* YSF_00496d00: some of them begin to fall: 1 in 20, in a scene 1 in 7 */
void yboss4_topple(yboss4 *o)
{
    for (int i = 0; i < 512; i++) {
        if (!o->rock[i] || o->rock_st[i]) continue;
        if (rnd(100) >= 5 && (rnd(100) >= 10 || !o->b.q.on)) continue;
        const float *m = o->rock_m[i], at[3] = { m[12], m[13], m[14] };
        gs_play_at(160, at);
        o->rock_st[i] = 1;
    }
}

/* YSF_00496df0 (ECX) */
int32_t yboss4_rocks(const yboss4 *o)
{
    int32_t n = 0;
    for (int i = 0; i < 512; i++) n += o->rock[i] != 0;
    return n;
}

static float dist3(const float *a, const float *b)
{
    const float dx = xf32((long double)a[0] - b[0]), dy = xf32((long double)a[1] - b[1]), dz = xf32((long double)a[2] - b[2]);
    const float d2 = xf32((long double)dx * dx + (long double)dy * dy + (long double)dz * dz);
    return xf32(__builtin_sqrtl(d2));
}

/* YSF_00496e30: the ones around (x, y, z) broken */
void yboss4_smash(yboss4 *o, float x, float y, float z, float r)
{
    if (o->b.q.on) return;
    const float p[3] = { x, y, z };
    for (int i = 0; i < 512; i++) {
        if (!o->rock[i] || o->rock_st[i] || o->rock_hard[i]) continue;
        if (dist3(p, &o->rock_m[i][12]) < (long double)r + 1.2f) F(float, o->rock[i], 0xd8) = 0.0f;
    }
}

/* YSF_00496f30 (ECX): the late ones, those that fall, the broken ones */
void yboss4_rocks_step(yboss4 *o)
{
    for (int i = 0; i < 64; i++) {
        if (!o->late_t[i] || o->late_t[i] != o->clock) continue;
        const float *q = o->late_at[i];
        o->late_t[i] = 0;
        yboss4_grow(o, q[0], q[1], q[2], q[3], 0, 0);
    }
    for (int i = 0; i < 512; i++) {
        gobj *g = o->rock[i];
        if (!g) continue;
        float *m = o->rock_m[i];
        if (o->rock_st[i] == 1) {
            m[14] = xf32((long double)m[14] - (long double)STEP * 0.4);
            m[13] = xf32((long double)STEP * 0.02 + m[13]);
            o->rock_v[i] = xf32((long double)o->rock_v[i] - (long double)STEP * 0.05);
            if (o->rock_v[i] < -1.6f) o->rock_v[i] = -1.6f;
            D3DXMATRIX t;
            D3DXMatrixRotationYawPitchRoll(&t, 0.0f, o->rock_v[i], 0.0f);
            D3DXMatrixMultiply(&t, (const D3DXMATRIX *)(const void *)o->rock_r[i], &t);
            D3DXMatrixMultiply(&F(D3DXMATRIX, g, 0x20), &t, (const D3DXMATRIX *)(const void *)m);
            const float d = dist3(PL->pos, m + 12);
            if (F(float, g, 0x384) >= 0.9 && d < 1.6f && !o->b.q.on) hit_player((ghit_src *)(void *)o, PL, 1);
            if (10.0f > F(float, g, 0x58)) {
                o->rock_st[i] = 0;
                let_go(g);
                o->rock[i] = 0;
            }
        }
        if (!o->rock_st[i] && o->drip && o->clock % 12 == (uint32_t)((o->rock_kind[i] + i) % 12) && rnd(20) < 10) {
            const float at[3] = { m[12], xf32((long double)m[13] + 1.0f), m[14] };
            fx_spawn(229, at, s_o, s_i, 0, 1, &o->b.stats, 0.0f, 3.0f, 2, 0, -1);
        }
        if (1.0f > F(float, g, 0xd8)) {
            F(float, g, 0x388) = 0.0f;
            F(float, g, 0x38c) = 0.033333335f;
            if (!o->rock_st[i]) {
                static const float k_s[3] = { 0.7f, 0.7f, 0.7f };
                o->rock_st[i] = 10;
                void *x = fx_spawn(70, s_o, s_o, s_i, 0, 1, &o->b.stats, 0.0f, 1.0f, 2, 0, -1);
                if (x) {
                    memcpy(m, (uint8_t *)g + 0x20, 64);
                    yfx_attach(x, m, s_o, s_o, k_s, 1);
                }
                const float at[3] = { m[12], m[13], m[14] };
                gs_play_at(159, at);
            }
        }
        if (0.0f == F(float, g, 0x384)) {
            let_go(g);
            o->rock[i] = 0;
            o->rock_st[i] = 0;
        }
    }
}

/* ---- the AI ---- */
static void fx_off(yboss4 *o)
{
    if (!o->fx) return;
    F(uint8_t, o->fx, 0x194) = 1;
    o->ring_at[0] = o->ring_at[1] = o->ring_at[2] = 999.0f;
    o->fx = 0;
}
static void blend_to(yboss4 *o, int32_t m)
{
    anim_snap_blend(o->b.mdl[0]);
    anim_set(&o->b.ctl, m, 1, 0, 0xffffffffu);
    o->b.state = m;
}
static uint8_t in_dive(int32_t s) { return (s >= 13 && s <= 15) || (s >= 20 && s <= 22); }
static void attack(yboss4 *o)
{
    o->b.atk_id = (++*G.seq5 & 0xffffffu) | 0x5000000u;
    o->b.prev = o->b.state;
}
/* what a hit asked for (13 or 20), once so many asked */
static void wished(yboss4 *o, int32_t which, int32_t motion)
{
    static const int32_t k_max[3] = { 0, 1, 2 };
    const int32_t s = o->b.state;
    if (o->wish != which) return;
    if (s != 12 && s != 16 && !in_dive(s) && !o->wish_wait) {
        if (++o->wish_n > k_max[o->diff]) {
            blend_to(o, motion);
            o->cue = 0;
            fx_off(o);
            o->wish_n = 0;
            o->wish = -which;
        } else o->wish_wait = 10;
    }
    if (o->wish == which) o->wish = 0;
}
/* does it climb after motion 16? Below half its HP on Hard, a quarter on Easy; a third: retail compares the difficulty with 0x15 */
static uint8_t low(const yboss4 *o)
{
    const pstats *s = &o->b.stats;
    return ((long double)s->max_hp * 0.5f > s->hp && o->diff >= 1) || ((long double)s->max_hp / 3.0f > s->hp && o->diff == 0x15) ||
           ((long double)s->max_hp * 0.25f > s->hp && o->diff == 0);
}
static void dive_dice(yboss4 *o)
{
    o->b.state = 16;
    o->dive = low(o) && rnd(100) < 50;
}
static void dive_turns(yboss4 *o)
{
    o->b.state = 16;
    o->dive = low(o) && (o->turns & 1);
    o->turns++;
}
static void yaw_at(yboss4 *o, float a)
{
    o->b.q.yaw = a;
    o->b.yaw = a;
    o->b.q.f_3c = 0.0f;
    D3DXMatrixRotationY((D3DXMATRIX *)&o->b.local, a);
}
static void place(yboss4 *o, float y, float z)
{
    float *p = yboss_pos(&o->b);
    p[0] = 35.0f;
    p[1] = y;
    p[2] = z;
}
static void pl_place(float y, float z)
{
    PL->pos[0] = 35.0f;
    PL->pos[1] = y;
    PL->pos[2] = z;
}
static void camera(float up, float dist)
{
    uint8_t *c = *G.cam;
    const float *p = PL->pos;
    F(int32_t, c, 0x4e8) = 1;
    F(float, c, 0x508) = p[0];
    F(float, c, 0x50c) = p[1];
    F(float, c, 0x864) = up;
    F(float, c, 0x510) = p[2];
    F(float, c, 0x6c8) = dist;
}
static void fade(float target, float speed)
{
    G.fade->rgb = 0xffffffu;
    G.fade->speed = speed;
    G.fade->rgb2 = 0;
    G.fade->target = target;
}

/* 0x497e27 .. 0x49803d, motion 19: it waits at the shaft's foot while the player falls */
static void next_19(yboss4 *o)
{
    const float *t = PL->pos;
    if (o->shaft == 3 && t[1] < 100.0f) pl_place(500.0f, 34.0f);
    if (o->shaft == 3 && o->clock - o->climb_t > 100 && t[1] > 200.0f && t[1] < 250.0f) {
        fade(1.0f, 0.01f);
        o->shaft = 4;
    }
    if (o->shaft != 4 || o->clock - o->climb_t <= 100 || !(t[1] > 100.0f) || !(150.0f > t[1])) return;
    fade(0.0f, 0.005f);
    G.fade->alpha = 1.0f;
    pl_place(30.0f, 20.0f);
    o->shaft = 0;
    o->wish = 0;
    o->b.state = 17;
    place(o, 10.0f, 34.0f);
    yaw_at(o, 0.0f);
    actor_place(PL, PL->pos, 0.0f);
    camera(1.5f, 18.0f);
    *G.cam_on = 1;
}
/* 0x49803d .. 0x498316, motion 23: from side to side, then down; or into the shaft */
static void next_23(yboss4 *o)
{
    o->climbs++;
    o->climb_t = o->clock;
    if (o->shaft == 3) {
        o->b.state = 19;
        place(o, 10.0f, 34.0f);
        yaw_at(o, 0.0f);
    } else if (o->shaft == 1) {
        place(o, 490.0f, 35.0f);
        o->b.state = 23;
        o->wish = 0;
        yaw_at(o, 1.4137167f);
        pl_place(500.0f, 34.0f);
        actor_place(PL, PL->pos, 0.0f);
        pstats *s = &g_ps->stats;
        s->mp = xf32((long double)s->max_mp * 0.5f + s->mp);
        if (s->mp > s->max_mp) s->mp = s->max_mp;
        G.charge[0] = 0;
        G.charge[1] = 0;
        hp_hud();
        g_ps->dirty |= 4;
        ps_update();
        o->shaft = 2;
        camera(-6.9f, 22.0f);
        F(float, *G.cam, 0x46c) = 700.0f;
        o->arms = 0;
        o->narm = 0;
        fade(0.0f, 0.006f);
        G.fade->alpha = 1.0f;
        *G.cam_on = 1;
    } else if (o->shaft == 2) return;
    else if (o->climbs > 2 * o->diff + 1) {
        o->b.state = 17;
        o->wish = 0;
        place(o, 10.0f, 34.0f);
        yaw_at(o, 0.0f);
    } else {
        yaw_at(o, o->climbs % 2 == 1 ? 2.7488937f : 0.3926991f);
        o->b.state = 23;
        o->wish = 0;
    }
}
/* a chain's next motion; 0: none */
static int32_t chained(int32_t s) { return s == 13 || s == 14 || s == 20 || s == 21 ? s + 1 : 0; }

/* 0x498772 .. 0x498a52: by where the player stands and how many rocks there are */
static int32_t by_place(yboss4 *o)
{
    const float x = PL->pos[0], z = PL->pos[2];
    const uint8_t mid = z > 20.0f && z < 36.0f;
    if (yboss4_rocks(o) > 100 || (yboss4_rocks(o) > 30 && rnd(100) < 10)) return 12;
    if (x > 10.0f && 24.0f > x && mid) return 5;
    if (44.0f < x && 52.0f > x && mid) return 4;
    uint8_t left;
    if (x > 10.0f && 34.0f > x && mid) {
        if (rnd(100) < 60 && !o->diff) return x > 30.0f ? 9 : 8;
        left = 1;
    } else if (34.0f < x && x < 52.0f && mid) {
        if (rnd(100) < 60 && !o->diff) return 38.0f > x ? 9 : 10;
        left = 0;
    } else {
        if (yboss4_rocks(o) > 32) return 12;
        if (x > 10.0f && 35.0f > x) left = 1;
        else if (34.0f < x && 52.0f > x) left = 0;
        else return 0;
    }
    const uint8_t second = rnd(100) < 50 && !o->diff;
    return left ? (second ? 6 : 5) : second ? 7 : 4;
}

/* 0x498395 .. 0x498a52 */
static void next_any(yboss4 *o, float d)
{
    yboss *b = &o->b;
    const pstats *s = &b->stats;
    if ((yboss4_rocks(o) > 100 || (yboss4_rocks(o) > 20 && rnd(100) < 10)) && !in_dive(b->state)) {
        b->state = 12;
        if (o->diff >= 1 && yboss4_rocks(o) < 40 && rnd(100) < 50) b->state = 16;
        return;
    }
    if (6.0f > d && yboss4_rocks(o) <= 100 && !in_dive(b->state)) {
        const float x = PL->pos[0];
        if (x > 10.0f && 34.0f > x) b->state = 5;
        else if (33.0f < x && x < 52.0f) b->state = 4;
        return;
    }
    if (b->state == 22 || b->state == 15) {
        if (b->state == 22 ? s->hp < ((long double)s->max_hp + s->max_hp) / 3.0f : s->hp < (long double)s->max_hp * 0.5f) {
            dive_turns(o);
            return;
        }
        const int32_t r = rnd(100);
        o->wish = 0;
        b->state = r >= 50 ? 12 : 4;
        return;
    }
    const int32_t n = chained(b->state);
    b->state = n ? n : by_place(o);
}

/* 0x497aa9 .. 0x498aa1: a motion over: the next */
static void next(yboss4 *o, float d)
{
    yboss *b = &o->b;
    const pstats *s = &b->stats;
    o->close = 0;
    if ((long double)s->max_hp - (long double)s->max_hp * 0.25f < s->hp) {
        const int32_t n = chained(b->state);
        if (b->state == 22 || b->state == 15) {
            b->state = 0;
            o->wish = 0;
        } else if (n) b->state = n;
        else if (PL->pos[2] > 31.0f && rnd(100) < 20) b->state = 12;
        else b->state = rnd(100) >= 40 ? 0 : 11;
    } else if (b->state == 12) {
        if (s->hp < (long double)s->max_hp * 0.25f) dive_dice(o);
        else if ((long double)s->max_hp / 3.0f > s->hp) {
            if (rnd(100) < 50) dive_dice(o);
            else {
                b->state = 5;
                o->wish = 0;
            }
        } else {
            b->state = 4;
            o->wish = 0;
        }
    } else if (b->state == 19) next_19(o);
    else if (b->state == 23) next_23(o);
    else if (b->state == 16) {
        if (o->dive && !(1.0f > g_ps->stats.hp)) {
            o->dive = 0;
            b->state = 23;
            o->wish = 0;
            o->climbs = 0;
            yaw_at(o, 0.3926991f);
        } else {
            b->state = 17;
            o->wish = 0;
            o->climbs = 0;
        }
    } else next_any(o, d);
    o->cue = 0;
    o->unk_278 = 0;
    anim_set(&b->ctl, b->state, 0, 0, 0xffffffffu);
    attack(o);
}

static float wrapped(float d)
{
    while (-PI_D > d) d = xf32((long double)d + PI2_D);
    while (PI_D < d) d = xf32((long double)d - PI2_D);
    return d;
}
/* 0x498aa1 .. 0x498c32: while a motion runs: turned to the player before it strikes, else ahead */
static void aim(yboss4 *o, int32_t f)
{
    yboss *b = &o->b;
    const int32_t s = b->state;
    if ((s == 6 && f >= 145 && f <= 160) || (s == 7 && f >= 191 && f <= 206) || (s == 4 && f >= 80 && f <= 98) || (s == 5 && f >= 111 && f <= 129)) {
        const float *p = yboss_pos(b);
        const float dx = xf32((long double)PL->pos[0] - p[0]), dz = xf32((long double)PL->pos[2] - p[2]);
        float a = wrapped(xf32(x87_rt(-0x1.921fb6p+0) - xf32(crt_atan2(dz, dx))));
        if (a > 0x1.921fb6p-1f) a = 0x1.921fb6p-1f;
        if (a < -0x1.921fb6p-1f) a = -0x1.921fb6p-1f;
        b->q.yaw = a;
    } else {
        if (s == 23) return;
        b->q.yaw = 0.0f;
    }
    if (!(b->q.yaw == b->yaw)) b->q.f_3c = 0.02f;
    b->q.r = 50.0f;
}

/* 0x498c32 .. 0x498cff */
static void dying(yboss4 *o)
{
    yboss *b = &o->b;
    if (o->dead_n == 70) {
        if (g_ps->ta_on) g_ps->unk_1394 = 0;
        else if (1.0f <= g_ps->stats.hp && !o->ended) {
            o->ended = 1;
            G.won[21] = 1;
            G.won_b[0x48] = 1;
            g_yboss_calls.ach_boss4();
            F(int32_t, G.bar, 4) = 0;
            ypl_boosts_end();
        }
    }
    if (o->dead_n) return;
    G.shake[0] = 0.0f;
    *G.shake_t = 240;
    G.shake[1] = 0.4f;
    G.shake[2] = 0.0f;
    G.blur[0] = 0.8f;
    G.blur[1] = -0.002f;
    yboss_award(&b->stats);
    o->dead_n = 2;
    b->state = 18;
    anim_snap_blend(b->mdl[0]);
    anim_set(&b->ctl, b->state, 1, 0, 0xffffffffu);
    attack(o);
}

/* 0x498d43 .. 0x4992d2: the fall down the shaft: hands from the walls every 40 units */
static void arm(yboss4 *o, int32_t id, int32_t i, int32_t side, void **keep)
{
    static const float k_s[3] = { 4.0f, 4.0f, 4.0f };
    const float at[3] = { 35.0f, xf32(500 - i * 40), 30.0f }, rot[3] = { 0.0f, xf32((long double)(side % 2) * PI_D), 0.0f };
    void *x = fx_spawn(id, at, rot, k_s, 0, 1, &o->b.stats, 0.0f, 3.0f, 2, 0, -1);
    if (keep) *keep = x;
}
static void shaft(yboss4 *o)
{
    gplayer *pl = PL;
    if ((long double)(580 - o->arms * 40) > pl->pos[1]) {
        const int32_t side = rnd(100), n = o->arms;
        if (n == 0 || n == 1 || (n >= 7 && n <= 9)) arm(o, 284, n, side, 0);
        else {
            arm(o, 283, n, side, &o->arm_fx[o->narm]);
            o->arm_y[o->narm] = xf32((long double)xf32(500 - n * 40) + 10.0f);
            o->arm_i[o->narm] = o->arms;
            o->arm_side[o->narm] = side;
            o->narm++;
        }
        o->arms++;
    }
    for (int32_t i = 0; i < o->narm; i++) {
        if (!o->arm_fx[i]) continue;
        const int32_t odd = o->arm_side[i] % 2;
        const float *p = pl->pos, y = o->arm_y[i];
        if (!((odd ? odd == 1 && p[0] > 30.0f : 40.0f > p[0]) && p[1] < y && p[1] > (long double)y - 4.0f)) continue;
        hit_player((ghit_src *)(void *)o, pl, 1);
        arm(o, 285, o->arm_i[i], o->arm_side[i], 0);
        const float at[3] = { 35.0f, xf32(500 - o->arm_i[i] * 40), 30.0f };
        gs_play_at(164, at);
        F(float, o->arm_fx[i], 0x54) = 1000.0f;
        F(uint8_t, o->arm_fx[i], 0x194) = 1;
        o->arm_fx[i] = 0;
    }
    pl->pos[2] = 28.0f;
    if (pl->pos[0] < 28.0f) pl->pos[0] = 28.0f;
    if (42.0f < pl->pos[0]) pl->pos[0] = 42.0f;
    F(float, pl, 0x4d0) = pl->pos[0];
    F(float, pl, 0x4d8) = pl->pos[2];
}

/* YSF_00497590 */
void yboss4_think(yboss4 *o)
{
    yboss *b = &o->b;
    if (*G.whole) {
        const int32_t f = crt_ftol(yfloor(b->ctl.t));
        if (1.0f <= b->stats.hp) {
            const D3DMATRIX *m = model_node_world(b->mdl[0], "f_0015");
            const float d = m ? dist3(PL->pos, &m->_41) : 999.0f;
            wished(o, 1, 13);
            wished(o, 2, 20);
            const int32_t s = b->state;
            if (o->close && 6.0f > d && (s == 0 || (f < 385 && s == 12) || (f < 93 && s == 4) || (f < 124 && s == 5) || (f < 180 && s == 6) || (f < 226 && s == 7))) {
                if (s == 0) o->was_idle = 1;
                blend_to(o, 11);
                o->cue = 0;
                fx_off(o);
                o->close = 0;
            }
            if (b->ctl.flags & 1) next(o, d);
            else aim(o, f);
        } else dying(o);
        yboss_hud(b);
    }
    if (o->shaft == 3 || o->shaft == 4) shaft(o);
}

/* YSF_0049e870 (cdecl: the draw record's) */
void yboss4_draw(drawrec *r, yboss4 *o)
{
    (void)r;
    yboss *b = &o->b;
    const uint8_t on = !(0.0f == b->glow);
    if (on) rs_upload_glow(b->glow);
    if (!(0.0f == o->flash)) {
        g_glow[0] = g_glow[1] = g_glow[2] = o->flash;
        g_glow[3] = 0.0f;
        IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 23, g_glow, 1);
    }
    if (*G.no_draw) {
        *G.no_draw = 0;
        return;
    }
    if (0.0f < o->shown) yboss_body(b->mdl[0], xf32((long double)b->alpha * o->shown), *g_dp3bump ? 0x300u : 0x100u);
    if (o->shown < 0.95) b->mdl[0]->alpha = xf32(1.0f - (long double)o->shown);
    if (!(0.0f == o->flash)) rs_upload_glow(0.0f);
    if (on) rs_upload_glow(0.0f);
}
