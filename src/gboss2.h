/* gboss2.h — GoBoss2 (Zonplas, the second boss; leg-04b): its virtual update 0x473600 (slot 2), the attack's target pick
 * 0x473240, its set-up 0x472c60 (the script layer 0x4967a0 runs it right after the constructor 0x473180), the radial blur's
 * centre from a world point 0x4dd8d0, the fsin / fcos thunks 0x472a20 / 0x472a30; and two helpers several bosses share: a
 * kill's Exp and gold award 0x46c9e0 and the mirror pass 0x4ba010 (a model drawn from below into a mirror's target).
 *
 * The update: a scripted mode (+0x228 = 1: the script's motion, alpha, path, turn, effect; its landing at frame 90) or the
 * fight (+0x228 = 0): the weak spot (a sub-16 GoXx, +0x2D4) follows the body's first volume, its damage taken comes off the
 * HP; the HP under 1 kills it (the award, the camera released); idle (+0x220 = 0) it picks its next attack by its HP
 * fraction (RNG: 1–4 draws by band, a third 3 in a row turned into 1 / 2) and where to go (0x473240), walks there turning
 * (0.0001 a whole sub-step faster), then plays the attack: 1 / 2 a slam (one shot of 69 and 20 of 78, the shake), 6 a spray
 * of 180s (frames 151..359, every third), 7 a fan of 77s (frames 35..57, denser with less HP); dying it rises, spins and
 * bursts. Then its frame (yaw + π/2, at pos). Drawing: the camera's terms (+0x30C dist / +0x314 pitch, eased), a type-0
 * record (0x473090) when its sphere is in view, the mirror pass, the shadow (a decal, else a blob).
 *
 * Retail globals behind pointers (bs2_refs; ported ones through their own headers: g_crandom, g_ps, g_view, g_scene, g_rd,
 * g_pacer_cfg, g_identity, g_rspecial, g_dp3bump, g_gobj); every unported callee — and every ported one whose port has retail
 * call gates of its own (fx_spawn, xx_projectile, shadow_decal, exp_award, ps_update) — through bs2_calls, one pointer per
 * retail call site (depth = tools/ida/spdelta.py's ESP depth at the call; 0x473600's frame is `push ebp; and esp, ~0Fh; sub
 * esp, 124h; 3 pushes`, its depths below the aligned base ((entry − 4) & ~0xF)). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rfx.h"
#include "rmesh.h"

struct rhud;

typedef struct bs2_boss {                  /* GoBoss2 (its pool GP_BOSS2; gregion.h gboss2 is the camera's view of it) */
    uint8_t unk_000[0x14];
    int32_t hud_id;                       /* +0x014 the HUD's owner (hud_set) */
    uint8_t unk_018[8];
    union {
        D3DMATRIX xform;                  /* +0x020 its frame: yaw + π/2 at pos (the draws', the effects' parent) */
        struct {
            uint8_t unk_020[0x30];
            float pos[3];                 /* +0x050 (GoBase's: the frame's translation row) */
        };
    };
    D3DMATRIX local;                      /* +0x060 the scripted turn's rotation (D3DXMatrixRotationY), the pose's local */
    gcoll coll;                           /* +0x0A0 its first volume (0x88, mask 3), chained to vols */
    uint32_t ncontact;                    /* +0x0CC 10 */
    gcontact *contacts;                   /* +0x0D0 → +0x284 */
    pstats stats;                         /* +0x0D4 max_hp / hp / …, exp +0xE8, gold +0xFC, level +0x100 */
    uint8_t unk_108[0x58];
    union {
        rmesh_ctx *ctx[2];                /* +0x160 boss2.ymo, boss2_l.ymo (0x4e7f80) */
        void *res[3];                     /* +0x160 the destructor drops three (list 1; [2] +0x168: nothing sets it here) */
    };
    uint8_t unk_16c[4];
    ranim_ctl ctl;                        /* +0x170 (0x4e8b10(ctx[0], 13)): ctl.t +0x1E0, ctl.flags +0x200 */
    float alpha;                          /* +0x210 1 at the set-up; above 0.5 the motion's key 0 / 113 sound 108 */
    float s_yaw;                          /* +0x214 the scripted turn's angle */
    float flash;                          /* +0x218 down 0.075 × dt a whole sub-step, to 0 */
    float hud_hp;                         /* +0x21C the HP the HUD last got */
    int32_t act;                          /* +0x220 the motion / attack: 0 idle, 1 2 slams, 3 walk, 4 5 arrive, 6 spray, 7 fan */
    uint8_t unk_224[4];
    int32_t scripted;                     /* +0x228 (gboss2.unk_228) 1: the script drives it */
    int32_t s_act, s_blend;               /* +0x22C the script's motion: anim_set(s_act, s_blend, s_ofs, s_stop) when act */
    uint32_t s_ofs, s_stop;               /* +0x234    differs */
    float s_alpha_rate, s_alpha;          /* +0x23C alpha toward s_alpha by rate × dt (rate ≥ 1: at once) */
    float s_to[3];                        /* +0x244 the scripted path: pos += s_vel × dt while s_r (until within s_r of s_to) */
    float s_vel[3];                       /* +0x250 */
    float s_r;                            /* +0x25C */
    float s_yaw_to, s_yaw_rate;           /* +0x260 s_yaw turned toward s_yaw_to (0x4e5c00) by rate × dt */
    uint8_t unk_268[4];
    int32_t s_fx;                         /* +0x26C an effect id the script asks for (attached to the frame, then 0) */
    int32_t face_prev, face;              /* +0x270 the face's cross-fade: from face_prev to face by face_t (+0.03 × dt) */
    float face_t;                         /* +0x278 */
    uint32_t nvol;                        /* +0x27C ctx[0]'s points: its volumes */
    gcoll *vols;                          /* +0x280 new[] nvol − 1 more, chained after coll */
    gcontact contact[10];                 /* +0x284 */
    gxx *spot;                            /* +0x2D4 the weak spot (sub 16, boss 1: 0x4b75f0) */
    int32_t t;                            /* +0x2D8 frames in act (a whole sub-step) */
    float to[3];                          /* +0x2DC where it walks */
    float speed;                          /* +0x2E8 0.23333333 */
    float yaw, yaw_to, yaw_rate;          /* +0x2EC (3π/2, 3π/2, π/60 at the set-up) */
    int32_t next;                         /* +0x2F8 the attack picked (0..4: 0x473240's target; 1 2 slams, 3 spray, 4 fan) */
    int32_t arrived;                      /* +0x2FC */
    int32_t wait;                         /* +0x300 idle frames before the next pick (.data 0x567ee0[next] × the HP fraction) */
    uint8_t dead;                         /* +0x304 the kill handled */
    uint8_t unk_305[3];
    int32_t die_t;                        /* +0x308 frames since the HP went under 1 (pad cues at 0, 60, 120) */
    float dist, dist_to, pitch, pitch_to; /* +0x30C the camera's terms (gboss2.dist / .pitch), eased to their targets */
    uint8_t cam_init;                     /* +0x31C */
    uint8_t unk_31d[3];
    int32_t hist[2];                      /* +0x320 the last two picks (−1 at the set-up) */
    int32_t hist_i;                       /* +0x328 */
    int32_t snd_key;                      /* +0x32C sound 108 played at this key 0 / 113 */
    uint8_t face_stop;                    /* +0x330 act 7's face cycle ran past 3 */
    uint8_t burst[36];                    /* +0x331 a volume's dying burst done (retail reads [i] before testing i < 36) */
    uint8_t unk_355[0x4b];
    gxx_mirror mirror;                    /* +0x3A0 its render target (0x4b9e00: 512 × 512); its first 64 bytes the pass's
                                           * projection (0x4ba010's `this`), tex +0x3E0 */
} bs2_boss;

#if UINTPTR_MAX == 0xffffffffu && !defined(DE_GAME_YSF)   /* Felghana's records: the boss areas */
_Static_assert(__builtin_offsetof(bs2_boss, xform) == 0x20 && __builtin_offsetof(bs2_boss, local) == 0x60 &&
               __builtin_offsetof(bs2_boss, coll) == 0xa0 && __builtin_offsetof(bs2_boss, stats) == 0xd4 &&
               __builtin_offsetof(bs2_boss, ctx) == 0x160 && __builtin_offsetof(bs2_boss, ctl) == 0x170, "bs2_boss");
_Static_assert(__builtin_offsetof(bs2_boss, alpha) == 0x210 && __builtin_offsetof(bs2_boss, act) == 0x220 &&
               __builtin_offsetof(bs2_boss, scripted) == 0x228 && __builtin_offsetof(bs2_boss, s_r) == 0x25c &&
               __builtin_offsetof(bs2_boss, s_fx) == 0x26c && __builtin_offsetof(bs2_boss, face_t) == 0x278, "bs2_boss");
_Static_assert(__builtin_offsetof(bs2_boss, contact) == 0x284 && __builtin_offsetof(bs2_boss, spot) == 0x2d4 &&
               __builtin_offsetof(bs2_boss, to) == 0x2dc && __builtin_offsetof(bs2_boss, yaw) == 0x2ec &&
               __builtin_offsetof(bs2_boss, next) == 0x2f8 && __builtin_offsetof(bs2_boss, die_t) == 0x308, "bs2_boss");
_Static_assert(__builtin_offsetof(bs2_boss, dist) == 0x30c && __builtin_offsetof(bs2_boss, cam_init) == 0x31c &&
               __builtin_offsetof(bs2_boss, hist) == 0x320 && __builtin_offsetof(bs2_boss, face_stop) == 0x330 &&
               __builtin_offsetof(bs2_boss, burst) == 0x331 && __builtin_offsetof(bs2_boss, mirror) == 0x3a0, "bs2_boss");
_Static_assert(__builtin_offsetof(bs2_boss, mirror.tex) == 0x3e0 && __builtin_offsetof(bs2_boss, res) == 0x160 &&
               __builtin_offsetof(bs2_boss, vols) == 0x280, "bs2_boss");
#endif

typedef struct bs2_refs {                  /* retail addresses in the comments */
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 a whole sub-step */
    const uint8_t *follow;                /* 0x578c00 this sub-step draws */
    struct gplayer *const *players;       /* 0x578a80 [3]: [0] the player */
    struct rhud *hud;                     /* 0x567788 the boss's HUD object (rhud.h; hud_set) */
    int32_t *ta_run;                      /* 0x579cf4 the time attack's clock runs (0 at the kill) */
    int32_t *won;                         /* 0x579dfc 1 at the kill (the player alive) */
    int32_t *boss_on;                     /* 0x579c5c a boss fight (1 at the set-up, 0 at the kill) */
    const int32_t *ta_on;                 /* 0x579cf0 time attack: no award (0x46c9e0) */
    const int32_t *difficulty;            /* 0x579c2c pstate.difficulty: act 7's 77s' f19 */
    float *shake_amp;                     /* 0x579960 [3] gvisit.shake_amp */
    int32_t *shake_n;                     /* 0x579978 gvisit.unk_978: frames of shake */
    float *blur, *blur_rate;              /* 0x579950 / 0x579954 the radial blur (gupdate.h) */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the set-up: mirror.tex) */
    const int32_t *load_code;             /* 0x5e64cc the status a failed model load reports (rterror.h rt_format) */
    float *light;                         /* 0x57a1a4 [4] set to (0.27450982 × 3, 1) with DP3Bump (the set-up) */
    uint32_t *guard_a;                    /* 0x5a0afc bit 0: 0x473240's centre set (a function static's guard) */
    float *centre;                        /* 0x5a0af0 [3] (0, 0, 3): the arena's centre */
    uint32_t *guard_m;                    /* 0x5b9148 bit 0: 0x4ba010's up vectors set */
    float *up_x, *up_z;                   /* 0x5b9130 [3] (−1, 0, 0) / 0x5b913c [3] (0, 0, −1) */
    const float *up;                      /* .data 0x569a88 (0, 1, 0) */
    const float *fwd;                     /* .data 0x569aac (0, 0, −1) */
    const uint32_t *wait_tab;             /* .data 0x567ee0 [5] (30, 4, 4, 200, 400): idle frames by pick, × the HP fraction */
    const uint16_t *fan_life;             /* .rdata 0x531a34 [3] (360, 320, 280): act 7's 77s' f19, by difficulty */
    const char *const *models;            /* .rdata 0x531994 [2] "data\enemy\boss2\boss2.ymo", "…\boss2_l.ymo" */
    const uint16_t *sounds;               /* .rdata 0x531960 [10] (112, 113, 109, 108, 101, 111, 110, 271, 296, 275) */
    void (*draw_cb)(drawrec *r, uint32_t arg);   /* the type-0 record's callback: retail 0x473090 (GoBoss2's draw, not
                                           * ported) */
    uint32_t *seq;                        /* 0x5a0aec GoBoss2's id sequence (the constructor's) */
    const gobj_vt *vt;                    /* .rdata 0x531954 GoBoss2's vtable (0x426bf0, 0x473110, 0x473600) */
} bs2_refs;
extern bs2_refs g_bs2;

typedef void *bs2_fx_fn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                       const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x429a20 (geffect.c
                                           * fx_spawn; cdecl, 12) */
typedef void *bs2_shot_fn(struct gplayer *owner, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz,
                         float f10, float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17,
                         float f18, float f19, float f20, float f21, float f22);   /* 0x4b1fd0 (gxxnew.c xx_projectile; cdecl,
                                           * 22) */
typedef struct bs2_calls {                 /* one per retail call site */
    bs2_fx_fn *fx_script;                  /* 0x473889 → 0x429a20 (the script's s_fx; depth 0x168) */
    bs2_fx_fn *fx_land;                    /* 0x473a2b → 0x429a20 (scripted landing: 69; depth 0x174) */
    bs2_fx_fn *fx_land78;                  /* 0x473aa9 → 0x429a20 (× 20: 78; depth 0x174) */
    bs2_fx_fn *fx_spray;                   /* 0x47478c → 0x429a20 (act 6 at frame 60: 66; depth 0x180) */
    bs2_fx_fn *fx_burst;                   /* 0x47502e → 0x429a20 (dying: a volume's 64; depth 0x174) */
    bs2_shot_fn *shot_slam;                /* 0x474353 → 0x4b1fd0 (act 1 / 2: 69; depth 0x1a8) */
    bs2_shot_fn *shot_slam78;              /* 0x474456 → 0x4b1fd0 (× 20: 78; depth 0x1a8) */
    bs2_shot_fn *shot_fan;                 /* 0x4746ec → 0x4b1fd0 (act 7: 77, no owner; depth 0x1a8) */
    bs2_shot_fn *shot_spray;               /* 0x474a91 → 0x4b1fd0 (act 6: 180; depth 0x1b4) */
    int32_t (*decal)(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind);
                                          /* 0x4753e8 → 0x431990 (gshadow.c shadow_decal; cdecl; depth 0x168) */
    float (*exp)(float exp, int32_t plv, int32_t tlv);   /* 0x46ca11 (in 0x46c9e0) → 0x46c980 (gdamage.c exp_award; cdecl,
                                           * st0; depth 0x14 from 0x46c9e0's entry) */
    void (*stats)(void);                  /* 0x46ca2c (in 0x46c9e0) → 0x42ecf0 (pstats.c ps_update; depth 0x8) */
    /* the set-up 0x472c60 (frame: push ebp; and esp, ~7; SEH; sub esp, 568h; /GS; 3 pushes; /GS — depths from spdelta.py) */
    rmesh_ctx *(*model)(const char *path, int32_t a, int32_t b);   /* 0x472cbc → 0x4e7f80 (cdecl: (path, 1, 2); EAX the
                                           * model's context, 0: none; depth 0x590; one site for both) */
    void (*model_flags)(rmesh_ctx *ctx);  /* 0x472cdd → 0x4e6870 (thiscall: its materials' flags |= 0x100000; depth 0x584) */
    void (*stats_init)(int32_t a, pstats *s);   /* 0x472cf9 → 0x446af0 (cdecl: (1, &stats); depth 0x58c) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x472d81 → 0x4e8b10 (thiscall, retn 8: (ctx[0],
                                           * 13); depth 0x58c) */
    int32_t (*target)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x472fe1 → 0x4b9e00
                                           * (thiscall on +0x3A0, retn 18h: (512, 512, 16, 16, 0.01, 128); HRESULT; depth
                                           * 0x59c) */
    /* the destructor 0x472ae0 (frame: SEH, sub esp, 8, 4 pushes, the cookie) */
    void (*release)(void *res, int32_t list);   /* 0x472b55 → 0x4dc450 (gcache.c rc_release: its own gates; cdecl; × 3,
                                           * list 1; depth 0x30) */
    void (*mirror_free)(gxx_mirror *m);   /* 0x472b96 → 0x4b9cc0 (thiscall on +0x3A0; depth 0x28) */
    void (*mirror_free2)(gxx_mirror *m);  /* 0x472ba2 → 0x4b9cc0 (the member's own destructor, inlined; depth 0x28) */
    void (*ctl_free)(ranim_ctl *c);       /* 0x472bba → 0x4e85a0 (thiscall on +0x170: the controller's destructor — the
                                           * member's 0x472a90 inlined; depth 0x28) */
    /* the member's destructor 0x472a90 (frame: SEH, push ecx, the cookie; only the constructor's unwinding reaches it) */
    void (*parts_ctl_free)(ranim_ctl *c);   /* 0x472ac0 → 0x4e85a0 (thiscall on the member's +0x10; depth 0x14) */
} bs2_calls;
extern bs2_calls g_bs2_calls;

void boss2_update(bs2_boss *o);            /* FUN_00473600 (thiscall: GoBoss2's vtable slot 2) */
void boss2_pick_target(bs2_boss *o);       /* FUN_00473240 (thiscall) */
void boss2_setup(bs2_boss *o);             /* FUN_00472c60 (thiscall; EAX the last 0x443270's: unread by 0x4967a0) */
bs2_boss *boss2_new(void *o);              /* FUN_00473180 (thiscall: the constructor; EAX o) */
void boss2_parts_dtor(void *m);            /* FUN_00472a90 (thiscall on +0x160: the member's destructor; EAX 0x4e85a0's) */
void boss2_dtor(bs2_boss *o);              /* FUN_00472ae0 (thiscall; EAX 0x4e85a0's, unread) */
gobj *boss2_delete(gobj *o, int32_t flags);   /* FUN_00473110 (thiscall, retn 4: the scalar deleting destructor; EAX o) */
void blur_centre_at(const float *p);      /* FUN_004dd8d0 (cdecl) */
long double boss2_fsin(float x);          /* FUN_00472a20 (stdcall, retn 4; st0) */
long double boss2_fcos(float x);          /* FUN_00472a30 (stdcall, retn 4; st0) */
void boss_award(const pstats *s);         /* FUN_0046c9e0 (cdecl; tail-jumps 0x46c880: EAX gold_add's AL, unread) */
void mirror_pass(const D3DMATRIX *proj, rmesh_ctx *ctx, const float *at, float h, int32_t up_x, const float *up);
                                          /* FUN_004ba010 (thiscall on proj, retn 14h; EAX a stack address: unread) */
