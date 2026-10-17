/* gshadow.h — the ground shadows (retail 0x426b50, cdecl, 8 arguments; GoActor's draw step 0x452c10, GoParticle's step
 * 0x42a760, GoXx sub 17 0x4b2150): unless asked for the blob, a decal (0x431990) — a segment 4 down from the point cast at
 * col_c of every live GoMesh with cast_c and collides (in the mesh's space), the octree's leaves whose box grown by the size
 * (3 × below) the segment touches (0x4e99f0 / 0x4e98b0), each of their triangles once (0x430bc0): within the height window
 * and overlapping the square of side 2 × size about the point, appended to the scene triangle list (rflush.h rtrilist) with
 * the square's u, v and an alpha fading with the height over the ground — and, when the decal finds the list full, the
 * blob (0x4307e0): a quad of two triangles, flat or tilted to the ground normal. Retail globals behind pointers; tools/rhost
 * binds them (rh_gshadow.inc). */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "gcast.h"
#include "rflush.h"
#include "gupdate.h"

typedef void gdecal_cb(const gcpair *pairs, uint32_t n, void *user);   /* a query's leaf callback (cdecl): the leaves
                                           * gathered (g_gcast's list), its user pointer */

typedef struct gdecal_q {                 /* 0x54: a segment query with a callback (0x42fff0 builds it: geffect.c area_ray_init;
                                           * 0x431990 and GoXx's attack area 0x4aa2c0) */
    gseg h;                               /* +0x00 from, dir (0x4300a0 / 0x430130: the segment in the mesh's space) */
    float a[3];                           /* +0x30 from */
    float b[3];                           /* +0x3C from + dir */
    float r;                              /* +0x48 the octree's boxes grown by it (0x4e98b0) */
    gdecal_cb *cb;                        /* +0x4C called with the leaves the segment touches (the tail 0x4e9a50) */
    void *user;                           /* +0x50 its third argument */
} gdecal_q;

typedef struct gdecal_ctx {               /* 0x74: 0x431990's context for its triangle callback 0x430bc0 (its frame, body + 0x90) */
    D3DMATRIX m;                          /* +0x00 a translation by −(a.x + 1 − size), −a.y, −(a.z + 1 − size), a the query's start
                                           * in the mesh's space (D3DX): _41 / _43 are the u, v origin, nothing else reads it */
    const D3DMATRIX *world;               /* +0x40 the mesh's world (0: an identity mesh) */
    float at[3];                          /* +0x44 the point (y read) */
    float size;                           /* +0x50 */
    float ground;                         /* +0x54 */
    float fade;                           /* +0x58 1 − (at.y − ground) × the kind's rate, in [0, 1] (NaN kept) */
    float inv2;                           /* +0x5C 0.5 / size */
    float alpha;                          /* +0x60 the colour's alpha as a unit float (rsprite.h g_u8f) */
    uint32_t rgb;                         /* +0x64 the colour's low 24 bits */
    uint32_t room;                        /* +0x68 triangles the list has room for, counted down over the meshes */
    int32_t kind;                         /* +0x6C 2: the narrow height window */
    rtrilist *list;                       /* +0x70 */
} gdecal_ctx;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gdecal_q) == 0x54 && __builtin_offsetof(gdecal_q, a) == 0x30 && __builtin_offsetof(gdecal_q, r) == 0x48 &&
               __builtin_offsetof(gdecal_q, cb) == 0x4c && __builtin_offsetof(gdecal_q, user) == 0x50, "gdecal_q");
_Static_assert(sizeof(gdecal_ctx) == 0x74 && __builtin_offsetof(gdecal_ctx, world) == 0x40 && __builtin_offsetof(gdecal_ctx, at) == 0x44 &&
               __builtin_offsetof(gdecal_ctx, fade) == 0x58 && __builtin_offsetof(gdecal_ctx, rgb) == 0x64 &&
               __builtin_offsetof(gdecal_ctx, room) == 0x68 && __builtin_offsetof(gdecal_ctx, list) == 0x70, "gdecal_ctx");
#endif

typedef struct gshadow_refs {             /* retail addresses in the comments (the lists: rflush.h g_rquads; the meshes: g_gobj's
                                           * GP_MESH pool; the leaf list: gcast.h g_gcast — all bound already) */
    const float *rate_blob;               /* .data 0x559cd8 [4] the blob's fade rate by kind (the decal's follow) */
    const float *rate_decal;              /* .data 0x559ce8 [4] the decal's */
    const float *zaxis;                   /* .data 0x569aa0 (0, 0, 1): the tilted blob's first tangent is n × it */
    gdecal_cb *cb_tris;                   /* the decal query's callback: retail 0x430bc0 (rhost binds the address — the leaf
                                           * gate runs it, its entry hook the port) */
} gshadow_refs;
extern gshadow_refs g_gshadow;

typedef int32_t gshadow_decal_fn(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind);
typedef struct gshadow_calls {            /* the ported callees whose gates need their context (rhost), and the leaf call, one per
                                           * retail call site */
    gshadow_decal_fn *decal;              /* 0x426b81 → 0x431990 (its entry: 0x426b50's − 0x2C) */
    void (*mesh)(gmeshobj *m, gdecal_q *q);   /* 0x431bd7 → 0x48ece0 (thiscall, retn 4; its entry: 0x431990's body − 8) */
    void (*leaves)(gdecal_cb *fn, const gcpair *pairs, uint32_t n, void *user);   /* 0x4e9a7c `call eax` → the query's
                                           * callback (cdecl, 3; at 0x48ece0's entry − 4) */
} gshadow_calls;
extern gshadow_calls g_gshadow_calls;

int32_t shadow_put(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind, const float *n,
                   int32_t blob);         /* FUN_00426b50 (cdecl; EAX: 0, or the blob's failure) */
int32_t shadow_decal(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind);   /* FUN_00431990
                                           * (cdecl; EAX: 0, or E_OUTOFMEMORY with the list full) */
int32_t shadow_blob(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind, const float *n);
                                          /* FUN_004307e0 (cdecl; EAX: 0, or E_OUTOFMEMORY without room for 2 triangles) */
void decal_to_local(gdecal_q *q, const float *a, const float *b, const D3DMATRIX *m);   /* FUN_004300a0 (thiscall, retn 0Ch) */
void decal_set(gdecal_q *q, const float *a, const float *b);           /* FUN_00430130 (thiscall, retn 8) */
void mesh_decal(gmeshobj *m, gdecal_q *q);                             /* FUN_0048ece0 (thiscall, retn 4) */
void coll_decal(const gmeshcol *c, gdecal_q *q);   /* the tail at .text 0x4e9a50 (thiscall, retn 4; only 0x48ece0 jumps into
                                                    * it; no IDA function) */
void cnode_decal(const gcnode *nd, const gdecal_q *q);                 /* FUN_004e99f0 (thiscall, retn 4; AL unused) */
uint8_t cbox_grown(const float *box, const float *a, const float *b, float r);   /* FUN_004e98b0 (thiscall, retn 0Ch; AL) */
void decal_tris(const gcpair *pairs, uint32_t n, void *user);          /* FUN_00430bc0 (cdecl; user a gdecal_ctx) */
