/* ysf/ogg.h — Felghana's Ogg streams (lowlv/audio/audioss_ogg.cpp): SoundStream and SoundStream_OggVorbis (wider than Ys VI's: the volume
 * channel first, half / fp last), the vorbis back-ends, WAVE files, the EAX queries that differ. The rest of EAX: geax.c. */
#pragma once
#include "win32.h"
#include <dsound.h>
#include "gminit.h"
#include "rflush.h"

typedef struct yo_chan {                  /* 0x1c: a buffer's volume and its fade */
    IDirectSoundBuffer *buf;              /* +0x00 (AddRef'd) */
    int32_t cur, from, to;                /* +0x04 0..0x400 */
    int32_t dur;                          /* +0x10 ms (0: no fade) */
    uint32_t t0;                          /* +0x14 the fade's start */
    uint8_t se, pad_19[3];                 /* +0x18 the effects' master volume set after the music's */
} yo_chan;

typedef struct yo_stream {                /* 0x6f8: SoundStream_OggVorbis */
    const void *const *vt;                /* +0x000 .rdata 0x562910 (SoundStream 0x5628e8) */
    uint32_t unk_004;
    yo_chan chan;                         /* +0x008 the music's volume */
    IDirectSound8 *ds;                    /* +0x024 the device (AddRef'd) */
    IDirectSoundBuffer *buf;              /* +0x028 0x8000 bytes, refilled a half at a time */
    uint8_t playing, loop;                /* +0x02c +0x02d */
    volatile uint8_t busy;                /* +0x02e the refill runs */
    uint8_t pad_02f;
    uint32_t align;                       /* +0x030 bytes per sample frame */
    uint32_t pad_034;
    uint64_t total;                       /* +0x038 bytes (the low dword's frames) */
    int64_t loop_start, loop_end;         /* +0x040 +0x048 bytes */
    int64_t pos;                          /* +0x050 the decoder's byte position */
    double rate_k;                        /* +0x058 1 / (align × 44.1) */
    uint8_t ovf_wu[0x3c0];                /* +0x060 wuvorbis's OggVorbis_File */
    uint8_t ovf[0x2d0];                   /* +0x420 vorbisfile's */
    void *fp;                             /* +0x6f0 the FILE */
    uint32_t half;                        /* +0x6f4 the half the play cursor was in at the last refill */
} yo_stream;

typedef struct yo_wave {                  /* 0x2c: a RIFF file with the buffer's description */
    DSBUFFERDESC d;                       /* +0x00 (dwBufferBytes: the data's size; lpwfxFormat: the "fmt " chunk) */
    uint8_t *buf;                         /* +0x24 the file's bytes (new[]) */
    const uint8_t *data;                  /* +0x28 the "data" chunk */
} yo_wave;

typedef struct yo_eaxsrc { const void *vt; void *props; } yo_eaxsrc;   /* EAXSource : EAXInterface */

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(yo_chan) == 0x1c && sizeof(yo_wave) == 0x2c && sizeof(DSBUFFERDESC) == 0x24, "yo_chan");
_Static_assert(sizeof(yo_stream) == 0x6f8 && __builtin_offsetof(yo_stream, ds) == 0x24 && __builtin_offsetof(yo_stream, align) == 0x30 &&
               __builtin_offsetof(yo_stream, pos) == 0x50 && __builtin_offsetof(yo_stream, ovf_wu) == 0x60 &&
               __builtin_offsetof(yo_stream, fp) == 0x6f0, "yo_stream");
#endif

typedef struct yo_cbs {                   /* ov_callbacks, by value */
    uint32_t (*read)(void *buf, uint32_t size, uint32_t n, void *f);
    int32_t (*seek)(void *f, int64_t off, int32_t whence);
    int32_t (*close)(void *f);
    int32_t (*tell)(void *f);
} yo_cbs;
typedef struct yo_vinfo { int32_t version, channels, rate; } yo_vinfo;                       /* vorbis_info */
typedef struct yo_vcomment { char **text; int32_t *len; int32_t n; char *vendor; } yo_vcomment;
typedef int32_t yo_open_fn(void *src, void *vf, const char *initial, int32_t n, yo_cbs cb);
typedef yo_vinfo *yo_info_fn(void *vf, int32_t link);
typedef yo_vcomment *yo_comment_fn(void *vf, int32_t link);
typedef int64_t yo_total_fn(void *vf, int32_t link);
typedef int32_t yo_seek_fn(void *vf, int64_t frame);
typedef int32_t yo_read_fn(void *vf, void *p, int32_t n, int32_t be, int32_t word, int32_t sgned, int32_t *bs);
typedef int32_t yo_clear_fn(void *vf);
typedef void yo_set_fn(int32_t v);
typedef struct yo_lib {                   /* one back-end's entries, where retail keeps each */
    yo_open_fn **open;                    /* 0x5bdc84 / 0x5c20b8 */
    yo_info_fn **info;                    /* 0x5bdc78 / 0x5c2118 */
    yo_comment_fn **comment;              /* 0x5bdc74 / 0x5c211c */
    yo_total_fn **total;                  /* 0x5bdc80 / 0x5c20dc */
    yo_seek_fn **seek;                    /* 0x5bdc7c / 0x5c20e8 */
    yo_read_fn **read;                    /* 0x5bdc70 / 0x5c2124 */
    yo_clear_fn **clear;                  /* 0x5bdc88 / 0x5c20b4 */
} yo_lib;

typedef struct yogg_refs {
    const void *const *vt_stream, *const *vt_ogg;     /* .rdata 0x5628e8, 0x562910 */
    const char *ext;                      /* .rdata 0x55d660 ".ogg" */
    uint8_t *use_wu;                      /* 0x5c20ad */
    HMODULE *module;                      /* 0x5bdc8c vorbisfile.dll */
    yo_lib vf, wu;
    FARPROC *wu_cpu;                       /* 0x5c2130 */
    yo_set_fn **wu_set_cpu;               /* 0x5c212c */
    yo_cbs cbs;                           /* .text 0x529d60 0x529d70 0x529d90 0x529da0 */
    const void *vt_iface, *vt_listener;   /* .rdata 0x561490 EAXInterface, 0x56149c EAXListener */
    gm_eaxl *eaxl;                        /* 0x601f88 */
} yogg_refs;
extern yogg_refs g_yogg;

typedef struct yogg_calls {
    void *(*fopen)(const char *name, const char *mode);                                      /* 0x529f6f → 0x52fdc0 */
    int32_t (*fseek)(void *f, int32_t off, int32_t whence);                                  /* 0x529d7f → 0x5333ef */
    char *(*strupr)(char *s);                                                                /* 0x529edb → 0x532e92 */
    char *(*strstr)(const char *s, const char *t);                                           /* 0x533680 */
    int64_t (*atoi64)(const char *s);                                                        /* 0x52f0de */
    void (*op_delete)(void *p);                                                              /* 0x52f0b2 */
    DWORD (WINAPI *cwd_get)(DWORD n, LPSTR p);                                               /* 0x529bab */
    BOOL (WINAPI *cwd_set)(LPCSTR p);                                                        /* 0x529c26 .. */
    HMODULE (WINAPI *load)(LPCSTR name);                                                     /* 0x529c5c */
    FARPROC (WINAPI *proc)(HMODULE m, LPCSTR name);                                          /* 0x529cbb .. */
} yogg_calls;
extern yogg_calls g_yogg_calls;

void vorbis_load(uint8_t use_wu);                                      /* YSF_00529b80 */
yo_stream *ystream_init(yo_stream *s);                                 /* YSF_00529a30 */
void ystream_free(yo_stream *s);                                       /* YSF_00529ad0 */
yo_stream *ystream_del(yo_stream *s, uint32_t flags);                  /* YSF_00529b50 */
yo_stream *yogg_init(yo_stream *s);                                    /* YSF_00529db0 */
void yogg_free(yo_stream *s);                                          /* YSF_00529e40 */
yo_stream *yogg_del(yo_stream *s, uint32_t flags);                     /* YSF_00529e20 */
int32_t yogg_cb_seek(void *f, int64_t off, int32_t whence);            /* YSF_00529d70 */
void yogg_tag(const char *text, yo_stream *s);                         /* YSF_00529ea0 */
uint8_t yogg_open(yo_stream *s, const char *path, uint32_t flags);     /* YSF_00529f40 */
void yogg_close(yo_stream *s);                                         /* YSF_0052a2d0 */
int32_t yogg_decode(yo_stream *s, uint8_t *p, int32_t *got, int32_t *bs, int32_t n);   /* YSF_0052a360 */
void yogg_play(yo_stream *s, uint8_t loop);                            /* YSF_0052a3d0 */
void yogg_stop(yo_stream *s);                                          /* YSF_0052a400 */
void yogg_resume(yo_stream *s);                                        /* YSF_0052a420 */
void yogg_refill(yo_stream *s);                                        /* YSF_0052a450 */
void yogg_volume(yo_stream *s);                                        /* YSF_0052a2b0 */
const char *yogg_ext(yo_stream *s);                                    /* YSF_00529b70 */
gm_eaxl *eaxl_new(void);                                               /* YSF_0052a9a0 */
int32_t eax_query(IDirectSoundBuffer *b, IDirectSound3DBuffer *b3d, yo_eaxsrc *x);     /* YSF_0052ab40 */
int32_t wave_load(yo_wave *w, const char *name);                       /* YSF_0052ac80 */
HRESULT wave_upload(IDirectSoundBuffer *b, uint32_t n, const yo_wave *w);              /* YSF_0052ad80 */


