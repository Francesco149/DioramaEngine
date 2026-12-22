/* rdevice.c — the renderer's device globals and the device init (`lowlv\d3d\d3d_core.cpp`). See rdevice.h, d3denum.h. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "rdevice.h"
#include "crtm.h"
#include "d3denum.h"
#include "rstate.h"
#include "rshader.h"
#include "rterror.h"

static rdevice s_rd;
rdevice *g_rd = &s_rd;
static float s_fogvs[2];
float *g_rd_fogvs = s_fogvs;
rd_os g_rd_os = { Direct3DCreate9, RegOpenKeyExA, RegQueryValueExA, RegCloseKey };

/* FUN_004d2c90: zero; gamma 1, no device, 640 × 480, TextureFilter 2, Anisotropy 1, SortAlphaTexture, Mipmap */
void rd_cfg_defaults(rcfg *c)
{
    memset(c, 0, sizeof *c);
    c->gamma = 1.0f;
    c->device = -1;
    c->bb_width = 640;
    c->bb_height = 480;
    c->bb_format32 = 0;
    c->tex_filter = 2;
    c->anisotropy = 1;
    c->sort_alpha_tex = 1;
    c->mipmap = 1;
}

/* FUN_004d6ed0 / YSF_00512fe0 (thiscall): raise the capability bytes the mode and the device grant (none is cleared). The multisample
 * table: the windowed one where the device is windowed-capable (never: d3denum.h). max_aniso 1, or the device's when ≥ 2
 * with anisotropic minification. */
void rd_cfg_caps(rcfg *c, const D3DCAPS9 *caps, const rd_devtype *d, const rd_mode *m)
{
    if (m->listed22) c->listed22 = 1;
    const uint8_t *tab = d->windowed ? m->msaa_win : m->msaa_full;
    for (int k = 1; k <= 16; k++)
        if (tab[k]) { c->msaa_ok = 1; break; }
    if (m->tex_a8r8g8b8) c->tex_a8r8g8b8 = 1;
    if (m->tex_x8r8g8b8) c->tex_x8r8g8b8 = 1;
    if (m->tex_dxt1) c->tex_dxt1 = 1;
    if (m->tex_dxt3) c->tex_dxt3 = 1;
    if (m->tex_v8u8) c->tex_v8u8 = 1;
    if (caps->MaxTextureBlendStages >= 2 && (caps->TextureOpCaps & D3DTEXOPCAPS_DOTPRODUCT3)) c->dp3 = 1;
    if (caps->TextureFilterCaps & D3DPTFILTERCAPS_MIPFLINEAR) c->mip_linear = 1;
    c->max_aniso = 1;
    if (caps->MaxAnisotropy >= 2 && (caps->TextureFilterCaps & D3DPTFILTERCAPS_MINFANISOTROPIC)) c->max_aniso = caps->MaxAnisotropy;
    if (caps->PrimitiveMiscCaps & D3DPMISCCAPS_BLENDOP) c->blendop = 1;
    if ((caps->TextureOpCaps & D3DTEXOPCAPS_BUMPENVMAP) && c->tex_v8u8) c->bumpenv = 1;
    if (caps->Caps2 & D3DCAPS2_FULLSCREENGAMMA) c->fullscreen_gamma = 1;
}

/* FUN_004d7df0 / YSF_00512e80 (thiscall): the config back to its defaults (the window kept) on the enumeration's selection: its
 * adapter and device (written back as current), that device's mode640 = the selected mode, the adapter's
 * DeviceIdentifier, the mode's size, refresh 0; the capability bytes; then 32-bit backbuffer where listed in X8R8G8B8,
 * TextureFilter 2 with linear mip filtering else 1, Anisotropy ≤ 4, CompressedTexture with DXT1 and DXT3, no
 * multisampling, WaitVSync, GammaEnable where fullscreen gamma works (and not windowed-capable), the four vertex
 * shader options = VS 1.1. Returns the latter. */
uint8_t rd_cfg_reset(rcfg *c, rd_enum *e)
{
    const HWND w = c->hwnd;
    rd_cfg_defaults(c);
    c->hwnd = w;
    const uint32_t ai = e->sel_adapter;
    c->adapter = (int32_t)ai;
    c->device = (int32_t)e->sel_dev;
    const uint32_t mi = e->sel_mode;
    e->cur_adapter = ai;
    rd_adapter *a = &e->adapter[ai];
    a->cur_dev = (uint32_t)c->device;
    rd_devtype *d = &a->dev[c->device];
    d->mode640 = mi;
    memcpy(&c->device_id, &a->id.DeviceIdentifier, sizeof c->device_id);
    const rd_mode *m = &d->mode[mi];
    c->bb_width = (int32_t)m->w;
    c->bb_height = (int32_t)m->h;
    c->refresh_rate = 0;
    rd_cfg_caps(c, &d->caps, d, m);
    if (c->listed22) c->bb_format32 = 1;
    c->tex_filter = (c->mip_linear != 0) + 1u;
    c->anisotropy = c->max_aniso > 4 ? 4 : c->max_aniso;
    if (c->tex_dxt1 && c->tex_dxt3) c->compressed_tex = 1;
    c->msaa_type = 0;
    c->msaa_quality = 0;
    c->wait_vsync = 1;
    if (!d->windowed && c->fullscreen_gamma) c->gamma_enable = 1;
    const uint8_t vs = d->caps.VertexShaderVersion >= 0xFFFE0101u;
    c->wind_vs = vs;
    c->water_vs = vs;
    c->cloud_vs = vs;
    c->pointlight_vs = vs;
    return vs;
}

/* FUN_004d8100 / YSF_005138c0 (quirk #4): enumerate; with a configured Device (≠ −1) clamp Adapter / Device, keep the configuration
 * when its DeviceIdentifier is unset or the adapter's, and the device lists BackBufferWidth × Height (windowed: or any
 * mode at least that large, keeping the configured size) — a RefreshRate the mode does not list becomes 0; anything else
 * resets the configuration to the enumeration's defaults (0x4d7df0) and takes the mode of the (new) size. Then the
 * present parameters: discard swap, auto depth (D16), BackBufferCount TripleBuffer + 1, the capability bytes. Windowed:
 * the desktop's format (32-bit backbuffer when X8R8G8B8), the configured size, no refresh. Fullscreen: X8R8G8B8 or R5G6B5,
 * the mode's depth format, the configured refresh if the mode lists it (or it has none listed: 0). D24S8 with a 32-bit
 * backbuffer where the mode allows it. MultiSampleType 1..16 kept, its quality below the mode's levels. nv_old: NVIDIA
 * driver 6.13.10.x below build 2832. Anisotropy 0 → 1. */
void rd_validate(rd_enum *e)
{
    rcfg *c = &g_rd->cfg;
    D3DPRESENT_PARAMETERS *pp = &g_rd->pp;
    rd_enum_build(e, g_rd->d3d);
    const rd_mode *m = NULL;
    uint8_t keep_size = 0;                                              /* var_1D */
    rd_adapter *a = NULL;
    rd_devtype *d = NULL;
    int reset = 1;
    if (c->device != -1) {
        uint32_t mi = 0;                                                /* var_18 */
        rd_enum_clamp(e, (uint32_t *)&c->adapter, (uint32_t *)&c->device, &mi);
        a = &e->adapter[c->adapter];
        d = &a->dev[c->device];
        static const GUID zero;
        if (!memcmp(&c->device_id, &zero, sizeof zero) || !memcmp(&c->device_id, &a->id.DeviceIdentifier, sizeof zero)) {
            uint32_t i = 0;
            while (i < d->nmodes && !(d->mode[i].w == (uint32_t)c->bb_width && d->mode[i].h == (uint32_t)c->bb_height)) i++;
            if (i == d->nmodes && c->windowed == 1) {
                i = 0;
                while (i < d->nmodes && !(d->mode[i].w >= (uint32_t)c->bb_width && d->mode[i].h >= (uint32_t)c->bb_height)) i++;
                if (i != d->nmodes) keep_size = 1;
            }
            if (i != d->nmodes) {
                m = &d->mode[i];
                uint32_t k = 0;
                while (k < m->nrates && m->rates[k] != (uint32_t)c->refresh_rate) k++;
                if (k == m->nrates) c->refresh_rate = 0;
                reset = 0;
            }
        }
    }
    if (reset) {
        rd_cfg_reset(c, e);
        a = &e->adapter[c->adapter];
        d = &a->dev[c->device];
        for (uint32_t i = 0; i < d->nmodes; i++) {   /* retail keeps the last mode tried when none matches */
            m = &d->mode[i];
            if (m->w == (uint32_t)c->bb_width && m->h == (uint32_t)c->bb_height) break;
        }
    }
    c->behavior = m->behavior;
    memset(pp, 0, sizeof *pp);
    pp->hDeviceWindow = c->hwnd;
    pp->BackBufferWidth = m->w;
    pp->BackBufferHeight = m->h;
    if (keep_size) {
        pp->BackBufferWidth = (UINT)c->bb_width;
        pp->BackBufferHeight = (UINT)c->bb_height;
    }
    pp->Windowed = c->windowed;
    pp->BackBufferCount = (c->triple_buffer != 0) + 1u;
    pp->EnableAutoDepthStencil = 1;
    pp->AutoDepthStencilFormat = D3DFMT_D16;
    pp->SwapEffect = D3DSWAPEFFECT_DISCARD;
    rd_cfg_caps(c, &d->caps, d, m);
    if (c->windowed) {
        D3DDISPLAYMODE dm;
        IDirect3D9_GetAdapterDisplayMode(g_rd->d3d, 0, &dm);
        pp->BackBufferWidth = (UINT)c->bb_width;
        pp->BackBufferFormat = dm.Format;
        pp->BackBufferHeight = (UINT)c->bb_height;
        pp->AutoDepthStencilFormat = D3DFMT_D16;
        c->bb_format32 = dm.Format == D3DFMT_X8R8G8B8;
        if (c->bb_format32 && m->d24s8) pp->AutoDepthStencilFormat = D3DFMT_D24S8;
        pp->FullScreen_RefreshRateInHz = 0;
        pp->PresentationInterval = c->wait_vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
    } else {
        uint32_t r = (uint32_t)c->refresh_rate;
        pp->PresentationInterval = c->wait_vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
        pp->FullScreen_RefreshRateInHz = r;
        pp->BackBufferFormat = c->bb_format32 ? D3DFMT_X8R8G8B8 : D3DFMT_R5G6B5;
        pp->AutoDepthStencilFormat = (D3DFORMAT)m->depth;
        if (c->bb_format32 && m->d24s8) pp->AutoDepthStencilFormat = D3DFMT_D24S8;
        pp->FullScreen_RefreshRateInHz = 0;
        if (m->nrates) {
            uint32_t k = 0;
            while (k < m->nrates && r != m->rates[k]) k++;
            if (k == m->nrates) {
                r = 0;
                c->refresh_rate = 0;
            }
            pp->FullScreen_RefreshRateInHz = r;
        }
    }
    const uint8_t *tab = d->windowed ? m->msaa_win : m->msaa_full;
    if (c->msaa_type - 1u <= 15u) {
        pp->MultiSampleType = (D3DMULTISAMPLE_TYPE)c->msaa_type;
        if (c->msaa_quality < tab[c->msaa_type]) pp->MultiSampleQuality = c->msaa_quality;
    }
    c->nv_old = 0;
    const D3DADAPTER_IDENTIFIER9 *id = &a->id;
    if (id->VendorId == 0x10DE && HIWORD(id->DriverVersion.HighPart) == 6 && LOWORD(id->DriverVersion.HighPart) == 13
        && HIWORD(id->DriverVersion.LowPart) == 10 && LOWORD(id->DriverVersion.LowPart) < 0xB10)
        c->nv_old = 1;
    if (c->anisotropy == 0) c->anisotropy = 1;
}

/* FUN_004d8710 / YSF_00513460: take the configuration; SimpleWindowed skips the validation: 640 × 480 in the desktop's format, D16,
 * no refresh, the configured windowed / triple-buffer / vsync choices */
void rd_params(const rcfg *src, rd_enum *e)
{
    memcpy(&g_rd->cfg, src, sizeof g_rd->cfg);
    rcfg *c = &g_rd->cfg;
    if (!c->simple_windowed) {
        rd_validate(e);
        return;
    }
    D3DPRESENT_PARAMETERS *pp = &g_rd->pp;
    memset(pp, 0, sizeof *pp);
    pp->hDeviceWindow = c->hwnd;
    pp->EnableAutoDepthStencil = 1;
    pp->SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp->BackBufferWidth = 640;
    pp->BackBufferHeight = 480;
    pp->BackBufferCount = (c->triple_buffer != 0) + 1u;
    pp->Windowed = c->windowed;
    D3DDISPLAYMODE dm;
    IDirect3D9_GetAdapterDisplayMode(g_rd->d3d, 0, &dm);
    pp->BackBufferFormat = dm.Format;
    pp->AutoDepthStencilFormat = D3DFMT_D16;
    pp->FullScreen_RefreshRateInHz = 0;
    pp->PresentationInterval = c->wait_vsync ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
}

/* FUN_004d78d0 / YSF_00513d20: "WxHxFORMAT(DEPTH)(a-b multisample) flags DX9.0" for the device-failure message */
void rd_describe(char *buf)
{
    const D3DPRESENT_PARAMETERS *pp = &g_rd->pp;
    const char *f = "other", *z = "";
    switch ((uint32_t)pp->BackBufferFormat) {
    case 20: f = "24(888)"; break;
    case 21: f = "32(8888)"; break;
    case 22: f = "32(X888)"; break;
    case 23: f = "16(565)"; break;
    case 24: f = "16(555)"; break;
    }
    switch ((uint32_t)pp->AutoDepthStencilFormat) {
    case 71: z = "(D32)"; break;
    case 73: z = "(D15S1)"; break;
    case 75: z = "(D24S8)"; break;
    case 77: z = "(D24X8)"; break;
    case 79: z = "(D24X4S4)"; break;
    case 80: z = "(D16)"; break;
    }
    sprintf(buf, "%ux%ux%s%s", pp->BackBufferWidth, pp->BackBufferHeight, f, z);
    if (pp->MultiSampleType) {
        char t[32];
        sprintf(t, "(%d-%d multisample)", (int)pp->MultiSampleType, (int)pp->MultiSampleQuality);
        strcat(buf, t);
    }
    const uint32_t b = g_rd->cfg.behavior;
    if (b & 4) strcat(buf, " MultiThreaded");
    if (b & 2) strcat(buf, " Fpu_Preserve");
    if (b & 0x40) strcat(buf, " HWVP");
    if (b & 0x80) strcat(buf, " MixedVP");
    if (b & 0x20) strcat(buf, " SWVP");
    if (b & 0x10) strcat(buf, "(pure)");
    strcat(buf, " DX9.0");
}

/* FUN_004d7c40 / YSF_005141e0: with GammaEnable and a device, the gamma ramp (equal channels): `on` — x^(1 / gamma), gamma clamped to
 * [0.25, 5] (unordered: 0.25), x = i × (1/255 as a double) through a float; else linear i × 65535 × (1/255); × 65535
 * truncated; calibrated where the device can. */
void rd_gamma(uint8_t on)
{
    if (!g_rd->cfg.gamma_enable) return;
    IDirect3DDevice9 *dev = g_rd->dev;
    if (!dev) return;
    static const double inv255 = 0.003921568859368563;                  /* dbl_52FF58 */
    D3DGAMMARAMP ramp;
    if (on) {
        float g = g_rd->cfg.gamma;
        if (!(g >= 0.25f)) g = 0.25f;                                    /* flt_52D66C; unordered too */
        else if (5.0f < g) g = 5.0f;                                     /* flt_5312DC */
        const float e = (float)(1.0 / (long double)g);
        for (int i = 0; i < 256; i++) {
            const float x = (float)((long double)i * inv255);
            const float p = (float)crt_ci_pow(x, e);                         /* __CIpow 0x4fa9e0 */
            const WORD v = (WORD)(int32_t)((long double)p * 65535.0);
            ramp.red[i] = ramp.green[i] = ramp.blue[i] = v;
        }
    } else {
        for (int i = 0; i < 256; i++) {
            const WORD v = (WORD)(int32_t)((long double)i * 65535.0 * inv255);
            ramp.red[i] = ramp.green[i] = ramp.blue[i] = v;
        }
    }
    IDirect3DDevice9_SetGammaRamp(dev, 0, (g_rd->caps.Caps2 & D3DCAPS2_CANCALIBRATEGAMMA) ? D3DSGR_CALIBRATE : D3DSGR_NO_CALIBRATION, &ramp);
}

/* FUN_004ef610 / 004ef410 / 004ef330: the registry key object (read access; a DWORD value) */
static HRESULT reg_open(HKEY *k, HKEY root, const char *sub)
{
    if (*k) { g_rd_os.RegCloseKey(*k); *k = NULL; }
    return g_rd_os.RegOpenKeyExA(root, sub, 0, KEY_READ, k) ? (HRESULT)0x80004005 : 0;
}
#ifndef DE_GAME_YSF   /* Felghana: YSF_00528390 (EDX v, the key object on the stack, the name inside) */
static
#endif
HRESULT reg_dword(HKEY k, const char *name, DWORD *v)
{
    if (!k) return 0;
    DWORD n = 4, type = REG_DWORD;
    return g_rd_os.RegQueryValueExA(k, name, NULL, &type, (BYTE *)v, &n) ? (HRESULT)0x80004005 : 0;
}
static void reg_close(HKEY *k)
{
    if (!*k) return;
    g_rd_os.RegCloseKey(*k);
    *k = NULL;
}

/* FUN_004d8800 / YSF_00513540 (Subsys D3D::Initialize): IDirect3D9 (once; none: 0x80FF0011), the configuration + present parameters
 * on a fresh enumeration (0x4d8710); CreateDevice on the configured adapter and device type with the mode's vertex
 * processing — software where the enumeration's current device lacks HW T&L or VS 1.1, or ForceSoftwareVP; +
 * multithreaded with the registry's Direct3D LoadDebugRuntime or ForceMultiThreaded (a failure throws, line 697, with
 * rd_describe). Then the caps, software vertex processing (requested, or VS below 1.1), pixel shaders (PS ≥ 1.0), 32-bit
 * textures; fog 5..300 and the shaders' fog factors; the state shadow invalidated, the default render mode, the vertex
 * shaders; the gamma ramp. */
HRESULT rd_init(const rcfg *src)
{
    rd_enum e;                                    /* 443 KB on the stack, as retail (its out-pointers go to Direct3D) */
    if (!g_rd->d3d) {
        g_rd->d3d = g_rd_os.Direct3DCreate9(D3D_SDK_VERSION);
        if (!g_rd->d3d) return (HRESULT)0x80FF0011u;
    }
    rd_enum_init(&e);
    rd_params(src, &e);
    uint32_t b = g_rd->cfg.behavior;
    const rd_adapter *ca = &e.adapter[e.cur_adapter];
    const rd_devtype *cd = &ca->dev[ca->cur_dev];
    if (!cd->hwtnl || !cd->vs11) b = (b & 0xFFFFFF2Fu) | 0x20;
    if (g_rd->cfg.force_swvp) b = (b & 0xFFFFFF2Fu) | 0x20;
    HKEY k = NULL;
    if (reg_open(&k, HKEY_LOCAL_MACHINE, "Software\\Microsoft\\Direct3D\\") >= 0) {
        DWORD v = 0;
        if (reg_dword(k, "LoadDebugRuntime", &v) >= 0 && v) b |= 4;
    }
    reg_close(&k);
    if (g_rd->cfg.force_mt) b |= 4;
    g_rd->cfg.behavior = b;
    g_rd->swvp_req = (b & 0xA0) != 0;
    char desc[104];
    rd_describe(desc);
    const HRESULT hr = IDirect3D9_CreateDevice(g_rd->d3d, (UINT)g_rd->cfg.adapter, (D3DDEVTYPE)(g_rd->cfg.device + 1), g_rd->cfg.hwnd,
                                               g_rd->cfg.behavior, &g_rd->pp, &g_rd->dev);
    if (hr < 0) {
        char m[304], msg[300];
        snprintf(m, sizeof m, "Failed to create D3D device.\r\nYour hardware may not\r\nmeet the requirements.\r\n%s", desc);
        rt_format(msg, sizeof msg, hr, m, 0);                          /* 0x4c3f70 */
        rt_throw(697, ".\\lowlv\\d3d\\d3d_core.cpp", msg);
    }
    IDirect3DDevice9_GetDeviceCaps(g_rd->dev, &g_rd->caps);
    g_rd->swvp = 0;
    if (g_rd->swvp_req || g_rd->caps.VertexShaderVersion < 0xFFFE0101u) g_rd->swvp = 1;
    g_rd->has_ps = 0;
    if (g_rd->caps.PixelShaderVersion >= 0xFFFF0100u) g_rd->has_ps = 1;
    if (g_rd->cfg.bb_format32) {
        if (g_rd->cfg.tex_x8r8g8b8) g_rd->tex32x = 1;
        if (g_rd->cfg.tex_a8r8g8b8) g_rd->tex32 = 1;
    }
    g_rd->fog_start = 5.0f;                                             /* flt_5312DC */
    RD_FOG_END = 300.0f;                                             /* flt_52E7DC */
    rs_invalidate();
    g_rs->mode = 0xFFFFFFFFu;
    rs_defaults();
    g_rs->mode = 0xFFFFFFFFu;
    rs_load_shaders();
    const long double end = RD_FOG_END;
    const float range = (float)(end - g_rd->fog_start);                 /* fstp dword; fld */
    g_rd_fogvs[0] = (float)(-1.0 / (long double)range);                 /* dbl_52FF68 fdivr */
    g_rd_fogvs[1] = (float)(end / (long double)range);
    rd_gamma(1);
    return 0;
}

/* FUN_004d6fe0 */
uint8_t rd_no_video(void) { return g_rd->cfg.disable_movies; }
