/* rh_gaudmgr.inc — included by rh_hooks.c after rh_gcpu.inc: src/gaudmgr.c — InitSoundSystem 0x4d5b90 (0x4cff00's
 * audio_mgr, retail or the gengine gate b_ge_audio_mgr) and its callees: the thread object's priority 0x4edd10 / start
 * 0x4edc70, the Ogg back-end's load 0x4ede50, wuvorbis' load 0x4f2530 / unload 0x4f2440 — entry hooks, once a boot, all on
 * the MAIN thread (the sound fiber is only created here and first runs at the next frame boundary).
 * Every OS call through retail's IAT slots, i.e. rhost's overrides: LoadLibraryA / GetProcAddress are rh_files.c's —
 * wuvorbis.dll is mapped by rh_dll.c inside the LoadLibraryA (its DllMain on the arena heap), and found through the
 * current directory 0x4ede50 has just set; GetProcAddress reads that mapping's exports. SetThreadPriority /
 * SetThreadAffinityMask: rh_thread.c's (no-ops on the fiber's handle). One gate: _beginthreadex 0x4fd38b (retail's CRT:
 * its _tiddata on the arena, CreateThread → rhost's fiber) at 0x4edc70's ESP − 0x1c; the thread routine stays retail's
 * 0x4d59b0. The DLL entry points (Query_sizeof, wu_DetectCPU / wu_SetCPUType) are called directly (gaudmgr.c's
 * trampolines read retail's table 0x5e6c54). The port's direct calls into gaudio.c's 0x4d4b20 / 0x4d56f0 find their gate
 * context through GAU_PARENT (rh_gaudio.inc). */
#include "gaudmgr.h"
static const struct { int kind, parent; uint32_t depth; } AM_PARENT[] = {
    { GC_AM_START, GC_AM_INIT, 0x18 },        /* 0x4d5bf6 */
};
static int am_ctx(int kind, uint32_t *out)
{
    if (!g_gc_n) return 0;
    const int top = (int)g_gc_kind[g_gc_n - 1];
    if (top == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    for (size_t i = 0; i < sizeof AM_PARENT / sizeof AM_PARENT[0]; i++)
        if (AM_PARENT[i].kind == kind && AM_PARENT[i].parent == top) { *out = g_gc_esp[g_gc_n - 1] - AM_PARENT[i].depth - 4u; return 1; }
    return 0;
}
static long g_amg[2];
#define U(x) ((uint32_t)(uintptr_t)(x))
static uintptr_t b_am_begin(void *sec, uint32_t stack, uint32_t (WINAPI *fn)(void *), void *arg, uint32_t fl, uint32_t *tid)
{
    uint32_t e = 0;
    if (!am_ctx(GC_AM_START, &e)) rh_fatal("gates: 0x4edc92 → 0x4fd38b outside its function (context %d)", g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_amg[0]++;
    const uint32_t a[6] = { U(sec), stack, U(fn), U(arg), fl, U(tid) };
    return gate_call(0x4fd38bu, e - 0x1cu + 4u * 6u, 0, a, 6);
}
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gaudmgr_bind(void)
{
    gaudmgr_calls *c = &g_gaudmgr_calls;
    c->am_aff = IAT(__typeof__(*c->am_aff), 0x52b0e0u);
    c->sp_prio = c->st_prio = IAT(__typeof__(*c->sp_prio), 0x52b110u);
    c->st_begin = b_am_begin;
    c->vi_cwd = IAT(__typeof__(*c->vi_cwd), 0x52b29cu);
    c->vi_cd = c->vi_cd_fail = c->vi_cd_back = IAT(__typeof__(*c->vi_cd), 0x52b214u);
    c->vi_load = c->wl_load = IAT(__typeof__(*c->vi_load), 0x52b204u);
    FARPROC (WINAPI *gpa)(HMODULE, LPCSTR) = IAT(__typeof__(*c->wl_gpa_size), 0x52b208u);
    for (int i = 0; i < GAM_VF_N; i++) c->vi_gpa[i] = gpa;
    for (int i = 0; i < GAM_WU_N; i++) c->wl_gpa[i] = gpa;
    c->wl_gpa_size = gpa;
    c->wf_free = IAT(__typeof__(*c->wf_free), 0x52b124u);
    gaudmgr_refs *r = &g_gaudmgr;
    r->ds = (IDirectSound8 *const *)(uintptr_t)0x5dd710u;
    r->cfg = (ge_audio *)(uintptr_t)0x5dd5b0u;
    r->thread = (gm_thread *)(uintptr_t)0x5dd6d8u;
    r->use_wu = (uint8_t *)(uintptr_t)0x5e6c4cu;
    r->vf = (gam_vf *)(uintptr_t)0x5e6c2cu;
    r->wu = (gam_wu *)(uintptr_t)0x5e6c54u;
    r->start = (__typeof__(r->start))(uintptr_t)0x4d59b0u;
    r->programs = (const char *)(uintptr_t)0x539500u;
}
#undef IAT
static long g_amh[H_AM_LAST - H_AM_FIRST + 1];
static void rep_am(hframe *f)
{
    gm_thread *o = (gm_thread *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_amh[f->h - &H[H_AM_FIRST]]++;
    switch (f->h - H) {
    case H_AM_INIT: gc_push(GC_AM_INIT, f->esp); f->r_eax = (uint32_t)gam_init((ge_audio *)(uintptr_t)a[0], (DWORD_PTR)a[1]); gc_pop(); break;
    case H_AM_PRIO: f->r_eax = (uint32_t)gam_thread_prio(o, (int32_t)a[0]); break;
    case H_AM_START:
        gc_push(GC_AM_START, f->esp);
        f->r_eax = (uint32_t)gam_thread_start(o, (uint32_t (WINAPI *)(void *))(uintptr_t)a[0], (void *)(uintptr_t)a[1], (uint8_t)a[2]);
        gc_pop();
        break;
    case H_AM_VORBIS: f->r_eax = (uint32_t)gam_vorbis_load((uint8_t)a[0]); break;
    case H_AM_WU_LOAD: f->r_eax = (uint32_t)gam_wu_load((const char *)(uintptr_t)a[0]); break;
    case H_AM_WU_UNLOAD: f->r_eax = (uint32_t)gam_wu_unload(); break;
    default: break;
    }
}
#undef U
static void gaudmgr_note(void)
{
    if (H[H_AM_FIRST].mode != 2) return;
    rh_log("hook-note gaudmgr: retail-entered:");
    for (int i = 0; i <= H_AM_LAST - H_AM_FIRST; i++) if (g_amh[i]) rh_log(" %s %ld;", H[H_AM_FIRST + i].name, g_amh[i]);
    rh_log("\nhook-note gaudmgr gated: _beginthreadex %ld; wuvorbis %s (use_wu %u)\n", g_amg[0],
           g_gaudmgr.wu->module ? "loaded" : "none", (unsigned)*g_gaudmgr.use_wu);
}
