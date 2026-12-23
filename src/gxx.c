/* gxx.c — GoXx's per-sub updates. See gxx.h. x87: each retail `fstp dword` forced (xf32); compares as retail orders them
 * (each one's NaN case noted where it decides); the depth keys' ftol is __ftol2_sse (crt_ftol). */
#include "gxx.h"
#include "fild.h"
#ifdef DE_GAME_YSF   /* Felghana: only the two ripples and rs_rt_restore so far (the rest with the xx areas) */
#include "crandom.h"
#include "crt.h"
#include "gcast.h"
#include "gframe.h"
#include "gshadow.h"
#include "gboss2.h"
#include "gmath.h"
#include "gobj.h"
#include "pacer.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rdevice.h"
#include "rflush.h"
#include "rparticles.h"
#include "rscene.h"
#include "rtext.h"
#include "rview.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gdamage.h"
#include "gpopup.h"
#include "gsound.h"
#include "rlocus.h"
#include "gxxnew.h"
#include "ysf/effect.h"
#include "ysf/gdraw.h"
#include "ysf/gstate.h"
#include "ysf/mesh.h"
#include "ysf/plstate.h"
#include "ysf/xform.h"
#include "ysf/xx1.h"
#include <stdio.h>
#include <string.h>
gxx_refs g_gxx;
#else
#include "retail_data.h"
#include "crandom.h"
#include "crt.h"
#include "gframe.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmath.h"
#include "gobj.h"
#include "ghit.h"
#include "gplitem.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "pacer.h"
#include "pstats.h"
#include "rdevice.h"
#include "rflush.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rlocus.h"
#include "rparticles.h"
#include "rpicture.h"
#include "rscene.h"
#include "rtext.h"
#include "rview.h"
#include <string.h>

static void particle_cb(drawrec *r, uint32_t arg) { fx_particle_draw(r, (rfx_particle *)(uintptr_t)arg); }
static void banner_cb(drawrec *r, uint32_t arg) { banner_draw(r, (rbanner *)(uintptr_t)arg); }
static void spin_cb(drawrec *r, uint32_t arg) { fx_spin_draw(r, (rfx_spin *)(uintptr_t)arg); }
static void trail_cb(drawrec *r, uint32_t arg) { goxx_trail_draw(r, (goxx_trail *)(uintptr_t)arg); }
static void flare_cb(drawrec *r, uint32_t arg) { goxx_flare_draw(r, (goxx_flare *)(uintptr_t)arg); }
static void pic_cb(drawrec *r, uint32_t arg) { pic_draw(r, (const rpicture *)(uintptr_t)arg); }
static void bill_cb(drawrec *r, uint32_t arg) { fx_bill_draw(r, (rfx_bill *)(uintptr_t)arg); }
static void bill_shadow_cb(drawrec *r, uint32_t arg) { fx_bill_shadow_draw(r, (rfx_bill *)(uintptr_t)arg); }
RETAIL_STATIC(0x5677cc, const float, s_down, [3]) = { 0.0f, -50.0f, 0.0f };       /* .data 0x5677cc */
RETAIL_STATIC(0x5677d8, const float, s_probe_up, [3]) = { 0.0f, 50.0f, 0.0f };   /* .data 0x5677d8 */
static int32_t s_airborne;
#define W(x, z, calm) { x, z, calm, 0, { 0, 0 } }
RETAIL_STATIC(0x5688e8, gxx_wake, s_wakes, [82]) = {   /* .data 0x5688e8: x, z, calm */
    W(-42.0f, -0.2f, 1), W(-41.0f, 0.1f, 1), W(-40.0f, 0.4f, 1), W(-39.0f, 0.2f, 1), W(-38.0f, 0.0f, 1), W(-37.0f, 0.4f, 0),
    W(-36.0f, 1.0f, 0), W(-35.0f, 1.3f, 0), W(-34.0f, 1.8f, 0), W(-33.0f, 1.3f, 0), W(-32.0f, 1.1f, 0), W(-31.0f, 1.3f, 0),
    W(-30.0f, 0.1f, 0), W(-34.0f, -8.3f, 1), W(-34.0f, -7.3f, 1), W(-34.0f, -6.3f, 1), W(-34.0f, -5.3f, 1),
    W(-33.0f, -10.0f, 1), W(-32.0f, -9.2f, 1), W(-31.0f, -9.5f, 1), W(-30.0f, -9.8f, 1), W(-29.0f, -10.0f, 1),
    W(-28.0f, -10.3f, 1), W(-27.0f, -10.1f, 1), W(-26.0f, -10.0f, 1), W(-25.0f, -9.3f, 1), W(-24.0f, -8.4f, 0),
    W(-23.0f, -7.0f, 0), W(-22.0f, -6.4f, 0), W(-21.0f, -6.2f, 0), W(-20.0f, -6.0f, 0), W(-19.0f, -6.0f, 0),
    W(-18.0f, -6.0f, 0), W(-17.0f, -6.2f, 0), W(-16.0f, -6.5f, 0), W(-15.0f, -7.2f, 0), W(-14.0f, -7.8f, 0),
    W(-13.0f, -7.8f, 0), W(-12.0f, -7.7f, 0), W(-11.0f, -7.2f, 0), W(-10.0f, -6.6f, 0), W(-9.0f, -6.3f, 0),
    W(-8.0f, -6.2f, 0), W(-7.0f, -6.0f, 0), W(-6.0f, -5.8f, 0), W(-5.0f, -5.1f, 0), W(-4.0f, -4.7f, 0), W(-3.0f, -4.4f, 0),
    W(-2.0f, -4.7f, 0), W(-1.0f, -5.2f, 0), W(-0.0f, -5.6f, 0), W(1.0f, -5.9f, 0), W(2.0f, -6.1f, 0), W(3.0f, -6.3f, 0),
    W(4.0f, -6.7f, 0), W(5.0f, -7.2f, 0), W(6.0f, -7.7f, 0), W(7.0f, -8.0f, 0), W(8.0f, -8.2f, 0), W(9.0f, -8.0f, 0),
    W(10.0f, -7.8f, 0), W(11.0f, -7.1f, 0), W(12.0f, -6.7f, 0), W(13.0f, -6.3f, 0), W(14.0f, -6.1f, 0), W(15.0f, -5.9f, 0),
    W(16.0f, -5.7f, 0), W(17.0f, -5.2f, 0), W(18.0f, -4.6f, 0), W(19.0f, -4.3f, 0), W(20.0f, -4.5f, 0), W(21.0f, -5.0f, 0),
    W(22.0f, -6.4f, 1), W(23.0f, -7.2f, 1), W(23.8f, -8.3f, 1), W(23.9f, -9.5f, 1), W(24.0f, -10.2f, 1), W(25.0f, -11.3f, 1),
    W(26.0f, -12.0f, 1), W(27.0f, -12.1f, 1), W(28.0f, -12.2f, 1), W(29.0f, -13.3f, 1)
};
#undef W
static uint8_t s_paused, s_whole, s_follow, s_prints_all;
static uint32_t s_print_rgb;
static gplayer *s_players[3];
static uint32_t s_live[33];
static int32_t s_busy_a, s_busy_b, s_in_idx;
static ginput s_in_slots[2];
static int32_t s_inside;
static uint32_t s_fx_guard;
static float s_fx_at[3];
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f }, s_zero3[3];
gxx_refs g_gxx = { &s_paused, &s_whole, &s_follow, s_players, &s_prints_all, &s_print_rgb,
                   particle_cb, banner_cb, spin_cb, &s_inside, &s_fx_guard, s_fx_at, s_ones3, s_zero3,
                   s_live, trail_cb, flare_cb, pic_cb, &s_busy_a, &s_busy_b, &s_in_idx, s_in_slots,
                   s_down, s_probe_up, &s_airborne, s_wakes, bill_cb, bill_shadow_cb };
static void *fx_spawn_v(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats,
                        float d, float e, int32_t f, int32_t g, int32_t h)   /* fx_spawn for the pointers' non-const stats */
{ return fx_spawn(id, at, v, scale, b, c, stats, d, e, f, g, h); }
static void fx_attach_v(void *fx, const void *m, const float *at, const float *a, const float *b,
                        int32_t k)   /* fx_attach for the pointer's untyped effect and int flag (AL unread) */
{ fx_attach(fx, m, at, a, b, (uint8_t)k); }
/* PORT-DEBT(xx1-calls, stub, 0x4c03c0): sub 1's Steam / Galaxy stats (0x4c03c0) are not ported — the port's own build keeps
 * none */
static void no_v(void) {}
/* PORT-DEBT(xx26-calls, stub, 0x4ba010): the mirror's reflection draw (0x4ba010) is not ported — the port's own build clears
 * the mirror's target and draws nothing into it */
static void no_mirror(gxx_mirror *t, gxx_model *m, const float *at, float s, int32_t a, const void *b) {}
gxx_calls g_gxx_calls = { hit_test, hit_test, gs_play, fx_spawn_v, status_cure, hp_add, hp_hud, ps_update, gs_play, fx_spawn_v,
                          fx_attach_v, xx_sparkle, xx_drip, xx_sparkle, item_use, no_v, fx_spawn_v, no_v, no_v, no_mirror, shadow_decal,
                          shadow_blob };

#endif
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }

static void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }

/* the type-0 record's depth key: 10000 × the squared distance to the eye, each axis through ftol (and `half`: ×2, /2
 * toward zero; `even`: /2·2 toward zero) — 32-bit products, wrapping */
enum { DK_PLAIN, DK_HALF, DK_EVEN };
static int32_t depth_key(const float *pos, int how)
{
    const float dx = xf32((long double)g_view->eye[0] - pos[0]);
    const float dy = xf32((long double)g_view->eye[1] - pos[1]);
    const float dz = xf32((long double)g_view->eye[2] - pos[2]);
    int32_t ix, iy, iz;
    if (how == DK_HALF) {                                               /* fmul qword .rdata 0x52e900 (2.0) */
        ix = crt_ftol((long double)dx * 2.0) / 2;
        iy = crt_ftol((long double)dy * 2.0) / 2;
        iz = crt_ftol((long double)dz * 2.0) / 2;
    } else {
        ix = crt_ftol(dx), iy = crt_ftol(dy), iz = crt_ftol(dz);
        if (how == DK_EVEN) ix = ix / 2 * 2, iy = iy / 2 * 2, iz = iz / 2 * 2;
    }
    const uint32_t x = (uint32_t)ix, y = (uint32_t)iy, z = (uint32_t)iz;
    return (int32_t)((z * z + y * y + x * x) * 10000u);
}

/* subs 0 and 19's motion: pos += vel × step (each product a float), then on a whole sub-step with a drag, vel × (1 − drag)
 * (fcomp of 0 with the drag, `test ah, 44h; jnp`: NaN drags) */
static void drift_move(gxx *o, float drag)
{
    const float step = g_pacer_cfg->step;
    const float vx = xf32((long double)o->vel[0] * step);
    const float vy = xf32((long double)o->vel[1] * step);
    const float vz = xf32((long double)step * o->vel[2]);
    o->pos[0] = xf32((long double)o->pos[0] + vx);
    o->pos[1] = xf32((long double)o->pos[1] + vy);
    o->pos[2] = xf32((long double)o->pos[2] + vz);
    if (!(0.0f == drag) && *g_gxx.whole) {
        const float k = xf32(1.0L - drag);
        o->vel[0] = xf32((long double)k * o->vel[0]);
        o->vel[1] = xf32((long double)o->vel[1] * k);
        o->vel[2] = xf32((long double)k * o->vel[2]);
    }
}

/* FUN_004a7bf0 / YSF_004e2b80 (sub 0): a delay counts down on whole unfrozen sub-steps; then unfrozen it ages by the step — dead once
 * end ≤ t (NaN: alive) — and drifts; drawing, its record on its layer (the texture's key, the halved depth key) */
void xx_drift_update(gxx *o)
{
    gxx_drift *d = &o->u.drift;
    if (d->delay) {
        if (!*g_gxx.paused && *g_gxx.whole) d->delay--;
        return;
    }
    if (!*g_gxx.paused) {
        const float t = xf32((long double)g_pacer_cfg->step + d->t);
        d->t = t;
        if (d->end <= t) { xx_dies(o); return; }
        drift_move(o, d->drag);
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(d->layer, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)d->key;
    r->h.key1 = depth_key(o->pos, DK_HALF);
    r->fn = g_gxx.cb_particle;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004a7250 / YSF_004edb80 (sub 19): sub 0 at other offsets, on layer 11 with the plain depth key */
void xx_puff_update(gxx *o)
{
    gxx_puff *d = &o->u.puff;
    if (d->delay) {
        if (!*g_gxx.paused && *g_gxx.whole) d->delay--;
        return;
    }
    if (!*g_gxx.paused) {
        const float t = xf32((long double)g_pacer_cfg->step + d->t);
        d->t = t;
        if (d->end <= t) { xx_dies(o); return; }
        drift_move(o, d->drag);
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)d->key;
    r->h.key1 = depth_key(o->pos, DK_PLAIN);
    r->fn = g_gxx.cb_particle;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* sub 4's hit test on one player (0x4a3363..0x4a340e): while 50 before its end (end − 50 > t: ordered), within 0.05 of its
 * height (|Δy| < 0.05, a float) and within the radius (xz; r² ≥ dx² + dz², NaN: none) */
static void floor_hit(gxx *o, gplayer *p)
{
    gxx_floor *f = &o->u.floor;
    const float dy = xf32((long double)p->ground_y - o->pos[1]);
    if (!((long double)f->end - 50.0 > f->t)) return;
    const float ady = xf32(__builtin_fabsl(dy));
#ifdef DE_GAME_YSF
    if (!p->on_ground) return;
#endif
    if (!(ady < 0x1.99999ap-5)) return;                                 /* .rdata 0x52fea0: (double)0.05f */
    const float dx = xf32((long double)p->pos[0] - o->pos[0]);
    const float dz = xf32((long double)p->pos[2] - o->pos[2]);
    const float r = xf32((long double)f->radius * 0x1.19999ap-2);        /* .rdata 0x534aa8: (double)0.275f */
    if (!((long double)r * r >= (long double)dz * dz + (long double)dx * dx)) return;
    if (f->white) {
        *g_gxx.prints_all = 55;
        *g_gxx.print_rgb = 0xffffffu;
    } else {
        *g_gxx.print_rgb = f->rgb;
        p->prints = 45;
    }
}

/* FUN_004a32a0 / YSF_004e9940 (sub 4): a delay counts down on whole unfrozen sub-steps; then unfrozen it ages by the step — dead once
 * end ≤ t unless kept — and, hitting, on a whole sub-step each player standing on it is marked (white: every actor leaves
 * white footprints for 55 frames; else the footprints take its colour and the player leaves 45 of them); drawing, its triangles go to the scene's list (as many as the
 * list has room for: dead at none), each vertex's alpha its weight × the alpha (faded in over the first 6, out over the last
 * 50 unless kept) as (1 + a)'s float bits << 9 (255 at a = 1) */
void xx_floor_update(gxx *o)
{
    gxx_floor *f = &o->u.floor;
    if (f->delay) {
        if (!*g_gxx.paused && *g_gxx.whole) f->delay--;
        return;
    }
    if (!*g_gxx.paused) {
        const float t = xf32((long double)g_pacer_cfg->step + f->t);
        f->t = t;
        if (f->end <= t && !f->keep) { xx_dies(o); return; }           /* fcompp end, t: jp (NaN: alive) */
        if (f->hits && *g_gxx.whole)
#ifdef DE_GAME_YSF
            for (int k = 0; k < 1; k++)
#else
            for (int k = 0; k < 3; k++)
#endif
                if (g_gxx.players[k]) floor_hit(o, g_gxx.players[k]);
    }
    if (!*g_gxx.follow) return;
    rtrilist *L = &g_rquads->lists[f->list];
    const uint32_t used = L->count, room = L->cap - used;
    const uint32_t n = room < f->ntri ? room : f->ntri;
    if (!n) { xx_dies(o); return; }
    void *dst = NULL;                                                   /* (used + n ≤ room always: never NULL) */
    if (used + n <= L->cap) {
        dst = (uint8_t *)L->verts + used * 72u;
        L->count = used + n;
    }
    float a = f->alpha;
    if (6.0f > f->t) a = xf32((long double)f->t / 6.0 * a);           /* fcomp 6.0f, t: jnz (NaN: none) */
    if (!f->keep && (long double)f->end - 50.0 < f->t)                  /* fcompp end − 50, t: jp (NaN: none) */
        a = xf32(((long double)f->end - f->t) / 50.0 * a);
    const uint32_t nv = 3 * n;
    uint8_t *v = (uint8_t *)f->verts;
    for (uint32_t i = 0; i < nv; i++) {
        const float w = xf32((long double)f->weight[i] * a);
        const uint32_t b = fbits(xf32((long double)w + 1.0L));
        *(uint32_t *)(v + 24u * i + 12u) = ((b << 9 | (uint32_t)-(int32_t)(b >> 30)) & 0xff000000u) | f->rgb;
    }
    memcpy(dst, f->verts, 72u * n);
}

/* FUN_004b7d00 / YSF_00500cd0 (sub 14): on whole unfrozen sub-steps its count goes down (held at 45 while hold; dead at 0); drawing, its
 * record on layer 13 (key 0x06800000, 0) */
void xx_banner_update(gxx *o)
{
    gxx_banner *b = &o->u.banner;
    if (!*g_gxx.paused && *g_gxx.whole) {
        const uint32_t c = b->frames;
        if (!c) { xx_dies(o); return; }
        if (!b->hold || c > 45) b->frames = c - 1;
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x06800000;
    r->h.key1 = 0;
    r->fn = g_gxx.cb_banner;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004b7d80 / YSF_005012f0 (sub 15): on whole unfrozen sub-steps its count goes down (dead at 0) — over the first 20 the hit sphere's
 * radius grows from scale to 1.75 (diameter 2r), its centre 1.5 below it, the players hit-tested —; unfrozen it moves
 * (pos += vel × step, at least 2.5 high) and spins; drawing and within the depth range (0x4c5720), its record on layer 11
 * (a first or seventh boss: the texture from the boss's table by the count; the even depth key) */
void xx_spin_update(gxx *o)
{
    gxx_spin *s = &o->u.spin;
    if (!*g_gxx.paused) {
        if (*g_gxx.whole) {
            const uint32_t c = s->frames;
            if (!c) { xx_dies(o); return; }
            s->frames = c - 1;
            if (c - 1 > 50) {
                const float base = s->scale;
#ifdef DE_GAME_YSF
                const float k = xf32(fild_u32(85u - (c - 1)) * 0x1.99999ap-5);
                const float r = xf32((long double)k * (1.4f - (long double)base) + base);
                o->hit_r = r;
                o->hit_d = xf32((long double)r * 0.5);
#else
                const uint32_t m = 70u - (c - 1);
                const float k = xf32(fild_u32(m) * 0x1.99999ap-5);   /* fild (+2^32 below 0); .rdata 0x52fea0 */
                const float r = xf32((long double)k * (1.75L - base) + base);   /* .rdata 0x531458 1.75 */
                o->hit_r = r;
                o->hit_d = xf32((long double)r + r);
#endif
            }
            memcpy(o->hit_at, o->pos, 12);
#ifdef DE_GAME_YSF
            o->hit_at[1] = xf32((long double)o->hit_at[1] - 0.75);
            hit_test(1, o, NULL, 0.0f);
#else
            o->hit_at[1] = xf32((long double)o->hit_at[1] - 1.5);       /* .rdata 0x52fde8 */
            g_gxx_calls.hit_spin(1, o, NULL, 0.0f);
#endif
        }
        const float step = g_pacer_cfg->step;
        o->pos[0] = xf32((long double)o->vel[0] * step + o->pos[0]);
        o->pos[1] = xf32((long double)o->vel[1] * step + o->pos[1]);
        o->pos[2] = xf32((long double)o->vel[2] * step + o->pos[2]);
        if (2.5f > o->pos[1]) o->pos[1] = 2.5f;                         /* fcom 2.5f, y: jnz (NaN: kept) */
        const float da = xf32((long double)s->spin * step);
        s->angle = xf32((long double)da + s->angle);
    }
#ifdef DE_GAME_YSF
    if (!*g_gxx.follow || !xf_in_depth(o->pos)) return;
#else
    if (!*g_gxx.follow || !rv_depth_in(o->pos)) return;
#endif
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
#ifdef DE_GAME_YSF
    const uint8_t *b7 = g_gobj.pool[GP_BOSS7].live[0];
    s->tex = 0;
    if (b7) s->tex = ((const uint32_t *)b7)[586u - 15u * s->frames / 85u];
#else
    const uint8_t *b1 = g_gobj.pool[GP_BOSS1].live[0], *b7 = g_gobj.pool[GP_BOSS7].live[0];
    if (b1) s->tex = ((const uint32_t *)b1)[267u - 15u * s->frames / 70u];
    if (b7) s->tex = ((const uint32_t *)b7)[507u - 15u * s->frames / 70u];
#endif
    r->h.key0 = (int32_t)s->tex;
    r->h.key1 = depth_key(o->pos, DK_EVEN);
    r->fn = g_gxx.cb_spin;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004b73d0 / YSF_005018d0 (sub 16): on whole unfrozen sub-steps its counts go down (0x448da0); kind 1 attacks — its first time the
 * attack's start (0x44c3c0), then the hit test runs twice more each sub-step… (its count set to 2), the players tested —,
 * else the count is 0. No record. */
void xx_attack_update(gxx *o)
{
    if (*g_gxx.paused || !*g_gxx.whole) return;
    obj_dec_counts(o);
    if (o->u.attack.kind != 1) { o->hit_left = 0; return; }
    if (!o->hit_left) hit_start(o, 1, 2, 30, 0.0f, 1.0f, o->fa8, o->u.attack.arg, 2, 0, -1);
    o->hit_left = 2;
#ifdef DE_GAME_YSF
    hit_test(1, o, NULL, 0.0f);
#else
    g_gxx_calls.hit_attack(1, o, NULL, 0.0f);
#endif
}

/* FUN_004a3eb0 / YSF_004edfa0 (sub 20): on whole sub-steps (frozen or not) its count goes up — reaching end[0] the second phase, end[1]
 * back to the start when looping, else dead —; drawing, the light's colour, terms a and b at s = (n − start) / dur of the
 * phase (unsigned) from key k to k + 1 (0x436240) */
void xx_light_update(gxx *o)
{
    gxx_light *l = &o->u.light;
    if (*g_gxx.whole) {
#ifdef DE_GAME_YSF
        if (l->follow) memcpy(o->pos, g_gxx.players[0]->pos, 12);
#endif
        const uint32_t n = ++l->n;
        if (n >= l->end[0]) {
            l->phase = 1;
            if (n >= l->end[1]) {
                if (!l->loop) { xx_dies(o); return; }
                l->n = 0;
                l->phase = 0;
            }
        }
    }
    if (!*g_gxx.follow) return;
    const uint32_t k = l->phase;
    const float s = xf32(fild_u32(l->n - l->start[k]) / fild_u32(l->dur[k]));   /* fild (+2^32 below 0) each */
    const float *a = l->color[k], *b = l->color[k + 1];
    float c[4];
    c[0] = xf32((long double)a[0] + ((long double)b[0] - a[0]) * s);
    c[1] = xf32(((long double)b[1] - a[1]) * s + a[1]);
    c[2] = xf32(((long double)b[2] - a[2]) * s + a[2]);
    c[3] = 0.0f;
    const float tb = xf32(((long double)l->b[k + 1] - l->b[k]) * s + l->b[k]);
    const float ta = xf32((long double)s * ((long double)l->a[k + 1] - l->a[k]) + l->a[k]);
    rs_light_set((int32_t)l->light, o->pos, c, ta, tb);
}

#ifndef DE_GAME_YSF
/* FUN_004a19d0 (sub 18: a healing spring; a C++ EH frame for its function-static, a /GS cookie): on whole unfrozen
 * sub-steps, cooling down (+0x160) it counts down; else with the player within 1.4 of it in xz (dx² + dz² < (double)1.96f,
 * NaN: out — out, the inside flag 0x579ce8 cleared) and |dy + 1| < 0.5 (a float): entering, the flag set and sound 18; the
 * effect's static point (0, −1, 0) set once; a cool-down of 15; effect 0xBF at it; the player alive (hp ≥ 1, ordered):
 * 0x44e990(2), and if 0x46c7a0 heals (999): 0x46c760, the stats dirty | 0x75 recomputed (ps_update), sound 88, effect 100
 * fixed to the player (0x4283c0); then the partners alive (hp ≥ 1) back to their max HP */
void xx_spring_update(gxx *o)
{
    const gxx_refs *g = &g_gxx;
    const gxx_calls *c = &g_gxx_calls;
    if (*g->paused || !*g->whole) return;
    if (o->u.spring.cool) { o->u.spring.cool--; return; }
    gplayer *p = g->players[0];
    if (!p) return;
    const float dx = xf32((long double)o->pos[0] - p->pos[0]);
    const float dy = xf32((long double)o->pos[1] - p->pos[1]);
    const float dz = xf32((long double)o->pos[2] - p->pos[2]);
    if (!((long double)dz * dz + (long double)dx * dx < 0x1.f5c29p+0)) {   /* .rdata 0x534a50 (double)1.96f */
        *g->inside = 0;
        return;
    }
    const float ady = xf32(__builtin_fabsl(xf32((long double)dy + 1.0)));
    if (!(ady < 0.5f)) return;                                          /* .rdata 0x52c64c */
    if (!*g->inside) {
        *g->inside = 1;
        c->se_enter(18, 0x400);
    }
    if (!(*g->fx_guard & 1)) {
        *g->fx_guard |= 1;
        g->fx_at[0] = 0.0f;
        g->fx_at[1] = -1.0f;                                            /* .rdata 0x52f828 */
        g->fx_at[2] = 0.0f;
    }
    o->u.spring.cool = 15;
    float ones[3], zeros[3];
    memcpy(ones, g->ones3, 12);                                         /* .rdata 0x537380 */
    memcpy(zeros, g->zero3, 12);                                        /* .rdata 0x537390 */
    c->effect_spring(0xbf, o->pos, zeros, ones, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    if (g_ps->stats.hp >= 1.0f) {                                       /* fld1; fcomp hp: test ah 41h, jp (NaN: none) */
        c->u44e990(2);
        if (c->heal(999.0f)) {                                          /* .rdata 0x52fbec */
            c->u46c760();
            g_ps->dirty |= 0x75u;
            c->stats_update();                                          /* ps_update (pstats.c) */
            c->se_heal(88, 0x400);
            float ones2[3], zeros2[3];
            memcpy(ones2, g->ones3, 12);
            memcpy(zeros2, g->zero3, 12);
            void *fx = c->effect_heal(100, g->fx_at, zeros2, ones2, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
            if (fx) {
                float ones3[3], zeros3[3];
                memcpy(ones3, g->ones3, 12);
                memcpy(zeros3, g->zero3, 12);
                c->fix_to(fx, (uint8_t *)p + 0x20, g->fx_at, zeros3, ones3, 2);
            }
        }
    }
    for (int k = 1; k < 3; k++) {
        gplayer *q = g->players[k];
        if (q && q->stats.hp >= 1.0f) q->stats.hp = q->stats.max_hp;   /* fld; fstp: the float's bits through x87 */
    }
}

#endif
/* subs 3 and 5's motion: pos += vel × step (each product a float) */
static void vel_move(gxx *o)
{
    const float step = g_pacer_cfg->step;
    const float mx = xf32((long double)o->vel[0] * step);
    const float my = xf32((long double)o->vel[1] * step);
    const float mz = xf32((long double)step * o->vel[2]);
    o->pos[0] = xf32((long double)mx + o->pos[0]);
    o->pos[1] = xf32((long double)my + o->pos[1]);
    o->pos[2] = xf32((long double)o->pos[2] + mz);
}

/* sub 3's bounce (0x4a9b8e..0x4a9cdc), the ray hit with a record: moving into the face (v · n < 0, a float; NaN: none) it
 * is put 0.995 of the way from hist[0] to the hit, v −= 2 (v · n) n (each term a float), then x, z × 0.8 (on a floor:
 * n.y ≥ 0.5, × b) and y × b, b = 0.55 + 0.2 × random_f */
static void trail_bounce(gxx *o, const gray *ray)
{
    const float *a = o->u.trail.hist[0];
    const long double n0 = ray->n[0], n1 = ray->n[1], n2 = ray->n[2];
    const float dot = xf32((long double)o->vel[1] * n1 + n0 * o->vel[0] + (long double)o->vel[2] * n2);
    if (!(dot < 0.0f)) return;                                          /* fcom 0: test ah, 5; jp */
    const long double K = 0x1.fd70a4p-1;                                /* .rdata 0x532470 (double)0.995f */
    o->pos[0] = xf32(((long double)ray->hit[0] - a[0]) * K + a[0]);
    o->pos[1] = xf32(((long double)ray->hit[1] - a[1]) * K + a[1]);
    o->pos[2] = xf32(((long double)ray->hit[2] - a[2]) * K + a[2]);
    const float k = xf32((long double)dot * -2.0);                      /* .rdata 0x531488 */
    const float e0 = xf32(n0 * k), e1 = xf32(n1 * k), e2 = xf32(n2 * k);
    o->vel[0] = xf32((long double)o->vel[0] + e0);
    o->vel[1] = xf32((long double)e1 + o->vel[1]);
    o->vel[2] = xf32((long double)o->vel[2] + e2);
    const float q = xf32((long double)random_f() * 0x1.99999ap-3);      /* .rdata 0x52feb8 (double)0.2f */
    const float b = xf32((long double)q + 0x1.19999ap-1);               /* .rdata 0x531530 (double)0.55f */
    float m = 0.8f;                                                     /* .rdata 0x52fe70 */
    if (ray->n[1] >= 0.5f) m = b;                                       /* fcomp 0.5f, n.y: test ah, 41h; jp (NaN: 0.8) */
    o->vel[0] = xf32((long double)o->vel[0] * m);
    o->vel[2] = xf32((long double)m * o->vel[2]);
    o->vel[1] = xf32((long double)b * o->vel[1]);
}

/* FUN_004a9a20 / YSF_004e80c0 (sub 3): a delay counts down on whole unfrozen sub-steps; then unfrozen it ages by the step — dead once
 * end ≤ t (NaN: alive) —, on a whole sub-step (unless skipped: more than 12 live sub-3 objects skip 1, more than 20 skip 2)
 * a ray from hist[0] to it (0x429160, cast 0x437bd0) bounces it off what it hits and hist[0] takes its position, the
 * history shifts (hist[1] its position); it moves and falls (vy −= 0.0075 × the step); drawing, its record on layer 11
 * (the texture's key, the halved depth key) */
void xx_trail_update(gxx *o)
{
    gxx_trail *t = &o->u.trail;
    if (t->delay) {
        if (!*g_gxx.paused && *g_gxx.whole) t->delay--;
        return;
    }
    if (!*g_gxx.paused) {
        const float age = xf32((long double)g_pacer_cfg->step + t->t);
        t->t = age;
        if (t->end <= age) { xx_dies(o); return; }                     /* fcompp end, t: test ah, 41h; jp */
        if (*g_gxx.whole) {
            if (t->skip) {
                t->skip--;
            } else {
                const uint32_t n = g_gxx.live[o->sub];
                if (n > 12) {
                    t->skip = 1;
                    if (n > 20) t->skip = 2;
                }
                float *a = t->hist[0];
                float dir[3];                                           /* var_D0 */
                dir[0] = xf32((long double)o->pos[0] - a[0]);
                dir[1] = xf32((long double)o->pos[1] - a[1]);
                dir[2] = xf32((long double)o->pos[2] - a[2]);
                gray ray;                                               /* var_C4 */
                ray_init(&ray, a, dir);
                if (ray_cast_c(&ray) && ray.rec) trail_bounce(o, &ray);
                memcpy(a, o->pos, 12);
            }
            memmove(t->hist[2], t->hist[1], 9 * 12);                    /* dword moves, the oldest first */
            memcpy(t->hist[1], o->pos, 12);
        }
        vel_move(o);
        const float g = xf32((long double)g_pacer_cfg->step * 0x1.eb851ep-8);   /* .rdata 0x534c78 (double)0.0075f */
        o->vel[1] = xf32((long double)o->vel[1] - g);
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)t->tex;
    r->h.key1 = depth_key(o->pos, DK_HALF);
    r->fn = g_gxx.cb_trail;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004aaf70 / YSF_004ea670 (sub 5): unfrozen — it copies the followed object's position (dropping it once dead); on a whole sub-step its
 * count goes up (dead at frames), the peak ± 0.05 over the first / last 20, and with the test each 4th the eye → follow_pos
 * ray (0x429160 from the eye itself, cast 0x437bd0) sets occluded; over the first 20 the peak + 0.05 × the step (to 1); the
 * intensity ± 0.075 × the step (up on screen and not occluded) within [0, peak]; it moves —; drawing, its record on layer
 * 11 (key image texture 37, 0) */
void xx_flare_update(gxx *o)
{
    gxx_flare *f = &o->u.flare;
    if (!*g_gxx.paused) {
        gobj *e = f->follow;
        if (e) {
            if (e->state & 2) f->follow = NULL;
            else memcpy(f->follow_pos, e->pos, 12);
        }
        if (*g_gxx.whole) {
            const uint32_t n = ++f->frame;
            if (n >= f->frames) { xx_dies(o); return; }
            if (n <= 20) f->peak = xf32(0x1.99999ap-5 + (long double)f->peak);          /* .rdata 0x52fea0 (double)0.05f */
            else if (n >= f->frames - 20u) f->peak = xf32((long double)f->peak - 0x1.99999ap-5);
            if (f->test_occlusion && !(n & 3)) {
                f->occluded = 0;
                float dir[3];                                           /* var_D0 */
                dir[0] = xf32((long double)f->follow_pos[0] - g_view->eye[0]);
                dir[1] = xf32((long double)f->follow_pos[1] - g_view->eye[1]);
                dir[2] = xf32((long double)f->follow_pos[2] - g_view->eye[2]);
                gray ray;                                               /* var_C4 */
                ray_init(&ray, g_view->eye, dir);
                if (ray_cast_c(&ray)) f->occluded = 1;
            }
        }
        if (f->frame <= 20) {
            const float d = xf32((long double)g_pacer_cfg->step * 0x1.99999ap-5);
            const float p = xf32((long double)d + f->peak);
            f->peak = p;
            if (1.0f < p) f->peak = 1.0f;                               /* fcom 1, p: test ah, 5; jp (NaN: kept) */
        }
        const long double s = 0x1.333334p-4;                            /* .rdata 0x530f78 (double)0.075f */
        if (f->onscreen && !f->occluded) {
            const float d = xf32((long double)g_pacer_cfg->step * s);
            f->intensity = xf32((long double)d + f->intensity);
        } else {
            const float d = xf32((long double)g_pacer_cfg->step * s);
            f->intensity = xf32((long double)f->intensity - d);
        }
        if (f->peak < f->intensity) f->intensity = f->peak;            /* fcompp peak, i: test ah, 5; jp (NaN: next) */
        else if (0.0f > f->intensity) f->intensity = 0.0f;              /* fcom 0, i: test ah, 41h; jnz (NaN: kept) */
        vel_move(o);
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)(uintptr_t)g_imgtex[IMGTEX_FLARE];                       /* .data 0x5780f4 (rgoxx.c IMGTEX_FLARE) */
    r->h.key1 = 0;
    r->fn = g_gxx.cb_flare;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004ab220 / YSF_004eb920 (sub 8): the draw flag read first; unfrozen — with a rate (NaN too) it moves: at s ≥ 1 (x, y) = to and the
 * rate, s are 0, else (x, y) from → to by s (eased unless linear: ease01) and s += rate × step —; then it fades in (alpha
 * + fade_speed × 0.02 × step, to 1) or out (dead at alpha ≤ 0: no record); drawing, its record on layer 13 (key the
 * order's low 24 bits + 0x0A000000, 0) */
void xx_pic_update(gxx *o)
{
    gxx_pic *p = &o->u.pic;
    const uint8_t follow = *g_gxx.follow;                               /* bl */
    if (!*g_gxx.paused) {
        if (!(0.0f == p->rate)) {                                       /* fcom 0, rate: test ah, 44h; jnp */
            if (p->s >= 1.0f) {                                         /* fcom 1, s: test ah, 41h; jp (NaN: moves on) */
                p->rate = 0.0f;
                p->s = 0.0f;
                memcpy(&p->x, &p->to[0], 4);
                memcpy(&p->y, &p->to[1], 4);
            } else {
                float v = p->s;                                         /* var_8 */
                if (!p->linear) v = xf32(ease01(v));
                const float a = p->from[0];                             /* var_4 */
                p->x = xf32((long double)a + ((long double)p->to[0] - a) * v);
                const float b = p->from[1];
                p->y = xf32((long double)b + (long double)v * ((long double)p->to[1] - b));
                const float d = xf32((long double)p->rate * g_pacer_cfg->step);
                p->s = xf32((long double)d + p->s);
            }
        }
        const float d0 = xf32((long double)p->fade_speed * 0x1.47ae14p-6);   /* .rdata 0x52ff80 (double)0.02f */
        const float d = xf32((long double)d0 * g_pacer_cfg->step);
        if (!p->fade_out) {
            const float a = xf32((long double)d + p->alpha);
            p->alpha = a;
            if (a >= 1.0f) p->alpha = 1.0f;                             /* fcomp a, 1: test ah, 1; jnz (NaN: kept) */
        } else {
            const float a = xf32((long double)p->alpha - d);
            p->alpha = a;
            if (a <= 0.0f) { xx_dies(o); return; }                     /* fcompp a, 0: test ah, 41h; jp (NaN: alive) */
        }
    }
    if (!follow) return;
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)((p->order & 0xffffffu) + 0x0a000000u);
    r->h.key1 = 0;
    r->fn = g_gxx.cb_pic;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004a4100 / YSF_004eea00 (sub 22): unfrozen, with a player 0 — busy (0x5a1d38 + 0x5a1d3c): it lets go (flags16c bit 18 off, +0x925
 * set, k 0); else d = |0x4e5b90(the stick's angle, angle)|; off (k = 0: NaN is on), a player on the foot (|Δy| < 0.2 of its
 * ground height, Δx² + Δz² < 0.0625) holding the stick within π/4 starts it (k 0.01, bit 18 on, +0x925 clear); on (bit 18
 * on, +0x925 clear), the stick held moves k (within π/4 up to 1, else down: at ≤ 0.1 off, bits 18 and 12 off), and while k
 * is non-zero the player is placed: from (pos − (0, h)) eased onto a by 10k below 0.1 (h = +0x4d8 + +0x408), then a → b by
 * k; ground_y that height, pos.y it + h, flags16c bit 12, on the ground, the bounce clear, yaw and heading, velocity 0 */
void xx_climb_update(gxx *o)
{
    gxx_climb *c = &o->u.climb;
    if (*g_gxx.paused) return;
    gplayer *p = g_gxx.players[0];
    if (!p) return;
    if ((uint32_t)*g_gxx.busy_a + (uint32_t)*g_gxx.busy_b) {
        p->flags16c &= ~0x40000u;
        p->spr.can_jump = 1;                                           /* +0x925 */
        c->k = 0.0f;
        return;
    }
    const ginput *in = &g_gxx.in_slots[*g_gxx.in_idx];
    const float da = xf32(__builtin_fabsl(ang_delta(in->angle, c->angle)));   /* var_20 */
    const double quarter = 0x1.921fb6p-1;                               /* .rdata 0x52fda8 (double)(float)π/4 */
    if (0.0f == c->k) {                                                 /* fcom 0, k: test ah, 44h; jp */
        const float dx = xf32((long double)c->at[0] - p->pos[0]);
        const float dz = xf32((long double)c->at[2] - p->pos[2]);
        const float dy = xf32((long double)c->at[1] - p->ground_y);
        const float ady = xf32(__builtin_fabsl(dy));
        if (!(ady < 0x1.99999ap-3)) return;                             /* .rdata 0x52feb8 (double)0.2f: test ah, 5; jp */
        if (!((long double)dz * dz + (long double)dx * dx < 0.0625)) return;   /* .rdata 0x52fed0 */
        if (!in->dir) return;
        if (!(da <= quarter)) return;                                   /* test ah, 41h; jp (NaN: none) */
        c->k = 0.01f;                                                   /* .rdata 0x52fe50 */
        p->flags16c |= 0x40000u;
        p->spr.can_jump = 0;
        return;
    }
    p->flags16c |= 0x40000u;
    p->spr.can_jump = 0;
    const double tenth = 0x1.99999ap-4;                                 /* .rdata 0x52fde0 (double)0.1f */
    if (in->dir) {
        const float d = xf32((long double)c->rate * g_pacer_cfg->step);
        if (da <= quarter) {                                            /* test ah, 41h; jp (NaN: back) */
            const float nk = xf32((long double)d + c->k);
            c->k = nk;
            if (nk >= 1.0f) c->k = 1.0f;                                 /* fcom 1, k: test ah, 41h; jp (NaN: kept) */
        } else {
            const float nk = xf32((long double)c->k - d);
            c->k = nk;
            if (nk <= tenth) {                                           /* fcomp k, 0.1: test ah, 41h; jp (NaN: kept) */
                c->k = 0.0f;
                p->flags16c &= 0xfffbefffu;
            }
        }
    }
    if (0.0f == c->k) return;                                           /* fcomp 0, k: test ah, 44h; jnp (NaN: on) */
    const float h = xf32((long double)p->unk_4d8 + p->unk_408);         /* var_1C */
    float q[3];                                                         /* var_18 */
    if (c->k < tenth) {                                                 /* fcompp k, 0.1: test ah, 5; jp (NaN: a) */
        const float x0 = p->pos[0], z0 = p->pos[2];
        const float y0 = xf32((long double)p->pos[1] - h);
        const float w = xf32((long double)c->k * 10.0);                 /* .rdata 0x52eb30 */
        q[0] = xf32((long double)x0 + ((long double)c->a[0] - x0) * w);
        q[1] = xf32(((long double)c->a[1] - y0) * w + y0);
        q[2] = xf32((long double)z0 + (long double)w * ((long double)c->a[2] - z0));
    } else {
        memcpy(q, c->a, 12);
    }
    const float k = c->k;
    const float x = xf32((long double)q[0] + ((long double)c->b[0] - q[0]) * k);
    const float y = xf32(((long double)c->b[1] - q[1]) * k + q[1]);
    const float z = xf32((long double)q[2] + (long double)k * ((long double)c->b[2] - q[2]));
    p->flags16c |= 0x1000u;
    p->pos[0] = x;
    p->rebound = 0;
    p->on_ground = 1;
    p->ground_y = y;
    p->pos[1] = xf32((long double)h + y);
    p->pos[2] = z;
    const float yaw = xf32(c->yaw);                                     /* fld / fstp var_1C */
    p->yaw = yaw;
    p->heading = yaw;
    p->vel[0] = 0.0f;                                                   /* .rdata 0x537390 */
    p->vel[1] = 0.0f;
    p->vel[2] = 0.0f;
}

#ifndef DE_GAME_YSF
/* ---- subs 1, 23, 26 and their leaves ---- */
#endif

/* FUN_0043bbc0 / YSF_00420500 (cdecl; an EH frame for the pool's throw, a /GS cookie): a turned ripple — a slot of the ripples' pool
 * (0x43b9e0: pool_alloc), at `at`, half size s × 0.5, age 0, dir the cosine table at the index (a + π/2) × 256/2π (ftol)
 * and 64 less, the alpha word */
void ripple_spawn_turned(const float *at, float s, float a, uint16_t alpha)
{
    rparticle *r = pool_alloc(&g_gobj.pool[GP_RIPPLES], 0x20);
    if (!r) return;
    memcpy(&r->pos[0], &at[0], 8);
    r->size = xf32((long double)s * 0.5);                               /* .rdata 0x52dab8 */
    memcpy(&r->pos[2], &at[2], 4);
    r->age = 0.0f;
    const float q = xf32((long double)a + 0x1.921fb6p+0);              /* .rdata 0x52c0a8 (double)(float)π/2 */
    const uint32_t n = (uint32_t)crt_ftol((long double)q * 0x1.45f306p+5);   /* .rdata 0x52f8c0 */
    r->dir[0] = g_cos256[n & 0xff];
    r->oriented = 1;
    r->dir[1] = g_cos256[(n - 64u) & 0xff];
    r->alpha = alpha;
}

/* FUN_0043bcf0 / YSF_00420480 (cdecl; the same frame; Felghana: always 0x100): an axis-aligned ripple — at `at`, half size s × 0.5, age 0, the alpha word (dir as
 * the slot had it) */
void ripple_spawn(const float *at, float s, uint16_t alpha)
{
    rparticle *r = pool_alloc(&g_gobj.pool[GP_RIPPLES], 0x20);
    if (!r) return;
    memcpy(&r->pos[0], &at[0], 8);
    r->size = xf32((long double)s * 0.5);
    r->oriented = 0;
    r->age = 0.0f;
    memcpy(&r->pos[2], &at[2], 4);
    r->alpha = alpha;
}

#ifndef DE_GAME_YSF
/* FUN_00427500 (cdecl): (1 + a)'s float bits << 9 | −(bits >> 30), its alpha byte (255 at a = 1) */
uint32_t color_pack_alpha(const float *a)
{
    const uint32_t b = fbits(xf32((long double)*a + 1.0));              /* .rdata 0x52c080 */
    return (b << 9 | (uint32_t)-(int32_t)(b >> 30)) & 0xff000000u;
}

/* FUN_0043eba0 (cdecl): the first live GoMesh whose name matches (crt_stricmp); 0: none */
gxx_mesh *mesh_find(const char *name)
{
    const uint32_t n = g_gobj.pool[GP_MESH].n;                          /* 0x559ef4 */
    gxx_mesh *const *live = (gxx_mesh *const *)g_gobj.pool[GP_MESH].live;   /* 0x559ef0 */
    for (uint32_t i = 0; i < n; i++)
        if (!crt_stricmp(live[i]->name, name)) return live[i];
    return NULL;
}

#endif
/* FUN_004b9f70 / YSF_00506c50 (thiscall on sub 26's target): no surface → E_FAIL; else render target 0 = it and no depth-stencil, then if
 * that took a clear of the target (transparent black with clear, else opaque; z 1, stencil 0); the first call's result */
int32_t mirror_rt_begin(gxx_mirror *t)
{
    IDirect3DSurface9 *s = (IDirect3DSurface9 *)t->surf;
    if (!s) return (int32_t)0x80004005;
    const HRESULT hr = IDirect3DDevice9_SetRenderTarget(g_rd->dev, 0, s);
    IDirect3DDevice9_SetDepthStencilSurface(g_rd->dev, NULL);
    if (hr >= 0) IDirect3DDevice9_Clear(g_rd->dev, 0, NULL, D3DCLEAR_TARGET, t->clear ? 0u : 0xff000000u, 1.0f, 0);
    return hr;
}

/* FUN_004b9ff0 (Felghana: inlined): the projection's transpose back into VS c4..c7, then (its tail jump) 0x4dd840 */
void mirror_rt_end(void)
{
    IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 4, (const float *)&g_view->proj_t, 4);
    rs_rt_restore();
}

/* FUN_004dd840 / YSF_00517d20: the frame's targets back by the batches' target state — 4: the overlay target / depth (0x5e279c / 0x5e27a0)
 * and the view's viewport; else the special target / depth (0x5e278c / 0x5e2794) and the overlay's viewport (0x4dd770's
 * two cases, no clear, the state kept) */
void rs_rt_restore(void)
{
    if (g_rbatch->rt_state == 4) {
        IDirect3DDevice9_SetRenderTarget(g_rd->dev, 0, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->overlay_rt);
        IDirect3DDevice9_SetDepthStencilSurface(g_rd->dev, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->overlay_ds);
        IDirect3DDevice9_SetViewport(g_rd->dev, &g_lens->vp);
    } else {
        IDirect3DDevice9_SetRenderTarget(g_rd->dev, 0, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->unk_78c);
        IDirect3DDevice9_SetDepthStencilSurface(g_rd->dev, (IDirect3DSurface9 *)(uintptr_t)g_rspecial->unk_794);
        IDirect3DDevice9_SetViewport(g_rd->dev, g_rs_overlay_vp);
    }
}

/* sub 1's sparkle trail's angle: random_f × 2π, then − π/2, each a float */
static float spark_angle(void)
{
    const float a = xf32((long double)random_f() * 0x1.921fb6p+2);      /* .rdata 0x52c0a0 (double)(float)2π */
    return xf32((long double)a - 0x1.921fb6p+0);                        /* .rdata 0x52c0a8 */
}

/* (dy² + dx²) + dz², a float */
static float dist2(float dx, float dy, float dz)
{
    return xf32(((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz);
}

/* sub 1's kind 2 (0x4ad5de..0x4ad896): u ages by the step; not sinking, rise = u − 30 from u 30 while under 60 (NaN: none),
 * then with bits 0x20 it sinks once nothing is busy (0x5a1d38 + 0x5a1d3c), without dead past 210 (NaN: alive); sinking with
 * 0x20, rise − 5 × step while above 0 (NaN: none), dead at ≤ 0 (NaN: alive); placed at base, 0.55 × min(rise / 60, 1) up
 * (rise NaN: the top) and past u 90 bobbing 0.1 sin((u − 90) / 10); on whole sub-steps the ground ray from 0.05 above
 * (cast 0x437bd0: the shadow's height; the move ray built, not cast), prev = pos, and not sinking sparkles each other one.
 * 1: dead */
static int item_rise(gxx *o)
{
    gxx_item *it = &o->u.item;
    const float u = xf32((long double)it->u + g_pacer_cfg->step);
    it->u = u;
    if (!it->sinking) {
        if (u >= 30.0 && (long double)it->rise < 60.0)                  /* .rdata 0x530988, 0x52ebe0: test 41h; jp / test 5; jp */
            it->rise = xf32((long double)u - 30.0);
        if (it->bits & 0x20) {
            if (!((uint32_t)*g_gxx.busy_a + (uint32_t)*g_gxx.busy_b)) it->sinking = 1;
        } else if ((long double)it->u > 210.0) {                        /* .rdata 0x52ec50: test ah, 41h; jnz */
            xx_dies(o);
            return 1;
        }
    } else if (it->bits & 0x20) {
        if (0.0f < it->rise) {                                          /* fcom 0, r: test ah, 5; jp */
            const float d = xf32((long double)g_pacer_cfg->step * 5.0); /* .rdata 0x52ebe8 */
            it->rise = xf32((long double)it->rise - d);
        }
        if (it->rise <= 0.0f) {                                         /* fcomp 0, r: test ah, 1; jnz */
            xx_dies(o);
            return 1;
        }
    }
    float y;                                                            /* var_260 */
    if ((long double)it->rise < 60.0)                                   /* fcomp r, 60: test ah, 5; jp */
        y = xf32((long double)it->rise / 60.0 * 0x1.19999ap-1 + it->base[1]);   /* .rdata 0x531530 (double)0.55f */
    else
        y = xf32((long double)it->base[1] + 0x1.19999ap-1);
    if (90.0f < it->u) {                                                /* fcomp 90, u: test ah, 5; jp (NaN: none) */
        const float k = xf32(((long double)it->u - 90.0) * 0x1.99999ap-4);   /* .rdata 0x534d18; 0x52fde0 (double)0.1f */
        y = xf32(x87_fsin(k) * 0x1.99999ap-4 + y);                     /* 0x4a12c0 (stdcall: fld; fsin) */
    }
    memcpy(&o->pos[0], &it->base[0], 4);
    o->pos[1] = y;
    memcpy(&o->pos[2], &it->base[2], 4);
    if (!*g_gxx.whole) return 0;
    float at[3], d[3];                                                  /* var_250 (both) */
    memcpy(at, o->pos, 12);
    at[1] = xf32((long double)y + 0x1.99999ap-5);                       /* .rdata 0x52fea0 (double)0.05f */
    gray ground, mv;                                                    /* var_184, var_C4 */
    ray_init(&ground, at, g_gxx.down);
    d[0] = xf32((long double)o->pos[0] - it->prev[0]);
    d[1] = xf32((long double)o->pos[1] - it->prev[1]);
    d[2] = xf32((long double)o->pos[2] - it->prev[2]);
    ray_init(&mv, it->prev, d);
    const uint8_t hit = ray_cast_c(&ground);
    it->grounded = hit;
    if (hit) it->ground = xf32((long double)ground.hit[1] + 0x1.47ae14p-6);   /* .rdata 0x52ff80 (double)0.02f */
    memcpy(it->prev, o->pos, 12);
    if (it->sinking || (it->tick++ & 1)) return 0;
#ifdef DE_GAME_YSF
    xx_sparkle(o->pos, spark_angle(), 0.016f, it->water, (int32_t)it->id);
#else
    g_gxx_calls.spark_rise(o->pos, spark_angle(), 0.016f, it->water);   /* .rdata 0x531008 */
#endif
    return 0;
}

/* sub 1's bounce (0x4adb28..0x4add95), the move ray's hit with a record: moving into the face (v · n < 0, a float; NaN:
 * none) it is put 0.995 of the way from prev to the hit, v −= 2 (v · n) n (each term a float), then x, z × m, y × b, the
 * spin × m2 — b = 0.55 + 0.2 × random_f, m = m2 = 0.8, on a floor (n.y ≥ 0.5) m = b, m2 = 0.5; in the water m / 8,
 * m2 × 0.08125, b 0; m2 negated on random_u15's bit 14. On a flat floor (n.y ≥ 0.75) moving up slower than 0.035 it lands
 * (0x5b8fa0 − 1; a ground ray skipped before is cast now, at col_a whatever bits 1). Past age 8 its first two bounces call
 * 0x4aace0 with drop_arg */
static void item_bounce(gxx *o, const gray *mv, gray *down, uint32_t noground)
{
    gxx_item *it = &o->u.item;
    const long double nx = mv->n[0], ny = mv->n[1], nz = mv->n[2];
    const float dot = xf32(((long double)o->vel[0] * nx + (long double)o->vel[1] * ny) + (long double)o->vel[2] * nz);
    if (!(dot < 0.0f)) return;                                          /* fcom 0: test ah, 5; jp */
    const long double K = 0x1.fd70a4p-1;                                /* .rdata 0x532470 (double)0.995f */
    o->pos[0] = xf32(((long double)mv->hit[0] - it->prev[0]) * K + it->prev[0]);
    o->pos[1] = xf32(((long double)mv->hit[1] - it->prev[1]) * K + it->prev[1]);
    o->pos[2] = xf32(K * ((long double)mv->hit[2] - it->prev[2]) + it->prev[2]);
    const float k = xf32((long double)dot * -2.0);                      /* .rdata 0x531488 */
    const float e0 = xf32(nx * k), e1 = xf32(ny * k), e2 = xf32(k * nz);
    o->vel[0] = xf32((long double)o->vel[0] + e0);
    o->vel[1] = xf32((long double)e1 + o->vel[1]);
    o->vel[2] = xf32((long double)o->vel[2] + e2);
    const float q = xf32((long double)random_f() * 0x1.99999ap-3);      /* .rdata 0x52feb8 (double)0.2f */
    float b = xf32((long double)q + 0x1.19999ap-1);                     /* .rdata 0x531530 (double)0.55f */
    float m = 0.8f, m2 = 0.8f;                                          /* var_258 / var_254: .rdata 0x52fe70 */
    if (0.5f <= mv->n[1]) {                                             /* fcom 0.5f, n.y: test ah, 41h; jp (NaN: 0.8) */
        m = b;
        m2 = 0.5f;
    }
    if (it->water) {
        m = xf32((long double)m * 0.125);                               /* .rdata 0x52ce60 */
        m2 = xf32((long double)m2 * 0x1.4ccccc0p-4);                    /* .rdata 0x534d10 (double)0.08125f */
        b = 0.0f;
    }
    if (random_u15() & 0x4000) m2 = xf32((long double)m2 * -1.0);       /* 0x40cfa0; .rdata 0x52ff68 */
    o->vel[1] = xf32((long double)b * o->vel[1]);
    o->vel[0] = xf32((long double)m * o->vel[0]);
    o->vel[2] = xf32((long double)m * o->vel[2]);
    it->spin = xf32((long double)it->spin * m2);
    if (0.75f <= mv->n[1] && 0.035f > o->vel[1]) {                     /* test ah, 41h; jp / jnz (NaN: neither) */
        it->landed = 1;
        (*g_gxx.airborne)--;
        if (noground) {
            const uint8_t h = ray_cast_a(down);
            it->grounded = h;
            if (h) it->ground = xf32((long double)down->hit[1] + 0x1.47ae14p-6);
        }
    }
    if (it->drop_arg && 8.0f < it->t && it->drops < 2) {               /* fcomp 8, t: test ah, 5; jp (NaN: none) */
#ifdef DE_GAME_YSF
        yxx_drip(o->pos, it->drop_arg, 0.75f, 0.9f);
#else
        g_gxx_calls.drop(it->drop_arg, 0x24, 0.75f, 0.9f, o->pos);
#endif
        it->drops++;
    }
}

/* sub 1's reach (0x4ade90..0x4ae031): the player within √1.1236 (Δy × 0.66667; < the float, NaN: no) — else the first live
 * GoLocusSword it owns, its hit sphere's centre within √0.2025 (< (double)0.2025f, NaN: no) */
static int item_near(const gxx *o, const gplayer *p)
{
    const float dx = xf32((long double)p->pos[0] - o->pos[0]);
    float dy = xf32((long double)p->pos[1] - o->pos[1]);
    const float dz = xf32((long double)p->pos[2] - o->pos[2]);
    dy = xf32((long double)dy * 0x1.5555c6p-1);                         /* .rdata 0x534d00 (double)0.66667f */
#ifdef DE_GAME_YSF
    if (dist2(dx, dy, dz) < 3.2399998f) return 1;                       /* .rdata 0x564728 */
#else
    if (dist2(dx, dy, dz) < 0x1.1fa43ep+0f) return 1;                  /* .rdata 0x534cf8: test ah, 5; jnp */
#endif
    const uint32_t n = g_gobj.pool[GP_LOCUS].n;                         /* 0x559ed0 */
    gxx_sword *const *live = (gxx_sword *const *)g_gobj.pool[GP_LOCUS].live;   /* 0x559ecc */
    for (uint32_t i = 0; i < n; i++) {
        const gxx_sword *s = live[i];
        if (s->owner != (const void *)p) continue;
        const float sx = xf32((long double)s->hit_at[0] - o->pos[0]);
        const float sy = xf32((long double)s->hit_at[1] - o->pos[1]);
        const float sz = xf32((long double)s->hit_at[2] - o->pos[2]);
        return (long double)dist2(sx, sy, sz) < 0x1.9eb85p-3;           /* fcomp qword .rdata 0x534cf0: test ah, 5; jp */
    }
    return 0;
}

#ifndef DE_GAME_YSF
/* sub 1's pickup (0x4ae037..0x4ae1db): in Catastrophe (0x57a014 > 0) items 0x10..0x14 and 0x19..0x1b are used at once
 * (0x446590(id, 0)), the slot's count 0 (−1: pstate +0xF4), dead; Emel (0x44..0x48) adds floor(power × pstate +0x18)
 * (emel_add; taken only if that changed it), else pstate.count[id] + 1 (−1 → 1) below the cap (ps_item_cap); each way the
 * stats (0x4c03c0); taken: the slot's count + 1 (unless −1), effect 0xA4 at it, sound 61 (Emel) or 60 there, the stats
 * again, dead. 1: dead */
static int item_take(gxx *o)
{
    gxx_item *it = &o->u.item;
    const gxx_calls *c = &g_gxx_calls;
    int32_t *cnt = g_ps->count;                                         /* 0x579ac8 */
    if (*g_ps_catastrophe > 0) {
        const uint32_t id = it->id;
        if ((id >= 0x10 && id <= 0x14) || (id >= 0x19 && id <= 0x1b)) {
            c->use_item((int32_t)id, 0);
            cnt[it->slot] = 0;
            xx_dies(o);
            return 1;
        }
    }
    const uint32_t id = it->id;
    int32_t se = 60;                                                    /* var_258 */
    if (id >= 0x44 && id <= 0x48) {
        se = 61;
        const float mul = *(const float *)((const uint8_t *)g_ps + 0x18);   /* 0x5799e8: the Emel's multiplier */
        const float x = xf32((long double)g_ps_items[id].power * mul);  /* fild; fmul dword */
        const float f = xf32(__builtin_floor((double)x));               /* _floor 0x4fa5a0 (qword argument; exact) */
        const uint8_t got = emel_add(crt_ftol(f));                      /* var_268 */
        c->stats_emel();
        if (!got) return 0;
    } else {
        const int32_t n = cnt[id];
        if (n >= ps_item_cap()) return 0;
        cnt[id] = n + (n == -1) + 1;
        c->stats_item();
    }
    if (it->slot != -1) cnt[it->slot]++;
    float ones[3], zeros[3];                                            /* var_250 / var_264 */
    memcpy(ones, g_gxx.ones3, 12);
    memcpy(zeros, g_gxx.zero3, 12);
    c->effect_take(0xa4, o->pos, zeros, ones, it->water, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    gs_play_at(se, o->pos);
    c->stats_take();
    xx_dies(o);
    return 1;
}
#else
static void take_text(void *w, const char *text, const float *at, uint32_t rgb, float scale)
{
    float *pos = (float *)(void *)((uint8_t *)w + 0x50);
    pos[0] = at[0];
    pos[1] = xf32((long double)at[1] + 0.5);
    pos[2] = at[2];
    ypopup_set(w, text, rgb, scale);
}

/* sub 1's pickup, Felghana's (0x4e430a..0x4e49f9): gold (ids 78..89: power x the gold's multiplier) and Emel (30..33) with their figure over
 * the item; a potion (24..29) once the player has found one and lacks HP, used at once; the boosts (34..39: STR, DEF, MP: effect 100 on the
 * player, a line over him; both sizes of the last add 2, retail asks for id 36 there); the rest one to its count below the difficulty's cap
 * (60, 61: 3). A purse that is full leaves gold and Emel lying, the figure's object made and never shown. 1: dead */
static int item_take(gxx *o)
{
    gxx_item *it = &o->u.item;
    int32_t *cnt = g_ps->count;
    const uint32_t id = it->id;
    int32_t se = 68;
    char text[32];
    if (id >= 78 && id <= 89) {
        void *w = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);
        if (w) w = popup_new(w);
        const gplayer *p = g_gxx.players[0];
        se = 69;
        const int32_t n = crt_ftol(yfloor(xf32((long double)g_ps_items[id].power * ((const pequip_fx *)(const void *)&g_ps->equip)->mul[0])));
        if (!gold_add(n)) return 0;
        if (w && p) {
            sprintf(text, "%d", (int)n);
            take_text(w, text, o->pos, 0xffff80u, 0.75f);
        }
    } else if (id >= 24 && id <= 29) {
        if (!cnt[id] || !(crt_ftol(g_ps->stats.max_hp) > crt_ftol(g_ps->stats.hp))) return 0;
        yitem_use((int32_t)id);
    } else if (id >= 30 && id <= 33) {
        void *w = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);
        if (w) w = popup_new(w);
        const gplayer *p = g_gxx.players[0];
        const int32_t n = g_ps_items[id].power;
        se = 69;
        if (!emel_add(n)) return 0;
        if (w && p) {
            sprintf(text, "%d", (int)n);
            take_text(w, text, o->pos, 0xcdacd0u, 0.9f);
        }
    } else if (id >= 34 && id <= 39) {
        void *w = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);
        if (w) w = popup_new(w);
        const gplayer *p = g_gxx.players[0];
        if (!(*g_gxx.take_guard & 1)) {
            *g_gxx.take_guard |= 1;
            g_gxx.take_at[0] = 0.0f;
            g_gxx.take_at[1] = -1.0f;
            g_gxx.take_at[2] = 0.0f;
        }
        const float ones[3] = { 1.0f, 1.0f, 1.0f }, zeros[3] = { 0.0f, 0.0f, 0.0f };
        void *fx = fx_spawn(100, g_gxx.take_at, zeros, ones, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        if (fx) yfx_attach(fx, p->rot, g_gxx.take_at, zeros, ones, 2);
        uint32_t rgb;
        if (id <= 35) {
            ypl_boost_add(1, id == 34 ? 1.0f : 2.0f);
            strcpy(text, "str +");
            rgb = 0xff6060u;
            se = 7;
        } else if (id <= 37) {
            ypl_boost_add(8, id == 36 ? 1.0f : 2.0f);
            strcpy(text, "def +");
            rgb = 0x6060ffu;
            se = 13;
        } else {
            ypl_boost_add(16, 2.0f);
            strcpy(text, "mp +");
            rgb = 0xffff60u;
            se = 14;
        }
        hp_hud();
        g_ps->dirty |= 0x75;
        ps_update();
        if (w && p) take_text(w, text, p->pos, rgb, 1.0f);
    } else {
        const int32_t n = cnt[id];
        if (n >= (id == 60 || id == 61 ? 3 : g_gxx.take_cap[g_ps->difficulty])) return 0;
        cnt[id] = n + (n == -1) + 1;
    }
    if (it->slot != -1) cnt[it->slot]++;
    const float ones[3] = { 1.0f, 1.0f, 1.0f }, zeros[3] = { 0.0f, 0.0f, 0.0f };
    fx_spawn(0xa4, o->pos, zeros, ones, it->water, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    gs_play_at(se, o->pos);
    xx_dies(o);
    return 1;
}
#endif

/* FUN_004ad530 / YSF_004e3810 (sub 1: a dropped item; a /GS cookie): a delay counts down on whole unfrozen sub-steps; unfrozen it ages by
 * the step — dead once end ≤ t (NaN: alive) unless bits 8 —; kind 2 rises (item_rise); else on a whole sub-step, not at
 * rest: unless skipped (more than 12 live sub-1 objects: 1, more than 20: 2 — a pickup never, its ground ray off past 20)
 * the ground ray from 0.05 above (0x429160; cast at col_a with bits 1, else col_c: the shadow's height), into the map's
 * water (0x579944 == 1: a probe from 0.05 below up at col_b — a ripple 0.15 above the hit, v.xz × 0.2, v.y −0.03, the
 * spin / 4), the move ray prev → pos (the same cast) bouncing it (item_bounce), prev = pos; a pickup sparkles each other
 * one; past age 50 a pickup blinks and is taken in the player's reach (item_near, item_take). Not at rest it moves (pos +=
 * v × step, the angle by the spin; out of the water falling 0.0075 × step — kind 1 at most 0.026 down, in the water
 * stopped, and swaying: cos(angle × 256/2π / 6, folded at 128) × spin × 0.015 in x, z). Drawing: the sprite's corners from
 * the angle (kind 1: swinging ±32 of 256) × the size, its record on layer 11 (in the water, kind ≠ 1: layer 6, the mode |
 * 0x4810) keyed by the sequence (0x5e27b4) and 10000 × the eye distance², white under the fade (1 → 0 over the last 35);
 * grounded out of the water the shadow's on layer 8, alpha (0.4 − 0.14 × the height above ground) × the fade, at most
 * 0.3764706 */
void xx_item_update(gxx *o)
{
    gxx_item *it = &o->u.item;
    if (it->delay) {
        if (!*g_gxx.paused && *g_gxx.whole) it->delay--;
        return;
    }
    if (*g_gxx.paused) goto draw;
    {
        const float t = xf32((long double)g_pacer_cfg->step + it->t);
        it->t = t;
        if (it->end <= t && !(it->bits & 8)) {                          /* fcompp end, t: test ah, 41h; jp (NaN: alive) */
            xx_dies(o);
            return;
        }
    }
    if (it->kind == 2) {
        if (item_rise(o)) return;
        goto draw;
    }
    if (*g_gxx.whole) {
        if (!it->landed) {
            if (it->skip) {
                it->skip--;
            } else {
                const uint32_t n = g_gxx.live[o->sub];
                uint32_t bits = it->bits;                               /* ebx */
                if (n > 12) {
                    if (!(bits & 4)) {
                        it->skip = 1;
                        if (n > 20) it->skip = 2;
                    }
                    if (n > 20) bits |= 2;
                }
                float at[3], d[3];                                      /* var_264, var_250 */
                memcpy(at, o->pos, 12);
                at[1] = xf32((long double)o->pos[1] + 0x1.99999ap-5);   /* .rdata 0x52fea0 (double)0.05f */
                gray down, mv;                                          /* var_C4, var_244 */
                ray_init(&down, at, g_gxx.down);
                d[0] = xf32((long double)o->pos[0] - it->prev[0]);
                d[1] = xf32((long double)o->pos[1] - it->prev[1]);
                d[2] = xf32((long double)o->pos[2] - it->prev[2]);
                ray_init(&mv, it->prev, d);
                if (*g_map_z == 1 && !it->water) {
                    memcpy(at, o->pos, 12);
                    at[1] = xf32((long double)o->pos[1] - 0x1.99999ap-5);
                    gray up;                                            /* var_184 */
                    ray_init(&up, at, g_gxx.probe_up);
                    if (ray_cast_b(&up)) {
                        float rp[3];                                    /* var_250 */
                        memcpy(rp, up.hit, 12);
#ifdef DE_GAME_YSF
                        rp[1] = xf32((long double)up.hit[1] + 0.3f);
                        it->water = 1;
                        ripple_spawn(rp, 0.75f, 0x100);
#else
                        rp[1] = xf32((long double)up.hit[1] + 0x1.333334p-3);   /* .rdata 0x52fe98 (double)0.15f */
                        it->water = 1;
                        ripple_spawn(rp, 0.75f, 0x100);
#endif
                        o->vel[0] = xf32((long double)o->vel[0] * 0x1.99999ap-3);   /* .rdata 0x52feb8 (double)0.2f */
                        o->vel[2] = xf32(0x1.99999ap-3 * (long double)o->vel[2]);
                        o->vel[1] = -0.03f;                             /* .rdata 0x531780 */
                        it->spin = xf32((long double)it->spin * 0.25);  /* .rdata 0x52ec78 */
                    }
                }
                const uint32_t noground = bits & 2;
                uint8_t hit;
                if (bits & 1) {
                    if (!noground) {
                        hit = ray_cast_a(&down);
                        it->grounded = hit;
                        if (hit) it->ground = xf32((long double)down.hit[1] + 0x1.47ae14p-6);   /* (double)0.02f */
                    }
                    hit = ray_cast_a(&mv);
                } else {
                    if (!noground) {
                        hit = ray_cast_c(&down);
                        it->grounded = hit;
                        if (hit) it->ground = xf32((long double)down.hit[1] + 0x1.47ae14p-6);
                    }
                    hit = ray_cast_c(&mv);
                }
                if (hit && mv.rec) item_bounce(o, &mv, &down, noground);
                memcpy(it->prev, o->pos, 12);
            }
            if ((it->bits & 4) && !(it->tick++ & 1))
#ifdef DE_GAME_YSF
                xx_sparkle(o->pos, spark_angle(), 0.016f, it->water, (int32_t)it->id);
#else
                g_gxx_calls.spark(o->pos, spark_angle(), 0.016f, it->water);   /* .rdata 0x531008 */
#endif
        }
        if ((long double)it->t > 50.0 && (it->bits & 4)) {             /* .rdata 0x52fbe0: test ah, 41h; jnz (NaN: none) */
            it->grey = 0;
            const uint32_t v = 85u - ((uint32_t)it->blink + (g_pacer->last_ms >> 4)) % 85u;   /* 0x5e6514 */
            if (v <= 10) {
                const uint32_t g = 7u * v;
                it->grey = (g << 8 | g) << 8 | g;
            }
            const gplayer *p = g_gxx.players[0];
            if (p && item_near(o, p) && item_take(o)) return;
        }
    }
    if (!it->landed) {
        vel_move(o);
        const float da = xf32((long double)it->spin * g_pacer_cfg->step);
        it->angle = xf32((long double)da + it->angle);
        if (it->kind == 0) {
            if (!it->water) {
                const float g = xf32((long double)g_pacer_cfg->step * 0x1.eb851ep-8);   /* .rdata 0x534c78 (double)0.0075f */
                o->vel[1] = xf32((long double)o->vel[1] - g);
            }
        } else {
            if (!it->water) {
                const float g = xf32((long double)g_pacer_cfg->step * 0x1.eb851ep-8);
                o->vel[1] = xf32((long double)o->vel[1] - g);
                if ((long double)o->vel[1] < -0x1.a9fbe8p-6) o->vel[1] = -0.026f;   /* .rdata 0x534ce8 / 0x534ce0: test ah, 5; jp */
            } else {
#ifdef DE_GAME_YSF
                memset(o->vel, 0, 12);
#else
                memcpy(o->vel, g_gxx.zero3, 12);                        /* .rdata 0x537390 */
#endif
            }
            const int32_t n = crt_ftol((long double)it->angle * 0x1.45f306p+5);   /* .rdata 0x52f8c0 */
            int32_t e = (n / 6) & 0xff;                                 /* imul 2AAAAAABh: toward zero */
            if (e > 0x80) e = 0x100 - e;
            const long double s = 0x1.eb851ep-7;                        /* .rdata 0x534cd8 (double)0.015f */
            o->pos[0] = xf32((long double)g_cos256[e] * it->spin * s + o->pos[0]);
            o->pos[2] = xf32(s * ((long double)g_cos256[(e - 64) & 0xff] * it->spin) + o->pos[2]);
        }
    }
draw:
    if (!*g_gxx.follow) return;
    int32_t e = crt_ftol((long double)it->angle * 0x1.45f306p+5);
    const uint8_t kind = it->kind;                                      /* cl */
    if (kind == 1) {
        e = (e / 8) & 0x7f;
        if (e >= 64) e = 128 - e;
        e -= 32;
    }
    const float a = xf32((long double)g_cos256[(uint32_t)e & 0xff] * it->size);
    const float b = xf32((long double)g_cos256[((uint32_t)e - 64u) & 0xff] * it->size);
    const float na = xf32(-(long double)a), nb = xf32(-(long double)b);   /* fchs */
    it->v[0].x = xf32((long double)na - nb);
    it->h[0] = xf32((long double)b + a);
    const float t1 = xf32((long double)na - b);
    it->v[1].x = t1;
    it->h[1] = xf32((long double)b - a);
    it->v[2].x = xf32((long double)a - nb);
    const float t2 = xf32((long double)a - b);
    it->h[2] = t2;
    it->v[3].x = t2;
    it->h[3] = t1;
    float k = 1.0f;                                                     /* var_268 */
    if (!(it->bits & 8) && (long double)it->t > (long double)it->end - 35.0)   /* .rdata 0x5316e8: test ah, 41h; jnz */
        k = xf32(((long double)it->end - it->t) / 35.0);
    float sh = 0.0f;                                                    /* var_254 */
    uint32_t layer = 11;
    if (!it->water) {
        if (it->grounded)                                               /* .rdata 0x52fee0 (double)0.4f, 0x531300 (double)0.14f */
            sh = xf32((0x1.99999ap-2 - ((long double)o->pos[1] - it->ground) * 0x1.1eb852p-3) * k);
    } else if (kind != 1) {
        it->mode |= 0x4810u;
        layer = 6;
    }
    drawrec_cb *r = draw_alloc(layer, 0, 36);
    if (r) {
        const float dx = xf32((long double)g_view->eye[0] - o->pos[0]);
        const uint32_t seq = g_rspecial->seq;
        const float dy = xf32((long double)g_view->eye[1] - o->pos[1]);
        const float dz = xf32((long double)g_view->eye[2] - o->pos[2]);
        g_rspecial->seq = seq + 1;
        r->h.key0 = (int32_t)(seq & 0xffffffu);
        r->h.key1 = crt_ftol((((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
        r->fn = g_gxx.cb_bill;
        r->arg = (uint32_t)(uintptr_t)o;
        const uint32_t kb = fbits(xf32((long double)k + 1.0));
        it->color = (uint32_t)-(int32_t)(kb >> 30) | kb << 9 | 0xffffffu;
    }
    if (0.0f < sh) {                                                    /* fcomp 0, sh: test ah, 5; jp (NaN: none) */
        drawrec_cb *s = draw_alloc(8, 0, 36);
        if (!s) return;
        s->h.key0 = 0;
        s->h.key1 = 0;
        s->fn = g_gxx.cb_bill_shadow;
        s->arg = (uint32_t)(uintptr_t)o;
        if (0x1.818182p-2f < sh) sh = 0x1.818182p-2f;                   /* .rdata 0x534cd0: test ah, 5; jp (NaN: kept) */
#ifdef DE_GAME_YSF
        const uint32_t sb = fbits(xf32((long double)sh + 1.0));
        it->shadow_color = (sb << 9 | (uint32_t)-(int32_t)(sb >> 30)) & 0xff000000u;
#else
        it->shadow_color = color_pack_alpha(&sh);
#endif
    }
}

/* FUN_004ac700 / YSF_004eee40 (sub 23: wakes along a river; `and esp, ~7`): unfrozen, with the first live GoMesh's model holding at least
 * 24 materials (unsigned), each of the 82 path points: cooling it counts down; else when materials 22 / 23's phase gives
 * frac(phase + 0.525 − z / 10 − x / 200) (fmod 1, + 1 below 0) under 0.075 for either — a turned ripple at (x, −1.25, z),
 * toward the next point by random_range(0, 0.25) (not the last), z − d (d 0 when calm, else (1 − 10 × the last such frac)
 * × 1.5 − 0.5), along the path (atan2 of the next − this point's z, x; the last: of 80 → 81) + π/2, + π on random_u15's
 * bit 14, size 1.15; then (not the last) a second, 0.85, on toward the next by random_range(0.25, 1) (z lerped from the
 * shifted z, shifted again); a cool-down of 24 updates */
void xx_wakes_update(gxx *o)
{
    if (*g_gxx.paused) return;
    gxx_mesh *const *live = (gxx_mesh *const *)g_gobj.pool[GP_MESH].live;   /* 0x559ef0 (var_28) */
    if (!live[0] || (uint32_t)live[0]->model->nmat < 24u) return;
    gxx_wake *const W = g_gxx.wakes;
    for (uint32_t i = 0; i < 82; i++) {
        gxx_wake *w = &W[i];
        if (w->cool) {
            w->cool--;
            continue;
        }
        float last = 0.0f;                                              /* var_2C: the carried fldz */
        const gxx_mat *mat = &live[0]->model->mats[22];
        const volatile double zk = (long double)w->z * 0x1.99999ap-4;   /* fstp qword; .rdata 0x52fde0 (double)0.1f */
        const volatile double xk = (long double)w->x * 0x1.47ae14p-8;   /* fstp qword; .rdata 0x531470 (double)0.005f */
        int hits = 0;                                                   /* var_38 */
        for (int k = 0; k < 2; k++) {
            const float s = xf32(((long double)mat[k].phase + 0x1.0ccccc0p-1 - zk) - xk);   /* .rdata 0x534cb8 (double)0.525f */
            const float f = xf32(crt_fmod(s, 1.0L));                    /* _CIfmod */
            const float g = 0.0f > s ? xf32((long double)f + 1.0) : f;  /* fcom 0, s: test ah, 41h; jnz (NaN: f) */
            if (g < 0.075f) {                                           /* .rdata 0x531540: test ah, 5; jp (NaN: no) */
                hits++;
                last = g;
            }
        }
        if (!hits) continue;
        float p[3] = { w->x, -1.25f, w->z };                            /* var_C: .rdata 0x534a98 */
        if (i != 81) {
            const float r = xf32(random_range(0.0f, 0.25f));            /* .rdata 0x52d66c */
            p[0] = xf32((long double)p[0] + ((long double)w[1].x - p[0]) * r);
            p[2] = xf32((long double)r * ((long double)w[1].z - p[2]) + p[2]);
        }
        const float dz = w->calm == 1 ? 0.0f                            /* var_34: .rdata 0x52eb30, 0x52fde8, 0x52dab8 */
                                      : xf32((1.0L - (long double)last * 10.0) * 1.5 - 0.5);
        const uint32_t i0 = i == 81 ? 80 : i, i1 = i == 81 ? 81 : i + 1;
        const float ez = xf32((long double)W[i1].z - W[i0].z);
        const float ex = xf32((long double)W[i1].x - W[i0].x);
        const float a0 = xf32(crt_atan2(ez, ex));
        float ang = xf32((long double)a0 + 0x1.921fb6p+0);              /* var_38: .rdata 0x52c0a8 (double)(float)π/2 */
        if (random_u15() & 0x4000) ang = xf32((long double)ang + 0x1.921fb6p+1);   /* 0x40cfa0; .rdata 0x5311f8 */
        p[2] = xf32((long double)p[2] - dz);
        ripple_spawn_turned(p, 1.15f, ang, (uint16_t)o->u.wakes.alpha); /* .rdata 0x52fe68 */
        if (i != 81) {
            const float r = xf32(random_range(0.25f, 1.0f));
            p[0] = xf32((long double)p[0] + ((long double)w[1].x - p[0]) * r);
            const float q = xf32((long double)r * ((long double)w[1].z - p[2]) + p[2]);
            p[2] = xf32((long double)q - dz);
            ripple_spawn_turned(p, 0.85f, ang, (uint16_t)o->u.wakes.alpha);   /* .rdata 0x53166c */
        }
        w->cool = 24;
    }
}

/* FUN_004a20d0 / YSF_004ef5e0 (sub 26: a mirror): drawing, with the mesh "kagami123" (else "kagami0") live and colliding — the height taken
 * from the mesh at the first draw (h below 0; NaN kept), placed at the mesh 0.25 lower; its target bound (0x4b9f70; failing:
 * nothing more), every material of the mesh's model reset (m4 −1, m8 0x5076, mc 1), the reflection drawn into it (0x4ba010,
 * 5), the frame's targets back (0x4b9ff0); then with d = the model's frame height − h in [0, 1] (NaN kept), at its position
 * its shadow on list 4, colour alpha (128 − d × 64) << 24 (fistp qword under chop: the low dword), 1.25 and h, kind 1 — the
 * decal (gshadow.c shadow_decal), then, when it fails (the list full), the blob (shadow_blob) with the world's up */
void xx_mirror_update(gxx *o)
{
    gxx_mirror *m = &o->u.mirror;
    if (!*g_gxx.follow) return;
    gxx_mesh *k = mesh_find("kagami123");
    if (!k || !k->collides) k = mesh_find("kagami0");
    if (!k || !k->collides) return;
    if (0.0f > m->h) m->h = k->pos[1];                                  /* fcomp 0, h: test ah, 41h; jnz */
    memcpy(o->pos, k->pos, 12);
    o->pos[1] = xf32((long double)o->pos[1] - 0.25);                    /* .rdata 0x52ec78 */
    if (mirror_rt_begin(m) < 0) return;
    const int32_t n = k->model->nmat;
    for (int32_t i = 0; i < n; i++) {                                  /* (retail: unrolled by 4, the model re-read per store) */
        gxx_mat *t = &k->model->mats[i];
        t->mc = 1.0f;
        t->m8 = 0;                                                      /* (overwritten below) */
        t->m4 = -1;
        t->m8 = 0x5076;
    }
#ifdef DE_GAME_YSF
    mirror_pass((const D3DMATRIX *)(const void *)m, (rmesh_ctx *)(void *)k->model, k->pos, 5.0f, 0, NULL);
#else
    g_gxx_calls.mirror_draw(m, k->model, k->pos, 5.0f, 0, NULL);        /* .rdata 0x5312dc */
#endif
    mirror_rt_end();
    const gxx_model *md = k->model;
    const float top = *(const float *)(md->frames + (int32_t)((uint32_t)md->frame * 0x170u - 0xfcu));
    float d = xf32((long double)top - m->h);                            /* var_14 */
    if (d > 1.0f) d = 1.0f;                                             /* fcom 1: test ah, 41h; jnz (NaN: kept) */
    else if (0.0f > d) d = 0.0f;                                        /* fcom 0, d: test ah, 41h; jnz (NaN: kept) */
    const uint32_t a = (0xffffff80u - (uint32_t)(int64_t)((long double)d * 64.0)) << 24;   /* .rdata 0x52dac0 */
    const float h = m->h;                                               /* var_C */
#ifdef DE_GAME_YSF
    if (!shadow_decal(4, a, o->pos, 1.25f, h, 1)) return;
    shadow_blob(4, a, o->pos, 1.25f, h, 1, g_rview.up);
#else
    if (!g_gxx_calls.act_table(4, a, o->pos, 1.25f, h, 1)) return;      /* .rdata 0x531084 */
    g_gxx_calls.act_setup(4, a, o->pos, 1.25f, h, 1, g_rview.up);       /* .data 0x569a88 */
#endif
}
