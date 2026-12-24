/* gbolt.c — GoXx subs 11 (the Lightning's chain) and 13 (its bolts). See gbolt.h. x87: each retail `fstp dword` forced
 * (xf32), the float operands retail moves through fld / fstp too (fl), the dword moves as memcpy; register values long
 * double (the in-game 24-bit precision control rounds each operation alike); operand orders as retail's; compares decoded
 * as retail branches (each NaN case noted); the qword constants are the doubles of floats (hex, .rdata VA beside).
 * Retail's inlined table square roots are rgoxx.c's sqrt_tab (the same bits as 0x402460); its fsin / fcos wrappers 0x4ae760
 * / 0x4ae770 are gmath.h's x87_fsin / x87_fcos; __ftol2_sse is crt_ftol; an unsigned → x87 conversion is fild + 2^32
 * (.rdata 0x52dd58) when negative (u2ld). Every `new` is the pool's alloc (0x403680) + the constructor (0x4a12e0);
 * retail's catch (the pool's free 0x403a60) cannot run. Read from the asm (show.py --raw); no corpus scenario casts the
 * Lightning (FRONT: Ericcil's gauge never full) — reviewed instruction by instruction, unrun. */
#include "gbolt.h"
#ifdef DE_GAME_YSF
#include "ysf/xx2.h"
#include "retail_data.h"
#endif
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "d3dbuf.h"
#include "gactmove.h"
#include "gdamage.h"
#include "geffect.h"
#include "gmath.h"
#include "gobj.h"
#include "gxxnew.h"
#include "pacer.h"
#include "rdevice.h"
#include "rfx.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rscene.h"
#include "rstate.h"
#include "rview.h"
#include "rxform.h"
#include "sysapi.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline float df(const void *p) { float f; memcpy(&f, p, 4); return f; }   /* a dword read as a float */
static inline float fl(const void *p) { return xf32(df(p)); }                    /* … moved through fld / fstp */
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}

#ifdef DE_GAME_YSF
#define IMGTEX_BOLT 27                    /* .data 0x593b04 */
#else
#define IMGTEX_BOLT 26                    /* .data 0x5780c8: the bolts' */
#endif
#define DEV (g_rd->dev)

static void draw_cb(drawrec *r, uint32_t arg) { xx_bolt_draw(r, (gxx *)(uintptr_t)arg); }
static uint32_t s_light_guard;
static float s_light_rgba[4];
gbolt_refs g_gbolt = { draw_cb, &s_light_guard, s_light_rgba };
gbolt_calls g_gbolt_calls = { hit_actor, hit_object, hurt_actor };

static gxx_aim *aim_of(gxx *x) { return (gxx_aim *)(void *)x->u.raw; }
static gxx_bolt *bolt_of(gxx *x) { return (gxx_bolt *)(void *)x->u.raw; }
static void xx_dies(gxx *x) { x->state |= 2; x->flags &= ~0x80u; }
static uint8_t cls_of(const void *o) { return ((const uint8_t *)o)[0x10]; }   /* the virtual slot 0 (0x426bf0) */

/* a GoXx: the pool's slot (NULL when full) constructed */
static gxx *xx_alloc(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}

/* FUN_004c6fd0 / YSF_0050a1a0 (cdecl; AL): the ray from `from` along the unit `dir` against the sphere (c, r) — v = c − from, t = dir · v,
 * L = |v|² (each stored), r² stored over r: behind (t < 0) and outside (L > r²): 0; the squared miss h = L − t² past r²: 0
 * (NaN goes on); else out (when given) = from + dir × k, k = t − √(r² − h) from outside (r² < L), s + t from inside (or NaN)
 * — the root the table one (0x402460); 1 */
uint8_t ray_sphere(float *out, const float *from, const float *dir, const float *c, float r)
{
    const float v0 = xf32((long double)c[0] - from[0]);                 /* var_10 .. var_8 */
    const float v1 = xf32((long double)c[1] - from[1]);
    const float v2 = xf32((long double)c[2] - from[2]);
    const float r2 = xf32((long double)r * r);                          /* over the argument */
    const float t = xf32(((long double)dir[0] * v0 + (long double)dir[1] * v1) + (long double)dir[2] * v2);   /* over c */
    const float L = xf32(((long double)v0 * v0 + (long double)v1 * v1) + (long double)v2 * v2);               /* over from */
    if (t < 0.0f && L > r2) return 0;                                   /* fcom: test ah, 5; jp / test ah, 41h; jne */
    float h = xf32((long double)L - (long double)t * t);                /* over dir */
    if (h > r2) return 0;                                               /* test ah, 41h; je */
    if (!out) return 1;
    h = xf32((long double)r2 - h);
    const float s = actor_sqrt(&h);                                     /* fstp over h */
    const float k = r2 < L ? xf32((long double)t - s) : xf32((long double)s + t);   /* fcompp: test ah, 5; jp */
    const float q0 = xf32((long double)dir[0] * k);
    const float q1 = xf32((long double)dir[1] * k);
    const float q2 = xf32((long double)k * dir[2]);
    out[0] = xf32((long double)from[0] + q0);
    out[1] = xf32((long double)q1 + from[1]);
    out[2] = xf32((long double)from[2] + q2);
    return 1;
}

/* FUN_004aec40 / YSF_004f56b0 (thiscall: sub 11's fixed aim each whole sub-step of its 19): every live actor (the pool's list and count
 * taken once; flags 0x88 both set, hp ≥ 1 — NaN too) the ray from the point along the aim hits within its volume's radius
 * + 0.4 (0x4c6fd0), the hit point within 5 (squared < 25, ordered), not yet in its contact list (0x46ca80): hurt (0x46db80;
 * the record: that squared distance, the aim's angle, the two volumes) */
void aim_sweep(gxx *x)
{
    const gxx_aim *a = aim_of(x);
    gplayer *const *live = (gplayer *const *)g_gobj.pool[GP_ACTOR].live;   /* ebx */
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;                          /* var_20 */
    for (uint32_t i = 0; i < n; i++) {
        gplayer *t = live[i];
        if ((t->coll.flags & 0x88u) != 0x88u) continue;                  /* and ecx, 88h; cmp cl, 88h */
        if (1.0f > t->stats.hp) continue;                                /* fld1; fcomp: test ah, 41h; je */
        const float r = xf32((long double)t->coll.r + 0x1.99999ap-2);   /* qword 0x52fee0 (double)0.4f */
        float hit[3];                                                    /* var_C */
        if (!ray_sphere(hit, x->pos, a->dir, t->pos, r)) continue;
        const float e0 = xf32((long double)hit[0] - x->pos[0]);
        const float e1 = xf32((long double)hit[1] - x->pos[1]);
        const float e2 = xf32((long double)hit[2] - x->pos[2]);
        const float L = xf32(((long double)e0 * e0 + (long double)e1 * e1) + (long double)e2 * e2);
        if (!(L < 25.0f)) continue;                                      /* fcomp qword 0x52dd18: test ah, 5; jp */
        if (contact_seen(t, x, &((ghit_src *)x)->hit)) continue;
        gcoll_hit h;                                                     /* var_0 (esp + 0x30) */
        h.depth = L;
        h.ang = fl(&a->ang);
        h.a = &x->coll;
        h.b = &t->coll;
        g_gbolt_calls.hurt((ghit_src *)x, t, &h);                        /* 0x4aed70; EAX unread */
    }
}

/* FUN_004af9b0 / YSF_004f3c70 (thiscall, retn 4): the segment's drift (fcos, 0, fsin) × 0.01 of the angle; the angle turned ± (r × 0.9 +
 * 0.45) */
void bolt_drift(gxx *x, gxx_bolt_seg *g)
{
    gxx_bolt *b = bolt_of(x);
    g->vel[0] = xf32(x87_fcos(b->ang) * 0x1.47ae14p-7);                /* qword 0x531588 (double)0.01f */
    g->vel[2] = xf32(x87_fsin(b->ang) * 0x1.47ae14p-7);
    g->vel[1] = 0.0f;
    const float r = xf32((long double)random_f() * 0x1.ccccce0p-1);    /* qword 0x534d30; over the argument */
    const float k = xf32((long double)r + 0x1.ccccccp-2);              /* qword 0x532878 */
    b->ang = xf32((long double)b->turn * k + b->ang);
}

/* FUN_004b0510 / YSF_004f4d20 (thiscall, retn 8; EAX the block, unread): segments n − 1 .. 1 each the one before (32 bytes; its own
 * width kept, through fld / fstp; retail unrolled by 4), segment 0 at p (dwords), drifting anew (0x4af9b0), shown, its
 * pass `dim` */
void bolt_push(gxx *x, const float *p, uint8_t dim)
{
    gxx_bolt *b = bolt_of(x);
    for (int32_t k = (int32_t)b->n - 1; k > 0; k--) {                   /* cmp edx, 4; jl — signed */
        gxx_bolt_seg *g = &b->segs[k];
        const float w = fl(&g->w);
        memcpy(g, g - 1, sizeof *g);                                     /* rep movsd */
        g->w = w;
    }
    memcpy(b->segs[0].pos, p, 12);
    bolt_drift(x, &b->segs[0]);
    b->segs[0].off = 0;
    b->segs[0].dim = dim;
}

/* FUN_004afb30 / YSF_004f3e00 (thiscall, retn 4: sub 13 from the 17-dword spec; a /GS cookie, an SEH frame, __alloca_probe_16; EAX
 * unread): counted ([13]); its point a; life i28, n = segs (2 at least), new[] n segments (32 · n, the multiply's overflow
 * 0xFFFFFFFF) zeroed, branches i2c, cool 3, their reach f30 and segments i34, kept b3c, the texture; segment 0 at a with
 * w0, segment n − 1 at b with w1; the drift's angle random × (float)2π (+ 0), its turn ±1 (the generator's bit 14). Then
 * each segment i of 1 .. n − 1 (the last too) at t = i / (n − 1) (a float summed by 1 / (n − 1)): its width w0 + (w1 − w0)
 * t, its point a + (b − a) t, pushed 0.35 / |d| (d its step from the one before, unless |d| ≤ 0 or NaN) along a random unit
 * vector (2r − 1 each; its length 0: zero), drifting (0x4af9b0). The points copied (alloca 12 · n), every pass the spec's
 * byte +0x3D; each inner segment = ((p[i] + 2 p[i − 1]) + 2 p[i + 1]) × 0.2 (each stored); kept: every segment off */
void xx_bolt_setup(gxx *x, const gxx_bolt_spec *s)
{
    gxx_bolt *b = bolt_of(x);
    x->sub = 13;
    g_fxnew.xx_live[13]++;
    memcpy(x->pos, s->a, 12);
    memcpy(&b->life, &s->i28, 4);
    memcpy(&b->n, &s->segs, 4);
    if (b->n < 2u) b->n = 2;                                            /* jae: unsigned */
    const uint64_t bytes = (uint64_t)b->n * 32u;                        /* mul; seto; neg; or */
    gxx_bolt_seg *g = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);
    b->segs = g;
    memset(g, 0, 32u * b->n);
    memcpy(&b->kids, &s->i2c, 4);
    b->cool = 3;
    b->kid_scale = fl(&s->f30);
    memcpy(&b->kid_segs, &s->i34, 4);
    b->keep = s->b3c;
    b->tex = s->tex;
    memcpy(b->segs[0].pos, s->a, 12);
    b->segs[0].w = fl(&s->w0);
    memcpy(b->segs[b->n - 1].pos, s->b, 12);
    b->segs[b->n - 1].w = fl(&s->w1);
    const float inv = xf32(1.0L / u2ld(b->n - 1));                       /* var_30: fild (+ 2^32); fld1; fdivrp */
    {
        const long double r = random_f();
        const float tau = xf32(0x1.921fb6p+2 - 0.0L);                    /* qword 0x52c0a0 (double)(float)2π; fldz; fsub */
        const float ra = xf32(r * tau);
        b->ang = xf32(0.0L + ra);                                        /* the fldz's 0, fadd */
    }
    b->turn = (random_u15() & 0x4000u) ? 1.0f : -1.0f;                   /* .rdata 0x52f828 −1 */
    float t = inv;                                                       /* var_28 */
    for (uint32_t i = 1; i < b->n; i++) {
        gxx_bolt_seg *e = &b->segs[i];
        const float w0 = fl(&s->w0);                                     /* var_14 */
        const long double tt = t;
        e->w = xf32((long double)w0 + ((long double)s->w1 - w0) * tt);
        e->pos[0] = xf32(((long double)s->b[0] - s->a[0]) * tt + s->a[0]);
        e->pos[1] = xf32(((long double)s->b[1] - s->a[1]) * tt + s->a[1]);
        e->pos[2] = xf32(((long double)s->b[2] - s->a[2]) * tt + s->a[2]);
        const float d0 = xf32((long double)e->pos[0] - e[-1].pos[0]);   /* var_3C .. var_34 */
        const float d1 = xf32((long double)e->pos[1] - e[-1].pos[1]);
        const float d2 = xf32((long double)e->pos[2] - e[-1].pos[2]);
        float j0 = xf32(xf32((long double)random_f() * 2.0L) - 1.0);    /* fadd st, st; stored; fsub qword 0x52c080 */
        float j1 = xf32(xf32((long double)random_f() * 2.0L) - 1.0);
        float j2 = xf32(xf32((long double)random_f() * 2.0L) - 1.0L);   /* fld1; fsub st(1), st (the 1 kept) */
        const float jl2 = xf32(((long double)j1 * j1 + (long double)j0 * j0) + (long double)j2 * j2);
        const float jl = sqrt_tab(jl2);                                  /* var_58 */
        if (jl == 0.0f) {                                                /* fucom: test ah, 44h; jp — NaN divides */
            j0 = j1 = j2 = 0.0f;
        } else {
            const float k = xf32(1.0L / jl);                             /* fdivp st(5): the kept 1 */
            j0 = xf32((long double)j0 * k);
            j1 = xf32((long double)j1 * k);
            j2 = xf32((long double)k * j2);
        }
        const float dl2 = xf32(((long double)d0 * d0 + (long double)d1 * d1) + (long double)d2 * d2);
        const float dl = sqrt_tab(dl2);                                  /* var_2C */
        if (dl > 0.0f) {                                                 /* fcom 0: test ah, 41h; jne */
            const float k = xf32(0x1.666666p-2L / dl);                   /* fdivr qword 0x52f938 (double)0.35f */
            const float a0 = xf32((long double)k * j0);                  /* var_48 .. var_40 */
            const float a1 = xf32((long double)k * j1);
            const float a2 = xf32((long double)k * j2);
            e->pos[0] = xf32((long double)e->pos[0] + a0);
            e->pos[1] = xf32((long double)e->pos[1] + a1);
            e->pos[2] = xf32((long double)e->pos[2] + a2);
        }
        bolt_drift(x, e);
        t = xf32((long double)t + inv);
    }
    const uint32_t n = b->n;
    float p[n][3];                                                       /* __alloca_probe_16(12 · n) */
    for (uint32_t i = 0; i < n; i++) {
        memcpy(p[i], b->segs[i].pos, 12);
        b->segs[i].dim = s->ground;
    }
    for (uint32_t i = 1; i < b->n - 1; i++) {                            /* cmp: unsigned, n − 1 re-read */
        float T[3], U[3], V[3], W[3];                                    /* var_24, var_48, var_3C, var_54 */
        for (int c = 0; c < 3; c++) T[c] = xf32((long double)p[i + 1][c] * 2.0L);   /* qword 0x52e900 */
        for (int c = 0; c < 3; c++) U[c] = xf32((long double)p[i - 1][c] * 2.0L);
        for (int c = 0; c < 3; c++) V[c] = xf32((long double)p[i][c] + U[c]);
        for (int c = 0; c < 3; c++) W[c] = xf32((long double)V[c] + T[c]);
        for (int c = 0; c < 3; c++) b->segs[i].pos[c] = xf32((long double)W[c] * 0x1.99999ap-3);   /* qword 0x52feb8 */
    }
    if (b->keep)
        for (uint32_t i = 0; i < b->n; i++) b->segs[i].off = 1;
}

/* FUN_004b1350 / YSF_004f5810 (Felghana: no hit test on the target: effect 110 at it, from the first boss) (thiscall: GoXx sub 11; an SEH frame for its light's static, a /GS cookie): a delay counts down on whole
 * unfrozen sub-steps first. Frozen: nothing. On a whole sub-step — the fixed aim: 0x4aec40 for its frames (then it dies,
 * no light this step either way); else, past the chain's end (the last record's hold run out; at cur 0 record 0's) its two
 * bolts are released (kept 0, life 12, unheld) and it dies; each record whose object is still there (id +0x14 the same, hp
 * ≥ 1 or NaN: else the record forgets it) follows it (a mesh — class 13 — by its +0x1E0's +0x94 too); every hold counts
 * down; no object left: the chain ends at cur. Before the end: a gone target's record (once, past record 0) scattered 1.5
 * out in x / z and −0.5 .. 1 up from its point; the ground probe at its point (0x4afa30); each held bolt's trail pushed to
 * its point ± 0.25 (0x4b0510), a branch thrown (cool 3) on a 15,000 / 32,768 draw when the cool is out; then toward the
 * record 0.85 a step, or within it (|d|² ≤ 0.7225: NaN moves) the record's object hit (0x46efb0 an actor — class 1 —,
 * 0x46d370 else), held 5, the point taken (1.0625 out at random when the next record — the block's end read past at the
 * last: quirk — holds the same object), the next. Then, drawing: point light 0 at it ((0.75, 0.75, 0, 0), 1, 1) */
void xx_aim_update(gxx *x)
{
    gxx_aim *a = aim_of(x);
    if (a->delay) {
        if (!*g_gxx.paused && *g_gxx.whole) a->delay--;
        return;
    }
    if (*g_gxx.paused) return;
    if (*g_gxx.whole) {
        if (a->fixed) {
            if (a->frames) {
                a->frames--;
                aim_sweep(x);
                return;
            }
            xx_dies(x);
            return;
        }
        if (a->cur >= a->n) {                                            /* jb: unsigned */
            int32_t c = (int32_t)a->cur;
            if (c > 0) c--;                                              /* jle: signed */
            if (!a->recs[c].visits) {
                for (int i = 0; i < 2; i++) {
                    gxx *bo = a->bolt[i];
                    if (!bo) continue;
                    bolt_of(bo)->keep = 0;
                    bolt_of(bo)->life = 12;
                    gobj *g = (gobj *)(void *)bo;
                    g->hold = (int32_t)((uint32_t)g->hold - 1u);
                    a->bolt[i] = 0;
                }
                xx_dies(x);
                return;
            }
        }
        uint32_t seen = 0;                                               /* var_24 */
        for (uint32_t i = 0; i < a->n; i++) {
            gxx_aim_rec *r = &a->recs[i];
            const uint8_t *o = r->obj;
            if (o) {
                seen++;
                if (memcmp(o + 0x14, &r->id, 4)) { r->obj = 0; continue; }   /* (no hold count either) */
                if (1.0f > *(const float *)(o + 0xd8)) { r->obj = 0; continue; }   /* fld1; fcomp: test ah, 41h; jne */
#ifndef DE_GAME_YSF                       /* (the mark stays where it was made) */
                memcpy(r->pos, o + 0x50, 12);
#endif
                if (cls_of(o) == 13) {                                   /* a GoMesh */
                    const uint8_t *m = *(const uint8_t *const *)(o + 0x1e0);
                    if (m)
                        for (int c = 0; c < 3; c++) r->pos[c] = xf32((long double)df(m + 0x94 + 4 * c) + r->pos[c]);
                }
            }
            if (r->visits) r->visits--;
        }
        if (!seen) a->n = a->cur;
        if (a->cur < a->n) {
            gxx_aim_rec *r = &a->recs[a->cur];
            if (!r->obj && !r->dist) {
                r->dist = 1;
                if (a->cur >= 1u) {
                    rand_dir_xz(&r->pos[0], &r->pos[2], 1.5f);           /* .rdata 0x52c0b8 */
                    a->recs[a->cur].pos[1] = random_range(-0.5f, 1.0f);  /* .rdata 0x52fe54 */
                    r = &a->recs[a->cur];
                    r->pos[0] = xf32((long double)x->pos[0] + r->pos[0]);
                    r->pos[1] = xf32((long double)x->pos[1] + r->pos[1]);
                    r->pos[2] = xf32((long double)x->pos[2] + r->pos[2]);
                }
            }
            a->ground = aim_ground(x->pos);
            for (int i = 0; i < 2; i++) {
                if (!a->bolt[i]) continue;
                float p[3];                                              /* var_18 */
                memcpy(p, x->pos, 12);
                p[0] = xf32((long double)random_range(-0.25f, 0.25f) + p[0]);   /* .rdata 0x5311b8 / 0x52d66c */
                p[1] = xf32((long double)random_range(-0.25f, 0.25f) + p[1]);
                p[2] = xf32((long double)random_range(-0.25f, 0.25f) + p[2]);
                bolt_push(a->bolt[i], p, a->ground);
                if (a->cool) a->cool--;
                else if ((int32_t)random_u15() < 15000) {                /* jge: signed */
                    a->cool = 3;
                    bolt_of(a->bolt[i])->kids = 1;
                }
            }
            r = &a->recs[a->cur];
            float d0 = xf32((long double)r->pos[0] - x->pos[0]);         /* var_20 .. var_18 */
            float d1 = xf32((long double)r->pos[1] - x->pos[1]);
            float d2 = xf32((long double)r->pos[2] - x->pos[2]);
            float D = xf32(((long double)d1 * d1 + (long double)d0 * d0) + (long double)d2 * d2);   /* var_24 */
            if (!(0x1.71eb86p-1f < D)) {                                 /* fcomp .rdata 0x534d4c 0.7225f: test ah, 1; jne */
#ifdef DE_GAME_YSF
                gobj *const boss = ((gobj *const *)g_gobj.pool[GP_BOSS1].live)[0];
                if (r->obj && boss) {
                    YSF_TABLE(0x55c1ec, const float, k, [8]) = { 0x1.99999ap-1f, 0x1.ccccccp-1f, 1.0f, 0x1.1eb852p-2f, 0x1.28f5c2p-2f, 0x1.333334p-2f, 0.75f, 1.0f };   /* by the difficulty */
                    const float z[3] = { 0.0f, 0.0f, 0.0f };
                    float sc[3];
                    sc[0] = sc[1] = sc[2] = xf32((long double)k[*g_yxx.difficulty] * 1.5);
                    fx_spawn(110, x->pos, z, sc, 0, 1, (const uint8_t *)boss + 0xd4, 10.0f, 1.5f, 2, 0, -1);
                }
#else
                if (r->obj) {
                    if (cls_of(r->obj) == 1) g_gbolt_calls.hit_actor((ghit_src *)x, r->obj, 1);   /* 0x4b17f8 */
                    else g_gbolt_calls.hit_object((ghit_src *)x, r->obj, 1);                      /* 0x4b1806 */
                }
#endif
                a->recs[a->cur].visits = 5;
                r = &a->recs[a->cur];
                memcpy(x->pos, r->pos, 12);
                void *next;                                              /* [eax + 1Ch]: past the block at the last (quirk) */
                memcpy(&next, (const uint8_t *)r + sizeof *r, 4);
                if (r->obj == next) {
                    float q[2];                                          /* var_18 / var_14 */
                    rand_dir_xz(&q[0], &q[1], 1.0625f);                  /* .rdata 0x534d48 */
                    x->pos[0] = xf32((long double)x->pos[0] + q[0]);
                    x->pos[2] = xf32((long double)q[1] + x->pos[2]);
                }
                a->cur++;
            } else {
                D = actor_sqrt(&D);                                      /* fstp over var_24 */
                if (D > 0.0f) {                                          /* fcom 0: test ah, 41h; jne */
                    const float k = xf32(0x1.b33334p-1L / D);            /* fdivr qword 0x5311c8 (double)0.85f */
                    d0 = xf32((long double)d0 * k);
                    d1 = xf32((long double)d1 * k);
                    d2 = xf32((long double)k * d2);
                    x->pos[0] = xf32((long double)x->pos[0] + d0);
                    x->pos[1] = xf32((long double)x->pos[1] + d1);
                    x->pos[2] = xf32((long double)x->pos[2] + d2);
                }
            }
        }
    }
    if (!*g_gxx.follow) return;
    if (!(*g_gbolt.light_guard & 1u)) {
        *g_gbolt.light_guard |= 1u;
#ifdef DE_GAME_YSF
        g_gbolt.light_rgba[0] = 0.0f;
        g_gbolt.light_rgba[1] = 0x1.666666p-2f;                          /* 0.35f */
        g_gbolt.light_rgba[2] = 0x1.b33334p-1f;                          /* 0.85f */
#else
        g_gbolt.light_rgba[0] = 0.75f;                                   /* .rdata 0x52dd54 */
        g_gbolt.light_rgba[1] = 0.75f;
        g_gbolt.light_rgba[2] = 0.0f;
#endif
        g_gbolt.light_rgba[3] = 0.0f;
    }
    rs_light_set(0, x->pos, g_gbolt.light_rgba, 1.0f, 1.0f);
}

/* the records' depth: 10000 × |eye − p|² (the differences stored; the sum (d1² + d0²) + d2² left on the stack) */
static int32_t eye_key(const float *p, float *d)
{
    const rview *vw = g_view;
    d[0] = xf32((long double)vw->eye[0] - p[0]);
    d[1] = xf32((long double)vw->eye[1] - p[1]);
    d[2] = xf32((long double)vw->eye[2] - p[2]);
    return crt_ftol((((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]) * 10000.0L);   /* qword 0x531250 */
}

/* FUN_004b00e0 / YSF_004f44d0 (thiscall: GoXx sub 13; an SEH frame, a /GS cookie): unfrozen — on a whole sub-step, unless kept, the life
 * down (below 0: it dies, no draw); a branch due (kids, the cool out: kids − 1, cool 3) from segment k = rnd % s + n / 8
 * (s = 2n / 3 unsigned, rnd the generator's 15 bits, the remainder signed) when it is shown: a new bolt (none: nothing) from
 * it to (2 + 1.5 × rnd % s / s) × the reach out in x / z (0x449bb0) and + 0 up, kid_segs segments, life 20, widths 0.125 /
 * 0.025, f24 0.1, its pass the segment's, the bolts' texture (0x4afb30) —; every segment drifts by vel × the step (each
 * product a float), the u scrolls − 0.015 × the step, its point segment 0's. Then, drawing: with any segment on the dimmed
 * pass a record on layer 6 (key0 the sequence, & 0xFFFFFF, then + 1; key1 10000 × |eye − p|² truncated; flag 1), and one on
 * layer 11 (key0 the texture, key1 10000 × the sum of the squares of each difference truncated and evened toward 0 — int
 * arithmetic, wrapping; flag 0), each the callback 0x4aed90 with the object */
void xx_bolt_update(gxx *x)
{
    gxx_bolt *b = bolt_of(x);
    if (!*g_gxx.paused) {
        if (*g_gxx.whole) {
            if (!b->keep && --b->life < 0) {                             /* add −1; jns */
                xx_dies(x);
                return;
            }
            if (b->kids) {
                if (b->cool) b->cool--;
                else {
                    b->kids--;
                    b->cool = 3;
                    const uint32_t span = (b->n + b->n) / 3u;            /* var_64: mul 0AAAAAAABh; shr edx, 1 */
                    const int32_t rem = (int32_t)random_u15() % (int32_t)span;   /* var_68: cdq; idiv */
                    const uint32_t k = (uint32_t)rem + (b->n >> 3);
                    if (!b->segs[k].off) {
                        gxx *c = xx_alloc();
                        if (c) {
                            gxx_bolt_spec t;                             /* var_50 */
                            memset(&t, 0, sizeof t);
                            memcpy(t.a, b->segs[k].pos, 12);
                            const float f = xf32(((long double)rem / (int32_t)span) * 1.5 + 2.0);   /* fild; fidiv; qword
                                                                                                     * 0x52fde8, 0x52e900 */
                            const float reach = xf32((long double)f * b->kid_scale);
                            rand_dir_xz(&t.b[0], &t.b[2], reach);
                            t.b[0] = xf32((long double)t.b[0] + t.a[0]);
                            t.b[1] = xf32((long double)t.a[1] + 0.0);  /* qword 0x52d028 */
                            t.b[2] = xf32((long double)t.b[2] + t.a[2]);
                            t.ground = b->segs[k].dim;
                            memcpy(&t.segs, &b->kid_segs, 4);
                            t.i28 = 20;
                            t.tex = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_BOLT];
                            t.f24 = 0x1.99999ap-4f;                      /* .rdata 0x530fa0 0.1f */
                            t.w0 = 0.125f;                               /* .rdata 0x52d670 */
                            t.w1 = 0x1.99999ap-6f;                       /* .rdata 0x52fee8 0.025f */
                            xx_bolt_setup(c, &t);                        /* 0x4b02dc; EAX unread */
                        }
                    }
                }
            }
        }
        for (uint32_t i = 0; i < b->n; i++) {
            gxx_bolt_seg *g = &b->segs[i];
            const float step = g_pacer_cfg->step;
            const float m0 = xf32((long double)g->vel[0] * step);
            const float m1 = xf32((long double)g->vel[1] * step);
            const float m2 = xf32((long double)step * g->vel[2]);
            g->pos[0] = xf32((long double)g->pos[0] + m0);
            g->pos[1] = xf32((long double)m1 + g->pos[1]);
            g->pos[2] = xf32((long double)g->pos[2] + m2);
        }
        const float ds = xf32((long double)g_pacer_cfg->step * 0x1.eb851ep-7);   /* qword 0x534cd8 (double)0.015f */
        b->scroll = xf32((long double)b->scroll - ds);
        memcpy(x->pos, b->segs[0].pos, 12);
    }
    if (!*g_gxx.follow) return;
    float d[3];                                                          /* var_5C .. var_54 */
    for (uint32_t i = 0; i < b->n; i++) {
        if (!b->segs[i].dim) continue;
        drawrec_cb *r = draw_alloc(6, 0, 36);
        if (r) {
            const uint32_t seq = g_rspecial->seq;
            r->h.key1 = eye_key(x->pos, d);
            g_rspecial->seq = seq + 1u;
            r->h.key0 = (int32_t)(seq & 0xffffffu);
            r->h.flags = 1;
            r->fn = g_gbolt.cb_draw;
            r->arg = (uint32_t)(uintptr_t)x;
        }
        break;
    }
    drawrec_cb *r = draw_alloc(11, 0, 36);
    if (!r) return;
    const rview *vw = g_view;
    d[0] = xf32((long double)vw->eye[0] - x->pos[0]);
    d[1] = xf32((long double)vw->eye[1] - x->pos[1]);
    d[2] = xf32((long double)vw->eye[2] - x->pos[2]);
    const uint32_t e0 = (uint32_t)(crt_ftol(d[0]) / 2 * 2);             /* cdq; sub eax, edx; sar eax, 1; add eax, eax */
    const uint32_t e1 = (uint32_t)(crt_ftol(d[1]) / 2 * 2);
    const uint32_t e2 = (uint32_t)(crt_ftol(d[2]) / 2 * 2);
    r->h.key0 = (int32_t)b->tex;
    r->h.key1 = (int32_t)((e2 * e2 + e1 * e1 + e0 * e0) * 10000u);      /* imul: wrapping */
    r->h.flags = 0;
    r->fn = g_gbolt.cb_draw;
    r->arg = (uint32_t)(uintptr_t)x;
}

/* FUN_004aed90 / YSF_004f4910 (cdecl: sub 13's record callback; a /GS cookie, __alloca_probe_16 of 96 · (n − 1) bytes; AL unread): the
 * record's flag bit 0 the pass; the colour (pass: 0x7F7F7F, else 0xFFFFFF) | the alpha (life × 0x15000000 below 12, else
 * 0xFF000000); u = the scroll and + 1. Each segment i < n − 1 on the pass and shown: d = p[i] − p[i + 1], the side n = d ×
 * the view's forward (view_t row 3, 0x5da7a0), made unit by the table root (unless it is ≤ 0 or NaN: then × it); a quad —
 * p[i] ± w[i] n (u, v 0 / 1), q ± w[i + 1] n with q = p[i + 1] − 0.1 d (u + 1) — of 24-byte vertices (position, colour, u,
 * v). Any: the camera's upload (0x43bb30), the render mode 0x46C1, stage 0 the texture (retail's inline compare-then-set),
 * VB 1 under shader pair 17 (0x4dad00); ring-locked, copied, unlocked, index buffer 2 (0x4d99c0) and
 * DrawIndexedPrimitive(TRIANGLELIST, start, 0, count, 0, count / 2) (a failed lock: nothing) */
void xx_bolt_draw(drawrec *r, gxx *x)
{
    const gxx_bolt *b = bolt_of(x);
    const uint8_t pass = r->flags & 1u;                                  /* var_67 */
    const uint32_t alpha = b->life < 12 ? (uint32_t)b->life * 0x15000000u : 0xff000000u;   /* jge: signed */
    const uint32_t rgba = (pass ? 0x7f7f7fu : 0xffffffu) | alpha;       /* var_30: neg; sbb; and 0FF7F7F80h; add 0FFFFFFh */
    const uint32_t n = b->n;
    const float s0 = fl(&b->scroll);                                     /* var_58 */
    const float s1 = xf32((long double)b->scroll + 1.0);                 /* var_5C: qword 0x52c080 */
    if (n <= 1u) return;
    uint32_t nv = 0;
    struct { float x, y, z; uint32_t c; float u, v; } vt[4 * (n - 1)];   /* the alloca'd 32 · (3n − 3) bytes */
    const long double m = -0x1.99999ap-4;                                /* qword 0x534d20 (double)−0.1f */
    for (uint32_t i = 0; i + 1 < n; i++) {
        const gxx_bolt_seg *g = &b->segs[i], *h = g + 1;
        if (g->off || g->dim != pass) continue;
        const long double f0 = g_view->view_t._31, f1 = g_view->view_t._32, f2 = g_view->view_t._33;
        const float D0 = xf32((long double)g->pos[0] - h->pos[0]);       /* var_8 .. var_10 */
        const float D1 = xf32((long double)g->pos[1] - h->pos[1]);
        const float D2 = xf32((long double)g->pos[2] - h->pos[2]);
        const float E0 = xf32((long double)D0 * m);                      /* var_14 .. var_1C */
        const float E1 = xf32((long double)D1 * m);
        const float E2 = xf32(m * D2);
        const float N0 = xf32((long double)D1 * f2 - (long double)D2 * f1);   /* var_20 .. var_18 */
        const float N1 = xf32((long double)D2 * f0 - f2 * D0);
        const float N2 = xf32((long double)D0 * f1 - f0 * D1);
        const float L2 = xf32(((long double)N0 * N0 + (long double)N1 * N1) + (long double)N2 * N2);
        float k = sqrt_tab(L2);                                          /* var_8 */
        if (k > 0.0f) k = xf32(1.0L / k);                                /* fcom 0: test ah, 41h; jne */
        const float c = xf32((long double)g->w * k);
        const float A0 = xf32((long double)c * N0);                      /* var_44 .. var_4C */
        const float A1 = xf32((long double)c * N1);
        const float A2 = xf32((long double)c * N2);
        vt[nv + 0].x = xf32((long double)A0 + g->pos[0]);
        vt[nv + 0].y = xf32((long double)A1 + g->pos[1]);
        vt[nv + 0].z = xf32((long double)A2 + g->pos[2]);
        vt[nv + 0].c = rgba;
        vt[nv + 0].u = s0;
        vt[nv + 0].v = 0.0f;
        vt[nv + 1].x = xf32((long double)g->pos[0] - A0);
        vt[nv + 1].y = xf32((long double)g->pos[1] - A1);
        vt[nv + 1].z = xf32((long double)g->pos[2] - A2);
        vt[nv + 1].c = rgba;
        vt[nv + 1].u = s0;
        vt[nv + 1].v = 1.0f;
        const float c2 = xf32((long double)k * h->w);
        const float B0 = xf32((long double)N0 * c2);                     /* var_38 .. var_40 */
        const float B1 = xf32((long double)N1 * c2);
        const float B2 = xf32((long double)N2 * c2);
        const float Q0 = xf32((long double)h->pos[0] + E0);              /* var_4 .. var_4 + 8 */
        const float Q1 = xf32((long double)E1 + h->pos[1]);
        const float Q2 = xf32((long double)E2 + h->pos[2]);
        vt[nv + 2].x = xf32((long double)Q0 + B0);
        vt[nv + 2].y = xf32((long double)Q1 + B1);
        vt[nv + 2].z = xf32((long double)Q2 + B2);
        vt[nv + 2].c = rgba;
        vt[nv + 2].u = s1;
        vt[nv + 2].v = 0.0f;
        vt[nv + 3].x = xf32((long double)Q0 - B0);
        vt[nv + 3].y = xf32((long double)Q1 - B1);
        vt[nv + 3].z = xf32((long double)Q2 - B2);
        vt[nv + 3].c = rgba;
        vt[nv + 3].u = s1;
        vt[nv + 3].v = 1.0f;
        nv += 4;
    }
    if (!nv) return;
    const uint32_t prims = nv >> 1;                                      /* over var_5C */
    rs_upload_camera();
    if (g_rs->mode != 0x46c1u) rs_select(0x46c1u);
    if (g_rs->tex[0] != b->tex) {
        g_rs->tex[0] = b->tex;
        IDirect3DDevice9_SetTexture(DEV, 0, (IDirect3DBaseTexture9 *)(uintptr_t)b->tex);
    }
    d3dvbuf *vb = rs_bind_vb_tris_vs17();
    uint32_t start;                                                      /* over var_58 (the u's bits until the lock) */
    memcpy(&start, &s0, 4);
    void *p = d3dvbuf_lock_ring(vb, nv, &start, 24u * vb->pos, 24u * nv);
    if (!p) return;
    memcpy(p, vt, 24u * nv);
    d3dvbuf_unlock(vb);
    rs_set_indices_2();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, nv, 0, prims);
}
