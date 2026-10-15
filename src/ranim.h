/* ranim.h — the model pose chain: 0x4e3b80 samples a context's animation tracks at a time (0x4e3250 per
 * track: combined or separate scale / rotation / translation keys, or whole-matrix keys, into its node's
 * local matrix, optionally blended toward the node's blend pose), then walks the node tree's world
 * matrices (0x4e31c0). Retail layouts; only the fields the ported functions touch are named. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "rmesh.h"

typedef struct ranim_key {                /* 44 bytes: a combined key (track +0x20) */
    float time;                           /* +0x00 */
    float scale[3];                       /* +0x04 */
    float rot[4];                         /* +0x10 quaternion x y z w */
    float pos[3];                         /* +0x20 */
} ranim_key;

typedef struct ranim_vkey {               /* 16 bytes: a scale (track +0x24) or translation (+0x28) key */
    float v[3];                           /* +0x00 */
    float time;                           /* +0x0C */
} ranim_vkey;

typedef struct ranim_qkey {               /* 20 bytes: a rotation key (track +0x2C) */
    float q[4];                           /* +0x00 quaternion x y z w */
    float time;                           /* +0x10 */
} ranim_qkey;

typedef struct ranim_mkey {               /* 80 bytes: a whole local-matrix key (track +0x30) */
    D3DMATRIX m;                          /* +0x00 */
    float time;                           /* +0x40 */
    uint8_t unk_44[0xc];
} ranim_mkey;

typedef struct ranim_track {              /* 52 bytes: one node's animation (context +0x1c0 [+0x64]) */
    uint8_t unk_00[8];
    int32_t nkeys;                        /* +0x08 keys */
    int32_t nscale;                       /* +0x0C scale_keys */
    int32_t nrot;                         /* +0x10 rot_keys */
    int32_t npos;                         /* +0x14 pos_keys */
    int32_t nmat;                         /* +0x18 mat_keys */
    rnode *node;                          /* +0x1C */
    const ranim_key *keys;                /* +0x20 set: combined keys (the others unread) */
    const ranim_vkey *scale_keys;         /* +0x24 NULL: identity before the rotation */
    const ranim_vkey *pos_keys;           /* +0x28 NULL: the node's base_pos, unblended */
    const ranim_qkey *rot_keys;           /* +0x2C NULL: no rotation */
    const ranim_mkey *mat_keys;           /* +0x30 set (no combined keys): the nearer key's matrix as is */
} ranim_track;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ranim_key) == 0x2c, "ranim_key");
_Static_assert(__builtin_offsetof(ranim_key, pos) == 0x20, "ranim_key.pos");
_Static_assert(sizeof(ranim_vkey) == 0x10, "ranim_vkey");
_Static_assert(sizeof(ranim_qkey) == 0x14, "ranim_qkey");
_Static_assert(__builtin_offsetof(ranim_mkey, time) == 0x40, "ranim_mkey.time");
_Static_assert(sizeof(ranim_mkey) == 0x50, "ranim_mkey");
_Static_assert(__builtin_offsetof(ranim_track, nkeys) == 0x08, "ranim_track.nkeys");
_Static_assert(__builtin_offsetof(ranim_track, nmat) == 0x18, "ranim_track.nmat");
_Static_assert(__builtin_offsetof(ranim_track, node) == 0x1c, "ranim_track.node");
_Static_assert(__builtin_offsetof(ranim_track, keys) == 0x20, "ranim_track.keys");
_Static_assert(__builtin_offsetof(ranim_track, rot_keys) == 0x2c, "ranim_track.rot_keys");
_Static_assert(__builtin_offsetof(ranim_track, mat_keys) == 0x30, "ranim_track.mat_keys");
_Static_assert(sizeof(ranim_track) == 0x34, "ranim_track");
#endif

void anim_pose(rmesh_ctx *ctx, const D3DMATRIX *world, const D3DMATRIX *local, float t, int32_t first, int32_t count,
               float blend);                                                        /* FUN_004e3b80 */
void anim_track_sample(ranim_track *tr, float t, int32_t lo, int32_t hi, float blend);   /* FUN_004e3250 */
void anim_node_world(rmesh_ctx *ctx, rnode *node, const D3DMATRIX *parent);         /* FUN_004e31c0 */
