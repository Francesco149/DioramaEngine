/* ysf/audio.h — Felghana's sound (lowlv/audio): DirectSound's start, the three streams (two for the music, the third for the voices), the slot
 * queue and the sound thread, volumes, the EAX source. The banks and their voices: gsound.c, gaudio.c. */
#pragma once
#include "gaudio.h"
#include "ysf/ogg.h"

typedef struct ya_cfg {                   /* 0x130: the sound's configuration (retail's copy: 0x5b8890) */
    HWND hwnd;                            /* +0x00 */
    int32_t vol_bgm, vol_bank, vol_voice; /* +0x04 0..0x400 the music's, the effects', the voices' */
    int32_t device;                       /* +0x10 the index in DirectSoundEnumerate's order */
    uint16_t channels, pad_16;            /* +0x14 the primary buffer's format */
    uint16_t rate, pad_1a;                /* +0x18 */
    uint16_t bits, pad_1e;                /* +0x1c */
    uint32_t nbanks;                      /* +0x20 */
    uint8_t eax, off, use_wu, soft_only;  /* +0x24 */
    uint8_t unk_28[4];
    char bgm_dir[0x104];                  /* +0x2c */
} ya_cfg;

typedef struct ya_enum { int32_t n; const ya_cfg *cfg; } ya_enum;   /* the enumeration's context */

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ya_cfg) == 0x130 && __builtin_offsetof(ya_cfg, nbanks) == 0x20 && __builtin_offsetof(ya_cfg, bgm_dir) == 0x2c, "ya_cfg");
#endif

typedef struct yaudio_refs {
    int32_t *vol_bgm, *vol_se;            /* 0x57c7cc, 0x57c7d0 the master volumes 0..0x400 (the second: the voices') */
    int32_t *vol_bank;                    /* 0x57c784 the effects' */
    void *ci_pow, *ci_log10;              /* .text 0x545730 __CIpow, 0x545090 __CIlog10 (x87 stack in, st0 out) */
    yo_stream **streams;                  /* 0x5b8870 [3] */
    uint32_t *now;                        /* 0x5b887c the thread's clock */
    int32_t *cur;                         /* 0x5b8880 the music's stream (0 / 1) */
    const float *env_on;                  /* 0x5b8884 the EAX environment set again on resume */
    ya_cfg *cfg;                          /* 0x5b8890 */
    IDirectSound8 **ds;                   /* 0x5b89c4 */
    IDirectSound3DListener **listener;    /* 0x5b89c0 */
    uint8_t *hw_static_only;              /* 0x5b67c6 */
    gm_thread *thread;                    /* 0x601f58 */
    const uint32_t *exit_code;            /* 0x601f64 */
    int32_t *priority;                    /* 0x601f68 */
    const GUID *iid_listener;             /* .rdata 0x553d98 */
} yaudio_refs;
extern yaudio_refs g_yaudio;

typedef struct yaudio_calls {
    void *(*op_new)(uint32_t n);                                                   /* 0x514965 → 0x52fee5 */
    void (*endthread)(uint32_t code);                                              /* 0x514770 → __endthreadex */
    DWORD (WINAPI *suspend)(HANDLE h);                                             /* 0x51478a */
    DWORD (WINAPI *resume)(HANDLE h);                                              /* 0x5145a0 */
    BOOL (WINAPI *prio)(HANDLE h, int pr);                                         /* 0x514867 */
    DWORD_PTR (WINAPI *affinity)(HANDLE h, DWORD_PTR m);                           /* 0x514884 */
    BOOL (WINAPI *lib_free)(HMODULE m);                                            /* 0x514907 */
    HRESULT (WINAPI *ds_enum)(LPDSENUMCALLBACKA cb, LPVOID ctx);                   /* 0x5159ee → 0x544e68 DSOUND!2 */
    HRESULT (WINAPI *ds_create)(LPCGUID dev, LPDIRECTSOUND8 *ds, LPUNKNOWN outer); /* 0x515998 → 0x544e62 DSOUND!11 */
    LPDSENUMCALLBACKA enum_cb;                                                     /* .text 0x515980 */
} yaudio_calls;
extern yaudio_calls g_yaudio_calls;

int32_t vol_db(int32_t v, int32_t master);                             /* YSF_00514410 */
void ychan_set(yo_chan *c, int32_t v);                                  /* YSF_00515630 */
void ychan_fade(yo_chan *c);                                            /* YSF_005155d0 */
void ychan_apply(yo_chan *c);                                           /* YSF_00515680 */

/* start, end, pause, the thread */
BOOL CALLBACK yds_enum(LPGUID g, LPCSTR desc, LPCSTR mod, LPVOID ctx);  /* YSF_00515980 */
int32_t yds_init(const ya_cfg *cfg);                                    /* YSF_005159c0 */
int32_t yaudio_init(const ya_cfg *cfg, uint32_t affinity);              /* YSF_005147e0 */
int32_t ystreams_init(void);                                            /* YSF_00514930 */
void yaudio_quit(void);                                                 /* YSF_005148a0 */
void ysound_cleanup(void);                                              /* YSF_00514a40 */
void ysnd_pause(uint8_t on);                                            /* YSF_005144d0 */
uint32_t WINAPI ythread(void *arg);                                     /* YSF_005145c0 (never returns) */

/* the queue's commands and who queues them */
void ycmd_play(const gs_slot *c);                                       /* YSF_00514b00 (1) */
void ycmd_volume(const gs_slot *c);                                     /* YSF_00514bb0 (3) */
void ycmd_bank_volume(const gs_slot *c);                                /* YSF_00514c70 (7) */
void ycmd_voice_play(const gs_slot *c);                                 /* YSF_00514b60 (8) */
void ycmd_voice_stop(const gs_slot *c);                                 /* YSF_00514c10 (9) */
void ymusic_fade(int32_t ms);                                           /* YSF_00514cf0 */
void ymusic_play(const char *name, int32_t loop);                       /* YSF_00514d60 */
void yvoice_play(const char *name, int32_t vol);                        /* YSF_00515010 */
void ymusic_volume(int32_t v, int32_t ms);                              /* YSF_005152c0 */
void yvoice_stop(uint32_t ms);                                          /* YSF_00515320 */
void ybank_fade(int32_t id, int32_t ms);                                /* YSF_00515490 */
void ybank_volume(int32_t id, int32_t v, int32_t ms);                   /* YSF_00515570 */
void ybanks_fade(int32_t all);                                          /* YSF_005154f0 */
void yvol_music(int32_t v);                                             /* YSF_005156d0 */
void yvol_banks(int32_t v);                                             /* YSF_00515700 */
int32_t ybank_busy(const gs_bank *b, int32_t window);                   /* YSF_00516470 */

/* the banks' memory, the EAX objects */
void ybank_free(gs_bank *b);                                            /* YSF_005161b0 */
gs_voice *yvoice_ctor(gs_voice *v);                                     /* YSF_00516110 */
void yvoice_dtor(gs_voice *v);                                          /* YSF_00516160 */
gs_eax *yeaxsrc_init(gs_eax *x);                                        /* YSF_00515870 */
void yeaxsrc_free(gs_eax *x);                                           /* YSF_00515900 */
gs_eax *yeaxsrc_del(gs_eax *x, uint32_t flags);                         /* YSF_005158e0 */
gs_eax *yeaxi_del(gs_eax *x, uint32_t flags);                           /* YSF_00515790 */
void yeaxl_free(gm_eaxl *x);                                            /* YSF_005157d0 */
gm_eaxl *yeaxl_del(gm_eaxl *x, uint32_t flags);                         /* YSF_00515850 */
void ywave_free(yo_wave *w);                                            /* 0x515960 (inlined where it is not an unwind) */
