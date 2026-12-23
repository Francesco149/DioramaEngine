/* glocus.c — GoLocusSword's update, GoXx sub 11's set-up. See glocus.h. x87: each retail `fstp dword` forced (xf32), the
 * float operands retail moves through fld / fstp too (fl), the dword moves as memcpy; register values long double (the
 * in-game 24-bit precision control rounds each operation alike); compares decoded as retail branches (each NaN case noted);
 * the qword constants are the doubles of floats (hex, .rdata VA noted). Retail's fsin / fcos wrappers 0x48de60 / 0x4ae760 /
 * 0x4ae770 (stdcall, retn 4: fld the float, fsin / fcos) are gmath.h's x87_fsin / x87_fcos; floor 0x4fa5a0 (exact) is
 * the C library's; an unsigned → x87 conversion is retail's fild + 2^32 (.rdata 0x52dd58) when negative (u2ld). Every
 * `new` is the pool's alloc (0x403680) + the constructor (0x4a12e0); retail's catch (the pool's free 0x403a60) cannot run. */
#include "glocus.h"
#include <d3dx9math.h>
#include <math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gbolt.h"
#include "gactmove.h"
#include "gcast.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gxxnew.h"
#include "pacer.h"
#include "pstats.h"
#include "rfx.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rscene.h"
#include "rtext.h"
#include "rview.h"
#include "sysapi.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#ifdef DE_GAME_YSF
static inline double d64(long double x) { volatile double v = (double)x; return v; }
#endif
static inline float df(const void *p) { float f; memcpy(&f, p, 4); return f; }   /* a dword read as a float */
static inline float fl(const void *p) { return xf32(df(p)); }                    /* … moved through fld / fstp */
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}

#define HALF_PI 0x1.921fb6p+0             /* qword 0x52c0a8: (double)(float)(π/2) */
#define QUARTER_PI 0x1.921fb6p-1          /* qword 0x52fda8: (double)(float)(π/4) */
#define THIRD_PI 0x1.0c1524p+0            /* qword 0x531678: (double)(float)(π/3) */
#define K256 0x1.45f306p+5                /* qword 0x52f8c0: (double)(float)(256 / 2π) */
#define IMGTEX_SPARK 373                  /* .data 0x578634: the drifting sparks' texture */
#define IMGTEX_BOLT 26                    /* .data 0x5780c8: the bolts' */

#ifdef DE_GAME_YSF
glocus_refs g_glocus;
glocus_calls g_glocus_calls;
#define VIEW_YAW g_lens->yaw
#else
#define VIEW_YAW g_view->yaw
/* the draw records' callback (rhost binds retail's 0x48de70, its entry hook the port) */
static void locus_cb(drawrec *r, uint32_t arg) { locus_draw(r, (rlocus *)(uintptr_t)arg); }

static uint8_t s_paused, s_whole, s_follow;
static const int32_t s_boss4_slots[3] = { 0, 1, 13 };              /* .rdata 0x534d3c */
static uint32_t s_ground_guard;
static float s_ground_down[3];
glocus_refs g_glocus = { &s_paused, &s_whole, &s_follow, locus_cb, s_boss4_slots, &s_ground_guard, s_ground_down };

glocus_calls g_glocus_calls = { hit_test, xx_bolt_setup, xx_bolt_setup };   /* gbolt.c (sub 13's set-up) */
#endif

/* a GoXx: the pool's slot (NULL when full) constructed */
static gxx *xx_alloc(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}

/* an effect's key frame k (32-bit wrapping products, as retail's imul + add) */
static const uint8_t *key_at(const ritem52 *it, int32_t k)
{
    return (const uint8_t *)((uintptr_t)it->frames + (uint32_t)((uint32_t)k * it->stride));
}

/* FUN_004ba760 / YSF_005073d0 (thiscall on the effect, retn 0Ch; EAX out): its key frames' point at `frame` — k = (int)floor(frame)
 * (stored, __ftol2_sse), f = frame − k (fisub, stored); f == 0 (fucom; test ah, 44h; jp — not equal or unordered blends)
 * frame k's first vertex (dwords), else blended toward k + 1's ((b − a) × f + a, each stored); then x, z × scale and y ×
 * (1 + scale) × 0.5 (stored) */
float *locus_key(const ritem52 *it, float *out, float frame, float scale)
{
    const float fk = xf32(floor(frame));                               /* var_4 */
    const int32_t k = crt_ftol(fk);
    const float f = xf32((long double)frame - k);                     /* arg_4 */
    const float *a = (const float *)(key_at(it, k) + 8);              /* lea ecx, [eax+edi+8] */
    if (f == 0.0f) memcpy(out, a, 12);
    else {
        const float *b = (const float *)(key_at(it, (int32_t)((uint32_t)k + 1u)) + 8);
        out[0] = xf32(((long double)b[0] - fl(&a[0])) * f + fl(&a[0]));   /* a through the argument's slot */
        out[1] = xf32(((long double)b[1] - fl(&a[1])) * f + fl(&a[1]));
        out[2] = xf32(((long double)b[2] - fl(&a[2])) * f + fl(&a[2]));
    }
    const long double s = scale;
    out[0] = xf32((long double)out[0] * s);
    const float h = xf32((1.0L + s) * 0.5);                            /* qword 0x52c080, 0x52dab8; arg_4 */
    out[1] = xf32((long double)h * out[1]);
    out[2] = xf32(s * out[2]);
    return out;
}

#ifdef DE_GAME_YSF
#include "ysf/xform.h"
#define rand_chord(v, axis, ang) xf_cone_dir(axis, v, ang)
#else
/* FUN_004def10 (cdecl): out = the unit vector of axis + a random offset — k = ftol(ang × 256 / 2π) (from st0), the chord
 * (1 − cos k, 0 − sin k) (each stored) and its length r (the squares summed, stored, the table root); the generator's top
 * byte n (the draw inlined; the tempering's last step leaves it alone), t = sin n × r (stored): (r cos n (stored) + x,
 * t sin n + y, cos n × t + z), each stored, normalized (0x4039a0; its st0 dropped) */
void rand_chord(float *out, const float *axis, float ang)
{
    const int32_t k = crt_ftol((long double)ang * K256);
    const float a = xf32(1.0L - g_cos256[k & 0xff]);                  /* fld1; fsubrp */
    const float b = xf32(0.0L - g_cos256[(k - 64) & 0xff]);           /* fldz; fsubrp (−0 stays out: 0 − 0 is +0); arg_8 */
    const float r = sqrt_tab(xf32((long double)a * a + (long double)b * b));
    const uint32_t n = crandom_next(g_crandom) >> 24;
    const float c = g_cos256[n & 0xff], s = g_cos256[(n - 64u) & 0xff];
    const float t = xf32((long double)s * r);                          /* arg_8 */
    float v[3];                                                        /* var_C */
    v[2] = xf32((long double)c * t + axis[2]);
    v[1] = xf32((long double)t * s + axis[1]);
    const float u = xf32((long double)r * c);                          /* arg_8 */
    v[0] = xf32((long double)u + axis[0]);
    vec3_normalize(out, v);
}
#endif

/* FUN_004aa130 / YSF_004e8f20 (cdecl, 10; EAX unread — its one caller drops it): n bouncing trails (sub 3, 0x4a1540; a full pool ends
 * it) of image texture `tex`, mode 0x146C1, white, width as given, each at `at`, the velocity a random chord about `axis`
 * (0x4def10) × a speed lo + random × (hi − lo) (the difference and the product stored), life 35 + random(m + 1); the
 * delay (a byte) up by step after each */
void spark_burst(uint32_t n, int32_t step, int32_t m, int32_t tex, float width, const float *at, const float *axis, float ang,
                 float lo, float hi)
{
    gxx_trail_spec s;                                                  /* var_40 */
    memset(&s, 0, sizeof s);
    s.width = fl(&width);
    s.mode = 0x146c1u;
    s.rgb = 0xffffffffu;
    for (uint32_t i = 0; i < n; i++) {
        gxx *x = xx_alloc();
        if (!x) return;
        s.tex = (uint32_t)(uintptr_t)g_imgtex[tex];
        s.end = xf32(u2ld(random_mod((uint32_t)m + 1u)) + 35.0);      /* qword 0x5316e8 */
        memcpy(s.pos, at, 12);
        float v[3];                                                    /* var_4C */
        rand_chord(v, axis, ang);
        const long double rnd = random_f();
        const float d = xf32((long double)hi - lo);                    /* the fifth argument's slot */
        const float p = xf32(rnd * d);
        const float sp = xf32((long double)lo + p);
        s.vel = v;
        v[0] = xf32((long double)v[0] * sp);
        v[1] = xf32((long double)v[1] * sp);
        v[2] = xf32((long double)sp * v[2]);
        xx_trail_setup(x, &s);
        s.delay = (uint8_t)(s.delay + (uint8_t)step);
    }
}

/* FUN_0048dfd0 / YSF_004b2e40 (thiscall: GoLocusSword's virtual update; a /GS cookie, an SEH frame for the sparks' new). Unfrozen:
 * k = (int)floor(frame) (stored, __ftol2_sse) and its key frame's advance (the rate × the step, stored); held by a hit stop
 * (+0x1C0: down on whole sub-steps) the frame stays, else it advances — past k + 1 (ordered) the excess rescaled to k + 1's
 * rate. Dead (no draw) once end ≤ frame (NaN: alive) or, fading (+0x17C not 0, NaN too), its alpha (less the fade × the
 * step) ≤ 0 (NaN: alive). The owner's hp below 1 (ordered) starts a 0.15 fade. Its key point (0x4ba760); its matrix the
 * item's scale × a turn of −yaw − π/2 less the view's yaw × the owner's sprite matrix. With hit tests left: the key point
 * turned by −yaw − π/2 alone (v) gives the tip — the owner's point (y less +0x408) + v × (1 − 2.5 r) (flag: × 1) into
 * chain[0], the hit volume's centre + v × (1 − 0.2 r) (flag: × (1 + 2.05 r)), r its radius / |key point|; chain[1] midway
 * — then on whole sub-steps: the hit test (0x46f0a0); in d4 ≤ k < d5 (unsigned) a ray from the owner to the centre that
 * hits (0x437bd0) moving into the wall (d·n < 0; NaN: none) sparks (0x4aa130: 2 trails of texture 25 at the hit, along
 * the reflected d) and the first time, the wall's normal more than 0.72π off the owner's yaw (ordered), pushes the owner
 * 0.09 n (x, z); with d1, the tip 0.22 v back is p — in the frames d2 / d3 × the rate (d1 79: 79..82; both ordered) four
 * drifting sparks (sub 0, 0x4a1390) along at → p (a full pool returns: no copy, no draw) — then at = p. Drawing (the
 * owner not culled): two type-0 records (layer 10 at 0x7FFFFFFF when g_map_z == 1; layer 11 at 10000 × the squared
 * distance from the eye to the owner's point less a quarter of the view's forward) */
void locus_update(glocus *l)
{
    const glocus_refs *g = &g_glocus;
    gobj *o = (gobj *)l;
    gplayer *w = l->owner;
    D3DMATRIX *world = (D3DMATRIX *)((uint8_t *)l + 0x20);            /* GoBase's matrix (its fourth row pos) */
    if (*g->paused) goto draw;
    const float fk = xf32(floor(fl(&l->frame)));                      /* var_14 (the frame through var_14 as well) */
    const int32_t k = crt_ftol(fk);                                    /* var_210 */
    const ritem52 *it = &g_items52[l->item];
    const float *rate = (const float *)key_at(it, k);                  /* ebx */
    const float adv = xf32((long double)g_pacer_cfg->step * fl(rate));   /* var_214 */
    if (l->stop) {
        if (*g->whole) l->stop = (int32_t)((uint32_t)l->stop - 1u);
    } else l->frame = xf32((long double)l->frame + adv);
    const float k1 = xf32((long double)(int32_t)((uint32_t)k + 1u));  /* fild */
    if (k1 < l->frame) {                                               /* fcom; test ah, 5; jp: less only */
        const float adv1 = xf32((long double)fl(key_at(it, (int32_t)((uint32_t)k + 1u))) * g_pacer_cfg->step);
        l->frame = xf32(((long double)l->frame - k1) / adv * adv1 + k1);
    }
    if (l->end <= l->frame) goto dies;                                 /* fcompp; test ah, 41h; jnp */
    if (!(l->fade == 0.0f)) {                                          /* fcom; test ah, 44h; jnp: only equal skips */
        const float t = xf32((long double)g_pacer_cfg->step * l->fade);
        const float a = xf32((long double)l->alpha - t);
        l->alpha = a;
        if (a <= 0.0f) goto dies;                                      /* fcompp; test ah, 41h; jp: alive */
    }
    if (1.0f > w->stats.hp) l->fade = 0x1.333334p-3f;                  /* fcomp; test ah, 41h; jne; .rdata 0x531440 0.15f */
    locus_key(it, l->key, fl(&l->frame), fl(&l->scale));
    const float th = xf32(-(long double)w->yaw - HALF_PI);            /* var_210 */
    {
        const float ry = xf32((long double)th - VIEW_YAW);         /* var_214 */
        D3DXMATRIX rot, m;                                             /* var_120, var_1E0 */
        D3DXMatrixRotationY(&rot, ry);
        D3DXMatrixMultiply(&m, (const D3DXMATRIX *)&l->pre, &rot);
        D3DXMatrixMultiply((D3DXMATRIX *)world, &m, (const D3DXMATRIX *)&w->world);
    }
    if (!l->left) goto draw;
    float v[3];                                                        /* var_1EC */
    {
        D3DXMATRIX rot, m;                                             /* var_1A0, var_160 */
        D3DXMatrixRotationY(&rot, th);
        D3DXMatrixMultiply(&m, (const D3DXMATRIX *)&l->pre, &rot);
        D3DXVec3TransformCoord((D3DXVECTOR3 *)v, (const D3DXVECTOR3 *)l->key, &m);
    }
    const float r = xf32((long double)inv_sqrt(xf32(((long double)l->key[1] * l->key[1] + (long double)l->key[0] * l->key[0]) +
                                                    (long double)l->key[2] * l->key[2])) * l->hit.r);   /* var_21C */
    memcpy(l->hit.at, w->pos, 12);
    l->hit.at[1] = xf32((long double)l->hit.at[1] - w->unk_408);
    float fa = 0x1.99999ap-3f, fb = 2.5f;                              /* .rdata 0x531350 0.2f, 0x530cb8; var_208, var_210 */
    if (l->flag) {
        fa = -0x1.066666p+1f;                                          /* .rdata 0x5334c0 −2.05f */
        fb = 0.0f;
    }
    {
        const float s1 = xf32(1.0L - (long double)fb * r);
        const float px = xf32((long double)v[0] * s1);
        const float py = xf32((long double)v[1] * s1);
        const float pz = xf32((long double)s1 * v[2]);
        float tip[3];                                                  /* var_1F8 */
        tip[0] = xf32((long double)px + l->hit.at[0]);
        tip[1] = xf32((long double)l->hit.at[1] + py);
        tip[2] = xf32((long double)l->hit.at[2] + pz);
        memcpy(l->hit.next->at, tip, 12);                              /* chain[0] */
        const float s2 = xf32(1.0L - (long double)r * fa);
        const float qx = xf32((long double)s2 * v[0]);
        const float qy = xf32((long double)v[1] * s2);
        const float qz = xf32((long double)s2 * v[2]);
        l->hit.at[0] = xf32((long double)l->hit.at[0] + qx);
        l->hit.at[1] = xf32((long double)l->hit.at[1] + qy);
        l->hit.at[2] = xf32((long double)qz + l->hit.at[2]);
        const gcoll *c0 = l->hit.next;
        gcoll *c1 = c0->next;                                          /* chain[1]: midway */
        c1->at[0] = xf32(((long double)c0->at[0] - l->hit.at[0]) * 0.5 + l->hit.at[0]);   /* qword 0x52dab8 */
        c1->at[1] = xf32(((long double)c0->at[1] - l->hit.at[1]) * 0.5 + l->hit.at[1]);
        c1->at[2] = xf32(0.5 * ((long double)c0->at[2] - l->hit.at[2]) + l->hit.at[2]);
    }
    if (!*g->whole) goto draw;
    g_glocus_calls.hit(l->side, l, NULL, 0.0f);
    if ((uint32_t)k >= (uint32_t)l->d4 && (uint32_t)k < (uint32_t)l->d5) {
        float from[3];                                                 /* var_1F8 */
        memcpy(from, w->pos, 12);
        const float dx = xf32((long double)l->hit.at[0] - from[0]);   /* var_210 */
        const float dy = xf32((long double)l->hit.at[1] - from[1]);   /* var_218 */
        const float dz = xf32((long double)l->hit.at[2] - from[2]);   /* var_210's neighbour */
        float dir[3] = { dx, dy, dz };                                 /* var_204 (fld / fstp copies) */
        gray ray;                                                      /* var_D8 */
        ray_init(&ray, from, dir);
        if (ray_cast_c(&ray)) {
            const float d = xf32(((long double)dx * ray.n[0] + (long double)dy * ray.n[1]) + (long double)dz * ray.n[2]);
            if (d < 0.0f) {                                            /* fcom; test ah, 5; jp: less only */
                const float m2 = xf32((long double)d * -2.0);         /* qword 0x531488 */
                const float rx = xf32((long double)ray.n[0] * m2);
                const float ry = xf32((long double)ray.n[1] * m2);
                const float rz = xf32((long double)ray.n[2] * m2);
                float refl[3];                                         /* var_204 */
                refl[0] = xf32((long double)dx + rx);
                refl[1] = xf32((long double)dy + ry);
                refl[2] = xf32((long double)rz + dz);
#ifdef DE_GAME_YSF
                spark_burst(2, 1, 20, 26, 0x1.c28f5cp-4f, ray.hit, refl, 0x1.0c1524p-2f, 0x1.47ae14p-5f, 0x1.3d70a4p-3f);
#else
                spark_burst(2, 1, 20, 25, 0x1.c28f5cp-4f, ray.hit, refl, 0x1.0c1524p-2f, 0x1.47ae14p-5f, 0x1.3d70a4p-3f);   /* .rdata
                                           * 0x5312ac 0.11f, 0x531358 (float)(π/12), 0x5313b0 0.04f, 0x5334bc 0.155f */
#endif
                if (!l->bounced) {
                    l->bounced = 1;
                    const float ang = xf32(crt_atan2(ray.n[2], ray.n[0]));   /* _CIatan2 (st1 nz, st0 nx); stored twice */
                    const float ad = xf32(fabsl(ang_delta(ang, w->yaw)));
                    if (ad > 0x1.218778p+1f) {                         /* .rdata 0x5334b8 (float)(0.72π); fcomp; test ah, 41h;
                                                                        * jne */
                        w->move_v[0] = xf32((long double)ray.n[0] * 0x1.70a3d8p-4 + w->move_v[0]);   /* qword 0x5310e0
                                                                                                       * (double)0.09f */
                        w->move_v[2] = xf32(0x1.70a3d8p-4 * (long double)ray.n[2] + w->move_v[2]);
                    }
                }
            }
        }
    }
#ifdef DE_GAME_YSF
    /* no operands: the player's under the STR boost (his kind 0x50 form past its first level: sparks half as long, texture 24) */
    float wide = 5.0f;                                                 /* 0x562e88; var_218 */
    int lit = 0, form = 0;
    if (w == *g->player && (*g->boosts & 1u)) lit = 1;
    if (w->kind == 0x50 && g_ps->unk_1398 > 1) {
        wide = 2.5f;                                                   /* 0x562eb4 */
        form = 1;
    } else if (!lit) goto draw;
    l->d2 = 0.0f;
    l->d1 = 142;
    l->d3 = 500.0f;                                                    /* 0x562ea4 */
#else
    if (!l->d1) goto draw;
#endif
    {
        const float ax = xf32((long double)v[0] * -0x1.c28f5cp-3);    /* qword 0x5334b0 (double)−0.22f */
        const float ay = xf32((long double)v[1] * -0x1.c28f5cp-3);
        const float az = xf32(-0x1.c28f5cp-3 * (long double)v[2]);
        float p[3];                                                    /* var_204 (and var_210 / var_20C / var_214 in st) */
        p[0] = xf32((long double)l->hit.at[0] + ax);
        p[1] = xf32((long double)l->hit.at[1] + ay);
        p[2] = xf32((long double)l->hit.at[2] + az);
#ifdef DE_GAME_YSF
        float lo = xf32(x87_rt(0.0) * (long double)df(rate));          /* qwords 0x562cc8, 0x5640f0 */
        float hi = xf32((long double)df(rate) * 500.0);
#else
        float lo = xf32((long double)l->d2 * df(rate));                /* var_210 */
        float hi = xf32((long double)l->d3 * df(rate));                /* var_208 */
        if (l->d1 == 79) {
            lo = 79.0f;                                                /* .rdata 0x5334ac */
            hi = 82.0f;                                                /* .rdata 0x5334a8 */
        }
#endif
        if (lo <= l->frame && hi >= l->frame) {                        /* fcompp; test ah, 41h; jp / test ah, 1; jne */
            gxx_drift_spec s;                                          /* var_D8 (the ray's place) */
            memset(&s, 0, sizeof s);
            s.mode = 0x46c1u;
            s.rgba = 0xffffffffu;
#ifdef DE_GAME_YSF
            s.key = (uint32_t)(uintptr_t)g_imgtex[form ? 24 : 429];
#else
            s.key = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_SPARK];
#endif
            s.layer = w->under ? 9u : 11u;
            for (uint32_t i = 0; i < 4; i++) {
                const float fi = xf32((long double)(int32_t)i);        /* var_210 */
                const float t = xf32((long double)fi * 0.25);          /* qword 0x52ec78 */
                float q[3];                                            /* var_1F8 */
                q[0] = xf32(((long double)p[0] - l->at[0]) * t + l->at[0]);
                q[1] = xf32(((long double)p[1] - l->at[1]) * t + l->at[1]);
                q[2] = xf32(((long double)p[2] - l->at[2]) * t + l->at[2]);
#ifdef DE_GAME_YSF
                const float an = xf32((long double)fi * QUARTER_PI);
                const double sw = d64(x87_fsin(an) * 0x1.333334p-3 + 1.0);
                const float rr = xf32((long double)random_f() * 0x1.99999ap-4f);   /* 0x405930 */
                const float sc = xf32((long double)rr + sw);
#else
                const float rr = xf32((long double)random_f() * 0x1.99999ap-4);   /* qword 0x52fde0 (double)0.1f */
                const float an = xf32((long double)fi * QUARTER_PI);
                const float sc = xf32((x87_fsin(an) * 0x1.333334p-3 + 1.0) + rr);   /* qword 0x52fe98 (double)0.15f, 0x52c080 */
#endif
                q[0] = xf32(((long double)q[0] - l->pos[0]) * sc + l->pos[0]);
                q[1] = xf32(((long double)q[1] - l->pos[1]) * sc + l->pos[1]);
                q[2] = xf32(((long double)q[2] - l->pos[2]) * sc + l->pos[2]);
                const float sz0 = xf32((long double)random_f() * 0.25);   /* qword 0x52ec78 */
                const float sz = xf32((long double)sz0 + 0x1.99999ap-5);  /* qword 0x52fea0 (double)0.05f */
                s.depth = xf32(-0.25 * (long double)sz);               /* qword 0x5334a0 */
                s.k1 = 5.0f;                                           /* .rdata 0x5312dc */
                s.k2 = 14.0f;                                          /* .rdata 0x532a40 */
                const float h = xf32(0.5 * (long double)sz);           /* qword 0x52dab8 */
                s.size[0] = h;
#ifdef DE_GAME_YSF
                s.size[1] = xf32((long double)sz * wide);
#else
                s.size[1] = sz;
#endif
                s.size[2] = xf32((long double)sz * 0.75);              /* qword 0x52f928 */
                s.size[3] = h;
                s.alpha[0] = 0.5f;                                     /* .rdata 0x52c64c */
                s.alpha[1] = 1.0f;
                s.alpha[2] = 0.5f;
                gxx *x = xx_alloc();
                if (!x) return;
                const float a6 = xf32((long double)fi * THIRD_PI);
                const int32_t kk = crt_ftol((long double)a6 * K256);
                s.vel[0] = g_cos256[kk & 0xff];
                s.vel[2] = g_cos256[(kk - 64) & 0xff];
                s.vel[1] = 0x1.47ae14p-6f;                             /* .rdata 0x52fec8 0.02f */
                const float rp = random_range(0.0f, 0x1.70a3d8p-3f);   /* .rdata 0x531088 0.18f */
                s.pos[0] = xf32((long double)rp * s.vel[0] + q[0]);
                s.pos[2] = xf32((long double)rp * s.vel[2] + q[2]);
                s.pos[1] = q[1];
                s.vel[0] = xf32((long double)s.vel[0] * 0x1.47ae14p-8);   /* qword 0x531470 (double)0.005f */
                s.vel[2] = xf32((long double)s.vel[2] * 0x1.47ae14p-8);
                s.end = xf32(u2ld(random_mod(3)) + 20.0);              /* qword 0x52fbd8 */
                s.delay = 2u * i;
                xx_drift_setup(x, &s);
            }
        }
        memcpy(l->at, p, 12);
    }
draw:
    if (!*g->follow || w->culled) return;
    {
        const float a0 = xf32((long double)g_view->view_t.m[2][0] * 0.25);   /* the view's forward (0x5da7a0); qword 0x52ec78 */
        const float a1 = xf32((long double)g_view->view_t.m[2][1] * 0.25);
        const float a2 = xf32(0.25 * (long double)g_view->view_t.m[2][2]);
        const float b0 = xf32((long double)w->pos[0] - a0);
        const float b1 = xf32((long double)w->pos[1] - a1);
        const float b2 = xf32((long double)w->pos[2] - a2);
        const float c0 = xf32((long double)g_view->eye[0] - b0);
        const float c1 = xf32((long double)g_view->eye[1] - b1);
        const float c2 = xf32((long double)g_view->eye[2] - b2);
        const int32_t key1 = crt_ftol(((long double)c1 * c1 + (long double)c0 * c0 + (long double)c2 * c2) * 10000.0);   /* qword
                                           * 0x531250 */
        const int32_t key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
        if (*g_map_z == 1) {
            drawrec_cb *rec = draw_alloc(10, 0, 36);
            if (rec) {
                rec->h.key0 = key0;
                rec->h.key1 = 0x7fffffff;
                rec->fn = g->cb;
                rec->arg = (uint32_t)(uintptr_t)l;
            }
        }
        drawrec_cb *rec = draw_alloc(11, 0, 36);
        if (!rec) return;
        rec->h.key0 = key0;
        rec->h.key1 = key1;
        rec->fn = g->cb;
        rec->arg = (uint32_t)(uintptr_t)l;
    }
    return;
dies:
    o->state |= 2;
    o->flags &= ~0x80u;
}

/* FUN_004afa30 / YSF_004f3d00 (cdecl; AL; a function static, an SEH frame for it): a ray from 10 above p (stored) down the static
 * (0, −10.25, 0) (0x5b9070, set on the first call: guard 0x5b907c bit 0) cast at the meshes' col_b (0x437970) */
uint8_t aim_ground(const float *p)
{
    float from[3];                                                     /* var_E4 (fld / fstp copies) */
    from[0] = fl(&p[0]);
    from[1] = xf32((long double)p[1] + 10.0);                          /* qword 0x52eb30 */
    from[2] = fl(&p[2]);
    if (!(*g_glocus.ground_guard & 1u)) {
        *g_glocus.ground_guard |= 1u;
        g_glocus.ground_down[0] = 0.0f;
        g_glocus.ground_down[1] = -10.25f;                             /* .rdata 0x534d38 */
        g_glocus.ground_down[2] = 0.0f;
    }
    gray ray;                                                          /* var_D0 */
    ray_init(&ray, from, g_glocus.ground_down);
    return ray_cast_b(&ray);
}

/* FUN_004ae7f0 / YSF_004f6070 (cdecl): the visits, then the distances, each a wrapping difference */
int aim_rank(const void *a, const void *b)
{
    const gxx_aim_rec *x = a, *y = b;
    const int32_t d = (int32_t)(x->visits - y->visits);
    if (d) return d;
    return (int32_t)((uint32_t)x->dist - (uint32_t)y->dist);
}

#ifdef DE_GAME_YSF
#define AIM_STATS 0x3c
#undef IMGTEX_BOLT
#define IMGTEX_BOLT 27
#include "gbolt.h"
#else
#define AIM_STATS 0x34
#endif
/* one candidate (0x4b0680's loops): (int)(100 × the squared distance to the point c) (the differences and the sum stored) */
static int32_t aim_dist(const long double *c, const float *pos)
{
    const float dx = xf32(c[0] - pos[0]);
    const float dy = xf32(c[1] - pos[1]);
    const float dz = xf32(c[2] - pos[2]);
    const float d2 = xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz);
    return crt_ftol((long double)d2 * 100.0);                          /* qword 0x52ff48 */
}
static int aim_live(const gobj *o) { return (o->flags & 0x80u) && (o->flags & 0x18u); }   /* test al, al; jns / test al, 18h */
static void aim_put(gxx_aim_rec *r, gobj *o, int32_t k)
{
    r->obj = o;
    memcpy(r->pos, o->pos, 12);
    memcpy(&r->id, (const uint8_t *)o + 0x14, 4);
    r->visits = 0;
    r->dist = k;
}
/* a boss's parts (its pool's live[0], hp ≥ 1 (ordered)): each live part (+ the eighth boss's on-flag) a candidate until 20 */
static uint32_t aim_parts(gxx_aim_rec *rec, uint32_t cnt, const long double *c, int pool, uint32_t off, uint32_t n, uint32_t on)
{
    uint8_t *b = g_gobj.pool[pool].live[0];
    if (!b || !(1.0f <= *(const float *)(b + 0xd8))) return cnt;     /* fcomp; test ah, 41h; jp */
    for (uint32_t j = 0; j < n; j++) {
        gobj *p = *(gobj **)(b + off + 4 * j);
        if (!p || (on && !b[on + j]) || !aim_live(p)) continue;
        const int32_t k = aim_dist(c, p->pos);
        if (cnt >= 20) break;                                          /* jae: the next boss */
        aim_put(&rec[cnt++], p, k);
    }
    return cnt;
}

/* FUN_004b0680 / YSF_004f4ee0 (Felghana: a boss's bolt at a mark on the floor, no chain) (thiscall, retn 4: sub 11 from gmotobj.h's 13-dword spec; a /GS cookie, an SEH frame, __alloca_probe_16 of
 * 20 records; EAX unread): counted ([11]); its point, n = d3 (to 1..20, unsigned), delay d5, atk_add d1 (stored), the
 * owner's stats (+0xD4, 0x34) when there is one, fixed = d4 bit 0, element 2. Candidates about c = the point + 2 fcos(the
 * heading) in x AND z (quirk: no fsin) — unless d4, the live actors (state bit 0 clear, flags bit 7 and 3 / 4; hp ≥ 1,
 * ordered; culled ones within 120); then the parts of bosses 1 (+0x3AC, 4), 2 (+0x2D4, 1), 4 (+0x470, 3: tested through
 * .rdata 0x534d3c's slots 0, 1, 13 but measured and kept as slots 0, 1, 2 — quirk), 5 (+0x314, 9), 7 (+0x358, 6), 8
 * (+0x2178, 34, with its +0x2BC8 flags); 20 at most. None: n 0, two bolts (0x4afb30; full pools skip, none kept) from the
 * point to 6 ahead ± 0.5 (x, z) and ± 0.2 (y) — the ground probe (0x4afa30), random 1 / 2 —, atk_add −2, a fixed aim
 * at the heading for 19, the hit's tag 12 / id the spec's. Else (d3 capped to the found count when +0x28) the chain:
 * from the point, each step the candidates' distances to it (the first within it — INT_MAX — ends the pass: the rest keep
 * theirs), sorted (qsort 0x4fbff0 by 0x4ae7f0), the first copied and its visits up; the block's keys cleared; two held
 * bolts from the point to 12 out in a random direction, 1 up */
void xx_aim_setup(gxx *x, const gmo_aim_spec *s)
{
    gxx_aim *a = (gxx_aim *)x->u.raw;
    ghit_src *hs = (ghit_src *)x;
    x->sub = 11;
    g_fxnew.xx_live[11]++;
    memcpy(x->pos, s->pos, 12);
    memcpy(&a->n, &s->d3, 4);
    memcpy(&a->delay, &s->d5, 4);
    x->atk_add = fl(&s->d1);
    if (s->owner) memcpy((uint8_t *)x + 0xd4, (const uint8_t *)s->owner + 0xd4, AIM_STATS);
    a->fixed = (uint8_t)s->d4 & 1u;
    if (a->n > 20u) a->n = 20;
    else if (!a->n) a->n = 1;
#ifndef DE_GAME_YSF
    hs->element = 2;
#else
    hs->element = 0;
#endif
    long double c[3];                                                  /* st1..st3 (st0 100.0) */
    {
        float base[3];                                                 /* var_40 */
        memcpy(base, x->pos, 12);
        const long double cx = x87_fcos(s->heading);
        base[0] = xf32(cx + cx + base[0]);
        const long double cz = x87_fcos(s->heading);
        base[2] = xf32(cz + cz + base[2]);
        c[0] = base[0];
        c[1] = base[1];
        c[2] = base[2];
    }
    gxx_aim_rec rec[20];                                               /* the alloca'd 0x230 bytes */
    uint32_t cnt = 0;
    if (!s->d4) {
#ifdef DE_GAME_YSF
        /* one mark on the floor beside the player: `aim` a lane of five, x from the middle of the hall */
        static const float lane[5] = { 0.0f, 3.0f, -3.0f, 6.0f, -6.0f };
        gplayer *p = *g_glocus.player;
        const int32_t k = aim_dist(c, p->pos);
        const float z = p->pos[2];
        rec[0].obj = p;
        const float ox = random_range(-0.5f, 0.5f);
        rec[0].pos[0] = xf32((long double)ox + lane[s->aim]);
        const float oz = random_range(-0.25f, 0.25f);
        rec[0].pos[2] = xf32((long double)oz + z);
        rec[0].pos[1] = 0.1f;
        memcpy(&rec[0].id, (const uint8_t *)p + 0x14, 4);
        rec[0].visits = 0;
        rec[0].dist = k;
        cnt = 1;
        const float zero[3] = { 0.0f, 0.0f, 0.0f }, one[3] = { 1.0f, 1.0f, 1.0f };
        fx_spawn(111, rec[0].pos, zero, one, 0, 1, (const uint8_t *)p + 0xd4, 0.0f, 0.0f, 3, 0, -1);
    }
#else
        const gpool *ap = &g_gobj.pool[GP_ACTOR];
        const uint32_t na = ap->n;
        for (uint32_t i = 0; i < na; i++) {
            gplayer *p = ap->live[i];
            const gobj *po = (const gobj *)p;
            if ((po->state & 1u) || !aim_live(po)) continue;
            const int32_t k = aim_dist(c, p->pos);
            if (p->culled && k >= 14400) continue;                     /* cmp eax, 3840h; jge */
            if (!(1.0f <= p->stats.hp)) continue;                      /* fcomp; test ah, 41h; jp */
            if (cnt >= 20) break;
            aim_put(&rec[cnt++], (gobj *)p, k);
        }
    }
    cnt = aim_parts(rec, cnt, c, GP_BOSS1, 0x3ac, 4, 0);
    cnt = aim_parts(rec, cnt, c, GP_BOSS2, 0x2d4, 1, 0);
    {
        uint8_t *b = g_gobj.pool[GP_BOSS4].live[0];
        if (b && 1.0f <= *(const float *)(b + 0xd8)) {
            for (uint32_t j = 0; j < 3; j++) {
                const gobj *t = *(gobj **)(b + 0x470 + 4 * (uint32_t)g_glocus.boss4_slots[j]);
                if (!t || !aim_live(t)) continue;
                gobj *p = *(gobj **)(b + 0x470 + 4 * j);               /* the sequential slot (quirk) */
                const int32_t k = aim_dist(c, p->pos);
                if (cnt >= 20) break;
                aim_put(&rec[cnt++], p, k);
            }
        }
    }
    cnt = aim_parts(rec, cnt, c, GP_BOSS5, 0x314, 9, 0);
    cnt = aim_parts(rec, cnt, c, GP_BOSS7, 0x358, 6, 0);
    cnt = aim_parts(rec, cnt, c, GP_BOSS8, 0x2178, 34, 0x2bc8);
#endif
    if (!cnt) {
        a->n = 0;
        gxx_bolt_spec t;                                               /* var_84 */
        const uint8_t gr = aim_ground(x->pos);
        memset(&t, 0, sizeof t);
        t.f24 = 0x1.333334p-3f;                                        /* .rdata 0x531440 0.15f */
        t.w0 = 0.25f;                                                  /* .rdata 0x52d66c */
        t.w1 = 0x1.99999ap-5f;                                         /* .rdata 0x5307f4 0.05f */
        memcpy(t.a, x->pos, 12);
        t.ground = gr;
        t.f30 = 0.75f;                                                 /* .rdata 0x52dd54 */
        t.segs = 12;
        t.i28 = 30;
        t.i34 = 5;
        t.tex = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_BOLT];
        for (int i = 0; i < 2; i++) {
            gxx *b = xx_alloc();
            if (!b) continue;
            memcpy(t.b, x->pos, 12);
            const float r1 = xf32((long double)random_f() - 0.5);     /* qword 0x52dab8 */
            t.b[0] = xf32((x87_fcos(s->heading) * 6.0 + r1) + t.b[0]);   /* qword 0x52dd80 */
            const float r2 = xf32((long double)random_f() - 0.5);
            t.b[2] = xf32((x87_fsin(s->heading) * 6.0 + r2) + t.b[2]);
            const float r3a = xf32((long double)random_f() * 0x1.99999ap-2);   /* qword 0x52fee0 (double)0.4f */
            const float r3 = xf32((long double)r3a - 0x1.99999ap-3);  /* qword 0x52feb8 (double)0.2f */
            t.b[1] = xf32((long double)r3 + t.b[1]);
            t.i2c = (int32_t)((crandom_next(g_crandom) >> 21) & 1u) + 1;   /* the draw inlined: (y >> 17) / 16 % 2 + 1 */
#ifdef DE_GAME_YSF
            xx_bolt_setup(b, &t);
#else
            g_glocus_calls.bolt_ahead(b, &t);
#endif
        }
        x->atk_add = -2.0f;                                            /* .rdata 0x532360 */
        a->fixed = 1;
        a->frames = 19;
        hs->hit.tag = 12;
        hs->hit.id = s->atk_id;
        a->ang = fl(&s->heading);
        a->dir[0] = xf32(x87_fcos(s->heading));
        a->dir[2] = xf32(x87_fsin(s->heading));
        a->dir[1] = 0.0f;
        return;
    }
    if (s->zero && a->n > cnt) a->n = cnt;
    gxx_aim_rec *blk = g_sys.new_arr(a->n * 28u);
    a->recs = blk;
    const float *from = x->pos;                                        /* edi */
    for (uint32_t i = 0; i < a->n; i++) {
        for (uint32_t j = 0; j < cnt; j++) {
            const long double f[3] = { from[0], from[1], from[2] };
            const int32_t k = aim_dist(f, rec[j].pos);
            rec[j].dist = k;
            if ((long double)k <= 0x1p-23) {                           /* .rdata 0x52ff38 FLT_EPSILON; fcomp; test ah, 41h; jnp */
                rec[j].dist = 0x7fffffff;
                break;
            }
        }
        crt_qsort(rec, cnt, sizeof rec[0], aim_rank);
        memcpy(&blk[i], &rec[0], sizeof rec[0]);
        rec[0].visits++;
        from = blk[i].pos;
    }
    for (uint32_t i = 0; i < a->n; i++) {
        blk[i].visits = 0;
        blk[i].dist = 0;
    }
    for (int i = 0; i < 2; i++) {
        gxx *b = xx_alloc();
        a->bolt[i] = b;
        if (!b) continue;
        gxx_bolt_spec t;                                               /* var_84 */
        memset(&t, 0, sizeof t);
        memcpy(t.a, x->pos, 12);
        rand_dir_xz(&t.b[0], &t.b[2], 12.0f);                          /* .rdata 0x52faa8 (in the memset's size slot) */
        t.b[0] = xf32((long double)t.a[0] + t.b[0]);
        t.b[1] = xf32((long double)t.a[1] + 1.0);                      /* qword 0x52c080 */
        t.b[2] = xf32((long double)t.a[2] + t.b[2]);
        t.f24 = 0x1.333334p-3f;                                        /* .rdata 0x531440 0.15f */
#ifdef DE_GAME_YSF
        t.w0 = 0.75f;
        t.w1 = 0x1.333334p-3f;
#else
        if (g_ps_update.sword_lv[2] < 4) {                             /* 0x579ccc; jl */
            t.w0 = 0.25f;                                              /* .rdata 0x52d66c */
            t.w1 = 0x1.99999ap-5f;                                     /* .rdata 0x5307f4 0.05f */
        } else {
            t.w0 = 0.5f;                                               /* .rdata 0x52c64c */
            t.w1 = 0x1.99999ap-4f;                                     /* .rdata 0x530fa0 0.1f */
        }
#endif
        t.tex = (uint32_t)(uintptr_t)g_imgtex[IMGTEX_BOLT];
        t.f30 = 1.0f;
        t.segs = 25;
        t.i28 = 30;
        t.i2c = 0;
        t.i34 = 7;
        t.b3c = 1;
#ifdef DE_GAME_YSF
        xx_bolt_setup(b, &t);
#else
        g_glocus_calls.bolt_chain(b, &t);
#endif
        gobj *bo = (gobj *)a->bolt[i];
        bo->hold = (int32_t)((uint32_t)bo->hold + 1u);
    }
}
