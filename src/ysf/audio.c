/* ysf/audio.c — see ysf/audio.h. x87: 24-bit in game; the float stores forced (f32). */
#include "ysf/audio.h"
#include "crt.h"
#include "gfile.h"
#include "geax.h"
#include "gaudmgr.h"
#include "gquitdev.h"
#include "rtext.h"
#include "system.h"
#include "ysf/d3dcore.h"
#include <string.h>
#include "sysapi.h"

yaudio_refs g_yaudio;
yaudio_calls g_yaudio_calls;

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* the CRT's intrinsics take and give the x87 stack: st1 ^ st0; log10 st0 */
static long double ci_pow(long double x, long double y)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(g_yaudio.ci_pow), "0"(y), "u"(x) : "st(1)", "eax", "ecx", "edx", "cc", "memory");
    return r;
}
static long double ci_log10(long double x)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(g_yaudio.ci_log10), "0"(x) : "eax", "ecx", "edx", "cc", "memory");
    return r;
}

/* YSF_00514410 (cdecl): a volume 0..0x400 under a master volume in hundredths of a dB: 10 ^ ((v · 6000 / 1024 − 2000, at least 0) / 2000) ·
 * master / 1024 = r; under 1e-6: −10000, else 2000 · log10(r) − 4000 */
int32_t vol_db(int32_t v, int32_t master)
{
    float a = f32((long double)v * 6000.0 * 0x1p-10 - 2000.0);
    if (0.0f > a) a = 0.0f;
    a = f32((long double)a / 2000.0);
    float r = f32(ci_pow(10.0L, a));                                             /* 0x51445d */
    const float m = f32((long double)master * 0x1p-10);
    r = f32((long double)r * m);
    if (r < 0x1.0c6f7ap-20f) return -10000;
    r = f32(ci_log10(r));                                                        /* 0x51449f */
    return -4000 - crt_ftol((long double)r * -20.0 * 100.0);
}

/* YSF_00515630 (EAX c, EDI v): a change of the volume set on the buffer: under the music's master, for an effect then under the effects' */
void ychan_set(yo_chan *c, int32_t v)
{
    if (c->cur == v) return;
    c->cur = v;
    IDirectSoundBuffer_SetVolume(c->buf, vol_db(v, *g_yaudio.vol_bgm));
    if (c->se) IDirectSoundBuffer_SetVolume(c->buf, vol_db(v, *g_yaudio.vol_se));
}

/* YSF_005155d0 (ESI; Ys VI 0x4d5870): a running fade's volume now: from + (to − from) · t / dur, t = |now − t0|; at its end the target */
void ychan_fade(yo_chan *c)
{
    if (!c->dur) return;
    int32_t v = c->to;
    const int32_t d = (int32_t)(g_sys.timeGetTime() - c->t0), dur = c->dur;
    const int32_t t = d < 0 ? (int32_t)(0u - (uint32_t)d) : d;
    if (t < dur) v = (int32_t)((uint32_t)(v - c->from) * (uint32_t)t) / dur + c->from;
    else c->dur = 0;
    ychan_set(c, v);
}

/* YSF_00515680 (ESI): the volume it has, set again (a master volume changed) */
void ychan_apply(yo_chan *c)
{
    if (!c->buf) return;
    IDirectSoundBuffer_SetVolume(c->buf, vol_db(c->cur, *g_yaudio.vol_bgm));
    if (c->se) IDirectSoundBuffer_SetVolume(c->buf, vol_db(c->cur, *g_yaudio.vol_se));
}

/* ---------------------------------------------------------------- the lock, the slots */

static void queue_lock(void)
{
    EnterCriticalSection(g_gsound.lock);
    *g_gsound.locked = 1;
}
static void queue_unlock(void)
{
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* |a − b| as retail's cdq / xor / sub (INT_MIN stays negative) */
static int32_t abs_diff(uint32_t a, uint32_t b)
{
    const uint32_t d = a - b, m = (uint32_t)((int32_t)d >> 31);
    return (int32_t)((d ^ m) - m);
}

/* a stream's volume full at once, no fade */
static void chan_full(yo_stream *s, int32_t v)
{
    if (!s->buf) return;
    ychan_set(&s->chan, v);
    s->chan.dur = 0;
}

/* a fade from the volume it has */
static void chan_to(yo_chan *c, int32_t to, int32_t ms)
{
    c->from = c->cur;
    c->to = to;
    c->dur = ms;
    c->t0 = g_sys.timeGetTime();
}

/* YSF_00514b00 (cdecl; Ys VI 0x4d5910): command 1, the stream `id` plays (+0x10 bit 0: looping), from full volume */
void ycmd_play(const gs_slot *c)
{
    yo_stream **p = &g_yaudio.streams[c->id];
    if (!*p) return;
    chan_full(*p, 0x400);
    yogg_volume(*p);                                                             /* 0x514b40 */
    yogg_play(*p, (uint8_t)c->loop & 1);                                         /* 0x514b53 */
}

/* YSF_00514b60 (EAX): command 8, the voices' stream: once */
void ycmd_voice_play(const gs_slot *c)
{
    yo_stream **p = &g_yaudio.streams[c->id];
    if (!*p) return;
    chan_full(*p, 0x400);
    yogg_volume(*p);                                                             /* 0x514b9b */
    yogg_play(*p, 0);                                                            /* 0x514ba6 */
}

/* YSF_00514bb0 (EAX; Ys VI 0x4d5960): command 3, the stream to volume +0x10 over +0x14 ms (0: at once) */
void ycmd_volume(const gs_slot *c)
{
    yo_stream *s = g_yaudio.streams[c->id];
    if (!s) return;
    const int32_t ms = (int32_t)c->vol, v = (int32_t)c->loop;
    if (!ms) chan_full(s, v);
    else if (s->chan.cur != v) chan_to(&s->chan, v, ms);
}

/* YSF_00514c10 (ECX): command 9, the stream fades out over +0x10 ms (0: 200) unless it is silent */
void ycmd_voice_stop(const gs_slot *c)
{
    yo_stream *s = g_yaudio.streams[c->id];
    if (!s) return;
    const int32_t ms = (int32_t)c->loop;
    if (s->chan.cur) chan_to(&s->chan, 0, ms ? ms : 200);
}

/* YSF_00514c70 (EAX): command 7, the bank's voices fade to +0x10 over +0x14 ms, none stops there */
void ycmd_bank_volume(const gs_slot *c)
{
    ga_bank_fade((gs_bank *)((uintptr_t)*g_gsound.banks + (uint32_t)c->id * (uint32_t)sizeof(gs_bank)), 0, (int32_t)c->loop, (int32_t)c->vol, 0);
}

/* YSF_00514cf0 (ESI): the music fades out over ms: its volume to 0 (command 3), then its stop (command 2, ms later); under 2 slots free: nothing */
void ymusic_fade(int32_t ms)
{
    queue_lock();
    if (*g_gsound.slots_free >= 2) {
        gs_slot *s = gs_slot_alloc(3, 0, *g_yaudio.cur);
        if (s) {
            s->loop = 0;
            s->vol = (uint32_t)ms;
        }
        gs_slot_alloc(2, (uint32_t)ms, *g_yaudio.cur);
    }
    queue_unlock();
}

/* the stream s stopped and closed for a new file: its slots gone (the caller's), the refill waited for */
static void stream_reset(yo_stream **p)
{
    yogg_stop(*p);
    LeaveCriticalSection(g_gsound.lock);
    yo_stream *s = *p;
    *g_gsound.locked = 0;
    if (s->busy) {
        do g_sys.SleepEx(1, 1);
        while ((*p)->busy);
    }
    yogg_close(*p);
}

/* the file's first 0x4000 bytes (its size when that is less) read through the scratch block when it is free: the cache's */
static void prefetch(const char *path)
{
    gfile f;
    file_ctor(&f);
    if (file_open_read(&f, path, FILE_FLAG_SEQUENTIAL_SCAN) >= 0) {
        uint32_t n = file_size(&f);
        if (n > 0x4000u) n = 0x4000u;
        void *b = scratch_take(n);
        if (b) {
            file_read(&f, b, n, NULL);
            scratch_give(b);
        }
    }
    file_dtor(&f);
}

/* YSF_00514d60 (cdecl; Ys VI 0x4d50a0): the music `name` in the other stream: with 3 slots free, that stream's waiting commands (1, 2, 3)
 * dropped, stopped, closed; the directory's file name + the class's extension touched, opened (DSBCAPS 0x10088), command 1 queued */
void ymusic_play(const char *name, int32_t loop)
{
    EnterCriticalSection(g_gsound.lock);
    uint32_t nfree = *g_gsound.slots_free;
    *g_gsound.locked = 1;
    if (nfree < 3) {
        queue_unlock();
        return;
    }
    const int32_t id = *g_yaudio.cur ^ 1;
    *g_yaudio.cur = id;
    yo_stream **p = &g_yaudio.streams[id];
    for (int i = 0; i < GS_NSLOT; i++) {
        gs_slot *s = &g_gsound.slots[i];
        if (s->id == id && (s->cmd == 2 || s->cmd == 1 || s->cmd == 3)) {
            nfree++;
            s->cmd = 0;
        }
    }
    *g_gsound.slots_free = nfree;
    stream_reset(p);
    char path[0x104];
    strcpy(path, g_yaudio.cfg->bgm_dir);                                         /* 0x514e67 sprintf "%s%s%s" */
    strcat(path, name);
    strcat(path, yogg_ext(*p));
    prefetch(path);
    if (!yogg_open(*p, path, 0x10088)) return;                                   /* 0x514f6f */
    queue_lock();
    gs_slot *s = gs_slot_alloc(1, 0, *g_yaudio.cur);
    if (s) {
        s->loop = (uint32_t)loop;
        strcpy((char *)&s->vol, name);
    }
    queue_unlock();
}

/* YSF_00515010 (ECX, stack): the voice `name` in the third stream, "release\vo\<name>.ogg"; a volume over 0x400: nothing (else unread) */
void yvoice_play(const char *name, int32_t vol)
{
    EnterCriticalSection(g_gsound.lock);
    uint32_t nfree = *g_gsound.slots_free;
    *g_gsound.locked = 1;
    if (nfree < 3 || vol > 0x400) {
        queue_unlock();
        return;
    }
    yo_stream **p = &g_yaudio.streams[2];
    for (int i = 0; i < GS_NSLOT; i++) {
        gs_slot *s = &g_gsound.slots[i];
        if (s->id == 2 && (s->cmd == 8 || s->cmd == 9)) {
            s->cmd = 0;
            nfree++;
        }
    }
    *g_gsound.slots_free = nfree;
    stream_reset(p);
    char path[0x104];
    strcpy(path, "release\\vo\\");                                               /* 0x515115 sprintf "release\\vo\\%s%s" */
    strcat(path, name);
    strcat(path, yogg_ext(*p));
    prefetch(path);
    if (!yogg_open(*p, path, 0x10088)) return;                                   /* 0x515226 */
    queue_lock();
    gs_slot *s = gs_slot_alloc(8, 0, 2);
    if (s) strcpy((char *)&s->loop, name);
    queue_unlock();
}

/* YSF_005152c0 (cdecl): the music to volume v over ms (command 3) */
void ymusic_volume(int32_t v, int32_t ms)
{
    queue_lock();
    if (*g_gsound.slots_free >= 1) {
        gs_slot *s = gs_slot_alloc(3, 0, *g_yaudio.cur);
        if (s) {
            s->loop = (uint32_t)v;
            s->vol = (uint32_t)ms;
        }
    }
    queue_unlock();
}

/* YSF_00515320 (EAX): the voice fades out over ms (0: 200) (command 9) */
void yvoice_stop(uint32_t ms)
{
    queue_lock();
    if (!ms) ms = 200;
    if (*g_gsound.slots_free >= 1) {
        gs_slot *s = gs_slot_alloc(9, 0, 2);
        if (s) s->loop = ms;
    }
    queue_unlock();
}

/* YSF_00515490 (cdecl): the effect `id` fades out over ms, then stops (command 6) */
void ybank_fade(int32_t id, int32_t ms)
{
    if (!*g_gsound.banks) return;
    queue_lock();
    if (*g_gsound.slots_free >= 1) {
        gs_slot *s = gs_slot_alloc(6, 0, id);
        if (s) s->loop = (uint32_t)ms;
    }
    queue_unlock();
}

/* YSF_00515570 (cdecl): the effect `id` to volume v over ms (command 7) */
void ybank_volume(int32_t id, int32_t v, int32_t ms)
{
    if (!*g_gsound.banks) return;
    queue_lock();
    if (*g_gsound.slots_free >= 1) {
        gs_slot *s = gs_slot_alloc(7, 0, id);
        if (s) {
            s->loop = (uint32_t)v;
            s->vol = (uint32_t)ms;
        }
    }
    queue_unlock();
}

/* YSF_005154f0 (cdecl; Ys VI 0x4d54f0, its ms 1500 here): every bank (all = 0: not those with flag 8) fades out and stops */
void ybanks_fade(int32_t all)
{
    if (!*g_gsound.banks) return;
    EnterCriticalSection(g_gsound.lock);
    gs_bank *b = *g_gsound.banks;
    *g_gsound.locked = 1;
    if (b)
        for (uint32_t n = g_yaudio.cfg->nbanks; n; n--, b++)
            if (all || !(b->fx.flags & 8)) ga_bank_fade(b, 0, 0, 1500, 1);
    queue_unlock();
}

/* YSF_005156d0 (EAX): the music's master volume, set on its two streams; no device: nothing */
void yvol_music(int32_t v)
{
    if (!*g_yaudio.ds) return;
    *g_yaudio.vol_bgm = v;
    for (int i = 0; i < 2; i++) yogg_volume(g_yaudio.streams[i]);                /* 0x5156ec */
}

/* YSF_00515700 (EAX): the effects' */
void yvol_banks(int32_t v)
{
    if (!*g_yaudio.ds) return;
    const uint32_t n = g_yaudio.cfg->nbanks;
    *g_yaudio.vol_bank = v;
    for (uint32_t i = 0; i < n; i++) ga_bank_volume(&(*g_gsound.banks)[i]);
}

/* YSF_00516470 (ESI, stack; Ys VI 0x4d6000): the bank is in use: a play waits, or a voice plays that started under `window` ms ago (0: any) */
int32_t ybank_busy(const gs_bank *b, int32_t window)
{
    const uint32_t now = *g_yaudio.now;
    if (!b->voice) return 0;
    if (b->pending) return 1;
    for (uint32_t i = 0; i < b->fx.nvoice; i++) {
        DWORD st = 0;
        IDirectSoundBuffer_GetStatus(b->voice[i].buf, &st);
        if ((st & 1) && (!window || abs_diff(now, b->voice[i].t0) < window)) return 1;
    }
    return 0;
}

/* ---------------------------------------------------------------- the EAX objects, the banks' memory */

static void release(void *x)
{
    IUnknown **p = x;
    if (!*p) return;
    (*p)->lpVtbl->Release(*p);
    *p = NULL;
}

/* YSF_00515870: EAXSource's constructor */
gs_eax *yeaxsrc_init(gs_eax *x)
{
    x->props = NULL;
    x->unk_08 = 0;
    x->vtbl = g_gsound.eax_vtbl;
    memset(x->unk_0c, 0, sizeof x->unk_0c);
    return x;
}

/* YSF_00515900: EAXSource's destructor (EAXInterface's) */
void yeaxsrc_free(gs_eax *x)
{
    x->vtbl = g_yogg.vt_iface;
    release(&x->props);
}

/* YSF_005158e0 (thiscall; EAXSource +0x00), YSF_00515790 (EAXInterface +0x00): the deleting destructors */
gs_eax *yeaxsrc_del(gs_eax *x, uint32_t flags)
{
    yeaxsrc_free(x);
    if (flags & 1) g_yogg_calls.op_delete(x);
    return x;
}
gs_eax *yeaxi_del(gs_eax *x, uint32_t flags) { return yeaxsrc_del(x, flags); }

/* YSF_005157d0: EAXListener's destructor: its buffers and interface, then EAXInterface's */
void yeaxl_free(gm_eaxl *x)
{
    x->vt = g_yogg.vt_listener;
    gqd_eaxl_clean(x);
    x->vt = g_yogg.vt_iface;
    release(&x->iface);
}

/* YSF_00515850 (thiscall; EAXListener +0x00) */
gm_eaxl *yeaxl_del(gm_eaxl *x, uint32_t flags)
{
    yeaxl_free(x);
    if (flags & 1) g_yogg_calls.op_delete(x);
    return x;
}

/* YSF_00516110, YSF_00516160 (thiscall): a voice's constructor, destructor: its EAX object's */
gs_voice *yvoice_ctor(gs_voice *v)
{
    yeaxsrc_init(&v->eax);
    return v;
}
void yvoice_dtor(gs_voice *v) { yeaxsrc_free(&v->eax); }

/* YSF_005161b0 (EDI): a bank's voices released (EAX, 3D facet, buffer), destroyed the last first, delete[]'d; its flags 0 */
void ybank_free(gs_bank *b)
{
    if (b->voice) {
        for (uint32_t i = 0; i < b->fx.nvoice; i++) {
            gs_voice *v = &b->voice[i];
            gqd_eax_release((gqd_eaxi *)(void *)&v->eax);                        /* 0x5161d1 (virtual: EAXInterface's +0x04) */
            release(&v->buf3d);
            release(&v->buf);
            gs_voice_init(v);
        }
        if (b->voice) {
            uint32_t *blk = (uint32_t *)(void *)b->voice - 1;
            for (int32_t i = (int32_t)blk[0]; --i >= 0;) yvoice_dtor(&b->voice[i]);
            g_sys.delete_arr(blk);
            b->voice = NULL;
        }
    }
    b->fx.flags = 0;
}

void ywave_free(yo_wave *w)
{
    if (!w->buf) return;
    g_sys.delete_arr(w->buf);
    w->buf = NULL;
}

/* ---------------------------------------------------------------- start, end, pause */

/* YSF_00515980 (Ys VI 0x4d5d00): at the configured index the default device is made (0 ends the walk) */
BOOL CALLBACK yds_enum(LPGUID g, LPCSTR desc, LPCSTR mod, LPVOID ctx)
{
    ya_enum *e = ctx;
    (void)g; (void)desc; (void)mod;
    if (e->cfg->device == e->n && g_yaudio_calls.ds_create(NULL, g_yaudio.ds, NULL) >= 0) return FALSE;
    e->n++;
    return TRUE;
}

/* YSF_005159c0 (EDI; Ys VI 0x4d6570): DirectSound: the device (none: 0, no sound), priority level, the primary buffer in the configured
 * format, whether 3D buffers must be static, the listener with its defaults, EAX when asked for (plain environment), the primary plays */
int32_t yds_init(const ya_cfg *cfg)
{
    IDirectSoundBuffer *b = NULL;
    ya_enum e = { 0, cfg };
    HRESULT r = g_yaudio_calls.ds_enum(g_yaudio_calls.enum_cb, &e);              /* 0x5159ee */
    if (r < 0 || !*g_yaudio.ds) goto out;
    r = IDirectSound8_SetCooperativeLevel(*g_yaudio.ds, cfg->hwnd, DSSCL_PRIORITY);
    if (r < 0) goto out;
    DSBUFFERDESC d;
    memset(&d, 0, sizeof d);
    d.dwSize = 0x24;
    d.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
    r = IDirectSound8_CreateSoundBuffer(*g_yaudio.ds, &d, &b, NULL);
    if (r < 0) goto out;
    WAVEFORMATEX f;
    memset(&f, 0, sizeof f);
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = cfg->channels;
    f.nSamplesPerSec = cfg->rate;
    f.wBitsPerSample = cfg->bits;
    f.nBlockAlign = (WORD)((uint32_t)(cfg->bits >> 3) * cfg->channels);
    f.nAvgBytesPerSec = (uint32_t)f.nBlockAlign * cfg->rate;
    r = IDirectSoundBuffer_SetFormat(b, &f);
    if (r < 0) goto out;
    DSCAPS c;
    memset(&c, 0, sizeof c);                                                     /* retail: the stack's */
    c.dwSize = 0x60;
    IDirectSound8_GetCaps(*g_yaudio.ds, &c);
    *g_yaudio.hw_static_only = 0;
    if (c.dwMaxHw3DStaticBuffers && !c.dwMaxHwMixingStreamingBuffers) *g_yaudio.hw_static_only = 1;
    r = IDirectSoundBuffer_QueryInterface(b, g_yaudio.iid_listener, (void **)g_yaudio.listener);
    if (r < 0) goto out;
    r = IDirectSound3DListener_SetAllParameters(*g_yaudio.listener, g_gs_listener.params, DS3D_DEFERRED);
    if (r < 0) goto out;
    IDirectSound3DListener_CommitDeferredSettings(*g_yaudio.listener);
    if (cfg->eax) {
        gm_eaxl *x = g_yogg.eaxl;
        if (!eax_probe(g_geax.level, (IDirectSoundBuffer **)(void *)&GEAX_BUF(x), (IDirectSound3DBuffer **)(void *)&GEAX_B3D(x),
                       (IKsPropertySet **)(void *)&x->iface, *g_yaudio.ds, f.nSamplesPerSec, f.wBitsPerSample))
            eaxl_census(x);
        const float env[2] = { 0.0f, 1.0f };
        if (x->iface) eaxl_env(x, env);
    }
    IDirectSoundBuffer_Play(b, 0, 0, DSBPLAY_LOOPING);
    r = 0;
out:
    if (b) IDirectSoundBuffer_Release(b);
    return r;
}

/* YSF_00514930 (Ys VI 0x4d4b20): the three streams on the device, the third with the voices' volume; the banks' array */
int32_t ystreams_init(void)
{
    for (int i = 0; i < 3; i++) {
        yo_stream *s = g_yaudio_calls.op_new(sizeof(yo_stream));                 /* 0x514965 */
        if (s) yogg_init(s);
        IDirectSound8 *ds = *g_yaudio.ds;
        g_yaudio.streams[i] = s;
        s->ds = ds;
        if (ds) IDirectSound8_AddRef(ds);
    }
    g_yaudio.streams[2]->chan.se = 1;
    const uint32_t n = g_yaudio.cfg->nbanks;
    if (n) {
        const uint64_t m = (uint64_t)n * sizeof(gs_bank);
        const uint32_t sz = (m >> 32) ? 0xffffffffu : (uint32_t)m;               /* seto; neg; or */
        uint32_t *blk = g_sys.new_arr(sz + 4 < sz ? 0xffffffffu : sz + 4);
        gs_bank *b = NULL;
        if (blk) {
            b = (gs_bank *)(void *)(blk + 1);
            blk[0] = n;
            for (uint32_t i = 0; i < n; i++) ga_bank_ctor(&b[i]);
        }
        *(gs_bank **)(uintptr_t)g_gsound.banks = b;
    }
    return 0;
}

/* YSF_005147e0 (cdecl; Ys VI 0x4d5b90): the sound manager: the configuration kept, the decoder's library, the streams, the three volumes,
 * the thread (priority 15; its affinity when a mask is given); no device: 0 and nothing */
int32_t yaudio_init(const ya_cfg *cfg, uint32_t affinity)
{
    gm_thread *t = g_yaudio.thread;
    if (!*g_yaudio.ds) return 0;
    memcpy(g_yaudio.cfg, cfg, sizeof *cfg);
    vorbis_load(cfg->use_wu);
    int32_t r = ystreams_init();
    if (r < 0) return r;
    yvol_music(cfg->vol_bgm);
    yvol_banks(cfg->vol_bank);
    if (*g_yaudio.ds) {
        *g_yaudio.vol_se = cfg->vol_voice;
        yogg_volume(g_yaudio.streams[2]);                                        /* 0x51484f */
    }
    *g_yaudio.priority = 15;
    if (t->thread) g_yaudio_calls.prio(t->thread, 15);
    r = dc_thread_start();
    if (r >= 0 && affinity) g_yaudio_calls.affinity(t->thread, affinity);
    return r;
}

/* YSF_00514a40 (Ys VI 0x4d4c80): the banks destroyed, the last first, delete[]'d; the streams deleted, the last first */
void ysound_cleanup(void)
{
    gs_bank **banks = (gs_bank **)(uintptr_t)g_gsound.banks, *b = *banks;
    if (b) {
        uint32_t *blk = (uint32_t *)(void *)b - 1;
        for (int32_t i = (int32_t)blk[0]; --i >= 0;) ybank_free(&b[i]);
        g_sys.delete_arr(blk);
        *banks = NULL;
    }
    for (int i = 2; i >= 0; i--)
        if (g_yaudio.streams[i]) {
            yogg_del(g_yaudio.streams[i], 1);                                    /* 0x514a82 */
            g_yaudio.streams[i] = NULL;
        }
}

/* YSF_005148a0 (Ys VI 0x4d4be0): the streams closed, the thread ended (500 ms), everything freed, the decoder's library */
void yaudio_quit(void)
{
    queue_lock();
    for (int i = 2; i >= 0; i--)
        if (g_yaudio.streams[i]) yogg_close(g_yaudio.streams[i]);                /* 0x5148cb */
    queue_unlock();
    gqd_thread_stop(g_yaudio.thread, 500);
    ysound_cleanup();
    if (*g_yogg.module) {
        g_yaudio_calls.lib_free(*g_yogg.module);
        *g_yogg.module = NULL;
    }
    if (*g_yogg.use_wu) {
        gam_wu_unload();
        *g_yogg.use_wu = 1;
    }
}

/* YSF_005144d0 (cdecl; Ys VI 0x4d4a60): the window loses (0) / regains (1) the focus: the device compacted (on), the plain EAX environment
 * or the kept one, the streams stopped / resumed, the thread told to suspend itself / resumed */
void ysnd_pause(uint8_t on)
{
    gm_thread *t = g_yaudio.thread;
    if (!*g_yaudio.ds) return;
    if (on) {
        IDirectSound8_Compact(*g_yaudio.ds);
        if (g_yogg.eaxl->iface) eaxl_env(g_yogg.eaxl, g_yaudio.env_on);
    } else {
        const float env[2] = { 0.0f, 1.0f };
        if (g_yogg.eaxl->iface) eaxl_env(g_yogg.eaxl, env);
    }
    if (!t->thread) return;
    queue_lock();
    for (int i = 2; i >= 0; i--) {
        yo_stream *s = g_yaudio.streams[i];
        if (!s) continue;
        if (on) yogg_resume(s);                                                  /* 0x514564 */
        else yogg_stop(s);
    }
    queue_unlock();
    if (!on) {
        t->flags |= 2;
    } else if (t->thread) {
        t->flags &= ~2u;
        g_yaudio_calls.resume(t->thread);
    }
}

static gs_bank *bank_at(int32_t id) { return (gs_bank *)((uintptr_t)*g_gsound.banks + (uint32_t)id * (uint32_t)sizeof(gs_bank)); }

/* one pass of the thread: the first command due runs (one a pass), the 3D settings committed, the banks' and the streams' steps, the
 * requests to end / to suspend, the rest of 16 ms slept */
static void thread_pass(void)
{
    const uint32_t t0 = g_sys.timeGetTime();
    queue_lock();
    const uint32_t now = g_sys.timeGetTime();
    *g_yaudio.now = now;
    for (int i = 0; i < GS_NSLOT; i++) {
        gs_slot *c = &g_gsound.slots[i];
        if (!c->cmd || (c->delay && abs_diff(now, c->time) < (int32_t)c->delay)) continue;
        switch (c->cmd) {
        case 1: ycmd_play(c); break;
        case 2:
            if (g_yaudio.streams[c->id]) yogg_stop(g_yaudio.streams[c->id]);     /* 0x514674 */
            break;
        case 3: ycmd_volume(c); break;
        case 4: ga_bank_play(bank_at(c->id), now, (int32_t)c->loop, (int32_t)c->vol, NULL); break;
        case 5: ga_bank_play(bank_at(c->id), now, (int32_t)c->loop, 0x400, c->at); break;
        case 6: ga_bank_fade(bank_at(c->id), 0, 0, (int32_t)c->loop, 1); break;
        case 7: ycmd_bank_volume(c); break;
        case 8: ycmd_voice_play(c); break;
        case 9: ycmd_voice_stop(c); break;
        default: break;
        }
        ++*g_gsound.slots_free;
        c->cmd = 0;
        break;
    }
    queue_unlock();
    if (*g_gs_listener.commit) {
        IDirectSound3DListener *l = *g_yaudio.listener;
        *g_gs_listener.commit = 0;
        IDirectSound3DListener_CommitDeferredSettings(l);
    }
    const uint32_t n = g_yaudio.cfg->nbanks;
    for (uint32_t i = 0; i < n; i++) ga_bank_tick(bank_at((int32_t)i));
    for (int i = 0; i < 3; i++) yogg_refill(g_yaudio.streams[i]);                /* 0x51474b */
    const volatile uint32_t *fl = &g_yaudio.thread->flags;
    if (*fl) {
        if (*fl & 1) g_yaudio_calls.endthread(*g_yaudio.exit_code);              /* 0x514770 */
        if (*fl & 2) g_yaudio_calls.suspend(g_yaudio.thread->thread);            /* 0x51478a */
    }
    const int32_t rest = 16 - abs_diff(g_sys.timeGetTime(), t0);
    g_sys.SleepEx(rest < 0 ? 0 : (uint32_t)rest, 1);                             /* 0x5147ab */
}

/* YSF_005145c0 (stdcall; Ys VI 0x4d59b0): the sound thread */
uint32_t WINAPI ythread(void *arg)
{
    (void)arg;
    for (;;) thread_pass();
}
