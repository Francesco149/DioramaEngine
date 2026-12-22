/* gboss5.h — GoBoss5 (Lanaluna, the giant toad of the Romun Fleet's hold — leg-12; boss5.ymo the body, boss5_l.ymo its
 * mirror pose): its virtual update 0x480af0 (slot 2), its AI 0x47f040 with the attack pick 0x47efa0, the summons 0x47e960,
 * the shell's burst 0x47d960, the spit glob's set-up 0x4a2460 (GoXx sub 27), the fsin / fcos thunks 0x47d920 / 0x47d930, its
 * set-up 0x47dd80 (the script layer 0x4967a0 runs it right after the constructor 0x47e8a0), its draw 0x47e2e0, the destructor
 * 0x47db00 and the deleting one 0x47e7d0 (vtable slot 1), the members' constructor 0x47e7f0 / destructor 0x47dab0, the
 * device's reset hook 0x47da60 (the lost one, 0x47d940, is gdevice.c's) and the script's command entry 0x495ab0.
 *
 * The fight (the AI's phase +0x354, its whole sub-steps +0x358): 0 idle (motion 0) — at the motion's end, the swell (+0x33C)
 * under 0.4: 3 in 4 a turn toward the player (phase 4, |Δyaw| < 10°) or a walk (6), else the pick (0x47efa0: 1 the leap,
 * 7 the slam — 50 / 60 % (Normal and up) the slam, never three of a kind in a row); 1 the crouch (motion 3; sounds 151 at
 * 55, 155 at 160, then swelling) → 9 → 10 the leap: 2 airborne (motion 10, spinning, the volumes attacking): the jump onto
 * the deck (z −35.85 → up 0.2, the fall to y 5.5), then bouncing about the hold (x 20.525..37.975, z −38..−25.425; the wall
 * probe "kagoatari" masked; each landing sound 156, after the first steered 7° toward the player) for 600, then 3 the landing
 * (motion 11, sounds 152 / 149, deflating) → 0; 4 / 5 the spit (motions 2 / 7: at 59 pad cue 1 and sound 150, at 69 effect
 * 70 at f_0032 and, on Normal and up, 5 / 7 globs (sub 27) from f_0031); 6 / 8 the walk toward the player (keeps 5..9 away)
 * or a random point (23..35, −27..−35) — motions 4 → 5 → 6; 7 the slam (motion 3 then 1: sounds 151 / 155, at 390 sound
 * 153, 409 / 416 blood and on Normal and up the summons, every other whole sub-step from 389 to 433 a glob). The shell
 * (+0x348: 0 none, 1 growing, 2 up, 3 fading): every 1140 whole sub-steps unhit its HP (13 / 19 / 25 by difficulty) and
 * effect 40 (0x47d960); hits take sum / 4 + 1 off it; out: effect 40 again. The damage: the nine spots (GoXx sub 16 boss 4:
 * spot 0 the weak one, the others quiet / 999 DEF) take the hits — the from-behind rule (spot 0 only from behind, the others
 * at most 1) is ghit.c's (FUN_0046d370) — their damage off the HP while HP ≥ 1, the flash 1.65, blood. Dying (the AI): motion
 * 12, at 50 the shake, its end: the fight off; the update: under 1 HP once sound 101 and the award, the player untouchable 480.
 *
 * Retail globals behind pointers (bs5_refs; ported ones through their own headers: g_crandom, g_ps, g_view, g_rspecial,
 * g_scene, g_rmatfx, g_rd, g_imgtex, g_pacer_cfg, g_identity, g_dp3bump, g_gobj, g_fxnew, g_gxxnew); every ported callee whose port has retail
 * call gates of its own (fx_spawn, xx_blood, actor_init, enemy_stats, rc_release, boss_script_cmd) and every unported one —
 * through bs5_calls, one pointer per retail call site (depth = tools/ida/spdelta.py's ESP depth at the call: entry ESP − ESP
 * at the call). The update, the draw (16) and the set-up (8) align their frames: their depths are below the aligned base. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "gactnew.h"
#include "gmisc.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rmesh.h"

struct rhud;

typedef struct bs5_boss {                   /* GoBoss5 (its pool GP_BOSS5; 0x3F0 bytes: gscr_obj.c) */
    uint8_t unk_000[0x14];
    int32_t hud_id;                       /* +0x014 the HUD's owner (hud_set) */
    uint8_t unk_018[8];
    union {
        D3DMATRIX xform;                  /* +0x020 its frame (the pose's world; the shell effect's parent) */
        struct {
            uint8_t unk_020[0x30];
            float pos[3];                 /* +0x050 */
        };
    };
    D3DMATRIX local;                      /* +0x060 its yaw (D3DXMatrixRotationY): the pose's local (not while leaping) */
    gcoll coll;                           /* +0x0A0 its first volume (0x88, mask 3), chained to vols */
    uint32_t ncontact;                    /* +0x0CC 10 */
    gcontact *contacts;                   /* +0x0D0 → +0x2C4 */
    pstats stats;                         /* +0x0D4 max_hp / hp / str …: 0x446af0(4) */
    uint8_t unk_108[0x2c];
    float atk_add;                        /* +0x134 GoBase's (ghit.h ghit_src): back to the spots at the landing */
    float f_138;                          /* +0x138 (the same) */
    uint8_t unk_13c[0x24];
    D3DMATRIX spin;                       /* +0x160 the leap's tumble (yaw at the take-off × the spin each sub-step), its
                                           * quaternion the f_0002 nodes' extra rotation; the draw's light transform */
    rmesh_ctx *ctx[2];                    /* +0x1A0 boss5.ymo, boss5_l.ymo (0x4e7f80) */
    uint8_t unk_1a8[8];
    ranim_ctl ctl;                        /* +0x1B0 (0x4e8b10(ctx[0], 13)): t +0x220, flags +0x240 */
    float alpha;                          /* +0x250 1 at the set-up; toward queue.alpha */
    float yaw;                            /* +0x254 (ghit.c's from-behind test) */
    float flash;                          /* +0x258 1.65 at a hit, down 0.075 × dt to 0; the draw's glow */
    float hud_hp;                         /* +0x25C the HP the HUD last got */
    int32_t act;                          /* +0x260 the motion: 0 idle, 1 / 3 / 9 / 11 the crouch / slam / take-off / landing,
                                           * 2 / 7 the spits, 4 5 6 the walk, 10 airborne, 12 dying */
    uint32_t atk_id;                      /* +0x264 an attack's id ((++0x5a12fc & 0xFFFFFF) | 0x06000000) */
    wg_bqueue queue;                      /* +0x268 the script's queue (0x48d520 through 0x495ab0; on: the AI stops); the AI
                                           * drives its motion fields too: vel (+0x290), r (+0x29C), yaw (+0x2A0) / f_3c the
                                           * turn's rate, f_40 (+0x2A8) the swell the script sets */
    rmorph morph;                         /* +0x2B0 the draw's morph (streams 1 / 2, t +0x2B8 eased toward swell_to) */
    uint32_t nvol;                        /* +0x2BC ctx[0]'s points: its volumes */
    gcoll *vols;                          /* +0x2C0 new[] nvol − 1 more, chained after coll (vols[4]: the mouth) */
    gcontact contact[10];                 /* +0x2C4 */
    gxx *spots[9];                        /* +0x314 sub-16 GoXx (boss 4): 0 the weak spot, 1..8 the body (glocus.c aims at
                                           * them) */
    uint8_t dead;                         /* +0x338 the kill handled (or beaten before: 0x579e9c) */
    uint8_t blood_n;                      /* +0x339 whole sub-steps until a hit's blood is sure (6) */
    uint8_t unk_33a[2];
    float swell_to;                       /* +0x33C 0..1: up while hit / crouching, down landing; 0.4 the pick's line */
    float shell_clock;                    /* +0x340 the shell's age (+dt) */
    float shell_t;                        /* +0x344 its draw's weight (0.02 × dt a sub-step) */
    int32_t shell_st;                     /* +0x348 0 none, 1 growing, 2 up, 3 fading */
    int32_t shell_n;                      /* +0x34C whole sub-steps without one (1140: it comes) */
    float shell_hp;                       /* +0x350 .rdata 0x5327c0[difficulty]; − (sum × 0.25 + 1) a hit */
    int32_t phase;                        /* +0x354 the AI's phase (0..8, above) */
    int32_t t;                            /* +0x358 whole sub-steps in the phase */
    int32_t hops;                         /* +0x35C the leap's landings */
    float spin_w;                         /* +0x360 the f_0002 nodes' extra rotation's weight (1 airborne, then − 0.04) */
    float head_to, head;                  /* +0x364 / +0x368 the head's (f_0012 …) yaw, turned 0.1 × dt toward head_to */
    int32_t sub;                          /* +0x36C the walk's outcome (1 time out, 2 facing, 3 out of the box) */
    int32_t jump;                         /* +0x370 the leap: 0 to the deck, 1 rising, −1 bouncing (the draw lights it) */
    int32_t croak_t;                      /* +0x374 sound 149's wait (32) */
    float vy;                             /* +0x378 the fall's speed (above y 5.5) */
    float dest[2];                        /* +0x37C the walk's point (phase 8: x, z) */
    float spin_v[2];                      /* +0x384 the tumble's rates (roll, pitch): the velocity's x, z */
    uint32_t cue_t;                       /* +0x38C the leap's pad cues (every 30th) */
    int32_t die_t;                        /* +0x390 the AI's calls dying */
    uint32_t run[2];                      /* +0x394 / +0x398 the leaps / slams picked in a row */
    int32_t last;                         /* +0x39C the last summons' kind (0..2; −1 at the set-up) */
    gxx_mirror mirror;                    /* +0x3A0 its render target (0x4b9e00: 512 × 512); its first 64 bytes the pass's
                                           * projection, tex +0x3E0 */
} bs5_boss;

#if UINTPTR_MAX == 0xffffffffu && !defined(DE_GAME_YSF)   /* Felghana's records: the boss areas */
_Static_assert(__builtin_offsetof(bs5_boss, hud_id) == 0x14 && __builtin_offsetof(bs5_boss, xform) == 0x20 &&
               __builtin_offsetof(bs5_boss, pos) == 0x50 && __builtin_offsetof(bs5_boss, local) == 0x60 &&
               __builtin_offsetof(bs5_boss, coll) == 0xa0 && __builtin_offsetof(bs5_boss, ncontact) == 0xcc &&
               __builtin_offsetof(bs5_boss, stats) == 0xd4 && __builtin_offsetof(bs5_boss, atk_add) == 0x134, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, f_138) == 0x138 && __builtin_offsetof(bs5_boss, spin) == 0x160 &&
               __builtin_offsetof(bs5_boss, ctx) == 0x1a0 && __builtin_offsetof(bs5_boss, ctl) == 0x1b0 &&
               __builtin_offsetof(bs5_boss, ctl.t) == 0x220 && __builtin_offsetof(bs5_boss, ctl.blend) == 0x230 &&
               __builtin_offsetof(bs5_boss, ctl.flags) == 0x240 && __builtin_offsetof(bs5_boss, alpha) == 0x250, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, yaw) == 0x254 && __builtin_offsetof(bs5_boss, flash) == 0x258 &&
               __builtin_offsetof(bs5_boss, hud_hp) == 0x25c && __builtin_offsetof(bs5_boss, act) == 0x260 &&
               __builtin_offsetof(bs5_boss, atk_id) == 0x264 && __builtin_offsetof(bs5_boss, queue) == 0x268 &&
               __builtin_offsetof(bs5_boss, queue.vel) == 0x290 && __builtin_offsetof(bs5_boss, queue.r) == 0x29c, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, queue.yaw) == 0x2a0 && __builtin_offsetof(bs5_boss, queue.f_40) == 0x2a8 &&
               __builtin_offsetof(bs5_boss, morph) == 0x2b0 && __builtin_offsetof(bs5_boss, morph.t) == 0x2b8 &&
               __builtin_offsetof(bs5_boss, nvol) == 0x2bc && __builtin_offsetof(bs5_boss, vols) == 0x2c0 &&
               __builtin_offsetof(bs5_boss, contact) == 0x2c4 && __builtin_offsetof(bs5_boss, spots) == 0x314, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, dead) == 0x338 && __builtin_offsetof(bs5_boss, blood_n) == 0x339 &&
               __builtin_offsetof(bs5_boss, swell_to) == 0x33c && __builtin_offsetof(bs5_boss, shell_clock) == 0x340 &&
               __builtin_offsetof(bs5_boss, shell_t) == 0x344 && __builtin_offsetof(bs5_boss, shell_st) == 0x348 &&
               __builtin_offsetof(bs5_boss, shell_n) == 0x34c && __builtin_offsetof(bs5_boss, shell_hp) == 0x350, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, phase) == 0x354 && __builtin_offsetof(bs5_boss, t) == 0x358 &&
               __builtin_offsetof(bs5_boss, hops) == 0x35c && __builtin_offsetof(bs5_boss, spin_w) == 0x360 &&
               __builtin_offsetof(bs5_boss, head_to) == 0x364 && __builtin_offsetof(bs5_boss, head) == 0x368 &&
               __builtin_offsetof(bs5_boss, sub) == 0x36c && __builtin_offsetof(bs5_boss, jump) == 0x370, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, croak_t) == 0x374 && __builtin_offsetof(bs5_boss, vy) == 0x378 &&
               __builtin_offsetof(bs5_boss, dest) == 0x37c && __builtin_offsetof(bs5_boss, spin_v) == 0x384 &&
               __builtin_offsetof(bs5_boss, cue_t) == 0x38c && __builtin_offsetof(bs5_boss, die_t) == 0x390 &&
               __builtin_offsetof(bs5_boss, run) == 0x394 && __builtin_offsetof(bs5_boss, last) == 0x39c, "bs5_boss");
_Static_assert(__builtin_offsetof(bs5_boss, mirror) == 0x3a0 && __builtin_offsetof(bs5_boss, mirror.tex) == 0x3e0, "bs5_boss");
#endif

typedef struct bs5_refs {                   /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    struct rhud *hud;                     /* 0x567788 the boss's HUD object (rhud.h; hud_set) */
    int32_t *ta_run;                      /* 0x579cf4 the time attack's clock runs (0 dying) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (1 each living AI call; 0 at the end) */
    int32_t *done;                        /* 0x579e9c Lanaluna beaten (1 at the end, the player alive; the set-up: dead) */
    float *shake_amp;                     /* 0x579960 [3] gvisit.shake_amp */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake */
    uint8_t *shell_on;                    /* 0x5799b8 the shell is on (gupdate.h b5799b8) */
    float *carry;                         /* 0x57a120 [2] (genemy_c.h carry_a / carry_b: 0 at the end) */
    float *light;                         /* 0x57a1a4 [4] set to (0.27450982 × 3, 1) with DP3Bump (the set-up) */
    uint32_t *seq;                        /* 0x5a12fc GoBoss5's id sequence (the constructor's; the attacks' ids) */
    int32_t *globs;                       /* 0x5b9014 the sub-27 set-ups so far (0x4a2460) */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the set-up: mirror.tex) */
    const int32_t *load_code;             /* 0x5e64cc the status a failed model load reports (rterror.h rt_format) */
    const float *up;                      /* .data 0x569a88 (0, 1, 0) */
    const uint8_t *head_acts;             /* .data 0x567fd0 [13] 1: the motion turns the head toward the player */
    const gobj_vt *vt;                    /* .rdata 0x532604 GoBoss5's vtable (0x426bf0, 0x47e7d0, 0x480af0) */
    const uint16_t *sounds;               /* .rdata 0x532610 [9] (150, 151, 155, 156, 152, 149, 153, 101, 154): preloaded */
    const char *const *models;            /* .rdata 0x53263c [2] "data\enemy\boss5\boss5.ymo", "…\boss5_l.ymo" */
    const float *spot_k;                  /* .rdata 0x532570 [9][4] (0.5, 0.75, 0, 0): a spot's stats +0x18..+0x24 */
    const int32_t *item_kinds;            /* .rdata 0x5326a8 [25] (125..129, 50..54, 0..14): the drops' kinds, shuffled */
    const char *const *fade_nodes;        /* .rdata 0x53271c [2] "f_0012", "f_0022": their extra rotations fade dying */
    const float *shell_hp0;               /* .rdata 0x5327c0 [3] (13, 19, 25) by difficulty */
    const uint8_t *croak_acts;            /* .rdata 0x5327dc [13] sound 149 by motion: 1 every 32, 2 while t < 45 */
    const int8_t *vol_of;                 /* .rdata 0x5327f8 [67] the spots' further volumes, in turn (0: coll, k: vols[k−1]) */
    const int8_t *spot_ord;               /* .rdata 0x53283c [9] (0..8) */
    const int8_t *spot_vol;               /* .rdata 0x532848 [9] a spot's first volume (0: coll, k: vols[k−1]) */
    const char *const *head_nodes;        /* .rdata 0x532854 [2] "f_0022", "f_0023": the head's yaw × −0.65 / −0.75 */
    void (*draw_cb)(drawrec *r, uint32_t arg);   /* the type-0 record's callback: retail 0x47e2e0 (boss5_draw) */
} bs5_refs;
extern bs5_refs g_bs5;

typedef void *bs5_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                        const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12; EAX the GoEffect or 0) */
typedef uint8_t bs5_blood_fn(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                             int32_t keep, int32_t white);   /* 0x4aaa60 (gxxnew.c xx_blood; cdecl, 10; AL) */
typedef struct bs5_calls {                  /* one per retail call site */
    /* the update 0x480af0 (frame: push ebp; and esp, ~0Fh; sub esp, 74h; 3 pushes — depths below the aligned base) */
    bs5_blood_fn *blood_hit;                /* 0x48166d → 0x4aaa60 (a hit: 1 blood at the volume; depth 0xa8) */
    void (*shell_out)(const void *parent);  /* 0x48196a → 0x47d960 (the shell broken: boss5_shell_burst, ported — its gate
                                           * needs its entry; depth 0x84) */
    /* the AI 0x47f040 (frame: SEH, sub esp, 110h, 4 pushes, the cookie) */
    void (*shell_in)(const void *parent);   /* 0x47f0e8 → 0x47d960 (the shell comes: boss5_shell_burst; depth 0x134) */
    bs5_fx_fn *fx_spit;                     /* 0x47f346 → 0x429a20 (the spit: 70 at f_0032; depth 0x160) */
    bs5_blood_fn *blood_slam[2];            /* 0x480729 0x48078b → 0x4aaa60 (the slam at 409 / 416; depth 0x158) */
    /* the shell's burst 0x47d960 (frame: sub esp, 48h) */
    bs5_fx_fn *fx_shell;                    /* 0x47d9d8 → 0x429a20 (40; depth 0x78) */
    /* the glob's set-up 0x4a2460 (frame: sub esp, 24h; 2 pushes) */
    bs5_fx_fn *fx_glob;                     /* 0x4a255e → 0x429a20 (71; depth 0x5c) */
    /* the summons 0x47e960 (frame: push ebp; SEH; sub esp, 78h; the cookie; 3 pushes; the cookie) */
    gact_init_fn *sum_init;                 /* 0x47eb51 → 0x449d20 (gactnew.c actor_init; thiscall, 5; depth 0xac) */
    gact_stats_fn *sum_stats;               /* 0x47eba9 → 0x42f5e0 (genemy_c.c enemy_stats; depth 0xa4) */
    /* the set-up 0x47dd80 (frame: push ebp; and esp, ~7; SEH; sub esp, 568h; /GS; 3 pushes; /GS — depths below the aligned
     * base ((entry − 4) & ~7)) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x47de83 → 0x4e8b10 (thiscall on +0x1B0, retn 8:
                                           * (ctx[0], 13); depth 0x58c) */
    int32_t (*target)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x47e205 → 0x4b9e00
                                           * (thiscall on +0x3A0, retn 18h: (512, 512, 16, 16, 0.01, 128); HRESULT; depth
                                           * 0x59c) */
    /* the device's reset hook 0x47da60 (esi: 0x14) */
    int32_t (*target2)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x47da97 → 0x4b9e00
                                           * (depth 0x1c) */
    /* the destructor 0x47db00 (frame: SEH, sub esp, 8, 4 pushes, the cookie) */
    void (*release)(void *res, int32_t list);   /* 0x47db6a → 0x4dc450 (gcache.c rc_release: the 2 models, list 1; depth
                                           * 0x30) */
    void (*mirror_free)(gxx_mirror *m);   /* 0x47dcb1 → 0x4b9cc0 (thiscall on +0x3A0; depth 0x28) */
    void (*mirror_free2)(gxx_mirror *m);  /* 0x47dcbd → 0x4b9cc0 (the member's own destructor, inlined; depth 0x28) */
    void (*ctl_free)(ranim_ctl *c);       /* 0x47dcd9 → 0x4e85a0 (thiscall on +0x1B0; depth 0x28) */
    /* the members' destructor 0x47dab0 (SEH, the cookie) */
    void (*parts_ctl_free)(ranim_ctl *c); /* 0x47dae0 → 0x4e85a0 (depth 0x14) */
    /* the command entry 0x495ab0 */
    void (*queue)(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss);   /* 0x495ac1 → 0x48d520 (thiscall on +0x268,
                                           * retn 0Ch: the bosses' script queue (gmisc.c boss_script_cmd); depth 0xc) */
} bs5_calls;
extern bs5_calls g_bs5_calls;

void boss5_update(bs5_boss *o);             /* FUN_00480af0 (thiscall: GoBoss5's vtable slot 2) */
void boss5_think(bs5_boss *o);              /* FUN_0047f040 (thiscall; EAX the player's spawn point, unread) */
void boss5_pick(bs5_boss *o);               /* FUN_0047efa0 (thiscall; EAX a run count, unread) */
void boss5_summons(bs5_boss *o);            /* FUN_0047e960 (thiscall; EAX unread) */
void boss5_shell_burst(const void *parent); /* FUN_0047d960 (cdecl: the frame +0x20) */
uint8_t boss5_glob(gxx *x, const float *rec);   /* FUN_004a2460 (thiscall, retn 4: GoXx sub 27 from (x, y, z, angle,
                                           * speed, vy); AL the attach's, or 0) */
long double boss5_fsin(float x);            /* FUN_0047d920 (stdcall, retn 4; st0) */
long double boss5_fcos(float x);            /* FUN_0047d930 (stdcall, retn 4; st0) */
void boss5_draw(drawrec *r, bs5_boss *o);   /* FUN_0047e2e0 (cdecl: the record's callback; EAX the last call's, unread) */
void boss5_setup(bs5_boss *o);              /* FUN_0047dd80 (thiscall; EAX the last 0x443270's: unread by 0x4967a0) */
void *boss5_parts_new(void *m);             /* FUN_0047e7f0 (thiscall on +0x160: the members' constructor; EAX m) */
void boss5_parts_dtor(void *m);             /* FUN_0047dab0 (thiscall on +0x160: the members' destructor) */
bs5_boss *boss5_new(void *o);               /* FUN_0047e8a0 (thiscall: the constructor; EAX o) */
void boss5_dtor(bs5_boss *o);               /* FUN_0047db00 (thiscall) */
gobj *boss5_delete(gobj *o, int32_t flags); /* FUN_0047e7d0 (thiscall, retn 4: the scalar deleting destructor; EAX o) */
int32_t boss5_tex_reset(bs5_boss *o);       /* FUN_0047da60 (thiscall: the device reset — 0x430270; EAX the target's HRESULT
                                           * or the texture) */
void boss5_cmd(bs5_boss *o, const int32_t *d, uint32_t n);   /* FUN_00495ab0 (thiscall, retn 8) */
