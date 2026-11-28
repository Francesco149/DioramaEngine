/* gaudmgr.h — the audio manager's start-up InitSoundSystem 0x4d5b90 (called once by the subsystem start-up 0x4cff00 at
 * 0x4d01c6, main thread): the [audio] block copied to 0x5dd5b0, the Ogg back-end picked and loaded (0x4ede50: wuvorbis.dll
 * by 0x4f2530 under UseWuVorbis, else vorbisfile.dll; 0x4f2440 drops wuvorbis), the streams / banks (0x4d4b20, gaudio.c),
 * the two volumes (0x4d56f0 / 0x4d5720, gaudio.c), the sound thread object 0x5dd6d8 given priority 15 (0x4edd10) and
 * started on 0x4d59b0 (0x4edc70: _beginthreadex), its affinity set.
 * Every function here runs on the MAIN thread; the sound thread (0x4d59b0) only reads the tables this fills.
 * Retail globals behind g_gaudmgr (own build: static storage); every OS / CRT / DLL call through g_gaudmgr_calls, one field
 * per retail call site (depth = ESP below the function's entry ESP at the call, its arguments pushed; 0x4ede50's are below
 * its ALIGNED base ((entry − 4) & ~7), see NOTES.md). Ported callees (gaudio.c, gscr_scene.c path_dir, rterror.c) are
 * called directly. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gaudio.h"
#include "gengine.h"
#include "gminit.h"

/* vorbisfile.dll's entry points (retail 0x5e6c2c..0x5e6c4b; 0x4ede50 fills them, fetch order clear, pcm_total, pcm_seek,
 * info, comment, open_callbacks, read) */
typedef struct gam_vf {
    union {
        FARPROC fn[7];
        struct {
            ga_ov_read_fn *read;          /* 0x5e6c2c ov_read */
            ga_ov_comment_fn *comment;    /* 0x5e6c30 ov_comment */
            ga_ov_info_fn *info;          /* 0x5e6c34 ov_info */
            ga_ov_seek_fn *pcm_seek;      /* 0x5e6c38 ov_pcm_seek */
            ga_ov_total_fn *pcm_total;    /* 0x5e6c3c ov_pcm_total */
            ga_ov_open_fn *open_callbacks;   /* 0x5e6c40 ov_open_callbacks */
            ga_ov_clear_fn *clear;        /* 0x5e6c44 ov_clear */
        };
    };
    HMODULE module;                       /* 0x5e6c48 hLibModule (0x4d57b0 FreeLibrary's it) */
} gam_vf;

/* wuvorbis.dll's (retail 0x5e6c54..0x5e6cdf; 0x4f2530 fills fn[] in index order, 0x4f2440 clears it) */
typedef struct gam_wu {
    union {
        FARPROC fn[33];
        struct {
            ga_ov_clear_fn *clear;        /* 0x5e6c54 wu_ov_clear */
            ga_ov_open_fn *open_callbacks;   /* 0x5e6c58 wu_ov_open_callbacks */
            FARPROC test_callbacks;       /* 0x5e6c5c */
            FARPROC test_open;            /* 0x5e6c60 */
            FARPROC bitrate;              /* 0x5e6c64 */
            FARPROC bitrate_instant;      /* 0x5e6c68 */
            FARPROC streams;              /* 0x5e6c6c */
            FARPROC seekable;             /* 0x5e6c70 */
            FARPROC serialnumber;         /* 0x5e6c74 */
            FARPROC raw_total;            /* 0x5e6c78 */
            ga_ov_total_fn *pcm_total;    /* 0x5e6c7c */
            FARPROC time_total;           /* 0x5e6c80 */
            FARPROC raw_seek;             /* 0x5e6c84 */
            ga_ov_seek_fn *pcm_seek;      /* 0x5e6c88 */
            FARPROC pcm_seek_page;        /* 0x5e6c8c */
            FARPROC time_seek;            /* 0x5e6c90 */
            FARPROC time_seek_page;       /* 0x5e6c94 */
            FARPROC raw_seek_lap;         /* 0x5e6c98 */
            FARPROC pcm_seek_lap;         /* 0x5e6c9c */
            FARPROC pcm_seek_page_lap;    /* 0x5e6ca0 */
            FARPROC time_seek_lap;        /* 0x5e6ca4 */
            FARPROC time_seek_page_lap;   /* 0x5e6ca8 */
            FARPROC raw_tell;             /* 0x5e6cac */
            FARPROC pcm_tell;             /* 0x5e6cb0 */
            FARPROC time_tell;            /* 0x5e6cb4 */
            ga_ov_info_fn *info;          /* 0x5e6cb8 */
            ga_ov_comment_fn *comment;    /* 0x5e6cbc */
            FARPROC read_float;           /* 0x5e6cc0 */
            ga_ov_read_fn *read;          /* 0x5e6cc4 */
            FARPROC crosslap;             /* 0x5e6cc8 */
            void (*set_cpu)(int32_t type);   /* 0x5e6ccc wu_SetCPUType (cdecl: 0x4edf28 add esp, 4) */
            int32_t (*detect_cpu)(void);  /* 0x5e6cd0 wu_DetectCPU */
            FARPROC scale_output;         /* 0x5e6cd4 wu_ScaleOutput */
        };
    };
    HMODULE module;                       /* 0x5e6cd8 hModule */
    uint32_t (*query_sizeof)(void);       /* 0x5e6cdc Query_sizeof_OggVorbis_File (> 0x3C0: unusable) */
} gam_wu;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gam_vf) == 0x20 && __builtin_offsetof(gam_vf, module) == 0x1c, "gam_vf");
_Static_assert(sizeof(gam_wu) == 0x8c && __builtin_offsetof(gam_wu, set_cpu) == 0x78 &&
               __builtin_offsetof(gam_wu, module) == 0x84, "gam_wu");
#endif

typedef struct gaudmgr_refs {             /* retail addresses in the comments */
    IDirectSound8 *const *ds;             /* 0x5dd710 the device (none: 0x4d5b90 returns 0 at once) */
    ge_audio *cfg;                        /* 0x5dd5b0 the [audio] block's copy (0x128) — retail's 0x5dd5cc (+0x1C, the bank
                                           * count gaudio_refs.nbanks), 0x5dd5d3 (+0x23, gsound_refs.soft_only) and 0x5dd5d4
                                           * (+0x24, gaudio_refs.bgm_dir) live inside it */
    gm_thread *thread;                    /* 0x5dd6d8 the sound thread object (+0 handle, +4 the thread id, +0x10 priority) */
    uint8_t *use_wu;                      /* 0x5e6c4c the wuvorbis back-end (gaudio_refs.use_wu) */
    gam_vf *vf;                           /* 0x5e6c2c */
    gam_wu *wu;                           /* 0x5e6c54 */
    uint32_t (WINAPI *start)(void *arg);  /* .text 0x4d59b0 the sound thread (gaudio.c ga_thread) */
    const char *programs;                 /* .rdata 0x539500 "release\\programs\\" (18 bytes copied) */
} gaudmgr_refs;
extern gaudmgr_refs g_gaudmgr;

#define GAM_VF_N 7
#define GAM_WU_N 33

typedef struct gaudmgr_calls {            /* one per retail call site (rhost: retail's IAT slots / gates) */
    /* 0x4d5b90 (cdecl; ebx esi edi: body depth 0xc) */
    DWORD_PTR (WINAPI *am_aff)(HANDLE t, DWORD_PTR m);   /* 0x4d5c10 → [0x52b0e0] SetThreadAffinityMask ([0x5dd6d8], a2;
                                           * started ≥ 0 and a2; EAX unread; depth 0x14) */
    /* 0x4edd10 ThreadObj::SetPriority (thiscall, retn 4; no frame) */
    BOOL (WINAPI *sp_prio)(HANDLE t, int p);   /* 0x4edd1f → [0x52b110] SetThreadPriority (with a handle; depth 8) */
    /* 0x4edc70 ThreadObj::Start (thiscall, retn 0Ch; push esi) */
    uintptr_t (*st_begin)(void *sec, uint32_t stack, uint32_t (WINAPI *fn)(void *), void *arg, uint32_t flags,
                          uint32_t *tid);   /* 0x4edc92 → 0x4fd38b _beginthreadex ((0, 0, fn, arg, a3 ? 4 : 0, this + 4);
                                           * cdecl; depth 0x1c) */
    BOOL (WINAPI *st_prio)(HANDLE t, int p);   /* 0x4edcb2 → [0x52b110] SetThreadPriority (this +0x10 ≠ 0; depth 0xc) */
    /* 0x4ede50 the back-end's load (cdecl; push ebp, and esp −8, sub 61Ch, the cookie, ebx esi edi: body 0x628 below the
     * aligned base) */
    DWORD (WINAPI *vi_cwd)(DWORD n, LPSTR buf);   /* 0x4ede7a → [0x52b29c] GetCurrentDirectoryA ((0x104, buf); 0x630) */
    BOOL (WINAPI *vi_cd)(LPCSTR p);       /* 0x4edf04 → [0x52b214] SetCurrentDirectoryA (…\release\programs\; via edi;
                                           * 0x62c) */
    int32_t (*vi_detect)(void);           /* 0x4edf1b → [0x5e6cd0] wu_DetectCPU (0x628) */
    void (*vi_setcpu)(int32_t type);      /* 0x4edf22 → [0x5e6ccc] wu_SetCPUType (cdecl; 0x62c) */
    HMODULE (WINAPI *vi_load)(LPCSTR n);  /* 0x4edf42 → [0x52b204] LoadLibraryA ("vorbisfile.dll" .rdata 0x5394f0; 0x62c) */
    BOOL (WINAPI *vi_cd_fail)(LPCSTR p);  /* 0x4edf59 → SetCurrentDirectoryA (the saved cwd; via edi; before the throw;
                                           * 0x62c) */
    FARPROC (WINAPI *vi_gpa[GAM_VF_N])(HMODULE m, LPCSTR name);   /* 0x4edfa0 0x4edfb2 0x4edfc5 0x4edfd8 0x4edfea 0x4edffd
                                           * 0x4ee010 → [0x52b208] GetProcAddress (via esi; 0x630 each) */
    BOOL (WINAPI *vi_cd_back)(LPCSTR p);  /* 0x4ee01f → SetCurrentDirectoryA (the saved cwd; via edi; EAX returned;
                                           * 0x62c) */
    /* 0x4f2530 wuvorbis's load (cdecl; push esi after the LoadLibraryA) */
    HMODULE (WINAPI *wl_load)(LPCSTR n);  /* 0x4f254a → [0x52b204] LoadLibraryA (a1, NULL: "wuvorbis.dll" .rdata 0x53abb8;
                                           * depth 4) */
    FARPROC (WINAPI *wl_gpa_size)(HMODULE m, LPCSTR name);   /* 0x4f256c → [0x52b208] GetProcAddress
                                           * ("Query_sizeof_OggVorbis_File"; via esi; depth 0xc) */
    uint32_t (*wl_size)(void);            /* 0x4f257b → call eax (Query_sizeof_OggVorbis_File; depth 4) */
    FARPROC (WINAPI *wl_gpa[GAM_WU_N])(HMODULE m, LPCSTR name);   /* 0x4f259b … 0x4f28dd → GetProcAddress (via esi; depth
                                           * 0xc each; sites in gaudmgr.c s_wu_sites) */
    /* 0x4f2440 wuvorbis's unload (push esi) */
    BOOL (WINAPI *wf_free)(HMODULE m);    /* 0x4f251d → [0x52b124] FreeLibrary (hModule ≠ 0; EAX unread; depth 8) */
} gaudmgr_calls;
extern gaudmgr_calls g_gaudmgr_calls;

int32_t gam_init(ge_audio *cfg, DWORD_PTR bgm_aff);   /* FUN_004d5b90 InitSoundSystem (cdecl): 0 (no device), 0x4d4b20's
                                                       * < 0, else 0x4edc70's */
uintptr_t gam_thread_prio(gm_thread *t, int32_t prio);   /* FUN_004edd10 (thiscall, retn 4): EAX prio, or
                                                          * SetThreadPriority's with a handle */
int32_t gam_thread_start(gm_thread *t, uint32_t (WINAPI *fn)(void *), void *arg, uint8_t suspended);   /* FUN_004edc70
                                                          * (thiscall, retn 0Ch): 0, or 0x80004005 E_FAIL */
BOOL gam_vorbis_load(uint8_t wu);         /* FUN_004ede50 (cdecl): EAX the last SetCurrentDirectoryA's (unread) */
int32_t gam_wu_load(const char *name);    /* FUN_004f2530 (cdecl): 0 loaded (or already), 1 no DLL, 2 an entry point
                                           * missing, 3 its OggVorbis_File > 0x3C0 */
int32_t gam_wu_unload(void);              /* FUN_004f2440: EAX 0 */
void gaudmgr_port_defaults(void);         /* the port's own build: the refs shared with gaudio / gsound / gengine aliased */
