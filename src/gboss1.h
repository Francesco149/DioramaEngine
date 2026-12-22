/* gboss1.h — GoBoss1, the first boss (the corpus' boss-1 scenario, the time attack): its virtual update 0x4700a0 and the
 * callees only it (and its kin) reach. Each sub-step (not paused): the body's motion stepped while it is nearly opaque
 * (alpha > 0.8), its AI (0x46fbc0: unless a script drives the motions +0x2DC..; the arena's latch, the next motion picked by
 * the player's distance and random bits each time one ends, the HUD bar, the death at HP < 1 with its sounds, pad cues and
 * the time attack's clear flag, the player clamped to the arena), the alpha / point / yaw / glow easings, its head turned
 * toward the player (node f_0012's extra rotation), the pose. On a whole sub-step: the volumes placed at the attachment
 * points, motions 1 / 2 raising node runs toward 2.5 / 2.75, the 13 weak-spot GoXx (sub 16) placed on their nodes and
 * their dealt damage taken from its HP, the arm pair armed inside motion windows, motions 3 / 5 throwing spinning shots
 * (GoXx sub 15: 0x4b7460, with the boss stats 0x446af0). Motions 1 / 2 trail three ribbons (0x4bb070 / 0x4bb120); fading
 * (alpha < 1) it flashes flat, cues the pad and sheds debris (effects 0x40 / 148 / 149, particles 0x4a7dd0). When drawn:
 * the body (0x46f900, ractor.c), the part (0x46fa20), the ribbons (0x4bb280), the reflection (0x4b9f70 / 0x4ba010) and
 * its shadows. Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "genemy_c.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rfx.h"
#include "rmesh.h"

typedef struct bs1_boss {                  /* GoBoss1 (ractor.h rboss1 is its draws' view) */
    uint8_t unk_000[0x14];
    int32_t id;                           /* +0x014 the HUD object's owner */
    uint8_t unk_018[8];
    union {
        D3DMATRIX xform;                  /* +0x020 the pose's world (row 3 its point) */
        struct {
            float xrows[12];
            float pos[3];                 /* +0x050 */
            float pos_w;
        };
    };
    D3DMATRIX world;                      /* +0x060 its yaw (D3DXMatrixRotationY), the pose's local */
    gcoll coll;                           /* +0x0A0 the first volume; the chain goes on through nodes[] */
    uint32_t ncontact;                    /* +0x0CC */
    gcontact *contacts;                   /* +0x0D0 */
    pstats stats;                         /* +0x0D4 max_hp +0xD4, hp +0xD8 */
    uint8_t unk_108[0x58];
    union {                               /* +0x160 the member 0x46fab0 constructs (+0x160..+0x2BF) */
        struct {
            rmesh_ctx *ctx[4];            /* +0x160 its models (0, 1 the body; the part by `part`) */
            rmesh_ctx *refl;              /* +0x170 the model the reflection draws (0x4ba010) */
        };
        rmesh_ctx *mdl[5];                /* +0x160 the set-up's five loads (.rdata 0x5318a0); the destructor drops them */
    };
    uint8_t unk_174[0xc];
    ranim_ctl ctl;                        /* +0x180 the body's motion: t +0x1F0, flags +0x210 (bit 0 the stop reached) */
    ranim_ctl ctl2;                       /* +0x220 ctx[1]'s (boss1_e.ymo) motion: the set-up's 0x4e8b10(ctx[1], 13) */
    float alpha;                          /* +0x2C0 */
    float yaw;                            /* +0x2C4 */
    float glow;                           /* +0x2C8 falls by 0.075 a frame to 0 */
    float hp_shown;                       /* +0x2CC the HP the HUD bar was last given */
    int32_t state;                        /* +0x2D0 the motion (0 idle, 1 / 2 the arm sweeps, 3 / 5 the throws, 4, 6, 7 dying) */
    uint32_t atk_id;                      /* +0x2D4 the attack's hit id (0x2000000 | seq) */
    int32_t scripted;                     /* +0x2D8 non-zero: a script sets the motion (+0x2DC..), no AI */
    int32_t s_motion, s_blend;            /* +0x2DC the script's motion and its anim_set terms */
    uint32_t s_ofs, s_stop;               /* +0x2E4 */
    float alpha_rate;                     /* +0x2EC ≥ 1: the alpha jumps */
    float alpha_to;                       /* +0x2F0 */
    float move_to[3];                     /* +0x2F4 the point it moves toward … */
    float move_v[3];                      /* +0x300 … by this a frame … */
    float move_r;                         /* +0x30C … until within it (then 0: stopped) */
    float yaw_to;                         /* +0x310 */
    float yaw_rate;                       /* +0x314 */
    uint8_t unk_318[8];
    int32_t prev_state;                   /* +0x320 the motion before (1: the near arm sweep may chain into a throw) */
    uint32_t spawn_wait;                  /* +0x324 whole sub-steps before the next throw's check */
    uint32_t repeat5;                     /* +0x328 motion 5's repeats left (2 after a 4) */
    uint32_t nspin;                       /* +0x32C the shots thrown (bit 0: their spin's sign; 0: the first pick is 4) */
    int32_t se105;                        /* +0x330 motion 3's sound played */
    uint32_t shift_wait;                  /* +0x334 whole sub-steps before the ribbons' next shift */
    float rib_alpha;                      /* +0x338 the ribbons' (0: none drawn) */
    rfx_ribbon *ribbons;                  /* +0x33C [3] */
    int32_t rib_on;                       /* +0x340 (set once the sweep is under way; nothing here reads it) */
    int32_t se104;                        /* +0x344 the sweep's sound played */
    float part_alpha;                     /* +0x348 */
    float part_t;                         /* +0x34C */
    uint32_t part;                        /* +0x350 2 / 3 */
    uint32_t nvol;                        /* +0x354 ctx[0]'s points: its volumes */
    gcoll *nodes;                         /* +0x358 the volumes after coll (0x46f4c0: volume i ≥ 1 is nodes[i − 1]); new[]
                                           * nvol − 1 (the set-up) */
    gcontact contact[10];                 /* +0x35C (contacts → here) */
    gxx *parts[13];                       /* +0x3AC the weak spots (GoXx sub 16) */
    uint8_t death_se;                     /* +0x3E0 */
    uint8_t unk_3e1[3];
    float face_to;                        /* +0x3E4 */
    float face;                           /* +0x3E8 the head's yaw */
    uint8_t unk_3ec[4];
    void *tex[16];                        /* +0x3F0 data\image\flame\flame%03d.dds (0x4de640(…, 21, 1, 2, 0, 1)): the
                                           * spinning shots' textures (gxx.c); dropped by the destructor (list 0) */
    uint8_t debris_wait[0x64];            /* +0x430 by volume: whole sub-steps before its next debris */
    float glow_flat;                      /* +0x494 */
    uint8_t debris_done;                  /* +0x498 the first fading sub-step's dust burst made */
    uint8_t unk_499[3];
    int32_t fade_n;                       /* +0x49C sub-steps faded (pad cues at 0, 60 … 240 and 300) */
    gxx_mirror mirror;                    /* +0x4A0 the reflection's target (gxx_mirror's +0x160 here) */
} bs1_boss;

#if UINTPTR_MAX == 0xffffffffu && !defined(DE_GAME_YSF)   /* Felghana's records: the boss areas */
_Static_assert(__builtin_offsetof(bs1_boss, pos) == 0x50 && __builtin_offsetof(bs1_boss, coll) == 0xa0 &&
               __builtin_offsetof(bs1_boss, stats) == 0xd4 && __builtin_offsetof(bs1_boss, ctx) == 0x160 &&
               __builtin_offsetof(bs1_boss, refl) == 0x170 && __builtin_offsetof(bs1_boss, ctl) == 0x180, "bs1_boss");
_Static_assert(__builtin_offsetof(bs1_boss, alpha) == 0x2c0 && __builtin_offsetof(bs1_boss, scripted) == 0x2d8 &&
               __builtin_offsetof(bs1_boss, move_r) == 0x30c && __builtin_offsetof(bs1_boss, prev_state) == 0x320 &&
               __builtin_offsetof(bs1_boss, ribbons) == 0x33c && __builtin_offsetof(bs1_boss, part) == 0x350 &&
               __builtin_offsetof(bs1_boss, nodes) == 0x358 && __builtin_offsetof(bs1_boss, parts) == 0x3ac, "bs1_boss");
_Static_assert(__builtin_offsetof(bs1_boss, death_se) == 0x3e0 && __builtin_offsetof(bs1_boss, face) == 0x3e8 &&
               __builtin_offsetof(bs1_boss, debris_wait) == 0x430 && __builtin_offsetof(bs1_boss, glow_flat) == 0x494 &&
               __builtin_offsetof(bs1_boss, fade_n) == 0x49c && __builtin_offsetof(bs1_boss, mirror) == 0x4a0, "bs1_boss");
_Static_assert(__builtin_offsetof(bs1_boss, mdl) == 0x160 && __builtin_offsetof(bs1_boss, ctl2) == 0x220 &&
               __builtin_offsetof(bs1_boss, nvol) == 0x354 && __builtin_offsetof(bs1_boss, contact) == 0x35c &&
               __builtin_offsetof(bs1_boss, tex) == 0x3f0 && __builtin_offsetof(bs1_boss, mirror.tex) == 0x4e0, "bs1_boss");
#endif

typedef struct bs1_spin_spec {             /* 0x4b7460's spec (10 dwords, the caller's stack) */
    float at[3];                          /* +0x00 */
    float ang, speed, vy;                 /* +0x0C its heading (cos → vel x, sin → vel z), × speed; vel y */
    float rot, spin, scale;               /* +0x18 → gxx_spin angle, spin, scale */
    uint32_t id;                          /* +0x24 → +0x164 and the hit's id */
} bs1_spin_spec;

typedef struct bs1_refs {                  /* retail addresses in the comments (also g_ps 0x5799d0: difficulty, stats.max_hp /
                                           * hp; g_pacer_cfg 0x56a030 step; g_view eye 0x5daa98; g_rspecial seq 0x5e27b4;
                                           * g_hud.objs[2] 0x567788; g_gobj's pools 0x559d38) */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 */
    const uint8_t *follow;                /* 0x578c00 */
    gplayer *const *players;              /* 0x578a80 [3] */
    const int32_t *alt_on;                /* 0x579cdc non-zero: it faces actor sid 90 when there is one */
    int32_t *boss_on;                     /* 0x579c5c the fight latched (the player inside the arena) */
    const int32_t *ta_on;                 /* 0x579cf0 time attack */
    int32_t *ta_run;                      /* 0x579cf4 its clock runs (cleared at the death) */
    int32_t *ta_done;                     /* 0x579d60 the stage cleared */
    float *shake_y;                       /* 0x579964 gvisit.shake_amp[1] */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake */
    uint32_t *atk_seq;                    /* 0x5a0ae8 the attacks' sequence */
    uint32_t *xx_live;                    /* 0x5b8fa8 [by sub] the live GoXx ([15] the spinning shots) */
    const uint8_t *const *stat_recs;      /* 0x578a98 → 64-byte stat records by kind (0x446af0) */
    const gestat_curve *curve;            /* 0x578ac0 (exp[2] 0x578ae0: the Exp at level 1 / 60) */
    const float *up;                      /* .data 0x569a88 [3] (0, 1, 0) */
    void (*cb_body)(drawrec *r, uint32_t arg);     /* the records' callbacks: 0x46f900 (ractor.c boss1_draw), */
    void (*cb_part)(drawrec *r, uint32_t arg);     /* 0x46fa20 (boss1_part_draw), */
    void (*cb_ribbon)(drawrec *r, uint32_t arg);   /* 0x4bb280 (rfx.c fx_ribbon_draw) */
    /* the constructor / set-up / destructor (atk_seq above is also the constructor's id sequence) */
    const gobj_vt *vt;                    /* .rdata 0x5316a4 GoBoss1's vtable (0x426bf0, 0x46fa90, 0x4700a0) */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the set-up: mirror.tex) */
    const int32_t *load_code;             /* 0x5e64cc the status a failed model load reports (rterror.h rt_format) */
    float *light;                         /* 0x57a1a4 [4] set to (0.27450982 × 3, 1) with DP3Bump (the set-up) */
    uint32_t *cam_base;                   /* 0x5a0ae4 the camera regions in use before the set-up's two (gcams.n) */
    const char *const *models;            /* .rdata 0x5318a0 [5] boss1.ymo, boss1_e.ymo, bs01_00.ymo, bs01_01.ymo,
                                           * boss1_l.ymo (data\enemy\boss1\) */
    const uint16_t *sounds;               /* .rdata 0x531820 [13] (105, 101, 104, 102, 103, 265, 264, 269, 291, 268, 301,
                                           * 266, 270): preloaded */
} bs1_refs;
extern bs1_refs g_bs1;

/* .rdata tables (the port's copies; rhost checks them = retail) */
extern const uint32_t g_bs1_diff_tab[23];  /* .rdata 0x530c34..0x530c8c: 0x446af0's overlapping by-difficulty factors */
extern const int8_t g_bs1_vol_tab[32];     /* .rdata 0x5317c8: [0] the chains' volumes (12), [12] the chained parts (4),
                                           * [16] the parts' volumes (13) */
extern const uint8_t g_bs1_face_tab[16];   /* .rdata 0x531814 by motion: 1 face the player, 2 face −π/2 */

typedef void *bs1_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                       const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12) */
typedef int32_t bs1_decal_fn(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind);
                                          /* 0x431990 (gshadow.c shadow_decal; cdecl) */
typedef struct bs1_calls {                 /* one per retail call site: the CRT's pow, and the ported callees with retail gates of
                                           * their own (rhost gives them the entry a retail call would: site ESP = the caller's
                                           * entry ESP − depth, tools/ida/spdelta.py) */
    double (*pow)(double x, double y);    /* 0x42e7ee → 0x4fa9e0 (__CIpow: st1 x = 2, st0 y; crtm.c crt_ci_pow) in 0x42e7d0 at
                                           * depth 0 (its entry: 0x446af0's site 0x446b69 at depth 0x14; 0x446af0's entry:
                                           * 0x4b7460's 0x4b74fd / 0x4b7519 at 0x10; 0x4b7460's: 0x4700a0's 0x47124d at 0xe8) */
    bs1_fx_fn *fx_debris;                  /* 0x471a04 → 0x429a20 (depth 0x114): the debris (0x40) */
    bs1_fx_fn *fx_dust;                    /* 0x471b57 → 0x429a20 (0x114): the first fade's dust (148 / 149) */
    bs1_decal_fn *decal_refl;              /* 0x471f7b → 0x431990 (0xfc): the shadow beside the reflection */
    bs1_decal_fn *decal_l;                 /* 0x4720ab → 0x431990 (0xfc): the left arm's */
    bs1_decal_fn *decal_r;                 /* 0x47211a → 0x431990 (0xfc): the right arm's */
    /* the set-up 0x472170 (frame: push ebp; and esp, ~7; SEH; sub esp, 9C8h; /GS; 3 pushes; /GS — depths below the aligned
     * base ((entry − 4) & ~7), spdelta.py) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x472239 → 0x4e8b10 (thiscall on +0x180, retn 8:
                                           * (ctx[0], 13); depth 0x9ec) */
    void (*anim_init2)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);  /* 0x472280 → 0x4e8b10 (thiscall on +0x220, retn 8:
                                           * (ctx[1], 13); depth 0x9ec) */
    void (*rib_init)(rfx_ribbon *e, uint32_t n, uint32_t tex, int32_t c);   /* 0x472880 → 0x4bafc0 (thiscall, retn 0Ch:
                                           * (13, 18, −1) — n 13 segments, texture 18; its new[]s and 0x4bae50; depth 0x9f0;
                                           * × 3) */
    int32_t (*target)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x47290c → 0x4b9e00
                                           * (thiscall on +0x4A0, retn 18h: (512, 512, 16, 16, 0.01, 128); HRESULT; depth
                                           * 0x9fc) */
    /* the destructor 0x46f710 (frame: SEH, sub esp, 8, 4 pushes, the cookie) */
    void (*release)(void *res, int32_t list);   /* 0x46f7a9 (the 5 models, list 1) / 0x46f7cd (the 16 textures, list 0) →
                                           * 0x4dc450 (gcache.c rc_release: its own gates; cdecl; depth 0x30 both) */
    void (*mirror_free)(gxx_mirror *m);   /* 0x46f816 → 0x4b9cc0 (thiscall on +0x4A0; depth 0x28) */
    void (*mirror_free2)(gxx_mirror *m);  /* 0x46f822 → 0x4b9cc0 (the member's own destructor, inlined; depth 0x28) */
    void (*ctls_free)(ranim_ctl *first, uint32_t stride, int32_t n);   /* 0x46f847 → 0x4fb2c2 (the CRT's `eh vector destructor
                                           * iterator', stdcall: (&ctl, 0xA0, 2, 0x46f600: a jmp to 0x4e85a0) — the controllers'
                                           * destructor 0x4e85a0, ctl2 then ctl; depth 0x38 with its 4 arguments) */
} bs1_calls;
extern bs1_calls g_bs1_calls;

#include "gboss2.h"                       /* mirror_pass 0x4ba010, boss_award 0x46c9e0 */

void boss1_update(bs1_boss *b);            /* FUN_004700a0 (thiscall: GoBoss1's vf8) */
void boss1_think(bs1_boss *b);             /* FUN_0046fbc0 (thiscall) */
gcoll *boss1_coll(bs1_boss *b, int32_t i); /* FUN_0046f4c0 (thiscall, retn 4; EAX) */
void stats_by_kind(int32_t k, pstats *s); /* FUN_00446af0 (cdecl; EAX junk, unread by its callers here) */
float stat_k_scale(float v, float k);     /* FUN_0042e7d0 (cdecl; st0) */
void xx_spin_setup(gxx *x, const bs1_spin_spec *s);   /* FUN_004b7460 (thiscall, retn 4: sub 15; EAX pos z's bits, unread) */
void ribbon_shift(rfx_ribbon *e);         /* FUN_004bb070 (thiscall; EAX junk, unread) */
void ribbon_head(rfx_ribbon *e, const float *a, const float *b, const float *c);   /* FUN_004bb120 (thiscall, retn 0Ch; EAX
                                           * verts, unread) */
float *ribbon_center(const rfx_ribbon *e, float *out);   /* FUN_004bb230 (thiscall, retn 4; EAX out) */
D3DMATRIX *model_node_world(void *model, const char *name);   /* FUN_004e6850 (thiscall, retn 4; EAX: NULL when none) */
void xx_pool_free(void *o);               /* FUN_00403a60 (cdecl: GoXx's pool free — retail's catch only) */
void boss1_setup(bs1_boss *b);             /* FUN_00472170 (thiscall; EAX the last 0x443270's: unread by 0x4967a0) */
void *boss1_parts_new(void *m);            /* FUN_0046fab0 (thiscall on +0x160: the member's constructor; EAX m) */
bs1_boss *boss1_new(void *o);              /* FUN_0046fb10 (thiscall: the constructor; EAX o) */
void boss1_dtor(bs1_boss *b);              /* FUN_0046f710 (thiscall) */
gobj *boss1_delete(gobj *o, int32_t flags);   /* FUN_0046fa90 (thiscall, retn 4: the scalar deleting destructor; EAX o) */
rfx_ribbon *ribbon_new(rfx_ribbon *e);    /* FUN_004baf60 (thiscall: the ribbon's constructor; EAX e) */
void ribbon_free(rfx_ribbon *e);          /* FUN_004baf80 (thiscall: its destructor — its two new[]s freed) */
