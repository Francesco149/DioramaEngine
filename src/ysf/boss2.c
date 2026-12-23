/* ysf/boss2.c — GoBoss2 (it flies over a floor of 32 x 2 tiles that its waves turn over), see ysf/boss.h. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gaistep.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rhud.h"
#include "rgoxx.h"
#include "rinput.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/mesh.h"
#include "ysf/plstate.h"
#include "ysf/scene.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define NPI2 (-0x1.921fb6p+0f)
#define PI_F 0x1.921fb6p+1f
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };

static const char *const s_mdl[2] = { "data\\enemy\\boss2\\boss2.ymo", "data\\enemy\\boss2\\l\\boss2_l.ymo" };   /* .rdata 0x55c540 */
static const char *const s_node[6] = { "f_0028", "f_0029", "f_0074", "f_0075", "f_0086", "f_0087" };              /* 0x55c560: its wings */
YSF_TABLE(0x55c5e8, const uint16_t, s_se, [9]) = { 123, 124, 125, 126, 127, 140, 239, 247, 118 };                                 /* 0x55c5e8 */

/* YSF_00480a30 */
void *yboss2_new(void *o)
{
    uint8_t *p = o;
    const uint32_t id = ++*G.seq3;
    gobase_init(o, 3, (id & 0xffffffu) | 0x3000000u);
    *(const void **)o = G.vt2;
    yboss_parts_new(p + 0x160);
    memset(p + 0x4500, 0, 16);
    memset(p + 0x160, 0, 0x260);
    F(int32_t, p, 0x5c4) = 0;
    return o;
}

static void tile_free(yboss2 *o, int32_t i)
{
    gobj *m = o->tile[i];
    if (!m) return;
    m->state |= 2;
    m->flags &= ~0x80u;
    o->tile[i] = 0;
}
static void tiles_free(yboss2 *o)
{
    for (int32_t i = 0; i < o->ntile; i++) tile_free(o, i);
    o->ntile = 0;
}

/* YSF_00480d00 (EDI o, handed back; the stack argument the same) */
yboss2 *yboss2_setup(yboss2 *o)
{
    static const float k_part[2][4] = { { -0.5f, 0.1f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } };   /* .rdata 0x55a16c: the parts' resistances */
    yboss *b = &o->b;
    yboss_models(b, s_mdl, 2, 472, ".\\object\\go_boss2.cpp");
    b->alpha = 1.0f;
    o->face = NPI2;
    o->face_to = NPI2;
    ystats_by_kind(1, &b->stats);
    yboss_volumes(b, &o->nvol, &o->vols, o->contact, 1, 0.66f);
    const int32_t d = o->diff = g_ps->difficulty;
    if (d == 0 && g_ps->rush == 1) {
        if (!g_ps->ta_on && g_ps->tries >= 10) {
            float k = xf32((long double)(5 - g_ps->tries));
            if (k < -50.0f) k = -50.0f;
            b->stats.str = xf32((long double)b->stats.str + k);
            b->stats.def = xf32((long double)k + b->stats.def);
        }
    } else if (!g_ps->rush) {
        b->stats.str = xf32((long double)b->stats.str + 5.0f);
        b->stats.def = xf32((long double)b->stats.def + 5.0f);
    }
    o->unk_4410[0] = o->unk_4410[1] = o->unk_4410[2] = 0.2f;
    o->nhit = 0;
    o->shot = 0;
    o->dead_f = 0;
    o->dead_n = 0;
    o->hurt_t = 0.0f;
    o->side = 0;
    o->odd = 0;
    o->beat_t = 0.0f;
    o->beat = 0;
    memcpy(G.route, d ? G.routes[1] : G.routes[0], 480);
    for (int k = 0; k < 6; k++) {
        rnode *n = model_node(b->mdl[0], s_node[k]);
        o->wing[k] = n ? (uint8_t *)n + 0x40 : 0;
    }
    for (int32_t i = 0; i < 2; i++) {
        o->parts[i] = yboss_part(b, 1, i, 0.5f, i == 1, i ? 8 : 31, 10.0f);
        memcpy(&F(float, o->parts[i], 0xf4), k_part[i], 16);
        if (i == 1) F(float, o->parts[i], 0xe8) = 999.0f;
    }
    yboss_mirror(&o->mirror, 1.0f, 1.0f, 1.0f);
    o->flash = 0.0f;
    tiles_free(o);
    memset(o->vy, 0, sizeof o->vy);
    memset(o->turn, 0, sizeof o->turn);
    memset(o->st, 0, sizeof o->st);
    memset(o->used, 0, sizeof o->used);
    o->wave = 0.0f;
    o->scripted = 0;
    for (int32_t x = 45; x < 77; x += 2)
        for (int32_t z = -1; z < 3; z += 2) {
            const float at[3] = { (float)x, 2.5f, (float)z };
            const int32_t end = x == 45 || x == 75;
            o->fixed[o->ntile] = 0;
            void *slot = pool_alloc(&g_gobj.pool[GP_MESH], 0);
            uint8_t *m = slot ? mesh_new(slot) : 0;
            if (end) o->fixed[o->ntile] = 1;
            ymesh_setup(m, s_o, end ? "data\\map\\mapobj\\yuka35_01\\yuka35_01.ymo" : "data\\map\\mapobj\\yuka35_00\\yuka35_00.ymo", at, s_i, 0, 1, 0, "LABEL", 0, 0);
            uint8_t *a = F(uint8_t *, m, 0x338);
            F(float, a, 0x28) = 0.0f;
            F(uint32_t, a, 0) |= 2;
            F(float, a, 0x18) = 0.0f;
            o->tile[o->ntile] = (gobj *)(void *)m;
            o->life[o->ntile] = 1.0f;
            o->ntile++;
        }
    for (int k = 0; k < 9; k++) yfx_preload(s_se[k]);
    return o;
}

/* YSF_00480b10 */
void yboss2_dtor(yboss2 *o)
{
    ((gobj *)(void *)o)->vt = G.vt2;
    tiles_free(o);
    yboss_free(&o->b, 2, &o->vols, o->parts, 2, &o->mirror);
}

/* YSF_00480af0 (YSF_00486f40 is pool_free) */
gobj *yboss2_delete(gobj *o, int32_t f)
{
    yboss2_dtor((yboss2 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS2], o);
    return o;
}

/* YSF_004838f0 (ECX d, EDI o): a command of the script: 125 its own flight, 127 / 126 the elephant's place and way, the rest every boss's */
void yboss2_cmd(const int32_t *d, yboss2 *o, uint32_t n)
{
    yboss *b = &o->b;
    float *p = yboss_pos(b);
    if (d[0] == 125) o->scripted = 1;
    else if (d[0] == 127) {
        gobj *m = ymesh_find("zou01");
        if (!m) return;
        fx_spawn(274, p, s_o, s_i, 0, 1, &b->stats, 0.0f, 1.0f, 255, 0, -1);
        memcpy(&F(float, m, 0x50), p, 12);
    } else if (d[0] == 126) {
        gobj *m = ymesh_find("zou01");
        if (!m) return;
        const float to[3] = { p[0], F(const float, d, 4), p[2] };
        ymesh_send((uint8_t *)m, to, F(const float, d, 8), F(const float, d, 0xc));
    } else boss_script_cmd(&b->q, d, n, (gobj *)(void *)b);
}

/* ---- the flight ---- */
static void motion(yboss2 *o, int32_t k)
{
    o->b.prev = o->b.state;
    o->b.state = k;
    anim_set(&o->b.ctl, k, 1, 0, 0xffffffffu);
}

/* toward to: half of the speed on a route */
static void fly(yboss2 *o, const float *to, int32_t half)
{
    yboss *b = &o->b;
    const float *p = yboss_pos(b);
    memcpy(b->q.to, to, 12);
    for (int k = 0; k < 3; k++) b->q.vel[k] = xf32((long double)to[k] - p[k]);
    vec3_normalize(b->q.vel, b->q.vel);
    const float v = half ? xf32((long double)o->speed * 0.5f) : o->speed;
    for (int k = 0; k < 3; k++) b->q.vel[k] = xf32((long double)v * b->q.vel[k]);
}

/* the next point of the route; 4 left: motion 8 */
static void fly_next(yboss2 *o)
{
    o->nfly++;
    o->slow = o->nmove ? 0.0f : 0.9f;
    const float *to = &G.route[3 * o->path];
    o->path++;
    fly(o, to, 1);
}
static void fly_start(yboss2 *o, float blend, float rate)
{
    o->turn_t = blend;
    o->speed = 0.4f;
    o->turn_k = rate;
}

/* the rush over the floor */
static void rush(yboss2 *o)
{
    o->accel = xf32((long double)o->accel * 1.5f);
    o->speed = 0.020000001f;
    motion(o, 8);
    o->top = 0.5f;
    o->delay = 100;
}

static int32_t more(const yboss2 *o) { return (o->diff > 0) + 1; }
static int32_t rnd(int32_t n) { return (int32_t)random_u15() % n; }

static void face_player(yboss2 *o, int32_t slow)
{
    const float *t = (*G.player)->pos, *p = yboss_pos(&o->b);
    yboss_face(&o->b, xf32((long double)t[0] - p[0]), xf32((long double)t[2] - p[2]), slow);
}

/* the flap of motion 10 */
static void flap(yboss2 *o)
{
    o->top = 0.7f;
    o->accel = 0.01f;
    o->puff = 4.0f;
    o->puff_v = 0.0f;
    o->puff_up = 0.09f;
    o->puff_down = 0.07f;
}
static void still(yboss2 *o)
{
    o->b.q.r = 0.0f;
    o->top = 0.0f;
    o->cue = 0;
    o->accel = 0.0f;
    o->nfly = 0;
    o->nmove = 0;
}
static void again(yboss2 *o)
{
    yboss *b = &o->b;
    anim_set(&b->ctl, b->state, 0, 0, 0xffffffffu);
    b->atk_id = (++*G.seq3 & 0xffffffu) | 0x3000000u;
    b->prev = b->state;
}
static void fall(yboss2 *o, float rate)
{
    yboss *b = &o->b;
    *G.ta_run = 0;
    b->q.alpha = 0.0f;
    b->q.alpha_rate = rate;
    if (rate < 0.005f && 0.0f >= b->alpha) {
        b->alpha = 0.0f;
        G.bar->on = 0;
    }
    if (b->state != 12) {
        for (int i = 0; i < 2; i++) o->parts[i]->u.attack.kind = 0;
        anim_snap_blend(b->mdl[0]);
        b->state = 12;
        anim_set(&b->ctl, 12, 1, 0, 0xffffffffu);
        yboss_award(&b->stats);
    }
    if (b->ctl.flags & 1) o->dead = 1;
}

/* YSF_00481720: its flight in a scene */
void yboss2_scene(yboss2 *o)
{
    yboss *b = &o->b;
    const float *p = yboss_pos(b);
    const float *t = (*G.player)->pos;
    if (!*G.whole) return;
    if (!(1.0f <= b->stats.hp)) {
        fall(o, 0.01f);
        yboss_hud(b);
        return;
    }
    switch (o->act) {
    case 5:
        if (0.0f == b->q.r && o->nmove) {
            b->q.r = 0.5f;
            o->nmove = 0;
            o->slow_n = 0;
            if (!o->nfly) fly_start(o, 0.0f, 0.1f);
            o->path = 0;
            o->slow = 0.9f;
            o->nfly++;
            o->last = 0;
            fly(o, G.perch, 0);
        } else if (0.0f == b->q.r) o->wait = 0;
        break;
    case 6: case 7: case 10: face_player(o, 1); break;
    case 8: {
        o->turn_t = 1.0f;
        o->speed = 1.0f;
        memcpy(b->q.to, t, 12);
        b->q.to[1] = 6.5f;
        float *v = b->q.vel;
        for (int k = 0; k < 3; k++) v[k] = xf32((long double)b->q.to[k] - p[k]);
        b->q.r = 0.625f;
        if (!((long double)v[1] * v[1] + (long double)v[0] * v[0] + (long double)v[2] * v[2] > 0.390625f)) b->q.r = 0.0f;
        else {
            vec3_normalize(v, v);
            o->speed = 0.080000006f;
            for (int k = 0; k < 3; k++) v[k] = xf32((long double)v[k] * 0.080000006f);
        }
        o->turn_k = 0.1f;
        break;
    }
    case 9:
        if (0.0f == b->q.r && o->nmove) {
            if (o->nmove == 4) rush(o);
            o->nmove--;
            b->q.r = 0.5f;
            o->slow_n = 0;
            if (!o->nfly) {
                fly_start(o, 0.0f, 0.05f);
                int32_t k;
                if (t[0] < 60.0f) k = -5.0f > p[2] ? rnd(more(o)) + 6 : rnd(3) + 4;
                else k = -5.0f > p[2] ? rnd(more(o)) + 2 : rnd(3);
                o->path = 5 * k;
            }
            fly_next(o);
        } else if (0.0f == b->q.r) o->wait = 0;
        break;
    default: face_player(o, 0);
    }
    if (b->state == 7 && (b->ctl.flags & 1)) o->wait = 0;
    if (!o->wait) {
        still(o);
        switch (o->act) {
        case 1:
            motion(o, 1);
            o->act = 1;
            o->wait = 40;
            break;
        case 2:
            o->puff_n = 0;
            o->nmove = 1;
            motion(o, 10);
            flap(o);
            random_u32();
            o->wait = 40;
            break;
        case 3: case 4: case 5:
            b->q.r = 0.0f;
            o->act = 7;
            o->wait = 100;
            motion(o, 2);
            b->prev = 9;
            break;
        case 6: case 7: case 8: case 9:
            motion(o, 1);
            o->wait = o->act == 9 ? 30 : 100;
            o->act = 2;
            break;
        default:
            o->wait = 60;
            o->act = 5;
            o->puff_n = 0;
            o->nmove = 1;
            motion(o, 10);
            flap(o);
        }
    }
    if (o->wait) o->wait--;
    if (b->ctl.flags & 1) {
        if (b->state == 7) o->cue = 0;
        else if (b->state == 9) b->state = 1;
        else if (b->state == 8 || b->state == 10) b->state = 0;
        again(o);
    }
    yboss_hud(b);
}

/* in a fight now and then (2 in 100 a call, 60 calls apart) something bursts at the edge */
static void burst(yboss2 *o)
{
    yboss *b = &o->b;
    if (!o->shot && rnd(100) < 2) {
        static const float k_x[3] = { 60.0f, 48.0f, 72.0f };
        static const float k_rot[3] = { 0.0f, 0x1.921fb6p+0f, 0.0f };
        o->shot = 1;
        o->shot_n = 0;
        float at[3] = { k_x[rnd(3)], 3.7f, 6.0f };
        fx_spawn(59, at, s_o, s_i, 0, 1, &b->stats, 20.0f, 3.0f, 2, 0, -1);
        at[2] = -6.0f;
        fx_spawn(59, at, s_o, s_i, 0, 1, &b->stats, 20.0f, 3.0f, 2, 0, -1);
        at[2] = 0.0f;
        fx_spawn(286, at, k_rot, s_i, 0, 1, &b->stats, xf32((long double)o->diff * 10.0f), 3.0f, 2, 0, -1);
    }
    if (o->shot == 1 && ++o->shot_n > 60) {
        o->shot = 0;
        o->shot_n = 0;
    }
}

/* a tile that has not been turned? */
static int32_t floor_whole(const yboss2 *o)
{
    int32_t r = 0;
    for (int32_t i = 0; i < o->ntile; i++)
        if (!o->fixed[i] && 0.0f == o->turn[i]) r = 1;
    return r;
}

/* YSF_00482380: its AI */
void yboss2_think(yboss2 *o)
{
    yboss *b = &o->b;
    const float *p = yboss_pos(b);
    if (!*G.whole) return;
    if (!(1.0f <= b->stats.hp)) {
        fall(o, 0.0031f);
        yboss_hud(b);
        return;
    }
    burst(o);
    const float *t = (*G.player)->pos;
    switch (o->act) {
    case 5:
        if (0.0f == b->q.r && o->nmove) {
            b->q.r = 0.5f;
            o->nmove = 0;
            o->slow_n = 0;
            if (!o->nfly) fly_start(o, 0.0f, 0.1f);
            o->slow = 0.9f;
            o->nfly++;
            do {
                o->path = rnd(4);
                if (o->diff && o->path) o->path += 3;
            } while (o->path == o->last);
            o->last = o->path;
            fly(o, &G.perch[3 * o->path], 0);
        } else if (0.0f == b->q.r) o->wait = 0;
        break;
    case 6: case 7: case 10: face_player(o, 1); break;
    case 8:                                                              /* to where its breath went */
        if (!o->aimed) for (int k = 0; k < 3; k++) o->look[k] = xf32((long double)t[k] - p[k]);
        yboss_face(b, o->look[0], o->look[2], 1);
        break;
    case 9:
        if (0.0f == b->q.r && o->nmove) {
            if (o->nmove == 4) {
                rush(o);
                if (o->diff) o->odd = rnd(2) + 1;
                yboss_light(b, G.light_set2, G.light_rec2, 23.0f, 160, 80);
            }
            o->nmove--;
            b->q.r = 0.5f;
            o->slow_n = 0;
            if (!o->nfly) {
                fly_start(o, 0.0f, 0.05f);
                const int32_t left = floor_whole(o) ? t[0] < 60.0f : t[0] > 60.0f, back = -5.0f > p[2];
                o->side = !left;
                o->path = 5 * (left ? (back ? rnd(more(o)) + 6 : rnd(3) + 4) : (back ? rnd(more(o)) + 2 : rnd(3)));
            }
            fly_next(o);
        } else if (0.0f == b->q.r) o->wait = 0;
        break;
    default: face_player(o, 0);
    }
    if (b->state == 7 && (b->ctl.flags & 1)) o->wait = 0;
    if (!o->wait) {
        still(o);
        switch (o->act) {
        case 2:
            o->puff_n = 0;
            o->nmove = 1;
            motion(o, 10);
            flap(o);
            random_u15();                                                /* (% 3: every case the same) */
            if (!(-5.0f > p[2]) && (rnd(100) >= 80 || o->nhit <= 4)) {
                o->act = 5;
                o->nmove = 1;
            } else {
                o->nhit = 0;
                o->nmove = 5;
                o->act = 9;
            }
            o->wait = 999;
            break;
        case 1:
            if (xf32(__builtin_fabsl(xf32((long double)p[0] - 60.0f))) > 2.0f || xf32(__builtin_fabsl(p[2])) < 5.0f) {
                o->act = 6;
                o->wait = 1120;
                motion(o, 7);
            } else if (rnd(50) < 25) {
                o->aimed = 0;
                o->act = 8;
                o->wait = 1120;
                motion(o, 3);
            } else {
                o->act = 7;
                o->wait = 100;
                motion(o, 2);
            }
            break;
        case 3: case 4: case 5:
            b->q.r = 0.0f;
            o->aimed = 0;
            motion(o, 9);
            o->wait = 60;
            o->act = 1;
            break;
        case 6: case 7: case 8: case 9:
            o->aimed = 0;
            motion(o, 1);
            o->wait = o->act == 9 ? 30 : 100;
            o->act = 2;
            break;
        default:
            motion(o, 1);
            o->wait = 60;
            o->act = 1;
        }
    }
    if (o->wait) o->wait--;
    if (b->ctl.flags & 1) {
        if (b->state == 3) b->state = 7;
        else if (b->state == 9) b->state = 1;
        else if (b->state == 8 || b->state == 10) b->state = 0;
        o->cue_se = 0;
        again(o);
    }
    yboss_hud(b);
}

/* ---- its breath's balls: 128 of them ---- */
/* YSF_004836f0 */
void yboss2_ball(yboss2 *o, int32_t id, float x, float y, float z, float vx, float vy, float vz, int32_t quiet)
{
    const float at[3] = { x, y, z }, v[3] = { vx, vy, vz };
    int32_t i = 0;
    while (o->used[i])
        if (++i >= 128) return;
    void *fx = fx_spawn(id, at, s_o, s_i, 0, 1, &o->b.stats, -9.0f, 3.0f, 2, 0, -1);
    if (fx) {
        float *m = o->ball_m[i];
        memset(m, 0, 64);
        m[0] = m[5] = m[10] = m[15] = 1.0f;
        mat_aim(m, s_o, G.up3, v);
        memcpy(&m[12], at, 12);
        yfx_attach(fx, m, s_o, s_o, s_i, 1);
    }
    o->ball_quiet[i] = quiet;
    memcpy(o->ball_at[i], at, 12);
    o->ball_id[i] = id;
    o->ball_fx[i] = fx;
    o->used[i] = 1;
    memcpy(o->ball_v[i], v, 12);
}

/* YSF_00483aa0, YSF_00483af0 (ECX o): a wave starts through the floor where a ball fell */
static void wave(yboss2 *o, const float *at, int32_t kind)
{
    if (!(0.0f == o->wave)) return;
    o->wave = 0.1f;
    memcpy(o->wave_at, at, 12);
    o->wave_kind = kind;
}
void yboss2_wave0(yboss2 *o, float x, float y, float z) { wave(o, (const float[3]){ x, y, z }, 0); }
void yboss2_wave1(yboss2 *o, float x, float y, float z) { wave(o, (const float[3]){ x, y, z }, 1); }

/* YSF_00484b00: the balls fly; one that meets the floor bursts */
void yboss2_balls(yboss2 *o)
{
    for (int i = 0; i < 128; i++) {
        if (!o->used[i]) continue;
        float *m = &o->ball_m[i][12];
        float at[3];
        memcpy(at, o->ball_id[i] == 92 ? o->ball_at[i] : m, 12);
        const int32_t quiet = o->ball_quiet[i];
        if (!quiet)
            for (int k = 0; k < 3; k++) at[k] = xf32((long double)xf32((long double)xf32((long double)o->ball_v[i][k] * *G.step) * 0.3f) + at[k]);
        if (!(at[1] < 2.5f)) {
            if (!quiet) memcpy(o->ball_id[i] == 92 ? o->ball_at[i] : m, at, 12);
            continue;
        }
        if (quiet) continue;
        F(uint8_t, o->ball_fx[i], 0x194) = 1;
        gs_play_at(124, at);
        fx_spawn(93, at, s_o, s_i, 0, 1, &o->b.stats, 0.0f, 3.0f, 2, 0, -1);
        if (o->ball_id[i] == 92) wave(o, at, 1);
        else {
            wave(o, at, 0);
            m[0] = 0.0f;
            m[1] = 90000.0f;
            m[2] = 0.0f;
        }
        o->used[i] = 0;
    }
}

static void tile_burst(yboss2 *o, const float *at) { fx_spawn(64, at, s_o, s_i, 0, 1, &o->b.stats, 0.0f, 1.0f, 255, 0, -1); }

/* the wave of the kind reaches tile i: it jumps, and turns over away from the wave */
static void tile_wave(yboss2 *o, int32_t i, const float *at, float d, int32_t kind)
{
    if (0.0f == o->wave || o->st[i] || o->fixed[i] || o->wave_kind != kind || !(0.0f == o->vy[i])) return;
    if (!((long double)o->wave - 0.5f < d) || !(d < (long double)o->wave + 0.5f)) return;
    o->vy[i] = xf32((long double)o->vy[i] - 0.55f);
    if (!kind && o->odd && o->odd % 2 == i % 2) o->vy[i] = 0.0f;
    tile_burst(o, at);
    gs_play_at(126, at);
    if (!kind && o->diff != 3) return;
    const float t = o->turn[i];
    if (0.0f == t) o->st[i] = xf32((long double)at[0] - o->wave_at[0]) > 0.0f ? 2 : 6;
    else o->st[i] = 0.0f < t ? 3 : 7;
}

/* YSF_00483b40: the wave runs on, every tile's jump and turn. A tile's states: 1 / 5 it was hit from above, 2 / 6 it turns over, 3 / 7 back, 4 / 8 it lies
 * upside down */
void yboss2_floor(yboss2 *o)
{
    yboss *b = &o->b;
    if (!(0.0f == o->wave)) o->wave = xf32((long double)xf32((long double)*G.step * 0.4f) + o->wave);
    if (o->wave > 13.0f && !o->wave_kind && o->diff < 3) o->wave = 0.0f;
    if (34.0f < o->wave && (o->wave_kind == 1 || o->diff == 3)) o->wave = 0.0f;
    const float px = yboss_pos(b)[0], pz = yboss_pos(b)[2];
    for (int32_t i = 0; i < o->ntile; i++) {
        uint8_t *m = (uint8_t *)o->tile[i];
        if (!m) continue;
        float *mp = &F(float, m, 0x50);
        float at[3];
        memcpy(at, mp, 12);
        const float d = xf32((long double)xf32(__builtin_fabsl(xf32((long double)at[0] - o->wave_at[0]))) + 0.5f);
        if (!o->fixed[i] && o->act == 9 && b->state == 8) {              /* it rushes over it */
            const long double dx = (long double)px - at[0], dz = (long double)pz - 1.0f;
            if (xf32(dx * dx + dz * dz) < 14.0f && !o->st[i] && 0.0f == o->vy[i]) o->st[i] = o->side ? 5 : 1;
        } else tile_wave(o, i, at, d, 0);
        tile_wave(o, i, at, d, 1);
        float *const vy = &o->vy[i], *const turn = &o->turn[i], *const life = &o->life[i];
        int32_t *const st = &o->st[i];
        if (*st == 1) {
            tile_burst(o, at);
            gs_play_at(126, at);
            *vy = -0.5f;
            *st = 0.0f == *turn ? 2 : 0.0f < *turn ? 3 : 7;
        }
        if (*st == 4 && 0.0f == *vy) {
            *vy = -0.33f;
            *st = 0.0f == *turn ? 2 : 0.0f < *turn ? 3 : 7;
        }
        if (*st == 5) {
            tile_burst(o, at);
            gs_play_at(126, at);
            *vy = -0.5f;
            *st = 0.0f == *turn ? 6 : 0.0f > *turn ? 7 : 3;
        }
        if (*st == 8 && 0.0f == *vy) {
            *vy = -0.33f;
            *st = 0.0f == *turn ? 6 : 0.0f > *turn ? 7 : 3;
        }
        if (o->odd && o->odd % 2 == i % 2) *st = 0;
        if (1.0f > b->stats.hp && 0.0f == *vy && 1.0f == *life) {        /* the fight is won: they fall apart */
            const int32_t r = rnd(50);
            *vy = xf32((long double)*vy - ((long double)r / 100.0f + 0x1.999999999999ap-4));
            gs_play_at(126, at);
            tile_burst(o, at);
            *life = 0.95f;
        }
        const float dt = *G.step;
        if (*st == 2) {
            *turn = xf32((long double)xf32((long double)dt * 0.1f) + *turn);
            if (*turn > PI_F) {
                *st = o->diff > 1 ? 0 : 4;
                *turn = PI_F;
            }
        }
        if (*st == 3) {
            *turn = xf32((long double)*turn - xf32((long double)dt * 0.1f));
            if (!(*turn > 0.0f)) {
                *st = 0;
                *turn = 0.0f;
            }
        }
        if (*st == 6) {
            *turn = xf32((long double)*turn - xf32((long double)dt * 0.1f));
            if (*turn < -PI_F) {
                *st = o->diff > 1 ? 0 : 8;
                *turn = -PI_F;
            }
        }
        if (*st == 7) {
            *turn = xf32((long double)xf32((long double)dt * 0.1f) + *turn);
            if (*turn >= 0.0f) {
                *st = 0;
                *turn = 0.0f;
            }
        }
        if (1.0f > *life) {
            *life = xf32((long double)*life - xf32((long double)dt * 0.02f));
            if (!(*life > 0.0f)) {
                tile_free(o, i);
                return;                                                  /* (the others wait a call) */
            }
        }
        if (10.0f > o->hurt_t) o->hurt_t = xf32((long double)xf32((long double)dt * 0.1f) + o->hurt_t);
        if ((0.5f < *turn || -0.5f > *turn) && o->hurt_t > 7.0f) {
            gplayer *pl = *G.player;
            const float x = xf32((long double)pl->pos[0] - at[0]), y = xf32((long double)pl->pos[1] - at[1]), z = xf32((long double)pl->pos[2] - at[2]);
            const float q = xf32((long double)y * y + (long double)x * x + (long double)z * z);
            if (xf32(sqrtl(q)) < 1.4f && F(int32_t, pl, 0x928)) {
                o->hurt_t = 0.0f;
                hit_player((ghit_src *)(void *)o, pl, 1);
            }
        }
        F(float, m, 0x384) = *life;
        D3DXMatrixRotationZ((D3DXMATRIX *)(void *)(m + 0x20), -*turn);
        mp[0] = at[0];
        mp[2] = at[2];
        float y = xf32((long double)at[1] - xf32((long double)*vy * *G.step));
        *vy = xf32((long double)xf32((long double)*G.step * 0.03f) + *vy);
        if (2.75f >= y) {
            y = 2.75f;
            *vy = 0.0f;
        }
        mp[1] = y;
        mesh_xform((gmeshobj *)(void *)m);
        for (int k = 0; k < 3; k++) F(float, m, 0x2c8 + 4 * k) = xf32((long double)mp[k] - at[k]);
    }
}

/* ---- the update ---- */
/* flying to q.to: from ahead to the way there (turn_t 0 .. 1), slower near the end */
static void flight(yboss2 *o)
{
    yboss *b = &o->b;
    float *p = yboss_pos(b), *v = b->q.vel;
    if (0.0f == b->q.r) return;
    if (*G.whole) {
        o->turn_t = 0.0f <= o->turn_t && 1.0f > o->turn_t ? xf32((long double)o->turn_t + 0.025f) : 1.0f;
        if (o->delay) o->delay--;
        else if (o->speed < o->top) o->speed = xf32((long double)o->accel + o->speed);
    }
    for (int k = 0; k < 3; k++) v[k] = xf32((long double)b->q.to[k] - p[k]);
    vec3_normalize(v, v);
    for (int k = 0; k < 3; k++) v[k] = xf32((long double)o->speed * v[k]);
    const float a = xf32(x87_rt(-0x1.921fb6p+0) - b->yaw);
    float d[3] = { xf32(input_fcos(a)), 0.0f, xf32(input_fsin(a)) };
    vec3_normalize(d, d);
    d[0] = xf32((long double)d[0] * o->speed);
    d[2] = xf32((long double)o->speed * d[2]);
    float n[3] = { xf32((long double)xf32((long double)xf32((long double)v[0] - d[0]) * o->turn_t) + d[0]), v[1],
                   xf32((long double)xf32((long double)o->turn_t * xf32((long double)v[2] - d[2])) + d[2]) };
    vec3_normalize(n, n);
    for (int k = 0; k < 3; k++) n[k] = xf32((long double)o->speed * n[k]);
    for (int k = 0; k < 3; k++) p[k] = xf32((long double)xf32((long double)*G.step * n[k]) + p[k]);
    b->q.yaw = xf32(x87_rt(-0x1.921fb6p+0) - xf32(crt_atan2(n[2], n[0])));
    b->q.f_3c = xf32((long double)o->turn_k * xf32(__builtin_fabsl(ang_delta(b->q.yaw, b->yaw))));
    const float r2 = xf32((long double)b->q.r * b->q.r), far20 = xf32((long double)b->q.r * 20.0f);
    const float x = xf32((long double)b->q.to[0] - p[0]), y = xf32((long double)b->q.to[1] - p[1]), z = xf32((long double)b->q.to[2] - p[2]);
    const float q = xf32((long double)y * y + (long double)x * x + (long double)z * z);
    if (0.0f < o->slow && 1.0f > o->slow) {
        if (*G.whole) {
            if (xf32((long double)far20 * far20) >= q) {
                o->speed = xf32((long double)o->slow * o->speed);
                if (0.01f > o->speed) o->speed = 0.01f;
            }
            o->slow_n++;
        }
        if (o->slow_n > 120) {
            o->slow_n = 0;
            o->slow = 0.0f;
            b->q.r = 0.0f;
        }
    }
    if (r2 >= q) b->q.r = 0.0f;
}

/* the two parts on their volumes, the damage they took off its HP */
static void parts(yboss2 *o)
{
    yboss *b = &o->b;
    float sum = 0.0f;
    for (int i = 0; i < 2; i++) {
        gxx *x = o->parts[i];
        const gcoll *v = &b->coll;                                       /* (.rdata 0x555bab 0: the second's place too) */
        memcpy(x->pos, v->at, 12);
        memcpy(x->coll.at, v->at, 12);
        x->coll.r = v->r;
        memcpy(&F(float, x, 0x11c), v->at, 12);
        F(float, x, 0x118) = v->r;
        if (!(0.0f == x->u.attack.dealt)) {
            o->nhit++;
            sum = xf32((long double)x->u.attack.dealt + sum);
            x->u.attack.dealt = 0.0f;
        }
    }
    int32_t k = 0;                                                       /* .rdata 0x55c608: the volumes 1 .. 31, 33 .. 40 */
    for (int i = 0; i < 2; i++)
        for (gcoll *c = o->parts[i]->coll.next; c; c = c->next) {
            const gcoll *v = &o->vols[k < 31 ? k : k + 1];
            k++;
            memcpy(c->at, v->at, 12);
            c->r = v->r;
        }
    if (!(sum > 0.0f)) return;
    b->stats.hp = xf32((long double)b->stats.hp - sum);
    if (1.0f > b->stats.hp) {
        b->stats.hp = 0.0f;
        F(float, o->parts[0], 0xd8) = 0.0f;
        F(float, o->parts[1], 0xd8) = 0.0f;
    }
}

/* its wings' and voice's sounds by the motion's frame */
static void sounds(yboss2 *o, int32_t f)
{
    int32_t hit = 0;
    switch (o->b.state) {
    case 0: hit = f == 1; break;
    case 1: hit = f == 12; break;
    case 2: hit = f == 33 || f == 43; break;
    case 3: hit = f == 64 || f == 74; break;
    case 4: hit = f == 95 || f == 362; break;
    case 5: hit = f == 126 || f == 43; break;
    case 6: hit = f == 165; break;
    case 7:
        if (o->shut && f == 188) {
            if (o->cue_se == 188) return;
            o->shut = 0;
            hit = 1;
        } else hit = f == 198;
        break;
    case 8:
        if ((uint32_t)(f - 237) <= 30 && o->cue_se != f) {
            o->cue_se = f;
            return;
        }
        hit = f == 213 || f == 219 || f == 225 || f == 362;
        break;
    case 9: hit = f == 291; break;
    case 10: hit = f == 301; break;
    case 11: hit = f == 312 || f == 322 || f == 332 || f == 342 || f == 352 || f == 362; break;
    }
    if (o->cue_se == f) return;
    o->cue_se = f;
    if (hit) gs_play_at(118, yboss_pos(&o->b));
}

static const float *node_at(yboss *b, const char *name)
{
    const rnode *n = model_node(b->mdl[0], name);
    return &F(const float, n ? (const uint8_t *)n + 0x40 : 0, 0x30);
}

/* what the motions do at a frame; 1: its wings glow */
static int32_t act(yboss2 *o, int32_t f)
{
    yboss *b = &o->b;
    float *p = yboss_pos(b);
    const gplayer *pl = *G.player;
    switch (b->state) {
    case 2: {                                                            /* seven bolts from its mouth */
        if ((uint32_t)(f - 32) > 12 || o->cue != (uint32_t)(f - 32) || f % 2) return 0;
        float m[3], n[3], v[3], w[3];
        memcpy(m, node_at(b, "f_0012"), 12);
        memcpy(n, node_at(b, "f_0011"), 12);
        gs_play_at(125, m);
        for (int k = 0; k < 3; k++) w[k] = xf32((long double)pl->pos[k] - m[k]);
        vec3_normalize(w, w);
        for (int k = 0; k < 3; k++) v[k] = xf32((long double)m[k] - n[k]);
        vec3_normalize(v, v);
        if (!b->q.on)
            for (int k = 0; k < 3; k++) v[k] = xf32((long double)xf32((long double)v[k] * 0.3f) + xf32((long double)w[k] * 0.7f));
        xx_projectile((gplayer *)(void *)o, 2, 91, m[0], m[1], m[2], v[0], v[1], v[2], 0.4f, -0.0001f, 0.0f, 8.0f, 1.0f, 0, 0, 1, 0.021816615f, 0.0f, 80.0f, 300.0f, 1.0f);
        o->cue += 2;
        return 0;
    }
    case 3: {                                                            /* the ball that shows where */
        o->shut = 1;
        if (f != 75 || o->cue >= 1) return 0;
        o->cue++;
        float m[3], v[3], w[3];
        memcpy(m, node_at(b, "f_0012"), 12);
        memcpy(v, pl->pos, 12);
        const float dx = random_range(-2.5f, 2.5f), dz = random_range(-2.5f, 2.5f);
        v[0] = xf32((long double)v[0] + dx);
        v[2] = xf32((long double)v[2] + dz);
        for (int k = 0; k < 3; k++) v[k] = xf32((long double)v[k] - m[k]);
        vec3_normalize(v, v);
        memcpy(o->aim, v, 12);
        o->aimed = 1;
        for (int k = 0; k < 3; k++) w[k] = xf32((long double)v[k] * 3.0f);
        g_yboss_calls.mark2(pl->pos, 200, 3.0f);
        yboss2_ball(o, 96, m[0], m[1], m[2], w[0], w[1], w[2], 1);
        gs_play(140, 1024);
        return 1;
    }
    case 7: {
        float m[3], v[3];
        if (f != 197) return 0;
        if (o->act == 6) {
            if (o->cue >= 1) return 0;
            o->cue++;
            memcpy(m, node_at(b, "f_0012"), 12);
            memcpy(v, pl->pos, 12);
            gs_play_at(123, m);
            v[1] = 6.0f > p[1] ? 0.0f : 3.0f;
            for (int k = 0; k < 3; k++) v[k] = xf32((long double)v[k] - m[k]);
            vec3_normalize(v, v);
            yboss2_ball(o, 98, m[0], m[1], m[2], v[0], v[1], v[2], 0);
            if (o->diff > 1) o->odd = rnd(2) + 1;
            gs_play(229, 1024);
            return 1;
        }
        if (o->cue != 1) return 0;
        o->cue = 2;
        memcpy(m, node_at(b, "f_0012"), 12);
        random_range(-2.5f, 2.5f);
        random_range(-2.5f, 2.5f);
        memcpy(v, o->aim, 12);
        vec3_normalize(v, v);
        for (int k = 0; k < 3; k++) v[k] = xf32((long double)v[k] * 3.0f);
        if (o->diff) o->odd = rnd(2) + 1;
        yboss2_ball(o, 92, m[0], m[1], m[2], v[0], v[1], v[2], 0);
        gs_play(239, 1024);
        return 1;
    }
    case 8:
        if ((uint32_t)(f - 240) <= 30) gs_play_at(247, p);
        if (f == 209) {
            if (!o->cue) {
                o->cue = 1;
                rnode *n = model_node(b->mdl[0], "f_0000");
                void *fx = fx_spawn(95, s_o, s_o, s_i, 0, 1, &b->stats, 20.0f, 3.0f, 2, 0, -1);
                if (fx) yfx_attach(fx, n ? (uint8_t *)n + 0x40 : 0, s_o, s_o, s_i, 1);
                gs_play(229, 1024);
                o->puff_n = 0;
            }
        } else if (f == 219 && o->cue == 1) o->cue = 2;
        break;
    case 0: case 9: case 10: break;
    default: return 0;
    }
    return (o->puff_n++ & 3) == 0;
}

/* a mark's dust off its wings, once a beat */
static void wings(yboss2 *o)
{
    yboss *b = &o->b;
    if (o->beat == o->beat_seen) return;
    o->beat_seen = o->beat;
    for (int i = 0; i < 2; i++) {
        void *fx = fx_spawn(94, s_o, s_o, s_i, 0, 1, &b->stats, 0.0f, 1.0f, 2, 0, -1);
        if (!fx) continue;
        float k = xf32((long double)o->puff_v + 1.0f);
        if (b->state == 9) k = 0.5f;
        const float scale[3] = { k, k, k };
        yfx_attach(fx, o->wing[2 + i], s_o, s_o, scale, 1);
    }
}

/* the wings' beat: the peak and back */
static void puff(yboss2 *o)
{
    if (!(0.0f < o->puff)) return;
    if (0.0f < o->puff_up) {
        o->puff_v = xf32((long double)o->puff_v + o->puff_up);
        if (o->puff < o->puff_v) {
            o->puff = o->puff_v;
            o->puff_up = 0.0f;
        }
        return;
    }
    if (0.0f < o->puff_down) {
        o->puff_v = xf32((long double)o->puff_v - o->puff_down);
        if (!(o->puff_v < 0.0f)) return;
        o->puff_down = 0.0f;
    }
    o->puff_v = 0.0f;
    o->puff = 0.0f;
}

/* dead: the frames counted, the sounds, the fight's end */
static void dying(yboss2 *o)
{
    yboss *b = &o->b;
    const int32_t f = crt_ftol(yfloor(b->ctl.t));
    if (f != o->dead_f) o->dead_n++;
    o->dead_f = f;
    yboss_debris(b, o->debris, 90, 3, 50, 64);
    if (o->dead_n == 6) {
        o->dead_n = 7;
        gs_play(292, 1024);
    }
    if (o->dead_n == 9) {
        o->dead_n = 10;
        gs_play(113, 1024);
    }
    if (o->dead_n != 60) return;
    o->dead_n = 61;
    if (g_ps->ta_on) g_ps->unk_1394 = 0;
    else if (1.0f <= g_ps->stats.hp && !o->ended) {
        o->ended = 1;
        G.won[10] = 1;
        G.won_b[0x18] = 1;
        g_yboss_calls.ach_boss2();
        actors_fell();
        ypl_boosts_end();
    }
}

/* YSF_00484e70 (ECX): GoBoss2's update */
void yboss2_update(yboss2 *o)
{
    yboss *b = &o->b;
    if (!*G.paused) {
        anim_step(&b->ctl, *G.step);
        if (!b->q.on) {
            yboss2_think(o);
            float *z = &(*G.player)->pos[2];
            if (-1.325f > *z) *z = -1.325f;
            if (1.325f < *z) *z = 1.325f;
        } else {
            if (!o->scripted) yboss_script(b);
            if (o->scripted) yboss2_scene(o);
        }
        o->beat_t = xf32((long double)*G.step + o->beat_t);
        if (1.0f < o->beat_t) {
            o->beat++;
            o->beat_t = -1.0f;
        }
        yboss2_balls(o);
        yboss2_floor(o);
        yboss_ease_alpha(b);
        flight(o);
        yboss_ease_yaw(b);
        yboss_glow(b);
        anim_ctl_pose(&b->ctl, &b->xform, &b->local);
        if (*G.whole) {
            obj_dec_counts(o);
            yboss_points(b);
            parts(o);
            if (1.0f <= b->stats.hp) {
                const int32_t f = crt_ftol(yfloor(b->ctl.t));
                sounds(o, f);
                const int32_t on = act(o, f);
                if (on) wings(o);
                puff(o);
                if (g_ps->unk_1394 && !o->was_on && on) {
                    if (!o->on_n) gs_play_at(193, yboss_pos(b));
                    o->on_n = 10;
                } else if (on) o->on_n = 10;
                if (o->on_n) o->on_n--;
                o->was_on = on;
            }
        }
        if (1.0f > b->stats.hp) dying(o);
    }
    if (!*G.drawn || !yboss_seen(b)) return;
    yboss_queue(b, G.cb_draw2);
    float at[3];
    memcpy(at, yboss_pos(b), 12);
    int32_t list = 3;
    float size = 2.1f;
    uint32_t c = 192u << 24;
    if (yboss_reflect(b, &o->mirror, b->mdl[1], 20.0f)) {
        list = 4;
        size = 8.0f;
        c = (b->q.on ? 128u : 96u) << 24;
    }
    at[1] = 3.0f;
    if (shadow_decal(list, c, at, size, 3.0f, 2)) shadow_blob(list, c, at, size, 3.0f, 2, G.up);
}

/* YSF_00486e20 (cdecl: the draw record's) */
void yboss2_draw(drawrec *r, yboss2 *o)
{
    (void)r;
    const uint8_t on = yboss_flash_on(&o->b, o->flash);
    const uint32_t fl = *g_dp3bump ? 0x300u : 0x100u;
    o->b.mdl[0]->alpha = o->b.alpha;
    if (o->b.alpha > 0.12f) rs_draw_tree_morphed(o->b.mdl[0], fl, 0);
    yboss_flash_off(on, o->flash);
}
