/* gaudio.c — the music streams, the effect banks' channels and the sound thread's body. See gaudio.h. DirectSound calls
 * in retail's order with retail's arguments on the interfaces retail holds; the integer volume math as retail's (imul /
 * shr / cdq-and-add-sar = C's truncating signed division); the one float expression (the open's 1 / (align × 44.1)) as
 * retail's x87 sequence under the caller's precision control. */
#include "gaudio.h"
#include <process.h>
#include "gfile.h"
#include "system.h"
#include "sysapi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GA_DSERR_BUFFERLOST ((HRESULT)0x88780096L)

#ifndef DE_GAME_YSF   /* Felghana: the banks (0x4d5dd0..0x4d6290); the rest is src/ysf/audio.c, src/ysf/ogg.c */
/* ---------------------------------------------------------------- refs / calls (port defaults) */
static ga_stream *s_streams[2];
static uint32_t s_snd_now;
static int32_t s_music_cur;
static uint32_t s_nbanks;
static int32_t s_vol_music = 0x400, s_vol_se = 0x400;
static char s_bgm_dir[0x104] = "data\\bgm\\";   /* PORT-DEBT-candidate: retail fills 0x5dd5d4 at init (unported) */
static uint8_t s_use_wu;
static const void *const s_vt_ogg[9], *const s_vt_base[9], *const s_file_vt[8];

gaudio_refs g_gaudio = { s_streams, &s_snd_now, &s_music_cur, &s_nbanks,
                         &s_vol_music, &s_vol_se, s_bgm_dir, &s_use_wu, NULL, s_vt_ogg, s_vt_base, ".ogg", "rb", s_file_vt,
                         { ga_cb_read, ga_cb_seek, ga_cb_close, ga_cb_tell } };

static void WINAPI p_enter(CRITICAL_SECTION *cs) { EnterCriticalSection(cs); }
static void WINAPI p_leave(CRITICAL_SECTION *cs) { LeaveCriticalSection(cs); }
static uint32_t WINAPI p_sleep(uint32_t ms, int32_t alertable) { return g_sys.SleepEx(ms, alertable); }
/* PORT-DEBT-candidate (reviewer): the thread object / vorbis back-ends have no port side — the defaults fail (no
 * decoder) so a port run never reaches the decoder; the File class is gfile.c's (the prefetch read) */
GFILE_VIEW(sv_file, gaf)
static void *p_new(uint32_t size) { return malloc(size); }
static void th_check(void *thread) { ga_thread_check(thread); }
static void p_endthread(uint32_t code) { _endthreadex(code); }
ga_thread_calls g_ga_thread_calls = { p_endthread, SuspendThread };
static int32_t no_clear(void *vf) { (void)vf; return 0; }
static int32_t no_read(void *vf, void *buf, int32_t len, int32_t be, int32_t word, int32_t sg, int32_t *bs)
{
    (void)vf; (void)buf; (void)len; (void)be; (void)word; (void)sg; (void)bs;
    return 0;
}
static int32_t no_seek(void *vf, int64_t pos) { (void)vf; (void)pos; return -1; }
static void *no_cfopen(const char *path, const char *mode) { (void)path; (void)mode; return NULL; }
static int32_t no_open(void *src, void *vf, const char *initial, int32_t ibytes, ga_ov_callbacks cb)
{
    (void)src; (void)vf; (void)initial; (void)ibytes; (void)cb;
    return -1;
}
static ga_vinfo s_no_info = { 0, 2, 44100 };
static ga_vinfo *no_info(void *vf, int32_t link) { (void)vf; (void)link; return &s_no_info; }
static int64_t no_total(void *vf, int32_t link) { (void)vf; (void)link; return 0; }
static ga_vcomment *no_comment(void *vf, int32_t link) { (void)vf; (void)link; return NULL; }
static uint32_t p_fread(void *buf, uint32_t size, uint32_t n, void *f) { return (uint32_t)fread(buf, size, n, f); }
static int32_t p_fseek(void *f, int32_t off, int32_t whence) { return fseek(f, off, whence); }
static int32_t p_fclose(void *f) { return fclose(f); }
static int32_t p_ftell(void *f) { return (int32_t)ftell(f); }
static uint8_t p_open(ga_stream *s, const char *path, uint32_t flags) { return ga_ogg_open(s, path, flags); }
static void p_pc_play(ga_stream *s, uint8_t loop) { ga_ogg_play(s, loop); }

gaudio_calls g_gaudio_calls = {
    p_enter, ga_ogg_stop, p_leave, p_sleep, ga_ogg_close, ga_ogg_ext, gaf_open, gaf_size, scratch_take, gaf_read,
    scratch_give, gaf_dtor, p_open, p_enter, p_leave, p_leave,
    p_enter, p_leave,
    ga_ogg_volume,
    p_new,
    ga_ogg_volume, p_pc_play,
    p_enter, ga_ogg_stop, p_leave, ga_ogg_refill, th_check, p_sleep,
    no_clear, no_clear,
    no_read, no_read,
    no_seek, no_seek, ga_ogg_stop, ga_ogg_stop, no_seek, no_seek,
    ga_ogg_close, no_cfopen, no_open, no_open, no_info, no_info, ga_ogg_close, no_total, no_total, no_comment,
    no_comment,
    p_fread, p_fseek, p_fclose, p_ftell,
};

/* the bank array pointer: gsound.h's (retail 0x5dd5a8; const there, written here by 0x4d4b20 only) */
static gs_bank **banks_ref(void) { return (gs_bank **)(uintptr_t)g_gsound.banks; }

/* the bank `id` of the array: retail's imul / add on the pointer, no test (the cmds 4..7 run with whatever is there) */
static gs_bank *bank_at(int32_t id) { return (gs_bank *)((uintptr_t)*banks_ref() + (uint32_t)id * (uint32_t)sizeof(gs_bank)); }

/* a volume 0..0x400 scaled by a master volume (imul; shr 10: unsigned) to millibels */
static int32_t scaled_mb(int32_t v, int32_t master) { return ga_vol_mb((int32_t)(((uint32_t)v * (uint32_t)master) >> 10)); }

#else
#include "ysf/audio.h"
gaudio_refs g_gaudio;
#define scaled_mb(v, master) vol_db((v), (master))
#endif
/* |a − b| as retail's cdq / xor / sub (INT_MIN stays negative) */
static int32_t abs_diff(uint32_t a, uint32_t b)
{
    const uint32_t d = a - b, m = (uint32_t)((int32_t)d >> 31);
    return (int32_t)((d ^ m) - m);
}

#ifndef DE_GAME_YSF
/* ---------------------------------------------------------------- the music / volumes */

/* FUN_004d4a40 (cdecl): v (0x400 = full) → millibels: 6000·v / 1024 − 6000 (imul: wrapping; signed, toward zero) */
int32_t ga_vol_mb(int32_t v)
{
    return (int32_t)((uint32_t)v * 6000u) / 1024 - 6000;
}

/* FUN_004d50a0 (cdecl): start the music `name` (a2 unread; loop → the command's +0x10). Under the lock, with 3 slots free
 * (unsigned; else nothing): the current stream flips (0x5dd59c ^= 1); the new one's queued commands 1 / 2 / 3 cancelled
 * (each a free slot back), it is stopped (vt + 0x10, still under the lock). Unlocked: wait out its refill (+0x12, SleepEx
 * 1 ms alertable), close it (vt + 8), path = dir + name + its extension (vt + 0x20; retail sprintf into 260 bytes,
 * unbounded — the port cuts it), the file's first ≤ 0x4000 bytes read into the scratch block and given back (a
 * prefetch: the File class, its result only gates the read), the stream opened (vt + 4: GETCURRENTPOSITION2 | CTRLVOLUME |
 * LOCSOFTWARE — soft_only's 0x10088 or 0x10080, | 8 either way); opened: under the lock command 1 (delay 0) for the
 * current stream (reread), loop at +0x10 and the name strcpy'd to +0x14 (retail unbounded: the port copies as retail
 * does, byte by byte). */
void ga_music_play(const char *name, int32_t unused, int32_t loop)
{
    (void)unused;
    const gaudio_calls *C = &g_gaudio_calls;
    C->play_enter(g_gsound.lock);
    uint32_t nfree = *g_gsound.slots_free;
    *g_gsound.locked = 1;
    if (nfree < 3) {
        C->play_leave3(g_gsound.lock);
        *g_gsound.locked = 0;
        return;
    }
    const int32_t k = *g_gaudio.music_cur ^ 1;
    *g_gaudio.music_cur = k;
    ga_stream **sp = &g_gaudio.streams[k];
    for (uint32_t i = 0; i < GS_NSLOT; i++) {
        gs_slot *s = &g_gsound.slots[i];
        if (s->id != k) continue;
        if (s->cmd == 2 || s->cmd == 1 || s->cmd == 3) {
            nfree++;
            s->cmd = 0;
        }
    }
    *g_gsound.slots_free = nfree;
    C->play_stop(*sp);
    C->play_leave(g_gsound.lock);
    *g_gsound.locked = 0;
    while ((*sp)->busy) C->play_sleep(1, 1);
    C->play_close(*sp);
    const char *ext = C->play_ext(*sp);
    char path[260];
    snprintf(path, sizeof path, "%s%s%s", g_gaudio.bgm_dir, name, ext);
    sv_file f = { g_gaudio.file_vt, -1, { 0, 0, 0 } };
    if (C->play_fopen(&f, path, 0x8000000u) >= 0) {
        uint32_t n = C->play_fsize(&f);
        if (n > GA_HALF) n = GA_HALF;     /* jbe */
        void *p = C->play_take(n);
        if (p) {
            C->play_fread(&f, p, n, NULL);
            C->play_give(p);
        }
    }
    C->play_fdtor(&f);
    const uint32_t flags = *g_gsound.soft_only ? 0x10088u : 0x10080u;
    if (!C->play_open(*sp, path, flags | 8u)) return;
    C->play_enter2(g_gsound.lock);
    *g_gsound.locked = 1;
    gs_slot *s = gs_slot_alloc(1, 0, *g_gaudio.music_cur);
    if (s) {
        s->loop = (uint32_t)loop;
        uint8_t *d = (uint8_t *)s + 0x14;   /* retail's strcpy loop: past the slot's 0x6C bytes too */
        const uint8_t *q = (const uint8_t *)name;
        do *d++ = *q; while (*q++);
    }
    C->play_leave2(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_004d54f0 (cdecl): with a bank array, under the lock (the array reread: none or count 0, unsigned: nothing) every
 * bank faded to 0 over ms and stopped there (0x4d61b0 at the sound thread's clock) — all, or only those without effect
 * flag 8; the array reread after each */
void ga_fade_all(int32_t ms, int32_t all)
{
    if (!*banks_ref()) return;
    g_gaudio_calls.fade_enter(g_gsound.lock);
    gs_bank *b = *banks_ref();
    *g_gsound.locked = 1;
    const uint32_t n = *g_gaudio.nbanks;
    if (b && n) {
        uint32_t off = 0;
        for (uint32_t i = n; i; i--, off += sizeof(gs_bank)) {
            gs_bank *e = (gs_bank *)((uint8_t *)b + off);
            if (!all && (e->fx.flags & 8)) continue;
            ga_bank_fade(e, *g_gaudio.snd_now, 0, ms, 1);
            b = *banks_ref();
        }
    }
    g_gaudio_calls.fade_leave(g_gsound.lock);
    *g_gsound.locked = 0;
}

/* FUN_004d56f0 (cdecl): with a device, the music volume (0x569dcc) ← v and both streams' applied (vt + 0x1c; no NULL
 * test) */
void ga_vol_music(int32_t v)
{
    if (!*g_gsound.ds) return;
    *g_gaudio.vol_music = v;
    for (uint32_t i = 0; i < 2; i++) g_gaudio_calls.vol_apply(g_gaudio.streams[i]);
}

/* FUN_004d5720 (cdecl): with a device, the effects' volume (0x569e10) ← v and every bank's playing voices set
 * (0x4d6230; the count read before the store, unsigned) */
void ga_vol_se(int32_t v)
{
    if (!*g_gsound.ds) return;
    const uint32_t n = *g_gaudio.nbanks;
    *g_gaudio.vol_se = v;
    for (uint32_t i = 0, off = 0; i < n; i++, off += sizeof(gs_bank))
        ga_bank_volume((gs_bank *)((uint8_t *)*banks_ref() + off));
}

/* FUN_004d4b20 (stdcall; EAX 0): the two music streams (operator new 0x6F0 + the ctor; a failed new stores NULL and
 * retail then writes [0 + 8] — the port does the same), each given the device (AddRef'd when there is one); with banks
 * to make (0x5dd5cc), their array new[]'d (count·0x74 + 4, saturating; cookie = count; each constructed: 0x4d5dd0 through
 * the CRT's vector constructor, its count signed) and stored (a failed new[] stores NULL) */
int32_t ga_init_streams(void)
{
    for (uint32_t i = 0; i < 2; i++) {
        void *p = g_gaudio_calls.init_new(sizeof(ga_stream));
        ga_stream *s = p ? ga_ogg_ctor(p) : NULL;
        IDirectSound8 *ds = *g_gsound.ds;
        g_gaudio.streams[i] = s;
        if (!s) __builtin_trap();         /* retail: no test — mov [eax+8] faults on NULL */
        s->ds = ds;
        if (ds) IDirectSound8_AddRef(ds);
    }
    const uint32_t n = *g_gaudio.nbanks;
    if (!n) return 0;
    const uint64_t m = (uint64_t)n * sizeof(gs_bank);
    uint32_t sz = (m >> 32) ? 0xFFFFFFFFu : (uint32_t)m;   /* seto; neg; or */
    sz = sz + 4 < sz ? 0xFFFFFFFFu : sz + 4;              /* setb; neg; or */
    uint32_t *blk = g_sys.new_arr(sz);
    gs_bank *v = NULL;
    if (blk) {
        blk[0] = n;
        v = (gs_bank *)(blk + 1);
        for (int32_t i = 0; i < (int32_t)n; i++) ga_bank_ctor(&v[i]);   /* 0x4fb1ed (jge: signed) */
    }
    *banks_ref() = v;
    return 0;
}

/* ---------------------------------------------------------------- the channels / banks */

/* FUN_004d5820 (thiscall, retn 4): the music channel's volume v — a change → SetVolume (scaled by 0x569dcc, millibels);
 * any fade cancelled. No buffer test. */
void ga_chan_set(ga_chan *c, int32_t v)
{
    if (c->cur != v) {
        c->cur = v;
        IDirectSoundBuffer_SetVolume(c->buf, scaled_mb(v, *g_gaudio.vol_music));
    }
    c->dur = 0;
}

/* FUN_004d5870 (thiscall): a fade running → its volume now: from + (to − from)·t / dur (t = |now − t0|, signed; t ≥ dur:
 * the target, the fade over); a change → SetVolume (as 0x4d5820). The target read before the clock. */
void ga_chan_fade(ga_chan *c)
{
    if (!c->dur) return;
    int32_t v = c->to;
    const uint32_t now = g_sys.timeGetTime();
    const int32_t dur = c->dur;
    const int32_t t = abs_diff(now, c->t0);
    if (t >= dur) c->dur = 0;
    else v = (int32_t)((uint32_t)(c->to - c->from) * (uint32_t)t) / dur + c->from;   /* imul; cdq; idiv */
    if (c->cur == v) return;
    c->cur = v;
    IDirectSoundBuffer_SetVolume(c->buf, scaled_mb(v, *g_gaudio.vol_music));
}

/* FUN_004d5910 (cdecl): command 1 — the slot's stream (none: nothing): with a buffer its channel to full (0x4d5820), its
 * volume applied (vt + 0x1c), played (vt + 0xc: the slot's +0x10 bit 0 = loop) */
void ga_cmd_play(const gs_slot *s)
{
    ga_stream **sp = &g_gaudio.streams[s->id];
    ga_stream *st = *sp;
    if (!st) return;
    if (st->buf) ga_chan_set(&st->chan, 0x400);
    g_gaudio_calls.pc_apply(*sp);
    g_gaudio_calls.pc_play(*sp, (uint8_t)(s->loop & 1));
}

/* FUN_004d5960 (cdecl): command 3 — the slot's stream (none: nothing): ms (+0x14) 0 → at once to +0x10 (with a buffer:
 * 0x4d5820); else a fade from the current volume to +0x10 over ms from now, when they differ */
void ga_cmd_volume(const gs_slot *s)
{
    ga_stream *st = g_gaudio.streams[s->id];
    if (!st) return;
    const int32_t ms = (int32_t)s->vol;
    if (!ms) {
        if (!st->buf) return;
        ga_chan_set(&st->chan, (int32_t)s->loop);
        return;
    }
    const int32_t to = (int32_t)s->loop;
    if (st->chan.cur == to) return;
    st->chan.from = st->chan.cur;
    st->chan.to = to;
    st->chan.dur = ms;
    st->chan.t0 = g_sys.timeGetTime();
}

/* FUN_004d5db0: deferred 3D settings pending (0x5dd708) → cleared, the listener's CommitDeferredSettings */
void ga_commit(void)
{
    if (!*g_gs_listener.commit) return;
    IDirectSound3DListener *l = *g_gs_listener.listener;
    *g_gs_listener.commit = 0;
    IDirectSound3DListener_CommitDeferredSettings(l);
}

#endif
/* FUN_004d5dd0 / YSF_00515d20 (thiscall): the bank entry's ctor — no voices, nothing pending */
void ga_bank_ctor(gs_bank *b)
{
    b->voice = NULL;
    b->pending = 0;
}

/* FUN_004d5de0 / YSF_00516250 (thiscall, retn 4): the voice to play — the first not playing (GetStatus bit 0, the status zeroed before
 * each); all playing: −1 with effect flag 4 (GS_FX_ONE), else the oldest started at least the record's +0x10 ms before now
 * (|now − start| signed; ties: the first; none: −1). Counts signed (jle / jl). */
int32_t ga_voice_pick(const gs_bank *b, uint32_t now)
{
    const int32_t n = (int32_t)b->fx.nvoice;
    for (int32_t i = 0; i < n; i++) {
        DWORD st = 0;
        IDirectSoundBuffer_GetStatus(b->voice[i].buf, &st);
        if (!(st & 1)) return i;
    }
    if (b->fx.flags & GS_FX_ONE) return -1;
    int32_t best = -1, age = 0;
    const int32_t window = (int32_t)b->fx.unk_10;
    for (int32_t i = 0; i < n; i++) {
        const int32_t a = abs_diff(now, b->voice[i].t0);
        if (a < window) continue;         /* jl */
        if (age >= a) continue;           /* jge */
        age = a;
        best = i;
    }
    return best;
}

/* FUN_004d6090 / YSF_00516520 (thiscall, retn 10h): play the bank (no voices: nothing) — pending cleared; one voice mid-fade (vol[1] ≠
 * vol[0]) and playing: its fade retargeted to vol at once (the stop-at-target flag +0x5D cleared, the step = the whole
 * difference). Else the voice 0x4d5de0 picks (−1: nothing): with a point and a 3D facet, its position (the bits), the
 * record's distances (fld / fstp dword) and SetAllParameters (DS3D_DEFERRED; the commit flag up); its volume / target vol,
 * no step, no stop flag, started now, state 1 (the thread's 0x4d6290 starts it), loop (bool). */
void ga_bank_play(gs_bank *b, uint32_t now, int32_t loop, int32_t vol, const float *at)
{
    if (!b->voice) return;
    b->pending = 0;
    if (b->fx.nvoice == 1 && b->voice[0].vol[1] != b->voice[0].vol[0]) {
        DWORD st = 0;
        IDirectSoundBuffer_GetStatus(b->voice[0].buf, &st);
        if (st & 1) {
            gs_voice *v = &b->voice[0];
            v->unk_5d = 0;
            v->vol[1] = (uint32_t)vol;
            v->vol[2] = v->vol[1] - v->vol[0];
            return;
        }
    }
    const int32_t i = ga_voice_pick(b, now);
    if (i == -1) return;
    if (at && b->voice[i].buf3d) {
        gs_voice *v = &b->voice[i];
        memcpy(&v->p3d.vPosition.x, &at[0], 4);
        memcpy(&v->p3d.vPosition.y, &at[1], 4);
        memcpy(&v->p3d.vPosition.z, &at[2], 4);
        b->voice[i].p3d.flMinDistance = b->fx.min_dist;   /* fld / fstp dword */
        b->voice[i].p3d.flMaxDistance = b->fx.max_dist;
        IDirectSound3DBuffer_SetAllParameters(b->voice[i].buf3d, &b->voice[i].p3d, DS3D_DEFERRED);
        *g_gs_listener.commit = 1;
    }
    gs_voice *v = &b->voice[i];
    v->vol[0] = (uint32_t)vol;
    v->vol[1] = (uint32_t)vol;
    v->vol[2] = 0;
    v->unk_5d = 0;
    v->t0 = now;
    v->playing = 1;
    v->loop = loop != 0;
}

/* FUN_004d61b0 / YSF_005143a0 (thiscall, retn 10h; `now` unread): the bank's voices (no array: nothing; count unsigned) fade to target
 * over ms (0 → 1): each with a buffer, its target set and step = 16·(target − volume) / ms (shl 4: wrapping; idiv);
 * those playing (state 2) take the stop-at-target flag (stop ≠ 0) */
void ga_bank_fade(gs_bank *b, uint32_t now, int32_t target, int32_t ms, int32_t stop)
{
    (void)now;
    if (!b->voice) return;
    if (!ms) ms = 1;
    const uint8_t st = stop != 0;
    const uint32_t n = b->fx.nvoice;
    for (uint32_t i = 0; i < n; i++) {
        gs_voice *v = &b->voice[i];
        if (!v->buf) continue;
        v->vol[1] = (uint32_t)target;
        v->vol[2] = (uint32_t)((int32_t)((v->vol[1] - v->vol[0]) << 4) / ms);
        if (v->playing == 2) v->unk_5d = st;
    }
}

/* FUN_004d6230 / YSF_00516640 (thiscall): the bank's playing voices (state 2, with a buffer) SetVolume'd: their volume scaled by
 * 0x569e10 (0x4d4a40) */
void ga_bank_volume(gs_bank *b)
{
    if (!b->voice) return;
    const uint32_t n = b->fx.nvoice;
    for (uint32_t i = 0; i < n; i++) {
        gs_voice *v = &b->voice[i];
        if (!v->buf || v->playing != 2) continue;
        IDirectSoundBuffer_SetVolume(v->buf, scaled_mb((int32_t)v->vol[0], *g_gaudio.vol_se));
    }
}

/* FUN_004d6290 / YSF_005166a0 (thiscall): one 16 ms step of the bank's voices (no array / count 0, unsigned: nothing). Each with a
 * buffer: a fade (target ≠ volume) steps (volume += step; reaching / passing the target, signed, by the difference's
 * sign: the target, no step) and SetVolume's; then state 1 → 2: SetCurrentPosition 0, SetVolume, Play (LOOPING when its
 * loop; TERMINATEBY_TIME (8) with the record's LOCDEFER) — failed: state 0, no stop flag; state 2 at its target with the
 * stop flag: Stop, state 0, no flag */
void ga_bank_tick(gs_bank *b)
{
    if (!b->voice) return;
    const uint32_t n = b->fx.nvoice;
    for (uint32_t i = 0; i < n; i++) {
        gs_voice *v = &b->voice[i];
        if (!v->buf) continue;
        const int32_t d = (int32_t)(v->vol[1] - v->vol[0]);
        if (d) {
            v->vol[0] += v->vol[2];
            if (d > 0) {
                if ((int32_t)v->vol[0] >= (int32_t)v->vol[1]) {
                    v->vol[0] = v->vol[1];
                    v->vol[2] = 0;
                }
            } else if ((int32_t)v->vol[0] <= (int32_t)v->vol[1]) {
                v->vol[0] = v->vol[1];
                v->vol[2] = 0;
            }
            IDirectSoundBuffer_SetVolume(v->buf, scaled_mb((int32_t)v->vol[0], *g_gaudio.vol_se));
        }
        if (v->playing == 1) {
            v->playing = 2;
            IDirectSoundBuffer_SetCurrentPosition(v->buf, 0);
            IDirectSoundBuffer_SetVolume(v->buf, scaled_mb((int32_t)v->vol[0], *g_gaudio.vol_se));
            uint32_t f = v->loop ? 1u : 0u;
            if (b->fx.ds_flags & 0x40000u) f |= 8u;
            if (IDirectSoundBuffer_Play(v->buf, 0, 0, f) < 0) {
                v->playing = 0;
                v->unk_5d = 0;
            }
        } else if (v->playing == 2 && v->vol[1] == v->vol[0] && v->unk_5d) {
            IDirectSoundBuffer_Stop(v->buf);
            v->playing = 0;
            v->unk_5d = 0;
        }
    }
}

#ifndef DE_GAME_YSF
/* ---------------------------------------------------------------- the sound thread */

/* One pass of FUN_004d59b0 (the loop's body, from its top to its SleepEx): t = now; under the lock the clock (0x5dd598)
 * ← now (a second timeGetTime) and the FIRST runnable slot (cmd ≠ 0 and delay 0 or |clock − queued| ≥ delay, signed) —
 * only one per pass — runs: 1 0x4d5910, 2 its stream's stop (vt + 0x10; none: nothing), 3 0x4d5960, 4 / 5 the bank's play
 * (0x4d6090: loop, volume / 0x400 at the point), 6 a fade to 0 over +0x10 then stop, 7 a fade to +0x10 over +0x14
 * (0x4d61b0; the bank address formed without a test); any cmd (also out of range) frees the slot. Unlocked: the 3D commit
 * (0x4d5db0), every bank's tick (0x4d6290; the array reread each), both streams' refill (vt + 0x18; no NULL test), the
 * thread object's check (0x4edcc0: exit / suspend requests), SleepEx(max(16 − |now − t|, 0), alertable). */
void ga_thread_pass(void)
{
    const gaudio_calls *C = &g_gaudio_calls;
    const uint32_t t = g_sys.timeGetTime();
    C->th_enter(g_gsound.lock);
    *g_gsound.locked = 1;
    const uint32_t now = g_sys.timeGetTime();
    *g_gaudio.snd_now = now;
    for (uint32_t i = 0; i < GS_NSLOT; i++) {
        gs_slot *s = &g_gsound.slots[i];
        if (!s->cmd) continue;
        if (s->delay && abs_diff(now, s->time) < (int32_t)s->delay) continue;
        switch (s->cmd) {
        case 1: ga_cmd_play(s); break;
        case 2: {
            ga_stream *st = g_gaudio.streams[s->id];
            if (st) C->th_stop(st);
            break;
        }
        case 3: ga_cmd_volume(s); break;
        case 4: ga_bank_play(bank_at(s->id), now, (int32_t)s->loop, (int32_t)s->vol, NULL); break;
        case 5: ga_bank_play(bank_at(s->id), now, (int32_t)s->loop, 0x400, s->at); break;
        case 6: ga_bank_fade(bank_at(s->id), now, 0, (int32_t)s->loop, 1); break;
        case 7: ga_bank_fade(bank_at(s->id), now, (int32_t)s->loop, (int32_t)s->vol, 0); break;
        default: break;
        }
        (*g_gsound.slots_free)++;
        s->cmd = 0;
        break;
    }
    C->th_leave(g_gsound.lock);
    *g_gsound.locked = 0;
    ga_commit();
    const uint32_t n = *g_gaudio.nbanks;
    for (uint32_t i = 0, off = 0; i < n; i++, off += sizeof(gs_bank))
        ga_bank_tick((gs_bank *)((uint8_t *)*banks_ref() + off));
    for (uint32_t i = 0; i < 2; i++) C->th_update(g_gaudio.streams[i]);
    C->th_check(g_gaudio.thread);
    int32_t ms = 16 - abs_diff(g_sys.timeGetTime(), t);
    if (ms < 0) ms = 0;                   /* jns */
    C->th_sleep((uint32_t)ms, 1);
}

/* FUN_004edcc0 (thiscall on the thread object: +0 its handle, +8 the request flags, +0xC the exit code): flag 1 —
 * _endthreadex(the code), never returns; flag 2 — SuspendThread(its own handle) (rhost: the fiber parks until
 * ResumeThread); EAX the flags, or SuspendThread's */
uint32_t ga_thread_check(void *thread)
{
    const uint8_t *t = thread;
    uint32_t fl;
    memcpy(&fl, t + 8, 4);
    if (!fl) return 0;
    if (fl & 1) { uint32_t code; memcpy(&code, t + 0xc, 4); g_ga_thread_calls.exit(code); }
    memcpy(&fl, t + 8, 4);
    if (fl & 2) { HANDLE h; memcpy(&h, t, sizeof h); return g_ga_thread_calls.suspend(h); }
    return fl;
}

/* FUN_004d59b0 (stdcall, the thread's start routine; its argument unread): passes forever — the only wait is each pass's
 * alertable SleepEx (rhost: the fiber's yield, one pass per Present); the only way out is 0x4edcc0's _endthreadex */
uint32_t WINAPI ga_thread(void *arg)
{
    (void)arg;
    for (;;) ga_thread_pass();
}

/* ---------------------------------------------------------------- SoundStream_OggVorbis */

/* FUN_004ee0c0 (thiscall, retn 4): one comment tag — copied (_alloca), upper-cased (_strupr 0x4fdcd4: ASCII a–z with the
 * C locale, its only one here), "LOOPSTART=" → loop_start, else "LOOPLENGTH=" → loop_end (_atoi64 = _strtoi64 base 10:
 * saturating), anywhere in the tag */
void ga_ogg_tag(ga_stream *s, const char *tag)
{
    const size_t n = strlen(tag) + 1;
    char buf[n];
    memcpy(buf, tag, n);
    for (char *p = buf; *p; p++)
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
    const char *q = strstr(buf, "LOOPSTART=");
    if (q) {
        s->loop_start = (int64_t)strtoll(q + 10, NULL, 10);
        return;
    }
    q = strstr(buf, "LOOPLENGTH=");
    if (q) s->loop_end = (int64_t)strtoll(q + 11, NULL, 10);
}

/* FUN_004ee170 (thiscall; vt + 0x1c): with a buffer, the channel's volume applied (its tail 0x4d56b0: with the channel's
 * buffer, SetVolume of its current volume scaled by 0x569dcc) */
void ga_ogg_volume(ga_stream *s)
{
    if (!s->buf) return;
    ga_chan *c = &s->chan;
    if (!c->buf) return;
    IDirectSoundBuffer_SetVolume(c->buf, scaled_mb(c->cur, *g_gaudio.vol_music));
}

/* FUN_004ee180 (thiscall; vt + 8): not playing; a buffer → silenced (−10000), stopped, released (reread), cleared; an
 * open file → the decoder cleared (its back-end's ov_clear, which closes the file through the callbacks), the FILE
 * forgotten. The channel's AddRef'd copy (+0x40) is kept as it was. */
void ga_ogg_close(ga_stream *s)
{
    s->playing = 0;
    if (s->buf) {
        IDirectSoundBuffer_SetVolume(s->buf, -10000);
        IDirectSoundBuffer_Stop(s->buf);
        if (s->buf) {
            IDirectSoundBuffer_Release(s->buf);
            s->buf = NULL;
        }
    }
    if (!s->fp) return;
    if (*g_gaudio.use_wu) g_gaudio_calls.cl_clear_wu(s->ovf_wu);
    else g_gaudio_calls.cl_clear(s->ovf);
    s->fp = NULL;
}

/* FUN_004ee210 (thiscall, retn 10h): decode into buf from *got up to len (unsigned): ov_read (little-endian, 16-bit,
 * signed) until full or a result ≤ 0 — each result added first, so an error moves *got back (32-bit wrapping); *got ←
 * the position; EAX the last result (1 when nothing was read) */
int32_t ga_ogg_decode(ga_stream *s, uint8_t *buf, uint32_t len, uint32_t *got, int32_t *bitstream)
{
    uint32_t v = *got;
    int32_t r = 1;
    while (v < len) {
        if (*g_gaudio.use_wu) r = g_gaudio_calls.rd_read_wu(s->ovf_wu, buf + v, (int32_t)(len - v), 0, 2, 1, bitstream);
        else r = g_gaudio_calls.rd_read(s->ovf, buf + v, (int32_t)(len - v), 0, 2, 1, bitstream);
        v += (uint32_t)r;
        if (r <= 0) break;
    }
    *got = v;
    return r;
}

/* FUN_004ee2a0 (thiscall, retn 4; vt + 0xc): with a buffer, Play (LOOPING always), the loop flag ← loop, playing */
void ga_ogg_play(ga_stream *s, uint8_t loop)
{
    if (!s->buf) return;
    IDirectSoundBuffer_Play(s->buf, 0, 0, DSBPLAY_LOOPING);
    s->loop = loop;
    s->playing = 1;
}

/* FUN_004ee2d0 (thiscall; vt + 0x10): with a buffer, Stop, not playing */
void ga_ogg_stop(ga_stream *s)
{
    if (!s->buf) return;
    IDirectSoundBuffer_Stop(s->buf);
    s->playing = 0;
}

/* the loop seek: pcm_seek(loop_start / align) (__alldiv: signed, the divisor zero-extended) */
static int32_t loop_seek(ga_stream *s, ga_ov_seek_fn *wu, ga_ov_seek_fn *vf)
{
    const int64_t at = s->loop_start / (int64_t)(uint64_t)s->align;
    return *g_gaudio.use_wu ? wu(s->ovf_wu, at) : vf(s->ovf, at);
}

/* FUN_004ee320 (thiscall; vt + 0x18): the refill — with a buffer and playing: busy; the channel's fade stepped
 * (0x4d5870); the play cursor's half (GetCurrentPosition: ≥ 0x4000) the same as at the last refill → nothing. Else the
 * other half refilled: at / past the loop's end (signed 64) → the loop seek (result unread) and pos ← loop_END. Lock the
 * old half (BUFFERLOST: Restore, Lock again) — failed: silenced, stopped (vt + 0x10), returning with busy STILL SET
 * (retail: 0x4d50a0 then waits forever). The part n = the locked bytes, cut to loop_end − pos when (int32)(pos + n)
 * sign-extended reaches the end; decoded (0x4ee210) — nothing (≤ 0): the half zeroed, silenced, stopped; else pos += got
 * and: before the end with the half full → done; before the end, not looping → the rest zeroed; else (the end, or a short
 * part looping) the loop seek: failed → silenced, stopped; ok → the rest decoded from the loop start (pos = start + its
 * got) or, the half full, pos = start. Then Unlock (0x4000 whatever was locked), the half recorded, not busy. */
void ga_ogg_refill(ga_stream *s)
{
    const gaudio_calls *C = &g_gaudio_calls;
    if (!s->buf || !s->playing) return;
    s->busy = 1;
    ga_chan_fade(&s->chan);
    DWORD cursor = 0;                     /* retail's [esp+10h] (unset before the call): the play cursor, then the decode's
                                           * got */
    IDirectSoundBuffer_GetCurrentPosition(s->buf, &cursor, NULL);
    const uint32_t half = cursor >= GA_HALF;   /* cmp; sbb; inc */
    if (half == s->half) {
        s->busy = 0;
        return;
    }
    if (s->pos >= s->loop_end) {
        loop_seek(s, C->up_seek_wu, C->up_seek);
        s->pos = s->loop_end;
    }
    void *p = NULL;
    DWORD n = GA_HALF;
    HRESULT hr = IDirectSoundBuffer_Lock(s->buf, s->half << 14, GA_HALF, &p, &n, NULL, NULL, 0);
    if (hr == GA_DSERR_BUFFERLOST) {
        IDirectSoundBuffer_Restore(s->buf);
        hr = IDirectSoundBuffer_Lock(s->buf, s->half << 14, GA_HALF, &p, &n, NULL, NULL, 0);
    }
    if (hr < 0) {
        IDirectSoundBuffer_SetVolume(s->buf, -10000);
        C->up_stop(s);
        return;                           /* busy stays 1 */
    }
    uint8_t *dst = p;
    const uint32_t lo = (uint32_t)s->pos;
    if ((int64_t)(int32_t)(lo + (uint32_t)n) >= s->loop_end) n = (uint32_t)s->loop_end - lo;   /* lea; cdq */
    uint32_t got = 0;
    int32_t bs = 0;
    if (ga_ogg_decode(s, dst, (uint32_t)n, &got, &bs) <= 0) {
        memset(dst, 0, GA_HALF);
        goto fail;
    }
    s->pos += got;                        /* add; adc 0 */
    if (s->pos < s->loop_end) {
        if (n == GA_HALF) goto unlock;
        if (!s->loop) {
            memset(dst + n, 0, GA_HALF - n);
            goto unlock;
        }
    }
    if (loop_seek(s, C->up_seek2_wu, C->up_seek2)) goto fail;
    if (GA_HALF - (uint32_t)n) {
        got = 0;
        bs = 0;
        ga_ogg_decode(s, dst + n, GA_HALF - (uint32_t)n, &got, &bs);
        s->pos = s->loop_start + (int64_t)(uint64_t)got;
    } else {
        s->pos = s->loop_start;
    }
    goto unlock;
fail:
    IDirectSoundBuffer_SetVolume(s->buf, -10000);
    C->up_stop2(s);
unlock:
    IDirectSoundBuffer_Unlock(s->buf, dst, GA_HALF, NULL, 0);
    s->half = half;
    s->busy = 0;
}

/* FUN_004ee5e0 (thiscall): SoundStream's ctor — vtable 0x539530, no device / buffer, flags clear, sizes 0, loop end
 * 0x1FFFFFFFFFFFF, pos 0, rate_k 0.0 (fldz / fstp qword), the channel: no buffer, volumes 0x400, no fade */
ga_stream *ga_stream_ctor(ga_stream *s)
{
    s->rate_k = 0.0;
    s->vt = g_gaudio.vt_base;
    s->ds = NULL;
    s->buf = NULL;
    s->playing = 0;
    s->loop = 0;
    s->busy = 0;
    s->align = 0;
    s->total = 0;
    s->loop_start = 0;
    s->loop_end = 0x1FFFFFFFFFFFFLL;
    s->pos = 0;
    s->chan.buf = NULL;
    s->chan.cur = 0x400;
    s->chan.from = 0x400;
    s->chan.to = 0x400;
    s->chan.dur = 0;
    s->chan.t0 = 0;
    return s;
}

/* FUN_004ee6e0 (thiscall): SoundStream_OggVorbis's ctor — the base's, its vtable 0x539558, no file, half 1 */
ga_stream *ga_ogg_ctor(ga_stream *s)
{
    ga_stream_ctor(s);
    s->vt = g_gaudio.vt_ogg;
    s->fp = NULL;
    s->half = 1;
    return s;
}

/* FUN_004ee710 (vt + 0x20): ".ogg" (.rdata 0x53957c) */
const char *ga_ogg_ext(ga_stream *s)
{
    (void)s;
    return g_gaudio.ext_ogg;
}

/* FUN_004ee780 (thiscall, retn 8; vt + 4; AL): open `path` — no device: 0. Closed first (vt + 8); fopen "rb" (none: 0);
 * the decoder opened on it with the callbacks (result unread), its info (channels read as a word, rate): a PCM 16-bit
 * format (block align 2·channels (a word), bytes/s 2·channels·rate, cbSize 0x12 — retail's), a 0x8000-byte buffer with
 * `flags` (failed: closed, 0); the channel takes the buffer (AddRef); the whole buffer locked (ENTIREBUFFER; result
 * unread) and decoded into, unlocked (the locked bytes); pos = the decoded bytes; align = (bits / 8)·channels; rate_k =
 * 1 / (align × 44.1) (fild dword +2^32 if negative, fmul qword, fld1, fdivrp, fstp qword); half 1; total = align ×
 * pcm_total's low dword; loop start 0 / end 0x1FFFFFFFFFFFF, then the comments' tags (0x4ee0c0); end += start, both × align
 * (__allmul: 64-bit wrapping). 1. */
uint8_t ga_ogg_open(ga_stream *s, const char *path, uint32_t flags)
{
    const gaudio_calls *C = &g_gaudio_calls;
    if (!s->ds) return 0;
    C->op_close(s);
    void *fp = C->op_fopen(path, g_gaudio.mode_rb);
    s->fp = fp;
    if (!fp) return 0;
    if (*g_gaudio.use_wu) C->op_open_wu(fp, s->ovf_wu, NULL, 0, g_gaudio.cbs);
    else C->op_open(fp, s->ovf, NULL, 0, g_gaudio.cbs);
    const ga_vinfo *vi = *g_gaudio.use_wu ? C->op_info_wu(s->ovf_wu, -1) : C->op_info(s->ovf, -1);
    WAVEFORMATEX wf;
    memset(&wf, 0, sizeof wf);
    wf.cbSize = 0x12;
    wf.nChannels = (WORD)vi->channels;
    wf.nAvgBytesPerSec = (uint32_t)wf.nChannels * (uint32_t)vi->rate * 2u;
    wf.nSamplesPerSec = (uint32_t)vi->rate;
    wf.wBitsPerSample = 16;
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nBlockAlign = (WORD)(wf.nChannels * 2u);
    DSBUFFERDESC d;
    memset(&d, 0, sizeof d);
    d.dwSize = 0x24;
    d.dwFlags = flags;
    d.dwBufferBytes = 0x8000;
    d.dwReserved = 0;
    d.lpwfxFormat = &wf;
    if (IDirectSound8_CreateSoundBuffer(s->ds, &d, &s->buf, NULL) < 0) {
        C->op_close2(s);
        return 0;
    }
    s->chan.buf = s->buf;
    IDirectSoundBuffer_AddRef(s->buf);
    void *p = NULL;
    DWORD n = 0x8000;
    IDirectSoundBuffer_Lock(s->buf, 0, 0x8000, &p, &n, NULL, NULL, DSBLOCK_ENTIREBUFFER);
    uint32_t got = 0;
    int32_t bs = 0;
    ga_ogg_decode(s, p, (uint32_t)n, &got, &bs);
    IDirectSoundBuffer_Unlock(s->buf, p, n, NULL, 0);
    s->pos = (int64_t)(uint64_t)got;
    const uint32_t align = (uint32_t)(wf.wBitsPerSample >> 3) * (uint32_t)wf.nChannels;
    s->half = 1;
    s->align = align;
    s->rate_k = (double)(1.0L / ((long double)align * 44.1));   /* .rdata 0x539588 44.1 (qword); 0x539248 2^32 */
    const int64_t tot = *g_gaudio.use_wu ? C->op_total_wu(s->ovf_wu, -1) : C->op_total(s->ovf, -1);
    s->total = (uint64_t)(s->align * (uint32_t)tot);
    s->loop_start = 0;
    s->loop_end = 0x1FFFFFFFFFFFFLL;
    const ga_vcomment *vc = *g_gaudio.use_wu ? C->op_comment_wu(s->ovf_wu, 0) : C->op_comment(s->ovf, 0);
    if (vc)
        for (int32_t i = 0; i < vc->comments; i++) ga_ogg_tag(s, vc->user_comments[i]);
    const uint64_t a = s->align;
    s->loop_end = (int64_t)((uint64_t)s->loop_end + (uint64_t)s->loop_start);
    s->loop_start = (int64_t)(a * (uint64_t)s->loop_start);
    s->loop_end = (int64_t)(a * (uint64_t)s->loop_end);
    return 1;
}

/* FUN_004ee070 (cdecl): the read callback — _fread (a tail jmp) */
uint32_t ga_cb_read(void *buf, uint32_t size, uint32_t n, void *f) { return g_gaudio_calls.cb_fread(buf, size, n, f); }

/* FUN_004ee080 (cdecl): the seek callback — _fseek(f, the offset's low dword, whence) */
int32_t ga_cb_seek(void *f, int64_t off, int32_t whence) { return g_gaudio_calls.cb_fseek(f, (int32_t)off, whence); }

/* FUN_004ee0a0 (cdecl): the close callback — _fclose (a tail jmp) */
int32_t ga_cb_close(void *f) { return g_gaudio_calls.cb_fclose(f); }

/* FUN_004ee0b0 (cdecl): the tell callback — _ftell (a tail jmp) */
int32_t ga_cb_tell(void *f) { return g_gaudio_calls.cb_ftell(f); }
#endif
