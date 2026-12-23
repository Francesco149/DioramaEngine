/* ysf/xx4.c — see ysf/xx4.h. */
#include "ysf/xx4.h"
#include <d3dx9math.h>
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactnew.h"
#include "gai.h"
#include "rgoxx.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "ginifile.h"
#include "gmath.h"
#include "gobj.h"
#include "gpath.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "gtarec.h"
#include "gxx2.h"
#include "gxx21.h"
#include "gbolt.h"
#include "pstats.h"
#include "rfx.h"
#include "rhud.h"
#include "rtext.h"
#include "d3dbuf.h"
#include "rflush.h"
#include "rscene.h"
#include "rsprite.h"
#include "rstate.h"
#include "rxform.h"
#include "ysf/boss.h"
#include "ysf/bootwin.h"
#include "ysf/effect.h"
#include "ysf/engcfg.h"
#include "ysf/gstats.h"
#include "ysf/mesh.h"
#include "ysf/plstate.h"
#include "ysf/xx1.h"
#include "ysf/xx3.h"

yxx4_refs g_yxx4;
yxx4_calls g_yxx4_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }
static float getf(const void *o, uint32_t off) { float v; memcpy(&v, (const uint8_t *)o + off, 4); return v; }
static void setf(void *o, uint32_t off, float v) { memcpy((uint8_t *)o + off, &v, 4); }
static const float s_zero[3] = { 0.0f, 0.0f, 0.0f }, s_one[3] = { 1.0f, 1.0f, 1.0f };
static float sq3(float x, float y, float z) { return xf32(((long double)x * x + (long double)y * y) + (long double)z * z); }

/* ---- sub 2, the third boss's */

/* one that reaches its end after an actor lets the boss choose again: his tally one down, from 0 two */
void yxx_chase_ends(gxx *o)
{
    yboss3 *b = (yboss3 *)(void *)g_gobj.pool[GP_BOSS3].live[0];
    if (!b || o->u.homing.target == g_gxx.players[0]) return;
    if (!b->unk_494) b->unk_494 = -1;
    b->unk_494--;
}

/* its colour pulses over 18; what it meets stops it. After an actor (not the player) it turns 0.8 of the way each time, from below him downwards;
 * at him it goes off (effect 209, two more shots from him, a share of his HP by the difficulty) */
void yxx_chase(gxx *o, int32_t met)
{
    gxx_homing *h = &o->u.homing;
    const int32_t c18 = crt_ftol(h->t) / 18 * 18;
    const float s = xf32(((long double)h->t - c18) - 9.0);
    const float a = xf32(fabsl((long double)s));
    const float q = xf32((long double)a / 9.0);
    const long double p = 1.0L - q;
    const float r2 = xf32((long double)q * 61.0 + p * 95.0);
    const float r1 = xf32((long double)q * 112.0 + p * 170.0);
    const float r0 = xf32((long double)q * 231.0 + p * 255.0);
    const uint32_t was = h->color;
    const long double k6 = (double)0.6f, k4 = (double)0.4f;
    const uint8_t c2 = (uint8_t)(int32_t)((long double)(int32_t)(was >> 16 & 0xff) * k4 + (long double)r2 * k6);
    const uint8_t c1 = (uint8_t)(int32_t)((long double)(int32_t)(was >> 8 & 0xff) * k4 + (long double)r1 * k6);
    const uint8_t c0 = (uint8_t)(int32_t)((long double)(int32_t)(was & 0xff) * k4 + (long double)r0 * k6);
    h->color = 0xff000000u | (uint32_t)c2 << 16 | (uint32_t)c1 << 8 | c0;
    if (met) {
        const long double late = (long double)h->end - 60.0;
        if (h->t < late) h->t = xf32(late);
        h->speed = 0.0f;
        h->turn = 1.0f;
    }
    for (int i = 0; i < 3; i++) o->pos[i] = xf32((long double)o->vel[i] + o->pos[i]);
    if (!h->target || h->wait) {
        h->wait--;
    } else if (h->target != g_gxx.players[0] && g_gxx.players[0]) {
        if (h->turn != 1.0f) h->turn = 0.8f;
        const float dx = xf32((long double)h->aim[0] - o->pos[0]);
        const float dy = xf32((long double)h->aim[1] - o->pos[1]);
        const float dz = xf32((long double)h->aim[2] - o->pos[2]);
        float d[3] = { dx, xf32((long double)dy + 0.25), dz }, w[3];
        vec3_normalize(d, d);
        if ((long double)h->aim[1] + 0.25 < (long double)o->vel[1] * h->speed + o->pos[1]) {
            d[1] = xf32((long double)d[1] - 1.0);
            vec3_normalize(d, d);
        }
        vec3_normalize(w, o->vel);
        const float k = h->turn;
        for (int i = 0; i < 3; i++) o->vel[i] = xf32(((long double)d[i] - w[i]) * k + w[i]);
        const int32_t hit = h->hit;
        int at_him = 0;
        if (!hit || h->turn != 1.0f) {
            const float r = xf32((long double)h->radius + (double)0.3f + (long double)h->target->coll.r * (double)0.4f);
            const float d2 = sq3(dx, dy, dz);
            at_him = (long double)d2 < (long double)r * r;
        }
        if (at_him) {
            fx_spawn(209, h->target_at, s_zero, s_one, 0, 0, (const uint8_t *)o + 0xd4, 0.0f, 1.0f, 0, 0, -1);
            gplayer *t = (gplayer *)(uintptr_t)h->target;
            if (t) {
                const float at[3] = { h->target_at[0], h->target_at[1], h->target_at[2] };
                yxx_homing_shots(2, t, at);
            }
            h->hit = 1;
            h->t = xf32((long double)h->end - 60.0);
            h->turn = 1.0f;
            const int32_t diff = g_ps->difficulty;
            t = (gplayer *)(uintptr_t)h->target;
            if (diff == 0) t->stats.hp = xf32((long double)t->stats.hp - (long double)t->stats.max_hp * (double)0.2f);
            else if (diff == 1) t->stats.hp = xf32((long double)t->stats.hp - (long double)t->stats.max_hp * (double)0.08333f);
            else if (diff >= 2) t->stats.hp = xf32((long double)t->stats.hp - (long double)t->stats.max_hp * 0.04);
            if (1.0f > t->stats.hp) {
                t->stats.hp = 0.0f;
                if (t->spr.id != 5) chan_motion(&t->spr, 5, 0);
            }
            gs_play_at(86, h->target_at);
        } else if (crt_ftol(h->t) % 10 == 0 && hit && h->turn != 1.0f) {
            h->hit = 0;
        }
    }
    vec3_normalize(o->vel, o->vel);
    for (int i = 0; i < 3; i++) o->vel[i] = xf32((long double)o->vel[i] * h->speed);
}

/* every tenth of the first six sevenths of its trail against the player, as a segment to where the walk was (retail adds the two products it
 * means to subtract); one that touches him strikes as the third boss, 5 x the difficulty squared for the push */
void yxx_chase_reach(gxx *o)
{
    gxx_homing *h = &o->u.homing;
    gplayer *p = g_gxx.players[0];
    if (!p) return;
    const float r = xf32((long double)p->coll.r * (double)0.45f + h->radius);
    float cur[3] = { o->pos[0], o->pos[1], o->pos[2] };
    int32_t k = (int32_t)h->head;
    const float *pt = NULL;
    uint32_t i;
    for (i = 0; i < h->n * 6u / 7u; i++, memcpy(cur, pt, 12)) {
        if (--k < 0) k = (int32_t)h->n - 1;
        pt = h->ring[k].pos;
        if (!h->ring[k].left || i % 10 || !(1.0f <= p->stats.hp)) continue;
        const float d0 = xf32((long double)pt[0] - cur[0]), d1 = xf32((long double)pt[1] - cur[1]), d2 = xf32((long double)pt[2] - cur[2]);
        const float e0 = xf32((long double)cur[0] - p->pos[0]), e1 = xf32((long double)cur[1] - p->pos[1]), e2 = xf32((long double)cur[2] - p->pos[2]);
        const long double rr = (long double)r * r;
        if (sq3(e0, e1, e2) < rr) break;
        const float len2 = sq3(d0, d1, d2);
        if (!((double)0.01f < len2)) continue;
        const float a = xf32(((long double)p->pos[1] * pt[1] + (long double)p->pos[0] * pt[0]) + (long double)p->pos[2] * pt[2]);
        const float b = xf32(((long double)p->pos[1] * cur[1] + (long double)p->pos[0] * cur[0]) + (long double)p->pos[2] * cur[2]);
        const float u = xf32(((long double)a + b) / len2);
        if (u < 0.0f) continue;
        float q[3];
        if (1.0f < u) {
            memcpy(q, pt, 12);
        } else {
            const float s0 = xf32((long double)d0 * u), s1 = xf32((long double)u * d1), s2 = xf32((long double)u * d2);
            q[0] = xf32((long double)cur[0] + s0);
            q[1] = xf32((long double)cur[1] + s1);
            q[2] = xf32((long double)cur[2] + s2);
        }
        if (sq3(xf32((long double)q[0] - p->pos[0]), xf32((long double)q[1] - p->pos[1]), xf32((long double)q[2] - p->pos[2])) < rr) break;
    }
    if (i >= h->n * 6u / 7u) return;
    uint8_t *b = (uint8_t *)(void *)g_gobj.pool[GP_BOSS3].live[0];
    if (!b || !(1.0f <= getf(b, 0xd8))) return;
    uint32_t at[3], push, back;
    memcpy(at, b + 0x11c, 12);
    memcpy(&push, b + 0x13c, 4);
    memcpy(&back, b + 0x144, 4);
    memcpy(b + 0x11c, pt, 12);
    setf(b, 0x13c, -2.5f);
    const float diff = (float)g_ps->difficulty;
    setf(b, 0x144, xf32((long double)diff * 5.0 * diff));
    hit_player((ghit_src *)(void *)b, p, 1);
    memcpy(b + 0x13c, &push, 4);
    memcpy(b + 0x11c, at, 12);
    memcpy(b + 0x144, &back, 4);
    h->hit = 1;
}

/* n shots from `from` along `at`: each after an actor alive within 2000 squared, drawn from the list, never the same twice; the odds of the
 * player grow with the enemies dead and fall with the difficulty; the first one meant for him is the last. */
void yxx_homing_shots(uint32_t n, gplayer *from, const float *at)
{
    gplayer *const *live = (gplayer *const *)(void *)g_gobj.pool[GP_ACTOR].live;
    const uint32_t cnt = g_gobj.pool[GP_ACTOR].n;
    const uint32_t tex = (uint32_t)(uintptr_t)g_imgtex[43];
    gplayer *tgt[n ? n : 1];
    uint32_t key[cnt ? cnt : 1];
    uint32_t m = 0;
    int boss = 1;                                                       /* `from` is no actor: the boss himself */
    for (uint32_t i = 0; i < cnt; i++) {
        gplayer *p = live[i];
        if (p == from) {
            boss = 0;
            continue;
        }
        if (!(1.0f <= p->stats.hp) && p != g_gxx.players[0]) continue;
        const float dx = xf32((long double)p->pos[0] - from->pos[0]);
        const float dy = xf32((long double)p->pos[1] - from->pos[1]);
        const float dz = xf32((long double)p->pos[2] - from->pos[2]);
        float d = sq3(dx, dy, dz);
        if (d > 65535.0) d = 65535.0f;
        key[m++] = (uint32_t)(int64_t)d << 16 | i;
    }
    yboss3 *b3 = (yboss3 *)(void *)g_gobj.pool[GP_BOSS3].live[0];
    int32_t odds = b3 ? b3->unk_494 : 0;
    const uint32_t m1 = m - 1;
#define BEYOND(k) ((key[k] & 0xffff0000u) > 0x7d00000u)
    for (uint32_t i = 0; i < n; i++) {
        int8_t sel;
        if (!m1 || (i == n - 1 && !boss)) {
            sel = (int8_t)m;
        } else {
            sel = (int8_t)(random_u15() % m1 + 1);
            if (boss && BEYOND(sel)) {
                if ((uint32_t)*g_yxx4.counted <= n) {
                    key[sel] &= 0xffffu;
                } else {
                    int32_t tries = 0;
                    do {
                        sel = (int8_t)(random_u15() % m1 + 1);
                        if (++tries > 20) key[sel] &= 0xffffu;
                    } while (BEYOND(sel));
                }
            }
        }
        const uint32_t s = (uint32_t)(int32_t)sel;
        const int32_t diff = g_ps->difficulty;
        const int32_t k = (7 - *g_yxx4.counted) * 6 - diff * diff * 4 + odds * odds;
        if (s >= m || BEYOND(s) || live[key[s] & 0xffffu] == from || ((int32_t)random_u15() % 100 < k && !boss)) {
            tgt[i] = g_gxx.players[0];
            n = i + 1;
            break;
        }
        odds++;
        tgt[i] = live[key[s] & 0xffffu];
        key[s] |= 0xffff0000u;
    }
#undef BEYOND
    if (b3) b3->unk_494 = odds;
    for (uint32_t i = 0; i < n; i++) {
        void *mem = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
        gxx *x = mem ? xx_new(mem) : NULL;
        if (!x) continue;
        gxx_homing_spec s;
        memset(&s, 0, sizeof s);
        s.tex = tex;
        s.unk_04 = 0x144c1u;
        memcpy(s.pos, from->pos, 12);
        const float d2 = xf32(((long double)at[1] * at[1] + (long double)at[0] * at[0]) + (long double)at[2] * at[2]);
        if (d2 != 0.0f) memcpy(s.pos, at, 12);
        s.end = 150.0f;
        s.radius = 0.5f;
        s.color = 0xff3377ffu;
        s.n = 48;
        s.segs = 1;
        const int32_t diff = g_ps->difficulty;
        if (diff == 0) {
            s.speed = 0.18f;
        } else if (diff == 1) {
            s.n = 45;
            s.speed = 0.23f;
            s.radius = 0.55f;
        } else {
            s.n = 42;
            s.speed = 0.28f;
            s.radius = 0.6f;
        }
        s.target = tgt[i];
        if (tgt[i]) {
            s.target_at = tgt[i]->pos;
        } else {
            const float r = xf32((long double)xf32((long double)random_f() * 10.0) + 20.0);
            rand_dir_xz(&s.p[0], &s.p[2], r);
            s.p[1] = xf32((long double)xf32((long double)random_f() * 2.5) + 0.5);
            for (int j = 0; j < 3; j++) s.p[j] = xf32((long double)from->pos[j] + s.p[j]);
        }
        s.aimed = 1;
        (void)xx_homing_setup(x, &s);
    }
}

/* ---- sub 36 */

static uint8_t *floe_mesh(gxx *o, const char *name)
{
    uint8_t *m = pool_alloc(&g_gobj.pool[GP_MESH], 0);
    if (m) m = mesh_new(m);
    yxx_floe *f = (yxx_floe *)(void *)&o->u;
    f->mesh = m;
    ymesh_setup(m, s_zero, name, f->at, s_one, 0, 1, 0, "LABEL", 0, 0);
    uint8_t *c;
    memcpy(&c, f->mesh + 0x338, 4);
    setf(c, 0x28, 0.0f);
    c[0] |= 2;
    setf(c, 0x18, 0.0f);
    return f->mesh;
}
static void floe_fades(yxx_floe *f)
{
    setf(f->mesh, 0x388, 0.0f);
    setf(f->mesh, 0x38c, 0.033333335f);
}
static void floe_breaks(gxx *o, int32_t id)
{
    const yxx_floe *f = (const yxx_floe *)(const void *)&o->u;
    void *fx = fx_spawn(id, s_zero, s_zero, s_one, 0, 1, (const uint8_t *)o + 0xd4, 0.0f, 1.0f, 2, 0, -1);
    const float small[3] = { 0.7f, 0.7f, 0.7f };
    if (fx) yfx_attach(fx, f->mesh + 0x20, s_zero, s_zero, small, 1);
}
static void floe_sound(const yxx_floe *f, int32_t id)
{
    float at[3];
    memcpy(at, f->mesh + 0x50, 12);
    gs_play_at(id, at);
}

void yxx_floe_update(gxx *o)
{
    if (*g_gxx.paused || !*g_gxx.whole) return;
    yxx_floe *f = (yxx_floe *)(void *)&o->u;
    uint8_t *const boss = (uint8_t *)(void *)g_gobj.pool[GP_BOSS7].live[0];
    if (f->kind == 2) {
        if (!f->mesh) {
            floe_mesh(o, "data\\map\\mapobj\\ice_floor\\ice_floor.ymo");
            const float to[3] = { f->at[0], 30.0f, f->at[2] };
            ymesh_send(f->mesh, to, 1.0f, 0.032f);
            setf(f->mesh, 0x418, xf32((long double)getf(f->mesh, 0x418) + 2.0));
        }
        if (boss && (boss[0x464] & 2)) f->n = 301;
        if (f->n > 300) {
            floe_fades(f);
            if (!f->gone) {
                f->gone = 10;
                floe_breaks(o, 203);
                floe_sound(f, 205);
            }
            goto gone;
        }
    } else if (f->kind <= 1) {
        if (!f->mesh) {
            uint8_t *m = floe_mesh(o, "data\\map\\mapobj\\gil_ashi\\gil_ashi.ymo");
            for (uint32_t off = 0x20; off <= 0x48; off += 0x14)
                setf(m, off, xf32((long double)((int32_t)random_u15() % 40) / 20.0 + 3.5));
            setf(m, 0x418, xf32((long double)getf(m, 0x418) + 2.0));
            const int32_t a = (int32_t)random_u15() % 40, b = (int32_t)random_u15() % 40;
            const int32_t c = (int32_t)random_u15() % 40, d = (int32_t)random_u15() % 40;
            const float roll = xf32((long double)a / 100.0 - (long double)b / 100.0);
            const float pitch = xf32((long double)c / 100.0 - (long double)d / 100.0);
            D3DMATRIX rot;
            D3DXMatrixRotationYawPitchRoll((D3DXMATRIX *)&rot, xf32((long double)((int32_t)random_u15() % 620) / 100.0), pitch, roll);
            D3DXMATRIX *w = (D3DXMATRIX *)(void *)(m + 0x20);
            D3DXMatrixMultiply(w, (D3DXMATRIX *)&rot, w);
            setf(m, 0xe4, 1.0f);
            setf(m, 0xe8, 1.0f);
            setf(m, 0xd8, 10.0f);
            setf(m, 0xd4, 10.0f);
            setf(m, 0x384, 0.01f);
            setf(m, 0x388, 1.0f);
            setf(m, 0x38c, 0.033333335f);
            const float ofs[3] = { 0.0f, 1.75f, 0.0f };
            mesh_coll_set(m, 1, 1.0f, 2.25f, ofs);
            setf(m, 0xf4, 1.0f);
            setf(m, 0xf8, 0.0f);
            setf(m, 0xfc, 0.0f);
            setf(m, 0x100, 1.0f);
            m[0x10e] = 1;
        }
        if (1.0f > getf(f->mesh, 0xd8)) {
            floe_fades(f);
            if (!f->gone) {
                f->gone = 10;
                floe_breaks(o, 70);
                floe_sound(f, 423);
            }
        }
        if (f->kind == 1 && f->n == 180) {
            floe_fades(f);
            if (!f->gone) {
                f->gone = 10;
                floe_breaks(o, 70);
                gplayer *b = (gplayer *)(void *)g_gobj.pool[GP_BOSS7].live[0];
                if (b) {
                    float a = xf32((long double)random_range(0.0f, 360.0f) * 0x1.1df46ap-6);
                    for (int i = 0; i < 4; i++) {
                        a = xf32((long double)a + 0x1.921fb6p+0);
                        float d[3];
                        d[0] = xf32(x87_fcos(a));
                        d[1] = 0.0f;
                        d[2] = xf32(x87_fsin(a));
                        vec3_normalize(d, d);
                        xx_projectile(b, 2, 340, f->at[0], f->at[1], f->at[2], d[0], d[1], d[2], 0.125f, 0.0015f, 0.0f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f,
                                      0.0f, 0.0f, 0.0f);
                    }
                }
                floe_sound(f, 205);
            }
        }
    gone:
        if (0.0f == getf(f->mesh, 0x384)) {
            f->mesh[0x11] |= 2;
            uint32_t fl;
            memcpy(&fl, f->mesh + 0xa0, 4);
            fl &= ~0x80u;
            memcpy(f->mesh + 0xa0, &fl, 4);
            xx_dies(o);
        }
    }
    f->n++;
}

/* ---- sub 37: what the scripts time by an object */

/* the game cleared: the difficulty's mark (or the time attack's), the record of the story's time, all of it written to the ini */
static void cue_clear(void)
{
    const yxx4_refs *R = &g_yxx4;
    uint8_t *cl = R->cleared;
    uint32_t row = 0;
    cl[0] = 1;
    if (!g_ps->rush) {
        switch (g_ps->difficulty) {
        case 0:
            if (cl[1] < 1) cl[1] = 1;
            row = 2;
            break;
        case 1:
            if (cl[1] < 2) cl[1] = 2;
            row = 3;
            break;
        case 2:
            if (cl[1] < 3) cl[1] = 3;
            row = (g_ps->unk_144c != 0) + 4u;
            break;
        default: break;
        }
        if (cl[1] >= 4) cl[1] = 0;
    } else if (!g_ps->half) {
        cl[3] |= 1;
        row = 1;
    } else {
        cl[3] |= 2;
    }
    g_yxx4_calls.ach_clear();
    static const uint32_t soonest[6] = { 4500000, 4800000, 4800000, 5400000, 7200000, 7200000 };
    const uint32_t t = *R->frames60;
    if ((uint64_t)t * 1000u / 60u < soonest[row]) {                     /* too soon to be true */
        *R->cheated = 1;
    } else if (!*R->cheated) {
        const uint32_t ms = (uint32_t)((uint64_t)t * 1000u / 60u);
        uint32_t *best = &R->best[row * 2];
        if (!*best || ms < *best) *best = ms;
        g_yxx4_calls.ach_time(ms);
        if (*R->board) {
            int32_t id = 0;
            g_yxx4_calls.lb_time(ms, &id);
        }
        ta2_records_save();
    }
    char dir[260], path[264];
    user_save_path(dir, *R->here);
    yini_path(path);
    cini f;
    gini_init(&f, path);
    gini_load(&f);
    ycfg_save_game(&f);
    gini_save(&f);
    gini_free(&f);
}

/* the blizzard behind the player: it nears him by the difficulty's step, and from its 100th sub-step on drops an effect about him now and then.
 * 1: over */
static int cue_blizzard(gxx *o, yxx_cue *c)
{
    const yxx4_refs *R = &g_yxx4;
    if (*R->cue_ends == 1) {
        *R->cam_rate = 0.02f;
        *R->cam_blend = 0;
        if (c->fx) {
            c->fx[0x194] = 1;
            c->fx = NULL;
        }
        return 1;
    }
    if (!c->n) {
        *R->cam_rate = 0.01f;
        *R->cam_blend = 2;
        c->fx = fx_spawn(369, s_zero, s_zero, s_one, 0, 1, NULL, 0.0f, 1.0f, 0, 0, -1);
        if (c->fx) yfx_attach(c->fx, (uint8_t *)o + 0x20, s_zero, s_zero, s_one, 1);
        c->at[0] = -161.924f;
        c->at[1] = -3.5f;
        c->at[2] = -35.86f;
    }
    const gplayer *p = g_gxx.players[0];
    if (c->fx) {
        const float step = R->march[g_ps->difficulty];
        if (p->pos[0] > c->at[0]) c->at[0] = xf32((long double)step + c->at[0]);
        else c->at[0] = xf32((long double)c->at[0] - step);
        memcpy((uint8_t *)o + 0x20, R->identity, 64);
        memcpy(o->pos, c->at, 12);
    }
    if (c->n <= 100 || (c->n % 30 && c->n % 15)) return 0;
    if ((int32_t)random_u15() % 100 >= 75) return 0;
    const int32_t *held = (const int32_t *)(const void *)((const uint8_t *)g_gxx.in_slots + *g_gxx.in_idx * 52 + 0x14);
    const float x = xf32((long double)p->pos[0] - (*held ? 2.75 : 4.5));
    float at[3], size[3];
    at[0] = xf32((long double)random_range(-1.5f, 1.4f) + x);
    at[1] = -2.5f;
    at[2] = xf32((long double)random_range(-2.0f, 2.0f) - 36.0);
    const float rot[3] = { 0.0f, 3.1415927f, 0.0f };
    size[0] = size[1] = size[2] = random_range(1.0f, 1.25f);
    fx_spawn(286, at, rot, size, 0, 1, NULL, 0.0f, 1.0f, 0, 0, -1);
    return 0;
}

static void actors74(uint8_t v)
{
    uint8_t **live = (uint8_t **)(void *)g_gobj.pool[GP_ACTOR].live;
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;
    for (uint32_t i = 0; i < n; i++)
        if (((const gplayer *)(const void *)live[i])->kind == 74) live[i][0x4a4] = v;
}

void yxx_cue_update(gxx *o)
{
    const yxx4_refs *R = &g_yxx4;
    if (*g_gxx.paused || !*g_gxx.whole) return;
    yxx_cue *c = (yxx_cue *)(void *)&o->u;
    int over = 1;
    switch (c->what) {
    case 0: over = cue_blizzard(o, c); break;
    case 1: *R->gauge = 30000.0f; break;
    case 2: g_ps->stats.mp = g_ps->stats.max_mp; break;
    case 3: {                                                           /* every effect ends */
        uint8_t **live = (uint8_t **)(void *)g_gobj.pool[GP_EFFECT].live;
        const uint32_t n = g_gobj.pool[GP_EFFECT].n;
        for (uint32_t i = 0; i < n; i++)
            if (!live[i][0x11]) live[i][0x194] = 1;
        break;
    }
    case 4: actors74(0); break;
    case 5: actors74(1); break;
    case 6: cue_clear(); break;
    case 7: {                                                           /* the partner whole again */
        *R->partner_hp = 0.0f;
        gplayer *p = g_gxx.players[2];
        if (!p) p = g_gxx.players[3];
        if (p) {
            p->stats.hp = p->stats.max_hp;
            *R->partner_hp = p->stats.hp;
        }
        break;
    }
    case 8:
        ypl_boosts_end();
        ypl_boost_tick(1);
        break;
    case 9: *R->bar_on = 0; break;
    case 10: g_ps->equip.acc[0] = g_ps->equip.acc[1] = g_ps->equip.acc[2] = -1; break;
    case 11:
        if (!c->n) {
            c->fx = fx_spawn(120, c->at, s_zero, s_one, 0, 1, NULL, 0.0f, 1.0f, 0, 0, -1);
            if (c->fx) {
                pstats *st = (pstats *)(void *)(c->fx + 0xd4);
                ystats_by_kind(9, st);
                if (g_ps->rush) st->str = xf32((long double)st->str - 5.0);
            }
        }
        over = c->n == (uint32_t)R->spout_n[g_ps->difficulty];
        if (over) c->fx[0x194] = 1;
        break;
    case 12: {                                                          /* the player's HP up to the full */
        over = 0;
        if (!g_gxx.players[0] || g_ps->stats.hp < 1.0f) break;
        over = !(g_ps->stats.max_hp > g_ps->stats.hp);
        hp_add(over ? 999.0f : 1.0f);
        hp_hud();
        g_ps->dirty |= 0x75;
        ps_update();
        break;
    }
    case 13: R->cleared[2] = 1; break;
    case 14: R->cleared[0] = 1; break;
    case 15: {                                                          /* the enemies about a boss dead: his Exp, his bar gone */
        if (*R->counted) {
            over = 0;
            break;
        }
        pstats st;
        ystats_by_kind(5, &st);
        g_ps->stats.exp = xf32((long double)exp_award(st.exp, g_ps->stats.level, st.level) + g_ps->stats.exp);
        g_ps->dirty |= 1;
        ps_update();
        g_ps->unk_1394 = 0;
        *R->boss_on = 0;
        const gplayer *g = (const gplayer *)(const void *)o;
        hud_set(R->bar, *(const int32_t *)(const void *)((const uint8_t *)o + 0x14), 6, g->stats.hp, g->stats.max_hp);
        *R->bar_on = 0;
        ypl_boosts_end();
        break;
    }
    case 16:
        if (!*R->cheated) *R->pika = 0x1175f;
        break;
    default: over = 0;
    }
    if (over) xx_dies(o);
    else c->n++;
}

/* ---- the event picture's draw (Ys VI: rpicture.c, other names) */

/* off 4:3 the quad is centred by its name (v_0, v_10 .. v_12, v_2 .. v_5, v_9, fin); a title line (t_) goes with the side it starts at, the rest
 * stays as scaled; behind v_11, v_5 and v_9 two black panels fill the sides */
void yxx_pic_draw(drawrec *r, gxx *o)
{
    (void)r;
    const gxx_pic *p = &o->u.pic;
    if (!p->tex) return;
    rs_upload_camera();
    if (g_rs->mode != 0x24041u) rs_select(0x24041u);
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)p->tex) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)p->tex;
        IDirect3DDevice9_SetTexture(g_rd->dev, 0, (IDirect3DBaseTexture9 *)p->tex);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    D3DSURFACE_DESC desc;
    if (IDirect3DTexture9_GetLevelDesc((IDirect3DTexture9 *)p->tex, 0, &desc) < 0) return;
    int32_t wh[2];
    memcpy(wh, &o->u.raw[0x9c], 8);
    const float x0 = xf32((long double)p->x - 0.5);
    const float h = xf32(wh[1]);
    const float y0 = xf32((long double)p->y - 0.5 - h);
    const float x1 = xf32((long double)wh[0] + x0);
    const float y1 = xf32((long double)h + y0);
    rtlvert1 q[4] = { { x0, y0, 0.0f, 1.0f, 0, 0.0f, 0.0f }, { x0, y1, 0.0f, 1.0f, 0, 0.0f, 1.0f }, { x1, y0, 0.0f, 1.0f, 0, 1.0f, 0.0f }, { x1, y1, 0.0f, 1.0f, 0, 1.0f, 1.0f } };
    rs_screen_scale(4, &q[0].x, sizeof *q);
    int panels = 0;
    if (rs_aspect_x(0) != 1.0) {
        const char *n = p->file;
        int32_t mode = -1;
        if (n[0] == 'v' && n[1] == '_') {
            if (n[2] == '0' || (n[2] == '1' && n[3] >= '0' && n[3] <= '2') || (n[2] >= '2' && n[2] <= '5') || n[2] == '9') mode = 2;
            panels = (n[2] == '1' && n[3] == '1') || n[2] == '5' || n[2] == '9';
        } else if (n[0] == 'f' && n[1] == 'i' && n[2] == 'n') {
            mode = 2;
        } else if (n[0] == 't' && n[1] == '_') {
            if (x0 >= 0.0f && x0 < 100.0f) mode = 2;
            else if (0.0f > x0) mode = 1;
            else if (x0 > 100.0f) mode = 3;
        }
        if (mode >= 0) {
            q[0].x = q[1].x = xf32(rs_fit_x(x0, mode, 0));
            q[2].x = q[3].x = xf32(rs_fit_x(x1, mode, 0));
        }
    }
    for (int i = 0; i < 4; i++) {
        const uint32_t c = p->color[i];
        q[i].diffuse = (c & 0xffffffu) | (uint32_t)(int64_t)((long double)(c >> 24) * p->alpha) << 24;
    }
    uint32_t start = 0;
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(g_rd->dev, D3DPT_TRIANGLESTRIP, start, 2);
    if (rs_aspect_x(0) == 1.0 || !panels) return;
    rchannel side[2];
    const float high = xf32((long double)g_rd->pp.BackBufferHeight);
    for (int i = 0; i < 2; i++) {
        rchannel *c = &side[i];
        rs_channel_reset(c);
        const float x = i ? xf32(rs_fit_x(640.0, 2, 0)) : 0.0f;
        const float w = i ? xf32((long double)rs_fit_x(640.0, 3, 0) - x) : xf32(rs_fit_x(0.0, 2, 0));
        rs_channel_rect(c, x, 0.0f, w, high, RCH_UNSCALED, 0);
        rs_channel_uv(c, 0.177734375f, 0.0f, 0.1787109375f, 0.75f);
        c->tex = *g_yxx4.sprites;
        c->mode = 0x20001u;
        c->diffuse = c->specular = c->diffuse_to = c->specular_to = 0;
    }
    rs_channel_draw(&side[0]);
    rs_channel_draw(&side[1]);
}

/* ---- the dispatcher */

static void xx_proj(gxx *o) { g_yxx4_calls.proj(o); }
static void (*const s_subs[38])(gxx *o) = {
    xx_drift_update,  xx_item_update,   xx_homing_update, xx_trail_update,  xx_floor_update,  xx_flare_update,   yxx_mark_update,   xx_sprite_update,
    xx_pic_update,    xx_glow_update,   xx_blow_update,   xx_aim_update,    xx_wade_update,   xx_bolt_update,    xx_banner_update,  xx_spin_update,
    xx_attack_update, xx_proj,          yxx_spring_update, xx_puff_update,  xx_light_update,  xx_ribbon_update,  xx_climb_update,   xx_wakes_update,
    xx_line_update,   xx_shade_update,  xx_mirror_update, xx_glob_update,   xx_ripples_update, yxx_mist29_update, yxx_mist30_update, yxx_mist31_update,
    yxx_mist32_update, xx_aura_update,  xx_fade_update,   xx_plunge_update, yxx_floe_update,  yxx_cue_update };
void yxx_update(gxx *o)
{
    if (o->sub <= 37) s_subs[o->sub](o);
}
