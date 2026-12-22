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
#ifdef DE_GAME_YSF
struct gpool;
extern const struct gpool *g_gcast_meshes;   /* the live meshes' pool */
#endif

uint8_t ray_cast_a(gray *r);              /* FUN_00437aa0 (cdecl; AL: a hit): the meshes' col_a (cast_a) */
uint8_t ray_cast_c(gray *r);              /* FUN_00437bd0 (cdecl; AL): the meshes' col_c (cast_c), the ends reset per mesh */
uint8_t ray_cast_b(gray *r);              /* FUN_00437970 (cdecl; AL): the meshes' col_b (cast_b; 0x44a590's water probes) */
void mesh_ray_b(gmeshobj *m, gray *r);                                /* FUN_0048ed00 (thiscall, retn 4) */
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
uint8_t ray_tri(const float *from, const float *dir, const float *v0, const float *v1, const float *v2, float *t, float *u,
                float *v);                                            /* FUN_004e8140 (cdecl; AL: a front-face hit) */

/* the collision SWEEP (retail 0x437020, cdecl on a gsweep): each live GoMesh with cast_a and collides — past the first, only
 * when its model's bounding radius is 0 or its position is within 1.5 × (radius² + r²) (squared) of the sweep's start —
 * gets the sweep's start and end in its local space (world_inv; identity: as they are), col_a's octree collects the leaves
 * whose box (grown by r) holds an end of the segment, and 0x4ce4d0 slides the sphere along the move in the space where
 * it is a unit sphere (the triangles and the move ÷ r): up to 15 passes of 0x4cd810 (each triangle's earliest contact:
 * its face, an edge, a vertex, or already embedded), the nearest contacts kept; embedded: pushed out along the normal;
 * else moved to the contact and the rest of the move projected onto the contact plane (one) or along the crease (two),
 * the triangles slid along skipped next pass, a move turned against the first one stopped. The end (res) and the last
 * move (push) back in world space; the next mesh sweeps from the world start along that move. AL: push is (0, 0, 0). */

typedef struct __attribute__((may_alias)) gseg {   /* 0x30: a segment's head — gray's and gsweep's first 0x30 bytes, the
                                           * sweep's working copy, and the planes / rays 0x427590 builds on the stack */
    float from[3];                        /* +0x00 (a plane's point) */
    float dir[3];                         /* +0x0C (a plane's normal, not unit) */
    float unit[3];                        /* +0x18 dir normalised (0x4cc950 and the inlined copies, once unit_ok is 0) */
    float ud;                             /* +0x24 −unit·from (0x4cd2c0, once ud_ok is 0) */
    float len;                            /* +0x28 |dir| (once len_ok is 0) */
    uint8_t unit_ok, len_ok, ud_ok;       /* +0x2C.. */
    uint8_t unk_2f;
} gseg;

typedef struct gscontact {                 /* 0x2C: a sweep contact (0x4ccf50 appends it to the list 0x5dab5c) */
    gtri *tri;                            /* +0x00 the scaled triangle */
    gplane pl;                            /* +0x04 the plane the sphere slides on (point, unit normal, d, len) */
    float t;                              /* +0x24 the distance along the move's unit (embedded: the depth − 1, < 0) */
    int32_t kind;                         /* +0x28 1 face, 2 edge, 3 vertex, 4 embedded */
} gscontact;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gseg) == 0x30 && __builtin_offsetof(gseg, ud) == 0x24 && __builtin_offsetof(gseg, unit_ok) == 0x2c &&
               __builtin_offsetof(gseg, ud_ok) == 0x2e, "gseg");
_Static_assert(__builtin_offsetof(gray, dir) == __builtin_offsetof(gseg, dir) && __builtin_offsetof(gray, unit) == __builtin_offsetof(gseg, unit) &&
               __builtin_offsetof(gray, len) == __builtin_offsetof(gseg, len) && __builtin_offsetof(gray, unit_ok) == __builtin_offsetof(gseg, unit_ok) &&
               __builtin_offsetof(gray, len_ok) == __builtin_offsetof(gseg, len_ok) && __builtin_offsetof(gray, unk_2e) == __builtin_offsetof(gseg, ud_ok),
               "gray's gseg");
_Static_assert(__builtin_offsetof(gsweep, move) == __builtin_offsetof(gseg, dir) && __builtin_offsetof(gsweep, unit) == __builtin_offsetof(gseg, unit) &&
               __builtin_offsetof(gsweep, ud) == __builtin_offsetof(gseg, ud) && __builtin_offsetof(gsweep, len) == __builtin_offsetof(gseg, len) &&
               __builtin_offsetof(gsweep, unit_ok) == __builtin_offsetof(gseg, unit_ok) && __builtin_offsetof(gsweep, ud_ok) == __builtin_offsetof(gseg, ud_ok),
               "gsweep's gseg");
_Static_assert(sizeof(gscontact) == 0x2c && __builtin_offsetof(gscontact, pl) == 4 && __builtin_offsetof(gscontact, t) == 0x24 &&
               __builtin_offsetof(gscontact, kind) == 0x28, "gscontact");
#endif

typedef struct gcast_sweep_refs {         /* the sweep's lists (retail addresses in the comments; the leaves: g_gcast's pairs) */
    gtri **tris;                          /* 0x5dab50 the listed triangles scaled into the unit sphere's space (a new[] block,
                                           * 0x60 each; 0x4ce4d0 regrows it to twice the need, zeroes all of it) */
    uint32_t *ntris;                      /* 0x5dab54 the listed triangles' total (duplicates counted; the tail stays 0) */
    uint32_t *tcap;                       /* 0x5dab58 */
    gscontact **hits;                      /* 0x5dab5c a new[] block (0x4cd460: 0x100 contacts) */
    uint32_t *hcap;                       /* 0x5dab60 */
    gtri ***skip;                         /* 0x5dab64 the triangles slid along this pass (a new[] block, 0x4cd460: 0x100) */
    uint32_t *nskip;                      /* 0x5dab68 */
    uint32_t *scap;                       /* 0x5dab6c */
    uint32_t *nhits;                      /* 0x5dab70 */
} gcast_sweep_refs;
extern gcast_sweep_refs g_gcast_sweep;

uint8_t sweep_meshes(gsweep *s);          /* FUN_00437020 (cdecl; AL: push ends (0, 0, 0)) */
uint8_t sweep_meshes_c(gsweep *s);        /* FUN_00437220 (cdecl; EAX 0 / 1): col_c's twin (no put-back, no identity shortcut) */
void mesh_sweep_c(gmeshobj *m, gsweep *s);                            /* FUN_0048ed80 (thiscall, retn 4) */
void sweep_to_local(gsweep *s, const float *a, const float *b, const D3DMATRIX *m);   /* FUN_00436040 (thiscall, retn 0Ch) */
void sweep_to_world(gsweep *s, const D3DMATRIX *m);                   /* FUN_004360d0 (thiscall, retn 4) */
void sweep_set(gsweep *s, const float *a, const float *b);            /* FUN_00436130 (thiscall, retn 8) */
void mesh_sweep_a(gmeshobj *m, gsweep *s);                            /* FUN_0048ed40 (thiscall, retn 4) */
void coll_sweep(const gmeshcol *c, gsweep *s);   /* the shared tail at .text 0x4e97a0 (thiscall, retn 4; no IDA function) */
void cnode_sweep(const gcnode *nd, const gsweep *s);                  /* FUN_004e9740 (thiscall, retn 4) */
uint8_t cbox_ends_in_r(const float *box, const float *p, const float *q, float r);   /* FUN_004e9620 (thiscall, retn 0Ch; AL) */
float *sweep_slide(float *res, float *push, const gseg *s, const float *r);         /* FUN_004ce4d0 (cdecl; EAX: res) */
void sweep_contacts(float r, gseg *h);                                /* FUN_004cd810 (cdecl) */
void tri_scale(gtri *dst, const gtri *src, float s);                  /* FUN_004cca70 (thiscall, retn 8) */
void skip_push(gtri *t);                                              /* FUN_004cc5a0 (cdecl) */
void hits_push(const gscontact *c);                                    /* FUN_004ccf50 (cdecl) */
float *seg_unit(gseg *h);                                             /* FUN_004cc950 (thiscall; EAX) */
float seg_ud(gseg *h);                                                /* FUN_004cd2c0 (thiscall; st0) */
float plane_dist(const gplane *pl, const float *p);                   /* FUN_004cd350 (thiscall, retn 4; st0) */
void plane_project(const gplane *pl, float *out, const float *p);     /* FUN_004cd3e0 (thiscall, retn 8) */
uint8_t seg_plane_ray(gseg *pl, gseg *r, float *t);                   /* FUN_004cd5f0 (thiscall, retn 8; AL) */
float seg_plane_dist(gseg *pl, const float *p);                       /* FUN_004cd6c0 (thiscall, retn 4; st0) */
float *seg_plane_project(gseg *pl, float *out, const float *p);       /* FUN_004cd770 (thiscall, retn 8; EAX) */
void seg_init(gseg *h, const float *from, const float *dir);          /* FUN_00427590 (thiscall, retn 8) */
uint8_t seg_sphere(float r, const float *c, gseg *h, float *t);       /* FUN_004ccfe0 (cdecl; AL; r unused) */
float *line_near(float *out, const float *a, const float *b, const float *p);       /* FUN_004cc840 (cdecl; EAX) */
uint8_t seg_near(float *out, const float *a, const float *b, const float *p);       /* FUN_004cc6f0 (cdecl; AL) */
uint8_t tri_edge_near(const gtri *t, float *out, const float *p, const float **ea, const float **eb);   /* FUN_004ccdb0
                                                                         * (thiscall, retn 10h; AL) */
uint32_t seg_within(const float *a, const float *b, const float *c, float k);       /* FUN_004cc660 (cdecl; EAX) */
uint8_t tri_sphere_near(float r, const gtri *t, const float *c, float *out);        /* FUN_004cd4e0 (cdecl; AL; r unused) */
