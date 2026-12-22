/* rflush.h — the frame's draw-list flush (retail FUN_004dd9b0, run by the pump before
 * EndScene): every one of the 14 layers is walked, sorted and dispatched on the record type —
 * callbacks, meshes, batched quads, batched mesh triangles — with extra passes after layer 5 (the
 * scene's 10 triangle lists) and layer 12 (overlay / fade / radial-blur quads). Its staging
 * buffers are retail .bss and part of the state: retail layout behind g_rbatch / g_rquads
 * (tools/rhost binds 0x5dd77c / 0x5e2930). The resolve pass (0x4f17f0) and the draw callbacks are
 * reached through g_rflush_calls.
 * docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "drawlist.h"
#include "rmesh.h"

#define RB_TRIS 682                       /* index-staging slots (6 bytes: one triangle) */
#define RB_RECS 0x1000                    /* record pointers per layer */
#define RQ_QUADS 128

typedef struct rbatch {                   /* retail 0x5dd77c */
    uint32_t rt_state;                    /* 0x5dd77c render-target state (0x4dd770 / 0x4dd840; the overlay sets 4) */
    uint16_t tri[RB_TRIS][3];             /* 0x5dd780 type-3 index staging (end 0x5de77c) */
    uint32_t unk_77c;                     /* 0x5de77c */
    drawrec *recs[RB_RECS];               /* 0x5de780 the layer being flushed, sorted */
} rbatch;

typedef struct rtrilist {                 /* 20 bytes: a scene triangle list drawn after layer 5 */
    const void *verts;                    /* +0 24-byte vertices, 3 per triangle */
    uint32_t cap;                         /* +4 triangles it holds */
    uint32_t mode;                        /* +8 render mode (rs_select) */
    uint32_t count;                       /* +C triangles (reset each frame by 0x4d9110) */
    uint32_t tex;                         /* +10 stage-0 texture */
} rtrilist;

typedef struct rquads {                   /* retail 0x5e2930 */
    uint8_t quad[RQ_QUADS][0x70];         /* type-2 vertex staging: 4 × 28 bytes per quad */
#ifndef DE_GAME_YSF
#define RQ_LISTS 10
    rtrilist lists[RQ_LISTS];             /* 0x5e6130 */
#else
#define RQ_LISTS 11
    rtrilist lists[RQ_LISTS];             /* 0x6059b0 */
    uint32_t unk_a8c;
#endif
    uint32_t unk_61f8[2][4];              /* 0x5e61f8 / 0x5e6208 (0x4d9060 / 0x4daf50 read, 0x436240 / 0x438230 write;
                                           * zeroed by 0x4d9110): [0][3] / [1][3] the lantern's range terms (floats) */
} rquads;

/* the record layouts by type (header: drawlist.h) */
typedef struct drawrec_cb {               /* type 0 */
    drawrec h;
    void (*fn)(drawrec *r, uint32_t arg); /* +C cdecl */
    uint32_t arg;                         /* +10 */
} drawrec_cb;
typedef struct drawrec_mesh {             /* type 1: one submesh */
    drawrec h;
    rmesh_ctx *ctx;                       /* +C */
    rmodel *model;                        /* +10 */
    rmaterial *mat;                       /* +14 (its alpha goes along) */
    const rsubmesh *sub;                  /* +18 */
    const D3DMATRIX *world;               /* +1C */
} drawrec_mesh;
typedef struct drawrec_quad {             /* type 2: batched by key0 */
    drawrec h;
    uint32_t mode;                        /* +C a material render mode (rs_material_shader) */
    const D3DMATRIX *world;               /* +10 */
    uint32_t tex;                         /* +14 */
    const void *verts;                    /* +18 4 × 28 bytes */
} drawrec_quad;
typedef struct drawrec_tri {              /* type 3: one triangle of a mesh, batched by key0 */
    drawrec h;
    uint32_t mode;                        /* +C the material's mode | 0x800 (0x4e4b10) */
    rmesh_ctx *ctx;                       /* +10 */
    rmodel *model;                        /* +14 */
    rmaterial *mat;                       /* +18 */
    const rsubmesh *sub;                  /* +1C */
    const D3DMATRIX *world;               /* +20 */
    uint16_t idx[3];                      /* +24 */
    uint8_t unk_2a[10];
} drawrec_tri;                            /* 0x34 bytes */

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rbatch, recs) == 0x5de780 - 0x5dd77c, "rbatch.recs");
_Static_assert(sizeof(rbatch) == 0x5e2780 - 0x5dd77c, "rbatch");
_Static_assert(__builtin_offsetof(rquads, lists) == 0x5e6130 - 0x5e2930, "rquads.lists");
_Static_assert(sizeof(rtrilist) == 20, "rtrilist");
_Static_assert(__builtin_offsetof(drawrec_mesh, world) == 0x1c, "drawrec_mesh");
_Static_assert(__builtin_offsetof(drawrec_quad, verts) == 0x18, "drawrec_quad");
_Static_assert(__builtin_offsetof(drawrec_tri, idx) == 0x24 && sizeof(drawrec_tri) == 0x34, "drawrec_tri");
_Static_assert(sizeof(drawrec_mesh) == 0x20, "drawrec_mesh");
#endif

extern rbatch *g_rbatch;
extern rquads *g_rquads;

/* Retail functions the flush still reaches, one pointer per RETAIL CALL SITE: tools/rhost runs each
 * exactly where retail's own call would run (its retail call gates: same stack address, dead stack
 * zeroed in every run). The port's defaults: direct calls / PORT-DEBT stubs. */
typedef void drawcb_fn(drawrec *r, uint32_t arg);
typedef struct rflush_calls {
    void (*draw_cb)(drawcb_fn *fn, drawrec *r, uint32_t arg);   /* 0x4ddce7 type-0 callback */
    void (*resolve)(void);                                                        /* 0x4dd9dc → 0x4f17f0 (rs_resolve) */
    void (*draw_cb2)(drawcb_fn *fn, drawrec *r, uint32_t arg);  /* 0x4f16d0 the resolve pass's */
} rflush_calls;
extern rflush_calls g_rflush_calls;

int rs_draw_mesh_rec(drawrec_mesh *r);    /* FUN_004e4aa0 */
uint8_t rs_flush(void);                   /* FUN_004dd9b0 */
void rs_resolve(void);                    /* FUN_004f17f0 */
void rs_resolve_flush(void);              /* FUN_004f1330 */
void draw_sort_depth_n(drawrec **recs, int32_t n);   /* FUN_004dd5a0 (cdecl) */
void draw_sort_batch_n(drawrec **recs, int32_t n);   /* FUN_004dd690 (cdecl) */
