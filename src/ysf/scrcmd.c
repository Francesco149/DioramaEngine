/* ysf/scrcmd.c — see ysf/scrcmd.h. Every command finds its actor by the script id (+0x168) and does nothing without one. */
#include "ysf/scrcmd.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gload.h"
#include "gmath.h"
#include "gregion.h"
#include "gscr_act.h"
#include "gscr_env.h"
#include "gscr_scene.h"
#include "pstats.h"
#include "rinput.h"
#include "ysf/acttick.h"
#include "ysf/effect.h"
#include "ysf/gstate.h"
#include "ysf/ysave.h"

#define G g_yscr
#define K g_yscr_calls
#define F(T, o, off) (*(T *)(void *)((uint8_t *)(o) + (off)))
yscr_refs g_yscr;
yscr_calls g_yscr_calls;
static inline float f32(long double x) { volatile float v = (float)x; return v; }
#define DEG x87_rt(0x1.1df46ap-6)         /* .rdata 0x562d60 */

static gplayer *who(int32_t sid)
{
    const gpool *p = &g_gobj.pool[GP_ACTOR];
    for (uint32_t i = 0; i < p->n; i++)
        if (F(int32_t, p->live[i], 0x168) == sid) return p->live[i];
    return 0;
}
#define ACTOR(sid) gplayer *const a = who(sid); if (!a) return
static void bits(gplayer *a, uint32_t off, uint32_t m, int on)
{
    F(uint32_t, a, off) &= ~m;
    if (on) F(uint32_t, a, off) |= m;
}
static float yaw_of(float deg) { return f32(ang_from_deg(crt_ftol(deg))); }

/* YSF_004ba460 (stdcall): no script of that name runs */
uint8_t yscr_idle(const char *name)
{
    const gpool *p = &g_gobj.pool[GP_SCRIPT];
    const uint32_t n = p->n;
    void **lv = p->live;
    for (uint32_t i = 0; i < n; i++)
        if (!crt_stricmp((const char *)lv[i] + 0x164, name)) return 0;
    return 1;
}

/* YSF_004ba4b0 (ECX): to the map of that directory */
void ymap_goto(const char *dir)
{
    const uint8_t *r = map_find(dir, 1);
    if (r) ymap_change(F(const uint16_t, r, 0), 0);
}

static float rate_of(int32_t frames) { return frames ? f32(1.0L / (long double)frames) : 1.0f; }

/* YSF_004ba4d0 (at, frames; EAX linear): the camera's terms toward at in so many frames */
void ycams_to(const float *at, int32_t frames, int32_t linear) { cams_lerp_set(g_genv.cams, at, rate_of(frames), linear); }

/* YSF_004ba500 (stdcall): the region blend forced (-2) at 1 / frames a frame */
void ycam_force(int32_t frames)
{
    const float r = rate_of(frames);
    g_genv.cams->force = -2;
    g_genv.cams->force_rate = r;
}

/* YSF_004ba530 (EDX id, ESI at, EAX frames; scale): an effect, played in so many frames */
void yfx_put(int32_t id, const float *at, float scale, uint32_t frames)
{
    const float rot[3] = { 0.0f, 0.0f, 0.0f }, sc[3] = { scale, scale, scale };
    void *fx = fx_spawn(id, at, rot, sc, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
    if (fx && frames > 1) yfx_move(fx, at, f32(1.0L / (long double)frames));
}

/* YSF_004ba5d0 (stdcall): an effect turned to deg (from -90 degrees, the other way round) */
void yfx_turned(int32_t id, const float *at, float scale, float deg)
{
    const float rot[3] = { 0.0f, f32(x87_rt(-0x1.921fb6p+0) - (long double)deg * DEG), 0.0f };   /* .rdata 0x563420 */
    const float sc[3] = { scale, scale, scale };
    fx_spawn(id, at, rot, sc, 0, 1, 0, 0.0f, 1.0f, 0, 0, -1);
}

/* YSF_004ba660 (EAX sid, EDI id; 5 more): an actor's effect, dist ahead of it (turned by deg) and up — attached to it with a mode (255 and
 * 99: always 2) */
void ysa_fx(int32_t sid, int32_t id, float dist, float deg, float up, float scale, int32_t attach)
{
    if (id == 255 || id == 99) attach = 2;
    ACTOR(sid);
    const uint32_t kind = F(uint32_t, a, 0x164);
    const int32_t side = kind != 13 && (kind < 0x54 || kind > 0xa5);
    const void *st = (uint8_t *)a + 0xd4;
    const float sc[3] = { scale, scale, scale };
    if (!attach) {
        volatile double d = (double)((long double)deg * DEG);
        const float yaw = F(float, a, 0x42c);
        const float t = f32((long double)d + yaw);
        float p[3], rot[3] = { 0.0f, 0.0f, 0.0f };
        memcpy(p, a->pos, 12);
        p[1] = f32((long double)p[1] + up);
        p[0] = f32(input_fcos(t) * dist + p[0]);
        p[2] = f32(input_fsin(t) * dist + p[2]);
        rot[1] = f32((long double)d - ((long double)yaw + x87_rt(0x1.921fb6p+0)));   /* .rdata 0x563270 */
        fx_spawn(id, p, rot, sc, 0, side, st, 0.0f, 1.0f, 0, 0, -1);
        return;
    }
    const float zero[3] = { 0.0f, 0.0f, 0.0f };
    void *fx = fx_spawn(id, zero, zero, sc, 0, side, st, 0.0f, 1.0f, 0, 0, -1);
    if (!fx) return;
    const float at[3] = { 0.0f, up, -dist }, rot[3] = { 0.0f, f32((long double)deg * DEG), 0.0f };
    yfx_attach(fx, (uint8_t *)a + 0x20, at, rot, sc, (uint8_t)attach);
}

/* YSF_004ba880 (EDI): a picture, "data\image\<name>.dds" */
void ypic_show(const char *name)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0);
    void *x = o ? K.xx_new(o) : 0;
    if (!x) return;
    struct { char name[0x50]; int32_t a, b; } s;
    memset(&s, 0, sizeof s);
    sprintf(s.name, "data\\image\\%s.dds", name);
    K.xx_image(x, &s);
}

/* YSF_004ba9c0 (EAX): the motion after this one (gai.c chan_set with the channel's own next) */
void ychan_next(gchan *c) { chan_set(c, F(int32_t, c, 0x7c)); }

static gplayer *actor_get(int32_t sid)
{
    gplayer *a = who(sid);
    if (a) return a;
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0);
    return o ? actor_new(o) : 0;
}

/* YSF_004baa00 (ECX sid; at): an actor of kind 1 (sid 0: 1, or a free one), made if there is none */
void ysa_new_1(int32_t sid, const float *at)
{
    gplayer *a = actor_get(sid);
    if (!a) return;
    if (!sid) sid = actor_id(1);
    const uint8_t *k = *g_gobj.actor_kinds + 0x200;
    actor_init(a, sid, F(const int32_t, k, 0x64), F(const int32_t, k, 0x60), F(const int32_t, k, 0x68), F(const int32_t, k, 0x6c));
    actor_place(a, at, 0.0f);
}

/* YSF_004bab40 (ECX kind; sid, at, deg): an actor of a kind; the player's becomes the player, an enemy gets its stats */
void ysa_new(int32_t kind, int32_t sid, const float *at, float deg)
{
    gplayer *a = actor_get(sid);
    if (!a) return;
    if (!sid) sid = actor_id(kind);
    const float yaw = yaw_of(deg);
    const uint8_t *k = *g_gobj.actor_kinds + 0x200 * (uint32_t)kind;
    actor_init(a, sid, F(const int32_t, k, 0x64), F(const int32_t, k, 0x60), F(const int32_t, k, 0x68), F(const int32_t, k, 0x6c));
    actor_place(a, at, yaw);
    F(uint32_t, a, 0x16c) &= ~0x10u;
    const int32_t id = F(const int32_t, k, 0x60);
    if (id == 13) {
        g_ps->dirty |= 0x75u;
        *G.player = a;
        *G.subject = a;
        ps_update();
        hp_hud();
    } else if (F(uint8_t, a, 0xa0) & 8u) {
        enemy_stats(a, (uint32_t)(id - 14), 0);
        F(uint8_t, a, 0x7fc) = 1;
    }
}

/* YSF_004bac90 (ESI) */
void ysa_kill(int32_t sid) { ACTOR(sid); K.kill((gobj *)a); }

/* YSF_004bacd0 (EDI sid, EAX s): the script it runs when spoken to (+0x65C) */
void ysa_name(int32_t sid, const char *s) { ACTOR(sid); strcpy((char *)a + 0x65c, s); }

/* YSF_004bad20 (ECX sid, EAX other; 0: no more) */
void ysa_look_at(int32_t sid, int32_t other)
{
    ACTOR(sid);
    if (!other) {
        F(uint32_t, a, 0x488) = 0;
        F(uint8_t, a, 0x4a6) = 0;
        return;
    }
    gplayer *b = who(other);
    if (!b) return;
    F(uint8_t, a, 0x4a6) = 1;
    F(uint32_t, a, 0x488) = (uint32_t)(uintptr_t)b;
}

/* YSF_004bad90 (ESI sid, EDI x z) */
void ysa_look_pt(int32_t sid, const uint32_t *xz)
{
    ACTOR(sid);
    F(uint8_t, a, 0x4a6) = 2;
    F(uint32_t, a, 0x488) = 0;
    memcpy((uint8_t *)a + 0x468, xz, 8);
}

/* YSF_004bade0 (EAX sid; deg) */
void ysa_look_yaw(int32_t sid, float deg)
{
    ACTOR(sid);
    F(uint8_t, a, 0x4a6) = 3;
    F(uint32_t, a, 0x488) = 0;
    F(float, a, 0x478) = yaw_of(deg);
}

/* YSF_004bae50 (EAX sid; deg): its wish yaw */
void ysa_yaw(int32_t sid, float deg)
{
    ACTOR(sid);
    F(float, a, 0x420) = yaw_of(deg);
    F(uint8_t, a, 0x4a6) = 0;
}

/* YSF_004baeb0 (EAX sid; deg): the same, an eighth of the camera's yaw added */
void ysa_yaw_cam(int32_t sid, float deg)
{
    ACTOR(sid);
    const long double y = ang_from_deg(crt_ftol(deg));
    F(uint8_t, a, 0x4a6) = 0;
    F(float, a, 0x420) = f32(y + (long double)*G.cam_yaw * 0.125);     /* .rdata 0x563200 */
}

/* YSF_004baf20 (EAX sid, EDI other): turned to another actor */
void ysa_face(int32_t sid, int32_t other)
{
    ACTOR(sid);
    const gplayer *b = who(other);
    if (!b) return;
    const float dz = f32((long double)b->pos[2] - a->pos[2]), dx = f32((long double)b->pos[0] - a->pos[0]);
    F(uint8_t, a, 0x4a6) = 0;
    F(float, a, 0x420) = f32(crt_atan2(dz, dx));
}

/* YSF_004bafc0 (ESI sid; v): a jump, from the ground */
void ysa_jump(int32_t sid, float v)
{
    ACTOR(sid);
    if (!(v > 0.0f) || !F(uint8_t, a, 0x4a0)) return;
    F(uint8_t, a, 0x4a0) = 0;
    F(float, a, 0x448) = v;
    a->pos[1] = f32((long double)v + a->pos[1]);
    F(uint8_t, a, 0x96a) = 1;
}

/* YSF_004bb040 (EAX sid; at) */
void ysa_place(int32_t sid, const float *at) { ACTOR(sid); actor_place(a, at, F(float, a, 0x420)); }

/* YSF_004bb0a0 (ESI sid; on) */
void ysa_shadow(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0x16c, 1u, !on); }

/* YSF_004bb0f0 (ESI sid, EDI x z; r, v): walks to a point, within r (at least 0.025), at v */
void ysa_walk_to(int32_t sid, const uint32_t *xz, float r, float v)
{
    ACTOR(sid);
    if (r < 0.025f) r = 0.025f;
    memcpy((uint8_t *)a + 0x470, xz, 8);
    F(float, a, 0x47c) = f32((long double)r * r);
    F(float, a, 0x480) = v;
}

/* YSF_004bb170 (ESI sid, EDI at; r, v): the same in three dimensions, the point raised by its height and hover */
void ysa_walk3_to(int32_t sid, const uint32_t *at, float r, float v)
{
    ACTOR(sid);
    if (r < 0.025f) r = 0.025f;
    memcpy((uint8_t *)a + 0x48c, at, 12);
    F(float, a, 0x490) = f32((long double)F(float, a, 0x510) + F(float, a, 0x43c) + F(float, a, 0x490));
    F(float, a, 0x498) = f32((long double)r * r);
    F(float, a, 0x480) = v;
}

/* YSF_004bb3d0 (ESI; AL) */
uint8_t ysa_alive(int32_t sid)
{
    const gplayer *a = who(sid);
    return a && F(const float, a, 0xd8) >= 1.0f;
}

/* YSF_004bb420 (ESI; AL): still on its way (quirk: no such actor: retail reads through NULL) */
uint8_t ysa_walking(int32_t sid)
{
    const gplayer *a = who(sid);
    return 0.0f != F(const float, a, 0x47c) || 0.0f != F(const float, a, 0x498);
}

/* YSF_004bb480 (ESI sid, EDI at; r; AL) */
uint8_t ysa_near(int32_t sid, const float *at, float r)
{
    const gplayer *a = who(sid);
    if (!a) return 0;
    float d[3];
    for (int k = 0; k < 3; k++) d[k] = f32((long double)a->pos[k] - at[k]);
    return !((long double)r * r < (long double)d[0] * d[0] + (long double)d[2] * d[2] + (long double)d[1] * d[1]);
}

/* YSF_004bb520 (ESI sid, EDI at; r, h; AL): within r on the ground plane and h of its height */
uint8_t ysa_near2(int32_t sid, const float *at, float r, float h)
{
    const gplayer *a = who(sid);
    if (!a) return 0;
    float d[3];
    for (int k = 0; k < 3; k++) d[k] = f32((long double)a->pos[k] - at[k]);
    if ((long double)r * r < (long double)d[0] * d[0] + (long double)d[2] * d[2]) return 0;
    return !(h < f32(__builtin_fabsl(d[1])));
}

/* YSF_004bb5d0 (ESI sid, EDI b; a; AL): in the box between two points */
uint8_t ysa_in_box(int32_t sid, const float *b, const float *lo)
{
    const gplayer *a = who(sid);
    if (!a) return 0;
    float box[6];
    memcpy(box, lo, 12);
    memcpy(box + 3, b, 12);
    box_order(box);
    return (uint8_t)box_test(a->pos, box);
}

/* YSF_004bb660, YSF_004bb6b0 (ESI sid; on): the flags at +0x16C */
void ysa_flag10(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0x16c, 0x10u, on); }
void ysa_exits(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0x16c, 0x20u, on); }

/* YSF_004bb700 (EAX sid; id): a motion on the channel's second layer cleared (the player's skin made first), -1: the next one */
void ysa_motion(int32_t sid, int32_t id)
{
    ACTOR(sid);
    if (sid == 13) K.pl_skin(a);
    gchan *c = (gchan *)(void *)((uint8_t *)a + 0x8b0);
    if (id == -1) {
        ychan_next(c);
        return;
    }
    memset((uint8_t *)a + 0x950, 0, 0x60);
    F(int32_t, a, 0x954) = -1;
    chan_set(c, id);
}

/* YSF_004bb7d0 (ESI sid; rgb, t) */
void ysa_blend(int32_t sid, int32_t rgb, float t) { ACTOR(sid); yemotion_new(a, rgb, t); }

/* YSF_004bb820, YSF_004bb870, YSF_004bb8d0 (ESI sid; on: the bits off) */
void ysa_flag40(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0x16c, 0x40u, !on); }
void ysa_flag2000040(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0x16c, 0x2000040u, !on); }
void ysa_coll80(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0xa0, 0x80u, !on); }

/* YSF_004bb930 (ESI sid; ent, frame): the channel's entry and frame overridden */
void ysa_entry(int32_t sid, int32_t ent, int32_t frame) { ACTOR(sid); F(int32_t, a, 0x9b0) = ent; F(int32_t, a, 0x9b4) = frame; }

/* YSF_004bb980 (ESI sid; on), YSF_004bb9d0 (ESI: the player's) */
void ysa_5ba(int32_t sid, int32_t on) { ACTOR(sid); F(uint8_t, a, 0x5ba) = on & 1; }
void ysa_6b0(int32_t sid) { ACTOR(sid); if (F(int32_t, a, 0x164) == 13) F(uint8_t, a, 0x6b0) = 1; }

/* YSF_004bba10 (ESI sid, EDI on): the player cannot be hit; on: its state restored */
void ysa_no_hit(int32_t sid, int32_t on)
{
    ACTOR(sid);
    if (F(int32_t, a, 0x164) != 13) return;
    F(int32_t, a, 0x6f0) = on;
    if (on) ypl_revive();
}

/* YSF_004bba60 (ESI sid, EDI hi; lo, v): wanders in a box */
void ysa_wander(int32_t sid, const float *hi, const float *lo, float v)
{
    ACTOR(sid);
    F(uint32_t, a, 0x16c) |= 0x10u;
    F(uint32_t, a, 0x520) = 0;
    F(uint32_t, a, 0x528) = 0;
    F(uint32_t, a, 0x524) = 1;
    F(float, a, 0x554) = lo[0];
    F(float, a, 0x55c) = lo[1];
    F(float, a, 0x560) = hi[0];
    F(float, a, 0x568) = hi[1];
    F(float, a, 0x480) = v;
}

/* YSF_004bbaf0 (ESI sid; on): something to run into */
void ysa_solid(int32_t sid, int32_t on)
{
    ACTOR(sid);
    bits(a, 0x16c, 0x40u, !on);
    F(uint32_t, a, 0xa0) = on ? 0x88 : 0x84;
    F(uint32_t, a, 0xa4) = on ? 0x2f : 0x3f;
}

/* YSF_004bbb70 (ESI sid; v) */
void ysa_484(int32_t sid, float v) { ACTOR(sid); F(float, a, 0x484) = v; }

/* YSF_004bbca0 (ESI sid, EAX frames; from, to): +0x5D0 from (below 0: as it is) to in so many frames */
void ysa_ramp(int32_t sid, uint32_t frames, float from, float to)
{
    ACTOR(sid);
    if (from >= 0.0f) F(float, a, 0x5d0) = from;
    F(float, a, 0x5d4) = to;
    if (!frames) frames = 1;
    F(float, a, 0x5d8) = f32(((long double)to - F(float, a, 0x5d0)) / (long double)frames);
}

/* YSF_004bbd30 (ESI sid; 8 dwords): the colour blend: two colours, its rate, its time */
void ysa_color(int32_t sid, const uint32_t *p)
{
    ACTOR(sid);
    memcpy((uint8_t *)a + 0x3f0, p, 12);
    memcpy((uint8_t *)a + 0x3e4, p + 3, 12);
    F(float, a, 0x3fc) = 0.0f;
    F(uint32_t, a, 0x400) = p[6];
    F(uint32_t, a, 0x404) = p[7];
}

/* YSF_004bbdc0, YSF_004bbe20, YSF_004bbe60, YSF_004bbea0 (ESI sid) */
void ysa_mode400(int32_t sid, int32_t on) { ACTOR(sid); bits(a, 0x40c, 0x400u, on); }
void ysa_3a4(int32_t sid, float v) { ACTOR(sid); F(float, a, 0x3a4) = v; }
void ysa_vanish(int32_t sid) { ACTOR(sid); F(uint8_t, a, 0x3bd) = 1; F(uint32_t, a, 0xa0) = 4; }
void ysa_tint(int32_t sid, int32_t mode) { ACTOR(sid); stats_tint((pstats *)(void *)((uint8_t *)a + 0xd4), mode); }
