/* rh_movie.c — retail's movies (release\logo.avi at boot, release\opening.avi) without a clock.
 *
 * The movie class (Object_425A10, 0x426770 opens: CoCreateInstance(AMMultiMediaStream) → the
 * xvid filter → Initialize → AddMediaStream(video[, audio]) → OpenFile(path, 0)) pulls one
 * frame per game frame with a synchronous IStreamSample::Update and stops on
 * MS_S_ENDOFSTREAM (0x425ab0). On the stream's reference clock a frame that is late — the main
 * loop slower than real time, or stalled — is dropped, so the number of game frames a movie lasts
 * depended on wall-clock speed: replays at different speeds (hooks, hashing, watchpoints, a slow
 * machine) ended on different trajectories (newgame-intro: mt 330 / 203 / 89). Here OpenFile
 * always gets AMMSF_NOCLOCK: no clock, no lateness, every Update returns the next frame — one
 * movie frame per game frame, as on a machine fast enough to show them all. */
#include "rhost.h"
#include <objbase.h>

#define AMMSF_NOCLOCK_ 0x4u
/* CLSID_AMMultiMediaStream {49C47CE5-9BA4-11D0-8212-00C04FC32C45} / IID_IDirectDrawMediaStream {F4104FCE-9A70-11D0-8FDE-
 * 00C04FD9189D}: read from retail's .rdata (src/retail_data.h's rule: no retail bytes in our binaries) */
#define CLSID_AMMultiMediaStream_ (*(const GUID *)(uintptr_t)0x54a8dcu)
typedef HRESULT (WINAPI *cci_t)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
typedef HRESULT (WINAPI *openfile_t)(void *, LPCWSTR, DWORD);
static cci_t r_CoCreateInstance;
static openfile_t r_OpenFile;
static long g_opens;

/* --d3d-probe: what the real stream answers (the reference for --headless's fake movie, rh_dev_movie.c): the video
 * stream's GetFormat / GetTimePerFrame, and every sample Update's result (how many frames until MS_S_ENDOFSTREAM) */
#define MSPID_PrimaryVideo_ (*(const GUID *)(uintptr_t)0x54bf2cu)   /* {A35FF56A-9FDA-11D0-8FDF-00C04FD9189D} */
#define IID_IDirectDrawMediaStream_ (*(const GUID *)(uintptr_t)0x54a88cu)
typedef HRESULT (WINAPI *upd_t)(void *, DWORD, HANDLE, void *, DWORD_PTR);
typedef HRESULT (WINAPI *csamp_t)(void *, void *, const RECT *, DWORD, void **);
static upd_t r_Update; static csamp_t r_CreateSample;
static uint32_t g_upd_n; static HRESULT g_upd_last = 1;
static void hexlog(const char *what, const void *p, size_t n)
{
    char b[600]; size_t o = 0;
    for (size_t i = 0; i < n && o < sizeof b - 3; i++) o += snprintf(b + o, sizeof b - o, "%02x", ((const uint8_t *)p)[i]);
    rh_log("probe: movie %s %s\n", what, b);
}
static HRESULT WINAPI my_Update(void *smp, DWORD f, HANDLE ev, void *apc, DWORD_PTR ctx)
{
    HRESULT hr = r_Update(smp, f, ev, apc, ctx);
    g_upd_n++;
    if (hr != g_upd_last) rh_log("probe: movie Update #%u -> %08lx (frame %u)\n", g_upd_n, (unsigned long)hr, g_frame);
    g_upd_last = hr;
    return hr;
}
static HRESULT WINAPI my_CreateSample(void *ms, void *surf, const RECT *r, DWORD f, void **out)
{
    HRESULT hr = r_CreateSample(ms, surf, r, f, out);
    if (hr == S_OK && out && *out && (*(void ***)*out)[6] != (void *)my_Update) rh_patch_vtbl(*out, 6, (void *)my_Update, (void **)&r_Update);
    g_upd_n = 0; g_upd_last = 1;
    rh_log("probe: movie CreateSample -> %08lx (frame %u)\n", (unsigned long)hr, g_frame);
    return hr;
}
static void probe_stream(void *mm)
{
    typedef HRESULT (WINAPI *gms_t)(void *, REFGUID, void **);
    void *ms = NULL, *dd = NULL;
    if (((gms_t)(*(void ***)mm)[4])(mm, &MSPID_PrimaryVideo_, &ms) != S_OK || !ms) { rh_log("probe: movie no video stream\n"); return; }
    typedef HRESULT (WINAPI *qi_t)(void *, REFIID, void **);
    if (((qi_t)(*(void ***)ms)[0])(ms, &IID_IDirectDrawMediaStream_, &dd) == S_OK && dd) {
        uint8_t cur[108], des[108]; memset(cur, 0, sizeof cur); memset(des, 0, sizeof des); *(uint32_t *)cur = *(uint32_t *)des = 108;
        void *pal = NULL; DWORD fl = 0;
        typedef HRESULT (WINAPI *gf_t)(void *, void *, void **, void *, DWORD *);
        HRESULT h1 = ((gf_t)(*(void ***)dd)[9])(dd, cur, &pal, des, &fl);
        rh_log("probe: movie GetFormat -> %08lx flags %08lx palette %p\n", (unsigned long)h1, (unsigned long)fl, pal);
        hexlog("format-current", cur, 108); hexlog("format-desired", des, 108);
        int64_t tpf = 0; typedef HRESULT (WINAPI *tpf_t)(void *, int64_t *);
        HRESULT h2 = ((tpf_t)(*(void ***)dd)[14])(dd, &tpf);
        rh_log("probe: movie GetTimePerFrame -> %08lx %lld\n", (unsigned long)h2, (long long)tpf);
        if ((*(void ***)dd)[13] != (void *)my_CreateSample) rh_patch_vtbl(dd, 13, (void *)my_CreateSample, (void **)&r_CreateSample);
        ((ULONG (WINAPI *)(void *))(*(void ***)dd)[2])(dd);
    }
    ((ULONG (WINAPI *)(void *))(*(void ***)ms)[2])(ms);
}
static HRESULT WINAPI my_OpenFile(void *self, LPCWSTR path, DWORD flags)   /* IAMMultiMediaStream slot 16 */
{
    g_opens++;
    HRESULT hr = r_OpenFile(self, path, flags | AMMSF_NOCLOCK_);
    rh_log("movie: OpenFile(%ls, %08lx | NOCLOCK) -> %08lx at frame %u\n", path ? path : L"", (unsigned long)flags,
           (unsigned long)hr, g_frame);
    if (O.d3d_probe && hr == S_OK) probe_stream(self);
    return hr;
}
int rh_dev_movie_create(REFCLSID c, void **out);
static HRESULT WINAPI my_CoCreateInstance(REFCLSID c, LPUNKNOWN outer, DWORD ctx, REFIID iid, LPVOID *pp)
{
    if (O.headless && !getenv("RH_REAL_MOVIE") && pp && rh_dev_movie_create(c, pp)) return S_OK;   /* the fake movie (rh_dev_movie.c) */
    HRESULT hr = r_CoCreateInstance(c, outer, ctx, iid, pp);
    if (hr == S_OK && pp && *pp && IsEqualGUID(c, &CLSID_AMMultiMediaStream_)) {
        void **vt = *(void ***)*pp;
        if (vt[16] != (void *)my_OpenFile) rh_patch_vtbl(*pp, 16, (void *)my_OpenFile, (void **)&r_OpenFile);
    }
    return hr;
}
void rh_movie_install(void)
{
    r_CoCreateInstance = (cci_t)iat_lookup("CoCreateInstance");
    if (r_CoCreateInstance) iat_override("CoCreateInstance", my_CoCreateInstance);
}
void rh_movie_report(void) { rh_log("movie: %ld OpenFile calls without a clock\n", g_opens); }
