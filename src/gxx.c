/* gxx.c — GoXx's per-sub updates. See gxx.h. x87: each retail `fstp dword` forced (xf32); compares as retail orders them
 * (each one's NaN case noted where it decides); the depth keys' ftol is __ftol2_sse (crt_ftol). */
#include "gxx.h"
#include "crt.h"
#include "gobj.h"
#include "gupdate.h"
#include "pacer.h"
#include "pstats.h"
#include "rflush.h"
#include "rfx.h"
#include "rhud.h"
#include "rscene.h"
#include "rview.h"
#include <string.h>

static void particle_cb(drawrec *r, uint32_t arg) { fx_particle_draw(r, (rfx_particle *)(uintptr_t)arg); }
static void banner_cb(drawrec *r, uint32_t arg) { banner_draw(r, (rbanner *)(uintptr_t)arg); }
static void spin_cb(drawrec *r, uint32_t arg) { fx_spin_draw(r, (rfx_spin *)(uintptr_t)arg); }
static uint8_t s_paused, s_whole, s_follow, s_prints_all;
static uint32_t s_print_rgb;
static gplayer *s_players[3];
static int32_t s_inside;
static uint32_t s_fx_guard;
static float s_fx_at[3];
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f }, s_zero3[3];
gxx_refs g_gxx = { &s_paused, &s_whole, &s_follow, s_players, &s_prints_all, &s_print_rgb,
                   particle_cb, banner_cb, spin_cb, &s_inside, &s_fx_guard, s_fx_at, s_ones3, s_zero3 };
/* PORT-DEBT(xx-calls, stub, 0x46f0a0): the hit test, the attack's start (0x44c3c0), the spring's sounds, effects and heal
 * (0x4432a0, 0x429a20, 0x46c7a0, 0x44e990, 0x46c760, 0x4283c0) are not ported — the port's own build hits and heals nothing */
static int32_t no_hit(int32_t players, void *o, const float *at, float r) { return 0; }
static void no_attack(void *o, int32_t a, int32_t b, int32_t c, float d, float e, float f, int32_t g, int32_t h, int32_t i,
                      int32_t j) {}
static void no_se(int32_t id, int32_t b) {}
static void *no_fx(int32_t id, const float *at, const float *v, const float *scale, int32_t b, int32_t c, void *stats, float d,
                   float e, int32_t f, int32_t g, int32_t h) { return 0; }
static void no_k(int32_t k) {}
static uint8_t no_heal(float v) { return 0; }
static void no_v(void) {}
static void no_fix(void *fx, const void *m, const float *at, const float *a, const float *b, int32_t k) {}
gxx_calls g_gxx_calls = { no_hit, no_attack, no_hit, no_se, no_fx, no_k, no_heal, no_v, ps_update, no_se, no_fx, no_fix };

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

/* FUN_004a7bf0 (sub 0): a delay counts down on whole unfrozen sub-steps; then unfrozen it ages by the step — dead once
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

/* FUN_004a7250 (sub 19): sub 0 at other offsets, on layer 11 with the plain depth key */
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

/* FUN_004a32a0 (sub 4): a delay counts down on whole unfrozen sub-steps; then unfrozen it ages by the step — dead once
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
            for (int k = 0; k < 3; k++)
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

/* FUN_004b7d00 (sub 14): on whole unfrozen sub-steps its count goes down (held at 45 while hold; dead at 0); drawing, its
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

/* FUN_004b7d80 (sub 15): on whole unfrozen sub-steps its count goes down (dead at 0) — over the first 20 the hit sphere's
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
                const uint32_t m = 70u - (c - 1);
                const float k = xf32((long double)m * 0x1.99999ap-5);   /* fild (+2^32 below 0); .rdata 0x52fea0 */
                const float r = xf32((long double)k * (1.75L - base) + base);   /* .rdata 0x531458 1.75 */
                o->hit_r = r;
                o->hit_d = xf32((long double)r + r);
            }
            memcpy(o->hit_at, o->pos, 12);
            o->hit_at[1] = xf32((long double)o->hit_at[1] - 1.5);       /* .rdata 0x52fde8 */
            g_gxx_calls.hit_spin(1, o, NULL, 0.0f);
        }
        const float step = g_pacer_cfg->step;
        o->pos[0] = xf32((long double)o->vel[0] * step + o->pos[0]);
        o->pos[1] = xf32((long double)o->vel[1] * step + o->pos[1]);
        o->pos[2] = xf32((long double)o->vel[2] * step + o->pos[2]);
        if (2.5f > o->pos[1]) o->pos[1] = 2.5f;                         /* fcom 2.5f, y: jnz (NaN: kept) */
        const float da = xf32((long double)s->spin * step);
        s->angle = xf32((long double)da + s->angle);
    }
    if (!*g_gxx.follow || !rv_depth_in(o->pos)) return;
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    const uint8_t *b1 = g_gobj.pool[GP_BOSS1].live[0], *b7 = g_gobj.pool[GP_BOSS7].live[0];
    if (b1) s->tex = ((const uint32_t *)b1)[267u - 15u * s->frames / 70u];
    if (b7) s->tex = ((const uint32_t *)b7)[507u - 15u * s->frames / 70u];
    r->h.key0 = (int32_t)s->tex;
    r->h.key1 = depth_key(o->pos, DK_EVEN);
    r->fn = g_gxx.cb_spin;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004b73d0 (sub 16): on whole unfrozen sub-steps its counts go down (0x448da0); kind 1 attacks — its first time the
 * attack's start (0x44c3c0), then the hit test runs twice more each sub-step… (its count set to 2), the players tested —,
 * else the count is 0. No record. */
void xx_attack_update(gxx *o)
{
    if (*g_gxx.paused || !*g_gxx.whole) return;
    obj_dec_counts(o);
    if (o->u.attack.kind != 1) { o->hit_left = 0; return; }
    if (!o->hit_left) g_gxx_calls.attack_start(o, 1, 2, 30, 0.0f, 1.0f, o->fa8, o->u.attack.arg, 2, 0, -1);
    o->hit_left = 2;
    g_gxx_calls.hit_attack(1, o, NULL, 0.0f);
}

/* FUN_004a3eb0 (sub 20): on whole sub-steps (frozen or not) its count goes up — reaching end[0] the second phase, end[1]
 * back to the start when looping, else dead —; drawing, the light's colour, terms a and b at s = (n − start) / dur of the
 * phase (unsigned) from key k to k + 1 (0x436240) */
void xx_light_update(gxx *o)
{
    gxx_light *l = &o->u.light;
    if (*g_gxx.whole) {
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
    const float s = xf32((long double)(l->n - l->start[k]) / (long double)l->dur[k]);   /* fild (+2^32 below 0) each */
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
