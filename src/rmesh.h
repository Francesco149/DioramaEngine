/* rmesh.h — the model draw path of the renderer: a mesh's material setup (retail FUN_004e3e80:
 * vertex streams, index buffer, textures, render mode, texture factor, vertex shader, c2, the
 * wind / water shader constants) and its end (0x4e3e10). Retail layouts; only the fields the
 * ported functions touch are named. docs/findings/renderer-state.md. */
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

typedef struct rmodel {                   /* the second argument of 0x4e3e80 */
    uint8_t unk_00[0x50];
    uint32_t vs_base;                     /* +0x50 the skinned family's first vertex shader */
    uint32_t skinned;                     /* +0x54 streams 1 (+2): weights / morph targets */
    uint32_t kind;                        /* +0x58 26 / 73: a material family; else the vertex shader itself */
    uint8_t unk_5c[8];
    rstream *streams;                     /* +0x64 [0] base, [1] second stream, [k+1] morph target k */
    IDirect3DIndexBuffer9 **ib;           /* +0x68 */
} rmodel;

typedef struct rmaterial {                /* the third argument of 0x4e3e80 */
    uint32_t flags;                       /* +0x00 bit 1 c2 colour, 0/3 alpha, 5 water, 6 wind, 7 additive,
                                                     8 the second-texture path (id_bits2) */
    uint32_t tf;                          /* +0x04 texture factor RGB */
    uint32_t mode;                        /* +0x08 render-mode bits (rs_select) */
    float alpha;                          /* +0x0C the draw record hands it along */
    uint8_t unk_10[8];
    float c2[4];                          /* +0x18 VS constant c2 (flag bit 1) */
    uint8_t unk_28[0x60];
    uint32_t tex_a, tex_b, tex_c;         /* +0x88 / +0x8C / +0x90 textures by stage use */
} rmaterial;

typedef struct rmorph { uint32_t a, b; } rmorph;   /* morph targets: streams[a + 1], streams[b + 1] */

typedef struct rmesh_ctx {                /* the `this` of 0x4e3e80 / 0x4e3e10 (draw record +0x10) */
    uint8_t unk_000[0x1b4];
    uint32_t textured;                    /* +0x1b4 0: the flat pass (mode 0x3d00, pixel shader 0) */
    uint8_t unk_1b8[0x1c];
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
    float wind[16];                       /* 0x56a090 [0] set per mesh; then pi, 2 pi, 1/2pi, cos / sin series */
    float water[16];                      /* 0x56a0d0 [0..2] set per mesh */
} rvsc;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rmodel, streams) == 0x64, "rmodel.streams");
_Static_assert(__builtin_offsetof(rmaterial, tex_a) == 0x88, "rmaterial.tex_a");
_Static_assert(__builtin_offsetof(rmesh_ctx, c2_set) == 0x1d8, "rmesh_ctx.c2_set");
_Static_assert(__builtin_offsetof(rmesh_ctx, wave_b) == 0x1e0, "rmesh_ctx.wave_b");
_Static_assert(sizeof(rstream) == 32, "rstream");
#endif

extern rmatfx *g_rmatfx;
extern rvsc rs_vsc_tab;                   /* the port's own (retail's initial contents) */
extern rvsc *g_vsc;                       /* rs_vsc_tab, or retail's under rhost */

HRESULT rs_mesh_material(rmesh_ctx *ctx, rmodel *model, rmaterial *mat, uint32_t flags, float alpha);   /* FUN_004e3e80 */
HRESULT rs_mesh_end(rmesh_ctx *m);        /* FUN_004e3e10 */
