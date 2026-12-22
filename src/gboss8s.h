/* gboss8s.h — GoBoss8 (the Ark of Napishtim, map 206 "Sacred Fight" — leg-17b): its set-up 0x487e70 (the script layer
 * 0x4967a0 runs it right after the constructor wrapper 0x48b0f0), the members' constructor 0x48b090 / destructor 0x487c90,
 * the destructor 0x487cf0 and the deleting one 0x48b070 (vtable 0x53308c slot 1), the draw 0x48af40 (a draw record's
 * callback: the update 0x48ce10 registers it) and the script's command entry 0x495b30. The update / AI / pose are other
 * modules' (gboss8.c, gboss8a.c, gboss8m.c); this header holds the object's layout as the set-up builds it.
 *
 * The object (pool GP_BOSS8 0x559e58; 0x30C0 bytes: the constructor zeroes +0x160..+0x30BF): 34 models / parts. Model 0
 * the Ark's body (boss8.ymo), 1..3 the three orbs (boss8p_b / _r / _g.ymo: phase 1, each hurt only by its own sword),
 * 4..6 the orbs' rings (boss8r_b / _r / _g), 7..10 boss8_opt00, 11..32 boss8_opt01, 33 the body again (boss8.ymo: the core
 * of phase 2). Each part k has a GoXx sub 16 (boss 7: GoXx's hit volumes) at parts[k] carrying the boss's stats; all but
 * the orbs 1..3 are quiet (DEF 999, their part stats' max HP / HP 0, not live). The orbs' DEF = the boss's − 35 (265),
 * kept at orb_def[]; their HP = the boss's, the boss's own HP their sum (phase 1 = 3 × 1000). Three effects (95 / 96 / 97 at
 * 0x5a1330..) follow the orbs through the matrices at 0x5a1c20 (scale fx_scale[j]).
 *
 * Retail globals behind pointers (bs8s_refs); ported callees through their own headers (g_gobj, g_fxnew, g_rd, g_dp3bump,
 * g_identity); the ones with retail call gates of their own (fx_spawn, rc_release, boss_script_cmd, anim_ctl_init, the
 * CRT's eh vector destructor iterator) through bs8s_calls, one pointer per retail call site. The set-up aligns its frame
 * to 8 (its depths are below the aligned base). */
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

#define BS8_NPARTS 34

typedef struct bs8_boss {                   /* GoBoss8 (pool GP_BOSS8; 0x30C0 bytes) */
    uint8_t unk_000[0x14];
    int32_t hud_id;                       /* +0x014 */
    uint8_t unk_018[8];
    union {
        D3DMATRIX xform;                  /* +0x020 */
        struct {
            uint8_t unk_020[0x30];
            float pos[3];                 /* +0x050 */
        };
    };
    D3DMATRIX local;                      /* +0x060 */
    gcoll coll;                           /* +0x0A0 the first volume (0x88, mask 3), chained to vols */
    uint32_t ncontact;                    /* +0x0CC 10 */
    gcontact *contacts;                   /* +0x0D0 → contact */
    pstats stats;                         /* +0x0D4 0x446af0(8): STR 300, DEF 300; HP = the live orbs' sum (set-up: 0 + 3 orbs) */
    uint8_t unk_108[0x58];
    D3DMATRIX mtx[BS8_NPARTS];            /* +0x160 each part's world (the draw's pose) */
    rmesh_ctx *ctx[BS8_NPARTS];           /* +0x9E0 the parts' models (0..10 materials flagged) */
    uint8_t unk_a68[8];
    ranim_ctl ctl[BS8_NPARTS];            /* +0xA70 their controllers (motion 13 slots) */
    float one_1fb0;                       /* +0x1FB0 1 */
    float unk_1fb4;
    float flash;                          /* +0x1FB8 the draw's c23 (0x4d8fc0) while non-zero */
    float f_1fbc;                         /* +0x1FBC 0 */
    uint32_t unk_1fc0;
    int32_t act[BS8_NPARTS];              /* +0x1FC4 each controller's motion (0) */
    uint32_t part_id[BS8_NPARTS];         /* +0x204C (++0x5a1320 & 0xFFFFFF) | 0x08000000 each */
    wg_bqueue queue;                      /* +0x20D4 the script's queue (0x495b30) */
    uint32_t unk_211c;
    uint32_t nvol;                        /* +0x2120 the body's attachment points */
    gcoll *vols;                          /* +0x2124 nvol − 1 more (new[]; the destructor never frees them) */
    gcontact contact[10];                 /* +0x2128 */
    gxx *parts[BS8_NPARTS];               /* +0x2178 the GoXx sub 16 per part */
    pstats part_stats[BS8_NPARTS];        /* +0x2200 the boss's stats copied (quiet parts: max HP / HP 0; orbs: HP the boss's) */
    float orb_def[3];                     /* +0x28E8 the orbs' DEF (the boss's − 35) */
    int32_t i_28f4;                       /* +0x28F4 0 */
    int32_t state;                        /* +0x28F8 0 intro → 1 → 2–3 the transition → 4 → 5 dying */
    uint32_t unk_28fc;
    int32_t i_2900;                       /* +0x2900 1 */
    int32_t i_2904;                       /* +0x2904 0 */
    float f_2908[BS8_NPARTS];             /* +0x2908 0 */
    float ang[BS8_NPARTS];                /* +0x2990 0, 0, 2π/3, 4π/3, then 0: the orbs' places on the ring */
    float f_2a18[BS8_NPARTS];             /* +0x2A18 0 */
    int32_t i_2aa0[BS8_NPARTS];           /* +0x2AA0 0 */
    float alpha[BS8_NPARTS];              /* +0x2B28 each part's alpha (the draw: ctx->alpha) 1 */
    uint8_t unk_2bb0[0xc];
    float fx_scale[3];                    /* +0x2BBC the orbs' effects' scale 1 */
    uint8_t live[BS8_NPARTS];             /* +0x2BC8 1: the part is hit (the orbs) */
    uint8_t unk_2bea[2];
    float glow[BS8_NPARTS];               /* +0x2BEC each part's glow: c23 (vs const 23 = it ×4) around its draw (0..32) */
    int32_t i_2c74, i_2c78;               /* +0x2C74 0 */
    float f_2c7c[4];                      /* +0x2C7C 0 */
    uint8_t unk_2c8c[0x10];
    float f_2c9c[22];                     /* +0x2C9C 10 (0..7), 1000 (8..15), 3000 (16..21) */
    float f_2cf4[22];                     /* +0x2CF4 0 */
    uint8_t unk_2d4c[0x210];
    float f_2f5c[22];                     /* +0x2F5C 0.01 */
    uint8_t unk_2fb4[0x5c];
    float f_3010[8];                      /* +0x3010 0 */
    uint8_t unk_3030[0x60];
    float f_3090[4];                      /* +0x3090 0.1 */
    uint8_t unk_30a0[0x20];
} bs8_boss;
#if UINTPTR_MAX == 0xffffffffu && !defined(DE_GAME_YSF)   /* Felghana's records: the boss areas */
_Static_assert(sizeof(bs8_boss) == 0x30c0 && __builtin_offsetof(bs8_boss, stats) == 0xd4 &&
               __builtin_offsetof(bs8_boss, mtx) == 0x160 && __builtin_offsetof(bs8_boss, ctx) == 0x9e0 &&
               __builtin_offsetof(bs8_boss, ctl) == 0xa70 && __builtin_offsetof(bs8_boss, one_1fb0) == 0x1fb0 &&
               __builtin_offsetof(bs8_boss, act) == 0x1fc4 && __builtin_offsetof(bs8_boss, part_id) == 0x204c &&
               __builtin_offsetof(bs8_boss, queue) == 0x20d4 && __builtin_offsetof(bs8_boss, nvol) == 0x2120 &&
               __builtin_offsetof(bs8_boss, contact) == 0x2128 && __builtin_offsetof(bs8_boss, parts) == 0x2178 &&
               __builtin_offsetof(bs8_boss, part_stats) == 0x2200 && __builtin_offsetof(bs8_boss, orb_def) == 0x28e8 &&
               __builtin_offsetof(bs8_boss, state) == 0x28f8 && __builtin_offsetof(bs8_boss, f_2908) == 0x2908 &&
               __builtin_offsetof(bs8_boss, ang) == 0x2990 && __builtin_offsetof(bs8_boss, i_2aa0) == 0x2aa0 &&
               __builtin_offsetof(bs8_boss, alpha) == 0x2b28 && __builtin_offsetof(bs8_boss, fx_scale) == 0x2bbc &&
               __builtin_offsetof(bs8_boss, live) == 0x2bc8 && __builtin_offsetof(bs8_boss, glow) == 0x2bec &&
               __builtin_offsetof(bs8_boss, f_2c9c) == 0x2c9c && __builtin_offsetof(bs8_boss, f_2cf4) == 0x2cf4 &&
               __builtin_offsetof(bs8_boss, f_2f5c) == 0x2f5c && __builtin_offsetof(bs8_boss, f_3010) == 0x3010 &&
               __builtin_offsetof(bs8_boss, f_3090) == 0x3090, "bs8_boss");
#endif

typedef struct bs8s_refs {                  /* retail globals */
    uint32_t *seq;                        /* 0x5a1320 GoBoss8's id sequence (also its parts' ids) */
    int32_t *fx_on;                       /* 0x5a1330 [3] the orbs' effects */
    int32_t *g_5a133c, *g_5a1340;         /* 0x5a133c / 0x5a1340 0 */
    int32_t *g_5a1348;                    /* 0x5a1348 [60] 0 */
    float *fx_mtx;                        /* 0x5a1c20 [3][16] the effects' parents */
    float *fx_s3;                         /* 0x5a1438 [3][3] the effects' scales (1) */
    const int32_t *diff;                  /* 0x579c2c the difficulty (0 Normal, 1 Hard, 2 Nightmare: > 0 Hard and up) */
    const int32_t *load_code;             /* 0x5e64cc the model load's status */
    float *vs23;                          /* 0x569918 [4] the draw's c23 */
    const struct gobj_vt *vt;             /* .rdata 0x53308c */
} bs8s_refs;
extern bs8s_refs g_bs8s;

typedef struct bs8s_calls {
    struct mdl_ctx *(*model)(const char *name, int32_t flags, int32_t life);   /* 0x487ee6 → 0x4e7f80 (its own gates) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);     /* 0x488271 → 0x4e8b10 */
    void *(*fx_spawn)(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                      const void *stats, float h, float i, int32_t j, int32_t k, int32_t l);   /* 0x48892e → 0x429a20 */
    void (*release)(void *res, int32_t list);                           /* 0x487d40 → 0x4dc450 */
    void (*ctls_free)(ranim_ctl *first, uint32_t stride, int32_t n);    /* 0x487dbe → 0x4fb2c2 (0x46f600 each) */
    void (*parts_ctls_free)(ranim_ctl *first, uint32_t stride, int32_t n);   /* 0x487cd0 → 0x4fb2c2 (unwinding only) */
    void (*dtor)(bs8_boss *o);                                          /* 0x48b073 → 0x487cf0 */
    void (*queue)(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss);   /* 0x495b41 → 0x48d520 */
} bs8s_calls;
extern bs8s_calls g_bs8s_calls;

void boss8s_setup(bs8_boss *o);                         /* FUN_00487e70 (thiscall; EAX junk) */
void *boss8s_parts_new(void *m);                        /* FUN_0048b090 (thiscall; EAX m) */
void boss8s_parts_dtor(void *m);                        /* FUN_00487c90 (thiscall) */
bs8_boss *boss8s_new(void *o);                          /* FUN_0048b0f0 (thiscall; EAX o) */
void boss8s_dtor(bs8_boss *o);                          /* FUN_00487cf0 (thiscall) */
gobj *boss8s_delete(gobj *o, int32_t flags);            /* FUN_0048b070 (thiscall, retn 4; EAX o) */
uint8_t boss8s_draw(drawrec *r, bs8_boss *o);           /* FUN_0048af40 (cdecl; returns the flag it leaves in its 2nd
                                                         * argument's low byte) */
void boss8s_cmd(bs8_boss *o, const int32_t *d, uint32_t n);   /* FUN_00495b30 (thiscall, retn 8) */
