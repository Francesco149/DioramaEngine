/* rdevice.h — the renderer's device globals (retail dx9 .data 0x5da308..0x5da51c,
 * `lowlv\d3d\d3d_core.cpp`): fog range and colours, capability flags, the IDirect3D9 and the
 * device, the renderer config (FUN_00406960 fills it from ys6_win.ini, 0x4d8710 copies it here,
 * 0x4d8100 validates it), the device caps, the present parameters and the current pixel shader.
 * Retail layout, reached through g_rd so tools/rhost can bind the port to retail's own block.
 * docs/findings/renderer-state.md. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

typedef double rd_double __attribute__((aligned(4)));   /* keeps sizeof(rdevice) retail's 0x214 (an
                                                         * 8-aligned double would pad the block's end) */

typedef struct rcfg {                     /* retail 0x5da328 (ini keys: [renderer]) */
    HWND hwnd;                            /* +0x00 */
    uint32_t behavior;                    /* +0x04 CreateDevice flags (0x4d8800) */
    int32_t device;                       /* +0x08 Device = D3DDEVTYPE - 1; -1 = unset (quirk #4) */
    int32_t adapter;                      /* +0x0c Adapter */
    int32_t bb_width, bb_height;          /* +0x10 BackBufferWidth / BackBufferHeight */
    uint8_t stretch_aspect, pad_19[3];    /* +0x18 StretchAspect */
    int32_t refresh_rate;                 /* +0x1c RefreshRate */
    uint32_t msaa_type;                   /* +0x20 MultiSampleType(dx9) */
    uint32_t msaa_quality;                /* +0x24 MultiSampleQuality(dx9) */
    uint32_t tex_filter;                  /* +0x28 TextureFilter: row of the filter table (unchecked) */
    uint32_t anisotropy;                  /* +0x2c Anisotropy */
    float gamma;                          /* +0x30 GammaValue */
    uint8_t bb_format32, windowed, wait_vsync, force_swvp;              /* +0x34 */
    uint8_t triple_buffer, compressed_tex, lowreso_tex, sort_alpha_tex; /* +0x38 */
    uint8_t gamma_enable, unk_3d, simple_windowed, water_vs;            /* +0x3c */
    uint8_t wind_vs, cloud_vs, pointlight_vs, force_mt;                 /* +0x40 */
    uint8_t mipmap, disable_movies, unk_46[2];                          /* +0x44 Mipmap, DisableMovies */
    rd_double aspect[4];                  /* +0x48 0x4d6ff0: how much wider [0] / taller [1] the backbuffer is than
                                             4:3, and [2] / [3] than 2:1 (1.0 when not) — 0x4d7110 / 0x4d7130 */
    uint32_t max_aniso;                   /* +0x68 the device's (0x4d6ed0, from D3DCAPS9) */
    uint8_t unk_6c;                       /* +0x6c */
    uint8_t msaa_ok;                      /* +0x6d some multisample type 1..16 is supported (0x4d6ed0) */
    uint8_t unk_6e[10];                   /* +0x6e device capability bytes (0x4d6ed0) */
    GUID device_id;                       /* +0x78 DeviceIdentifier */
} rcfg;

typedef struct rdevice {                  /* retail 0x5da308 */
    float fog_end, fog_start;             /* 0x5da308 300 / 5 (0x4d8800) */
    uint32_t fog_color[2];                /* 0x5da310 D3DRS_FOGCOLOR by blend: [0] set by 0x43b430, [1] (additive) .bss 0 */
    uint8_t swvp;                         /* 0x5da318 software vertex processing (buffers in system memory) */
    uint8_t swvp_req;                     /* 0x5da319 behaviour asks for software / mixed vertex processing */
    uint8_t has_ps;                       /* 0x5da31a PixelShaderVersion >= 1.0 */
    uint8_t unk_31b, unk_31c, pad_31d[3]; /* 0x5da31b / 0x5da31c from cfg +0x6f / +0x6e when bb_format32 */
    IDirect3DDevice9 *dev;                /* 0x5da320 */
    IDirect3D9 *d3d;                      /* 0x5da324 */
    rcfg cfg;                             /* 0x5da328 */
    D3DCAPS9 caps;                        /* 0x5da3b0 GetDeviceCaps after CreateDevice */
    D3DPRESENT_PARAMETERS pp;             /* 0x5da4e0 */
    uint32_t ps;                          /* 0x5da518 current pixel shader (cache of 0x4e2ef0 / 0x4e3220) */
} rdevice;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rcfg) == 0x88, "rcfg");
_Static_assert(__builtin_offsetof(rcfg, msaa_type) == 0x20, "rcfg.msaa_type");
_Static_assert(__builtin_offsetof(rcfg, mipmap) == 0x44, "rcfg.mipmap");
_Static_assert(__builtin_offsetof(rcfg, msaa_ok) == 0x6d, "rcfg.msaa_ok");
_Static_assert(__builtin_offsetof(rcfg, aspect) == 0x48 && __builtin_offsetof(rcfg, max_aniso) == 0x68, "rcfg.aspect");
_Static_assert(__builtin_offsetof(rcfg, device_id) == 0x78, "rcfg.device_id");
_Static_assert(__builtin_offsetof(rdevice, dev) == 0x18, "rdevice.dev");
_Static_assert(__builtin_offsetof(rdevice, caps) == 0xa8, "rdevice.caps");
_Static_assert(__builtin_offsetof(rdevice, pp) == 0x1d8, "rdevice.pp");
_Static_assert(sizeof(rdevice) == 0x214, "rdevice");
#endif

extern rdevice *g_rd;
