/* ysf/boss1.c — GoBoss1 (s_20\s_2099), see ysf/boss.h. Its constructor: ysf/damage.c yobj2_new. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gdamage.h"
#include "gmath.h"
#include "gmotobj.h"
#include "gobj.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rhud.h"
#include "rinput.h"
#include "rstate.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/plstate.h"
#include "ysf/sound.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define NPI2 (-0x1.921fb6p+0f)

static const char *const s_mdl[3] = { "data\\enemy\\boss1\\boss1.ymo", "data\\enemy\\boss1\\l\\boss1_l.ymo", "data\\enemy\\boss1\\s\\boss1_s.ymo" };   /* .rdata 0x55c460 */
static const uint16_t s_se[10] = { 292, 113, 116, 115, 117, 120, 118, 264, 114, 119 };   /* .rdata 0x55a194 */
static const uint8_t s_nvol[6] = { 1, 5, 14, 14, 4, 4 };                /* a part's volumes, */
static const uint8_t s_at[6] = { 3, 1, 15, 29, 35, 39 };                /* the volume its place and its hit are at, */
static const int8_t s_chain[36] = { 0, 1, 3, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 17, 18, 19, 20, 12, 22, 23, 24, 25, 26, 27, 28, 29, 31, 32, 33, 34, 35, 37,
                                    38, 39 };                          /* .rdata 0x55c4a0: the volumes its chain follows (0: the first), all six in turn */

/* YSF_0047e4b0: the models, the stats (0; in a rush by the tries), the volumes, six parts (2 and 3 can not be hurt), the mirror, its sounds */
void yboss1_setup(yboss1 *o)
{
    yboss *b = &o->b;
    yboss_models(b, s_mdl, 3, 119, ".\\object\\go_boss1.cpp");
    b->alpha = 1.0f;
    o->face = NPI2;
    o->face_to = NPI2;
    ystats_by_kind(0, &b->stats);
    if (g_ps->rush) {
        b->stats.str = xf32((long double)b->stats.str - 5.0f);
        b->stats.def = xf32((long double)b->stats.def - 5.0f);
        if (!g_ps->ta_on && g_ps->tries >= 20) {
            const float k = g_ps->tries >= 50 ? 10.0f : 5.0f;
            b->stats.str = xf32((long double)b->stats.str - k);
            b->stats.def = xf32((long double)b->stats.def - k);
        }
    }
    yboss_volumes(b, &o->nvol, &o->vols, o->contact);
    for (int32_t i = 0; i < 6; i++) {
        o->parts[i] = yboss_part(b, 0, i, 0.5f, i == 2 || i == 3, s_nvol[i], 10.0f);
        o->armed = 0;
        if (i == 2 || i == 3) F(float, o->parts[i], 0xe8) = 999.0f;
    }
    yboss_mirror(&o->mirror, 0x1.bdbdbep-1f, 0x1.bdbdbep-1f, 0x1.bdbdbep-1f);
    o->flash = 0.0f;
    for (int k = 0; k < 10; k++) yfx_preload(s_se[k]);
}

/* YSF_0047e270 */
void yboss1_dtor(yboss1 *o)
{
    ((gobj *)(void *)o)->vt = G.vt1;
    yboss_free(&o->b, 3, &o->vols, o->parts, 6, &o->mirror);
}

/* YSF_0047e250 (YSF_00480880 is pool_free) */
gobj *yboss1_delete(gobj *o, int32_t f)
{
    yboss1_dtor((yboss1 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS1], o);
    return o;
}

static void play(yboss *b, int32_t k) { b->state = k; }

/* the next motion once one is over */
static void pick(yboss1 *o)
{
    static const int32_t k_beam[3] = { 100, 50, 0 };                    /* .rdata 0x55a208 by the difficulty */
    yboss *b = &o->b;
    o->cue = 0;
    if (b->prev == 1 || (b->prev >= 5 && b->prev <= 7)) {
        if (b->prev == 6) gs_play(264, 1024);
        anim_snap_blend(b->mdl[0]);
        play(b, b->prev == 1 ? 2 : b->prev + 1);
    } else {
        play(b, 2);
        if (1.0f <= g_ps->stats.max_hp) {                               /* (the maximum: always) */
            const int32_t r = (int32_t)random_u15();
            if ((b->prev == 3 || b->prev == 4) && (long double)b->stats.hp / b->stats.max_hp <= 0.4f && r < 7500) play(b, 5);
            else if (!(r & 0x300)) play(b, 4);
            else if (xf32((long double)b->stats.max_hp * 0.5f) > b->stats.hp && !o->beam_wait &&
                     (int32_t)(random_u15() % 1000) < 500 - k_beam[g_ps->difficulty]) play(b, 11);
            else play(b, 3);
        }
    }
    anim_set(&b->ctl, b->state, 0, 0, 0xffffffffu);
    b->atk_id = (++*G.seq2 & 0xffffffu) | 0x2000000u;
    b->prev = b->state;
}

/* dead: motion 10, its sounds, then it fades; the fight is over at alpha 0.2 */
static void dying(yboss1 *o)
{
    yboss *b = &o->b;
    *G.ta_run = 0;
    if (o->dead) b->alpha = xf32((long double)b->alpha - 0.0065f);
    if (b->alpha <= 0.2f) {
        if (g_ps->ta_on) g_ps->unk_1394 = 0;
        else if (1.0f <= g_ps->stats.hp && !o->ended) {
            o->ended = 1;
            *G.won = 1;
            *G.won_b = 1;
            g_yboss_calls.ach_boss1();
            ypl_boosts_end();
        }
    }
    if (0.0f >= b->alpha) {
        b->alpha = 0.0f;
        G.bar->on = 0;
    }
    if (b->state != 10) {
        for (int i = 0; i < 6; i++) o->parts[i]->u.attack.kind = 0;
        anim_snap_blend(b->mdl[0]);
        b->state = 10;
        anim_set(&b->ctl, 10, 1, 0, 0xffffffffu);
        yboss_award(&b->stats);
        o->cue = 0;
    }
    const int32_t f = crt_ftol(b->ctl.t);
    if (b->ctl.flags & 1) o->dead = 1;
    if (f == 195 && o->cue != 195) {
        o->cue = 195;
        gs_play(292, 1024);
        gs_play(114, 1024);
    } else if (f == 198 && o->cue != 198) {
        o->cue = 198;
        gs_play(113, 1024);
    }
}

/* YSF_0047ea90 (EDI) */
void yboss1_think(yboss1 *o)
{
    static const float k_part[6][4] = { { 1.0f, 0.5f, 1.0f, 0.0f }, { 1.0f, 0.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f, 1.0f },
                                         { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 0.75f, 1.0f, 1.0f }, { 1.0f, 0.75f, 1.0f, 1.0f } };   /* .rdata 0x55a1a8: the parts' resistances in the fight */
    yboss *b = &o->b;
    if (!*G.whole) return;
    if (!(1.0f <= b->stats.hp)) dying(o);
    else if (g_ps->unk_1394) {
        if (!o->armed) {
            o->armed = 1;
            for (int i = 0; i < 6; i++) memcpy(&F(float, o->parts[i], 0xf4), k_part[i], 16);
        }
        if (b->ctl.flags & 1) pick(o);
    }
    if (o->beam_wait) o->beam_wait--;
    yboss_hud(b);
}

/* the head turned to the player (motions 2 .. 4) or ahead (5 .. 10), in both models */
static void head(yboss1 *o)
{
    static const uint8_t k_face[12] = { 0, 0, 1, 1, 1, 2, 2, 2, 2, 2, 2, 0 };   /* .rdata 0x55c48c */
    yboss *b = &o->b;
    const rnode *n = model_node(b->mdl[0], "f_0008");
    if (!n) return;
    if (k_face[b->state] == 1) {
        const float *p = (*G.player)->pos;
        const float dx = xf32((long double)p[0] - F(const float, n, 0x70)), dz = xf32((long double)p[2] - F(const float, n, 0x78));
        o->face_to = xf32(crt_atan2(dz, dx));
    } else if (k_face[b->state] == 2) o->face_to = NPI2;
    o->face = ang_turn(xf32((long double)*G.step * 0.01f), o->face, o->face_to);
    rnode *n0 = model_node(b->mdl[0], "f_0008");
    rnode *n1 = model_node(b->mdl[1], "f_0008");
    n0->rot_ex_w = 1.0f;
    n1->rot_ex_w = 1.0f;
    const float y = ang_norm(xf32((0x1.921fb6p+1 - (long double)o->face) + 0x1.921fb6p+0));
    D3DXQuaternionRotationYawPitchRoll((D3DXQUATERNION *)n0->rot_ex, 0.0f, y, y);
    memcpy(n1->rot_ex, n0->rot_ex, 16);
}

/* the parts on their volumes, the damage they took off its HP */
static void parts(yboss1 *o)
{
    yboss *b = &o->b;
    float sum = 0.0f;
    for (int i = 0; i < 6; i++) {
        gxx *x = o->parts[i];
        const gcoll *v = &o->vols[s_at[i]];
        memcpy(x->pos, v->at, 12);
        memcpy(x->coll.at, v->at, 12);
        x->coll.r = v->r;
        memcpy(&F(float, x, 0x11c), v->at, 12);
        F(float, x, 0x118) = v->r;
        if (!(0.0f == x->u.attack.dealt)) {
            sum = xf32((long double)x->u.attack.dealt + sum);
            x->u.attack.dealt = 0.0f;
        }
    }
    int k = 0;
    for (int i = 0; i < 6; i++)
        for (gcoll *c = o->parts[i]->coll.next; c; c = c->next) {
            const int8_t j = s_chain[k++];
            const gcoll *v = j ? &o->vols[j - 1] : &b->coll;
            memcpy(c->at, v->at, 12);
            c->r = v->r;
        }
    if (!(sum > 0.0f)) return;
    b->stats.hp = xf32((long double)b->stats.hp - sum);
    if (1.0f > b->stats.hp) {
        b->stats.hp = 0.0f;
        for (int i = 0; i < 6; i++) F(float, o->parts[i], 0xd8) = 0.0f;
    }
}

/* a fight's light, every 240th call. The record's end is a function static of retail's */
static void light(yboss1 *o)
{
    if (o->light_n % 240 == 0) {
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = slot ? xx_new(slot) : 0;
        if (x) {
            uint8_t *r = G.light_rec;
            if (!(*G.light_set & 1)) {
                *G.light_set |= 1;
                F(float, r, 0x24) = 10.0f;
                F(float, r, 0x28) = 11.0f;
                F(float, r, 0x2c) = 10.0f;
                F(float, r, 0x30) = 10.0f;
                F(float, r, 0x34) = 11.0f;
                F(float, r, 0x38) = 10.0f;
                F(int32_t, r, 0x3c) = 120;
                F(int32_t, r, 0x40) = 120;
                F(int32_t, r, 0x44) = 1;
                F(int32_t, r, 0x48) = 0;
            }
            memcpy(x->pos, yboss_pos(&o->b), 12);
            yxx_light_init(x, r);
        }
    }
    o->light_n++;
}

/* a shot's speed and turn: a drawn part more above the easiest difficulty */
static void drawn(float more, float more2, float by, float *speed, float *turn)
{
    const int32_t d = g_ps->difficulty;
    *speed = 0.3f;
    if (d > 0) *speed = xf32((long double)random_range(0.0f, more) + 0x1.333334p-2);
    *turn = xf32(((long double)random_range(-0.005f, 0.0f) + 0.015f) * by);
    if (d > 0) *turn = xf32((long double)random_range(0.0f, more2) + *turn);
}

/* what the motions do at a frame */
static void act(yboss1 *o, int32_t f)
{
    static const int32_t k_wait[3] = { 300, 150, 0 }, k_late[3] = { -20, -10, 0 };          /* .rdata 0x55a214, 0x55c4c4 by the difficulty */
    static const float k_beam[3] = { 2.0f, 6.0f, 10.0f }, k_low[3] = { 0.7f, 0.85f, 1.0f },   /* 0x55c4d0, 0x55c4dc */
                       k_high[3] = { 0.8f, 0.9f, 1.0f }, k_bolt[3] = { 5.0f, 10.0f, 15.0f };   /* 0x55c1ec, 0x55c4e8 */
    yboss *b = &o->b;
    const float *p = yboss_pos(b);
    const int32_t d = g_ps->difficulty;
    float speed, turn;
    switch (b->state) {
    case 11:
        if (f == 217 && o->cue != 217) {
            o->cue = 217;
            gs_play(118, 1024);
        } else if (f == 218 && o->cue != 218) {
            o->cue = 218;
            xx_projectile((gplayer *)(void *)o, 2, 109, p[0], xf32((long double)p[1] + 1.875f), xf32((long double)p[2] - 2.5f), 0.0f, 0.0f, -1.0f, 0.003f, 0.0007f,
                                     0.0f, k_beam[d], 1.1f, 39, 1, 1, 0.017453292f, 0.0f, 0.0f, (float)(220 - k_late[d]), 0.0f);
            gs_play(115, 1024);
            o->beam_wait = k_wait[g_ps->difficulty];
        }
        return;
    case 3:
        if (f != 84 || o->cue) return;
        o->cue = 1;
        drawn(0.1f, 0.015f, k_low[d], &speed, &turn);
        xx_projectile((gplayer *)(void *)o, 2, 107, p[0], xf32((long double)p[1] + 1.1f), p[2], 0.0f, 0.0f, -1.0f, speed, turn, 0.0f, 0.0f, 1.1f, 39, 1, 1, 0.05235988f,
                                0.0f, 0.0f, 16.0f, 0.0f);
        gs_play(120, 1024);
        return;
    case 4:
        if (f != 110 || o->cue) return;
        o->cue = 1;
        drawn(0.15f, 0.01f, k_high[d], &speed, &turn);
        xx_projectile((gplayer *)(void *)o, 2, 108, p[0], xf32((long double)p[1] + 2.25f), p[2], 0.0f, 0.0f, -1.0f, speed, turn, 0.0f, 0.0f, 1.1f, 39, 1, 1,
                                 0.05235988f, 0.0f, 0.0f, 20.0f, 0.0f);
        gs_play(115, 1024);
        return;
    case 8:
        if (f != 170 || o->cue) return;
        o->cue = 1;
        for (uint32_t i = 0; i < 5; i++) {
            void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
            gxx *x = slot ? xx_new(slot) : 0;
            if (!x) continue;
            const float y = xf32((long double)p[1] + 3.0f);
            gmo_aim_spec s;
            memset(&s, 0, sizeof s);
            s.pos[0] = xf32(input_fcos(NPI2) * 5.0f + p[0]);
            s.pos[1] = y;
            s.pos[2] = xf32(input_fsin(NPI2) * 5.0f + p[2]);
            s.f3 = 0.45f;
            s.heading = NPI2;
            memcpy(&s.d1, &k_bolt[d], 4);
            s.atk_id = (++*G.atk_seq & 0xffffffu) | 0x1000000u;
            s.d3 = 1;
            s.d5 = 3;
            s.aim = i;
            g_yboss_calls.bolt1(x, &s);
        }
        gs_play(117, 1024);
        return;
    }
}

/* YSF_0047f0a0 (ECX): GoBoss1's update */
void yboss1_update(yboss1 *o)
{
    yboss *b = &o->b;
    if (!*G.paused) {
        anim_step(&b->ctl, *G.step);
        if (!*G.solid) anim_pose(b->mdl[2], &b->xform, &b->local, b->ctl.t, 0, 0x7fffffff, 0.0f);
        if (!b->q.on) yboss1_think(o);
        else yboss_script(b);
        yboss_ease(b);
        yboss_glow(b);
        head(o);
        anim_ctl_pose(&b->ctl, &b->xform, &b->local);
        if (*G.whole) {
            const int32_t f = crt_ftol(yfloor(b->ctl.t));
            obj_dec_counts(o);
            yboss_points(b);
            parts(o);
            if (1.0f <= b->stats.hp) {
                if (g_ps->unk_1394) light(o);
                act(o, f);
            }
        }
        if (1.0f > b->stats.hp && o->dead) yboss_debris(b, o->debris, 280, g_yboss_calls.dust1);
    }
    if (!*G.drawn || !yboss_seen(b)) return;
    yboss_queue(b, G.cb_draw1);
    float at[3];
    memcpy(at, yboss_pos(b), 12);
    if (yboss_reflect(b, &o->mirror, b->mdl[1], 20.0f)) {
        const uint32_t c = yboss_rgba(b->alpha, 136.0f);
        if (shadow_decal(4, c, at, 12.0f, 2.0f, 2)) shadow_blob(4, c, at, 12.0f, 2.0f, 2, G.up);
    } else {
        at[1] = xf32((long double)at[1] + 0.5f);
        shadow_blob(3, yboss_rgba(b->alpha, 192.0f), at, 2.2f, 2.0f, 2, G.up);
    }
}

/* YSF_004806e0 (cdecl: the draw record's): the second body through what the first has lost of its alpha */
void yboss1_draw(drawrec *r, yboss1 *o)
{
    (void)r;
    yboss *b = &o->b;
    const uint8_t on = yboss_flash_on(b, o->flash);
    const uint32_t fl = *g_dp3bump ? 0x200u : 0u;
    if (!(1.0f > b->stats.hp) && !*G.solid) {
        const float a = xf32(1.0f - (long double)b->alpha);
        yboss_body(b->mdl[2], 0.0f > a ? 0.0f : a, fl);
    }
    yboss_body(b->mdl[0], b->alpha, fl);
    yboss_flash_off(on, o->flash);
}
