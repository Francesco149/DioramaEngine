/* gai.c — the helpers GoActor's per-enemy AI states share. See gai.h. x87: each retail `fstp dword` forced (xf32); compares
 * as retail orders them (each one's NaN case noted where it decides). Retail's fsin / fcos wrappers FUN_004536d0 /
 * FUN_004536e0 (stdcall, retn 4; st0: fld the float, fsin / fcos) are inlined as x87_fsin / x87_fcos (gmath.h). */
#include "gai.h"
#include "crandom.h"
#include "crt.h"
#include "gmath.h"
#include "gactmove.h"
#include "gcast.h"
#include "ghit.h"
#include "gobj.h"
#include <string.h>

#ifndef DE_GAME_YSF   /* Felghana: ai_move_params .. ai_init and ai_float have no copy of their own */
static gplayer *s_player;
static const gai_rec *s_recs;
static uint32_t s_atk_seq;
gai_refs g_gai = { &s_player, &s_recs, &s_atk_seq };
#else
gai_refs g_gai;
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define PI_F 0x1.921fb6p+1                /* .rdata 0x5311f8: (double)(float)π */

/* FUN_00453700 / YSF_0043a470 (thiscall; EAX 0): the AI's state 1; tick, unk_680, unk_694, hit_left, ncrumb zeroed */
void ai_reset(gplayer *a)
{
    a->ai.state = 1;
    a->ai.tick = 0;
    a->ai.unk_694 = 0;
    a->ai.unk_680 = 0;
    a->hit_left = 0;
    a->ai.ncrumb = 0;
}

/* FUN_00453730 / YSF_0043a4a0 (thiscall; EAX 0): unless unk_7b4, state 2; tick, unk_690, unk_694, unk_680, hit_left, ncrumb zeroed */
void ai_reset2(gplayer *a)
{
    if (a->ai.unk_7b4) return;
    a->ai.tick = 0;
    a->ai.state = 2;
    a->ai.unk_690 = 0;
    a->ai.unk_694 = 0;
    a->ai.unk_680 = 0;
    a->hit_left = 0;
    a->ai.ncrumb = 0;
}

/* the AI stops: no walk, speed and vel x, z 0 (0x453a20's tail; inlined in 0x455c10, 0x454830, 0x4554b0) */
static void stop_walk(gplayer *a)
{
    a->ai.move = 0;
    a->speed = 0.0f;
    a->vel[0] = 0.0f;
    a->vel[2] = 0.0f;
}

/* FUN_00453a20 / YSF_0043b210 (thiscall, retn 4; EAX the byte): stops, the turn waiting `wait` frames */
void ai_stop(gplayer *a, uint8_t wait)
{
    a->ai.wait = wait;
    stop_walk(a);
}

#ifndef DE_GAME_YSF
/* FUN_00453b00 (thiscall, retn 4): the walk parameters from enemy record `rec` (32 bytes; the index × 0x108 wraps) */
void ai_move_params(gplayer *a, int32_t rec)
{
    memcpy(&a->ai.mv, (const uint8_t *)*g_gai.recs + (uint32_t)rec * 0x108u + __builtin_offsetof(gai_rec, mv), sizeof a->ai.mv);
}

/* FUN_00453b30 (thiscall, retn 4): the hover parameters from enemy record `rec` */
void ai_hover_params(gplayer *a, int32_t rec)
{
    memcpy(&a->ai.hv, (const uint8_t *)*g_gai.recs + (uint32_t)rec * 0x108u + __builtin_offsetof(gai_rec, hv), sizeof a->ai.hv);
}

#endif
/* FUN_004540b0 / YSF_0043be70 (thiscall; Felghana: no kind's target): the AI's state cleared (0x160 bytes, keeping unk_784 and the byte unk_79c), state 1, home the
 * spawn point, hit_left 0, flags16c bit 4; the wander's box2 x, z ±3 (.rdata 0x53129c, 0x531298), timer 0, walking 1;
 * unk_44c the (cleared) base speed; no target — a kind 0x52's: the first live actor (pool order) of kind 0x53 */
void ai_init(gplayer *a)
{
    const int32_t keep = a->ai.unk_784;
    const uint8_t keepb = a->ai.unk_79c;
    memset(&a->ai, 0, sizeof a->ai);
    a->ai.unk_784 = keep;
    a->ai.unk_79c = keepb;
    a->ai.state = 1;
    a->hit_left = 0;
    memcpy(a->ai.home, a->spawn, sizeof a->ai.home);
    a->wander.box2[0] = -3.0f;
    a->flags16c |= 0x10u;
    a->wander.box2[2] = -3.0f;
    a->wander.timer = 0;
    a->wander.box2[3] = 3.0f;
    a->wander.walking = 1;
    a->wander.box2[5] = 3.0f;
    a->unk_44c = a->ai.mv.base;
    a->ai.target = NULL;
#ifndef DE_GAME_YSF
    if (a->kind != 0x52) return;
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;
    void *const *live = g_gobj.pool[GP_ACTOR].live;
    for (uint32_t i = 0; i < n; i++) {
        gplayer *o = live[i];
        if (o->kind == 0x53) { a->ai.target = o; return; }
    }
#endif
}

/* FUN_00453770 / YSF_0043ab20 (thiscall, retn 8; EAX junk): while the wait counts down (by one), nothing; else the heading turned by
 * rate toward v's xz direction (atan2(v z, v x) as a float; 0x4e5c00 = ang_turn) */
void ai_face(gplayer *a, const float *v, float rate)
{
    const float z = v[2], x = v[0];
    if (a->ai.wait) { a->ai.wait--; return; }
    const float t = xf32(crt_atan2(z, x));
    a->heading = ang_turn(rate, a->heading, t);
}

/* the hover's height (0x4537e0, 0x453920 alike): pos y toward h + hv.off, up by hv.rise or down by hv.fall and not past it;
 * at it (or NaN): put on it */
static void hover_toward(gplayer *a, float h)
{
    const long double t = (long double)h + a->ai.hv.off;
    if (a->pos[1] < t) {                                              /* fcomp: test 5 jp */
#ifdef DE_GAME_YSF                        /* not into a ceiling: a ray from the actor, 1.05 radius + the step up */
        float up[3] = { 0.0f, 0.0f, 0.0f };
        up[1] = xf32((long double)a->radius * 0x1.0cccccp+0 + a->ai.hv.rise);   /* qword 0x563168 */
        gray ray;
        ray_init(&ray, a->pos, up);
        if (ray_cast_a(&ray)) return;
#endif
        a->pos[1] = xf32((long double)a->ai.hv.rise + a->pos[1]);
        if (a->pos[1] > t) a->pos[1] = xf32(t);                       /* test 41h jnz (NaN: kept) */
    } else if (a->pos[1] > t) {                                       /* test 41h jnz */
        a->pos[1] = xf32((long double)a->pos[1] - a->ai.hv.fall);
        if (a->pos[1] < t) a->pos[1] = xf32(t);                       /* test 5 jp (NaN: kept) */
    } else
        a->pos[1] = xf32(t);
}

/* FUN_004537e0 / YSF_0043ab80 (thiscall, retn 4; the argument unread): hovers over the higher of its own ground and its target's (the
 * player without one; the target's ground height kept while the target stands on it; fcompp test 5 jp: NaN its own) —
 * the bob taken out (pos y as a double − sin(phase° as a float) × amp), the height stepped, the bob put back, the phase
 * stepped (.rdata 0x52c010: (double)(float)(π/180)) */
void ai_hover(gplayer *a, int32_t unused)
{
    const gplayer *t = a->ai.target ? a->ai.target : *g_gai.player;
#ifdef DE_GAME_YSF
    if (a->ai.stun) return;
#endif
    if (t->on_ground) a->ai.ground = t->ground_y;
#ifdef DE_GAME_YSF                        /* up to state 1 (unsigned) over the height it was placed at */
    const float h = (uint32_t)a->ai.state <= 1u ? a->unk_434 : a->ground_y < a->ai.ground ? a->ai.ground : a->ground_y;
#else
    const float h = a->ground_y < a->ai.ground ? a->ai.ground : a->ground_y;
#endif
    const double y0 = a->pos[1];
    const float ph = xf32((long double)a->ai.hv.phase * 0x1.1df46ap-6);
    a->pos[1] = xf32((long double)y0 - x87_fsin(ph) * a->ai.hv.amp);
    hover_toward(a, h);
    const float ph2 = xf32((long double)a->ai.hv.phase * 0x1.1df46ap-6);
    a->pos[1] = xf32(x87_fsin(ph2) * a->ai.hv.amp + a->pos[1]);
    a->ai.hv.phase = xf32((long double)a->ai.hv.rate + a->ai.hv.phase);
}

#ifndef DE_GAME_YSF
/* FUN_00453920 (thiscall): hovers over water_y, the bob (phase × π / 180.0: .rdata 0x5311f8, 0x52ec48) added after the
 * step (not taken out first), the phase stepped */
void ai_float(gplayer *a)
{
    hover_toward(a, a->water_y);
    const float ph = xf32((long double)a->ai.hv.phase * PI_F / 180.0);
    a->pos[1] = xf32(x87_fsin(ph) * a->ai.hv.amp + a->pos[1]);
    a->ai.hv.phase = xf32((long double)a->ai.hv.rate + a->ai.hv.phase);
}

#endif
/* FUN_00453a50 / YSF_0043b410 (thiscall, retn 28h; EAX junk): an attack under a new id ((++seq & 0xFFFFFF) | 0x1000000, kept at atk_id):
 * 0x44c3c0(1, n, f1 truncated (fistp qword, the low dword), f2, f3, r, the id, c8, c9, −1), then the orbit = (hx, hy, hz) */
void ai_attack(gplayer *a, int32_t n, float f1, float f2, float f3, float r, float hz, float hy, float hx, int32_t c8,
               int32_t c9)
{
    const uint32_t seq = ++*g_gai.atk_seq;
    const uint32_t id = (seq & 0xffffffu) | 0x1000000u;
    a->atk_id = id;
    const int32_t t = (int32_t)(uint32_t)(uint64_t)(int64_t)f1;
    hit_start(a, 1, n, t, f2, f3, r, (int32_t)id, c8, c9, -1);
    a->orbit_h = hz;
    a->orbit_r = hy;
    a->orbit_ang = hx;
}

/* FUN_00453d40 / YSF_0043a4e0 (thiscall, retn 4; EAX junk): dir by how (unsigned; above 4 nothing) — 0: crumb[0] − pos (with crumbs; else as
 * 2), 1: (cos, —, sin) of the heading (y kept), 2: vec, 3: −vec, 4: at2 − pos (float differences) */
void ai_aim(gplayer *a, int32_t how)
{
    const float *p;
    switch ((uint32_t)how) {
    case 0:
        if (a->ai.ncrumb == 0) goto copy;
        p = a->ai.crumb[0];
        break;
    case 1:
        a->ai.dir[0] = xf32(x87_fcos(a->heading));
        a->ai.dir[2] = xf32(x87_fsin(a->heading));
        return;
    case 2:
    copy:
        memcpy(a->ai.dir, a->ai.vec, sizeof a->ai.dir);
        return;
    case 3: {
        const float x = xf32(-(long double)a->ai.vec[0]);
        const float y = xf32(-(long double)a->ai.vec[1]);
        a->ai.dir[0] = x;
        a->ai.dir[1] = y;
        a->ai.dir[2] = xf32(-(long double)a->ai.vec[2]);
        return;
    }
    case 4:
        p = a->ai.at2;
        break;
    default:
        return;
    }
    const float x = xf32((long double)p[0] - a->pos[0]);
    const float y = xf32((long double)p[1] - a->pos[1]);
    const float z = xf32((long double)p[2] - a->pos[2]);
    a->ai.dir[0] = x;
    a->ai.dir[1] = y;
    a->ai.dir[2] = z;
}

/* FUN_00454700 / YSF_0043b0e0 (thiscall, retn 0Ch; EAX): 1 when the ground probe finds nothing: a ray (0x429160) from the point k ahead
 * along the heading and k up (k 1 walking, else 1.5: .rdata 0x52c0b8), 7.5 down (0x5312a8), tested by 0x437aa0 (AL 0);
 * 0 without the probe (flags16c bit 20, unk_46f, off the ground, or tick's low 4 bits) */
int32_t ai_probe(gplayer *a, float x, float y, float z)
{
    if ((a->flags16c & 0x100000u) || a->unk_46f || !a->on_ground || (a->ai.tick & 0xfu)) return 0;
    const float k = a->ai.move ? 1.0f : 1.5f;
    float p[3], d[3];
    gray ray;                                                         /* retail's: at its entry esp − 0xC4 */
    p[1] = xf32((long double)y + k);
    p[0] = xf32(x87_fcos(a->heading) * k + x);
    p[2] = xf32(x87_fsin(a->heading) * k + z);
    d[0] = 0.0f;
    d[1] = -7.5f;
    d[2] = 0.0f;
    ray_init(&ray, p, d);
    return !ray_cast_a(&ray);
}

/* FUN_00454830 / YSF_0043b240 (thiscall, retn 8): the walk along the heading — the probe ahead finding no ground (0x454700): stops (wait
 * 0). Else the speed: with a1 the base, or 0 when unk_6bc is below 0.75 (.rdata 0x52dd54; fcomp test 41h jnz: NaN the base),
 * move 0 at speed 0 (fcom test 44h jnp: NaN moves), else 1, 2 (runs) with no wait and no a2; without a1 the base, move 1
 * with a2, else 2. The factor (walk, run by move; else 0), with a cap (non-zero): above it less adj (still above: adj −=
 * adj_down), else plus adj (now below: adj += adj_up); speed = push_k = factor × speed, vel x, z along the heading */
void ai_walk(gplayer *a, int32_t a1, int32_t a2)
{
    if (ai_probe(a, a->pos[0], a->pos[1], a->pos[2])) {
        a->ai.wait = 0;
        stop_walk(a);
        return;
    }
    if (a1) {
        if (a->ai.unk_6bc < 0.75f) a->speed = 0.0f;
        else a->speed = a->ai.mv.base;
        if (0.0f == a->speed) a->ai.move = 0;
        else {
            a->ai.move = 1;
            if (!a->ai.wait && !a2) a->ai.move = 2;
        }
    } else {
        a->speed = a->ai.mv.base;
        a->ai.move = a2 ? 1 : 2;
    }
    float f = 0.0f;
    if (a->ai.move == 2) f = a->ai.mv.run;
    else if (a->ai.move == 1) f = a->ai.mv.walk;
    if (!(0.0f == a->ai.cap)) {                                       /* fcomp test 44h jnp: NaN enters */
        if (a->ai.cap < f) {                                          /* test 5 jp (NaN: the else) */
            f = xf32((long double)f - a->ai.mv.adj);
            if (a->ai.cap < f) a->ai.mv.adj = xf32((long double)a->ai.mv.adj - a->ai.mv.adj_down);
        } else {
            f = xf32((long double)f + a->ai.mv.adj);
            if (a->ai.cap > f) a->ai.mv.adj = xf32((long double)a->ai.mv.adj_up + a->ai.mv.adj);   /* test 41h jnz */
        }
    }
    f = xf32((long double)f * a->speed);
    a->speed = f;
    a->push_k = f;
    a->vel[0] = xf32(x87_fcos(a->heading) * a->push_k);
    a->vel[2] = xf32(x87_fsin(a->heading) * a->push_k);
}

/* FUN_004554b0 / YSF_0043aea0 (thiscall): the wander — standing (stand 1): stops, wait 1. The timer out: walking flips, the timer a new
 * 90 + (random_u15 / 256) % 240; walking: (unless stand) the point home + random_range(box x), random_range(box z) (box's
 * min / max x, z all 0: set ±3), moving 1; else moving 0. Running: down by one; walking (and stand 0) every 8th
 * frame the heading toward the point (atan2 as a float), or within 1 (squared, below 1.0: .rdata 0x52c080; NaN steers) the
 * timer 0. Each way (but standing) the walk 0x454830(1, 1) */
void ai_wander(gplayer *a)
{
    gai_wander *w = &a->wander;
    const int32_t stand = w->stand;
    if (stand == 1) {
        a->ai.wait = 1;
        stop_walk(a);
        return;
    }
    if (w->timer == 0) {
        w->walking ^= 1;
        const int32_t r = (int32_t)random_u15();
        w->timer = r / 256 % 240 + 90;
        if (w->walking != 1) {
            a->moving = 0;
            ai_walk(a, 1, 1);
            return;
        }
        if (w->stand == 0) {
            memcpy(w->to, a->ai.home, sizeof w->to);
            if (0.0f == w->box[0] && 0.0f == w->box[3] && 0.0f == w->box[2] && 0.0f == w->box[5]) {   /* test 44h jp each */
                w->box[2] = w->box[0] = -3.0f;
                w->box[5] = w->box[3] = 3.0f;
            }
            w->to[0] = xf32((long double)random_range(w->box[0], w->box[3]) + w->to[0]);
            w->to[2] = xf32((long double)random_range(w->box[2], w->box[5]) + w->to[2]);
        }
        a->moving = 1;
        ai_walk(a, 1, 1);
        return;
    }
    const int32_t t = --w->timer;
    if (w->walking == 1 && stand == 0 && !(t & 7)) {
        const float dx = xf32((long double)w->to[0] - a->pos[0]);
        const float dz = xf32((long double)w->to[2] - a->pos[2]);
        if ((long double)dx * dx + (long double)dz * dz < 1.0) {        /* fcomp 1.0: test 5 jp */
            w->timer = stand;
            ai_walk(a, 1, 1);
            return;
        }
        a->heading = xf32(crt_atan2(dz, dx));
    }
    ai_walk(a, 1, 1);
}

/* FUN_00455c10 / YSF_0043bf30 (thiscall): by idle — 0: wanders (0x4554b0, a tail call), 1: stops, wait 0, 2: stops, wait 1 (others:
 * nothing); hovering (unk_46f) first, each of the three (0x4537e0 with unk_6a0) */
void ai_idle(gplayer *a)
{
    switch (a->ai.idle) {
    case 0:
        if (a->unk_46f) ai_hover(a, a->ai.unk_6a0);
        ai_wander(a);                                                 /* jmp */
        return;
    case 1:
        if (a->unk_46f) ai_hover(a, a->ai.unk_6a0);
        a->ai.wait = 0;
        break;
    case 2:
        if (a->unk_46f) ai_hover(a, a->ai.unk_6a0);
        a->ai.wait = 1;
        break;
    default:
        return;
    }
    stop_walk(a);
}

/* FUN_00402930 / YSF_004025e0 (thiscall, retn 4; EAX 0): motion `id` set — the previous id kept, the step state cleared, the archive the
 * table's, no entry override */
void chan_set(gchan *c, int32_t id)
{
    c->prev_id = c->id;
    c->id = id;
    c->step[0] = 0;
    c->step[1] = 0;
    c->step[2] = 0;
    c->ani = c->tab->head->ani;
    c->ent_ovr = -1;
    c->frame_ovr = 0;
}

/* the table's entry of id, or NULL (signed count) */
static const int32_t *mot_find(const gmot_tab *t, int32_t id)
{
    const int32_t n = t->head->n;
    for (int32_t i = 0; i < n; i++)
        if (t->ent[5 * i] == id) return t->ent + 5 * i;
    return NULL;
}

/* FUN_00403b10 / YSF_004024d0 (thiscall, retn 8; AL): selects motion `id` — an id the table lacks falls back to id 0 (AL 0; none either:
 * AL 0, nothing); with `once` and the current id again: AL 0, nothing; the current motion's entry missing: AL 0, nothing;
 * else the entry override cleared (ent_ovr −1, frame_ovr 0) and, unless the current entry's priority is above the new
 * one's (unsigned: AL 0), the motion set (0x402930; AL 1, the fallback 0) */
uint8_t chan_motion(gchan *c, int32_t id, int32_t once)
{
    const gmot_tab *t = c->tab;
    uint8_t ok = 1;
    const int32_t *e = mot_find(t, id);
    if (!e) {
        e = mot_find(t, 0);
        if (!e) return 0;
        id = 0;
        ok = 0;
    }
    if (once && c->id == id) return 0;
    const int32_t *cur = mot_find(t, c->id);
    if (!cur) return 0;
    c->ent_ovr = -1;
    c->frame_ovr = 0;
    if ((uint32_t)cur[1] > (uint32_t)e[1]) return 0;
    chan_set(c, id);
    return ok;
}

/* FUN_004541c0 / YSF_0043a5f0 (thiscall, retn 10h; AL): the target in sight — its height within h (|dy| as a float; fcompp: test 5 jp, NaN
 * passes), its squared distance within r2 ((dy² + (dz² + dx²)) as a float; NaN passes), the heading's |turn| to it within
 * cone (atan2 as a float, 0x4e5b90; test 5 jnp, NaN passes), and a ray from the actor to it (0x429160, 0x437aa0) hitting
 * nothing */
uint8_t ai_sees(gplayer *a, const gplayer *t, float r2, float cone, float h)
{
    const float dy = xf32((long double)t->pos[1] - a->pos[1]);
    if (h < xf32(__builtin_fabsl(dy))) return 0;
    const float dx = xf32((long double)t->pos[0] - a->pos[0]);
    const float dz = xf32((long double)t->pos[2] - a->pos[2]);
    const float d2 = xf32((long double)dy * dy + ((long double)dz * dz + (long double)dx * dx));
    if (r2 < d2) return 0;
    const float ang = xf32(crt_atan2(dz, dx));
    const float turn = xf32(__builtin_fabsl(ang_delta(a->heading, ang)));
    if (cone < turn) return 0;
    float dir[3];
    dir[0] = xf32((long double)t->pos[0] - a->pos[0]);
    dir[1] = xf32((long double)t->pos[1] - a->pos[1]);
    dir[2] = xf32((long double)t->pos[2] - a->pos[2]);
    gray ray;
    ray_init(&ray, a->pos, dir);
    return !ray_cast_a(&ray);
}

/* a ray from `from` to the target's position: a hit (0x429160, 0x437aa0) */
static uint8_t ray_to(const float *from, const gplayer *t)
{
    float dir[3];
    dir[1] = xf32((long double)t->pos[1] - from[1]);
    dir[0] = xf32((long double)t->pos[0] - from[0]);
    dir[2] = xf32((long double)t->pos[2] - from[2]);
    gray ray;
    ray_init(&ray, from, dir);
    return ray_cast_a(&ray);
}

/* FUN_00454310 / YSF_0043a740 (Felghana: first the heights, within h, else 0; thiscall, retn 10h — its three last arguments unread; AL: 0 the target lost): the chase's breadcrumbs —
 * flags16c bit 21: 1. With crumbs, a clear ray from the actor to the target drops them all (1). Then a ray from the last
 * crumb (or the actor) to the target: blocked — the pending crumb kept (count + 1; a fifth: all dropped, 0); clear — the
 * pending crumb (count below 4) takes the target's place. With crumbs, the first one reached — its squared distance
 * ((dx² + dy²) + dz², a float) from pos less hv.off (y) below 1.5625 (.rdata 0x5312a0; NaN not) — dropped, the rest moved
 * up (1) */
#ifdef DE_GAME_YSF
uint8_t ai_chase(gplayer *a, const gplayer *t, float h)
{
    const float dh = xf32((long double)t->pos[1] - a->pos[1]);
    if (h < xf32(__builtin_fabsl(dh))) return 0;                       /* fcompp: test 5 jnp */
#else
uint8_t ai_chase(gplayer *a, const gplayer *t, int32_t u1, int32_t u2, int32_t u3)
{
    if (a->flags16c & 0x200000u) return 1;
#endif
    const float *from = a->pos;
    if (a->ai.ncrumb != 0) {
        if (!ray_to(a->pos, t)) {
            a->ai.ncrumb = 0;
            return 1;
        }
        from = a->ai.crumb[a->ai.ncrumb - 1];
    }
    const uint8_t hit = ray_to(from, t);
    uint32_t n = a->ai.ncrumb;
    if (hit) {
        if (n >= 4) {
            a->ai.ncrumb = 0;
            return 0;
        }
        a->ai.ncrumb = ++n;
    } else if (n < 4)
        memcpy(a->ai.crumb[n], t->pos, 12);
    n = a->ai.ncrumb;
    if (n == 0) return 1;
    float p[3];
    memcpy(p, a->pos, 12);
    p[1] = xf32((long double)p[1] - a->ai.hv.off);
    const float dx = xf32((long double)a->ai.crumb[0][0] - p[0]);
    const float dy = xf32((long double)a->ai.crumb[0][1] - p[1]);
    const float dz = xf32((long double)a->ai.crumb[0][2] - p[2]);
    const float d2 = xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz);
    if (!(d2 < 1.5625)) return 1;                                      /* fcomp: test 5 jp */
    a->ai.ncrumb = n - 1;
    memmove(a->ai.crumb[0], a->ai.crumb[1], 3 * 12);                   /* dword moves, the oldest first */
    return 1;
}

/* FUN_00454570 / YSF_0043a9a0 (thiscall, retn 8; EAX 0 / 1): a step ahead to climb — from 0.1 behind the actor (pos − (cos, sin of the
 * heading) × (double)0.1f, .rdata 0x52fde0) at ground_y + up a ray along the heading (unit) hits (0x437aa0), and from
 * ground_y + up + over a ray 1.5 along it (.rdata 0x52fde8) does not */
int32_t ai_step_ahead(gplayer *a, float up, float over)
{
    float dir[3], p[3];
    dir[0] = xf32(x87_fcos(a->heading));
    dir[2] = xf32(x87_fsin(a->heading));
    dir[1] = 0.0f;
    p[1] = xf32((long double)a->ground_y + up);
    p[0] = xf32((long double)a->pos[0] - x87_fcos(a->heading) * 0x1.99999ap-4);
    p[2] = xf32((long double)a->pos[2] - x87_fsin(a->heading) * 0x1.99999ap-4);
    gray r1;
    ray_init(&r1, p, dir);
    if (!ray_cast_a(&r1)) return 0;
    dir[0] = xf32(x87_fcos(a->heading) * 1.5);
    dir[2] = xf32(x87_fsin(a->heading) * 1.5);
    p[1] = xf32((long double)a->ground_y + up + over);
    gray r2;
    ray_init(&r2, p, dir);
    if (ray_cast_a(&r2)) return 0;
    return 1;
}
