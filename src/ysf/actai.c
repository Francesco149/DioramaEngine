/* ysf/actai.c — see ysf/actai.h. x87: each retail `fstp dword` forced (xf32); compares as retail orders them. */
#include "ysf/actai.h"
#include "gactnew.h"
#include "gactpush.h"
#include "gactmove.h"
#include "gacttick.h"
#include "gactidle.h"
#include "gactpl.h"
#include "gactdraw.h"
#include "gdamage.h"
#include "gdata.h"
#include "geffect.h"
#include "genemy_c.h"
#include "ghit.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "pstats.h"
#include <string.h>

yai_refs g_yai;
yai_calls g_yai_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* YSF_00438e00 (EAX; Ys VI 0x44ecf0 player_die): the player's update below 1 HP — revived by a script's flag, else the death motion's start, 100
 * calls on the game over */
void yplayer_die(gplayer *a)
{
    if (*g_yai.revive) {
        g_ps->unk_1394 = 0;
        *g_yai.flag_a = 0;
        *g_yai.flag_b = 0;
        a->stats.hp = 1.0f;
        g_ps->stats.hp = 1.0f;
        hp_hud();
        g_ps->dirty |= 0x75u;
        ps_update();
        a->move_x = 0.0f;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
        return;
    }
    if (a->death_t == 0) {
        g_yai_calls.ach_death();
        a->death_t++;
        a->unk_5ac = 0.0f;
        a->ai_req = 0;
        a->ai_flags = 0;
        a->moving = 0;                                                /* the dword */
        memset(a->unk_5b9, 0, sizeof a->unk_5b9);
        a->unk_5bc = 0;
        a->move_x = 0.0f;
        a->coll.flags &= ~0x80u;
        a->move_z = 0.0f;
        a->vel[0] = 0.0f;
        a->vel[2] = 0.0f;
    } else if (a->death_t <= 100) {                                   /* ja: unsigned */
        if (++a->death_t == 100) g_yai_calls.game_over();
    }
    mot_step(&a->spr, a);
}

/* YSF_004390d0 (ECX; Ys VI 0x452730, gactor.c actor_state0): state 0, the player's update. Against Ys VI's: a landing's effect goes by the
 * motion's class (2: 12, 9 with +0x734), no push cleared in mode 5, the cameras' and the fog's update ahead of the environment's */
void yactor_state0(gplayer *a)
{
    const yai_refs *g = &g_yai;
    const yai_calls *c = &g_yai_calls;
    if (!*g->paused) {
        if (*g->whole) {
            if (1.0f > a->stats.hp) yplayer_die(a);                   /* fcomp: test 41h jnz (NaN alive) */
            else player_live(a);
            actor_move(a);
            act_push(a);
            hit_test(0, a, a->pos, a->yaw);
            act_tick(a);
        } else actor_move(a);
        if (a->touch & 1) {
            a->touch = 0;
            if (!a->wading && !a->under) act_step_se(a, a->land_kind);
            memset((uint8_t *)&a->spr + 0xf4, 0, 8);                             /* +0x9A4 */
            int32_t fx = 0;
            if (a->unk_677 && a->mot_class == 2) fx = a->unk_734 ? 9 : 12;
            a->unk_677 = 0;
            a->unk_724 = 0;
            a->unk_734 = 0;
            a->unk_738 = 6;
            a->floor_t = 0;
            if (fx) {
                float at[3], zero[3] = { 0.0f, 0.0f, 0.0f };
                at[0] = a->pos[0];
                at[2] = a->pos[2];
                at[1] = xf32((long double)a->ground_y + 0x1.99999ap-3);      /* 0x562c88 */
                at[0] = xf32(x87_fcos(a->yaw) * 0x1.333334p-1 + at[0]);      /* 0x563bc0 */
                at[2] = xf32(x87_fsin(a->yaw) * 0x1.333334p-1 + at[2]);
                if (!(*g->fx_guard & 1)) {
                    *g->fx_guard |= 1;
                    g->fx_scale[0] = g->fx_scale[1] = g->fx_scale[2] = 0.75f;
                }
                fx_spawn(fx, at, zero, g->fx_scale, a->under, 0, &a->stats, 0.0f, 1.0f, 0, 0, -1);
            } else a->unk_494 ^= 1;
        }
        if (*g->clamp_on) {
            const float *b = g->clamp;
            if (b[0] > a->pos[0]) a->pos[0] = b[0];                   /* fcom: test 41h jnz */
            if (b[2] < a->pos[0]) a->pos[0] = b[2];                   /* test 5 jp */
            if (b[1] > a->pos[2]) a->pos[2] = b[1];
            if (b[3] < a->pos[2]) a->pos[2] = b[3];
        }
    }
    if (a == *g->subject && !*g->paused) {
        if (*g->whole) {
            gentries_update(g_genv.entries);
            fog_blend(g_genv.fog);
        }
        gcams_update(g_genv.cams);
    }
    if (*g->follow) c->draw(a);
}

/* a kind's record: +0x60 the kind, +0x64, +0x68, +0x6C actor_init's */
static int32_t rec_i(const uint8_t *r, uint32_t off) { int32_t v; memcpy(&v, r + off, 4); return v; }

/* YSF_0043a330 (cdecl; Ys VI's in gactnew.c): an actor of `kind` at a point (dwords), its heading in degrees, its stats at `level`; it wanders 3 about */
gplayer *yactor_spawn(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level)
{
    const uint8_t *r = *g_yai.kinds + ((uint32_t)kind << 9);
    const int32_t w64 = rec_i(r, 0x64), w68 = rec_i(r, 0x68);
    const int32_t id = actor_id(kind);
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0);
    gplayer *a = o ? actor_new(o) : 0;
    if (!a) return 0;
    actor_init(a, id, w64, rec_i(r, 0x60), w68, rec_i(r, 0x6c));
    const uint32_t p[3] = { x, y, z };
    float at[3];
    memcpy(at, p, 12);
    actor_place(a, at, ang_from_deg(deg));
    enemy_stats(a, (uint32_t)rec_i(r, 0x60) - 14u, level);
    a->wander.box[2] = -3.0f;                                         /* 0x562d5c */
    a->wander.box[0] = 3.0f;                                          /* 0x562d58: x from 3 to -3, as Ys VI's */
    a->wander.box[5] = 3.0f;
    a->wander.box[3] = -3.0f;
    a->wander.stand = 0;
    memset(&a->ai, 0, sizeof a->ai);
    a->ai.unk_79c = 1;
    a->ai.state = 0;
    return a;
}

/* YSF_0043ad40 (EDI the parent, retn 18h; Ys VI 0x453e80, gactnew.c actor_spawn_child): … off its parent, with its heading and its wander's box;
 * state 0 with `still`, else 4 */
gplayer *yactor_child(gplayer *w, int32_t kind, float dx, float dy, float dz, uint32_t level, int32_t still)
{
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0);
    gplayer *a = o ? actor_new(o) : 0;
    if (!a) return 0;
    const uint8_t *r = *g_yai.kinds + ((uint32_t)kind << 9);
    const int32_t w6c = rec_i(r, 0x6c), w64 = rec_i(r, 0x64);
    const int32_t id = actor_id(kind);
    actor_init(a, id, w64, rec_i(r, 0x60), rec_i(r, 0x68), w6c);
    float at[3];
    at[0] = xf32((long double)w->pos[0] + dx);
    at[1] = xf32((long double)w->pos[1] + dy);
    at[2] = xf32((long double)w->pos[2] + dz);
    actor_place(a, at, xf32(w->heading));
    enemy_stats(a, (uint32_t)rec_i(r, 0x60) - 14u, level);
    a->wander.stand = w->wander.stand;
    a->wander.box[2] = xf32(w->wander.box[2]);
    a->wander.box[0] = xf32(w->wander.box[0]);
    a->wander.box[3] = xf32(w->wander.box[3]);
    a->wander.box[5] = xf32(w->wander.box[5]);
    memset(&a->ai, 0, sizeof a->ai);
    a->ai.parent = w;
    a->ai.state = still ? 0 : 4;
    return a;
}
