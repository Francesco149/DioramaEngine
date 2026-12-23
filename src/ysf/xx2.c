/* ysf/xx2.c — see ysf/xx2.h. */
#include "ysf/xx2.h"
#include "gactmove.h"
#include "gcast.h"
#include "geffect.h"
#include "glocus.h"
#include "gmath.h"
#include "gobj.h"
#include "crt.h"
#include "gregion.h"
#include "rgoxx.h"
#include "rinput.h"
#include "rview.h"
#include "sysapi.h"
#include "ysf/effect.h"
#include <d3dx9.h>
#include <string.h>

yxx_refs g_yxx;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static void dies(void *o)
{
    ((gobj *)o)->state |= 2;
    ((gobj *)o)->flags &= ~0x80u;
}
static gxx *make(void)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return slot ? xx_new(slot) : 0;
}

/* FUN_004b75f0 / YSF_00501720: Ys VI's xx_attack_setup (gxxnew.c), the hit volume 8 bytes on */
void yxx_attack_setup(gxx *x, const gxx_atk_spec *s)
{
    gxx_attack *a = &x->u.attack;
    gcoll **next = &((gplayer *)(void *)x)->hit.next;                  /* +0x138 */
    x->sub = 0x10;
    g_fxnew.xx_live[16] += 1;
    a->boss = s->boss;
    a->one = s->one;
    a->quiet = s->quiet;
    x->ncontact = 10;
    x->contacts = a->contacts;
    x->coll.flags = 0x88;
    x->coll.mask = 3;
    x->coll.cyl = 0;
    x->coll.r = xf32(s->r);
    const uint32_t n = s->nvol;
    a->nvol = n;
    if (n > 1) {
        const uint64_t sz = (uint64_t)(n - 1u) * 0x2cu;
        gcoll *b = g_sys.new_arr(sz >> 32 ? 0xffffffffu : (uint32_t)sz);
        a->vols = b;
        memset(b, 0, (n - 1u) * 0x2cu);
        x->coll.next = a->vols;
        for (uint32_t i = 0; i < a->nvol - 2u; i++) a->vols[i].next = &a->vols[i + 1];
        for (gcoll *v = &x->coll; v; v = v->next) {
            v->flags = x->coll.flags;
            v->r = 0.5f;
            v->mask = x->coll.mask;
            v->cyl = 0;
        }
    }
    *next = x->coll.next;
}

/* the kinds 20, 21: the nearest live thing ahead (within 90 degrees of d) — an enemy in sight (out of view only within 12, no mesh between), a boss's part
 * (its DEF not 999). Retail keeps it as a list of one, its distance and a sort of it, both without effect */
typedef struct yaim { const float *at, *d; const gobj *best; float near_; } yaim;
static float off(const yaim *w, const gobj *o, float *v)
{
    for (int i = 0; i < 3; i++) v[i] = xf32((long double)o->pos[i] - w->at[i]);
    return xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]);
}
static uint8_t ahead(const yaim *w, const float *v)
{
    const float a = xf32(crt_atan2(w->d[2], w->d[0])), b = xf32(crt_atan2(v[2], v[0]));
    return !(xf32(__builtin_fabsl(ang_delta(a, b))) > 0x1.921fb6p+0f);
}
static void nearer(yaim *w, const gobj *o, float d)
{
    if (w->best && !(d < w->near_)) return;
    w->best = o;
    w->near_ = d;
}
static uint8_t live(const gobj *o) { return (o->flags & 0x80u) && (o->flags & 0x18u); }
static void parts(yaim *w, int pool, uint32_t at, uint32_t n)
{
    const uint8_t *b = g_gobj.pool[pool].live[0];
    if (!b || !(1.0f <= ((const gplayer *)(const void *)b)->stats.hp)) return;
    for (uint32_t i = 0; i < n; i++) {
        const gobj *o = *(const gobj *const *)(const void *)(b + at + 4 * i);
        float v[3];
        if (!o || !live(o) || ((const gplayer *)(const void *)o)->stats.def == 999.0f) continue;
        const float d = off(w, o, v);
        if (ahead(w, v)) nearer(w, o, d);
    }
}
static const gobj *target(const float *at, const float *dir)
{
    yaim w = { at, dir, NULL, 0.0f };
    const gpool *q = &g_gobj.pool[GP_ACTOR];
    const uint32_t n = q->n;
    for (uint32_t i = 0; i < n; i++) {
        const gobj *o = q->live[i];
        const gplayer *a = (const gplayer *)(const void *)o;
        float v[3];
        gray r;
        if ((o->state & 1u) || !live(o)) continue;
        const float d = off(&w, o, v);
        if (a->culled && crt_ftol((long double)d * 100.0) >= 14400) continue;
        ray_init(&r, at, v);
        if (ray_cast_a(&r) || !ahead(&w, v) || !(1.0f <= a->stats.hp)) continue;
        nearer(&w, o, d);
    }
    parts(&w, GP_BOSS1, 0x2d8, 4);
    parts(&w, GP_BOSS2, 0x31c, 2);
    parts(&w, GP_BOSS3, 0x554, 6);
    parts(&w, GP_BOSS4, 0x2d4, 4);
    parts(&w, GP_BOSS5, 0x360, 4);
    parts(&w, GP_BOSS7, 0x830, 35);
    parts(&w, GP_BOSS8, 0x2d0, 1);
    return w.best;
}

/* YSF_004f6090 (Ys VI 0x4b1a10, xx_proj_setup): the behaviours 9, 10, 36 hit by a volume of their own; the kinds 20, 21 (the player's fire) home on a target,
 * not while a direction is held; the effect's mode by his motion (268 .. 273); kind 21 has a light */
void yxx_proj_setup(gxx *x, const yxx_proj_spec *s)
{
    yxx_proj *q = (yxx_proj *)(void *)&x->u;
    gxx_proj *p = &q->p;
    static const float zero[3], one[3] = { 1.0f, 1.0f, 1.0f };
    float *fr = (float *)(void *)((uint8_t *)x + 0x20);
    x->sub = 0x11;
    g_fxnew.xx_live[17] += 1;
    memcpy(p, s, sizeof *s);
    q->y0 = 0.0f;
    p->n = 0;
    p->prev = 0;
    memcpy(fr, g_identity, 64);
    memcpy(x->pos, p->at, 12);
    const uint8_t own = p->b == 10 || p->b == 9 || p->b == 36;
    if (own) {
        const gxx_atk_spec as = { 8, 0, 0.5f, 1, 1 };
        gxx *h = make();
        gplayer *g = (gplayer *)(void *)h;
        if (!h) {
            dies(x);
            return;
        }
        yxx_attack_setup(h, &as);
        g->atk_add = 1.0f;
        g->stats.def = 999.0f;
        memcpy(h->pos, p->at, 12);
        h->coll.at[0] = xf32((long double)p->at[0] + 0.0f);
        h->coll.at[1] = xf32((long double)p->at[1] + 0.3f);
        h->coll.r = 0.5f;
        h->coll.at[2] = xf32((long double)p->at[2] + 0.0f);
        if (p->kind == 0x85) g->stats.str = ((const gplayer *)p->owner)->stats.str;
        if (p->kind == 0x15d) g->stats.str = xf32((long double)((const gplayer *)p->owner)->stats.str + 10.0);
        p->owner = h;
    }
    const float at[3] = { p->at[0], p->at[1], p->at[2] };
    q->aim = NULL;
    if (p->kind == 20 || p->kind == 21) {
        const gobj *t = target(at, p->d);
        if (t) {
            gxx_aim_rec *r = g_sys.new_arr(sizeof *r);
            q->aim = r;
            r->obj = (gobj *)(uintptr_t)t;
            memcpy(r->pos, t->pos, 12);
            memcpy(&r->id, (const uint8_t *)t + 0x14, 4);
            r->visits = 0;
            r->dist = 0;
        }
        if (!t || g_rinput.slots[*g_rinput.idx].dir) {
            p->f21 = 0.0f;
            p->i17 = 0;
            p->f18 = 0.0f;
        }
    }
    int32_t under = 0, j = p->kind == 0x145 && !*g_yxx.difficulty ? 2 : 0, mode = -1;
    if (p->b == 36) j = (*g_yxx.difficulty != 0) + 1;
    q->side = 1;
    if (!(((const gobj *)p->owner)->flags & 8u)) {
        static const uint8_t by[6] = { 2, 0, 1, 6, 4, 5 };
        const gplayer *pl = *g_yxx.player;
        q->side = 0;
        q->y0 = p->at[1];
        if (pl && pl->kind == 13) mode = (uint32_t)(pl->spr.id - 268) <= 5 ? by[pl->spr.id - 268] : 3;
        under = pl->under;
    }
    if (p->kind == 21) {
        gxx *l = make();
        if (l) {
            gxx_light *k = g_yxx.light, *o = &l->u.light;
            q->light = l;
            if (!(*g_yxx.light_once & 1u)) {
                *g_yxx.light_once |= 1u;
                k->a[0] = 4.0f;
                k->a[1] = 5.0f;
                k->a[2] = 4.0f;
                k->b[0] = 4.0f;
                k->b[1] = 5.0f;
                k->b[2] = 4.0f;
                k->dur[0] = 10;
                k->dur[1] = 120;
                k->light = 0;
                k->loop = 0;
            }
            memcpy(l->pos, x->pos, 12);
            l->sub = 20;
            g_fxnew.xx_live[20] += 1;
            memset(o, 0, 0x68);
            memcpy(o, k, 0x4c);
            o->start[1] = k->dur[0];
            o->end[0] = k->dur[0];
            o->end[1] = k->dur[1] + k->dur[0];
            ((uint8_t *)o)[0x64] = 0;
        }
    }
    void *fx = fx_spawn(p->kind, p->at, zero, one, under, q->side, (const uint8_t *)p->owner + 0xd4, p->f13, p->f14, j, 0, mode);
    if (!fx) {
        dies(x);
        if (p->b != 10 && p->b != 9 && p->b != 36) return;
        dies(p->owner);
        p->owner = 0;
        return;
    }
    yfx_attach(fx, fr, zero, zero, one, 1);
    p->fx = fx;
    D3DXMATRIX r __attribute__((aligned(16))), t __attribute__((aligned(16)));
    mat_aim(&r._11, zero, g_yxx.zneg, p->d);
    D3DXMatrixMultiply(&t, &r, (const D3DXMATRIX *)(const void *)fr);
    memcpy(fr, &t, 64);
}

/* FUN_004b1fd0 / YSF_004f5ee0: the projectile, a GoXx set up from the 22 arguments; the spec is 5 dwords longer than Ys VI's, zero; no result */
void *xx_projectile(gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                    float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19, float f20,
                    float f21, float f22)
{
    yxx_proj_spec sp;
    gxx *o = make();
    if (!o) return 0;
    memset(&sp, 0, sizeof sp);
    sp.s.owner = owner;
    sp.s.b = b;
    sp.s.kind = kind;
    memcpy(&sp.s.pos[0], &x, 4);
    memcpy(&sp.s.pos[1], &y, 4);
    memcpy(&sp.s.pos[2], &z, 4);
    memcpy(&sp.s.d[0], &dx, 4);
    memcpy(&sp.s.d[1], &dy, 4);
    memcpy(&sp.s.d[2], &dz, 4);
    sp.s.f10 = xf32(f10);
    sp.s.f11 = xf32(f11);
    sp.s.f12 = xf32(f12);
    sp.s.f13 = xf32(f13);
    sp.s.f14 = xf32(f14);
    sp.s.i15 = i15;
    sp.s.i16 = i16;
    sp.s.i17 = i17;
    sp.s.f18 = xf32(f18);
    sp.s.f19 = xf32(f19);
    sp.s.f20 = xf32(f20);
    sp.s.f21 = xf32(f21);
    sp.s.f22 = xf32(f22);
    yxx_proj_setup(o, &sp);
    return 0;
}
