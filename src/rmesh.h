/* rmesh.h — the model draw path of the renderer: a context's node tree walked model by model
 * (0x4e4e70 / 0x4e4ee0), each model's submeshes drawn directly or as draw records for the flush
 * (0x4e4b10; skinned and frustum-tested ones 0x4e4800), a mesh's material setup (0x4e3e80: vertex
 * streams, index buffer, textures, render mode, texture factor, vertex shader, c2, the wind / water
 * constants) and its end (0x4e3e10). Retail layouts; only the fields the ported functions touch
 * are named. docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rstream {                  /* 32 bytes: one vertex stream of a model */
    IDirect3DVertexBuffer9 *vb;           /* +0x00 */
    uint32_t unk_4;
    uint32_t fvf;                         /* +0x08 0x152 / 0x1c2 pick the flat pass's shader */
    uint32_t stride;                      /* +0x0C */
    uint32_t unk_10[4];
} rstream;

typedef struct rsubmesh {                 /* 32 bytes */
    uint32_t mat;                         /* +0x00 index into the context's materials */
    uint32_t first_tri, tris;             /* +0x04 / +0x08 */
    uint32_t min_index, num_verts;        /* +0x0C / +0x10 */
    const int32_t *bones;                 /* +0x14 [model nbones] bone slots (-1: none) */
    uint32_t unk_18[2];
} rsubmesh;

typedef struct rindices {                 /* the model's index data */
    IDirect3DIndexBuffer9 *ib;            /* +0x00 */
    uint8_t unk_04[0x10];
    const uint16_t (*tris)[3];            /* +0x14 per triangle (the flush's type-3 records copy one) */
    const float (*centroids)[3];          /* +0x18 per triangle (their depth key) */
} rindices;

typedef struct rmodel {                   /* a mesh model */
    float center[3], radius;              /* +0x00 bounding sphere (model space) */
    uint8_t unk_10[0x30];
    int32_t nsub;                         /* +0x40 */
    uint8_t unk_44[8];
    int32_t nbones;                       /* +0x4C */
    uint32_t vs_base;                     /* +0x50 the skinned family's first vertex shader */
    uint32_t skinned;                     /* +0x54 streams 1 (+2): weights / morph targets */
    uint32_t kind;                        /* +0x58 26 / 73: a material family; else the vertex shader itself */
    float alpha;                          /* +0x5C */
    const rsubmesh *subs;                 /* +0x60 */
    rstream *streams;                     /* +0x64 [0] base, [1] second stream, [k+1] morph target k */
    rindices *ind;                        /* +0x68 */
    const D3DMATRIX *const *bone_mats;    /* +0x6C [bone] → a pair of matrices, multiplied */
} rmodel;

typedef struct rmaterial {                /* the third argument of 0x4e3e80 */
    uint32_t flags;                       /* +0x00 bit 1 c2 colour, 0/3 alpha, 5 water, 6 wind, 7 additive,
                                                     8 the second-texture path (id_bits2) */
    uint32_t tf;                          /* +0x04 texture factor RGB */
    uint32_t mode;                        /* +0x08 render-mode bits (rs_select) */
    float alpha;                          /* +0x0C the draw record hands it along */
    uint8_t unk_10[8];
    float c2[4];                          /* +0x18 VS constant c2 (flag bit 1) */
    struct { float val, phase; } c2_wave[4];   /* +0x28 flag bit 1: an animation controller's step (0x4e8850) moves val by
                                           * rate × dt into c2, plus sin(phase += freq × dt) × amp when amp is not 0 */
    struct { float rate, amp, freq, unk; } c2_anim[4];   /* +0x48 */
    uint32_t tex_a, tex_b, tex_c;         /* +0x88 / +0x8C / +0x90 textures by stage use */
    uint8_t unk_94[0xf0];
} rmaterial;                              /* 0x184 bytes */

typedef struct rmorph {                   /* morph targets: streams[a + 1], streams[b + 1], weight t */
    uint32_t a, b;
    float t;
} rmorph;

typedef struct rnode {                    /* a node of a context's model tree */
    uint8_t unk_000[0x40];
    D3DMATRIX world;                      /* +0x40 local × the parent's world (0x4e31c0) */
    D3DMATRIX local;                      /* +0x80 the pose: scale × rotation × translation, or a key's matrix (0x4e3250) */
    float base_pos[3];                    /* +0xC0 the translation of a track without translation keys */
    float scale[3];                       /* +0xCC the sampled scale */
    float blend_scale[3];                 /* +0xD8 the scale the pose blends toward by its weight */
    float pos[3];                         /* +0xE4 the sampled translation */
    float blend_pos[3];                   /* +0xF0 */
    float rot[4];                         /* +0xFC the sampled rotation (quaternion x y z w; w negated) */
    float blend_rot[4];                   /* +0x10C */
    float rot_ex[4];                      /* +0x11C an extra rotation: q × slerp(identity, rot_ex, rot_ex_w) */
    float rot_ex_w;                       /* +0x12C 0: none */
    struct rnode *child, *next;           /* +0x130 / +0x134 */
    struct rnode *parent;                 /* +0x138 (0x4e3c30: a point's other neighbour to pull toward) */
    rmodel *model;                        /* +0x13C */
    uint8_t unk_140[0x30];
} rnode;                                  /* 0x170 bytes: the context's node array (root +0x1BC) */

struct ranim_track;                       /* ranim.h */
struct ranim_seq; struct ranim_pt;        /* ranimstep.h */

typedef struct rmesh_ctx {                /* the `this` of the model draw path (draw record +0x10) */
    D3DMATRIX world;                      /* +0x00 the model's world matrix (0x4e3b80 copies it in) */
    uint8_t unk_040[0x14];
    uint32_t nmat;                        /* +0x54 materials */
    uint32_t nseqs;                       /* +0x58 motions (an animation controller's: ranimstep.h) */
    uint8_t unk_05c[4];
    uint32_t nnodes;                      /* +0x60 nodes */
    uint32_t ntracks;                     /* +0x64 animation tracks */
    uint8_t unk_068[4];
    uint32_t npts;                        /* +0x6C attachment points */
    uint8_t unk_070[0x140];
    const struct ranim_seq *seqs;         /* +0x1b0 [nseqs] */
    rmaterial *materials;                 /* +0x1b4 NULL: the flat pass (mode 0x3d00, pixel shader 0) */
    uint8_t unk_1b8[4];
    rnode *root;                          /* +0x1bc [nnodes] (the tree's root first) */
    struct ranim_track *tracks;           /* +0x1c0 [ntracks] */
    struct ranim_pt *pts;                 /* +0x1c4 [npts] */
    uint8_t unk_1c8[8];
    float alpha;                          /* +0x1d0 */
    const rmorph *morph;                  /* +0x1d4 */
    uint32_t c2_set;                      /* +0x1d8 VS constant c2 holds the material colour */
    float wave_a, wave_b;                 /* +0x1dc / +0x1e0 the water shader's c32.y / c32.z (× 0.75) */
} rmesh_ctx;

typedef struct rmatfx {                   /* retail 0x5dd770 */
    uint32_t tf_rgb;                      /* texture factor RGB of the 0x200 path */
    float wind_t;                         /* 0x5dd774 → wind c32.x */
    float water_t;                        /* 0x5dd778 → water c32.x (× 0.05) */
} rmatfx;

typedef struct rvsc {                     /* retail .data 0x56a090: c32..c35 of the wind / water shaders */
#ifdef DE_GAME_YSF
    float water[16], wind[16];            /* 0x592368 / 0x5923a8: the other way round */
#else
    float wind[16];                       /* 0x56a090 [0] set per mesh; then pi, 2 pi, 1/2pi, cos / sin series */
    float water[16];                      /* 0x56a0d0 [0..2] set per mesh */
#endif
} rvsc;

/* retail .data 0x5697d8: c3 of the morphing shaders {0, 0.01, t, 1 - t} (0x4e4ee0) */
extern float rs_morph_c3_tab[4];          /* the port's own */
extern float *g_morph_c3;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rmodel, streams) == 0x64, "rmodel.streams");
_Static_assert(__builtin_offsetof(rmodel, bone_mats) == 0x6c, "rmodel.bone_mats");
_Static_assert(sizeof(rsubmesh) == 32, "rsubmesh");
_Static_assert(__builtin_offsetof(rindices, centroids) == 0x18, "rindices");
_Static_assert(__builtin_offsetof(rmaterial, tex_a) == 0x88, "rmaterial.tex_a");
_Static_assert(sizeof(rmaterial) == 0x184, "rmaterial");
_Static_assert(__builtin_offsetof(rnode, world) == 0x40, "rnode.world");
_Static_assert(__builtin_offsetof(rnode, local) == 0x80, "rnode.local");
_Static_assert(__builtin_offsetof(rnode, base_pos) == 0xc0, "rnode.base_pos");
_Static_assert(__builtin_offsetof(rnode, scale) == 0xcc, "rnode.scale");
_Static_assert(__builtin_offsetof(rnode, blend_scale) == 0xd8, "rnode.blend_scale");
_Static_assert(__builtin_offsetof(rnode, pos) == 0xe4, "rnode.pos");
_Static_assert(__builtin_offsetof(rnode, blend_pos) == 0xf0, "rnode.blend_pos");
_Static_assert(__builtin_offsetof(rnode, rot) == 0xfc, "rnode.rot");
_Static_assert(__builtin_offsetof(rnode, blend_rot) == 0x10c, "rnode.blend_rot");
_Static_assert(__builtin_offsetof(rnode, rot_ex) == 0x11c, "rnode.rot_ex");
_Static_assert(__builtin_offsetof(rnode, rot_ex_w) == 0x12c, "rnode.rot_ex_w");
_Static_assert(__builtin_offsetof(rnode, child) == 0x130, "rnode.child");
_Static_assert(__builtin_offsetof(rnode, parent) == 0x138, "rnode.parent");
_Static_assert(__builtin_offsetof(rnode, model) == 0x13c, "rnode.model");
_Static_assert(sizeof(rnode) == 0x170, "rnode");
_Static_assert(__builtin_offsetof(rmaterial, c2_wave) == 0x28 && __builtin_offsetof(rmaterial, c2_anim) == 0x48, "rmaterial.c2_wave");
_Static_assert(__builtin_offsetof(rmesh_ctx, nseqs) == 0x58 && __builtin_offsetof(rmesh_ctx, nnodes) == 0x60 &&
               __builtin_offsetof(rmesh_ctx, npts) == 0x6c && __builtin_offsetof(rmesh_ctx, seqs) == 0x1b0 &&
               __builtin_offsetof(rmesh_ctx, pts) == 0x1c4, "rmesh_ctx (animation)");
_Static_assert(__builtin_offsetof(rmesh_ctx, nmat) == 0x54 && __builtin_offsetof(rmesh_ctx, ntracks) == 0x64, "rmesh_ctx");
_Static_assert(__builtin_offsetof(rmesh_ctx, root) == 0x1bc, "rmesh_ctx.root");
_Static_assert(__builtin_offsetof(rmesh_ctx, materials) == 0x1b4, "rmesh_ctx.materials");
_Static_assert(__builtin_offsetof(rmesh_ctx, tracks) == 0x1c0, "rmesh_ctx.tracks");
_Static_assert(__builtin_offsetof(rmesh_ctx, alpha) == 0x1d0, "rmesh_ctx.alpha");
_Static_assert(__builtin_offsetof(rmesh_ctx, c2_set) == 0x1d8, "rmesh_ctx.c2_set");
_Static_assert(__builtin_offsetof(rmesh_ctx, wave_b) == 0x1e0, "rmesh_ctx.wave_b");
_Static_assert(sizeof(rstream) == 32, "rstream");
#endif

extern rmatfx *g_rmatfx;
extern rvsc rs_vsc_tab;                   /* the port's own (retail's initial contents) */
extern rvsc *g_vsc;                       /* rs_vsc_tab, or retail's under rhost */

HRESULT rs_mesh_material(rmesh_ctx *ctx, rmodel *model, rmaterial *mat, uint32_t flags, float alpha);   /* FUN_004e3e80 */
HRESULT rs_mesh_end(rmesh_ctx *m);                                                  /* FUN_004e3e10 */
HRESULT rs_draw_indexed(uint32_t type, int32_t base, uint32_t minv, uint32_t nverts, uint32_t start, uint32_t prims);   /* FUN_00427620 */
uint8_t rs_frustum_sphere(const float c[3], float r);                               /* FUN_00427720 */
void rs_draw_model(rmesh_ctx *ctx, rmodel *m, const D3DMATRIX *world, uint32_t flags);          /* FUN_004e4b10 */
void rs_draw_model_culled(rmesh_ctx *ctx, rmodel *m, const D3DMATRIX *world, uint32_t flags);   /* FUN_004e4800 */
void rs_walk_models(rmesh_ctx *ctx, rnode *n, uint32_t flags);                      /* FUN_004e4e20 */
void rs_walk_models_culled(rmesh_ctx *ctx, rnode *n, uint32_t flags);               /* FUN_004e4e90 */
void rs_draw_tree(rmesh_ctx *ctx, uint32_t flags);                                  /* FUN_004e4e70 */
HRESULT rs_draw_tree_morphed(rmesh_ctx *ctx, uint32_t flags, const rmorph *morph);  /* FUN_004e4ee0 */
struct drawrec_mesh; struct drawrec_tri;
uint32_t rs_rec_mesh(struct drawrec_mesh *r, rmesh_ctx *ctx, rmodel *m, rmaterial *mt, const rsubmesh *s, const D3DMATRIX *world,
                     uint8_t flags);                                                /* FUN_004e2f80 */
void rs_rec_tri(struct drawrec_tri *r, uint32_t mode, rmesh_ctx *ctx, rmodel *m, rmaterial *mt, const rsubmesh *s,
                const D3DMATRIX *world, const uint16_t idx[3], uint8_t flags);    /* FUN_004e2f30 */
