/* gboss4.h — GoBoss4 (Orjugan, the Cave Lake boss — leg-10; not Gaposdhala, a plain actor: a body and two arms, boss4.ymo / boss4r.ymo / boss4l.ymo): its
 * virtual update 0x47ac50 (slot 2), its AI 0x4795c0, the summons (start 0x478770, step 0x479090), the rocks' fall 0x479360,
 * the heal-guard's spawn 0x4786f0, its set-up 0x478a70 (the script layer 0x4967a0 runs it right after the constructor
 * 0x478fe0), its draw 0x478ee0, the destructor 0x478870 and the deleting one 0x478f60 (vtable slot 1), the members' constructor
 * 0x478f80 / destructor 0x478810, the device's lost / reset hooks (0x478760 / 0x4787c0) and the script's command entry 0x495a90.
 *
 * The fight: the body (ctx[0], motion act[0]) only waits until the player stands past z 68 (then the fight is on, its
 * materials' alpha 1, the summons' clock −300); the two arms (ctx[1] right / ctx[2] left, motions act[1] / act[2]) attack: 1 a
 * sweep (effect 62 at node f_0017 every 3rd frame; at key 58 pad cue 0 and sound 104), 2 → 3 → 4 a triple slam (keys 140 /
 * 156 / 173 / 190 right, 134 / 148 / 165 / 182 / 200 left: a shake, effect 57, sound 115, pad cue 1 and a GoXx sub 28 (35, 40,
 * 2) at the hand), 5 both arms' joint slam (at key 257 with both whole: a shake of 60, effects 161 / 156 / 57 between the
 * hands, sound 116, 12 rocks onto the player (0x479360), pad cue 5, a GoXx sub 28 (55, 86, 2) and, on Normal and up, every 2100
 * whole sub-steps unless one lives, a heal-guard (0x4786f0, script id 186)). The AI picks by the HP lost (k = 10 × (max − hp) /
 * max): attack requests (0x98C bits 2 right, 4 left, 0x10000 both triple, 0x20000 both joint), the body's motion 1 (its
 * fist: effect 59, held in 0xACC) and the summons (0x478770: kind 0..8, 25 sub-steps apart, actors 29 at .data 0x567f58's 8
 * points). The arms' spots (spots[1] right, spots[13] left: 400 HP) take the hits: under 1 HP the arm breaks (pad cue 2, a
 * boost, sound 118, its 16 pieces (nodes f_0005 … f_0020) fly off and bounce (0x437bd0, 3 times) and splash (0x437970) for 900
 * whole sub-steps, then fly back over 200 and the arm heals). The body's weak spot (spots[0], r 3 at (x, y + 2.5, 96)) takes
 * the damage; its materials 3..7 fade at 25 / 40 / 55 / 70 / 85 % HP (effect 61, sound 118). Dying (the AI): sound 166, the
 * body's motion 1, the blur, the flash, effect 205, the award, the player untouchable 666; 30 / 300 / 540: the camera, the
 * flash, sound 164, the end; from 180 every 18th sound 176; from 360 the debris (32 bursts about it, then each volume's).
 *
 * Retail globals behind pointers (bs4_refs; ported ones through their own headers: g_crandom, g_ps, g_view, g_rspecial,
 * g_pacer_cfg, g_identity, g_dp3bump, g_gobj, g_fxnew, g_map_z); every unported callee — and every ported one whose port has
 * retail call gates of its own (fx_spawn, xx_projectile, actor_spawn, anim_ctl_init, mirror_target / mirror_release,
 * anim_ctl_reset, rc_release, boss_script_cmd) — through bs4_calls, one pointer per retail call site (depth =
 * tools/ida/spdelta.py's ESP depth at the call: entry ESP − ESP before the call). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "gmisc.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rmesh.h"

struct rhud;
struct rflash;
struct geffect;

typedef struct bs4_arm {                    /* 0x240 bytes: an arm's 16 pieces while it is broken (+0x4D4 right, +0x714 left) */
    float off[16][3];                     /* +0x000 each piece's offset from its node (f_0005 … f_0020) */
    float vel[16][3];                     /* +0x0C0 flying: its velocity; flying back: where it started (node + off at 900) */
    float t[16];                          /* +0x180 flying back: 0 → 1 by 0.005 */
    int32_t bounce[16];                   /* +0x1C0 bounces off the meshes (−1 after the 4th: it stops) */
    int32_t wet[16];                      /* +0x200 in the water (the splash made going in; flying back: the splash going out) */
} bs4_arm;

typedef struct bs4_xx28 {                   /* 24 bytes: 0x4a2600's record (GoXx sub 28: copied to +0x160) */
    float at[3];
    int32_t a, b, c;
} bs4_xx28;

typedef struct bs4_boss {                   /* GoBoss4 (its pool GP_BOSS4) */
    uint8_t unk_000[0x14];
    int32_t hud_id;                       /* +0x014 the HUD's owner (hud_set) */
    uint8_t unk_018[8];
    union {
        D3DMATRIX xform;                  /* +0x020 its frame (the three poses' world; the fist effect's parent) */
        struct {
            uint8_t unk_020[0x30];
            float pos[3];                 /* +0x050 */
        };
    };
    uint8_t unk_060[0x40];
    gcoll coll;                           /* +0x0A0 GoBase's volume (unused here) */
    uint32_t ncontact;                    /* +0x0CC 10 */
    gcontact *contacts;                   /* +0x0D0 → +0x420 */
    pstats stats;                         /* +0x0D4 max_hp / hp …: 0x446af0(3) */
    uint8_t unk_108[0x58];
    rmesh_ctx *ctx[3];                    /* +0x160 boss4.ymo (the body), boss4r.ymo, boss4l.ymo (the arms) */
    uint8_t unk_16c[4];
    ranim_ctl ctl[3];                     /* +0x170 (0x4e8b10(ctx[i], 13)): t +0x70, flags +0x90 each */
    float f_350;                          /* +0x350 1 at the set-up (nothing here reads it) */
    uint8_t unk_354[4];
    float flash;                          /* +0x358 the hit flash (ghit.c), down 0.075 × dt to 0; the draw's glow */
    float hud_hp;                         /* +0x35C the HP the HUD last got */
    int32_t act[3];                       /* +0x360 the motions: the body's (0 idle, 1..3 the fist), the arms' (0 idle, 1 the
                                           * sweep, 2..4 the triple slam, 5 the joint slam) */
    uint8_t unk_36c[4];
    wg_bqueue queue;                      /* +0x370 the script's queue (0x48d520 through 0x495a90; the update never reads it) */
    gcoll part[2];                        /* +0x3B8 the arms' first volumes (0x88, mask 3), each chained to vols[i] (gactpush.h
                                           * gpush_boss4.part) */
    uint32_t nvol[2];                     /* +0x410 ctx[1 + i]'s points */
    gcoll *vols[2];                       /* +0x418 new[] nvol[i] − 1 more */
    gcontact contact[10];                 /* +0x420 */
    gxx *spots[25];                       /* +0x470 sub-16 GoXx (boss 3): 0 the body (r 3), 1..12 the right arm's volumes, 13..24
                                           * the left's (glocus.h boss4_slots) */
    bs4_arm arm[2];                       /* +0x4D4 */
    uint32_t broken[2];                   /* +0x954 whole sub-steps since the arm broke (0: whole; 900: flying back) */
    uint32_t frame;                       /* +0x95C the AI's calls */
    uint32_t fist_n;                      /* +0x960 act[0] 2's loops (3 after 8) */
    int32_t hold;                         /* +0x964 sub-steps the body's motion holds (4..63 at its idle key 10) */
    uint8_t sum_on;                       /* +0x968 a summons runs */
    uint8_t unk_969[3];
    int32_t sum_kind;                     /* +0x96C 0..8 (0x479090's cases) */
    int32_t sum_i;                        /* +0x970 the next point (8: done) */
    int32_t sum_t;                        /* +0x974 its sub-steps; below 0 the wait to the next one may start */
    uint32_t die_t;                       /* +0x978 whole sub-steps under 1 HP */
    int32_t key_joint;                    /* +0x97C −1: the joint slam's blow to come; 1 done */
    int32_t key_r, key_l;                 /* +0x980 / +0x984 the arm's last blow key (−1 at a new attack; 58 the sweep's) */
    uint32_t pend;                        /* +0x988 bit 0: the fist to start */
    uint32_t req;                         /* +0x98C the arms' attack requests (2, 4, 0x10000, 0x20000) */
    uint8_t debris[0x130];                /* +0x990 sub-steps to a spot's next burst (the 32 about it, then each chain's volumes
                                           * from +0x990 again) */
    uint32_t cd[3];                       /* +0xAC0 countdowns ([0] the heal-guard's 2100) */
    struct geffect *fist_fx;              /* +0xACC effect 59 (its +0x194 set at the death) */
    gxx_mirror mirror;                    /* +0xAD0 its render target (0x4b9e00: 512 × 512); its first 64 bytes the pass's
                                           * projection, tex +0xB10 */
} bs4_boss;

#if UINTPTR_MAX == 0xffffffffu && !defined(DE_GAME_YSF)   /* Felghana's records: the boss areas */
_Static_assert(__builtin_offsetof(bs4_boss, hud_id) == 0x14 && __builtin_offsetof(bs4_boss, xform) == 0x20 &&
               __builtin_offsetof(bs4_boss, pos) == 0x50 && __builtin_offsetof(bs4_boss, coll) == 0xa0 &&
               __builtin_offsetof(bs4_boss, ncontact) == 0xcc && __builtin_offsetof(bs4_boss, stats) == 0xd4 &&
               __builtin_offsetof(bs4_boss, ctx) == 0x160 && __builtin_offsetof(bs4_boss, ctl) == 0x170, "bs4_boss");
_Static_assert(__builtin_offsetof(bs4_boss, ctl[1].flags) == 0x2a0 && __builtin_offsetof(bs4_boss, ctl[2].t) == 0x2b0 + 0x70 &&
               __builtin_offsetof(bs4_boss, f_350) == 0x350 && __builtin_offsetof(bs4_boss, flash) == 0x358 &&
               __builtin_offsetof(bs4_boss, hud_hp) == 0x35c && __builtin_offsetof(bs4_boss, act) == 0x360 &&
               __builtin_offsetof(bs4_boss, queue) == 0x370 && __builtin_offsetof(bs4_boss, part) == 0x3b8, "bs4_boss");
_Static_assert(__builtin_offsetof(bs4_boss, nvol) == 0x410 && __builtin_offsetof(bs4_boss, vols) == 0x418 &&
               __builtin_offsetof(bs4_boss, contact) == 0x420 && __builtin_offsetof(bs4_boss, spots) == 0x470 &&
               __builtin_offsetof(bs4_boss, arm) == 0x4d4 && __builtin_offsetof(bs4_boss, arm[1]) == 0x714 &&
               __builtin_offsetof(bs4_boss, broken) == 0x954 && __builtin_offsetof(bs4_boss, frame) == 0x95c, "bs4_boss");
_Static_assert(__builtin_offsetof(bs4_boss, hold) == 0x964 && __builtin_offsetof(bs4_boss, sum_on) == 0x968 &&
               __builtin_offsetof(bs4_boss, sum_t) == 0x974 && __builtin_offsetof(bs4_boss, die_t) == 0x978 &&
               __builtin_offsetof(bs4_boss, key_joint) == 0x97c && __builtin_offsetof(bs4_boss, pend) == 0x988 &&
               __builtin_offsetof(bs4_boss, req) == 0x98c && __builtin_offsetof(bs4_boss, debris) == 0x990, "bs4_boss");
_Static_assert(__builtin_offsetof(bs4_boss, cd) == 0xac0 && __builtin_offsetof(bs4_boss, fist_fx) == 0xacc &&
               __builtin_offsetof(bs4_boss, mirror) == 0xad0 && __builtin_offsetof(bs4_boss, mirror.tex) == 0xb10 &&
               sizeof(bs4_boss) == 0xb28, "bs4_boss");
_Static_assert(sizeof(bs4_arm) == 0x240 && __builtin_offsetof(bs4_arm, vel) == 0xc0 && __builtin_offsetof(bs4_arm, t) == 0x180 &&
               __builtin_offsetof(bs4_arm, bounce) == 0x1c0 && __builtin_offsetof(bs4_arm, wet) == 0x200, "bs4_arm");
_Static_assert(sizeof(bs4_xx28) == 24, "bs4_xx28");
#endif

typedef struct bs4_refs {                   /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    const uint8_t *no_exit;               /* 0x577d05 set: no summons start (0x478770) */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    struct rhud *hud;                     /* 0x567788 the boss's HUD object (rhud.h; hud_set) */
    int32_t *ta_run;                      /* 0x579cf4 the time attack's clock runs (0 under 1 HP) */
    const int32_t *ta_on;                 /* 0x579cf0 a time attack */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (1 once the player is past z 68; 0 at the end) */
    int32_t *won;                         /* 0x579e4c 1 at 300 / 540 of the death (the player alive) */
    float *shake_amp;                     /* 0x579960 [3] gvisit.shake_amp */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake */
    int32_t *cam_mode;                    /* 0x5797b0 (0x490ed0's first operand: 1, 3, 4 at an attack; 9, 1, 8 dying) */
    float *cam_rate;                      /* 0x5797b4 (its second) */
    float *blur, *blur_rate;              /* 0x579950 / 0x579954 the radial blur (gupdate.h) */
    struct rflash *flash;                 /* 0x579628 the screen flash (rfx.h: alpha, target, speed, rgb) */
    float *light;                         /* 0x57a1a4 [4] set to (0.27450982 × 3, 1) with DP3Bump (the set-up) */
    uint32_t *seq;                        /* 0x5a129c GoBoss4's id sequence (the constructor's) */
    uint32_t *guard_ai;                   /* 0x5a12b8 bits 0 / 1: 0x4795c0's statics below set */
    float *fist_at;                       /* 0x5a12ac [3] (0, 1.025, 0): effect 59's place in its frame (bit 0) */
    float *die_sc;                        /* 0x5a12a0 [3] (2, 2, 2): effect 205's scale (bit 1) */
    uint32_t *guard;                      /* 0x5a12f8 bits 0..4: 0x47ac50's statics below set */
    float *joint_sc;                      /* 0x5a12ec [3] (10.5 ×3): effects 161 / 156's scale (bit 0) */
    float *joint_sc2;                     /* 0x5a12e0 [3] (5 ×3): effect 57's (bit 1) */
    float *fade_at;                       /* 0x5a12d4 [3] (0, 6, 97): effect 61's place (bit 2) */
    float *fade_sc;                       /* 0x5a12c8 [3] (3, 3, 3): its scale (bit 3) */
    float *down;                          /* 0x5a12bc [3] (0, −50, 0): the right arm's pieces' water probe flying back (bit 4) */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the set-up: mirror.tex) */
    const int32_t *load_code;             /* 0x5e64cc the status a failed model load reports (rterror.h rt_format) */
    const float *up;                      /* .data 0x569a88 (0, 1, 0) */
    const float *probe_dn;                /* .data 0x5677cc (0, −50, 0): the left arm's pieces' probe flying back */
    const float *probe_up;                /* .data 0x5677d8 (0, 50, 0): the pieces' probe flying */
    const float *sweep_sc;                /* .data 0x567f48 [3] (4.5 ×3): effect 62's scale */
    const float *sum_at;                  /* .data 0x567f58 [8][3] the summons' points (the reverse walk from 0x567fac) */
    const gobj_vt *vt;                    /* .rdata 0x532390 GoBoss4's vtable (0x426bf0, 0x478f60, 0x47ac50) */
    const char *const *models;            /* .rdata 0x5323cc [3] "data\enemy\boss4\boss4{,r,l}.ymo" */
    const uint16_t *sounds;               /* .rdata 0x53239c [12] (120, 119, 117, 116, 115, 118, 104, 166, 164, 265, 271, 263):
                                           * preloaded */
    const int8_t *spot_vol;               /* .rdata 0x5324fc [25] a spot's volume in its arm's chain (0: part[], k: vols[][k−1]) */
    const int32_t *keys_r;                /* .rdata 0x5324e0 [4] (9, 25, 42, 59): the right arm's slam blows (+ 131) */
    const int32_t *keys_l;                /* .rdata 0x5324cc [5] (3, 17, 34, 51, 69): the left's */
    const char *const *nodes;             /* .rdata 0x532488 [16] "f_0005" … "f_0020": the arm's pieces */
    void (*draw_cb)(drawrec *r, uint32_t arg);   /* the type-0 record's callback: retail 0x478ee0 (boss4_draw) */
} bs4_refs;
extern bs4_refs g_bs4;

typedef void *bs4_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                      const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12; EAX the GoEffect or 0) */
typedef void *bs4_shot_fn(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                        float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,
                        float f18, float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (gxxnew.c xx_projectile; cdecl,
                                           * 22) */
typedef struct gplayer *bs4_spawn_fn(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level);
                                          /* 0x453bf0 (gactnew.c actor_spawn; cdecl; the point as float bits) */
typedef void bs4_xx28_fn(gxx *x, const bs4_xx28 *r);   /* 0x4a2600 (thiscall, retn 4: GoXx sub 28 from the record) */
typedef struct bs4_calls {                  /* one per retail call site */
    /* the update 0x47ac50 (frame: push ebp; and esp, ~3Fh; SEH; sub esp, 268h; /GS; 3 pushes; /GS — depths below the
     * aligned base ((entry − 4) & ~3Fh)) */
    bs4_fx_fn *fx_joint[3];                 /* 0x47b4e6 0x47b539 0x47b5c7 → 0x429a20 (the joint slam: 161, 156, 57; depth 0x2b4) */
    bs4_fx_fn *fx_blow[2];                  /* 0x47b82f 0x47ba30 → 0x429a20 (a slam's blow, right / left: 57; depth 0x2b4) */
    bs4_fx_fn *fx_swing[2];                 /* 0x47b1f6 0x47b2fd → 0x429a20 (act 5 before key 257, right / left: 62; depth 0x2b4) */
    bs4_fx_fn *fx_sweep[2];                 /* 0x47bb95 0x47bc56 → 0x429a20 (act 1, right / left: 62; depth 0x2b4) */
    bs4_fx_fn *fx_fade[5];                  /* 0x47be1a 0x47bf03 0x47bfec 0x47c0d5 0x47c1be → 0x429a20 (a material fades: 61;
                                           * depth 0x2b4) */
    bs4_fx_fn *fx_splash_back[2];           /* 0x47c76e 0x47d147 → 0x429a20 (a piece leaves the water flying back, right / left:
                                           * 166; depth 0x2b4) */
    bs4_fx_fn *fx_splash[2];                /* 0x47cc37 0x47d60c → 0x429a20 (a flying piece enters the water: 166; depth 0x2b4) */
    bs4_xx28_fn *xx28[3];                   /* 0x47b69b 0x47b8f4 0x47baf9 → 0x4a2600 (the joint slam's, the right / left blow's
                                           * GoXx; depth 0x288) */
    /* the AI 0x4795c0 (frame: SEH, sub esp, 40h, 4 pushes, the cookie) */
    bs4_fx_fn *fx_fist;                     /* 0x479eca → 0x429a20 (the fist: 59; depth 0x90) */
    bs4_fx_fn *fx_die;                      /* 0x47a3c3 → 0x429a20 (dying, die_t 0: 205; depth 0x90) */
    bs4_fx_fn *fx_burst;                    /* 0x47a744 → 0x429a20 (dying: the 32 about it: 64; depth 0x90) */
    bs4_fx_fn *fx_burst2;                   /* 0x47aaf2 → 0x429a20 (dying: a volume's: 64; depth 0x90) */
    /* the summons' step 0x479090 (frame: 4 pushes) */
    bs4_spawn_fn *spawn_one;                /* 0x479107 → 0x453bf0 (kinds 1..4: one point; depth 0x28) */
    bs4_spawn_fn *spawn_two[2];             /* 0x479194 0x4791da → 0x453bf0 (kinds 5 / 6: the reverse, the forward point; depth
                                           * 0x28) */
    bs4_spawn_fn *spawn_pair[2];            /* 0x47923c 0x479282 → 0x453bf0 (kinds 7 / 8; depth 0x28) */
    bs4_spawn_fn *spawn_all;                /* 0x4792d4 → 0x453bf0 (kind 0 / others: all 8; depth 0x28) */
    /* the heal-guard 0x4786f0 (no frame) */
    bs4_spawn_fn *spawn_guard;              /* 0x478732 → 0x453bf0 (depth 0x18) */
    /* the rocks 0x479360 (frame: sub esp, 28h; 3 pushes) */
    bs4_shot_fn *rock;                      /* 0x4795a3 → 0x4b1fd0 (17, 60; depth 0x8c) */
    /* the set-up 0x478a70 (frame: push ebp; and esp, ~7; SEH; sub esp, 570h; /GS; 3 pushes; /GS — depths below the aligned
     * base ((entry − 4) & ~7)) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x478b31 → 0x4e8b10 (thiscall on +0x170 + 0xA0 i,
                                           * retn 8: (ctx[i], 13), the loop's one site; depth 0x594) */
    int32_t (*target)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x478e31 → 0x4b9e00
                                           * (thiscall on +0xAD0, retn 18h: (512, 512, 16, 16, 0.01, 128); HRESULT; depth
                                           * 0x5a4) */
    /* the device's reset hook 0x4787c0 (esi: 0x4) */
    int32_t (*target2)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x4787f7 → 0x4b9e00
                                           * (depth 0x1c) */
    /* the device's lost hook 0x478760 */
    void (*mirror_lost)(gxx_mirror *m);   /* 0x478766 → 0x4b9cc0 (a tail jump: depth 0) */
    /* the destructor 0x478870 (frame: SEH, sub esp, 8, 4 pushes, the cookie) */
    void (*release)(void *res, int32_t list);   /* 0x4788e6 → 0x4dc450 (gcache.c rc_release: the 3 models, list 1; depth
                                           * 0x30) */
    void (*mirror_free)(gxx_mirror *m);   /* 0x47898c → 0x4b9cc0 (thiscall on +0xAD0; depth 0x28) */
    void (*mirror_free2)(gxx_mirror *m);  /* 0x478998 → 0x4b9cc0 (the member's own destructor, inlined; depth 0x28) */
    void (*ctls_free)(ranim_ctl *first, uint32_t stride, int32_t n);   /* 0x4789c1 → 0x4fb2c2 (the CRT's `eh vector
                                           * destructor iterator' with 0x46f600 (→ 0x4e85a0): +0x170, 0xA0, 3 — the last first;
                                           * depth 0x38) */
    /* the members' destructor 0x478810 (SEH, the cookie) */
    void (*parts_ctls_free)(ranim_ctl *first, uint32_t stride, int32_t n);   /* 0x47884d → 0x4fb2c2 (the same; depth 0x18) */
    /* the command entry 0x495a90 */
    void (*queue)(void *q, const int32_t *d, uint32_t n, void *boss);   /* 0x495aa1 → 0x48d520 (thiscall on +0x370, retn
                                           * 0Ch: the bosses' script queue (gmisc.c boss_script_cmd); depth 0xc) */
    void (*boost[2])(float v, int32_t scaled);   /* 0x47c252 / 0x47ccb8 → 0x44fea0 (an arm breaks, [arm]: gdamage.c boost_add,
                                           * ported — its own gates need the context; update depth 0x28c) */
} bs4_calls;
extern bs4_calls g_bs4_calls;

void boss4_update(bs4_boss *o);             /* FUN_0047ac50 (thiscall: GoBoss4's vtable slot 2) */
void boss4_think(bs4_boss *o);              /* FUN_004795c0 (thiscall) */
void boss4_summons(bs4_boss *o);            /* FUN_00479090 (thiscall; EAX sum_t, unread) */
int32_t boss4_summon(bs4_boss *o, int32_t kind);   /* FUN_00478770 (thiscall, retn 4; EAX 0) */
void boss4_rocks(bs4_boss *o, uint32_t n);  /* FUN_00479360 (thiscall, retn 4) */
struct gplayer *boss4_guard(uint32_t x, uint32_t y, uint32_t z, int32_t sid);   /* FUN_004786f0 (cdecl; y unread: 20; EAX
                                           * the actor) */
void boss4_draw(drawrec *r, bs4_boss *o);   /* FUN_00478ee0 (cdecl: the record's callback; EAX the last call's, unread) */
void boss4_setup(bs4_boss *o);              /* FUN_00478a70 (thiscall; EAX the last 0x443270's: unread by 0x4967a0) */
void *boss4_parts_new(void *m);             /* FUN_00478f80 (thiscall on +0x160: the members' constructor; EAX m) */
void boss4_parts_dtor(void *m);             /* FUN_00478810 (thiscall on +0x160: the members' destructor) */
bs4_boss *boss4_new(void *o);               /* FUN_00478fe0 (thiscall: the constructor; EAX o) */
void boss4_dtor(bs4_boss *o);               /* FUN_00478870 (thiscall) */
gobj *boss4_delete(gobj *o, int32_t flags);   /* FUN_00478f60 (thiscall, retn 4: the scalar deleting destructor; EAX o) */
void boss4_tex_lost(bs4_boss *o);           /* FUN_00478760 (thiscall: the device lost — 0x430370; a tail jump) */
int32_t boss4_tex_reset(bs4_boss *o);       /* FUN_004787c0 (thiscall: the device reset — 0x430270; EAX the target's HRESULT
                                           * or the texture) */
void boss4_cmd(bs4_boss *o, const int32_t *d, uint32_t n);   /* FUN_00495a90 (thiscall, retn 8) */
