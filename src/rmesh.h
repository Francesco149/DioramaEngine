/* rmesh.h — the model draw path of the renderer (retail 0x4e3e80 sets a mesh's material up,
 * 0x4e3e10 ends it). Only the fields the ported functions touch are named so far.
 * docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rmesh_ctx {                /* the `this` of 0x4e3e80 / 0x4e3e10 (draw record +16) */
    uint8_t unk_000[0x1b4];
    uint32_t textured;                    /* +0x1b4 0: the flat pass (mode 0x3d00, pixel shader 0) */
    uint8_t unk_1b8[0x1c];
    void *morph;                          /* +0x1d4 (0x4e3e80: two extra streams when set) */
    uint32_t c2_set;                      /* +0x1d8 VS constant c2 holds the material colour */
} rmesh_ctx;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rmesh_ctx, c2_set) == 0x1d8, "rmesh_ctx.c2_set");
#endif

HRESULT rs_mesh_end(rmesh_ctx *m);        /* FUN_004e3e10 */
