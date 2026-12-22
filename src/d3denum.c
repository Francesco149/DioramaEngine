/* d3denum.c — the Direct3D enumeration. See d3denum.h. Every IDirect3D9 call's result is checked only where retail checks it. */
#include <string.h>
#include "d3denum.h"
#ifdef DE_GAME_YSF
#include "ysf/u32sort.h"
#endif
#include "crt.h"
#include "ini.h"

static const char *const s_devtype_names[2] = { "HAL", "REF" };
const char *const *g_rd_devtype_names = s_devtype_names;
static const D3DDEVTYPE devtypes[2] = { D3DDEVTYPE_HAL, D3DDEVTYPE_REF };
static const D3DFORMAT adapter_fmts[2] = { D3DFMT_X8R8G8B8, D3DFMT_R5G6B5 };   /* .data 0x56abf8 */

/* FUN_004efa50 */
void rd_enum_init(rd_enum *e)
{
    memset(e, 0, sizeof *e);
    e->min_depth = 16;
    e->unk_6c2c0 = 1;
}

/* FUN_004efa80: each index below its level's count (else the last); returns the mode count (− 1 when clamped) */
uint32_t rd_enum_clamp(rd_enum *e, uint32_t *adapter, uint32_t *dev, uint32_t *mode)
{
    if (*adapter >= e->nadapters) *adapter = e->nadapters - 1;
    const rd_adapter *a = &e->adapter[*adapter];
    if (*dev >= a->ndev) *dev = a->ndev - 1;
    uint32_t n = a->dev[*dev].nmodes;
    if (*mode >= n) *mode = --n;
    return n;
}

/* FUN_004efb10 / YSF_00528eb0 (usercall: ebx the depth format, edi the adapter format, esi the IDirect3D9): usable as a depth buffer
 * and with that backbuffer format */
#ifndef DE_GAME_YSF
static
#endif
int depth_ok(IDirect3D9 *d3d, UINT adapter, D3DDEVTYPE type, D3DFORMAT fmt, D3DFORMAT depth)
{
    if (IDirect3D9_CheckDeviceFormat(d3d, adapter, type, fmt, D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, depth) < 0) return 0;
    return IDirect3D9_CheckDepthStencilMatch(d3d, adapter, type, fmt, fmt, depth) >= 0;
}

/* FUN_004efb50 / YSF_00528f00 (thiscall): the first depth format meeting min_depth / min_stencil: D16, D15S1, D24X8, D24S8, D24X4S4,
 * D32 (the first two inline); 1 with *out set, else 0 (*out untouched) */
int rd_enum_depth(rd_enum *e, IDirect3D9 *d3d, UINT adapter, D3DDEVTYPE type, D3DFORMAT fmt, uint32_t *out)
{
    if (e->min_depth <= 16 && e->min_stencil == 0 && depth_ok(d3d, adapter, type, fmt, D3DFMT_D16)) { *out = D3DFMT_D16; return 1; }
    if (e->min_depth <= 15 && e->min_stencil <= 1 && depth_ok(d3d, adapter, type, fmt, D3DFMT_D15S1)) { *out = D3DFMT_D15S1; return 1; }
    if (e->min_depth <= 24) {
        if (e->min_stencil == 0 && depth_ok(d3d, adapter, type, fmt, D3DFMT_D24X8)) { *out = D3DFMT_D24X8; return 1; }
        if (e->min_depth <= 24) {
            if (e->min_stencil <= 8 && depth_ok(d3d, adapter, type, fmt, D3DFMT_D24S8)) { *out = D3DFMT_D24S8; return 1; }
            if (e->min_depth <= 24 && e->min_stencil <= 4 && depth_ok(d3d, adapter, type, fmt, D3DFMT_D24X4S4)) { *out = D3DFMT_D24X4S4; return 1; }
        }
    }
    if (e->min_depth <= 32 && e->min_stencil == 0 && depth_ok(d3d, adapter, type, fmt, D3DFMT_D32)) { *out = D3DFMT_D32; return 1; }
    return 0;
}

/* FUN_004efad0 / YSF_005284a0: adapter format descending (signed), then width, then height ascending */
int rd_mode_cmp(const void *pa, const void *pb)
{
    const uint32_t *a = pa, *b = pb;
    if ((int32_t)a[3] > (int32_t)b[3]) return -1;
    if ((int32_t)a[3] < (int32_t)b[3]) return 1;
    if (a[0] < b[0]) return -1;
    if (a[0] > b[0]) return 1;
    if (b[1] > a[1]) return -1;
    return b[1] < a[1];
}

typedef struct rd_size {                  /* 108 bytes: a size collected from the adapter's mode lists (the stack table) */
    uint32_t w, h;                        /* +0x00 */
    uint32_t zero;                        /* +0x08 */
    uint32_t fmt;                         /* +0x0C the first listing's format */
    uint8_t listed22, pad_11[3];          /* +0x10 */
    uint32_t unk_14;
    uint32_t nrates;                      /* +0x18 */
    uint32_t rates[RD_RATES];             /* +0x1C */
} rd_size;
_Static_assert(sizeof(rd_size) == 108, "rd_size");

/* FUN_004f0500 / YSF_005284e0 (thiscall; IDA's stack tracking is off by 8 inside its device-type loop — read from the raw
 * displacements). Per adapter (at most 4; stored at the next free slot): its identifier and desktop mode; the sizes of
 * every mode it lists in X8R8G8B8 and R5G6B5 (at most 149, deduplicated by size: the first listing's format, refresh
 * rates added while fewer than 19), sorted (0x4efad0). Then HAL and REF (stored at the next free device slot; caps
 * unchecked): per adapter format the vertex processing (HW T&L: pure 0x50, else mixed 0x80; else software 0x20), the
 * depth format (0x4efb50), D24S8, multisampling 1..16 fullscreen and windowed (the quality count's low byte where
 * supported), the texture formats X8R8G8B8, A8R8G8B8, DXT1, DXT3, V8U8; every size in a format becomes a mode with
 * those (refresh rates sorted ascending). The 640 × 480 mode's index; VS 1.1; HW T&L. A device with modes counts, an
 * adapter with devices counts. Finally the first adapter / device with `windowed` set — never set, so retail ends with
 * 0x82000004 (its caller ignores the result) or 0x82000003 without adapters. */
HRESULT rd_enum_devices(rd_enum *e, IDirect3D9 *d3d)
{
    rd_size sizes[RD_MODES];              /* 16,200 bytes on the stack, as retail */
    uint32_t hal_seen = 0, hal_modes = 0; /* var_3FFC: a HAL device was tried; var_4004: one got modes */
    uint32_t tex21[2] = { 0, 0 };         /* var_3FA4 [fmt]: retail never clears it (stale stack until a check succeeds) */
    uint32_t nadapt = IDirect3D9_GetAdapterCount(d3d);
    if (nadapt > RD_ADAPTERS) nadapt = RD_ADAPTERS;
    for (uint32_t ai = 0; ai < nadapt; ai++) {
        rd_adapter *a = &e->adapter[e->nadapters];
        IDirect3D9_GetAdapterIdentifier(d3d, ai, 0, &a->id);
        IDirect3D9_GetAdapterDisplayMode(d3d, ai, &a->desktop);
        a->ndev = 0;
        a->cur_dev = 0;
        memset(sizes, 0, sizeof sizes);
        uint32_t n = 0;
        for (int f = 0; f < 2; f++) {
            const UINT count = IDirect3D9_GetAdapterModeCount(d3d, ai, adapter_fmts[f]);
            for (UINT m = 0; m < count; m++) {
                D3DDISPLAYMODE dm;
                IDirect3D9_EnumAdapterModes(d3d, ai, adapter_fmts[f], m, &dm);
                uint32_t i = 0;
                for (; i < n; i++)
                    if (sizes[i].w == dm.Width && sizes[i].h == dm.Height) break;
                if (i != n) {
                    if (dm.Format == D3DFMT_X8R8G8B8) sizes[i].listed22 = 1;
                    if (dm.RefreshRate && sizes[i].nrates < 19) {
                        uint32_t k = 0;
                        while (k < sizes[i].nrates && sizes[i].rates[k] != dm.RefreshRate) k++;
                        if (k == sizes[i].nrates) sizes[i].rates[sizes[i].nrates++] = dm.RefreshRate;
                    }
                } else if (n < 0x95) {
                    rd_size *s = &sizes[n];
                    s->w = dm.Width;
                    s->fmt = dm.Format;
                    s->h = dm.Height;
                    s->zero = 0;
                    s->rates[s->nrates++] = dm.RefreshRate;
                    if (s->fmt == D3DFMT_X8R8G8B8) s->listed22 = 1;
                    n++;
                }
            }
        }
        crt_qsort(sizes, n, sizeof *sizes, rd_mode_cmp);
        for (int t = 0; t < 2; t++) {
            rd_devtype *d = &a->dev[a->ndev];
            d->type = devtypes[t];
            IDirect3D9_GetDeviceCaps(d3d, ai, (D3DDEVTYPE)d->type, &d->caps);
            d->name = g_rd_devtype_names[t];
            d->nmodes = 0;
            d->mode640 = 0;
            d->vs11 = 0;
            d->windowed = 0;
            d->hwtnl = 0;
            uint8_t full[2][17], win[2][17];
            uint32_t ok[2], beh[2], depth[2], d24s8[2], dxt1[2], dxt3[2], tex22[2], v8u8[2];
            for (int f = 0; f < 2; f++) {
                memset(full[f], 0, 17);
                memset(win[f], 0, 17);
                ok[f] = beh[f] = depth[f] = d24s8[f] = tex22[f] = dxt1[f] = dxt3[f] = v8u8[f] = 0;
                if (d->type == D3DDEVTYPE_HAL) hal_seen = 1;
                if (d->caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) {
                    if (d->caps.DevCaps & D3DDEVCAPS_PUREDEVICE) { beh[f] = 0x50; ok[f] = 1; }
                    if (!ok[f]) { beh[f] = 0x80; ok[f] = 1; }
                }
                if (!ok[f]) { ok[f] = 1; beh[f] = 0x20; }
                rd_enum_depth(e, d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], &depth[f]);
                if (IDirect3D9_CheckDeviceFormat(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], D3DUSAGE_DEPTHSTENCIL, D3DRTYPE_SURFACE, D3DFMT_D24S8) >= 0
                    && IDirect3D9_CheckDepthStencilMatch(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], adapter_fmts[f], D3DFMT_D24S8) >= 0)
                    d24s8[f] = 1;
                for (uint32_t k = 1; k <= 16; k++) {
                    DWORD q;
                    if (IDirect3D9_CheckDeviceMultiSampleType(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], FALSE, (D3DMULTISAMPLE_TYPE)k, &q) >= 0)
                        full[f][k] = (uint8_t)q;
                    if (IDirect3D9_CheckDeviceMultiSampleType(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], TRUE, (D3DMULTISAMPLE_TYPE)k, &q) >= 0)
                        win[f][k] = (uint8_t)q;
                }
                if (IDirect3D9_CheckDeviceFormat(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], 0, D3DRTYPE_TEXTURE, D3DFMT_X8R8G8B8) >= 0) tex22[f] = 1;
                if (IDirect3D9_CheckDeviceFormat(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], 0, D3DRTYPE_TEXTURE, D3DFMT_A8R8G8B8) >= 0) tex21[f] = 1;
                if (IDirect3D9_CheckDeviceFormat(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], 0, D3DRTYPE_TEXTURE, D3DFMT_DXT1) >= 0) dxt1[f] = 1;
                if (IDirect3D9_CheckDeviceFormat(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], 0, D3DRTYPE_TEXTURE, D3DFMT_DXT3) >= 0) dxt3[f] = 1;
                if (IDirect3D9_CheckDeviceFormat(d3d, ai, (D3DDEVTYPE)d->type, adapter_fmts[f], 0, D3DRTYPE_TEXTURE, D3DFMT_V8U8) >= 0) v8u8[f] = 1;
            }
            for (uint32_t i = 0; i < n; i++)
                for (int f = 0; f < 2; f++) {
                    if (sizes[i].fmt != (uint32_t)adapter_fmts[f] || ok[f] != 1) continue;
                    rd_mode *md = &d->mode[d->nmodes];
                    md->w = sizes[i].w;
                    md->h = sizes[i].h;
                    md->listed22 = sizes[i].listed22;
                    md->d24s8 = d24s8[f] & 1;
                    md->tex_x8r8g8b8 = tex22[f] & 1;
                    md->tex_a8r8g8b8 = tex21[f] & 1;
                    md->tex_dxt1 = dxt1[f] & 1;
                    md->tex_dxt3 = dxt3[f] & 1;
                    md->tex_v8u8 = v8u8[f] & 1;
                    md->behavior = beh[f];
                    md->depth = depth[f];
                    memcpy(md->msaa_full, full[f], 17);
                    memcpy(md->msaa_win, win[f], 17);
                    md->nrates = sizes[i].nrates;
                    memcpy(md->rates, sizes[i].rates, sizeof md->rates);
                    if (md->nrates) {
                        /* retail: MSVC std::sort (0x4f0410 …) — the rates are distinct, so any ascending sort is the same */
#ifdef DE_GAME_YSF
                        dc_sort(md->rates, md->rates + md->nrates, (int32_t)md->nrates);
#else
                        for (uint32_t x = 1; x < md->nrates; x++)
                            for (uint32_t y = x; y > 0 && md->rates[y] < md->rates[y - 1]; y--) {
                                const uint32_t v = md->rates[y];
                                md->rates[y] = md->rates[y - 1];
                                md->rates[y - 1] = v;
                            }
#endif
                    }
                    d->nmodes++;
                    if (d->type == D3DDEVTYPE_HAL) hal_modes = 1;
                }
            for (uint32_t i = 0; i < d->nmodes; i++)
                if (d->mode[i].w == 640 && d->mode[i].h == 480) { d->mode640 = i; break; }
            if (d->caps.VertexShaderVersion >= 0xFFFE0101u) d->vs11 = 1;
            if (d->caps.DevCaps & D3DDEVCAPS_HWTRANSFORMANDLIGHT) d->hwtnl = 1;
            if (d->nmodes) a->ndev++;
        }
        if (a->ndev) e->nadapters++;
    }
    if (!e->nadapters) return (HRESULT)0x82000003u;
    for (uint32_t ai = 0; ai < e->nadapters; ai++) {
        rd_adapter *a = &e->adapter[ai];
        for (uint32_t di = 0; di < a->ndev; di++) {
            if (!a->dev[di].windowed) continue;
            a->cur_dev = di;
            e->cur_adapter = ai;
            e->unk_6c2c0 = 1;
            if (a->dev[di].type != D3DDEVTYPE_REF) return 0;
            if (!hal_seen) return (HRESULT)0x82000005u;
            return (HRESULT)(hal_modes ? 0x82000009u : 0x82000006u);
        }
    }
    return (HRESULT)0x82000004u;
}

/* FUN_004f0ed0 / YSF_005283e0 (thiscall): enumerate, then copy the current adapter, its current device and that device's 640 × 480 mode
 * index, and the adapter's description (99 bytes, SJIS-safe: 0x4c34c0) */
HRESULT rd_enum_build(rd_enum *e, IDirect3D9 *d3d)
{
    const HRESULT r = rd_enum_devices(e, d3d);
    e->sel_adapter = e->cur_adapter;
    const rd_adapter *a = &e->adapter[e->cur_adapter];
    e->sel_dev = a->cur_dev;
    e->sel_mode = a->dev[a->cur_dev].mode640;
    ini_strncpy_mb(e->desc, a->id.Description, 100);
    return r;
}
