/* ranimstep.h — an animation controller (0xA0 bytes: GoMesh +0x2E0, the bosses' and others'; set up by 0x4e8b10 from a
 * context and its flags, cleared by 0x4e85a0): the context's motion — a 64-byte record of its key range, the motion that
 * follows its stop, a speed and the blend's fall rate — stepped by a frame step (0x4e8850: the time forward, or back when
 * the range is not ascending; at the stop held, looped or the next motion set by 0x4e8650; the weight toward the snapshot
 * pose falling; the working materials' wavy c2 colours), and posed (0x4e8a00: 0x4e3b80 over the motion's keys at the time
 * with the weight, then the nodes copied out (0x4e3050), the attachment points placed (0x4e3c30) and copied out (0x4e2fd0),
 * the working materials copied into the context). Retail layouts; the context's fields in rmesh.h. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "rmesh.h"

typedef struct ranim_seq {                /* 64 bytes: a motion (context +0x1B0 [+0x58]) */
    uint32_t first, count;                /* +0x00 its keys first .. first + count − 1 (wrapping) */
    int32_t next;                         /* +0x08 at its stop: −1 held there, −2 back to its other end, else that motion */
    float speed;                          /* +0x0C keys per unit of the step */
    float blend_rate;                     /* +0x10 the blend weight's fall per unit of the step */
    uint8_t unk_14[0x2c];
} ranim_seq;

typedef struct ranim_pt {                 /* 0x34 bytes: an attachment point (context +0x1C4 [+0x6C]) */
    float pos[3];                         /* +0x00 its node's world translation, pulled toward a neighbour's (0x4e3c30) */
    uint8_t unk_0c[0x10];
    float pull;                           /* +0x1C > 0: by it toward the child (none: by −it toward the parent); < 0 or NaN:
                                           * by −it toward the parent (none: by it toward the child); 0: none */
    float on;                             /* +0x20 placed while above 0 (or NaN) */
    uint8_t unk_24[0xc];
    rnode *node;                          /* +0x30 */
} ranim_pt;

typedef struct ranim_ctl {                /* 0xA0 bytes */
    D3DMATRIX world;                      /* +0x00 the context's world matrix, copied out by the pose (0x4e3050) */
    uint8_t unk_40[4];
    uint32_t nnodes;                      /* +0x44 (0x4e8b10, 0x4e3050: the context's) */
    uint32_t zero[2];                     /* +0x48 (0x4e3050 clears them) */
    float (*pts)[3];                      /* +0x50 [npts] the points' positions out (init flag 8; NULL: none) */
    uint8_t *snap;                        /* +0x54 [nnodes] 0xD0 bytes each: the nodes' +0x40.. (world, local, base_pos, scale,
                                           * blend_scale, pos, blend_pos) after each pose (init flag 2; NULL: none) */
    rmaterial *mats;                      /* +0x58 [nmats] the working materials (init flag 4: the context's copied; NULL:
                                           * none) */
    uint8_t unk_5c[4];
    rmesh_ctx *ctx;                       /* +0x60 (NULL: no pose) */
    const ranim_seq *seqs;                /* +0x64 the context's motions (init flag 1; NULL: no time) */
    uint32_t nseqs;                       /* +0x68 */
    int32_t seq;                          /* +0x6C the motion */
    float t;                              /* +0x70 the key time */
    float first, last;                    /* +0x74 / +0x78 the motion's key range */
    float stop;                           /* +0x7C where the time stops */
    float blend;                          /* +0x80 the weight toward the snapshot pose (1 at a blended set) */
    uint32_t npts;                        /* +0x84 */
    uint8_t unk_88[4];
    uint32_t nmats;                       /* +0x8C */
    uint32_t flags;                       /* +0x90 bit 0 the stop reached, bit 1 blending */
    uint32_t init;                        /* +0x94 0x4e8b10's flags */
    uint8_t unk_98[8];
} ranim_ctl;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ranim_seq) == 0x40 && __builtin_offsetof(ranim_seq, blend_rate) == 0x10, "ranim_seq");
_Static_assert(sizeof(ranim_pt) == 0x34 && __builtin_offsetof(ranim_pt, pull) == 0x1c && __builtin_offsetof(ranim_pt, on) == 0x20 &&
               __builtin_offsetof(ranim_pt, node) == 0x30, "ranim_pt");
_Static_assert(sizeof(ranim_ctl) == 0xa0 && __builtin_offsetof(ranim_ctl, nnodes) == 0x44 && __builtin_offsetof(ranim_ctl, pts) == 0x50 &&
               __builtin_offsetof(ranim_ctl, ctx) == 0x60 && __builtin_offsetof(ranim_ctl, seq) == 0x6c &&
               __builtin_offsetof(ranim_ctl, blend) == 0x80 && __builtin_offsetof(ranim_ctl, nmats) == 0x8c &&
               __builtin_offsetof(ranim_ctl, flags) == 0x90, "ranim_ctl");
#endif

void anim_snap_blend(rmesh_ctx *ctx);                                    /* FUN_004e3100 (thiscall) */
void anim_set(ranim_ctl *c, int32_t k, int32_t blend, uint32_t ofs, uint32_t stop_ofs);   /* FUN_004e8650 (thiscall, retn 10h) */
void anim_step(ranim_ctl *c, float dt);                                  /* FUN_004e8850 (thiscall, retn 4) */
void anim_ctl_pose(ranim_ctl *c, const D3DMATRIX *world, const D3DMATRIX *local);   /* FUN_004e8a00 (thiscall, retn 8) */
void anim_copy(const rmesh_ctx *ctx, ranim_ctl *dst, uint8_t *buf);     /* FUN_004e3050 (thiscall, retn 8) */
void anim_points(rmesh_ctx *ctx);                                        /* FUN_004e3c30 (thiscall) */
void anim_points_out(const rmesh_ctx *ctx, float (*out)[3]);            /* FUN_004e2fd0 (thiscall, retn 4) */
