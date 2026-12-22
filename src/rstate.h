/* rstate.h — the renderer's Direct3D state shadow (retail: .data 0x5d9568..0x5da308) and its
 * compare-then-set setters, plus the packed render-mode select on top of it. Every state write goes
 * through the shadow, so retail issues a D3D call only when a value changes; the shadow is
 * invalidated after CreateDevice / Reset, then filled with the defaults. docs/findings/renderer-state.md.
 *
 * All state has retail's exact layout and is reached through pointers, so tools/rhost can bind
 * the port to retail's own globals (dx9: g_rs 0x5d9568, g_rd 0x5da308 — the device, the config,
 * the caps, the current pixel shader —, g_vbufs 0x569e98, g_ibufs 0x5e289c). The cached values are
 * what retail passed to D3D (proxy pointers under rhost). Not ported: 0x4e2ef0 / 0x4e3220 (set the
 * pixel shader through the cache), 0x4e11f0 (forget shaders + streams), 0x442790 (cached SetFVF) —
 * no direct call to them in this build. */
#pragma once
#include <stdint.h>
#include <d3d9.h>
#include "d3dbuf.h"
#include "rdevice.h"

#define RS_NVB 8                                  /* the fixed dynamic vertex buffers */
#define RS_NIB 4                                  /* the fixed index buffers */
#define RS_UNKNOWN 0x7FFFFFFFu                    /* "no value cached" (streams, TSS) */
#define RS_RS_UNKNOWN 0x7F7FFFFFu                 /* "no value cached" (render states) */

typedef struct rs_shader { IDirect3DVertexDeclaration9 *decl; IDirect3DVertexShader9 *vs; } rs_shader;

typedef struct rstate {                           /* retail 0x5d9568 */
    IDirect3DVertexDeclaration9 *decl[15];        /* 0x5d9568 created by 0x4ef700 */
#ifndef DE_GAME_YSF
    uint32_t unk_5a4;                             /* 0x5d95a4 (no xrefs) */
#endif
    uint32_t stream_vb[4];                        /* 0x5d95a8 SetStreamSource cache (IDirect3DVertexBuffer9*) */
    uint32_t vs;                                  /* 0x5d95b8 current vertex shader */
    uint32_t fvf;                                 /* 0x5d95bc current FVF (0 after a shader bind) */
    uint32_t mode;                                /* 0x5d95c0 current blend/state id (0x4e1880) */
    uint32_t tex[4];                              /* 0x5d95c4 SetTexture cache */
    IDirect3DPixelShader9 *ps[3];                 /* 0x5d95d4 */
#ifdef DE_GAME_YSF
    float fog_end;                                /* 0x5953bc the fog's end (Ys VI keeps it in rdevice) */
#endif
    rs_shader shader[222];                        /* 0x5d95e0 vertex declaration + shader pairs */
    uint32_t samp[4][14];                         /* 0x5d9cd0 by D3DSAMPLERSTATETYPE */
    uint32_t tss[4][33];                          /* 0x5d9db0 by D3DTEXTURESTAGESTATETYPE */
    uint32_t rs[210];                             /* 0x5d9fc0 by D3DRENDERSTATETYPE */
} rstate;

#if UINTPTR_MAX == 0xffffffffu
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(rstate, stream_vb) == 0x40, "rstate.stream_vb");
#else
_Static_assert(__builtin_offsetof(rstate, stream_vb) == 0x3c, "rstate.stream_vb");      /* base 0x595348 */
#endif
_Static_assert(__builtin_offsetof(rstate, shader) == 0x78, "rstate.shader");
_Static_assert(__builtin_offsetof(rstate, samp) == 0x768, "rstate.samp");
_Static_assert(__builtin_offsetof(rstate, rs) == 0xa58, "rstate.rs");
_Static_assert(sizeof(rstate) == 0xda0, "rstate");
#endif

extern rstate *g_rs;
extern d3dvbuf *g_vbufs;                          /* [RS_NVB] */
extern d3dibuf *g_ibufs;                          /* [RS_NIB] */

uint32_t rs_set_texture(uint32_t stage, IDirect3DBaseTexture9 *t);              /* FUN_00424aa0 */
uint32_t rs_set_tss(uint32_t stage, uint32_t state, uint32_t value);             /* FUN_00442750 */
uint32_t rs_set_sampler(uint32_t stage, uint32_t type, uint32_t value);          /* FUN_0043dba0 */
void rs_tss_save(uint32_t *out, int32_t n);       /* FUN_004e2890 / YSF_00521210: stages 0..n − 1, states 1..6 → out[6 n] */
void rs_tss_restore(const uint32_t *in, int32_t n); /* FUN_004e29a0 / YSF_00521300 (stage 1's ALPHAARG1 from in[0]: retail quirk) */
uint32_t rs_set_stream(uint32_t n, IDirect3DVertexBuffer9 *vb, uint32_t stride); /* FUN_004d8e40 */
void rs_set_rs_cached(D3DRENDERSTATETYPE state, uint32_t value);  /* retail's inline compare-then-set */

/* a strength in [0, 1) as the texture factor's alpha: the mantissa bits of (s + 1), saturated at 2
 * (inlined in retail: x87 sum stored as a float, under the in-game 24-bit precision control) */
static inline uint32_t rs_alpha_factor(float s)
{
    float v = s + 1.0;
    uint32_t b;
    __builtin_memcpy(&b, &v, 4);
    return -(b >> 30) | (b << 9) | 0xFFFFFFu;
}
HRESULT rs_bind_shader(uint32_t idx);                                            /* FUN_004d9e10 */
HRESULT rs_invalidate(void);                                                     /* FUN_004e2cd0 */
HRESULT rs_defaults(void);                                                       /* FUN_004e1220 */

/* The render mode: one packed id selects the texture-stage combiner, addressing, filtering, cull,
 * depth, blend, alpha test and fog (FUN_004e1880; bits in rstate.c). rs_select_cached skips it when
 * `id` is the current mode (FUN_00424a80). Both return what retail leaves in EAX. */
uint32_t rs_select(uint32_t id);
uint32_t rs_select_cached(uint32_t id);

typedef struct rvert24 { float x, y, z; uint32_t color; float u, v; } rvert24;     /* VB 1 */
typedef struct rvert28 { float x, y, z; uint32_t d0, d1; float u, v; } rvert28;    /* VB 2 (shader pairs 3, 17…) */

/* bind fixed vertex buffer k to stream 0 (the four pre-transformed formats also set their FVF) */
d3dvbuf *rs_bind_vb_tl_ds(void);        /* FUN_004d9600: VB 4, FVF XYZRHW|DIFFUSE|SPECULAR, 24 bytes */
d3dvbuf *rs_bind_vb_tl_d_t1(void);      /* FUN_004d9680: VB 5, XYZRHW|DIFFUSE|TEX1, 28 */
d3dvbuf *rs_bind_vb_tl_ds_t1(void);     /* FUN_004d9700: VB 6, XYZRHW|DIFFUSE|SPECULAR|TEX1, 32 */
d3dvbuf *rs_bind_vb_tl_ds_t2(void);     /* FUN_004d9780: VB 7, XYZRHW|DIFFUSE|SPECULAR|TEX2, 40 */
d3dvbuf *rs_bind_vb_quads(void);        /* FUN_004d9860: VB 2 (28-byte stride), shader path: no FVF */
d3dvbuf *rs_bind_vb_quads_vs3(void);    /* FUN_004dad80: shader pair 3, then VB 2 */
d3dvbuf *rs_bind_vb_tris_vs17(void);    /* FUN_004dad00: shader pair 17, then VB 1 (24-byte stride) */

/* renderer.DP3Bump (ys6_win.ini, read by 0x407c70; cleared without the device cap 0x5da39d): the model
 * draw callbacks then pass tree flags 0x300 instead of 0x100. Retail .data 0x5676ad; the port's engine
 * config does not read it yet (PORT-DEBT engine-config) */
extern uint8_t *g_dp3bump;

/* SetIndices(fixed index buffer k), uncached */
d3dibuf *rs_set_indices_0(void);        /* FUN_004d9980 */
d3dibuf *rs_set_indices_1(void);        /* FUN_004d99a0 */
d3dibuf *rs_set_indices_2(void);        /* FUN_004d99c0 */
d3dibuf *rs_set_indices_3(void);        /* FUN_004d99e0 */
