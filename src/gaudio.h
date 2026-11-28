/* gaudio.h — the sound layer the corpus runs: the music (two SoundStream_OggVorbis streams at 0x5dd590, the current one
 * 0x5dd59c), the sound effect banks' channels (gsound.h gs_bank / gs_voice, the array 0x5dd5a8 of 0x5dd5cc), the sound
 * thread's body 0x4d59b0 and the slot commands it runs (gsound.h gs_slot: 1 music play, 2 music stop, 3 music volume,
 * 4 / 5 effect play / at a point, 6 / 7 effect fade).
 *
 *   music: play 0x4d50a0 (from bgm_play 0x43df10), all banks faded 0x4d54f0, volumes 0x4d56f0 / 0x4d5720, the millibel
 *     scale 0x4d4a40, the streams' / banks' creation 0x4d4b20 (init, InitSoundSystem 0x4d5b90's);
 *   channels: SoundChannel (stream +0x40) SetVolume 0x4d5820 / UpdateFade 0x4d5870, slot commands 0x4d5910 (1) / 0x4d5960
 *     (3), the listener commit 0x4d5db0, the bank's ctor 0x4d5dd0, voice pick 0x4d5de0, play 0x4d6090, fade 0x4d61b0,
 *     volume 0x4d6230, tick 0x4d6290;
 *   SoundStream_OggVorbis (vtable .rdata 0x539558; base SoundStream 0x539530): tag parse 0x4ee0c0, volume 0x4ee170,
 *     close 0x4ee180, decode 0x4ee210, play 0x4ee2a0, stop 0x4ee2d0, refill 0x4ee320, ctors 0x4ee5e0 / 0x4ee6e0,
 *     extension 0x4ee710, open 0x4ee780; the vorbisfile callbacks 0x4ee070 / 0x4ee080 / 0x4ee0a0 / 0x4ee0b0.
 *
 * Two vorbis back-ends: 0x5e6c4c (ini UseWuVorbis, set by 0x4f2440 / 0x4ede50) picks wuvorbis.dll's wu_ov_* (pointers
 * 0x5e6c54…0x5e6cc4) or vorbisfile.dll's ov_* (0x5e6c2c…0x5e6c44); both GetProcAddress'd, both cdecl. DirectSound =
 * vtable calls on the interfaces retail holds (rhost: its silent DSound8). Every vorbis / CRT file / Win32 call (critical
 * section, SleepEx) and every call into retail C++ objects' virtuals (the streams' vtable slots, the File class, the
 * thread object) is one pointer per retail call site in gaudio_calls (depth = ESP below the function's entry ESP at the
 * call, its arguments pushed); timeGetTime through g_sys (sysapi.h). Retail globals behind gaudio_refs (and gsound.h
 * g_gsound / g_gs_listener). */
#pragma once
#include <stdint.h>
#include "gsave.h"
#include "gsound.h"

#define GA_HALF 0x4000u                   /* a stream buffer's half (the buffer: two, 0x8000) */

typedef struct ga_chan {                  /* 0x18 at stream +0x40: the music volume (retail "SoundChannel") */
    IDirectSoundBuffer *buf;              /* +0x00 the stream's buffer (AddRef'd by the open) */
    int32_t cur;                          /* +0x04 0..0x400 (the last SetVolume's) */
    int32_t from, to;                     /* +0x08 / +0x0C the fade's ends */
    int32_t dur;                          /* +0x10 ms (0: no fade) */
    uint32_t t0;                          /* +0x14 the fade's start (timeGetTime) */
} ga_chan;

typedef struct ga_stream {                /* 0x6F0: SoundStream_OggVorbis (operator new'd by 0x4d4b20) */
    const void *vt;                       /* +0x000 .rdata 0x539558 */
    uint32_t unk_004;
    IDirectSound8 *ds;                    /* +0x008 the device (AddRef'd by 0x4d4b20) */
    IDirectSoundBuffer *buf;              /* +0x00C 0x8000 bytes (16-bit PCM), refilled a half at a time */
    uint8_t playing;                      /* +0x010 */
    uint8_t loop;                         /* +0x011 */
    volatile uint8_t busy;                /* +0x012 the refill runs (0x4d50a0 waits for 0) */
    uint8_t unk_013;
    uint32_t align;                       /* +0x014 bytes per sample frame (2 × channels) */
    uint64_t total;                       /* +0x018 the bytes (align × the low dword of pcm_total; high 0) */
    int64_t loop_start;                   /* +0x020 bytes (the tag LOOPSTART=, in frames until the open scales it) */
    int64_t loop_end;                     /* +0x028 bytes (LOOPLENGTH= + LOOPSTART=; none: 0x1FFFFFFFFFFFF + start) */
    int64_t pos;                          /* +0x030 the decoder's byte position */
    double rate_k;                        /* +0x038 1 / (align × 44.1) */
    ga_chan chan;                         /* +0x040 */
    uint8_t ovf_wu[0x3c0];                /* +0x058 wuvorbis's OggVorbis_File */
    uint8_t ovf[0x2d0];                   /* +0x418 vorbisfile's OggVorbis_File */
    void *fp;                             /* +0x6E8 the FILE (fopen "rb"; the decoder's datasource) */
    uint32_t half;                        /* +0x6EC the half the play cursor was in at the last refill */
} ga_stream;

typedef struct ga_vinfo {                 /* vorbis_info (the fields read) */
    int32_t version;
    int32_t channels;                     /* +0x04 (read as a word) */
    int32_t rate;                         /* +0x08 */
} ga_vinfo;

typedef struct ga_vcomment {              /* vorbis_comment */
    char **user_comments;                 /* +0x00 */
    int32_t *comment_lengths;
    int32_t comments;                     /* +0x08 */
    char *vendor;
} ga_vcomment;

typedef struct ga_ov_callbacks {          /* ov_callbacks (16 bytes, passed by value) */
    uint32_t (*read)(void *buf, uint32_t size, uint32_t n, void *f);
    int32_t (*seek)(void *f, int64_t off, int32_t whence);
    int32_t (*close)(void *f);
    int32_t (*tell)(void *f);
} ga_ov_callbacks;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ga_chan) == 0x18, "ga_chan");
_Static_assert(sizeof(ga_stream) == 0x6f0 && __builtin_offsetof(ga_stream, align) == 0x14 &&
               __builtin_offsetof(ga_stream, loop_start) == 0x20 && __builtin_offsetof(ga_stream, pos) == 0x30 &&
               __builtin_offsetof(ga_stream, rate_k) == 0x38 && __builtin_offsetof(ga_stream, chan) == 0x40 &&
               __builtin_offsetof(ga_stream, ovf_wu) == 0x58 && __builtin_offsetof(ga_stream, ovf) == 0x418 &&
               __builtin_offsetof(ga_stream, fp) == 0x6e8 && __builtin_offsetof(ga_stream, half) == 0x6ec, "ga_stream");
_Static_assert(sizeof(ga_ov_callbacks) == 0x10, "ga_ov_callbacks");
#endif

typedef struct gaudio_refs {              /* retail addresses in the comments (also g_gsound: banks 0x5dd5a8 (0x4d4b20 writes it), ds 0x5dd710,
                                           * lock 0x5dd6ec, locked 0x5dd704, slots 0x5db590, slots_free 0x569dc8, soft_only
                                           * 0x5dd5d3; g_gs_listener: listener 0x5dd70c, commit 0x5dd708) */
    ga_stream **streams;                  /* 0x5dd590 [2] the music streams */
    uint32_t *snd_now;                    /* 0x5dd598 the sound thread's clock (each pass's timeGetTime) */
    int32_t *music_cur;                   /* 0x5dd59c the current stream (each play flips it) */
    const uint32_t *nbanks;               /* 0x5dd5cc the bank array's count */
    int32_t *vol_music;                   /* 0x569dcc 0..1024 */
    int32_t *vol_se;                      /* 0x569e10 0..1024 */
    const char *bgm_dir;                  /* 0x5dd5d4 the music's directory prefix */
    const uint8_t *use_wu;                /* 0x5e6c4c the wuvorbis back-end */
    void *thread;                         /* 0x5dd6d8 the sound thread's ThreadObj (0x4edcc0's this) */
    const void *vt_ogg;                   /* .rdata 0x539558 SoundStream_OggVorbis's vtable (stored, not called here) */
    const void *vt_base;                  /* .rdata 0x539530 SoundStream's */
    const char *ext_ogg;                  /* .rdata 0x53957c ".ogg" (0x4ee710's EAX) */
    const char *mode_rb;                  /* .rdata 0x539590 "rb" */
    const void *file_vt;                  /* .rdata 0x52bdc0 File's vtable (0x4d50a0's stack File) */
    ga_ov_callbacks cbs;                  /* the callbacks retail passes by value: 0x4ee070 0x4ee080 0x4ee0a0 0x4ee0b0
                                           * (the port: its own ga_cb_*) */
} gaudio_refs;
extern gaudio_refs g_gaudio;

typedef int32_t ga_ov_open_fn(void *src, void *vf, const char *initial, int32_t ibytes, ga_ov_callbacks cb);
typedef ga_vinfo *ga_ov_info_fn(void *vf, int32_t link);
typedef ga_vcomment *ga_ov_comment_fn(void *vf, int32_t link);
typedef int64_t ga_ov_total_fn(void *vf, int32_t link);
typedef int32_t ga_ov_seek_fn(void *vf, int64_t pos);
typedef int32_t ga_ov_read_fn(void *vf, void *buf, int32_t len, int32_t bigendian, int32_t word, int32_t sgned,
                              int32_t *bitstream);
typedef int32_t ga_ov_clear_fn(void *vf);

typedef struct gaudio_calls {             /* one per retail call site (rhost: retail call gates / the imports) */
    /* 0x4d50a0 (cdecl; SEH, sub 120h, ebp esi edi, the cookie: body depth 0x13c) */
    void (WINAPI *play_enter)(CRITICAL_SECTION *cs);   /* 0x4d50ea → EnterCriticalSection import [0x52b0f8] ((0x5dd6ec);
                                           * depth 0x140) */
    void (*play_stop)(ga_stream *s);      /* 0x4d5158 → [vt + 0x10] 0x4ee2d0 (thiscall; under the lock; depth 0x13c) */
    void (WINAPI *play_leave)(CRITICAL_SECTION *cs);   /* 0x4d515f → LeaveCriticalSection import [0x52b0fc] (depth 0x140) */
    uint32_t (WINAPI *play_sleep)(uint32_t ms, int32_t alertable);   /* 0x4d5184 → SleepEx import [0x52b20c] ((1, 1) while
                                           * the stream's +0x12; depth 0x144) */
    void (*play_close)(ga_stream *s);     /* 0x4d5195 → [vt + 8] 0x4ee180 (thiscall; depth 0x13c) */
    const char *(*play_ext)(ga_stream *s);   /* 0x4d519e → [vt + 0x20] 0x4ee710 (thiscall; EAX ".ogg"; depth 0x13c) */
    int32_t (*play_fopen)(sv_file *f, const char *path, uint32_t attr);   /* 0x4d51ee → 0x4c18f0 (thiscall, retn 8: File::
                                           * OpenRead (path, FILE_FLAG_SEQUENTIAL_SCAN); depth 0x144) */
    uint32_t (*play_fsize)(sv_file *f);   /* 0x4d51fb → 0x4c1cc0 (thiscall: GetSize; depth 0x13c) */
    void *(*play_take)(uint32_t size);    /* 0x4d5210 → 0x4cf8f0 (system.c scratch_take, ported; cdecl; depth 0x140) */
    int32_t (*play_fread)(sv_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x4d5226 → 0x4c1aa0 (thiscall, retn 0Ch:
                                           * (buf, n, NULL), EAX unread; depth 0x148) */
    void *(*play_give)(void *p);          /* 0x4d522c → 0x4cf920 (system.c scratch_give, ported; depth 0x140) */
    void (*play_fdtor)(sv_file *f);       /* 0x4d5245 → 0x4c1da0 (thiscall: File's destructor; depth 0x13c) */
    uint8_t (*play_open)(ga_stream *s, const char *path, uint32_t flags);   /* 0x4d526d → [vt + 4] 0x4ee780 (thiscall,
                                           * retn 8; AL; depth 0x144) */
    void (WINAPI *play_enter2)(CRITICAL_SECTION *cs);  /* 0x4d5278 → [0x52b0f8] (depth 0x140) */
    void (WINAPI *play_leave2)(CRITICAL_SECTION *cs);  /* 0x4d52bf → [0x52b0fc] (the slot queued; depth 0x140) */
    void (WINAPI *play_leave3)(CRITICAL_SECTION *cs);  /* 0x4d52d2 → [0x52b0fc] (under 3 slots free; depth 0x140) */
    /* 0x4d54f0 (no frame) */
    void (WINAPI *fade_enter)(CRITICAL_SECTION *cs);   /* 0x4d54fe → [0x52b0f8] (depth 4) */
    void (WINAPI *fade_leave)(CRITICAL_SECTION *cs);   /* 0x4d5566 → [0x52b0fc] (depth 4) */
    /* 0x4d56f0 (push esi) */
    void (*vol_apply)(ga_stream *s);      /* 0x4d5710 → [vt + 0x1c] 0x4ee170 (thiscall, both streams; depth 4) */
    /* 0x4d4b20 (stdcall; SEH, push ecx, esi edi, the cookie: body depth 0x1c) */
    void *(*init_new)(uint32_t size);     /* 0x4d4b55 → 0x4f87fa operator new ((0x6f0); depth 0x20) — the bank array's
                                           * new[] (0x4d4bc9 → 0x4f5c68) is g_sys.new_arr */
    /* 0x4d5910 (cdecl; esi edi: body depth 8) */
    void (*pc_apply)(ga_stream *s);       /* 0x4d5945 → [vt + 0x1c] 0x4ee170 (depth 8) */
    void (*pc_play)(ga_stream *s, uint8_t loop);   /* 0x4d5958 → [vt + 0xc] 0x4ee2a0 (thiscall, retn 4: (slot +0x10 & 1);
                                           * depth 0xc) */
    /* 0x4d59b0 the sound thread (stdcall; ecx ebx ebp esi edi: body depth 0x14) */
    void (WINAPI *th_enter)(CRITICAL_SECTION *cs);     /* 0x4d59cb → [0x52b0f8] (depth 0x18) */
    void (*th_stop)(ga_stream *s);        /* 0x4d5a61 → [vt + 0x10] 0x4ee2d0 (command 2; depth 0x14) */
    void (WINAPI *th_leave)(CRITICAL_SECTION *cs);     /* 0x4d5ad4 → [0x52b0fc] (depth 0x18) */
    void (*th_update)(ga_stream *s);      /* 0x4d5b2b → [vt + 0x18] 0x4ee320 (thiscall, both streams; depth 0x14) */
    void (*th_check)(void *thread);       /* 0x4d5b3a → 0x4edcc0 (thiscall on 0x5dd6d8: flag 1 _endthreadex, flag 2
                                           * SuspendThread; depth 0x14) */
    uint32_t (WINAPI *th_sleep)(uint32_t ms, int32_t alertable);   /* 0x4d5b5a → SleepEx [0x52b20c] ((16 − elapsed, ≥ 0;
                                           * 1); depth 0x1c) */
    /* 0x4ee180 the stream's close (push esi) */
    ga_ov_clear_fn *cl_clear_wu;          /* 0x4ee1d2 → [0x5e6c54] wu_ov_clear ((+0x58); depth 0xc) */
    ga_ov_clear_fn *cl_clear;             /* 0x4ee1ee → [0x5e6c44] ov_clear ((+0x418); depth 0xc) */
    /* 0x4ee210 the decode (ebx ebp esi edi: body depth 0x10) */
    ga_ov_read_fn *rd_read_wu;            /* 0x4ee255 → [0x5e6cc4] wu_ov_read ((vf, buf, len, 0, 2, 1, bitstream); depth
                                           * 0x2c) */
    ga_ov_read_fn *rd_read;               /* 0x4ee271 → [0x5e6c2c] ov_read (depth 0x2c) */
    /* 0x4ee320 the refill (sub 10h, ebx esi, ebp edi: body depth 0x20) */
    ga_ov_seek_fn *up_seek_wu;            /* 0x4ee3a4 → [0x5e6c88] wu_ov_pcm_seek ((vf, loop start / align); past the loop's
                                           * end; depth 0x2c) */
    ga_ov_seek_fn *up_seek;               /* 0x4ee3b3 → [0x5e6c38] ov_pcm_seek (depth 0x2c) */
    void (*up_stop)(ga_stream *s);        /* 0x4ee43f → [vt + 0x10] 0x4ee2d0 (the Lock failed; depth 0x20) */
    void (*up_stop2)(ga_stream *s);       /* 0x4ee4b6 → [vt + 0x10] (the decode ended / the loop seek failed; depth 0x20) */
    ga_ov_seek_fn *up_seek2_wu;           /* 0x4ee52a → [0x5e6c88] (the loop's end reached; depth 0x2c) */
    ga_ov_seek_fn *up_seek2;              /* 0x4ee539 → [0x5e6c38] (depth 0x2c) */
    /* 0x4ee780 the open (sub 4Ch, the cookie, ebx ebp esi edi: body depth 0x5c) */
    void (*op_close)(ga_stream *s);       /* 0x4ee7a7 → [vt + 8] 0x4ee180 (depth 0x5c) */
    void *(*op_fopen)(const char *path, const char *mode);   /* 0x4ee7af → 0x4f8ff6 fopen ((path, "rb"); depth 0x64) */
    ga_ov_open_fn *op_open_wu;            /* 0x4ee7fb → [0x5e6c58] wu_ov_open_callbacks ((fp, +0x58, 0, 0, callbacks); EAX
                                           * unread; depth 0x7c) */
    ga_ov_open_fn *op_open;               /* 0x4ee812 → [0x5e6c40] ov_open_callbacks ((fp, +0x418, …); depth 0x7c) */
    ga_ov_info_fn *op_info_wu;            /* 0x4ee830 → [0x5e6cb8] wu_ov_info ((vf, −1); depth 0x64) */
    ga_ov_info_fn *op_info;               /* 0x4ee841 → [0x5e6c34] ov_info (depth 0x64) */
    void (*op_close2)(ga_stream *s);      /* 0x4ee92a → [vt + 8] (CreateSoundBuffer failed; depth 0x5c) */
    ga_ov_total_fn *op_total_wu;          /* 0x4ee9fc → [0x5e6c7c] wu_ov_pcm_total ((vf, −1); depth 0x64) */
    ga_ov_total_fn *op_total;             /* 0x4eea0b → [0x5e6c3c] ov_pcm_total (depth 0x64) */
    ga_ov_comment_fn *op_comment_wu;      /* 0x4eea42 → [0x5e6cbc] wu_ov_comment ((vf, 0); depth 0x64) */
    ga_ov_comment_fn *op_comment;         /* 0x4eea75 → [0x5e6c30] ov_comment (depth 0x64) */
    /* the vorbisfile callbacks (cdecl, called by the DLL) */
    uint32_t (*cb_fread)(void *buf, uint32_t size, uint32_t n, void *f);   /* 0x4ee070 → 0x4fd783 _fread (jmp; depth 0) */
    int32_t (*cb_fseek)(void *f, int32_t off, int32_t whence);   /* 0x4ee08f → 0x4fd82a _fseek ((f, the offset's low dword,
                                           * whence); depth 0xc) */
    int32_t (*cb_fclose)(void *f);        /* 0x4ee0a0 → 0x4f8eb6 _fclose (jmp; depth 0) */
    int32_t (*cb_ftell)(void *f);         /* 0x4ee0b0 → 0x4fda4c _ftell (jmp; depth 0) */
} gaudio_calls;
extern gaudio_calls g_gaudio_calls;

/* the music / volumes */
void ga_music_play(const char *name, int32_t unused, int32_t loop);   /* FUN_004d50a0 (cdecl) */
void ga_fade_all(int32_t ms, int32_t all);                           /* FUN_004d54f0 (cdecl) */
void ga_vol_music(int32_t v);                                        /* FUN_004d56f0 (cdecl; EAX unread) */
void ga_vol_se(int32_t v);                                           /* FUN_004d5720 (cdecl) */
int32_t ga_vol_mb(int32_t v);                                        /* FUN_004d4a40 (cdecl: 0..0x400 → −6000..0) */
int32_t ga_init_streams(void);                                       /* FUN_004d4b20 (stdcall; EAX 0) */
/* the channels / banks */
void ga_chan_set(ga_chan *c, int32_t v);                             /* FUN_004d5820 (thiscall, retn 4) */
void ga_chan_fade(ga_chan *c);                                       /* FUN_004d5870 (thiscall) */
void ga_cmd_play(const gs_slot *s);                                  /* FUN_004d5910 (cdecl; command 1) */
void ga_cmd_volume(const gs_slot *s);                                /* FUN_004d5960 (cdecl; command 3) */
void ga_commit(void);                                                /* FUN_004d5db0 */
void ga_bank_ctor(gs_bank *b);                                       /* FUN_004d5dd0 (thiscall) */
int32_t ga_voice_pick(const gs_bank *b, uint32_t now);               /* FUN_004d5de0 (thiscall, retn 4) */
void ga_bank_play(gs_bank *b, uint32_t now, int32_t loop, int32_t vol, const float *at);   /* FUN_004d6090 (thiscall,
                                                                      * retn 10h) */
void ga_bank_fade(gs_bank *b, uint32_t now, int32_t target, int32_t ms, int32_t stop);   /* FUN_004d61b0 (thiscall,
                                                                      * retn 10h) */
void ga_bank_volume(gs_bank *b);                                     /* FUN_004d6230 (thiscall) */
void ga_bank_tick(gs_bank *b);                                       /* FUN_004d6290 (thiscall) */
/* the sound thread: ga_thread never returns (retail's loop); ga_thread_pass is one pass, ending in its SleepEx */
typedef struct ga_thread_calls {          /* 0x4edcc0 the thread object's check (thiscall; no frame) */
    void (*exit)(uint32_t code);          /* 0x4edcd6 → 0x4fd28a _endthreadex (the CRT's; cdecl; depth 4) */
    DWORD (WINAPI *suspend)(HANDLE h);    /* 0x4edce8 → [0x52b114] SuspendThread (depth 4) */
} ga_thread_calls;
extern ga_thread_calls g_ga_thread_calls;
uint32_t ga_thread_check(void *thread);                              /* FUN_004edcc0 (thiscall: ThreadObj) */
void ga_thread_pass(void);                                           /* one pass of FUN_004d59b0 */
uint32_t WINAPI ga_thread(void *arg);                                /* FUN_004d59b0 (stdcall; never returns) */
/* SoundStream_OggVorbis */
void ga_ogg_tag(ga_stream *s, const char *tag);                      /* FUN_004ee0c0 (thiscall, retn 4) */
void ga_ogg_volume(ga_stream *s);                                    /* FUN_004ee170 (thiscall; vt + 0x1c) */
void ga_ogg_close(ga_stream *s);                                     /* FUN_004ee180 (thiscall; vt + 8) */
int32_t ga_ogg_decode(ga_stream *s, uint8_t *buf, uint32_t len, uint32_t *got, int32_t *bitstream);   /* FUN_004ee210
                                                                      * (thiscall, retn 10h) */
void ga_ogg_play(ga_stream *s, uint8_t loop);                        /* FUN_004ee2a0 (thiscall, retn 4; vt + 0xc) */
void ga_ogg_stop(ga_stream *s);                                      /* FUN_004ee2d0 (thiscall; vt + 0x10) */
void ga_ogg_refill(ga_stream *s);                                    /* FUN_004ee320 (thiscall; vt + 0x18) */
ga_stream *ga_stream_ctor(ga_stream *s);                             /* FUN_004ee5e0 (thiscall: SoundStream's) */
ga_stream *ga_ogg_ctor(ga_stream *s);                                /* FUN_004ee6e0 (thiscall) */
const char *ga_ogg_ext(ga_stream *s);                                /* FUN_004ee710 (vt + 0x20) */
uint8_t ga_ogg_open(ga_stream *s, const char *path, uint32_t flags); /* FUN_004ee780 (thiscall, retn 8; vt + 4) */
uint32_t ga_cb_read(void *buf, uint32_t size, uint32_t n, void *f);  /* FUN_004ee070 (cdecl) */
int32_t ga_cb_seek(void *f, int64_t off, int32_t whence);            /* FUN_004ee080 (cdecl) */
int32_t ga_cb_close(void *f);                                        /* FUN_004ee0a0 (cdecl) */
int32_t ga_cb_tell(void *f);                                         /* FUN_004ee0b0 (cdecl) */
