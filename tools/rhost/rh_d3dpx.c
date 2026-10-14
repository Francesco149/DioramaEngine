/* rh_d3dpx.c — Direct3D 9 COM proxies at fixed addresses: retail never sees a d3d9.dll pointer.
 *
 * Why: retail keys behavior on COM pointer VALUES. The draw-list sort FUN_004dd4d0 (unstable
 * quicksort) orders records by (rec[1] distance key desc, rec[0] desc) and rec[0] is the
 * object's IDirect3DTexture9* (FUN_0042a760 → table 0x578620) — state batching by texture
 * address. d3d9.dll heap addresses differ run to run, so the draw order (and the dynamic VB
 * running offset 0x569f08 that follows it) did too (newgame-intro det, 2026-10-14).
 *
 * How: every device/resource object retail obtains is a proxy {vtbl, real, kind, …} in the
 * fixed region [PX_LO, PX_LO+PX_SZ), slots handed out by a LIFO free list in call order ⇒ the
 * same calls give the same addresses. Each (kind, slot) has a generated forwarding thunk
 * (counts the call, swaps `this` for the real object, tail-jumps into the real vtable — any
 * stdcall signature). C wrappers only where an interface pointer crosses: in-arguments are
 * unwrapped, out-arguments wrapped (a real→proxy map keeps identity: the same real object
 * always comes back as the same proxy). Release returning 0 frees the proxy (and the proxies
 * of the surfaces/volumes it handed out). The device's Present/Reset patches (rh_d3d.c) stay
 * on the REAL vtable: the proxy forwards to them. D3DX (two texture loaders) is called with the
 * real device; its texture is wrapped on return. --no-d3dpx: retail gets the real objects. */
#define INITGUID
#include "rhost.h"
#include <d3d9.h>

#define PX_LO 0x5f100000u
#define PX_SZ 0x00200000u            /* 64K proxies */
#define PX_NMAX (PX_SZ / sizeof(px_t))

enum { K_DEV, K_SWAP, K_TEX, K_CUBE, K_VOLTEX, K_SURF, K_VOL, K_VB, K_IB, K_SB, K_DECL, K_VS, K_PS, K_QUERY, K_N };
static const char *const KNAME[K_N] = { "device", "swapchain", "texture", "cubetex", "voltex", "surface", "volume",
                                        "vb", "ib", "stateblock", "vdecl", "vs", "ps", "query" };
static const int KSLOTS[K_N] = { 119, 10, 22, 22, 22, 17, 11, 14, 14, 6, 5, 5, 5, 8 };

typedef struct px {
    void **vtbl;
    IUnknown *real;
    uint16_t kind, live;
    uint32_t parent;                 /* proxy index + 1 of the container (texture → its level surfaces) */
    uint32_t serial;                 /* creation number (logs) */
    uint32_t pad[3];
} px_t;
_Static_assert(sizeof(px_t) == 32, "proxy slot size");

static px_t *g_px;                   /* = PX_LO */
static uint32_t g_px_top, g_px_free, g_px_live, g_px_hi, g_px_serial;   /* g_px_free: index + 1 */
static void *g_vt[K_N][128];
static uint32_t g_cnt[K_N][128];
static uint32_t g_made[K_N], g_freed[K_N];
static px_t *g_devpx;
static int g_on;

/* ---- real → proxy map (open addressing, linear probe, backward-shift delete) ---- */
#define MAP_BITS 18
#define MAP_N (1u << MAP_BITS)
static uint32_t g_mk[MAP_N], g_mv[MAP_N];      /* key = real ptr (0 = empty), value = proxy index + 1 */
static uint32_t map_h(uint32_t k) { return (k * 2654435761u) >> (32 - MAP_BITS); }
static uint32_t map_get(uint32_t k)
{
    for (uint32_t i = map_h(k);; i = (i + 1) & (MAP_N - 1)) {
        if (!g_mk[i]) return 0;
        if (g_mk[i] == k) return g_mv[i];
    }
}
static void map_put(uint32_t k, uint32_t v)
{
    uint32_t i = map_h(k);
    while (g_mk[i] && g_mk[i] != k) i = (i + 1) & (MAP_N - 1);
    g_mk[i] = k; g_mv[i] = v;
}
static void map_del(uint32_t k)
{
    uint32_t i = map_h(k);
    while (g_mk[i] != k) { if (!g_mk[i]) return; i = (i + 1) & (MAP_N - 1); }
    for (uint32_t j = i;;) {
        g_mk[i] = 0;
        for (;;) {
            j = (j + 1) & (MAP_N - 1);
            if (!g_mk[j]) return;
            uint32_t h = map_h(g_mk[j]);
            if (i <= j ? (i < h && h <= j) : (i < h || h <= j)) continue;   /* home lies in (i, j]: stays */
            break;
        }
        g_mk[i] = g_mk[j]; g_mv[i] = g_mv[j]; i = j;
    }
}

static int is_px(const void *p) { uint32_t v = (uint32_t)(uintptr_t)p; return v >= PX_LO && v < PX_LO + PX_SZ; }
#define REAL(p) ((void *)(is_px(p) ? ((px_t *)(p))->real : (IUnknown *)(p)))

static void px_free(px_t *p)
{
    uint32_t idx = (uint32_t)(p - g_px);
    if (p->live && p->kind != K_SURF && p->kind != K_VOL)   /* a container dies: so do the proxies of its levels */
        for (uint32_t i = 0; i < g_px_top; i++)
            if (g_px[i].live && g_px[i].parent == idx + 1) px_free(&g_px[i]);
    if (!p->live) return;
    map_del((uint32_t)(uintptr_t)p->real);
    g_freed[p->kind]++;
    g_px_live--;
    memset(p, 0, sizeof *p);
    p->parent = g_px_free;           /* free-list link */
    g_px_free = idx + 1;
}

/* the proxy of real object r (kind k): the existing one (identity), else a new slot. fresh = r was
 * just created (Create*): any mapping left for its address is stale (the old object died inside
 * the runtime without retail's Release reaching 0 — e.g. a level surface) and is dropped. */
static void *wrap(void *r, int k, px_t *parent, int fresh)
{
    if (!r) return NULL;
    uint32_t m = map_get((uint32_t)(uintptr_t)r);
    if (m) {
        px_t *p = &g_px[m - 1];
        if (!fresh && p->kind == k) return p;
        rh_log("d3dpx: stale proxy #%u (%s) for %p replaced by %s at frame %u\n", p->serial, KNAME[p->kind], r, KNAME[k], g_frame);
        px_free(p);
    }
    uint32_t idx;
    if (g_px_free) { idx = g_px_free - 1; g_px_free = g_px[idx].parent; }
    else {
        if (g_px_top >= PX_NMAX) rh_fatal("d3dpx: proxy region exhausted (%u live)", g_px_live);
        idx = g_px_top++;
    }
    px_t *p = &g_px[idx];
    memset(p, 0, sizeof *p);
    p->vtbl = g_vt[k]; p->real = r; p->kind = (uint16_t)k; p->live = 1;
    p->parent = parent ? (uint32_t)(parent - g_px) + 1 : 0;
    p->serial = ++g_px_serial;
    map_put((uint32_t)(uintptr_t)r, idx + 1);
    g_made[k]++;
    if (++g_px_live > g_px_hi) g_px_hi = g_px_live;
    return p;
}
static int kind_of_resource(IDirect3DResource9 *r)
{
    switch (IDirect3DResource9_GetType(r)) {
    case D3DRTYPE_SURFACE: return K_SURF;
    case D3DRTYPE_VOLUME: return K_VOL;
    case D3DRTYPE_TEXTURE: return K_TEX;
    case D3DRTYPE_VOLUMETEXTURE: return K_VOLTEX;
    case D3DRTYPE_CUBETEXTURE: return K_CUBE;
    case D3DRTYPE_VERTEXBUFFER: return K_VB;
    case D3DRTYPE_INDEXBUFFER: return K_IB;
    default: return -1;
    }
}
static int kind_of_iid(REFIID id)
{
    if (IsEqualGUID(id, &IID_IDirect3DDevice9)) return K_DEV;
    if (IsEqualGUID(id, &IID_IDirect3DSwapChain9)) return K_SWAP;
    if (IsEqualGUID(id, &IID_IDirect3DTexture9)) return K_TEX;
    if (IsEqualGUID(id, &IID_IDirect3DCubeTexture9)) return K_CUBE;
    if (IsEqualGUID(id, &IID_IDirect3DVolumeTexture9)) return K_VOLTEX;
    if (IsEqualGUID(id, &IID_IDirect3DSurface9)) return K_SURF;
    if (IsEqualGUID(id, &IID_IDirect3DVolume9)) return K_VOL;
    if (IsEqualGUID(id, &IID_IDirect3DVertexBuffer9)) return K_VB;
    if (IsEqualGUID(id, &IID_IDirect3DIndexBuffer9)) return K_IB;
    if (IsEqualGUID(id, &IID_IDirect3DStateBlock9)) return K_SB;
    if (IsEqualGUID(id, &IID_IDirect3DVertexDeclaration9)) return K_DECL;
    if (IsEqualGUID(id, &IID_IDirect3DVertexShader9)) return K_VS;
    if (IsEqualGUID(id, &IID_IDirect3DPixelShader9)) return K_PS;
    if (IsEqualGUID(id, &IID_IDirect3DQuery9)) return K_QUERY;
    return -1;   /* IUnknown, IDirect3DResource9, IDirect3DBaseTexture9: same object, kind kept */
}

#define CNT(k, s) (g_cnt[k][s]++)
#define SELF(T) T *r = (T *)((px_t *)self)->real
/* out-parameter wrap after a successful real call */
#define WRAP_OUT(pp, k, par, fresh) do { if (hr == D3D_OK && (pp) && *(pp)) *(pp) = wrap(*(pp), k, par, fresh); } while (0)

/* ---- IUnknown, every kind ---- */
static HRESULT WINAPI px_QueryInterface(IUnknown *self, REFIID id, void **out)
{
    px_t *p = (px_t *)self;
    CNT(p->kind, 0);
    HRESULT hr = p->real->lpVtbl->QueryInterface(p->real, id, out);
    if (hr != S_OK || !out || !*out) return hr;
    if (*out == (void *)p->real) { *out = p; return hr; }
    int k = kind_of_iid(id);
    if (k < 0) {
        rh_log("d3dpx: QueryInterface on %s #%u returned another object for an unproxied IID — passed through real\n", KNAME[p->kind], p->serial);
        return hr;
    }
    *out = wrap(*out, k, NULL, 0);
    return hr;
}
static ULONG WINAPI px_Release(IUnknown *self)
{
    px_t *p = (px_t *)self;
    CNT(p->kind, 2);
    ULONG n = p->real->lpVtbl->Release(p->real);
    if (n == 0) px_free(p);
    return n;
}
/* GetDevice (slot 3 on resources/volumes/state blocks/decls/shaders/queries, 8 on swap chains) */
static HRESULT WINAPI px_GetDevice(IUnknown *self, IDirect3DDevice9 **out)
{
    px_t *p = (px_t *)self;
    CNT(p->kind, p->kind == K_SWAP ? 8 : 3);
    typedef HRESULT (WINAPI *gd_t)(IUnknown *, IDirect3DDevice9 **);
    HRESULT hr = ((gd_t)(*(void ***)p->real)[p->kind == K_SWAP ? 8 : 3])(p->real, out);
    if (hr == D3D_OK && out && *out) *out = (IDirect3DDevice9 *)wrap(*out, K_DEV, NULL, 0);
    return hr;
}
/* GetContainer (surface slot 11, volume slot 7) */
static HRESULT WINAPI px_GetContainer(IUnknown *self, REFIID id, void **out)
{
    px_t *p = (px_t *)self;
    int slot = p->kind == K_VOL ? 7 : 11;
    CNT(p->kind, slot);
    typedef HRESULT (WINAPI *gc_t)(IUnknown *, REFIID, void **);
    HRESULT hr = ((gc_t)(*(void ***)p->real)[slot])(p->real, id, out);
    if (hr != D3D_OK || !out || !*out) return hr;
    uint32_t m = map_get((uint32_t)(uintptr_t)*out);
    if (m) { *out = &g_px[m - 1]; return hr; }
    int k = kind_of_iid(id);
    if (k < 0) k = kind_of_resource((IDirect3DResource9 *)*out);
    if (k < 0) { rh_log("d3dpx: GetContainer: unknown container kind — passed through real\n"); return hr; }
    *out = wrap(*out, k, NULL, 0);
    return hr;
}

/* ---- textures: the level getters ---- */
static HRESULT WINAPI tex_GetSurfaceLevel(IDirect3DTexture9 *self, UINT l, IDirect3DSurface9 **out)
{
    SELF(IDirect3DTexture9); CNT(K_TEX, 18);
    HRESULT hr = IDirect3DTexture9_GetSurfaceLevel(r, l, out);
    WRAP_OUT(out, K_SURF, (px_t *)self, 0);
    return hr;
}
static HRESULT WINAPI cube_GetCubeMapSurface(IDirect3DCubeTexture9 *self, D3DCUBEMAP_FACES f, UINT l, IDirect3DSurface9 **out)
{
    SELF(IDirect3DCubeTexture9); CNT(K_CUBE, 18);
    HRESULT hr = IDirect3DCubeTexture9_GetCubeMapSurface(r, f, l, out);
    WRAP_OUT(out, K_SURF, (px_t *)self, 0);
    return hr;
}
static HRESULT WINAPI voltex_GetVolumeLevel(IDirect3DVolumeTexture9 *self, UINT l, IDirect3DVolume9 **out)
{
    SELF(IDirect3DVolumeTexture9); CNT(K_VOLTEX, 18);
    HRESULT hr = IDirect3DVolumeTexture9_GetVolumeLevel(r, l, out);
    WRAP_OUT(out, K_VOL, (px_t *)self, 0);
    return hr;
}

/* ---- swap chain ---- */
static HRESULT WINAPI swap_GetFrontBufferData(IDirect3DSwapChain9 *self, IDirect3DSurface9 *s)
{
    SELF(IDirect3DSwapChain9); CNT(K_SWAP, 4);
    return IDirect3DSwapChain9_GetFrontBufferData(r, REAL(s));
}
static HRESULT WINAPI swap_GetBackBuffer(IDirect3DSwapChain9 *self, UINT i, D3DBACKBUFFER_TYPE t, IDirect3DSurface9 **out)
{
    SELF(IDirect3DSwapChain9); CNT(K_SWAP, 5);
    HRESULT hr = IDirect3DSwapChain9_GetBackBuffer(r, i, t, out);
    WRAP_OUT(out, K_SURF, NULL, 0);
    return hr;
}

/* ---- the device ---- */
#define DEV SELF(IDirect3DDevice9)
static HRESULT WINAPI dev_CreateAdditionalSwapChain(IDirect3DDevice9 *self, D3DPRESENT_PARAMETERS *pp, IDirect3DSwapChain9 **out)
{ DEV; CNT(K_DEV, 13); HRESULT hr = IDirect3DDevice9_CreateAdditionalSwapChain(r, pp, out); WRAP_OUT(out, K_SWAP, NULL, 1); return hr; }
static HRESULT WINAPI dev_GetSwapChain(IDirect3DDevice9 *self, UINT i, IDirect3DSwapChain9 **out)
{ DEV; CNT(K_DEV, 14); HRESULT hr = IDirect3DDevice9_GetSwapChain(r, i, out); WRAP_OUT(out, K_SWAP, NULL, 0); return hr; }
static HRESULT WINAPI dev_GetBackBuffer(IDirect3DDevice9 *self, UINT sc, UINT i, D3DBACKBUFFER_TYPE t, IDirect3DSurface9 **out)
{ DEV; CNT(K_DEV, 18); HRESULT hr = IDirect3DDevice9_GetBackBuffer(r, sc, i, t, out); WRAP_OUT(out, K_SURF, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateTexture(IDirect3DDevice9 *self, UINT w, UINT h, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DTexture9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 23); HRESULT hr = IDirect3DDevice9_CreateTexture(r, w, h, lv, u, f, pl, out, sh); WRAP_OUT(out, K_TEX, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateVolumeTexture(IDirect3DDevice9 *self, UINT w, UINT h, UINT d, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DVolumeTexture9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 24); HRESULT hr = IDirect3DDevice9_CreateVolumeTexture(r, w, h, d, lv, u, f, pl, out, sh); WRAP_OUT(out, K_VOLTEX, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateCubeTexture(IDirect3DDevice9 *self, UINT e, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DCubeTexture9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 25); HRESULT hr = IDirect3DDevice9_CreateCubeTexture(r, e, lv, u, f, pl, out, sh); WRAP_OUT(out, K_CUBE, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateVertexBuffer(IDirect3DDevice9 *self, UINT n, DWORD u, DWORD fvf, D3DPOOL pl, IDirect3DVertexBuffer9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 26); HRESULT hr = IDirect3DDevice9_CreateVertexBuffer(r, n, u, fvf, pl, out, sh); WRAP_OUT(out, K_VB, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateIndexBuffer(IDirect3DDevice9 *self, UINT n, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DIndexBuffer9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 27); HRESULT hr = IDirect3DDevice9_CreateIndexBuffer(r, n, u, f, pl, out, sh); WRAP_OUT(out, K_IB, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateRenderTarget(IDirect3DDevice9 *self, UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD q, BOOL lk, IDirect3DSurface9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 28); HRESULT hr = IDirect3DDevice9_CreateRenderTarget(r, w, h, f, ms, q, lk, out, sh); WRAP_OUT(out, K_SURF, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateDepthStencilSurface(IDirect3DDevice9 *self, UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD q, BOOL dc, IDirect3DSurface9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 29); HRESULT hr = IDirect3DDevice9_CreateDepthStencilSurface(r, w, h, f, ms, q, dc, out, sh); WRAP_OUT(out, K_SURF, NULL, 1); return hr; }
static HRESULT WINAPI dev_UpdateSurface(IDirect3DDevice9 *self, IDirect3DSurface9 *s, const RECT *sr, IDirect3DSurface9 *d, const POINT *pt)
{ DEV; CNT(K_DEV, 30); return IDirect3DDevice9_UpdateSurface(r, REAL(s), sr, REAL(d), pt); }
static HRESULT WINAPI dev_UpdateTexture(IDirect3DDevice9 *self, IDirect3DBaseTexture9 *s, IDirect3DBaseTexture9 *d)
{ DEV; CNT(K_DEV, 31); return IDirect3DDevice9_UpdateTexture(r, REAL(s), REAL(d)); }
static HRESULT WINAPI dev_GetRenderTargetData(IDirect3DDevice9 *self, IDirect3DSurface9 *s, IDirect3DSurface9 *d)
{ DEV; CNT(K_DEV, 32); return IDirect3DDevice9_GetRenderTargetData(r, REAL(s), REAL(d)); }
static HRESULT WINAPI dev_GetFrontBufferData(IDirect3DDevice9 *self, UINT sc, IDirect3DSurface9 *d)
{ DEV; CNT(K_DEV, 33); return IDirect3DDevice9_GetFrontBufferData(r, sc, REAL(d)); }
static HRESULT WINAPI dev_StretchRect(IDirect3DDevice9 *self, IDirect3DSurface9 *s, const RECT *sr, IDirect3DSurface9 *d, const RECT *dr, D3DTEXTUREFILTERTYPE ft)
{ DEV; CNT(K_DEV, 34); return IDirect3DDevice9_StretchRect(r, REAL(s), sr, REAL(d), dr, ft); }
static HRESULT WINAPI dev_ColorFill(IDirect3DDevice9 *self, IDirect3DSurface9 *s, const RECT *rc, D3DCOLOR c)
{ DEV; CNT(K_DEV, 35); return IDirect3DDevice9_ColorFill(r, REAL(s), rc, c); }
static HRESULT WINAPI dev_CreateOffscreenPlainSurface(IDirect3DDevice9 *self, UINT w, UINT h, D3DFORMAT f, D3DPOOL pl, IDirect3DSurface9 **out, HANDLE *sh)
{ DEV; CNT(K_DEV, 36); HRESULT hr = IDirect3DDevice9_CreateOffscreenPlainSurface(r, w, h, f, pl, out, sh); WRAP_OUT(out, K_SURF, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetRenderTarget(IDirect3DDevice9 *self, DWORD i, IDirect3DSurface9 *s)
{ DEV; CNT(K_DEV, 37); return IDirect3DDevice9_SetRenderTarget(r, i, REAL(s)); }
static HRESULT WINAPI dev_GetRenderTarget(IDirect3DDevice9 *self, DWORD i, IDirect3DSurface9 **out)
{ DEV; CNT(K_DEV, 38); HRESULT hr = IDirect3DDevice9_GetRenderTarget(r, i, out); WRAP_OUT(out, K_SURF, NULL, 0); return hr; }
static HRESULT WINAPI dev_SetDepthStencilSurface(IDirect3DDevice9 *self, IDirect3DSurface9 *s)
{ DEV; CNT(K_DEV, 39); return IDirect3DDevice9_SetDepthStencilSurface(r, REAL(s)); }
static HRESULT WINAPI dev_GetDepthStencilSurface(IDirect3DDevice9 *self, IDirect3DSurface9 **out)
{ DEV; CNT(K_DEV, 40); HRESULT hr = IDirect3DDevice9_GetDepthStencilSurface(r, out); WRAP_OUT(out, K_SURF, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateStateBlock(IDirect3DDevice9 *self, D3DSTATEBLOCKTYPE t, IDirect3DStateBlock9 **out)
{ DEV; CNT(K_DEV, 59); HRESULT hr = IDirect3DDevice9_CreateStateBlock(r, t, out); WRAP_OUT(out, K_SB, NULL, 1); return hr; }
static HRESULT WINAPI dev_EndStateBlock(IDirect3DDevice9 *self, IDirect3DStateBlock9 **out)
{ DEV; CNT(K_DEV, 61); HRESULT hr = IDirect3DDevice9_EndStateBlock(r, out); WRAP_OUT(out, K_SB, NULL, 1); return hr; }
static HRESULT WINAPI dev_GetTexture(IDirect3DDevice9 *self, DWORD st, IDirect3DBaseTexture9 **out)
{
    DEV; CNT(K_DEV, 64);
    HRESULT hr = IDirect3DDevice9_GetTexture(r, st, out);
    if (hr == D3D_OK && out && *out) {
        uint32_t m = map_get((uint32_t)(uintptr_t)*out);
        int k = m ? g_px[m - 1].kind : kind_of_resource((IDirect3DResource9 *)*out);
        if (k >= 0) *out = wrap(*out, k, NULL, 0);
        else rh_log("d3dpx: GetTexture: unknown resource type — passed through real\n");
    }
    return hr;
}
static HRESULT WINAPI dev_SetTexture(IDirect3DDevice9 *self, DWORD st, IDirect3DBaseTexture9 *t)
{ DEV; CNT(K_DEV, 65); return IDirect3DDevice9_SetTexture(r, st, REAL(t)); }
static HRESULT WINAPI dev_ProcessVertices(IDirect3DDevice9 *self, UINT si, UINT di, UINT n, IDirect3DVertexBuffer9 *d, IDirect3DVertexDeclaration9 *decl, DWORD fl)
{ DEV; CNT(K_DEV, 85); return IDirect3DDevice9_ProcessVertices(r, si, di, n, REAL(d), REAL(decl), fl); }
static HRESULT WINAPI dev_CreateVertexDeclaration(IDirect3DDevice9 *self, const D3DVERTEXELEMENT9 *e, IDirect3DVertexDeclaration9 **out)
{ DEV; CNT(K_DEV, 86); HRESULT hr = IDirect3DDevice9_CreateVertexDeclaration(r, e, out); WRAP_OUT(out, K_DECL, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetVertexDeclaration(IDirect3DDevice9 *self, IDirect3DVertexDeclaration9 *d)
{ DEV; CNT(K_DEV, 87); return IDirect3DDevice9_SetVertexDeclaration(r, REAL(d)); }
static HRESULT WINAPI dev_GetVertexDeclaration(IDirect3DDevice9 *self, IDirect3DVertexDeclaration9 **out)
{ DEV; CNT(K_DEV, 88); HRESULT hr = IDirect3DDevice9_GetVertexDeclaration(r, out); WRAP_OUT(out, K_DECL, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateVertexShader(IDirect3DDevice9 *self, const DWORD *fn, IDirect3DVertexShader9 **out)
{ DEV; CNT(K_DEV, 91); HRESULT hr = IDirect3DDevice9_CreateVertexShader(r, fn, out); WRAP_OUT(out, K_VS, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetVertexShader(IDirect3DDevice9 *self, IDirect3DVertexShader9 *s)
{ DEV; CNT(K_DEV, 92); return IDirect3DDevice9_SetVertexShader(r, REAL(s)); }
static HRESULT WINAPI dev_GetVertexShader(IDirect3DDevice9 *self, IDirect3DVertexShader9 **out)
{ DEV; CNT(K_DEV, 93); HRESULT hr = IDirect3DDevice9_GetVertexShader(r, out); WRAP_OUT(out, K_VS, NULL, 0); return hr; }
static HRESULT WINAPI dev_SetStreamSource(IDirect3DDevice9 *self, UINT n, IDirect3DVertexBuffer9 *vb, UINT off, UINT stride)
{ DEV; CNT(K_DEV, 100); return IDirect3DDevice9_SetStreamSource(r, n, REAL(vb), off, stride); }
static HRESULT WINAPI dev_GetStreamSource(IDirect3DDevice9 *self, UINT n, IDirect3DVertexBuffer9 **out, UINT *off, UINT *stride)
{ DEV; CNT(K_DEV, 101); HRESULT hr = IDirect3DDevice9_GetStreamSource(r, n, out, off, stride); WRAP_OUT(out, K_VB, NULL, 0); return hr; }
static HRESULT WINAPI dev_SetIndices(IDirect3DDevice9 *self, IDirect3DIndexBuffer9 *ib)
{ DEV; CNT(K_DEV, 104); return IDirect3DDevice9_SetIndices(r, REAL(ib)); }
static HRESULT WINAPI dev_GetIndices(IDirect3DDevice9 *self, IDirect3DIndexBuffer9 **out)
{ DEV; CNT(K_DEV, 105); HRESULT hr = IDirect3DDevice9_GetIndices(r, out); WRAP_OUT(out, K_IB, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreatePixelShader(IDirect3DDevice9 *self, const DWORD *fn, IDirect3DPixelShader9 **out)
{ DEV; CNT(K_DEV, 106); HRESULT hr = IDirect3DDevice9_CreatePixelShader(r, fn, out); WRAP_OUT(out, K_PS, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetPixelShader(IDirect3DDevice9 *self, IDirect3DPixelShader9 *s)
{ DEV; CNT(K_DEV, 107); return IDirect3DDevice9_SetPixelShader(r, REAL(s)); }
static HRESULT WINAPI dev_GetPixelShader(IDirect3DDevice9 *self, IDirect3DPixelShader9 **out)
{ DEV; CNT(K_DEV, 108); HRESULT hr = IDirect3DDevice9_GetPixelShader(r, out); WRAP_OUT(out, K_PS, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateQuery(IDirect3DDevice9 *self, D3DQUERYTYPE t, IDirect3DQuery9 **out)
{
    DEV; CNT(K_DEV, 118);
    HRESULT hr = IDirect3DDevice9_CreateQuery(r, t, out);
    WRAP_OUT(out, K_QUERY, NULL, 1);   /* out == NULL: a support probe, nothing created */
    return hr;
}

/* ---- D3DX: the two texture loaders retail imports run on the real device ---- */
typedef HRESULT (WINAPI *xmem_t)(IDirect3DDevice9 *, LPCVOID, UINT, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD,
                                 D3DCOLOR, void *, PALETTEENTRY *, IDirect3DTexture9 **);
typedef HRESULT (WINAPI *xfile_t)(IDirect3DDevice9 *, LPCSTR, UINT, UINT, UINT, DWORD, D3DFORMAT, D3DPOOL, DWORD, DWORD,
                                  D3DCOLOR, void *, PALETTEENTRY *, IDirect3DTexture9 **);
static xmem_t r_xmem; static xfile_t r_xfile;
static uint32_t g_xmem_n, g_xfile_n;
static HRESULT WINAPI my_D3DXCreateTextureFromFileInMemoryEx(IDirect3DDevice9 *d, LPCVOID src, UINT n, UINT w, UINT h, UINT mip, DWORD u,
                                                              D3DFORMAT f, D3DPOOL pl, DWORD flt, DWORD mflt, D3DCOLOR ck, void *info,
                                                              PALETTEENTRY *pal, IDirect3DTexture9 **out)
{
    g_xmem_n++;
    HRESULT hr = r_xmem(REAL(d), src, n, w, h, mip, u, f, pl, flt, mflt, ck, info, pal, out);
    WRAP_OUT(out, K_TEX, NULL, 1);
    return hr;
}
static HRESULT WINAPI my_D3DXCreateTextureFromFileExA(IDirect3DDevice9 *d, LPCSTR path, UINT w, UINT h, UINT mip, DWORD u, D3DFORMAT f,
                                                       D3DPOOL pl, DWORD flt, DWORD mflt, D3DCOLOR ck, void *info, PALETTEENTRY *pal,
                                                       IDirect3DTexture9 **out)
{
    g_xfile_n++;
    rh_log("d3dpx: D3DXCreateTextureFromFileExA(\"%s\") at frame %u (d3dx opens it itself: no file overlay)\n", path ? path : "", g_frame);
    HRESULT hr = r_xfile(REAL(d), path, w, h, mip, u, f, pl, flt, mflt, ck, info, pal, out);
    WRAP_OUT(out, K_TEX, NULL, 1);
    return hr;
}

/* ---- vtables: a counting forwarder per (kind, slot), then the wrappers ---- */
static void build_vtables(void)
{
    uint8_t *code = VirtualAlloc(NULL, K_N * 128 * 32, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!code) rh_fatal("d3dpx: no thunk page");
    for (int k = 0; k < K_N; k++)
        for (int s = 0; s < KSLOTS[k]; s++) {
            uint8_t *p = code + (k * 128 + s) * 32;
            g_vt[k][s] = p;
            *p++ = 0xFF; *p++ = 0x05; *(uint32_t *)p = (uint32_t)(uintptr_t)&g_cnt[k][s]; p += 4;   /* inc dword [cnt] */
            *p++ = 0x8B; *p++ = 0x44; *p++ = 0x24; *p++ = 0x04;                                     /* mov eax,[esp+4] */
            *p++ = 0x8B; *p++ = 0x40; *p++ = 0x04;                                                  /* mov eax,[eax+4] */
            *p++ = 0x89; *p++ = 0x44; *p++ = 0x24; *p++ = 0x04;                                     /* mov [esp+4],eax */
            *p++ = 0x8B; *p++ = 0x08;                                                               /* mov ecx,[eax]   */
            *p++ = 0xFF; *p++ = 0xA1; *(uint32_t *)p = (uint32_t)(4 * s);                           /* jmp [ecx+4s]    */
        }
    FlushInstructionCache(GetCurrentProcess(), code, K_N * 128 * 32);
    for (int k = 0; k < K_N; k++) { g_vt[k][0] = (void *)px_QueryInterface; g_vt[k][2] = (void *)px_Release; }
    for (int k = K_TEX; k < K_N; k++) g_vt[k][3] = (void *)px_GetDevice;   /* resources, volume, sb, decl, shaders, query */
    g_vt[K_SWAP][8] = (void *)px_GetDevice;
    g_vt[K_SURF][11] = (void *)px_GetContainer;
    g_vt[K_VOL][7] = (void *)px_GetContainer;
    g_vt[K_TEX][18] = (void *)tex_GetSurfaceLevel;
    g_vt[K_CUBE][18] = (void *)cube_GetCubeMapSurface;
    g_vt[K_VOLTEX][18] = (void *)voltex_GetVolumeLevel;
    g_vt[K_SWAP][4] = (void *)swap_GetFrontBufferData;
    g_vt[K_SWAP][5] = (void *)swap_GetBackBuffer;
    void **d = g_vt[K_DEV];
    d[13] = dev_CreateAdditionalSwapChain; d[14] = dev_GetSwapChain; d[18] = dev_GetBackBuffer;
    d[23] = dev_CreateTexture; d[24] = dev_CreateVolumeTexture; d[25] = dev_CreateCubeTexture;
    d[26] = dev_CreateVertexBuffer; d[27] = dev_CreateIndexBuffer; d[28] = dev_CreateRenderTarget;
    d[29] = dev_CreateDepthStencilSurface; d[30] = dev_UpdateSurface; d[31] = dev_UpdateTexture;
    d[32] = dev_GetRenderTargetData; d[33] = dev_GetFrontBufferData; d[34] = dev_StretchRect; d[35] = dev_ColorFill;
    d[36] = dev_CreateOffscreenPlainSurface; d[37] = dev_SetRenderTarget; d[38] = dev_GetRenderTarget;
    d[39] = dev_SetDepthStencilSurface; d[40] = dev_GetDepthStencilSurface; d[59] = dev_CreateStateBlock;
    d[61] = dev_EndStateBlock; d[64] = dev_GetTexture; d[65] = dev_SetTexture; d[85] = dev_ProcessVertices;
    d[86] = dev_CreateVertexDeclaration; d[87] = dev_SetVertexDeclaration; d[88] = dev_GetVertexDeclaration;
    d[91] = dev_CreateVertexShader; d[92] = dev_SetVertexShader; d[93] = dev_GetVertexShader;
    d[100] = dev_SetStreamSource; d[101] = dev_GetStreamSource; d[104] = dev_SetIndices; d[105] = dev_GetIndices;
    d[106] = dev_CreatePixelShader; d[107] = dev_SetPixelShader; d[108] = dev_GetPixelShader; d[118] = dev_CreateQuery;
}

/* early in main (before DLLs can land there): the fixed proxy region */
int rh_d3dpx_reserve(void)
{
    if (O.no_d3dpx) return 0;
    g_px = VirtualAlloc((void *)(uintptr_t)PX_LO, PX_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    return g_px == (px_t *)(uintptr_t)PX_LO ? 0 : -1;
}
void rh_d3dpx_install(void)
{
    if (O.no_d3dpx || !g_px) return;
    build_vtables();
    r_xmem = (xmem_t)iat_lookup("D3DXCreateTextureFromFileInMemoryEx");
    r_xfile = (xfile_t)iat_lookup("D3DXCreateTextureFromFileExA");
    if (r_xmem) iat_override("D3DXCreateTextureFromFileInMemoryEx", my_D3DXCreateTextureFromFileInMemoryEx);
    if (r_xfile) iat_override("D3DXCreateTextureFromFileExA", my_D3DXCreateTextureFromFileExA);
    g_on = 1;
}
/* rh_d3d.c CreateDevice: what retail gets */
void *rh_d3dpx_device(void *real)
{
    if (!g_on || !real) return real;
    g_devpx = wrap(real, K_DEV, NULL, 1);
    rh_log("d3dpx: device %p → proxy %p (proxies at %08x..%08x)\n", real, (void *)g_devpx, PX_LO, PX_LO + PX_SZ);
    return g_devpx;
}
void rh_d3dpx_report(void)
{
    if (!g_on) return;
    char b[1024]; size_t o = 0;
    for (int k = 0; k < K_N; k++)
        if (g_made[k]) o += snprintf(b + o, sizeof b - o, " %s=%u/%u", KNAME[k], g_made[k] - g_freed[k], g_made[k]);
    rh_log("d3dpx: live/made%s; live %u peak %u slots %u; d3dx mem=%u file=%u\n", b, g_px_live, g_px_hi, g_px_top, g_xmem_n, g_xfile_n);
    o = 0; b[0] = 0;
    for (int s = 0; s < KSLOTS[K_DEV]; s++)
        if (g_cnt[K_DEV][s] && o < sizeof b - 24) o += snprintf(b + o, sizeof b - o, " %d:%u", s, g_cnt[K_DEV][s]);
    rh_log("d3dpx: device calls by slot%s\n", b);
    for (int k = 1; k < K_N; k++) {
        o = 0; b[0] = 0;
        for (int s = 0; s < KSLOTS[k]; s++)
            if (g_cnt[k][s] && o < sizeof b - 24) o += snprintf(b + o, sizeof b - o, " %d:%u", s, g_cnt[k][s]);
        if (o) rh_log("d3dpx: %s calls by slot%s\n", KNAME[k], b);
    }
}
