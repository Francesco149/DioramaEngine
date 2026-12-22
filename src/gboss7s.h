/* gboss7s.h — GoBoss7 (Galba-Roa, the dragon knight of map 199 — leg-17a; boss7.ymo the body, boss7_s.ymo its second
 * model (the draw's fade partner), boss7_l.ymo the mirror pose): its life cycle — the set-up 0x482310 (the script layer
 * 0x4967a0 runs it right after the constructor 0x482bd0), the constructor 0x482bd0 with the members' constructor 0x482b80,
 * the destructor 0x482130 with the members' destructor 0x4820e0 (its unwinding only), the deleting destructor 0x482b60
 * (vtable 0x532950 slot 1), the draw 0x482930 (the type-0 record's callback the update queues) and the script's command
 * entry 0x495af0. The update 0x4831c0 and its helpers are src/gboss7.c's (boss7_*); the device's lost / reset hooks for its
 * mirror (+0x800) are gdevice.c's boss7_tex_lost / boss7_tex_reset (0x481dd0 / 0x482090).
 *
 * The object (pool GP_BOSS7, 0x850 bytes): the GoBase head (0..0x15F: xform +0x20, local +0x60, coll +0xA0, the contacts
 * +0xCC / +0xD0, stats +0xD4), then the members from +0x160 (zeroed by the constructor up to +0x800):
 *   +0x1E0 ctx[3]       the three models (0x4e7f80(path, 1, 2), materials flagged: 0x4e6870 each)
 *   +0x1F0 ctl          ctx[0]'s motion controller (0x4e8b10(ctx[0], 13)); its t +0x260 is the draw's pose time
 *   +0x290 alpha        ctx[0]'s alpha (1 at the set-up)
 *   +0x298 glow         the draw's c23 (0x4d8fc0) while non-zero
 *   +0x2A0 act          the motion (0 at the set-up)
 *   +0x2A8 queue        the script's queue (wg_bqueue, 0x48d520 through 0x495af0)
 *   +0x2FC f_2fc        1 at the set-up
 *   +0x300 nvol, +0x304 vols   ctx[0]'s points: coll + new[] nvol − 1 more volumes, chained; the points' radii (+0x20),
 *                       the volumes 50, 61, 62, 69, 70 + 1.2
 *   +0x308 contact[10]
 *   +0x358 parts[6]     GoXx sub 16 (boss 6, r 0.5): 0 (1 volume) and 4 / 5 (8) take hits, 1 / 2 (9) / 3 (8) quiet DEF 999;
 *                       part 3's +0xDC + 20; each with the boss's stats, atk_add 1
 *   +0x370 0, +0x380 .rdata 0x53299c[difficulty] (0.1, 0.11666667, 0.13333334), +0x384 / +0x388 3π/2, +0x38C π/160,
 *   +0x394 0, +0x398 the phase (0; leg-17: 1 once the HP first hits 0), +0x3A8 (cos, 0, sin) of +0x384,
 *   +0x3C0 (0, 5, 10), +0x3CC (0, 2, −13)
 *   +0x464 alpha2       ctx[1]'s alpha (0 at the set-up); +0x468 (byte) non-zero: ctx[1] keeps its last pose
 *   +0x46C [200]        1.0 each; +0x78C 4
 *   +0x7B0 tex[16]      "data\image\flame\flame%03d.dds" (0x4de640(…, 25, 1, 2, 0, 1))
 *   +0x7F4 ribbons      new[] 3 (count cookie; 0x4baf60, then 0x4bafc0(13, 18, −1))
 *   +0x800 mirror       its 512 × 512 render target (0x4b9e00(16, 16, 0.01, 128)); tex +0x840 (→ 0x5e6190)
 *
 * Retail globals behind bs7s_refs; every ported callee whose port has retail call gates of its own (rc_release,
 * boss_script_cmd) and every gated one (0x4e8b10, 0x4bafc0, 0x4b9e00, 0x4b9cc0, 0x4e85a0) through bs7s_calls, one pointer
 * per retail call site. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "gcache.h"
#include "gmisc.h"
#include "gmodel.h"
#include "gobj.h"
#include "gregion.h"
#include "gxx.h"
#include "pstats.h"
#include "ranimstep.h"
#include "rfx.h"
#include "rmesh.h"


typedef struct bs7s_boss {                  /* GoBoss7 (pool GP_BOSS7; 0x850 bytes) */
    uint8_t unk_000[0x20];
    D3DMATRIX xform;                      /* +0x020 its frame (the draw's pose world) */
    D3DMATRIX local;                      /* +0x060 the pose's local */
    gcoll coll;                           /* +0x0A0 its first volume (0x88, mask 3), chained to vols */
    uint32_t ncontact;                    /* +0x0CC 10 */
    gcontact *contacts;                   /* +0x0D0 → +0x308 */
    pstats stats;                         /* +0x0D4 0x446af0(6) */
    uint8_t unk_108[0xd8];
    rmesh_ctx *ctx[3];                    /* +0x1E0 boss7.ymo, s\boss7_s.ymo, boss7_l.ymo */
    uint8_t unk_1ec[4];
    ranim_ctl ctl;                        /* +0x1F0 (0x4e8b10(ctx[0], 13)); t +0x260 */
    float alpha;                          /* +0x290 */
    uint8_t unk_294[4];
    float glow;                           /* +0x298 */
    uint8_t unk_29c[4];
    int32_t act;                          /* +0x2A0 */
    uint8_t unk_2a4[4];
    wg_bqueue queue;                      /* +0x2A8 */
    uint8_t unk_2f0[0xc];
    float f_2fc;                          /* +0x2FC */
    uint32_t nvol;                        /* +0x300 */
    gcoll *vols;                          /* +0x304 */
    gcontact contact[10];                 /* +0x308 */
    gxx *parts[6];                        /* +0x358 */
    int32_t i_370;                        /* +0x370 */
    uint8_t unk_374[0xc];
    float f_380;                          /* +0x380 .rdata 0x53299c[difficulty] */
    float ang, ang_to;                    /* +0x384 / +0x388 3π/2 */
    float ang_step;                       /* +0x38C π/160 */
    uint8_t unk_390[4];
    int32_t i_394;                        /* +0x394 */
    int32_t phase;                        /* +0x398 */
    uint8_t unk_39c[0xc];
    float dir[3];                         /* +0x3A8 (cos, 0, sin) of ang */
    uint8_t unk_3b4[0xc];
    float v_3c0[3];                       /* +0x3C0 (0, 5, 10) */
    float v_3cc[3];                       /* +0x3CC (0, 2, −13) */
    uint8_t unk_3d8[0x8c];
    float alpha2;                         /* +0x464 ctx[1]'s alpha */
    uint8_t keep_pose;                    /* +0x468 */
    uint8_t unk_469[3];
    float ones[200];                      /* +0x46C 1.0 each */
    float f_78c;                          /* +0x78C 4 */
    uint8_t unk_790[0x20];
    void *tex[16];                        /* +0x7B0 the flames */
    uint8_t unk_7f0[4];
    rfx_ribbon *ribbons;                  /* +0x7F4 [3] */
    uint8_t unk_7f8[8];
    gxx_mirror mirror;                    /* +0x800 tex +0x840 (the object ends at +0x850: gxx_mirror's last 8 — GoXx sub 26's h — lie past it, unused here) */
} bs7s_boss;

#if UINTPTR_MAX == 0xffffffffu && !defined(DE_GAME_YSF)   /* Felghana's records: the boss areas */
_Static_assert(__builtin_offsetof(bs7s_boss, coll) == 0xa0 && __builtin_offsetof(bs7s_boss, ncontact) == 0xcc &&
               __builtin_offsetof(bs7s_boss, stats) == 0xd4 && __builtin_offsetof(bs7s_boss, ctx) == 0x1e0 &&
               __builtin_offsetof(bs7s_boss, ctl) == 0x1f0 && __builtin_offsetof(bs7s_boss, ctl.t) == 0x260 &&
               __builtin_offsetof(bs7s_boss, alpha) == 0x290 && __builtin_offsetof(bs7s_boss, glow) == 0x298, "bs7s_boss");
_Static_assert(__builtin_offsetof(bs7s_boss, act) == 0x2a0 && __builtin_offsetof(bs7s_boss, queue) == 0x2a8 &&
               __builtin_offsetof(bs7s_boss, f_2fc) == 0x2fc && __builtin_offsetof(bs7s_boss, nvol) == 0x300 &&
               __builtin_offsetof(bs7s_boss, vols) == 0x304 && __builtin_offsetof(bs7s_boss, contact) == 0x308 &&
               __builtin_offsetof(bs7s_boss, parts) == 0x358 && __builtin_offsetof(bs7s_boss, i_370) == 0x370, "bs7s_boss");
_Static_assert(__builtin_offsetof(bs7s_boss, f_380) == 0x380 && __builtin_offsetof(bs7s_boss, ang_step) == 0x38c &&
               __builtin_offsetof(bs7s_boss, i_394) == 0x394 && __builtin_offsetof(bs7s_boss, phase) == 0x398 &&
               __builtin_offsetof(bs7s_boss, dir) == 0x3a8 && __builtin_offsetof(bs7s_boss, v_3c0) == 0x3c0 &&
               __builtin_offsetof(bs7s_boss, v_3cc) == 0x3cc && __builtin_offsetof(bs7s_boss, alpha2) == 0x464, "bs7s_boss");
_Static_assert(__builtin_offsetof(bs7s_boss, keep_pose) == 0x468 && __builtin_offsetof(bs7s_boss, ones) == 0x46c &&
               __builtin_offsetof(bs7s_boss, f_78c) == 0x78c && __builtin_offsetof(bs7s_boss, tex) == 0x7b0 &&
               __builtin_offsetof(bs7s_boss, ribbons) == 0x7f4 && __builtin_offsetof(bs7s_boss, mirror) == 0x800 &&
               __builtin_offsetof(bs7s_boss, mirror.tex) == 0x840, "bs7s_boss");
#endif

typedef struct bs7s_refs {                  /* retail addresses in the comments */
    uint32_t *seq;                        /* 0x5a1300 GoBoss7's id sequence (the constructor's) */
    uint32_t *mirror_tex;                 /* 0x5e6190 the mirror's texture (the set-up: mirror.tex) */
    const int32_t *load_code;             /* 0x5e64cc the status a failed model load reports (rterror.h rt_format) */
    const int32_t *difficulty;            /* 0x579c2c pstate.difficulty */
    const gobj_vt *vt;                    /* .rdata 0x532950 GoBoss7's vtable (0x426bf0, 0x482b60, 0x4831c0) */
    const char *const *models;            /* .rdata 0x5329a8 [3] "data\enemy\boss7\boss7.ymo", "…\s\boss7_s.ymo",
                                           * "…\boss7_l.ymo" */
} bs7s_refs;
extern bs7s_refs g_bs7s;

typedef struct bs7s_calls {                 /* one per retail call site */
    /* the set-up 0x482310 (frame: push ebp; and esp, ~7; SEH; sub esp, 5B8h; /GS; 3 pushes; /GS — depths below the aligned
     * base ((entry − 4) & ~7)) */
    mdl_ctx *(*model)(const char *name, int32_t flags, int32_t life);   /* 0x48236c → 0x4e7f80 (gmodel.c mdl_get: its own
                                           * gates; cdecl; depth 0x5e0) */
    IDirect3DTexture9 *(*tex_load)(const char *name, uint32_t format, uint32_t mips, int32_t keep, rc_texinfo *info,
                                   uint32_t pool);   /* 0x482888 → 0x4de640 (gcache.c rc_tex_load: its own gates; cdecl; depth
                                           * 0x5f8) */
    void (*anim_init)(ranim_ctl *c, rmesh_ctx *ctx, uint32_t flags);   /* 0x4824c1 → 0x4e8b10 (thiscall on +0x1F0, retn 8:
                                           * (ctx[0], 13); depth 0x5dc) */
    void (*rib_init)(rfx_ribbon *e, uint32_t n, uint32_t tex, int32_t c);   /* 0x48284e → 0x4bafc0 (thiscall, retn
                                           * 0Ch: (13, 18, −1) × 3; depth 0x5e0) */
    int32_t (*target)(gxx_mirror *m, int32_t w, int32_t h, float a, float b, float c, float d);   /* 0x4828cf → 0x4b9e00
                                           * (thiscall on +0x800, retn 18h; HRESULT; depth 0x5ec) */
    /* the destructor 0x482130 (frame: SEH, sub esp, 8, 4 pushes, the cookie) */
    void (*dtor)(bs7s_boss *o);           /* 0x482b63 → 0x482130 (the deleting destructor's: boss7s_dtor under its context) */
    void (*release)(void *res, int32_t list);   /* 0x4821c7 / 0x4821ea → 0x4dc450 (gcache.c rc_release: the 3 models list
                                           * 1, the 16 textures list 0; depth 0x30) */
    void (*mirror_free)(gxx_mirror *m);   /* 0x482235 → 0x4b9cc0 (thiscall on +0x800; depth 0x28) */
    void (*mirror_free2)(gxx_mirror *m);  /* 0x482241 → 0x4b9cc0 (the member's own destructor, inlined; depth 0x28) */
    void (*ctl_free)(ranim_ctl *c);       /* 0x48225e → 0x4e85a0 (thiscall on +0x1F0; depth 0x28) */
    /* the members' destructor 0x4820e0 (SEH, the cookie) */
    void (*parts_ctl_free)(ranim_ctl *c); /* 0x482113 → 0x4e85a0 (depth 0x14) */
    /* the command entry 0x495af0 */
    void (*queue)(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss);   /* 0x495b01 → 0x48d520 (thiscall on +0x2A8,
                                           * retn 0Ch: gmisc.c boss_script_cmd; depth 0xc) */
} bs7s_calls;
extern bs7s_calls g_bs7s_calls;

void boss7s_setup(bs7s_boss *o);            /* FUN_00482310 (thiscall; EAX the last 0x443270's: unread by 0x4967a0) */
void *boss7s_parts_new(void *m);            /* FUN_00482b80 (thiscall on +0x160: the members' constructor; EAX m) */
void boss7s_parts_dtor(void *m);            /* FUN_004820e0 (thiscall on +0x160: the members' destructor) */
bs7s_boss *boss7s_new(void *o);             /* FUN_00482bd0 (thiscall: the constructor; EAX o) */
void boss7s_dtor(bs7s_boss *o);             /* FUN_00482130 (thiscall) */
gobj *boss7s_delete(gobj *o, int32_t flags);   /* FUN_00482b60 (thiscall, retn 4: the scalar deleting destructor; EAX o) */
void boss7s_draw(drawrec *r, bs7s_boss *o); /* FUN_00482930 (cdecl: the record's callback) */
void boss7s_cmd(bs7s_boss *o, const int32_t *d, uint32_t n);   /* FUN_00495af0 (thiscall, retn 8) */
