/* gscr_act.c — the event script's actor handlers. See gscr_act.h. x87: each retail `fstp dword` forced (xf32), the float
 * copies retail moves through fld / fstp too (xf32), its dword moves as plain copies; compares decoded as retail branches
 * (NaN noted); float → int through __ftol2_sse (crt_ftol); retail's fsin / fcos wrappers (0x490b10 / 0x490b20, 0x443180 /
 * 0x443190) inlined as x87_fsin / x87_fcos (gmath.h). Every `new` is the pool's alloc + the constructor; retail's catch (the
 * pool's free 0x43dc40 / 0x449890) cannot run: the constructors cannot throw here. */
#include "gscr_act.h"
#include <string.h>
#include "crt.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gai.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gplitem.h"
#include "gplstate.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rdialog.h"
#include "rfx.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#ifndef DE_GAME_YSF   /* Felghana: only the functions with a YSF_ address so far */
#define AF(T, a, off) (*(T *)((uint8_t *)(a) + (off)))   /* a GoActor field by its retail offset (gplayer names the rest) */

/* the port's own GoEmotion vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x48d780;
 * the update 0x48d800 (gemotion.c) */
static uint8_t vt_get10(gobj *o) { return ((const uint8_t *)o)[0x10]; }
static void vt_up_emotion(gobj *o) { emotion_update((gemotion *)(void *)o); }
static const gobj_vt s_vt_emotion = { vt_get10, emotion_delete, vt_up_emotion };
static uint32_t s_emo_seq;
gscr_act_refs g_gscr_act = { &s_emo_seq, &s_vt_emotion };

gscr_act_calls g_gscr_act_calls = { fx_spawn, fx_spawn, actor_init, xx_projectile, pl_skin };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */

/* FUN_00494820 (stdcall, retn 8): actor sid faces actor tsid (look 1, look_obj it; a tsid that finds none: nothing), or with
 * tsid 0 its heading again (look 0, look_obj 0) */
void sa_look_obj(int32_t sid, int32_t tsid)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    if (!tsid) {
        a->look = 0;
        a->look_obj = 0;
        return;
    }
    gplayer *t = actor_by_sid(tsid);
    if (!t) return;
    a->look = 1;
    a->look_obj = (const struct gobj *)(const void *)t;
}

/* FUN_00494870 (stdcall, retn 8): faces the point x, z (look 2, look_obj 0; dword copies) */
void sa_look_at(int32_t sid, const float *xz)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->look = 2;
    a->look_obj = 0;
    memcpy(&a->look_at[0], &xz[0], 4);
    memcpy(&a->look_at[1], &xz[1], 4);
}

/* FUN_004948b0 (stdcall, retn 8): faces the yaw of deg truncated (look 3, look_obj 0; look_yaw 0x446eb0's) */
void sa_look_yaw(int32_t sid, float deg)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->look = 3;
    a->look_obj = 0;
    a->look_yaw = xf32(ang_from_deg(crt_ftol(deg)));
}

/* FUN_00494900 (stdcall, retn 8): its heading the yaw of deg truncated (0x446eb0), look 0 */
void sa_heading(int32_t sid, float deg)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->heading = xf32(ang_from_deg(crt_ftol(deg)));
    a->look = 0;
}

/* FUN_00494940 (stdcall, retn 8): its heading toward actor tsid — atan2 of the z, x differences (each a float), the result a
 * float; look 0 */
void sa_head_to(int32_t sid, int32_t tsid)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    gplayer *t = actor_by_sid(tsid);
    if (!t) return;
    const float dz = xf32((long double)t->pos[2] - a->pos[2]);
    const float dx = xf32((long double)t->pos[0] - a->pos[0]);
    const float h = xf32(crt_atan2(dz, dx));
    a->look = 0;
    a->heading = h;
}

/* FUN_00494a00 (stdcall, retn 8): placed at p facing its heading (0x44a590); EAX its result, or 0 without the actor */
uint8_t sa_place(int32_t sid, const float *p)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return 0;
    return actor_place(a, p, xf32(a->heading));
}

/* FUN_00494a30 (stdcall, retn 8): flags16c bit 0 (no shadow) set unless on */
void sa_shadow(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->flags16c &= ~1u;
    if (!on) a->flags16c |= 1u;
}

/* r below 0.025 (fcomp with the double of 0.025f, .rdata 0x52fd50; NaN: kept) is 0.025f (.rdata 0x52fee8) */
static float walk_r(float r) { return r < 0x1.99999ap-6 ? 0x1.99999ap-6f : r; }

/* FUN_00494a70 (stdcall, retn 10h): walks to the point x, z (dword copies): the arrival radius² r² (r at least 0.025), the
 * walk's speed scale */
void sa_walk_to(int32_t sid, const float *xz, float r, float speed)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    r = walk_r(r);
    memcpy(&a->walk_to[0], &xz[0], 4);
    a->unk_448 = xf32((long double)r * r);
    memcpy(&a->walk_to[1], &xz[1], 4);
    a->unk_44c = xf32(speed);
}

/* FUN_00494ad0 (stdcall, retn 10h): walks to the point p in 3D (dword copies; y raised by unk_4d8 + unk_408, kept on the x87
 * stack), the arrival radius² r² (r at least 0.025), the speed scale */
void sa_walk3_to(int32_t sid, const float *p, float r, float speed)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    r = walk_r(r);
    const long double up = (long double)a->unk_4d8 + a->unk_408;
    memcpy(a->walk3_to, p, 12);
    a->walk3_to[1] = xf32(up + a->walk3_to[1]);
    a->walk3_r2 = xf32((long double)r * r);
    a->unk_44c = xf32(speed);
}

/* FUN_00494b50 (stdcall, retn 4; AL): the actor's HP at least 1 (fld1; fcomp; test ah, 41h: NaN false); 0 without it */
uint8_t sa_alive(int32_t sid)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return 0;
    return a->stats.hp >= 1.0f;
}

/* FUN_00494c10 (stdcall, retn 8): flags16c bit 5 (exits) set when on */
void sa_exits(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->flags16c &= ~0x20u;
    if (on) a->flags16c |= 0x20u;
}

/* FUN_00494c50 (stdcall, retn 8): the script id 13 (the player's) first takes its sword's sprite (0x44eb00); motion −1: the
 * moving mode's (spr.unk_7c) set (0x402930); else the script state +0xA0..+0xFF cleared, the stop mark −1, the motion set */
void sa_motion(int32_t sid, int32_t id)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    if (sid == 13) g_gscr_act_calls.skin(a);
    if (id == -1) {
        chan_set(&a->spr, a->spr.unk_7c);
        return;
    }
    memset(&a->spr.mark, 0, 0x60);
    a->spr.stop = -1;
    chan_set(&a->spr, id);
}

/* FUN_00494cd0 (stdcall, retn 0Ch): an emotion balloon of kind over the actor (0x449a00) */
void sa_emotion(int32_t sid, int32_t kind, float height)
{
    gplayer *a = actor_by_sid(sid);
    if (a) emotion_new(a, kind, xf32(height));
}

/* FUN_00494d70 (stdcall, retn 8): footsteps (+0x581) on's bit 0 */
void sa_steps(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (a) a->steps = (uint8_t)(on & 1);
}

/* FUN_00494dd0 (stdcall, retn 8): the player (kind 13) unhittable while on (+0x6B0); on: the downed players revived
 * (0x446d90, no gates: called straight) */
void sa_no_hit(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (!a || a->kind != 13) return;
    a->no_hit = on;
    if (on) pl_revive_all();
}

/* FUN_00494e00 (stdcall, retn 10h): flags16c bit 4; the wander walking at once (stand 0, timer 0, walking 1) in the box lo ..
 * hi (each x, z: box2 min x, min z / max x, max z; through fld / fstp), the speed scale */
void sa_wander(int32_t sid, const float *lo, const float *hi, float speed)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    a->flags16c |= 0x10u;
    a->wander.stand = 0;
    a->wander.timer = 0;
    a->wander.walking = 1;
    a->wander.box2[0] = xf32(lo[0]);
    a->wander.box2[2] = xf32(lo[1]);
    a->wander.box2[3] = xf32(hi[0]);
    a->wander.box2[5] = xf32(hi[1]);
    a->unk_44c = xf32(speed);
}

/* FUN_00494e70 (stdcall, retn 8): solid on: flags16c bit 6 clear, the volume's flags 0x88, mask 0x2F; off: bit 6, 0x84,
 * 0x3F */
void sa_solid(int32_t sid, int32_t on)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    if (!on) {
        a->flags16c |= 0x40u;
        a->coll.flags = 0x84;
        a->coll.mask = 0x3f;
        return;
    }
    a->flags16c &= ~0x40u;
    a->coll.flags = 0x88;
    a->coll.mask = 0x2f;
}

/* FUN_00494ef0 (stdcall, retn 58h): a projectile from the actor (0x4b1fd0 with the other 21 operands; f10..f14 and f18..f22
 * copied through fld / fstp, the rest as dwords); EAX its result, or 0 without the actor */
void *sa_shot(int32_t sid, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10, float f11,
              float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20, float f21,
              float f22)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return 0;
    return g_gscr_act_calls.shot(a, b, kind, x, y, z, dx, dy, dz, xf32(f10), xf32(f11), xf32(f12), xf32(f13), xf32(f14), i15, i16,
                                 i17, xf32(f18), xf32(f19), xf32(f20), xf32(f21), xf32(f22));
}

/* FUN_00494fb0 (stdcall, retn 10h): the sprite's alpha from `from` (only when not below 0: fcom, test ah, 1 — NaN kept) to
 * `to` over n calls (0: 1) — alpha_rate (to − alpha) / n, n loaded signed and lifted by 2^32 when negative (.rdata 0x52dd58;
 * that add rounded at the precision control) */
void sa_fade(int32_t sid, float from, float to, uint32_t n)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    if (from >= 0.0f) a->alpha = from;
    a->alpha_to = xf32(to);
    if (!n) n = 1;
    const long double d = (long double)to - a->alpha;
    long double m = (long double)(int32_t)n;
    if ((int32_t)n < 0) m += 0x1p32f;
    a->alpha_rate = xf32(d / m);
}

/* FUN_00495060 (stdcall, retn 8): +0x394 (through fld / fstp) */
void sa_unk394(int32_t sid, float v)
{
    gplayer *a = actor_by_sid(sid);
    if (a) AF(float, a, 0x394) = xf32(v);
}

/* FUN_004950b0 (stdcall, retn 8): the actor's tint (0x42e810 on its stats) */
void sa_tint(int32_t sid, int32_t mode)
{
    gplayer *a = actor_by_sid(sid);
    if (a) stats_tint(&a->stats, mode);
}

#endif
/* FUN_0042e810 (cdecl) / YSF_00414270 (EAX, ECX): the tint byte (+0x31) mode's low byte; −1: its four factors (+0x18..+0x24) 0; else 1, and mode's
 * low byte 0 / 1 / 2 turns the factor +0x18 / +0x1C / +0x20 to −0.05 (.rdata 0x52fbe8). Felghana: +0x39, +0x20..+0x2C, 3 too */
void stats_tint(pstats *s, int32_t mode)
{
    uint8_t *p = (uint8_t *)s;
#ifdef DE_GAME_YSF
    float *f = (float *)(void *)(p + 0x20);
    p[0x39] = (uint8_t)mode;
#else
    float *f = (float *)(void *)(p + 0x18);
    p[0x31] = (uint8_t)mode;
#endif
    if (mode == -1) {
        f[3] = f[2] = f[1] = f[0] = 0.0f;
        return;
    }
    f[3] = f[2] = f[1] = f[0] = 1.0f;
    const uint8_t k = (uint8_t)mode;
#ifdef DE_GAME_YSF
    if (k == 3) f[3] = -0x1.99999ap-5f;
#endif
    if (k < 3) f[k] = -0x1.99999ap-5f;
}
#ifndef DE_GAME_YSF

/* FUN_004951d0 (stdcall, retn 8): actor sid — a new one from the actor pool (0x449c80) when none has it (a full pool: EAX 0,
 * nothing) — set up as kind record 1's (its kind, state, .aso, side; 0x449d20) with sid (0: a free one from 1, 0x43ec30),
 * placed at p facing 0 (0x44a590). EAX the placement's */
uint8_t sa_new(int32_t sid, const float *p)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) {
        void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);
        a = o ? actor_new(o) : 0;
        if (!a) return 0;
    }
    int32_t id = sid;
    if (!sid) id = actor_id(1);
    const gakind *k = (const gakind *)(const void *)(*g_gobj.actor_kinds + 0x80);
    g_gscr_act_calls.init(a, id, k->state, k->kind, k->aso, k->side);
    return actor_place(a, p, 0.0f);
}

/* FUN_00495400 (stdcall, retn 0Ch; AL): the actor within r of p — the differences each a float, (dz² + dx²) + dy² against r²
 * on the x87 stack (fcompp; test ah, 5: NaN true); 0 without it */
uint8_t sa_near(int32_t sid, const float *p, float r)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return 0;
    const float dx = xf32((long double)a->pos[0] - p[0]);
    const float dy = xf32((long double)a->pos[1] - p[1]);
    const float dz = xf32((long double)a->pos[2] - p[2]);
    const long double s = (long double)dz * dz + (long double)dx * dx + (long double)dy * dy;
    const long double r2 = (long double)r * r;
    return !(r2 < s);
}

/* FUN_00495470 (stdcall, retn 10h; AL): within r of p in x, z (dz² + dx² against r², NaN true) and |dy| (a float) not above
 * h (NaN true); 0 without it */
uint8_t sa_near_cyl(int32_t sid, const float *p, float r, float h)
{
    gplayer *a = actor_by_sid(sid);
    if (!a) return 0;
    const float dx = xf32((long double)a->pos[0] - p[0]);
    const float dy = xf32((long double)a->pos[1] - p[1]);
    const float dz = xf32((long double)a->pos[2] - p[2]);
    const long double s = (long double)dz * dz + (long double)dx * dx;
    const long double r2 = (long double)r * r;
    if (r2 < s) return 0;
    const float ady = xf32(__builtin_fabsl(dy));
    if (h < ady) return 0;
    return 1;
}

#define DEG2RAD 0x1.1df46ap-6             /* .rdata 0x52c010 (double)(float)(π/180) */
#define HALF_PI 0x1.921fb6p+0             /* .rdata 0x52c0a8 (double)(float)(π/2) */

/* FUN_004912b0 (stdcall, retn 1Ch): effect id about actor sid (side 1 unless the player or a kind above 0x54; its stats
 * passed). Mode (id 239: always 2) 0: at the actor's position turned by deg about it — ang = deg·π/180 (a double, kept) +
 * yaw (a float, in deg's slot), x + cos(ang)·dist, y + height, z + sin(ang)·dist —, rotated (0, the double − (yaw + π/2), 0),
 * scale height³ … scale (s, s, s); else at the origin unrotated at scale s, then attached by mode (0x4283c0) to the actor's
 * matrix at (0, height, −dist) turned (0, deg·π/180, 0) at scale s */
void sa_effect(int32_t id, int32_t sid, float dist, float deg, float height, float scale, int32_t mode)
{
    const gscr_act_calls *C = &g_gscr_act_calls;
    const int32_t m = id == 239 ? 2 : mode;
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    const int32_t side = a->kind != 13 && (uint32_t)a->kind <= 0x54u;
    if (!m) {
        float pos[3];
        memcpy(pos, a->pos, 12);
        const long double d = (long double)deg * DEG2RAD;
        const double dd = (double)d;                                     /* fst qword */
        const float ang = xf32(d + a->yaw);                             /* in deg's slot */
        pos[1] = xf32((long double)pos[1] + height);
        pos[0] = xf32(x87_fcos(ang) * dist + pos[0]);
        pos[2] = xf32(x87_fsin(ang) * dist + pos[2]);
        const float rot[3] = { 0.0f, xf32((long double)dd - ((long double)a->yaw + HALF_PI)), 0.0f };
        const float s = xf32(scale);
        const float sc[3] = { s, s, s };
        C->fx_free(id, pos, rot, sc, 0, side, &a->stats, 0.0f, 1.0f, 0, 0, -1);
        return;
    }
    const float s = xf32(scale);
    const float sc[3] = { s, s, s };
    float pos[3], rot[3];
    memcpy(pos, s_zero3, 12);
    memcpy(rot, s_zero3, 12);
    geffect *fx = C->fx_held(id, pos, rot, sc, 0, side, &a->stats, 0.0f, 1.0f, 0, 0, -1);
    if (!fx) return;
    const float at[3] = { 0.0f, xf32(height), xf32(-(long double)dist) };
    const float turn[3] = { 0.0f, xf32((long double)deg * DEG2RAD), 0.0f };
    fx_attach(fx, a->rot, at, turn, sc, (uint8_t)m);
}

/* FUN_00443e10 (cdecl): sound effect id from actor sid — loaded first unless it is (flags bit 7; effects off or a failed
 * load: nothing); 3D (ds_flags 0x10): at the actor (0x449020, seen 1), else queued (0x4d5370; looped by flags bit 0, volume
 * 0x400). Retail also takes the cosine and sine of deg·π/180 + yaw and drops both (the arguments unread) */
void sa_se(int32_t id, int32_t sid, int32_t unused, float deg)
{
    (void)unused;
    (void)deg;
    const gs_effect *e = &(*g_gsound.effects)[id];
    if (!(e->flags & GS_FX_LOADED)) {
        if (!*g_gsound.play_effect) return;
        if (gs_effect_load(id) < 0) return;
    }
    gplayer *a = actor_by_sid(sid);
    if (!a) return;
    if (e->ds_flags & 0x10u) {
        act_se(a, id, 1);
        return;
    }
    gs_queue_play(id, (int32_t)(e->flags & GS_FX_LOOP), 0x400);
}

/* FUN_0044e9c0 (cdecl): the player's status auras for the statuses set (1, 8, 0x10, 0x20 → aura[0..3]) let go — +0x194 set
 * (the effect ends), the slot emptied */
void pl_auras_off(void)
{
    gplayer *p = *g_gactnew.player;
    if (!p) return;
    static const uint32_t bit[4] = { 1, 8, 0x10, 0x20 };
    for (int i = 0; i < 4; i++) {
        if (!(*g_gplitem.status & bit[i])) continue;
        geffect *fx = p->aura[i];
        if (!fx) continue;
        fx->check = 1;
        p->aura[i] = 0;
    }
}

/* FUN_00446d90 (cdecl): each of the three players with HP below 1 (fld1; fcomp; test ah, 41h: NaN not) reset where it spawned
 * (0x4504c0, gscr_actor.c pl_reset — its float argument the integer 1, a byte flag) and set to motion 4 (0x403b10); any:
 * the flash's target 0, the
 * exits on, the music's fade off, every live dialog let go, every live GoXx of sub 14 (the banners) its +0x164 zeroed */
void pl_revive_all(void)
{
    uint8_t any = 0;
    for (int i = 0; i < 3; i++) {
        gplayer *p = g_gactnew.player[i];
        if (!p || !(1.0f > p->stats.hp)) continue;
        any = 1;
        pl_reset(p, 1);
        chan_motion(&p->spr, 4, 0);
    }
    if (!any) return;
    g_gplitem.flash->target = 0.0f;
    *g_gplitem.no_exit = 0;
    *g_gplitem.fade_bgm = 0;
    const gpool *d = &g_gobj.pool[GP_WNDDIALOG];
    for (uint32_t i = 0; i < d->n; i++)
        if (d->live[i]) ((rdialog *)d->live[i])->dismiss = 1;
    const gpool *x = &g_gobj.pool[GP_XX];
    for (uint32_t i = 0; i < x->n; i++) {
        gobj *o = x->live[i];
        if (o && o->sub == 14) AF(int32_t, o, 0x164) = 0;      /* the banner's hold (gplitem.h gxx_banner_spec) */
    }
}

/* FUN_00449a00 (thiscall on the owner, retn 8): every live GoEmotion over the same owner sent into its fade-out (0x48d730;
 * the pool's count and list read once); a new one from its pool (0x48db50) over owner — kind, height (0x48d750). EAX it */
gemotion *emotion_new(gplayer *owner, int32_t kind, float height)
{
    const uint32_t n = g_gobj.pool[GP_EMOTION].n;
    void *const *live = g_gobj.pool[GP_EMOTION].live;
    for (uint32_t i = 0; i < n; i++) {
        gemotion *e = live[i];
        if ((const void *)e->owner == (const void *)owner) emotion_expire(e);
    }
    void *o = pool_alloc(&g_gobj.pool[GP_EMOTION], 0x1f0);
    gemotion *e = o ? emotion_ctor(o) : 0;
    if (e) emotion_set(e, (const gobj *)(const void *)owner, (uint32_t)kind, xf32(height));
    return e;
}

/* FUN_0048db50: GoEmotion's constructor — GoBase class 10, id (++0x5a1d24 & 0xFFFFFF) | 0x0A000000; its vtable; +0x160..
 * +0x1E3 zero */
gemotion *emotion_ctor(void *o)
{
    const uint32_t n = ++*g_gscr_act.emo_seq;
    gobase_init(o, 10, (n & 0xffffffu) | 0xa000000u);
    ((gobj *)o)->vt = g_gscr_act.emo_vt;
    memset((uint8_t *)o + 0x160, 0, 0x84);
    return o;
}

/* FUN_0048d730 (thiscall): its age raised to its kind's life (.rdata 0x5332c4; the difference's sign: jns) — the fade-out */
void emotion_expire(gemotion *e)
{
    const int32_t life = emotion_life[e->kind];
    if ((int32_t)(e->age - (uint32_t)life) < 0) e->age = (uint32_t)life;
}

/* FUN_0048d750 (thiscall, retn 0Ch): height (through fld / fstp), owner, kind */
void emotion_set(gemotion *e, const gobj *owner, uint32_t kind, float height)
{
    e->height = xf32(height);
    e->owner = owner;
    e->kind = kind;
}

/* FUN_0048d780 (thiscall, retn 4): GoEmotion's vtable then GoBase's (its destructor: nothing else); flags bit 0 frees the slot
 * to its pool (0x4496d0); EAX o */
gobj *emotion_delete(gobj *o, int32_t flags)
{
    o->vt = g_gscr_act.emo_vt;
    o->vt = g_fxnew.vt_base;
    if (flags & 1) pool_free(&g_gobj.pool[GP_EMOTION], o);
    return o;
}
#endif
