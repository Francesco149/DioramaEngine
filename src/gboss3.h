/* gboss3.h — GoBoss3 (Ud-Meiyu, the third boss; leg-05b, the arena map s_20\s_2099): its virtual update 0x4779b0 (slot 2),
 * its AI 0x476860, the next attack's pick 0x4767c0 and its target tile 0x475580, the slam's floor damage 0x475f30, the tiles'
 * grid (x 0x4754d0, z 0x475540), the arena's floor 0x475dc0 (the script's command 8: 238 breakable GoMesh tiles), its
 * set-up 0x475930 (the script layer 0x4967a0 runs it right after the constructor 0x476700), its draw 0x476610, the
 * destructor 0x4756f0 and the deleting one 0x476690 (vtable slot 1), the script's command entry 0x495a50.
 *
 * The fight: a hexagonal floor of 17 rows × 14 tiles (x = 3 col − 22.5, + 1.5 on odd rows; z = 33.75 − 2.25 row), each tile 3
 * HP (.data 0x5a0b00 {hp, mesh}). It starts in act 3 (landing on tile 119), left 1. Idle (act 0) it plays its idle motion
 * `left` times (counted at key 15; effect 53 on node f_0052 at key 14); the last time it sets the combo's length (`left`: 1
 * above half HP, else 2..4) and picks the first attack (0x4767c0): within 5 of the player (a retail squared-distance slip:
 * dz·dx + dx², not dz² + dx²) a coin flip between the sweep (act 6, sound 114) and the leap; farther always the leap (act 1,
 * sound 106, the tile under the player, nudged by .rdata 0x531e88). The leap: 1 → 2 → 3 (keys 21..52 it flies from where it was
 * to the tile's centre + (1.5, 0, 1.5); at key 52: the slam — pad cue 3, the shake, an attack (GoXx 65, b 14) at its feet,
 * sound 107, effect 54 and its 19 neighbouring tiles lose 1..3 HP (0x475f30: 0 → the tile dies; else its material darkens (3 −
 * hp) / 4)) → 4 (landed at the tile) → 5. The sweep: 6 (from key 85 it sinks 0.75 into the floor over keys 85..100; at 97 twelve
 * bursts (effect 50) in a ring around it, at 100 the pool (effect 55, kept +0x284)) → 7 / 8 (under the floor it drifts toward
 * the player at 0.11 a frame, the pool with it; its four arm spots attack in 6 from key 95, 7, 8, 9 up to key 140) → 9 (from
 * key 153 it rises again). Each motion's end: the next act, a fresh attack id (0x5a1270); after 5 / 9 one attack less — more
 * left: the next pick at once; none: idle for 1..3 loops. The weak spot (spot 0, on volume 1, r + 0.5) takes the hits and hurts
 * in 3 / 4; HP under 1: the time attack's clock stops, an attack in 1 / 6 is cut off (the pool closed, its sound faded), idle
 * the kill (once, the player alive: 0x579e18 set, the fight off, the award, the player untouchable 120 frames). Dying (the
 * update): sound 101 and effect 208 on node f_0052 at once, 102 at 200, pad cues 5 at 200 / 260 / 320 / 380 and 4 at 440, from
 * 201 each volume (1 in 64 a sub-step, 32 apart) bursts (effect 64, 1 in 10 dust instead).
 *
 * Retail globals behind pointers (bs3_refs; ported ones through their own headers: g_crandom, g_ps, g_view, g_rd, g_rspecial,
 * g_pacer_cfg, g_identity, g_dp3bump, g_gobj, g_fxnew); every unported callee — and every ported one whose port has retail
 * call gates of its own (fx_spawn, xx_projectile, shadow_decal, mesh_setup) — through bs3_calls, one pointer per retail call
 * site (depth = tools/ida/spdelta.py's ESP depth at the call: entry ESP − ESP before the call). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rmesh.h"

struct rhud;
struct geffect;

typedef struct bs3_tile {                   /* .data 0x5a0b00 [238]: the arena's floor (0x475dc0) */
    int32_t hp;                           /* +0 3 at the start (0: none / broken) */
    void *mesh;                           /* +4 its GoMesh (NULL: none) */
} bs3_tile;

typedef struct bs3_boss {                   /* GoBoss3 (its pool GP_BOSS3, slots 0x400) */
    uint8_t unk_000[0x14];
    int32_t hud_id;                       /* +0x014 the HUD's owner (hud_set) */
    uint8_t unk_018[8];
    union {
        D3DMATRIX xform;                  /* +0x020 its frame (the pose's world; the reflection's) */
        struct {
            uint8_t unk_020[0x30];
            float pos[3];                 /* +0x050 */
        };
    };
    D3DMATRIX local;                      /* +0x060 the reflection's pose local (nothing here writes it) */
    gcoll coll;                           /* +0x0A0 its first volume (0x88, mask 3), chained to vols */
    uint32_t ncontact;                    /* +0x0CC 10 */
    gcontact *contacts;                   /* +0x0D0 → +0x2B0 */
    pstats stats;                         /* +0x0D4 max_hp / hp …: 0x446af0(2) */
    uint8_t unk_108[0x58];
    rmesh_ctx *ctx[2];                    /* +0x160 boss3.ymo, boss3_l.ymo (the reflection's) */
    uint8_t unk_168[8];
    ranim_ctl ctl;                        /* +0x170 (0x4e8b10(ctx[0], 13)): ctl.t +0x1E0, ctl.flags +0x200 */
    float shade;                          /* +0x210 0 at the set-up, + dt / 60 to 1: the shadow's strength */
    float alpha;                          /* +0x214 1 at the set-up; eased toward s_alpha; drawn above 0 */
    uint8_t unk_218[4];
    float flash;                          /* +0x21C the hit flash (ghit.c), down 0.075 × dt to 0; the draw's glow */
    float hud_hp;                         /* +0x220 the HP the HUD last got */
    uint8_t unk_224[0x10];
    int32_t act;                          /* +0x234 the motion: 0 idle, 1..5 the leap, 6..9 the sweep */
    uint32_t atk_id;                      /* +0x238 the spots' attack id (0x4000000 | seq), renewed at each motion's end */
    int32_t scripted;                     /* +0x23C the script's queue (0x48d520 through 0x495a50); non-zero: no update */
    int32_t s_act, s_blend;               /* +0x240 (0x496660 compares s_act with act) */
    uint32_t s_ofs, s_stop;               /* +0x248 */
    float s_alpha_rate, s_alpha;          /* +0x250 alpha toward s_alpha by rate × dt (rate ≥ 1: at once) — read unscripted */
    float s_to[3];                        /* +0x258 */
    float s_vel[3];                       /* +0x264 */
    float s_r;                            /* +0x270 (0x496700 reads it) */
    uint8_t unk_274[0x10];
    struct geffect *fx55;                 /* +0x284 act 6's pool (effect 55): moved with it in 7 / 8, closed when cut off */
    uint32_t fx_bits;                     /* +0x288 the act's effects made: bit 0, bit 1 */
    int32_t left;                         /* +0x28C attacks before idling */
    int32_t tile;                         /* +0x290 the leap's tile (119 at the set-up) */
    float from_x, from_z;                 /* +0x294 where the leap started */
    uint8_t slammed;                      /* +0x29C the leap's slam done */
    uint8_t dead;                         /* +0x29D the kill handled */
    uint8_t unk_29e[2];
    int32_t die_t;                        /* +0x2A0 whole sub-steps under 1 HP */
    uint8_t anim_on;                      /* +0x2A4 the motion steps (1; 0 once dead and idle at key 15) */
    uint8_t unk_2a5[3];
    uint32_t nvol;                        /* +0x2A8 ctx[0]'s points: its volumes */
    gcoll *vols;                          /* +0x2AC new[] nvol − 1 more, chained after coll */
    gcontact contact[10];                 /* +0x2B0 */
    gxx *spots[5];                        /* +0x300 sub-16 GoXx: 0 the weak spot (2 volumes), 1..4 the arms (8, def 999) */
    uint8_t debris[100];                  /* +0x314 by volume: sub-steps before its next burst (retail: no bound) */
    void *tex[11];                        /* +0x378 released by the destructor (list 0); [10] +0x3A0 spheremap_udo.dds */
    uint8_t unk_3a4[0xc];
    gxx_mirror mirror;                    /* +0x3B0 its render target (0x4b9e00: 512 × 512); its first 64 bytes the pass's
                                           * projection, tex +0x3F0 (the struct runs 8 bytes past the 0x400 slot: unused) */
} bs3_boss;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(bs3_boss, xform) == 0x20 && __builtin_offsetof(bs3_boss, pos) == 0x50 &&
               __builtin_offsetof(bs3_boss, local) == 0x60 && __builtin_offsetof(bs3_boss, coll) == 0xa0 &&
               __builtin_offsetof(bs3_boss, stats) == 0xd4 && __builtin_offsetof(bs3_boss, ctx) == 0x160 &&
               __builtin_offsetof(bs3_boss, ctl) == 0x170, "bs3_boss");
_Static_assert(__builtin_offsetof(bs3_boss, shade) == 0x210 && __builtin_offsetof(bs3_boss, flash) == 0x21c &&
               __builtin_offsetof(bs3_boss, hud_hp) == 0x220 && __builtin_offsetof(bs3_boss, act) == 0x234 &&
               __builtin_offsetof(bs3_boss, scripted) == 0x23c && __builtin_offsetof(bs3_boss, s_alpha_rate) == 0x250 &&
               __builtin_offsetof(bs3_boss, s_r) == 0x270, "bs3_boss");
_Static_assert(__builtin_offsetof(bs3_boss, fx55) == 0x284 && __builtin_offsetof(bs3_boss, tile) == 0x290 &&
               __builtin_offsetof(bs3_boss, slammed) == 0x29c && __builtin_offsetof(bs3_boss, die_t) == 0x2a0 &&
               __builtin_offsetof(bs3_boss, anim_on) == 0x2a4 && __builtin_offsetof(bs3_boss, vols) == 0x2ac &&
               __builtin_offsetof(bs3_boss, contact) == 0x2b0 && __builtin_offsetof(bs3_boss, spots) == 0x300, "bs3_boss");
_Static_assert(__builtin_offsetof(bs3_boss, debris) == 0x314 && __builtin_offsetof(bs3_boss, tex) == 0x378 &&
               __builtin_offsetof(bs3_boss, mirror) == 0x3b0 && __builtin_offsetof(bs3_boss, mirror.tex) == 0x3f0, "bs3_boss");
_Static_assert(sizeof(bs3_tile) == 8, "bs3_tile");
#endif

typedef struct bs3_refs {                   /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    struct rhud *hud;                     /* 0x567788 the boss's HUD object (rhud.h; hud_set) */
    int32_t *ta_run;                      /* 0x579cf4 the time attack's clock runs (0 under 1 HP) */
    int32_t *won;                         /* 0x579e18 1 at the kill (the player alive) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (0 at the kill) */
    float *shake_amp;                     /* 0x579960 [3] gvisit.shake_amp */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake */
    uint32_t *seq;                        /* 0x5a1270 GoBoss3's id sequence (the constructor's; the attack ids) */
    uint32_t *guard;                      /* 0x5a1298 bits 0 / 1 / 2: 0x476860's statics below set */
    float *att_idle;                      /* 0x5a128c [3] (0, −0.5, 0): effect 53's offset on node f_0052 (bit 0) */
    float *att_act2;                      /* 0x5a1280 [3] (0, −0.5, 0): effect 52's (bit 1) */
    float *att_act3;                      /* 0x5a1274 [3] (0, −2, 0): effect 51's (bit 2) */
    bs3_tile *tiles;                       /* 0x5a0b00 [238] */
    void **env_tex;                       /* 0x5e2788 the renderer's sphere map (the set-up's spheremap_udo) */
    void *const *env_def;                 /* 0x5780fc its default (gload.h def_tex[1]): back at the destructor */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the set-up: mirror.tex) */
    const int32_t *load_code;             /* 0x5e64cc the status a failed model load reports (rterror.h rt_format) */
    const float *up;                      /* .data 0x569a88 (0, 1, 0) */
    const float *fwd;                     /* .data 0x569aac (0, 0, −1) */
    const gobj_vt *vt;                    /* .rdata 0x53226c GoBoss3's vtable (0x426bf0, 0x476690, 0x4779b0) */
    const int32_t *kinds;                 /* .rdata 0x531ad0 [238] a tile's model (−1: no tile) */
    const int32_t *aim;                   /* .rdata 0x531e88 [238] the leap's nudge (added to the player's tile) */
    const int8_t *ring;                   /* .rdata 0x53231c [2][19] the slam's neighbours by row parity (index offsets) */
    const int8_t *ring_dmg;               /* .rdata 0x532308 [19] their HP lost (1, 1, 1, 1, 2, 2, 1, 1, 2, 3, 2, …) */
    const int8_t *spot_vol;               /* .rdata 0x532364 [29] the spots' chained volumes' sources (0: coll, k: vols[k−1]) */
    const int8_t *spot_of;                /* .rdata 0x532384 [5] (0, 1, 2, 3, 4) */
    const char *const *tile_models;       /* .data 0x567f0c [3] "data\map\mapobj\koware_0{0,1,2}\koware_0{0,1,2}.ymo" */
    const uint16_t *sounds;               /* .rdata 0x532278 [7] (114, 101, 102, 106, 107, 265, 271): preloaded */
    void (*draw_cb)(drawrec *r, uint32_t arg);   /* the type-0 record's callback: retail 0x476610 (boss3_draw) */
} bs3_refs;
extern bs3_refs g_bs3;

typedef void *bs3_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                      const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12; EAX the GoEffect or 0) */
typedef void *bs3_shot_fn(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                        float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,
                        float f18, float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (gxxnew.c xx_projectile; cdecl,
                                           * 22) */
typedef int32_t bs3_decal_fn(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind);
                                          /* 0x431990 (gshadow.c shadow_decal; cdecl) */
typedef struct bs3_calls {                  /* one per retail call site */
    /* the update 0x4779b0 (frame: sub esp, 28h; 4 pushes; no alignment) */
    bs3_fx_fn *fx_die;                      /* 0x47811a → 0x429a20 (dying, die_t 1: 208 at pos; depth 0x68) */
    bs3_fx_fn *fx_burst;                    /* 0x478390 → 0x429a20 (dying: a volume's 64; depth 0x68) */
    bs3_decal_fn *decal_rt;                 /* 0x478593 → 0x431990 (the mirror drawn: list 4; depth 0x4c) */
    bs3_decal_fn *decal;                    /* 0x478621 → 0x431990 (no mirror: list 3; depth 0x4c) */
    /* the AI 0x476860 (its site 0x4779f2 in 0x4779b0 at depth 0x34; frame: SEH, sub esp, 2Ch, 3 pushes, the cookie) */
    bs3_fx_fn *fx_idle;                     /* 0x476acf → 0x429a20 (idle at key 14: 53; depth 0x78) */
    bs3_fx_fn *fx_act2;                     /* 0x476c63 → 0x429a20 (act 2: 52; depth 0x78) */
    bs3_fx_fn *fx_act3;                     /* 0x476d6a → 0x429a20 (act 3: 51; depth 0x78) */
    bs3_fx_fn *fx_ring[12];                 /* 0x476e76 0x476f02 0x476f8e 0x47701a 0x4770a6 0x477132 0x4771be 0x47724a 0x4772d6
                                           * 0x477362 0x4773ee 0x47747a → 0x429a20 (act 6 at key 97: the ring of 50s; depth
                                           * 0x78 each) */
    bs3_fx_fn *fx_pool;                     /* 0x477507 → 0x429a20 (act 6 at key 100: 55; depth 0x78) */
    bs3_shot_fn *shot;                      /* 0x477722 → 0x4b1fd0 (the slam: 65; depth 0xa0) */
    /* the slam's floor damage 0x475f30 (its site 0x47772c in 0x476860 at depth 0x48; frame: sub esp, 28h; 4 pushes) */
    bs3_fx_fn *fx_crack;                    /* 0x475fc9 → 0x429a20 (54 at pos; depth 0x68) */
    /* the set-up 0x475930 (frame: push ebp; and esp, ~7; SEH; sub esp, 558h; /GS; 3 pushes; /GS — depths below the aligned
     * base ((entry − 4) & ~7)) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x475aaa → 0x4e8b10 (thiscall, retn 8: (ctx[0],
                                           * 13); depth 0x57c) */
    int32_t (*target)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x475d6e → 0x4b9e00
                                           * (thiscall on +0x3B0, retn 18h: (512, 512, 16, 16, 0.01, 128); HRESULT; depth
                                           * 0x58c) */
    /* the floor 0x475dc0 (frame: SEH, sub esp, 28h, 4 pushes, the cookie) */
    void (*mesh_setup)(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                       int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d);
                                          /* 0x475eee → 0x48f1c0 (gwnddemo.c mesh_setup: its own gates; thiscall, retn 28h;
                                           * depth 0x70) */
    /* the destructor 0x4756f0 (frame: SEH, sub esp, 8, 4 pushes, the cookie) */
    void (*mirror_free)(gxx_mirror *m);   /* 0x47585b → 0x4b9cc0 (thiscall on +0x3B0; depth 0x28) */
    void (*mirror_free2)(gxx_mirror *m);  /* 0x475867 → 0x4b9cc0 (the member's own destructor, inlined; depth 0x28) */
    void (*ctl_free)(ranim_ctl *c);       /* 0x475883 → 0x4e85a0 (thiscall on +0x170: the controller's destructor; depth
                                           * 0x28) */
    /* the command entry 0x495a50 */
    void (*queue)(void *q, const int32_t *d, uint32_t n, void *boss);   /* 0x495a61 → 0x48d520 (thiscall on +0x23C, retn
                                           * 0Ch: the bosses' script queue; depth 0xc) */
    void (*release)(void *res, int32_t list);   /* 0x475739 / 0x47574e / 0x475839 → 0x4dc450 (gcache.c rc_release: its own
                                           * gates; depth 0x30) */
} bs3_calls;
extern bs3_calls g_bs3_calls;

void boss3_update(bs3_boss *o);             /* FUN_004779b0 (thiscall: GoBoss3's vtable slot 2) */
void boss3_think(bs3_boss *o);              /* FUN_00476860 (thiscall) */
void boss3_next(bs3_boss *o);               /* FUN_004767c0 (thiscall) */
int32_t boss3_aim(bs3_boss *o);             /* FUN_00475580 (thiscall; EAX the column, unread: 0x4767c0 tail-jumps) */
void boss3_crack(bs3_boss *o);              /* FUN_00475f30 (thiscall; EAX junk, unread) */
float boss3_tile_x(int32_t i);             /* FUN_004754d0 (cdecl; st0) */
float boss3_tile_z(int32_t i);             /* FUN_00475540 (cdecl; st0) */
void boss3_floor(void);                    /* FUN_00475dc0 (cdecl: the script's command 8 for this boss) */
void boss3_setup(bs3_boss *o);              /* FUN_00475930 (thiscall; EAX the last 0x443270's: unread by 0x4967a0) */
bs3_boss *boss3_new(void *o);               /* FUN_00476700 (thiscall: the constructor; EAX o) */
void boss3_dtor(bs3_boss *o);               /* FUN_004756f0 (thiscall; EAX 0x4e85a0's, unread) */
gobj *boss3_delete(gobj *o, int32_t flags);   /* FUN_00476690 (thiscall, retn 4: the scalar deleting destructor; EAX o) */
void boss3_draw(drawrec *r, bs3_boss *o);   /* FUN_00476610 (cdecl: the record's callback; EAX the last call's, unread) */
void boss3_cmd(bs3_boss *o, const int32_t *d, uint32_t n);   /* FUN_00495a50 (thiscall, retn 8) */
