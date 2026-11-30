/* rh_d3dprobe.c — --d3d-probe: what the REAL Direct3D 9 answers (the reference machine for --headless).
 *
 * Patches the query methods of the real IDirect3D9 and device vtables (so retail's calls through the proxies AND
 * d3dx9_43's own calls on the real device are seen) and writes every distinct (method, arguments) → (HRESULT, out
 * bytes) to <run>\d3d_probe.txt, plus the pitch of every LockRect retail makes (rh_d3dpx.c calls rh_d3dprobe_pitch).
 * tools/rhost/gen_dev_ref.py turns the union over the corpus into rh_dev_ref.h. Observing only: no answer changes. */
#include "rhost.h"
#include <d3d9.h>

static FILE *g_f;
#define SEEN_N 8192
static uint64_t g_seen[SEEN_N]; static int g_nseen;
static uint64_t fnv(uint64_t h, const void *p, size_t n) { const uint8_t *b = p; while (n--) { h ^= *b++; h *= 0x100000001b3ull; } return h; }
static void emit(const char *what, const uint32_t *args, int na, HRESULT hr, const void *out, size_t on)
{
    if (!g_f) return;
    uint64_t h = fnv(0xcbf29ce484222325ull, what, strlen(what));
    h = fnv(h, args, (size_t)na * 4); h = fnv(h, &hr, 4); if (out) h = fnv(h, out, on);
    for (int i = 0; i < g_nseen; i++) if (g_seen[i] == h) return;
    if (g_nseen < SEEN_N) g_seen[g_nseen++] = h;
    fprintf(g_f, "%s", what);
    for (int i = 0; i < na; i++) fprintf(g_f, " %x", args[i]);
    fprintf(g_f, " -> %08lx", (unsigned long)hr);
    if (out && hr >= 0) { fprintf(g_f, " "); for (size_t i = 0; i < on; i++) fprintf(g_f, "%02x", ((const uint8_t *)out)[i]); }
    fprintf(g_f, "\n"); fflush(g_f);
}

/* ---- IDirect3D9 ---- */
typedef UINT (WINAPI *u_t)(IDirect3D9 *);
typedef HRESULT (WINAPI *ident_t)(IDirect3D9 *, UINT, DWORD, D3DADAPTER_IDENTIFIER9 *);
typedef UINT (WINAPI *mc_t)(IDirect3D9 *, UINT, D3DFORMAT);
typedef HRESULT (WINAPI *em_t)(IDirect3D9 *, UINT, D3DFORMAT, UINT, D3DDISPLAYMODE *);
typedef HRESULT (WINAPI *adm_t)(IDirect3D9 *, UINT, D3DDISPLAYMODE *);
typedef HRESULT (WINAPI *cdt_t)(IDirect3D9 *, UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, BOOL);
typedef HRESULT (WINAPI *cdf_t)(IDirect3D9 *, UINT, D3DDEVTYPE, D3DFORMAT, DWORD, D3DRESOURCETYPE, D3DFORMAT);
typedef HRESULT (WINAPI *cms_t)(IDirect3D9 *, UINT, D3DDEVTYPE, D3DFORMAT, BOOL, D3DMULTISAMPLE_TYPE, DWORD *);
typedef HRESULT (WINAPI *cds_t)(IDirect3D9 *, UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT, D3DFORMAT);
typedef HRESULT (WINAPI *cfc_t)(IDirect3D9 *, UINT, D3DDEVTYPE, D3DFORMAT, D3DFORMAT);
typedef HRESULT (WINAPI *caps_t)(IDirect3D9 *, UINT, D3DDEVTYPE, D3DCAPS9 *);
typedef HMONITOR (WINAPI *mon_t)(IDirect3D9 *, UINT);
static u_t r_ac; static ident_t r_ident; static mc_t r_mc; static em_t r_em; static adm_t r_adm; static cdt_t r_cdt;
static cdf_t r_cdf; static cms_t r_cms; static cds_t r_cds; static cfc_t r_cfc; static caps_t r_caps; static mon_t r_mon;

static UINT WINAPI p_ac(IDirect3D9 *d) { UINT n = r_ac(d); emit("d3d.GetAdapterCount", NULL, 0, (HRESULT)n, NULL, 0); return n; }
static HRESULT WINAPI p_ident(IDirect3D9 *d, UINT a, DWORD f, D3DADAPTER_IDENTIFIER9 *o)
{ HRESULT hr = r_ident(d, a, f, o); uint32_t g[] = { a, f }; emit("d3d.GetAdapterIdentifier", g, 2, hr, o, sizeof *o); return hr; }
static UINT WINAPI p_mc(IDirect3D9 *d, UINT a, D3DFORMAT f) { UINT n = r_mc(d, a, f); uint32_t g[] = { a, f }; emit("d3d.GetAdapterModeCount", g, 2, (HRESULT)n, NULL, 0); return n; }
static HRESULT WINAPI p_em(IDirect3D9 *d, UINT a, D3DFORMAT f, UINT m, D3DDISPLAYMODE *o)
{ HRESULT hr = r_em(d, a, f, m, o); uint32_t g[] = { a, f, m }; emit("d3d.EnumAdapterModes", g, 3, hr, o, sizeof *o); return hr; }
static HRESULT WINAPI p_adm(IDirect3D9 *d, UINT a, D3DDISPLAYMODE *o) { HRESULT hr = r_adm(d, a, o); uint32_t g[] = { a }; emit("d3d.GetAdapterDisplayMode", g, 1, hr, o, sizeof *o); return hr; }
static HRESULT WINAPI p_cdt(IDirect3D9 *d, UINT a, D3DDEVTYPE t, D3DFORMAT af, D3DFORMAT bf, BOOL w)
{ HRESULT hr = r_cdt(d, a, t, af, bf, w); uint32_t g[] = { a, t, af, bf, (uint32_t)w }; emit("d3d.CheckDeviceType", g, 5, hr, NULL, 0); return hr; }
static HRESULT WINAPI p_cdf(IDirect3D9 *d, UINT a, D3DDEVTYPE t, D3DFORMAT af, DWORD u, D3DRESOURCETYPE rt, D3DFORMAT cf)
{ HRESULT hr = r_cdf(d, a, t, af, u, rt, cf); uint32_t g[] = { a, t, af, u, rt, cf }; emit("d3d.CheckDeviceFormat", g, 6, hr, NULL, 0); return hr; }
static HRESULT WINAPI p_cms(IDirect3D9 *d, UINT a, D3DDEVTYPE t, D3DFORMAT sf, BOOL w, D3DMULTISAMPLE_TYPE ms, DWORD *q)
{ HRESULT hr = r_cms(d, a, t, sf, w, ms, q); uint32_t g[] = { a, t, sf, (uint32_t)w, ms, q != NULL }; emit("d3d.CheckDeviceMultiSampleType", g, 6, hr, q, q ? 4 : 0); return hr; }
static HRESULT WINAPI p_cds(IDirect3D9 *d, UINT a, D3DDEVTYPE t, D3DFORMAT af, D3DFORMAT rf, D3DFORMAT df)
{ HRESULT hr = r_cds(d, a, t, af, rf, df); uint32_t g[] = { a, t, af, rf, df }; emit("d3d.CheckDepthStencilMatch", g, 5, hr, NULL, 0); return hr; }
static HRESULT WINAPI p_cfc(IDirect3D9 *d, UINT a, D3DDEVTYPE t, D3DFORMAT sf, D3DFORMAT tf)
{ HRESULT hr = r_cfc(d, a, t, sf, tf); uint32_t g[] = { a, t, sf, tf }; emit("d3d.CheckDeviceFormatConversion", g, 4, hr, NULL, 0); return hr; }
static HRESULT WINAPI p_caps(IDirect3D9 *d, UINT a, D3DDEVTYPE t, D3DCAPS9 *o) { HRESULT hr = r_caps(d, a, t, o); uint32_t g[] = { a, t }; emit("d3d.GetDeviceCaps", g, 2, hr, o, sizeof *o); return hr; }
static HMONITOR WINAPI p_mon(IDirect3D9 *d, UINT a) { HMONITOR m = r_mon(d, a); uint32_t g[] = { a }; emit("d3d.GetAdapterMonitor", g, 1, 0, &m, 4); return m; }

/* ---- the device ---- */
typedef HRESULT (WINAPI *tcl_t)(IDirect3DDevice9 *);
typedef UINT (WINAPI *atm_t)(IDirect3DDevice9 *);
typedef HRESULT (WINAPI *dcaps_t)(IDirect3DDevice9 *, D3DCAPS9 *);
typedef HRESULT (WINAPI *ddm_t)(IDirect3DDevice9 *, UINT, D3DDISPLAYMODE *);
typedef HRESULT (WINAPI *dcp_t)(IDirect3DDevice9 *, D3DDEVICE_CREATION_PARAMETERS *);
typedef HRESULT (WINAPI *cq_t)(IDirect3DDevice9 *, D3DQUERYTYPE, IDirect3DQuery9 **);
static cq_t r_cq;
static HRESULT WINAPI p_cq(IDirect3DDevice9 *d, D3DQUERYTYPE t, IDirect3DQuery9 **o) { HRESULT hr = r_cq(d, t, o); uint32_t g[] = { t }; emit("dev.CreateQuery", g, 1, hr, NULL, 0); return hr; }
static tcl_t r_tcl; static atm_t r_atm; static dcaps_t r_dcaps; static ddm_t r_ddm; static dcp_t r_dcp;
static HRESULT WINAPI p_tcl(IDirect3DDevice9 *d) { HRESULT hr = r_tcl(d); emit("dev.TestCooperativeLevel", NULL, 0, hr, NULL, 0); return hr; }
static UINT WINAPI p_atm(IDirect3DDevice9 *d) { UINT n = r_atm(d); emit("dev.GetAvailableTextureMem", NULL, 0, (HRESULT)n, NULL, 0); return n; }
static HRESULT WINAPI p_ddm(IDirect3DDevice9 *d, UINT s, D3DDISPLAYMODE *o) { HRESULT hr = r_ddm(d, s, o); uint32_t g[] = { s }; emit("dev.GetDisplayMode", g, 1, hr, o, sizeof *o); return hr; }
static HRESULT WINAPI p_dcp(IDirect3DDevice9 *d, D3DDEVICE_CREATION_PARAMETERS *o)
{   /* the focus window differs per run: logged as 0 */
    HRESULT hr = r_dcp(d, o); D3DDEVICE_CREATION_PARAMETERS c = *o; c.hFocusWindow = 0; uint32_t g[] = { c.BehaviorFlags & 0xE0u };
    emit("dev.GetCreationParameters", g, 1, hr, &c, sizeof c); return hr;
}
/* the device's vertex processing (BehaviorFlags & 0xE0: SOFTWARE 0x20 / HARDWARE 0x40 / MIXED 0x80) keys its answers:
 * a software-VP device reports other caps (ini-alt, SoftwareVertexProcessing=1: MaxActiveLights, MaxUserClipPlanes,
 * the blend matrices, … — 2026-11-30) */
static uint32_t dev_vp(IDirect3DDevice9 *d) { D3DDEVICE_CREATION_PARAMETERS c; return r_dcp(d, &c) >= 0 ? c.BehaviorFlags & 0xE0u : 0; }
static HRESULT WINAPI p_dcaps(IDirect3DDevice9 *d, D3DCAPS9 *o) { HRESULT hr = r_dcaps(d, o); uint32_t g[] = { dev_vp(d) }; emit("dev.GetDeviceCaps", g, 1, hr, o, sizeof *o); return hr; }


/* reference counting: what a binding call does to the bound object's public count (measured by AddRef + Release
 * around the real call), and what a level surface's AddRef / Release return (its own count or the container's) */
static ULONG refc(IUnknown *o) { if (!o) return 0; o->lpVtbl->AddRef(o); return o->lpVtbl->Release(o); }
typedef HRESULT (WINAPI *st_t)(IDirect3DDevice9 *, DWORD, IDirect3DBaseTexture9 *);
typedef HRESULT (WINAPI *sss_t)(IDirect3DDevice9 *, UINT, IDirect3DVertexBuffer9 *, UINT, UINT);
typedef HRESULT (WINAPI *si_t)(IDirect3DDevice9 *, IDirect3DIndexBuffer9 *);
typedef HRESULT (WINAPI *srt_t)(IDirect3DDevice9 *, DWORD, IDirect3DSurface9 *);
typedef HRESULT (WINAPI *sds_t)(IDirect3DDevice9 *, IDirect3DSurface9 *);
typedef HRESULT (WINAPI *sobj_t)(IDirect3DDevice9 *, IUnknown *);
typedef HRESULT (WINAPI *gsl_t)(IDirect3DTexture9 *, UINT, IDirect3DSurface9 **);
static st_t r_st; static sss_t r_sss; static si_t r_si; static srt_t r_srt; static sds_t r_sds; static sobj_t r_svd, r_svs, r_sps; static gsl_t r_gsl;
#define REFD(name, obj, call) do { ULONG a_ = refc((IUnknown *)(obj)); HRESULT hr_ = call; ULONG b_ = refc((IUnknown *)(obj)); \
    uint32_t g_[] = { (obj) != NULL, a_, b_ }; emit("ref." name, g_, 3, hr_, NULL, 0); return hr_; } while (0)
static HRESULT WINAPI p_st(IDirect3DDevice9 *d, DWORD s, IDirect3DBaseTexture9 *t) { REFD("SetTexture", t, r_st(d, s, t)); }
static HRESULT WINAPI p_sss(IDirect3DDevice9 *d, UINT n, IDirect3DVertexBuffer9 *v, UINT o, UINT st) { REFD("SetStreamSource", v, r_sss(d, n, v, o, st)); }
static HRESULT WINAPI p_si(IDirect3DDevice9 *d, IDirect3DIndexBuffer9 *i) { REFD("SetIndices", i, r_si(d, i)); }
static HRESULT WINAPI p_srt(IDirect3DDevice9 *d, DWORD n, IDirect3DSurface9 *s) { REFD("SetRenderTarget", s, r_srt(d, n, s)); }
static HRESULT WINAPI p_sds(IDirect3DDevice9 *d, IDirect3DSurface9 *s) { REFD("SetDepthStencilSurface", s, r_sds(d, s)); }
static HRESULT WINAPI p_svd(IDirect3DDevice9 *d, IUnknown *o) { REFD("SetVertexDeclaration", o, r_svd(d, o)); }
static HRESULT WINAPI p_svs(IDirect3DDevice9 *d, IUnknown *o) { REFD("SetVertexShader", o, r_svs(d, o)); }
static HRESULT WINAPI p_sps(IDirect3DDevice9 *d, IUnknown *o) { REFD("SetPixelShader", o, r_sps(d, o)); }
static int g_gsl_patched;
static HRESULT WINAPI p_gsl(IDirect3DTexture9 *t, UINT l, IDirect3DSurface9 **out)
{
    ULONG tc0 = refc((IUnknown *)t);
    HRESULT hr = r_gsl(t, l, out);
    if (hr == D3D_OK && out && *out) {
        ULONG tc1 = refc((IUnknown *)t);
        ULONG sa = (*out)->lpVtbl->AddRef(*out), sr = (*out)->lpVtbl->Release(*out);
        uint32_t g[] = { tc0, tc1, sa, sr }; emit("ref.GetSurfaceLevel", g, 4, hr, NULL, 0);
    }
    return hr;
}
void rh_d3dprobe_tex(void *tex)
{
    if (!O.d3d_probe || !tex || g_gsl_patched) return;
    g_gsl_patched = 1; rh_patch_vtbl(tex, 18, (void *)p_gsl, (void **)&r_gsl);
}

void rh_d3dprobe_d3d(void *d3d)
{
    if (!O.d3d_probe || !d3d) return;
    if (!g_f) { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\d3d_probe.txt", O.rundir); g_f = fopen(p, "w"); }
    rh_patch_vtbl(d3d, 4, (void *)p_ac, (void **)&r_ac);       rh_patch_vtbl(d3d, 5, (void *)p_ident, (void **)&r_ident);
    rh_patch_vtbl(d3d, 6, (void *)p_mc, (void **)&r_mc);       rh_patch_vtbl(d3d, 7, (void *)p_em, (void **)&r_em);
    rh_patch_vtbl(d3d, 8, (void *)p_adm, (void **)&r_adm);     rh_patch_vtbl(d3d, 9, (void *)p_cdt, (void **)&r_cdt);
    rh_patch_vtbl(d3d, 10, (void *)p_cdf, (void **)&r_cdf);    rh_patch_vtbl(d3d, 11, (void *)p_cms, (void **)&r_cms);
    rh_patch_vtbl(d3d, 12, (void *)p_cds, (void **)&r_cds);    rh_patch_vtbl(d3d, 13, (void *)p_cfc, (void **)&r_cfc);
    rh_patch_vtbl(d3d, 14, (void *)p_caps, (void **)&r_caps);  rh_patch_vtbl(d3d, 15, (void *)p_mon, (void **)&r_mon);
}
void rh_d3dprobe_dev(void *dev)
{
    if (!O.d3d_probe || !dev) return;
    rh_patch_vtbl(dev, 3, (void *)p_tcl, (void **)&r_tcl);     rh_patch_vtbl(dev, 4, (void *)p_atm, (void **)&r_atm);
    rh_patch_vtbl(dev, 7, (void *)p_dcaps, (void **)&r_dcaps); rh_patch_vtbl(dev, 8, (void *)p_ddm, (void **)&r_ddm);
    rh_patch_vtbl(dev, 9, (void *)p_dcp, (void **)&r_dcp);    rh_patch_vtbl(dev, 118, (void *)p_cq, (void **)&r_cq);
    rh_patch_vtbl(dev, 65, (void *)p_st, (void **)&r_st);     rh_patch_vtbl(dev, 100, (void *)p_sss, (void **)&r_sss);
    rh_patch_vtbl(dev, 104, (void *)p_si, (void **)&r_si);    rh_patch_vtbl(dev, 37, (void *)p_srt, (void **)&r_srt);
    rh_patch_vtbl(dev, 39, (void *)p_sds, (void **)&r_sds);   rh_patch_vtbl(dev, 87, (void *)p_svd, (void **)&r_svd);
    rh_patch_vtbl(dev, 92, (void *)p_svs, (void **)&r_svs);   rh_patch_vtbl(dev, 107, (void *)p_sps, (void **)&r_sps);
}
/* rh_d3dpx.c: every LockRect / Lock retail makes (resource kind, format, width, height, level) → pitch */
void rh_d3dprobe_pitch(int kind, uint32_t fmt, uint32_t w, uint32_t h, uint32_t lv, uint32_t pool, int32_t pitch)
{
    if (!O.d3d_probe) return;
    uint32_t g[] = { (uint32_t)kind, fmt, w, h, lv, pool };
    emit("res.LockRect", g, 6, 0, &pitch, 4);
}
