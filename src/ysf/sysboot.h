/* ysf/sysboot.h — the engine's start-up, teardown and small system pieces of Felghana (core/system.cpp) that differ from Ys VI's
 * (gengine.c, gquitdev.c, gboot.c), the cursor's placing, the rumble cue. What is the same: rinput.c, gboot.c, gquitdev.c, system.c. */
#pragma once
#include "win32.h"
#include "gboot.h"
#include "gdamage.h"
#include "gengine.h"
#include "gminit.h"
#include "ysf/audio.h"

typedef struct ysys_refs {
    gpad_fx *pad_fx;                      /* 0x601af0 [6] the rumble cues */
    int32_t *rumble;                      /* 0x5922f8 the cue played last (−1: none) */
    const uint8_t *pad_on, *ff_on;        /* 0x57c7dc, 0x57c7dd */
    const double *aspect_x;               /* 0x596150 the backbuffer's width against 4:3 */
    void **listener, **ds;                /* 0x5b89c0 IDirectSound3DListener, 0x5b89c4 IDirectSound8 */
    void **scratch[2];                    /* 0x5bdc58, 0x5bdc54 (freed in that order) */
    gm_eaxl *eaxl;                        /* 0x601f88 the EAX listener */
    int32_t *vs;                          /* 0x59539c the vertex shader set last (−1) */
    void **d3d_dev, **d3d;                /* 0x5960fc, 0x596100 */
    void *vfs;                            /* 0x601da8 */
} ysys_refs;
extern ysys_refs g_ysys;

typedef struct ysys_calls {
    BOOL (WINAPI *cur_set)(int x, int y);                                          /* 0x50e4ad SetCursorPos */
    HMODULE (WINAPI *module)(LPCSTR name);                                         /* 0x50f88d */
    HANDLE (WINAPI *proc)(void);                                                   /* 0x50f90e 0x50f921 0x50f940 GetCurrentProcess */
    BOOL (WINAPI *prio_set)(HANDLE p, DWORD cls);                                  /* 0x50f911 */
    BOOL (WINAPI *aff_get)(HANDLE p, PDWORD_PTR pm, PDWORD_PTR sm);                /* 0x50f924 */
    BOOL (WINAPI *aff_set)(HANDLE p, DWORD_PTR m);                                 /* 0x50f943 */
    HANDLE (WINAPI *thr_cur)(void);                                                /* 0x50f95c */
    DWORD_PTR (WINAPI *thr_aff)(HANDLE t, DWORD_PTR m);                            /* 0x50f963 */
    void *(*fopen)(const char *name, const char *mode);                            /* 0x50f99c → 0x52fdc0 */
    int (*fclose)(void *f);                                                        /* 0x50f9a9 → 0x52fe4e */
    HRESULT (WINAPI *di_create)(HINSTANCE h, DWORD v, REFIID iid, void **out, IUnknown *outer);   /* 0x50fa28 → 0x544e6e */
    int32_t (*ds_init)(const ya_cfg *cfg);                                                 /* 0x50fabf → 0x5159c0 */
    int32_t (*audio_init)(const ya_cfg *cfg, uint32_t bgm_aff);                            /* 0x50faf1 → 0x5147e0 */
    int32_t (*view_defaults)(void);                                                  /* 0x50fb9a → 0x509190 */
    void (*audio_quit)(void);                                                      /* 0x50fbe1 → 0x5148a0 */
    uint32_t (*eax_clean)(gm_eaxl *x);                                               /* 0x50fbeb → 0x52aa40 */
    BOOL (WINAPI *vfree)(LPVOID p, SIZE_T n, DWORD type);                          /* 0x50fcb2 */
    MMRESULT (WINAPI *time_end)(UINT period);                                      /* 0x50fcd6 */
    HANDLE (WINAPI *heap_new)(DWORD fl, SIZE_T n, SIZE_T max);                     /* 0x50fdac */
    LPVOID (WINAPI *heap_alloc)(HANDLE h, DWORD fl, SIZE_T n);                     /* 0x50fdbc */
    BOOL (WINAPI *heap_free)(HANDLE h, DWORD fl, LPVOID p);                        /* 0x50fdca */
    BOOL (WINAPI *heap_del)(HANDLE h);                                             /* 0x50fdd1 */
    void (WINAPI *throw_)(void *e, const void *info);                              /* 0x50fd72 → 0x5337db (no return) */
    const void *bad_alloc_info;                                                    /* .rdata 0x56f080 */
} ysys_calls;
extern ysys_calls g_ysys_calls;

void cursor_put(int32_t x, int32_t y, int32_t mode_x);               /* YSF_0050e3c0 */
void rumble_play(int32_t cue);                                         /* YSF_0050e4c0 */
int32_t dinput_devices(HWND hwnd, uint32_t devices);                   /* YSF_0050ecc0 */
int32_t subsys_start(const ge_startup *a, char *err);                  /* YSF_0050f880 */
void subsys_stop(void);                                                /* YSF_0050fbe0 */
int new_handler(size_t n);                                             /* YSF_0050fd40 */
void heap_touch(uint32_t pages);                                       /* YSF_0050fda0 */
