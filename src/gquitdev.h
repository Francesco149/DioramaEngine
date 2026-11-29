/* gquitdev.h — the platform teardown 0x4cfa60 (the shutdown 0x40a820 calls it: src/gquit.c) and the sound objects'
 * destructors reached on the exit path.
 *
 *   0x4cfa60: the sound 0x4d57b0 (under the sound lock both music streams closed (vt + 8 = 0x4ee180), the sound thread
 *     stopped 0x4edd70 (flag 1, ResumeThread, WaitForSingleObject 500, CloseHandle), the banks / streams freed 0x4d4c80, the
 *     vorbis back-ends dropped 0x4ee040 (its tail jmp)), the DirectSound objects 0x4d5d40 (the EAX listener's 0x4eefe0, the
 *     3D listener, the device), the scratch buffers 0x4eca30, two empty stubs 0x4c50f0 / 0x4d3b20, the vertex streams
 *     0x4d9060 (0x4f12b0 × 10, 14 delete[]s), the resource cache 0x4dc880 (0x4dc160 empties list 1 then 0; the vectors'
 *     destructor 0x4dbba0), DirectInput 0x4d0770, Direct3D 0x4d80b0 (the shaders 0x4ef650, the device, the D3D9 object);
 *     then the VirtualAlloc'd arena 0x5dab8c freed and timeEndPeriod at the last reference.
 *   the exit path's destructors: SoundStream 0x4ee640, SoundStream_OggVorbis 0x4ee720 / its deleting dtor 0x4eeaf0 (vt 0),
 *     EAXInterface's release 0x4d5c40 (vt + 4 of EAXInterface / EAXSource), EAXListener's 0x4d6480 (the atexit 0x52a870),
 *     the thread stop 0x4eddd0 (the atexit 0x52a830, INFINITE), the bank's 0x4d6dd0 (0x4d49e0 jmps there: the vector
 *     iterator's element destructor), the voice's EAX source 0x4d6900, the cache vector's 0x4dbba0, the VFS's release thunk
 *     0x4d3440 (the atexit 0x52a7a0 → nnk_release), the vertex stream's 0x4d8ee0 (a jmp to 0x4f12b0).
 *
 * Every OS call through gquitdev_calls (rhost: retail's IAT slots — rhost's thread / handle overrides); the calls whose
 * callee runs a retail call gate go through gquitdev_calls too (rhost gives each its entry ESP); virtual calls on the one
 * class retail puts there are the port functions (the streams: SoundStream_OggVorbis; the voices' EAX: EAXSource); COM
 * Release / Unacquire = vtable calls on the interfaces retail holds. Retail globals behind gquitdev_refs. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gaudio.h"
#include "gcache.h"
#include "gminit.h"
#include "gsound.h"
#include "nnk.h"

typedef struct gqd_tl {                   /* 0x14 at 0x5e6130 [10] (0x4f12b0's this) */
    void *p;                              /* +0x00 a new[] block */
    uint32_t unk_04[3];
    uint32_t n;                           /* +0x10 */
} gqd_tl;

typedef struct gqd_eaxi {                 /* EAXInterface's view (0x4d5c40): +4 a COM interface */
    const void *vt;
    void *iface;
} gqd_eaxi;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gqd_tl) == 0x14, "gqd_tl");
#endif

typedef struct gquitdev_refs {            /* retail addresses in the comments */
    void **arena;                         /* 0x5dab8c the VirtualAlloc'd arena (MEM_RELEASE'd) */
    uint32_t *arena_n;                    /* 0x5dab94 zeroed */
    int32_t *time_refs;                   /* 0x5e6b28 timeBeginPeriod's reference count */
    const UINT *time_period;              /* 0x5e6b20 TIMECAPS.wPeriodMin */
    CRITICAL_SECTION *lock;               /* 0x5dd6ec the sound lock */
    int32_t *locked;                      /* 0x5dd704 */
    ga_stream **streams;                  /* 0x5dd590 [2] */
    gm_thread *thread;                    /* 0x5dd6d8 the sound thread object */
    gs_bank **banks;                      /* 0x5dd5a8 the bank array (new[]: its count at −4) */
    HMODULE *vf_module;                   /* 0x5e6c48 vorbisfile.dll */
    uint8_t *use_wu;                      /* 0x5e6c4c the wuvorbis back-end */
    gm_eaxl *eaxl;                        /* 0x5dd718 the EAX listener */
    void **listener;                      /* 0x5dd70c IDirectSound3DListener */
    void **ds;                            /* 0x5dd710 IDirectSound8 */
    void **scratch[2];                    /* 0x5e6b34, 0x5e6b30 (freed in that order) */
    gqd_tl *tl;                           /* 0x5e6130 [10] */
    uint8_t *sbufs;                       /* 0x5e27b8 [14] × 0x10: +0 a new[] block */
    rc_list **rc_lists;                   /* 0x5e64c8 the resource cache's 2 vectors (new[]: the count at −4) */
    void **di_kbd;                        /* 0x5dae24 a DirectInput device (Unacquire, the pads, Release) */
    uint8_t *di_pads;                     /* 0x5dae98 [6] × 0x74: +0 a device (walked [5] .. [0]) */
    void **di_dev2;                       /* 0x5dae18 */
    void **di_dev1;                       /* 0x5dae14 */
    void **di;                            /* 0x5dae1c IDirectInput8 */
    int32_t *d3d_state;                   /* 0x5d95c0 = −1 */
    void **d3d_dev;                       /* 0x5da320 IDirect3DDevice9 */
    void **d3d;                           /* 0x5da324 IDirect3D9 */
    const void *vt_stream;                /* .rdata 0x539530 SoundStream */
    const void *vt_ogg;                   /* .rdata 0x539558 SoundStream_OggVorbis */
    const void *vt_listener;              /* .rdata 0x538c78 EAXListener */
    const void *vt_iface;                 /* .rdata 0x538c6c EAXInterface */
} gquitdev_refs;
extern gquitdev_refs g_gquitdev;

typedef struct gquitdev_calls {           /* one per retail call site */
    /* 0x4cfa60 (no frame) */
    void (*td_sound)(void);               /* 0x4cfa60 → 0x4d57b0 */
    uint32_t (*td_ds)(void);              /* 0x4cfa65 → 0x4d5d40 */
    void (*td_rc)(void);                  /* 0x4cfa79 → 0x4dc880 */
    BOOL (WINAPI *td_vfree)(LPVOID p, SIZE_T n, DWORD type);   /* 0x4cfaa8 → [0x52b0b4] VirtualFree (p, 0, MEM_RELEASE) */
    MMRESULT (WINAPI *td_time_end)(UINT period);               /* 0x4cfad0 → [0x52b3b4] timeEndPeriod */
    /* 0x4d57b0 (push esi) */
    void (WINAPI *ss_enter)(CRITICAL_SECTION *cs);   /* 0x4d57b6 → [0x52b0f8] */
    void (WINAPI *ss_leave)(CRITICAL_SECTION *cs);   /* 0x4d57ed → [0x52b0fc] */
    void (*ss_cleanup)(void);             /* 0x4d580c → 0x4d4c80 (depth 4) */
    /* 0x4d4c80 (push esi) */
    void (*sc_banks_free)(gs_bank *first, int32_t n);   /* 0x4d4c99 → 0x4fb2c2 (the eh vector destructor iterator:
                                           * (first, 0x74, n, 0x4d49e0); depth 4) */
    /* 0x4edd70 (push esi; push edi) */
    DWORD (WINAPI *th_resume)(HANDLE h);  /* 0x4edd8b → [0x52b118] ResumeThread */
    DWORD (WINAPI *th_wait)(HANDLE h, DWORD ms);   /* 0x4edd9a → [0x52b11c] WaitForSingleObject */
    BOOL (WINAPI *th_close)(HANDLE h);    /* 0x4edda5 → [0x52b240] CloseHandle */
    /* 0x4ee040 */
    BOOL (WINAPI *vu_free)(HMODULE m);    /* 0x4ee04a → [0x52b124] FreeLibrary */
    /* 0x4d5d40 (no frame) */
    uint32_t (*dr_eax_clean)(gm_eaxl *x); /* 0x4d5d45 → 0x4eefe0 (thiscall) */
    /* 0x4d6480 (SEH frame: depth 0x18) */
    uint32_t (*ld_eax_clean)(gm_eaxl *x); /* 0x4d64b6 → 0x4eefe0 */
    /* 0x4eefe0 (sub 8; esi edi: depth 0x10) */
    void (*ec_env)(gm_eaxl *x, const float *env);   /* 0x4eeffd → 0x4eee90 (thiscall, retn 4: {0.0f, 1.0f}) */
    /* 0x4dc880 (push esi) */
    void (*rc_empty)(int32_t list);       /* 0x4dc891 → 0x4dc160 (cdecl; depth 8) */
    void (*rc_lists_free)(rc_list *first, int32_t n);   /* 0x4dc8b6 → 0x4fb2c2 ((first, 0x18, n, 0x4dbba0); depth 4) */
    /* 0x4dc160 (sub 8; ebx esi edi ebp: depth 0x18) */
    void (*re_model_free)(rc_rec *r);     /* 0x4dc1d9 → 0x4e7fc0 (thiscall: a model record) */
    /* 0x4d6dd0 (ebx edi ebp esi: depth 0x10) */
    void (*bk_voices_free)(gs_voice *first, int32_t n);   /* 0x4d6e4b → 0x4fb2c2 ((first, 0xa0, n, 0x4d6900)) */
    /* operator delete 0x4f5f4d (cdecl): 0x4eeb00, 0x4dbbab, 0x4dbbcb (delete[] 0x4f5e66: g_sys.delete_arr) */
    void (*op_delete)(void *p);
} gquitdev_calls;
extern gquitdev_calls g_gquitdev_calls;

void gq_platform_teardown(void);          /* FUN_004cfa60: the platform teardown (the shutdown 0x40a820 calls it; src/gquit.c) */
void gqd_stub_4c50f0(void);               /* FUN_004c50f0: ret */
void gqd_stub_4d3b20(void);               /* FUN_004d3b20: ret */
void gqd_sound_stop(void);                /* FUN_004d57b0 */
void gqd_sound_cleanup(void);             /* FUN_004d4c80 */
DWORD gqd_thread_stop(gm_thread *t, DWORD ms);   /* FUN_004edd70 (thiscall, retn 4): −1 without a thread, else the wait's */
DWORD gqd_thread_stop_inf(gm_thread *t);  /* FUN_004eddd0 (thiscall): 0x4edd70 (INFINITE) */
void gqd_vorbis_unload(void);             /* FUN_004ee040 (0x4d57b0's tail jmp) */
uint32_t gqd_ds_release(void);            /* FUN_004d5d40: EAX the device's Release (0 without) */
uint32_t gqd_eaxl_clean(gm_eaxl *x);      /* FUN_004eefe0 (thiscall; EAXListener vt + 4): EAX +4's Release (0 without) */
uint32_t gqd_eaxl_dtor(gm_eaxl *x);       /* FUN_004d6480 (thiscall) */
uint32_t gqd_eax_release(gqd_eaxi *x);    /* FUN_004d5c40 (thiscall; EAXInterface / EAXSource vt + 4) */
void gqd_bufs_free(void);                 /* FUN_004eca30 */
void gqd_tl_free(gqd_tl *t);              /* FUN_004f12b0 (thiscall) */
void gqd_tl_free_thunk(gqd_tl *t);        /* FUN_004d8ee0 (thiscall: a jmp to 0x4f12b0) */
void gqd_streams_free(void);              /* FUN_004d9060 */
void gqd_rc_cleanup(void);                /* FUN_004dc880 */
void gqd_rc_empty(int32_t list);          /* FUN_004dc160 (cdecl) */
void gqd_rc_list_dtor(rc_list *l);        /* FUN_004dbba0 (thiscall) */
uint32_t gqd_input_release(void);         /* FUN_004d0770: EAX the IDirectInput8's Release (0 without) */
uint32_t gqd_d3d_release(void);           /* FUN_004d80b0: EAX the IDirect3D9's Release (0 without) */
uint32_t gqd_stream_dtor(ga_stream *s);   /* FUN_004ee640 (thiscall: SoundStream's) */
uint32_t gqd_ogg_dtor(ga_stream *s);      /* FUN_004ee720 (thiscall: SoundStream_OggVorbis's) */
ga_stream *gqd_ogg_vdtor(ga_stream *s, uint32_t flags);   /* FUN_004eeaf0 (thiscall, retn 4; vt 0): bit 0 deleted */
void gqd_bank_dtor(gs_bank *b);           /* FUN_004d6dd0 (thiscall) */
void gqd_bank_dtor_thunk(gs_bank *b);     /* FUN_004d49e0 (thiscall: a jmp to 0x4d6dd0) */
void gqd_voice_dtor(gs_voice *v);         /* FUN_004d6900 (thiscall) */
void gqd_vfs_release(nnk_vfs *v);         /* FUN_004d3440 (thiscall: a jmp to 0x4d30f0) */
