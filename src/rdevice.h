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
    uint8_t gamma_enable, nv_old, simple_windowed, water_vs;            /* +0x3c (nv_old: 0x4d8100's NVIDIA 6.13.10.x < 2832 test) */
#ifndef DE_GAME_YSF
    uint8_t wind_vs, cloud_vs, pointlight_vs, force_mt;                 /* +0x40 */
    uint8_t mipmap, disable_movies, unk_46[2];                          /* +0x44 Mipmap, DisableMovies */
#else
    uint8_t wind_vs, cloud_vs, pointlight_vs, unk_43;                   /* +0x40 (0x596148) */
    uint8_t force_mt, mipmap, disable_movies, unk_47;                   /* +0x44: one byte further on */
#endif
    rd_double aspect[4];                  /* +0x48 0x4d6ff0: how much wider [0] / taller [1] the backbuffer is than
                                             4:3, and [2] / [3] than 2:1 (1.0 when not) — 0x4d7110 / 0x4d7130 */
    uint32_t max_aniso;                   /* +0x68 the device's (0x4d6ed0, from D3DCAPS9) */
    /* +0x6c.. what the chosen mode / device supports (0x4d6ed0; set, never cleared there) */
    uint8_t listed22;                     /* +0x6c the size is listed in X8R8G8B8 */
    uint8_t msaa_ok;                      /* +0x6d some multisample type 1..16 is supported */
    uint8_t tex_x8r8g8b8, tex_a8r8g8b8;   /* +0x6e texture formats */
    uint8_t tex_dxt1, tex_dxt3, tex_v8u8; /* +0x70 */
    uint8_t mip_linear;                   /* +0x73 D3DPTFILTERCAPS_MIPFLINEAR */
    uint8_t blendop;                      /* +0x74 D3DPMISCCAPS_BLENDOP */
    uint8_t dp3;                          /* +0x75 ≥ 2 blend stages and D3DTEXOPCAPS_DOTPRODUCT3 */
    uint8_t bumpenv;                      /* +0x76 D3DTEXOPCAPS_BUMPENVMAP with V8U8 textures */
    uint8_t fullscreen_gamma;             /* +0x77 D3DCAPS2_FULLSCREENGAMMA */
    GUID device_id;                       /* +0x78 DeviceIdentifier */
} rcfg;

typedef struct rdevice {                  /* retail 0x5da308 */
#ifndef DE_GAME_YSF
    float fog_end, fog_start;             /* 0x5da308 300 / 5 (0x4d8800) */
#else
    float fog_start;                      /* 0x5960e8 (Felghana: fog_end lies in rstate, 0x5953bc) */
#endif
    uint32_t fog_color[2];                /* 0x5da310 D3DRS_FOGCOLOR by blend: [0] set by 0x43b430, [1] (additive) .bss 0 */
    uint8_t swvp;                         /* 0x5da318 software vertex processing (buffers in system memory) */
    uint8_t swvp_req;                     /* 0x5da319 behaviour asks for software / mixed vertex processing */
    uint8_t has_ps;                       /* 0x5da31a PixelShaderVersion >= 1.0 */
    uint8_t tex32;                        /* 0x5da31b 32-bit textures: bb_format32 and A8R8G8B8 textures (0x4d8800) */
    uint8_t tex32x;                       /* 0x5da31c bb_format32 and X8R8G8B8 textures */
    uint8_t pad_31d[3];                   /* (Felghana: 0x5960f9..fb, flags other files keep there) */
    IDirect3DDevice9 *dev;                /* 0x5da320 */
    IDirect3D9 *d3d;                      /* 0x5da324 */
#ifdef DE_GAME_YSF
    uint32_t unk_104;                     /* 0x596104 (not the device's: 0x422730 0x4249d0 0x509190) */
#endif
    rcfg cfg;                             /* 0x5da328 */
    D3DCAPS9 caps;                        /* 0x5da3b0 GetDeviceCaps after CreateDevice */
    D3DPRESENT_PARAMETERS pp;             /* 0x5da4e0 */
#ifndef DE_GAME_YSF
    uint32_t ps;                          /* 0x5da518 current pixel shader (cache of 0x4e2ef0 / 0x4e3220) */
#endif
} rdevice;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rcfg) == 0x88, "rcfg");
_Static_assert(__builtin_offsetof(rcfg, msaa_type) == 0x20, "rcfg.msaa_type");
#ifndef DE_GAME_YSF
_Static_assert(__builtin_offsetof(rcfg, mipmap) == 0x44, "rcfg.mipmap");
#else
_Static_assert(__builtin_offsetof(rcfg, mipmap) == 0x45, "rcfg.mipmap");
#endif
_Static_assert(__builtin_offsetof(rcfg, msaa_ok) == 0x6d, "rcfg.msaa_ok");
_Static_assert(__builtin_offsetof(rcfg, aspect) == 0x48 && __builtin_offsetof(rcfg, max_aniso) == 0x68, "rcfg.aspect");
_Static_assert(__builtin_offsetof(rcfg, device_id) == 0x78, "rcfg.device_id");
#ifdef DE_GAME_YSF
_Static_assert(__builtin_offsetof(rdevice, dev) == 0x14 && __builtin_offsetof(rdevice, cfg) == 0x20, "rdevice.dev");
_Static_assert(__builtin_offsetof(rdevice, pp) == 0x1d8 && sizeof(rdevice) == 0x210, "rdevice");
#else
_Static_assert(__builtin_offsetof(rdevice, dev) == 0x18, "rdevice.dev");
_Static_assert(__builtin_offsetof(rdevice, caps) == 0xa8, "rdevice.caps");
_Static_assert(__builtin_offsetof(rdevice, pp) == 0x1d8, "rdevice.pp");
_Static_assert(sizeof(rdevice) == 0x214, "rdevice");
#endif
#endif

extern rdevice *g_rd;
/* the current pixel shader (cache) and the fog's end: Ys VI's block holds both, Felghana's neither */
#ifdef DE_GAME_YSF
extern uint32_t *g_rd_ps;                 /* 0x5c1fa0 */
#define RD_PS (*g_rd_ps)
#define RD_FOG_END (g_rs->fog_end)        /* rstate.h */
#else
#define RD_PS (g_rd->ps)
#define RD_FOG_END (g_rd->fog_end)
#endif
extern float *g_rd_fogvs;                 /* retail .data 0x5697b8 [2]: the vertex shaders' fog, −1 / (end − start) and
                                           * end / (end − start) (0x4d8800; 0x43b520 rewrites them) */

/* the OS / runtime entry points the device init calls (rhost binds them to retail's imports: its D3D proxies, its
 * registry stand-in) */
typedef struct rd_os {
    IDirect3D9 *(WINAPI *Direct3DCreate9)(UINT sdk);
    LONG (WINAPI *RegOpenKeyExA)(HKEY key, LPCSTR sub, DWORD opt, REGSAM sam, PHKEY out);
    LONG (WINAPI *RegQueryValueExA)(HKEY key, LPCSTR name, LPDWORD res, LPDWORD type, LPBYTE data, LPDWORD n);
    LONG (WINAPI *RegCloseKey)(HKEY key);
} rd_os;
extern rd_os g_rd_os;

struct rd_enum;
struct rd_devtype;
struct rd_mode;
void rd_cfg_defaults(rcfg *c);                                                   /* FUN_004d2c90 (thiscall) */
void rd_cfg_caps(rcfg *c, const D3DCAPS9 *caps, const struct rd_devtype *d, const struct rd_mode *m);   /* FUN_004d6ed0 */
uint8_t rd_cfg_reset(rcfg *c, struct rd_enum *e);                               /* FUN_004d7df0 (thiscall) */
void rd_validate(struct rd_enum *e);                                            /* FUN_004d8100 (cdecl) */
void rd_params(const rcfg *src, struct rd_enum *e);                             /* FUN_004d8710 (cdecl) */
void rd_describe(char *buf);                                                    /* FUN_004d78d0 (cdecl) */
uint8_t rd_no_video(void);                                                     /* FUN_004d6fe0: cfg.disable_movies */
void rd_gamma(uint8_t on);                                                      /* FUN_004d7c40 (cdecl) */
HRESULT rd_init(const rcfg *src);                                               /* FUN_004d8800 (cdecl) */
#ifdef DE_GAME_YSF
HRESULT reg_dword(HKEY k, const char *name, DWORD *v);                          /* YSF_00528390 */
#endif
