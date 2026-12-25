/* gmovie.c — the movie object, its image helpers, the credits roll's update, the info bar's layout, the cursor warp.
 * See gmovie.h.
 * x87: retail's float stores forced (f32), long double between them — the arithmetic runs on the x87 under the caller's
 * control word (24-bit after CreateDevice), as retail's; int → float conversions are `fild`; constants written as the
 * float / double values they are (hex in comments). */
#include "gmovie.h"
#include "retail_data.h"
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "gcredits.h"
#include "mbcs.h"
#include "pacer.h"
#include "rcredits.h"
#include "rdevice.h"
#include "rinput.h"
#include "rsprite.h"
#include "sysapi.h"


#ifdef DE_GAME_YSF   /* Felghana: the image views and the movie (the credits, the info bar, the cursor with their areas) */
gmovie_refs g_gmovie;
#else
/* ---------- the port's own build's state (tools/rhost binds every pointer to retail's) ---------- */

static uint8_t s_play_bgm = 1;
static const uint8_t s_vt[3][4];
RETAIL_STATIC(0x54a8dc, const GUID, s_clsid_mms, ) = { 0x49c47ce5, 0x9ba4, 0x11d0, { 0x82, 0x12, 0x00, 0xc0, 0x4f, 0xc3, 0x2c, 0x45 } };
RETAIL_STATIC(0x54a95c, const GUID, s_iid_mms, ) = { 0xbebe595c, 0x9a6f, 0x11d0, { 0x8f, 0xde, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0x9d } };
RETAIL_STATIC(0x54a9cc, const GUID, s_clsid_graph, ) = { 0xe436ebb3, 0x524f, 0x11ce, { 0x9f, 0x53, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };
RETAIL_STATIC(0x54a33c, const GUID, s_iid_graph, ) = { 0x56a868a9, 0x0ad4, 0x11ce, { 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };
RETAIL_STATIC(0x52f77c, const GUID, s_clsid_xvid, ) = { 0x78766964, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
RETAIL_STATIC(0x54bf2c, const GUID, s_pid_video, ) = { 0xa35ff56a, 0x9fda, 0x11d0, { 0x8f, 0xdf, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0x9d } };
RETAIL_STATIC(0x54bf1c, const GUID, s_pid_audio, ) = { 0xa35ff56b, 0x9fda, 0x11d0, { 0x8f, 0xdf, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0x9d } };
RETAIL_STATIC(0x54a88c, const GUID, s_iid_dds, ) = { 0xf4104fce, 0x9a70, 0x11d0, { 0x8f, 0xde, 0x00, 0xc0, 0x4f, 0xd9, 0x18, 0x9d } };
RETAIL_STATIC(0x52f7ac, const GUID, s_iid_filter, ) = { 0x56a86895, 0x0ad4, 0x11ce, { 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70 } };
RETAIL_STATIC(0x52f79c, const GUID, s_iid_cf, ) = { 0x00000001, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static const GUID s_iid_unk = { 0x00000000, 0x0000, 0x0000, { 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };
static gcred_rec s_cred[CREDITS_N];
gmovie_refs g_gmovie = {
    &s_play_bgm, s_vt[0], s_vt[1], s_vt[2],
    &s_clsid_mms, &s_iid_mms, &s_clsid_graph, &s_iid_graph, &s_clsid_xvid, &s_pid_video, &s_pid_audio, &s_iid_dds,
    &s_iid_filter, &s_iid_cf, &s_iid_unk, s_cred,
};
#endif

/* the COM methods by vtable offset (stdcall, the interface first), the port's own build's defaults */
#define VT(p, off) (*(void *const *)((const uint8_t *)*(void *const *)(p) + (off)))
typedef ULONG (WINAPI *m_u_t)(void *);
typedef HRESULT (WINAPI *m_i_t)(void *, int32_t);
typedef HRESULT (WINAPI *m_p_t)(void *, void *);
typedef HRESULT (WINAPI *m_pp_t)(void *, const void *, const void *);
typedef HRESULT (WINAPI *m_ppp_t)(void *, const void *, const void *, void *);
typedef HRESULT (WINAPI *m_ppip_t)(void *, const void *, const void *, uint32_t, void *);
typedef HRESULT (WINAPI *m_iip_t)(void *, uint32_t, uint32_t, void *);
typedef HRESULT (WINAPI *m_ii_t)(void *, uint32_t, uint32_t);
typedef HRESULT (WINAPI *m_pi_t)(void *, const void *, uint32_t);
typedef HRESULT (WINAPI *m_pppp_t)(void *, void *, void *, void *, void *);
static ULONG c_release(void *u) { return ((m_u_t)VT(u, 0x08))(u); }
static ULONG c_addref(void *u) { return ((m_u_t)VT(u, 0x04))(u); }
static HRESULT c_qi(void *u, const GUID *iid, void **out) { return ((m_pp_t)VT(u, 0x00))(u, iid, out); }
static HRESULT c_set_state(void *mms, int32_t st) { return ((m_i_t)VT(mms, 0x1c))(mms, st); }
static HRESULT c_get_state(void *mms, int32_t *st) { return ((m_p_t)VT(mms, 0x18))(mms, st); }
static HRESULT c_update(void *smp, uint32_t fl, HANDLE ev, void *apc, uintptr_t ctx)
{
    return ((HRESULT (WINAPI *)(void *, uint32_t, HANDLE, void *, uintptr_t))VT(smp, 0x18))(smp, fl, ev, apc, ctx);
}
static HRESULT c_completion(void *smp, uint32_t fl, uint32_t ms) { return ((m_ii_t)VT(smp, 0x1c))(smp, fl, ms); }
static HRESULT c_eos(void *st, uint32_t fl) { return ((m_i_t)VT(st, 0x20))(st, (int32_t)fl); }
static HRESULT c_lock(void *s, RECT *r, uint32_t *d, uint32_t fl, HANDLE ev)
{
    return ((HRESULT (WINAPI *)(void *, RECT *, uint32_t *, uint32_t, HANDLE))VT(s, 0x64))(s, r, d, fl, ev);
}
static HRESULT c_unlock(void *s, void *p) { return ((m_p_t)VT(s, 0x80))(s, p); }
static HRESULT c_get_format(void *dds, uint32_t *cur, void **pal, uint32_t *des, uint32_t *fl)
{
    return ((m_pppp_t)VT(dds, 0x24))(dds, cur, pal, des, fl);
}
static HRESULT c_set_format(void *dds, const uint32_t *des, void *pal) { return ((m_pp_t)VT(dds, 0x28))(dds, des, pal); }
static HRESULT c_get_dd(void *dds, void **dd) { return ((m_p_t)VT(dds, 0x2c))(dds, dd); }
static HRESULT c_create_surface(void *dd, uint32_t *d, void **out, void *outer)
{
    return ((m_ppp_t)VT(dd, 0x18))(dd, d, out, outer);
}
static HRESULT c_create_sample(void *dds, void *surf, const RECT *r, uint32_t fl, void **out)
{
    return ((HRESULT (WINAPI *)(void *, void *, const RECT *, uint32_t, void **))VT(dds, 0x34))(dds, surf, r, fl, out);
}
static HRESULT c_gco(FARPROC f, const GUID *clsid, const GUID *iid, void **out)
{
    return ((HRESULT (WINAPI *)(const GUID *, const GUID *, void **))(void *)f)(clsid, iid, out);
}
static HRESULT c_create_instance(void *cf, void *outer, const GUID *iid, void **out)
{
    return ((m_ppp_t)VT(cf, 0x0c))(cf, outer, iid, out);
}
static HRESULT c_get_graph(void *mms, void **g) { return ((m_p_t)VT(mms, 0x34))(mms, g); }
static HRESULT c_add_filter(void *g, void *f, const wchar_t *n) { return ((m_pp_t)VT(g, 0x0c))(g, f, n); }
static HRESULT c_initialize(void *mms, uint32_t type, uint32_t fl, void *g) { return ((m_iip_t)VT(mms, 0x30))(mms, type, fl, g); }
static HRESULT c_add_stream(void *mms, void *s, const GUID *pid, uint32_t fl, void **out)
{
    return ((m_ppip_t)VT(mms, 0x3c))(mms, s, pid, fl, out);
}
static HRESULT c_add_source(void *g, const wchar_t *file, const wchar_t *name, void **out)
{
    return ((m_ppp_t)VT(g, 0x38))(g, file, name, out);
}
static HRESULT c_open_file(void *mms, const wchar_t *file, uint32_t fl) { return ((m_pi_t)VT(mms, 0x40))(mms, file, fl); }
static HRESULT c_get_stream(void *mms, const GUID *pid, void **out) { return ((m_pp_t)VT(mms, 0x10))(mms, pid, out); }
static HRESULT c_tpf(void *dds, int64_t *t) { return ((m_p_t)VT(dds, 0x38))(dds, t); }
static unsigned char *mbs_rchr(const unsigned char *s, unsigned c) { return mbcs_rchr(s, c); }
static void no_raise(HRESULT hr) { (void)hr; abort(); }   /* retail throws _com_error (nothing catches it on these paths) */

gmovie_calls g_gmovie_calls = {
    c_release, c_release, c_release, c_release, c_release, c_release,
    c_set_state, c_get_state,
    c_get_state, c_update, c_completion, c_eos, c_set_state,
    c_lock, c_unlock,
    c_get_format, c_set_format, c_get_dd, c_create_surface, c_release, c_create_sample,
    c_qi, c_release, c_release, c_release,
    c_qi, c_release, c_release, c_release,
    c_addref, no_raise, c_addref, no_raise,
    LoadLibraryA, GetLastError, GetProcAddress, c_gco, c_create_instance, c_release, c_release,
    CoCreateInstance, c_get_graph, CoCreateInstance, c_add_filter, c_release, c_initialize, c_add_stream, c_add_stream,
    GetModuleFileNameA, mbs_rchr, MultiByteToWideChar, c_release, c_add_source, c_open_file, c_get_stream, c_release,
    c_release, c_get_stream, c_qi, c_tpf, c_release, c_release,
#ifndef DE_GAME_YSF
    credits_end,
    SetCursorPos,
#endif
};

/* ============================== the image views ============================== */

/* FUN_0040c490 / YSF_0040cd40: ImageHandler's vtable, the fields cleared, Image32's vtable */
rimage *img32_init(rimage *m)
{
    m->vtbl = g_gmovie.vt_handler;
    m->bits = NULL; m->pitch = 0; m->w = 0; m->h = 0; m->owned = NULL;
    m->vtbl = g_gmovie.vt_img32;
    return m;
}

/* FUN_0040c4f0 / YSF_0040cce0: … Image16's */
rimage *img16_init(rimage *m)
{
    m->vtbl = g_gmovie.vt_handler;
    m->bits = NULL; m->pitch = 0; m->w = 0; m->h = 0; m->owned = NULL;
    m->vtbl = g_gmovie.vt_img16;
    return m;
}

/* FUN_00401340 / YSF_00401cc0: a view of (bits, pitch, w, h), owning nothing */
rimage *img32_init_view(rimage *m, void *bits, int32_t pitch, int32_t w, int32_t h)
{
    m->bits = (uint8_t *)bits;
    m->pitch = pitch;
    m->w = w;
    m->vtbl = g_gmovie.vt_handler;
    m->h = h;
    m->owned = NULL;
    m->vtbl = g_gmovie.vt_img32;
    return m;
}

/* FUN_004c2270 / YSF_00508e50: the owned block freed (operator delete[]), then the view cleared */
void img_reset(rimage *m)
{
    if (m->owned) {
        g_sys.delete_arr(m->owned);
        m->owned = NULL;
    }
    m->bits = NULL; m->pitch = 0; m->w = 0; m->h = 0;
}

/* FUN_004013f0: ImageHandler's vtable, then 0x4c2270 */
void img32_fini(rimage *m) { m->vtbl = g_gmovie.vt_handler; img_reset(m); }

/* FUN_004014f0 */
void img16_fini(rimage *m) { m->vtbl = g_gmovie.vt_handler; img_reset(m); }

/* the blits' rectangles: the source's {l, t, r, b} (srect, or the whole of src), the destination's {x, y, x + r − l,
 * y + b − t}; 0x4c2120 clips both (w, h the clipped size) */
static int blit_clip(const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect, int32_t *s,
                     int32_t *d, int32_t *w, int32_t *h)
{
    int32_t l, t, r, b;
    if (srect) { l = srect[0]; t = srect[1]; r = srect[2]; b = srect[3]; }
    else { r = src->w; b = src->h; l = 0; t = 0; }
    s[0] = l; s[1] = t; s[2] = r; s[3] = b;
    d[0] = x; d[1] = y;
    d[2] = (int32_t)((uint32_t)r - (uint32_t)l + (uint32_t)x);
    d[3] = (int32_t)((uint32_t)b - (uint32_t)t + (uint32_t)y);
    return rect_clip(clip, w, h, d, s);
}

/* FUN_004c2520 / YSF_00508ee0 (no x, y, clip): rows of 4·w bytes (memcpy) */
int32_t img32_blit(rimage *dst, const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect)
{
    int32_t s[4], d[4], w, h;
    if (!blit_clip(src, x, y, clip, srect, s, d, &w, &h)) return 0;
    const int32_t sp = src->pitch, dp = dst->pitch;
    const uint8_t *from = src->bits + (int32_t)((uint32_t)sp * (uint32_t)s[1]) + 4 * s[0];
    uint8_t *to = dst->bits + (int32_t)((uint32_t)dp * (uint32_t)d[1]) + 4 * d[0];
    void *last = NULL;
    for (int32_t n = h; n > 0; n--) {
        last = memcpy(to, from, (size_t)(uint32_t)(4 * w));
        to += dp;
        from += sp;
    }
    return (int32_t)(uintptr_t)last;
}

/* FUN_004c4660 / YSF_00508fc0 (whole, at the origin): rows of 2·w bytes */
void *img16_blit(rimage *dst, const rimage *src, int32_t x, int32_t y, const int32_t *clip, const int32_t *srect)
{
    int32_t s[4], d[4], w, h;
    if (!blit_clip(src, x, y, clip, srect, s, d, &w, &h)) return NULL;
    const int32_t sp = src->pitch, dp = dst->pitch;
    const uint8_t *from = src->bits + (int32_t)((uint32_t)sp * (uint32_t)s[1]) + 2 * s[0];
    uint8_t *to = dst->bits + (int32_t)((uint32_t)dp * (uint32_t)d[1]) + 2 * d[0];
    void *last = (void *)(uintptr_t)(uint32_t)(2 * w);
    for (int32_t n = h; n > 0; n--) {
        last = memcpy(to, from, (size_t)(uint32_t)(2 * w));
        to += dp;
        from += sp;
    }
    return last;
}

/* FUN_004c47b0 / YSF_005090e0: dst's h rows of w pixels from src's (B, G, R, A bytes; src's pitch), each
 * ((R & 0xF8) << 5 | (G & 0xFC)) << 3 | B >> 3 in 16 bits */
void img16_from32(rimage *dst, const rimage *src)
{
    const uint8_t *srow = src->bits;
    uint8_t *drow = dst->bits;
    const int32_t sp = src->pitch, dp = dst->pitch;
    for (int32_t y = dst->h; y > 0; y--) {
        const uint8_t *p = srow;
        uint8_t *q = drow;
        for (int32_t x = dst->w; x > 0; x--) {
            const uint16_t v = (uint16_t)((uint16_t)(((p[2] & 0xf8u) << 5 | (p[1] & 0xfcu)) << 3) | (p[0] >> 3));
            memcpy(q, &v, 2);
            q += 2;
            p += 4;
        }
        srow += sp;
        drow += dp;
    }
}

/* FUN_00401230 / YSF_00401d30: the device's CreateTexture (no shared handle) */
HRESULT tex_create(int32_t w, int32_t h, int32_t levels, int32_t usage, int32_t fmt, int32_t pool, IDirect3DTexture9 **out)
{
    return IDirect3DDevice9_CreateTexture(g_rd->dev, (UINT)w, (UINT)h, (UINT)levels, (DWORD)usage, (D3DFORMAT)fmt, (D3DPOOL)pool,
                                          out, NULL);
}

/* ============================== the movie object ============================== */

#define DDSD_PIXELFORMAT_ 0x1000u
#define DD_FLAGS 1                        /* DDSURFACEDESC (108 bytes) as dwords */
#define DD_H 2
#define DD_W 3
#define DD_PITCH 4
#define DD_BITS 9
#define DD_BPP 21                         /* ddpfPixelFormat.dwRGBBitCount */
#define DD_CAPS 26                        /* ddsCaps.dwCaps */
#define MS_S_ENDOFSTREAM_ 0x40003
#define E_NOINTERFACE_ ((HRESULT)0x80004002u)

/* FUN_00425940: everything cleared, the format X8R8G8B8 (22) */
gmovie *mv_init(gmovie *m)
{
    m->mms = m->video = m->audio = m->dds = m->sample = m->surf = NULL;
    m->tpf = 0;
    m->w = m->h = m->pw = m->ph = 0;
    m->tex = NULL;
    m->fmt = 22;
    m->bpp = 0;
    return m;
}

/* FUN_00425980 / YSF_0040c4a0: each pointer released and cleared — the texture, the surface, the sample, the DirectDraw stream, the
 * video, the audio, the multimedia stream */
uint32_t mv_release(gmovie *m)
{
    const gmovie_calls *c = &g_gmovie_calls;
    if (m->tex) { IDirect3DTexture9_Release(m->tex); m->tex = NULL; }                  /* 0x425993 */
    if (m->surf) { c->rel_surf(m->surf); m->surf = NULL; }
    if (m->sample) { c->rel_sample(m->sample); m->sample = NULL; }
    if (m->dds) { c->rel_dds(m->dds); m->dds = NULL; }
    if (m->video) { c->rel_video(m->video); m->video = NULL; }
    if (m->audio) { c->rel_audio(m->audio); m->audio = NULL; }
    uint32_t r = 0;
    if (m->mms) { r = c->rel_mms(m->mms); m->mms = NULL; }
    return r;
}

/* FUN_00425a10: the stream run (EAX SetState's; 0 without a stream) */
int32_t mv_play(gmovie *m)
{
    if (!m->mms) return 0;
    return g_gmovie_calls.play_state(m->mms, 1);
}

/* FUN_00425a60: the stream's state is STREAMSTATE_STOP (or there is none) */
uint32_t mv_done(gmovie *m)
{
    int32_t st = 0;
    if (m->mms) g_gmovie_calls.done_state(m->mms, &st);
    return st == 0;
}

/* FUN_00425ab0 / YSF_0040c530: with a sample and the stream running, the next frame (a synchronous Update); its end or a failure: the
 * audio stream's end of stream, the stream stopped; else the sample waited for */
void mv_step(gmovie *m)
{
    const gmovie_calls *c = &g_gmovie_calls;
    if (!m->sample) return;
    int32_t st = 0;
    if (!m->mms) return;
    c->step_state(m->mms, &st);
    if (!st) return;
    const HRESULT hr = c->step_update(m->sample, 0, NULL, NULL, 0);
    if (hr >= 0 && hr != MS_S_ENDOFSTREAM_) {
        c->step_wait(m->sample, 2, 0xffffffffu);
        return;
    }
    if (m->audio) c->step_eos(m->audio, 0);
    if (m->mms) c->step_stop(m->mms, 0);
}

/* FUN_00425d50 / YSF_0040ccc0: from the lowest set bit, doubled until ≥ v (0 → 0) */
uint32_t next_pow2(uint32_t v)
{
    uint32_t r;
    for (r = v & (0u - v); r < v; r *= 2) {}
    return r;
}

/* FUN_00425d70: the release (jmp 0x425980) */
uint32_t mv_free(gmovie *m) { return mv_release(m); }

/* FUN_00425e00 / YSF_0040c5c0: the texture locked, the surface locked (DDLOCK_WAIT | DDLOCK_READONLY; failed: the texture unlocked),
 * the frame (w × h at the texture's origin) copied: 32-bit — to X8R8G8B8 as is, to R5G6B5 converted; else 16-bit as is */
void mv_upload(gmovie *m)
{
    const gmovie_calls *c = &g_gmovie_calls;
    D3DLOCKED_RECT lr;
    uint32_t d[27];
    if (!m->tex) return;
    if (IDirect3DTexture9_LockRect(m->tex, 0, &lr, NULL, 0) < 0) return;                /* 0x425e49 */
    d[0] = 108;
    if (c->up_lock(m->surf, NULL, d, 0x801, NULL) < 0) {
        IDirect3DTexture9_UnlockRect(m->tex, 0);                                          /* 0x425e80 */
        return;
    }
    rimage src, dst;
    img32_init(&src);
    src.bits = (uint8_t *)(uintptr_t)d[DD_BITS];
    src.pitch = (int32_t)d[DD_PITCH];
    src.w = (int32_t)d[DD_W];
    src.h = (int32_t)d[DD_H];
    if (m->bpp != 32) {
        img16_init(&dst);
        dst.h = m->h; dst.bits = (uint8_t *)lr.pBits; dst.w = m->w; dst.pitch = lr.Pitch;
        img16_blit(&dst, &src, 0, 0, NULL, NULL);
        img16_fini(&dst);
    } else if (m->fmt != 23) {
        img32_init(&dst);
        dst.h = m->h; dst.bits = (uint8_t *)lr.pBits; dst.w = m->w; dst.pitch = lr.Pitch;
        img32_blit(&dst, &src, 0, 0, NULL, NULL);
        img32_fini(&dst);
    } else {
        img16_init(&dst);
        dst.h = m->h; dst.bits = (uint8_t *)lr.pBits; dst.w = m->w; dst.pitch = lr.Pitch;
        img16_from32(&dst, &src);
        img16_fini(&dst);
    }
    c->up_unlock(m->surf, NULL);
    IDirect3DTexture9_UnlockRect(m->tex, 0);                                              /* 0x425fcd */
    img32_fini(&src);
}

/* FUN_00426000 / YSF_0040c7c0: the stream's format (current, desired), the desired one with DDSD_PIXELFORMAT and caps 0x20 set back;
 * the bit count (24 → 32, in the desired format too; 16 on an R5G6B5 backbuffer); a surface of it from the stream's
 * DirectDraw (released after; leaked when CreateSurface fails), the stream's sample on it; the frame's size and its powers
 * of two; a managed texture of them — X8R8G8B8 for 32-bit with tex32x, else R5G6B5 — cleared through a locked view.
 * EAX: the first failure, else LockRect's */
HRESULT mv_texture(gmovie *m)
{
    const gmovie_calls *c = &g_gmovie_calls;
    uint32_t cur[27], des[27], fl;
    void *dd;
    memset(cur, 0, sizeof cur);
    memset(des, 0, sizeof des);
    cur[0] = 108;
    des[0] = 108;
    HRESULT hr = c->tex_format(m->dds, cur, NULL, des, &fl);
    if (hr < 0) return hr;
    des[DD_FLAGS] |= DDSD_PIXELFORMAT_;
    des[DD_CAPS] |= 0x20;
    c->tex_set_format(m->dds, des, NULL);
    hr = c->tex_ddraw(m->dds, &dd);
    if (hr < 0) return hr;
    uint32_t bpp = des[DD_BPP];
    if (bpp == 24) { bpp = 32; des[DD_BPP] = 32; }
    m->bpp = (int32_t)bpp;
    if (g_rd->pp.BackBufferFormat == D3DFMT_R5G6B5) m->bpp = 16;                          /* 0x5da4e8 */
    hr = c->tex_surface(dd, des, &m->surf, NULL);
    if (hr < 0) return hr;
    if (dd) { c->tex_ddraw_release(dd); dd = NULL; }
    hr = c->tex_sample(m->dds, m->surf, NULL, 0, &m->sample);
    if (hr < 0) return hr;
    const uint32_t w = cur[DD_W], h = cur[DD_H];
    m->w = (int32_t)w;
    m->h = (int32_t)h;
    const uint32_t pw = next_pow2(w);
    m->pw = (int32_t)pw;
    const uint32_t ph = next_pow2(h);
    m->ph = (int32_t)ph;
    uint8_t x8 = m->bpp == 32 && g_rd->tex32x;                                              /* 0x5da31c */
    if (m->bpp <= 16) x8 = 0;
    const uint32_t fmt = (uint32_t)(x8 == 0) + 22;
    m->fmt = fmt;
    hr = tex_create((int32_t)pw, (int32_t)ph, 1, 0, (int32_t)fmt, D3DPOOL_MANAGED, &m->tex);
    if (hr < 0) return hr;
    D3DLOCKED_RECT lr;
    const HRESULT lk = IDirect3DTexture9_LockRect(m->tex, 0, &lr, NULL, 0);                /* 0x4261c1 */
    if (lk >= 0) {
        rimage v;
        img32_init(&v);
        v.bits = (uint8_t *)lr.pBits;
        v.pitch = lr.Pitch;
        v.w = m->w;
        v.h = m->h;
        img32_clear(&v, NULL);
        IDirect3DTexture9_UnlockRect(m->tex, 0);                                          /* 0x426210 */
        img32_fini(&v);
    }
    return lk;
}

/* FUN_00426380 / FUN_00426450 / YSF_0040cb20 / YSF_0040cbf0 (_com_ptr_t::_QueryStdInterface): the slot = src's interface (its old one released), or —
 * no src — cleared (E_NOINTERFACE); src's reference released. (Their E_POINTER raise on a NULL src is unreachable.) */
HRESULT mv_cf_take(void **slot, void *src)
{
    const gmovie_calls *c = &g_gmovie_calls;
    HRESULT hr;
    if (src) {
        void *o = NULL;
        hr = c->cf_qi(src, g_gmovie.iid_cf, &o);
        void *v = hr < 0 ? NULL : o;
        if (*slot) c->cf_old_release(*slot);
        *slot = v;
    } else {
        void *old = *slot;
        if (old) { *slot = NULL; c->cf_none_release(old); }
        hr = E_NOINTERFACE_;
    }
    if (src) c->cf_src_release(src);
    return hr;
}

HRESULT mv_flt_take(void **slot, void *src)
{
    const gmovie_calls *c = &g_gmovie_calls;
    HRESULT hr;
    if (src) {
        void *o = NULL;
        hr = c->flt_qi(src, g_gmovie.iid_filter, &o);
        void *v = hr < 0 ? NULL : o;
        if (*slot) c->flt_old_release(*slot);
        *slot = v;
    } else {
        void *old = *slot;
        if (old) { *slot = NULL; c->flt_none_release(old); }
        hr = E_NOINTERFACE_;
    }
    if (src) c->flt_src_release(src);
    return hr;
}

/* FUN_00426520 / FUN_004265b0 / YSF_0040ca20 / YSF_0040caa0 (_com_ptr_t's converting constructor): the slot cleared, src's pointer AddRef'd and taken
 * (0x426380 / 0x426450); a failure other than E_NOINTERFACE raised (_com_issue_error) */
void **mv_cf_from(void **slot, void *const *src)
{
    *slot = NULL;
    void *p = *src;
    if (p) g_gmovie_calls.cf_addref(p);
    const HRESULT hr = mv_cf_take(slot, p);                                               /* 0x426577 */
    if (hr < 0 && hr != E_NOINTERFACE_) g_gmovie_calls.cf_raise(hr);
    return slot;
}

void **mv_flt_from(void **slot, void *const *src)
{
    *slot = NULL;
    void *p = *src;
    if (p) g_gmovie_calls.flt_addref(p);
    const HRESULT hr = mv_flt_take(slot, p);                                              /* 0x426607 */
    if (hr < 0 && hr != E_NOINTERFACE_) g_gmovie_calls.flt_raise(hr);
    return slot;
}

/* FUN_00426640 / YSF_0040c010 (xvid.ax folded in): the DLL loaded (never freed), its DllGetClassObject (clsid, IID_IUnknown), the class factory from it,
 * CreateInstance (NULL, IID_IUnknown, out). No DLL / no export: GetLastError as an HRESULT (> 0: 0x8007xxxx, else as is) */
HRESULT mv_dll_object(const char *dll, const GUID *clsid, void **out)
{
    const gmovie_calls *c = &g_gmovie_calls;
    FARPROC f = NULL;
    const HMODULE h = c->dll_load(dll);
    if (h == NULL || (f = c->dll_proc(h, "DllGetClassObject")) == NULL) {
        const DWORD e = c->dll_error();
        if ((int32_t)e > 0) return (HRESULT)((e & 0xffffu) | 0x80070000u);
        return (HRESULT)e;
    }
    void *unk = NULL;                     /* (its Release when non-zero, 0x4266ca, is unreachable) */
    HRESULT hr = c->dll_gco(f, clsid, g_gmovie.iid_unk, &unk);
    if (hr >= 0) {
        void *cf;
        mv_cf_from(&cf, &unk);                                                            /* 0x4266f0 */
        hr = cf == NULL ? E_NOINTERFACE_ : c->dll_create(cf, NULL, g_gmovie.iid_unk, out);
        if (cf) c->dll_cf_release(cf);
    }
    if (unk) c->dll_unk_release(unk);
    return hr;
}

/* FUN_00426770 / YSF_0040c140: released, then: the multimedia stream; its filter graph (none: a new FilterGraph); the XviD decoder from
 * release\xvid.ax added as "XviD"; Initialize (read); the video stream added, with [audio] PlayBgm the audio one (its
 * default renderer); the exe's path with `name` after its last '\\' (built, never used: the file opened is `name` as
 * given, wide); the decoder's filter pointer taken and dropped; AddSourceFilter (name, "Renderer Filter"); OpenFile; the
 * video stream (+0x04), the audio one (+0x08), the DirectDraw stream (+0x0C), its time per frame (+0x18); the texture
 * (0x426000). EAX: the step that failed, else 0x426000's. The graph is never released; `unused` is not read. */
HRESULT mv_open(gmovie *m, const char *name, int32_t unused)
{
    const gmovie_calls *c = &g_gmovie_calls;
    const gmovie_refs *g = &g_gmovie;
    mv_release(m);                                                                        /* 0x4267b4 */
    void *mms = NULL;
    HRESULT hr = c->op_cci_mms(g->clsid_mms, NULL, CLSCTX_INPROC, g->iid_mms, &mms);
    if (hr < 0) return hr;
    m->mms = mms;
    void *unk = NULL, *graph = NULL, *src;
    c->op_graph(mms, &graph);
    if (graph == NULL) c->op_cci_graph(g->clsid_graph, NULL, CLSCTX_INPROC, g->iid_graph, &graph);
    unk = NULL;                           /* (its Release when non-zero, 0x42682b, is unreachable) */
    if (mv_dll_object("release\\xvid.ax", g->clsid_xvid, &unk) >= 0) {                  /* 0x426840 */
        void *flt;
        mv_flt_from(&flt, &unk);                                                          /* 0x426855 */
        c->op_add_xvid(graph, flt, L"XviD");
        if (flt) c->op_xvid_release(flt);
    }
    HRESULT r = c->op_init(mms, 0, 0, graph);
    if (r < 0) goto out;
    r = c->op_add_video(mms, NULL, g->pid_video, 0, NULL);
    if (r < 0) goto out;
    uint8_t audio = 0;
    if (*g->play_bgm) {
        audio = 1;
        r = c->op_add_audio(mms, NULL, g->pid_audio, 1, NULL);
        if (r < 0) goto out;
    }
    char path[MAX_PATH];
    wchar_t wide[MAX_PATH];
    c->op_exe(NULL, path, MAX_PATH);
    {                                     /* retail's strcpy loop, unbounded as there */
        char *to = (char *)c->op_cut((const unsigned char *)path, '\\') + 1;
        const char *from = name;
        char ch;
        do { ch = *from++; *to++ = ch; } while (ch != 0);
    }
    c->op_wide(0, 0, name, -1, wide, MAX_PATH);
    mv_flt_from(&src, &unk);                                                              /* 0x42694b */
    if (src) c->op_src_drop(src);
    src = NULL;
    c->op_add_src(graph, wide, L"Renderer Filter", &src);
    r = c->op_file(mms, wide, 0);
    if (r >= 0) {
        HRESULT e = c->op_video(mms, g->pid_video, &m->video);
        if (e < 0) {
        fail:
            if (src) c->op_fail_src_release(src);
            if (unk) c->op_fail_unk_release(unk);
            return e;
        }
        if (audio) c->op_audio(mms, g->pid_audio, &m->audio);
        e = c->op_dds(m->video, g->iid_dds, &m->dds);
        if (e < 0) goto fail;
        c->op_tpf(m->dds, &m->tpf);
        r = mv_texture(m);                                                                /* 0x426a3d */
    }
    if (src) c->op_src_release(src);
out:
    if (unk) c->op_unk_release(unk);
    return r;
}

#ifndef DE_GAME_YSF
/* ============================== the rest ============================== */

/* FUN_0040bfc0: while the roll is on, each line already started (t past the stopwatch) placed at its x, w, h and
 * y = (float)ftol(480 − elapsed · 0.02181818149983883) (anchor 1, 0); the last channel above −32 (y + 32 < 0): the roll
 * ends (0x40bda0) */
void credits_update(void)
{
    if (*g_credits_on == 0) return;
    const int32_t now = (int32_t)pacer_elapsed_ms();                                      /* 0x40bfd1 */
    const gcred_rec *r = g_gmovie.cred;
    rchannel *ch = g_credits;
    for (int i = 0; i < CREDITS_N; i++, r++, ch++) {
        const int32_t dt = (int32_t)((uint32_t)now - (uint32_t)r->t);
        if (dt > 0) {
            const float h = (float)r->h, w = (float)r->w;
            /* fild; fmul m64 0x52d040 (0x3f96578160000000); fsubr m64 0x52d038 (480.0); __ftol2 */
            const int32_t yi = crt_ftol(480.0L - (long double)dt * (long double)0.02181818149983883);
            const float y = (float)yi, x = (float)r->x;
            rs_channel_rect(ch, x, y, w, h, 1, 0);                                        /* 0x40c02e */
        }
    }
    /* fld m32 0x572da0 (the last channel's y); fadd m64 0x52d030 (32.0); fcomp m64 0x52d028 (0.0) */
    if ((long double)g_credits[CREDITS_N - 1].y + 32.0L < 0.0L) g_gmovie_calls.cred_end();
}

/* FUN_00416ab0: the info bar's three channels (+0x000, +0x0AC, +0x9B8) placed (anchor 2, 0); the third's mode 0x24041,
 * uv 0..1, colours 0xFFFFFF / 0; +0xA68 0.0. EAX: 0x4247c0's */
uint32_t infobar_reset(void *bar)
{
    uint8_t *b = (uint8_t *)bar;
    /* .rdata 0x52e7d8 120.0, 0x52e7dc 300.0, 0x52d608 32.0, 0x52e7d0 132.0, 0x52e7d4 332.0, 0x52e7cc 464.0, 0x52da7c 304.0,
     * 0x52da70 128.0 (all m32) */
    rs_channel_rect((rchannel *)b, 120.0f, 300.0f, 32.0f, 32.0f, 2, 0);
    rs_channel_rect((rchannel *)(b + 0xac), 132.0f, 332.0f, 32.0f, 32.0f, 2, 0);
    rchannel *t = (rchannel *)(b + 0x9b8);
    rs_channel_rect(t, 464.0f, 304.0f, 128.0f, 128.0f, 2, 0);
    rs_channel_mode(t, 0x24041);
    rs_channel_uv(t, 0.0f, 0.0f, 1.0f, 1.0f);
    const uint32_t r = rs_channel_colors(t, 0xffffff, 0);
    *(float *)(b + 0xa68) = 0.0f;
    return r;
}

/* FUN_004d3c40: both devices' mouse (x, y) cleared, both input slots' cursor (x, y); the screen point: x by the client
 * width (x · cw / 640), or with mode_x on a backbuffer wider than 4:3 the fit 0x4d74d0 (x, mode_x, 0) truncated; y the
 * same (· ch / 480; 0x4d74f0); SetCursorPos (org.x + hw + 320 (sx − hw) / 368, org.y + 240 sy / 288), hw the half width */
BOOL cursor_set_pos(int32_t x, int32_t y, int32_t mode_x, int32_t mode_y)
{
    const rinput_refs *in = &g_rinput;
    const int32_t hw = *in->half_w;                                                        /* 0x5dabb0 */
    in->dev[0].m_x = 0;
    in->dev[0].m_y = 0;
    in->slots[0].cur_x = x;
    in->slots[0].cur_y = y;
    in->dev[1].m_x = 0;
    in->dev[1].m_y = 0;
    in->slots[1].cur_x = x;
    in->slots[1].cur_y = y;
    int32_t sx, sy;
    /* fcomp m64 0x52c080 (1.0); test ah, 0x44; jnp: equal → the scale (unordered: the fit) */
    if (mode_x == 0 || rs_aspect_x(0) == 1.0)
        sx = (int32_t)((uint32_t)x * (uint32_t)in->client[0]) / 640;
    else
        sx = crt_ftol(rs_fit_x((double)x, mode_x, 0));
    if (mode_y == 0 || rs_aspect_y(0) == 1.0)
        sy = (int32_t)((uint32_t)y * (uint32_t)in->client[1]) / 480;
    else
        sy = crt_ftol(rs_fit_y((double)y, mode_y, 0));
    const int32_t py = (int32_t)((uint32_t)((int32_t)((uint32_t)sy * 240u) / 288) + (uint32_t)in->org[1]);
    const int32_t px = (int32_t)((uint32_t)((int32_t)(((uint32_t)sx - (uint32_t)hw) * 320u) / 368) + (uint32_t)in->org[0] +
                                 (uint32_t)hw);
    return g_gmovie_calls.cur_set(px, py);
}

/* FUN_00434c00: the OS cursor placed (0x4d3c40), the object's mouse (+0x54, +0x58) = (x, y) */
BOOL cursor_warp(rcursor *o, int32_t x, int32_t y, int32_t mode_x, int32_t mode_y)
{
    const BOOL r = cursor_set_pos(x, y, mode_x, mode_y);                                  /* 0x434c17 */
    o->m[0] = (float)x;
    o->m[1] = (float)y;
    return r;
}
#endif
