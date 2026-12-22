/* rh_d3d.c — Direct3D 9 under rhost: the device's Present is the frame boundary; shots.
 *
 * Retail (FUN_004d8800): Direct3DCreate9(32) → IDirect3D9::CreateDevice (vtable slot 16) with its
 * D3DPRESENT_PARAMETERS at 0x5da4e0 → device at 0x5da320. The pump (FUN_0040ae90) ends each
 * rendered frame with EndScene (slot 42) + Present (slot 17) straight through the vtable.
 * Here: CreateDevice is wrapped; the REAL call gets a copy of the parameters with
 * PresentationInterval = IMMEDIATE (no vsync wait — rhost runs as fast as the GPU allows;
 * --realtime paces itself) while retail's own struct keeps what it asked for (fields the
 * runtime fills in are copied back). The device's Present and Reset slots are patched: Present
 * calls the frame hook first (rhost.c on_present: dumps/shots/clock/input/threads), then the
 * real Present. CreateDevice's behavior flags are logged (D3DCREATE_FPU_PRESERVE absent ⇒ the
 * runtime drops this thread's x87 to 24-bit precision, exactly as on a real launch). */
#include "rhost.h"
#include <d3d9.h>

static void (*g_on_present)(void);
static IDirect3DDevice9 *g_dev;
static uint32_t g_create_flags;
typedef HRESULT (WINAPI *cd_t)(IDirect3D9 *, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS *, IDirect3DDevice9 **);
typedef HRESULT (WINAPI *pr_t)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);
typedef HRESULT (WINAPI *rs_t)(IDirect3DDevice9 *, D3DPRESENT_PARAMETERS *);
typedef IDirect3D9 *(WINAPI *c9_t)(UINT);
typedef HRESULT (WINAPI *tc_t)(IDirect3DDevice9 *);
static tc_t r_TestCooperativeLevel;
/* a simulated device loss (trace {"frame": N, "device_lost": K}): K DEVICELOST answers, then DEVICENOTRESET until a Reset
 * succeeds — retail's pump (0x40ae90) returns early on both, then resets (0x40ae30). Real device and headless alike. */
static uint32_t g_lost_left, g_need_reset;
static cd_t r_CreateDevice; static pr_t r_Present; static rs_t r_Reset; static c9_t r_Direct3DCreate9;
static long g_presents, g_resets;

uint32_t rh_d3d_create_flags(void) { return g_create_flags; }

static void log_pp(const char *what, const D3DPRESENT_PARAMETERS *p)
{
    rh_log("d3d: %s %ux%u fmt %u x%u ms %u swap %u hwnd %p windowed %d depth %d/%u flags %lx refresh %u interval %08x\n", what,
           p->BackBufferWidth, p->BackBufferHeight, p->BackBufferFormat, p->BackBufferCount, p->MultiSampleType,
           p->SwapEffect, (void *)p->hDeviceWindow, p->Windowed, p->EnableAutoDepthStencil, p->AutoDepthStencilFormat,
           (unsigned long)p->Flags, p->FullScreen_RefreshRateInHz, p->PresentationInterval);
}
static void real_params(const D3DPRESENT_PARAMETERS *in, D3DPRESENT_PARAMETERS *out)
{
    *out = *in;
    if (O.live) return;   /* the product: exactly what retail asked for (vsync, fullscreen) */
    if (!O.realtime) out->PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
    if (!out->Windowed) {   /* rhost never takes the display; retail runs windowed from its ini */
        rh_log("d3d: retail asked for FULLSCREEN — forced windowed (fix the run's " ED_INI ")\n");
        out->Windowed = TRUE; out->FullScreen_RefreshRateInHz = 0;
    }
}
static void copy_back(D3DPRESENT_PARAMETERS *retail, const D3DPRESENT_PARAMETERS *used)
{
    UINT iv = retail->PresentationInterval; BOOL win = retail->Windowed; UINT rr = retail->FullScreen_RefreshRateInHz;
    *retail = *used;
    retail->PresentationInterval = iv; retail->Windowed = win; retail->FullScreen_RefreshRateInHz = rr;
}

static HRESULT WINAPI my_Present(IDirect3DDevice9 *d, const RECT *s, const RECT *dr, HWND w, const RGNDATA *dirty)
{
    g_presents++;
    if (g_on_present) g_on_present();
    HRESULT r = rh_draw_near() ? r_Present(d, s, dr, w, dirty) : S_OK;
    uint32_t k = O.live ? 0 : rh_trace_devlost(g_frame - 1);   /* on_present has counted frame N: g_frame is N + 1 */
    if (k) {
        g_lost_left = k; g_need_reset = 1;
        rh_log("d3d: device lost after frame %u (%u DEVICELOST answers, then DEVICENOTRESET)\n", g_frame - 1, k);
    }
    return r;
}
static HRESULT WINAPI my_TestCooperativeLevel(IDirect3DDevice9 *d)
{
    if (g_lost_left) { g_lost_left--; return D3DERR_DEVICELOST; }
    if (g_need_reset) return D3DERR_DEVICENOTRESET;
    return r_TestCooperativeLevel(d);
}
void rh_d3d_snapreg(void)
{
    rh_snap_register("d3d_lost_left", &g_lost_left, sizeof g_lost_left);
    rh_snap_register("d3d_need_reset", &g_need_reset, sizeof g_need_reset);
}
static HRESULT WINAPI my_Reset(IDirect3DDevice9 *d, D3DPRESENT_PARAMETERS *pp)
{
    rh_pt_abort("Reset");
    D3DPRESENT_PARAMETERS use;
    real_params(pp, &use);
    log_pp("Reset", pp);
    HRESULT r = r_Reset(d, &use);
    copy_back(pp, &use);
    g_resets++;
    if (r == D3D_OK && g_need_reset && !g_lost_left) g_need_reset = 0;
    rh_log("d3d: Reset -> %08lx (frame %u)\n", (unsigned long)r, g_frame);
    return r;
}
static HRESULT WINAPI my_CreateDevice(IDirect3D9 *d3d, UINT ad, D3DDEVTYPE type, HWND w, DWORD fl, D3DPRESENT_PARAMETERS *pp, IDirect3DDevice9 **out)
{
    D3DPRESENT_PARAMETERS use;
    real_params(pp, &use);
    log_pp("CreateDevice", pp);
    uint16_t cw0; __asm__ volatile("fnstcw %0" : "=m"(cw0));
    HRESULT r = r_CreateDevice(d3d, ad, type, w, fl, &use, out);
    uint16_t cw1; __asm__ volatile("fnstcw %0" : "=m"(cw1));
    copy_back(pp, &use);
    g_create_flags = fl;
    rh_log("d3d: CreateDevice(adapter %u type %u flags %08lx) -> %08lx dev %p; x87 cw %04x -> %04x\n", ad, type,
           (unsigned long)fl, (unsigned long)r, out ? (void *)*out : NULL, cw0, cw1);
    if (r == D3D_OK && out && *out) {
        g_dev = *out;
        rh_d3dprobe_dev(g_dev);
        rh_patch_vtbl(g_dev, 17, (void *)my_Present, (void **)&r_Present);
        rh_patch_vtbl(g_dev, 16, (void *)my_Reset, (void **)&r_Reset);
        rh_patch_vtbl(g_dev, 3, (void *)my_TestCooperativeLevel, (void **)&r_TestCooperativeLevel);
        *out = rh_d3dpx_device(*out);   /* retail gets the fixed-address proxy (rh_d3dpx.c) */
    }
    return r;
}
static IDirect3D9 *WINAPI my_Direct3DCreate9(UINT sdk)
{
    IDirect3D9 *d = O.headless ? rh_dev_d3d_create(sdk) : r_Direct3DCreate9(sdk);
    rh_log("d3d: Direct3DCreate9(%u) = %p\n", sdk, (void *)d);
    if (d) rh_patch_vtbl(d, 16, (void *)my_CreateDevice, (void **)&r_CreateDevice);
    rh_d3dprobe_d3d(d);
    return rh_d3dpx_d3d(d);   /* retail gets the fixed-address proxy (rh_d3dpx.c) */
}

void rh_d3d_install(void (*on_present)(void))
{
    g_on_present = on_present;
    r_Direct3DCreate9 = (c9_t)iat_lookup("Direct3DCreate9");
    iat_override("Direct3DCreate9", my_Direct3DCreate9);
}

/* ---------------------------------------------------------------- shots (PNG, stored deflate) */
static uint32_t crc_tab[256];
static uint32_t crc32_upd(uint32_t c, const uint8_t *p, size_t n)
{
    if (!crc_tab[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xedb88320u ^ (k >> 1) : k >> 1; crc_tab[i] = k; }
    for (size_t i = 0; i < n; i++) c = crc_tab[(c ^ p[i]) & 0xff] ^ (c >> 8);
    return c;
}
static void be32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void chunk(FILE *f, const char *type, const uint8_t *d, uint32_t n)
{
    uint8_t h[8]; be32(h, n); memcpy(h + 4, type, 4); fwrite(h, 1, 8, f);
    if (n) fwrite(d, 1, n, f);
    uint32_t c = crc32_upd(0xffffffffu, (const uint8_t *)type, 4); c = crc32_upd(c, d, n) ^ 0xffffffffu;
    uint8_t t[4]; be32(t, c); fwrite(t, 1, 4, f);
}
static int write_png(const char *path, const uint8_t *rgb, int w, int h)
{
    size_t raw_n = (size_t)h * (1 + 3 * w);
    uint8_t *raw = malloc(raw_n);
    for (int y = 0; y < h; y++) { raw[y * (1 + 3 * w)] = 0; memcpy(raw + y * (1 + 3 * w) + 1, rgb + (size_t)y * 3 * w, 3 * w); }
    size_t nblk = (raw_n + 65534) / 65535, z_n = 2 + raw_n + nblk * 5 + 4;
    uint8_t *z = malloc(z_n), *o = z;
    *o++ = 0x78; *o++ = 0x01;
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw_n; i++) { a = (a + raw[i]) % 65521; b = (b + a) % 65521; }
    for (size_t off = 0; off < raw_n; off += 65535) {
        uint32_t len = (uint32_t)(raw_n - off < 65535 ? raw_n - off : 65535);
        *o++ = off + len >= raw_n; *o++ = len & 0xff; *o++ = len >> 8; *o++ = ~len & 0xff; *o++ = (~len >> 8) & 0xff;
        memcpy(o, raw + off, len); o += len;
    }
    be32(o, (b << 16) | a); o += 4;
    FILE *f = fopen(path, "wb");
    if (!f) { free(raw); free(z); return -1; }
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', 13, 10, 26, 10 };
    fwrite(sig, 1, 8, f);
    uint8_t ih[13]; be32(ih, w); be32(ih + 4, h); ih[8] = 8; ih[9] = 2; ih[10] = ih[11] = ih[12] = 0;
    chunk(f, "IHDR", ih, 13); chunk(f, "IDAT", z, (uint32_t)(o - z)); chunk(f, "IEND", NULL, 0);
    fclose(f); free(raw); free(z);
    return 0;
}

/* the composed back buffer at Present entry (before the swap): window placement never matters */
void rh_shot(const char *tag)
{
    if (O.headless) { rh_log("shot %s: --headless renders nothing (pictures: a real-device replay)\n", tag); return; }
    if (!g_dev) { rh_log("shot %s: no device yet (frame %u)\n", tag, g_frame); return; }
    IDirect3DSurface9 *bb = NULL, *sys = NULL;
    D3DSURFACE_DESC d;
    if (IDirect3DDevice9_GetBackBuffer(g_dev, 0, 0, D3DBACKBUFFER_TYPE_MONO, &bb) != D3D_OK) { rh_log("shot %s: GetBackBuffer failed\n", tag); return; }
    IDirect3DSurface9_GetDesc(bb, &d);
    if (IDirect3DDevice9_CreateOffscreenPlainSurface(g_dev, d.Width, d.Height, d.Format, D3DPOOL_SYSTEMMEM, &sys, NULL) != D3D_OK ||
        IDirect3DDevice9_GetRenderTargetData(g_dev, bb, sys) != D3D_OK) {
        rh_log("shot %s: readback failed (fmt %u)\n", tag, d.Format);
        if (sys) IDirect3DSurface9_Release(sys);
        IDirect3DSurface9_Release(bb);
        return;
    }
    D3DLOCKED_RECT lr;
    if (IDirect3DSurface9_LockRect(sys, &lr, NULL, D3DLOCK_READONLY) == D3D_OK) {
        int w = (int)d.Width, h = (int)d.Height;
        uint8_t *rgb = malloc((size_t)w * h * 3);
        for (int y = 0; y < h; y++) {
            const uint8_t *row = (const uint8_t *)lr.pBits + (size_t)y * lr.Pitch;
            for (int x = 0; x < w; x++) {
                uint8_t *o = rgb + ((size_t)y * w + x) * 3;
                if (d.Format == D3DFMT_R5G6B5) {
                    uint16_t px = ((const uint16_t *)row)[x];
                    o[0] = (uint8_t)(((px >> 11) & 31) * 255 / 31); o[1] = (uint8_t)(((px >> 5) & 63) * 255 / 63); o[2] = (uint8_t)((px & 31) * 255 / 31);
                } else if (d.Format == D3DFMT_X1R5G5B5 || d.Format == D3DFMT_A1R5G5B5) {
                    uint16_t px = ((const uint16_t *)row)[x];
                    o[0] = (uint8_t)(((px >> 10) & 31) * 255 / 31); o[1] = (uint8_t)(((px >> 5) & 31) * 255 / 31); o[2] = (uint8_t)((px & 31) * 255 / 31);
                } else {
                    uint32_t px = ((const uint32_t *)row)[x];
                    o[0] = (uint8_t)(px >> 16); o[1] = (uint8_t)(px >> 8); o[2] = (uint8_t)px;
                }
            }
        }
        IDirect3DSurface9_UnlockRect(sys);
        char path[MAX_PATH]; snprintf(path, sizeof path, "%s\\shot_%s.png", O.rundir, tag);
        write_png(path, rgb, w, h);
        free(rgb);
        rh_log("shot %s %dx%d fmt %u -> %s\n", tag, w, h, d.Format, path);
    }
    IDirect3DSurface9_Release(sys);
    IDirect3DSurface9_Release(bb);
}
