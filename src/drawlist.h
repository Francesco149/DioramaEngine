/* drawlist.h — the renderer's per-layer draw lists (retail: 14 layers, flushed once per frame
 * by 0x4dd9b0). Game objects append variable-size records to a layer's byte buffer
 * (FUN_004dd6b0 / FUN_004dd6f0); the flush walks each layer by the records' size bytes, sorts
 * the record pointers (FUN_004dd4d0 depth-first or FUN_004dd5c0 batch-first, chosen by the
 * layer's flag) and dispatches on the record type.
 *
 * Sort keys compare by the SIGN OF THE WRAPPING 32-bit DIFFERENCE (`sub; jns`), not as signed
 * integers — the batch key is often a pointer (an IDirect3DTexture9*: engine quirk #9).
 *
 * The layer table has retail's exact layout and is reached through g_drawlayers, so
 * tools/rhost can bind the port to retail's own table (dx9 0x5e27b8). */
#pragma once
#include <stdint.h>

#define DRAW_LAYERS 14

typedef struct drawrec {          /* the header every record starts with */
    int32_t key0;                 /* +0 batch key (texture / material pointer, …) */
    int32_t key1;                 /* +4 depth key (e.g. 10000 × a quantized squared distance) */
    uint8_t size;                 /* +8 record bytes: the flush's stride */
    uint8_t type;                 /* +9 the flush's dispatch (0 = callback at +0xC with arg +0x10) */
    uint8_t unk_a;                /* +A the allocators write +8 as one dword: size + (type << 8) */
    uint8_t flags;                /* +B per type (meshes: the material flags handed to 0x4e3e80) */
} drawrec;

typedef struct drawlayer {        /* retail 0x5e27b8, 16 bytes per layer */
    uint8_t *base;                /* +0 operator new[](cap) at renderer init (0x4da100) */
    uint32_t cap;                 /* +4 */
    uint32_t used;                /* +8 bytes appended this frame */
    int32_t by_depth;             /* +C sort: nonzero → draw_sort_depth, 0 → draw_sort_batch */
} drawlayer;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(drawrec) == 12, "drawrec");
_Static_assert(sizeof(drawlayer) == 16, "drawlayer");
#endif

extern drawlayer *g_drawlayers;   /* [DRAW_LAYERS] */

void *draw_alloc(uint32_t layer, uint32_t type, uint32_t size);                    /* FUN_004dd6b0 */
void *draw_alloc_n(uint32_t layer, uint32_t type, uint32_t size, int32_t *count);  /* FUN_004dd6f0 */
void draw_sort_depth(drawrec **a, int32_t n);   /* FUN_004dd4d0: key1 desc, then key0 desc */
void draw_sort_batch(drawrec **a, int32_t n);   /* FUN_004dd5c0: key0 desc, then key1 desc */
#ifdef DE_GAME_YSF
void isort_depth(drawrec **a, int32_t n);                    /* YSF_005178f0 */
void isort_batch(drawrec **a, int32_t n);                    /* YSF_00517970 */
#endif
