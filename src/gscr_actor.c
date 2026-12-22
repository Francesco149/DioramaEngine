/* gscr_actor.c — the event scripts' actor handlers. See gscr_actor.h. x87: each retail `fstp dword` forced (xf32), the float
 * copies retail moves through fld / fstp plain copies; compares decoded as retail branches (NaN noted); float → int through
 * __ftol2_sse (crt_ftol). Every `new` is the pool's alloc + the constructor; retail's catches (the pools' frees 0x43dc40 /
 * 0x42ec90) cannot run: the constructors cannot throw here (as gxxnew.c's). */
#include "gscr_actor.h"
#include "fild.h"
#include <string.h>
#include "ani.h"
#include "crt.h"
#include "gactidle.h"
#include "gai.h"
#include "gactnew.h"
#include "gdamage.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gobj.h"
#include "gplstate.h"
#include "gpopup.h"
#include "gscr_scene.h"
#include "pstats.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#ifndef DE_GAME_YSF   /* Felghana: only the functions with a YSF_ address so far */
gscr_actor_calls g_gscr_actor_calls = { aso_get, ani_get, actor_preload, ani_get, ani_get, ani_get, ani_get,
                                        actor_init, ps_update, enemy_stats, ps_update };


#endif
/* FUN_0043ebf0 (cdecl) / YSF_004255a0 (ESI): the first live actor (pool 0) whose script id (+0x168) is sid; 0: none */
gplayer *actor_by_sid(int32_t sid)
{
    const gpool *p = &g_gobj.pool[GP_ACTOR];
    const uint32_t n = p->n;
    void *const *live = p->live;
    for (uint32_t i = 0; i < n; i++)
        if (GACT_SID(live[i]) == sid) return live[i];
    return 0;
}
#ifndef DE_GAME_YSF

/* FUN_004947d0 (stdcall): the actor killed (0x448ed0) */
void scr_actor_kill(int32_t sid)
{
    gplayer *a = actor_by_sid(sid);
    if (a) actor_kill((gobj *)(void *)a);
}

/* FUN_004947f0 (stdcall): the actor's talk script's name (strcpy, unbounded) */
void scr_actor_talk(int32_t sid, const char *name)
{
    gplayer *a = actor_by_sid(sid);
    if (a) strcpy(a->talk, name);
}

/* FUN_004949a0 (stdcall): a jump of vy (above 0, ordered) for an actor on the ground — off it, its vertical speed vy, raised
 * by vy at once, its sprite airborne by the script (gchan +0xBA) */
void scr_actor_jump(int32_t sid, float vy)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    if (!(vy > 0.0f)) return;                                         /* fcom: test ah,41h jnz */
    if (!a->on_ground) return;
    a->on_ground = 0;
    a->vy = vy;
    a->pos[1] = xf32((long double)vy + a->pos[1]);
    a->on_ground = 0;
    a->spr.unk_ba = 1;
}

/* FUN_00494b90 (stdcall): 1 while the actor walks to a point (unk_448 or walk3_r2 non-zero; fcom: NaN counts), else 0 — quirk:
 * no check for a missing actor (retail faults on NULL) */
uint32_t scr_actor_walking(int32_t sid)
{
    const gplayer *a = actor_by_sid(sid);
    return a->unk_448 != 0.0f || a->walk3_r2 != 0.0f;
}

/* FUN_00494bd0 (stdcall): flags16c bit 4 = on */
void scr_actor_flag10(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->flags16c &= ~0x10u;
    if (on) a->flags16c |= 0x10u;
}

/* FUN_00494d00 (stdcall): flags16c bit 6 = !off */
void scr_actor_flag40(int32_t sid, int32_t off)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->flags16c &= ~0x40u;
    if (!off) a->flags16c |= 0x40u;
}

/* FUN_00494d40 (stdcall): the sprite's entry / frame override (gchan +0x100 / +0x104; ent −1: none) */
void scr_actor_pose(int32_t sid, int32_t ent, uint32_t frame)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->spr.ent_ovr = ent;
    a->spr.frame_ovr = frame;
}

/* FUN_00494da0 (stdcall): the player (kind 13) gets an attack queued (+0x674) */
void scr_actor_attack(int32_t sid, int32_t unused)
{
    gplayer *a = actor_by_sid(sid);
    if (a && a->kind == 13) a->atk_req = 1;
}

/* FUN_00494ed0 (stdcall): the yaw's turn rate */
void scr_actor_turn(int32_t sid, float rate)
{
    gplayer *a = actor_by_sid(sid);
    if (a) a->turn_rate = rate;
}

/* FUN_00495020 (stdcall): the quads' render mode bit 10 = on */
void scr_actor_mode400(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->mode &= ~0x400u;
    if (on) a->mode |= 0x400u;
}

/* FUN_00495080 (stdcall): the sprite without its half-colour copies, the volume's flags 4 (not live) */
void scr_actor_plain(int32_t sid)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->no_shade = 1;
    a->coll.flags = 4;
}

/* FUN_004950e0 (cdecl): kind's archives loaded ahead — its record's .aso (0x4020a0), the archive that .aso's data names
 * (+0xC: 0x401cd0), the kind's preload (0x449050); kinds 0x48 and 0x49 also archives 0xEC, 0xED / 0xD6, 0xD7 */
void scr_kind_preload(int32_t kind)
{
    const gscr_actor_calls *C = &g_gscr_actor_calls;
    const gakind *k = (const gakind *)(const void *)(*g_gobj.actor_kinds + ((uint32_t)kind << 7));
    const aso_file *f = C->pre_aso(k->aso);
    C->pre_ani(*(const int32_t *)(const void *)(f->data + 0xc));
    C->pre_kind(kind);
    if (kind == 0x48) {
        C->pre_ani48(0xec);
        C->pre_ani48b(0xed);
    } else if (kind == 0x49) {
        C->pre_ani49(0xd6);
        C->pre_ani49b(0xd7);
    }
}

/* FUN_004952a0 (stdcall): the actor sid made kind's — the live one, else a new one (the pool's slot, 0x449c80; none: nothing);
 * sid 0: a free id (0x43ec30); its init from the kind's record (0x449d20), placed at pos turned by deg (truncated, 0x446eb0;
 * 0x44a590), flags16c bit 4 off. The player's kind (13): pstate dirty |= 0x75, it the player and the camera's subject, the
 * stats update, the HUD's HP; else an enemy (volume flags bit 3): its stats (0x42f5e0, level 0) and gai.unk_79c set */
void scr_actor_new(int32_t sid, int32_t kind, const float *pos, float deg)
{
    const gscr_actor_calls *C = &g_gscr_actor_calls;
    gplayer *a = actor_by_sid(sid);
    if (!a) {
        void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);          /* 0x43d5f0 */
        a = o ? actor_new(o) : 0;
        if (!a) return;
    }
    int32_t id = sid;
    if (!id) id = actor_id(kind);
    const float yaw = xf32(ang_from_deg(crt_ftol(deg)));
    const gakind *k = (const gakind *)(const void *)(*g_gobj.actor_kinds + ((uint32_t)kind << 7));
    C->new_init(a, id, k->state, k->kind, k->aso, k->side);
    actor_place(a, pos, yaw);
    a->flags16c &= ~0x10u;
    const int32_t kk = k->kind;
    if (kk == 13) {
        g_ps->dirty |= 0x75u;
        *g_gactnew.player = a;
        *g_gactnew.subject = a;
        C->new_stats();
        hp_hud();
    } else if (a->coll.flags & 8u) {
        C->new_estats(a, (uint32_t)(kk - 14), 0);
        GACT_U79C(a) = 1;
    }
}

/* FUN_00495500 (stdcall): the actor inside the box lo..hi (its corners ordered, 0x4c6580; 0x495150); none: 0 */
uint8_t scr_actor_in_box(int32_t sid, const float *lo, const float *hi)
{
    const gplayer *a = actor_by_sid(sid);
    if (!a) return 0;
    float box[6];
    memcpy(box, lo, 12);
    memcpy(box + 3, hi, 12);
    box_order(box);
    return (uint8_t)box_test(a->pos, box);
}

/* FUN_00495580 (stdcall): a popup (the pool 0x559f30's slot, 0x490520) over the actor — its position 0.75 up (qword 0x52f928;
 * a float) — with the text in rgb at scale 1 (0x4901f0, owner 0) */
void scr_actor_popup(int32_t sid, uint32_t rgb, const char *s)
{
    const gplayer *a = actor_by_sid(sid);
    if (!a) return;
    void *o = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);              /* 0x42eb20 */
    float *pop = o ? popup_new(o) : 0;
    if (!pop) return;
    const float y = xf32((long double)a->pos[1] + 0.75);
    pop[0x50 / 4] = a->pos[0];
    pop[0x54 / 4] = y;
    pop[0x58 / 4] = a->pos[2];
    popup_set(pop, 0, s, rgb, 1.0f);
}

#endif
/* FUN_004504c0 / YSF_00438c10 (thiscall): the player back to life — its volume live (flags bit 7), its death count 0, HP + 9999.9 (.rdata
 * 0x5311a8; 0x46c7a0). place: at its placement — yaw and heading from spawn_yaw (0x44ec80), unk_380 / unk_384 the spawn's
 * height, the position and the volume's centre the spawn, the ground the height less unk_4d8 + unk_408, the walk, push and
 * move velocities zero (.rdata 0x537390). Always: the colours white / none, alpha 1 (still), unk_388 0, the half-colour quad's
 * four vertices white / no added colour; EAX −1 */
int32_t pl_reset(gplayer *a, uint8_t place)
{
    a->coll.flags |= 0x80u;
    a->death_t = 0;
#ifdef DE_GAME_YSF
    if (a == *g_gai.player && a->kind == 13)
#endif
    hp_add(0x1.387f34p+13f);
    if (place) {
        const float y = a->spawn_yaw;
        a->heading = y;
        a->yaw = y;
        act_rot_y(a, y);
        const float h = a->spawn[1];
        a->unk_384 = h;
        a->unk_380 = h;
        memcpy(a->pos, a->spawn, 12);
        memcpy(a->coll.at, a->spawn, 12);
        a->ground_y = xf32((long double)a->pos[1] - ((long double)a->unk_4d8 + a->unk_408));
        a->move_x = 0.0f;
        a->vy = 0.0f;
        a->move_z = 0.0f;
        memset(a->push_v, 0, 12);
        memset(a->move_v, 0, 12);
    }
    a->d1 = 0;
    a->alpha_rate = 0.0f;
    a->d0 = 0xffffffffu;
    a->alpha_to = 1.0f;
    a->alpha = 1.0f;
    a->unk_388 = 0.0f;
    for (int k = 0; k < 4; k++) {
        a->shade[k].d1 = 0;
        a->shade[k].d0 = 0xffffffffu;
    }
    return -1;
}
#ifndef DE_GAME_YSF

#endif
/* FUN_0042f310 (cdecl) / YSF_004140a0 (EDX): the player's level set — the next level's and the level's start Exp rebuilt for it (the curve 0x578aa0
 * +0x70: lo + (hi − lo) · i / 59 summed over i < level − 1, resp. < level − 2; each step a float; quirk: level 0 runs the
 * first sum 2^32 − 1 times), the Exp = that next-level sum, pstate dirty |= 5, then the stats update (a tail jmp) */
void pl_level_set(uint32_t level)
{
    pstate *ps = g_ps;
    const pcurve *cv = g_ps_update.curve;
    ps->next_exp = 0.0f;
    *g_ps_update.exp_base = 0.0f;
    ps->stats.level = (int32_t)level;
    const float d = xf32((long double)cv->exp[1] - cv->exp[0]);
    const float lo = cv->exp[0];
    for (uint32_t i = 0; i < level - 1u; i++)
        ps->next_exp = xf32(fild_u32(i) / 59.0 * d + lo + ps->next_exp);   /* .rdata 0x52fc08 */
    if (level > 1u)
        for (uint32_t i = 0; i < level - 2u; i++)
            *g_ps_update.exp_base = xf32(fild_u32(i) / 59.0 * d + lo + *g_ps_update.exp_base);
    ps->dirty |= 5u;
    ps->stats.exp = ps->next_exp;
#ifdef DE_GAME_YSF
    ps_update();
#else
    g_gscr_actor_calls.lv_stats();
#endif
}
