/* rh_dev.c — --headless: a Direct3D 9 that renders nothing, under the fixed-address proxies (rh_d3dpx.c).
 *
 * Retail never sees a d3d9.dll pointer: every object it holds is a proxy at a fixed VA that forwards to `real`.
 * Headless, `real` is one of these fakes, so swapping the device changes no value retail can observe — as long as
 * every answer the fake gives equals the real device's:
 *   - adapter / device queries (caps, modes, formats, multisample, texture memory) = the reference machine's,
 *     measured by --d3d-probe on the Windows box (rh_dev_ref.h, gen_dev_ref.py); a query the table lacks is
 *     logged ("dev: ref miss") and answered D3DERR_NOTAVAILABLE / fatal for the non-Check queries;
 *   - resources are real memory (textures, surfaces, VB / IB): retail and D3DX read their own writes back; Lock
 *     pitches follow the measured rule (pitch_of);
 *   - state setters store, getters return what was set; draws, Clear, Present are no-ops;
 *   - reference counts behave like the runtime's (the proxy layer frees a proxy when Release returns 0, and proxy
 *     slots are reused LIFO: a different count would move retail-visible proxy addresses);
 *   - CreateDevice without D3DCREATE_FPU_PRESERVE leaves the thread's x87 at 0x007F (engine quirk #5).
 * Every object lives in the DEV region [RH_DEV_LO, RH_DEV_HI) (deterministic allocator, metadata in-band: a
 * savestate copies it like any memory). Method tables: per (kind, slot) a generated counting stub returning S_OK
 * with the right stdcall pop (rh_d3dtab.h's argument counts); the ones written here replace them; "dev: defaulted"
 * at exit lists the stubs that ran. The real d3d9.dll is never asked for anything. */
#define CINTERFACE
#define COBJMACROS
#include "rhost.h"
#include <d3d9.h>
#include "rh_d3dk.h"
#include "rh_d3dtab.h"
#include "rh_dev_ref.h"

/* ================= DEV region: deterministic allocator, metadata in-band (openrecet's / OpenSummoners' rh_dev.c) ================= */
#define DEV_MAGIC 0x56454452u   /* "RDEV" */
#define DEV_NCLS 48
typedef struct { uint32_t magic, top, live, bytes, nalloc, nfree, bigfree, peak; uint32_t fl[DEV_NCLS]; } devhdr_t;
typedef struct { uint32_t cap, cls, magic, req; } dblk_t;
typedef struct { uint32_t next, size; } dspan_t;
#define DH ((devhdr_t *)(uintptr_t)RH_DEV_LO)
#define DBLK_LIVE 0xD0B10C4Bu
#define DCLS_BIG 0xFFFFu
static uint32_t g_dev_committed;
void __attribute__((weak)) rh_dev_committed_hook(uint32_t lo, uint32_t hi) { (void)lo; (void)hi; }   /* rh_snap.c: pages committed */

static void dev_commit(uint32_t top)
{
    if (top <= g_dev_committed) return;
    uint32_t want = (top + 0xfffffu) & ~0xfffffu;
    if (want > RH_DEV_HI) rh_fatal("rh_dev: DEV region exhausted (top %08x, %u MB live)", top, DH->bytes >> 20);
    if (!VirtualAlloc((void *)(uintptr_t)g_dev_committed, want - g_dev_committed, MEM_COMMIT, PAGE_READWRITE))
        rh_fatal("rh_dev: commit %08x..%08x failed (err %lu)", g_dev_committed, want, GetLastError());
    rh_dev_committed_hook(g_dev_committed, want);
    g_dev_committed = want;
}
static uint32_t dev_bump(uint32_t sz) { uint32_t p = DH->top; dev_commit(p + sz); DH->top = p + sz; return p; }
static uint32_t dev_class(uint32_t n, uint32_t *cap)
{
    if (n <= 256) { uint32_t c = n ? (n + 15u) & ~15u : 16u; *cap = c; return c / 16u - 1u; }
    int k = 31 - __builtin_clz(n - 1);
    uint32_t step = 1u << (k - 2), c = (n + step - 1) & ~(step - 1);
    *cap = c;
    return 16u + (uint32_t)(k - 8) * 4u + (c / step - 5u);
}
static void *dev_alloc(uint32_t n)
{
    dblk_t *b;
    if (n <= 0x10000u) {
        uint32_t cap, cls = dev_class(n, &cap), p = DH->fl[cls];
        if (p) { b = (dblk_t *)(uintptr_t)p; DH->fl[cls] = *(uint32_t *)(b + 1); }
        else { b = (dblk_t *)(uintptr_t)dev_bump(cap + sizeof *b); b->cap = cap; b->cls = cls; }
    } else {
        uint32_t chunk = (n + sizeof *b + 0xfffu) & ~0xfffu, *link = &DH->bigfree, p = 0;
        for (uint32_t s = *link; s; link = &((dspan_t *)(uintptr_t)s)->next, s = *link) {
            dspan_t *sp = (dspan_t *)(uintptr_t)s;
            if (sp->size < chunk) continue;
            if (sp->size == chunk) *link = sp->next;
            else { dspan_t *rest = (dspan_t *)(uintptr_t)(s + chunk); rest->next = sp->next; rest->size = sp->size - chunk; *link = s + chunk; }
            p = s; break;
        }
        if (!p) p = dev_bump(chunk);
        b = (dblk_t *)(uintptr_t)p; b->cap = chunk - sizeof *b; b->cls = DCLS_BIG;
    }
    b->magic = DBLK_LIVE; b->req = n;
    memset(b + 1, 0, b->cap);
    DH->live++; DH->bytes += b->cap; DH->nalloc++;
    if (DH->bytes > DH->peak) DH->peak = DH->bytes;
    return b + 1;
}
static void dev_free(void *ptr)
{
    if (!ptr) return;
    dblk_t *b = (dblk_t *)ptr - 1;
    if (b->magic != DBLK_LIVE) { rh_log("rh_dev: free of a dead block %p (f%u)\n", ptr, g_frame); return; }
    b->magic = 0; DH->live--; DH->bytes -= b->cap; DH->nfree++;
    if (b->cls != DCLS_BIG) { *(uint32_t *)(b + 1) = DH->fl[b->cls]; DH->fl[b->cls] = (uint32_t)(uintptr_t)b; return; }
    uint32_t lo = (uint32_t)(uintptr_t)b, sz = b->cap + sizeof *b, *link = &DH->bigfree, prev = 0;
    while (*link && *link < lo) { prev = *link; link = &((dspan_t *)(uintptr_t)*link)->next; }
    dspan_t *n = (dspan_t *)(uintptr_t)lo; n->next = *link; n->size = sz; *link = lo;
    if (n->next && lo + n->size == n->next) { dspan_t *r = (dspan_t *)(uintptr_t)n->next; n->size += r->size; n->next = r->next; }
    if (prev) { dspan_t *l = (dspan_t *)(uintptr_t)prev; if (prev + l->size == lo) { l->size += n->size; l->next = n->next; } }
}
void *rh_dev_alloc(uint32_t n) { return dev_alloc(n); }   /* rh_dev_movie.c */
void rh_dev_free(void *p) { dev_free(p); }
int rh_dev_range(uint32_t *lo, uint32_t *hi)
{
    if (!O.headless || !g_dev_committed) return 0;
    *lo = RH_DEV_LO; *hi = g_dev_committed;   /* the whole committed span (objects bumped past an anchor's top) */
    return 1;
}
int rh_dev_reserve(void)
{
    if (!O.headless && !O.fake_movie) return 0;
    if (VirtualAlloc((void *)(uintptr_t)RH_DEV_LO, RH_DEV_HI - RH_DEV_LO, MEM_RESERVE | rh_ww(), PAGE_READWRITE) != (void *)(uintptr_t)RH_DEV_LO) return -1;
    g_dev_committed = RH_DEV_LO;
    dev_commit(RH_DEV_LO + 0x1000);
    DH->magic = DEV_MAGIC; DH->top = RH_DEV_LO + 0x1000;
    return 0;
}

/* ================= objects ================= */
typedef struct fobj {
    void **vtbl;
    uint32_t ref;              /* the public count (child surfaces forward theirs to the container) */
    uint32_t bind;             /* device bindings holding it (the object outlives a 0 public count while bound) */
    uint16_t kind;
    uint8_t dead;              /* public count reached 0 (memory goes when bind is 0 too) */
    uint8_t implicit;          /* the device's own (swap chain + back buffer, auto depth-stencil): public count 0 while retail
                                  holds none, and 0 does not end it — only the device replacing it (Reset) */
    uint32_t px;               /* the proxy (rh_d3dpx.c: index + 1) — the real → proxy map, kept in the object */
    struct fobj *container;    /* level surface → its texture; back buffer → its swap chain */
} fobj_t;

typedef struct { fobj_t h; D3DSURFACE_DESC d; uint32_t pitch, bytes, level, face; uint8_t *bits; uint32_t lockn; HDC dc; } fsurf_t;
#define MAXLV 16
typedef struct { fobj_t h; uint32_t w, h_, d, levels, usage, lod, prio, filter; D3DFORMAT fmt; D3DPOOL pool; fsurf_t *lv[6 * MAXLV]; } ftex_t;
typedef struct { fobj_t h; uint32_t size, usage, fvf, fmt, pool; uint8_t *bits; } fbuf_t;
typedef struct { fobj_t h; uint32_t n; uint8_t *data; } fblob_t;   /* shaders (tokens), vertex declarations (elements) */
typedef struct { fobj_t h; uint32_t type, issued; } fquery_t;
typedef struct { fobj_t h; uint32_t type; } fsb_t;
typedef struct { fobj_t h; struct fdev *dev; D3DPRESENT_PARAMETERS pp; fsurf_t *bb; } fswap_t;
typedef struct { fobj_t h; } fd3d_t;

#define NRS 256
#define NTS 8
#define NSAMP 20
typedef struct fdev {
    fobj_t h;
    fd3d_t *d3d;
    D3DDEVICE_CREATION_PARAMETERS cp;
    fswap_t *swap;
    fsurf_t *ds_auto;
    uint32_t rs[NRS], tss[NTS][33], ss[NSAMP][14];
    D3DMATRIX xf[512];   /* D3DTS: 2 view, 3 projection, 16..23 texture, 256..511 world */
    D3DVIEWPORT9 vp; D3DMATERIAL9 mat; float clip[6][4]; RECT scissor; D3DCLIPSTATUS9 cs; float npatch;
    D3DLIGHT9 light[32]; uint32_t light_on[32], light_set[32];
    fobj_t *tex[NSAMP];
    struct { fbuf_t *vb; uint32_t off, stride, freq; } st[16];
    fbuf_t *ib; fblob_t *decl, *vs, *ps; uint32_t fvf;
    fsurf_t *rt[4], *ds;
    float vsf[256][4], psf[224][4]; int32_t vsi[16][4], psi[16][4]; BOOL vsb[16], psb[16];
    D3DGAMMARAMP gamma; uint32_t sw_vp, dialog, cursor;
    int in_scene, recording;
} fdev_t;

static void *g_vt[K_N][128];
static uint32_t g_dflt[K_N][128];      /* calls into each default stub */
static fd3d_t *g_d3d;
static uint32_t g_ref_miss;

static void obj_init(fobj_t *o, int k) { o->vtbl = g_vt[k]; o->ref = 1; o->kind = (uint16_t)k; }
static void obj_destroy(fobj_t *o);
static void obj_maybe_free(fobj_t *o) { if (o->dead && !o->bind) obj_destroy(o); }
static void obj_bind(fobj_t *o) { if (o) o->bind++; }
static void obj_unbind(fobj_t *o) { if (o && o->bind) { o->bind--; obj_maybe_free(o); } }
static void obj_implicit(fobj_t *o) { o->implicit = 1; o->ref = 0; }   /* measured: a real device's Release → 0 */
static void obj_drop(fobj_t *o) { o->implicit = 0; o->dead = !o->ref; obj_unbind(o); }
/* the object a child counts through */
static fobj_t *owner(fobj_t *o) { return o->container ? o->container : o; }

static ULONG WINAPI f_AddRef(fobj_t *o) { o = owner(o); return ++o->ref; }
static ULONG WINAPI f_Release(fobj_t *o)
{
    o = owner(o);
    if (!o->ref) { rh_log("dev: Release of a released %s (f%u)\n", KNAME[o->kind], g_frame); return 0; }
    ULONG n = --o->ref;
    if (!n && !o->implicit) { o->dead = 1; obj_maybe_free(o); }
    return n;
}
static const GUID *const IIDK[K_N] = { &IID_IDirect3DDevice9, &IID_IDirect3DSwapChain9, &IID_IDirect3DTexture9, &IID_IDirect3DCubeTexture9,
    &IID_IDirect3DVolumeTexture9, &IID_IDirect3DSurface9, &IID_IDirect3DVolume9, &IID_IDirect3DVertexBuffer9, &IID_IDirect3DIndexBuffer9,
    &IID_IDirect3DStateBlock9, &IID_IDirect3DVertexDeclaration9, &IID_IDirect3DVertexShader9, &IID_IDirect3DPixelShader9,
    &IID_IDirect3DQuery9, &IID_IDirect3D9 };
static HRESULT WINAPI f_QueryInterface(fobj_t *o, REFIID id, void **out)
{
    if (!out) return E_POINTER;
    int ok = IsEqualGUID(id, &IID_IUnknown) || IsEqualGUID(id, IIDK[o->kind]);
    if (!ok && (o->kind == K_TEX || o->kind == K_CUBE || o->kind == K_VOLTEX))
        ok = IsEqualGUID(id, &IID_IDirect3DBaseTexture9) || IsEqualGUID(id, &IID_IDirect3DResource9);
    if (!ok && (o->kind == K_SURF || o->kind == K_VB || o->kind == K_IB)) ok = IsEqualGUID(id, &IID_IDirect3DResource9);
    if (!ok) { *out = NULL; return E_NOINTERFACE; }
    f_AddRef(o); *out = o;
    return S_OK;
}

/* ---- formats and pitches ---- */
static uint32_t fmt_bpp(D3DFORMAT f, int *blk)
{
    *blk = 0;
    switch ((uint32_t)f) {
    case D3DFMT_DXT1: *blk = 1; return 8;
    case D3DFMT_DXT2: case D3DFMT_DXT3: case D3DFMT_DXT4: case D3DFMT_DXT5: *blk = 1; return 16;
    case D3DFMT_A8R8G8B8: case D3DFMT_X8R8G8B8: case D3DFMT_A8B8G8R8: case D3DFMT_X8B8G8R8: case D3DFMT_A2R10G10B10:
    case D3DFMT_A2B10G10R10: case D3DFMT_G16R16: case D3DFMT_R32F: case D3DFMT_G16R16F: case D3DFMT_D24S8: case D3DFMT_D24X8:
    case D3DFMT_D32: case D3DFMT_D24X4S4: case D3DFMT_D24FS8: case D3DFMT_INDEX32: return 4;
    case D3DFMT_R8G8B8: return 3;
    case D3DFMT_R5G6B5: case D3DFMT_X1R5G5B5: case D3DFMT_A1R5G5B5: case D3DFMT_A4R4G4B4: case D3DFMT_X4R4G4B4: case D3DFMT_A8L8:
    case D3DFMT_L16: case D3DFMT_R16F: case D3DFMT_A8R3G3B2: case D3DFMT_D16: case D3DFMT_D15S1: case D3DFMT_A8P8: case D3DFMT_INDEX16: return 2;
    case D3DFMT_A8: case D3DFMT_L8: case D3DFMT_P8: case D3DFMT_A4L4: case D3DFMT_R3G3B2: return 1;
    case D3DFMT_A16B16G16R16: case D3DFMT_A16B16G16R16F: case D3DFMT_G32R32F: return 8;
    case D3DFMT_A32B32G32R32F: return 16;
    default: return 4;
    }
}
/* the measured pitch (--d3d-probe res.LockRect lines over the corpus): DEV_PITCH_ALIGN in rh_dev_ref.h */
static uint32_t pitch_of(D3DFORMAT f, uint32_t w)
{
    int blk; uint32_t b = fmt_bpp(f, &blk);
    if (blk) return ((w + 3) / 4) * b;
    return (w * b + (DEV_PITCH_ALIGN - 1)) & ~(uint32_t)(DEV_PITCH_ALIGN - 1);
}
static uint32_t rows_of(D3DFORMAT f, uint32_t h) { int blk; fmt_bpp(f, &blk); return blk ? (h + 3) / 4 : h; }

static fsurf_t *surf_new(D3DFORMAT f, uint32_t w, uint32_t h, D3DRESOURCETYPE type, uint32_t usage, D3DPOOL pool, D3DMULTISAMPLE_TYPE ms, uint32_t q)
{
    fsurf_t *s = dev_alloc(sizeof *s);
    obj_init(&s->h, K_SURF);
    s->d.Format = f; s->d.Type = type; s->d.Usage = usage; s->d.Pool = pool; s->d.MultiSampleType = ms; s->d.MultiSampleQuality = q;
    s->d.Width = w; s->d.Height = h;
    s->pitch = pitch_of(f, w); s->bytes = s->pitch * rows_of(f, h);
    s->bits = dev_alloc(s->bytes ? s->bytes : 4);
    return s;
}
static void obj_destroy(fobj_t *o)
{
    switch (o->kind) {
    case K_SURF: { fsurf_t *s = (fsurf_t *)o; dev_free(s->bits); break; }
    case K_TEX: case K_CUBE: case K_VOLTEX: {
        ftex_t *t = (ftex_t *)o;
        for (int i = 0; i < 6 * MAXLV; i++) if (t->lv[i]) obj_destroy(&t->lv[i]->h);
        break; }
    case K_VB: case K_IB: dev_free(((fbuf_t *)o)->bits); break;
    case K_VS: case K_PS: case K_DECL: dev_free(((fblob_t *)o)->data); break;
    case K_SWAP: { fswap_t *w = (fswap_t *)o; if (w->bb) obj_destroy(&w->bb->h); break; }
    default: break;
    }
    o->vtbl = NULL;
    dev_free(o);
}

/* ================= reference answers (rh_dev_ref.h) ================= */
static const devref_t *ref_find(int m, const uint32_t *a, int na)
{
    for (size_t i = 0; i < sizeof DEVREF / sizeof *DEVREF; i++)
        if (DEVREF[i].m == m && DEVREF[i].na == na && !memcmp(DEVREF[i].a, a, (size_t)na * 4)) return &DEVREF[i];
    return NULL;
}
static HRESULT ref_answer(int m, const char *name, const uint32_t *a, int na, void *out, size_t on, int check)
{
    const devref_t *r = ref_find(m, a, na);
    if (!r) {
        g_ref_miss++;
        char b[160]; int o = snprintf(b, sizeof b, "%s", name);
        for (int i = 0; i < na && o < (int)sizeof b - 12; i++) o += snprintf(b + o, sizeof b - o, " %x", a[i]);
        rh_log("dev: ref miss %s (f%u) — not in rh_dev_ref.h: re-probe the reference machine\n", b, g_frame);
        if (check) return D3DERR_NOTAVAILABLE;
        rh_fatal("dev: no reference answer for %s", b);
    }
    if (out && on && r->hr >= 0) { if (r->on != on) rh_fatal("dev: reference %s: %u bytes, want %u", name, r->on, (unsigned)on); memcpy(out, DEVREF_BYTES + r->off, on); }
    return r->hr;
}
#define ARGS(...) uint32_t a_[] = { __VA_ARGS__ }
/* the real-device proxy (rh_d3dpx.c) pins the monitor-dependent adapter queries to the same answers */
uint32_t rh_dev_ref_mode_count(uint32_t ad, uint32_t f)
{ ARGS(ad, f); return (uint32_t)ref_answer(DR_GetAdapterModeCount, "d3d.GetAdapterModeCount", a_, 2, NULL, 0, 0); }
long rh_dev_ref_enum_mode(uint32_t ad, uint32_t f, uint32_t m, void *o)
{ ARGS(ad, f, m); return ref_answer(DR_EnumAdapterModes, "d3d.EnumAdapterModes", a_, 3, o, sizeof(D3DDISPLAYMODE), 0); }
long rh_dev_ref_display_mode(uint32_t ad, void *o)
{ ARGS(ad); return ref_answer(DR_GetAdapterDisplayMode, "d3d.GetAdapterDisplayMode", a_, 1, o, sizeof(D3DDISPLAYMODE), 0); }

/* ---- IDirect3D9 ---- */
static UINT WINAPI d3d_GetAdapterCount(fd3d_t *d) { (void)d; return (UINT)ref_answer(DR_GetAdapterCount, "d3d.GetAdapterCount", NULL, 0, NULL, 0, 0); }
static HRESULT WINAPI d3d_GetAdapterIdentifier(fd3d_t *d, UINT ad, DWORD f, D3DADAPTER_IDENTIFIER9 *o)
{ (void)d; ARGS(ad, f); return ref_answer(DR_GetAdapterIdentifier, "d3d.GetAdapterIdentifier", a_, 2, o, sizeof *o, 0); }
static UINT WINAPI d3d_GetAdapterModeCount(fd3d_t *d, UINT ad, D3DFORMAT f)
{ (void)d; ARGS(ad, f); return (UINT)ref_answer(DR_GetAdapterModeCount, "d3d.GetAdapterModeCount", a_, 2, NULL, 0, 0); }
static HRESULT WINAPI d3d_EnumAdapterModes(fd3d_t *d, UINT ad, D3DFORMAT f, UINT m, D3DDISPLAYMODE *o)
{ (void)d; ARGS(ad, f, m); return ref_answer(DR_EnumAdapterModes, "d3d.EnumAdapterModes", a_, 3, o, sizeof *o, 0); }
static HRESULT WINAPI d3d_GetAdapterDisplayMode(fd3d_t *d, UINT ad, D3DDISPLAYMODE *o)
{ (void)d; ARGS(ad); return ref_answer(DR_GetAdapterDisplayMode, "d3d.GetAdapterDisplayMode", a_, 1, o, sizeof *o, 0); }
static HRESULT WINAPI d3d_CheckDeviceType(fd3d_t *d, UINT ad, D3DDEVTYPE t, D3DFORMAT af, D3DFORMAT bf, BOOL w)
{ (void)d; ARGS(ad, t, af, bf, (uint32_t)w); return ref_answer(DR_CheckDeviceType, "d3d.CheckDeviceType", a_, 5, NULL, 0, 1); }
static HRESULT WINAPI d3d_CheckDeviceFormat(fd3d_t *d, UINT ad, D3DDEVTYPE t, D3DFORMAT af, DWORD u, D3DRESOURCETYPE rt, D3DFORMAT cf)
{ (void)d; ARGS(ad, t, af, u, rt, cf); return ref_answer(DR_CheckDeviceFormat, "d3d.CheckDeviceFormat", a_, 6, NULL, 0, 1); }
static HRESULT WINAPI d3d_CheckDeviceMultiSampleType(fd3d_t *d, UINT ad, D3DDEVTYPE t, D3DFORMAT sf, BOOL w, D3DMULTISAMPLE_TYPE ms, DWORD *q)
{ (void)d; ARGS(ad, t, sf, (uint32_t)w, ms, q != NULL); return ref_answer(DR_CheckDeviceMultiSampleType, "d3d.CheckDeviceMultiSampleType", a_, 6, q, q ? 4 : 0, 1); }
static HRESULT WINAPI d3d_CheckDepthStencilMatch(fd3d_t *d, UINT ad, D3DDEVTYPE t, D3DFORMAT af, D3DFORMAT rf, D3DFORMAT df)
{ (void)d; ARGS(ad, t, af, rf, df); return ref_answer(DR_CheckDepthStencilMatch, "d3d.CheckDepthStencilMatch", a_, 5, NULL, 0, 1); }
static HRESULT WINAPI d3d_CheckDeviceFormatConversion(fd3d_t *d, UINT ad, D3DDEVTYPE t, D3DFORMAT sf, D3DFORMAT tf)
{ (void)d; ARGS(ad, t, sf, tf); return ref_answer(DR_CheckDeviceFormatConversion, "d3d.CheckDeviceFormatConversion", a_, 4, NULL, 0, 1); }
static HRESULT WINAPI d3d_GetDeviceCaps(fd3d_t *d, UINT ad, D3DDEVTYPE t, D3DCAPS9 *o)
{ (void)d; ARGS(ad, t); return ref_answer(DR_GetDeviceCaps, "d3d.GetDeviceCaps", a_, 2, o, sizeof *o, 0); }
static HMONITOR WINAPI d3d_GetAdapterMonitor(fd3d_t *d, UINT ad) { (void)d; (void)ad; return (HMONITOR)(uintptr_t)0x10001u; }   /* retail never asks (census) */
static fdev_t *g_dev;
static void dev_set_backbuffer(fdev_t *v, D3DPRESENT_PARAMETERS *pp);
static HRESULT WINAPI d3d_CreateDevice(fd3d_t *d, UINT ad, D3DDEVTYPE t, HWND w, DWORD fl, D3DPRESENT_PARAMETERS *pp, IDirect3DDevice9 **out)
{
    if (g_dev) rh_fatal("dev: a second device");
    fdev_t *v = dev_alloc(sizeof *v);
    obj_init(&v->h, K_DEV);
    v->d3d = d; f_AddRef(&d->h);
    v->cp.AdapterOrdinal = ad; v->cp.DeviceType = t; v->cp.hFocusWindow = w; v->cp.BehaviorFlags = fl;
    dev_set_backbuffer(v, pp);
    g_dev = v;
    if (!(fl & D3DCREATE_FPU_PRESERVE)) { uint16_t cw = 0x007f; __asm__ volatile("fldcw %0" : : "m"(cw)); }   /* quirk #5 */
    *out = (IDirect3DDevice9 *)v;
    return D3D_OK;
}

/* ================= the device ================= */
static void dev_set_backbuffer(fdev_t *v, D3DPRESENT_PARAMETERS *pp)
{
    if (!pp->BackBufferWidth) pp->BackBufferWidth = 640;   /* windowed 0 = the client size (rhost's window: 640×480) */
    if (!pp->BackBufferHeight) pp->BackBufferHeight = 480;
    if (pp->BackBufferFormat == D3DFMT_UNKNOWN) pp->BackBufferFormat = D3DFMT_X8R8G8B8;
    if (!pp->BackBufferCount) pp->BackBufferCount = 1;
    for (int i = 0; i < 4; i++) { obj_unbind((fobj_t *)v->rt[i]); v->rt[i] = NULL; }   /* before their owners go */
    obj_unbind((fobj_t *)v->ds);
    v->ds = NULL;
    if (v->swap) obj_drop(&v->swap->h);
    fswap_t *w = dev_alloc(sizeof *w);
    obj_init(&w->h, K_SWAP);
    w->dev = v; w->pp = *pp;
    w->bb = surf_new(pp->BackBufferFormat, pp->BackBufferWidth, pp->BackBufferHeight, D3DRTYPE_SURFACE, D3DUSAGE_RENDERTARGET,
                     D3DPOOL_DEFAULT, pp->MultiSampleType, pp->MultiSampleQuality);
    w->bb->h.container = &w->h;
    v->swap = w; obj_implicit(&w->h); obj_bind(&w->h);
    if (v->ds_auto) { obj_drop(&v->ds_auto->h); v->ds_auto = NULL; }
    if (pp->EnableAutoDepthStencil) {
        v->ds_auto = surf_new(pp->AutoDepthStencilFormat, pp->BackBufferWidth, pp->BackBufferHeight, D3DRTYPE_SURFACE, D3DUSAGE_DEPTHSTENCIL,
                              D3DPOOL_DEFAULT, pp->MultiSampleType, pp->MultiSampleQuality);
        obj_implicit(&v->ds_auto->h); obj_bind(&v->ds_auto->h);
    }
    v->rt[0] = w->bb; obj_bind(&w->bb->h);
    v->ds = v->ds_auto; obj_bind((fobj_t *)v->ds);
    v->vp.X = v->vp.Y = 0; v->vp.Width = pp->BackBufferWidth; v->vp.Height = pp->BackBufferHeight; v->vp.MinZ = 0; v->vp.MaxZ = 1;
    v->scissor.left = v->scissor.top = 0; v->scissor.right = (LONG)pp->BackBufferWidth; v->scissor.bottom = (LONG)pp->BackBufferHeight;
}
#define V fdev_t *v
static HRESULT WINAPI dev_TestCooperativeLevel(V) { (void)v; return D3D_OK; }
static UINT WINAPI dev_GetAvailableTextureMem(V) { (void)v; return (UINT)ref_answer(DR_GetAvailableTextureMem, "dev.GetAvailableTextureMem", NULL, 0, NULL, 0, 0); }
static HRESULT WINAPI dev_GetDirect3D(V, IDirect3D9 **o) { f_AddRef(&v->d3d->h); *o = (IDirect3D9 *)v->d3d; return D3D_OK; }
/* keyed by the device's vertex processing, like the probe (rh_d3dprobe.c dev_vp): a software-VP device's caps differ */
static HRESULT WINAPI dev_GetDeviceCaps(V, D3DCAPS9 *o) { ARGS(v->cp.BehaviorFlags & 0xE0u); return ref_answer(DR_DevGetDeviceCaps, "dev.GetDeviceCaps", a_, 1, o, sizeof *o, 0); }
static HRESULT WINAPI dev_GetDisplayMode(V, UINT s, D3DDISPLAYMODE *o) { (void)v; ARGS(s); return ref_answer(DR_DevGetDisplayMode, "dev.GetDisplayMode", a_, 1, o, sizeof *o, 0); }
static HRESULT WINAPI dev_GetCreationParameters(V, D3DDEVICE_CREATION_PARAMETERS *o) { *o = v->cp; return D3D_OK; }
static HRESULT WINAPI dev_GetSwapChain(V, UINT i, IDirect3DSwapChain9 **o)
{ if (i) { *o = NULL; return D3DERR_INVALIDCALL; } f_AddRef(&v->swap->h); *o = (IDirect3DSwapChain9 *)v->swap; return D3D_OK; }
static UINT WINAPI dev_GetNumberOfSwapChains(V) { (void)v; return 1; }
static HRESULT WINAPI dev_Reset(V, D3DPRESENT_PARAMETERS *pp) { dev_set_backbuffer(v, pp); return D3D_OK; }
static HRESULT WINAPI dev_Present(V, const RECT *a, const RECT *b, HWND w, const RGNDATA *r) { (void)v; (void)a; (void)b; (void)w; (void)r; return D3D_OK; }
static HRESULT WINAPI dev_GetBackBuffer(V, UINT sc, UINT i, D3DBACKBUFFER_TYPE t, IDirect3DSurface9 **o)
{ (void)t; if (sc || i) { *o = NULL; return D3DERR_INVALIDCALL; } f_AddRef(&v->swap->bb->h); *o = (IDirect3DSurface9 *)v->swap->bb; return D3D_OK; }
static HRESULT WINAPI dev_GetRasterStatus(V, UINT s, D3DRASTER_STATUS *o) { (void)v; (void)s; o->InVBlank = TRUE; o->ScanLine = 0; return D3D_OK; }
static void WINAPI dev_SetGammaRamp(V, UINT s, DWORD f, const D3DGAMMARAMP *r) { (void)s; (void)f; if (r) v->gamma = *r; }
static void WINAPI dev_GetGammaRamp(V, UINT s, D3DGAMMARAMP *r) { (void)s; if (r) *r = v->gamma; }

static ftex_t *tex_new(int k, uint32_t w, uint32_t h, uint32_t dd, uint32_t lv, DWORD u, D3DFORMAT f, D3DPOOL pl)
{
    ftex_t *t = dev_alloc(sizeof *t);
    obj_init(&t->h, k);
    uint32_t full = 1; for (uint32_t m = w > h ? w : h; m > 1; m >>= 1) full++;
    if (!lv || lv > full) lv = (u & D3DUSAGE_AUTOGENMIPMAP) ? 1 : full;
    if (lv > MAXLV) lv = MAXLV;
    t->w = w; t->h_ = h; t->d = dd; t->levels = lv; t->usage = u; t->fmt = f; t->pool = pl;
    int faces = k == K_CUBE ? 6 : 1;
    for (int fc = 0; fc < faces; fc++)
        for (uint32_t i = 0; i < lv; i++) {
            uint32_t lw = w >> i ? w >> i : 1, lh = h >> i ? h >> i : 1;
            fsurf_t *s = surf_new(f, lw, lh, D3DRTYPE_SURFACE, u & ~D3DUSAGE_AUTOGENMIPMAP, pl, D3DMULTISAMPLE_NONE, 0);
            s->h.container = &t->h; s->level = i; s->face = (uint32_t)fc;
            t->lv[fc * MAXLV + i] = s;
        }
    return t;
}
static HRESULT WINAPI dev_CreateTexture(V, UINT w, UINT h, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DTexture9 **o, HANDLE *sh)
{ (void)v; (void)sh; if (!w || !h) return D3DERR_INVALIDCALL; *o = (IDirect3DTexture9 *)tex_new(K_TEX, w, h, 1, lv, u, f, pl); return D3D_OK; }
static HRESULT WINAPI dev_CreateCubeTexture(V, UINT e, UINT lv, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DCubeTexture9 **o, HANDLE *sh)
{ (void)v; (void)sh; *o = (IDirect3DCubeTexture9 *)tex_new(K_CUBE, e, e, 1, lv, u, f, pl); return D3D_OK; }
static fbuf_t *buf_new(int k, UINT n, DWORD u, DWORD fvf_fmt, D3DPOOL pl)
{
    fbuf_t *b = dev_alloc(sizeof *b);
    obj_init(&b->h, k);
    b->size = n; b->usage = u; b->fvf = k == K_VB ? fvf_fmt : 0; b->fmt = k == K_IB ? fvf_fmt : D3DFMT_VERTEXDATA; b->pool = pl;
    b->bits = dev_alloc(n ? n : 4);
    return b;
}
static HRESULT WINAPI dev_CreateVertexBuffer(V, UINT n, DWORD u, DWORD fvf, D3DPOOL pl, IDirect3DVertexBuffer9 **o, HANDLE *sh)
{ (void)v; (void)sh; *o = (IDirect3DVertexBuffer9 *)buf_new(K_VB, n, u, fvf, pl); return D3D_OK; }
static HRESULT WINAPI dev_CreateIndexBuffer(V, UINT n, DWORD u, D3DFORMAT f, D3DPOOL pl, IDirect3DIndexBuffer9 **o, HANDLE *sh)
{ (void)v; (void)sh; *o = (IDirect3DIndexBuffer9 *)buf_new(K_IB, n, u, f, pl); return D3D_OK; }
static HRESULT WINAPI dev_CreateRenderTarget(V, UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD q, BOOL lk, IDirect3DSurface9 **o, HANDLE *sh)
{ (void)v; (void)lk; (void)sh; *o = (IDirect3DSurface9 *)surf_new(f, w, h, D3DRTYPE_SURFACE, D3DUSAGE_RENDERTARGET, D3DPOOL_DEFAULT, ms, q); return D3D_OK; }
static HRESULT WINAPI dev_CreateDepthStencilSurface(V, UINT w, UINT h, D3DFORMAT f, D3DMULTISAMPLE_TYPE ms, DWORD q, BOOL dc, IDirect3DSurface9 **o, HANDLE *sh)
{ (void)v; (void)dc; (void)sh; *o = (IDirect3DSurface9 *)surf_new(f, w, h, D3DRTYPE_SURFACE, D3DUSAGE_DEPTHSTENCIL, D3DPOOL_DEFAULT, ms, q); return D3D_OK; }
static HRESULT WINAPI dev_CreateOffscreenPlainSurface(V, UINT w, UINT h, D3DFORMAT f, D3DPOOL pl, IDirect3DSurface9 **o, HANDLE *sh)
{ (void)v; (void)sh; *o = (IDirect3DSurface9 *)surf_new(f, w, h, D3DRTYPE_SURFACE, 0, pl, D3DMULTISAMPLE_NONE, 0); return D3D_OK; }
/* copies between memory surfaces (same format; rects clipped by the caller as D3D requires) */
static void copy_rect(fsurf_t *d, const POINT *dp, fsurf_t *s, const RECT *sr)
{
    RECT r = sr ? *sr : (RECT){ 0, 0, (LONG)s->d.Width, (LONG)s->d.Height };
    int blk; uint32_t b = fmt_bpp(s->d.Format, &blk);
    LONG dx = dp ? dp->x : r.left, dy = dp ? dp->y : r.top;
    if (blk) { r.left /= 4; r.right = (r.right + 3) / 4; r.top /= 4; r.bottom = (r.bottom + 3) / 4; dx /= 4; dy /= 4; }
    for (LONG y = r.top; y < r.bottom; y++)
        memcpy(d->bits + (size_t)(dy + y - r.top) * d->pitch + (size_t)dx * b, s->bits + (size_t)y * s->pitch + (size_t)r.left * b,
               (size_t)(r.right - r.left) * b);
}
static HRESULT WINAPI dev_UpdateSurface(V, fsurf_t *s, const RECT *sr, fsurf_t *d, const POINT *dp)
{ (void)v; if (!s || !d || s->d.Format != d->d.Format) return D3DERR_INVALIDCALL; copy_rect(d, dp, s, sr); return D3D_OK; }
static HRESULT WINAPI dev_UpdateTexture(V, ftex_t *s, ftex_t *d)
{
    (void)v;
    if (!s || !d || s->h.kind != d->h.kind || s->fmt != d->fmt) return D3DERR_INVALIDCALL;
    for (int i = 0; i < 6 * MAXLV; i++) if (s->lv[i] && d->lv[i]) copy_rect(d->lv[i], NULL, s->lv[i], NULL);
    return D3D_OK;
}
static HRESULT WINAPI dev_GetRenderTargetData(V, fsurf_t *s, fsurf_t *d)
{ (void)v; if (!s || !d) return D3DERR_INVALIDCALL; copy_rect(d, NULL, s, NULL); return D3D_OK; }
static HRESULT WINAPI dev_GetFrontBufferData(V, UINT sc, fsurf_t *d) { (void)v; (void)sc; if (!d) return D3DERR_INVALIDCALL; memset(d->bits, 0, d->bytes); return D3D_OK; }   /* black, as the real-device proxy's (rh_d3dpx.c) */
static HRESULT WINAPI dev_SetRenderTarget(V, DWORD i, fsurf_t *s)
{ if (i >= 4 || (!i && !s)) return D3DERR_INVALIDCALL; obj_bind((fobj_t *)s); obj_unbind((fobj_t *)v->rt[i]); v->rt[i] = s; return D3D_OK; }
static HRESULT WINAPI dev_GetRenderTarget(V, DWORD i, IDirect3DSurface9 **o)
{ if (i >= 4) return D3DERR_INVALIDCALL; if (!v->rt[i]) { *o = NULL; return D3DERR_NOTFOUND; } f_AddRef(&v->rt[i]->h); *o = (IDirect3DSurface9 *)v->rt[i]; return D3D_OK; }
static HRESULT WINAPI dev_SetDepthStencilSurface(V, fsurf_t *s) { obj_bind((fobj_t *)s); obj_unbind((fobj_t *)v->ds); v->ds = s; return D3D_OK; }
static HRESULT WINAPI dev_GetDepthStencilSurface(V, IDirect3DSurface9 **o)
{ if (!v->ds) { *o = NULL; return D3DERR_NOTFOUND; } f_AddRef(&v->ds->h); *o = (IDirect3DSurface9 *)v->ds; return D3D_OK; }
static HRESULT WINAPI dev_BeginScene(V) { if (v->in_scene) return D3DERR_INVALIDCALL; v->in_scene = 1; return D3D_OK; }
static HRESULT WINAPI dev_EndScene(V) { if (!v->in_scene) return D3DERR_INVALIDCALL; v->in_scene = 0; return D3D_OK; }
static D3DMATRIX *xf_slot(V, D3DTRANSFORMSTATETYPE t) { uint32_t i = (uint32_t)t; return i < 512 ? &v->xf[i] : NULL; }
static HRESULT WINAPI dev_SetTransform(V, D3DTRANSFORMSTATETYPE t, const D3DMATRIX *m) { D3DMATRIX *s = xf_slot(v, t); if (!s || !m) return D3DERR_INVALIDCALL; *s = *m; return D3D_OK; }
static HRESULT WINAPI dev_GetTransform(V, D3DTRANSFORMSTATETYPE t, D3DMATRIX *m) { D3DMATRIX *s = xf_slot(v, t); if (!s || !m) return D3DERR_INVALIDCALL; *m = *s; return D3D_OK; }
static HRESULT WINAPI dev_MultiplyTransform(V, D3DTRANSFORMSTATETYPE t, const D3DMATRIX *m)
{
    D3DMATRIX *s = xf_slot(v, t), r;
    if (!s || !m) return D3DERR_INVALIDCALL;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
        float a = 0; for (int k = 0; k < 4; k++) a += m->m[i][k] * s->m[k][j];
        r.m[i][j] = a;
    }
    *s = r;
    return D3D_OK;
}
static HRESULT WINAPI dev_SetViewport(V, const D3DVIEWPORT9 *p) { if (!p) return D3DERR_INVALIDCALL; v->vp = *p; return D3D_OK; }
static HRESULT WINAPI dev_GetViewport(V, D3DVIEWPORT9 *p) { if (!p) return D3DERR_INVALIDCALL; *p = v->vp; return D3D_OK; }
static HRESULT WINAPI dev_SetMaterial(V, const D3DMATERIAL9 *p) { if (!p) return D3DERR_INVALIDCALL; v->mat = *p; return D3D_OK; }
static HRESULT WINAPI dev_GetMaterial(V, D3DMATERIAL9 *p) { if (!p) return D3DERR_INVALIDCALL; *p = v->mat; return D3D_OK; }
static HRESULT WINAPI dev_SetLight(V, DWORD i, const D3DLIGHT9 *p) { if (i >= 32 || !p) return D3DERR_INVALIDCALL; v->light[i] = *p; v->light_set[i] = 1; return D3D_OK; }
static HRESULT WINAPI dev_GetLight(V, DWORD i, D3DLIGHT9 *p) { if (i >= 32 || !p || !v->light_set[i]) return D3DERR_INVALIDCALL; *p = v->light[i]; return D3D_OK; }
static HRESULT WINAPI dev_LightEnable(V, DWORD i, BOOL on) { if (i >= 32) return D3DERR_INVALIDCALL; v->light_on[i] = on ? 1 : 0; v->light_set[i] = 1; return D3D_OK; }
static HRESULT WINAPI dev_GetLightEnable(V, DWORD i, BOOL *on) { if (i >= 32 || !on || !v->light_set[i]) return D3DERR_INVALIDCALL; *on = v->light_on[i] ? 128 : 0; return D3D_OK; }
static HRESULT WINAPI dev_SetClipPlane(V, DWORD i, const float *p) { if (i >= 6 || !p) return D3DERR_INVALIDCALL; memcpy(v->clip[i], p, 16); return D3D_OK; }
static HRESULT WINAPI dev_GetClipPlane(V, DWORD i, float *p) { if (i >= 6 || !p) return D3DERR_INVALIDCALL; memcpy(p, v->clip[i], 16); return D3D_OK; }
static HRESULT WINAPI dev_SetRenderState(V, D3DRENDERSTATETYPE s, DWORD x) { if ((uint32_t)s < NRS) v->rs[s] = x; return D3D_OK; }
static HRESULT WINAPI dev_GetRenderState(V, D3DRENDERSTATETYPE s, DWORD *x) { if (!x) return D3DERR_INVALIDCALL; *x = (uint32_t)s < NRS ? v->rs[s] : 0; return D3D_OK; }
static int samp_index(DWORD s) { return s < 16 ? (int)s : s >= D3DDMAPSAMPLER && s <= D3DVERTEXTEXTURESAMPLER3 ? 16 + (int)(s - D3DDMAPSAMPLER) % 4 : -1; }
static HRESULT WINAPI dev_GetTexture(V, DWORD st, IDirect3DBaseTexture9 **o)
{ int i = samp_index(st); if (i < 0 || !o) return D3DERR_INVALIDCALL; *o = (IDirect3DBaseTexture9 *)v->tex[i]; if (*o) f_AddRef(v->tex[i]); return D3D_OK; }
static HRESULT WINAPI dev_SetTexture(V, DWORD st, fobj_t *t)
{ int i = samp_index(st); if (i < 0) return D3DERR_INVALIDCALL; obj_bind(t); obj_unbind(v->tex[i]); v->tex[i] = t; return D3D_OK; }
static HRESULT WINAPI dev_GetTextureStageState(V, DWORD st, D3DTEXTURESTAGESTATETYPE t, DWORD *x)
{ if (st >= NTS || (uint32_t)t >= 33 || !x) return D3DERR_INVALIDCALL; *x = v->tss[st][t]; return D3D_OK; }
static HRESULT WINAPI dev_SetTextureStageState(V, DWORD st, D3DTEXTURESTAGESTATETYPE t, DWORD x)
{ if (st >= NTS || (uint32_t)t >= 33) return D3DERR_INVALIDCALL; v->tss[st][t] = x; return D3D_OK; }
static HRESULT WINAPI dev_GetSamplerState(V, DWORD st, D3DSAMPLERSTATETYPE t, DWORD *x)
{ int i = samp_index(st); if (i < 0 || (uint32_t)t >= 14 || !x) return D3DERR_INVALIDCALL; *x = v->ss[i][t]; return D3D_OK; }
static HRESULT WINAPI dev_SetSamplerState(V, DWORD st, D3DSAMPLERSTATETYPE t, DWORD x)
{ int i = samp_index(st); if (i < 0 || (uint32_t)t >= 14) return D3DERR_INVALIDCALL; v->ss[i][t] = x; return D3D_OK; }
static HRESULT WINAPI dev_SetScissorRect(V, const RECT *r) { if (!r) return D3DERR_INVALIDCALL; v->scissor = *r; return D3D_OK; }
static HRESULT WINAPI dev_GetScissorRect(V, RECT *r) { if (!r) return D3DERR_INVALIDCALL; *r = v->scissor; return D3D_OK; }
static HRESULT WINAPI dev_SetSoftwareVertexProcessing(V, BOOL b) { v->sw_vp = b; return D3D_OK; }
static BOOL WINAPI dev_GetSoftwareVertexProcessing(V) { return v->sw_vp; }
static HRESULT WINAPI dev_CreateVertexDeclaration(V, const D3DVERTEXELEMENT9 *e, IDirect3DVertexDeclaration9 **o)
{
    (void)v; uint32_t n = 0; while (e[n].Stream != 0xFF && n < 64) n++; n++;
    fblob_t *b = dev_alloc(sizeof *b); obj_init(&b->h, K_DECL);
    b->n = n * sizeof *e; b->data = dev_alloc(b->n); memcpy(b->data, e, b->n);
    *o = (IDirect3DVertexDeclaration9 *)b; return D3D_OK;
}
static HRESULT WINAPI dev_SetVertexDeclaration(V, fblob_t *d) { obj_bind((fobj_t *)d); obj_unbind((fobj_t *)v->decl); v->decl = d; return D3D_OK; }
static HRESULT WINAPI dev_GetVertexDeclaration(V, IDirect3DVertexDeclaration9 **o) { *o = (IDirect3DVertexDeclaration9 *)v->decl; if (v->decl) f_AddRef(&v->decl->h); return D3D_OK; }
static HRESULT WINAPI dev_SetFVF(V, DWORD f) { v->fvf = f; return D3D_OK; }
static HRESULT WINAPI dev_GetFVF(V, DWORD *f) { *f = v->fvf; return D3D_OK; }
static fblob_t *shader_new(int k, const DWORD *tok)
{
    uint32_t n = 0; while (tok[n] != 0x0000FFFFu && n < (1u << 20)) n++; n++;
    fblob_t *b = dev_alloc(sizeof *b); obj_init(&b->h, k);
    b->n = n * 4; b->data = dev_alloc(b->n); memcpy(b->data, tok, b->n);
    return b;
}
static HRESULT WINAPI dev_CreateVertexShader(V, const DWORD *t, IDirect3DVertexShader9 **o) { (void)v; if (!t) return D3DERR_INVALIDCALL; *o = (IDirect3DVertexShader9 *)shader_new(K_VS, t); return D3D_OK; }
static HRESULT WINAPI dev_SetVertexShader(V, fblob_t *s) { obj_bind((fobj_t *)s); obj_unbind((fobj_t *)v->vs); v->vs = s; return D3D_OK; }
static HRESULT WINAPI dev_GetVertexShader(V, IDirect3DVertexShader9 **o) { *o = (IDirect3DVertexShader9 *)v->vs; if (v->vs) f_AddRef(&v->vs->h); return D3D_OK; }
static HRESULT WINAPI dev_CreatePixelShader(V, const DWORD *t, IDirect3DPixelShader9 **o) { (void)v; if (!t) return D3DERR_INVALIDCALL; *o = (IDirect3DPixelShader9 *)shader_new(K_PS, t); return D3D_OK; }
static HRESULT WINAPI dev_SetPixelShader(V, fblob_t *s) { obj_bind((fobj_t *)s); obj_unbind((fobj_t *)v->ps); v->ps = s; return D3D_OK; }
static HRESULT WINAPI dev_GetPixelShader(V, IDirect3DPixelShader9 **o) { *o = (IDirect3DPixelShader9 *)v->ps; if (v->ps) f_AddRef(&v->ps->h); return D3D_OK; }
#define CONSTS(Name, arr, lim, T, w) \
static HRESULT WINAPI dev_Set##Name(V, UINT r, const T *d, UINT n) { if (r + n > lim) return D3DERR_INVALIDCALL; memcpy(&v->arr[r], d, (size_t)n * (w)); return D3D_OK; } \
static HRESULT WINAPI dev_Get##Name(V, UINT r, T *d, UINT n) { if (r + n > lim) return D3DERR_INVALIDCALL; memcpy(d, &v->arr[r], (size_t)n * (w)); return D3D_OK; }
CONSTS(VertexShaderConstantF, vsf, 256, float, 16) CONSTS(VertexShaderConstantI, vsi, 16, int, 16) CONSTS(VertexShaderConstantB, vsb, 16, BOOL, 4)
CONSTS(PixelShaderConstantF, psf, 224, float, 16) CONSTS(PixelShaderConstantI, psi, 16, int, 16) CONSTS(PixelShaderConstantB, psb, 16, BOOL, 4)
static HRESULT WINAPI dev_SetStreamSource(V, UINT i, fbuf_t *b, UINT off, UINT str)
{ if (i >= 16) return D3DERR_INVALIDCALL; obj_bind((fobj_t *)b); obj_unbind((fobj_t *)v->st[i].vb); v->st[i].vb = b; v->st[i].off = off; v->st[i].stride = str; return D3D_OK; }
static HRESULT WINAPI dev_GetStreamSource(V, UINT i, IDirect3DVertexBuffer9 **o, UINT *off, UINT *str)
{ if (i >= 16) return D3DERR_INVALIDCALL; *o = (IDirect3DVertexBuffer9 *)v->st[i].vb; if (v->st[i].vb) f_AddRef(&v->st[i].vb->h); *off = v->st[i].off; *str = v->st[i].stride; return D3D_OK; }
static HRESULT WINAPI dev_SetStreamSourceFreq(V, UINT i, UINT f) { if (i >= 16) return D3DERR_INVALIDCALL; v->st[i].freq = f; return D3D_OK; }
static HRESULT WINAPI dev_GetStreamSourceFreq(V, UINT i, UINT *f) { if (i >= 16) return D3DERR_INVALIDCALL; *f = v->st[i].freq ? v->st[i].freq : 1; return D3D_OK; }
static HRESULT WINAPI dev_SetIndices(V, fbuf_t *b) { obj_bind((fobj_t *)b); obj_unbind((fobj_t *)v->ib); v->ib = b; return D3D_OK; }
static HRESULT WINAPI dev_GetIndices(V, IDirect3DIndexBuffer9 **o) { *o = (IDirect3DIndexBuffer9 *)v->ib; if (v->ib) f_AddRef(&v->ib->h); return D3D_OK; }
static HRESULT WINAPI dev_CreateQuery(V, D3DQUERYTYPE t, IDirect3DQuery9 **o)
{
    (void)v; ARGS(t);
    HRESULT hr = ref_answer(DR_CreateQuery, "dev.CreateQuery", a_, 1, NULL, 0, 1);
    if (hr != D3D_OK || !o) return hr;
    fquery_t *q = dev_alloc(sizeof *q); obj_init(&q->h, K_QUERY); q->type = t;
    *o = (IDirect3DQuery9 *)q; return D3D_OK;
}
static HRESULT WINAPI dev_CreateStateBlock(V, D3DSTATEBLOCKTYPE t, IDirect3DStateBlock9 **o)
{ (void)v; fsb_t *b = dev_alloc(sizeof *b); obj_init(&b->h, K_SB); b->type = t; *o = (IDirect3DStateBlock9 *)b; return D3D_OK; }
static HRESULT WINAPI dev_BeginStateBlock(V) { v->recording = 1; return D3D_OK; }
static HRESULT WINAPI dev_EndStateBlock(V, IDirect3DStateBlock9 **o) { v->recording = 0; return dev_CreateStateBlock(v, 0, o); }
static HRESULT WINAPI dev_SetDialogBoxMode(V, BOOL b) { v->dialog = b; return D3D_OK; }
static BOOL WINAPI dev_ShowCursor(V, BOOL b) { BOOL o = v->cursor; v->cursor = b; return o; }
static HRESULT WINAPI dev_SetNPatchMode(V, float s) { v->npatch = s; return D3D_OK; }
static float WINAPI dev_GetNPatchMode(V) { return v->npatch; }
static HRESULT WINAPI dev_SetClipStatus(V, const D3DCLIPSTATUS9 *c) { v->cs = *c; return D3D_OK; }
static HRESULT WINAPI dev_GetClipStatus(V, D3DCLIPSTATUS9 *c) { *c = v->cs; return D3D_OK; }
#undef V

/* ---- swap chain ---- */
static HRESULT WINAPI swap_Present(fswap_t *w, const RECT *a, const RECT *b, HWND h, const RGNDATA *r, DWORD f) { (void)w; (void)a; (void)b; (void)h; (void)r; (void)f; return D3D_OK; }
static HRESULT WINAPI swap_GetBackBuffer(fswap_t *w, UINT i, D3DBACKBUFFER_TYPE t, IDirect3DSurface9 **o)
{ (void)t; if (i) return D3DERR_INVALIDCALL; f_AddRef(&w->bb->h); *o = (IDirect3DSurface9 *)w->bb; return D3D_OK; }
static HRESULT WINAPI swap_GetDevice(fswap_t *w, IDirect3DDevice9 **o) { f_AddRef(&w->dev->h); *o = (IDirect3DDevice9 *)w->dev; return D3D_OK; }
static HRESULT WINAPI swap_GetPresentParameters(fswap_t *w, D3DPRESENT_PARAMETERS *p) { *p = w->pp; return D3D_OK; }
static HRESULT WINAPI swap_GetDisplayMode(fswap_t *w, D3DDISPLAYMODE *o) { (void)w; ARGS(0); return ref_answer(DR_DevGetDisplayMode, "dev.GetDisplayMode", a_, 1, o, sizeof *o, 0); }

/* ---- resources (common slots 3..10) ---- */
static HRESULT WINAPI res_GetDevice(fobj_t *o, IDirect3DDevice9 **d) { (void)o; f_AddRef(&g_dev->h); *d = (IDirect3DDevice9 *)g_dev; return D3D_OK; }
static DWORD WINAPI res_SetPriority(fobj_t *o, DWORD p) { (void)o; (void)p; return 0; }
static DWORD WINAPI res_GetPriority(fobj_t *o) { (void)o; return 0; }
static void WINAPI res_PreLoad(fobj_t *o) { (void)o; }
static D3DRESOURCETYPE WINAPI res_GetType(fobj_t *o)
{
    switch (o->kind) {
    case K_TEX: return D3DRTYPE_TEXTURE; case K_CUBE: return D3DRTYPE_CUBETEXTURE; case K_VOLTEX: return D3DRTYPE_VOLUMETEXTURE;
    case K_VB: return D3DRTYPE_VERTEXBUFFER; case K_IB: return D3DRTYPE_INDEXBUFFER; default: return D3DRTYPE_SURFACE;
    }
}
/* textures (base slots 11..17, own 17..) */
static DWORD WINAPI tex_SetLOD(ftex_t *t, DWORD l) { DWORD o = t->lod; t->lod = l < t->levels ? l : t->levels - 1; return o; }
static DWORD WINAPI tex_GetLOD(ftex_t *t) { return t->lod; }
static DWORD WINAPI tex_GetLevelCount(ftex_t *t) { return t->levels; }
static HRESULT WINAPI tex_SetAutoGenFilterType(ftex_t *t, D3DTEXTUREFILTERTYPE f) { t->filter = f; return D3D_OK; }
static D3DTEXTUREFILTERTYPE WINAPI tex_GetAutoGenFilterType(ftex_t *t) { return t->filter ? t->filter : D3DTEXF_LINEAR; }
static void WINAPI tex_GenerateMipSubLevels(ftex_t *t) { (void)t; }
static fsurf_t *tex_level(ftex_t *t, UINT face, UINT l) { return face < 6 && l < t->levels ? t->lv[face * MAXLV + l] : NULL; }
static HRESULT WINAPI tex_GetLevelDesc(ftex_t *t, UINT l, D3DSURFACE_DESC *d) { fsurf_t *s = tex_level(t, 0, l); if (!s) return D3DERR_INVALIDCALL; *d = s->d; return D3D_OK; }
static HRESULT WINAPI tex_GetSurfaceLevel(ftex_t *t, UINT l, IDirect3DSurface9 **o) { fsurf_t *s = tex_level(t, 0, l); if (!s) return D3DERR_INVALIDCALL; f_AddRef(&s->h); *o = (IDirect3DSurface9 *)s; return D3D_OK; }
static HRESULT surf_lock(fsurf_t *s, D3DLOCKED_RECT *lr, const RECT *rc)
{
    if (!lr) return D3DERR_INVALIDCALL;
    int blk; uint32_t b = fmt_bpp(s->d.Format, &blk);
    size_t off = 0;
    if (rc) off = blk ? (size_t)(rc->top / 4) * s->pitch + (size_t)(rc->left / 4) * b : (size_t)rc->top * s->pitch + (size_t)rc->left * b;
    lr->pBits = s->bits + off; lr->Pitch = (INT)s->pitch;
    s->lockn++;
    return D3D_OK;
}
static HRESULT WINAPI tex_LockRect(ftex_t *t, UINT l, D3DLOCKED_RECT *lr, const RECT *rc, DWORD f) { (void)f; fsurf_t *s = tex_level(t, 0, l); return s ? surf_lock(s, lr, rc) : D3DERR_INVALIDCALL; }
static HRESULT WINAPI tex_UnlockRect(ftex_t *t, UINT l) { fsurf_t *s = tex_level(t, 0, l); if (!s || !s->lockn) return D3DERR_INVALIDCALL; s->lockn--; return D3D_OK; }
static HRESULT WINAPI tex_AddDirtyRect(ftex_t *t, const RECT *r) { (void)t; (void)r; return D3D_OK; }
static HRESULT WINAPI cube_GetLevelDesc(ftex_t *t, UINT l, D3DSURFACE_DESC *d) { return tex_GetLevelDesc(t, l, d); }
static HRESULT WINAPI cube_GetCubeMapSurface(ftex_t *t, D3DCUBEMAP_FACES f, UINT l, IDirect3DSurface9 **o)
{ fsurf_t *s = tex_level(t, f, l); if (!s) return D3DERR_INVALIDCALL; f_AddRef(&s->h); *o = (IDirect3DSurface9 *)s; return D3D_OK; }
static HRESULT WINAPI cube_LockRect(ftex_t *t, D3DCUBEMAP_FACES fc, UINT l, D3DLOCKED_RECT *lr, const RECT *rc, DWORD f) { (void)f; fsurf_t *s = tex_level(t, fc, l); return s ? surf_lock(s, lr, rc) : D3DERR_INVALIDCALL; }
static HRESULT WINAPI cube_UnlockRect(ftex_t *t, D3DCUBEMAP_FACES fc, UINT l) { fsurf_t *s = tex_level(t, fc, l); if (!s || !s->lockn) return D3DERR_INVALIDCALL; s->lockn--; return D3D_OK; }
/* surfaces */
static HRESULT WINAPI surf_GetContainer(fsurf_t *s, REFIID id, void **o) { fobj_t *c = s->h.container ? s->h.container : (fobj_t *)g_dev; return f_QueryInterface(c, id, o); }
static HRESULT WINAPI surf_GetDesc(fsurf_t *s, D3DSURFACE_DESC *d) { *d = s->d; return D3D_OK; }
static HRESULT WINAPI surf_LockRect(fsurf_t *s, D3DLOCKED_RECT *lr, const RECT *rc, DWORD f) { (void)f; return surf_lock(s, lr, rc); }
static HRESULT WINAPI surf_UnlockRect(fsurf_t *s) { if (!s->lockn) return D3DERR_INVALIDCALL; s->lockn--; return D3D_OK; }
/* buffers */
static HRESULT WINAPI buf_Lock(fbuf_t *b, UINT off, UINT n, void **p, DWORD f) { (void)n; (void)f; if (!p) return D3DERR_INVALIDCALL; *p = b->bits + off; return D3D_OK; }
static HRESULT WINAPI buf_Unlock(fbuf_t *b) { (void)b; return D3D_OK; }
static HRESULT WINAPI vb_GetDesc(fbuf_t *b, D3DVERTEXBUFFER_DESC *d)
{ d->Format = D3DFMT_VERTEXDATA; d->Type = D3DRTYPE_VERTEXBUFFER; d->Usage = b->usage; d->Pool = b->pool; d->Size = b->size; d->FVF = b->fvf; return D3D_OK; }
static HRESULT WINAPI ib_GetDesc(fbuf_t *b, D3DINDEXBUFFER_DESC *d)
{ d->Format = b->fmt; d->Type = D3DRTYPE_INDEXBUFFER; d->Usage = b->usage; d->Pool = b->pool; d->Size = b->size; return D3D_OK; }
/* shaders / declarations: GetDevice (3) + GetFunction / GetDeclaration (4) */
static HRESULT WINAPI blob_Get(fblob_t *b, void *d, UINT *n)
{
    UINT u = b->h.kind == K_DECL ? b->n / sizeof(D3DVERTEXELEMENT9) : b->n;
    if (!d) { *n = u; return D3D_OK; }
    if (*n < u) return D3DERR_INVALIDCALL;
    memcpy(d, b->data, b->n); *n = u;
    return D3D_OK;
}
/* queries */
static D3DQUERYTYPE WINAPI q_GetType(fquery_t *q) { return q->type; }
static DWORD WINAPI q_GetDataSize(fquery_t *q) { return q->type == D3DQUERYTYPE_EVENT ? sizeof(BOOL) : q->type == D3DQUERYTYPE_OCCLUSION ? sizeof(DWORD) : 0; }
static HRESULT WINAPI q_Issue(fquery_t *q, DWORD f) { (void)f; q->issued = 1; return D3D_OK; }
static HRESULT WINAPI q_GetData(fquery_t *q, void *d, DWORD n, DWORD f)
{
    (void)f;
    rh_log("dev: query %u GetData at f%u — no reference answer (a rendered result)\n", q->type, g_frame);
    if (d && n >= 4) { DWORD one = 1; memcpy(d, &one, 4); }
    return S_OK;
}
/* state blocks: Apply / Capture of a recorded block are not modelled (census: retail does not use them — gate) */
static HRESULT WINAPI sb_Capture(fsb_t *b) { (void)b; return D3D_OK; }
static HRESULT WINAPI sb_Apply(fsb_t *b) { (void)b; return D3D_OK; }

/* ================= method tables ================= */
static uint8_t *e32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return p + 4; }
static void build_vtables(void)
{
    uint8_t *code = VirtualAlloc(NULL, (size_t)K_N * 128 * 16, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!code) rh_fatal("dev: no stub page");
    for (int k = 0; k < K_N; k++)
        for (int s = 0; s < KSLOTS[k]; s++) {   /* inc dword [cnt]; xor eax,eax; ret 4·(1+n) */
            uint8_t *p = code + (k * 128 + s) * 16;
            g_vt[k][s] = p;
            *p++ = 0xFF; *p++ = 0x05; p = e32(p, (uint32_t)(uintptr_t)&g_dflt[k][s]);
            *p++ = 0x31; *p++ = 0xC0;
            uint32_t pop = 4u * (1u + D3DTAB_ARGS[k][s]);
            *p++ = 0xC2; *p++ = (uint8_t)pop; *p++ = (uint8_t)(pop >> 8);
        }
    FlushInstructionCache(GetCurrentProcess(), code, (size_t)K_N * 128 * 16);
    for (int k = 0; k < K_N; k++) { g_vt[k][0] = (void *)f_QueryInterface; g_vt[k][1] = (void *)f_AddRef; g_vt[k][2] = (void *)f_Release; }
#define S(k, s, f) g_vt[k][s] = (void *)(f)
    S(K_D3D, 4, d3d_GetAdapterCount); S(K_D3D, 5, d3d_GetAdapterIdentifier); S(K_D3D, 6, d3d_GetAdapterModeCount);
    S(K_D3D, 7, d3d_EnumAdapterModes); S(K_D3D, 8, d3d_GetAdapterDisplayMode); S(K_D3D, 9, d3d_CheckDeviceType);
    S(K_D3D, 10, d3d_CheckDeviceFormat); S(K_D3D, 11, d3d_CheckDeviceMultiSampleType); S(K_D3D, 12, d3d_CheckDepthStencilMatch);
    S(K_D3D, 13, d3d_CheckDeviceFormatConversion); S(K_D3D, 14, d3d_GetDeviceCaps); S(K_D3D, 15, d3d_GetAdapterMonitor);
    S(K_D3D, 16, d3d_CreateDevice);
    S(K_DEV, 3, dev_TestCooperativeLevel); S(K_DEV, 4, dev_GetAvailableTextureMem); S(K_DEV, 6, dev_GetDirect3D);
    S(K_DEV, 7, dev_GetDeviceCaps); S(K_DEV, 8, dev_GetDisplayMode); S(K_DEV, 9, dev_GetCreationParameters);
    S(K_DEV, 12, dev_ShowCursor); S(K_DEV, 14, dev_GetSwapChain); S(K_DEV, 15, dev_GetNumberOfSwapChains); S(K_DEV, 16, dev_Reset);
    S(K_DEV, 17, dev_Present); S(K_DEV, 18, dev_GetBackBuffer); S(K_DEV, 19, dev_GetRasterStatus); S(K_DEV, 20, dev_SetDialogBoxMode);
    S(K_DEV, 21, dev_SetGammaRamp); S(K_DEV, 22, dev_GetGammaRamp); S(K_DEV, 23, dev_CreateTexture); S(K_DEV, 25, dev_CreateCubeTexture);
    S(K_DEV, 26, dev_CreateVertexBuffer); S(K_DEV, 27, dev_CreateIndexBuffer); S(K_DEV, 28, dev_CreateRenderTarget);
    S(K_DEV, 29, dev_CreateDepthStencilSurface); S(K_DEV, 30, dev_UpdateSurface); S(K_DEV, 31, dev_UpdateTexture);
    S(K_DEV, 32, dev_GetRenderTargetData); S(K_DEV, 33, dev_GetFrontBufferData); S(K_DEV, 36, dev_CreateOffscreenPlainSurface);
    S(K_DEV, 37, dev_SetRenderTarget); S(K_DEV, 38, dev_GetRenderTarget); S(K_DEV, 39, dev_SetDepthStencilSurface);
    S(K_DEV, 40, dev_GetDepthStencilSurface); S(K_DEV, 41, dev_BeginScene); S(K_DEV, 42, dev_EndScene);
    S(K_DEV, 44, dev_SetTransform); S(K_DEV, 45, dev_GetTransform); S(K_DEV, 46, dev_MultiplyTransform);
    S(K_DEV, 47, dev_SetViewport); S(K_DEV, 48, dev_GetViewport); S(K_DEV, 49, dev_SetMaterial); S(K_DEV, 50, dev_GetMaterial);
    S(K_DEV, 51, dev_SetLight); S(K_DEV, 52, dev_GetLight); S(K_DEV, 53, dev_LightEnable); S(K_DEV, 54, dev_GetLightEnable);
    S(K_DEV, 55, dev_SetClipPlane); S(K_DEV, 56, dev_GetClipPlane); S(K_DEV, 57, dev_SetRenderState); S(K_DEV, 58, dev_GetRenderState);
    S(K_DEV, 59, dev_CreateStateBlock); S(K_DEV, 60, dev_BeginStateBlock); S(K_DEV, 61, dev_EndStateBlock);
    S(K_DEV, 62, dev_SetClipStatus); S(K_DEV, 63, dev_GetClipStatus); S(K_DEV, 64, dev_GetTexture); S(K_DEV, 65, dev_SetTexture);
    S(K_DEV, 66, dev_GetTextureStageState); S(K_DEV, 67, dev_SetTextureStageState); S(K_DEV, 68, dev_GetSamplerState);
    S(K_DEV, 69, dev_SetSamplerState); S(K_DEV, 75, dev_SetScissorRect); S(K_DEV, 76, dev_GetScissorRect);
    S(K_DEV, 77, dev_SetSoftwareVertexProcessing); S(K_DEV, 78, dev_GetSoftwareVertexProcessing); S(K_DEV, 79, dev_SetNPatchMode);
    S(K_DEV, 80, dev_GetNPatchMode); S(K_DEV, 86, dev_CreateVertexDeclaration); S(K_DEV, 87, dev_SetVertexDeclaration);
    S(K_DEV, 88, dev_GetVertexDeclaration); S(K_DEV, 89, dev_SetFVF); S(K_DEV, 90, dev_GetFVF); S(K_DEV, 91, dev_CreateVertexShader);
    S(K_DEV, 92, dev_SetVertexShader); S(K_DEV, 93, dev_GetVertexShader); S(K_DEV, 94, dev_SetVertexShaderConstantF);
    S(K_DEV, 95, dev_GetVertexShaderConstantF); S(K_DEV, 96, dev_SetVertexShaderConstantI); S(K_DEV, 97, dev_GetVertexShaderConstantI);
    S(K_DEV, 98, dev_SetVertexShaderConstantB); S(K_DEV, 99, dev_GetVertexShaderConstantB); S(K_DEV, 100, dev_SetStreamSource);
    S(K_DEV, 101, dev_GetStreamSource); S(K_DEV, 102, dev_SetStreamSourceFreq); S(K_DEV, 103, dev_GetStreamSourceFreq);
    S(K_DEV, 104, dev_SetIndices); S(K_DEV, 105, dev_GetIndices); S(K_DEV, 106, dev_CreatePixelShader); S(K_DEV, 107, dev_SetPixelShader);
    S(K_DEV, 108, dev_GetPixelShader); S(K_DEV, 109, dev_SetPixelShaderConstantF); S(K_DEV, 110, dev_GetPixelShaderConstantF);
    S(K_DEV, 111, dev_SetPixelShaderConstantI); S(K_DEV, 112, dev_GetPixelShaderConstantI); S(K_DEV, 113, dev_SetPixelShaderConstantB);
    S(K_DEV, 114, dev_GetPixelShaderConstantB); S(K_DEV, 118, dev_CreateQuery);
    S(K_SWAP, 3, swap_Present); S(K_SWAP, 5, swap_GetBackBuffer); S(K_SWAP, 7, swap_GetDisplayMode); S(K_SWAP, 8, swap_GetDevice);
    S(K_SWAP, 9, swap_GetPresentParameters);
    int res[] = { K_TEX, K_CUBE, K_VOLTEX, K_SURF, K_VB, K_IB };
    for (size_t i = 0; i < sizeof res / sizeof *res; i++) {
        int k = res[i];
        S(k, 3, res_GetDevice); S(k, 7, res_SetPriority); S(k, 8, res_GetPriority); S(k, 9, res_PreLoad); S(k, 10, res_GetType);
    }
    for (int k = K_TEX; k <= K_VOLTEX; k++) {
        S(k, 11, tex_SetLOD); S(k, 12, tex_GetLOD); S(k, 13, tex_GetLevelCount); S(k, 14, tex_SetAutoGenFilterType);
        S(k, 15, tex_GetAutoGenFilterType); S(k, 16, tex_GenerateMipSubLevels);
    }
    S(K_TEX, 17, tex_GetLevelDesc); S(K_TEX, 18, tex_GetSurfaceLevel); S(K_TEX, 19, tex_LockRect); S(K_TEX, 20, tex_UnlockRect); S(K_TEX, 21, tex_AddDirtyRect);
    S(K_CUBE, 17, cube_GetLevelDesc); S(K_CUBE, 18, cube_GetCubeMapSurface); S(K_CUBE, 19, cube_LockRect); S(K_CUBE, 20, cube_UnlockRect);
    S(K_SURF, 11, surf_GetContainer); S(K_SURF, 12, surf_GetDesc); S(K_SURF, 13, surf_LockRect); S(K_SURF, 14, surf_UnlockRect);
    S(K_VB, 11, buf_Lock); S(K_VB, 12, buf_Unlock); S(K_VB, 13, vb_GetDesc);
    S(K_IB, 11, buf_Lock); S(K_IB, 12, buf_Unlock); S(K_IB, 13, ib_GetDesc);
    for (int k = K_DECL; k <= K_PS; k++) { S(k, 3, res_GetDevice); S(k, 4, blob_Get); }
    S(K_SB, 3, res_GetDevice); S(K_SB, 4, sb_Capture); S(K_SB, 5, sb_Apply);
    S(K_QUERY, 3, res_GetDevice); S(K_QUERY, 4, q_GetType); S(K_QUERY, 5, q_GetDataSize); S(K_QUERY, 6, q_Issue); S(K_QUERY, 7, q_GetData);
#undef S
}

/* rh_d3d.c: Direct3DCreate9 under --headless */
void *rh_dev_d3d_create(UINT sdk)
{
    (void)sdk;
    if (!g_vt[0][0]) { build_vtables(); rh_api_table("d3d", g_vt[K_D3D], D3DTAB_ARGS[K_D3D], 17); }
    if (!g_d3d) { g_d3d = dev_alloc(sizeof *g_d3d); obj_init(&g_d3d->h, K_D3D); }
    else f_AddRef(&g_d3d->h);
    return g_d3d;
}
/* rh_d3dpx.c: the proxy of a fake object lives in the object (no real → proxy map under --headless) */
uint32_t *rh_dev_px_slot(void *o) { return &((fobj_t *)o)->px; }
int rh_dev_is_fake(const void *o) { uint32_t v = (uint32_t)(uintptr_t)o; return v >= RH_DEV_LO && v < RH_DEV_HI; }
void rh_dev_movie_report(void);
void rh_dev_report(void)
{
    if (!O.headless) return;
    rh_dev_movie_report();
    rh_log("dev: DEV %u blocks %u KB live, peak %u KB, %u allocs / %u frees, committed %u MB; ref misses %u\n", DH->live, DH->bytes >> 10,
           DH->peak >> 10, DH->nalloc, DH->nfree, (g_dev_committed - RH_DEV_LO) >> 20, g_ref_miss);
    for (int k = 0; k < K_N; k++) {
        char b[2048]; size_t o = 0; b[0] = 0;
        for (int s = 0; s < KSLOTS[k] && o < sizeof b - 64; s++)
            if (g_dflt[k][s]) o += snprintf(b + o, sizeof b - o, " %s:%u", D3DTAB_NAME[k][s], g_dflt[k][s]);
        if (o) rh_log("dev: defaulted %s%s\n", KNAME[k], b);
    }
}

/* rh_snap.c: every fake object is DEV memory; the few host pointers to them are constant after creation */
void rh_dev_movie_snapreg(void);
void rh_dev_snapreg(void)
{
    rh_snap_register("dev_d3d", &g_d3d, sizeof g_d3d); rh_snap_register("dev_dev", &g_dev, sizeof g_dev);
    rh_snap_register("dev_committed", &g_dev_committed, sizeof g_dev_committed);   /* the tracker decommits pages born after a savestate */
    rh_dev_movie_snapreg();
}
