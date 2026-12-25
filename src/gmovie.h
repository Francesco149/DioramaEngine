/* gmovie.h — the movie object (IDA "Object_425A10", 0x425940..0x426a9f; operator new(0x40) by the demo window 0x498da0): an
 * AMMultiMediaStream over release\<name> with the XviD decoder (release\xvid.ax, loaded by hand: DllGetClassObject), its
 * primary video stream drawn into a DirectDraw surface (IDirectDrawStreamSample), each frame pulled synchronously
 * (0x425ab0) and copied into a managed D3D texture (0x425e00: 32-bit, 16-bit, or 32 → R5G6B5); the software image views'
 * helpers it uses (Image32 / Image16 constructors / destructors 0x40c490 0x40c4f0 0x401340 0x4013f0 0x4014f0 0x4c2270, the
 * blits 0x4c2520 0x4c4660, the 565 conversion 0x4c47b0) and the device's CreateTexture wrapper 0x401230.
 * Also: the credits roll's channel update 0x40bfc0, the info bar's layout 0x416ab0, the cursor warp 0x4d3c40 / 0x434c00.
 * Retail globals behind g_gmovie (and g_rd / g_rinput / g_credits); every DirectShow / DirectDraw / OS call and the
 * unported callees through g_gmovie_calls, one field per retail call site (rhost: retail call gates; depth = the call
 * instruction's ESP below the function's entry ESP, spdelta.py; COM methods: stdcall, the interface first). D3D calls
 * (the texture's LockRect / UnlockRect / Release, the device's CreateTexture) are made directly. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <d3d9.h>
#include "image.h"
#include "rcursor.h"

typedef struct gmovie {                   /* 0x40 bytes (0x425940 clears 0x3C of them) */
    void *mms;                            /* +0x00 IAMMultiMediaStream (CoCreateInstance CLSID_AMMultiMediaStream) */
    void *video;                          /* +0x04 IMediaStream MSPID_PrimaryVideo */
    void *audio;                          /* +0x08 IMediaStream MSPID_PrimaryAudio (only with [audio] PlayBgm) */
    void *dds;                            /* +0x0C IDirectDrawMediaStream (the video stream's QI) */
    void *sample;                         /* +0x10 IDirectDrawStreamSample (CreateSample on +0x14) */
    void *surf;                           /* +0x14 IDirectDrawSurface (the stream's DirectDraw: CreateSurface) */
    int64_t tpf;                          /* +0x18 STREAM_TIME GetTimePerFrame (gwnddemo.h mv_18 / mv_1c) */
    int32_t w, h;                         /* +0x20 the frame (DDSURFACEDESC dwWidth / dwHeight) */
    int32_t pw, ph;                       /* +0x28 … rounded up to powers of two (0x425d50): the texture */
    IDirect3DTexture9 *tex;               /* +0x30 (D3DPOOL_MANAGED, 1 level) */
    uint32_t fmt;                         /* +0x34 the texture's D3DFORMAT: 22 X8R8G8B8 / 23 R5G6B5 (0x425940: 22) */
    int32_t bpp;                          /* +0x38 the surface's RGB bit count (24 → 32; 16 with an R5G6B5 backbuffer) */
    uint32_t pad_3c;
} gmovie;

typedef struct gcred_rec {                /* retail .data 0x5579a8 [94], 0x18 bytes: a credits line */
    int32_t x, y, w, h;                   /* +0x00 its channel's rectangle (y unread by 0x40bfc0: it scrolls) */
    int32_t tex;                          /* +0x10 its texture (0x40c0c0: 0x56eed4 [tex], 0..13) */
    int32_t t;                            /* +0x14 when it starts rising (ms of the pacer's stopwatch, 0x4dcfc0) */
} gcred_rec;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(__builtin_offsetof(gmovie, tpf) == 0x18 && __builtin_offsetof(gmovie, tex) == 0x30 && sizeof(gmovie) == 0x40,
               "gmovie");
_Static_assert(sizeof(gcred_rec) == 0x18, "gcred_rec");
#endif

typedef struct gmovie_refs {             /* retail addresses in the comments */
    const uint8_t *play_bgm;              /* 0x5676aa [audio] PlayBgm (gboot.h play_bgm): the movie gets its audio stream */
    const void *vt_handler;               /* .rdata 0x52bde8 ImageHandler's vtable */
    const void *vt_img32;                 /* .rdata 0x52bdf8 Image32's */
    const void *vt_img16;                 /* .rdata 0x52be08 Image16's */
    const GUID *clsid_mms;                /* .rdata 0x54a8dc CLSID_AMMultiMediaStream */
    const GUID *iid_mms;                  /* .rdata 0x54a95c IID_IAMMultiMediaStream */
    const GUID *clsid_graph;              /* .rdata 0x54b8bc CLSID_FilterGraph */
    const GUID *iid_graph;                /* .rdata 0x54a33c IID_IGraphBuilder */
    const GUID *clsid_xvid;               /* .rdata 0x52f77c {78766964-0000-0010-8000-00AA00389B71} ("divx" FOURCC GUID) */
    const GUID *pid_video;                /* .rdata 0x54bf2c MSPID_PrimaryVideo */
    const GUID *pid_audio;                /* .rdata 0x54bf1c MSPID_PrimaryAudio */
    const GUID *iid_dds;                  /* .rdata 0x54a88c IID_IDirectDrawMediaStream */
    const GUID *iid_filter;               /* .rdata 0x54a49c IID_IBaseFilter */
    const GUID *iid_cf;                   /* .rdata 0x52f79c IID_IClassFactory */
    const GUID *iid_unk;                  /* .rdata 0x53b3ec IID_IUnknown */
    const gcred_rec *cred;                /* .data 0x5579a8 [94] the credits lines (0x40bfc0 reads x, w, h, t) */
} gmovie_refs;
extern gmovie_refs g_gmovie;

typedef struct gmovie_calls {            /* one per retail call site (rhost: retail call gates) */
    /* 0x425980 the release (depth 0xc each) */
    ULONG (*rel_surf)(void *u);           /* 0x4259a5 → [+0x14] IDirectDrawSurface::Release */
    ULONG (*rel_sample)(void *u);         /* 0x4259b7 → [+0x10] IDirectDrawStreamSample::Release */
    ULONG (*rel_dds)(void *u);            /* 0x4259c9 → [+0x0C] IDirectDrawMediaStream::Release */
    ULONG (*rel_video)(void *u);          /* 0x4259db → [+0x04] IMediaStream::Release */
    ULONG (*rel_audio)(void *u);          /* 0x4259ed → [+0x08] IMediaStream::Release */
    ULONG (*rel_mms)(void *u);            /* 0x4259fe → [+0x00] IAMMultiMediaStream::Release */
    /* 0x425a10 */
    HRESULT (*play_state)(void *mms, int32_t st);   /* 0x425a1e → [vt+0x1C] SetState (STREAMSTATE_RUN 1; depth 0x8) */
    /* 0x425a60 */
    HRESULT (*done_state)(void *mms, int32_t *st);  /* 0x425a78 → [vt+0x18] GetState (depth 0xc) */
    /* 0x425ab0 */
    HRESULT (*step_state)(void *mms, int32_t *st);  /* 0x425ad3 → [vt+0x18] GetState (depth 0x10) */
    HRESULT (*step_update)(void *smp, uint32_t fl, HANDLE ev, void *apc, uintptr_t ctx);   /* 0x425aed → [vt+0x18]
                                           * IStreamSample::Update (0, 0, 0, 0: synchronous; depth 0x1c) */
    HRESULT (*step_wait)(void *smp, uint32_t fl, uint32_t ms);   /* 0x425b07 → [vt+0x1C] CompletionStatus (COMPSTAT_WAIT 2,
                                           * INFINITE; depth 0x14) */
    HRESULT (*step_eos)(void *st, uint32_t fl);     /* 0x425b1d → [vt+0x20] IMediaStream::SendEndOfStream (+0x08, 0; depth
                                           * 0x10) */
    HRESULT (*step_stop)(void *mms, int32_t st);    /* 0x425b2d → [vt+0x1C] SetState (STREAMSTATE_STOP 0; depth 0x10) */
    /* 0x425e00 the frame into the texture */
    HRESULT (*up_lock)(void *surf, RECT *r, uint32_t *desc, uint32_t fl, HANDLE ev);   /* 0x425e70 → [vt+0x64]
                                           * IDirectDrawSurface::Lock (NULL, desc, DDLOCK_WAIT | DDLOCK_READONLY 0x801, 0;
                                           * depth 0xd0) */
    HRESULT (*up_unlock)(void *surf, void *p);      /* 0x425fc1 → [vt+0x80] Unlock (NULL; depth 0xc4) */
    /* 0x426000 the surface, the sample and the texture */
    HRESULT (*tex_format)(void *dds, uint32_t *cur, void **pal, uint32_t *des, uint32_t *fl);   /* 0x42607b → [vt+0x24]
                                           * IDirectDrawMediaStream::GetFormat (depth 0x130) */
    HRESULT (*tex_set_format)(void *dds, const uint32_t *des, void *pal);   /* 0x4260a5 → [vt+0x28] SetFormat (depth 0x128;
                                           * HRESULT unread) */
    HRESULT (*tex_ddraw)(void *dds, void **dd);     /* 0x4260b5 → [vt+0x2C] GetDirectDraw (depth 0x124) */
    HRESULT (*tex_surface)(void *dd, uint32_t *desc, void **out, void *outer);   /* 0x4260ff → [vt+0x18]
                                           * IDirectDraw::CreateSurface (depth 0x12c) */
    ULONG (*tex_ddraw_release)(void *dd); /* 0x426117 → [vt+0x08] IDirectDraw::Release (depth 0x120) */
    HRESULT (*tex_sample)(void *dds, void *surf, const RECT *r, uint32_t fl, void **out);   /* 0x426135 → [vt+0x34]
                                           * CreateSample (surf, NULL, 0, +0x10; depth 0x130) */
    /* 0x426380 (_com_ptr_t<IClassFactory>'s QueryStdInterface; depths below its own entry) */
    HRESULT (*cf_qi)(void *u, const GUID *iid, void **out);   /* 0x4263dd → [vt+0] QueryInterface (depth 0x2c) */
    ULONG (*cf_old_release)(void *u);     /* 0x4263f9 → [vt+8] the slot's old pointer (depth 0x24) */
    ULONG (*cf_none_release)(void *u);    /* 0x426411 → [vt+8] the slot's old pointer, no source (depth 0x24) */
    ULONG (*cf_src_release)(void *u);     /* 0x42642e → [vt+8] the source (depth 0x24) */
    /* 0x426450 (_com_ptr_t<IBaseFilter>'s) */
    HRESULT (*flt_qi)(void *u, const GUID *iid, void **out);  /* 0x4264ad (depth 0x2c) */
    ULONG (*flt_old_release)(void *u);    /* 0x4264c9 (depth 0x24) */
    ULONG (*flt_none_release)(void *u);   /* 0x4264e1 (depth 0x24) */
    ULONG (*flt_src_release)(void *u);    /* 0x4264fe (depth 0x24) */
    /* 0x426520 / 0x4265b0 (_com_ptr_t's converting constructors) */
    ULONG (*cf_addref)(void *u);          /* 0x426563 → [vt+4] AddRef (depth 0x20) */
    void (*cf_raise)(HRESULT hr);         /* 0x426588 → 0x522350 (stdcall _com_issue_error: throws; depth 0x1c) */
    ULONG (*flt_addref)(void *u);         /* 0x4265f3 → [vt+4] AddRef (depth 0x20) */
    void (*flt_raise)(HRESULT hr);        /* 0x426618 → 0x522350 (depth 0x1c) */
    /* 0x426640 (cdecl: the class object of a DLL by path) */
    HMODULE (WINAPI *dll_load)(LPCSTR name);        /* 0x42666b → [0x52b204] LoadLibraryA (depth 0x28) */
    DWORD (WINAPI *dll_error)(void);      /* 0x426677 → [0x52b234] GetLastError (depth 0x24; both failures) */
    FARPROC (WINAPI *dll_proc)(HMODULE m, LPCSTR name);   /* 0x4266a8 → [0x52b208] GetProcAddress (depth 0x2c) */
    HRESULT (*dll_gco)(FARPROC f, const GUID *clsid, const GUID *iid, void **out);   /* 0x4266df → call esi: the DLL's
                                           * DllGetClassObject (clsid, IID_IUnknown; depth 0x30) */
    HRESULT (*dll_create)(void *cf, void *outer, const GUID *iid, void **out);   /* 0x42672d → [vt+0xC]
                                           * IClassFactory::CreateInstance (NULL, IID_IUnknown; depth 0x34) */
    ULONG (*dll_cf_release)(void *u);     /* 0x42673f → [vt+8] the class factory (depth 0x28) */
    ULONG (*dll_unk_release)(void *u);    /* 0x426757 → [vt+8] the class object (depth 0x28) */
    /* 0x426770 the open (thiscall, retn 8) */
    HRESULT (WINAPI *op_cci_mms)(REFCLSID c, LPUNKNOWN o, DWORD ctx, REFIID i, LPVOID *out);   /* 0x4267d7 → [0x52b46c]
                                           * CoCreateInstance (CLSID_AMMultiMediaStream, NULL, CLSCTX_INPROC 3; depth 0x35c) */
    HRESULT (*op_graph)(void *mms, void **g);        /* 0x426801 → [vt+0x34] GetFilterGraph (depth 0x350) */
    HRESULT (WINAPI *op_cci_graph)(REFCLSID c, LPUNKNOWN o, DWORD ctx, REFIID i, LPVOID *out);   /* 0x42681b → [0x52b46c]
                                           * CoCreateInstance (CLSID_FilterGraph, IID_IGraphBuilder; depth 0x35c) */
    HRESULT (*op_add_xvid)(void *g, void *flt, const wchar_t *name);   /* 0x426876 → [vt+0xC] IFilterGraph::AddFilter
                                           * (L"XviD"; depth 0x354) */
    ULONG (*op_xvid_release)(void *u);    /* 0x426889 → [vt+8] the filter (depth 0x34c) */
    HRESULT (*op_init)(void *mms, uint32_t type, uint32_t fl, void *g);   /* 0x42689c → [vt+0x30] Initialize (STREAMTYPE_READ
                                           * 0, 0, graph; depth 0x358) */
    HRESULT (*op_add_video)(void *mms, void *s, const GUID *pid, uint32_t fl, void **out);   /* 0x4268ba → [vt+0x3C]
                                           * AddMediaStream (NULL, video, 0, NULL; depth 0x35c) */
    HRESULT (*op_add_audio)(void *mms, void *s, const GUID *pid, uint32_t fl, void **out);   /* 0x4268ea (audio,
                                           * AMMSF_ADDDEFAULTRENDERER 1; depth 0x35c) */
    DWORD (WINAPI *op_exe)(HMODULE m, LPSTR buf, DWORD n);   /* 0x426901 → [0x52b270] GetModuleFileNameA (depth 0x354) */
    unsigned char *(*op_cut)(const unsigned char *s, unsigned c);   /* 0x426910 → 0x4f71f6 _mbsrchr ('\\'; depth 0x350) */
    int (WINAPI *op_wide)(UINT cp, DWORD fl, LPCSTR s, int n, LPWSTR w, int wn);   /* 0x42693c → [0x52b200]
                                           * MultiByteToWideChar (0, 0, name, −1, 260; depth 0x360) */
    ULONG (*op_src_drop)(void *u);        /* 0x426966 → [vt+8] the second filter pointer, dropped at once (depth 0x34c) */
    HRESULT (*op_add_src)(void *g, const wchar_t *file, const wchar_t *name, void **out);   /* 0x426988 → [vt+0x38]
                                           * IGraphBuilder::AddSourceFilter (L"Renderer Filter"; HRESULT unread; depth
                                           * 0x358) */
    HRESULT (*op_file)(void *mms, const wchar_t *file, uint32_t fl);   /* 0x42699d → [vt+0x40] OpenFile (0; depth 0x354) */
    HRESULT (*op_video)(void *mms, const GUID *pid, void **out);   /* 0x4269bc → [vt+0x10] GetMediaStream (→ +0x04; depth
                                           * 0x354) */
    ULONG (*op_fail_src_release)(void *u);   /* 0x4269d9 → [vt+8] the source filter (depth 0x34c) */
    ULONG (*op_fail_unk_release)(void *u);   /* 0x4269f4 → [vt+8] the class object (depth 0x34c) */
    HRESULT (*op_audio)(void *mms, const GUID *pid, void **out);   /* 0x426a13 → [vt+0x10] (→ +0x08; HRESULT unread; depth
                                           * 0x354) */
    HRESULT (*op_dds)(void *st, const GUID *iid, void **out);      /* 0x426a25 → [vt+0] the video stream's
                                           * QueryInterface (→ +0x0C; depth 0x354) */
    HRESULT (*op_tpf)(void *dds, int64_t *t);        /* 0x426a39 → [vt+0x38] GetTimePerFrame (→ +0x18; depth 0x350) */
    ULONG (*op_src_release)(void *u);     /* 0x426a59 → [vt+8] the source filter (depth 0x34c) */
    ULONG (*op_unk_release)(void *u);     /* 0x426a74 → [vt+8] the class object (depth 0x34c) */
    /* 0x40bfc0 */
    void (*cred_end)(void);               /* 0x40c063 → 0x40bda0 (a tail jmp: ESP back at the entry's; the roll's end) */
    /* 0x4d3c40 */
    BOOL (WINAPI *cur_set)(int x, int y); /* 0x4d3d76 → [0x52b390] SetCursorPos (depth 0x18) */
} gmovie_calls;
extern gmovie_calls g_gmovie_calls;

/* the image views (image.h rimage) */
rimage *img32_init(rimage *m);                                            /* FUN_0040c490 (thiscall) */
rimage *img16_init(rimage *m);                                            /* FUN_0040c4f0 (thiscall) */
rimage *img32_init_view(rimage *m, void *bits, int32_t pitch, int32_t w, int32_t h);   /* FUN_00401340 (thiscall, retn 0x10) */
void img_reset(rimage *m);                                                /* FUN_004c2270 (thiscall) */
void img32_fini(rimage *m);                                               /* FUN_004013f0 (thiscall) */
void img16_fini(rimage *m);                                               /* FUN_004014f0 (thiscall) */
/* copy src (its rectangle srect {l, t, r, b}, NULL whole) to (x, y) in dst, clipped to clip {l, t, r, b} (NULL: none);
 * EAX 0 when clipped away, else the last row's destination */
int32_t img32_blit(rimage *dst, const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect);   /* FUN_004c2520 (thiscall, retn 0x14) */
void *img16_blit(rimage *dst, const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect);     /* FUN_004c4660 (thiscall, retn 0x14) */
void img16_from32(rimage *dst, const rimage *src);                        /* FUN_004c47b0 (thiscall, retn 4): dst.w × dst.h
                                                                           * A8R8G8B8 → R5G6B5 */
HRESULT tex_create(int32_t w, int32_t h, int32_t levels, int32_t usage, int32_t fmt, int32_t pool, IDirect3DTexture9 **out);   /* FUN_00401230 (cdecl) */

/* the movie object */
gmovie *mv_init(gmovie *m);                                               /* FUN_00425940 (thiscall; EAX m) */
uint32_t mv_release(gmovie *m);                                           /* FUN_00425980 (thiscall; EAX the last Release's) */
int32_t mv_play(gmovie *m);                                               /* FUN_00425a10 (thiscall) */
uint32_t mv_done(gmovie *m);                                              /* FUN_00425a60 (thiscall; EAX 0 / 1) */
void mv_step(gmovie *m);                                                  /* FUN_00425ab0 (thiscall) */
uint32_t next_pow2(uint32_t v);                                           /* FUN_00425d50 (cdecl) */
uint32_t mv_free(gmovie *m);                                              /* FUN_00425d70 (thiscall: jmp 0x425980) */
void mv_upload(gmovie *m);                                                /* FUN_00425e00 (thiscall) */
HRESULT mv_texture(gmovie *m);                                            /* FUN_00426000 (thiscall) */
HRESULT mv_cf_take(void **slot, void *src);                               /* FUN_00426380 (thiscall, retn 4) */
HRESULT mv_flt_take(void **slot, void *src);                              /* FUN_00426450 (thiscall, retn 4) */
void **mv_cf_from(void **slot, void *const *src);                         /* FUN_00426520 (thiscall, retn 4) */
void **mv_flt_from(void **slot, void *const *src);                        /* FUN_004265b0 (thiscall, retn 4) */
HRESULT mv_dll_object(const char *dll, const GUID *clsid, void **out);    /* FUN_00426640 (cdecl) */
HRESULT mv_open(gmovie *m, const char *name, int32_t unused);             /* FUN_00426770 (thiscall, retn 8) */

/* the rest */
void credits_update(void);                                                /* FUN_0040bfc0 */
uint32_t infobar_reset(void *bar);                                        /* FUN_00416ab0 (thiscall; EAX 0x4247c0's) */
BOOL cursor_set_pos(int32_t x, int32_t y, int32_t mode_x, int32_t mode_y);   /* FUN_004d3c40 (cdecl) */
BOOL cursor_warp(rcursor *o, int32_t x, int32_t y, int32_t mode_x, int32_t mode_y);   /* FUN_00434c00 (thiscall, retn 0x10) */
