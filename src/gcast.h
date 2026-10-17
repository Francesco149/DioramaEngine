/* gcast.h — the ray casts at the meshes' collision (retail 0x437aa0 / 0x437bd0, cdecl on a gray): each live GoMesh whose
 * cast flag and collision are on gets the ray's world ends in its local space (world_inv; an identity mesh: as they are),
 * its collision object's octree collects the leaves whose box the segment touches (the pair list 0x5dab74), their
 * triangles are tested once each (the plane's distance along the unit direction, within |dir|; the point within the three
 * edges, 1e-5 slack), the nearest kept; the casts keep the nearest over the meshes (t, idx), the hit triangle copied into
 * the ray and taken back to world space (corners, normal, plane, centre, the hit point). Retail globals behind pointers;
 * tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gactmove.h"
#include "gupdate.h"

typedef struct __attribute__((may_alias)) gplane {   /* 0x20: a plane through a point (0x437540 builds it from a normal
                                           * vector; 0x4cc9e0 casts a ray at it). A triangle's own sits at its +0x18 */
    float p[3];                           /* +0x00 the point (a triangle's third corner) */
    float n[3];                           /* +0x0C the unit normal ((0, 1, 0) when the vector's length is not > 0) */
    float d;                              /* +0x18 −n·p */
    float len;                            /* +0x1C the vector's length (a triangle's: twice its area) */
} gplane;

typedef struct __attribute__((may_alias)) gtri {   /* 0x60: a collision triangle (a gray holds a copy at +0x5C) */
    float v[2][3];                        /* +0x00 corners 0, 1 (corner 2: pl.p) */
    gplane pl;                            /* +0x18 corner 2, the normal (v0 − v1) × (v1 − v2) normalised, d, len */
    float center[3];                      /* +0x38 the corners' mean */
    uint8_t unk_44[0x10];
    uint8_t mark;                         /* +0x54 tested in this cast (0x4cd0e0 clears its candidates' first) */
    uint8_t kind;                         /* +0x55 */
    uint16_t rgb565[3];                   /* +0x56 its corners' colours */
    uint8_t unk_5c[4];
} gtri;

typedef struct gcnode {                   /* 0x48: an octree node (0x4e8c60 frees it) */
    float box[6];                         /* +0x00 min x, y, z, max x, y, z */
    uint32_t ntri;                        /* +0x18 a leaf's triangles (0: an inner node) … */
    gtri **tris;                          /* +0x1C … their records (a new[] block of pointers) */
    uint8_t unk_20[6];
    uint8_t nchild;                       /* +0x26 the children, child[0..nchild) (no null check) */
    uint8_t unk_27;
    struct gcnode *child[8];              /* +0x28 */
} gcnode;

typedef struct gmeshcol {                 /* a GoMesh's collision object (col_a / col_b / col_c; 0x4e8ce0 frees it) */
    gcnode *root;                         /* +0x00 */
} gmeshcol;

typedef struct gcpair {                   /* 8 bytes: a candidate leaf (0x4e8c00 appends it) */
    gtri **tris;                          /* +0x00 */
    uint32_t n;                           /* +0x04 */
} gcpair;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gplane) == 0x20 && __builtin_offsetof(gplane, d) == 0x18, "gplane");
_Static_assert(sizeof(gtri) == 0x60 && __builtin_offsetof(gtri, pl) == 0x18 && __builtin_offsetof(gtri, center) == 0x38 &&
               __builtin_offsetof(gtri, mark) == 0x54 && __builtin_offsetof(gtri, rgb565) == 0x56, "gtri");
_Static_assert(sizeof(gcnode) == 0x48 && __builtin_offsetof(gcnode, ntri) == 0x18 && __builtin_offsetof(gcnode, nchild) == 0x26 &&
               __builtin_offsetof(gcnode, child) == 0x28, "gcnode");
/* the gray's copy of the hit triangle (+0x5C) is a gtri */
_Static_assert(__builtin_offsetof(gray, n) == __builtin_offsetof(gray, v) + __builtin_offsetof(gtri, pl) + __builtin_offsetof(gplane, n) &&
               __builtin_offsetof(gray, d) == __builtin_offsetof(gray, v) + __builtin_offsetof(gtri, pl) + __builtin_offsetof(gplane, d) &&
               __builtin_offsetof(gray, center) == __builtin_offsetof(gray, v) + __builtin_offsetof(gtri, center) &&
               __builtin_offsetof(gray, kind) == __builtin_offsetof(gray, v) + __builtin_offsetof(gtri, kind) &&
               __builtin_offsetof(gray, idx) == __builtin_offsetof(gray, v) + sizeof(gtri), "gray's gtri");
#endif

typedef struct gcast_refs {               /* the candidate-leaf list (retail addresses in the comments; the meshes: g_gobj's
                                           * GP_MESH pool, its live list .data 0x559ef0 / count 0x559ef4, already bound) */
    gcpair **pairs;                       /* 0x5dab74 a new[] block (0x4cd460: 0x800 pairs) */
    uint32_t *cap;                        /* 0x5dab78 */
    uint32_t *n;                          /* 0x5dab7c (0 at each dispatch) */
} gcast_refs;
extern gcast_refs g_gcast;

uint8_t ray_cast_a(gray *r);              /* FUN_00437aa0 (cdecl; AL: a hit): the meshes' col_a (cast_a) */
uint8_t ray_cast_c(gray *r);              /* FUN_00437bd0 (cdecl; AL): the meshes' col_c (cast_c), the ends reset per mesh */
void ray_to_local(gray *r, const float *a, const float *b, const D3DMATRIX *m);   /* FUN_00435f00 (thiscall, retn 0Ch) */
void ray_set(gray *r, const float *a, const float *b);                /* FUN_00435f90 (thiscall, retn 8) */
void ray_hit_to_world(gray *r, const D3DMATRIX *m);                   /* FUN_004376b0 (thiscall, retn 4) */
void tri_finish(gtri *t);                                             /* FUN_004375f0 (thiscall) */
void plane_set(gplane *pl, const float *v);                           /* FUN_00437540 (thiscall, retn 4) */
void tri_center(gtri *t);                                             /* FUN_00435e90 (thiscall) */
void mesh_ray_a(gmeshobj *m, gray *r);                                /* FUN_0048ed20 (thiscall, retn 4) */
void mesh_ray_c(gmeshobj *m, gray *r);                                /* FUN_0048ed60 (thiscall, retn 4) */
void coll_ray(const gmeshcol *c, gray *r);   /* the shared tail at .text 0x4e9880 (thiscall, retn 4; no IDA function) */
void cnode_ray(const gcnode *nd, gray *r);                            /* FUN_004e9810 (thiscall, retn 4) */
void cpairs_push(gtri **tris, uint32_t n);                            /* FUN_004e8c00 (cdecl) */
void cpairs_grow(void);                                               /* FUN_004cc540 */
uint8_t cbox_ends_in(const float *box, const float *p, const float *q);   /* FUN_004e8d10 (thiscall, retn 8; AL) */
uint8_t cbox_seg(const float *p, const float *q, const float *box);       /* FUN_004e9090 (cdecl; AL) */
void cpairs_ray(float *hit, float *t, const void **rec, gray *r);         /* FUN_004cd0e0 (cdecl) */
uint8_t plane_ray(const gplane *pl, gray *r, float *t);                   /* FUN_004cc9e0 (thiscall, retn 8; AL) */
uint8_t tri_has_point(const gtri *t, const float *p, float eps);          /* FUN_004ccb80 (thiscall, retn 8; AL) */
