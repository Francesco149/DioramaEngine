/* rscene.h — per-frame scene state the renderer reads (retail dx9 .data 0x5e6298..0x5e6418:
 * light count and shader family, vertex-shader constants, light terms, the layer-12 effects of the
 * flush) and the special textures before the draw-layer table (0x5e2780..0x5e27b8). Retail layout
 * behind g_scene / g_rspecial (tools/rhost binds them). docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef struct rscene {                   /* retail 0x5e6298 */
    uint32_t lights;                      /* 0x5e6298 light count 0..4: the _lN / _sN shader variant */
    uint32_t unk_29c;
    uint32_t alt_lights;                  /* 0x5e62a0 the _sN shader family */
    uint32_t overlay;                     /* 0x5e62a4 the flush's layer-12 quad (cleared after each flush) */
    uint32_t unk_2a8;                     /* 0x5e62a8 */
#ifdef DE_GAME_YSF
    uint32_t unk_b44;                     /* 0x605b44 */
#else
    float fade;                           /* 0x5e62ac layer 12: the quad again, mode 0x1041, alpha from fade */
#endif
    float blur;                           /* 0x5e62b0 layer 12: radial blur strength (with blur_n) */
    uint32_t blur_n;                      /* 0x5e62b4 radial blur rings (at most 8 drawn) */
    float blur_step;                      /* 0x5e62b8 scale step per ring */
#ifdef DE_GAME_YSF
    float fade;                           /* 0x605b54 (a lead: datawalk, 2 votes to 1 for 0x605b44) */
    uint32_t unk_b58;
#endif
    float blur_cx, blur_cy;               /* 0x5e62bc the blur centre, screen pixels */
    uint8_t quad[0x70];                   /* 0x5e62c4 4 pre-transformed vertices, 28 bytes each */
#ifdef DE_GAME_YSF
    uint8_t grid[72][28];                 /* 0x605bd4 the full-screen quad cut 3 x 5, one strip, twice (0x51aaf0) */
    int32_t grid_ofs[72];                 /* 0x6063b4 per vertex, 0..360 in steps of 60 */
    uint32_t unk_4d4;                     /* 0x6064d4 */
#endif
    uint32_t c3[4];                       /* 0x5e6334 VS constant c3 (floats); c3[2] (0x5e633c), tested as a
                                             dword, also selects the cover-map path */
    uint32_t id_bits;                     /* 0x5e6344 OR'd into a material's render mode (cover path) */
    uint32_t id_bits2;                    /* 0x5e6348 (0x4e3e80) */
    uint32_t resolve;                     /* 0x5e634c the flush first runs 0x4f17f0 */
#ifdef DE_GAME_YSF
    uint32_t unk_4f4;                     /* 0x6064f4 */
#endif
    uint8_t quad2[0x70];                  /* 0x5e6350 the radial blur's ring quad */
    uint32_t unk_3c0, unk_3c4;            /* 0x5e63c0 */
    float light[5][4];                    /* 0x5e63c8 light terms; [2] → c22, [4] → c19 (0x4da020) */
} rscene;

typedef struct rspecial {                 /* retail 0x5e2780 (proxy pointers under rhost) */
    uint32_t tex[3];                      /* 0x5e2780 textures set by 0x43dc20 / 0x43dc10 / 0x43dc00; [1] the cover map */
    uint32_t unk_78c;                     /* 0x5e278c (0x4daa60) */
    uint32_t resolve_rt, unk_794, resolve_ds;   /* 0x5e2790 / 0x5e2798 targets of 0x4f17f0 */
    uint32_t overlay_rt, overlay_ds;      /* 0x5e279c / 0x5e27a0 the flush's layer-12 overlay targets (0x4da4b0) */
    uint32_t overlay_tex;                 /* 0x5e27a4 the texture the layer-12 quads sample */
    uint32_t tex_7a8;                     /* 0x5e27a8 (0x4e3e80) */
    uint32_t unk_7ac[2];                  /* 0x5e27ac */
    uint32_t seq;                         /* 0x5e27b4 draw-record sequence: key0 = seq++ & 0xffffff */
} rspecial;

#if UINTPTR_MAX == 0xffffffffu
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(rscene, quad) == 0x34 && __builtin_offsetof(rscene, c3) == 0x9a8, "rscene.quad");
_Static_assert(__builtin_offsetof(rscene, unk_3c0) == 0xa38 && sizeof(rscene) == 0xa90, "rscene");
#else
_Static_assert(__builtin_offsetof(rscene, quad) == 0x2c, "rscene.quad");
_Static_assert(__builtin_offsetof(rscene, c3) == 0x9c, "rscene.c3");
_Static_assert(__builtin_offsetof(rscene, light) == 0x130, "rscene.light");
_Static_assert(sizeof(rscene) == 0x180, "rscene");
#endif
_Static_assert(sizeof(rspecial) == 0x38, "rspecial");
#endif

typedef struct rplight {                  /* retail 0x5e6218 [4]: the scene's point lights ([3] the lantern's, 0x438230); their two
                                           * terms in rquads.unk_61f8 (both 0: off) */
    float pos[3];
    uint32_t unk_c;
    float color[4];
} rplight;

typedef struct rplights_vs {              /* retail 0x5e6418: c8.. of the point-light shaders (0x4daf50), the lights on, packed */
    float a[4], b[4];                     /* c8 / c9 their two terms */
    struct { float pos[4], color[4]; } l[4];   /* c10.. the view-space position (xyz written), the colour */
    uint32_t unk_a0;
    uint32_t guard;                       /* 0x5e64bc bit 0: this block's guard (a function static's) */
} rplights_vs;
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rplight) == 0x20 && __builtin_offsetof(rplights_vs, guard) == 0xa4, "rplights");
#endif

extern rscene *g_scene;
extern rplight *g_rplights;               /* retail 0x5e6218 [4] */
extern rplights_vs *g_rplights_vs;        /* retail 0x5e6418 */
extern const float *g_vs_c0;              /* retail .data 0x5697a8 [4]: VS c0 = { 0, 0.5, 1, 2 } (0x4daf50 its only reader) */
extern rspecial *g_rspecial;

void rs_scene_reset(void);                /* FUN_004d9110: the layers emptied, the batches' bookkeeping reset */
void rs_c3_reset(void);                   /* FUN_004d91e0: VS c3 = 0, 0, 0.0125, 0.4 */
void rs_lights_reset(void);               /* FUN_004dab30: the default light terms */
extern const D3DVIEWPORT9 *g_rs_overlay_vp;   /* retail .data 0x569e68: the overlay target's viewport */
int32_t rs_clear(uint32_t flags, uint32_t color, uint32_t stencil);   /* FUN_004d7bc0 (cdecl): z 1 */
int32_t rs_render_setup(uint32_t flags);  /* FUN_004dd770 (cdecl): the frame's targets, viewport, then the clear */
void rs_lights_upload(void);              /* FUN_004daf50: the frame's light constants */
void rs_light_set(int32_t k, const float *pos, const float *color, float a, float b);   /* FUN_00436240 (cdecl) */
