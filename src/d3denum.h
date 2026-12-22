/* d3denum.h — the Direct3D enumeration (retail's DirectX-SDK-style framework object: ctor 0x4efa50, a 443,188-byte local
 * of the device init 0x4d8800 and the reset 0x4d8560): up to 4 adapters × 5 device-type slots (HAL and REF filled) ×
 * 150 display sizes, each with what the device supports in the adapter's format (depth buffers, texture formats,
 * multisampling, the vertex processing to create it with) and its refresh rates. Filled by 0x4f0500, read by the
 * config validation 0x4d8100 and the defaults 0x4d7df0 (src/rdevice.h). Retail layout. */
#pragma once
#include <stdint.h>
#include <d3d9.h>

#define RD_ADAPTERS 4
#define RD_DEVTYPES 5                     /* slots; HAL (1) and REF (2) are tried, each stored at the next free one */
#define RD_MODES 150                      /* slots; at most 149 sizes are collected */
#define RD_RATES 20

typedef struct rd_mode {                  /* 144 bytes: one backbuffer size in one adapter format */
    uint32_t w, h;                        /* +0x00 */
    uint8_t listed22;                     /* +0x08 the size is listed in X8R8G8B8 */
    uint8_t d24s8;                        /* +0x09 a D24S8 depth buffer works with the adapter format */
    uint8_t tex_x8r8g8b8;                 /* +0x0A texture formats the device takes (CheckDeviceFormat, D3DRTYPE_TEXTURE) */
    uint8_t tex_a8r8g8b8;                 /* +0x0B (retail's flag is never cleared: stale while unsupported) */
    uint8_t tex_dxt1, tex_dxt3, tex_v8u8; /* +0x0C */
    uint8_t pad_0f;
    uint32_t behavior;                    /* +0x10 CreateDevice flags: 0x50 HW + pure, 0x80 mixed, 0x20 software */
    uint32_t depth;                       /* +0x14 the depth format 0x4efb50 picked (0: none) */
    uint8_t msaa_full[17];                /* +0x18 by D3DMULTISAMPLE_TYPE 1..16: the quality levels (low byte), fullscreen */
    uint8_t msaa_win[17];                 /* +0x29 … windowed */
    uint8_t pad_3a[2];
    uint32_t nrates;                      /* +0x3C */
    uint32_t rates[RD_RATES];             /* +0x40 ascending */
} rd_mode;

typedef struct rd_devtype {               /* 21,928 bytes */
    uint32_t type;                        /* +0x0000 D3DDEVTYPE */
    D3DCAPS9 caps;                        /* +0x0004 (GetDeviceCaps' result is not checked) */
    const char *name;                     /* +0x0134 "HAL" / "REF" (.rdata 0x53a8a8 / 0x53a8a4) */
    uint8_t vs11;                         /* +0x0138 VertexShaderVersion ≥ 1.1 */
    uint8_t hwtnl;                        /* +0x0139 D3DDEVCAPS_HWTRANSFORMANDLIGHT */
    uint8_t pad_13a[2];
    uint32_t nmodes;                      /* +0x013C */
    rd_mode mode[RD_MODES];               /* +0x0140 */
    uint32_t mode640;                     /* +0x55A0 the 640 × 480 mode's index (0 without one) */
    uint32_t windowed;                    /* +0x55A4 never set by the enumeration: the windowed flags never win */
} rd_devtype;

typedef struct rd_adapter {               /* 110,764 bytes */
    D3DADAPTER_IDENTIFIER9 id;            /* +0x00000 */
    D3DDISPLAYMODE desktop;               /* +0x0044C GetAdapterDisplayMode */
    uint32_t ndev;                        /* +0x0045C */
    rd_devtype dev[RD_DEVTYPES];          /* +0x00460 */
    uint32_t cur_dev;                     /* +0x1B0A8 */
} rd_adapter;

typedef struct rd_enum {                  /* 443,188 bytes (ctor 0x4efa50: zeroed, min_depth 16, unk 1) */
    rd_adapter adapter[RD_ADAPTERS];      /* +0x00000 */
    uint32_t nadapters;                   /* +0x6C2B0 */
    uint32_t cur_adapter;                 /* +0x6C2B4 the first with a windowed-capable device (never: see windowed) */
    uint32_t min_depth;                   /* +0x6C2B8 16 */
    uint32_t min_stencil;                 /* +0x6C2BC 0 */
    uint32_t unk_6c2c0;                   /* +0x6C2C0 1 */
    uint32_t sel_adapter, sel_dev;        /* +0x6C2C4 copies after the enumeration (0x4f0ed0) */
    uint32_t sel_mode;                    /* +0x6C2CC the device's 640 × 480 mode */
    char desc[100];                       /* +0x6C2D0 the adapter's description */
} rd_enum;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rd_mode) == 144 && __builtin_offsetof(rd_mode, msaa_win) == 0x29 && __builtin_offsetof(rd_mode, rates) == 0x40, "rd_mode");
_Static_assert(sizeof(rd_devtype) == 21928 && __builtin_offsetof(rd_devtype, name) == 0x134 && __builtin_offsetof(rd_devtype, mode) == 0x140, "rd_devtype");
_Static_assert(__builtin_offsetof(rd_devtype, mode640) == 0x55a0, "rd_devtype");
_Static_assert(sizeof(rd_adapter) == 110764 && __builtin_offsetof(rd_adapter, ndev) == 0x45c && __builtin_offsetof(rd_adapter, cur_dev) == 0x1b0a8, "rd_adapter");
_Static_assert(sizeof(rd_enum) == 443188 && __builtin_offsetof(rd_enum, nadapters) == 0x6c2b0 && __builtin_offsetof(rd_enum, desc) == 0x6c2d0, "rd_enum");
#endif

extern const char *const *g_rd_devtype_names;   /* "HAL", "REF" (retail .rdata 0x53a8a8 / 0x53a8a4; rhost points it at
                                                 * retail's strings, so the stored pointers compare too) */

void rd_enum_init(rd_enum *e);                                               /* FUN_004efa50 (thiscall) */
uint32_t rd_enum_clamp(rd_enum *e, uint32_t *adapter, uint32_t *dev, uint32_t *mode);   /* FUN_004efa80 (thiscall) */
HRESULT rd_enum_build(rd_enum *e, IDirect3D9 *d3d);                         /* FUN_004f0ed0 (thiscall) */
HRESULT rd_enum_devices(rd_enum *e, IDirect3D9 *d3d);                       /* FUN_004f0500 (thiscall) */
int rd_enum_depth(rd_enum *e, IDirect3D9 *d3d, UINT adapter, D3DDEVTYPE type, D3DFORMAT fmt, uint32_t *out);   /* FUN_004efb50 */
int rd_mode_cmp(const void *a, const void *b);                              /* FUN_004efad0 (the collected sizes' qsort order) */
#ifdef DE_GAME_YSF
int depth_ok(IDirect3D9 *d3d, UINT adapter, D3DDEVTYPE type, D3DFORMAT fmt, D3DFORMAT depth);   /* YSF_00528eb0 */
#endif
