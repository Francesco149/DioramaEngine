/* gengine.h — the engine config and start-up: 0x406960 (ys6_win.ini [audio] / [renderer] / [kernel] / [input] / [debug]
 * into the start-up block, the renderer's layer caps), the subsystem start-up 0x4cff00 (window origin, priority /
 * affinity, the VFS mounts, D3D, DInput, the key config, DSound 0x4d6570, the audio manager 0x4d5b90, the resource
 * cache, the pacer, the renderer), the collision tables 0x4cd460, and the small 0x4c3680 / 0x4d0470 / 0x4d0a30 /
 * 0x4d5d00.
 * Retail globals behind g_gengine (and the existing g_gboot / g_gcast / g_gcast_sweep blocks); every OS / COM / CRT /
 * unported call through g_gengine_calls, one field per retail call site (rhost: retail call gates; the ini getters one
 * per callee, sites listed). Depths: the call instruction's ESP below the function's entry ESP (spdelta.py). */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <mmreg.h>
#include <dsound.h>
#include "gboot.h"
#include "gminit.h"
#include "nnk.h"
#include "rdevice.h"

typedef struct ge_audio {                 /* 0x128: 0x4cff00's a1[7] (0x406960's stack block; 0x4d6570 / 0x4d5b90 read it) */
    HWND hwnd;                            /* +0x00 g_hwnd 0x56eea4 */
    int32_t bgm_vol;                      /* +0x04 BgmVolume (1024) */
    int32_t effect_vol;                   /* +0x08 EffectVolume (1024) */
    int32_t device;                       /* +0x0C Device (0): the DirectSoundEnumerate index 0x4d5d00 stops at */
    uint32_t channels;                    /* +0x10 2 (0x4d6570 reads the word) */
    uint32_t rate;                        /* +0x14 44100 (0x4d6570 reads the word) */
    uint32_t bits;                        /* +0x18 16 (0x4d6570 reads the word) */
    uint32_t banks;                       /* +0x1C 0x130: the effect banks 0x4d4b20 makes (0x4d5b90 copies the block to 0x5dd5b0: 0x5dd5cc) */
    uint8_t reverb;                       /* +0x20 Reverb (0; ForceSoftwareSoundBuffer clears it) — 0x4d6570: the EAX listener */
    uint8_t silent;                       /* +0x21 PlayBgm and PlayEffect both 0 — 0x4cff00 drops DSound and AudioMgr */
    uint8_t wu_vorbis;                    /* +0x22 UseWuVorbis (1) */
    uint8_t soft_buffers;                 /* +0x23 ForceSoftwareSoundBuffer (0) */
    char music_dir[260];                  /* +0x24 GetCurrentDirectoryA + '\\' + "release\\music\\" */
} ge_audio;

typedef struct ge_incfg {                 /* 0x406960's input block: memset 0xA4 (gb_incfg is 0xA0) */
    gb_incfg c;
    uint32_t tail;                        /* +0xA0 (zeroed, never written) */
} ge_incfg;

typedef struct ge_startup {               /* 0x48: 0x4cff00's a1 (0x406960's stack block v30) */
    uint32_t flags;                       /* +0x00 0xE018B1: 1 D3D, 0x10 DInput, 0x20 DSound, 0x80 the key config, 0x800 AudioMgr,
                                           * 0x1000 ResrcMgr, 0x200000 the pacer, 0x800000 the renderer (0x400000 untested by
                                           * 0x4cff00) */
    HWND hwnd;                            /* +0x04 */
    uint32_t windowed;                    /* +0x08 (movzx 0x56ed8e) */
    int32_t pos_x, pos_y;                 /* +0x0C [kernel] WindowPosX / WindowPosY (0) */
    rcfg *rcfg;                           /* +0x14 */
    gb_incfg *incfg;                      /* +0x18 */
    ge_audio *audio;                      /* +0x1C */
    const uint32_t *rc_caps;              /* +0x20 .rdata 0x52c56c [2] (0x400, 0x100) */
    const uint32_t *layers;               /* +0x24 [28] the renderer's 14 × {by_depth, cap} */
    const char *base;                     /* +0x28 .rdata 0x52c560 "release\\" (NULL: no mounts) */
    uint32_t map;                         /* +0x2C AccessArchiveViaMemoryMappedFile (1) */
    uint32_t clamp_min, clamp_max;        /* +0x30 ClampInternalFrameRateMin / Max (5 / 10000; max 60..10000, min ≤ max) */
    uint32_t priority;                    /* +0x38 ProcessPriorityClass (0) */
    uint32_t proc_aff;                    /* +0x3C ProcessAffinityMask (0) */
    uint32_t thread_main;                 /* +0x40 ThreadAffinityMask_Main (0) */
    uint32_t thread_bgm;                  /* +0x44 ThreadAffinityMask_BGM (0) → 0x4d5b90 */
} ge_startup;

typedef struct ge_key { int32_t code; const char *name; } ge_key;          /* .rdata 0x5385a0 [131] DIK / mouse / pad codes */
typedef struct ge_assign { const char *name; int32_t idx; } ge_assign;     /* .rdata 0x5389b8 [34] "KEY_ACTION", 0 … */
typedef struct ge_binddef { int32_t code; const char *desc; } ge_binddef; /* .data 0x569b98 [34] default code, "Attack/OK" … */
typedef struct ge_dsenum { int32_t n; const ge_audio *cfg; } ge_dsenum;   /* 0x4d6570's DirectSoundEnumerate context */

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ge_audio) == 0x128 && __builtin_offsetof(ge_audio, reverb) == 0x20 &&
               __builtin_offsetof(ge_audio, music_dir) == 0x24, "ge_audio");
_Static_assert(sizeof(ge_incfg) == 0xa4 && sizeof(gb_incfg) == 0xa0, "ge_incfg");
_Static_assert(sizeof(ge_startup) == 0x48 && __builtin_offsetof(ge_startup, rcfg) == 0x14 &&
               __builtin_offsetof(ge_startup, base) == 0x28 && __builtin_offsetof(ge_startup, thread_bgm) == 0x44, "ge_startup");
_Static_assert(sizeof(ge_key) == 8 && sizeof(ge_assign) == 8 && sizeof(ge_binddef) == 8 && sizeof(ge_dsenum) == 8, "ge tables");
#endif

typedef struct gengine_refs {             /* retail addresses in the comments */
    HWND *hwnd;                           /* 0x56eea4 the window (app.h g_hwnd) */
    uint8_t *windowed;                    /* 0x56ed8e [renderer] Windowed (app.h g_windowed) */
    const ge_key *keys;                   /* .rdata 0x5385a0 [131] */
    const ge_assign *assign;              /* .rdata 0x5389b8 [34] */
    const ge_binddef *bind_def;           /* .data 0x569b98 [34] */
    const uint32_t *rc_caps;              /* .rdata 0x52c56c [2] */
    const char *base;                     /* .rdata 0x52c560 "release\\" */
    nnk_vfs *vfs;                         /* 0x5dac28 */
    int32_t *client;                      /* 0x569db8 [2] the client area's width / height (rinput.h client) ← cfg bb size */
    /* DirectSound (0x4d6570 / 0x4d5d00) */
    IDirectSound8 **ds;                   /* 0x5dd710 (gsound.h ds) */
    uint8_t *hw_static_only;              /* 0x5dd709 (gsound.h hw_static_only) */
    IDirectSound3DListener **listener;    /* 0x5dd70c (gsound.h g_gs_listener listener) */
    DS3DLISTENER *lis_params;             /* 0x569dd0 (gsound.h g_gs_listener params) */
    gm_eaxl *eaxl;                        /* 0x5dd718 the EAX listener (gminit.h; +4 iface = 0x5dd71c) */
    const GUID *iid_listener;             /* .rdata 0x5483b8 IID_IDirectSound3DListener */
    BOOL (CALLBACK *ds_enum_cb)(LPGUID g, LPCSTR desc, LPCSTR mod, LPVOID ref);   /* .text 0x4d5d00 (port: ds_enum_dev) */
} gengine_refs;
extern gengine_refs g_gengine;

typedef struct gengine_calls {            /* one per retail call site (rhost: retail call gates) */
    /* 0x406960 */
    DWORD (WINAPI *cwd)(DWORD n, LPSTR buf);   /* 0x4069e5 → [0x52b29c] GetCurrentDirectoryA (0x104, audio +0x24; depth 0x3bc) */
    /* 0x406960's ini getters (thiscall ECX the ini; retail CIniFile under rhost, the port's ini in its own build), one
     * field per callee. Sites (depth):
     *   select 0x406a9d (0x3b8), 0x406b71 (0x3bc), 0x406da9 (0x3c0), 0x406ecd (0x3c4), 0x4070ea (0x3d0), 0x40711c (0x3cc);
     *   get_int 0x406ab1 0x406ac5 0x406ad9 (0x3c0); 0x406b85 0x406b99 0x406bad 0x406bc1 0x406bfd 0x406c11 0x406c25
     *     0x406c39 0x406c4d (0x3c4); 0x406dba 0x406dcb 0x406e16 0x406e27 0x406e38 0x406e49 0x406e62 0x406e73 (0x3c8);
     *     0x406f0e (0x3cc); 0x40707d 0x4070da (0x3d4);
     *   get_byte 0x406aed 0x406b08 0x406b19 0x406b41 0x406b55 (0x3c0); 0x406bd5 0x406be9 0x406c61 0x406c75 0x406c89
     *     0x406c9d 0x406cb1 0x406cc5 0x406cd9 0x406d01 0x406d29 0x406d3d 0x406d51 0x406d65 0x406d79 0x406d8d (0x3c4);
     *     0x406ee1 0x406ef5 (0x3cc); 0x4070fb (0x3d8); 0x40712d (0x3d4);
     *   get_guid 0x406ced (0x3c4); get_float 0x406d15 (0x3c4), 0x40709e 0x4070b2 0x4070c6 (0x3d4);
     *   get_str 0x406fc2 (0x3dc) */
    void (*ini_select)(void *ini, const char *section);                     /* → 0x4cc2f0 (retn 4) */
    int32_t (*ini_get_int)(void *ini, const char *key, int32_t *out);      /* → 0x4c8f10 (retn 8) */
    int32_t (*ini_get_byte)(void *ini, const char *key, uint8_t *out);     /* → 0x4c91d0 (retn 8) */
    int32_t (*ini_get_float)(void *ini, const char *key, float *out);      /* → 0x4c8f80 (retn 8) */
    int32_t (*ini_get_guid)(void *ini, const char *key, uint8_t *out);     /* → 0x4c9060 (retn 8) */
    int32_t (*ini_get_str)(void *ini, const char *key, char *out, int32_t n, int32_t escapes);   /* → 0x4c8ca0 (retn 0x10) */
    /* 0x4cff00 */
    HMODULE (WINAPI *module)(LPCSTR name);   /* 0x4cff08 → [0x52b274] GetModuleHandleA (NULL; depth 0x18) */
    HANDLE (WINAPI *prio_proc)(void);     /* 0x4cff8b → [0x52b230] GetCurrentProcess (via edi; depth 0x1c, the class pushed) */
    BOOL (WINAPI *prio_set)(HANDLE p, DWORD cls);   /* 0x4cff8e → [0x52b0f0] SetPriorityClass (depth 0x1c) */
    HANDLE (WINAPI *aff_proc)(void);      /* 0x4cff9e → GetCurrentProcess (via edi; depth 0x20) */
    BOOL (WINAPI *aff_get)(HANDLE p, PDWORD_PTR pm, PDWORD_PTR sm);   /* 0x4cffa1 → [0x52b0ec] GetProcessAffinityMask (depth
                                           * 0x1c) */
    HANDLE (WINAPI *aff_proc2)(void);     /* 0x4cffbe → GetCurrentProcess (via edi; depth 0x1c) */
    BOOL (WINAPI *aff_set)(HANDLE p, DWORD_PTR m);   /* 0x4cffc1 → [0x52b0e8] SetProcessAffinityMask (depth 0x1c) */
    HANDLE (WINAPI *thr_cur)(void);       /* 0x4cffda → [0x52b0e4] GetCurrentThread (depth 0x1c) */
    DWORD_PTR (WINAPI *thr_aff)(HANDLE t, DWORD_PTR m);   /* 0x4cffe1 → [0x52b0e0] SetThreadAffinityMask (depth 0x1c) */
    /* the VFS mounts (thiscall ECX 0x5dac28, their 4th argument 0 unread by the callees: retn 0xc) — the port's nnk.c in its own
     * build; under rhost retail's (the archives' handles and views are retail's hermetic files) */
    int32_t (*mount_base)(nnk_vfs *v, const char *base, uint32_t map);   /* 0x4cfffe → 0x4d3450 (depth 0x24) */
    int32_t (*mount_1201)(nnk_vfs *v, const char *name, uint32_t map);   /* 0x4d002f → 0x4d3850 (depth 0x24) */
    int32_t (*mount_a00)(nnk_vfs *v, const char *name, uint32_t map);    /* 0x4d0061 → 0x4d3850 (depth 0x24) */
    int32_t (*mount_us)(nnk_vfs *v, const char *name, uint32_t map);     /* 0x4d0092 → 0x4d3850 (depth 0x24) */
    int32_t (*audio_mgr)(ge_audio *cfg, DWORD_PTR bgm_aff);   /* 0x4d01c6 → 0x4d5b90 InitSoundSystem (cdecl; depth 0x20) */
    /* 0x4d6570 */
    HRESULT (WINAPI *ds_enum)(LPDSENUMCALLBACKA cb, LPVOID ctx);   /* 0x4d65a6 → 0x52227c → DirectSoundEnumerateA (0x4d5d00,
                                           * the context; depth 0xc4) */
    HRESULT (*ds_coop)(IDirectSound8 *ds, HWND w, DWORD lvl);   /* 0x4d65cd → IDirectSound8::SetCooperativeLevel +0x18
                                           * (cfg hwnd, 2 DSSCL_PRIORITY; depth 0xc8) */
    HRESULT (*ds_buffer)(IDirectSound8 *ds, LPCDSBUFFERDESC d, LPDIRECTSOUNDBUFFER *out, IUnknown *outer);   /* 0x4d6649 →
                                           * CreateSoundBuffer +0xc (0x24 / 0x11 the primary, 3D; depth 0xcc) */
    HRESULT (*prim_format)(IDirectSoundBuffer *b, const WAVEFORMATEX *wf);   /* 0x4d66b6 → IDirectSoundBuffer::SetFormat
                                           * +0x38 (depth 0xc4) */
    HRESULT (*ds_caps)(IDirectSound8 *ds, DSCAPS *caps);   /* 0x4d66da → GetCaps +0x10 (0x60; result unread; depth 0xc4) */
    HRESULT (*prim_qi)(IDirectSoundBuffer *b, REFIID iid, void **out);   /* 0x4d6708 → QueryInterface +0 (0x5483b8, 0x5dd70c;
                                           * depth 0xc8) */
    HRESULT (*lis_params)(IDirectSound3DListener *l, LPCDS3DLISTENER p, DWORD apply);   /* 0x4d6722 → SetAllParameters
                                           * +0x28 (0x569dd0, 1 DS3D_DEFERRED; depth 0xc8) */
    HRESULT (*lis_commit)(IDirectSound3DListener *l);   /* 0x4d6735 → CommitDeferredSettings +0x44 (result unread; depth
                                           * 0xc0) */
    void (*eax_init)(gm_eaxl *x, IDirectSound8 *ds, uint32_t rate, uint32_t bits);   /* 0x4d6753 → 0x4eee40 (thiscall ECX
                                           * 0x5dd718, retn 0xc; EAX unread; depth 0xc8) */
    void (*eax_env)(gm_eaxl *x, const float *env);   /* 0x4d6774 → 0x4eee90 (thiscall ECX 0x5dd718, retn 4: {0, 1.0f};
                                           * depth 0xc0) */
    HRESULT (*prim_play)(IDirectSoundBuffer *b, DWORD r, DWORD prio, DWORD fl);   /* 0x4d6787 → Play +0x30 (0, 0, 1
                                           * DSBPLAY_LOOPING; result unread; depth 0xcc) */
    ULONG (*prim_release)(IDirectSoundBuffer *b);   /* 0x4d6799 → Release +8 (depth 0xc0) */
    /* 0x4d5d00 (DirectSoundEnumerate's callback, stdcall retn 0x10) */
    HRESULT (WINAPI *ds_create)(LPCGUID g, LPDIRECTSOUND8 *out, LPUNKNOWN outer);   /* 0x4d5d18 → 0x522276 →
                                           * DirectSoundCreate8 (NULL, 0x5dd710, NULL; depth 0x10) */
    /* 0x406960 → the ported start-up (a field so rhost can give it its frame: GC_GE_SUB at this call's depth) */
    int32_t (*subsys)(const ge_startup *a, char *err);   /* 0x4072d6 → 0x4cff00 (cdecl; depth 0x3d4): subsys_startup */
} gengine_calls;
extern gengine_calls g_gengine_calls;

int32_t engine_config(void *ini, char *err);           /* FUN_00406960 (cdecl): EAX 0x4cff00's */
int32_t subsys_startup(const ge_startup *a, char *err); /* FUN_004cff00 (cdecl): 0 or the failed subsystem's, err set */
void cast_tables_init(void);              /* FUN_004cd460: the collision lists' blocks (gcast.h; EAX the last block, unread) */
HRESULT ds_init(const ge_audio *cfg);     /* FUN_004d6570 (cdecl) */
BOOL CALLBACK ds_enum_dev(LPGUID g, LPCSTR desc, LPCSTR mod, LPVOID ref);   /* FUN_004d5d00 */
int32_t pad_want_set(int32_t n);          /* FUN_004d0470 (cdecl): *g_gboot.pad_want = n; EAX n */
int32_t key_count(void);                  /* FUN_004d0a30: 0x83, the key-name table's rows */
char *str_strip_ws(char *s);              /* FUN_004c3680 (cdecl): spaces / tabs removed in place (SJIS pairs kept); EAX the
                                           * read pointer at the end */
void gengine_port_defaults(void);         /* the port's own build: the refs shared with other modules, the VFS constructed */
