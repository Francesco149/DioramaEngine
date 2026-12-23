/* gboss2.c — GoBoss2 (Zonplas). See gboss2.h. x87: each retail `fstp dword` forced (xf32); values kept on the x87 stack
 * long double; operand orders as retail's (sums not reassociated); every compare as retail orders it, its NaN case noted where
 * it decides (`fcom a; fnstsw; test ah, 41h; jne` = enter only when a > b; `test ah, 5; jp` = enter only when a < b; `test ah,
 * 44h; jnp` = skip only when equal); __ftol2_sse is crt_ftol, the inline `fldcw | 0C00h; fistp qword` truncation trunc64; the
 * qword constants are hex doubles (their .rdata VA beside). Compile-only draft: not run in rhost yet. */
#include "gboss2.h"
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "gactnew.h"
#include "gaim.h"
#include "gcache.h"
#include "gdamage.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "geffect.h"
#include "gmath.h"
#include "gobj.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxx17.h"
#include "gxxnew.h"
#include "pacer.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rscene.h"
#include "rstate.h"
#include "rterror.h"
#include "rview.h"
#include "gscr_scene.h"
#include "sysapi.h"
#include "retail_data.h"
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#ifdef DE_GAME_YSF   /* Felghana: the mirror's pass (the rest: ysf/boss1.c ..) */
bs2_refs g_bs2;
#else

/* `fldcw | 0C00h; fistp qword`: truncated toward 0, the low dword */
static inline uint32_t trunc64(long double x) { return (uint32_t)(int64_t)x; }
/* fild of a dword read unsigned (+ 2^32 below 0: .rdata 0x52dd58) */
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}
static inline float ctx_f(const rmesh_ctx *c, uint32_t off) { float v; memcpy(&v, (const uint8_t *)c + off, 4); return v; }

#define PI2_D 0x1.921fb6p+0               /* qword 0x52c0a8: (double)(float)(π / 2) */
#define NPI2_D (-0x1.921fb6p+0)           /* qword 0x52ff08 */
#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8 */
#define TWO_PI_D 0x1.921fb6p+2            /* qword 0x52c0a0 */
#define DEG_D 0x1.1df406p-6               /* qword 0x5312f8: 0.01745319925248623 (not (float)(π / 180)) */
#define NDEG_D (-0x1.1df406p-6)           /* qword 0x531a20 */

static uint8_t s_paused, s_whole, s_follow;
static struct gplayer *s_players[3];
static int32_t s_ta_run, s_won, s_boss_on, s_ta_on, s_difficulty, s_shake_n, s_load_code;
static float s_shake[3], s_blur, s_blur_rate, s_light[4], s_centre[3], s_up_x[3], s_up_z[3];
static uint32_t s_mirror_tex, s_guard_a, s_guard_m, s_seq;
static const float s_up[3] = { 0.0f, 1.0f, 0.0f }, s_fwd[3] = { 0.0f, 0.0f, -1.0f };
RETAIL_STATIC(0x567ee0, const uint32_t, s_wait_tab, [5]) = { 30, 4, 4, 200, 400 };
RETAIL_STATIC(0x531a34, const uint16_t, s_fan_life, [3]) = { 360, 320, 280 };
static const char *const s_models[2] = { "data\\enemy\\boss2\\boss2.ymo", "data\\enemy\\boss2\\boss2_l.ymo" };
RETAIL_STATIC(0x531960, const uint16_t, s_sounds, [10]) = { 112, 113, 109, 108, 101, 111, 110, 271, 296, 275 };
bs2_refs g_bs2 = { &s_paused, &s_whole, &s_follow, s_players, 0, &s_ta_run, &s_won, &s_boss_on, &s_ta_on, &s_difficulty,
                 s_shake, &s_shake_n, &s_blur, &s_blur_rate, &s_mirror_tex, &s_load_code, s_light, &s_guard_a, s_centre,
                 &s_guard_m, s_up_x, s_up_z, s_up, s_fwd, s_wait_tab, s_fan_life, s_models, s_sounds, 0, &s_seq, 0 };

/* PORT-DEBT-candidate (reviewer): the set-up's unported callees have no port; the defaults fail as without a device */
static rmesh_ctx *no_model(const char *path, int32_t a, int32_t b) { (void)path; (void)a; (void)b; return 0; }
static void no_flags(rmesh_ctx *c) { (void)c; }
static void no_stats(int32_t a, pstats *s) { (void)a; (void)s; }
static void no_anim(ranim_ctl *c, rmesh_ctx *x, uint32_t f) { (void)c; (void)x; (void)f; }
static int32_t no_target(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d)
{
    (void)m; (void)w; (void)h; (void)a; (void)b; (void)c; (void)d;
    return (int32_t)0x80004005;
}
static void no_mirror_free(gxx_mirror *m) { (void)m; }
static void no_ctl_free(ranim_ctl *c) { (void)c; }
bs2_calls g_bs2_calls = { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, xx_projectile, xx_projectile, xx_projectile,
                        xx_projectile, shadow_decal, exp_award, ps_update, no_model, no_flags, no_stats, no_anim, no_target,
                        rc_release, no_mirror_free, no_mirror_free, no_ctl_free, no_ctl_free };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */

static struct gplayer *player(void) { return g_bs2.players[0]; }
static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */

/* FUN_00472a20: fld the float, fsin (st0 at full precision) */
long double boss2_fsin(float x) { return x87_fsin(x); }
/* FUN_00472a30: fld the float, fcos */
long double boss2_fcos(float x) { return x87_fcos(x); }

/* FUN_004dd8d0: the radial blur's centre (rscene blur_cx / blur_cy) = p through m880 (D3DXVec3Transform), x / y × (1 / w, a
 * float), each clamped to [0, the backbuffer's width / height] (below 0: 0; NaN kept) */
void blur_centre_at(const float *p)
{
    D3DXVECTOR4 v;
    D3DXVec3Transform(&v, (const D3DXVECTOR3 *)p, (const D3DXMATRIX *)&g_view->m880);
    const float inv = xf32(1.0L / v.w);
    const float x = xf32((long double)inv * v.x);
    const float y = xf32((long double)inv * v.y);
    const float hgt = xf32(u2ld(g_rd->pp.BackBufferHeight));
    float ry;
    if (y < 0.0f) ry = 0.0f;                                          /* fcom 0: test ah, 5; jp */
    else ry = hgt < y ? hgt : y;                                      /* (NaN: y) */
    const float wid = xf32(u2ld(g_rd->pp.BackBufferWidth));
    float rx;
    if (x < 0.0f) rx = 0.0f;
    else rx = wid < x ? wid : x;
    g_scene->blur_cx = rx;
    g_scene->blur_cy = ry;
}

/* FUN_0046c9e0: a kill's award unless the time attack (0x579cf0): its Exp (non-zero; NaN too) through 0x46c980 by the
 * player's level and its own, added to the player's (dirty bit 0, ps_update); its gold (non-zero) × the equipment's gold
 * multiplier (pequip_fx.mul[0], 0x5799e0; a float), floored (a float), truncated: 0x46c880 (a tail jump) */
void boss_award(const pstats *s)
{
    if (*g_bs2.ta_on) return;
    if (!(0.0f == s->exp)) {
        const float e = g_bs2_calls.exp(s->exp, g_ps->stats.level, s->level);
        g_ps->dirty |= 1;
        g_ps->stats.exp = xf32((long double)e + g_ps->stats.exp);
        g_bs2_calls.stats();
    }
    const int32_t gold = s->gold;
    if (!gold) return;
    float mul;
    memcpy(&mul, (const uint8_t *)&g_ps->equip + 0x10, 4);            /* 0x5799e0 */
    const float t = xf32((long double)gold * mul);
    const float f = xf32(floor((double)t));
    gold_add(crt_ftol(f));
}

#endif
/* FUN_004ba010 / YSF_00506cc0: ctx drawn (tree flags 2, no morph) as seen from h below at, looking up at it (D3DXMatrixLookAtLH(eye (x,
 * y − h, z), at, up); up given, else (−1, 0, 0) for up_x 1 and (0, 0, −1) otherwise: function statics), with proj as the
 * projection — the view, projection and their product set for it, then the saved view and projection back and their
 * product recomputed (not the saved one) */
void mirror_pass(const D3DMATRIX *proj, rmesh_ctx *ctx, const float *at, float h, int32_t up_x, const float *up)
{
    const float ax = at[0], ay = at[1], az = at[2];
    D3DMATRIX save_proj, save_view;
    memcpy(&save_proj, &g_view->proj, 64);
    const float look[3] = { ax, ay, az };
    memcpy(&save_view, &g_view->view, 64);
    float eye[3] = { ax, ay, az };
    if (!(*g_bs2.guard_m & 1)) {
        *g_bs2.guard_m |= 1;
        g_bs2.up_x[0] = -1.0f;
        g_bs2.up_x[1] = 0.0f;
        g_bs2.up_x[2] = 0.0f;
        g_bs2.up_z[0] = 0.0f;
        g_bs2.up_z[1] = 0.0f;
        g_bs2.up_z[2] = -1.0f;
    }
    const float *u = up;
    if (!u) u = up_x == 1 ? g_bs2.up_x : g_bs2.up_z;
    eye[1] = xf32((long double)eye[1] - h);
    D3DXMATRIX view, vp;
    D3DXMatrixLookAtLH(&view, (const D3DXVECTOR3 *)eye, (const D3DXVECTOR3 *)look, (const D3DXVECTOR3 *)u);
    memcpy(&g_view->view, &view, 64);
    memcpy(&g_view->proj, proj, 64);
    D3DXMatrixMultiply(&vp, &view, (const D3DXMATRIX *)proj);
    memcpy(&g_view->viewproj, &vp, 64);
    rs_draw_tree_morphed(ctx, 2, 0);
    memcpy(&g_view->view, &save_view, 64);
    memcpy(&g_view->proj, &save_proj, 64);
    D3DXMatrixMultiply(&vp, (const D3DXMATRIX *)&save_view, (const D3DXMATRIX *)&save_proj);
    memcpy(&g_view->viewproj, &vp, 64);
}
#ifndef DE_GAME_YSF

/* FUN_00473240 (SEH: the static's guard): where the attack picked (+0x2F8) goes — t the flat unit from the player toward the
 * arena's centre (0, 0, 3) (0x41f810), len the player's flat distance (0x403940, y 0): 0 the player + 4 t at y 8 (a draw
 * mod 3 non-zero) or 7; 1 / 2 the player + 2 t at y 5, unless already within 2 at y 5 (NaN: goes); 3 the centre + (12 for an
 * even draw, else 10) t, y 7 (an even draw) or 8; 4 the centre + 10 t at y 7; others nothing */
void boss2_pick_target(bs2_boss *o)
{
    float *c = g_bs2.centre;
    if (!(*g_bs2.guard_a & 1)) {
        *g_bs2.guard_a |= 1;
        c[0] = 0.0f;
        c[1] = 0.0f;
        c[2] = 3.0f;                                                  /* .rdata 0x531298 */
    }
    const struct gplayer *pl = player();
    float t[3], u[3], w[3];
    t[0] = xf32((long double)c[0] - pl->pos[0]);
    t[2] = xf32((long double)c[2] - pl->pos[2]);                      /* (t[1] unset: 0x41f810 writes it 0) */
    vec_xz_unit(t, t);
    u[0] = xf32((long double)pl->pos[0] - o->pos[0]);
    u[2] = xf32((long double)pl->pos[2] - o->pos[2]);
    u[1] = 0.0f;
    const float len = vec3_length(u);
    switch (o->next) {
    case 0:
        w[0] = xf32((long double)t[0] * 4.0);                         /* qword 0x52e8e8 */
        w[1] = xf32((long double)t[1] * 4.0);
        w[2] = xf32(4.0L * t[2]);
        o->to[0] = xf32((long double)pl->pos[0] + w[0]);
        o->to[1] = xf32((long double)pl->pos[1] + w[1]);
        o->to[2] = xf32((long double)pl->pos[2] + w[2]);
        o->to[1] = (int32_t)random_u15() % 3 ? 8.0f : 7.0f;
        return;
    case 1:
    case 2:
        if (2.0f > len && 5.0f == o->pos[1]) return;                  /* fcomp: test ah, 41h; jne / fcom: 44h; jnp */
        w[0] = xf32((long double)t[0] * 2.0);                         /* qword 0x52e900 */
        w[1] = xf32((long double)t[1] * 2.0);
        w[2] = xf32(2.0L * t[2]);
        o->to[0] = xf32((long double)w[0] + pl->pos[0]);
        (void)xf32((long double)pl->pos[1] + w[1]);                   /* (stored to a temporary, unread) */
        o->to[2] = xf32((long double)pl->pos[2] + w[2]);
        o->to[1] = 5.0f;
        return;
    case 3: {
        const float s = (int32_t)random_u15() % 2 ? 10.0f : 12.0f;
        w[0] = xf32((long double)s * t[0]);
        w[1] = xf32((long double)t[1] * s);
        w[2] = xf32((long double)s * t[2]);
        o->to[0] = xf32((long double)w[0] + c[0]);
        o->to[1] = xf32((long double)w[1] + c[1]);
        o->to[2] = xf32((long double)w[2] + c[2]);
        o->to[1] = (int32_t)random_u15() % 2 ? 8.0f : 7.0f;
        return;
    }
    case 4:
        w[0] = xf32((long double)t[0] * 10.0);                        /* qword 0x52eb30 */
        w[1] = xf32((long double)t[1] * 10.0);
        w[2] = xf32(10.0L * t[2]);
        o->to[0] = xf32((long double)w[0] + c[0]);
        (void)xf32((long double)w[1] + c[1]);
        o->to[2] = xf32((long double)w[2] + c[2]);
        o->to[1] = 7.0f;
        return;
    default:
        return;
    }
}

/* p = pos + (v turned by yaw + π/2: 0x420050, D3DXVec3Transform), each a float (out + pos: retail adds either way round) */
static void slam_point(const bs2_boss *o, const float *v, float *p)
{
    float m[16];
    mat_rot_y(m, xf32((long double)o->yaw + PI2_D));
    D3DXVECTOR4 r;
    D3DXVec3Transform(&r, (const D3DXVECTOR3 *)v, (const D3DXMATRIX *)m);
    p[0] = xf32((long double)o->pos[0] + r.x);
    p[1] = xf32((long double)o->pos[1] + r.y);
    p[2] = xf32((long double)o->pos[2] + r.z);
}
/* the squared distance to `to`, a float: (d0² + d1²) + d2² */
static float dist2_to(const float *to, const float *pos, float *d)
{
    d[0] = xf32((long double)to[0] - pos[0]);
    d[1] = xf32((long double)to[1] - pos[1]);
    d[2] = xf32((long double)to[2] - pos[2]);
    return xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]);
}
/* an attack's random direction about the yaw (±half degrees: fcos / fsin of yaw + k × 0.0174532 each, a float), flat unit */
static void spread_dir(const bs2_boss *o, float *d, int32_t mod, int32_t half)
{
    int32_t k = (int32_t)random_u15() % mod - half;
    d[0] = xf32(boss2_fcos(xf32((long double)k * DEG_D + o->yaw)));
    k = (int32_t)random_u15() % mod - half;
    d[2] = xf32(boss2_fsin(xf32((long double)k * DEG_D + o->yaw)));
    vec_xz_unit(d, d);
}

/* the scripted mode's head (+0x228 = 1) */
static void scripted_head(bs2_boss *o)
{
    if (o->act != o->s_act) {
        anim_set(&o->ctl, o->s_act, o->s_blend, o->s_ofs, o->s_stop);
        o->act = o->s_act;
    }
    if (o->s_alpha != o->alpha) {                                     /* fucompp: 44h; jnp (NaN: differs) */
        if (1.0f <= o->s_alpha_rate) o->alpha = o->s_alpha;           /* fcomp 41h; jp (NaN: approach) */
        else approach(&o->alpha, o->s_alpha, xf32((long double)o->s_alpha_rate * dt()));
    }
    if (!(0.0f == o->s_r)) {                                          /* (NaN: moves) */
        const long double k = dt();
        const float v0 = xf32(k * o->s_vel[0]), v1 = xf32((long double)o->s_vel[1] * k), v2 = xf32(k * o->s_vel[2]);
        o->pos[0] = xf32((long double)o->pos[0] + v0);
        o->pos[1] = xf32((long double)v1 + o->pos[1]);
        o->pos[2] = xf32((long double)v2 + o->pos[2]);
        float d[3];
        d[0] = xf32((long double)o->s_to[0] - o->pos[0]);
        d[1] = xf32((long double)o->s_to[1] - o->pos[1]);
        d[2] = xf32((long double)o->s_to[2] - o->pos[2]);
        const float s = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
        if ((long double)s <= (long double)o->s_r * o->s_r) o->s_r = 0.0f;   /* test ah, 41h; jp (NaN: kept) */
    }
    if (o->s_yaw_to != o->s_yaw) {
        const float a = ang_turn(xf32((long double)o->s_yaw_rate * dt()), o->s_yaw, o->s_yaw_to);
        o->s_yaw = a;
        D3DXMatrixRotationY((D3DXMATRIX *)&o->local, a);
    }
    if (o->s_fx) {
        geffect *fx = g_bs2_calls.fx_script(o->s_fx, s_zero3, s_zero3, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, 0, 0, -1);
        if (fx) fx_attach(fx, &o->xform, s_zero3, s_zero3, s_ones3, 2);
        o->s_fx = 0;
    }
    if (*g_bs2.whole && o->act == 1 && ++o->t == 90) {                /* the landing */
        const float v[3] = { -0x1.666666p-1f, -5.0f, -0x1.b33334p+0f };   /* .rdata 0x531a50, 0x531368, 0x531a4c */
        float p[3];
        slam_point(o, v, p);
        g_bs2_calls.fx_land(69, p, s_zero3, s_ones3, 0, 1, 0, 0.0f, 0.0f, 0, -1, -1);
        gs_play(109, 0x400);
        for (int i = 20; i; i--) g_bs2_calls.fx_land78(78, p, s_zero3, s_ones3, 0, 1, 0, 0.0f, 0.0f, 0, -1, -1);
        g_bs2.shake_amp[0] = 0.25f;
        g_bs2.shake_amp[1] = 0.25f;
        *g_bs2.shake_n = 40;
        g_bs2.shake_amp[2] = 0.0f;
        *g_bs2.blur = 0.5f;
        *g_bs2.blur_rate = -0x1.47ae14p-7f;                            /* .rdata 0x531a48: −0.01 */
        blur_centre_at(p);
        pad_cue(2);
    }
    if (o->alpha > 0.5f) {                                            /* fcomp: test ah, 5; jp */
        const int32_t k = crt_ftol(xf32(floor((double)o->ctl.t)));
        if (k == 0 || k == 113) {
            if (!o->snd_key) {
                o->snd_key = 1;
                gs_play(108, 0x400);
            }
        } else o->snd_key = 0;
    }
    if ((o->ctl.flags & 1) && o->act == 1) {
        o->act = 0;
        o->s_act = 0;
        anim_set(&o->ctl, 0, 0, 0, (uint32_t)-1);
    }
}

/* the slams (act 1 / 2 at frame 90): one 69 of the body's, 20 78s of no one's in random upward directions, the shake */
static void slam(bs2_boss *o)
{
    const float v[3] = { o->act == 1 ? -0x1.666666p-1f : 0x1.666666p-1f, -5.0f, -0x1.b33334p+0f };   /* 0x531a50 / 0x52fe6c */
    float p[3];
    slam_point(o, v, p);
    const float *f = g_bs2.fwd;
    g_bs2_calls.shot_slam((struct gplayer *)(void *)o, 0, 69, p[0], p[1], p[2], f[0], f[1], f[2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,
                         0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    gs_play(109, 0x400);
    for (int i = 20; i; i--) {
        float d[3];
        d[0] = (float)((int32_t)random_u15() % 100 - 50);
        d[2] = (float)((int32_t)random_u15() % 100 - 50);
        d[1] = (float)((int32_t)random_u15() % 60 + 30);
        vec3_normalize(d, d);
        g_bs2_calls.shot_slam78((struct gplayer *)(void *)o, 9, 78, p[0], p[1], p[2], d[0], d[1], d[2], 0x1.555556p-2f, 0.0f,
                               0x1.0b9af8p-6f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f);   /* .rdata 0x531a3c,
                                                                                                     * 0x5314a8 */
    }
    g_bs2.shake_amp[0] = 0.25f;
    *g_bs2.shake_n = 40;
    g_bs2.shake_amp[1] = 0.25f;
    g_bs2.shake_amp[2] = 0.0f;
    pad_cue(2);
}

/* act 7 (the fan): sound 111 at frame 34; frames 35..57 every k (5; 4 / 3 / 2 / 1 under 0.4 / 0.3 / 0.2 / 0.1 of the HP) a 77
 * of no one's toward the yaw ± 22°, turned up to 44° toward up (0x41f8a0), from 1 under the body, f19 by difficulty */
static void fan(bs2_boss *o, float frac)
{
    if (o->t == 34) gs_play(111, 0x400);
    int32_t k = 5;
    if ((long double)frac < 0x1.99999ap-2) k = 4;                     /* qword 0x52fee0; test cl(5), ah; jp */
    if (0x1.333334p-2f > frac) k = 3;                                 /* .rdata 0x52be3c; fcomp 41h; jne */
    if ((long double)frac < 0x1.99999ap-3) k = 2;                     /* qword 0x52feb8 */
    if ((long double)frac < 0x1.99999ap-4) k = 1;                     /* qword 0x52fde0 */
    if (!(o->t > 34 && o->t < 58 && o->t % k == 0)) return;
    float d[3];
    spread_dir(o, d, 44, 22);
    const float ang = xf32((long double)((int32_t)random_u15() % 45) * DEG_D);
    aim_turn(d, s_zero3, d, g_bs2.up, ang);
    const float px = xf32((long double)o->pos[0] + 0.0L);
    const float life = (float)g_bs2.fan_life[*g_bs2.difficulty];
    const float py = xf32((long double)o->pos[1] - 1.0);              /* qword 0x52c080 */
    const float pz = xf32(0.0L + o->pos[2]);
    const float f10 = xf32((long double)((int32_t)random_u15() % 6 + 8) / 60.0);   /* qword 0x52ebe0 */
    g_bs2_calls.shot_fan(0, 8, 77, px, py, pz, d[0], d[1], d[2], f10, 0.0f, 0x1.0b9af8p-6f, 0.0f, 1.0f, 0, 0, 0, 0.0f, life,
                        37.0f, 0.0f, 0.0f);
}

/* act 6 (the spray): sound 110 at frame 16; at 60 effect 66 at the body turned −π/2 − yaw, attached; frames 151..359 every
 * third a 180 of the body's toward the yaw ± 45° turned 20..69° down, from a point offset (x ±4, y ±1.5, −1) in its frame */
static void spray(bs2_boss *o)
{
    if (o->t == 16) gs_play(110, 0x400);
    if (o->t == 60) {
        const float rot[3] = { 0.0f, xf32(NPI2_D - (long double)o->yaw), 0.0f };
        geffect *fx = g_bs2_calls.fx_spray(66, o->pos, rot, s_ones3, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
        if (fx) fx_attach(fx, &o->xform, s_zero3, rot, s_ones3, 1);
    }
    if (!(o->t > 150 && o->t < 360 && o->t % 3 == 0)) return;
    float d[3];
    spread_dir(o, d, 90, 45);
    float v[3];
    v[0] = xf32((long double)((int32_t)random_u15() % 32 - 16) * 0.25);      /* qword 0x52ec78 */
    v[1] = xf32((long double)((int32_t)random_u15() % 32 - 16) * 0.09375);   /* qword 0x531a28 */
    v[2] = -1.0f;
    float m[16];
    mat_rot_y(m, xf32((long double)o->yaw + PI2_D));
    D3DXVECTOR4 r;
    D3DXVec3Transform(&r, (const D3DXVECTOR3 *)v, (const D3DXMATRIX *)m);
    float p[3];
    p[0] = xf32((long double)r.x + o->pos[0]);
    p[1] = xf32((long double)o->pos[1] + r.y);
    p[2] = xf32((long double)o->pos[2] + r.z);
    const float ang = xf32((long double)((int32_t)random_u15() % 50 + 20) * NDEG_D);
    aim_turn(d, s_zero3, d, g_bs2.up, ang);
    const float f11 = xf32((long double)((int32_t)random_u15() % 8 - 4) * 0x1.a36e2ep-12);   /* qword 0x531a10 */
    const float f10 = xf32((long double)((int32_t)random_u15() % 6 + 8) / 60.0);
    g_bs2_calls.shot_spray((struct gplayer *)(void *)o, 10, 180, p[0], p[1], p[2], d[0], d[1], d[2], f10, f11, 0x1.a36e2ep-13f,
                          0.0f, 1.0f, 0, 0, 2, 0x1.1df46ap-6f, 8.0f, 0x1.921fb6p-2f, 1.0f, 0.0f);   /* .rdata 0x531a18,
                                                                                               * 0x531448, 0x531a1c */
}

/* idle (act 0, HP ≥ 1): the pick (by the HP fraction: over 0.8 one draw mod 3; over 0.6 up to three mod 4 while under 3;
 * over 0.1 up to three mod 5 while under 4; else up to four; NaN the last), a third 3 in a row → 1 or 2, kept in hist, wait
 * = trunc(wait_tab[pick] × frac), its target (0x473240); waiting it counts down; picked and arrived it starts the attack */
static void idle(bs2_boss *o, float frac)
{
    if (o->next) {
        if (o->arrived) {
            switch (o->next) {                                        /* jump table .text 0x47544c */
            case 1: o->act = 1; break;
            case 2: o->act = 2; break;
            case 3: o->act = 6; break;
            case 4: o->face_stop = 0; o->act = 7; break;
            default: break;
            }
        }
        return;
    }
    if (o->wait) {
        o->wait--;
        return;
    }
    if ((long double)frac > 0x1.99999ap-1) {                          /* qword 0x52f8c8 */
        o->next = (int32_t)random_u15() % 3;
    } else if ((long double)frac > 0x1.333334p-1) {                   /* qword 0x5311d0 */
        o->next = (int32_t)random_u15() % 4;
        if (o->next < 3) o->next = (int32_t)random_u15() % 4;
        if (o->next < 3) o->next = (int32_t)random_u15() % 4;
    } else {
        const int many = !((long double)frac > 0x1.99999ap-4);         /* qword 0x52fde0 (NaN: many) */
        o->next = (int32_t)random_u15() % 5;
        if (o->next < 4) o->next = (int32_t)random_u15() % 5;
        if (many && o->next < 4) o->next = (int32_t)random_u15() % 5;
        if (o->next < 4) o->next = (int32_t)random_u15() % 5;
    }
    int32_t n = o->hist[0] == 3;
    if (o->hist[1] == 3) n++;
    if (n >= 2) o->next = 2 - ((int32_t)random_u15() % 2 != 0);
    o->hist[o->hist_i] = o->next;
    o->hist_i = (o->hist_i + 1) % 2;
    o->arrived = 0;
    o->wait = (int32_t)trunc64(u2ld(g_bs2.wait_tab[o->next]) * frac);
    boss2_pick_target(o);
}

/* the walk and turn (a whole sub-step of the fight): t++; within speed of `to` it is there (arrived; it faces the arena's
 * (0, 3) in act 7, else the player), else it steps speed toward it (not in act 3) and faces its way; yaw_to into [0, 2π]
 * (one turn each way), yaw turned toward it the short way by yaw_rate (0.0001 faster each sub-step), or set (rate π/120)
 * when within it */
static void walk(bs2_boss *o)
{
    o->t++;
    float d[3], v[3];
    d[0] = xf32((long double)o->to[0] - o->pos[0]);
    d[1] = xf32((long double)o->to[1] - o->pos[1]);
    d[2] = xf32((long double)o->to[2] - o->pos[2]);
    memcpy(v, d, 12);
    const float s = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
    float a;
    if ((long double)s < (long double)o->speed * o->speed) {          /* test ah, 5; jp (NaN: walks) */
        memcpy(o->pos, o->to, 12);
        o->arrived = 1;
        if (o->act == 7) {
            const float y = xf32(3.0L - o->pos[2]);                   /* qword 0x52ddc0 */
            const float x = xf32(0.0L - o->pos[0]);
            a = xf32(crt_atan2(y, x));
        } else {
            const struct gplayer *pl = player();
            const float y = xf32((long double)pl->pos[2] - o->pos[2]);
            const float x = xf32((long double)pl->pos[0] - o->pos[0]);
            a = xf32(crt_atan2(y, x));
        }
    } else {
        vec3_normalize(v, v);
        if (o->act != 3) {
            const float k = o->speed;
            d[0] = xf32((long double)k * v[0]);
            d[1] = xf32((long double)k * v[1]);
            d[2] = xf32((long double)k * v[2]);
            o->pos[0] = xf32((long double)d[0] + o->pos[0]);
            o->pos[1] = xf32((long double)o->pos[1] + d[1]);
            o->pos[2] = xf32((long double)o->pos[2] + d[2]);
        }
        vec3_normalize(v, v);
        a = xf32(crt_atan2(v[2], v[0]));
    }
    o->yaw_to = a;
    if (0.0f > o->yaw_to) o->yaw_to = xf32((long double)o->yaw_to + TWO_PI_D);   /* fcomp 41h; jne */
    if ((long double)o->yaw_to > TWO_PI_D) o->yaw_to = xf32((long double)o->yaw_to - TWO_PI_D);
    const int dl = o->yaw > o->yaw_to;                                /* fcompp 41h; jne (NaN: 0) */
    const float diff = dl ? xf32((long double)o->yaw - o->yaw_to) : xf32((long double)o->yaw_to - o->yaw);
    long double dd = diff;
    int cl = 0;
    if ((long double)diff > PI_D) {                                   /* (NaN: no) */
        cl = 1;
        dd = xf32(TWO_PI_D - (long double)diff);
    }
    if ((long double)o->yaw_rate > dd) {                              /* (NaN: turns) */
        o->yaw = o->yaw_to;
        o->yaw_rate = 0x1.aceeap-6f;                                  /* .rdata 0x531a08: π / 120 */
        return;
    }
    if (dl == cl) o->yaw = xf32((long double)o->yaw_rate + o->yaw);
    else o->yaw = xf32((long double)o->yaw - o->yaw_rate);
    o->yaw_rate = xf32((long double)o->yaw_rate + 0x1.a36e2ep-14);    /* qword 0x531190 */
}

/* the fight's whole sub-step (+0x228 = 0): idle or the attack, then the walk */
static void fight(bs2_boss *o)
{
    const float frac = xf32((long double)o->stats.hp / o->stats.max_hp);
    if (o->act == 0 && o->stats.hp >= 1.0f) {                         /* fcomp 41h; jp (NaN: not idle) */
        idle(o, frac);
        float d[3];
        if ((long double)dist2_to(o->to, o->pos, d) > 0x1.47ae16p-7) o->act = 3;   /* qword 0x531a40 */
        if (o->act) {
            o->t = 0;
            anim_set(&o->ctl, o->act, 1, 0, (uint32_t)-1);
        }
        walk(o);
        return;
    }
    if ((o->act == 1 || o->act == 2) && o->t == 90) slam(o);
    if (o->act == 7) fan(o, frac);
    if (o->act == 6) spray(o);
    if (o->ctl.flags & 1) {                                           /* the motion ended */
        if (o->stats.hp >= 1.0f) gs_play(108, 0x400);                 /* fcomp 41h; jp */
        const int32_t a = o->act;
        if (a == 3) o->act = 4;
        else if (a == 4) {
            float d[3];
            if (dist2_to(o->to, o->pos, d) < 0x1.47ae16p-7f) o->act = 5;   /* .rdata 0x531a0c */
        } else {
            o->act = 0;
            o->t = 0;
            if (a != 5) o->next = 0;
        }
        anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);
    }
    walk(o);
}

/* dying (HP under 1): it rises 0.1 and spins 6° a whole sub-step (to / yaw_to with it); each volume not yet burst, one in 64
 * draws (the draw inlined: every volume draws), bursts — a scale 0.3..0.79 each axis (three draws), then one in 8 dust (7,
 * tex 402) else effect 64 at its centre */
static void dying(bs2_boss *o)
{
    o->pos[1] = xf32((long double)o->pos[1] + 0x1.99999ap-4);         /* qword 0x52fde0 */
    o->to[1] = o->pos[1];
    o->yaw = xf32((long double)o->yaw + 0x1.aceeap-4);                /* qword 0x531a00: π / 30 */
    o->yaw_to = o->yaw;
    int32_t i = 0;
    for (gcoll *c = &o->coll; c; c = c->next, i++) {
        if ((int32_t)random_u15() % 64) continue;                     /* (inlined: 0x5e6520 / 0x5e6a9c, reload 0x40c550) */
        if (((const uint8_t *)o)[0x331 + i]) continue;                /* (read before the bound: past burst[] from 36 on) */
        if (i >= 36) continue;
        float sc[3];
        sc[0] = xf32((long double)((int32_t)random_u15() % 50) * 0x1.47ae14p-7 + 0x1.333334p-2);   /* qwords 0x531588,
                                                                                                * 0x5311d8 */
        sc[1] = xf32((long double)((int32_t)random_u15() % 50) * 0x1.47ae14p-7 + 0x1.333334p-2);
        sc[2] = xf32((long double)((int32_t)random_u15() % 50) * 0x1.47ae14p-7 + 0x1.333334p-2);
        if ((int32_t)random_u15() % 8 == 0) {
            const float size = xf32((long double)((int32_t)random_u15() % 100) * 0x1.47ae14p-8 + 0x1.19999ap-1);   /* 0x531470,
                                                                                                          * 0x531530 */
            xx_dust(7, 402, 0xc0bda684u, 0, 2, 1, c->at, size, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0);   /* .rdata 0x530fa8,
                                                                                                  * 0x530fac */
        } else {
            g_bs2_calls.fx_burst(64, c->at, s_zero3, sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
        }
        o->burst[i] = 1;
    }
}

/* the camera's terms (+0x228 = 0, drawing): dist_to = |boss − player| × 0.5 + 30; pitch_to = 0.5 − min(dy, 8) × 0.034; the
 * first time both set, then each eased by 0.06 / 0.004 of the gap unless within it (NaN: eased) */
static void cam_terms(bs2_boss *o)
{
    const struct gplayer *pl = player();
    float d[3];
    d[0] = xf32((long double)o->pos[0] - pl->pos[0]);
    d[1] = xf32((long double)o->pos[1] - pl->pos[1]);
    d[2] = xf32((long double)o->pos[2] - pl->pos[2]);
    o->dist_to = xf32((long double)vec3_length(d) * 0.5 + 30.0);    /* qwords 0x52dab8, 0x530988 */
    if ((long double)d[1] > 8.0) d[1] = 8.0f;                         /* qword 0x52dad0 */
    const float p = xf32(0.5L - (long double)d[1] * 0x1.16872cp-5);  /* qword 0x5319f8 */
    o->pitch_to = p;
    if (!o->cam_init) {
        o->cam_init = 1;
        o->dist = o->dist_to;
        o->pitch = p;
        return;
    }
    const float g = xf32((long double)o->dist_to - o->dist);
    const float ga = g < 0.0f ? xf32(-(long double)g) : g;            /* test ah, 5; jp */
    if (0x1.eb851ep-5 > (long double)ga) o->dist = o->dist_to;        /* qword 0x5319f0; test 41h; jne */
    else o->dist = xf32((long double)g * 0x1.eb851ep-5 + o->dist);
    const float h = xf32((long double)p - o->pitch);
    const float ha = h < 0.0f ? xf32(-(long double)h) : h;
    if (0x1.0624dep-8f > ha) o->pitch = p;                            /* .rdata 0x5319e8 */
    else o->pitch = xf32((long double)h * 0x1.0624dep-8 + o->pitch);  /* qword 0x5319e0 */
}

/* FUN_00473600 (GoBoss2::vf8; `and esp, ~0Fh`): unpaused — the motion stepped (dt); scripted, its head; the face's cross-fade;
 * on a whole sub-step: the HUD, 0x448da0, the points (0x4e3c30) onto the volumes (the first 1 lower), the weak spot onto the
 * first volume (its radius + 0.4) and its damage off the HP (the kill: the award with the player alive, the motion 0), the
 * dying pad cues, the flash's decay; the fight (unscripted); dying; the frame. Drawing: the camera's terms (unscripted), the
 * record, the mirror pass and the shadow */
void boss2_update(bs2_boss *o)
{
    if (!*g_bs2.paused) {
        anim_step(&o->ctl, dt());
        if (o->scripted == 1) scripted_head(o);
        if (1.0f == o->face_t) {                                      /* fcom 44h; jp (NaN: fades) */
            const int32_t cur = o->face;
            uint32_t nx = (uint32_t)cur;
            if (o->act == 7) {
                if (!o->face_stop) nx++;
                if (nx > 3) {                                         /* jbe (unsigned) */
                    o->face_stop = 1;
                    nx = 0;
                }
            } else nx = 0;
            if ((uint32_t)cur != nx) {
                o->face_prev = cur;
                o->face_t = 0.0f;
                o->face = (int32_t)nx;
            }
        } else {
            const float k = xf32((long double)dt() * 0x1.eb851ep-6);  /* qword 0x531658: 0.03 */
            o->face_t = xf32((long double)k + o->face_t);
            if (o->face_t > 1.0f) o->face_t = 1.0f;                   /* fcomp st(1) 41h; jne (NaN: kept) */
        }
        if (*g_bs2.whole) {
            if (o->stats.hp != o->hud_hp) {
                o->hud_hp = o->stats.hp;
                hud_set(g_bs2.hud, o->hud_id, 6, o->stats.hp, o->stats.max_hp);
            }
            obj_dec_counts(o);
            anim_points(o->ctx[0]);
            const ranim_pt *pts = o->ctx[0]->pts;
            uint32_t k = 0;
            for (gcoll *c = &o->coll; c; c = c->next, k++) {          /* (retail tests &coll for NULL first) */
                memcpy(c->at, pts[k].pos, 12);
                if (k == 0) {
                    c->at[0] = xf32((long double)c->at[0] + 0.0L);
                    c->at[1] = xf32((long double)c->at[1] - 1.0L);
                    c->at[2] = xf32((long double)c->at[2] + 0.0L);
                }
            }
            gxx *sp = o->spot;
            float taken = 0.0f;
            memcpy(sp->pos, o->coll.at, 12);
            memcpy(sp->coll.at, o->coll.at, 12);
            sp->coll.r = o->coll.r;
            memcpy(sp->hit_at, o->coll.at, 12);
            sp->hit_r = o->coll.r;
            if (!(0.0f == sp->u.attack.dealt)) {                      /* (NaN: taken) */
                taken = xf32(0.0L + sp->u.attack.dealt);
                sp->u.attack.dealt = 0.0f;
            }
            sp->coll.r = xf32((long double)sp->coll.r + 0x1.99999ap-2); /* qword 0x52fee0 */
            if (taken > 0.0f) {
                o->stats.hp = xf32((long double)o->stats.hp - taken);
                if (1.0f > o->stats.hp) {                             /* fcompp 41h; jne */
                    *g_bs2.ta_run = 0;
                    o->stats.hp = 0.0f;
                    if (!o->dead) {
                        o->dead = 1;
                        gs_play(101, 0x400);
                        if (g_ps->stats.hp >= 1.0f) {                 /* 0x579a6c; fcomp 41h; jp */
                            *g_bs2.won = 1;
                            *g_bs2.boss_on = 0;
                            boss_award(&o->stats);
                            player()->no_hit = 420;
                        }
                        o->act = 0;
                        anim_set(&o->ctl, 0, 1, 0, (uint32_t)-1);
                    }
                }
            }
            if (1.0f > o->stats.hp) {
                if (o->die_t == 0 || o->die_t == 60) pad_cue(5);
                if (o->die_t == 120) pad_cue(4);
                o->die_t++;
            }
            sp->u.attack.kind = 0;
            if (!(0.0f == o->flash)) {
                const float k = xf32((long double)dt() * 0x1.333334p-4);   /* qword 0x530f78: 0.075 */
                o->flash = xf32((long double)o->flash - k);
                if (o->flash < 0.0f) o->flash = 0.0f;                 /* test ah, 5; jp */
            }
            if (o->scripted == 0) fight(o);
            if (1.0f > o->stats.hp) dying(o);
            float m1[16];
            mat_rot_y(m1, xf32((long double)o->yaw + PI2_D));
            memcpy(&m1[12], o->pos, 12);
            D3DXMATRIX id, out;
            memcpy(&id, g_identity, 64);
            D3DXMatrixMultiply(&out, (const D3DXMATRIX *)m1, &id);
            memcpy(&o->xform, &out, 64);
            anim_ctl_pose(&o->ctl, &o->xform, (const D3DMATRIX *)g_identity);
        }
    }
    if (!*g_bs2.follow) return;
    if (o->scripted == 0) cam_terms(o);
    const rmesh_ctx *cx = o->ctx[0];
    const float c[3] = { xf32((long double)ctx_f(cx, 0x94) + o->pos[0]), xf32((long double)ctx_f(cx, 0x98) + o->pos[1]),
                         xf32((long double)ctx_f(cx, 0x9c) + o->pos[2]) };   /* the model's bounding sphere (+0x94, r +0xA0) */
    if (!rs_frustum_sphere(c, ctx_f(cx, 0xa0))) return;
    drawrec_cb *r = draw_alloc(6, 0, 36);
    if (r) {
        r->h.key0 = (int32_t)(g_rspecial->seq & 0xffffff);
        g_rspecial->seq++;
        const float *eye = g_view->eye;
        const float d0 = xf32((long double)eye[0] - o->pos[0]);
        const float d1 = xf32((long double)eye[1] - o->pos[1]);
        const float d2 = xf32((long double)eye[2] - o->pos[2]);
        r->h.key1 = crt_ftol((((long double)d1 * d1 + (long double)d0 * d0) + (long double)d2 * d2) * 10000.0);   /* qword
                                                                                                         * 0x531250 */
        r->fn = g_bs2.draw_cb;
        r->arg = (uint32_t)(uintptr_t)o;
    }
    float at[3] = { o->pos[0], 0.0f, o->pos[2] };
    (void)xf32((long double)o->pos[1] - 1.0);                         /* (retail's y − 1: overwritten below, dead) */
    float size, y;
    int32_t list;
    uint32_t rgba;
    if (mirror_rt_begin(&o->mirror) < 0) {
        size = 0x1.0cccccp+1f;                                        /* .rdata 0x52fdc4: 2.1 */
        list = 3;
        rgba = 0xc0000000u;
        y = o->scripted ? 11.5f : 0.0f;                               /* .rdata 0x5319d8 */
    } else {
        anim_pose(o->ctx[1], &o->xform, &o->local, o->ctl.t, 0, 0x7fffffff, 0.0f);
        mirror_pass((const D3DMATRIX *)(const void *)&o->mirror, o->ctx[1], o->pos, 36.0f, 0, 0);
        mirror_rt_end();
        size = 8.0f;
        list = 4;
        if (o->scripted) {
            rgba = 0x80000000u;
            y = 11.5f;
        } else {
            rgba = 0x60000000u;
            y = 0.0f;
        }
    }
    at[1] = y;
    if (g_bs2_calls.decal(list, rgba, at, size, y, 2)) shadow_blob(list, rgba, at, size, y, 2, g_bs2.up);
}

/* FUN_00472c60 (SEH, /GS; the script layer's 0x4967a0 after the constructor 0x473180): its two models (0x4e7f80(path, 1, 2);
 * none: RuntimeError line 73 ".\object\go_boss2.cpp", the status 0x5e64cc and the path), the first's materials flagged
 * (0x4e6870); alpha 1, its stats (0x446af0); speed 7/30, yaw / yaw_to 3π/2, yaw_rate π/60, dist 26, pitch 0.12, hist −1; the
 * motion controller (0x4e8b10(ctx[0], 13)) at motion 0; face_t 1; its volumes: coll (0x88, mask 3) and the model's points − 1
 * more (new[] zeroed, chained), each with coll's flags and mask, a sphere, the point's +0x20 its radius; the weak spot (a
 * GoXx, sub 16 boss 1, r 0.5, nvol 1) with its stats, atk_add 1; the mirror's 512 × 512 target (its texture → 0x5e6190); a boss
 * fight on; with DP3Bump the light 0x57a1a4 = (0.2745098 × 3, 1); its 10 sounds preloaded */
void boss2_setup(bs2_boss *o)
{
    for (uint32_t i = 0; i < 2; i++) {
        rmesh_ctx *m = g_bs2_calls.model(g_bs2.models[i], 1, 2);
        o->ctx[i] = m;
        if (!m) {
            char msg[300];
            rt_format(msg, 300, *g_bs2.load_code, g_bs2.models[i], 0);
            rt_throw(73, ".\\object\\go_boss2.cpp", msg);              /* (0x4c4420 + _CxxThrowException) */
        }
        if (i == 0) g_bs2_calls.model_flags(o->ctx[0]);
    }
    o->alpha = 1.0f;
    g_bs2_calls.stats_init(1, &o->stats);
    o->speed = 0x1.ddddde0p-3f;                                       /* .rdata 0x531990: 0.23333333 */
    o->t = 0;
    o->next = 0;
    o->yaw_to = 0x1.2d97c8p+2f;                                       /* .rdata 0x5315e0: 3π/2 */
    o->arrived = 0;
    o->yaw = 0x1.2d97c8p+2f;
    o->wait = 0;
    o->yaw_rate = 0x1.aceeap-5f;                                      /* .rdata 0x531354: π/60 */
    o->dist = 26.0f;
    o->pitch = 0x1.eb851ep-4f;                                        /* .rdata 0x5310c0: 0.12 */
    o->hist[0] = -1;
    o->hist[1] = -1;
    o->act = 0;
    g_bs2_calls.anim_init(&o->ctl, o->ctx[0], 13);
    anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);
    o->face_t = 1.0f;
    o->ncontact = 10;
    o->contacts = o->contact;
    o->coll.flags = 0x88;
    o->coll.mask = 3;
    const uint32_t n = o->ctx[0]->npts;
    o->nvol = n;
    if (n > 1) {
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);   /* (mul; seto: −1 on overflow) 0x4f5c68 */
        o->vols = v;
        memset(v, 0, (o->nvol - 1) * 44u);
        o->coll.next = o->vols;
        for (uint32_t i = 0; i < o->nvol - 2; i++) o->vols[i].next = &o->vols[i + 1];
        const ranim_pt *pt = o->ctx[0]->pts;
        for (gcoll *c = &o->coll; c; c = c->next, pt++) {            /* (retail tests &coll for NULL first) */
            c->flags = o->coll.flags;
            c->mask = o->coll.mask;
            c->cyl = 0;
            c->r = pt->on;                                            /* the point's +0x20 */
        }
    }
    gxx_atk_spec s = { 1, 0, 0.5f, 0, 1 };
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);              /* 0x403680 (retail's catch, 0x403a60, cannot run) */
    gxx *x = slot ? xx_new(slot) : 0;
    o->spot = x;
    xx_attack_setup(x, &s);                                           /* (retail: no NULL test — a full pool crashes) */
    memcpy((uint8_t *)o->spot + 0xd4, &o->stats, 0x34);
    o->spot->atk_add = 1.0f;
    if (g_bs2_calls.target(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f) >= 0)   /* .rdata 0x52ce58, 0x52fe50,
                                                                                               * 0x52da70 */
        *g_bs2.mirror_tex = (uint32_t)(uintptr_t)o->mirror.tex;
    *g_bs2.boss_on = 1;
    if (*g_dp3bump) {
        g_bs2.light[0] = 0x1.19191ap-2f;                               /* .rdata 0x53183c: 70 / 255 */
        g_bs2.light[1] = 0x1.19191ap-2f;
        g_bs2.light[2] = 0x1.19191ap-2f;
        g_bs2.light[3] = 1.0f;
    }
    for (uint32_t j = 0; j < 10; j++) fx_preload(g_bs2.sounds[j]);
}

/* FUN_00473180 (SEH: the members' unwinding): GoBase class 3, id (++0x5a0aec & 0xFFFFFF) | 0x03000000; GoBoss2's vtable; the
 * controller (+0x170: 0x4e8ae0); the mirror's texture and surfaces (+0x3E0..+0x3EC) 0; then +0x160..+0x39F zeroed (the
 * controller included) */
bs2_boss *boss2_new(void *o)
{
    uint8_t *b = o;
    const uint32_t id = ++*g_bs2.seq;
    gobase_init(o, 3, (id & 0xffffffu) | 0x3000000u);                 /* (0x4731c4, depth 0x2c) */
    ((gobj *)o)->vt = g_bs2.vt;
    anim_ctl_new((struct ranim_ctl *)(void *)(b + 0x170));            /* (0x4731e4, depth 0x24) */
    memset(b + 0x3e0, 0, 16);
    memset(b + 0x160, 0, 0x240);
    return o;
}

/* FUN_00472a90 (SEH): the member at +0x160's destructor — its controller's (+0x10 → the boss's +0x170: 0x4e85a0). Only the
 * constructor's unwinding (0x5254bc) reaches it; the destructor 0x472ae0 inlines it */
void boss2_parts_dtor(void *m)
{
    g_bs2_calls.parts_ctl_free((ranim_ctl *)(void *)((uint8_t *)m + 0x10));
}

/* FUN_00472ae0 (SEH): GoBoss2's vtable; the volumes freed (delete[]); its three models dropped (0x4dc450(+0x160 [i], 1): no
 * test, rc_release skips 0); the weak spot let go (its hold − 1, dead, not live); the mirror released twice (0x4b9cc0: the
 * call and the member's destructor); the controller's destructor (0x4e85a0); GoBase's vtable */
void boss2_dtor(bs2_boss *o)
{
    ((gobj *)o)->vt = g_bs2.vt;
    if (o->vols) {
        g_sys.delete_arr(o->vols);                                    /* 0x472b26 → 0x4f5e66 (depth 0x2c) */
        o->vols = 0;
    }
    for (int i = 0; i < 3; i++) g_bs2_calls.release(o->res[i], 1);    /* (retail tests &res for NULL first) */
    gobj *x = (gobj *)(void *)o->spot;
    if (x) {
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    g_bs2_calls.mirror_free(&o->mirror);
    g_bs2_calls.mirror_free2(&o->mirror);
    g_bs2_calls.ctl_free(&o->ctl);
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* .rdata 0x52f810 */
}

/* FUN_00473110: the destructor 0x472ae0; flags bit 0: freed to its pool (0x559da4, the free 0x472be0) */
gobj *boss2_delete(gobj *o, int32_t flags)
{
    boss2_dtor((bs2_boss *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_BOSS2], o);
    return o;
}
#endif
