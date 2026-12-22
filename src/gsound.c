/* gsound.c — sound effect playback. See gsound.h. DirectSound calls in retail's order with retail's arguments; heap
 * blocks retail also frees through g_sys (new[] / delete[]); the queue lock is retail's own CRITICAL_SECTION.
 * No x87 compares; the voice init's float stores are exact constants. */
#include "gsound.h"
#include "retail_data.h"
#include "crt.h"
#include "nnk.h"
#include "rtext.h"
#include "sysapi.h"
#include <stdio.h>
#include <string.h>

#define GS_E_FAIL ((HRESULT)0x80004005L)
#define GS_DSERR_BUFFERLOST ((HRESULT)0x88780096L)

#ifndef DE_GAME_YSF
static gs_effect *s_effects;
static uint8_t s_play_effect, s_reverb, s_soft_only, s_hw_static_only;
static gs_bank *s_banks;
static IDirectSound8 *s_ds;
static CRITICAL_SECTION s_lock;           /* retail initializes its own in the (unported) sound init; the port's banks
                                           * stay NULL, so nothing here reaches it */
static int32_t s_locked;
static uint32_t s_slots_free = GS_NSLOT;
static gs_slot s_slots[GS_NSLOT];
static uint32_t s_eax_version;
static const void *const s_eax_vtbl[8];
RETAIL_STATIC(0x5483c8, const GUID, s_iid_3dbuf, ) = { 0x279afa86, 0x4981, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } };
RETAIL_STATIC(0x548418, const GUID, s_iid_props, ) = { 0x31efac30, 0x515c, 0x11d0, { 0xa9, 0xaa, 0x00, 0xaa, 0x00, 0x61, 0xbe, 0x93 } };
static const GUID s_alg3d = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };
gsound_refs g_gsound = { &s_effects, &s_play_effect, &s_reverb, &s_banks, &s_ds, &s_lock, &s_locked, &s_slots_free,
                         s_slots, &s_soft_only, &s_hw_static_only, &s_eax_version, s_eax_vtbl, &s_iid_3dbuf, &s_iid_props,
                         &s_alg3d };

RETAIL_STATIC(0x569dd0, DS3DLISTENER, s_lis, ) = { 0x40, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f },
                              1.0f, 1.0f, 1.0f };   /* .data 0x569dd0 */
static IDirectSound3DListener *s_lis3d;   /* the port's own build makes none (its sound init: PORT-DEBT app-init) */
static uint8_t s_lis_commit;
gs_listener_refs g_gs_listener = { &s_lis, &s_lis3d, &s_lis_commit };
#else   /* Felghana: the WAVE files and the EAX query are src/ysf/ogg.c's, the voice's constructor src/ysf/audio.c's */
#include "ysf/audio.h"
gsound_refs g_gsound;
gs_listener_refs g_gs_listener;
#define gs_wave_load(w, path) wave_load((yo_wave *)(w), (path))
#define gs_wave_free(w) ywave_free((yo_wave *)(w))
#define gs_wave_upload(w, b, n) wave_upload((b), (n), (const yo_wave *)(w))
#define gs_eax_query(x, b, b3d) eax_query((b), (b3d), (yo_eaxsrc *)(x))
#define gs_voice_ctor(v) yvoice_ctor(v)
#endif

#define K256 0x1.45f306p+5                /* .rdata 0x52f8c0 (double)(float)(256 / 2π) */

/* FUN_004d31e0: the VFS handle's reset (thiscall; the loaders' local handle) */
static void file_reset(nnk_file *f) { f->e = NULL; }

/* FUN_004432a0 / YSF_00428520: play effect `id` at volume `vol` (0x400 = full). Not loaded yet: nothing when ini PlayEffect is off or
 * the load fails. The record pointer is taken once, before the load. */
void gs_play(int32_t id, int32_t vol)
{
    gs_effect *e = &(*g_gsound.effects)[id];
    if (!(e->flags & GS_FX_LOADED)) {     /* test byte [esi+8], 0x80 */
        if (!*g_gsound.play_effect) return;
        if (gs_effect_load(id) < 0) return;
    }
    gs_queue_play(id, (int32_t)(e->flags & GS_FX_LOOP), vol);
}

/* FUN_004432f0 / YSF_00428560: the same at the point `at` (3 floats, copied into the slot) */
void gs_play_at(int32_t id, const float *at)
{
    gs_effect *e = &(*g_gsound.effects)[id];
    if (!(e->flags & GS_FX_LOADED)) {
        if (!*g_gsound.play_effect) return;
        if (gs_effect_load(id) < 0) return;
    }
    gs_queue_play_at(id, (int32_t)(e->flags & GS_FX_LOOP), at);
}

/* FUN_004431a0 / YSF_00428390: load effect `id`: a failed one again → E_FAIL. Its name becomes "data\wave\effect\<name>.wav" in place
 * (retail: strcpy into an 80-byte stack buffer, sprintf back unbounded — names over 58 characters overrun; the
 * port truncates), ini Reverb sets GS_FX_REVERB, then the bank load: failure → GS_FX_FAILED and its HRESULT, else
 * GS_FX_LOADED and 0. The table pointer is reread after each write as retail does. */
int32_t gs_effect_load(int32_t id)
{
    if ((*g_gsound.effects)[id].flags & GS_FX_FAILED) return GS_E_FAIL;
    gs_effect *e = &(*g_gsound.effects)[id];
    char name[0x50];
    size_t i = 0;
    while (i < sizeof name - 1 && (name[i] = e->name[i])) i++;
    name[i] = 0;
    /* retail: sprintf "%s" — a name over 58 characters overruns into min_dist (and on); the port cuts it at 58 */
    snprintf(e->name, sizeof e->name, "data\\wave\\effect\\%.58s.wav", name);
    if (*g_gsound.reverb) (*g_gsound.effects)[id].flags |= GS_FX_REVERB;
    int32_t r = gs_bank_load(&(*g_gsound.effects)[id]);
    if (r < 0) {
        (*g_gsound.effects)[id].flags |= GS_FX_FAILED;
        return r;
    }
    (*g_gsound.effects)[id].flags |= GS_FX_LOADED;
    return 0;
}

/* FUN_004d5370 / YSF_00515380: queue cmd 4 (play bank `id`: loop, volume) for the sound thread — after restoring its lost buffers
 * (a bank without voices, or a failed restore: nothing). Under the lock, with a free slot (unsigned ≥ 1): the slot
 * (when one is found) gets loop + volume, and the bank is marked pending even when none was found. */
void gs_queue_play(int32_t id, int32_t loop, int32_t vol)
{
    gs_bank *banks = *g_gsound.banks;
    if (!banks) return;
    if (gs_bank_restore(&banks[id]) < 0) return;
    EnterCriticalSection(g_gsound.lock);
    uint32_t nfree = *g_gsound.slots_free;
    *g_gsound.locked = 1;
    if (nfree >= 1) {                     /* cmp, 1; jb */
        gs_slot *s = gs_slot_alloc(4, 0, id);
        if (s) {
            s->vol = (uint32_t)vol;
            s->loop = (uint32_t)loop;
        }
        (*g_gsound.banks)[id].pending = 1;
    }
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_004d53f0 / YSF_00515400: the same with cmd 5 and the point (its 3 dwords copied); pending only when a slot was found */
void gs_queue_play_at(int32_t id, int32_t loop, const float *at)
{
    gs_bank *banks = *g_gsound.banks;
    if (!banks) return;
    if (gs_bank_restore(&banks[id]) < 0) return;
    EnterCriticalSection(g_gsound.lock);
    uint32_t nfree = *g_gsound.slots_free;
    *g_gsound.locked = 1;
    if (nfree >= 1) {
        gs_slot *s = gs_slot_alloc(5, 0, id);
        if (s) {
            memcpy(&s->at[0], &at[0], 4);     /* mov: the bits */
            memcpy(&s->at[1], &at[1], 4);
            memcpy(&s->at[2], &at[2], 4);
            s->loop = (uint32_t)loop;
            (*g_gsound.banks)[id].pending = 1;
        }
    }
    LeaveCriticalSection(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_004d4ce0 / YSF_00514aa0: the first free slot (cmd 0) of the 64: cmd, the time, one fewer free, delay, id; NULL when none */
gs_slot *gs_slot_alloc(uint32_t cmd, uint32_t delay, int32_t id)
{
    for (uint32_t i = 0; i < GS_NSLOT; i++) {
        gs_slot *s = &g_gsound.slots[i];
        if (s->cmd) continue;
        s->cmd = cmd;
        uint32_t t = g_sys.timeGetTime();
        (*g_gsound.slots_free)--;
        s->time = t;
        s->delay = delay;
        s->id = id;
        return s;
    }
    return NULL;
}

/* FUN_004d5eb0 / YSF_00516320: before a play: each voice whose status says BUFFERLOST is restored (retried until Restore returns 0;
 * DSERR_BUFFERLOST sleeps 1 ms alertable first); any restored → the wave is read again and uploaded into voice 0 (a
 * load failure → 0x80FF0009 whatever it was). No voices → E_FAIL; else 0. The voice array is reread at each use. */
int32_t gs_bank_restore(gs_bank *b)
{
    if (!b->voice) return GS_E_FAIL;
    uint32_t n = b->fx.nvoice;
    if (!n) return 0;                     /* jbe */
    uint8_t restored = 0;
    for (uint32_t off = 0; n; off += sizeof(gs_voice), n--) {
        DWORD st = 0;
        IDirectSoundBuffer *buf = ((gs_voice *)((uint8_t *)b->voice + off))->buf;
        IDirectSoundBuffer_GetStatus(buf, &st);
        if (!(st & DSBSTATUS_BUFFERLOST)) continue;
        for (;;) {
            buf = ((gs_voice *)((uint8_t *)b->voice + off))->buf;
            HRESULT r = IDirectSoundBuffer_Restore(buf);
            if (r == GS_DSERR_BUFFERLOST) {
                g_sys.SleepEx(1, 1);
                continue;
            }
            if (r) continue;              /* any other non-zero result: again */
            break;
        }
        restored = 1;
    }
    if (!restored) return 0;
    /* retail memset(&w, 0, 0): the object stays stack garbage; a failed nnk_open returns before w.buf is set and the
     * free below then delete[]s garbage (UNRESOLVED) — the port zeroes it */
    gs_wave w;
    memset(&w, 0, sizeof w);
    if (gs_wave_load(&w, b->fx.name) < 0) {
        gs_wave_free(&w);
        return NNK_E_NOTFOUND;
    }
    gs_wave_upload(&w, b->voice[0].buf, w.size);
    gs_wave_free(&w);
    return 0;
}

/* FUN_004d5610: create the bank entry of record `fx` (its +0x0C) on the device; no bank array → E_FAIL */
int32_t gs_bank_load(const gs_effect *fx)
{
    gs_bank *banks = *g_gsound.banks;
    if (!banks) return GS_E_FAIL;
    return gs_bank_create(&banks[fx->bank], *g_gsound.ds, fx);
}

/* FUN_004d69b0 / YSF_00515d30: the bank entry from record `fx`: the record copied, its flags adjusted (soft_only or SOFT → SOFT, no
 * REVERB / HARD; DSBCAPS: LOCDEFER cleared; hw_static_only → STATIC, no CTRLFX; else no STATIC, plus LOCSOFTWARE (SOFT)
 * or LOCDEFER; GETCURRENTPOSITION2 always), the wave loaded (none / no data → its error / E_FAIL), nvoice forced ≥ 1
 * (ONE: 1), the voice array new[]'d (count·0xA0 + 4, saturating; cookie = count), constructed and initialized; voice 0
 * created (HARD: first with LOCHARDWARE instead of LOCDEFER, kept in ds_flags on success; else HARD cleared), the
 * others duplicated, each CTRL3D voice's 3D facet and (REVERB, an EAX version) EAX queried (results ignored), the
 * samples uploaded into voice 0. Any failure after the array keeps it (and the buffers made so far). */
int32_t gs_bank_create(gs_bank *b, IDirectSound8 *ds, const gs_effect *fx)
{
    memcpy(&b->fx, fx, sizeof b->fx);     /* rep movsd 0x1B */
    if (*g_gsound.soft_only || (b->fx.flags & GS_FX_SOFT))
        b->fx.flags = (b->fx.flags & ~0x22u) | GS_FX_SOFT;
#ifdef DE_GAME_YSF
    b->fx.ds_flags &= 0xFFFBFDFFu;        /* LOCDEFER, CTRLFX */
#else
    b->fx.ds_flags &= ~0x40000u;          /* DSBCAPS_LOCDEFER */
#endif
    uint32_t f = b->fx.ds_flags;
    if (*g_gsound.hw_static_only) {
        f = (f & 0xFFFBFDFFu) | 2;        /* no LOCDEFER / CTRLFX; STATIC */
    } else {
        f &= ~2u;
        b->fx.ds_flags = f;
        f |= (b->fx.flags & GS_FX_SOFT) ? 8u : 0x40000u;   /* LOCSOFTWARE : LOCDEFER */
    }
    b->fx.ds_flags = f;
    b->fx.ds_flags |= 0x10000;            /* GETCURRENTPOSITION2 */
    /* retail memset(&w, 0, 0): see gs_bank_restore (a missing file delete[]s stack garbage there; the port zeroes) */
    gs_wave w;
    memset(&w, 0, sizeof w);
    int32_t r = gs_wave_load(&w, b->fx.name);
    if (r < 0) {
        gs_wave_free(&w);
        return r;
    }
    uint32_t size = w.size;
    if (!size) {
        gs_wave_free(&w);
        return GS_E_FAIL;
    }
    const uint8_t *fmt = w.fmt;
    if (b->fx.flags & GS_FX_ONE) b->fx.nvoice = 1;
    if (!b->fx.nvoice) b->fx.nvoice = 1;
    uint32_t n = b->fx.nvoice;
    uint64_t m = (uint64_t)n * sizeof(gs_voice);
    uint32_t sz = (m >> 32) ? 0xFFFFFFFFu : (uint32_t)m;   /* seto; neg; or */
    sz = sz + 4 < sz ? 0xFFFFFFFFu : sz + 4;              /* setb; neg; or */
    uint32_t *blk = g_sys.new_arr(sz);
    gs_voice *v = NULL;
    if (blk) {
        blk[0] = n;
        v = (gs_voice *)(blk + 1);
        for (int32_t i = 0; i < (int32_t)n; i++) gs_voice_ctor(&v[i]);   /* 0x4fb1ed (CRT vector ctor; jge: signed) */
    }
    b->voice = v;
    for (uint32_t i = 0; i < n; i++) gs_voice_init(&b->voice[i]);
    DSBUFFERDESC d;
    memset(&d, 0, sizeof d);
    d.dwSize = 0x24;
    d.dwFlags = b->fx.ds_flags;
    d.dwBufferBytes = size;
    d.dwReserved = 0;
    d.lpwfxFormat = (LPWAVEFORMATEX)(uintptr_t)fmt;
    d.guid3DAlgorithm = *g_gsound.alg3d;
    HRESULT hr;
    if (b->fx.flags & GS_FX_HARD) {
        DWORD keep = d.dwFlags;
        d.dwFlags = (keep & ~0x40000u) | 4;   /* LOCHARDWARE */
        hr = IDirectSound8_CreateSoundBuffer(ds, &d, &b->voice->buf, NULL);
        if (hr >= 0) {
            b->fx.ds_flags = d.dwFlags;
            goto made;
        }
        d.dwFlags = keep;
    }
    b->fx.flags &= ~(uint32_t)GS_FX_HARD;
    hr = IDirectSound8_CreateSoundBuffer(ds, &d, &b->voice->buf, NULL);
made:
    if (hr < 0) {
        gs_wave_free(&w);
        return hr;
    }
    for (uint32_t i = 1; i < n; i++) {    /* cmp ebx, 1; jbe; … jb */
        hr = IDirectSound8_DuplicateSoundBuffer(ds, b->voice[0].buf, &b->voice[i].buf);
        if (hr < 0) {
            gs_wave_free(&w);
            return hr;
        }
    }
    if (b->fx.ds_flags & 0x10)            /* DSBCAPS_CTRL3D */
        for (uint32_t i = 0; i < n; i++)
            IDirectSoundBuffer_QueryInterface(b->voice[i].buf, g_gsound.iid_3dbuf, (void **)&b->voice[i].buf3d);
    if ((b->fx.flags & GS_FX_REVERB) && *g_gsound.eax_version)
        for (uint32_t i = 0; i < n; i++) gs_eax_query(&b->voice[i].eax, b->voice[i].buf, b->voice[i].buf3d);
    gs_wave_upload(&w, b->voice[0].buf, size);
    gs_wave_free(&w);
    return 0;
}

#ifndef DE_GAME_YSF
/* FUN_004d68d0: the voice's EAX object (vtable, no interface, +0x68 and the 0x34 bytes from +0x6C zeroed) */
void gs_voice_ctor(gs_voice *v)
{
    v->eax.props = NULL;
    v->eax.unk_08 = 0;
    v->eax.vtbl = g_gsound.eax_vtbl;
    memset(v->eax.unk_0c, 0, sizeof v->eax.unk_0c);
}

#endif
/* FUN_004d6840 / YSF_00515c90: no buffers; the 3D block zeroed then dwSize 0x40, cones 360°/360°, orientation (0, 1, 0), distances
 * 1 … 1e9 (.rdata 0x538c8c), mode 0; volumes 0x400; the play state cleared */
void gs_voice_init(gs_voice *v)
{
    v->buf = NULL;
    v->buf3d = NULL;
    memset(&v->p3d, 0, sizeof v->p3d);
    v->p3d.dwInsideConeAngle = 360;
    v->p3d.dwOutsideConeAngle = 360;
    v->p3d.vConeOrientation.x = 0.0f;     /* fldz / fld1 → fst / fstp dword: exact */
    v->p3d.flMinDistance = 1.0f;
    v->p3d.dwSize = 0x40;
    v->p3d.vConeOrientation.y = 1.0f;
    v->p3d.flMaxDistance = 1000000000.0f;
    v->p3d.lConeOutsideVolume = 0;
    v->p3d.dwMode = 0;
    v->t0 = 0;
    v->playing = 0;
    v->loop = 0;
    v->unk_5d = 0;
    v->p3d.vConeOrientation.z = 0.0f;
    v->vol[2] = 0x400;
    v->vol[1] = 0x400;
    v->vol[0] = 0x400;
}

#ifndef DE_GAME_YSF
/* FUN_004eef40: the voice's IKsPropertySet: no EAX → E_FAIL; a 3D facet and EAX ≠ 0x100 → its QueryInterface's
 * result; else the buffer's (none → E_FAIL; any non-zero result → E_FAIL) */
HRESULT gs_eax_query(gs_eax *x, IDirectSoundBuffer *buf, IDirectSound3DBuffer *buf3d)
{
    uint32_t ver = *g_gsound.eax_version;
    if (!ver) return GS_E_FAIL;
    if (buf3d && ver != 0x100) return IDirectSound3DBuffer_QueryInterface(buf3d, g_gsound.iid_props, (void **)&x->props);
    if (!buf) return GS_E_FAIL;
    return IDirectSoundBuffer_QueryInterface(buf, g_gsound.iid_props, (void **)&x->props) ? GS_E_FAIL : 0;   /* neg; sbb */
}

/* FUN_004ef110: read `path` whole through the VFS (not found → its error, w untouched); the block (new[] of the
 * entry's size; the read's result ignored) kept in w->buf, the rest zeroed, the RIFF's fmt / data found (not both →
 * E_FAIL, the block kept) */
int32_t gs_wave_load(gs_wave *w, const char *path)
{
    nnk_file f = { NULL, 0 };
    int32_t r = nnk_open(&f, path);
    if (r < 0) {
        file_reset(&f);
        return r;
    }
    uint32_t n = f.e ? f.e->size : 0;
    w->buf = g_sys.new_arr(n);
    nnk_read(&f, w->buf, n, NULL);
    memset(w, 0, 0x24);                   /* +0x00 … +0x20 */
    f.e = NULL;
    uint8_t ok = gs_riff_find(w->buf, &w->fmt, &w->data, &w->size);
    file_reset(&f);
    return ok ? 0 : GS_E_FAIL;
}

#endif
/* FUN_004ef040 / YSF_0052aba0: walk a "RIFF"…"WAVE" image's chunks (each even-padded; up to the RIFF size + 8, unsigned, 32-bit
 * wrapping) for the first "fmt " (≥ 14 bytes, else fail) and the first "data" (pointer + size); each NULL out is
 * skipped. Success (1) once all requested are found — the requested ones' current values decide, as retail tests
 * them; else 0 (the outs zeroed first). */
uint8_t gs_riff_find(const uint8_t *p, const uint8_t **fmt, const uint8_t **data, uint32_t *size)
{
    if (fmt) *fmt = NULL;
    if (data) *data = NULL;
    if (size) *size = 0;
    uint32_t id, len, form;
    memcpy(&id, p, 4);
    memcpy(&len, p + 4, 4);
    memcpy(&form, p + 8, 4);
    uintptr_t at = (uintptr_t)p + 12;
    if (id != 0x46464952u) return 0;      /* "RIFF" */
    if (form != 0x45564157u) return 0;    /* "WAVE" */
    uintptr_t end = (uintptr_t)(uint32_t)(len + (uint32_t)at - 4);
    if (at >= end) return 0;
    do {
        memcpy(&id, (const void *)at, 4);
        memcpy(&len, (const void *)(at + 4), 4);
        at = (uintptr_t)(uint32_t)(at + 8);
        if (id == 0x20746D66u) {          /* "fmt " */
            if (!fmt || *fmt) goto next;
            if (len < 14) return 0;
            *fmt = (const uint8_t *)at;
            if (data && !*data) goto next;
            if (!size) return 1;
            if (*size) return 1;
            goto next;
        }
        if (id != 0x61746164u) goto next; /* "data" */
        if (!(data && !*data)) {
            if (!size) goto next;
            if (*size) goto next;
        }
        if (data) *data = (const uint8_t *)at;
        if (size) *size = len;
        if (!fmt) return 1;
        if (*fmt) return 1;
    next:
        len = (len + 1) & ~1u;
        at = (uintptr_t)(uint32_t)(at + len);
    } while (at < end);
    return 0;
}

#ifndef DE_GAME_YSF
/* FUN_004ef230: delete[] the file block */
void gs_wave_free(gs_wave *w)
{
    if (w->buf) {
        g_sys.delete_arr(w->buf);
        w->buf = NULL;
    }
}

/* FUN_004ef250: copy the data chunk into buffer `b` (Lock 0, n bytes — BUFFERLOST: Restore, Lock again; a failure → its
 * HRESULT): the first part, then the wrapped part, Unlock's result. No buffer / no data → E_FAIL. Retail keeps the
 * part sizes in its own argument slots. */
HRESULT gs_wave_upload(const gs_wave *w, IDirectSoundBuffer *b, uint32_t n)
{
    if (!b || !w->data) return GS_E_FAIL;
    void *p1, *p2;
    DWORD n1, n2;
    HRESULT hr = IDirectSoundBuffer_Lock(b, 0, n, &p1, &n1, &p2, &n2, 0);
    if (hr == GS_DSERR_BUFFERLOST) {
        IDirectSoundBuffer_Restore(b);
        hr = IDirectSoundBuffer_Lock(b, 0, n, &p1, &n1, &p2, &n2, 0);
    }
    if (hr < 0) return hr;
    memcpy(p1, w->data, n1);
    if (n2) memcpy(p2, w->data + n1, n2);
    return IDirectSoundBuffer_Unlock(b, p1, n1, p2, n2);
}

#endif
/* FUN_004d67c0 / YSF_00515c20 (cdecl): the listener at pos (dwords) facing yaw — its front's x and z the 256-step cosine table (rtext.h
 * g_cos256, retail 0x5377d0) at k = ftol(yaw × 256/2π) and k − 64 (fmul qword; __ftol2_sse; the low byte), the rest of the
 * block as it was — set deferred (the primary's SetAllParameters, DS3D_DEFERRED), the commit flag up. The listener is not
 * tested: retail's caller (0x43a240) calls only with ini PlayEffect on, which a missing device clears. EAX the call's */
HRESULT snd_listener(const float *pos, float yaw)
{
    DS3DLISTENER *p = g_gs_listener.params;
    memcpy(&p->vPosition, pos, 12);
    const int32_t k = crt_ftol((long double)yaw * K256);
    p->vOrientFront.x = g_cos256[(uint32_t)k & 0xff];
    p->vOrientFront.z = g_cos256[((uint32_t)k - 64u) & 0xff];
    const HRESULT hr = IDirectSound3DListener_SetAllParameters(*g_gs_listener.listener, p, DS3D_DEFERRED);
    *g_gs_listener.commit = 1;
    return hr;
}
