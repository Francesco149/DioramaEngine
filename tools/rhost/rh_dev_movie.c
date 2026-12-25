/* rh_dev_movie.c — --headless: retail's movies without DirectShow (the fake under the movie class Object_425A10).
 *
 * Retail plays release\logo.avi (boot) and release\opening.avi — MPEG-1 system streams, not AVIs — through
 * AMMultiMediaStream + a DirectDraw sample surface, one frame per game frame (rh_movie.c: no clock), and copies each
 * frame into a D3D texture. What retail's state depends on is the stream's SHAPE, not its pixels: the format GetFormat
 * reports (the texture's size and depth), the time per frame, the surface's Lock pitch, and the Update on which
 * MS_S_ENDOFSTREAM comes (the frame the movie ends). Those are the reference machine's (MOVIE_REF below: measured by
 * `--d3d-probe` on the Windows box — rh_movie.c "probe: movie" lines); the frames themselves are black (the D3D
 * stream differs only in the movie texture's uploads). No codec, no filter graph, no clock: wine's amstream (which
 * leaked wall-clock speed into the movie length) and session 0 (no DirectDraw) are out of the picture.
 *
 * The objects (multimedia stream, filter graph, source filter, video / audio media streams, DirectDraw, surface,
 * sample) live in the DEV region: a savestate covers them. Interfaces: only the slots the movie class calls
 * (0x426770 open, 0x426000 surface + texture, 0x425ab0 per-frame Update, 0x425a10 / 0x425a60 run / state,
 * 0x425e00 copy, 0x425980 release); every other slot is a counting E_NOTIMPL stub ("dev: movie defaulted"). */
#define CINTERFACE
#include "rhost.h"
#include <objbase.h>

void *rh_dev_alloc(uint32_t n);
void rh_dev_free(void *p);

typedef struct { const char *file; uint32_t eos_update; int64_t tpf; const char *cur, *des; } movie_ref_t;   /* descs: 108 bytes hex */
static const movie_ref_t MOVIE_REF[] = {
#ifdef DE_GAME_YSF
#include "rh_movie_ref_ysf.h"
#else
#include "rh_movie_ref.h"
#endif
    { NULL, 0, 0, NULL, NULL } };
static void unhex(uint8_t *d, const char *h) { for (int i = 0; i < 108; i++) { unsigned v = 0; sscanf(h + 2 * i, "%2x", &v); d[i] = (uint8_t)v; } }

enum { MK_MM, MK_GRAPH, MK_FILTER, MK_VIDEO, MK_AUDIO, MK_DD, MK_SURF, MK_SAMPLE, MK_N };
static const char *const MKNAME[MK_N] = { "mmstream", "graph", "filter", "video", "audio", "ddraw", "surface", "sample" };
typedef struct mobj { void **vtbl; uint32_t ref, kind; struct mobj *owner; } mobj_t;
typedef struct { mobj_t h; uint32_t state, init; mobj_t *video, *audio, *graph; const movie_ref_t *ref; } fmm_t;
typedef struct { mobj_t h; mobj_t *held[8]; int nheld; } fgraph_t;
typedef struct { mobj_t h; uint32_t updates; } fsample_t;
typedef struct { mobj_t h; uint8_t desc[108]; uint8_t *bits; } fdsurf_t;
static void *g_mvt[MK_N][64];
static uint32_t g_mdflt[MK_N][64];
static fmm_t *g_cur_mm;

static mobj_t *mnew(int k, uint32_t n) { mobj_t *o = rh_dev_alloc(n); o->vtbl = g_mvt[k]; o->ref = 1; o->kind = (uint32_t)k; return o; }
static ULONG WINAPI m_AddRef(mobj_t *o) { return ++o->ref; }
static void mdestroy(mobj_t *o);
static ULONG WINAPI m_Release(mobj_t *o) { ULONG n = --o->ref; if (!n) mdestroy(o); return n; }
static void mrel(mobj_t *o) { if (o) m_Release(o); }
static void mdestroy(mobj_t *o)
{
    switch (o->kind) {
    case MK_MM: { fmm_t *m = (fmm_t *)o; mrel(m->video); mrel(m->audio); mrel(m->graph); if (g_cur_mm == m) g_cur_mm = NULL; break; }
    case MK_GRAPH: { fgraph_t *g = (fgraph_t *)o; for (int i = 0; i < g->nheld; i++) mrel(g->held[i]); break; }
    case MK_SURF: rh_dev_free(((fdsurf_t *)o)->bits); break;
    default: break;
    }
    o->vtbl = NULL;
    rh_dev_free(o);
}
static HRESULT WINAPI m_QueryInterface(mobj_t *o, REFIID id, void **out) { (void)id; m_AddRef(o); *out = o; return S_OK; }

/* ---- the multimedia stream (IAMMultiMediaStream) ---- */
static HRESULT WINAPI mm_GetMediaStream(fmm_t *m, REFGUID purpose, mobj_t **out)
{
    mobj_t *s = purpose->Data1 == 0xa35ff56au ? m->video : purpose->Data1 == 0xa35ff56bu ? m->audio : NULL;
    if (!s) { *out = NULL; return 0x80040401L; }   /* MS_E_NOSTREAM */
    m_AddRef(s); *out = s; return S_OK;
}
static HRESULT WINAPI mm_GetState(fmm_t *m, uint32_t *st) { *st = m->state; return S_OK; }
static HRESULT WINAPI mm_SetState(fmm_t *m, uint32_t st) { m->state = st; return S_OK; }
static HRESULT WINAPI mm_Initialize(fmm_t *m, uint32_t type, DWORD fl, mobj_t *graph)
{ (void)type; (void)fl; m->init = 1; if (graph) { m_AddRef(graph); m->graph = graph; } return S_OK; }
static HRESULT WINAPI mm_GetFilterGraph(fmm_t *m, mobj_t **out) { *out = m->graph; if (m->graph) m_AddRef(m->graph); return S_OK; }
static HRESULT WINAPI mm_AddMediaStream(fmm_t *m, IUnknown *in, REFGUID purpose, DWORD fl, mobj_t **out)
{
    (void)in; (void)fl;
    mobj_t **slot = purpose->Data1 == 0xa35ff56au ? &m->video : purpose->Data1 == 0xa35ff56bu ? &m->audio : NULL;
    if (!slot) return E_INVALIDARG;
    if (!*slot) { *slot = mnew(purpose->Data1 == 0xa35ff56au ? MK_VIDEO : MK_AUDIO, sizeof(mobj_t)); (*slot)->owner = &m->h; }
    if (out) { m_AddRef(*slot); *out = *slot; }
    return S_OK;
}
static HRESULT WINAPI mm_OpenFile(fmm_t *m, LPCWSTR path, DWORD fl)
{
    (void)fl;
    char a[MAX_PATH]; WideCharToMultiByte(CP_ACP, 0, path, -1, a, sizeof a, NULL, NULL);
    const char *b = strrchr(a, '\\'); b = b ? b + 1 : a;
    for (const movie_ref_t *r = MOVIE_REF; r->file; r++) if (!_stricmp(r->file, b)) m->ref = r;
    if (!m->ref) rh_fatal("dev: movie %s has no reference (rh_movie_ref.h): probe it on the reference machine", b);
    g_cur_mm = m;
    rh_log("dev: movie OpenFile(%s): ends on Update #%u (fake: the reference's format, black frames)\n", b, m->ref->eos_update);
    return S_OK;
}
/* ---- the filter graph (IGraphBuilder): holds what retail adds ---- */
static HRESULT WINAPI g_AddFilter(fgraph_t *g, mobj_t *f, LPCWSTR name) { (void)name; if (f && g->nheld < 8) { ((IUnknown *)f)->lpVtbl->AddRef((IUnknown *)f); g->held[g->nheld++] = f; } return S_OK; }
static HRESULT WINAPI g_AddSourceFilter(fgraph_t *g, LPCWSTR path, LPCWSTR name, mobj_t **out)
{ (void)path; (void)name; mobj_t *f = mnew(MK_FILTER, sizeof(mobj_t)); if (g->nheld < 8) { m_AddRef(f); g->held[g->nheld++] = f; } *out = f; return S_OK; }
/* ---- the video stream (IDirectDrawMediaStream) ---- */
static HRESULT WINAPI v_GetFormat(mobj_t *v, uint8_t *cur, void **pal, uint8_t *des, DWORD *fl)
{
    fmm_t *m = (fmm_t *)v->owner;
    if (!m || !m->ref) return E_FAIL;
    if (cur) unhex(cur, m->ref->cur);
    if (des) unhex(des, m->ref->des);
    if (pal) *pal = NULL;
    if (fl) *fl = 0;
    return S_OK;
}
static HRESULT WINAPI v_SetFormat(mobj_t *v, const uint8_t *d, void *pal) { (void)v; (void)d; (void)pal; return S_OK; }
static HRESULT WINAPI v_GetDirectDraw(mobj_t *v, mobj_t **out) { (void)v; *out = mnew(MK_DD, sizeof(mobj_t)); return S_OK; }
static HRESULT WINAPI v_CreateSample(mobj_t *v, mobj_t *surf, const RECT *r, DWORD fl, mobj_t **out)
{ (void)v; (void)surf; (void)r; (void)fl; *out = mnew(MK_SAMPLE, sizeof(fsample_t)); return S_OK; }
static HRESULT WINAPI v_GetTimePerFrame(mobj_t *v, int64_t *t) { fmm_t *m = (fmm_t *)v->owner; *t = m && m->ref ? m->ref->tpf : 0; return S_OK; }
static HRESULT WINAPI a_SendEndOfStream(mobj_t *a, DWORD fl) { (void)a; (void)fl; return S_OK; }
/* ---- DirectDraw + the sample surface ---- */
static HRESULT WINAPI dd_CreateSurface(mobj_t *dd, const uint8_t *d, mobj_t **out, IUnknown *outer)
{
    (void)dd; (void)outer;
    fdsurf_t *s = (fdsurf_t *)mnew(MK_SURF, sizeof(fdsurf_t));
    memcpy(s->desc, d, 108);
    uint32_t *w = (uint32_t *)s->desc;                 /* the format retail asked for (0x426000: 32 bpp, 16 on a 565 back buffer) */
    w[4] = (w[3] * (w[21] / 8) + 3) & ~3u;             /* lPitch: DirectDraw system-memory surfaces, 4-aligned rows */
    s->bits = rh_dev_alloc(w[4] && w[2] ? w[4] * w[2] : 4);
    *out = &s->h;
    return S_OK;
}
static HRESULT WINAPI s_Lock(fdsurf_t *s, const RECT *r, uint8_t *d, DWORD fl, HANDLE ev)
{
    (void)r; (void)fl; (void)ev;
    memcpy(d, s->desc, 108);
    uint32_t *w = (uint32_t *)d;
    w[1] |= 0x8;                                       /* DDSD_PITCH */
    w[9] = (uint32_t)(uintptr_t)s->bits;              /* lpSurface */
    return S_OK;
}
static HRESULT WINAPI s_Unlock(fdsurf_t *s, void *p) { (void)s; (void)p; return S_OK; }
/* ---- the sample: one frame per Update; MS_S_ENDOFSTREAM on the reference Update ---- */
static HRESULT WINAPI smp_Update(fsample_t *x, DWORD fl, HANDLE ev, void *apc, DWORD_PTR ctx)
{
    (void)fl; (void)ev; (void)apc; (void)ctx;
    x->updates++;
    if (g_cur_mm && g_cur_mm->ref && x->updates >= g_cur_mm->ref->eos_update) return 0x00040003L;   /* MS_S_ENDOFSTREAM */
    return S_OK;
}
static HRESULT WINAPI smp_CompletionStatus(fsample_t *x, DWORD fl, DWORD ms) { (void)x; (void)fl; (void)ms; return S_OK; }

static void build(void)
{
    static const uint8_t pops[MK_N][64] = { { 0 } };   /* every unwritten slot: E_NOTIMPL, `ret 4·(1+n)` from SLOTARGS */
    (void)pops;
    /* stack-argument counts per slot (strmif / amstream / ddraw headers) for the counting stubs */
    static const uint8_t SLOTARGS[MK_N][40] = {
        /* IAMMultiMediaStream */ { 2,0,0, 2,2,2,1,1,1,1,1,1, 3,1,1,4,2,3,1 },
        /* IGraphBuilder */       { 2,0,0, 2,1,1,2,3,1,1,0,2,1,1,3,1,0,0 },
        /* IBaseFilter */         { 2,0,0, 1, 0,0,1,2,1,2,1, 2,1,2,1 },
        /* IDirectDrawMediaStream */ { 2,0,0, 1,2,1,3,4,1, 4,2,1,1,4,1 },
        /* IAudioMediaStream */   { 2,0,0, 1,2,1,3,4,1, 1,1,2 },
        /* IDirectDraw */         { 2,0,0, 0,4,3,3,2,4,4,0,1,2,2,1,1,1,0,1,2,2 },
        /* IDirectDrawSurface */  { 2,0,0, 1,1,5,3,5,2,3,3,2,2,2,1,1,2,1,1,2,1,1,1,2,0,4,1,0,1,2,2,1,1,4,3,2 },
        /* IDirectDrawStreamSample */ { 2,0,0, 1,3,2,4,2,2,1 } };
    uint8_t *code = VirtualAlloc(NULL, MK_N * 64 * 16, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!code) rh_fatal("dev: no movie stub page");
    for (int k = 0; k < MK_N; k++)
        for (int s = 0; s < 40; s++) {   /* inc dword [cnt]; mov eax,E_NOTIMPL; ret 4·(1+n) */
            uint8_t *p = code + (k * 64 + s) * 16;
            g_mvt[k][s] = p;
            *p++ = 0xFF; *p++ = 0x05; uint32_t c = (uint32_t)(uintptr_t)&g_mdflt[k][s]; memcpy(p, &c, 4); p += 4;
            *p++ = 0xB8; uint32_t e = 0x80004001u; memcpy(p, &e, 4); p += 4;
            uint32_t pop = 4u * (1u + SLOTARGS[k][s]); *p++ = 0xC2; *p++ = (uint8_t)pop; *p++ = (uint8_t)(pop >> 8);
        }
    for (int k = 0; k < MK_N; k++) { g_mvt[k][0] = (void *)m_QueryInterface; g_mvt[k][1] = (void *)m_AddRef; g_mvt[k][2] = (void *)m_Release; }
#define S(k, s, f) g_mvt[k][s] = (void *)(f)
    S(MK_MM, 4, mm_GetMediaStream); S(MK_MM, 6, mm_GetState); S(MK_MM, 7, mm_SetState); S(MK_MM, 12, mm_Initialize);
    S(MK_MM, 13, mm_GetFilterGraph); S(MK_MM, 15, mm_AddMediaStream); S(MK_MM, 16, mm_OpenFile);
    S(MK_GRAPH, 3, g_AddFilter); S(MK_GRAPH, 14, g_AddSourceFilter);
    S(MK_VIDEO, 9, v_GetFormat); S(MK_VIDEO, 10, v_SetFormat); S(MK_VIDEO, 11, v_GetDirectDraw); S(MK_VIDEO, 13, v_CreateSample);
    S(MK_VIDEO, 14, v_GetTimePerFrame); S(MK_AUDIO, 8, a_SendEndOfStream);
    S(MK_DD, 6, dd_CreateSurface); S(MK_SURF, 25, s_Lock); S(MK_SURF, 32, s_Unlock);
    S(MK_SAMPLE, 6, smp_Update); S(MK_SAMPLE, 7, smp_CompletionStatus);
#undef S
    for (int k = 0; k < MK_N; k++) rh_api_table(MKNAME[k], g_mvt[k], SLOTARGS[k], 40);
}
/* CLSID_AMMultiMediaStream {49C47CE5-9BA4-11D0-8212-00C04FC32C45} / CLSID_FilterGraph {E436EBB3-524F-11CE-9F53-0020AF0BA770}:
 * read from retail's .rdata (src/retail_data.h's rule: no retail bytes in our binaries) */
#define CLSID_AMMultiMediaStream_ ED_CLSID_AMMultiMediaStream
#define CLSID_FilterGraph_ ED_CLSID_FilterGraph
/* rh_movie.c's CoCreateInstance under --headless: 1 = answered here */
int rh_dev_movie_create(REFCLSID c, void **out)
{
    if (!g_mvt[0][0]) build();
    if (IsEqualGUID(c, &CLSID_AMMultiMediaStream_)) { *out = mnew(MK_MM, sizeof(fmm_t)); return 1; }
    if (IsEqualGUID(c, &CLSID_FilterGraph_)) { *out = mnew(MK_GRAPH, sizeof(fgraph_t)); return 1; }
    return 0;
}
void rh_dev_movie_report(void)
{
    for (int k = 0; k < MK_N; k++) {
        char b[512]; size_t o = 0; b[0] = 0;
        for (int s = 0; s < 40 && o < sizeof b - 16; s++) if (g_mdflt[k][s]) o += snprintf(b + o, sizeof b - o, " %d:%u", s, g_mdflt[k][s]);
        if (o) rh_log("dev: movie defaulted %s%s\n", MKNAME[k], b);
    }
}

void rh_dev_movie_snapreg(void) { rh_snap_register("movie_cur", &g_cur_mm, sizeof g_cur_mm); }
