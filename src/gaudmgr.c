/* gaudmgr.c — InitSoundSystem 0x4d5b90 and its unported callees: the thread object's priority / start (0x4edd10 / 0x4edc70),
 * the Ogg back-end's load (0x4ede50, 0x4f2530) and wuvorbis's unload (0x4f2440). See gaudmgr.h. */
#include "gaudmgr.h"
#include <process.h>
#include <string.h>
#include "gscr_scene.h"
#include "gsound.h"
#include "rterror.h"

/* ---------------------------------------------------------------- refs / calls (port defaults) */
#ifndef DE_GAME_YSF   /* Felghana: only wuvorbis's load / unload so far (the rest with the audio area) */
static ge_audio s_cfg;
static gm_thread s_thread;
static uint8_t s_use_wu;
static gam_vf s_vf;
static gam_wu s_wu;
static IDirectSound8 *s_no_ds;            /* until gaudmgr_port_defaults points ds at gsound's */
static const char s_programs[] = "release\\programs\\";   /* .rdata 0x539500 */

gaudmgr_refs g_gaudmgr = { &s_no_ds, &s_cfg, &s_thread, &s_use_wu, &s_vf, &s_wu, ga_thread, s_programs };
#else
gaudmgr_refs g_gaudmgr;
#endif

/* the DLL entry points retail calls through its .data pointers: read at the call, as retail's `call [0x5e6cd0]` */
static int32_t p_detect(void) { return g_gaudmgr.wu->detect_cpu(); }
static void p_setcpu(int32_t type) { g_gaudmgr.wu->set_cpu(type); }
static uint32_t p_size(void) { return g_gaudmgr.wu->query_sizeof(); }

#define GPA7 GetProcAddress, GetProcAddress, GetProcAddress, GetProcAddress, GetProcAddress, GetProcAddress, GetProcAddress
gaudmgr_calls g_gaudmgr_calls = {
    SetThreadAffinityMask,
    SetThreadPriority,
    _beginthreadex, SetThreadPriority,
    GetCurrentDirectoryA, SetCurrentDirectoryA, p_detect, p_setcpu, LoadLibraryA, SetCurrentDirectoryA, { GPA7 },
    SetCurrentDirectoryA,
    LoadLibraryA, GetProcAddress, p_size,
    { GPA7, GPA7, GPA7, GPA7, GetProcAddress, GetProcAddress, GetProcAddress, GetProcAddress, GetProcAddress },
    FreeLibrary,
};
#undef GPA7

#ifndef DE_GAME_YSF
void gaudmgr_port_defaults(void)
{
    g_gaudmgr.ds = g_gsound.ds;                                       /* 0x5dd710: gsound's (gengine's s_ds: see NOTES) */
    g_gaudio.use_wu = g_gaudmgr.use_wu;                               /* 0x5e6c4c: one byte for both */
    g_gaudio.nbanks = &g_gaudmgr.cfg->banks;                         /* 0x5dd5cc = 0x5dd5b0 + 0x1C */
    g_gaudio.bgm_dir = g_gaudmgr.cfg->music_dir;                      /* 0x5dd5d4 = + 0x24 */
    g_gsound.soft_only = &g_gaudmgr.cfg->soft_buffers;                /* 0x5dd5d3 = + 0x23 */
    gm_thread_ctor(g_gaudmgr.thread);                                 /* the CRT initializer 0x529d60's */
    /* PORT-DEBT(gaudmgr-lock, stub, 0x52a840): the CRT initializer 0x529d80's InitializeCriticalSection; its atexit
     * 0x52a840 (leave when held, DeleteCriticalSection) is not registered — the own build has no shutdown path yet */
    InitializeCriticalSection(g_gsound.lock);
}

/* ---------------------------------------------------------------- the names (retail .rdata) */
static const struct { const char *name; uint8_t slot; } s_vf_names[GAM_VF_N] = {   /* 0x4ede50's fetch order → gam_vf.fn[] */
    { "ov_clear", 6 },                    /* .rdata 0x5394a8 → 0x5e6c44 */
    { "ov_pcm_total", 4 },                /* 0x539498 → 0x5e6c3c */
    { "ov_pcm_seek", 3 },                 /* 0x53948c → 0x5e6c38 */
    { "ov_info", 2 },                     /* 0x539484 → 0x5e6c34 */
    { "ov_comment", 1 },                  /* 0x539478 → 0x5e6c30 */
    { "ov_open_callbacks", 5 },           /* 0x539464 → 0x5e6c40 */
    { "ov_read", 0 },                     /* 0x53945c → 0x5e6c2c */
};
#endif
static const char *const s_wu_names[GAM_WU_N] = {   /* 0x4f2530's fetch order = gam_wu.fn[] (sites: the GetProcAddress calls) */
    "wu_ov_clear",                        /* 0x4f259b */
    "wu_ov_open_callbacks",               /* 0x4f25b6 */
    "wu_ov_test_callbacks",               /* 0x4f25d1 */
    "wu_ov_test_open",                    /* 0x4f25eb */
    "wu_ov_bitrate",                      /* 0x4f2606 */
    "wu_ov_bitrate_instant",              /* 0x4f2621 */
    "wu_ov_streams",                      /* 0x4f263b */
    "wu_ov_seekable",                     /* 0x4f2656 */
    "wu_ov_serialnumber",                 /* 0x4f2671 */
    "wu_ov_raw_total",                    /* 0x4f268b */
    "wu_ov_pcm_total",                    /* 0x4f26a6 */
    "wu_ov_time_total",                   /* 0x4f26c1 */
    "wu_ov_raw_seek",                     /* 0x4f26db */
    "wu_ov_pcm_seek",                     /* 0x4f26f6 */
    "wu_ov_pcm_seek_page",                /* 0x4f2711 */
    "wu_ov_time_seek",                    /* 0x4f272b */
    "wu_ov_time_seek_page",               /* 0x4f2746 */
    "wu_ov_raw_seek_lap",                 /* 0x4f2761 */
    "wu_ov_pcm_seek_lap",                 /* 0x4f277b */
    "wu_ov_pcm_seek_page_lap",            /* 0x4f2796 */
    "wu_ov_time_seek_lap",                /* 0x4f27b1 */
    "wu_ov_time_seek_page_lap",           /* 0x4f27cb */
    "wu_ov_raw_tell",                     /* 0x4f27e6 */
    "wu_ov_pcm_tell",                     /* 0x4f2801 */
    "wu_ov_time_tell",                    /* 0x4f281b */
    "wu_ov_info",                         /* 0x4f2836 */
    "wu_ov_comment",                      /* 0x4f2851 */
    "wu_ov_read_float",                   /* 0x4f286b */
    "wu_ov_read",                         /* 0x4f2882 */
    "wu_ov_crosslap",                     /* 0x4f2899 */
    "wu_SetCPUType",                      /* 0x4f28af */
    "wu_DetectCPU",                       /* 0x4f28c6 */
    "wu_ScaleOutput",                     /* 0x4f28dd */
};

#ifndef DE_GAME_YSF
/* ---------------------------------------------------------------- the thread object */

/* FUN_004edd10 (thiscall, retn 4): +0x10 ← prio; with a handle, SetThreadPriority(handle, prio) — EAX its BOOL, else prio */
uintptr_t gam_thread_prio(gm_thread *t, int32_t prio)
{
    t->unk_10 = (uint32_t)prio;
    if (!t->thread) return (uintptr_t)(uint32_t)prio;
    return (uintptr_t)g_gaudmgr_calls.sp_prio(t->thread, prio);                 /* 0x4edd1f */
}

/* FUN_004edc70 (thiscall, retn 0Ch): _beginthreadex(NULL, 0, fn, arg, suspended ? CREATE_SUSPENDED : 0, &this +4) → +0;
 * none: E_FAIL; else the stored priority (+0x10) applied when not 0 (THREAD_PRIORITY_NORMAL is never re-applied); 0 */
int32_t gam_thread_start(gm_thread *t, uint32_t (WINAPI *fn)(void *), void *arg, uint8_t suspended)
{
    const uintptr_t h = g_gaudmgr_calls.st_begin(NULL, 0, fn, arg, suspended ? 4u : 0u, &t->unk_04);   /* 0x4edc92 */
    t->thread = (void *)h;
    if (!h) return (int32_t)0x80004005u;
    const int32_t prio = (int32_t)t->unk_10;
    if (prio) g_gaudmgr_calls.st_prio((HANDLE)h, prio);                       /* 0x4edcb2 */
    return 0;
}

#endif
/* ---------------------------------------------------------------- the Ogg back-ends */

/* FUN_004f2440 / YSF_0052c370: with wuvorbis loaded — every entry point (0x5e6cdc first, then 0x5e6c54..0x5e6cd4) NULL, FreeLibrary, the
 * handle 0; EAX 0 */
int32_t gam_wu_unload(void)
{
    gam_wu *w = g_gaudmgr.wu;
    if (!w->module) return 0;
    w->query_sizeof = NULL;
    for (int i = 0; i < GAM_WU_N; i++) w->fn[i] = NULL;
    g_gaudmgr_calls.wf_free(w->module);                                       /* 0x4f251d */
    w->module = NULL;
    return 0;
}

/* FUN_004f2530 / YSF_0052bfb0 (cdecl; Felghana: no parameter, NULL): loaded already: 0. LoadLibraryA(name, NULL: "wuvorbis.dll") — none: 1. Query_sizeof_OggVorbis_File
 * fetched (stored, then tested) and called: above 0x3C0 (unsigned; ga_stream's +0x58 room) 0x4f2440 and 3. The 33 wu_*
 * entry points fetched in order, each stored before its test: the first missing → 0x4f2440 (all cleared, unloaded) and 2;
 * all there: 0 */
int32_t gam_wu_load(const char *name)
{
    gaudmgr_calls *c = &g_gaudmgr_calls;
    gam_wu *w = g_gaudmgr.wu;
    if (w->module) return 0;
    const HMODULE m = c->wl_load(name ? name : "wuvorbis.dll");               /* 0x4f254a (.rdata 0x53abb8) */
    w->module = m;
    if (!m) return 1;
    union { FARPROC f; uint32_t (*q)(void); } u = { c->wl_gpa_size(m, "Query_sizeof_OggVorbis_File") };   /* 0x4f256c */
    w->query_sizeof = u.q;
    if (!u.f) goto fail;
    if (c->wl_size() > 0x3c0u) {                                              /* 0x4f257b: call eax (the value just
                                                                                * stored); jbe */
        gam_wu_unload();                                                      /* 0x4f2584 */
        return 3;
    }
    for (int i = 0; i < GAM_WU_N; i++) {
        const FARPROC f = c->wl_gpa[i](w->module, s_wu_names[i]);             /* hModule re-read at each site */
        w->fn[i] = f;
        if (!f) goto fail;
    }
    return 0;
fail:
    gam_wu_unload();                                                          /* 0x4f28e8 */
    return 2;
}

#ifndef DE_GAME_YSF
/* FUN_004ede50 (cdecl): the cwd saved (0x104), a copy made a directory (0x4c3c20 '\\') + "release\\programs\\" and made
 * current. wu (ini UseWuVorbis): 0x4f2530(NULL) — failed (any non-0): wu ← 0; loaded: wu_SetCPUType(wu_DetectCPU()).
 * 0x5e6c4c ← wu. Without wu: LoadLibraryA("vorbisfile.dll") → 0x5e6c48 — none: the cwd restored and RuntimeError(56,
 * ".\\lowlv\\audio\\audioss_ogg.cpp", "failed: load vorbisfile.dll") thrown; else its 7 ov_* fetched (unchecked). The
 * cwd restored; EAX that SetCurrentDirectoryA's */
BOOL gam_vorbis_load(uint8_t wu)
{
    gaudmgr_calls *c = &g_gaudmgr_calls;
    char cwd[0x108];                                                          /* retail: [esp+410h], 0x108 bytes */
    char dir[0x104 + 0x20];                                                   /* retail: [esp+518h], 0x100 (retail
                                                                                * overruns into the cookie past ~0xEE) */
    c->vi_cwd(0x104, cwd);                                                    /* 0x4ede7a (EAX unread) */
    strcpy(dir, cwd);                                                         /* the byte loop, NUL included */
    path_dir(dir, '\\');                                                      /* 0x4edead → 0x4c3c20 */
    memcpy(dir + strlen(dir), g_gaudmgr.programs, 18);                        /* 4 dwords + a word: 17 chars + NUL */
    c->vi_cd(dir);                                                            /* 0x4edf04 (EAX unread) */
    if (wu) {
        if (gam_wu_load(NULL)) wu = 0;                                        /* 0x4edf0f */
        else c->vi_setcpu(c->vi_detect());                                    /* 0x4edf1b / 0x4edf22 */
    }
    *g_gaudmgr.use_wu = wu;
    if (!wu) {
        gam_vf *v = g_gaudmgr.vf;
        const HMODULE m = c->vi_load("vorbisfile.dll");                       /* 0x4edf42 (.rdata 0x5394f0) */
        v->module = m;
        if (!m) {
            c->vi_cd_fail(cwd);                                               /* 0x4edf59 */
            rt_throw(56, ".\\lowlv\\audio\\audioss_ogg.cpp", "failed: load vorbisfile.dll");   /* 0x4edf6e → 0x4c4420,
                                                                                * 0x4edf8f _CxxThrowException */
        }
        for (int i = 0; i < GAM_VF_N; i++)                                    /* 0x4edfa0 … 0x4ee010 (0x5e6c48 re-read) */
            v->fn[s_vf_names[i].slot] = c->vi_gpa[i](v->module, s_vf_names[i].name);
    }
    return c->vi_cd_back(cwd);                                                /* 0x4ee01f */
}

/* ---------------------------------------------------------------- InitSoundSystem */

/* FUN_004d5b90 InitSoundSystem (cdecl): no device (0x5dd710): 0. The block (0x128) copied to 0x5dd5b0; the back-end loaded
 * (0x4ede50, the ARGUMENT's +0x22 UseWuVorbis); the streams / banks (0x4d4b20; < 0 returned — it returns 0); the volumes
 * from the argument (+4 BgmVolume 0x4d56f0, +8 EffectVolume 0x4d5720); the thread object 0x5dd6d8: priority 15
 * THREAD_PRIORITY_TIME_CRITICAL (0x4edd10: no handle yet, stored only), started on 0x4d59b0 (0x4edc70: NULL, not
 * suspended); started (≥ 0) with a mask: SetThreadAffinityMask(its handle, mask). EAX the start's */
int32_t gam_init(ge_audio *cfg, DWORD_PTR bgm_aff)
{
    if (!*g_gaudmgr.ds) return 0;
    memcpy(g_gaudmgr.cfg, cfg, sizeof(ge_audio));                             /* rep movsd 0x4A */
    gam_vorbis_load(cfg->wu_vorbis);                                          /* 0x4d5bb6 (depth 0x10) */
    const int32_t r = ga_init_streams();                                      /* 0x4d5bbe (depth 0xc) */
    if (r < 0) return r;
    ga_vol_music(cfg->bgm_vol);                                               /* 0x4d5bcb (depth 0x10) */
    ga_vol_se(cfg->effect_vol);                                               /* 0x4d5bd4 (depth 0x14) */
    gam_thread_prio(g_gaudmgr.thread, 15);                                    /* 0x4d5be3 (depth 0x10) */
    const int32_t started = gam_thread_start(g_gaudmgr.thread, g_gaudmgr.start, NULL, 0);   /* 0x4d5bf6 (depth 0x18) */
    if (started >= 0 && bgm_aff) g_gaudmgr_calls.am_aff(g_gaudmgr.thread->thread, bgm_aff);   /* 0x4d5c10 */
    return started;
}
#endif
