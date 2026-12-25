/* rh_sound.c — a silent fake DirectSound8 whose play cursors run on the virtual clock.
 *
 * Retail (FUN_004d6570): DirectSoundEnumerateA (DSOUND!2; its callback creates the device with
 * DirectSoundCreate8, DSOUND!11) → SetCooperativeLevel(PRIORITY) → primary buffer (PRIMARY |
 * CTRL3D) → SetFormat → GetCaps → QI IDirectSound3DListener → SetAllParameters / Commit.
 * Clips and streams: secondary buffers, Lock/Unlock fills, Play (looping streams), and the sound
 * thread (FUN_004d59b0) refills streams from GetCurrentPosition — a wall-clock read on real
 * hardware. Here every buffer's cursor is a pure function of the virtual clock:
 *     pos = pos0 + (vms − t0) · freq · blockAlign / 1000   (looping: mod size; else stops at end)
 * Data memory comes from a fixed-address pool so Lock pointers retail stores are deterministic.
 * EAX (IKsPropertySet) is reported absent; 3D facets accept and store nothing. Nothing is ever
 * audible (--audible is not implemented yet). (OpenSummoners rh_media.c origin.) */
#include "rhost.h"
#include <mmreg.h>
#include <dsound.h>

#define S_OK_ 0
#define E_NOINTERFACE_ ((HRESULT)0x80004002L)
#define E_NOTIMPL_ ((HRESULT)0x80004001L)
#define DSERR_INVALIDPARAM_ ((HRESULT)0x80070057L)

/* ---------------------------------------------------------------- fixed pool */
#define POOL_LO 0x60000000u
#define POOL_SZ 0x08000000u
static uint32_t g_pool_top, g_pool_free[32];
/* reserved at startup, before retail's imports load DLLs into the address space */
int rh_sound_reserve(void)
{
    if (VirtualAlloc((void *)(uintptr_t)POOL_LO, POOL_SZ, MEM_RESERVE | rh_ww(), PAGE_READWRITE) != (void *)(uintptr_t)POOL_LO) {
        /* say what is in the way (a module that loaded there, a thread stack, …) */
        for (uint32_t a = POOL_LO; a < POOL_LO + POOL_SZ;) {
            MEMORY_BASIC_INFORMATION mi;
            if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
            if (mi.State != MEM_FREE) {
                char mod[MAX_PATH] = "";
                GetModuleFileNameA((HMODULE)mi.AllocationBase, mod, sizeof mod);
                rh_log("sound pool: %08x..%08x in use (allocation %08x, state %lx, type %lx) %s\n", a, a + (uint32_t)mi.RegionSize,
                       (uint32_t)(uintptr_t)mi.AllocationBase, mi.State, mi.Type, mod);
            }
            a += (uint32_t)mi.RegionSize;
        }
        return -1;
    }
    g_pool_top = POOL_LO;
    return 0;
}
static void *pool_alloc(uint32_t n)
{
    if (!g_pool_top) rh_fatal("rh_sound: the sound pool was not reserved");
    int c = 6; while ((1u << c) < n + 16) c++;
    uint32_t p = g_pool_free[c];
    if (p) g_pool_free[c] = *(uint32_t *)(uintptr_t)(p + 4);
    else {
        uint32_t step = (1u << c) < 4096u ? 4096u : (1u << c);
        if (g_pool_top + step > POOL_LO + POOL_SZ) rh_fatal("rh_sound: sound pool exhausted");
        p = g_pool_top; g_pool_top += step;
        if (!VirtualAlloc((void *)(uintptr_t)p, step, MEM_COMMIT, PAGE_READWRITE)) rh_fatal("rh_sound: commit failed");
        rh_snap_committed(p, p + step);
    }
    *(uint32_t *)(uintptr_t)p = (uint32_t)c;
    memset((void *)(uintptr_t)(p + 16), 0, n);
    return (void *)(uintptr_t)(p + 16);
}
static void pool_free(void *q)
{
    if (!q) return;
    uint32_t p = (uint32_t)(uintptr_t)q - 16, c = *(uint32_t *)(uintptr_t)p;
    *(uint32_t *)(uintptr_t)(p + 4) = g_pool_free[c]; g_pool_free[c] = p;
}

/* ---------------------------------------------------------------- objects */
typedef struct dsb dsb_t;
typedef struct { void **vtbl; dsb_t *owner; } facet_t;
struct dsb {
    void **vtbl;                  /* IDirectSoundBuffer8 */
    facet_t f3d;                  /* IDirectSound3DBuffer / IDirectSound3DListener (primary) */
    LONG refs;
    int primary;
    uint8_t *data; uint32_t bytes; struct dsb *shared;   /* DuplicateSoundBuffer: shares data */
    WAVEFORMATEX fmt;
    DWORD flags, freq, status;    /* status: DSBSTATUS_PLAYING 1 | LOOPING 4 */
    LONG vol, pan;
    uint32_t pos0, t0;            /* cursor at t0 (virtual ms) */
};
typedef struct { void **vtbl; LONG refs; } ds_t;
static long g_ds_buffers, g_ds_plays, g_ds_pos_reads;
static void **g_dsb_vt, **g_3db_vt, **g_lis_vt;

/* IIDs retail's .rdata holds are read there (dsound.lib's copies; src/retail_data.h's rule: no retail bytes in our
 * binaries): IID_IDirectSoundBuffer {279AFA85-4981-11CE-A521-0020AF0BE560}, …3DBuffer {279AFA86-…}, …3DListener
 * {279AFA84-…} */
#define kIID_IDirectSoundBuffer ED_IID_IDirectSoundBuffer
#define kIID_IDirectSoundBuffer8 ED_IID_IDirectSoundBuffer8   /* {6825A449-7524-4D82-920F-50E36AB3AB1E} */
#define kIID_IDirectSound3DBuffer ED_IID_IDirectSound3DBuffer
#define kIID_IDirectSound3DListener ED_IID_IDirectSound3DListener

static uint32_t rate(const dsb_t *s)
{
    uint32_t block = s->fmt.nBlockAlign ? s->fmt.nBlockAlign : 4;
    return (s->freq ? s->freq : s->fmt.nSamplesPerSec) * block;
}
/* advance the cursor to now; non-looping buffers stop at the end */
static uint32_t cursor(dsb_t *s)
{
    if (!(s->status & 1) || !s->bytes) return s->pos0;
    uint32_t now = rh_vms();
    uint64_t adv = (uint64_t)(now - s->t0) * rate(s) / 1000u;
    uint32_t block = s->fmt.nBlockAlign ? s->fmt.nBlockAlign : 4;
    adv -= adv % block;
    if (s->status & 4) {
        s->pos0 = (uint32_t)((s->pos0 + adv) % s->bytes);
    } else if (s->pos0 + adv >= s->bytes) {
        s->pos0 = 0; s->status = 0;
    } else {
        s->pos0 += (uint32_t)adv;
    }
    s->t0 = now;
    return s->pos0;
}

static dsb_t *dsb_new(void)
{
    dsb_t *s = pool_alloc(sizeof *s);
    s->vtbl = g_dsb_vt; s->refs = 1; s->f3d.owner = s;
    g_ds_buffers++;
    return s;
}

/* IUnknown */
static HRESULT WINAPI dsb_QI(dsb_t *s, REFIID r, void **o)
{
    if (!memcmp(r, &kIID_IDirectSoundBuffer, 16) || !memcmp(r, &kIID_IDirectSoundBuffer8, 16)) { *o = s; s->refs++; return S_OK_; }
    if (!memcmp(r, &kIID_IDirectSound3DBuffer, 16) && !s->primary) { s->f3d.vtbl = g_3db_vt; *o = &s->f3d; s->refs++; return S_OK_; }
    if (!memcmp(r, &kIID_IDirectSound3DListener, 16) && s->primary) { s->f3d.vtbl = g_lis_vt; *o = &s->f3d; s->refs++; return S_OK_; }
    *o = NULL;
    if (O.log_sound) rh_log("sound: QI %08lx-… -> E_NOINTERFACE\n", (unsigned long)r->Data1);
    return E_NOINTERFACE_;
}
static ULONG WINAPI dsb_AddRef(dsb_t *s) { return (ULONG)++s->refs; }
static ULONG WINAPI dsb_Release(dsb_t *s)
{
    if (--s->refs > 0) return (ULONG)s->refs;
    if (!s->shared && s->data) pool_free(s->data);
    pool_free(s);
    return 0;
}
/* IDirectSoundBuffer8 */
static HRESULT WINAPI dsb_GetCaps(dsb_t *s, DWORD *caps) { if (caps && caps[0] >= 20) { caps[1] = s->flags; caps[2] = s->bytes; caps[3] = 0; caps[4] = 0; } return S_OK_; }
static HRESULT WINAPI dsb_GetCurrentPosition(dsb_t *s, DWORD *play, DWORD *write)
{
    g_ds_pos_reads++;
    uint32_t p = cursor(s);
    if (play) *play = p;
    if (write) {
        uint32_t block = s->fmt.nBlockAlign ? s->fmt.nBlockAlign : 4, ahead = rate(s) / 100u;   /* 10 ms */
        ahead -= ahead % block;
        *write = s->bytes ? (p + ((s->status & 1) ? ahead : 0)) % s->bytes : 0;
    }
    return S_OK_;
}
static HRESULT WINAPI dsb_GetFormat(dsb_t *s, WAVEFORMATEX *f, DWORD n, DWORD *w)
{
    if (f) memcpy(f, &s->fmt, n < sizeof s->fmt ? n : sizeof s->fmt);
    if (w) *w = sizeof s->fmt;
    return S_OK_;
}
static HRESULT WINAPI dsb_GetVolume(dsb_t *s, LONG *v) { *v = s->vol; return S_OK_; }
static HRESULT WINAPI dsb_GetPan(dsb_t *s, LONG *v) { *v = s->pan; return S_OK_; }
static HRESULT WINAPI dsb_GetFrequency(dsb_t *s, DWORD *v) { *v = s->freq ? s->freq : s->fmt.nSamplesPerSec; return S_OK_; }
static HRESULT WINAPI dsb_GetStatus(dsb_t *s, DWORD *st) { cursor(s); *st = s->status; return S_OK_; }
static HRESULT WINAPI dsb_Initialize(dsb_t *s, void *a, void *b) { (void)s; (void)a; (void)b; return S_OK_; }
static HRESULT WINAPI dsb_Lock(dsb_t *s, DWORD off, DWORD n, void **p1, DWORD *n1, void **p2, DWORD *n2, DWORD fl)
{
    if (fl & 1 /* DSBLOCK_FROMWRITECURSOR */) { DWORD w; dsb_GetCurrentPosition(s, NULL, &w); off = w; }
    if (fl & 2 /* DSBLOCK_ENTIREBUFFER */) { off = 0; n = s->bytes; }
    if (!s->bytes || off >= s->bytes || n > s->bytes) return DSERR_INVALIDPARAM_;
    uint8_t *d = s->shared ? s->shared->data : s->data;
    *p1 = d + off;
    if (off + n <= s->bytes) { *n1 = n; if (p2) *p2 = NULL; if (n2) *n2 = 0; }
    else { *n1 = s->bytes - off; if (p2) *p2 = d; if (n2) *n2 = n - *n1; }
    return S_OK_;
}
static HRESULT WINAPI dsb_Play(dsb_t *s, DWORD r1, DWORD prio, DWORD fl)
{
    (void)r1; (void)prio;
    cursor(s);
    s->status = 1 | ((fl & 1) ? 4 : 0);
    s->t0 = rh_vms();
    g_ds_plays++;
    if (O.log_sound) rh_log("sound: Play %p bytes %u loop %d f%u\n", (void *)s, s->bytes, (int)(fl & 1), g_frame);
    return S_OK_;
}
static HRESULT WINAPI dsb_SetCurrentPosition(dsb_t *s, DWORD p) { cursor(s); s->pos0 = s->bytes ? p % s->bytes : 0; s->t0 = rh_vms(); return S_OK_; }
static HRESULT WINAPI dsb_SetFormat(dsb_t *s, const WAVEFORMATEX *f) { if (f) memcpy(&s->fmt, f, sizeof s->fmt); return S_OK_; }
static HRESULT WINAPI dsb_SetVolume(dsb_t *s, LONG v) { s->vol = v; return S_OK_; }
static HRESULT WINAPI dsb_SetPan(dsb_t *s, LONG v) { s->pan = v; return S_OK_; }
static HRESULT WINAPI dsb_SetFrequency(dsb_t *s, DWORD v) { cursor(s); s->freq = v; return S_OK_; }
static HRESULT WINAPI dsb_Stop(dsb_t *s) { cursor(s); s->status = 0; return S_OK_; }
static HRESULT WINAPI dsb_Unlock(dsb_t *s, void *a, DWORD b, void *c, DWORD d) { (void)s; (void)a; (void)b; (void)c; (void)d; return S_OK_; }
static HRESULT WINAPI dsb_Restore(dsb_t *s) { (void)s; return S_OK_; }
static HRESULT WINAPI dsb_SetFX(dsb_t *s, DWORD n, void *a, DWORD *r) { (void)s; (void)n; (void)a; (void)r; return E_NOTIMPL_; }
static HRESULT WINAPI dsb_Acquire(dsb_t *s, DWORD f, DWORD n, DWORD *r) { (void)s; (void)f; (void)n; (void)r; return S_OK_; }
static HRESULT WINAPI dsb_GetObjectInPath(dsb_t *s, void *a, DWORD i, void *b, void **o) { (void)s; (void)a; (void)i; (void)b; *o = NULL; return E_NOTIMPL_; }
static void *DSB_VT[24] = {
    dsb_QI, dsb_AddRef, dsb_Release, dsb_GetCaps, dsb_GetCurrentPosition, dsb_GetFormat, dsb_GetVolume,
    dsb_GetPan, dsb_GetFrequency, dsb_GetStatus, dsb_Initialize, dsb_Lock, dsb_Play, dsb_SetCurrentPosition,
    dsb_SetFormat, dsb_SetVolume, dsb_SetPan, dsb_SetFrequency, dsb_Stop, dsb_Unlock, dsb_Restore,
    dsb_SetFX, dsb_Acquire, dsb_GetObjectInPath,
};

/* 3D facets: every setter succeeds, getters report zeros (sized structs keep dwSize) */
static HRESULT WINAPI f3_QI(facet_t *f, REFIID r, void **o) { return dsb_QI(f->owner, r, o); }
static ULONG WINAPI f3_AddRef(facet_t *f) { return dsb_AddRef(f->owner); }
static ULONG WINAPI f3_Release(facet_t *f) { return dsb_Release(f->owner); }
static HRESULT WINAPI f3_ok2(facet_t *f, void *a, void *b) { (void)f; (void)a; (void)b; return S_OK_; }
static HRESULT WINAPI f3_ok3(facet_t *f, void *a, void *b, void *c) { (void)f; (void)a; (void)b; (void)c; return S_OK_; }
static HRESULT WINAPI f3_ok4(facet_t *f, void *a, void *b, void *c, void *d) { (void)f; (void)a; (void)b; (void)c; (void)d; return S_OK_; }
static HRESULT WINAPI f3_ok7(facet_t *f, void *a, void *b, void *c, void *d, void *e, void *g, void *h)
{ (void)f; (void)a; (void)b; (void)c; (void)d; (void)e; (void)g; (void)h; return S_OK_; }
static HRESULT WINAPI f3_ok0(facet_t *f) { (void)f; return S_OK_; }
static HRESULT WINAPI f3_get_sized(facet_t *f, DWORD *p) { (void)f; if (p) { DWORD n = p[0]; memset(p, 0, n > 4 && n < 256 ? n : 4); p[0] = n; } return S_OK_; }
static HRESULT WINAPI f3_get_f(facet_t *f, float *v) { (void)f; if (v) *v = 0; return S_OK_; }
static HRESULT WINAPI f3_get_v(facet_t *f, float *v) { (void)f; if (v) v[0] = v[1] = v[2] = 0; return S_OK_; }
static HRESULT WINAPI f3_get_2v(facet_t *f, float *a, float *b) { (void)f; if (a) a[0] = a[1] = a[2] = 0; if (b) b[0] = b[1] = b[2] = 0; return S_OK_; }
static HRESULT WINAPI f3_get_2d(facet_t *f, DWORD *a, DWORD *b) { (void)f; if (a) *a = 0; if (b) *b = 0; return S_OK_; }
/* IDirectSound3DBuffer: GetAllParameters, GetConeAngles, GetConeOrientation, GetConeOutsideVolume,
 * GetMaxDistance, GetMinDistance, GetMode, GetPosition, GetVelocity, SetAllParameters,
 * SetConeAngles, SetConeOrientation, SetConeOutsideVolume, SetMaxDistance, SetMinDistance,
 * SetMode, SetPosition, SetVelocity (float args pass as 4-byte stack slots) */
static void *D3B_VT[21] = {
    f3_QI, f3_AddRef, f3_Release,
    f3_get_sized, f3_get_2d, f3_get_v, f3_get_f, f3_get_f, f3_get_f, f3_get_f /* GetMode: 1 arg */, f3_get_v, f3_get_v,
    f3_ok2, f3_ok3, f3_ok4, f3_ok2, f3_ok2, f3_ok2, f3_ok2, f3_ok4, f3_ok4,
};
/* IDirectSound3DListener: GetAllParameters, GetDistanceFactor, GetDopplerFactor, GetOrientation,
 * GetPosition, GetRolloffFactor, GetVelocity, SetAllParameters, SetDistanceFactor,
 * SetDopplerFactor, SetOrientation(7 floats + flag), SetPosition, SetRolloffFactor, SetVelocity,
 * CommitDeferredSettings */
static void *LIS_VT[18] = {
    f3_QI, f3_AddRef, f3_Release,
    f3_get_sized, f3_get_f, f3_get_f, f3_get_2v, f3_get_v, f3_get_f, f3_get_v,
    f3_ok2, f3_ok2, f3_ok2, f3_ok7, f3_ok4, f3_ok2, f3_ok4, f3_ok0,
};

/* IDirectSound8 */
static HRESULT WINAPI ds_QI(ds_t *s, REFIID r, void **o) { (void)r; *o = s; s->refs++; return S_OK_; }
static ULONG WINAPI ds_AddRef(ds_t *s) { return (ULONG)++s->refs; }
static ULONG WINAPI ds_Release(ds_t *s) { return (ULONG)(s->refs > 0 ? --s->refs : 0); }
static HRESULT WINAPI ds_CreateSoundBuffer(ds_t *ds, const DSBUFFERDESC *d, dsb_t **out, void *outer)
{
    (void)ds; (void)outer;
    dsb_t *s = dsb_new();
    s->flags = d->dwFlags;
    s->primary = (d->dwFlags & 1) != 0;   /* DSBCAPS_PRIMARYBUFFER */
    if (d->lpwfxFormat) memcpy(&s->fmt, d->lpwfxFormat, sizeof s->fmt);
    else { s->fmt.wFormatTag = 1; s->fmt.nChannels = 2; s->fmt.nSamplesPerSec = 44100; s->fmt.wBitsPerSample = 16; s->fmt.nBlockAlign = 4; s->fmt.nAvgBytesPerSec = 176400; }
    s->bytes = s->primary ? 0 : d->dwBufferBytes;
    if (s->bytes) s->data = pool_alloc(s->bytes);
    *out = s;
    if (O.log_sound) rh_log("sound: CreateSoundBuffer flags %lx bytes %u rate %u -> %p f%u\n", (unsigned long)d->dwFlags, s->bytes, s->fmt.nSamplesPerSec, (void *)s, g_frame);
    return S_OK_;
}
static HRESULT WINAPI ds_GetCaps(ds_t *s, DWORD *caps)
{
    (void)s;
    if (caps && caps[0] >= 96) { DWORD n = caps[0]; memset(caps, 0, n); caps[0] = n; caps[1] = 0x0f5f; caps[2] = 100; caps[3] = 200000; }
    return S_OK_;
}
static HRESULT WINAPI ds_DuplicateSoundBuffer(ds_t *ds, dsb_t *src, dsb_t **out)
{
    (void)ds;
    dsb_t *s = dsb_new();
    s->flags = src->flags; s->fmt = src->fmt; s->bytes = src->bytes; s->freq = src->freq;
    s->shared = src->shared ? src->shared : src;
    s->shared->refs++;
    *out = s;
    return S_OK_;
}
static HRESULT WINAPI ds_ok1(ds_t *s, void *a) { (void)s; (void)a; return S_OK_; }
static HRESULT WINAPI ds_ok2(ds_t *s, void *a, void *b) { (void)s; (void)a; (void)b; return S_OK_; }
static HRESULT WINAPI ds_ok0(ds_t *s) { (void)s; return S_OK_; }
static HRESULT WINAPI ds_GetSpeakerConfig(ds_t *s, DWORD *c) { (void)s; *c = 4; return S_OK_; }   /* DSSPEAKER_STEREO */
static void *DS_VT[12] = {
    ds_QI, ds_AddRef, ds_Release, ds_CreateSoundBuffer, ds_GetCaps, ds_DuplicateSoundBuffer,
    ds_ok2 /* SetCooperativeLevel */, ds_ok0 /* Compact */, ds_GetSpeakerConfig, ds_ok1 /* SetSpeakerConfig */,
    ds_ok1 /* Initialize */, ds_ok1 /* VerifyCertification */,
};
static ds_t *g_ds;

typedef BOOL (CALLBACK *enumcb_t)(LPGUID, LPCSTR, LPCSTR, LPVOID);
static HRESULT WINAPI my_DirectSoundEnumerateA(enumcb_t cb, LPVOID ctx)
{
    rh_log("sound: DirectSoundEnumerateA → one device (fake, silent)\n");
    cb(NULL, "Primary Sound Driver", "", ctx);
    return S_OK_;
}
static HRESULT WINAPI my_DirectSoundCreate8(LPCGUID g, ds_t **out, void *outer)
{
    (void)g; (void)outer;
    *out = g_ds; g_ds->refs++;
    rh_log("sound: DirectSoundCreate8 = fake\n");
    return S_OK_;
}

void rh_sound_install(void)
{
    g_dsb_vt = DSB_VT; g_3db_vt = D3B_VT; g_lis_vt = LIS_VT;
    rh_api_vtbl("IDirectSound8", DS_VT, "311423312222", "QueryInterface AddRef Release CreateSoundBuffer GetCaps DuplicateSoundBuffer SetCooperativeLevel Compact GetSpeakerConfig SetSpeakerConfig Initialize VerifyCertification");
    rh_api_vtbl("IDirectSoundBuffer8", DSB_VT, "311234222238422222151445", "QueryInterface AddRef Release GetCaps GetCurrentPosition GetFormat GetVolume GetPan GetFrequency GetStatus Initialize Lock Play SetCurrentPosition SetFormat SetVolume SetPan SetFrequency Stop Unlock Restore SetFX AcquireResources GetObjectInPath");
    rh_api_vtbl("IDirectSound3DBuffer", D3B_VT, "311232222222345333355", "QueryInterface AddRef Release GetAllParameters GetConeAngles GetConeOrientation GetConeOutsideVolume GetMaxDistance GetMinDistance GetMode GetPosition GetVelocity SetAllParameters SetConeAngles SetConeOrientation SetConeOutsideVolume SetMaxDistance SetMinDistance SetMode SetPosition SetVelocity");
    rh_api_vtbl("IDirectSound3DListener", LIS_VT, "311222322233385351", "QueryInterface AddRef Release GetAllParameters GetDistanceFactor GetDopplerFactor GetOrientation GetPosition GetRolloffFactor GetVelocity SetAllParameters SetDistanceFactor SetDopplerFactor SetOrientation SetPosition SetRolloffFactor SetVelocity CommitDeferredSettings");
    g_ds = rh_fixed_alloc(sizeof *g_ds); g_ds->vtbl = DS_VT; g_ds->refs = 1;
    if (!iat_override_ord("DSOUND.dll", 2, my_DirectSoundEnumerateA)) rh_fatal("rh_sound: DSOUND!2 not imported");
    if (!iat_override_ord("DSOUND.dll", 11, my_DirectSoundCreate8)) rh_fatal("rh_sound: DSOUND!11 not imported");
}
void rh_sound_report(void)
{
    rh_log("sound: buffers=%ld plays=%ld cursor-reads=%ld pool=+%uK\n", g_ds_buffers, g_ds_plays, g_ds_pos_reads,
           g_pool_top ? (g_pool_top - POOL_LO) >> 10 : 0);
}

/* rh_snap.c */
int rh_sound_range(uint32_t *lo, uint32_t *hi) { if (!g_pool_top || g_pool_top == POOL_LO) return 0; *lo = POOL_LO; *hi = g_pool_top; return 1; }
void rh_sound_snapreg(void)
{
    rh_snap_register("pool_top", &g_pool_top, sizeof g_pool_top); rh_snap_register("pool_free", g_pool_free, sizeof g_pool_free);
    rh_snap_register("ds_buffers", &g_ds_buffers, sizeof g_ds_buffers); rh_snap_register("ds_plays", &g_ds_plays, sizeof g_ds_plays);
    rh_snap_register("ds_pos_reads", &g_ds_pos_reads, sizeof g_ds_pos_reads);
}
