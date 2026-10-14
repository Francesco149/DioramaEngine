/* rscene.h — per-frame scene state the renderer reads (retail dx9 .data 0x5e6298..0x5e6418:
 * light count and shader family, vertex-shader constants, light terms, the layer-12 effects of the
 * flush) and the special textures before the draw-layer table (0x5e2780..0x5e27b8). Retail layout
 * behind g_scene / g_rspecial (tools/rhost binds them). docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>

typedef struct rscene {                   /* retail 0x5e6298 */
    uint32_t lights;                      /* 0x5e6298 light count 0..4: the _lN / _sN shader variant */
    uint32_t unk_29c;
    uint32_t alt_lights;                  /* 0x5e62a0 the _sN shader family */
    uint32_t overlay;                     /* 0x5e62a4 the flush's layer-12 quad (cleared after each flush) */
    uint32_t unk_2a8;                     /* 0x5e62a8 */
    uint32_t fx_2ac[6];                   /* 0x5e62ac..0x5e62c0 layer-12 effect parameters (the flush) */
    uint8_t quad[0x70];                   /* 0x5e62c4 4 pre-transformed vertices, 28 bytes each */
    uint32_t c3[4];                       /* 0x5e6334 VS constant c3 (floats); c3[2] (0x5e633c), tested as a
                                             dword, also selects the cover-map path */
    uint32_t id_bits;                     /* 0x5e6344 OR'd into a material's render mode (cover path) */
    uint32_t id_bits2;                    /* 0x5e6348 (0x4e3e80) */
    uint32_t resolve;                     /* 0x5e634c the flush first runs 0x4f17f0 */
    uint8_t quad2[0x70];                  /* 0x5e6350 */
    uint32_t unk_3c0, unk_3c4;            /* 0x5e63c0 */
    float light[5][4];                    /* 0x5e63c8 light terms; [2] → c22, [4] → c19 (0x4da020) */
} rscene;

typedef struct rspecial {                 /* retail 0x5e2780 */
    uint32_t tex[3];                      /* 0x5e2780 textures set by 0x43dc20 / 0x43dc10 / 0x43dc00; [1] the cover map */
    uint32_t unk_78c[11];                 /* 0x5e278c render targets (0x4da4b0 / 0x4daa60), more textures */
} rspecial;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(rscene, quad) == 0x2c, "rscene.quad");
_Static_assert(__builtin_offsetof(rscene, c3) == 0x9c, "rscene.c3");
_Static_assert(__builtin_offsetof(rscene, light) == 0x130, "rscene.light");
_Static_assert(sizeof(rscene) == 0x180, "rscene");
_Static_assert(sizeof(rspecial) == 0x38, "rspecial");
#endif

extern rscene *g_scene;
extern rspecial *g_rspecial;
