/* gactmove.c — GoActor's motion step. See gactmove.h. x87: each retail `fstp dword` forced (xf32), the rest kept long
 * double; the rates are the doubles of floats (fmul qword: .rdata 0x530f78 (double)0.075f, 0x52dab8 0.5, 0x530f98
 * (double)1.05f, 0x52fde0 (double)0.1f, 0x52ff70 (double)0.65f, 0x52fe98 (double)0.15f, 0x52c080 1.0), the clamps / pads
 * floats (fld dword). Each compare's NaN branch is noted where it is not the plain C one. */
#include "gactmove.h"
#include "gcast.h"
#include "gmotion.h"
#include "gai.h"
#include <string.h>
#include "gmath.h"
#include "gobj.h"
#include "gupdate.h"
#include "pacer.h"
#include "rgoxx.h"
#ifdef DE_GAME_YSF
#include "geffect.h"
#include "ysf/model.h"
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#ifndef DE_GAME_YSF   /* Felghana: its own actor_move below */
static uint8_t s_whole;
static const float s_down[3] = { 0.0f, -50.0f, 0.0f };
static int32_t s_busy_a, s_busy_b;
gactmove_refs g_gactmove = { &s_whole, s_down, &s_busy_a, &s_busy_b };
static void p_start(void *mot, gplayer *a, int32_t k) { mot_start(mot, a, k); }   /* EAX unread */
static void p_step(void *mot, gplayer *a) { mot_step(mot, a); }
gactmove_calls g_gactmove_calls = { ray_tri, p_start, p_step, p_start };
#endif

/* −1.0 for retail's `fmul` by the qword 0x52ff68: kept opaque, as gcc folds `x * -1.0` into a sign flip (a NaN keeps its
 * sign under the fmul) */
static inline long double neg1(void) { long double m = -1.0L; __asm__("" : "+t"(m)); return m; }
#define STEP ((long double)g_pacer_cfg->step)   /* flt_56A030 */

/* FUN_00434b60 (cdecl; st0): the fall's curve — |vy| stored, q = |vy|·vy·9.81·0.5 stored (fmul qword 0x52fd70
 * (double)9.81f, 0x52dab8), (vy + q)·0.5 stored */
float actor_fall_curve(float vy)
{
    const float m = xf32(__builtin_fabsl(vy));
    const float q = xf32((long double)m * vy * 0x1.39eb86p+3 * 0.5);
    return xf32(((long double)vy + q) * 0.5);
}

/* FUN_00402460 / YSF_00405540 (cdecl; st0): the table square root (rgoxx.h) of *x's bits: t[e] | base[i] + ((low 15 bits × slope[i]) >>
 * 17), i = bits >> 15 & 0x1ff, e = bits >> 23 (.rdata 0x535f68 / 0x536368 / 0x536b68 = g_sqrt_tab + 0 / 256 / 768) */
float actor_sqrt(const float *x)
{
    uint32_t b;
    memcpy(&b, x, 4);
    const uint32_t i = b >> 15 & 0x1ffu;
    b = (g_sqrt_tab[b >> 23] | g_sqrt_tab[256 + i]) + ((b & 0x7fffu) * g_sqrt_tab[768 + i] >> 17);
    float r;
    memcpy(&r, &b, 4);
    return r;
}
/* FUN_00449780 / YSF_00431500 (cdecl; AL): b == a by component (fucompp: NaN unequal) */
uint8_t actor_vec3_eq(const float *a, const float *b) { return b[0] == a[0] && b[1] == a[1] && b[2] == a[2]; }
/* FUN_00429160 / YSF_004121b0: a ray query from `from` along `dir` — its end from + dir (each sum a float), its hit at from, t FLT_MAX, no
 * record, mesh index −1; the vectors copied as dwords */
gray *ray_init(gray *r, const float *from, const float *dir)
{
    memcpy(r->from, from, 12);
    memcpy(r->dir, dir, 12);
    for (int i = 0; i < 5; i++) r->unk_18[i] = 0.0f;
    r->unk_2c[0] = r->unk_2c[1] = r->unk_2c[2] = 0;
    memcpy(r->a, from, 12);
    r->b[0] = xf32((long double)from[0] + dir[0]);
    r->b[1] = xf32((long double)from[1] + dir[1]);
    r->b[2] = xf32((long double)from[2] + dir[2]);
    memcpy(r->hit, from, 12);
    r->t = 0x1.fffffep+127f;                                         /* .rdata 0x52f8d8 FLT_MAX */
    r->rec = NULL;
    r->idx = -1;
    return r;
}

/* FUN_004497c0 / YSF_00431540: a sphere of radius r swept from `from` along `move` — its end from + move (each sum a float), its result at
 * from, no push; the vectors copied as dwords */
gsweep *sweep_init(gsweep *s, const float *from, const float *move, float r)
{
    memcpy(s->from, from, 12);
    memcpy(s->move, move, 12);
    for (int i = 0; i < 5; i++) s->unk_18[i] = 0.0f;
    s->unk_2c[0] = s->unk_2c[1] = s->unk_2c[2] = 0;
    s->r[0] = s->r[1] = s->r[2] = r;
    memcpy(s->a, from, 12);
    s->b[0] = xf32((long double)from[0] + move[0]);
    s->b[1] = xf32((long double)from[1] + move[1]);
    s->b[2] = xf32((long double)from[2] + move[2]);
    memcpy(s->res, from, 12);
    s->push[0] = s->push[1] = s->push[2] = 0.0f;
    return s;
}

/* retail's read of address 4 (`xor eax, eax; mov eax, [eax+4]`): the access violation it takes, kept */
static const int32_t *volatile s_null;
/* FUN_00448ca0 / YSF_0042d4e0 (thiscall): the value of the motion table's entry with the current id (signed count; none: retail reads
 * address 4) */
int32_t mot_value(const gchan *m)
{
    const gmot_tab *t = m->tab;
    const int32_t n = t->head->n;
    if (n > 0) {
        const int32_t *e = t->ent;
        for (int32_t i = 0; i < n; i++)
            if (e[5 * i] == m->id) return e[5 * i + 1];
    }
    return s_null[1];
}

/* (x² + y²) + z², stored */
static float len2(const float *v)
{
    return xf32(((long double)v[0] * v[0] + (long double)v[1] * v[1]) + (long double)v[2] * v[2]);
}

/* p moved by d × k (each product stored, each sum stored: w + p for x, y; p + w for z) */
static void move_by(float *p, const float *d, float k)
{
    const float w0 = xf32((long double)d[0] * k), w1 = xf32((long double)k * d[1]), w2 = xf32((long double)k * d[2]);
    p[0] = xf32((long double)w0 + p[0]);
    p[1] = xf32((long double)w1 + p[1]);
    p[2] = xf32((long double)p[2] + w2);
}

/* an RGB565 colour's channels, −128 biased */
#define R565(c) ((float)((((c) >> 8) & 0xf8) - 128))
#define G565(c) ((float)((((c) >> 3) & 0xfc) - 128))
#define B565(c) ((float)(((c) & 0x1f) * 8 - 128))
/* a colour channel: ((x1 − x0)·u + x0) + (x2 − x0)·v, truncated (fistp, RC chop), its low byte */
static int8_t mix(float x0, float x1, float x2, float u, float v)
{
    const long double a = ((long double)x1 - x0) * u + x0;
    return (int8_t)(int32_t)(a + ((long double)x2 - x0) * v);
}

#ifdef DE_GAME_YSF
yactmove_refs g_yactmove;
static long double ci1(void *fn, long double x)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(fn), "0"(x) : "eax", "ecx", "edx", "cc", "memory");
    return r;
}

/* a mesh's turn a frame (degrees; its +0x408 + 4 · axis): the angle −r · (π/180) · step kept as a double, its cosine and sine by the CRT's
 * __CIcos / __CIsin (the cosine, or for x and z the sine, through a double) */
static double turn_angle(float r)
{
    volatile double d = (double)(-(long double)r * 0x1.1df46ap-6 * STEP);   /* .rdata 0x562d60 */
    return d;
}

/* (u, w) turned by the angle about a mesh's axis: *a = u · c + w · s, *b = w · c − u · s, each + the mesh's own coordinate */
static void turned(float *a, float *b, float u, float w, float mu, float mw, float r)
{
    const double ang = turn_angle(r);
    volatile double s = (double)ci1(g_yactmove.ci_sin, ang);
    const long double c = ci1(g_yactmove.ci_cos, ang);
    *a = xf32((long double)w * s + (long double)u * c);
    *b = xf32(c * w - (long double)u * s);
    *a = xf32((long double)mu + *a);
    *b = xf32((long double)mw + *b);
}

/* p to the end of a sweep that nothing stopped, at most as far as the move v (squares as floats; NaN: the end) */
static void to_end(float *p, const float *res, const float *v)
{
    const float d[3] = { xf32((long double)res[0] - p[0]), xf32((long double)res[1] - p[1]), xf32((long double)res[2] - p[2]) };
    const float dd = len2(d), mm = len2(v);
    if (mm < dd) {
        const float s = xf32(actor_sqrt(&mm));
        move_by(p, d, xf32((long double)inv_sqrt(dd) * s));
    } else memcpy(p, res, 12);
}

/* a hundredth of the move turned by `ang` about y, swept from p: a feeler to the side */
static void feeler(const gplayer *a, float *p, const float *v, float ang)
{
    gsweep sw;
    float d[3] = { v[0], v[1], v[2] };
    const float t[3] = { 0.0f, ang, 0.0f };
    vec_turn(d, t);
    sweep_init(&sw, p, d, a->radius);
    if (sweep_meshes(&sw)) to_end(p, sw.res, d);
    else memcpy(p, sw.res, 12);
}

/* YSF_0042e3a0 (stdcall 1; Ys VI 0x44a810): the motion step. Against Ys VI's: a second colour's ramp (+0x3FC); ice (ground kind 10, unless the
 * player wears the equipment flag 0x4000 or flags16c has bit 29) slides by the slope; a mesh under the feet carries with its velocity × 0.99
 * (kept off it until the next landing: +0x4F4; the ground within 1.6) and with its own turns, each lifting a little (x 0.01, z 0.001);
 * after the sweep two feelers 68 degrees to either side; the player in the air outside a boss's fight rises at most 0.344 a step and 5.2
 * over his last ground; the bounce's sweep changes nothing but the velocity; held in the air (unk_590) a fall slows by 0.985 */
void actor_move(gplayer *a)
{
    uint32_t landed = 0;
    if (a->add_rate == 0.0f) {
        a->add_hold = 0;
        a->add_k = 0.0f;
        a->add_from[0] = a->add_from[1] = a->add_from[2] = 0.0f;
        a->add_to[0] = a->add_to[1] = a->add_to[2] = 0.0f;
    } else {
        const float t = xf32((long double)xf32(STEP * a->add_rate) + a->add_k);
        a->add_k = t;
        if (t >= 1.0f) {
            a->add_k = 1.0f;
            if (!a->add_hold) a->add_rate = a->add_k = 0.0f;
            else if (*g_yactmove.whole) a->add_hold--;
        }
    }
    if (a->col_rate == 0.0f) {
        a->col_hold = 0;
        a->col_k = 0.0f;
        a->col_from[0] = a->col_from[1] = a->col_from[2] = 255.0f;     /* .rdata 0x563c54 */
        a->col_to[0] = a->col_to[1] = a->col_to[2] = 255.0f;
    } else {
        const float t = xf32((long double)xf32(STEP * a->col_rate) + a->col_k);
        a->col_k = t;
        if (t >= 1.0f) {
            a->col_k = 1.0f;
            if (!a->col_hold) a->col_rate = a->col_k = 0.0f;
            else if (*g_yactmove.whole) a->col_hold--;
        }
    }
    if (a->unk_388 != 0.0f) {
        const float v = xf32((long double)a->unk_388 - xf32(STEP * 0x1.333334p-4));   /* 0x5632c0 */
        a->unk_388 = v;
        if (v < 0.0f) a->unk_388 = 0.0f;
    }

    float vel[3] = { a->vel[0], a->vy, a->vel[2] };
    float p[3] = { a->pos[0], a->pos[1], a->pos[2] };
    if (!a->unk_46f) {
        if (!a->on_ground) vel[1] = actor_fall_curve(vel[1]);
        float lo = -0x1.4cccccp-1f;                                    /* 0x563fd8 */
        if (a->under) {
            if (vel[1] > 0x1.99999ap-4) vel[1] = 0x1.99999ap-4f;       /* 0x5632c8, 0x562d50 */
            lo = -0x1.99999ap-5f;                                      /* 0x562da0 */
        }
        if (lo > vel[1]) vel[1] = lo;
    }
    if (a->rebound) {
        if (*g_yactmove.whole) a->rebound++;
        if (a->rebound > 2) {
            vel[0] = 0.0f;
            vel[2] = 0.0f;
            if (a->rebound == 21) a->rebound = 0;
        } else {
            const long double m1 = neg1();
            vel[0] = xf32((long double)vel[0] * m1);
            vel[2] = xf32(m1 * vel[2]);
        }
    }
    float mv[3];
    mv[0] = xf32(STEP * vel[0]);
    const long double vsum = (long double)a->vy_prev + vel[1];
    mv[1] = xf32(vsum * xf32(STEP * 0.5));
    mv[2] = xf32(STEP * vel[2]);
    a->vy_prev = a->vy;

    if (a->flags16c & 0x1000) {
        memcpy(a->vel, vel, 12);
        a->pos[0] = xf32((long double)a->pos[0] + mv[0]);
        a->pos[1] = xf32((long double)mv[1] + a->pos[1]);
        a->pos[2] = xf32((long double)mv[2] + a->pos[2]);
        if (a->ground_y > a->pos[1]) a->pos[1] = a->ground_y;
    } else {
        gray ray1, ray2;
        gsweep sw;
        ray_init(&ray1, p, *g_ray_dir);
        ray1.kind = 0;                                                   /* retail 0x42e792 tests it without a hit too: its stack's (quirk 107) */
        const uint8_t hit1 = ray_cast_a(&ray1);
        if (!a->unk_46f) {
            if (a->on_ground) {
                const int ice = ray1.kind == 10
                    && ((a == *g_yactmove.player && !(*g_yactmove.equip & 0x4000u)) || !(a->flags16c & 0x20000000u));
                if (ice && !(ray1.n[0] == 0.0f && ray1.n[2] == 0.0f)) {
                    float s[3] = { ray1.n[0], xf32((long double)ray1.n[1] * neg1()), ray1.n[2] };
                    vec3_normalize(s, s);
                    s[1] = xf32((1.0L - s[1]) * 0x1.99999ap-4 + s[1]);
                    for (int i = 0; i < 3; i++) s[i] = xf32((long double)s[i] * 0x1.47ae14p-6);   /* 0x5632b8 */
                    for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)xf32(STEP * s[i]) + a->move_v[i]);
                }
                if (ray1.idx >= 0) {
                    const uint8_t *m = g_gobj.pool[GP_MESH].live[ray1.idx];
                    if (m) {                                           /* (retail tests it once and reads on) */
                        const float *at = (const float *)(const void *)(m + 0x50), *r = (const float *)(const void *)(m + 0x408);
                        float u, w;
                        memcpy(a->plat_vel, m + 0x2c8, 12);
                        a->plat_on = 1;
                        if (!(r[1] == 0.0f)) {
                            const float dx = xf32((long double)p[0] - at[0]), dz = xf32((long double)p[2] - at[2]);
                            const double ang = turn_angle(r[1]);
                            volatile double c = (double)ci1(g_yactmove.ci_cos, ang);
                            const long double s = ci1(g_yactmove.ci_sin, ang);
                            u = xf32((long double)dx * c - s * dz);
                            w = xf32((long double)dz * c + s * dx);
                            u = xf32((long double)u + at[0]);
                            w = xf32((long double)at[2] + w);
                            mv[0] = xf32((long double)mv[0] + xf32((long double)u - p[0]));
                            mv[1] = xf32((long double)mv[1] + xf32((long double)p[1] - p[1]));
                            mv[2] = xf32((long double)mv[2] + xf32((long double)w - p[2]));
                        }
                        if (!(r[0] == 0.0f)) {
                            turned(&u, &w, xf32((long double)p[1] - at[1]), xf32((long double)p[2] - at[2]), at[1], at[2], r[0]);
                            mv[0] = xf32((long double)mv[0] + xf32((long double)p[0] - p[0]));
                            mv[1] = xf32((long double)mv[1] + xf32((long double)u - p[1]));
                            mv[2] = xf32((long double)mv[2] + xf32((long double)w - p[2]));
                            p[1] = xf32((long double)p[1] + 0x1.47ae14p-7);    /* 0x563240 (double)0.01f */
                        }
                        if (!(r[2] == 0.0f)) {
                            turned(&u, &w, xf32((long double)p[0] - at[0]), xf32((long double)p[1] - at[1]), at[0], at[1], r[2]);
                            mv[0] = xf32((long double)mv[0] + xf32((long double)u - p[0]));
                            mv[1] = xf32((long double)mv[1] + xf32((long double)w - p[1]));
                            mv[2] = xf32((long double)mv[2] + xf32((long double)p[2] - p[2]));
                            p[1] = xf32((long double)p[1] + 0x1.0624dep-10);   /* 0x563da0 (double)0.001f */
                        }
                    }
                }
            }
            if (a->plat_on && ray1.t < 0x1.99999ap+0)                  /* 0x563c78 (double)1.6f */
                for (int i = 0; i < 3; i++) {
                    const float d = xf32((long double)a->plat_vel[i] * 0x1.fae148p-1);   /* 0x563d60 (double)0.99f */
                    mv[i] = xf32((long double)mv[i] + xf32((long double)d * STEP));
                }
        }
        if (!(a->flags16c & 0x4000) && 0.0f < a->vy) {
            const float up[3] = { 0.0f, xf32((long double)a->radius * 0x1.0cccccp+0), 0.0f };   /* 0x563168 */
            ray_init(&ray2, p, up);
            if (ray_cast_a(&ray2)) {
                a->vy = 0.0f;
                a->vy_prev = 0.0f;
            }
        }
        const float y0 = xf32(p[1]);
        sweep_init(&sw, p, mv, a->radius);
        const uint8_t free_ = sweep_meshes(&sw);
        if (!a->unk_58e) p[1] = sw.res[1];
        if (free_) to_end(p, sw.res, mv);
        else memcpy(p, sw.res, 12);
        float v[3];
        for (int i = 0; i < 3; i++) v[i] = xf32((long double)mv[i] * 0x1.47ae14p-7);   /* 0x563240 */
        feeler(a, p, v, 0x1.2fd3b0p+0f);                               /* 0x563fd4 */
        feeler(a, p, v, -0x1.2fd3b0p+0f);                              /* 0x563fd0 */

        if (a->kind == 13 && !a->on_ground && !*g_yactmove.boss_on) {
            if (y0 < p[1] && 0x1.6086bep-2 < (long double)p[1] - y0) p[1] = xf32(0x1.6086bep-2L + y0);                  /* 0x563fc8 */
            if (a->safe[1] < p[1] && 0x1.4cccccp+2 < (long double)p[1] - a->safe[1]) p[1] = xf32(0x1.4cccccp+2L + a->safe[1]);   /* 0x563fc0 */
        }
        if (!(a->flags16c & 0x20000) || (uint32_t)g_yactmove.busy[1] + (uint32_t)g_yactmove.busy[0] != 0) {
            a->rebound = 0;
        } else if (!hit1) {
            p[0] = a->safe[0];
            p[2] = a->safe[2];
            if (!a->rebound && !a->on_ground && actor_vec3_eq(a->pos, p)) {
                const long double m1 = neg1();
                memcpy(p, a->pos, 12);
                a->rebound = 1;
                vel[0] = xf32((long double)vel[0] * m1);
                vel[2] = xf32((long double)vel[2] * m1);
                mv[0] = xf32((long double)mv[0] * m1);
                mv[2] = xf32(m1 * mv[2]);
                sweep_init(&sw, p, mv, a->radius);
                sweep_meshes(&sw);                                     /* (its end is worked out, then thrown away) */
                memcpy(p, a->safe, 12);
            }
        }

        memcpy(a->vel, vel, 12);
        memcpy(a->pos, p, 12);
        if (hit1) {
            if (a->on_ground) memcpy(a->safe, p, 12);
            const float hy = ray1.hit[1];
            a->land_kind = ray1.kind;
            if (a->pos[1] > hy) {
                a->ground_y = hy;
                if (ray1.t < 0x1.99999ap+0) a->ground_kind = ray1.kind;
                memcpy(a->ground_n, ray1.n, 12);
                ray_init(&ray2, p, *g_ray_dir);
                float t, u, w;
                if (ray_cast_c(&ray2) && ray_tri(p, *g_ray_dir, ray1.v[0], ray1.v[1], ray1.v[2], &t, &u, &w)) {
                    const int32_t c0 = ray2.rgb565[0], c1 = ray2.rgb565[1], c2 = ray2.rgb565[2];
                    if (c2 == 0x8410 && c0 == 0x8410 && c1 == 0x8410) {
                        a->tone[0] = a->tone[1] = a->tone[2] = 0;
                    } else {
                        a->tone[0] = mix(R565(c0), R565(c1), R565(c2), u, w);
                        a->tone[1] = mix(G565(c0), G565(c1), G565(c2), u, w);
                        a->tone[2] = mix(B565(c0), B565(c1), B565(c2), u, w);
                    }
                }
            }
        }
    }

    a->coll.at[0] = a->pos[0];
    a->coll.at[1] = xf32((long double)a->centre_h + a->pos[1]);
    a->coll.at[2] = a->pos[2];
    if (a->unk_46f) {
        if (0.0f < a->vy) {
            const long double vy = a->vy;
            const float k = xf32((long double)xf32(vy * 0x1.99999ap-4) * STEP);
            a->vy = xf32(vy - k);
        }
    } else {
        const float h = xf32((long double)p[1] - a->unk_408);         /* (p: the old position on the plain move) */
        float pad = 0x1.47ae14p-7f;                                    /* 0x562eb8 */
        if (!a->under && 0.0f >= a->vy) pad = 0x1.99999ap-2f;          /* 0x562c58 */
        const float grav = a->under ? 0x1.82a994p-7f : 0x1.13404ep-6f; /* 0x563fbc / 0x563fb8 */
        const float vy = xf32((long double)a->vy - xf32((long double)grav * STEP));
        a->vy = vy;
        if (-0.5f > vy) {
            a->vy = -0.5f;
            a->vy_prev = -0.5f;
        }
        if (a->unk_590 && 0.0f > a->vy) a->vy = xf32((long double)a->vy * 0x1.f851ecp-1);   /* 0x563fb0 (double)0.985f */
        if ((long double)pad + a->ground_y <= h) {
            a->on_ground = 0;
            if ((uint32_t)mot_value(&a->spr) <= 2u && a->spr.id != 3 && (long double)a->ground_y + 3.0 < h && !a->spr.unk_ba   /* 0x562c40 */
                && chan_motion(&a->spr, 3, 0)) {
                a->unk_478 = 3;
                a->unk_480 = 2;
                a->spr.unk_7c = 3;
                mot_start(&a->spr, a, 2);
                a->spr.unk_a4 = 3;
            }
        } else {
            if (!a->on_ground) {
                a->rebound = 0;
                a->on_ground = 1;
                if (a->stats.hp >= 1.0f && a->unk_590 != 0) a->unk_590 = 0;
                if (a->spr.id == 3 && a->unk_480 >= 1u) {
                    const int32_t k = a->unk_478;
                    if (k == 1) {
                        chan_motion(&a->spr, 0, 0);
                    } else if (k == 2) {
                        chan_motion(&a->spr, 1, 0);
                        mot_step(&a->spr, a);
                    } else {
                        a->unk_480 = 3;
                        mot_start(&a->spr, a, 3);
                        a->spr.unk_a4 = -1;
                    }
                }
                landed = 1;
                a->plat_on = 0;
            }
            a->vy = 0.0f;
            const float tgt = xf32((long double)a->unk_408 + a->ground_y);
            a->unk_384 = tgt;
            const float py = a->pos[1];
            const float k = xf32(STEP * 0x1.4cccccp-1);                /* 0x562e30 */
            a->pos[1] = xf32(((long double)tgt - py) * k + py);
        }
        const float h0 = a->unk_380;
        const float k = xf32(STEP * 0x1.333334p-3);                    /* 0x563140 */
        a->unk_380 = xf32(((long double)a->unk_384 - h0) * k + h0);
    }
    if (*g_yactmove.whole) a->touch = 0;
    a->touch |= landed;
}
#else
/* FUN_0044a810: see gactmove.h. Stack (entry ESP − 0x24C): +0x10 landed's spill / the triangle's t, +0x14 / +0x34 temps,
 * +0x18 p, +0x24 d, +0x30 the fall ray's AL (first −0.65 / −0.05), +0x38 vel, +0x44 mv, +0x50 w, +0x5C sw, +0xC8 ray1,
 * +0x188 the second buffer (the head ray, the bounce's sweep, the floor ray). */
void actor_move(gplayer *a)
{
    const gactmove_refs *g = &g_gactmove;
    const gactmove_calls *c = &g_gactmove_calls;
    uint32_t landed = 0;                                             /* edi */

    if (a->add_rate == 0.0f) {                                        /* fcom: jnp (equal; NaN: the ramp) */
        a->add_hold = 0;
        a->add_k = 0.0f;
        a->add_from[0] = a->add_from[1] = a->add_from[2] = 0.0f;
        a->add_to[0] = a->add_to[1] = a->add_to[2] = 0.0f;
    } else {
        const float t = xf32((long double)xf32(STEP * a->add_rate) + a->add_k);
        a->add_k = t;
        if (t >= 1.0f) {                                             /* fcomp: jne on C0 (NaN: below) */
            a->add_k = 1.0f;
            if (a->add_hold) {
                if (*g->whole) a->add_hold--;
            } else {
                a->add_rate = 0.0f;
                a->add_k = 0.0f;
            }
        }
    }
    if (a->unk_388 != 0.0f) {                                        /* NaN: decays */
        const float v = xf32((long double)a->unk_388 - xf32(STEP * 0x1.333334p-4));   /* 0x530f78 */
        a->unk_388 = v;
        if (v < 0.0f) a->unk_388 = 0.0f;                             /* fcomp: jp (NaN: kept) */
    }

    float vel[3] = { a->vel[0], a->vy, a->vel[2] };                  /* +0x38 */
    float p[3] = { a->pos[0], a->pos[1], a->pos[2] };                /* +0x18 (mov) */
    if (!a->unk_46f) {
        if (!a->on_ground) vel[1] = actor_fall_curve(vel[1]);
        float lo = -0x1.4cccccp-1f;                                  /* .rdata 0x530fa4: −0.65f */
        if (a->under) {
            if (vel[1] > 0x1.99999ap-4) vel[1] = 0x1.99999ap-4f;     /* fcomp qword 0x52fde0: jne on C0|C3 (NaN: kept);
                                                                      * 0x530fa0 */
            lo = -0x1.99999ap-5f;                                    /* 0x52fbe8: −0.05f */
        }
        if (lo > vel[1]) vel[1] = lo;                                /* fcom: jne on C0|C3 (NaN: kept) */
    }
    if (a->rebound) {
        if (*g->whole) a->rebound++;
        if (a->rebound > 2) {
            vel[0] = 0.0f;
            vel[2] = 0.0f;
            if (a->rebound == 21) a->rebound = 0;
        } else {
            const long double m1 = neg1();
            vel[0] = xf32((long double)vel[0] * m1);
            vel[2] = xf32(m1 * vel[2]);
        }
    }

    float mv[3];                                                     /* +0x44 this sub-step's move */
    mv[0] = xf32(STEP * vel[0]);
    const long double vsum = (long double)a->vy_prev + vel[1];
    mv[1] = xf32(vsum * xf32(STEP * 0.5));                           /* 0x52dab8 */
    mv[2] = xf32(STEP * vel[2]);
    a->vy_prev = a->vy;

    if (a->flags16c & 0x1000) {                                      /* the plain move */
        a->vel[0] = vel[0];
        a->vel[1] = vel[1];
        a->vel[2] = vel[2];
        a->pos[0] = xf32((long double)a->pos[0] + mv[0]);
        a->pos[1] = xf32((long double)mv[1] + a->pos[1]);
        a->pos[2] = xf32((long double)mv[2] + a->pos[2]);
        if (a->ground_y > a->pos[1]) a->pos[1] = a->ground_y;       /* fcompp: jne on C0|C3 (NaN: kept) */
    } else {
        gray ray1;                                                   /* +0xC8 */
        union { gray ray; gsweep sw; } b2;                           /* +0x188 */
        gsweep sw;                                                   /* +0x5C */
        float d[3], dd, mm;                                          /* +0x24, +0x14, +0x34 */
        ray_init(&ray1, p, g->down);                                 /* 0x429160 */
        const uint8_t hit1 = ray_cast_a(&ray1);                     /* +0x30 */
        if (!a->unk_46f) {
            if (a->on_ground && ray1.idx >= 0)
                memcpy(a->plat_vel, ((const gmeshobj *)g_gobj.pool[GP_MESH].live[ray1.idx])->vel, sizeof a->plat_vel);
            d[0] = xf32((long double)a->plat_vel[0] * STEP);
            d[1] = xf32((long double)a->plat_vel[1] * STEP);
            d[2] = xf32(STEP * a->plat_vel[2]);
            p[0] = xf32((long double)d[0] + p[0]);
            p[1] = xf32((long double)d[1] + p[1]);
            p[2] = xf32((long double)p[2] + d[2]);
        }
        if (!(a->flags16c & 0x4000) && 0.0f < a->vy) {               /* fcom: jp on C0|C2 even (NaN: none) */
            float up[3];                                             /* +0x50 */
            up[0] = 0.0f;
            up[1] = xf32((long double)a->radius * 0x1.0cccccp+0);    /* 0x530f98 */
            up[2] = 0.0f;
            ray_init(&b2.ray, p, up);
            if (ray_cast_a(&b2.ray)) {
                a->vy = 0.0f;
                a->vy_prev = 0.0f;
            }
        }
        sweep_init(&sw, p, mv, a->radius);                           /* 0x4497c0 */
        uint8_t free_ = sweep_meshes(&sw);
        if (!a->unk_58e) p[1] = sw.res[1];
        if (free_) {                                                 /* nothing pushed it: its end kept within the move */
            d[0] = xf32((long double)sw.res[0] - p[0]);
            d[1] = xf32((long double)sw.res[1] - p[1]);
            d[2] = xf32((long double)sw.res[2] - p[2]);
            dd = len2(d);
            mm = len2(mv);
            if (mm < dd) {                                           /* fcomp: jp on C0|C2 even (NaN: the end) */
                const float is = inv_sqrt(dd);
                move_by(p, d, xf32((long double)actor_sqrt(&mm) * is));
            } else {
                memcpy(p, sw.res, sizeof p);
            }
        } else {
            memcpy(p, sw.res, sizeof p);
        }

        if (!(a->flags16c & 0x20000) || (uint32_t)*g->busy_a + (uint32_t)*g->busy_b != 0) {
            a->rebound = 0;
        } else if (!hit1) {                                          /* the edge guard: x / z held */
            p[0] = a->safe[0];
            p[2] = a->safe[2];
            if (!a->rebound && !a->on_ground && actor_vec3_eq(a->pos, p)) {   /* stuck: bounce back */
                memcpy(p, a->pos, sizeof p);
                const long double m1 = neg1();
                vel[0] = xf32((long double)vel[0] * m1);
                vel[2] = xf32((long double)vel[2] * m1);
                a->rebound = 1;
                mv[0] = xf32((long double)mv[0] * m1);
                mv[2] = xf32(m1 * mv[2]);
                memcpy(&sw, sweep_init(&b2.sw, p, mv, a->radius), sizeof sw);   /* rep movsd 0x1B */
                free_ = sweep_meshes(&sw);
                if (!a->unk_58e) p[1] = sw.res[1];
                float y = sw.res[1];                                 /* esi */
                if (free_) {
                    d[0] = xf32((long double)sw.res[0] - p[0]);
                    d[1] = xf32((long double)sw.res[1] - p[1]);
                    d[2] = xf32((long double)sw.res[2] - p[2]);
                    dd = len2(d);
                    mm = len2(mv);
                    if (mm < dd) {                                   /* fcompp: jp on C0|C2 even (NaN: the end) */
                        mm = actor_sqrt(&mm);
                        move_by(p, d, xf32((long double)mm / actor_sqrt(&dd)));
                        y = p[1];
                    }
                }
                landed = 0;                                          /* edi reloaded from +0x10 (still 0; rep movsd took edi) */
                p[0] = a->safe[0];
                p[1] = y;
                p[2] = a->safe[2];
            }
        }

        a->vel[0] = vel[0];
        a->vel[1] = vel[1];
        a->vel[2] = vel[2];
        memcpy(a->pos, p, sizeof a->pos);
        if (hit1) {
            if (a->on_ground) memcpy(a->safe, p, sizeof a->safe);
            const float hy = ray1.hit[1];
            if (a->pos[1] > hy) {                                    /* fcomp: jne on C0|C3 (NaN: no ground) */
                a->ground_y = hy;
                memcpy(a->ground_n, ray1.n, sizeof a->ground_n);
                a->ground_kind = ray1.kind;
                ray_init(&b2.ray, p, g->down);
                float t, u, v;                                       /* +0x10, +0x14, +0x34 */
                /* the corners from the fall ray's triangle, the colours from the floor ray's */
                if (ray_cast_c(&b2.ray) && c->tri(p, g->down, ray1.v[0], ray1.v[1], ray1.v[2], &t, &u, &v)) {
                    const int32_t c0 = b2.ray.rgb565[0], c1 = b2.ray.rgb565[1], c2 = b2.ray.rgb565[2];
                    if (c2 == 0x8410 && c0 == 0x8410 && c1 == 0x8410) {
                        a->tone[0] = a->tone[1] = a->tone[2] = 0;
                    } else {                                         /* fild, fstp: exact */
                        a->tone[0] = mix(R565(c0), R565(c1), R565(c2), u, v);
                        a->tone[1] = mix(G565(c0), G565(c1), G565(c2), u, v);
                        a->tone[2] = mix(B565(c0), B565(c1), B565(c2), u, v);
                    }
                }
            }
        }
    }

    a->coll.at[0] = a->pos[0];
    a->coll.at[1] = xf32((long double)a->centre_h + a->pos[1]);
    a->coll.at[2] = a->pos[2];
    if (a->unk_46f) {
        if (0.0f < a->vy) {                                          /* fcomp: jp on C0|C2 even (NaN: none) */
            const long double vy = a->vy;
            const float k = xf32((long double)xf32(vy * 0x1.99999ap-4) * STEP);   /* 0x52fde0 */
            a->vy = xf32(vy - k);
        }
    } else {
        const float h = xf32((long double)p[1] - a->unk_408);       /* +0x30 (p: the old position on the plain move) */
        float pad = 0x1.47ae14p-7f;                                  /* +0x34 .rdata 0x52fe50: 0.01f */
        if (!a->under && 0.0f >= a->vy) pad = 0x1.99999ap-2f;      /* fcom: jne on C0 (NaN: 0.01); 0x530f90: 0.4f */
        const float grav = a->under ? 0x1.82a994p-7f : 0x1.13404ep-6f;   /* 0x530f8c 0.0118f / 0x530f88 0.0168f */
        const float vy = xf32((long double)a->vy - xf32((long double)grav * STEP));
        a->vy = vy;
        if (-0.5f > vy) {                                            /* fcom: jne on C0|C3 (NaN: kept); 0x52fe54 */
            a->vy = -0.5f;
            a->vy_prev = -0.5f;
        }
        void *mot = &a->spr;
        if ((long double)pad + a->ground_y <= h) {                   /* fcompp: jp on C0|C3 even — above or NaN: landed */
            a->on_ground = 0;
            if ((uint32_t)mot_value(&a->spr) <= 2u && a->spr.id != 3 &&
                (long double)a->ground_y + 1.0 < h &&                /* fadd qword 0x52c080; fcompp: jp (NaN: none) */
                !a->spr.unk_ba && chan_motion(&a->spr, 3, 0)) {
                a->unk_478 = 3;
                a->unk_480 = 2;
                a->spr.unk_7c = 3;
                c->mot_fall_start(mot, a, 2);
                a->spr.unk_a4 = 3;
            }
        } else {
            if (!a->on_ground) {
                a->rebound = 0;
                a->on_ground = 1;
                if (a->stats.hp >= 1.0f && a->unk_590 != 0) a->unk_590 = 0;   /* fcomp 1.0: jp (NaN: kept) */
                if (a->spr.id == 3 && a->unk_480 >= 1u) {
                    const int32_t k = a->unk_478;
                    if (k == 1) {
                        chan_motion(&a->spr, 0, 0);
                    } else if (k == 2) {
                        chan_motion(&a->spr, 1, 0);
                        c->mot_land2_run(mot, a);
                    } else {
                        a->unk_480 = 3;
                        c->mot_land_start(mot, a, 3);
                        a->spr.unk_a4 = -1;
                    }
                }
                landed = 1;
            }
            a->vy = 0.0f;
            const float tgt = xf32((long double)a->unk_408 + a->ground_y);
            a->unk_384 = tgt;
            const float py = a->pos[1];                              /* (fld; fstp) */
            const float k = xf32(STEP * 0x1.4cccccp-1);              /* 0x52ff70 */
            a->pos[1] = xf32(((long double)tgt - py) * k + py);
        }
        const float h0 = a->unk_380;                                 /* (fld; fstp) */
        const float k = xf32(STEP * 0x1.333334p-3);                  /* 0x52fe98 */
        a->unk_380 = xf32(((long double)a->unk_384 - h0) * k + h0);
    }
    if (*g->whole) a->touch = 0;
    a->touch |= landed;
}
#endif
