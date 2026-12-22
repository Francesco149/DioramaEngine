/* gquitdev.c — see gquitdev.h. */
#include "gquitdev.h"
#include <stdlib.h>
#include <string.h>
#include "gaudmgr.h"
#include "geax.h"
#include "gmodel.h"
#include "rshader.h"
#include "sysapi.h"

/* ---------------------------------------------------------------- refs / calls (port defaults: private statics) */
#ifndef DE_GAME_YSF   /* Felghana: only what its build uses; the registry binds these */
static void *s_arena;
static uint32_t s_arena_n;
static int32_t s_time_refs;
static UINT s_time_period;
static CRITICAL_SECTION s_lock;
static int32_t s_locked;
static ga_stream *s_streams[2];
static gm_thread s_thread;
static gs_bank *s_banks;
static HMODULE s_vf_module;
static uint8_t s_use_wu;
static gm_eaxl s_eaxl;
static void *s_listener, *s_ds, *s_scratch[2];
static gqd_tl s_tl[10];
static uint8_t s_sbufs[14 * 0x10];
static rc_list *s_rc_lists;
static void *s_di_kbd, *s_di_dev2, *s_di_dev1, *s_di;
static uint8_t s_di_pads[6 * 0x74];
static int32_t s_d3d_state;
static void *s_d3d_dev, *s_d3d;
static const uint32_t s_vt[4][1];

gquitdev_refs g_gquitdev = {
    &s_arena, &s_arena_n, &s_time_refs, &s_time_period, &s_lock, &s_locked, s_streams, &s_thread, &s_banks, &s_vf_module,
    &s_use_wu, &s_eaxl, &s_listener, &s_ds, { &s_scratch[0], &s_scratch[1] }, s_tl, s_sbufs, &s_rc_lists,
    &s_di_kbd, s_di_pads, &s_di_dev2, &s_di_dev1, &s_di, &s_d3d_state, &s_d3d_dev, &s_d3d,
    s_vt[0], s_vt[1], s_vt[2], s_vt[3],
};

/* the port's defaults for the calls rhost gates: the port functions; the vector destructor iterator 0x4fb2c2 = its loop
 * (the last element first) */
static void p_banks_free(gs_bank *b, int32_t n) { while (--n >= 0) gqd_bank_dtor_thunk(&b[n]); }
static void p_lists_free(rc_list *l, int32_t n) { while (--n >= 0) gqd_rc_list_dtor(&l[n]); }
static void p_voices_free(gs_voice *v, int32_t n) { while (--n >= 0) gqd_voice_dtor(&v[n]); }
static void p_env(gm_eaxl *x, const float *env) { eaxl_env(x, env); }   /* 0x4eee90 (geax.c) */
static void p_model_free(rc_rec *r) { mdl_entry_free((mdl_rc_entry *)(void *)r); }
static void p_delete(void *p) { free(p); }
static void p_sound(void) { gqd_sound_stop(); }
static uint32_t p_ds(void) { return gqd_ds_release(); }
static void p_rc(void) { gqd_rc_cleanup(); }
static void p_cleanup(void) { gqd_sound_cleanup(); }
gquitdev_calls g_gquitdev_calls = {
    p_sound, p_ds, p_rc, VirtualFree, timeEndPeriod,
    EnterCriticalSection, LeaveCriticalSection, p_cleanup,
    p_banks_free,
    ResumeThread, WaitForSingleObject, CloseHandle,
    FreeLibrary,
    gqd_eaxl_clean, gqd_eaxl_clean, p_env,
    gqd_rc_empty, p_lists_free, p_model_free,
    p_voices_free,
    p_delete,
};

#else
gquitdev_refs g_gquitdev;
gquitdev_calls g_gquitdev_calls;
#endif

/* a COM call with no arguments (stdcall, this pushed): Release +8, Unacquire +0x20 */
static uint32_t com0(void *o, uint32_t off)
{
    void *const *vt = *(void *const *const *)o;
    return ((ULONG (WINAPI *)(void *))vt[off / 4])(o);
}

/* ---------------------------------------------------------------- the teardown */
#ifndef DE_GAME_YSF   /* Felghana: src/ysf/sysboot.c */
/* FUN_004cfa60: the sound 0x4d57b0, DirectSound 0x4d5d40, the scratch buffers 0x4eca30, 0x4c50f0, the vertex streams 0x4d9060,
 * the resource cache 0x4dc880, 0x4d3b20, DirectInput 0x4d0770, Direct3D 0x4d80b0; 0x5dab94 = 0; the arena (VirtualFree
 * MEM_RELEASE, then 0); a timeBeginPeriod reference dropped (> 0 only), timeEndPeriod(wPeriodMin) when it reaches 0.
 * (EAX: the last OS call's / the arena; unread by 0x40a820) */
void gq_platform_teardown(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    const gquitdev_calls *K = &g_gquitdev_calls;
    K->td_sound();
    K->td_ds();
    gqd_bufs_free();
    gqd_stub_4c50f0();
    gqd_streams_free();
    K->td_rc();
    gqd_stub_4d3b20();
    gqd_input_release();
    gqd_d3d_release();
    void *a = *R->arena;
    *R->arena_n = 0;
    if (a) {
        K->td_vfree(a, 0, MEM_RELEASE);
        *R->arena = NULL;
    }
    if (*R->time_refs > 0 && --*R->time_refs == 0) K->td_time_end(*R->time_period);
}

/* FUN_004c50f0 / FUN_004d3b20: empty */
void gqd_stub_4c50f0(void) {}
void gqd_stub_4d3b20(void) {}

/* FUN_004d57b0: under the sound lock (+ the locked flag) each music stream from [1] down to [0] closed (vt + 8 = 0x4ee180);
 * unlocked, the flag cleared; the sound thread stopped (0x4edd70, 500 ms); the banks / streams freed (0x4d4c80); the
 * vorbis back-ends dropped (0x4ee040, the tail jmp) */
void gqd_sound_stop(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    const gquitdev_calls *K = &g_gquitdev_calls;
    K->ss_enter(R->lock);
    *R->locked = 1;
    for (int i = 1; i >= 0; i--)
        if (R->streams[i]) ga_ogg_close(R->streams[i]);
    K->ss_leave(R->lock);
    *R->locked = 0;
    gqd_thread_stop(R->thread, 500);
    K->ss_cleanup();
    gqd_vorbis_unload();
}

/* FUN_004d4c80: the bank array (its count at −4) destroyed by the vector iterator (0x4d49e0 each, the last first), delete[]'d,
 * 0; each music stream from [1] down to [0] deleted (vt 0 with 1 = 0x4eeaf0), its slot 0 */
void gqd_sound_cleanup(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    gs_bank *b = *R->banks;
    if (b) {
        int32_t n;
        memcpy(&n, (uint8_t *)b - 4, 4);
        g_gquitdev_calls.sc_banks_free(b, n);
        g_sys.delete_arr((uint8_t *)b - 4);
        *R->banks = NULL;
    }
    for (int i = 1; i >= 0; i--) {
        ga_stream *s = R->streams[i];
        if (s) {
            gqd_ogg_vdtor(s, 1);
            R->streams[i] = NULL;
        }
    }
}

#endif
/* FUN_004edd70 / YSF_00529990 (Felghana: the one thread 0x601f58) (thiscall, retn 4): no handle → −1. Else the quit request (flags | 1); with the handle (still) the suspend
 * request cleared (flags & ~2) and ResumeThread; WaitForSingleObject(ms), CloseHandle; handle, +8, +0xC zeroed; the wait's */
DWORD gqd_thread_stop(gm_thread *t, DWORD ms)
{
    const gquitdev_calls *K = &g_gquitdev_calls;
    if (!t->thread) return (DWORD)-1;
    t->flags |= 1u;
    if (t->thread) {
        t->flags &= ~2u;
        K->th_resume(t->thread);
    }
    const DWORD r = K->th_wait(t->thread, ms);
    K->th_close(t->thread);
    t->thread = NULL;
    t->flags = 0;
    t->unk_0c = 0;
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_004eddd0 (thiscall): 0x4edd70(INFINITE) */
DWORD gqd_thread_stop_inf(gm_thread *t) { return gqd_thread_stop(t, INFINITE); }

/* FUN_004ee040: vorbisfile.dll freed (FreeLibrary, 0); under UseWuVorbis wuvorbis's unload 0x4f2440, the flag then 1 */
void gqd_vorbis_unload(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    if (*R->vf_module) {
        g_gquitdev_calls.vu_free(*R->vf_module);
        *R->vf_module = NULL;
    }
    if (*R->use_wu) {
        gam_wu_unload();
        *R->use_wu = 1;
    }
}

/* FUN_004d5d40: the EAX listener's cleanup (0x4eefe0 on 0x5dd718), the 3D listener and the device released (Release, 0) */
uint32_t gqd_ds_release(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    g_gquitdev_calls.dr_eax_clean(R->eaxl);
    if (*R->listener) {
        com0(*R->listener, 8);
        *R->listener = NULL;
    }
    uint32_t r = (uint32_t)(uintptr_t)*R->ds;
    if (*R->ds) {
        r = com0(*R->ds, 8);
        *R->ds = NULL;
    }
    return r;
}

#endif
/* FUN_004eefe0 / YSF_0052aa40 (thiscall): with the interface +4, the environment {0.0f, 1.0f} (0x4eee90); +0x50, +0x4C, +4 released (0) */
uint32_t gqd_eaxl_clean(gm_eaxl *x)
{
    if (x->iface) {
        const float env[2] = { 0.0f, 1.0f };
        g_gquitdev_calls.ec_env(x, env);
    }
    if (x->unk_50) {
        com0((void *)(uintptr_t)x->unk_50, 8);
        x->unk_50 = 0;
    }
    if (x->unk_4c) {
        com0((void *)(uintptr_t)x->unk_4c, 8);
        x->unk_4c = 0;
    }
    uint32_t r = (uint32_t)(uintptr_t)x->iface;
    if (x->iface) {
        r = com0(x->iface, 8);
        x->iface = NULL;
    }
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_004d6480 (thiscall): EAXListener's destructor — its vtable, 0x4eefe0; EAXInterface's — its vtable, +4 released (0) */
uint32_t gqd_eaxl_dtor(gm_eaxl *x)
{
    const gquitdev_refs *R = &g_gquitdev;
    x->vt = R->vt_listener;
    g_gquitdev_calls.ld_eax_clean(x);
    x->vt = R->vt_iface;
    uint32_t r = (uint32_t)(uintptr_t)x->iface;
    if (x->iface) {
        r = com0(x->iface, 8);
        x->iface = NULL;
    }
    return r;
}

#endif
/* FUN_004d5c40 / YSF_00515770 (thiscall): +4 released (0) */
uint32_t gqd_eax_release(gqd_eaxi *x)
{
    uint32_t r = (uint32_t)(uintptr_t)x->iface;
    if (x->iface) {
        r = com0(x->iface, 8);
        x->iface = NULL;
    }
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_004eca30: the buffers 0x5e6b34 then 0x5e6b30 delete[]'d (0) */
void gqd_bufs_free(void)
{
    for (int i = 0; i < 2; i++) {
        void **p = g_gquitdev.scratch[i];
        if (*p) {
            g_sys.delete_arr(*p);
            *p = NULL;
        }
    }
}

/* FUN_004f12b0 (thiscall): +0 delete[]'d (0); +0x10 = 0 */
void gqd_tl_free(gqd_tl *t)
{
    if (t->p) {
        g_sys.delete_arr(t->p);
        t->p = NULL;
    }
    t->n = 0;
}
/* FUN_004d8ee0 (thiscall): a jmp to 0x4f12b0 */
void gqd_tl_free_thunk(gqd_tl *t) { gqd_tl_free(t); }

/* FUN_004d9060: 0x4f12b0 on each of the ten at 0x5e6130; the 14 blocks at 0x5e27b8 (stride 0x10) delete[]'d (0) */
void gqd_streams_free(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    for (int i = 0; i < 10; i++) gqd_tl_free(&R->tl[i]);
    for (uint32_t o = 0; o < 0xe0; o += 0x10) {
        void *p;
        memcpy(&p, R->sbufs + o, sizeof p);
        if (p) {
            g_sys.delete_arr(p);
            memset(R->sbufs + o, 0, sizeof p);
        }
    }
}

/* FUN_004dc880: with the cache, list 1 then 0 emptied (0x4dc160); the array (its count at −4) destroyed by the vector iterator
 * (0x4dbba0 each, the last first), delete[]'d, 0 */
void gqd_rc_cleanup(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    if (!*R->rc_lists) return;
    for (int32_t i = 1; i >= 0; i--) g_gquitdev_calls.rc_empty(i);
    rc_list *l = *R->rc_lists;
    if (!l) return;
    int32_t n;
    memcpy(&n, (uint8_t *)l - 4, 4);
    g_gquitdev_calls.rc_lists_free(l, n);
    g_sys.delete_arr((uint8_t *)l - 4);
    *R->rc_lists = NULL;
}

/* FUN_004dc160 (cdecl): erase(begin()) until the list is empty — each first record's resource released by its type (0 the
 * texture 0x4de620, 1 the model 0x4e7fc0, else none), the tail copied down one record (record by record, ascending), last
 * − 1. (The _SECURE_SCL checks 0x4fbf0e not ported: gcache.h) */
void gqd_rc_empty(int32_t list)
{
    rc_list *lists = *g_gquitdev.rc_lists;
    if (!lists) return;
    rc_list *L = &lists[list];
    rc_rec *const it = L->first;
    while (it != L->last) {
        if (it->type == 0) rc_tex_free(it);
        else if (it->type == 1) g_gquitdev_calls.re_model_free(it);
        rc_rec *const end = L->last;
        for (rc_rec *d = it, *s = it + 1; s != end; d++, s++) memcpy(d, s, sizeof *d);
        L->last--;
    }
}

/* FUN_004dbba0 (thiscall): the cache vector's destructor — first deleted when set; first / last / end 0; the aux deleted */
void gqd_rc_list_dtor(rc_list *l)
{
    if (l->first) g_gquitdev_calls.op_delete(l->first);
    rc_aux *aux = l->aux;
    l->first = l->last = l->end = NULL;
    g_gquitdev_calls.op_delete(aux);
}

#endif
/* FUN_004d0770 / YSF_0050ed30: the device 0x5dae24 (with it: Unacquire, the six pads' devices [5] .. [0] released (0), itself released
 * (0)); 0x5dae18 and 0x5dae14 each Unacquire'd and released (0); the IDirectInput8 0x5dae1c released (0) */
uint32_t gqd_input_release(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    if (*R->di_kbd) {
        com0(*R->di_kbd, 0x20);
        for (int i = 5; i >= 0; i--) {
            void *d;
            memcpy(&d, R->di_pads + 0x74 * i, sizeof d);
            if (d) {
                com0(d, 8);
                memset(R->di_pads + 0x74 * i, 0, sizeof d);
            }
        }
        if (*R->di_kbd) {
            com0(*R->di_kbd, 8);
            *R->di_kbd = NULL;
        }
    }
    void **dev[2] = { R->di_dev2, R->di_dev1 };
    for (int i = 0; i < 2; i++) {
        if (!*dev[i]) continue;
        com0(*dev[i], 0x20);
        if (*dev[i]) {
            com0(*dev[i], 8);
            *dev[i] = NULL;
        }
    }
    uint32_t r = (uint32_t)(uintptr_t)*R->di;
    if (*R->di) {
        r = com0(*R->di, 8);
        *R->di = NULL;
    }
    return r;
}

#ifndef DE_GAME_YSF
/* FUN_004d80b0: the shaders released (0x4ef650), 0x5d95c0 = −1, the device and the IDirect3D9 released (0) */
uint32_t gqd_d3d_release(void)
{
    const gquitdev_refs *R = &g_gquitdev;
    rs_release_shaders();
    *R->d3d_state = -1;
    if (*R->d3d_dev) {
        com0(*R->d3d_dev, 8);
        *R->d3d_dev = NULL;
    }
    uint32_t r = (uint32_t)(uintptr_t)*R->d3d;
    if (*R->d3d) {
        r = com0(*R->d3d, 8);
        *R->d3d = NULL;
    }
    return r;
}

/* ---------------------------------------------------------------- the sound objects' destructors */
/* FUN_004ee640 (thiscall): SoundStream's — its vtable; the device +8 and the buffer +0x40 released (0) */
uint32_t gqd_stream_dtor(ga_stream *s)
{
    s->vt = g_gquitdev.vt_stream;
    if (s->ds) {
        com0(s->ds, 8);
        s->ds = NULL;
    }
    uint32_t r = (uint32_t)(uintptr_t)s->chan.buf;
    if (s->chan.buf) {
        r = com0(s->chan.buf, 8);
        s->chan.buf = NULL;
    }
    return r;
}

/* FUN_004ee720 (thiscall): SoundStream_OggVorbis's — its vtable, the close 0x4ee180, SoundStream's 0x4ee640 */
uint32_t gqd_ogg_dtor(ga_stream *s)
{
    s->vt = g_gquitdev.vt_ogg;
    ga_ogg_close(s);
    return gqd_stream_dtor(s);
}

/* FUN_004eeaf0 (thiscall, retn 4): 0x4ee720; flags bit 0: operator delete. EAX this */
ga_stream *gqd_ogg_vdtor(ga_stream *s, uint32_t flags)
{
    gqd_ogg_dtor(s);
    if (flags & 1u) g_gquitdev_calls.op_delete(s);
    return s;
}

/* FUN_004d6dd0 (thiscall): a bank's voices — with the array, each of nvoice (+8): its EAX source's release (vt + 4 =
 * 0x4d5c40), its 3D facet and buffer released (0), reset (0x4d6840); the array (its count at −4) destroyed by the vector
 * iterator (0x4d6900 each), delete[]'d, 0. Then +0xC (the record's flags) = 0 either way */
void gqd_bank_dtor(gs_bank *b)
{
    if (b->voice) {
        for (uint32_t i = 0; i < b->fx.nvoice; i++) {
            gs_voice *v = &b->voice[i];
            gqd_eax_release((gqd_eaxi *)(void *)&v->eax);
            if (v->buf3d) {
                com0(v->buf3d, 8);
                v->buf3d = NULL;
            }
            if (v->buf) {
                com0(v->buf, 8);
                v->buf = NULL;
            }
            gs_voice_init(v);
        }
        gs_voice *p = b->voice;
        if (p) {
            int32_t n;
            memcpy(&n, (uint8_t *)p - 4, 4);
            g_gquitdev_calls.bk_voices_free(p, n);
            g_sys.delete_arr((uint8_t *)p - 4);
            b->voice = NULL;
        }
    }
    b->fx.flags = 0;
}
/* FUN_004d49e0 (thiscall): a jmp to 0x4d6dd0 */
void gqd_bank_dtor_thunk(gs_bank *b) { gqd_bank_dtor(b); }

/* FUN_004d6900 (thiscall): the voice's EAX source (+0x60) destroyed — EAXInterface's vtable, +0x64 released (0) */
void gqd_voice_dtor(gs_voice *v)
{
    v->eax.vtbl = g_gquitdev.vt_iface;
    if (v->eax.props) {
        com0(v->eax.props, 8);
        v->eax.props = NULL;
    }
}

/* FUN_004d3440 (thiscall): a jmp to 0x4d30f0 (the VFS's release) */
void gqd_vfs_release(nnk_vfs *v) { nnk_release(v); }
#endif
