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
#include "rhost.h"
#include <initguid.h>   /* after windows.h: defines d3d9.h's IIDs only (INITGUID first defined every GUID windows.h
                         * declares — power schemes, OLE … — some of them byte-equal to the ones in retail's .rdata) */
#include <d3d9.h>
/* IID_IUnknown (rh_dev.c) here too: from libuuid it pulls dxva-uuid.o, every SDK GUID (power schemes …, some in retail's
 * .rdata). Its own 16 bytes are low-entropy; 16 bytes of fill after it keep a window from running on into a neighbour
 * (seen: its tail + the next object's 0x08 = retail's IID list at 0x53b46d) */
static const struct { GUID g; uint8_t fill[16]; } s_iid_unknown __attribute__((used)) =
    { { 0x00000000, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } }, { 0 } };
__asm__(".globl _IID_IUnknown\n\t.set _IID_IUnknown, _s_iid_unknown");
#include "rh_d3dtab.h"

#define PX_LO 0x5f100000u
#define PX_SZ 0x00200000u            /* 64K proxies */
#define PX_NMAX (PX_SZ / sizeof(px_t))

#include "rh_d3dk.h"

typedef struct px {
    void **vtbl;
    IUnknown *real;
    uint16_t kind, live;
    uint32_t parent;                 /* proxy index + 1 of the container (texture → its level surfaces) */
    uint32_t serial;                 /* creation number (logs) */
    uint32_t flags;                  /* PXF_MOVIE: the movie class's texture (its uploads are not hashed) */
    uint32_t pad[2];
} px_t;
#define PXF_MOVIE 1u
_Static_assert(sizeof(px_t) == 32, "proxy slot size");

static px_t *g_px;                   /* = PX_LO */
static uint32_t g_px_top, g_px_free, g_px_live, g_px_hi, g_px_serial;   /* g_px_free: index + 1 */
static void *g_vt[K_N][128];       /* what retail's proxies point at: the logging thunks */
static void *g_target[K_N][128];   /* where each thunk continues: the forwarder, or a C wrapper */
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
    if (rh_dev_is_fake((void *)(uintptr_t)k)) return *rh_dev_px_slot((void *)(uintptr_t)k);   /* --headless: in the object */
    for (uint32_t i = map_h(k);; i = (i + 1) & (MAP_N - 1)) {
        if (!g_mk[i]) return 0;
        if (g_mk[i] == k) return g_mv[i];
    }
}
static void map_put(uint32_t k, uint32_t v)
{
    if (rh_dev_is_fake((void *)(uintptr_t)k)) { *rh_dev_px_slot((void *)(uintptr_t)k) = v; return; }
    uint32_t i = map_h(k);
    while (g_mk[i] && g_mk[i] != k) i = (i + 1) & (MAP_N - 1);
    g_mk[i] = k; g_mv[i] = v;
}
static void map_del(uint32_t k)
{
    if (rh_dev_is_fake((void *)(uintptr_t)k)) { *rh_dev_px_slot((void *)(uintptr_t)k) = 0; return; }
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
    if (IsEqualGUID(id, &IID_IDirect3D9)) return K_D3D;
    return -1;   /* IUnknown, IDirect3DResource9, IDirect3DBaseTexture9: same object, kind kept */
}

#define SELF(T) T *r = (T *)((px_t *)self)->real
/* out-parameter wrap after a successful real call */
#define WRAP_OUT(pp, k, par, fresh) do { if (hr == D3D_OK && (pp) && *(pp)) *(pp) = wrap(*(pp), k, par, fresh); } while (0)

/* ---- the call stream (--d3d-stream / --d3d-log A-B) ----
 * Every proxied call enters px_log first (from its thunk, before the real call): it counts the
 * call and, when capturing, folds into the frame's hash: (interface, slot), the proxy (a fixed
 * address), every stack argument (window handles and stack addresses masked: arg_key), the data the
 * argument pointers name (matrices, viewports, constants, UP vertex/index data, declarations,
 * shader tokens, rects), and at Unlock/UnlockRect the bytes retail wrote into the mapped
 * region (recorded by the Lock/LockRect wrappers; texture rows = width × bytes per pixel, never
 * the pitch padding). Present closes the frame: one line "frame calls hash" in d3d_stream.txt. */
static int g_cap;
static FILE *g_stream_f, *g_log_f;
static uint64_t g_fh, g_total;
static uint32_t g_fcalls;
typedef struct { const uint8_t *p; uint32_t rowbytes, rows, pitch; } lockrec_t;
static lockrec_t g_lock[PX_NMAX];

static uint64_t mix64(uint64_t h, uint64_t w) { h ^= w; h *= 0x9E3779B97F4A7C15ull; return h ^ (h >> 29); }
static uint64_t hash_bytes(uint64_t h, const void *p, size_t n)
{
    const uint8_t *b = p;
    h = mix64(h, n);
    for (; n >= 8; n -= 8, b += 8) { uint64_t w; memcpy(&w, b, 8); h = mix64(h, w); }
    if (n) { uint64_t w = 0; memcpy(&w, b, n); h = mix64(h, w); }
    return h;
}
static uint32_t prim_verts(uint32_t type, uint32_t n)
{
    switch (type) {
    case D3DPT_POINTLIST: return n;
    case D3DPT_LINELIST: return 2 * n;
    case D3DPT_LINESTRIP: return n + 1;
    case D3DPT_TRIANGLELIST: return 3 * n;
    default: return n + 2;   /* strips, fans */
    }
}
/* bytes per pixel (block formats: bytes per 4×4 block, *blk = 1); 0 = unknown */
static uint32_t fmt_bytes(D3DFORMAT f, int *blk)
{
    *blk = 0;
    switch ((uint32_t)f) {
    case D3DFMT_DXT1: *blk = 1; return 8;
    case D3DFMT_DXT2: case D3DFMT_DXT3: case D3DFMT_DXT4: case D3DFMT_DXT5: *blk = 1; return 16;
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: case D3DFMT_A8B8G8R8: case D3DFMT_X8B8G8R8: case D3DFMT_A2R10G10B10:
    case D3DFMT_A2B10G10R10: case D3DFMT_G16R16: case D3DFMT_R32F: case D3DFMT_G16R16F: case D3DFMT_D24S8: case D3DFMT_D24X8:
    case D3DFMT_D32: return 4;
    case D3DFMT_R8G8B8: return 3;
    case D3DFMT_R5G6B5: case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5: case D3DFMT_A4R4G4B4: case D3DFMT_X4R4G4B4:
    case D3DFMT_A8L8: case D3DFMT_L16: case D3DFMT_R16F: case D3DFMT_A8R3G3B2: case D3DFMT_D16: case D3DFMT_A8P8: return 2;
    case D3DFMT_A8: case D3DFMT_L8: case D3DFMT_P8: case D3DFMT_A4L4: case D3DFMT_R3G3B2: return 1;
    case D3DFMT_A16B16G16R16: case D3DFMT_A16B16G16R16F: case D3DFMT_G32R32F: return 8;
    case D3DFMT_A32B32G32R32F: return 16;
    default: return 0;
    }
}
static void lock_rect_record(px_t *p, const D3DSURFACE_DESC *d, const D3DLOCKED_RECT *lr, const RECT *rc)
{
    uint32_t w = d->Width, h = d->Height;
    if (rc) { w = (uint32_t)(rc->right - rc->left); h = (uint32_t)(rc->bottom - rc->top); }
    int blk; uint32_t b = fmt_bytes(d->Format, &blk);
    lockrec_t *L = &g_lock[p - g_px];
    if (!b) {
        static int warned;
        if (!warned++) rh_log("d3dpx: LockRect of format %u: unknown pixel size — hashing whole pitch rows\n", d->Format);
        b = 0; L->rowbytes = (uint32_t)lr->Pitch;
    } else L->rowbytes = blk ? (w + 3) / 4 * b : w * b;
    L->rows = blk ? (h + 3) / 4 : h;
    L->pitch = (uint32_t)lr->Pitch;
    L->p = lr->pBits;
}
static uint64_t lock_hash(px_t *p, uint64_t h)
{
    lockrec_t *L = &g_lock[p - g_px];
    if (!L->p) return h;
    for (uint32_t y = 0; y < L->rows; y++) h = hash_bytes(h, L->p + (size_t)y * L->pitch, L->rowbytes);
    L->p = NULL;
    return h;
}
static uint64_t ptr_hash(uint64_t h, uint32_t va, size_t n) { return va && n ? hash_bytes(h, (const void *)(uintptr_t)va, n) : mix64(h, 0); }
static uint32_t tokens_len(const uint32_t *t)   /* shader token stream incl. the end token */
{
    uint32_t n = 0; if (!t) return 0;
    while (t[n] != 0x0000FFFFu && n < (1u << 20)) n++;
    return 4 * (n + 1);
}
static uint32_t decl_len(const D3DVERTEXELEMENT9 *e)
{
    uint32_t n = 0; if (!e) return 0;
    while (e[n].Stream != 0xFF && n < 64) n++;
    return 8 * (n + 1);
}

/* an argument as the stream sees it: the run's window handles (different per run; only where the argument IS a window —
 * an HWND is a small number, 0x00010110: a vertex buffer's Lock offset equal to it read "HWND" in one run and not the next) and addresses
 * inside the main stack reservation (out-pointers to a caller's locals: retail's stack, or the
 * hook stack when a port function makes the call) are replaced by markers. An input pointer whose
 * data is hashed (rects, matrices, viewports, constants, UP vertex / index data, declarations,
 * shader tokens) counts only as DATA / NULL: Direct3D copies what it names during the call, so
 * where the caller keeps it (retail's .rdata, a port's own table) is not part of the stream.
 * Out-pointers (where D3D stores a result) and object pointers keep their values. */
static uint32_t arg_key(uint32_t v, int window, uint32_t hw0, uint32_t hw1)
{
    if (window && v && (v == hw0 || v == hw1)) return 0x484e4457u;   /* "HWND" */
    if (v >= 0x58000000u && v < 0x59000000u) return 0x4b415453u;   /* "STAK" */
    return v;
}
static uint64_t g_hd; static uint32_t g_dmask;   /* px_log: the data hash, which arguments it covers */
static uint32_t g_dlp[2], g_dln[2], g_dlc;   /* --d3d-log: the first two data arguments (pointer, bytes), printed */
static void dptr(const uint32_t *a, int i, size_t n)
{
    g_hd = ptr_hash(g_hd, a[i], n); g_dmask |= 1u << i;
    if (g_dlc < 2) { g_dlp[g_dlc] = a[i]; g_dln[g_dlc] = (uint32_t)n; g_dlc++; }
}
volatile int rh_movie_lock;   /* the port's movie class (rh_gmovie.inc: 0x425e00 / 0x426000 / 0x426770 replaced) is in flight */
static uint32_t g_last_ret;   /* retail's return address of the proxied call in flight (px_log: sp[0]) */
static void __cdecl __attribute__((used)) px_log(uint32_t id, const uint32_t *sp)
{
    uint32_t k = id >> 8, s = id & 0xff;
    g_cnt[k][s]++;
    g_last_ret = sp[0];
    /* the movie class (0x425e00 per frame, 0x426000 the first fill) locks its texture: flag it (its uploads are not hashed) */
    if (k == K_TEX && s == 19 && ((sp[0] >= ED_MOVIE_TEX_LO && sp[0] < ED_MOVIE_TEX_HI) || rh_movie_lock)) ((px_t *)(uintptr_t)sp[1])->flags |= PXF_MOVIE;
    if (!g_cap) return;
    px_t *self = (px_t *)(uintptr_t)sp[1];
    const uint32_t *a = sp + 2;
    int na = D3DTAB_ARGS[k][s];
    uint64_t h = mix64(mix64(0x6a09e667f3bcc908ull, id), sp[1]);
    uint32_t hw0 = G32(g_ed->hwnd_slot[0]), hw1 = G32(g_ed->hwnd_slot[1]);
    g_hd = 0; g_dmask = 0; g_dlc = 0;
    /* IDirect3D9::CreateDevice's focus window, the device's / swap chain's Present override: argument 2 */
    const int hwnd_arg = (k == K_D3D && s == 16) || (k == K_DEV && s == 17) || (k == K_SWAP && s == 3) ? 2 : -1;
    if (k == K_DEV) switch (s) {
    case 16: { D3DPRESENT_PARAMETERS pp = *(const D3DPRESENT_PARAMETERS *)(uintptr_t)a[0]; pp.hDeviceWindow = 0; g_hd = hash_bytes(g_hd, &pp, sizeof pp); break; }
    case 17: dptr(a, 0, 16); dptr(a, 1, 16); break;
    case 21: dptr(a, 2, sizeof(D3DGAMMARAMP)); break;
    case 30: dptr(a, 1, 16); dptr(a, 3, 8); break;
    case 34: dptr(a, 1, 16); dptr(a, 3, 16); break;
    case 35: dptr(a, 1, 16); break;
    case 43: dptr(a, 1, (size_t)a[0] * 16); break;
    case 44: case 46: dptr(a, 1, 64); break;
    case 47: dptr(a, 0, sizeof(D3DVIEWPORT9)); break;
    case 49: dptr(a, 0, sizeof(D3DMATERIAL9)); break;
    case 51: dptr(a, 1, sizeof(D3DLIGHT9)); break;
    case 55: dptr(a, 1, 16); break;
    case 75: dptr(a, 0, 16); break;
    case 83: dptr(a, 2, (size_t)prim_verts(a[0], a[1]) * a[3]); break;
    case 84: dptr(a, 4, (size_t)prim_verts(a[0], a[3]) * (a[5] == D3DFMT_INDEX32 ? 4 : 2));
             dptr(a, 6, (size_t)(a[1] + a[2]) * a[7]); break;
    case 86: dptr(a, 0, decl_len((const D3DVERTEXELEMENT9 *)(uintptr_t)a[0])); break;
    case 91: case 106: dptr(a, 0, tokens_len((const uint32_t *)(uintptr_t)a[0])); break;
    case 94: case 96: case 109: case 111: dptr(a, 1, (size_t)a[2] * 16); break;
    case 98: case 113: dptr(a, 1, (size_t)a[2] * 4); break;
    }
    for (int i = 0; i < na; i++) h = mix64(h, g_dmask >> i & 1 ? (a[i] ? 0x41544144u /* "DATA" */ : 0) : arg_key(a[i], i == hwnd_arg, hw0, hw1));
    h = mix64(h, g_hd);
    if (k == K_D3D && s == 16) {   /* CreateDevice: the parameters, window masked */
        D3DPRESENT_PARAMETERS pp = *(const D3DPRESENT_PARAMETERS *)(uintptr_t)a[4]; pp.hDeviceWindow = 0; h = hash_bytes(h, &pp, sizeof pp);
    }
    else if (((k == K_VB || k == K_IB) && s == 12) || (k == K_TEX && s == 20) || (k == K_SURF && s == 14)) {
        lockrec_t *L = &g_lock[self - g_px];
        if (g_log_f && L->p && g_frame >= O.d3d_log_lo && g_frame <= O.d3d_log_hi) {   /* the bytes, for the log */
            uint32_t n = L->rowbytes < 128 ? L->rowbytes : 128;
            fprintf(g_log_f, "  data[%u]", L->rowbytes);
            for (uint32_t i = 0; i < n; i += 4) { uint32_t w; memcpy(&w, L->p + i, 4); fprintf(g_log_f, " %08x", w); }
            fprintf(g_log_f, "\n");
        }
        /* the movie's frames (Object_425A10's texture, 0x425e00): pixels a fake movie (--headless) does not decode — the
         * upload is in the stream, its bytes are not, so real-device and headless streams compare */
        px_t *tp = self->kind == K_SURF && self->parent ? &g_px[self->parent - 1] : self;
        if (tp->flags & PXF_MOVIE) { g_lock[self - g_px].p = NULL; h = mix64(h, 0x45495645u /* "EVIE" */); }
        else h = lock_hash(self, h);
    }
    g_fh = mix64(g_fh, h);
    g_fcalls++;
    if (g_log_f && g_frame >= O.d3d_log_lo && g_frame <= O.d3d_log_hi) {
        fprintf(g_log_f, "f%u @%06x %s#%u.%s(", g_frame, sp[0], KNAME[k], self->serial, D3DTAB_NAME[k][s]);
        for (int i = 0; i < na; i++) fprintf(g_log_f, i ? " %08x" : "%08x", a[i]);
        fprintf(g_log_f, ") %016llx\n", (unsigned long long)h);
        for (uint32_t d = 0; d < g_dlc; d++) {   /* the data the hash covers (first 64 bytes; floats as bits) */
            if (!g_dlp[d]) continue;
            uint32_t n = g_dln[d] < 64 ? g_dln[d] : 64;
            fprintf(g_log_f, "  arg[%u]", g_dln[d]);
            for (uint32_t i = 0; i + 4 <= n; i += 4) { uint32_t w; memcpy(&w, (const uint8_t *)(uintptr_t)g_dlp[d] + i, 4); fprintf(g_log_f, " %08x", w); }
            fprintf(g_log_f, "\n");
        }
    }
    if (k == K_DEV && s == 17) {   /* Present: the frame is complete (g_frame = Presents before this one) */
        if (g_stream_f) fprintf(g_stream_f, "%u %u %016llx\n", g_frame, g_fcalls, (unsigned long long)g_fh);
        g_total = mix64(g_total, g_fh);
        g_fh = 0; g_fcalls = 0;
    }
}

/* ---- Lock / LockRect: remember the mapped region for the Unlock hash ---- */
typedef HRESULT (WINAPI *blk_t)(IUnknown *, UINT, UINT, void **, DWORD);
static HRESULT WINAPI buf_Lock(IUnknown *self, UINT off, UINT size, void **pp, DWORD fl)
{
    px_t *p = (px_t *)self;
    HRESULT hr = ((blk_t)(*(void ***)p->real)[11])(p->real, off, size, pp, fl);
    if (g_cap && hr == D3D_OK && pp && *pp && !(fl & D3DLOCK_READONLY)) {
        uint32_t total;
        if (p->kind == K_VB) { D3DVERTEXBUFFER_DESC d; IDirect3DVertexBuffer9_GetDesc((IDirect3DVertexBuffer9 *)p->real, &d); total = d.Size; }
        else { D3DINDEXBUFFER_DESC d; IDirect3DIndexBuffer9_GetDesc((IDirect3DIndexBuffer9 *)p->real, &d); total = d.Size; }
        lockrec_t *L = &g_lock[p - g_px];
        L->p = *pp; L->rowbytes = size ? size : (total > off ? total - off : 0); L->rows = 1; L->pitch = 0;
    }
    return hr;
}
static HRESULT WINAPI tex_LockRect(IDirect3DTexture9 *self, UINT lv, D3DLOCKED_RECT *lr, const RECT *rc, DWORD fl)
{
    px_t *p = (px_t *)self;
    IDirect3DTexture9 *r = (IDirect3DTexture9 *)p->real;
    HRESULT hr = IDirect3DTexture9_LockRect(r, lv, lr, rc, fl);
    rh_d3dprobe_tex(r);
    if (O.d3d_probe && hr == D3D_OK && lr) { D3DSURFACE_DESC d; IDirect3DTexture9_GetLevelDesc(r, lv, &d); rh_d3dprobe_pitch(K_TEX, d.Format, d.Width, d.Height, lv, d.Pool, lr->Pitch); }
    if (g_cap && hr == D3D_OK && lr && !(fl & D3DLOCK_READONLY)) {
        D3DSURFACE_DESC d; IDirect3DTexture9_GetLevelDesc(r, lv, &d);
        lock_rect_record(p, &d, lr, rc);
    }
    return hr;
}
static HRESULT WINAPI surf_LockRect(IDirect3DSurface9 *self, D3DLOCKED_RECT *lr, const RECT *rc, DWORD fl)
{
    px_t *p = (px_t *)self;
    IDirect3DSurface9 *r = (IDirect3DSurface9 *)p->real;
    HRESULT hr = IDirect3DSurface9_LockRect(r, lr, rc, fl);
    if (O.d3d_probe && hr == D3D_OK && lr) { D3DSURFACE_DESC d; IDirect3DSurface9_GetDesc(r, &d); rh_d3dprobe_pitch(K_SURF, d.Format, d.Width, d.Height, 0, d.Pool, lr->Pitch); }
    if (g_cap && hr == D3D_OK && lr && !(fl & D3DLOCK_READONLY)) {
        D3DSURFACE_DESC d; IDirect3DSurface9_GetDesc(r, &d);
        lock_rect_record(p, &d, lr, rc);
    }
    return hr;
}

/* ---- IUnknown, every kind ---- */
static HRESULT WINAPI px_QueryInterface(IUnknown *self, REFIID id, void **out)
{
    px_t *p = (px_t *)self;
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
    ULONG n = p->real->lpVtbl->Release(p->real);
    if (n == 0) px_free(p);
    return n;
}
/* GetDevice (slot 3 on resources/volumes/state blocks/decls/shaders/queries, 8 on swap chains) */
static HRESULT WINAPI px_GetDevice(IUnknown *self, IDirect3DDevice9 **out)
{
    px_t *p = (px_t *)self;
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
    SELF(IDirect3DTexture9);
    HRESULT hr = IDirect3DTexture9_GetSurfaceLevel(r, l, out);
    WRAP_OUT(out, K_SURF, (px_t *)self, 0);
    return hr;
}
static HRESULT WINAPI cube_GetCubeMapSurface(IDirect3DCubeTexture9 *self, D3DCUBEMAP_FACES f, UINT l, IDirect3DSurface9 **out)
{
    SELF(IDirect3DCubeTexture9);
    HRESULT hr = IDirect3DCubeTexture9_GetCubeMapSurface(r, f, l, out);
    WRAP_OUT(out, K_SURF, (px_t *)self, 0);
    return hr;
}
static HRESULT WINAPI voltex_GetVolumeLevel(IDirect3DVolumeTexture9 *self, UINT l, IDirect3DVolume9 **out)
{
    SELF(IDirect3DVolumeTexture9);
    HRESULT hr = IDirect3DVolumeTexture9_GetVolumeLevel(r, l, out);
    WRAP_OUT(out, K_VOL, (px_t *)self, 0);
    return hr;
}

/* ---- swap chain ---- */
static HRESULT WINAPI swap_GetFrontBufferData(IDirect3DSwapChain9 *self, IDirect3DSurface9 *s)
{
    SELF(IDirect3DSwapChain9);
    return IDirect3DSwapChain9_GetFrontBufferData(r, REAL(s));
}
static HRESULT WINAPI swap_GetBackBuffer(IDirect3DSwapChain9 *self, UINT i, D3DBACKBUFFER_TYPE t, IDirect3DSurface9 **out)
{
    SELF(IDirect3DSwapChain9);
    HRESULT hr = IDirect3DSwapChain9_GetBackBuffer(r, i, t, out);
    WRAP_OUT(out, K_SURF, NULL, 0);
    return hr;
}

/* ---- the device ---- */
#define DEV SELF(IDirect3DDevice9)
static HRESULT WINAPI dev_GetDirect3D(IDirect3DDevice9 *self, IDirect3D9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetDirect3D(r, out); WRAP_OUT(out, K_D3D, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateAdditionalSwapChain(IDirect3DDevice9 *self, D3DPRESENT_PARAMETERS *pp, IDirect3DSwapChain9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateAdditionalSwapChain(r, pp, out); WRAP_OUT(out, K_SWAP, NULL, 1); return hr; }
static HRESULT WINAPI dev_GetSwapChain(IDirect3DDevice9 *self, UINT i, IDirect3DSwapChain9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetSwapChain(r, i, out); WRAP_OUT(out, K_SWAP, NULL, 0); return hr; }
static HRESULT WINAPI dev_GetBackBuffer(IDirect3DDevice9 *self, UINT sc, UINT i, D3DBACKBUFFER_TYPE t, IDirect3DSurface9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetBackBuffer(r, sc, i, t, out); WRAP_OUT(out, K_SURF, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateTexture(IDirect3DDevice9 *self, UINT w, UINT h, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DTexture9 **out, HANDLE *sh)
{
    DEV; uint32_t ret = g_last_ret;
    HRESULT hr = IDirect3DDevice9_CreateTexture(r, w, h, lv, u, f, pl, out, sh); WRAP_OUT(out, K_TEX, NULL, 1);
    (void)ret;   /* created through the generic helper 0x401230: the movie's texture is flagged at its lock (px_log) */
    return hr;
}
static HRESULT WINAPI dev_CreateVolumeTexture(IDirect3DDevice9 *self, UINT w, UINT h, UINT d, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DVolumeTexture9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateVolumeTexture(r, w, h, d, lv, u, f, pl, out, sh); WRAP_OUT(out, K_VOLTEX, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateCubeTexture(IDirect3DDevice9 *self, UINT e, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DCubeTexture9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateCubeTexture(r, e, lv, u, f, pl, out, sh); WRAP_OUT(out, K_CUBE, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateVertexBuffer(IDirect3DDevice9 *self, UINT n, DWORD u, DWORD fvf, D3DPOOL pl, IDirect3DVertexBuffer9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateVertexBuffer(r, n, u, fvf, pl, out, sh); WRAP_OUT(out, K_VB, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateIndexBuffer(IDirect3DDevice9 *self, UINT n, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DIndexBuffer9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateIndexBuffer(r, n, u, f, pl, out, sh); WRAP_OUT(out, K_IB, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateRenderTarget(IDirect3DDevice9 *self, UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD q, BOOL lk, IDirect3DSurface9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateRenderTarget(r, w, h, f, ms, q, lk, out, sh); WRAP_OUT(out, K_SURF, NULL, 1); return hr; }
static HRESULT WINAPI dev_CreateDepthStencilSurface(IDirect3DDevice9 *self, UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD q, BOOL dc, IDirect3DSurface9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateDepthStencilSurface(r, w, h, f, ms, q, dc, out, sh); WRAP_OUT(out, K_SURF, NULL, 1); return hr; }
static HRESULT WINAPI dev_UpdateSurface(IDirect3DDevice9 *self, IDirect3DSurface9 *s, const RECT *sr, IDirect3DSurface9 *d, const POINT *pt)
{ DEV; return IDirect3DDevice9_UpdateSurface(r, REAL(s), sr, REAL(d), pt); }
static HRESULT WINAPI dev_UpdateTexture(IDirect3DDevice9 *self, IDirect3DBaseTexture9 *s, IDirect3DBaseTexture9 *d)
{ DEV; return IDirect3DDevice9_UpdateTexture(r, REAL(s), REAL(d)); }
static HRESULT WINAPI dev_GetRenderTargetData(IDirect3DDevice9 *self, IDirect3DSurface9 *s, IDirect3DSurface9 *d)
{ DEV; return IDirect3DDevice9_GetRenderTargetData(r, REAL(s), REAL(d)); }
/* the front buffer = the desktop (other windows, the box's own screen): never retail's input outside the product — the
 * screenshot 0x430410's copy reads black (as the headless device's), so its pixels (its Image32 block, the hand-off to
 * config.exe) are a function of nothing but retail's own sizes */
static HRESULT WINAPI dev_GetFrontBufferData(IDirect3DDevice9 *self, UINT sc, IDirect3DSurface9 *d)
{
    DEV;
    if (O.live) return IDirect3DDevice9_GetFrontBufferData(r, sc, REAL(d));
    IDirect3DSurface9 *rd = d ? (IDirect3DSurface9 *)REAL(d) : NULL;
    D3DSURFACE_DESC sd; D3DLOCKED_RECT lr;
    if (!rd || IDirect3DSurface9_GetDesc(rd, &sd) != D3D_OK || IDirect3DSurface9_LockRect(rd, &lr, NULL, 0) != D3D_OK) return D3DERR_INVALIDCALL;
    for (UINT y = 0; y < sd.Height; y++) memset((uint8_t *)lr.pBits + (size_t)y * (size_t)lr.Pitch, 0, (size_t)sd.Width * 4u);
    IDirect3DSurface9_UnlockRect(rd);
    (void)r;
    rh_log("d3dpx: GetFrontBufferData(%u) → black %ux%u (frame %u)\n", sc, sd.Width, sd.Height, g_frame);
    return D3D_OK;
}
/* --draw-near N: the four Draw* calls, Clear, StretchRect and Present end here (S_OK, already logged and hashed) unless a
 * --shot-at comes within N frames: a picture of frame 30,000 costs the last N frames of software rendering, not all. What a
 * frame keeps from an older one (a menu's captured background) is black when the capture lies before that window. */
int rh_draw_near(void)
{
    if (!O.draw_near || O.shot_every) return 1;
    for (int i = 0; i < O.n_shot; i++) {
        uint32_t at = O.shot_at[i] == 0xffffffffu ? O.frames : O.shot_at[i];
        if (g_frame <= at + 1 && at - g_frame + 1 <= O.draw_near) return 1;
    }
    return 0;
}
static HRESULT WINAPI dev_StretchRect(IDirect3DDevice9 *self, IDirect3DSurface9 *s, const RECT *sr, IDirect3DSurface9 *d, const RECT *dr, D3DTEXTUREFILTERTYPE ft)
{ DEV; return rh_draw_near() ? IDirect3DDevice9_StretchRect(r, REAL(s), sr, REAL(d), dr, ft) : S_OK; }
static HRESULT WINAPI dev_ColorFill(IDirect3DDevice9 *self, IDirect3DSurface9 *s, const RECT *rc, D3DCOLOR c)
{ DEV; return IDirect3DDevice9_ColorFill(r, REAL(s), rc, c); }
static HRESULT WINAPI dev_CreateOffscreenPlainSurface(IDirect3DDevice9 *self, UINT w, UINT h, D3DFORMAT f, D3DPOOL pl, IDirect3DSurface9 **out, HANDLE *sh)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateOffscreenPlainSurface(r, w, h, f, pl, out, sh); WRAP_OUT(out, K_SURF, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetRenderTarget(IDirect3DDevice9 *self, DWORD i, IDirect3DSurface9 *s)
{ DEV; return IDirect3DDevice9_SetRenderTarget(r, i, REAL(s)); }
static HRESULT WINAPI dev_GetRenderTarget(IDirect3DDevice9 *self, DWORD i, IDirect3DSurface9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetRenderTarget(r, i, out); WRAP_OUT(out, K_SURF, NULL, 0); return hr; }
static HRESULT WINAPI dev_SetDepthStencilSurface(IDirect3DDevice9 *self, IDirect3DSurface9 *s)
{ DEV; return IDirect3DDevice9_SetDepthStencilSurface(r, REAL(s)); }
static HRESULT WINAPI dev_GetDepthStencilSurface(IDirect3DDevice9 *self, IDirect3DSurface9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetDepthStencilSurface(r, out); WRAP_OUT(out, K_SURF, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateStateBlock(IDirect3DDevice9 *self, D3DSTATEBLOCKTYPE t, IDirect3DStateBlock9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateStateBlock(r, t, out); WRAP_OUT(out, K_SB, NULL, 1); return hr; }
static HRESULT WINAPI dev_EndStateBlock(IDirect3DDevice9 *self, IDirect3DStateBlock9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_EndStateBlock(r, out); WRAP_OUT(out, K_SB, NULL, 1); return hr; }
static HRESULT WINAPI dev_GetTexture(IDirect3DDevice9 *self, DWORD st, IDirect3DBaseTexture9 **out)
{
    DEV;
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
{ DEV; return IDirect3DDevice9_SetTexture(r, st, REAL(t)); }
static HRESULT WINAPI dev_ProcessVertices(IDirect3DDevice9 *self, UINT si, UINT di, UINT n, IDirect3DVertexBuffer9 *d, IDirect3DVertexDeclaration9 *decl, DWORD fl)
{ DEV; return IDirect3DDevice9_ProcessVertices(r, si, di, n, REAL(d), REAL(decl), fl); }
static HRESULT WINAPI dev_CreateVertexDeclaration(IDirect3DDevice9 *self, const D3DVERTEXELEMENT9 *e, IDirect3DVertexDeclaration9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateVertexDeclaration(r, e, out); WRAP_OUT(out, K_DECL, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetVertexDeclaration(IDirect3DDevice9 *self, IDirect3DVertexDeclaration9 *d)
{ DEV; return IDirect3DDevice9_SetVertexDeclaration(r, REAL(d)); }
static HRESULT WINAPI dev_GetVertexDeclaration(IDirect3DDevice9 *self, IDirect3DVertexDeclaration9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetVertexDeclaration(r, out); WRAP_OUT(out, K_DECL, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateVertexShader(IDirect3DDevice9 *self, const DWORD *fn, IDirect3DVertexShader9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_CreateVertexShader(r, fn, out); WRAP_OUT(out, K_VS, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetVertexShader(IDirect3DDevice9 *self, IDirect3DVertexShader9 *s)
{ DEV; return IDirect3DDevice9_SetVertexShader(r, REAL(s)); }
static HRESULT WINAPI dev_GetVertexShader(IDirect3DDevice9 *self, IDirect3DVertexShader9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetVertexShader(r, out); WRAP_OUT(out, K_VS, NULL, 0); return hr; }
static HRESULT WINAPI dev_SetStreamSource(IDirect3DDevice9 *self, UINT n, IDirect3DVertexBuffer9 *vb, UINT off, UINT stride)
{ DEV; return IDirect3DDevice9_SetStreamSource(r, n, REAL(vb), off, stride); }
static HRESULT WINAPI dev_GetStreamSource(IDirect3DDevice9 *self, UINT n, IDirect3DVertexBuffer9 **out, UINT *off, UINT *stride)
{ DEV; HRESULT hr = IDirect3DDevice9_GetStreamSource(r, n, out, off, stride); WRAP_OUT(out, K_VB, NULL, 0); return hr; }
static HRESULT WINAPI dev_SetIndices(IDirect3DDevice9 *self, IDirect3DIndexBuffer9 *ib)
{ DEV; return IDirect3DDevice9_SetIndices(r, REAL(ib)); }
static HRESULT WINAPI dev_GetIndices(IDirect3DDevice9 *self, IDirect3DIndexBuffer9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetIndices(r, out); WRAP_OUT(out, K_IB, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreatePixelShader(IDirect3DDevice9 *self, const DWORD *fn, IDirect3DPixelShader9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_CreatePixelShader(r, fn, out); WRAP_OUT(out, K_PS, NULL, 1); return hr; }
static HRESULT WINAPI dev_SetPixelShader(IDirect3DDevice9 *self, IDirect3DPixelShader9 *s)
{ DEV; return IDirect3DDevice9_SetPixelShader(r, REAL(s)); }
static HRESULT WINAPI dev_GetPixelShader(IDirect3DDevice9 *self, IDirect3DPixelShader9 **out)
{ DEV; HRESULT hr = IDirect3DDevice9_GetPixelShader(r, out); WRAP_OUT(out, K_PS, NULL, 0); return hr; }
static HRESULT WINAPI dev_CreateQuery(IDirect3DDevice9 *self, D3DQUERYTYPE t, IDirect3DQuery9 **out)
{
    DEV;
    HRESULT hr = IDirect3DDevice9_CreateQuery(r, t, out);
    WRAP_OUT(out, K_QUERY, NULL, 1);   /* out == NULL: a support probe, nothing created */
    return hr;
}

/* ---- the drawing calls under --draw-near (rh_draw_near) ---- */
static HRESULT WINAPI dev_DrawPrimitive(IDirect3DDevice9 *self, D3DPRIMITIVETYPE t, UINT v, UINT n)
{ DEV; return rh_draw_near() ? IDirect3DDevice9_DrawPrimitive(r, t, v, n) : S_OK; }
static HRESULT WINAPI dev_DrawIndexedPrimitive(IDirect3DDevice9 *self, D3DPRIMITIVETYPE t, INT b, UINT lo, UINT nv, UINT si, UINT n)
{ DEV; return rh_draw_near() ? IDirect3DDevice9_DrawIndexedPrimitive(r, t, b, lo, nv, si, n) : S_OK; }
static HRESULT WINAPI dev_DrawPrimitiveUP(IDirect3DDevice9 *self, D3DPRIMITIVETYPE t, UINT n, const void *v, UINT st)
{ DEV; return rh_draw_near() ? IDirect3DDevice9_DrawPrimitiveUP(r, t, n, v, st) : S_OK; }
static HRESULT WINAPI dev_DrawIndexedPrimitiveUP(IDirect3DDevice9 *self, D3DPRIMITIVETYPE t, UINT lo, UINT nv, UINT n, const void *ix, D3DFORMAT f, const void *v, UINT st)
{ DEV; return rh_draw_near() ? IDirect3DDevice9_DrawIndexedPrimitiveUP(r, t, lo, nv, n, ix, f, v, st) : S_OK; }

static HRESULT WINAPI dev_Clear(IDirect3DDevice9 *self, DWORD n, const D3DRECT *rc, DWORD fl, D3DCOLOR col, float z, DWORD st)
{ DEV; return rh_draw_near() ? IDirect3DDevice9_Clear(r, n, rc, fl, col, z, st) : S_OK; }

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

/* ---- vtables: per (kind, slot) a logging thunk → the forwarder or a C wrapper ----
 * Called on retail's main stack [RETAIL_LO, RETAIL_HI), the thunk moves the call onto the system
 * stack (rh_scrub.c's, free whenever retail runs): it copies this + the slot's arguments below
 * D3D_TOP, runs px_log and the target there, and returns to retail with `ret 4·(1+n)` — d3d9.dll
 * never touches retail's stack (retail reads uninitialized stack: a frame-1 vertex buffer upload
 * carried d3d9's garbage, different every run). Called anywhere else (a WndProc callback during
 * an external call, already on the system stack) it runs direct.
 *   switched:  copy; esp = D3D_TOP-4·m; push retail_esp; push id; call px_log; add esp,8;
 *              call [target]; esp = saved; ret 4·m
 *   direct:    push esp; push id; call px_log; add esp, 8; jmp [target]
 *   forwarder: this = proxy->real; jmp [real vtbl + 4s]          (any stdcall signature) */
#define SWITCH_LO 0x58700000u      /* = rh_scrub.c SYS_TOP: retail's stack and the hook stack switch */
#define RETAIL_HI 0x59000000u
#define D3D_TOP   0x586fff00u      /* just below rh_scrub.c's SYS_TOP − its argument block */
static volatile uint32_t g_sv_esp;   /* retail ESP while a switched call runs (0 = none) */
static uint8_t *e32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return p + 4; }
/* ---- IDirect3D9: the adapter's mode list and desktop mode answered from the reference machine (rh_dev_ref.h), real
 * device or not. Measured 2026-11-19: the real driver's X8R8G8B8 mode count doubled (140 → 280) on some runs — the
 * monitor's state, not retail's — moving frame 0 of the D3D stream (the enumeration 0x4f0500 runs every mode). Host
 * state retail sees is pinned, like CPUID (headless-devices.md §1). ---- */
static UINT WINAPI d3d_GetAdapterModeCount(IDirect3D9 *self, UINT ad, D3DFORMAT f) { (void)self; return rh_dev_ref_mode_count(ad, (uint32_t)f); }
static HRESULT WINAPI d3d_EnumAdapterModes(IDirect3D9 *self, UINT ad, D3DFORMAT f, UINT m, D3DDISPLAYMODE *o)
{ (void)self; return (HRESULT)rh_dev_ref_enum_mode(ad, (uint32_t)f, m, o); }
static HRESULT WINAPI d3d_GetAdapterDisplayMode(IDirect3D9 *self, UINT ad, D3DDISPLAYMODE *o) { (void)self; return (HRESULT)rh_dev_ref_display_mode(ad, o); }

static void build_vtables(void)
{
    size_t span = (size_t)K_N * 128 * 160;
    uint8_t *code = VirtualAlloc(NULL, span, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!code) rh_fatal("d3dpx: no thunk page");
    for (int k = 0; k < K_N; k++)
        for (int s = 0; s < KSLOTS[k]; s++) {
            uint8_t *f = code + (k * 128 + s) * 160, *p = f + 32;
            g_target[k][s] = f;
            *f++ = 0x8B; *f++ = 0x44; *f++ = 0x24; *f++ = 0x04;                                     /* mov eax,[esp+4] */
            *f++ = 0x8B; *f++ = 0x40; *f++ = 0x04;                                                  /* mov eax,[eax+4] */
            *f++ = 0x89; *f++ = 0x44; *f++ = 0x24; *f++ = 0x04;                                     /* mov [esp+4],eax */
            *f++ = 0x8B; *f++ = 0x08;                                                               /* mov ecx,[eax]   */
            *f++ = 0xFF; *f++ = 0xA1; e32(f, (uint32_t)(4 * s));                                    /* jmp [ecx+4s]    */
            g_vt[k][s] = p;
            uint32_t m = 1u + D3DTAB_ARGS[k][s], base = D3D_TOP - 4 * m, id = (uint32_t)(k << 8 | s);
            uint8_t *j1, *j2, *loop;
            *p++ = 0x81; *p++ = 0xFC; p = e32(p, SWITCH_LO); *p++ = 0x72; j1 = p++;               /* cmp esp,LO; jb direct */
            *p++ = 0x81; *p++ = 0xFC; p = e32(p, RETAIL_HI); *p++ = 0x73; j2 = p++;               /* cmp esp,HI; jae direct */
            *p++ = 0x89; *p++ = 0xE0;                                                               /* mov eax,esp */
            *p++ = 0xA3; p = e32(p, (uint32_t)(uintptr_t)&g_sv_esp);                                /* mov [sv],eax */
            *p++ = 0xB9; p = e32(p, m);                                                             /* mov ecx,m */
            loop = p;
            *p++ = 0x8B; *p++ = 0x14; *p++ = 0x88;                                                  /* mov edx,[eax+ecx*4] */
            *p++ = 0x89; *p++ = 0x14; *p++ = 0x8D; p = e32(p, base - 4);                            /* mov [ecx*4+base-4],edx */
            *p++ = 0x49;                                                                            /* dec ecx */
            *p++ = 0x75; *p = (uint8_t)(loop - (p + 1)); p++;                                       /* jnz loop */
            *p++ = 0xBC; p = e32(p, base);                                                          /* mov esp,base */
            *p++ = 0x50;                                                                            /* push eax */
            *p++ = 0x68; p = e32(p, id);                                                            /* push id */
            *p++ = 0xE8; p = e32(p, (uint32_t)(uintptr_t)px_log - ((uint32_t)(uintptr_t)p + 4));  /* call px_log */
            *p++ = 0x83; *p++ = 0xC4; *p++ = 0x08;                                                  /* add esp,8 */
            *p++ = 0xFF; *p++ = 0x15; p = e32(p, (uint32_t)(uintptr_t)&g_target[k][s]);           /* call [target] */
            *p++ = 0x8B; *p++ = 0x25; p = e32(p, (uint32_t)(uintptr_t)&g_sv_esp);                  /* mov esp,[sv] */
            *p++ = 0xC7; *p++ = 0x05; p = e32(p, (uint32_t)(uintptr_t)&g_sv_esp); p = e32(p, 0);   /* mov dword [sv],0 */
            *p++ = 0xC2; *p++ = (uint8_t)(4 * m); *p++ = (uint8_t)((4 * m) >> 8);                   /* ret 4m */
            *j1 = (uint8_t)(p - (j1 + 1)); *j2 = (uint8_t)(p - (j2 + 1));
            *p++ = 0x54;                                                                            /* direct: push esp */
            *p++ = 0x68; p = e32(p, id);                                                            /* push id */
            *p++ = 0xE8; p = e32(p, (uint32_t)(uintptr_t)px_log - ((uint32_t)(uintptr_t)p + 4));  /* call px_log */
            *p++ = 0x83; *p++ = 0xC4; *p++ = 0x08;                                                  /* add esp,8 */
            *p++ = 0xFF; *p++ = 0x25; p = e32(p, (uint32_t)(uintptr_t)&g_target[k][s]);           /* jmp [target] */
            if (p > code + (k * 128 + s) * 160 + 160) rh_fatal("d3dpx: thunk overflow");
        }
    FlushInstructionCache(GetCurrentProcess(), code, span);
    for (int k = 0; k < K_N; k++) { g_target[k][0] = (void *)px_QueryInterface; g_target[k][2] = (void *)px_Release; }
    for (int k = K_TEX; k <= K_QUERY; k++) g_target[k][3] = (void *)px_GetDevice;   /* resources, volume, sb, decl, shaders, query */
    g_target[K_SWAP][8] = (void *)px_GetDevice;
    g_target[K_SURF][11] = (void *)px_GetContainer;
    g_target[K_VOL][7] = (void *)px_GetContainer;
    g_target[K_TEX][18] = (void *)tex_GetSurfaceLevel;
    g_target[K_CUBE][18] = (void *)cube_GetCubeMapSurface;
    g_target[K_VOLTEX][18] = (void *)voltex_GetVolumeLevel;
    g_target[K_SWAP][4] = (void *)swap_GetFrontBufferData;
    g_target[K_SWAP][5] = (void *)swap_GetBackBuffer;
    g_target[K_VB][11] = (void *)buf_Lock;
    g_target[K_IB][11] = (void *)buf_Lock;
    g_target[K_TEX][19] = (void *)tex_LockRect;
    g_target[K_SURF][13] = (void *)surf_LockRect;
    if (!O.d3d_probe) {   /* (the probe measures the real answers) */
        g_target[K_D3D][6] = (void *)d3d_GetAdapterModeCount;
        g_target[K_D3D][7] = (void *)d3d_EnumAdapterModes;
        g_target[K_D3D][8] = (void *)d3d_GetAdapterDisplayMode;
    }
    void **d = g_target[K_DEV];
    d[6] = dev_GetDirect3D; d[13] = dev_CreateAdditionalSwapChain; d[14] = dev_GetSwapChain; d[18] = dev_GetBackBuffer;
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
    if (O.draw_near) { d[81] = dev_DrawPrimitive; d[82] = dev_DrawIndexedPrimitive; d[83] = dev_DrawPrimitiveUP; d[84] = dev_DrawIndexedPrimitiveUP; d[43] = dev_Clear; }
}

/* early in main (before DLLs can land there): the fixed proxy region */
int rh_d3dpx_reserve(void)
{
    if (O.no_d3dpx) return 0;
    g_px = VirtualAlloc((void *)(uintptr_t)PX_LO, PX_SZ, MEM_RESERVE | MEM_COMMIT | rh_ww(), PAGE_READWRITE);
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
    char path[MAX_PATH];
    if (O.d3d_stream) {
        snprintf(path, sizeof path, "%s\\d3d_stream.txt", O.rundir);
        if (!(g_stream_f = fopen(path, "w"))) rh_fatal("d3dpx: cannot write %s", path);
        g_cap = 1;
    }
    if (O.d3d_log) {
        snprintf(path, sizeof path, "%s\\d3d_log.txt", O.rundir);
        if (!(g_log_f = fopen(path, "w"))) rh_fatal("d3dpx: cannot write %s", path);
        g_cap = 1;
    }
    g_on = 1;
}
/* RESULT: the hash of every completed frame's stream (0 = not capturing) */
uint64_t rh_d3dpx_stream_hash(void) { return g_cap ? g_total : 0; }
/* rh_d3d.c Direct3DCreate9 / CreateDevice: what retail gets */
void *rh_d3dpx_d3d(void *real)
{
    if (!g_on || !real) return real;
    return wrap(real, K_D3D, NULL, 1);
}
/* the retail ESP a switched call (here: Present → the frame hook) left behind; 0 = none */
uint32_t rh_d3dpx_retail_esp(void) { return g_sv_esp; }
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
    for (int k = 0; k < K_N; k++) {
        char c[4096]; size_t q = 0; c[0] = 0;
        for (int s = 0; s < KSLOTS[k]; s++)
            if (g_cnt[k][s] && q < sizeof c - 64) q += snprintf(c + q, sizeof c - q, " %s:%u", D3DTAB_NAME[k][s], g_cnt[k][s]);
        if (q) rh_log("d3dpx: %s calls%s\n", KNAME[k], c);
    }
    if (g_stream_f) fclose(g_stream_f);
    if (g_log_f) fclose(g_log_f);
    g_stream_f = g_log_f = NULL;
}

/* rh_snap.c: the proxy region is tracked memory; the allocator's and the stream's host variables are blocks */
int rh_d3dpx_range(uint32_t *lo, uint32_t *hi) { if (!g_px) return 0; *lo = PX_LO; *hi = PX_LO + PX_SZ; return 1; }
void rh_d3dpx_snapreg(void)
{
    rh_snap_register("px_top", &g_px_top, sizeof g_px_top); rh_snap_register("px_free", &g_px_free, sizeof g_px_free);
    rh_snap_register("px_live", &g_px_live, sizeof g_px_live); rh_snap_register("px_hi", &g_px_hi, sizeof g_px_hi);
    rh_snap_register("px_serial", &g_px_serial, sizeof g_px_serial); rh_snap_register("px_made", g_made, sizeof g_made);
    rh_snap_register("px_freed", g_freed, sizeof g_freed); rh_snap_register("px_fh", &g_fh, sizeof g_fh);
    rh_snap_register("px_total", &g_total, sizeof g_total); rh_snap_register("px_fcalls", &g_fcalls, sizeof g_fcalls);
    rh_snap_register("px_sv_esp", (void *)&g_sv_esp, sizeof g_sv_esp); rh_snap_register("px_devpx", &g_devpx, sizeof g_devpx);
    rh_snap_register("px_lock", g_lock, sizeof g_lock);              /* a buffer locked before a shadowed call and unlocked in it */
}
