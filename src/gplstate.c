/* gplstate.c — GoActor's player controller and its callees. See gplstate.h. x87: each retail `fstp dword` forced (xf32),
 * register values kept long double; qword constants are the doubles of floats (hex floats, .rdata VAs noted), dword ones
 * floats. Each compare's NaN branch is noted where it is not the plain C one. */
#include "gplstate.h"
#include "fild.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gactidle.h"
#include "gactnew.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "geax.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gplitem.h"
#include "gscript.h"
#include "gsound.h"
#include "gxxnew.h"
#include "pstats.h"
#include "rhud.h"
#include "rterror.h"
#include "rview.h"
#include "retail_data.h"
#ifndef DE_GAME_YSF   /* Felghana: only aso_get so far (the rest with the player area) */

static int32_t s_in_idx, s_busy_a, s_busy_b, s_full[4], s_env_map, s_env_cur, s_567748, s_held_n, s_gauge_last, s_xx31_n;
static int32_t s_status_t[4];
static uint32_t s_status, s_gauge_once;
static ginput s_in[2];
static gplayer *s_players[3];
static float s_gauge[4], s_run_mag;
static uint8_t s_env_on, s_whole, s_flash;
static const void *s_snd_prop;
/* .rdata 0x531100 by motion id: the port's copy of 0x531200..0x531227 (ids 0x100..0x127, the player's) */
RETAIL_STATIC_PART(0x531100, 0x100, 0x128, const int8_t, s_mot_class, [0x140]) = {
    [0x100] = 1, 1, 1, 3, 5, 5, 4, 2, 1, 1, 1, 5, 5, 4, 2, 1, 1, 1, 5, 5, 4, 2, 3, 3, 1, 1, 1, 4, 2, 3, 0, 5, 5, 5, 5, 5, 5, 1, 1, 1,
};
RETAIL_GLOBAL(0x531124, const uint16_t, pls_combo_mot, [20]) = { 256, 257, 258, 260, 287, 288, 289, 290, 293, 294, 295, 0, 271, 272, 273, 0, 280, 281, 282, 0 };
RETAIL_STATIC_PTRS(0x567a80, const uint16_t *const, s_combo_tab, [4]) = { pls_combo_mot, pls_combo_mot + 8, pls_combo_mot + 12, pls_combo_mot + 16 };
gplstate_refs g_gplstate = { &s_in_idx, s_in, &rcursor_obj, s_players, &s_busy_a, &s_busy_b, &s_status, s_status_t, s_gauge, s_full,
                             &s_run_mag, &s_env_on, &s_env_map, &s_env_cur, &s_567748, &s_whole, &s_flash, &s_held_n, &s_gauge_once,
                             &s_gauge_last, s_mot_class, s_combo_tab, &s_xx31_n, &s_snd_prop, 0 };

const int16_t pls_boost_mot[4] = { 261, 268, 275, 0 };
const uint16_t pls_dash_mot[4] = { 262, 269, 276, 283 };
const uint16_t pls_plunge_mot[4] = { 263, 270, 277, 284 };
const uint8_t pls_combo_n[4] = { 8, 3, 3, 3 };
const uint16_t pls_skin[5] = { 13, 14, 15, 16, 17 };
const uint16_t pls_air_mot[4] = { 259, 278, 279, 285 };
const float pls_floor_dmg[3] = { 4.0f, 6.0f, 8.0f };
const uint16_t pls_mode_mot[4] = { 2, 0, 1, 3 };
RETAIL_GLOBAL(0x53122c, const int32_t, pls_sw_fx, [4]) = { 0x8d, 0x8e, 0x8f, 0x8d };

static void *p_xx_new(void *o) { return xx_new(o); }            /* gxxnew.c (EAX o) */
static void p_env_set(void *dev, const void *p) { eaxl_env(dev, p); }   /* 0x4eee90 (geax.c) */
static void p_mstart(gchan *c, gplayer *a, int32_t k) { mot_start(c, a, k); }   /* EAX unread */
static void p_skin(gplayer *a) { pl_skin(a); }                                  /* EAX unread */
gplstate_calls g_gplstate_calls = {
    fx_spawn, p_skin, pl_status, snd_env_set, pl_talk, pl_attack, pl_attack, item_use, boost_add,
    p_mstart, p_mstart, p_mstart, mot_step, fx_spawn,
    status_add, status_add, dmg_number, dmg_number, fx_spawn, ps_update, pl_revive,
    p_mstart, p_xx_new,
    script_start, script_start,
    p_env_set, aso_get, aso_load,                                /* aso_load: gactnew.c (0x401e90) */
};

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline const pequip_fx *pls_fx(void) { return (const pequip_fx *)&g_ps->equip; }   /* the equip block's first 0x40
                                                                                          * bytes: flags +0x3C (0x579a0c) */
static const float s_zero3[3], s_one3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537390 / 0x537380 */
#define TWO_PI_F 0x1.921fb6p+2                  /* qword 0x52c0a0 (double)(float)2π */
#define PI_F 0x1.921fb6p+1                      /* qword 0x5311f8 */
#define PI8_F 0x1.921fb6p-2                     /* qword 0x52c098 (double)(float)π/8 */

/* FUN_0044e900 / FUN_0044e910: 0x450ad0's and 0x4501a0's sine / cosine wrappers (stdcall: fld the float, fsin / fcos, retn 4;
 * st0 at full precision) — gmath.h's x87_fsin / x87_fcos (0x44dea0 uses 0x44cf40 / 0x44cf50, gactidle.c's twins) */

/* FUN_0044eb50 (thiscall; EAX 0): the attack chain cleared — combo, atk_req, +0x675 */
void pl_combo_clear(gplayer *a)
{
    a->combo = 0;
    a->atk_req = 0;
    a->unk_675 = 0;
}

/* FUN_004a26a0 (thiscall, retn 4): a GoXx made sub 31 (0x5b9024 counts them) following owner (+0x160) */
void xx_follow_set(gxx *x, gplayer *owner)
{
    x->sub = 31;
    ++*g_gplstate.xx31_n;
    *(gplayer **)(void *)x->u.raw = owner;
}

/* FUN_004d5d90 (cdecl; EAX: junk without a device): the sound device's environment (0x4eee90 on 0x5dd718: p's set, scale)
 * when it has a property set */
void snd_env_set(const void *p)
{
    if (*g_gplstate.snd_prop) g_gplstate_calls.env_set(g_gplstate.snd_dev, p);
}

#endif
/* FUN_004020a0 (cdecl) / YSF_004010c0: .aso archive k (0x57bfb8), loaded on first use (0x401e90: "data\ani\%s.aso"; a failed
 * load throws, line 462) */
#ifdef DE_GAME_YSF
#define ASO_LOAD aso_load
#define ASO_GET_LINE 500
#else
#define ASO_LOAD g_gplstate_calls.aso_load
#define ASO_GET_LINE 462
#endif
aso_file *aso_get(int32_t k)
{
    aso_file *f = &g_gload.aso[k];
    if (!f->data) {
        const int32_t r = ASO_LOAD(f, k);
        if (r < 0) {
            char msg[300];
            rt_format(msg, sizeof msg, r, aso_names[k], 0);            /* 0x4c3f70 (the name .data 0x5573c0) */
            rt_throw(ASO_GET_LINE, ".\\gfx\\ani_dat.cpp", msg);
        }
    }
    return f;
}
#ifdef DE_GAME_YSF
#include "gactpl.h"
#include "ysf/damage.h"
#include "ysf/scene.h"
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
void pl_combo_clear(gplayer *a) { a->combo = 0; a->atk_req = 0; a->unk_675 = 0; }
#else

/* FUN_0044eb00 (thiscall): the player's sprite archive by sword (.rdata 0x531152 [sword] — sword −1 reads 0x531150's 13 —
 * or 13 with no_boost) into .aso 12's data +0xC, and the channel's archive while the motion is below 0x100 */
aso_file *pl_skin(gplayer *a)
{
    const int32_t v = g_ps->no_boost ? 13 : pls_skin[g_ps->sword + 1];
    aso_file *f = g_gplstate_calls.aso(12);
    *(int32_t *)(void *)(f->data + 0xc) = v;
    if (a->spr.ani != v && (uint32_t)a->spr.id < 0x100) a->spr.ani = v;   /* jae: unsigned */
    return f;
}

/* FUN_0044eb70 (thiscall, retn 4): a sword pick — the wheel (÷ 120, signed: its sign the step; sw_dir it, sw_wait 15) or
 * ai_req bit 6 (+1) / bit 7 (−1) steps from the worn sword to the next held (count[] not −1; three tries, wrapping 0..2);
 * otherwise (a wheel under 120 too) bit 8 sword 0, bit 9 sword 1, else 2, when held. A sword other than the worn goes to
 * unk_5bc. EAX: the step, or the sword asked for */
int32_t pl_sword_pick(gplayer *a, int32_t wheel)
{
    const int32_t *own = g_ps->count;
    int32_t s = g_ps->sword;                                          /* edi */
    int32_t d;
    if (wheel) {
        d = wheel / 120;
        d = d > 0 ? 1 : d < 0 ? -1 : 0;
        a->sw_dir = d;
        a->sw_wait = 15;
        if (!d) goto direct;
    } else if (a->ai_req & 0x40) {
        d = 1;
        a->sw_dir = 1;
    } else if (a->ai_req & 0x80) {
        d = -1;
        a->sw_dir = -1;
    } else
        goto direct;
    int32_t i;
    for (i = 0; i < 3; i++) {
        s += d;
        if (s < 0) s = 2;                                             /* jns */
        else if ((uint32_t)s >= 3) s = 0;
        if (own[s] != -1) break;
    }
    if (i == 3) return d;
    goto set;
direct:
    d = 2;
    if (a->ai_req & 0x100) d = 0;
    else if (a->ai_req & 0x200) d = 1;
    if (own[d] != -1) s = d;
set:
    if (s != g_ps->sword) a->unk_5bc = s;
    return d;
}

/* FUN_004506b0 (cdecl): the player's statuses (none while busy, none without a player). The equipment's flags (0x579a0c's
 * low byte, re-read after each infliction): 0x44 no poison (its timer 0, and silent), else bit 0 poisons (0x44f620(1)) one
 * not poisoned; 0x60 clears status 8's timer, else bit 1 inflicts it (0x44f620(8)); 0x50 / 0x48 clear status 0x10's / 0x20's.
 * Poison: its timer down, every 120th call max HP / 150 (floored, at least 1) taken while HP stays at least 1 (sound 82,
 * the number in 0xffff00ff); out: off and its aura ended (+0x194 1). Statuses 8 / 0x10 count down then end likewise; 0x20
 * ends at 0 (its timer counted elsewhere). A damage floor (floor_kind: 1 below −0.25, else below 0.5 — ground_y; not while
 * no_hit) every 30th call on the ground burns: 4 / 6 / 8 by difficulty (sound 82, the number in 0xffa000a0; retail's second
 * test, % 10, always passes) and effect 25 on the player. Any damage: the HUD's HP, pstate dirty |= 0x75, the stats update,
 * and below 1 HP unless revived (0x44ef90) motion 5 */
void pl_status(void)
{
    const gplstate_refs *R = &g_gplstate;
    const gplstate_calls *C = &g_gplstate_calls;
    if (*R->busy_a + *R->busy_b) return;
    gplayer *p = R->players[0];
    uint8_t se = 1;                                                   /* bl */
    if (!p) return;
    pstate *ps = g_ps;
    uint8_t f = (uint8_t)pls_fx()->flags;                             /* al */
    if (f & 0x44) {
        R->status_t[0] = 0;
        se = 0;
    } else if ((f & 1) && !(*R->status & 1)) {
        C->st_add1(1);
        f = (uint8_t)pls_fx()->flags;
    }
    if (f & 0x60) R->status_t[1] = 0;
    else if ((f & 2) && !(*R->status & 8)) {
        C->st_add8(8);
        f = (uint8_t)pls_fx()->flags;
    }
    if (f & 0x50) R->status_t[2] = 0;
    if (f & 0x48) R->status_t[3] = 0;
    uint8_t hit = 0;                                                  /* E − 0x41 */
    if (*R->status & 1) {
        const int32_t t = R->status_t[0];
        if (t) {
            R->status_t[0] = t - 1;
            if ((uint32_t)(t - 1) % 120u == 0) {                      /* div: unsigned */
                hit = 1;
                const float v = xf32((long double)ps->stats.max_hp * 0x1.b4e82ap-8);   /* qword 0x5311c0 (double)(float)(1/150) */
                int32_t n = crt_ftol(xf32(floor((double)v)));         /* _floor 0x4fa5a0 (a double), stored as a float */
                if (n < 1) n = 1;
                if ((long double)ps->stats.hp - n >= 1.0L) {          /* fisub; fcomp qword 1.0: test 1 jne (below / NaN: none) */
                    if (se) gs_play_at(0x52, p->pos);
                    hp_add((float)-n);
                    C->st_num1(n, p->pos, (int32_t)0xffff00ffu);
                }
            }
        } else {
            *R->status ^= 1u;
            if (p->aura[0]) {
                ((uint8_t *)p->aura[0])[0x194] = 1;
                p->aura[0] = 0;
            }
        }
    }
    for (int k = 1; k < 3; k++) {                                     /* statuses 8, 0x10 */
        const uint32_t bit = k == 1 ? 8u : 0x10u;
        if (!(*R->status & bit)) continue;
        if (R->status_t[k]) R->status_t[k]--;
        else {
            *R->status ^= bit;
            if (p->aura[k]) {
                ((uint8_t *)p->aura[k])[0x194] = 1;
                p->aura[k] = 0;
            }
        }
    }
    if ((*R->status & 0x20) && !R->status_t[3]) {
        *R->status ^= 0x20u;
        if (p->aura[3]) {
            ((uint8_t *)p->aura[3])[0x194] = 1;
            p->aura[3] = 0;
        }
    }
    const uint16_t fk = p->floor_kind;
    if (fk && !p->no_hit) {
        const float c = fk == 1 ? -0.25f : 0.5f;                      /* 0x5311b8 / 0x52c64c */
        if (c > p->ground_y && p->on_ground && p->floor_t % 30 == 0) {   /* fcomp: test 41h jne (at or below / NaN: none) */
            if (p->floor_t % 10 == 0) {
                const float v = pls_floor_dmg[ps->difficulty];        /* 0x5311ac */
                gs_play_at(0x52, p->pos);
                hit = 1;
                hp_add(-v);
                C->st_num2(crt_ftol(v), p->pos, (int32_t)0xffa000a0u);
            }
            void *fx = C->st_fx(25, p->pos, s_zero3, s_one3, 0, 1, &p->stats, 0.0f, 1.0f, -1, 0, -1);
            if (fx) fx_attach(fx, p->rot, s_zero3, s_zero3, s_one3, 2);
        }
        p->floor_t++;
    }
    if (hit) {
        hp_hud();
        ps->dirty |= 0x75u;
        C->st_stats();
        if (p->stats.hp < 1.0f && !C->st_revive()) chan_motion(&p->spr, 5, 0);   /* fcomp: test 41h jne (NaN: none) */
    }
}

/* FUN_004501a0 (thiscall, retn 4): the player's attack — a new attack id ((++0x56ec80 & 0xFFFFFF) | 0x1000000), element the
 * worn sword, atk_add 0, +0x13C 1. boost: the rumble cue 3, the sword's full flag down, its gauge 0, its boost motion
 * (.rdata 0x53110c, signed). Else a new chain (combo 0): on the ground with the dash armed its dash attack (0x531114; not
 * while already in it — heading the dash's, and unless held: nudge 13, walk_t 60, move_v += 0.1 along heading − the view's
 * yaw); in the air (not under water) rising past −1e-5 the air attack (0x531198), in the airborne motion 3 the plunge
 * (0x53111c; unk_677; sword 1 also a GoXx sub 31 following the player: pool 0x559f78, 0x4a12e0, 0x4a26a0). Otherwise the
 * combo's next hit (the sword's row of .data 0x567a80): unk_67c ← unk_678, the lunge 0.1275 − combo × 0.0001 in 4 calls,
 * a hit past the first run to its mark 1 (0x405d30), combo up (wrapping at 0x53114c's length). A special clears the chain.
 * Retail stores the dash's angle and the combo's count into its own argument's slot (entry ESP + 4) */
void pl_attack(gplayer *a, int32_t boost)
{
    const gplstate_refs *R = &g_gplstate;
    const gplstate_calls *C = &g_gplstate_calls;
    pstate *ps = g_ps;
    gchan *ch = &a->spr;
    a->unk_677 = 0;
    const int32_t s = ps->sword;                                      /* ebp (a sword: the callers need one) */
    const uint32_t seq = ++*g_gai.atk_seq;
    a->atk_id = (seq & 0xffffffu) | 0x1000000u;
    a->element = (uint8_t)ps->sword;
    uint8_t chain = 1;                                                /* bl */
    if ((uint8_t)boost) {
        pad_cue(3);
        R->full[s]--;
        R->gauge[ps->sword] = 0.0f;
        chan_motion(ch, pls_boost_mot[s], 0);
        chain = 0;
    } else {
        const uint32_t n = a->combo;                                  /* ecx */
        int plain = 1;
        if (!n) {
            if (a->on_ground) {
                const int32_t m = pls_dash_mot[s];
                if (a->dash && m != ch->id) {
                    plain = 0;
                    chain = 0;
                    a->heading = a->dash_yaw;
                    chan_motion(ch, m, 0);
                    if (!ps->count[PLS_HELD]) {
                        a->nudge = 13;
                        a->walk_t = 60.0f;                            /* 0x5311a4 */
                        const float t = xf32((long double)a->heading - g_view->yaw);
                        a->move_v[0] = xf32(x87_fcos(t) * 0x1.99999ap-4 + a->move_v[0]);   /* 0x44e910; qword 0x52fde0 */
                        a->move_v[2] = xf32(x87_fsin(t) * 0x1.99999ap-4 + a->move_v[2]);   /* 0x44e900 */
                    }
                }
            } else if (!a->under) {
                if (!(-0x1.4f8b58p-17f >= a->vel[1])) {               /* 0x5311a0: fcomp test 1 jne (below / NaN: the air attack) */
                    plain = 0;
                    chain = 0;
                    chan_motion(ch, pls_air_mot[s], 0);
                } else if (ch->id == 3) {
                    plain = 0;
                    chain = 0;
                    chan_motion(ch, pls_plunge_mot[s], 0);
                    a->unk_677 = 1;
                    if (s == 1) {
                        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);   /* 0x403680 */
                        /* (retail's EH frame frees the slot if the constructor throws: PORT-DEBT ctor-unwind, as the map load's) */
                        gxx *x = o ? C->atk_xx_new(o) : 0;
                        if (x) xx_follow_set(x, a);
                    }
                }
            }
        }
        if (plain) {
            a->unk_67c = a->unk_678;
            a->lunge = xf32(0x1.051eb8p-3 - fild_u32(n) * 0x1.a36e2ep-14);   /* fild (+2^32 if negative): unsigned; qword
                                                                                 * 0x531190 (double)0.0001f, fsubr 0x531188 */
            a->lunge_t = 4;
            chan_motion(ch, R->combo_tab[s][n], 0);
        }
    }
    a->atk_add = 0.0f;
    a->unk_13c = 1.0f;
    if (chain) {
        if (a->combo) C->atk_chain(ch, a, 1);
        a->combo++;
        a->atk_req = 0;
        a->unk_675 = 0;
        if (a->combo >= pls_combo_n[s]) a->combo = 0;                 /* jb: unsigned */
    } else {
        a->combo = 0;
        a->atk_req = 0;
        a->unk_675 = 0;
    }
}
#endif

/* FUN_0044d0c0 (cdecl): the talk candidates' order — ftol(a's squared distance − b's): within 1 they compare equal */
typedef struct pls_cand {
    const void *o;
    float d2;
} pls_cand;
static int pls_cand_cmp(const void *a, const void *b)
{
    return crt_ftol((long double)((const pls_cand *)a)->d2 - ((const pls_cand *)b)->d2);
}

typedef struct pls_mesh {                 /* GoMesh's fields 0x44dea0 reads (GoBase head; gupdate.h gmeshobj) */
    uint8_t unk_000[0x10];
    uint8_t cls;                          /* +0x010 (13) */
    uint8_t state;                        /* +0x011 non-zero: skipped */
    uint8_t unk_012[0x3e];
    float pos[3];                         /* +0x050 */
    uint8_t unk_05c[0x44];
    gcoll coll;                           /* +0x0A0 (r: the reach) */
    uint8_t unk_0cc[0x1b0];
    char talk[0x40];                      /* +0x27C its talk script's name */
    uint8_t collides;                     /* +0x2BC (gmeshobj) */
    uint8_t unk_2bd[0x17];
    int32_t talk_on;                      /* +0x2D4 1: it talks */
} pls_mesh;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(pls_mesh, pos) == 0x50 && __builtin_offsetof(pls_mesh, coll) == 0xa0 &&
               __builtin_offsetof(pls_mesh, talk) == 0x27c && __builtin_offsetof(pls_mesh, collides) == 0x2bc &&
               __builtin_offsetof(pls_mesh, talk_on) == 0x2d4, "pls_mesh");
#endif

/* FUN_0044dea0 / YSF_004335f0 (thiscall; AL): talking — none while busy (0x5a1d38 + 0x5a1d3c), a GoWndText or a GoWndDialog live. The point
 * 0.5 ahead of the player (cos / sin of its yaw, 0x44cf50 / 0x44cf40; y its own); candidates within (radius + 1.5)² of it
 * (squared distance as a float; the bound unrounded) and turned less than 70° from the player's yaw (|0x4e5b90(yaw,
 * atan2(Δz, Δx))|, the differences from the player's position, < .rdata 0x5310d4): the live actors (not dead, flags bit 2,
 * HP at least 1, not the player; with the party flag not kinds 82 / 83) and meshes (collides, +0x2D4 1, height difference
 * + 1 within 0.25). Nearest first (qsort 0x4fbff0, 0x44d0c0), each's script started (0x43e070 quiet: an actor's +0x620 —
 * the class from the virtual slot 0, 0x426bf0 for every class: +0x10 read directly — else +0x27C); the first start that runs
 * (non-null, +0x1FC not negative) stops an actor's move_v and nudge, clears the player's chain (0x44eb50), move_v and nudge:
 * AL 1. A failed start (null or negative) spoils the rest: later candidates still get their scripts started, AL 0 (quirk).
 * Retail's candidate array lives on its stack (alloca 8 × (actors + meshes), __alloca_probe_16). Felghana: no kinds left out; a talk
 * script's id 0 marks the kind as talked to, an achievement's count */
uint8_t pl_talk(gplayer *a)
{
#ifdef DE_GAME_YSF
    const gactpl_refs *R = &g_gactpl;
#define TALK_NPC yscript_start
#define TALK_OBJ yscript_start
#else
    const gplstate_refs *R = &g_gplstate;
    const gplstate_calls *C = &g_gplstate_calls;
#define TALK_NPC C->talk_npc
#define TALK_OBJ C->talk_obj
#endif
    if (*R->busy_a + *R->busy_b || g_gobj.pool[GP_WNDTEXT].n || g_gobj.pool[GP_WNDDIALOG].n) return 0;
    const uint32_t na = g_gobj.pool[GP_ACTOR].n, nm = g_gobj.pool[GP_MESH].n;
    pls_cand list[na + nm + 1];
    const float px = xf32(x87_fcos(a->yaw) * 0.5L + a->pos[0]);     /* qword 0x52dab8 */
    const float py = a->pos[1];
    const float pz = xf32(x87_fsin(a->yaw) * 0.5L + a->pos[2]);
    uint32_t n = 0;
    void *const *live = g_gobj.pool[GP_ACTOR].live;
    for (uint32_t i = 0; i < na; i++) {
        const gplayer *o = live[i];
#ifndef DE_GAME_YSF
        if (g_ps->count[PLS_PARTY] && (o->kind == 82 || o->kind == 83)) continue;
#endif
        if (((const gobj *)o)->state || !(o->coll.flags & 4)) continue;
        if (!(1.0f <= o->stats.hp) || o == a) continue;               /* fcomp: test 41h jp (above / NaN: skipped) */
        const float dx = xf32((long double)o->pos[0] - px);
        const float dy = xf32((long double)o->pos[1] - py);
        const float dz = xf32((long double)o->pos[2] - pz);
        const float d2 = xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz);
        const float r = xf32((long double)o->coll.r + 1.5L);         /* qword 0x52fde8 */
        if (!(d2 <= (long double)r * r)) continue;                    /* fcompp: test 41h jp (above / NaN: skipped) */
        const float ez = xf32((long double)o->pos[2] - a->pos[2]);
        const float ex = xf32((long double)o->pos[0] - a->pos[0]);
        const float an = xf32(crt_atan2(ez, ex));                     /* _CIatan2 0x4fb33a (st1 Δz, st0 Δx) */
        if (!(__builtin_fabsf(ang_delta(a->yaw, an)) < 0x1.38c354p+0f)) continue;   /* 0x5310d4: test 5 jp (below only) */
        list[n].o = o;
        list[n].d2 = d2;
        n++;
    }
    void *const *ml = g_gobj.pool[GP_MESH].live;
    for (uint32_t i = 0; i < nm; i++) {
        const pls_mesh *o = ml[i];
        if (o->state || !o->collides || o->talk_on != 1) continue;
        const float dx = xf32((long double)o->pos[0] - px);
        const float dy = xf32((long double)o->pos[1] - py);
        const float dz = xf32((long double)o->pos[2] - pz);
        const float d2 = xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz);
        const float r = xf32((long double)o->coll.r + 1.5L);
        if (!(d2 <= (long double)r * r)) continue;
        const float ex = xf32((long double)o->pos[0] - a->pos[0]);
        const float ey = xf32((long double)o->pos[1] - a->pos[1]);
        const float ez = xf32((long double)o->pos[2] - a->pos[2]);
        const float h = __builtin_fabsf(xf32((long double)ey - -1.0L));   /* fsub qword 0x52ff68 (−1.0) */
        if (!(h < 0.25f)) continue;                                   /* 0x52d66c: test 5 jp (below only) */
        const float an = xf32(crt_atan2(ez, ex));
        if (!(__builtin_fabsf(ang_delta(a->yaw, an)) < 0x1.38c354p+0f)) continue;
        list[n].o = o;
        list[n].d2 = d2;
        n++;
    }
    if (!n) return 0;
    crt_qsort(list, n, sizeof list[0], pls_cand_cmp);
    uint8_t ok = 1;                                                   /* bl */
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *o = list[i].o;
        const uint8_t *s;
        if (o[0x10] == 1) {
            gplayer *t = (gplayer *)(uintptr_t)o;
            s = TALK_NPC(t->talk, 1, 0, 0, 0);
            if (!s || *(const int32_t *)(const void *)(s + 0x1fc) < 0) {
                ok = 0;
                continue;
            }
            if (!ok) continue;
            t->move_v[0] = 0.0f;
            t->move_v[1] = 0.0f;
            t->move_v[2] = 0.0f;
            t->nudge = 0;
#ifdef DE_GAME_YSF
            if (*(const int32_t *)(const void *)(s + 0x1fc) == 0) {
                g_ydmg.killed[t->kind * 24] = 1;
                g_ydmg_calls.kill_mark();
            }
#endif
        } else {
            s = TALK_OBJ(((const pls_mesh *)o)->talk, 1, 0, 0, 0);
            if (!s || *(const int32_t *)(const void *)(s + 0x1fc) < 0) {
                ok = 0;
                continue;
            }
            if (!ok) continue;
        }
        pl_combo_clear(a);
        a->move_v[0] = 0.0f;
        a->move_v[1] = 0.0f;
        a->move_v[2] = 0.0f;
        a->nudge = 0;
        return 1;
    }
    return 0;
}

#ifndef DE_GAME_YSF
/* the motions that keep the run's full factor in the air (0x451de8) */
static int pls_run_full(int32_t m)
{
    switch (m) {
    case 0x103: case 0x116: case 0x117: case 0x11d: case 0x104: case 0x11f: case 0x120: case 0x121: case 0x122: case 0x105:
    case 0x106: case 0x10d: case 0x114: case 0x11b:
        return 1;
    default:
        return 0;
    }
}

/* FUN_00450ad0: see gplstate.h. Frame: push −1 / handler / fs:0, sub esp 6Ch, ebx ebp esi edi, the cookie (entry ESP −
 * 0x8C, where every call site runs). Locals (entry ESP − 0x8C +): 0x17 atk (dl: may attack), 0x18 jump, 0x19 the motion's
 * steer flag (gchan.unk_b7), 0x1A spd, 0x1B fell / wet, 0x1C a view-relative yaw / accel, 0x20 mode, 0x24 sel / blend /
 * the yaw's target, 0x28 locked (no_boost, or no sword), 0x2C the worn sword's gauge / vx_t, 0x30 vz_t, 0x34 scale / sp,
 * 0x38 a temporary / vscale, 0x44 p, 0x50 vel on entry; ang is retail's argument slot (+0x90), rewritten in place */
void pl_state(gplayer *a, float ang, int32_t wheel, int32_t mouse, int32_t k)
{
    const gplstate_refs *R = &g_gplstate;
    const gplstate_calls *C = &g_gplstate_calls;
    pstate *ps = g_ps;
    gchan *ch = &a->spr;
    const uint8_t kb = (uint8_t)k;
    int32_t locked = ps->no_boost;                                    /* edi */
    int32_t mode = 0, sel = 0;
    if (ps->sword == -1) locked = 1;
    const uint8_t spd = ch->speed != 0.0f;                            /* fcom 0: test 44h jp (unequal / NaN: 1) */
    const uint8_t b4 = ch->unk_b4, b7 = ch->unk_b7;
    uint8_t atk = 1, fell = 0;
    if (!b4) {
        atk = 0;
        a->walk_t = 0.0f;
    }
    uint8_t jump = ch->can_jump;
    if (a->look) {
        atk = 0;
        a->walk_t = 0.0f;
        jump = 0;
    }
    if (locked) atk = 0;

    if (a->kind == 13) {                                              /* the sword switch */
        const int32_t nx = a->unk_5bc;
        if (nx != -1 && (b4 || atk || (a->atk_req && ch->unk_b6))) {
            ps->dirty |= 0x20u;
            ps->sword = nx;
            a->combo = 0;
            a->atk_req = 0;
            a->unk_675 = 0;
            gs_play(10, 0x400);
            if (!locked) {
                const float t = xf32((long double)a->yaw + TWO_PI_F);
                const int32_t i = crt_ftol(((long double)t + PI8_F) * 0x1.45f306p+9) / 512 & 7;   /* qword 0x52c090; cdq ÷ 512 */
                const float d = xf32((long double)i * 45.0);          /* fild; qword 0x531240 */
                const float r = xf32((long double)d * 0x1.1df46ap-6); /* qword 0x52c010 (double)(float)(π/180) */
                const float rot[3] = { 0.0f, xf32(-0x1.921fb6p+0 - (long double)r), 0.0f };   /* fsubr qword 0x52ff08 */
                const float at[3] = { 0.0f, 0.0f, 0.0f };
                void *fx = C->sw_fx(pls_sw_fx[a->unk_5bc], at, rot, s_one3, a->under, 0, 0, 0.0f, 1.0f, 0, 0, -1);
                if (fx) fx_attach(fx, a->rot, s_zero3, rot, s_one3, 2);
            }
            a->charge = 0;
            a->charge_cool = 0.0f;
            a->unk_5bc = -1;
        }
        C->skin(a);
    }

    if (jump && (a->unk_478 == 3 || !a->on_ground)) {
        jump = 0;
        if (a->under)
            jump = a->vy <= 0x1.99999ap-5;                            /* fcomp qword 0x52fea0: test 41h jp (NaN: 0) */
        else if (!a->on_ground && act_near_ground(a))
            jump = fell = 1;
    }

    if (!kb) {                                                        /* the dash */
        const int32_t idx = *R->in_idx;
        const ginput *in = &R->in_slots[idx], *prev = R->in_slots + (1 - idx);   /* 0x5db25c − 0x34 · idx: the other slot */
        a->dash = 0;
        if (R->cursor->mouse == 1) {
            if (a->dash_st == 4) {
                a->dash_t++;
                a->dash = 1;
                if (a->dash_t > 12) a->dash_st = 0;                   /* jbe: unsigned */
            } else {
                a->dash = 0;
                a->dash_t = 0;
            }
            if (in->pressed & 0x800) {
                a->dash = 1;
                a->dash_yaw = R->cursor->angle;
                a->dash_st = 4;
                a->dash_t = 0;
            }
        } else {
            float v = xf32((long double)a->yaw + g_view->yaw);        /* E − 0x70 */
            if (*R->status & 0x10) v = xf32((long double)ang_from_deg(180) + v);
            if (ch->id == 3) {
                a->dash_t = 0;
                a->dash_st = 0;
                a->dash = 0;
            } else if (a->dash_st == 0) {
                a->dash_t = 0;
                if (in->dir && !prev->dir && __builtin_fabsf(ang_delta(v, in->angle)) < 0x1.1f3b3ap+1f) {   /* 0x531228: test 5 jp */
                    a->dash_st++;
                    a->dash_yaw = in->angle;
                }
            } else if (a->dash_st == 1) {
                if (++a->dash_t > 10) {
                    a->dash_t = 0;
                    a->dash_st = 0;
                }
                if (!in->dir) {                                       /* (after a timeout too: phase 1 again) */
                    a->dash_st++;
                    a->dash_t = 0;
                }
            } else if (a->dash_st == 2) {
                const uint32_t t = ++a->dash_t;
                a->dash = 1;
                if (in->dir || t > 10) {
                    a->dash_t = 0;
                    a->dash_st = 0;
                }
            }
        }
    }

    float scale = 1.0f;                                               /* the walk to a point */
    if (a->unk_448 != 0.0f) {                                         /* fcom 0: test 44h jnp (equal skips; NaN: on) */
        scale = a->unk_44c;
        const float dx = xf32((long double)a->walk_to[0] - a->pos[0]);
        const float dz = xf32((long double)a->walk_to[1] - a->pos[2]);
        if (!(a->unk_448 >= (long double)dz * dz + (long double)dx * dx)) {   /* fcomp: test 1 jne (below / NaN: on its way) */
            a->heading = xf32(crt_atan2(dz, dx));                     /* _CIatan2 0x4fb33a (st1 dz, st0 dx); stored twice */
        } else {
            a->heading = a->yaw;
            a->unk_448 = 0.0f;
        }
        a->ai_flags |= 0x20u;
        a->unk_5ac = 1.0f;
        ang = a->heading;
        a->moving = 1;
        if (a->flags16c & 0x20) a->ai_flags &= ~0x20u;
    }
    a->unk_58e = 0;                                                   /* the run */
    if (a->moving) {
        a->unk_58e = *R->run_mag <= a->unk_5ac;                       /* fcompp: test 41h jp (above / NaN: 0) */
        if (a->ai_flags & 0x20) a->unk_58e = 0;
        mode = sel = (a->unk_58e != 0) + 1;
    }
    if (!a->on_ground && !ch->unk_ba) sel = 3;
    if (b7 && (uint8_t)mouse) {
        a->heading = ang;
        if (__builtin_fabsf(ang_delta(xf32((long double)ang - g_view->yaw), a->yaw)) > PI8_F)   /* test 41h jne (NaN: kept) */
            sel = (a->unk_58e != 0) + 1;
    }
    a->mot_class = (uint32_t)ch->id < 0x100 ? 0 : R->mot_class[(uint32_t)ch->id];   /* jae: unsigned; movsx */
    if (kb) {
        if (a->ai_req & 1) chan_motion(ch, 7, 0);
        goto jump_part;
    }

    {
        const int32_t sw0 = ps->sword;                                /* E − 0x60 / ebp: its gauge, its full flag */
        float *const gauge = R->gauge + sw0;
        int32_t *const full = R->full + sw0;
        C->status();
        if (*R->env_on) {
            int32_t e = *R->env_map;
            if (a->under) e = 22;
            else if (*R->busy_a + *R->busy_b && (*R->status & 0x30)) e = 25;
            if (*R->env_cur != e) {
                *R->env_cur = e;
                const struct { int32_t set; float scale; } p = { e, 1.0f };   /* E − 0x54 */
                C->env(&p);
            }
        }
        int32_t wh;                                                   /* edi */
        if (a->sw_wait) {
            wh = 0;
            a->sw_wait--;
        } else
            wh = wheel;
        if (*R->status & 8) a->unk_58e = 0;
        if ((*R->status & 0x10) && a->unk_448 == 0.0f)                /* fcomp: test 44h jp (unequal / NaN: kept) */
            ang = xf32((long double)ang + PI_F);
        if (ps->count[PLS_HELD]) jump = 0;
        if (a->ai_req & 1) {
            const uint8_t t = C->talk(a);
            if (*R->busy_a + *R->busy_b) ang = a->heading;
            if (t) {
                a->walk_t = 0.0f;
                jump = 0;
                atk = 0;
                pl_combo_clear(a);
                goto tick;
            }
        }
        if ((a->ai_req & 4) && !locked && *full == 1) {               /* the boost attack */
            const float z0[3] = { 0.0f, 0.0f, 0.0f }, z1[3] = { 0.0f, 0.0f, 0.0f };   /* E − 0x30 / E − 0x24 */
            act_blend(a, z0, z1, 0.0f, 0);
            C->atk_boost(a, 1);
            a->walk_t = 0.0f;
            jump = 0;
            atk = 0;
            if (b7 && mode) a->heading = ang;
            a->atk_req = 0;
            a->unk_675 = 0;
            goto tick;
        }
        if ((a->ai_req & 0x7c0) | (uint32_t)wh) pl_sword_pick(a, wh);
        if (a->ai_req & 1) {
            if (!locked && g_ps_update.sword_lv[2] >= 4) {            /* sword 2's charge */
                a->charge_idle = 0.0f;
                if (ps->sword == 2 && a->charge_cool == 0.0f && ++a->charge > 10) {   /* fcomp: test 44h jp (unequal / NaN: on) */
                    a->charge = 0;
                    chan_motion(ch, 0x112, 0);
                    a->walk_t = 0.0f;
                    atk = 0;
                    if (b7 && mode) a->heading = ang;
                    a->charge_cool = 60.0f;                           /* 0x5311a4 */
                    a->atk_req = 0;
                    a->unk_675 = 0;
                    goto tick;
                }
            }
            if (atk) {
                a->combo = 0;
                a->unk_675 = 0;
                a->atk_req = 1;
                a->atk_rearm = 0;
            } else if (!a->atk_rearm && ch->unk_b8)
                a->atk_req = 1;
            else if (ch->unk_b9) {
                a->atk_req = 0;
                a->atk_rearm = 1;
                a->unk_675 = 0;
            }
            a->unk_675 = 0;
        }
        if (!(a->ai_flags & 1) && ps->sword == 1) {                   /* sword 1's held hits released */
            const float z0[3] = { 0.0f, 0.0f, 0.0f }, z1[3] = { 0.0f, 0.0f, 0.0f };
            if (ch->id == 0x125) {
                chan_motion(ch, 0x108, 0);
                act_blend(a, z0, z1, 0.0f, 0);
            }
            if (ch->id == 0x126) {
                chan_motion(ch, 0x109, 0);
                act_blend(a, z0, z1, 0.0f, 0);
            }
            if (ch->id == 0x127) {
                chan_motion(ch, 0x10a, 0);
                act_blend(a, z0, z1, 0.0f, 0);
            }
        }
    tick:
        if (!ps->count[PLS_HELD] && a->lunge_t && --a->lunge_t == 0) {   /* the lunge */
            const float t = xf32((long double)a->heading - g_view->yaw);
            a->move_v[0] = xf32(x87_fcos(t) * a->lunge);              /* 0x44e910 */
            a->move_v[2] = xf32(x87_fsin(t) * a->lunge);              /* 0x44e900 */
        }
        if (pls_fx()->flags & 0x400) {                                /* the regeneration */
            if (a->moving || ch->id != 2) a->regen_t = 0;
            else {
                const uint32_t n = ++a->regen_t;
                if (n > 300 && n % 30 == 0 && 1.0f <= ps->stats.hp) { /* fcom: test 41h jp (above / NaN: none) */
                    hp_add(1.0f);
                    hp_hud();
                    ps->dirty |= 4u;
                }
            }
        }
        {
            const int32_t m = ch->id;
            if (m != 4 && m != 11 && m != 9 && a->no_hit) a->no_hit--;
        }
        if (ps->sword == 2) {                                         /* the charge's decay and glow */
            const float v = xf32((long double)a->charge_idle + 1.0L);
            a->charge_idle = v;
            if (v > 12.0f) {                                          /* 0x52faa8: test 41h jne (at or below / NaN: none) */
                const float w = xf32(1.0L + a->charge_t);
                a->charge_t = w;
                if (1.0f <= w) {                                      /* fcompp: test 41h jp (above / NaN: none) */
                    a->charge_t = 0.0f;
                    if (a->charge) a->charge--;
                }
            }
            const uint32_t n = a->charge;
            if (n > 5) {
                const float c = xf32((long double)((((n * 3u) - 15u) << 6) / 5u));   /* unsigned ÷ 5; fild (+2^32 if negative) */
                const float col0[3] = { c, c, 0.0f }, col1[3] = { c, c, 0.0f };   /* E − 0x30 / E − 0x24 */
                act_blend(a, col0, col1, 0x1.0624dep-10f, 0);         /* 0x5311f0 0.001f */
            } else if (ch->id != 0x112) {
                const float z0[3] = { 0.0f, 0.0f, 0.0f }, z1[3] = { 0.0f, 0.0f, 0.0f };
                act_blend(a, z0, z1, 0x1.0624dep-10f, 0);
            }
            if (a->charge_cool != 0.0f) a->charge_cool = xf32((long double)a->charge_cool - 1.0L);   /* test 44h jnp (NaN: on) */
        }
        if (a->atk_req && (atk || ch->unk_b6)) {                      /* a queued attack */
            C->atk(a, 0);
            a->walk_t = 0.0f;
            atk = 0;
            if (mode) {
                a->heading = ang;
                a->yaw = xf32((long double)ang - g_view->yaw);
            }
        }
        if ((a->ai_req & 8) && *g_ps_catastrophe <= 0) {              /* an item */
            const int32_t it = ps->equip.active;
            if (it != -1 && ps->count[it]) {
                uint8_t use = 1;                                      /* bl */
                int buzz = 0;
                if ((uint32_t)(it - 16) <= 4) {                       /* the healing items: not at full HP */
                    if (crt_ftol(ps->stats.max_hp) <= crt_ftol(ps->stats.hp)) {
                        gs_play(2, 0x400);
                        use = 0;
                    }
                    if (ps->count[PLS_PARTY]) {                       /* … unless a companion is hurt */
                        const gplayer *p1 = R->players[1], *p2 = R->players[2];
                        if (p1->stats.max_hp > p1->stats.hp) use = 1; /* fcompp: test 41h jne (at or below / NaN: kept) */
                        if (p2->stats.max_hp > p2->stats.hp) use = 1;
                    }
                }
                const int32_t *st = R->status_t;
                if (it == 21) {                                       /* hurt, or any status */
                    if (!(crt_ftol(ps->stats.max_hp) > crt_ftol(ps->stats.hp)))
                        buzz = !st[0] && !st[1] && !st[2] && !st[3];
                } else if (it == 25)                                  /* poisoned */
                    buzz = !st[0];
                else if (it == 26)                                    /* statuses 8, 0x10, 0x20 */
                    buzz = !st[1] && !st[2] && !st[3];
                else if (it == 27)                                    /* any status */
                    buzz = !st[0] && !st[1] && !st[2] && !st[3];
                if (buzz) gs_play(2, 0x400);
                else if (use) {
                    C->item(it, 0);
                    ps->count[it]--;
                }
            }
            a->walk_t = 0.0f;
            jump = 0;
            atk = 0;
        }
        if ((uint32_t)ps->sword > 2) *R->unk_567748 = 0;              /* the boost gauge (ja: unsigned) */
        else {
            const int32_t lv = g_ps_update.sword_lv[ps->sword];
            if (lv >= 11) C->boost(6.0f, 0);                          /* 0x53116c */
            else if (lv >= 8) C->boost(1.0f, 0);
            if (!(*R->gauge_once & 1)) {
                *R->gauge_once |= 1u;
                *R->gauge_last = crt_ftol(*gauge);
            }
            if ((long double)*gauge != (long double)*R->gauge_last) { /* fild; fucompp: test 44h jnp (equal: none; NaN: on) */
                *R->gauge_last = crt_ftol(*gauge);
                hud_gauge_set();
            }
        }
    }

jump_part:
    if (jump && (a->ai_req & 2)) {                                    /* the jump */
        if (!fell) {
            a->jump_wait = (uint32_t)mot_frames(ch, 3, 0, 0) + 1u;
            a->unk_480 = 0;
        } else {
            a->jump_wait = 0;
            a->unk_480 = 1;
        }
        a->walk_t = 0.0f;
        atk = 0;
        sel = 3;
        if (a->under) a->unk_478 = -1;                                /* retail's store, overwritten at once */
        a->unk_478 = 3;
        chan_motion(ch, 3, 0);
        const int32_t m = ch->id;
        if (m == 0x106 || m == 0x10d || m == 0x114 || m == 0x11b) ch->unk_f8 = 1;
    }
    const int32_t m0 = pls_mode_mot[sel];
    ch->unk_7c = m0;
    ch->unk_80 = pls_mode_mot[mode];
    if (spd && a->unk_478 != sel) a->unk_478 = sel;
    if ((uint32_t)ch->id <= 2 && m0 != ch->id) chan_motion(ch, m0, 0);   /* ja: unsigned */
    if (a->jump_wait && --a->jump_wait == 0) {                        /* the take-off */
        a->vy = a->jump_v;
        if (!kb && (*R->status & 8)) a->vy = xf32((long double)a->jump_v * 0x1.555554p-1);   /* qword 0x5311e0 (double)(2/3f) */
        a->vy_prev = a->vy;
        a->pos[1] = xf32((long double)a->pos[1] + a->vy);
        a->unk_480 = 1;
        if (!a->wading && !a->under) a->unk_494 |= 1u;
    }
    if (ch->id == 3 && a->unk_480 <= 3) {                             /* ja (unsigned); table 0x45253c */
        switch (a->unk_480) {
        case 1:
            C->jump_rise(ch, a, 1);
            ch->unk_a4 = 2;
            if (0x1.47ae14p-7f < a->vy) break;                        /* 0x52fe50: fcomp test 5 jnp (NaN: falls) */
            a->unk_480 = 2;
            C->jump_fall(ch, a, 2);
            /* fall through */
        case 2:
            ch->unk_a4 = 3;
            if (a->on_ground) {
                a->unk_480 = 3;
                C->jump_land(ch, a, 3);
                ch->unk_a4 = -1;
            }
            break;
        default:                                                      /* 0, 3 */
            ch->unk_a4 = -1;
            break;
        }
    }
    C->mot(ch, a);

    const float ovx = a->vel[0], ovz = a->vel[2];                     /* the velocity (E − 0x3C, E − 0x34) */
    a->vel[0] = 0.0f;
    a->vel[2] = 0.0f;
    float vscale = 1.0f;
    float accel = 0x1.147ae2p-3f;                                     /* 0x5310c8 0.135f */
    if (a->nudge) {
        vscale = 0.75f;                                               /* 0x52dd54 */
        accel = 0x1.147ae2p-4f;                                       /* 0x5310c4 0.0675f */
    }
    const uint8_t gnd = a->on_ground;                                 /* al */
    if (!gnd) accel = xf32(x87_rt(accel) * 0x1.333334p-2);       /* fmul qword 0x5311d8 (double)0.3f */
    float blend = 1.0f;
    uint8_t wet = 0;
    float vx_t = 0.0f, vz_t = 0.0f;
    if (*R->flash) a->ground_kind = 10;
    int walk = 1;
    if (a->ground_kind == 10) {
        blend = 0x1.666666p-2f;                                       /* 0x52c658 0.35f */
        wet = 1;
    } else if (gnd && !spd)
        walk = 0;
    if (walk) {
        if (mode) {
            const float t = xf32((long double)ang - g_view->yaw);     /* E − 0x5C */
            const float sp = xf32((long double)a->speed * scale * ch->speed);   /* E − 0x58 */
            a->push_k = sp;                                           /* (the player's: the walk's speed) */
            if (a->unk_58e) {
                if (atk || locked || gnd || pls_run_full(ch->id))
                    a->push_k = xf32((long double)sp * a->knock_k);
                else
                    a->push_k = xf32((long double)sp * ((long double)a->knock_k * 0x1.333334p-1));   /* qword 0x5311d0 (double)0.6f */
            }
            vx_t = xf32(x87_fcos(t) * a->push_k);                     /* 0x44e910 */
            vz_t = xf32(x87_fsin(t) * a->push_k);                     /* 0x44e900 */
            if (!a->on_ground) blend = 0x1.eb851ep-4f;                /* 0x5310c0 0.12f */
            a->walk_t = xf32((long double)a->walk_t + 1.0L);          /* qword 0x52c080 */
        } else {
            a->walk_t = 0.0f;
            if (!gnd) blend = 0x1.99999ap-5f;                         /* 0x5307f4 0.05f: retail skips the compare below */
        }
        if (blend == 1.0f) {                                          /* fucom: test 44h jp (unequal / NaN: eased) */
            a->move_x = vx_t;
            a->move_z = vz_t;
        } else {
            const float nb = xf32(1.0L - x87_rt(blend));
            const float x = xf32((long double)vx_t * blend + (long double)nb * a->move_x);
            a->move_x = x;
            const float z = xf32((long double)blend * vz_t + (long double)nb * a->move_z);
            a->move_z = z;
            /* 0x5310bc 0.005f: fcom test 41h jne each (NaN: kept) */
            if (0x1.47ae14p-8f > __builtin_fabsf(x) && 0x1.47ae14p-8f > __builtin_fabsf(z)) {
                a->move_x = 0.0f;
                a->move_z = 0.0f;
            }
        }
        a->vel[0] = xf32((long double)vscale * a->move_x);
        a->vel[2] = xf32((long double)vscale * a->move_z);
        if (ps->count[PLS_HELD]) {                                    /* held: no walk; effect 210 every 15th whole sub-step */
            a->vel[0] = 0.0f;
            a->vel[2] = 0.0f;
            if (*R->whole) {
                if (*R->held_n % 15 == 0) {                           /* signed */
                    void *fx = C->held_fx(210, a->pos, s_zero3, s_one3, 0, 1, &a->stats, 0.0f, 1.0f, -1, 0, -1);
                    if (fx) fx_attach(fx, a->rot, s_zero3, s_zero3, s_one3, 2);
                }
                ++*R->held_n;
            }
        }
    }

    float p[3];                                                       /* move_v + push_v, capped */
    uint8_t stop = 0;                                                 /* bl */
    p[0] = xf32((long double)a->move_v[0] + a->push_v[0]);
    p[1] = xf32((long double)a->move_v[1] + a->push_v[1]);
    p[2] = xf32((long double)a->move_v[2] + a->push_v[2]);
    const float l = xf32(((long double)p[0] * p[0] + (long double)p[1] * p[1]) + (long double)p[2] * p[2]);
    if (l > 0x1.096bbap-3f) {                                         /* 0x5310b8 0.1296f: test 41h jne (NaN: kept) */
        const float kk = xf32((long double)inv_sqrt(l) * 0x1.70a3d8p-2);   /* 0x4e2e10; qword 0x5310b0 (double)0.36f */
        p[0] = xf32((long double)p[0] * kk);
        p[1] = xf32((long double)p[1] * kk);
        p[2] = xf32((long double)kk * p[2]);
    }
    if (!a->nudge && l < 0x1.d7dbf4p-13) stop = 1;                    /* qword 0x5310a8: test 5 jp (below only) */
    if (a->on_ground && l >= 0x1.8c7e28p-7f) a->unk_494 |= 1u;        /* 0x5310a0 0.0121f: test 1 jne (below / NaN: not) */
    const long double ac = accel;
    if (!a->on_ground) {
        const float f = !a->hurt_t ? xf32(1.0L - ac) : xf32((1.0L - ac) * 0x1.e66666p-1);   /* qword 0x531098 (double)0.95f */
        a->move_v[0] = xf32((long double)a->move_v[0] * f);
        a->move_v[1] = xf32((long double)f * a->move_v[1]);
        a->move_v[2] = xf32((long double)f * a->move_v[2]);
        const float g = xf32((1.0L - ac * 5.0L) * 0x1.b33334p-1);    /* qword 0x52ebe8, 0x5311c8 (double)0.85f */
        a->push_v[0] = xf32((long double)a->push_v[0] * g);
        a->push_v[1] = xf32((long double)g * a->push_v[1]);
        a->push_v[2] = xf32((long double)g * a->push_v[2]);
    } else {
        const float f = xf32(1.0L - ac);
        a->move_v[0] = xf32((long double)a->move_v[0] * f);
        a->move_v[1] = xf32((long double)a->move_v[1] * f);
        a->move_v[2] = xf32((long double)f * a->move_v[2]);
        const float g = xf32(1.0L - ac * 5.0L);
        a->push_v[0] = xf32((long double)g * a->push_v[0]);
        a->push_v[1] = xf32((long double)g * a->push_v[1]);
        a->push_v[2] = xf32((long double)g * a->push_v[2]);
    }
    if (!(a->flags16c & 0x40)) {
        a->vel[0] = xf32((long double)p[0] + a->vel[0]);
        a->vel[1] = xf32((long double)p[1] + a->vel[1]);
        a->vel[2] = xf32((long double)p[2] + a->vel[2]);
    }
    if (a->hurt_t) a->hurt_t--;
    if (wet) {                                                        /* the velocity eased from its entry value (qword
                                                                       * 0x52fd50 (double)0.025f, 0x531090 (double)0.975f) */
        const float x = xf32((long double)a->vel[0] * 0x1.99999ap-6 + (long double)ovx * 0x1.f33334p-1);
        a->move_x = x;
        const float z = xf32((long double)a->vel[2] * 0x1.99999ap-6 + (long double)ovz * 0x1.f33334p-1);
        a->move_z = z;
        a->vel[2] = z;
        a->vel[0] = x;
    }
    if (stop) {
        memcpy(a->move_v, s_zero3, 12);                               /* fld; fstp; mov: .rdata 0x537390's dwords */
        memcpy(a->push_v, s_zero3, 12);
    }
    if (b7 && mode) a->heading = ang;

    float tgt = a->heading;                                           /* the yaw's target (E − 0x68) */
    const uint8_t look = a->look;
    if (look == 0) {
        if (a == R->players[0]) tgt = xf32((long double)tgt - g_view->yaw);
    } else if (look == 3) {
        tgt = a->look_yaw;
    } else {
        const gobj *o = a->look_obj;
        if (o) {
            a->look_at[0] = o->pos[0];
            a->look_at[1] = o->pos[2];
        }
        const float dz = xf32((long double)a->look_at[1] - a->pos[2]);
        const float dx = xf32((long double)a->look_at[0] - a->pos[0]);
        tgt = xf32(crt_atan2(dz, dx));                                /* _CIatan2 0x4fb33a (st1 dz, st0 dx) */
    }
    if (tgt != a->yaw)                                                /* fucomp: test 44h jnp (equal keeps; NaN: turns) */
        a->yaw = ang_toward(a->unk_58e ? 0x1.666666p-2f : 0x1.70a3d8p-3f, a->yaw, tgt, 1);   /* 0x52c658 0.35f / 0x531088 0.18f:
                                                                       * fixed rates (the idle's are × turn_rate) */
    act_rot_y(a, a->yaw);
}
#endif
