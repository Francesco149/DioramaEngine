/* gboss7.c — GoBoss7 (Galba-Roa): the update and its helpers. See gboss7.h. x87 as gboss5.c: each retail `fstp dword` forced
 * (xf32), values kept on the x87 stack long double, sums in retail's order, every compare as retail orders it (`fcom a;
 * fnstsw; test ah, 41h; jne` = enter only when a > b; `test ah, 5; jp` = enter only when a < b; `test ah, 44h; jnp` = skip
 * only when equal; `test ah, 41h; jp` = enter when a ≤ b; `test ah, 1; jne` = enter when a ≥ b); __ftol2_sse is crt_ftol;
 * qword constants hex doubles (their .rdata VA beside), dword ones floats. The inlined generator draws are random_u15 (the
 * `shr 0Fh … and 1FFC8h … shr 2` form keeps the same top 15 bits) or random_u32 (the whole tempered word), in retail's order.
 * The inlined table square roots are sqrt_tab. The /GS cookie checks are not ported. */
#include "gboss7.h"
#include "gboss7s.h"
#include "retail_data.h"
#include <math.h>
#include <string.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "crtm.h"
#include "crt_stdio.h"
#include "gactnew.h"
#include "gaim.h"
#include "gboss2.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmath.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxx17.h"
#include "gxxnew.h"
#include "pacer.h"
#include "ranim.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rmesh.h"

static inline float xf32(long double x) { volatile float v = x; return v; }

/* the object's fields (the set-up 0x482310 / the update) */
#define B7_POS 0x050      /* float[3] (the frame +0x20's translation) */
#define B7_STATS 0x0d4    /* pstats: max_hp +0xD4, hp +0xD8, def +0xE0 */
#define B7_AIM 0x1a0      /* D3DMATRIX the breath's (0x41fad0 toward dir; translation the f_0013 point + 1.5 dir) */
#define B7_CTX 0x1e0      /* rmesh_ctx *[3] */
#define B7_CTL 0x1f0      /* ranim_ctl */
#define B7_ALPHA 0x290    /* 1 at the set-up; down 1/120 a sub-step once faded */
#define B7_FLASH 0x298    /* down 0.075 × dt to 0 */
#define B7_HUDHP 0x29c    /* the HP the HUD last got */
#define B7_ACT 0x2a0      /* the motion */
#define B7_ATKID 0x2a4
#define B7_Q 0x2a8        /* wg_bqueue */
#define B7_VOLS 0x304     /* gcoll * */
#define B7_SPOTS 0x358    /* gxx *[6] */
#define B7_SUB 0x370      /* whole sub-steps in the motion (0 at its end) */
#define B7_TGT 0x374      /* float[3] the walk's / leap's point */
#define B7_SPEED 0x380    /* the walk's step (by difficulty; 0.0267 in phase 1) */
#define B7_YAW 0x384
#define B7_YAWTO 0x388
#define B7_TURN 0x38c     /* the turn's step (0.75° in phase 1) */
#define B7_MOVE 0x390     /* the AI's move (0..9) */
#define B7_WAIT 0x394     /* the AI's wait */
#define B7_PHASE 0x398
#define B7_VEL 0x39c      /* float[3] the leap's (y − 0.018 a sub-step) */
#define B7_DIR 0x3a8      /* float[3] the head's (the breath's direction) */
#define B7_LOOK 0x3b4     /* float[3] toward the player from f_0010 (normalized) */
#define B7_CAMEYE 0x3c0   /* float[3] the fight camera's eye (gscr / camera mode) */
#define B7_CAMAT 0x3cc    /* float[3] its look-at */
#define B7_CAMK 0x3e4     /* float[6]: dist / its target (18 | 14), rate / target (0.7 | 0.2), k / target (1 | 0.7) */
#define B7_CAMON 0x3fc    /* uint8 */
#define B7_VOLT 0x3fd     /* uint8[] a wait per volume (the death's bursts) */
#define B7_FADE 0x464     /* float 0..1 (the dying fade in; the melt down) */
#define B7_MELT 0x468     /* uint8 */
#define B7_H 0x46c        /* float[200] the melt's node heights (1 at the set-up) */
#define B7_MELTY 0x78c    /* float the melt's level (4 at the set-up; − 0.02 a sub-step) */
#define B7_DEAD 0x790     /* uint8 */
#define B7_HURT 0x794     /* sub-steps the arms' spots stay on (12) */
#define B7_SPINT 0x798    /* the core's spin's sub-steps left */
#define B7_AXIS 0x79c     /* float[3] its axis */
#define B7_SPIN 0x7a8     /* its angle (+ 0.0698 a sub-step) */
#define B7_DIET 0x7ac     /* the death clock */
#define B7_RIBW 0x7f0     /* the ribbons' weight */
#define B7_RIBS 0x7f4     /* rfx_ribbon *: [3] */
#define B7_RIBON 0x7f8
#define B7_MIRROR 0x800   /* gxx_mirror */
#define F(off) (*(float *)(void *)(o + (off)))
#define I(off) (*(int32_t *)(void *)(o + (off)))
#define U8(off) (*(uint8_t *)(o + (off)))
#define FV(off) ((float *)(void *)(o + (off)))
#define CTX(i) (((rmesh_ctx **)(void *)(o + B7_CTX))[i])
#define CTL ((ranim_ctl *)(void *)(o + B7_CTL))
#define Q ((wg_bqueue *)(void *)(o + B7_Q))
#define SPOT(i) (((gxx **)(void *)(o + B7_SPOTS))[i])
#define COLL ((gcoll *)(void *)(o + 0xa0))
#define RIBS (*(rfx_ribbon **)(void *)(o + B7_RIBS))
#define STATS ((pstats *)(void *)(o + B7_STATS))

#define PI_D 0x1.921fb6p+1        /* qword 0x5311f8: (double)(float)π */
#define PI2_D 0x1.921fb6p+0       /* qword 0x52c0a8: (double)(float)(π / 2) */
#define TWO_PI_D 0x1.921fb6p+2    /* qword 0x52c0a0: (double)(float)2π */
#define C05 0x1p-1                /* qword 0x52dab8 */
#define C15 0x1.8p+0              /* qword 0x52fde8 */
#define C001 0x1.47ae14p-7        /* qword 0x531588: (double)0.01f */
#define C0005 0x1.47ae14p-8       /* qword 0x531470: (double)0.005f */

static uint8_t s_paused, s_whole, s_follow;
static struct gplayer *s_players[3];
static int32_t s_ta_run, s_won, s_boss_on, s_shake_n;
static float s_shake[3], s_sc_death[3], s_sc_fire[3];
static uint32_t s_sc_guard, s_draw_seq;
static float s_eye[3];
static const float s_up[3] = { 0.0f, 1.0f, 0.0f }, s_fwd[3] = { 0.0f, 0.0f, 1.0f };
static const D3DMATRIX s_identity = { { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } } };
static void ribbon_cb(drawrec *r, uint32_t arg) { fx_ribbon_draw(r, (rfx_ribbon *)(uintptr_t)arg); }
static void draw_cb(drawrec *r, uint32_t arg) { boss7s_draw(r, (bs7s_boss *)(uintptr_t)arg); }   /* 0x482930 (gboss7s.c) */
bs7_refs g_bs7 = { &s_paused, &s_whole, &s_follow, s_players, 0, &s_ta_run, &s_won, &s_boss_on, s_shake, &s_shake_n,
                   s_sc_death, s_sc_fire, &s_sc_guard, s_eye, &s_draw_seq, s_up, s_fwd, &s_identity, draw_cb, ribbon_cb };
static void shot_c(bs7_boss *o, int k) { (void)k; boss7_shot(o); }
bs7_calls g_bs7_calls = { fx_spawn, boss_award, xx_projectile, xx_projectile, fx_spawn, fx_spawn,
                          { fx_spawn, fx_spawn, fx_spawn, fx_spawn }, shot_c, shadow_decal, xx_projectile };

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
/* the transcribed tables (read at their VAs in the rhost builds: retail_data.h) */
RETAIL_STATIC(0x532a24, const int32_t, s_wait0, [3]) = { 90, 20, 5 };                        /* the pick's first wait by difficulty */
RETAIL_STATIC(0x5328ec, const int32_t, s_acts, [10]) = { 2, 20, 6, 7, 8, 9, 12, 17, 18, 19 };   /* the act of each move */
RETAIL_STATIC(0x532914, const int32_t, s_waits, [10]) = { 20, 0, 10, 20, 20, 20, 0, 0, 0, 0 };  /* the wait of each move */
RETAIL_STATIC(0x532bb0, const int8_t, s_which, [5]) = { 1, 2, 3, 4, 5 };                       /* the spots 1..5 */
RETAIL_STATIC(0x532b88, const int8_t, s_vol_of, [37]) = { 27, 28, 29, 30, 31, 32, 33, 34, 39, 40, 41, 42, 43, 44, 45, 46, 51,
                                                        52, 53, 54, 55, 56, 57, 59, 60, 61, 62, 63, 64, 65, 67, 68, 69, 70,
                                                        71, 72, 73 };                       /* their volumes in turn */
/* the next act at a motion's end (its 24th entry is acts[0]: the tables are adjacent) */
RETAIL_STATIC(0x532890, const int32_t, s_next, [24]) = { 1, 1, 3, 4, 1, 4, 1, 1, 1, 1, 11, 11, 14, 14, 15, 11, 15, 11, 11, 11, 21,
                                                       22, 1, 2 };
RETAIL_STATIC(0x532a88, const int32_t, s_stomp, [3]) = { 25, 50, 65 };                        /* the stomp's % by difficulty */
static struct gplayer *player(void) { return g_bs7.players[0]; }
static float dt(void) { return g_pacer_cfg->step; }    /* 0x56a030 */
static D3DMATRIX *nodew(rmesh_ctx *c, const char *name) { return model_node_world(c, name); }   /* 0x4e6850 */

/* the inlined unit vector (the table square root): length² (v0² + v1²) + v2² stored; 0: all 0, else × 1 / length (each a
 * float) */
static void unit3(float *v)
{
    const float d = sqrt_tab(xf32(((long double)v[0] * v[0] + (long double)v[1] * v[1]) + (long double)v[2] * v[2]));
    if (d == 0.0f) {                                                  /* fucom 44h; jp (NaN: divides) */
        v[0] = v[1] = v[2] = 0.0f;
        return;
    }
    const float inv = xf32(1.0L / d);
    v[0] = xf32((long double)v[0] * inv);
    v[1] = xf32((long double)v[1] * inv);
    v[2] = xf32((long double)v[2] * inv);
}
static float dot3(const float *a, const float *b)                    /* (a1 b1 + a0 b0) + a2 b2, stored */
{ return xf32(((long double)a[1] * b[1] + (long double)a[0] * b[0]) + (long double)a[2] * b[2]); }
static float dist2(const float *d)                                   /* (d0² + d1²) + d2², stored */
{ return xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]); }
static int32_t key_of(const float *c)                                /* 10000 × ((c1² + c0²) + c2²), unstored */
{ return crt_ftol((((long double)c[1] * c[1] + (long double)c[0] * c[0]) + (long double)c[2] * c[2]) * 10000.0); }   /* qword
                                                                       * 0x531250 */

/* FUN_00481db0: fld the float, fsin */
long double boss7_fsin(float x) { return x87_fsin(x); }
/* FUN_00481dc0: fld the float, fcos */
long double boss7_fcos(float x) { return x87_fcos(x); }

/* FUN_004200d0: the rotation by a about the unit v (Rodrigues; s / c the fsin / fcos 0x41f710 / 0x41f720 of the float, each kept
 * a float, t = 1 − c on the stack): rows (v0² t + c, v1 v0 t − v2 s, v2 v0 t + v1 s, 0), (v1 v0 t + v2 s, v1² t + c,
 * v1 v2 t − v0 s, 0), (v2 v0 t − v1 s, s v0 + v1 v2 t, c + t v2², 0), (0, 0, 0, 1) — each product left to right as retail's
 * fmuls, each element a float. EAX v (retail's) */
const float *mat_rot_axis(float *m, const float *v, float a)
{
    const float s = xf32(x87_fsin(a));
    const float c = xf32(x87_fcos(a));
    const long double t = 1.0L - (long double)c;                       /* fld1; fsubrp */
    m[0] = xf32((long double)v[0] * v[0] * t + c);
    m[1] = xf32((long double)v[1] * v[0] * t - (long double)v[2] * s);
    m[2] = xf32((long double)v[2] * v[0] * t + (long double)v[1] * s);
    m[3] = 0.0f;
    m[4] = xf32((long double)v[1] * v[0] * t + (long double)v[2] * s);
    m[5] = xf32((long double)v[1] * v[1] * t + c);
    m[6] = xf32((long double)v[1] * v[2] * t - (long double)v[0] * s);
    m[7] = 0.0f;
    m[8] = xf32((long double)v[2] * v[0] * t - (long double)v[1] * s);
    m[9] = xf32((long double)s * v[0] + (long double)v[1] * v[2] * t);
    m[10] = xf32((long double)c + t * ((long double)v[2] * v[2]));
    m[11] = m[12] = m[13] = m[14] = 0.0f;
    m[15] = 1.0f;
    return v;
}

/* FUN_00481de0: name's node world (0x4e6850) × m, then each child's subtree (0x4e67d0's record: the first child's name
 * +0x148, the next sibling's +0x150) — recursive */
void *boss7_hier(void *ctx, const char *name, const D3DMATRIX *m)
{
    for (;;) {
        D3DMATRIX *w = model_node_world(ctx, name);
        if (w) {
            D3DXMATRIX r;
            D3DXMatrixMultiply(&r, (const D3DXMATRIX *)w, (const D3DXMATRIX *)m);
            memcpy(w, &r, 64);
        }
        uint8_t *c = model_node(ctx, name);
        if (!c) return 0;
        boss7_hier(ctx, (const char *)(c + 0x148), m);
        name = (const char *)(c + 0x150);
    }
}

/* FUN_00481e50: the melt — each node of name's subtree above the level (its world's _42 > above): its height h[*i] − dy (0
 * under 0), then its world × (identity, _22 h, _42 = 0 − (1 − h)); *i counts them (recursive as 0x481de0) */
void *boss7_melt(void *ctx, const char *name, float dy, float above, float *h, int32_t *i)
{
    for (;;) {
        D3DMATRIX *w = model_node_world(ctx, name);
        if (w && w->_42 > above) {                                    /* fcompp 41h; jne */
            h[*i] = xf32((long double)h[*i] - dy);
            if (0.0f > h[*i]) h[*i] = 0.0f;                           /* fcom 41h; jne */
            D3DXMATRIX m, r;
            memcpy(&m, g_bs7.identity, 64);
            m._22 = h[*i];
            m._42 = xf32((long double)m._42 - (1.0L - (long double)h[*i]));
            D3DXMatrixMultiply(&r, (const D3DXMATRIX *)w, &m);
            memcpy(w, &r, 64);
            (*i)++;
        }
        uint8_t *c = model_node(ctx, name);
        if (!c) return 0;
        boss7_melt(ctx, (const char *)(c + 0x148), dy, above, h, i);
        name = (const char *)(c + 0x150);
    }
}

/* FUN_00481f50: the shot — pad cue 3, the shake (0.25, 0.25, 0; 24), projectile 121 (kind 14) from 0.8 of the way f_0096 →
 * f_0097 (x, z; y 0 × 0.8 + 0.1) along (.data 0x569aac), f19 184 */
void boss7_shot(bs7_boss *ov)
{
    uint8_t *o = (uint8_t *)ov;
    pad_cue(3);
    g_bs7.shake_amp[0] = 0.25f;                                       /* .rdata 0x52d66c */
    g_bs7.shake_amp[1] = 0.25f;
    *g_bs7.shake_n = 24;
    g_bs7.shake_amp[2] = 0.0f;
    const D3DMATRIX *a = nodew(CTX(0), "f_0096");
    const float ax = a->_41, az = a->_43;
    const D3DMATRIX *b = nodew(CTX(0), "f_0097");
    const float bx = b->_41, bz = b->_43;
    const float x = xf32((long double)ax + ((long double)bx - ax) * 0x1.99999ap-1);   /* qword 0x52f8c8 */
    const float y = xf32(0.0L * 0x1.99999ap-1 + 0x1.99999ap-4);        /* qword 0x52fde0 */
    const float z = xf32(((long double)bz - az) * 0x1.99999ap-1 + az);
    const float *f = g_bs7.fwd;
    g_bs7_calls.shot_spit((struct gplayer *)(void *)o, 14, 121, x, y, z, f[0], f[1], f[2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0, 0, 0,
                          0.0f, 184.0f, 0.0f, 0.0f, 0.0f);            /* .rdata 0x532354 */
}

/* FUN_00482ab0: the walk's point — 6 from the player toward the origin (−pos normalized × 6, 0x4039a0), y 0 */
void boss7_near(bs7_boss *ov)
{
    uint8_t *o = (uint8_t *)ov;
    const float *p = player()->pos;
    float v[3] = { -p[0], -p[1], -p[2] };
    vec3_normalize(v, v);
    const float s0 = xf32((long double)v[0] * 6.0), s1 = xf32((long double)v[1] * 6.0), s2 = xf32(6.0L * v[2]);   /* qword
                                                                       * 0x52dd80 */
    const float t0 = xf32((long double)p[0] + s0);
    (void)xf32((long double)p[1] + s1);
    const float t2 = xf32((long double)p[2] + s2);
    F(B7_TGT) = t0;
    F(B7_TGT + 8) = t2;
    F(B7_TGT + 4) = 0.0f;
}

/* FUN_00482c80 (`and esp, ~0Fh`): the leap — the point 16 toward the origin from the player, turned (random 0..7 − 4) × π/16
 * (qword 0x52c088; 0x420050 + D3DXVec3Transform), y 0; the throw's velocity (0x41fdc0: speed 1.0667, g 0.018, the high arc),
 * none: toward it flat, + up, normalized; × 1.0667 (qword 0x532a10) */
void boss7_leap(bs7_boss *ov)
{
    uint8_t *o = (uint8_t *)ov;
    const float *p = player()->pos;
    float v[3] = { -p[0], -p[1], -p[2] };
    vec3_normalize(v, v);
    const int32_t r = (int32_t)random_u15() % 8 - 4;
    const float a = xf32((long double)r * 0x1.921fb6p-3);
    D3DXMATRIX m;
    mat_rot_y((float *)&m, a);
    D3DXVECTOR4 w;
    D3DXVec3Transform(&w, (const D3DXVECTOR3 *)v, &m);
    float *t = FV(B7_TGT);
    t[0] = xf32((long double)w.x * 16.0);                              /* qword 0x52da80 */
    t[1] = xf32((long double)w.y * 16.0);
    t[2] = xf32(16.0L * w.z);
    t[1] = 0.0f;
    float *vel = FV(B7_VEL);
    if (!aim_throw(vel, 0x1.111112p+0f, 0x1.26e97ap-6f, FV(B7_POS), t, 1)) {   /* .rdata 0x532880, 0x532884 */
        vel[0] = xf32((long double)t[0] - F(B7_POS));
        vel[1] = xf32((long double)t[1] - F(B7_POS + 4));
        vel[2] = xf32((long double)t[2] - F(B7_POS + 8));
        vel[1] = 0.0f;
        vec3_normalize(vel, vel);
        vel[0] = xf32((long double)vel[0] + g_bs7.up[0]);
        vel[1] = xf32((long double)vel[1] + g_bs7.up[1]);
        vel[2] = xf32((long double)vel[2] + g_bs7.up[2]);
        vec3_normalize(vel, vel);
    }
    vel[0] = xf32((long double)vel[0] * 0x1.111112p+0);
    vel[1] = xf32((long double)vel[1] * 0x1.111112p+0);
    vel[2] = xf32(0x1.111112p+0L * vel[2]);
}

/* FUN_00482e50: the AI's pick at a motion's end (dying in phase 1: none; a wait +0x394 counts down first) — from the player's
 * flat distance² d2 ((dx² + 0²) + dz²), the head's facing (dir · look) and the HP's share, one draw r: phase 0 above 0.9: r % 3
 * 0 waits (.rdata 0x532a24 [difficulty]: 90 / 20 / 5), d2 < 196: 1 rest (0) / 2 the leap (1), else facing (> 0.866) the breath
 * (4) or rest; 0.6..0.9: near r % 5 0..1 rest, 2 the stomp (5), 3 facing the claw (3), else the leap; far facing r % 3 0 the
 * breath (4) else the swipe (2), not facing r % 3 0 the stomp else rest; under 0.6: near r % 4 0 rest, 1..2 the stomp, 3 the
 * leap; far facing r % 4 0 rest, 1 the breath, 2..3 the swipe, not facing r % 3 0 the stomp else rest. Phase 1 (the dragon):
 * within 12 behind it r % 4 0 move 6 else 9, in front r % 5 0 → 9, 1..2 → 7, 3..4 → 8; farther r % 2 0 → 9 else 6. The act
 * .rdata 0x5328ec[move], the wait 0x532914[move] */
void boss7_think(bs7_boss *ov)
{
    uint8_t *o = (uint8_t *)ov;
    if (I(B7_PHASE) == 1 && 1.0f > F(B7_STATS + 4)) return;           /* fcomp 41h; je */
    if (I(B7_WAIT) != 0) {
        I(B7_WAIT)--;
        return;
    }
    const float dx = xf32((long double)player()->pos[0] - F(B7_POS));
    const float dz = xf32((long double)player()->pos[2] - F(B7_POS + 8));
    const float d2 = xf32(((long double)dx * dx + 0.0L * 0.0L) + (long double)dz * dz);
    const float dot = dot3(FV(B7_DIR), FV(B7_LOOK));
    const float ratio = xf32((long double)F(B7_STATS + 4) / F(B7_STATS));
    const int32_t r = (int32_t)random_u15();
    int32_t *mv = &I(B7_MOVE);
    if (I(B7_PHASE) == 0) {
        if (ratio > 0x1.ccccccp-1) {                                  /* qword 0x530f80; fcom 41h; jne */
            if (r % 3 == 0) {
                I(B7_WAIT) = s_wait0[g_ps->difficulty];
                return;
            }
            if (d2 < 16.0f) *mv = 5;                                  /* (overwritten below) */
            if (d2 < 196.0f) {                                        /* .rdata 0x532a20; test 5; jp */
                if (r % 3 != 1) goto leap;
                *mv = 0;
            } else if (dot > 0x1.bb67aep-1) {                         /* qword 0x532a18 */
                *mv = 4;
            } else {
                *mv = 0;
            }
        } else if (ratio > 0x1.333334p-1) {                           /* qword 0x5311d0 */
            if (196.0f > d2) {
                const int32_t m = r % 5;
                if (m <= 1) *mv = 0;
                else if (m == 2) *mv = 5;
                else if (dot > 0x1.bb67aep-1 && m == 3) *mv = 3;
                else goto leap;
            } else if (dot > 0x1.bb67aep-1) {
                *mv = r % 3 != 0 ? 2 : 4;
            } else {
                *mv = r % 3 != 0 ? 0 : 5;
            }
        } else {
            if (196.0f > d2) {
                const int32_t m = r % 4;
                if (m == 0) *mv = 0;
                else if (m <= 2) *mv = 5;
                else goto leap;
            } else if (dot > 0x1.bb67aep-1) {
                const int32_t m = r % 4;
                *mv = m == 0 ? 0 : m == 1 ? 4 : 2;
            } else {
                *mv = r % 3 != 0 ? 0 : 5;
            }
        }
    } else if (144.0f > d2) {                                         /* .rdata 0x52d5f8 */
        if (0.0f > dot) {
            *mv = r % 4 != 0 ? 9 : 6;
        } else {
            const int32_t m = r % 5;
            if (m == 0) *mv = 9;
            else if (m <= 2) *mv = 7;
            else if (m <= 4) *mv = 8;
        }
    } else {
        *mv = r % 2 != 0 ? 6 : 9;
    }
    goto done;
leap:
    *mv = 1;
    boss7_leap(ov);
done:
    I(B7_ACT) = s_acts[*mv];
    I(B7_WAIT) = s_waits[*mv];
}

/* the turn toward yaw_to (both into [0, 2π]): by the step the short way, snapped within it */
static void turn(uint8_t *o)
{
    float *yt = &F(B7_YAWTO);
    if (0.0f > *yt) *yt = xf32((long double)*yt + TWO_PI_D);         /* fcom 41h; jne */
    if (*yt > TWO_PI_D) *yt = xf32((long double)*yt - TWO_PI_D);
    const uint8_t down = F(B7_YAW) > *yt;                             /* fcompp 41h; jne */
    uint8_t wrap = 0;
    float d = down ? xf32((long double)F(B7_YAW) - *yt) : xf32((long double)*yt - F(B7_YAW));
    if (d > PI_D) {
        d = xf32(TWO_PI_D - d);
        wrap = 1;
    }
    if (F(B7_TURN) > d) {
        F(B7_YAW) = *yt;
    } else if (down == wrap) {
        const float y = xf32((long double)F(B7_YAW) + F(B7_TURN));
        F(B7_YAW) = y;
        if (y > TWO_PI_D) F(B7_YAW) = xf32((long double)y - TWO_PI_D);
    } else {
        const float y = xf32((long double)F(B7_YAW) - F(B7_TURN));
        F(B7_YAW) = y;
        if (y < 0.0f) F(B7_YAW) = xf32(TWO_PI_D + y);                 /* test 5; jp */
    }
}

/* a dust puff (xx_dust: 7, 402, rgba, 0, 2, 1, at, size, 0.32, 0.012, 0, 0) */
static void dust(uint32_t rgba, const float *at, float size)
{ xx_dust(7, 402, rgba, 0, 2, 1, at, size, 0x1.47ae14p-2f, 0x1.89374cp-7f, 0.0f, 0); }   /* .rdata 0x530fa8, 0x530fac */
/* the knight's landing dust at nodes f_<lo>..f_<hi − 1> (y + up, random size 0.75 + 0.005 × (r % 100)) */
static void node_dust(uint8_t *o, int32_t lo, int32_t hi, int up)
{
    for (int32_t i = lo; i < hi; i++) {
        char name[80];
        crt_sprintf(name, "f_%04d", i);
        const D3DMATRIX *n = nodew(CTX(0), name);
        if (!n) continue;
        float at[3] = { n->_41, up ? xf32((long double)n->_42 + C05) : n->_42, n->_43 };
        const int32_t r = (int32_t)random_u15() % 100;
        dust(0x40808080u, at, xf32((long double)r * C0005 + 0x1.8p-1));   /* qword 0x52f928 */
    }
}

/* FUN_004831c0 (`and esp, ~0Fh`; SEH, /GS): the update. Unpaused: under 0.4 faded in the motion steps (0x4e8850). A whole
 * sub-step: the HUD on an HP change; the volumes onto the motion's points (acts 9 / 17 / 18 in their windows lower some: the
 * hands' sweep); the spots (sub 16) onto their volumes, their hits summed off the HP (the spots 4 / 5 their volume's radius
 * + 0.5 in phase 0, the spot 0 a point; phase 1: spot 0 + 0.35); HP 0 in phase 0: phase 1 (the stats of kind 9, the walk
 * 0.0267, the turn 0.75°, three volumes + 0.5, y 0, act 10); HP 0 in phase 1, the player alive: the end (the time attack's
 * clock off, flag 253, the fight off; once sound 101, pad cue 4, effect 208 at f_0005 and the award; the player untouchable
 * 480; act 11). The spots' attacks by act and sub-step; the walk / the script's move / the leap / the turns; the effects,
 * shots and sounds by act and sub-step; a motion's end: the next act (0x482e50's pick at 1 / 11, the script's, else the
 * table 0x532890 and the HP / facing / distance rules); the frame (yaw + π/2, pos) and the pose. Phase 1: dying (HP 0: the
 * clock, sounds 102 / 103, pad cues, the fade, the bursts, then the melt), else the head toward the player (f_0010, at most
 * 45°, 0.5° a sub-step), the core's spin (f_0022). Drawing (the follow flag): the camera, then (its sphere in view) the
 * record (layer 6, 0x482930), the ribbons (layer 11) while their weight is up, alpha 1 and not fading, the mirror's pass and
 * the shadow */
void boss7_update(bs7_boss *ov)
{
    uint8_t *o = (uint8_t *)ov;
    if (*g_bs7.paused) goto follow;
    if (F(B7_FADE) < 0x1.99999ap-2) anim_step(CTL, dt());             /* qword 0x52fee0; test 5; jp */
    if (!*g_bs7.whole) goto follow;
    if (F(B7_HUDHP) != F(B7_STATS + 4)) {                             /* fucompp 44h; jnp */
        F(B7_HUDHP) = F(B7_STATS + 4);
        hud_set(g_bs7.hud, I(0x14), 6, F(B7_STATS + 4), F(B7_STATS));
    }
    const float t = CTL->t;                                           /* var_250 */
    const int32_t ti = crt_ftol((long double)xf32(floor((double)t))); /* _floor 0x4fa5a0: exact (libm floor agrees, −0 / NaN
                                                                       * included) */
    obj_dec_counts(o);
    anim_points(CTX(0));
    {   /* the volumes onto the points (0x34 each) */
        const int32_t act = I(B7_ACT);
        int32_t lo = 0, n = -1;
        double dy = 0.0;
        if (act == 9 && t >= 357.0 && 373.0f > t) { lo = 52; n = 3; dy = 0x1.99999ap-1; }          /* qwords 0x532be8, 0x52f8c8 */
        else if (act == 17 && t >= 646.0 && 660.0f > t) { lo = 26; n = 10; dy = 2.0; }             /* 0x532bd8, 0x52e900 */
        else if (act == 18 && t >= 718.0 && 732.0f > t) { lo = 38; n = 10; dy = 2.0; }             /* 0x532bc8 */
        const uint8_t *pt = *(uint8_t *const *)(const void *)((const uint8_t *)CTX(0) + 0x1c4);
        int32_t i = 0;
        for (gcoll *v = COLL; v; v = v->next, pt += 0x34, i++) {
            memcpy(v->at, pt, 12);
            if (n >= 0 && (uint32_t)(i - lo) <= (uint32_t)n) {
                v->at[0] = xf32((long double)v->at[0] + 0.0L);
                v->at[1] = xf32((long double)v->at[1] - dy);
                v->at[2] = xf32((long double)v->at[2] + 0.0L);
            }
        }
    }
    /* the spots onto their volumes (vols[k − 1]: 8 25 37 49 57 65 + 1), their damage summed */
    float sum = 0.0f;
    {
        static const int32_t vk[6] = { 8, 25, 37, 49, 57, 65 };
        const gcoll *vols = *(gcoll *const *)(const void *)(o + B7_VOLS);
        for (int i = 0; i < 6; i++) {
            gxx *x = SPOT(i);
            const gcoll *v = &vols[vk[i]];
            memcpy(x->pos, v->at, 12);
            memcpy(x->coll.at, v->at, 12);
            x->coll.r = v->r;
            memcpy(x->hit_at, v->at, 12);
            x->hit_r = v->r;
            float *dmg = (float *)(void *)((uint8_t *)x + 0x170);
            if (0.0f != *dmg) {                                       /* fcom 44h; jnp */
                sum = xf32(i == 0 ? (long double)*dmg + 0.0L : (long double)sum + *dmg);
                *dmg = 0.0f;
            }
        }
    }
    if (I(B7_PHASE) == 0) {
        SPOT(4)->coll.r = xf32((long double)SPOT(4)->coll.r + C05);
        SPOT(5)->coll.r = xf32(C05 + (long double)SPOT(5)->coll.r);
        SPOT(0)->coll.r = 0x1.4f8b58p-17f;                            /* .rdata 0x532bc0 */
    } else {
        SPOT(0)->coll.r = xf32((long double)SPOT(0)->coll.r + 0x1.666666p-2);   /* qword 0x52f938 */
        SPOT(4)->coll.r = xf32((long double)SPOT(4)->coll.r + 0x1.4f8b58p-17);  /* qword 0x532bb8 */
        SPOT(5)->coll.r = xf32(0x1.4f8b58p-17 + (long double)SPOT(5)->coll.r);
    }
    {   /* the spots 1..5's further volumes (.rdata 0x532bb0 the spots, 0x532b88 the volumes in turn: 0 coll, k vols[k − 1]) */
        const gcoll *vols = *(gcoll *const *)(const void *)(o + B7_VOLS);
        int32_t k = 0;
        for (int i = 0; i < 5; i++) {
            for (gcoll *c = SPOT(s_which[i])->coll.next; c; c = c->next, k++) {
                const gcoll *src = s_vol_of[k] ? &vols[s_vol_of[k] - 1] : COLL;
                memcpy(c->at, src->at, 12);
                c->r = src->r;
            }
        }
    }
    if (sum > 0.0f) {                                                 /* fcom 41h; jne */
        const float hp = xf32((long double)F(B7_STATS + 4) - sum);
        F(B7_STATS + 4) = hp;
        if (1.0f > hp) {                                              /* fcom 41h; jne */
            F(B7_STATS + 4) = 0.0f;
            if (I(B7_PHASE) == 0) {
                stats_by_kind(9, STATS);
                I(B7_PHASE) = 1;
                F(B7_SPEED) = 0x1.b4e81cp-6f;                         /* .rdata 0x532b84 */
                F(B7_TURN) = 0x1.aceeap-7f;                           /* .rdata 0x532b80 */
                int32_t i = 0;
                for (gcoll *v = COLL; v; v = v->next, i++)
                    if (i == 37 || i == 49 || i == 1) v->r = xf32((long double)v->r + C05);
                F(B7_POS + 4) = 0.0f;
                I(B7_ACT) = 10;
                anim_set(CTL, 10, 1, 0, (uint32_t)-1);
                SPOT(4)->def = 0x1.f3f334p+9f;                        /* .rdata 0x531410: 999.9 */
                I(B7_SUB) = 0;
                SPOT(5)->def = 0x1.f3f334p+9f;
                SPOT(0)->def = STATS->def;
            } else {
                if (1.0f <= g_ps->stats.hp) {                         /* 0x579a6c; fcomp 41h; jp (NaN: no) */
                    *g_bs7.ta_run = 0;
                    *g_bs7.won = 1;
                    *g_bs7.boss_on = 0;
                    if (!U8(B7_DEAD)) {
                        U8(B7_DEAD) = 1;
                        gs_play(101, 0x400);
                        pad_cue(4);
                        float at[3] = { F(B7_POS), xf32((long double)F(B7_POS + 4) + C05), F(B7_POS + 8) };
                        const D3DMATRIX *n = nodew(CTX(0), "f_0005");
                        if (n) {
                            at[0] = n->_41;
                            at[1] = 1.0f;
                            at[2] = n->_43;
                        }
                        if (!(*g_bs7.sc_guard & 1)) {
                            *g_bs7.sc_guard |= 1;
                            g_bs7.sc_death[0] = g_bs7.sc_death[1] = g_bs7.sc_death[2] = 1.5f;   /* .rdata 0x52c0b8 */
                        }
                        float rot[3];
                        memcpy(rot, s_zero3, 12);
                        g_bs7_calls.fx_death(208, at, rot, g_bs7.sc_death, 0, 1, STATS, 0.0f, 1.0f, -1, 0, -1);
                        I(B7_DIET) = 0;
                        g_bs7_calls.award(STATS);
                    }
                    player()->no_hit = 480;
                }
                I(B7_ACT) = 11;
                anim_set(CTL, 11, 1, 0, (uint32_t)-1);
            }
        }
    }
    /* the spots' attacks (sub 16's +0x1CC) */
    for (int i = 0; i < 6; i++) SPOT(i)->u.attack.kind = 0;
    {
        const int32_t act = I(B7_ACT), sub = I(B7_SUB);
        if (act == 9 && t >= 357.0 && 373.0f > t) SPOT(3)->u.attack.kind = 1;
        else if (act == 19 && t >= 790.0 && t < 824.0) SPOT(3)->u.attack.kind = 1;   /* qwords 0x532b78, 0x532b70 */
        if ((act == 3 && (sub == 1 || sub == 26)) || (act == 4 && sub == 2) || (act == 5 && (sub == 1 || sub == 26)))
            I(B7_HURT) = 12;
        if ((act == 14 && (sub == 1 || sub == 26)) || (act == 15 && (sub == 4 || sub == 8)) || (act == 16 && (sub == 1 || sub == 12)))
            I(B7_HURT) = 12;
        if (I(B7_HURT) != 0) {
            SPOT(2)->u.attack.kind = 1;
            SPOT(1)->u.attack.kind = 1;
            I(B7_HURT)--;
        }
        if (act == 17 && t >= 648.0 && 660.0f > t) SPOT(1)->u.attack.kind = 1;        /* qword 0x532b68 */
        if (act == 18 && t >= 721.0 && t < 733.0f) SPOT(2)->u.attack.kind = 1;        /* qword 0x532b60, .rdata 0x532b58 */
        if (I(B7_ACT) == 21)
            for (int i = 1; i < 6; i++) SPOT(i)->u.attack.kind = 1;
    }
    if (0.0f != F(B7_FLASH)) {                                        /* fcom 44h; jnp */
        const float k = xf32((long double)dt() * 0x1.333334p-4);       /* qword 0x530f78 */
        const float v = xf32((long double)F(B7_FLASH) - k);
        F(B7_FLASH) = v;
        if (v < 0.0f) F(B7_FLASH) = 0.0f;                             /* test 5; jp */
    }
    if (I(B7_ACT) == 1 || I(B7_ACT) == 11) {                          /* the AI's (or the script's) next */
        I(B7_RIBON) = 0;
        if (Q->on == 0) {
            boss7_think(ov);
            if (I(B7_ACT) != 1 && I(B7_ACT) != 11) {
                I(B7_SUB) = 0;
                anim_set(CTL, I(B7_ACT), 1, 0, (uint32_t)-1);
            }
        } else if (I(B7_ACT) != Q->act) {
            anim_set(CTL, Q->act, Q->blend, Q->ofs, Q->stop);
            I(B7_ACT) = Q->act;
        }
        goto pose;
    }
    if (Q->on != 0) {                                                 /* the script's move */
        if (!(0.0f == Q->r)) {                                        /* fcomp 44h; jnp */
            F(B7_POS) = xf32((long double)Q->vel[0] + F(B7_POS));
            F(B7_POS + 4) = xf32((long double)Q->vel[1] + F(B7_POS + 4));
            F(B7_POS + 8) = xf32((long double)Q->vel[2] + F(B7_POS + 8));
            const float e[3] = { xf32((long double)Q->to[0] - F(B7_POS)), xf32((long double)Q->to[1] - F(B7_POS + 4)),
                                 xf32((long double)Q->to[2] - F(B7_POS + 8)) };
            if ((long double)dist2(e) <= (long double)Q->r * Q->r) Q->r = 0.0f;   /* fcompp 41h; jp */
        }
    } else {
        const int32_t act = I(B7_ACT);
        if (act == 3 || act == 5 || act == 14 || act == 16) {         /* the walk to the point near the player */
            boss7_near(ov);
            float d[3] = { xf32((long double)F(B7_TGT) - F(B7_POS)), xf32((long double)F(B7_TGT + 4) - F(B7_POS + 4)),
                           xf32((long double)F(B7_TGT + 8) - F(B7_POS + 8)) };
            d[1] = 0.0f;
            float sp = F(B7_SPEED);
            if (I(B7_ACT) == 16) sp = xf32((long double)F(B7_SPEED) * 4.0);   /* qword 0x52e8e8 */
            const float dd = xf32(((long double)d[0] * d[0] + 0.0L * 0.0L) + (long double)d[2] * d[2]);
            if ((long double)dd < (long double)sp * sp) {             /* test 5; jp */
                memcpy(FV(B7_POS), FV(B7_TGT), 12);
            } else {
                vec3_normalize(d, d);
                const float v0 = xf32((long double)d[0] * sp), v1 = xf32((long double)sp * d[1]), v2 = xf32((long double)sp * d[2]);
                F(B7_POS) = xf32((long double)v0 + F(B7_POS));
                F(B7_POS + 4) = xf32((long double)F(B7_POS + 4) + v1);
                F(B7_POS + 8) = xf32((long double)v2 + F(B7_POS + 8));
                F(B7_YAWTO) = xf32(crt_atan2(d[2], d[0]));
            }
        }
    }
    {
        const int32_t act = I(B7_ACT), sub = I(B7_SUB);
        if (act == 9 || act == 8) {
            const float dx = xf32((long double)player()->pos[0] - F(B7_POS));
            const float dz = xf32((long double)player()->pos[2] - F(B7_POS + 8));
            F(B7_YAWTO) = xf32(crt_atan2(dz, dx));
        }
        if ((act == 9 && sub > 48 && sub < 128) || act == 3 || act == 5 || act == 14 || act == 16 || act == 21 ||
            (act == 20 && sub > 48) ||
            (act == 8 && ((sub > 100 && sub < 120) || (sub > 130 && sub < 150) || (sub > 160 && sub < 180) || (sub > 190 && sub < 210))))
            turn(o);
        if (act == 21 || (act == 20 && sub > 48)) {                   /* the leap */
            float *v = FV(B7_VEL);
            v[1] = xf32((long double)v[1] - 0x1.26e97ap-6);           /* qword 0x532b50 */
            F(B7_POS) = xf32((long double)v[0] + F(B7_POS));
            F(B7_POS + 4) = xf32((long double)v[1] + F(B7_POS + 4));
            F(B7_POS + 8) = xf32((long double)v[2] + F(B7_POS + 8));
            const float *u = g_bs7.up;
            const float up = xf32(((long double)v[1] * u[1] + (long double)v[0] * u[0]) + (long double)v[2] * u[2]);
            if (up > 0.0f) {                                          /* fcompp 41h; jne */
                const float dx = xf32((long double)F(B7_TGT) - F(B7_POS));
                const float dz = xf32((long double)F(B7_TGT + 8) - F(B7_POS + 8));
                F(B7_YAWTO) = xf32(crt_atan2(dz, dx));
            } else {
                const float dx = xf32((long double)player()->pos[0] - F(B7_POS));
                const float dz = xf32((long double)player()->pos[2] - F(B7_POS + 8));
                const float a = xf32(crt_atan2(dz, dx));
                F(B7_YAWTO) = a;
                F(B7_YAW) = a;
            }
        }
    }
    if (I(B7_ACT) == 22) {
        if (I(B7_SUB) == 4) {                                         /* the landing */
            gs_play(107, 0x400);
            pad_cue(2);
            g_bs7.shake_amp[0] = 0.25f;                               /* .rdata 0x52d66c */
            g_bs7.shake_amp[1] = 0.25f;
            *g_bs7.shake_n = 20;
            g_bs7.shake_amp[2] = 0.0f;
        }
        if (I(B7_ACT) == 22 && I(B7_SUB) == 1 && g_ps->difficulty > 0) g_bs7_calls.shot(ov, 0);
    }
    if ((I(B7_ACT) == 22 && I(B7_SUB) == 4) || (I(B7_ACT) == 20 && I(B7_SUB) == 48)) {
        node_dust(o, 104, 111, 1);
        node_dust(o, 117, 124, 1);
        if (I(B7_ACT) == 20) node_dust(o, 92, 97, 0);
    }
    F(B7_RIBW) = 0.0f;
    if (I(B7_ACT) == 9 || I(B7_ACT) == 17 || I(B7_ACT) == 18) {      /* the sword's ribbons */
        if (I(B7_SUB) % 2 == 0)
            for (int i = 0; i < 3; i++) ribbon_shift(&RIBS[i]);
        static const char *const n17[7] = { "f_0056", "f_0055", "f_0054", "f_0053", "f_0052", "f_0051", "f_0050" };
        static const char *const n18[7] = { "f_0076", "f_0075", "f_0074", "f_0073", "f_0072", "f_0071", "f_0070" };
        static const char *const n9[7] = { "f_0097", "f_0000", "f_0001", "f_0096", "f_0095", "f_0094", "f_0093" };
        const int32_t act = I(B7_ACT);
        const char *const *nm = act == 17 ? n17 : act == 18 ? n18 : n9;
        const int32_t base = act == 17 ? 0x274 : act == 18 ? 0x2bd : 0x14d;
        const float on = act == 17 ? 642.75f : act == 18 ? 715.75f : 351.75f;   /* .rdata 0x532b20 0x532ae4 0x532ab8 */
        const D3DMATRIX *n[7];
        for (int i = 0; i < 7; i++) n[i] = nodew(CTX(0), nm[i]);
        if (I(B7_RIBON) == 0 && on <= CTL->t) I(B7_RIBON) = 1;       /* fcomp 41h; jp */
        rfx_ribbon *rb = RIBS;
        ribbon_head(&rb[0], &n[1]->_41, &n[2]->_41, &n[0]->_41);
        ribbon_head(&rb[1], &n[3]->_41, &n[4]->_41, &n[0]->_41);
        ribbon_head(&rb[2], &n[5]->_41, &n[6]->_41, &n[0]->_41);
        const float tt = CTL->t;
        const int32_t k = crt_ftol((long double)xf32(floor((double)tt)));
        if ((uint32_t)(k - base - 20) <= 15u) {
            F(B7_RIBW) = 1.0f;
            const float u = xf32((long double)tt - base);
            if (u <= 24.0f) F(B7_RIBW) = xf32(((long double)u - 20.0) * 0.25);   /* .rdata 0x52dd24; qwords 0x52fbd8,
                                                                       * 0x52ec78 */
            if (33.0f <= u) F(B7_RIBW) = xf32((36.0L - u) * 0x1.555554p-2);       /* .rdata 0x5316f8; 0x52db08, 0x5316f0 */
        }
        const float w = F(B7_RIBW);
        rb[0].alpha = xf32((long double)w * C05);
        rb[1].alpha = xf32((long double)F(B7_RIBW) * C05);
        rb[2].alpha = xf32(C05 * (long double)F(B7_RIBW));
    }
    if (I(B7_ACT) == 6) {                                             /* the breath */
        const int32_t sub = I(B7_SUB);
        int go = 0, b = 0, kind = 0;
        float k0 = 0, f18 = 0, f19 = 0, f20 = 0, f21 = 0;
        if (sub == 112) {
            go = 1; b = sub - 101; kind = sub - 26; k0 = 1.0f;
            f18 = 0x1.41b2f8p-5f; f19 = 12.0f; f20 = 0x1.921fb6p+0f; f21 = 1.0f;   /* .rdata 0x532ab4 0x52faa8 0x531608 */
        }
        if (sub > 118 && sub < 160 && sub % 4 == 0) {
            go = 1; b = 12; kind = 87 + (160 - sub <= 8); k0 = 0.0f;
            f18 = 0.0f; f19 = 1.0f; f20 = 0x1.921fb6p+2f; f21 = 1.0f;  /* .rdata 0x5310e8 */
        }
        const D3DMATRIX *n = go ? nodew(CTX(0), "f_0013") : 0;
        if (n) {
            float at[3] = { n->_41, xf32((long double)n->_42 - C05), n->_43 };
            const float *d = FV(B7_DIR);
            const float d0 = xf32((long double)d[0] * C15), d1 = xf32((long double)d[1] * C15), d2 = xf32(C15 * (long double)d[2]);
            at[0] = xf32((long double)at[0] + d0);
            at[1] = xf32((long double)at[1] + d1);
            at[2] = xf32((long double)at[2] + d2);
            g_bs7_calls.shot_breath((struct gplayer *)(void *)o, b, kind, at[0], at[1], at[2], d[0], d[1], d[2], 0x1.99999ap-5f,
                                    0x1.89374cp-8f, 0.0f, 0.0f, 1.0f, 0, 0, (int32_t)k0, f18, f19, f20, f21, 0.0f);   /* .rdata
                                                                       * 0x5307f4, 0x532ab0 */
            xx_dust(7, 402, 0x20800080u, 0, 2, 1, at, 1.5f, 0x1.47ae14p-1f, 0x1.89374cp-7f, 0.0f, 0);   /* .rdata 0x52c0b8,
                                                                       * 0x532aac, 0x530fac */
        }
    }
    if (I(B7_ACT) == 7 && (uint32_t)(ti - 230) <= 12u && I(B7_SUB) % 2 == 0) {   /* the sword's spinning blades (sub 15) */
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);           /* 0x403680 (retail's catch, 0x403a60, cannot run) */
        gxx *x = slot ? xx_new(slot) : 0;
        if (x) {
            bs1_spin_spec s;
            memset(&s, 0, sizeof s);
            const D3DMATRIX *n = nodew(CTX(0), "f_0013");
            if (n) {
                s.at[0] = n->_41;
                s.at[2] = n->_43;
                s.at[1] = xf32((long double)n->_42 - C05);
            }
            const D3DMATRIX *m = nodew(CTX(0), "f_0010");
            const float ex = xf32((long double)s.at[0] - m->_41);
            const float ez = xf32((long double)s.at[2] - m->_43);
            const float a = xf32(crt_atan2(ez, ex));
            s.ang = xf32((long double)(int32_t)random_u15() * 0x1.0002p-16 + a);   /* qword 0x5317a8 */
            s.speed = 0x1.ae147ap-3f;                                 /* .rdata 0x532aa8: 0.21 */
            s.scale = 0.75f;                                          /* .rdata 0x52dd54 */
            s.vy = -0x1.eb851ep-5f;                                   /* .rdata 0x531784 */
            s.rot = xf32((long double)random_f() * TWO_PI_D);
            s.spin = I(B7_SUB) % 4 == 0 ? 0x1.eb851ep-6f : -0x1.eb851ep-6f;   /* .rdata 0x5314d4 / 0x531780 */
            s.id = (uint32_t)I(B7_ATKID);
            xx_spin_setup(x, &s);
        }
    }
    {   /* the fire (acts 8 / 5 at their sub-steps): on Normal and up aimed half-way toward the player's lead */
        const int32_t act = I(B7_ACT), sub = I(B7_SUB);
        if ((act == 8 && (sub == 90 || sub == 120 || sub == 150 || sub == 180)) || (act == 5 && (sub == 9 || sub == 26))) {
            const D3DMATRIX *n = nodew(CTX(0), "f_0013");
            if (n) {
                const float *dr = FV(B7_DIR);
                float at[3] = { n->_41, xf32((long double)n->_42 - C05), n->_43 };
                float d[3] = { dr[0], dr[1], dr[2] };
                const float r0 = dr[0], r1 = dr[1], r2 = dr[2];
                at[0] = xf32((long double)r0 + at[0]);
                at[1] = xf32((long double)r1 + at[1]);
                at[2] = xf32((long double)r2 + at[2]);
                if (g_ps->difficulty > 0) {
                    const struct gplayer *p = player();
                    const float tx = xf32((long double)p->vel[0] * 10.0 + p->pos[0]);   /* qword 0x52eb30 */
                    const float tz = xf32(10.0L * p->vel[2] + p->pos[2]);
                    const float g0 = xf32((long double)tx - at[0]);
                    const float g1 = xf32((long double)p->ground_y - at[1]);
                    const float g2 = xf32((long double)tz - at[2]);
                    d[0] = xf32((long double)d[0] + ((long double)g0 - d[0]) * C05);
                    d[1] = xf32((long double)d[1] + ((long double)g1 - d[1]) * C05);
                    d[2] = xf32((long double)d[2] + ((long double)g2 - d[2]) * C05);
                    unit3(d);
                }
                g_bs7_calls.shot_fire((struct gplayer *)(void *)o, 13, 144, at[0], at[1], at[2], d[0], d[1], d[2], 0x1.111112p-1f,
                                      0x1.47ae14p-4f, 0x1.5688eap-13f, 0.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);   /* .rdata
                                                                       * 0x532aa0 0x531388 0x532aa4 */
                if (!(*g_bs7.sc_guard & 2)) {
                    *g_bs7.sc_guard |= 2;
                    g_bs7.sc_fire[0] = g_bs7.sc_fire[1] = g_bs7.sc_fire[2] = 2.0f;   /* .rdata 0x52eb18 */
                }
                float rot[3];
                memcpy(rot, s_zero3, 12);
                void *fx = g_bs7_calls.fx_fire(146, at, rot, g_bs7.sc_fire, 0, 1, STATS, 0.0f, 1.0f, 0, 0, -1);
                if (fx) fx_attach(fx, o + B7_AIM, s_zero3, s_zero3, g_bs7.sc_fire, 1);
            }
        }
    }
    if (I(B7_ACT) == 8 || I(B7_ACT) == 5) {                           /* the breath's frame toward dir at f_0013 + 1.5 dir */
        float *d = FV(B7_DIR);
        mat_aim((float *)(void *)(o + B7_AIM), s_zero3, g_bs7.fwd, d);
        const D3DMATRIX *n = nodew(CTX(0), "f_0013");
        if (n) {
            const float s0 = xf32((long double)d[0] * C15), s1 = xf32((long double)d[1] * C15), s2 = xf32(C15 * (long double)d[2]);
            const float hy = xf32((long double)n->_42 - C05);
            F(B7_AIM + 0x30) = xf32((long double)n->_41 + s0);
            F(B7_AIM + 0x34) = xf32((long double)hy + s1);
            F(B7_AIM + 0x38) = xf32((long double)n->_43 + s2);
        }
    }
    if (I(B7_ACT) == 19 && I(B7_SUB) == 174) g_bs7_calls.shot(ov, 1);
    {   /* the sounds by act and sub-step */
        const int32_t act = I(B7_ACT), sub = I(B7_SUB);
        if ((act == 3 && (sub == 2 || sub == 28)) || (act == 4 && sub == 4) || (act == 5 && (sub == 2 || sub == 28))) gs_play(121, 0x400);
        if ((act == 8 && (sub == 86 || sub == 116 || sub == 146 || sub == 176)) || (act == 5 && (sub == 5 || sub == 22)))
            gs_play(122, 0x400);
        if (act == 7 && sub == 112) gs_play(105, 0x400);
        if (act == 6 && sub == 88) gs_play(123, 0x400);
        if (act == 9 && sub == 64) gs_play(124, 0x400);
        if (act == 20 && sub == 48) gs_play(106, 0x400);
        if (act == 22 && sub == 4) gs_play(107, 0x400);
        if (act == 10 && sub == 64) gs_play(125, 0x400);
        if ((act == 14 && (sub == 2 || sub == 28)) || (act == 15 && (sub == 4 || sub == 8)) || (act == 16 && (sub == 1 || sub == 14)))
            gs_play(126, 0x400);
        if ((act == 17 || act == 18) && sub == 100) gs_play(104, 0x400);
        if (act == 19 && sub == 56) gs_play(127, 0x400);
    }
    if (CTL->flags & 1) {                                             /* the motion's end: the next (jump table .text 0x487a38) */
        const int32_t act = I(B7_ACT);
        I(B7_SUB) = 0;
        const long double K = 0x1.a367e6p-1;                          /* qword 0x532a98: cos 35° */
        switch (act) {
        case 2:
            if ((long double)F(B7_STATS + 4) / F(B7_STATS) < 0.5 && dot3(FV(B7_DIR), FV(B7_LOOK)) > K) I(B7_ACT) = 5;
            else I(B7_ACT) = s_next[act];
            break;
        case 5:
            I(B7_ACT) = dot3(FV(B7_LOOK), FV(B7_DIR)) > K ? 5 : 3;
            /* fall through */
        case 3: {
            if ((long double)F(B7_STATS + 4) / F(B7_STATS) < 0.5 && dot3(FV(B7_DIR), FV(B7_LOOK)) > K) I(B7_ACT) = 5;
            const float d[3] = { xf32((long double)F(B7_TGT) - F(B7_POS)), xf32((long double)F(B7_TGT + 4) - F(B7_POS + 4)),
                                 xf32((long double)F(B7_TGT + 8) - F(B7_POS + 8)) };
            if (dist2(d) < 16.0f) I(B7_ACT) = s_next[I(B7_ACT)];       /* .rdata 0x52ce58 */
            break;
        }
        case 12:
            I(B7_ACT) = s_next[act];
            break;
        case 14:
            I(B7_ACT) = (int32_t)random_u15() % 100 <= s_stomp[g_ps->difficulty] ? 16 : 14;
            /* fall through */
        case 16: {
            const float d[3] = { xf32((long double)F(B7_TGT) - F(B7_POS)), xf32((long double)F(B7_TGT + 4) - F(B7_POS + 4)),
                                 xf32((long double)F(B7_TGT + 8) - F(B7_POS + 8)) };
            if (dist2(d) < 144.0f) I(B7_ACT) = s_next[I(B7_ACT)];      /* .rdata 0x52d5f8 */
            break;
        }
        case 21:
            if (!(0.0f < F(B7_POS + 4))) {                            /* fcom; test 1; jne */
                F(B7_POS + 4) = 0.0f;
                I(B7_ACT) = s_next[act];
            }
            break;
        default:
            I(B7_ACT) = s_next[act];
            break;
        }
        const int32_t a = I(B7_ACT);
        anim_set(CTL, a, a == 1 || a == 11, 0, (uint32_t)-1);
    }
pose:
    I(B7_SUB)++;
    {
        D3DXMATRIX ry, tr, w;
        mat_rot_y((float *)&ry, xf32((long double)F(B7_YAW) + PI2_D));
        memcpy(&tr, g_bs7.identity, 64);
        tr._41 = F(B7_POS);
        tr._42 = F(B7_POS + 4);
        tr._43 = F(B7_POS + 8);
        D3DXMatrixMultiply(&w, &ry, &tr);
        memcpy(o + 0x20, &w, 64);
        anim_ctl_pose(CTL, (const D3DMATRIX *)(const void *)(o + 0x20), g_bs7.identity);
    }
    if (I(B7_PHASE) == 1 && F(B7_STATS + 4) == 0.0f) {                /* dying (fcomp 44h; jp) */
        const int32_t c = ++I(B7_DIET);
        if (c == 200 || c == 300) gs_play(102, 0x400);
        if (I(B7_DIET) == 440) gs_play(103, 0x400);
        if (c == 200 || c == 260 || c == 320 || c == 380) pad_cue(5);
        if (I(B7_DIET) == 440 || I(B7_DIET) == 500) pad_cue(4);
        if (!U8(B7_MELT)) {
            const float v = xf32((long double)F(B7_FADE) + 0x1.111112p-8);   /* qword 0x532a80 */
            F(B7_FADE) = v;
            if (v > 1.0) F(B7_FADE) = 1.0f;                           /* qword 0x52c080 */
        } else {
            const float v = xf32((long double)F(B7_FADE) - 0x1.6c16c2p-9);   /* qword 0x532a70 */
            F(B7_FADE) = v;
            if (0.0f > v) F(B7_FADE) = 0.0f;
        }
        if (1.0f == F(B7_FADE)) {                                     /* fcomp 44h; jp */
            const float a = xf32((long double)F(B7_ALPHA) - 0x1.111112p-7);  /* qword 0x532a78 */
            F(B7_ALPHA) = a;
            if (a < 0.0f) {
                F(B7_ALPHA) = 0.0f;
                U8(B7_MELT) = 1;
            }
        }
        if (0.0f < F(B7_FADE) && F(B7_ALPHA) > 0x1.666666p-1) {        /* qword 0x530fe8 */
            *g_bs7.shake_n = 300;
            g_bs7.shake_amp[0] = 0.125f;                              /* .rdata 0x52d670 */
            g_bs7.shake_amp[1] = 0.125f;
            g_bs7.shake_amp[2] = xf32(0.0L * F(B7_ALPHA));
        }
        if (!U8(B7_MELT)) {                                           /* the bursts over the volumes */
            uint8_t *w = o + B7_VOLT;
            for (gcoll *v = COLL; v; v = v->next, w++) {
                const int32_t r = (int32_t)random_u15() % 240;
                if (r != 0 || *w != 0) {
                    if (*w) (*w)--;
                    continue;
                }
                float rot[3];
                rot[0] = 0.0f;
                rot[1] = xf32((long double)((int32_t)random_u15() % 360) * PI_D / 180.0);   /* qword 0x52ec48 */
                rot[2] = 0.0f;
                const uint32_t ra = random_u32(), rb = random_u32();
                const int32_t rc = (int32_t)random_u15() % 150;
                const float sc[3] = { xf32((long double)rc * C001 + C001), xf32((long double)(int32_t)((rb >> 17) % 150) * C001 + C001),
                                      xf32((long double)(int32_t)((ra >> 17) % 150) * C001 + C001) };
                if ((int32_t)random_u15() % 100 < 10) {
                    const int32_t rs = (int32_t)random_u15() % 400;
                    xx_dust(7, 402, 0xa0bda684u, 0, 2, 1, v->at, xf32((long double)rs * C0005 + C001), 0x1.47ae14p-2f,
                            0x1.89374cp-7f, 0.0f, 0);
                } else if ((uint32_t)I(B7_DIET) > 200u) {
                    g_bs7_calls.fx_burst(64, v->at, rot, sc, 0, 1, STATS, 0.0f, 1.0f, -1, 0, -1);
                }
                *w = 79;                                              /* 80, then the loop's decrement */
            }
        } else {                                                      /* the melt */
            int32_t cnt = 0;
            boss7_melt(CTX(1), "f_0001", 0x1.381382p-9f, F(B7_MELTY), FV(B7_H), &cnt);   /* .rdata 0x532a6c */
            const float y = xf32((long double)F(B7_MELTY) - 0x1.47ae14p-6);  /* qword 0x52ff80 */
            F(B7_MELTY) = y;
            if (0.0f > y) F(B7_MELTY) = 0.0f;
            if (F(B7_MELTY) > 0.0) {                                  /* qword 0x52d028 */
                uint8_t *w = o + B7_VOLT;
                for (gcoll *v = COLL; v; v = v->next, w++) {
                    if ((int32_t)random_u15() % 64 != 0 || *w != 0) {
                        if (*w) (*w)--;
                        continue;
                    }
                    float at[3] = { v->at[0], F(B7_MELTY), v->at[2] };
                    at[0] = xf32((long double)((int32_t)random_u15() % 200 - 100) * C0005 + at[0]);
                    at[2] = xf32((long double)((int32_t)random_u15() % 200 - 100) * C0005 + at[2]);
                    float rot[3] = { 0.0f, 0.0f, 0.0f };
                    rot[1] = xf32((long double)((int32_t)random_u15() % 360) * PI_D / 180.0);
                    const int32_t k = (int32_t)random_u15() % 100;
                    if (k < 4) {
                        const uint32_t ra = random_u32(), rb = random_u32();
                        const int32_t rc = (int32_t)random_u15() % 150;
                        const float sc[3] = { xf32((long double)rc * 0x1.0624dep-8 + C001),   /* qword 0x5319e0 */
                                              xf32((long double)(int32_t)((rb >> 17) % 150) * C0005 + C0005),
                                              xf32(0x1.0624dep-8L * (int32_t)((ra >> 17) % 150) + C001) };
                        g_bs7_calls.fx_melt[0](64, at, rot, sc, 0, 1, STATS, 0.0f, 1.0f, -1, 0, -1);
                    } else if (k < 10) {
                        const int32_t rs = (int32_t)random_u15() % 400;
                        xx_dust(7, 402, 0x80ffffffu, 0, 2, 1, at, xf32((long double)rs * 0x1.89374cp-8 + C001), 0x1.47ae14p-2f,
                                0x1.89374cp-7f, 0.0f, 0);             /* qword 0x531478 */
                    } else if (k < 70) {
                        at[1] = xf32((long double)at[1] - 0x1.99999ap-2);  /* qword 0x52fee0 */
                        const float r = v->r;
                        const float sc[3] = { r, xf32((long double)r * C05), r };
                        g_bs7_calls.fx_melt[1](147, at, rot, sc, 0, 1, STATS, 0.0f, 1.0f, -1, 0, -1);
                    } else {
                        const float sc[3] = { v->r, v->r, v->r };
                        const float rr[3] = { 0.0f, 0x1.921fb6p-1f, 0.0f };   /* .rdata 0x5312b0 */
                        g_bs7_calls.fx_melt[2](149, v->at, rr, sc, 0, 1, STATS, 0.0f, 1.0f, -1, 0, -1);
                    }
                    *w = 31;                                          /* 32, then the decrement */
                }
            }
        }
    }
    {   /* the head (f_0010) toward the player (phase 1 dying: ahead, low), at most 45° off the body, 0.5° a sub-step */
        const D3DMATRIX *n = nodew(CTX(0), "f_0010");
        if (n) {
            const float h[3] = { n->_41, n->_42, n->_43 };
            float f[3] = { xf32(boss7_fcos(F(B7_YAW))), 0.0f, xf32(boss7_fsin(F(B7_YAW))) };
            unit3(f);
            float g[3];
            if (I(B7_PHASE) == 1 && 1.0f > F(B7_STATS + 4)) {         /* fcomp 41h; jne */
                g[0] = f[0];
                g[1] = -0x1.47ae14p-7f;                               /* .rdata 0x531a48 */
                g[2] = f[2];
            } else {
                const float *p = player()->pos;
                g[0] = xf32((long double)p[0] - h[0]);
                g[1] = xf32((long double)p[1] - h[1]);
                g[2] = xf32((long double)p[2] - h[2]);
            }
            unit3(g);
            memcpy(FV(B7_LOOK), g, 12);
            const float dt0 = xf32(((long double)g[0] * f[0] + (long double)g[1] * f[1]) + (long double)g[2] * f[2]);
            if (dt0 < 0x1.6a09e6p-1f) {                               /* .rdata 0x532a68; test 5; jp */
                const float a = xf32(crt_ci_acos(0x1.6a09e6p-1));     /* qword 0x532a60 */
                aim_turn(g, s_zero3, f, g, a);
            }
            float *dr = FV(B7_DIR);
            const float dd = xf32(((long double)dr[1] * g[1] + (long double)g[0] * dr[0]) + (long double)dr[2] * g[2]);
            if (I(B7_PHASE) != 0 && !(dd > boss7_fcos(0x1.1df46ap-7f))) {   /* .rdata 0x532a58: 0.5°; fcompp 41h; jne */
                aim_turn(dr, s_zero3, dr, g, 0x1.1df46ap-7f);
            } else {
                memcpy(dr, g, 12);
            }
            D3DXMATRIX m1, tn, tp, m2, m3;
            mat_aim((float *)&m1, s_zero3, f, dr);
            memcpy(&tp, g_bs7.identity, 64);
            memcpy(&tn, &tp, 64);
            tn._41 = -h[0]; tn._42 = -h[1]; tn._43 = -h[2];
            tp._41 = h[0]; tp._42 = h[1]; tp._43 = h[2];
            D3DXMatrixMultiply(&m2, &tn, &m1);
            D3DXMatrixMultiply(&m3, &m2, &tp);
            boss7_hier(CTX(0), "f_0010", &m3);
        }
    }
    if (I(B7_PHASE) != 0 && F(B7_STATS + 4) > 1.0) {                  /* the core (f_0022): its spin; qword 0x52c080 */
        const D3DMATRIX *n = nodew(CTX(0), "f_0022");
        float at[3] = { 0.0f, 0.0f, 0.0f };
        D3DMATRIX *core = (D3DMATRIX *)(void *)(o + 0x160);
        if (n) {
            D3DXMATRIX r, rot;
            memcpy(core, g_bs7.identity, 64);
            core->_42 = 0x1.99999ap-3f;                               /* .rdata 0x531350: 0.2 */
            core->_43 = 0x1.333334p-2f;                               /* .rdata 0x52be3c: 0.3 */
            D3DXMatrixMultiply(&r, (const D3DXMATRIX *)core, (const D3DXMATRIX *)n);
            memcpy(core, &r, 64);
            at[0] = n->_41; at[1] = n->_42; at[2] = n->_43;
            mat_rot_axis((float *)&rot, FV(B7_AXIS), F(B7_SPIN));
            D3DXMatrixMultiply(&r, &rot, (const D3DXMATRIX *)core);
            memcpy(core, &r, 64);
        }
        if (I(B7_SPINT) == 0) {
            I(B7_SPINT) = (int32_t)random_u15() % 110 + 10;
            const uint32_t ra = random_u32(), rb = random_u32();
            const int32_t rc = (int32_t)random_u15() % 360;
            const float rot[3] = { xf32((long double)rc * TWO_PI_D / 360.0),   /* qword 0x5308b8 */
                                   xf32((long double)(int32_t)((rb >> 17) % 360) * TWO_PI_D / 360.0),
                                   xf32(TWO_PI_D * (int32_t)((ra >> 17) % 360) / 360.0) };
            const uint32_t sa = random_u32(), sb = random_u32();
            const int32_t sc0 = (int32_t)random_u15() % 11;
            const float sc[3] = { xf32((long double)sc0 * 0x1.99999ap-5 + C05),   /* qword 0x52fea0 */
                                  xf32((long double)(int32_t)((sb >> 17) % 11) * 0x1.99999ap-5 + C05),
                                  xf32(0x1.99999ap-5L * (int32_t)((sa >> 17) % 11) + C05) };
            void *fx = g_bs7_calls.fx_melt[3](206, at, rot, sc, 0, 1, STATS, 0.0f, 1.0f, -1, 0, -1);
            if (fx) {
                fx_attach(fx, core, s_zero3, rot, sc, 1);
                float *ax = FV(B7_AXIS);
                ax[0] = (float)((int32_t)random_u15() % 256 - 128);
                ax[1] = (float)((int32_t)random_u15() % 256 - 128);
                ax[2] = (float)((int32_t)random_u15() % 256 - 128);
                vec3_normalize(ax, ax);
            }
        }
        F(B7_SPIN) = xf32((long double)F(B7_SPIN) + 0x1.1df46ap-4);   /* qword 0x532a50: 4° */
        I(B7_SPINT)--;
    }
follow:
    if (!*g_bs7.follow) return;
    {   /* the fight camera: eye behind the player along the boss → player line (+2 up; within 50° of up: +2), turned 0.6°
         * a sub-step; distance / rate / k toward (18, 0.7, 1) near, else (14, 0.2, 0.7) */
        const float *p = player()->pos;
        const float c[3] = { xf32((long double)F(B7_POS) + 0.0L), xf32((long double)F(B7_POS + 4) + 2.0), xf32(0.0L + F(B7_POS + 8)) };
        float cc[3] = { c[0], c[1], c[2] };
        const float d[3] = { xf32((long double)c[0] - p[0]), xf32((long double)c[1] - p[1]), xf32((long double)c[2] - p[2]) };
        const float L2 = xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]);
        const float *u = g_bs7.up;
        const float up = xf32(((long double)d[0] * u[0] + (long double)d[1] * u[1]) + (long double)d[2] * u[2]);
        const float L = sqrt_tab(L2);
        if (!(up < boss7_fcos(0x1.becde6p-1f))) cc[1] = 2.0f;         /* .rdata 0x532a4c: 50°; test 1; jne */
        float e[3] = { xf32((long double)F(B7_CAMEYE) - F(B7_CAMAT)), xf32((long double)F(B7_CAMEYE + 4) - F(B7_CAMAT + 4)),
                       xf32((long double)F(B7_CAMEYE + 8) - F(B7_CAMAT + 8)) };
        unit3(e);
        float g[3] = { xf32((long double)cc[0] - F(B7_CAMAT)), xf32((long double)cc[1] - F(B7_CAMAT + 4)),
                       xf32((long double)cc[2] - F(B7_CAMAT + 8)) };
        unit3(g);
        float a[3], b[3];
        vec_xz_unit(a, e);
        vec_xz_unit(b, g);
        const float ab = xf32(((long double)a[1] * b[1] + (long double)b[0] * a[0]) + (long double)a[2] * b[2]);
        if (ab > boss7_fcos(0x1.57254ep-7f)) {                        /* .rdata 0x532a48: 0.6°; fcompp 41h; jne */
            memcpy(e, g, 12);
        } else {
            aim_turn(e, s_zero3, a, b, 0x1.57254ep-7f);
            e[1] = g[1];                                              /* quirk: retail's unit vector takes g's y (var_244) */
            unit3(e);
        }
        const float s0 = xf32((long double)L * e[0]), s1 = xf32((long double)e[1] * L), s2 = xf32((long double)L * e[2]);
        F(B7_CAMEYE) = xf32((long double)p[0] + s0);
        F(B7_CAMEYE + 4) = xf32((long double)s1 + p[1]);
        F(B7_CAMEYE + 8) = xf32((long double)s2 + p[2]);
        F(B7_CAMAT) = xf32((long double)p[0] - e[0]);
        (void)xf32((long double)p[1] - e[1]);
        F(B7_CAMAT + 8) = xf32((long double)p[2] - e[2]);
        F(B7_CAMAT + 4) = 3.0f;                                       /* .rdata 0x531298 */
        float k;
        if (L < 14.0) {                                               /* qword 0x52daf8; test 5; jp */
            F(B7_CAMK + 4) = 18.0f;                                   /* .rdata 0x532a44 */
            F(B7_CAMK + 12) = 0x1.666666p-1f;                         /* .rdata 0x52fe6c */
            k = 1.0f;
        } else {
            F(B7_CAMK + 4) = 14.0f;                                   /* .rdata 0x532a40 */
            F(B7_CAMK + 12) = 0x1.99999ap-3f;                         /* .rdata 0x531350 */
            k = 0x1.666666p-1f;
        }
        F(B7_CAMK + 20) = k;
        if (!U8(B7_CAMON)) {
            U8(B7_CAMON) = 1;
            F(B7_CAMK) = F(B7_CAMK + 4);
            F(B7_CAMK + 8) = F(B7_CAMK + 12);
            F(B7_CAMK + 16) = F(B7_CAMK + 20);
        } else {
            static const float lim[3] = { 0x1.47ae14p-6f, 0x1.0624dep-10f, 0x1.89374cp-8f };   /* .rdata 0x52fec8 0x5311f0
                                                                       * 0x532ab0 */
            static const double rate[3] = { 0x1.47ae14p-6, 0x1.0624dep-10, 0x1.89374cp-8 };   /* qwords 0x52ff80 0x532a38
                                                                       * 0x531478 */
            for (int i = 0; i < 3; i++) {
                float *cur = &F(B7_CAMK + 8 * i);
                const float to = F(B7_CAMK + 8 * i + 4);
                const float dd = xf32((long double)to - *cur);
                const float ad = dd >= 0.0f ? dd : xf32(-(long double)dd);   /* fcom; test 5; jp */
                if (lim[i] > ad) *cur = to;                           /* fcomp 41h; jne */
                else *cur = xf32((long double)dd * rate[i] + *cur);
            }
        }
    }
    {
        const rmesh_ctx *cx = CTX(0);
        const uint8_t *cb = (const uint8_t *)cx;
        float c[3], r;
        memcpy(&r, cb + 0xa0, 4);
        float s0, s1, s2;
        memcpy(&s0, cb + 0x94, 4); memcpy(&s1, cb + 0x98, 4); memcpy(&s2, cb + 0x9c, 4);
        c[0] = xf32((long double)F(B7_POS) + s0);
        c[1] = xf32((long double)s1 + F(B7_POS + 4));
        c[2] = xf32((long double)s2 + F(B7_POS + 8));
        if (!rs_frustum_sphere(c, r)) return;
    }
    {
        drawrec_cb *rec = draw_alloc(6, 0, 0x24);
        if (rec) {
            const float *eye = g_bs7.eye;
            const float c[3] = { xf32((long double)eye[0] - F(B7_POS)), xf32((long double)eye[1] - F(B7_POS + 4)),
                                 xf32((long double)eye[2] - F(B7_POS + 8)) };
            rec->h.key0 = (int32_t)(*g_bs7.draw_seq & 0xffffffu);
            (*g_bs7.draw_seq)++;
            rec->h.key1 = key_of(c);
            rec->fn = g_bs7.draw_cb;
            rec->arg = (uint32_t)(uintptr_t)o;
        }
    }
    if (!(0.0f == F(B7_RIBW)) && 1.0f == F(B7_ALPHA) && 0.0f == F(B7_FADE)) {   /* fcom 44h; jnp / jp / jp */
        for (int i = 0; i < 3; i++) {
            drawrec_cb *rec = draw_alloc(11, 0, 0x24);
            if (!rec) continue;
            float m[3];
            ribbon_center(&RIBS[i], m);
            const float *eye = g_bs7.eye;
            const float c[3] = { xf32((long double)eye[0] - m[0]), xf32((long double)eye[1] - m[1]), xf32((long double)eye[2] - m[2]) };
            rec->h.key0 = 0;
            rec->h.key1 = key_of(c);
            rec->fn = g_bs7.ribbon_cb;
            rec->arg = (uint32_t)(uintptr_t)&RIBS[i];
        }
    }
    if (0.0f == F(B7_ALPHA) && 0.0f == F(B7_FADE)) return;            /* fcom 44h; jp / fcomp 44h; jnp */
    float size = 20.0f;                                               /* .rdata 0x52ecc */
    uint8_t al = 0x20;
    int32_t list = 4;
    gxx_mirror *mir = (gxx_mirror *)(void *)(o + B7_MIRROR);
    if (mirror_rt_begin(mir) >= 0) {
        anim_pose(CTX(2), (const D3DMATRIX *)(const void *)(o + 0x20), (const D3DMATRIX *)(const void *)(o + 0x60), CTL->t, 0,
                  0x7fffffff, 0.0f);
        mirror_pass((const D3DMATRIX *)(const void *)mir, CTX(2), FV(B7_POS), 40.0f, 0, NULL);   /* .rdata 0x52ddbc */
        mirror_rt_end();
    } else {
        size = 5.0f;                                                  /* .rdata 0x5312dc */
        list = 3;
        al = 0xa0;
    }
    if (U8(B7_MELT)) {                                                /* fild; fmul; fistp (truncating) */
        volatile long double v = (long double)(int32_t)al * F(B7_FADE);
        al = (uint8_t)(int32_t)v;
    }
    float at[3];
    memcpy(at, FV(B7_POS), 12);
    if (!(at[1] > -30.0)) return;                                     /* qword 0x532a30; fcom 41h; jne */
    float g = xf32((long double)at[1] - C15);
    if (g > 0x1.99999ap-4) g = 0x1.99999ap-4f;                        /* qword 0x52fde0; .rdata 0x530fa0 */
    at[1] = xf32(((long double)at[1] - g) * 0x1.99999ap-6 + g);       /* qword 0x52fd50 */
    const uint32_t rgba = (uint32_t)al << 24;
    if (g_bs7_calls.decal(list, rgba, at, size, g, 1)) shadow_blob(list, rgba, at, size, g, 1, g_bs7.up);
}
