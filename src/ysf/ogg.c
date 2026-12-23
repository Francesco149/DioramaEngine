/* ysf/ogg.c — see ysf/ogg.h. x87: 24-bit in game (long double here, the stores' types retail's). */
#include "ysf/ogg.h"
#include <string.h>
#include "gaudmgr.h"
#include "geax.h"
#include "gsound.h"
#include "gscr_scene.h"
#include "nnk.h"
#include "rterror.h"
#include "sysapi.h"
#include "ysf/audio.h"
#include "../retail_data.h"

#define C g_yogg_calls
yogg_refs g_yogg;
yogg_calls g_yogg_calls;

#define E_FAIL_ ((int32_t)0x80004005)
#define BUFFERLOST ((HRESULT)0x88780096)
#define HALF 0x4000

static void rel(void *o) { ((IUnknown *)o)->lpVtbl->Release((IUnknown *)o); }

/* the stream's back-end and its OggVorbis_File */
static const yo_lib *lib(void) { return *g_yogg.use_wu ? &g_yogg.wu : &g_yogg.vf; }
static void *vfile(yo_stream *s) { return *g_yogg.use_wu ? s->ovf_wu : s->ovf; }

/* YSF_00529b80 (cdecl; Ys VI 0x4ede50): with the current directory the exe's release\programs (its path's directory + the text): wuvorbis
 * when asked for (0x52bfb0; its CPU level set from its own detection), else or when that fails vorbisfile.dll and its seven entries (no
 * such file: RuntimeError, line 56) */
void vorbis_load(uint8_t use_wu)
{
    char cwd[264], dir[264];
    C.cwd_get(0x104, cwd);
    strcpy(dir, cwd);
    path_dir(dir, '\\');                                                         /* 0x529bda */
    strcat(dir, "release\\programs\\");
    C.cwd_set(dir);
    if (use_wu) {
        if (gam_wu_load(NULL) == 0) (*g_yogg.wu_set_cpu)((int32_t)(*g_yogg.wu_cpu)());         /* 0x529c2c, 0x529c3c */
        else use_wu = 0;
    }
    *g_yogg.use_wu = use_wu;
    if (!use_wu) {
        const HMODULE m = *g_yogg.module = C.load("vorbisfile.dll");
        if (!m) {
            C.cwd_set(cwd);
            rt_throw(56, ".\\lowlv\\audio\\audioss_ogg.cpp", "failed: load vorbisfile.dll");
        }
        const yo_lib *l = &g_yogg.vf;
        *(FARPROC *)l->clear = C.proc(m, "ov_clear");
        *(FARPROC *)l->total = C.proc(*g_yogg.module, "ov_pcm_total");
        *(FARPROC *)l->seek = C.proc(*g_yogg.module, "ov_pcm_seek");
        *(FARPROC *)l->info = C.proc(*g_yogg.module, "ov_info");
        *(FARPROC *)l->comment = C.proc(*g_yogg.module, "ov_comment");
        *(FARPROC *)l->open = C.proc(*g_yogg.module, "ov_open_callbacks");
        *(FARPROC *)l->read = C.proc(*g_yogg.module, "ov_read");
    }
    C.cwd_set(cwd);
}

/* ================= the stream classes ================= */

/* YSF_00529a30 (stdcall): SoundStream's constructor */
yo_stream *ystream_init(yo_stream *s)
{
    s->vt = g_yogg.vt_stream;
    s->chan.buf = NULL;
    s->chan.cur = s->chan.from = s->chan.to = 0x400;
    s->chan.dur = 0;
    s->chan.t0 = 0;
    s->chan.se = 0;
    s->rate_k = 0.0;
    s->ds = NULL;
    s->buf = NULL;
    s->playing = s->loop = 0;
    s->busy = 0;
    s->align = 0;
    s->total = 0;
    s->loop_start = 0;
    s->loop_end = 0x1ffffffffffffLL;
    s->pos = 0;
    return s;
}

/* YSF_00529ad0 (thiscall): SoundStream's destructor: the device's and the channel's buffer's references dropped */
void ystream_free(yo_stream *s)
{
    s->vt = g_yogg.vt_stream;
    if (s->ds) {
        rel(s->ds);
        s->ds = NULL;
    }
    if (s->chan.buf) {
        rel(s->chan.buf);
        s->chan.buf = NULL;
    }
}

/* YSF_00529b50 (thiscall, vt + 0) */
yo_stream *ystream_del(yo_stream *s, uint32_t flags)
{
    ystream_free(s);
    if (flags & 1) C.op_delete(s);
    return s;
}

/* YSF_00529db0 (stdcall): SoundStream_OggVorbis's constructor */
yo_stream *yogg_init(yo_stream *s)
{
    ystream_init(s);
    s->vt = g_yogg.vt_ogg;
    s->fp = NULL;
    s->half = 1;
    return s;
}

/* YSF_00529e40 (stdcall): its destructor: closed, then the base's */
void yogg_free(yo_stream *s)
{
    s->vt = g_yogg.vt_ogg;
    yogg_close(s);
    ystream_free(s);
}

/* YSF_00529e20 (thiscall, vt + 0) */
yo_stream *yogg_del(yo_stream *s, uint32_t flags)
{
    yogg_free(s);
    if (flags & 1) C.op_delete(s);
    return s;
}

/* YSF_00529b70 (vt + 0x20) */
const char *yogg_ext(yo_stream *s) { (void)s; return g_yogg.ext; }

/* YSF_00529d70: the decoder's seek on the FILE, the offset's low dword (read, close, tell — 0x529d60, 0x529d90, 0x529da0 — are bare jumps to
 * fread, fclose, ftell: nothing to port, the bench cannot patch them) */
int32_t yogg_cb_seek(void *f, int64_t off, int32_t whence) { return C.fseek(f, (int32_t)off, whence); }

/* YSF_00529ea0 (EDI text; Ys VI 0x4ee0c0): a comment in capitals (a copy): LOOPSTART= into the loop's start, else LOOPLENGTH= into its end */
void yogg_tag(const char *text, yo_stream *s)
{
    char *t = __builtin_alloca(strlen(text) + 1);
    strcpy(t, text);
    C.strupr(t);
    char *p = C.strstr(t, "LOOPSTART=");
    if (p) {
        s->loop_start = C.atoi64(p + 10);
        return;
    }
    p = C.strstr(t, "LOOPLENGTH=");
    if (p) s->loop_end = C.atoi64(p + 11);
}

/* YSF_0052a360 (EDI n; Ys VI 0x4ee210): decoded into p from *got on until n bytes are there or the decoder gives none; the last read's
 * result (1 when none was needed), added to *got also when negative */
int32_t yogg_decode(yo_stream *s, uint8_t *p, int32_t *got, int32_t *bs, int32_t n)
{
    int32_t at = *got, r = 1;
    while ((uint32_t)at < (uint32_t)n) {
        r = (*lib()->read)(vfile(s), p + at, n - at, 0, 2, 1, bs);               /* 0x52a39b / 0x52a3a9 */
        at += r;
        if (r <= 0) break;
    }
    *got = at;
    return r;
}

/* YSF_00529f40 (thiscall, vt + 4; Ys VI 0x4ee780): the file opened, its format's buffer made (0x8000 bytes, the flags given) and filled,
 * the length and the loop's points in bytes. 0: no device, no file, no buffer. (The decoder's own failures are not looked at) */
uint8_t yogg_open(yo_stream *s, const char *path, uint32_t flags)
{
    if (!s->ds) return 0;
    yogg_close(s);                                                               /* 0x529f67 */
    void *fp = C.fopen(path, "rb");
    s->fp = fp;
    if (!fp) return 0;
    (*lib()->open)(fp, vfile(s), NULL, 0, g_yogg.cbs);                           /* 0x529fbb / 0x529fd2 */
    const yo_vinfo *vi = (*lib()->info)(vfile(s), -1);                           /* 0x529ff0 / 0x52a001 */
    WAVEFORMATEX wf;
    memset(&wf, 0, sizeof wf);
    wf.wFormatTag = 1;
    wf.nChannels = (uint16_t)vi->channels;
    wf.nSamplesPerSec = (uint32_t)vi->rate;
    wf.nAvgBytesPerSec = 2u * ((uint32_t)wf.nChannels * wf.nSamplesPerSec);
    wf.nBlockAlign = (uint16_t)(2u * wf.nChannels);
    wf.wBitsPerSample = 16;
    wf.cbSize = 0x12;
    DSBUFFERDESC d;
    memset(&d, 0, sizeof d);
    d.dwSize = 0x24;
    d.dwFlags = flags;
    d.dwBufferBytes = 2 * HALF;
    d.lpwfxFormat = &wf;
    if (IDirectSound8_CreateSoundBuffer(s->ds, &d, &s->buf, NULL) < 0) {         /* 0x52a0dd */
        yogg_close(s);                                                           /* 0x52a0ea */
        return 0;
    }
    s->chan.buf = s->buf;
    IDirectSoundBuffer_AddRef(s->buf);
    void *p;
    DWORD n = 2 * HALF;
    IDirectSoundBuffer_Lock(s->buf, 0, 2 * HALF, &p, &n, NULL, NULL, DSBLOCK_ENTIREBUFFER);
    int32_t got = 0, bs = 0;
    yogg_decode(s, p, &got, &bs, (int32_t)n);
    IDirectSoundBuffer_Unlock(s->buf, p, n, NULL, 0);
    s->pos = (uint32_t)got;
    s->half = 1;
    s->align = (uint32_t)(wf.wBitsPerSample >> 3) * wf.nChannels;
    s->rate_k = (double)(1.0L / ((long double)s->align * 44.1));                 /* 0x562dc8 (double) */
    const uint32_t frames = (uint32_t)(*lib()->total)(vfile(s), -1);             /* 0x52a1be / 0x52a1cd */
    s->total = (uint32_t)(s->align * frames);
    s->loop_start = 0;
    s->loop_end = 0x1ffffffffffffLL;
    const yo_vcomment *vc = (*lib()->comment)(vfile(s), 0);                      /* 0x52a204 / 0x52a23a */
    if (vc)
        for (int32_t i = 0; i < vc->n; i++) yogg_tag(vc->text[i], s);
    s->loop_end += s->loop_start;
    s->loop_start *= (int64_t)(uint64_t)s->align;
    s->loop_end *= (int64_t)(uint64_t)s->align;
    return 1;
}

/* YSF_0052a2d0 (thiscall, vt + 8; Ys VI 0x4ee180): silenced, stopped, the buffer released, the decoder cleared (which closes the file) */
void yogg_close(yo_stream *s)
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
    (*lib()->clear)(vfile(s));                                                   /* 0x52a322 / 0x52a33e */
    s->fp = NULL;
}

/* YSF_0052a3d0 (thiscall, vt + 0xc; Ys VI 0x4ee2a0) */
void yogg_play(yo_stream *s, uint8_t loop)
{
    if (!s->buf) return;
    IDirectSoundBuffer_Play(s->buf, 0, 0, DSBPLAY_LOOPING);
    s->loop = loop;
    s->playing = 1;
}

/* YSF_0052a400 (thiscall, vt + 0x10; Ys VI 0x4ee2d0) */
void yogg_stop(yo_stream *s)
{
    if (!s->buf) return;
    IDirectSoundBuffer_Stop(s->buf);
    s->playing = 0;
}

/* YSF_0052a420 (thiscall, vt + 0x14; Ys VI 0x4ee2f0) */
void yogg_resume(yo_stream *s)
{
    if (!s->buf) return;
    IDirectSoundBuffer_Play(s->buf, 0, 0, s->loop != 0);
    s->playing = 1;
}

/* YSF_0052a2b0 (thiscall, vt + 0x1c) */
void yogg_volume(yo_stream *s)
{
    if (s->buf) ychan_apply(&s->chan);
}

static int32_t to_loop(yo_stream *s) { return (*lib()->seek)(vfile(s), s->loop_start / (int64_t)(uint64_t)s->align); }
static void hush(yo_stream *s)
{
    IDirectSoundBuffer_SetVolume(s->buf, -10000);
    yogg_stop(s);                                                                /* vt + 0x10: the one class there is */
}

/* YSF_0052a450 (thiscall, vt + 0x18; the sound thread; Ys VI 0x4ee320): the volume's fade; when the play cursor has moved into the other
 * half, the half it left refilled (written at `half` << 14, the half of the last refill): past the loop's end the decoder goes back to its
 * start; nothing decoded: silence and the stop. Without a loop the rest of the last half is zeros. A failed Lock: silenced, stopped,
 * `busy` left set */
void yogg_refill(yo_stream *s)
{
    if (!s->buf || !s->playing) return;
    s->busy = 1;
    ychan_fade(&s->chan);
    DWORD play;
    IDirectSoundBuffer_GetCurrentPosition(s->buf, &play, NULL);                  /* 0x52a48e */
    const uint32_t half = play >= HALF;
    if (half != s->half) {
        if (s->pos >= s->loop_end) {
            to_loop(s);                                                          /* 0x52a4da / 0x52a4e9 */
            s->pos = s->loop_end;
        }
        void *lp;
        DWORD ln = HALF;
        HRESULT hr = IDirectSoundBuffer_Lock(s->buf, s->half << 14, HALF, &lp, &ln, NULL, NULL, 0);
        if (hr == BUFFERLOST) {
            IDirectSoundBuffer_Restore(s->buf);
            hr = IDirectSoundBuffer_Lock(s->buf, s->half << 14, HALF, &lp, &ln, NULL, NULL, 0);
        }
        if (hr < 0) {
            hush(s);
            return;
        }
        uint8_t *p = lp;
        uint32_t n = ln;
        if ((int64_t)(int32_t)((uint32_t)s->pos + n) >= s->loop_end) n = (uint32_t)s->loop_end - (uint32_t)s->pos;
        int32_t got = 0, bs = 0;
        if (yogg_decode(s, p, &got, &bs, (int32_t)n) <= 0) {                     /* 0x52a5b8 */
            memset(p, 0, HALF);
            hush(s);
        } else {
            s->pos += (uint32_t)got;
            if (s->pos < s->loop_end && n == HALF) {
            } else if (s->pos < s->loop_end && !s->loop) memset(p + n, 0, HALF - n);
            else if (to_loop(s) != 0) hush(s);                                   /* 0x52a660 / 0x52a66f */
            else if (n == HALF) s->pos = s->loop_start;
            else {
                got = 0;
                bs = 0;
                yogg_decode(s, p + n, &got, &bs, (int32_t)(HALF - n));           /* 0x52a6bf */
                s->pos = (int64_t)(uint32_t)got + s->loop_start;
            }
        }
        IDirectSoundBuffer_Unlock(s->buf, p, HALF, NULL, 0);
        s->half = half;
    }
    s->busy = 0;
}

/* ================= EAX, WAVE files ================= */

/* YSF_0052a9a0: the one EAX listener's constructor */
gm_eaxl *eaxl_new(void)
{
    gm_eaxl *x = g_yogg.eaxl;
    x->vt = g_yogg.vt_iface;
    x->iface = NULL;
    x->unk_08 = 0;
    x->vt = g_yogg.vt_listener;
    memset(x->unk_0c, 0, sizeof x->unk_0c);
    x->unk_44 = x->unk_48 = 0;
    x->unk_4c = x->unk_50 = 0;
    x->iface = NULL;
    return x;
}

/* YSF_0052ab40 (ECX the buffer, EAX its 3D buffer; Ys VI 0x4eef40): the source's IKsPropertySet: of the 3D buffer (EAX 2.0: its answer),
 * without one or with EAX 1.0 of the buffer (refused: E_FAIL); no EAX, no buffer: E_FAIL */
int32_t eax_query(IDirectSoundBuffer *b, IDirectSound3DBuffer *b3d, yo_eaxsrc *x)
{
    YSF_TABLE(0x553db8, const GUID, propset, [1]) = { { 0x31efac30, 0x515c, 0x11d0, { 0xa9, 0xaa, 0x00, 0xaa, 0x00, 0x61, 0xbe, 0x93 } } };
    if (!*g_geax.level) return E_FAIL_;
    if (b3d && *g_geax.level != 0x100) return IDirectSound3DBuffer_QueryInterface(b3d, propset, &x->props);
    if (!b) return E_FAIL_;
    return IDirectSoundBuffer_QueryInterface(b, propset, &x->props) ? E_FAIL_ : 0;
}

/* YSF_0052ac80 (ESI w; Ys VI 0x4ef110): a WAVE file of the archive read whole (new[]), the buffer's description cleared but for its format
 * and size, the data's place. Not there: 0x80ff0009; not a WAVE file: E_FAIL (the bytes kept) */
int32_t wave_load(yo_wave *w, const char *name)
{
    nnk_file f = { nnk_find(*g_nnk, name), 0 };                                  /* 0x52acc4 */
    if (!f.e) return (int32_t)0x80ff0009;
    const uint32_t n = f.e->size;
    w->buf = g_sys.new_arr(n);
    nnk_read(&f, w->buf, n, NULL);                                               /* 0x52ad09 */
    memset(&w->d, 0, sizeof w->d);
    if (!gs_riff_find(w->buf, (const uint8_t **)(void *)&w->d.lpwfxFormat, &w->data, (uint32_t *)&w->d.dwBufferBytes)) return E_FAIL_;
    return 0;
}

/* YSF_0052ad80 (ESI b, EDI n; Ys VI 0x4ef250): the data copied into the buffer (n bytes locked from its start; lost: restored, once more) */
HRESULT wave_upload(IDirectSoundBuffer *b, uint32_t n, const yo_wave *w)
{
    if (!b || !w->data) return E_FAIL_;
    void *p1, *p2;
    DWORD n1, n2;
    HRESULT hr = IDirectSoundBuffer_Lock(b, 0, n, &p1, &n1, &p2, &n2, 0);
    if (hr == BUFFERLOST) {
        IDirectSoundBuffer_Restore(b);
        hr = IDirectSoundBuffer_Lock(b, 0, n, &p1, &n1, &p2, &n2, 0);
    }
    if (hr < 0) return hr;
    memcpy(p1, w->data, n1);
    if (n2) memcpy(p2, w->data + n1, n2);
    return IDirectSoundBuffer_Unlock(b, p1, n1, p2, n2);
}
