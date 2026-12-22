/* gboss8.c — GoBoss8 (the Ark of Napishtim): its update 0x48ce10 and the update's helpers. See gboss8.h. x87 as gboss5.c:
 * each retail `fstp dword` forced (xf32), values kept on the x87 stack long double, every compare as retail orders it (its
 * NaN case where it decides: `fcomp b; test ah, 41h; jz` = skip when a > b; `jnz` = enter when a > b; `jp` = enter when
 * a ≤ b; `jnp` = enter when a > b or NaN; `test ah, 1; jz` = enter when a < b or NaN; `test ah, 5; jp` = enter only when
 * a < b; `test ah, 44h; jnp` = skip only when equal); the zero retail keeps on the x87 stack (`fldz` once, `fst` into each
 * field) a plain 0; __ftol2_sse is crt_ftol, the fsin / fcos thunks 0x487aa0 / 0x487ab0 x87_fsin / x87_fcos of the float.
 * The /GS cookie checks and the SEH frames (a failed GoXx constructor's unwinding) are not ported. */
#include "gboss8.h"
#include "gboss8a.h"
#include "gboss8m.h"
#include "gboss8s.h"
#include <string.h>
#include "crt.h"
#include "gactpush.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gbolt.h"
#include "gmath.h"
#include "gobj.h"
#include "gscr_env.h"
#include "gscr_sys.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "pacer.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rmesh.h"
#include "rscene.h"
#include "rview.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F32(p, off) (*(float *)(void *)((uint8_t *)(p) + (off)))
#define I32(p, off) (*(int32_t *)(void *)((uint8_t *)(p) + (off)))
#define U32(p, off) (*(uint32_t *)(void *)((uint8_t *)(p) + (off)))
#define U8(p, off) (*(uint8_t *)((uint8_t *)(p) + (off)))
#define PTR(p, off) (*(void **)(void *)((uint8_t *)(p) + (off)))

#define D2R 0x1.1df46ap-6                 /* qword 0x52c010: (double)(float)(π / 180) */
#define PI2_D 0x1.921fb6p+0               /* qword 0x52c0a8: (double)(float)(π / 2) */
#define PI_D 0x1.921fb6p+1                /* qword 0x5311f8: (double)(float)π */
#define R17 0x1.10000ap+4                 /* qword 0x5332b8: 17.000009536743164 */
#define C02 0x1.99999ap-3                 /* qword 0x52feb8: (double)0.2f */
#define C23 0x1.266666p+1                 /* qword 0x533218: (double)2.3f */
#define C382 0x1.e8f5c2p+1                /* qword 0x533248: (double)3.82f */

static uint8_t s_paused, s_whole, s_follow;
static struct gplayer *s_players[3];
static int32_t s_boss_on, s_ta_run, s_intro_t, s_sword, s_ark_dead;
static float s_pl_hp;
static uint32_t s_ps_dirty, s_light_once, s_core_once;
static void *s_orb_fx[4];
static uint8_t s_light_rec[0x4c];
static float s_core_light[4];
RETAIL_STATIC(0x532bf0, const float, s_beam_angles, [24]) = { 0.0f, 15.0f, 75.0f, 120.0f, 135.0f, 165.0f, 225.0f, 240.0f, 285.0f,
                                                             345.0f, -1.0f, 0.0f, 30.0f, 120.0f, 195.0f, 240.0f, 255.0f,
                                                             300.0f, -1.0f, 0.0f, 90.0f, 180.0f, 270.0f, -1.0f };
static void draw_cb(drawrec *r, uint32_t arg) { boss8s_draw(r, (bs8_boss *)(uintptr_t)arg); }   /* 0x48af40 (gboss8s.c) */
bs8u_refs g_bs8u = { &s_paused, &s_whole, &s_follow, s_players, 0, &s_boss_on, &s_ta_run, &s_intro_t, &s_sword, &s_pl_hp,
                     &s_ark_dead, &s_ps_dirty, s_orb_fx, &s_light_once, s_light_rec, &s_core_once, s_core_light,
                     s_beam_angles, draw_cb };

static void pose_c(void *o) { boss8m_pose(o); }   /* 0x488b30 (gboss8m.c) */
static void ai_c(void *o) { boss8a_ai(o); }       /* 0x48b190 (gboss8a.c) */
bs8u_calls g_bs8u_calls = { pose_c, ai_c, boss8_orb_dead, boss8_core_dead, boss8_beams, boss8_floor, boss8_beam, fx_spawn,
                            fx_spawn, boost_add, hurt_player, boost_add, hurt_player, dmg_number, boost_add, ps_update };

static float dt(void) { return g_pacer_cfg->step; }   /* 0x56a030 */
static struct gplayer *player(void) { return g_bs8u.players[0]; }
static void *part(void *o, uint32_t i) { return PTR(o, 0x2178 + 4 * i); }
static float *part_hp(void *o, uint32_t i) { return &F32(o, 0x2204 + 0x34 * i); }
static void *ark(void) { return g_gobj.pool[GP_BOSS8].live[0]; }   /* *0x559e60: the hits' attacker */

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */

/* the hurt both beams deal (the beams' tail: ray hit → contact unseen): the hit's record from the player's volume centre
 * (+0xAC) to the hit point — atan2(dz, dx) and (dx² + dz²) + dy² —, the attacker's STR (+0xDC) the part's, boost 50, hurt */
static void beam_hurt(void *b8, struct gplayer *pl, const float *out, const void *src, void (*boost)(float, int32_t),
                      int32_t (*hurt)(ghit_src *, struct gplayer *, gcoll_hit *))
{
    gcoll_hit h;
    const float dx = xf32((long double)F32(pl, 0xac) - out[0]);
    const float dy = xf32((long double)F32(pl, 0xb0) - out[1]);
    const float dz = xf32((long double)F32(pl, 0xb4) - out[2]);
    h.b = (const gcoll *)(const void *)((uint8_t *)pl + 0xa0);
    h.a = (const gcoll *)(const void *)((uint8_t *)b8 + 0x108);
    h.ang = xf32(crt_atan2(dz, dx));
    h.depth = xf32(((long double)dx * dx + (long double)dz * dz) + (long double)dy * dy);
    F32(b8, 0xdc) = F32(src, 0xdc);
    boost(50.0f, 1);                                                  /* .rdata 0x531508 */
    hurt((ghit_src *)b8, pl, &h);
}

/* FUN_0048a1d0: the orbs' beams (phase 1, under 3 orbs down). The player under 1 HP: the beams' sound (+0x2C98) faded
 * once (0x443340(137, 800)). Else for orbs 4..6 (parts 4..6: the beams' emitters), each angle a of its run in .rdata
 * 0x532bf0 (−1 ends it): a ray from (0, part.y + 0.25, 0) toward (sin, ·, cos)(a·π/180 − π/2 − yaw[i]) × 20 at the same
 * height, its direction through the table root (zero: none), against the player's volume (r + 0.2): a hit starts the
 * boss's hit (40, the part's id, kind 0 / 2 / 1 by orb) and, the contact unseen, hurts */
void boss8_beams(void *o)
{
    void *b8 = ark();
    struct gplayer *pl = player();
    if (!(1.0f <= F32(pl, 0xd8) || F32(pl, 0xd8) != F32(pl, 0xd8))) {   /* fcomp 41h; jnz: on unless 1 > hp */
        if (U8(o, 0x2c98)) {
            U8(o, 0x2c98) = 0;
            gs_fade_out(137, 800);
        }
        return;
    }
    const float *tab = g_bs8u.beam_angles;
    uint32_t k = 0;
    for (uint32_t i = 4; i <= 6; i++, k++) {
        if (-1.0f == tab[k]) continue;                                /* test 44h; jnp */
        do {
            const void *pt = part(o, i);
            float from[3], to[3], dir[3], c[3], out[3];
            from[0] = 0.0f;
            from[1] = xf32((long double)F32(pt, 0x54) + 0.25);       /* qword 0x52ec78 */
            from[2] = 0.0f;
            float a = xf32(((long double)tab[k] * D2R - PI2_D) - F32(o, 0x2908 + 4 * i));
            to[0] = xf32(x87_fsin(a) * 20.0);                         /* qword 0x52fbd8 */
            to[1] = xf32((long double)F32(pt, 0x54) + 0.25);
            a = xf32(((long double)tab[k] * D2R - PI2_D) - F32(o, 0x2908 + 4 * i));
            to[2] = xf32(x87_fcos(a) * 20.0);
            memcpy(c, (const uint8_t *)pl + 0xac, 12);
            dir[0] = xf32((long double)to[0] - x87_rt(from[0]));
            dir[1] = xf32((long double)to[1] - from[1]);
            dir[2] = xf32((long double)to[2] - x87_rt(from[2]));
            const float r = xf32((long double)F32(pl, 0xa8) + C02);
            const float len = sqrt_tab(xf32(((long double)dir[1] * dir[1] + (long double)dir[0] * dir[0]) + (long double)dir[2] * dir[2]));
            if (len == 0.0f) {                                        /* fucom 44h; jp (NaN: divides) */
                dir[0] = dir[1] = dir[2] = 0.0f;
            } else {
                const float inv = xf32(1.0L / len);
                dir[0] = xf32((long double)dir[0] * inv);
                dir[1] = xf32((long double)dir[1] * inv);
                dir[2] = xf32((long double)inv * dir[2]);
            }
            if (ray_sphere(out, from, dir, c, r)) {
                const int32_t d = i == 5 ? 2 : i == 6 ? 1 : 0;
                hit_start(o, 1, 0, 40, 0.0f, 1.0f, F32(o, 0xa8), I32(o, 0x204c + 4 * i), d, 0, -1);
                if (!contact_seen(pl, b8, (const gcoll *)(const void *)((uint8_t *)b8 + 0x108)))
                    beam_hurt(b8, pl, out, part(o, i), g_bs8u_calls.boost_beams, g_bs8u_calls.hurt_beams);
            }
            k++;
        } while (-1.0f != tab[k]);                                    /* test 44h; jp */
    }
}

/* FUN_0048a720: the core's beam (state 4, the beam timer +0x2C94 in (80, 280), the player at 1 HP or more): a ray from
 * (0, y − 2.3, 0) (y +0x2C7C) toward (sin, ·, cos)(the ring's yaw − π) (normalised, 0x4039a0), against the player's
 * volume (r + 0.5): a hit starts the boss's hit (20, part 0's id, kind 0) and, unseen, hurts (part 0's STR) */
void boss8_beam(void *o)
{
    void *b8 = ark();
    struct gplayer *pl = player();
    if (1.0f > F32(pl, 0xd8)) return;                                 /* fcomp 41h; jz */
    if (!(80.0f < F32(o, 0x2c94) || F32(o, 0x2c94) != F32(o, 0x2c94))) return;    /* .rdata 0x52e7f8: test 1; jz */
    if (280.0f < F32(o, 0x2c94) || 280.0f == F32(o, 0x2c94)) return; /* .rdata 0x533250: test 41h; jnp */
    float from[3], dir[3], c[3], out[3];
    from[0] = 0.0f;
    from[1] = xf32((long double)F32(o, 0x2c7c) - C23);
    from[2] = 0.0f;
    float a = xf32((long double)F32(o, 0x2908) - PI_D);
    const float s = xf32(x87_fsin(a));
    const float to1 = xf32((long double)F32(o, 0x2c7c) - C23);
    a = xf32((long double)F32(o, 0x2908) - PI_D);
    const float co = xf32(x87_fcos(a));
    dir[0] = xf32((long double)s - x87_rt(from[0]));
    dir[1] = xf32((long double)to1 - from[1]);
    dir[2] = xf32((long double)co - x87_rt(from[2]));
    memcpy(c, (const uint8_t *)pl + 0xac, 12);
    const float r = xf32((long double)F32(pl, 0xa8) + 0.5);          /* qword 0x52dab8 */
    vec3_normalize(dir, dir);
    if (!ray_sphere(out, from, dir, c, r)) return;
    hit_start(o, 1, 0, 20, 0.0f, 1.0f, F32(o, 0xa8), I32(o, 0x204c), 0, 0, -1);
    if (!contact_seen(pl, b8, (const gcoll *)(const void *)((uint8_t *)b8 + 0x108)))
        beam_hurt(b8, pl, out, part(o, 0), g_bs8u_calls.boost_beam, g_bs8u_calls.hurt_beam);
}

/* FUN_0048a570: the electrified floor (state 4, the floor timer +0x2C90 in (0, 80), the player at 1 HP or more): the player's
 * volume centre's y within (core y − 3.82 + 0.5 − …): py − 0.5 < y − 3.82 < py + 1 → the boss's hit (5, part 0's id, kind 3)
 * and, unseen: the sparks at the player (0x487b00, toward atan2 of the player from the boss's volume), −5 HP (0x46c7a0), the
 * number 5 in red, boost 50, the HP's HUD, the stats dirty (0x579ac0 |= 0x75) and updated, under 1 HP the player's death
 * motion (channel +0x870: 5) */
void boss8_floor(void *o)
{
    void *b8 = ark();
    struct gplayer *pl = player();
    if (1.0f > F32(pl, 0xd8)) return;                                 /* fcomp 41h; jz */
    if (!(0.0f < F32(o, 0x2c90) || F32(o, 0x2c90) != F32(o, 0x2c90))) return;   /* fcom; test 1; jz */
    if (80.0f < F32(o, 0x2c90) || 80.0f == F32(o, 0x2c90)) return;   /* test 41h; jnp */
    const long double y = (long double)F32(o, 0x2c7c) - C382;
    const float py = F32(pl, 0xb0);
    if (!((long double)py - 0.5 < y)) return;                         /* qword 0x52dab8: test 5; jp */
    if (!((long double)py + 1.0 > y)) return;                         /* qword 0x52c080: test 41h; jnz */
    hit_start(o, 1, 0, 5, 0.0f, 0.0f, F32(o, 0xa8), I32(o, 0x204c), 3, 0, -1);
    const uint8_t *e = (const uint8_t *)b8 + 0x108;
    if (contact_seen(pl, b8, (const gcoll *)(const void *)e)) return;
    const float dz = xf32((long double)F32(pl, 0xb4) - F32(e, 0x14));
    const float dx = xf32((long double)F32(pl, 0xac) - F32(e, 0xc));
    boss8_spark(pl, xf32(crt_atan2(dz, dx)), 0xff550a00u);
    hp_add(-5.0f);                                                    /* .rdata 0x531368 */
    g_bs8u_calls.number_floor(5, &F32(pl, 0x50), (int32_t)0xffff0000u);
    g_bs8u_calls.boost_floor(50.0f, 1);
    hp_hud();
    *g_bs8u.ps_dirty |= 0x75u;
    g_bs8u_calls.stats_floor();
    if (1.0f > F32(pl, 0xd8)) chan_motion((gchan *)(void *)((uint8_t *)pl + 0x870), 5, 0);   /* fcomp 41h; jnz */
}

/* FUN_00487b00 (usercall: EAX the actor; cdecl ang, rgba): dust (5 grains, texture 402, rgba, step 2, life 1) at the actor's
 * position less (cos, ·, sin)(ang) × its radius (+0xA8), sizes 0.3 / 0.45, rise 0.025, 0, its byte +0x46E; EAX the GoXx */
void *boss8_spark(struct gplayer *a, float ang, uint32_t rgba)
{
    float at[3];
    memcpy(at, (const uint8_t *)a + 0x50, 12);
    at[0] = xf32((long double)at[0] - x87_fcos(ang) * F32(a, 0xa8));
    at[2] = xf32((long double)at[2] - x87_fsin(ang) * F32(a, 0xa8));
    return xx_dust(5, 402, rgba, 0, 2, 1, at, 0x1.333334p-2f, 0x1.ccccccp-2f, 0x1.99999ap-6f, 0.0f, U8(a, 0x46e));   /* .rdata
                                                                       * 0x52be3c 0x52c0bc 0x52fee8 */
}

/* FUN_00487bb0: ring part i down (its HP under 1, its step 0): off (+0x2BC8 + i, its volume's mask bit 0x80), sound 142 at
 * its volume's centre, its step 1 */
void boss8_part_off(void *o, uint32_t i)
{
    if (!(1.0f > *part_hp(o, i))) return;                             /* fcomp 41h; jnz */
    if (I32(o, 0x2aa0 + 4 * i)) return;
    U8(o, 0x2bc8 + i) = 0;
    U32(part(o, i), 0xa0) &= ~0x80u;
    gs_play_at(142, &F32(part(o, i), 0xac));
    I32(o, 0x2aa0 + 4 * i) += 1;
}

/* orb i's effect (0x5a132c[i]): fading (+0x190 3, +0x194 1), sound 148 */
static void orb_fx_fade(uint32_t i)
{
    uint8_t *x = g_bs8u.orb_fx[i];
    if (!x) return;
    *(int32_t *)(void *)(x + 0x190) = 3;
    x[0x194] = 1;
    gs_play(148, 0x400);
}

/* FUN_0048a960 (SEH): orb i. Alive (1 HP or more): step 0 and its HP less the pending damage at most 700 → the ring's turn
 * reversed (+0x2900), the orb's effect fading, step 1. Down: step 0 → the effect fading, step 1; step 1 → off (+0x2BC8 + i,
 * its volume's mask bit 0x80), the ring's turn reversed and counted (+0x2904), sound 138, effect 89 at the part, a GoXx sub
 * 20 (the light) there from the record at 0x568010 (built once: 8, 9, 8, 8, 9, 8, 25, 200, 1, 0 at +0x24..; its colour by
 * orb: 1 (0.5, 0.5, 1), 2 (1, 0.5, 0.5), 3 (1, 1, 0.5) at +0xC), step 2, the orbs down +1 (+0x28F4): the third → state 2, the
 * beams' sound faded (0x443340(137, 800)) */
void boss8_orb_dead(void *o, uint32_t i)
{
    float *hp = part_hp(o, i);
    void *pt = part(o, i);
    int32_t *step = &I32(o, 0x2aa0 + 4 * i);
    if (1.0f <= *hp || *hp != *hp) {                                  /* fcomp 41h; jnz: alive */
        if (*step) return;
        const long double left = (long double)*hp - F32(pt, 0x170);
        if (!(left <= 700.0)) return;                                 /* qword 0x533258: test 41h; jp (NaN: no) */
        I32(o, 0x2900) = -I32(o, 0x2900);
        orb_fx_fade(i);
        *step += 1;
        return;
    }
    if (*step == 0) {
        orb_fx_fade(i);
        *step += 1;
    }
    if (*step != 1) return;
    U8(o, 0x2bc8 + i) = 0;
    U32(pt, 0xa0) &= ~0x80u;
    const int32_t sg = I32(o, 0x2900);
    I32(o, 0x2904) += 1;
    I32(o, 0x2900) = -sg;
    gs_play(138, 0x400);
    const float rot[3] = { s_zero3[0], s_zero3[1], s_zero3[2] }, scale[3] = { s_ones3[0], s_ones3[1], s_ones3[2] };
    g_bs8u_calls.fx_orb(89, &F32(pt, 0x50), rot, scale, 0, 1, (const uint8_t *)o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);              /* 0x403680 */
    gxx *x = slot ? xx_new(slot) : 0;
    if (x) {
        uint8_t *rec = g_bs8u.light_rec;
        if (!(*g_bs8u.light_once & 1u)) {
            *g_bs8u.light_once |= 1u;
            F32(rec, 0x24) = 8.0f;                                    /* .rdata 0x52d628 */
            I32(rec, 0x3c) = 25;
            F32(rec, 0x28) = 9.0f;                                    /* .rdata 0x5308f0 */
            I32(rec, 0x40) = 200;
            I32(rec, 0x44) = 1;
            F32(rec, 0x34) = 9.0f;
            I32(rec, 0x48) = 0;
            F32(rec, 0x2c) = 8.0f;
            F32(rec, 0x30) = 8.0f;
            F32(rec, 0x38) = 8.0f;
        }
        if (i == 2) {
            F32(rec, 0xc) = 1.0f;
            F32(rec, 0x10) = 0.5f;                                    /* .rdata 0x52c64c */
            F32(rec, 0x14) = 0.5f;
        } else if (i == 3) {
            F32(rec, 0xc) = 1.0f;
            F32(rec, 0x10) = 1.0f;
            F32(rec, 0x14) = 0.5f;
        } else if (i == 1) {
            F32(rec, 0xc) = 0.5f;
            F32(rec, 0x10) = 0.5f;
            F32(rec, 0x14) = 1.0f;
        }
        memcpy((uint8_t *)x + 0x50, (const uint8_t *)part(o, i) + 0x50, 12);
        xx_light_init(x, rec);
    }
    *step += 1;
    I32(o, 0x28f4) += 1;
    if (I32(o, 0x28f4) < 3) return;
    I32(o, 0x28f8) = 2;
    gs_fade_out(137, 800);
}

/* FUN_0048acc0 (SEH): part i (the core, 33) down (HP under 1): its death's frames (+0x30B4) counted — pad cues 5 at 90 /
 * 150 / 210 / 270, 4 at 30 / 330 / 390. Step 0: off, effect 90 at part 0, step 1, the death clock (+0x2C88) 0, the script's
 * command 0, state 5, the player untouchable 480 (+0x6B0), light 1 at the origin (0.75, 0.75, 0.75, 0 — built once at
 * 0x5a1d00) 8 / 8, the 26 parts 7..32's HP 0, the music out over 3000, sound 147, the time attack's clock stopped. Step 1:
 * the clock + dt; at 100 or more with the player at 1 HP or more (0x579a6c): flag 256 (0x579ec8) */
void boss8_core_dead(void *o, uint32_t i)
{
    if (!(1.0f > *part_hp(o, i))) return;                             /* fcomp 41h; jnz */
    const int32_t f = ++I32(o, 0x30b4);
    if (f == 90 || f == 150 || f == 210 || f == 270) pad_cue(5);
    if (I32(o, 0x30b4) == 30 || I32(o, 0x30b4) == 330 || I32(o, 0x30b4) == 390) pad_cue(4);
    int32_t *step = &I32(o, 0x2aa0 + 4 * i);
    if (*step == 0) {
        U8(o, 0x2bc8 + i) = 0;
        U32(part(o, i), 0xa0) &= ~0x80u;
        const float rot[3] = { s_zero3[0], s_zero3[1], s_zero3[2] }, scale[3] = { s_ones3[0], s_ones3[1], s_ones3[2] };
        g_bs8u_calls.fx_core(90, &F32(part(o, 0), 0x50), rot, scale, 0, 1, (const uint8_t *)o + 0xd4, 0.0f, 1.0f, -1, 0, -1);
        *step += 1;
        F32(o, 0x2c88) = 0.0f;
        I32(o, 0x20d8) = 0;
        I32(o, 0x28f8) = 5;
        I32(player(), 0x6b0) = 480;
        if (!(*g_bs8u.core_once & 1u)) {
            *g_bs8u.core_once |= 1u;
            float *l = g_bs8u.core_light;
            l[0] = l[1] = l[2] = 0.75f;                               /* .rdata 0x52dd54 */
            l[3] = 0.0f;
        }
        const float at[3] = { s_zero3[0], s_zero3[1], s_zero3[2] };
        rs_light_set(1, at, g_bs8u.core_light, 8.0f, 8.0f);           /* .rdata 0x52d628 */
        for (uint32_t k = 0; k < 26; k++) F32(o, 0x2370 + 0x34 * k) = 0.0f;
        bgm_stop(3000);
        gs_play(147, 0x400);
        *g_bs8u.ta_run = 0;
    } else if (*step == 1) {
        const float t = xf32((long double)F32(o, 0x2c88) + dt());
        F32(o, 0x2c88) = t;
        if (!((long double)t >= 100.0)) return;                       /* qword 0x52ff48: test 1; jnz (NaN: no) */
        if (!(1.0f <= *g_bs8u.pl_hp)) return;                         /* fcomp 41h; jp */
        *g_bs8u.ark_dead = 1;
    }
}

/* the parts' pending damage (+0x170) taken into their HP and the sum (all of it, or what HP was left), the pending 0 */
static long double take(float *hp, void *pt, long double sum)
{
    float *dmg = &F32(pt, 0x170);
    if (0.0f == *dmg) return sum;                                     /* fcom 44h; jnp */
    if (*dmg > *hp) {                                                 /* fcompp 41h; jnz (NaN: takes all) */
        sum = xf32(sum + *hp);
        *hp = 0.0f;
    } else {
        sum = xf32((long double)*dmg + sum);
        *hp = xf32((long double)*hp - *dmg);
    }
    *dmg = 0.0f;
    return sum;
}

/* FUN_0048ce10: GoBoss8's update. Not paused: the pose (0x488b30); a fight with state under 4: the player held outside r 17
 * (|pos|² under 289: pushed to 17.00000953674316 along (x, 0, z), its +0x5C0 the same). The script's queue on (+0x20D4):
 * command 0 — the intro's trigger (+0x211C, once): the player there with +0x400 ≥ −1.5 and z ≥ −17.5, or +0x400 ≥ 0.09 →
 * 0x579d2c 20; 1 — sound 136 and the queue off; 2 — the orbs' HP 0, off; 3 — off; with 1..3 (and the queue off) the fight
 * on and the AI (0x48b190). The timers +0x2C90 / +0x2C94 down by dt to 0. A whole sub-step: the contacts' counts, the
 * points (0x4e3c30); the queue off: state 1 — the orbs' DEF by sword (999 but the sword's own), their damage taken, each
 * orb's death (0x48a960); states 4 / 5 — the ring parts 11..32 (0x487bb0), the parts 7..10 (off under 1 HP, sound 142), the
 * core (part 33) and its death (0x48acc0); state 1 under 3 orbs down the beams (0x48a1d0); state 4 the floor (0x48a570) and
 * the beam (0x48a720); the boss's HP: state 1 the orbs' sum (when damage came), 2 / 3 0, 4 / 5 the core's; the HUD on a hit
 * or a change. Drawing: its model's bounding sphere seen → a type-0 record on layer 6 (the draw 0x48af40) */
void boss8_update(void *o)
{
    if (!*g_bs8u.paused) {
        g_bs8u_calls.pose(o);
        if (*g_bs8u.boss_on && I32(o, 0x28f8) < 4) {
            uint8_t *pl = (uint8_t *)player();
            float *pp = &F32(pl, 0x50);
            const float d2 = xf32(((long double)pp[1] * pp[1] + (long double)pp[0] * pp[0]) + (long double)pp[2] * pp[2]);
            if (d2 < 289.0f) {                                        /* .rdata 0x5332c0: test 5; jp */
                const float y = pp[1];
                float v[3] = { xf32((long double)pp[0] - x87_rt(0.0L)), xf32((long double)pp[1] - y), xf32((long double)pp[2] - x87_rt(0.0L)) };
                vec3_normalize(v, v);
                pp[0] = xf32((long double)v[0] * R17);
                pp[2] = xf32(R17 * (long double)v[2]);
                memcpy(pl + 0x5c0, pp, 12);
            }
        }
        const uint8_t *pl = (const uint8_t *)player();
        int ai = 1;
        if (I32(o, 0x20d4)) {
            switch (I32(o, 0x20d8)) {
            case 0:
                ai = 0;
                if (I32(o, 0x211c) == 0 && pl) {
                    const float h = F32(pl, 0x400);
                    const int a = -1.5f <= h && -17.5f <= F32(pl, 0x58);   /* .rdata 0x5332b4 0x5310f0: 41h; jp / jnp */
                    if (a || 0.09f <= h) {                            /* .rdata 0x5313dc */
                        I32(o, 0x211c) = 1;
                        *g_bs8u.intro_t = 20;
                    }
                }
                break;
            case 1:
                gs_play(136, 0x400);
                I32(o, 0x20d4) = 0;
                break;
            case 2:
                F32(o, 0x2238) = 0.0f;
                F32(o, 0x226c) = 0.0f;
                F32(o, 0x22a0) = 0.0f;
                I32(o, 0x20d4) = 0;
                break;
            case 3:
                I32(o, 0x20d4) = 0;
                break;
            default:
                ai = 0;
                break;
            }
        }
        if (ai) {
            *g_bs8u.boss_on = 1;
            g_bs8u_calls.ai(o);
        }
        for (uint32_t off = 0x2c90; off <= 0x2c94; off += 4) {
            const float t = xf32((long double)F32(o, off) - dt());
            F32(o, off) = t;
            if (!(t > 0.0f || t != t)) F32(o, off) = 0.0f;           /* fcomp 41h; jp */
        }
        if (*g_bs8u.whole) {
            obj_dec_counts(o);
            anim_points((rmesh_ctx *)PTR(o, 0x9e0));
            if (I32(o, 0x20d4) == 0) {
                long double sum = 0.0f;
                if (I32(o, 0x28f8) == 1) {
                    const int32_t sw = *g_bs8u.sword;
                    const float d0 = sw == 0 ? F32(o, 0x28e8) : 999.0f;   /* .rdata 0x52fbec */
                    F32(part(o, 1), 0xe0) = d0;
                    F32(o, 0x2240) = d0;
                    const float d1 = sw == 1 ? F32(o, 0x28ec) : 999.0f;
                    F32(part(o, 2), 0xe0) = d1;
                    F32(o, 0x2274) = d1;
                    const float d2 = sw == 2 ? F32(o, 0x28f0) : 999.0f;
                    F32(part(o, 3), 0xe0) = d2;
                    F32(o, 0x22a8) = d2;
                    for (uint32_t i = 1; i <= 3; i++) {
                        sum = take(part_hp(o, i), part(o, i), sum);
                        g_bs8u_calls.orb_dead(o, i);
                    }
                }
                if (I32(o, 0x28f8) == 4 || I32(o, 0x28f8) == 5) {
                    for (uint32_t i = 11; i <= 32; i++) {
                        sum = take(part_hp(o, i), part(o, i), sum);
                        boss8_part_off(o, i);
                    }
                    for (uint32_t i = 7; i <= 10; i++) {
                        float *hp = part_hp(o, i);
                        void *pt = part(o, i);
                        sum = take(hp, pt, sum);
                        if (1.0f > *hp && I32(o, 0x2aa0 + 4 * i) == 0) {   /* fcomp 41h; jnz */
                            U8(o, 0x2bc8 + i) = 0;
                            U32(pt, 0xa0) &= ~0x80u;
                            gs_play_at(142, &F32(pt, 0xac));
                            I32(o, 0x2aa0 + 4 * i) += 1;
                        }
                    }
                    sum = take(&F32(o, 0x28b8), part(o, 33), sum);
                    g_bs8u_calls.core_dead(o, 33);
                }
                if (I32(o, 0x28f8) == 1 && I32(o, 0x28f4) < 3) g_bs8u_calls.beams(o);
                if (I32(o, 0x28f8) == 4) {
                    g_bs8u_calls.floor(o);
                    if (I32(o, 0x28f8) == 4) g_bs8u_calls.beam(o);
                }
                const float s = (float)sum;                           /* var_20: a float */
                const int32_t st = I32(o, 0x28f8);
                if (st == 1) {
                    if (s > 0.0f) {                                   /* fcom 41h; jnz (NaN: no) */
                        F32(o, 0xd8) = 0.0f;
                        F32(o, 0xd8) = xf32((long double)F32(o, 0x2238) + F32(o, 0xd8));
                        F32(o, 0xd8) = xf32((long double)F32(o, 0xd8) + F32(o, 0x226c));
                        F32(o, 0xd8) = xf32((long double)F32(o, 0xd8) + F32(o, 0x22a0));
                    }
                } else if (st == 2 || st == 3) {
                    F32(o, 0xd8) = 0.0f;
                } else if (st == 4 || st == 5) {
                    F32(o, 0xd8) = F32(o, 0x28b8);
                }
                if (!(s == 0.0f) || !(F32(o, 0xd8) == F32(o, 0x1fbc))) {   /* fucompp 44h; jp / jnp */
                    F32(o, 0x1fbc) = F32(o, 0xd8);
                    hud_set(g_bs8u.hud, I32(o, 0x14), 6, F32(o, 0xd8), F32(o, 0xd4));
                }
            }
        }
    }
    if (!*g_bs8u.follow) return;
    const uint8_t *cx = PTR(o, 0x9e0);
    float c[3] = { xf32((long double)F32(cx, 0x94) + F32(o, 0x50)), xf32((long double)F32(cx, 0x98) + F32(o, 0x54)),
                   xf32((long double)F32(cx, 0x9c) + F32(o, 0x58)) };
    if (!rs_frustum_sphere(c, F32(cx, 0xa0))) return;
    drawrec_cb *r = draw_alloc(6, 0, 36);
    if (!r) return;
    const float *eye = g_view->eye;
    r->h.key0 = (int32_t)(g_rspecial->seq & 0xffffff);
    g_rspecial->seq++;
    c[0] = xf32((long double)eye[0] - F32(o, 0x50));
    c[1] = xf32((long double)eye[1] - F32(o, 0x54));
    c[2] = xf32((long double)eye[2] - F32(o, 0x58));
    r->h.key1 = crt_ftol((((long double)c[1] * c[1] + (long double)c[0] * c[0]) + (long double)c[2] * c[2]) * 10000.0);   /* qword
                                                                                                         * 0x531250 */
    r->fn = g_bs8u.draw_cb;
    r->arg = (uint32_t)(uintptr_t)o;
}
