/* gxx2.c — GoXx's per-sub updates, part 2. See gxx2.h. x87: each retail `fstp dword` forced (xf32); values kept on the
 * x87 stack long double; compares as retail orders them (each one's NaN case noted where it decides); __ftol2_sse is
 * crt_ftol; the qword constants are the doubles of floats (hex, .rdata VA beside). Every `new` is the pool's alloc (0x403680)
 * + the constructor (0x4a12e0); retail's catch (the pool's free 0x403a60) cannot run: the constructor cannot throw. */
#include "gxx2.h"
#include <string.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "d3dbuf.h"
#include "gactdraw.h"
#include "gcast.h"
#include "geffect.h"
#include "gmath.h"
#include "gobj.h"
#include "gscr_xx.h"
#include "gupdate.h"
#include "pacer.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rmesh.h"
#include "rscene.h"
#include "rstate.h"
#include "rtext.h"
#include "rview.h"
#include "ractor.h"
#include "rxform.h"
#ifdef DE_GAME_YSF
#include "gdamage.h"
#include "ysf/xx4.h"
#include "ysf/ysave.h"
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
static inline long double u2ld(uint32_t u)    /* fild of a dword, + 2^32 below 0 (.rdata 0x52dd58): unsigned */
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}

#define HALF_PI 0x1.921fb6p+0             /* qword 0x52c0a8: (double)(float)(π/2) */
#define TWO_PI 0x1.921fb6p+2              /* qword 0x52c0a0: (double)(float)(2π) */
#define K256 0x1.45f306p+5                /* qword 0x52f8c0: (double)(float)(256 / 2π) */
#ifdef DE_GAME_YSF
#define IMGTEX_MIST 42                    /* .data 0x593b40 */
#else
#define IMGTEX_MIST 47                    /* .data 0x57811c: sub 28's mist texture */
#endif
#ifdef DE_GAME_YSF
#define WATER_UP 0x1.333334p-2            /* (double)0.3f */
#else
#define WATER_UP 0x1.333334p-3            /* (double)0.15f */
#endif
#define DEV (g_rd->dev)
#ifdef DE_GAME_YSF
#define SPR_SKEW (*g_gactdraw.skew)
#else
#define SPR_SKEW (g_view->unk_664)
#endif

/* sub 25's record callback (rhost binds retail's 0x4a44e0, its entry hook the port) */
static void shade_cb(drawrec *r, uint32_t arg) { xx_shade_draw(r, (gxx *)(uintptr_t)arg); }
/* sub 2's record callback (rhost binds retail's 0x4a4dd0, its entry hook the port) */
static void homing_cb(drawrec *r, uint32_t arg) { xx_homing_draw(r, (gxx *)(uintptr_t)arg); }
static uint32_t s_blow_guard;
static float s_blow_down[3];
static int32_t s_ripples_n;
static void fade_cb(drawrec *r, uint32_t arg) { xx_fade_draw(r, (gxx *)(uintptr_t)arg); }
gxx2_refs g_gxx2 = { homing_cb, shade_cb, &s_blow_guard, s_blow_down, fade_cb, &s_ripples_n };
gxx2_calls g_gxx2_calls = { hit_player, fx_spawn, xx_floor_setup, fx_spawn, xx_blood };

static void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }

/* a GoXx: the pool's slot (NULL when full) constructed */
static gxx *xx_alloc(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}

/* GoBase's frame at +0x20 (its rows; the translation row lands on pos +0x50) and the matrix at +0x60 (its translation row
 * on vel +0x90): what subs 9 / 7 build for their quads */
static D3DMATRIX *frame20(gxx *o) { return (D3DMATRIX *)(void *)((uint8_t *)o + 0x20); }
static D3DMATRIX *frame60(gxx *o) { return (D3DMATRIX *)(void *)((uint8_t *)o + 0x60); }
#ifdef DE_GAME_YSF
#define KNOCK 0x144
#else
#define KNOCK 0x13c
#endif
/* GoBase +0x13C (gregion.h gplayer unk_13c: the knock-back's factor) */
static float knock(const gxx *o) { float f; memcpy(&f, (const uint8_t *)o + KNOCK, 4); return f; }

/* the type-0 record's plain depth key: 10000 × the squared distance to the eye, each axis through ftol (32-bit products,
 * wrapping) */
static int32_t depth_key(const float *pos)
{
    const int32_t ix = crt_ftol(xf32((long double)g_view->eye[0] - pos[0]));
    const int32_t iy = crt_ftol(xf32((long double)g_view->eye[1] - pos[1]));
    const int32_t iz = crt_ftol(xf32((long double)g_view->eye[2] - pos[2]));
    const uint32_t x = (uint32_t)ix, y = (uint32_t)iy, z = (uint32_t)iz;
    return (int32_t)((z * z + y * y + x * x) * 10000u);
}

/* ---- sub 2 ---- */

/* sub 2's bounce (0x4a91e5..0x4a92c1), the ray's hit: moving into the face (v · n < 0, a float; NaN: none) it is put 0.995
 * of the way to the hit, v −= 2 (v · n) n (each term a float), the turn × 0.75 */
static void homing_bounce(gxx *o, const gray *r)
{
    gxx_homing *h = &o->u.homing;
    const long double n0 = r->n[0], n1 = r->n[1], n2 = r->n[2];
    const float dot = xf32(((long double)o->vel[1] * n1 + n0 * o->vel[0]) + (long double)o->vel[2] * n2);
    if (!(dot < 0.0f)) return;                                          /* fcom 0: test ah, 5; jp */
    const long double K = 0x1.fd70a4p-1;                                /* .rdata 0x532470 (double)0.995f */
    o->pos[0] = xf32(((long double)r->hit[0] - o->pos[0]) * K + o->pos[0]);
    o->pos[1] = xf32(((long double)r->hit[1] - o->pos[1]) * K + o->pos[1]);
    o->pos[2] = xf32(((long double)r->hit[2] - o->pos[2]) * K + o->pos[2]);
    const float k = xf32((long double)dot * -2.0);                      /* .rdata 0x531488 */
    const float e0 = xf32(n0 * k), e1 = xf32(n1 * k), e2 = xf32(n2 * k);
    o->vel[0] = xf32((long double)e0 + o->vel[0]);
    o->vel[1] = xf32((long double)e1 + o->vel[1]);
    o->vel[2] = xf32((long double)o->vel[2] + e2);
    h->turn = xf32((long double)h->turn * 0.75);                        /* .rdata 0x52f928 */
}

/* sub 2's homing (0x4a92e5..0x4a93de): v = w + (d − w) × turn, w the unit velocity, d the unit way to the aim (0x4039a0
 * each; the lengths dropped); the turn + 0.0019 before 0.275 of its life (end × 0.275 > t, NaN too), else 0.022; v × speed,
 * speed × 1.0001 */
static void homing_steer(gxx *o)
{
    gxx_homing *h = &o->u.homing;
    float d[3], w[3];                                                   /* var_EC, var_D4 */
    d[0] = xf32((long double)h->aim[0] - o->pos[0]);
    d[1] = xf32((long double)h->aim[1] - o->pos[1]);
    d[2] = xf32((long double)h->aim[2] - o->pos[2]);
    vec3_normalize(d, d);
    vec3_normalize(w, o->vel);
    const float k = h->turn;                                            /* fld; fstp var_F0: a float copy */
    o->vel[0] = xf32((long double)w[0] + ((long double)d[0] - w[0]) * k);
    o->vel[1] = xf32(((long double)d[1] - w[1]) * k + w[1]);
    o->vel[2] = xf32(((long double)d[2] - w[2]) * k + w[2]);
    if (!((long double)h->end * 0x1.19999ap-2 <= h->t))                 /* .rdata 0x534aa8 (double)0.275f: test ah, 41h; jp */
        h->turn = xf32((long double)h->turn + 0x1.f212d8p-10);          /* .rdata 0x534c58 (double)0.0019f */
    else
        h->turn = 0x1.6872b0p-6f;                                       /* .rdata 0x534c60 0.022f */
    const float s = h->speed;                                           /* var_F0 */
    o->vel[0] = xf32((long double)s * o->vel[0]);
    o->vel[1] = xf32((long double)s * o->vel[1]);
    o->vel[2] = xf32((long double)s * o->vel[2]);
    h->speed = xf32((long double)h->speed * 0x1.00068ep+0);             /* .rdata 0x534c50 (double)1.0001f */
}

/* sub 2's reach (0x4a9412..0x4a95e5): the player within r = 0.4 × its volume radius + radius (d² < r², d² a float; NaN:
 * none) — hit, speed 0, its age 0.75 of the way to its end; then each live GoActor of kind 72 / 57 (the pool's count and
 * list read once, each entry again after its hit) hits the player (0x46ee90, exact) and effect 119 / 42 (57) goes off at
 * pos + v, turned −π/2 − atan2(its z − the player's, its x − the player's) */
static void homing_reach(gxx *o)
{
    gxx_homing *h = &o->u.homing;
    gplayer *p = g_gxx.players[0];                                      /* var_DC */
    if (!p) return;
    const float dx = xf32((long double)p->pos[0] - o->pos[0]);
    const float dy = xf32((long double)p->pos[1] - o->pos[1]);
    const float dz = xf32((long double)p->pos[2] - o->pos[2]);
    const float r = xf32((long double)p->coll.r * 0x1.99999ap-2 + h->radius);   /* .rdata 0x52fee0 (double)0.4f */
    const float d2 = xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz);
    if (!((long double)d2 < (long double)r * r)) return;                /* fcompp: test ah, 5; jp */
    h->hit = 1;
    h->speed = 0.0f;
    h->t = xf32(((long double)h->end - h->t) * 0.75 + h->t);            /* .rdata 0x52f928 */
    gplayer *const *live = (gplayer *const *)g_gobj.pool[GP_ACTOR].live;   /* 0x559d40 (var_E0) */
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;                         /* 0x559d44 (var_E8) */
    for (uint32_t i = 0; i < n; i++) {
        if (live[i]->kind != 0x48 && live[i]->kind != 0x39) continue;
        g_gxx2_calls.hit_player((ghit_src *)(void *)live[i], p, 1);
        const gplayer *a = live[i];                                     /* ebx: re-read */
        const float ez = xf32((long double)a->pos[2] - p->pos[2]);      /* var_C8 */
        const float ex = xf32((long double)a->pos[0] - p->pos[0]);      /* var_E0 */
        float rot[3], one[3], at[3];                                    /* var_F0, var_D4, var_C4 */
        rot[0] = 0.0f;
        const float ang = xf32(crt_atan2(ez, ex));                      /* _CIatan2 */
        rot[1] = xf32(-HALF_PI - (long double)ang);                     /* fsubr .rdata 0x52ff08 (double)(float)−π/2 */
        rot[2] = 0.0f;
        const int32_t id = a->kind == 0x39 ? 0x2a : 0x77;
#ifdef DE_GAME_YSF
        one[0] = one[1] = one[2] = 1.0f;                                /* 0x4e6d7c fld1 */
#else
        memcpy(one, g_gxx.ones3, 12);                                   /* .rdata 0x537380 */
#endif
        at[0] = xf32((long double)o->vel[0] + o->pos[0]);
        at[1] = xf32((long double)o->pos[1] + o->vel[1]);
        at[2] = xf32((long double)o->pos[2] + o->vel[2]);
        g_gxx2_calls.fx_hit(id, at, rot, one, 0, 1, (const uint8_t *)o + 0xd4, 0.0f, 1.0f, 2, 0, -1);
    }
}

/* FUN_004a90a0 / YSF_004e61f0 (sub 2: a homing shot leaving a trail; a /GS cookie): unfrozen it ages by the step — dead once end ≤ t (NaN:
 * alive) —; on a whole sub-step the trail points' counts go down, the ring turns (the new head's count n − 1), a target
 * below 1 HP is dropped (NaN kept) or its point followed into aim, the ray pos → pos + v (0x429160, cast 0x437bd0) bounces
 * it (homing_bounce), with a target and no wait it homes (homing_steer), else the wait counts down (a byte: wraps), it moves
 * by v, and until it hits it may reach the player (homing_reach); unfrozen the head point takes its position (retail then
 * walks back over the ring n times, nothing kept); drawing, its record on layer 11 (the texture's key, the plain depth key;
 * the callback 0x4a4dd0, xx_homing_draw) */
void xx_homing_update(gxx *o)
{
    gxx_homing *h = &o->u.homing;
    if (!*g_gxx.paused) {
        const float t = xf32((long double)h->t + g_pacer_cfg->step);
        h->t = t;
        if (h->end <= t) {                                              /* fcompp end, t: test ah, 41h; jp */
#ifdef DE_GAME_YSF
            if (h->aimed == 1) yxx_chase_ends(o);
#endif
            xx_dies(o);
            return;
        }
        if (*g_gxx.whole) {
            for (uint32_t i = 0; i < h->n; i++)
                if (h->ring[i].left) h->ring[i].left--;
            const uint32_t n = h->n;
            const uint32_t k = h->head + 1;
            h->head = k >= n ? k - n : k;
            h->ring[h->head].left = n - 1;
            if (h->target) {
#ifdef DE_GAME_YSF
                if (1.0f > h->target->stats.hp && h->target != g_gxx.players[0]) {
#else
                if (1.0f > h->target->stats.hp) {                       /* fld1; fcomp hp: test ah, 41h; jne */
#endif
                    h->target = NULL;
                    h->target_at = NULL;
                } else {
                    memcpy(h->aim, h->target_at, 12);
                }
            }
            gray ray;                                                   /* var_C4 */
            ray_init(&ray, o->pos, o->vel);
            const uint8_t met = ray_cast_c(&ray);
#ifdef DE_GAME_YSF
            if (h->aimed == 1) {
                yxx_chase(o, met);
                if (!h->hit) yxx_chase_reach(o);
                goto head;
            }
#endif
            if (met) homing_bounce(o, &ray);
            if (h->target && !h->wait) homing_steer(o);
            else h->wait--;
            o->pos[0] = xf32((long double)o->vel[0] + o->pos[0]);
            o->pos[1] = xf32((long double)o->vel[1] + o->pos[1]);
            o->pos[2] = xf32((long double)o->vel[2] + o->pos[2]);
            if (!h->hit) homing_reach(o);
        }
#ifdef DE_GAME_YSF
    head:
#endif
        memcpy(h->ring[h->head].pos, o->pos, 12);
    }
    if (!*g_gxx.follow) return;
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    r->h.key1 = depth_key(o->pos);
    r->h.key0 = (int32_t)h->tex;
    r->fn = g_gxx2.cb_homing;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004a2890 / YSF_004f3050 (cdecl): the view's unit-quad corners (rview.h g_view->corners [4][3], 0x5daac0) × s into dst, corner i at
 * byte offset i × stride (each product a float); EAX the last corner */
float *view_corners_scaled(float *dst, int32_t stride, float s)
{
    float *c = dst;
    for (int i = 0; i < 4; i++) {
        c = (float *)(void *)((uint8_t *)dst + i * stride);
        c[0] = xf32((long double)g_view->corners[i][0] * s);
        c[1] = xf32((long double)g_view->corners[i][1] * s);
        c[2] = xf32((long double)g_view->corners[i][2] * s);
    }
    return c;
}

/* one camera-facing quad of sub 2's trail: the 4 corners c (var_30) + at, each a float (fld c; fadd at), one colour */
static void homing_quad(rvert24 *v, const float *c, const float *at, uint32_t col)
{
    for (int q = 0; q < 4; q++) {
        v[q].x = xf32((long double)c[3 * q] + at[0]);
        v[q].y = xf32((long double)c[3 * q + 1] + at[1]);
        v[q].z = xf32((long double)c[3 * q + 2] + at[2]);
        v[q].color = col;                 /* u, v: the set-up's (not written here) */
    }
}

static uint32_t homing_color(const gxx_homing *h, float a)
{
#ifdef DE_GAME_YSF
    if (h->aimed == 1) return (rs_alpha_factor(a) & 0xff000000u) | (h->color & 0xffffffu);
#endif
    (void)h;
    return rs_alpha_factor(a);
}

/* FUN_004a4dd0 / YSF_004e7310 (cdecl: sub 2's record callback; frame 0x7C, ebx esi edi ebp): the camera upload (0x43bb30), its render mode
 * (+0x164, 0x4e1880 unless current), its texture on stage 0 (retail's inline compare-then-set); the view's quad corners ×
 * radius (0x4a2890, var_30); the fade k = 1, or (end − t) / 30 once end − 30 ≤ t (fcompp test ah, 41h; jp: NaN keeps 1).
 * The ring walked from the head back (wrapping below 0: jns), n points; a point with whole sub-steps left: k × left / 40 at
 * 40 or below (fild; × (double)0.025f; × k — the product stays k for the later points: k is the x87 register st0 across the
 * walk), then after an earlier drawn point `prev`, segs quads at t = 1 − inv, 1 − 2 inv … (inv = 1 / (segs + 1), each t a
 * float) on the lerp point → prev at t (each lerp a float; retail recomputes it per corner, alike), alpha (prev's k − k) × t
 * + k (the difference a qword temporary); then its own quad at the point, alpha k; prev's k = the point's before the × left
 * / 40. Colours: rs_alpha_factor — retail ors the set-up's colour's low 24 bits (+0x170) in and then 0xFFFFFF: white. Any
 * vertices: shader pair 17 / VB 1 (0x4dad00), ring-locked (0x4e0ee0; the start slot var_60: the last drawn point's k bits,
 * or segs + 1 before any, until the lock writes it), copied from the block +0x1B4, unlocked (0x4e0df0), index buffer 2
 * (0x4d99c0) and DrawIndexedPrimitive(TRIANGLELIST, start, 0, nv, 0, nv / 2); a failed lock: nothing */
void xx_homing_draw(drawrec *r, gxx *o)
{
    (void)r;
    const gxx_homing *h = &o->u.homing;
    rs_upload_camera();
    if (g_rs->mode != h->mode) rs_select(h->mode);
    if (g_rs->tex[0] != h->tex) {
        g_rs->tex[0] = h->tex;
        IDirect3DDevice9_SetTexture(DEV, 0, (IDirect3DBaseTexture9 *)(uintptr_t)h->tex);
    }
    float c[12];                                                        /* var_30 */
    view_corners_scaled(c, 12, h->radius);
    float k = 1.0f;                                                     /* var_7C → the x87 register */
    if ((long double)h->end - 30.0 <= h->t)                             /* .rdata 0x530988: fcompp, test ah, 41h; jp */
        k = xf32(((long double)h->end - h->t) * 0x1.111112p-5);         /* .rdata 0x531598 (double)(1/30.f) */
    float prevk = 0.0f;                                                 /* var_6C */
    const gxx_trailpt *prev = NULL;                                     /* ecx */
    uint32_t nv = 0;                                                    /* var_78 / edi */
    const float inv = xf32(1.0L / u2ld(h->segs + 1));                   /* var_64: fild (+ 2^32 below 0), fdivr 1 */
    uint32_t start = h->segs + 1;                                       /* var_60 */
    uint32_t idx = h->head;                                             /* var_74 / edx */
    rvert24 *verts = (rvert24 *)h->verts;
    for (uint32_t j = 0; j < h->n; j++) {                               /* var_68; n re-read each pass */
        const gxx_trailpt *p = &h->ring[idx];
        const uint32_t left = p->left;
        if (left) {
            const float k0 = k;                                         /* fst var_60 */
            start = fbits(k0);
#ifdef DE_GAME_YSF
            if (h->aimed == 1) {                                        /* one fade for the whole trail */
                k = 1.0f;
                if ((long double)h->end - 60.0 <= h->t) k = xf32(((long double)h->end - h->t) * 0x1.111112p-6);
            } else
#endif
            if ((int32_t)left <= 40)                                    /* cmp 28h; jg (signed) */
                k = xf32((long double)k * ((long double)(int32_t)left * 0x1.99999ap-6));   /* .rdata 0x52fd50 */
            if (prev && h->segs) {
                volatile double dk = (long double)prevk - k;            /* var_5C: fsub st, st(1); fstp qword */
                float t = 1.0f;                                         /* var_7C: fld1 → the register */
                for (uint32_t s = 0; s < h->segs; s++) {                /* var_70 */
                    t = xf32((long double)t - inv);
                    float at[3];                                        /* var_54 */
                    at[0] = xf32(((long double)prev->pos[0] - p->pos[0]) * t + p->pos[0]);
                    at[1] = xf32(((long double)prev->pos[1] - p->pos[1]) * t + p->pos[1]);
                    at[2] = xf32(((long double)prev->pos[2] - p->pos[2]) * t + p->pos[2]);
                    const float a = xf32((long double)dk * t + k);      /* var_6C */
                    homing_quad(&verts[nv], c, at, homing_color(h, a)); /* + 1.0 (.rdata 0x52c080) a float, its bits */
                    nv += 4;
                }
            }
            homing_quad(&verts[nv], c, p->pos, homing_color(h, k));     /* fld qword 1.0; fadd k */
            nv += 4;
            prevk = k0;                                                 /* var_60 → var_6C */
            prev = p;
        }
        const int32_t i = (int32_t)idx - 1;                             /* sub edx, 1; jns */
        idx = i < 0 ? h->n - 1 : (uint32_t)i;
    }
    if (!nv) return;
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
#ifdef DE_GAME_YSF
    if (!vb24_put(vb, nv, h->verts, &start)) return;
#else
    void *dst = d3dvbuf_lock_ring(vb, nv, &start, 24u * vb->pos, 24u * nv);
    if (!dst) return;
    memcpy(dst, h->verts, 24u * nv);
    d3dvbuf_unlock(vb);
#endif
    rs_set_indices_2();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, nv, 0, nv >> 1);
}

/* ---- sub 7 ---- */

/* FUN_004a3980 / YSF_004eb4f0 (sub 7: an actor's sprite frozen at a mesh's node; `and esp, ~0Fh`): with the mesh (0x43eba0) and its node
 * (0x48eda0), its position the node's matrix × at (D3DXVec3Transform); drawing, q = (x, y − base + spr_y, z) pulled toward
 * the eye by the channel's depth bias + unk_184 along the view's forward (view_t row 2) — within the frustum (a 3.0 sphere,
 * 0x427720): the frame at +0x60 = the view's yaw rotation × translation(q), the channel faced by its yaw (0x403a70) and
 * uploaded (0x4024a0), its quad built (0x4025b0: skew unk_664, white, the first texture, scale 1), the sequence taken
 * (0x5e27b4, before the record), its type-2 record on layer 11 (mode 0x4741, the channel's first texture, the eye distance
 * from pos) */
void xx_sprite_update(gxx *o)
{
    gxx_sprite7 *s = (gxx_sprite7 *)(void *)&o->u;
    gxx_mesh *m = mesh_find(s->mesh);
    if (m) {
        const D3DXMATRIX *nm = mesh_node(m, s->node);
        if (nm) {
            D3DXVECTOR4 v;                                              /* var_50 */
            D3DXVec3Transform(&v, (const D3DXVECTOR3 *)(const void *)s->at, nm);
            o->pos[0] = v.x;
            o->pos[1] = v.y;
            o->pos[2] = v.z;
        }
    }
    if (!*g_gxx.follow) return;
    float q[3];                                                         /* var_50.. (body + 0x14) */
    q[0] = o->pos[0];
    q[1] = xf32(((long double)o->pos[1] - s->base) + s->spr_y);
    q[2] = o->pos[2];
    const float b = xf32((long double)chan_bias(s->chan) + s->unk_184); /* var_58 */
    const float fx = xf32((long double)g_view->view_t._31 * b);         /* 0x5da7a0 [3] */
    const float fy = xf32((long double)g_view->view_t._32 * b);
    const float fz = xf32((long double)b * g_view->view_t._33);
    q[0] = xf32((long double)q[0] - fx);
    q[1] = xf32((long double)q[1] - fy);
    q[2] = xf32((long double)q[2] - fz);
    if (!rs_frustum_sphere(q, 3.0f)) return;                            /* .rdata 0x531298 */
    D3DXMATRIX T;                                                       /* var_40 */
    D3DXMatrixTranslation(&T, q[0], q[1], q[2]);
    D3DMATRIX *world = frame60(o);
    D3DXMatrixMultiply((D3DXMATRIX *)world, (const D3DXMATRIX *)&g_view->yaw_rot, &T);
    chan_face(s->chan, s->yaw);
    chan_upload(s->chan);
    chan_quad(s->chan, s->verts, SPR_SKEW, 0xffffffffu, 0, 0, 1.0f);
    const float dx = xf32((long double)g_view->eye[0] - o->pos[0]);
    const uint32_t seq = g_rspecial->seq;
    const float dy = xf32((long double)g_view->eye[1] - o->pos[1]);
    const float dz = xf32((long double)g_view->eye[2] - o->pos[2]);
    g_rspecial->seq = seq + 1;
    const uint32_t tex = (uint32_t)(uintptr_t)s->chan->tex[0].tex;     /* var_60 */
    drawrec_quad *r = draw_alloc(11, 2, 28);
    if (!r) return;
    r->h.key0 = (int32_t)(seq & 0xffffffu);
    r->h.key1 = crt_ftol((((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
    r->mode = 0x4741;
    r->world = world;
    r->tex = tex;
    r->verts = s->verts;
}

/* ---- sub 9 ---- */

/* sub 9's visibility test (0x4ab471..0x4ab65e): its point through m880 (D3DXVec3Transform), × 1/w (a float; each a float),
 * pulled 4% toward the backbuffer's centre (half sizes fild'd unsigned) — off the backbuffer (either coordinate truncated
 * to 64 bits, its low dword unsigned ≥ the size): hidden; else each 4th whole sub-step shown unless the ray from the eye to
 * 0.75 short of it (0x403940's length; cast 0x437bd0) hits */
static void glow_test(gxx_glow *g)
{
    D3DXVECTOR4 h;                                                      /* var_13C (body + 0x44) */
    D3DXVec3Transform(&h, (const D3DXVECTOR3 *)(const void *)g->p, (const D3DXMATRIX *)&g_view->m880);
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;   /* 0x5da4e0 / 0x5da4e4 */
    const float rw = xf32(1.0L / (long double)h.w);
    h.w = rw;
    h.x = xf32((long double)rw * h.x);
    h.y = xf32((long double)rw * h.y);
    h.z = xf32((long double)rw * h.z);
    const float hw = xf32(u2ld(bw >> 1)), hh = xf32(u2ld(bh >> 1));
    const long double K = 0x1.eb851ep-1;                                /* .rdata 0x534cb0 (double)0.96f */
    const float sx = xf32((long double)hw + ((long double)h.x - hw) * K);
    const float sy = xf32(((long double)h.y - hh) * K + hh);
    if ((uint32_t)(int64_t)sx >= bw || (uint32_t)(int64_t)sy >= bh) {   /* fistp qword (chop): jae */
        g->hidden = 1;
        return;
    }
    if (g->tick & 3) return;
    g->hidden = 0;
    float d[3], e[3], q[3], dir[3];                                     /* var_154, var_160, var_154, var_134 */
    d[0] = xf32((long double)g_view->eye[0] - g->p[0]);
    d[1] = xf32((long double)g_view->eye[1] - g->p[1]);
    d[2] = xf32((long double)g_view->eye[2] - g->p[2]);
    const float k = xf32(0.75L / (long double)vec3_length(d));          /* fdivr .rdata 0x52f928 */
    e[0] = xf32((long double)d[0] * k);
    e[1] = xf32((long double)d[1] * k);
    e[2] = xf32((long double)k * d[2]);
    q[0] = xf32((long double)g->p[0] + e[0]);
    q[1] = xf32((long double)g->p[1] + e[1]);
    q[2] = xf32((long double)e[2] + g->p[2]);
    dir[0] = xf32((long double)q[0] - g_view->eye[0]);
    dir[1] = xf32((long double)q[1] - g_view->eye[1]);
    dir[2] = xf32((long double)q[2] - g_view->eye[2]);
    gray ray;                                                           /* var_C8 */
    ray_init(&ray, g_view->eye, dir);
    if (ray_cast_c(&ray)) g->hidden = 1;
}

/* FUN_004ab420 / YSF_004ed170 (sub 9: a lamp's halo; `and esp, ~0Fh`, a /GS cookie): unfrozen — on a whole sub-step tick + 1 (signed; 0 at
 * period) and the visibility test (glow_test); hidden, vis down 0.065 × the step to 0 (0 < vis first, NaN none), shown up
 * 0.15 × the step to 1 (1 > vis first) —; drawing, u = tick / (period / 2) (the halving toward zero; above 1: 2 − u), r =
 * (pulse × u + size) × vis, the quad's corners (± c ± s, c / s = fcos / fsin(2 × the eye distance × 2π/256) × r), the
 * colours' alpha alpha × vis (the float-bits factor) over vertex 0's colour, the frame at +0x20 = the view's yaw rotation ×
 * translation(its point 0.75 toward the eye); its type-2 record on layer 11 (the sequence taken with the record, mode 0xC1,
 * its texture) */
void xx_glow_update(gxx *o)
{
    gxx_glow *g = &o->u.glow;
    if (!*g_gxx.paused) {
        if (*g_gxx.whole) {
            if (++g->tick >= g->period) g->tick = 0;                    /* jl */
            glow_test(g);
        }
        if (g->hidden) {
            if (0.0f < g->vis) {                                        /* fldz; fcom vis: test ah, 5; jp */
                const float d = xf32((long double)g_pacer_cfg->step * 0x1.0a3d70p-4);   /* .rdata 0x530ff8 (double)0.065f */
                const float v = xf32((long double)g->vis - d);
                g->vis = v;
                if (v < 0.0f) g->vis = 0.0f;                            /* fcomp: test ah, 5; jp */
            }
        } else if (1.0f > g->vis) {                                     /* fld1; fcom vis: test ah, 41h; jne */
            const float d = xf32((long double)g_pacer_cfg->step * 0x1.333334p-3);   /* .rdata 0x52fe98 (double)0.15f */
            const float v = xf32((long double)d + g->vis);
            g->vis = v;
            if (v > 1.0f) g->vis = 1.0f;                                /* fcomp v, 1: test ah, 41h; jne */
        }
    }
    if (!*g_gxx.follow) return;
    const int32_t half = g->period / 2;                                 /* cdq; sub; sar */
    float u = xf32((long double)g->tick / (long double)half);           /* fild; fidiv */
    if (u > 1.0f) u = xf32(2.0L - u);                                   /* fcom 1: test ah, 41h; jne; fsubr .rdata 0x52e900 */
    float d[3];                                                         /* var_154 */
    d[0] = xf32((long double)g_view->eye[0] - g->p[0]);
    d[1] = xf32((long double)g_view->eye[1] - g->p[1]);
    d[2] = xf32((long double)g_view->eye[2] - g->p[2]);
    const float len = vec3_length(d);                                   /* var_170 */
    const float r = xf32(((long double)g->pulse * u + g->size) * g->vis);
    const float ang = xf32(((long double)len + len) * 0x1.921fb6p-6);   /* .rdata 0x52feb0 (double)(float)(2π/256) */
    const float c = xf32(x87_fcos(ang) * r);                            /* 0x4a12d0 (stdcall: fld; fcos) */
    const float s = xf32(x87_fsin(ang) * r);                            /* 0x4a12c0 */
    const float nc = xf32(-(long double)c), ns = xf32(-(long double)s); /* fchs */
    g->v[0].x = xf32((long double)nc - ns);
    g->v[0].y = xf32((long double)s + c);
    const float t1 = xf32((long double)nc - s);
    g->v[1].x = t1;
    g->v[1].y = xf32((long double)s - c);
    g->v[2].x = xf32((long double)c - ns);
    const float t2 = xf32((long double)c - s);
    g->v[2].y = t2;
    g->v[3].x = t2;
    g->v[3].y = t1;
    const float ka = xf32((long double)g->alpha * g->vis);
    const uint32_t kb = fbits(xf32((long double)ka + 1.0));             /* .rdata 0x52c080 */
    const uint32_t A = kb << 9 | (uint32_t)-(int32_t)(kb >> 30);
    const uint32_t col = ((A ^ g->v[0].d0) & 0xffffffu) ^ A;
    g->v[3].d0 = col;
    g->v[2].d0 = col;
    g->v[1].d0 = col;
    g->v[0].d0 = col;
    const float k = xf32(0.75L / (long double)len);                     /* fdivr .rdata 0x52f928 */
    float e[3], q[3];                                                   /* var_168, var_134 */
    e[0] = xf32((long double)k * d[0]);
    e[1] = xf32((long double)k * d[1]);
    e[2] = xf32((long double)k * d[2]);
    q[0] = xf32((long double)g->p[0] + e[0]);
    q[1] = xf32((long double)g->p[1] + e[1]);
    q[2] = xf32((long double)e[2] + g->p[2]);
    D3DXMATRIX T;                                                       /* var_128 */
    D3DXMatrixTranslation(&T, q[0], q[1], q[2]);
    D3DMATRIX *world = frame20(o);
    D3DXMatrixMultiply((D3DXMATRIX *)world, (const D3DXMATRIX *)&g_view->yaw_rot, &T);
    drawrec_quad *rq = draw_alloc(11, 2, 28);
    if (!rq) return;
    const uint32_t seq = g_rspecial->seq;
    g_rspecial->seq = seq + 1;
    rq->h.key0 = (int32_t)(seq & 0xffffffu);
    rq->h.key1 = crt_ftol((((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]) * 10000.0);   /* .rdata 0x531250 */
    rq->mode = 0xc1;
    rq->world = world;
    rq->tex = g->tex;
    rq->verts = g->v;
}

/* ---- sub 10 ---- */

/* FUN_00426eb0 (Felghana: inlined; thiscall on a GoEffect, retn 8): +0x168 = owner, +0x17C = id (its hit id) */
void fx_owner_set(void *fx, void *owner, uint32_t id)
{
    const uint32_t a = (uint32_t)(uintptr_t)owner;
    memcpy((uint8_t *)fx + 0x168, &a, 4);
    memcpy((uint8_t *)fx + 0x17c, &id, 4);
}

/* sub 10's whole sub-step past its count (0x4af45d..0x4af912). The ground ray from 1.1 above it down 2.6 (the function
 * static 0x5b9060, set once; cast 0x437bd0): on it — above it (0 < d, NaN not) pos.y and floor_y the hit's —, vy 0 (retail
 * stores d, then −0.75 below it, then 0); off it vy −0.75. The water ray from 10 higher down to 0.5 below it (cast 0x437970):
 * the count − 2 more, vy at least −0.125, under it 1 below the surface (its pos.y < the hit's − 1, NaN not). On cool's odd
 * counts over the ground, a floor decal GoXx (sub 4, 0x4aa2c0: list random_u32's top half % 3, mode 0x24641, 0xA0403010,
 * at its x, z 0.25 over the hit, a random_range(−π, π) turn, radius 1.5 × f7, 180). Cool down to 0, then i12 again: over
 * the water ripples at the surface 0.15 up (0.66667 × f7, a turned 1.75 × f7 along ang); effect i11 at it (turned −π/2 −
 * ang, scale f7, under, the side owner ≠ the player, its stats, atk_add, +0x13C, 0, 0, 1) told the owner and atk_id
 * (0x426eb0); the ray from the last such point 0.75 up to it (cast 0x437bd0) hitting: dead (1), else that point = pos */
static int blow_step(gxx *o)
{
    gxx_blow *b = &o->u.blow;
    float p[3];                                                         /* var_2B8 (body + 0x1C) */
    p[0] = o->pos[0];
    p[1] = xf32((long double)o->pos[1] + 0x1.19999ap+0);                /* .rdata 0x530fe0 (double)1.1f */
    p[2] = o->pos[2];
    if (!(*g_gxx2.blow_guard & 1)) {
        *g_gxx2.blow_guard |= 1;
        g_gxx2.blow_down[0] = 0.0f;
        g_gxx2.blow_down[1] = -0x1.4ccccc0p+1f;                         /* .rdata 0x534d2c −2.6f */
        g_gxx2.blow_down[2] = 0.0f;
    }
    gray ra;                                                            /* var_190 (body + 0x144) */
    ray_init(&ra, p, g_gxx2.blow_down);
    const uint8_t ground = ray_cast_c(&ra);                             /* var_2B9 */
    if (ground) {
        const float d = xf32((long double)ra.hit[1] - o->pos[1]);
        if (0.0f < d) {                                                 /* fldz; fcom d: test ah, 5; jp */
            b->floor_y = ra.hit[1];
            o->pos[1] = ra.hit[1];
        }
        b->vy = 0.0f;
    } else {
        b->vy = -0.75f;                                                 /* .rdata 0x52fd60 */
    }
    p[1] = xf32((long double)p[1] + 10.0);                              /* .rdata 0x52eb30 */
    float dir[3];                                                       /* var_2A0 (body + 0x34) */
    dir[0] = 0.0f;
    dir[1] = xf32(((long double)o->pos[1] - p[1]) - 0.5);               /* .rdata 0x52dab8 */
    dir[2] = 0.0f;
    gray rb;                                                            /* var_250 (body + 0x84) */
    ray_init(&rb, p, dir);
    const uint8_t water = ray_cast_b(&rb);                              /* var_2BA */
    int32_t under = 0;                                                  /* ebx */
    if (water) {
        b->n -= 2;
        if (-0.125f > b->vy) b->vy = -0.125f;                           /* fcom vy: test ah, 41h; jne — .rdata 0x531574 */
        if ((long double)o->pos[1] < (long double)rb.hit[1] - 1.0) under = 1;   /* .rdata 0x52c080: fcompp; test ah, 5; jp */
    }
    if ((b->cool & 1) && ground) {
        gxx *x = xx_alloc();
        if (x) {
            gxx_floor_spec sp;                                          /* var_27C (body + 0x58) */
            memset(&sp, 0, sizeof sp);
            sp.list = (random_u32() >> 16) % 3u;
            sp.mode = 0x24641;
            sp.rgba = 0xa0403010u;
            sp.at[0] = o->pos[0];
            sp.at[1] = xf32((long double)ra.hit[1] + 0.25);             /* .rdata 0x52ec78 */
            sp.at[2] = o->pos[2];
            sp.angle = random_range(-0x1.921fb6p+1f, 0x1.921fb6p+1f);   /* .rdata 0x5336b4 / 0x5312b4 */
            sp.end = 180.0f;                                            /* .rdata 0x5308c4 */
            sp.radius = xf32((long double)b->f7 * 1.5);                 /* .rdata 0x52fde8 */
            g_gxx2_calls.blow_floor(x, &sp);
        }
    }
    if (b->cool) {
        b->cool--;
        return 0;
    }
    b->cool = (uint32_t)b->i12;
    if (water) {
        float q[3];                                                     /* var_2BC (body + 0x28) */
        q[0] = rb.hit[0];
        q[1] = xf32((long double)rb.hit[1] + WATER_UP);                 /* .rdata 0x52fe98 */
        q[2] = rb.hit[2];
        ripple_spawn(q, xf32((long double)b->f7 * 0x1.5555c6p-1), 0x100);   /* .rdata 0x534d00 (double)0.66667f */
        ripple_spawn_turned(q, xf32((long double)b->f7 * 1.75), b->ang, 0x100);   /* .rdata 0x531458 */
    }
    float rot[3], scale[3];                                             /* var_29C, var_2A8 */
    rot[0] = 0.0f;
    rot[1] = xf32(-HALF_PI - (long double)b->ang);                      /* fsubr .rdata 0x52ff08 */
    rot[2] = 0.0f;
    scale[0] = b->f7;
    scale[1] = b->f7;
    scale[2] = b->f7;
    void *fx = g_gxx2_calls.fx_blow(b->i11, o->pos, rot, scale, under, b->owner != (void *)g_gxx.players[0],
                                    (const uint8_t *)o + 0xd4, o->atk_add, knock(o), 0, 0, 1);
    if (fx) fx_owner_set(fx, b->owner, b->atk_id);
    float from[3], dir2[3];                                             /* var_2B8, var_2A0 */
    dir2[0] = xf32((long double)o->pos[0] - b->at[0]);
    dir2[1] = xf32((long double)o->pos[1] - b->at[1]);
    dir2[2] = xf32((long double)o->pos[2] - b->at[2]);
    from[0] = b->at[0];
    from[1] = xf32((long double)b->at[1] + 0.75);                       /* .rdata 0x52f928 */
    from[2] = b->at[2];
    gray rc;                                                            /* var_D0 (body + 0x204) */
    ray_init(&rc, from, dir2);
    if (ray_cast_c(&rc)) {
        xx_dies(o);
        return 1;
    }
    memcpy(b->at, o->pos, 12);
    return 0;
}

/* FUN_004af3e0 / YSF_004f36b0 (sub 10: a blow running along the ground; an SEH frame for its function static, a /GS cookie): unfrozen — on
 * a whole sub-step its count down (dead at ≤ 0, signed), then blow_step (dead: nothing more) —; it moves by f3 × the step
 * along (c, vy, s) (s a float); drawing, its light (sub 20) follows it */
void xx_blow_update(gxx *o)
{
    gxx_blow *b = &o->u.blow;
    if (*g_gxx.paused) return;
    if (*g_gxx.whole) {
        b->n--;
        if ((int32_t)b->n <= 0) { xx_dies(o); return; }                /* jg */
        if (blow_step(o)) return;
    }
    const float s = xf32((long double)b->f3 * g_pacer_cfg->step);
    o->pos[0] = xf32((long double)b->c * s + o->pos[0]);
    o->pos[2] = xf32((long double)b->s * s + o->pos[2]);
    o->pos[1] = xf32((long double)s * b->vy + o->pos[1]);
    if (*g_gxx.follow && b->light) memcpy(b->light->pos, o->pos, 12);
}

/* ---- sub 12 ---- */

/* sub 12's ripples (0x4af278..0x4af38e): the ray from h above it down h (cast 0x437970) hitting with it over 1 below the
 * surface (pos.y < the hit's − 1, NaN not): at a random point of the 0..0.6 ring about the hit (0x449c30), 0.15 above it,
 * a ripple 2.5 and a turned one 3.25 at random_f × 2π */
static void wade_ripples(gxx *o)
{
    gxx_wade *w = &o->u.wade;
    float p[3], dir[3];                                                 /* var_DC (body + 4), var_CC (body + 0x14) */
    p[0] = o->pos[0];
    p[1] = xf32((long double)w->h + o->pos[1]);
    p[2] = o->pos[2];
    dir[0] = 0.0f;
    dir[1] = xf32(-(long double)w->h);                                  /* fchs */
    dir[2] = 0.0f;
    gray r;                                                             /* var_C4 (body + 0x20) */
    ray_init(&r, p, dir);
    if (!ray_cast_b(&r)) return;
    if (!((long double)o->pos[1] < (long double)r.hit[1] - 1.0)) return;   /* .rdata 0x52c080: fcompp; test ah, 5; jp */
    rand_ring_xz(&p[0], &p[2], 0.0f, 0x1.333334p-1f);                   /* .rdata 0x5313f4 0.6f */
    p[0] = xf32((long double)p[0] + r.hit[0]);
    p[2] = xf32((long double)p[2] + r.hit[2]);
    p[1] = xf32((long double)r.hit[1] + WATER_UP);                      /* .rdata 0x52fe98 */
    ripple_spawn(p, 2.5f, 0x100);                                       /* .rdata 0x530cb8 */
    const float a = xf32((long double)random_f() * TWO_PI);             /* var_D0 */
    ripple_spawn_turned(p, 3.25f, a, 0x100);                            /* .rdata 0x534d28 */
}

/* FUN_004af1c0 / YSF_004f32b0 (sub 12: ripples where its owner wades; a /GS cookie): unfrozen — on a whole sub-step dead past frames
 * (unsigned); n + 1, from the 7th its owner's position, and each 7th after (cool) with the owner under water (+0x46E) the
 * ripples (wade_ripples) —; drawing, its light (sub 20) follows it */
void xx_wade_update(gxx *o)
{
    gxx_wade *w = &o->u.wade;
    if (*g_gxx.paused) return;
    if (*g_gxx.whole) {
        if (w->n > w->frames) { xx_dies(o); return; }                  /* jbe */
        if (++w->n >= 7) {
            memcpy(o->pos, w->owner->pos, 12);
            if (w->cool) {
                w->cool--;
            } else {
                w->cool = 7;
                if (w->owner->under) wade_ripples(o);
            }
        }
    }
    if (*g_gxx.follow && w->light) memcpy(w->light->pos, o->pos, 12);
}

/* ---- sub 25 ---- */

/* FUN_004a7980 / YSF_004ef3f0 (sub 25: the floor shadow under a mesh): drawing, its scale 0.95 — with the mesh (0x43eba0) 1 − 0.1 × its
 * height over the mesh's — kept within [0.4, 0.95] (NaN kept), its record on layer 9 (keys 0, the callback 0x4a44e0) */
void xx_shade_update(gxx *o)
{
    gxx_shade25 *s = (gxx_shade25 *)(void *)&o->u;
    if (!*g_gxx.follow) return;
    s->scale = 0x1.e66666p-1f;                                          /* .rdata 0x534c28 0.95f */
    const gxx_mesh *m = mesh_find(s->mesh);
    if (m) s->scale = xf32(1.0L - ((long double)m->pos[1] - o->pos[1]) * 0x1.99999ap-4);   /* .rdata 0x52fde0 (double)0.1f */
    if (s->scale > 0x1.e66666p-1f) s->scale = 0x1.e66666p-1f;           /* fcomp .rdata 0x531098: test ah, 41h; jne */
    if (s->scale < 0x1.99999ap-2f) s->scale = 0x1.99999ap-2f;           /* fcomp .rdata 0x52fee0: test ah, 5; jp; 0x530f90 */
    drawrec_cb *r = draw_alloc(9, 0, 36);
    if (!r) return;
    r->h.key0 = 0;
    r->h.key1 = 0;
    r->fn = g_gxx2.cb_shade;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004a44e0 / YSF_004ef4b0 (cdecl: sub 25's record callback): the camera's second upload (0x4a2990); its model's first material's mode
 * (mode & ~4) | 3, the model's alpha its scale; posed at the identity (0x4e3b80: t 0, all keys) and drawn (0x4e4ee0, no
 * flags, no morph); the camera's upload back (0x43bb30, a tail jump) */
void xx_shade_draw(drawrec *r, gxx *o)
{
    (void)r;
    const gxx_shade25 *s = (const gxx_shade25 *)(const void *)&o->u;
    rs_upload_camera2();
    rmesh_ctx *m = (rmesh_ctx *)(uintptr_t)s->model;
    m->materials[0].mode = (m->materials[0].mode & ~4u) | 3u;
    m->alpha = s->scale;
    const D3DMATRIX *id = (const D3DMATRIX *)(const void *)g_identity; /* .data 0x569ae0 */
    anim_pose(m, id, id, 0.0f, 0, 0x7fffffff, 0.0f);
    rs_draw_tree_morphed(m, 0, NULL);
    rs_upload_camera();
}

/* ---- sub 27 ---- */

/* FUN_004acbb0 / YSF_004ef980 (sub 27: a falling glob carrying effect 71; a /GS cookie): unfrozen — its effect dead (alive 0): it dies;
 * landed: nothing —; it moves by v × the step (each product a float); on a whole sub-step vy − 0.0025, the ray from prev
 * along 2 × (pos − prev) (cast 0x437aa0) hitting lands it back at prev with a blood decal (0x4aaa60: 1, 0x8040FF00, 2,
 * 0x11C, 3.5, 4.5, 0.25, white); prev = pos */
void xx_glob_update(gxx *o)
{
    gxx_glob *g = &o->u.glob;
    if (*g_gxx.paused) return;
    const geffect *fx = g->fx;
    if (fx && !fx->alive) { xx_dies(o); return; }
    if (g->landed) return;
    const float step = g_pacer_cfg->step;
    const float mx = xf32((long double)o->vel[0] * step);
    const float my = xf32((long double)o->vel[1] * step);
    const float mz = xf32((long double)step * o->vel[2]);
    o->pos[0] = xf32((long double)o->pos[0] + mx);
    o->pos[1] = xf32((long double)my + o->pos[1]);
    o->pos[2] = xf32((long double)o->pos[2] + mz);
    if (!*g_gxx.whole) return;
    o->vel[1] = xf32((long double)o->vel[1] - 0x1.47ae14p-9);           /* .rdata 0x533240 (double)0.0025f */
    float d[3], dir[3];                                                 /* var_D4, var_C8 */
    d[0] = xf32((long double)o->pos[0] - g->prev[0]);
    d[1] = xf32((long double)o->pos[1] - g->prev[1]);
    d[2] = xf32((long double)o->pos[2] - g->prev[2]);
    dir[0] = xf32((long double)d[0] * 2.0);                             /* .rdata 0x52e900 */
    dir[1] = xf32((long double)d[1] * 2.0);
    dir[2] = xf32(2.0L * d[2]);
    gray ray;                                                           /* var_BC */
    ray_init(&ray, g->prev, dir);
    if (ray_cast_a(&ray)) {
        g->landed = 1;
        memcpy(o->pos, g->prev, 12);
        g_gxx2_calls.glob_blood(1, 0x8040ff00u, 2, 0x11c, 3.5f, 4.5f, o->pos, 0.25f, 0, 1);   /* .rdata 0x532728, 0x53132c, 0x52d66c */
    }
    memcpy(g->prev, o->pos, 12);
}

/* ---- sub 28 ---- */

/* sub 28's mist (0x4acef7..0x4ad193): a point k = random_range(0.5, 0.55) of the way from the eye to the look-at; one
 * GoXx (none: nothing) set up as sub 0 (0x4a1390) from a spec — image texture 47, mode 0x46C1, layer 11, 0x40FFFFFF, at a
 * random point of the 0.25..5.5 ring about it (random_f × 2π − π/2 by the 256-step table), v (0.001, −0.01, −0.001), end 10
 * + random_mod(5), keys 0 / 5, alphas 0, 1, 0, 0, sizes 4, 4, 4.2, 4.4 — its uv rectangle × 4 */
static void ripples_mist(void)
{
    const float k = random_range(0.5f, 0x1.19999ap-1f);                 /* .rdata 0x52c64c / 0x530f64 (var_14C) */
    const rview *v = g_view;
    float p[3];                                                         /* var_148 (body + 0x10) */
    p[0] = xf32((long double)v->eye[0] + ((long double)v->at[0] - v->eye[0]) * k);
    p[1] = xf32(((long double)v->at[1] - v->eye[1]) * k + v->eye[1]);
    p[2] = xf32(((long double)v->at[2] - v->eye[2]) * k + v->eye[2]);
    gxx_drift_spec sp;                                                  /* var_13C (body + 0x1C) */
    memset(&sp, 0, sizeof sp);
    sp.key = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_MIST];
    sp.mode = 0x46c1;
    sp.layer = 11;
#ifdef DE_GAME_YSF
    sp.rgba = 0x80ffffffu;
#else
    sp.rgba = 0x40ffffffu;
#endif
    sp.k2 = 5.0f;                                                       /* .rdata 0x5312dc */
    sp.size[0] = 4.0f;                                                  /* .rdata 0x52fbc8 */
    sp.size[1] = 4.0f;
    sp.size[2] = 0x1.0ccccc0p+2f;                                       /* .rdata 0x534cc4 4.2f */
    sp.size[3] = 0x1.19999ap+2f;                                        /* .rdata 0x534cc0 4.4f */
    sp.alpha[1] = 1.0f;
    for (uint32_t i = 0; i < 1; i++) {                                  /* (retail's do … while (count == 0)) */
        gxx *x = xx_alloc();
        if (!x) return;
        const float a = xf32((long double)random_f() * TWO_PI);
        const float a2 = xf32((long double)a - HALF_PI);
        const uint32_t idx = (uint32_t)crt_ftol((long double)a2 * K256);
        const float cs = g_cos256[idx & 0xffu], sn = g_cos256[(idx - 64u) & 0xffu];
        const float r = random_range(0.25f, 5.5f);                      /* .rdata 0x52d66c / 0x531328 */
        sp.pos[0] = xf32((long double)r * cs + p[0]);
        sp.pos[2] = xf32((long double)r * sn + p[2]);
        sp.pos[1] = p[1];
        sp.vel[0] = 0x1.0624dep-10f;                                    /* .rdata 0x5311f0 0.001f */
        sp.vel[2] = -0x1.0624dep-10f;                                   /* .rdata 0x531450 */
        sp.vel[1] = -0x1.47ae14p-7f;                                    /* .rdata 0x531a48 −0.01f */
        sp.end = xf32(u2ld(random_mod(5)) + 10.0);                      /* .rdata 0x52eb30 */
        xx_drift_setup(x, &sp);
        for (int j = 0; j < 4; j++) {
            x->u.drift.v[j].u = xf32((long double)x->u.drift.v[j].u * 4.0);   /* .rdata 0x52e8e8 */
            x->u.drift.v[j].v = xf32((long double)x->u.drift.v[j].v * 4.0);
        }
    }
}

/* FUN_004acd60 / YSF_004efb70 (Felghana: eight points about the player a call, not the record's one) (sub 28: ripples over the water about a point; an SEH frame, a /GS cookie): on whole unfrozen sub-steps a
 * delay counts down; then dead once count runs out (n ≥ count, unsigned); n + 1; with a live GoMesh (its model kept at
 * +0x180), the ray from 25 above the point down 50 (.data 0x5677cc; cast 0x437970) hitting: nrip ripples (0.5) at random
 * points of the 0..8 ring about the hit, 0.15 above it; each 4th the mist (ripples_mist) */
void xx_ripples_update(gxx *o)
{
    gxx_ripples *w = &o->u.ripples;
    if (*g_gxx.paused || !*g_gxx.whole) return;
    if (w->delay) {
        w->delay--;
        return;
    }
    if (w->n >= w->count) { xx_dies(o); return; }                      /* jb */
    w->n++;
    gxx_mesh *const *live = (gxx_mesh *const *)g_gobj.pool[GP_MESH].live;   /* 0x559ef0 */
    if (!live[0]) return;
#ifdef DE_GAME_YSF
    w->model = live[0]->model;
    for (int k = 0; k < 8; k++) {
        float p[3];
        p[0] = random_range(-12.5f, 12.5f);
        p[2] = random_range(-12.5f, 12.5f);
        const gplayer *pl = g_gxx.players[0];
        p[0] = xf32((long double)p[0] + pl->pos[0]);
        p[1] = xf32((long double)pl->pos[1] + 25.0);
        p[2] = xf32((long double)p[2] + pl->pos[2]);
        gray ray;
        ray_init(&ray, p, g_gxx.down);
        if (!ray_cast_c(&ray)) continue;
        for (uint32_t i = 0; i < w->nrip; i++) {
            rand_ring_xz(&p[0], &p[2], 0.0f, 0.75f);
            p[0] = xf32((long double)p[0] + ray.hit[0]);
            p[2] = xf32((long double)p[2] + ray.hit[2]);
            p[1] = xf32((long double)ray.hit[1] + WATER_UP);
            ripple_spawn(p, 0.5f, 0x100);
        }
    }
#else
    float p[3];                                                         /* var_150 (body + 0x10) */
    p[0] = w->at[0];
    p[1] = xf32((long double)w->at[1] + 25.0);                          /* .rdata 0x52dd18 */
    p[2] = w->at[2];
    w->model = live[0]->model;
    gray ray;                                                           /* var_D8 (body + 0x88) */
    ray_init(&ray, p, g_gxx.down);
    if (ray_cast_b(&ray))
        for (uint32_t i = 0; i < w->nrip; i++) {
            rand_ring_xz(&p[0], &p[2], 0.0f, 8.0f);                     /* .rdata 0x52d628 */
            p[0] = xf32((long double)p[0] + ray.hit[0]);
            p[2] = xf32((long double)p[2] + ray.hit[2]);
            p[1] = xf32((long double)ray.hit[1] + 0x1.333334p-3);       /* .rdata 0x52fe98 (double)0.15f */
            ripple_spawn(p, 0.5f, 0x100);                               /* .rdata 0x52c64c */
        }
#endif
    if (w->n & 3) return;
    ripples_mist();
}

/* FUN_004a2600 / YSF_004efb20: sub 28 (+0x12), the set-ups' count (0x5b9018) up, the record's 6 dwords to +0x160 (EAX the last) */
uint32_t xx_ripples_setup(gxx *o, const uint32_t rec[6])
{
    o->sub = 28;
    (*g_gxx2.ripples_n)++;
    memcpy(&o->u, rec, 24);
    return rec[5];
}

/* sub 30's fields (+0x160): the model's id (g_models by id − 1: .data 0x577d30), the life in frames (unsigned), the frames
 * run, the fade (the draw's alpha) */
typedef struct gxx_fade30 { uint32_t model, life; float t, fade; } gxx_fade30;

/* FUN_004a7a90 / YSF_004f10e0 (sub 34 there): unfrozen — t += the sub-step (a float), past its life (truncated, unsigned: jb) dead (+0x11 bit 1, +0xA0 bit 7
 * off); else with the sub-step drawing: fade 1 − t / life (fild, + 2^32 when negative), a layer-11 record (36 bytes): key0
 * the model's first material's texture, key1 10000 × the squared distance to the eye by components truncated to even
 * (ftol, then /2·2), the callback 0x4a4750 on it */
void xx_fade_update(gxx *o)
{
    gxx_fade30 *s = (gxx_fade30 *)(void *)&o->u;
    if (!*g_gxx.paused) {
        const float t = xf32((long double)s->t + (long double)g_pacer_cfg->step);   /* fadd m32 0x56a030; fstp m32 */
        s->t = t;
#ifdef DE_GAME_YSF
        const uint32_t whole = (uint32_t)(int64_t)t;                    /* fistp qword: the low half */
#else
        const uint32_t whole = (uint32_t)crt_ftol(t);
#endif
        if (whole >= s->life) {                         /* fnstcw / or 0C00h / fistp: truncation */
            o->state |= 2;
            o->flags &= ~0x80u;
            return;
        }
    }
    if (!*g_gxx.follow) return;
    long double life = (long double)(int32_t)s->life;
    if ((int32_t)s->life < 0) life += 0x1p32;                           /* fadd .rdata 0x52dd58 (2^32) */
    s->fade = xf32(1.0L - (long double)s->t / life);
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    const float dx = xf32((long double)g_view->eye[0] - o->pos[0]);
    const float dy = xf32((long double)g_view->eye[1] - o->pos[1]);
    const float dz = xf32((long double)g_view->eye[2] - o->pos[2]);
    const int32_t ix = crt_ftol(dx) / 2 * 2, iy = crt_ftol(dy) / 2 * 2, iz = crt_ftol(dz) / 2 * 2;
    const rmesh_ctx *m = (g_models - 1)[s->model];
    r->h.key0 = (int32_t)m->materials->tex_a;
    r->h.key1 = (int32_t)(((uint32_t)iz * (uint32_t)iz + (uint32_t)iy * (uint32_t)iy + (uint32_t)ix * (uint32_t)ix) * 10000u);
    r->fn = g_gxx2.cb_fade;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* FUN_004a4750 / YSF_004f1250: the model posed at the object's matrices (+0x20 world, +0x60 local; t 0, every track), its alpha the fade,
 * drawn (the morphed tree, flags 0) */
void xx_fade_draw(drawrec *r, gxx *o)
{
    (void)r;
    const gxx_fade30 *s = (const gxx_fade30 *)(const void *)&o->u;
    rmesh_ctx *m = (g_models - 1)[s->model];
    anim_pose(m, (const D3DMATRIX *)(const void *)((const uint8_t *)o + 0x20), (const D3DMATRIX *)(const void *)((const uint8_t *)o + 0x60),
              0.0f, 0, 0x7fffffff, 0.0f);
    m->alpha = s->fade;
    rs_draw_tree_morphed(m, 0, NULL);
}

/* ---- sub 24 ---- */

/* FUN_004aca30 / YSF_004ef1d0 (Felghana: random_range, half as wide) (sub 24: ripples along a line; set up by 0x4a1f90, gscr_xx.c xx_s24_setup — script funcid 256): unfrozen on
 * a whole sub-step, each of the n sources (n re-read each pass) counts its wait down, or at 0 waits base + random_u32 %
 * range (an unsigned div) and spawns ripples (0x43bbc0, turned; alpha 0x80) at v = (i + 1) / (n + 1) of the way a → b (fild
 * signed / fild unsigned, a float; each lerp (b − a) × v + a a float): size the lerp of a[3] → b[3] + (random_f × 0.3 −
 * 0.15), turned yaw + (random_f × 0.4 − 0.2) (each step a float; the qwords the doubles of floats) */
void xx_line_update(gxx *o)
{
    gxx_s24 *d = (gxx_s24 *)(void *)&o->u;
    if (*g_gxx.paused || !*g_gxx.whole) return;
    uint32_t *cool = (uint32_t *)(void *)((uint8_t *)o + 0x18c);       /* d->cool (n is the script's: past 20 retail runs on) */
    for (uint32_t i = 0; i < d->n; i++) {
        if (cool[i]) { cool[i]--; continue; }
        cool[i] = random_u32() % d->range + d->base;
        const float v = xf32((long double)(int32_t)(i + 1) / u2ld(d->n + 1));   /* var_18 */
        float at[3];                                                    /* var_10 */
        at[0] = xf32(((long double)d->b[0] - d->a[0]) * v + d->a[0]);
        at[1] = xf32(((long double)d->b[1] - d->a[1]) * v + d->a[1]);
        at[2] = xf32(((long double)d->b[2] - d->a[2]) * v + d->a[2]);
        const float w = xf32(((long double)d->b[3] - d->a[3]) * v + d->a[3]);   /* var_4 */
#ifdef DE_GAME_YSF
        const float s0 = random_range(-0.15f, 0.15f);
        const float a0 = random_range(-0.2f, 0.2f);
#else
        const float r1 = xf32((long double)random_f() * 0x1.333334p-2);  /* .rdata 0x5311d8 (double)0.3f */
        const float s0 = xf32((long double)r1 - 0x1.333334p-3);          /* .rdata 0x52fe98 (double)0.15f */
        const float r2 = xf32((long double)random_f() * 0x1.99999ap-2);  /* .rdata 0x52fee0 (double)0.4f */
        const float a0 = xf32((long double)r2 - 0x1.99999ap-3);          /* .rdata 0x52feb8 (double)0.2f */
#endif
        const float a = xf32((long double)d->yaw + a0);
        const float s = xf32((long double)s0 + w);
        ripple_spawn_turned(at, s, a, 0x80);
    }
}

/* ---- sub 29 ---- */

/* FUN_004a45a0 / YSF_004f0ee0 (sub 29: a light following an actor; set up by 0x4ad1c0, geffect.c xx_target_init — effect 240's): unfrozen
 * — dead at 480 ≤ t (fcomp the qword 480 kept on the x87 stack: test ah, 1; NaN lives) — t + the step, ang + 0.075 × the step
 * (a float); the actor dead (state bit 1): dropped, else pos = its pos + (cos k, 3, sin k), k = ftol(yaw × 256/2π) (the
 * 256-step table, sin = cos (k − 64)). Drawing, point light 1 (0x436240) at pos, colour (0.4, 0.12, 0.4, 0), a 0, b 10 × the
 * strength: t × 0.02 below 50 (test ah, 5; jp: NaN on), 1 up to 150, past it (480 − t) / 230 (≥ 0: fcom test ah, 41h) */
void xx_aura_update(gxx *o)
{
    gxx_aura *s = &o->u.aura;
    if (!*g_gxx.paused) {
        if (s->t >= 480.0f) { xx_dies(o); return; }                     /* .rdata 0x52d038 */
        s->t = xf32((long double)s->t + g_pacer_cfg->step);
        const float k = xf32((long double)g_pacer_cfg->step * 0x1.333334p-4);   /* .rdata 0x530f78 (double)0.075f */
        s->ang = xf32((long double)k + s->ang);
        const gplayer *a = s->actor;
        if (a) {
            if (((const gobj *)(const void *)a)->state & 2) {
                s->actor = NULL;
            } else {
                memcpy(o->pos, a->pos, 12);
                const int32_t n = crt_ftol((long double)a->yaw * K256);
                o->pos[0] = xf32((long double)g_cos256[(uint32_t)n & 0xffu] + o->pos[0]);
                o->pos[2] = xf32((long double)g_cos256[(uint32_t)(n - 64) & 0xffu] + o->pos[2]);
                o->pos[1] = xf32((long double)o->pos[1] + 3.0);         /* .rdata 0x52ddc0 */
            }
        }
    }
    if (!*g_gxx.follow) return;
    float v = 1.0f;                                                     /* var_14 */
    if (s->t < 50.0f)                                                   /* .rdata 0x52fbe0 */
        v = xf32((long double)s->t * 0x1.47ae14p-6);                    /* .rdata 0x52ff80 (double)0.02f */
    else if (150.0f < s->t) {                                           /* .rdata 0x52f8e8 */
        v = xf32((480.0L - s->t) * 0x1.1cf06ap-8);                      /* .rdata 0x534ac8 (double)(1/230.f) */
        if (0.0f > v) v = 0.0f;
    }
    const float rgba[4] = { 0x1.99999ap-2f, 0x1.eb851ep-4f, 0x1.99999ap-2f, 0.0f };   /* .rdata 0x530f90 0.4f, 0x5310c0 0.12f */
    rs_light_set(1, o->pos, rgba, 0.0f, xf32((long double)v * 10.0));  /* .rdata 0x52eb30 */
}

#ifndef DE_GAME_YSF
/* ---- sub 32 ---- */

/* FUN_004a26e0 (sub 32: unfrozen on a whole sub-step it dies; its set-up 0x4a26c0 has no caller: no retail path makes one) */
void xx_expire_update(gxx *o)
{
    if (!*g_gxx.paused && *g_gxx.whole) xx_dies(o);
}
#endif
