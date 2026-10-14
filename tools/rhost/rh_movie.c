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
static const GUID CLSID_AMMultiMediaStream_ = { 0x49c47ce5, 0x9ba4, 0x11d0, { 0x82, 0x12, 0x00, 0xc0, 0x4f, 0xc3, 0x2c, 0x45 } };
typedef HRESULT (WINAPI *cci_t)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID *);
typedef HRESULT (WINAPI *openfile_t)(void *, LPCWSTR, DWORD);
static cci_t r_CoCreateInstance;
static openfile_t r_OpenFile;
static long g_opens;

static HRESULT WINAPI my_OpenFile(void *self, LPCWSTR path, DWORD flags)   /* IAMMultiMediaStream slot 16 */
{
    g_opens++;
    HRESULT hr = r_OpenFile(self, path, flags | AMMSF_NOCLOCK_);
    rh_log("movie: OpenFile(%ls, %08lx | NOCLOCK) -> %08lx at frame %u\n", path ? path : L"", (unsigned long)flags,
           (unsigned long)hr, g_frame);
    return hr;
}
static HRESULT WINAPI my_CoCreateInstance(REFCLSID c, LPUNKNOWN outer, DWORD ctx, REFIID iid, LPVOID *pp)
{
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
