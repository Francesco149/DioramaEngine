/* rh_gquitdev.inc — the platform teardown 0x4cfa60 + the sound objects' teardown (src/gquitdev.c): retail's globals / imports bound into the port's refs, and the rows' dispatch (rh_gquitdev_rows.h).
 * Main thread only (the shutdown 0x40a820, the CRT's atexit callbacks, the vector destructor iterator's element calls).
 * OS calls through retail's IAT slots (rhost's overrides: WaitForSingleObject on the sound thread's handle runs the sound
 * fiber to its _endthreadex, rh_thread.c). Gates: the eh vector destructor iterator 0x4fb2c2 (with retail's element
 * destructor VAs 0x4d49e0 / 0x4dbba0 / 0x4d6900: their rows bring them back to the port), the model record's release 0x4e7fc0
 * (its row pushes its own context), the EAX listener's environment 0x4eee90 (unported). Their ESP comes from a context stack
 * of this file's own (gq_sp): a row's replace wrapper pushes its entry ESP; the port's direct calls between these functions
 * that lead to a gate (gquitdev_calls td_* / ss_cleanup / dr_ / ld_eax_clean / rc_empty) push the callee's entry ESP from
 * retail's frame depth at that call site. operator delete 0x4f5f4d: called directly (as g_sys.delete_arr's 0x4f5e66).
 * A caller in port code reaching 0x4cfa60 (src/gquit.c) must come through the VA (a gate: gate_call(0x4cfa60u, sp, 0, NULL, 0))
 * so the row gets retail's entry ESP. */
#include "gquitdev.h"
#include "geax.h"
enum { GQ_TD, GQ_SS, GQ_SC, GQ_DS, GQ_EC, GQ_LD, GQ_RC, GQ_RE, GQ_BK, GQ_NKIND };
static int g_gq_kind[16]; static uint32_t g_gq_esp[16]; static int g_gq_n;
static long g_gqdg[8];
static void gq_push(int k, uint32_t esp) { if (g_gq_n >= 16) rh_fatal("gquitdev: contexts deeper than 16"); g_gq_kind[g_gq_n] = k; g_gq_esp[g_gq_n++] = esp; }
static void gq_pop(void) { g_gq_n--; }
/* a gate's ESP (before its arguments): the context's entry ESP − the caller's body depth. A context off retail's stack (the
 * caller entered from port code on the hook stack: the CRT's ported vector iterator calling 0x4d49e0) or unknown (0: the port
 * reached the caller directly) runs the gate below the live frames instead (rh_gwndproc.inc: nothing retail left there) */
static uint32_t gq_sp(int k, uint32_t depth, uint32_t n, const char *what)
{
    if (!g_gq_n || g_gq_kind[g_gq_n - 1] != k) rh_fatal("gates: %s outside its function (context %d)", what, g_gq_n ? g_gq_kind[g_gq_n - 1] : -1);
    const uint32_t e = g_gq_esp[g_gq_n - 1];
    if (e < RETAIL_STACK_LO) { uint32_t here; __asm__ volatile("mov %%esp, %0" : "=r"(here)); return ((here - 0x1000u) & ~15u) + 4u * n; }
    return e - depth + 4u * n;
}
/* a callee's context from its caller's (0: unknown) */
static uint32_t gq_sub(int k, uint32_t depth)
{
    if (!g_gq_n || g_gq_kind[g_gq_n - 1] != k) return 0;
    const uint32_t e = g_gq_esp[g_gq_n - 1];
    return e >= RETAIL_STACK_LO ? e - depth - 4u : 0;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
/* the port's direct calls whose callee gates: the callee's entry ESP = the caller's at entry − its body depth at the call
 * (pushes, arguments) − the return address: 0x4cfa60 / 0x4d5d40 no frame, 0x4d57b0 push esi, 0x4dc880 push esi + the
 * argument, 0x4d6480 its SEH frame 0x18 */
static void b_gq_td_sound(void) { gq_push(GQ_SS, gq_sub(GQ_TD, 0)); gqd_sound_stop(); gq_pop(); }
static uint32_t b_gq_td_ds(void) { gq_push(GQ_DS, gq_sub(GQ_TD, 0)); uint32_t r = gqd_ds_release(); gq_pop(); return r; }
static void b_gq_td_rc(void) { gq_push(GQ_RC, gq_sub(GQ_TD, 0)); gqd_rc_cleanup(); gq_pop(); }
static void b_gq_ss_cleanup(void) { gq_push(GQ_SC, gq_sub(GQ_SS, 4)); gqd_sound_cleanup(); gq_pop(); }
static uint32_t b_gq_dr_eax(gm_eaxl *x) { gq_push(GQ_EC, gq_sub(GQ_DS, 0)); uint32_t r = gqd_eaxl_clean(x); gq_pop(); return r; }
static uint32_t b_gq_ld_eax(gm_eaxl *x) { gq_push(GQ_EC, gq_sub(GQ_LD, 0x18)); uint32_t r = gqd_eaxl_clean(x); gq_pop(); return r; }
static void b_gq_rc_empty(int32_t k) { gq_push(GQ_RE, gq_sub(GQ_RC, 8)); gqd_rc_empty(k); gq_pop(); }
/* the gates (depth: the caller's body depth at the call, its arguments included) */
static void b_gq_banks_free(gs_bank *b, int32_t n)
{ g_gqdg[0]++; const uint32_t a[4] = { U(b), 0x74u, (uint32_t)n, 0x4d49e0u }; gate_call(0x4fb2c2u, gq_sp(GQ_SC, 4 + 0x10, 4, "0x4d4c99 → 0x4fb2c2"), 0, a, 4); }
static void b_gq_lists_free(rc_list *l, int32_t n)
{ g_gqdg[1]++; const uint32_t a[4] = { U(l), 0x18u, (uint32_t)n, 0x4dbba0u }; gate_call(0x4fb2c2u, gq_sp(GQ_RC, 4 + 0x10, 4, "0x4dc8b6 → 0x4fb2c2"), 0, a, 4); }
static void b_gq_voices_free(gs_voice *v, int32_t n)
{ g_gqdg[2]++; const uint32_t a[4] = { U(v), 0xa0u, (uint32_t)n, 0x4d6900u }; gate_call(0x4fb2c2u, gq_sp(GQ_BK, 0x10 + 0x10, 4, "0x4d6e4b → 0x4fb2c2"), 0, a, 4); }
static void b_gq_model_free(rc_rec *r) { g_gqdg[3]++; gate_call(0x4e7fc0u, gq_sp(GQ_RE, 0x18, 0, "0x4dc1d9 → 0x4e7fc0"), U(r), NULL, 0); }
static void b_gq_env(gm_eaxl *x, const float *env)
{ g_gqdg[4]++; const uint32_t a[1] = { U(env) }; gate_call(0x4eee90u, gq_sp(GQ_EC, 0x10 + 4, 1, "0x4eeffd → 0x4eee90"), U(x), a, 1); }
static void b_gq_delete(void *p) { g_gqdg[5]++; ((void (__cdecl *)(void *))(uintptr_t)0x4f5f4du)(p); }
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gquitdev_bind(void)
{
    gquitdev_refs *r = &g_gquitdev;
    r->arena = (void **)(uintptr_t)0x5dab8cu; r->arena_n = (uint32_t *)(uintptr_t)0x5dab94u;
    r->time_refs = (int32_t *)(uintptr_t)0x5e6b28u; r->time_period = (const UINT *)(uintptr_t)0x5e6b20u;
    r->lock = (CRITICAL_SECTION *)(uintptr_t)0x5dd6ecu; r->locked = (int32_t *)(uintptr_t)0x5dd704u;
    r->streams = (ga_stream **)(uintptr_t)0x5dd590u; r->thread = (gm_thread *)(uintptr_t)0x5dd6d8u;
    r->banks = (gs_bank **)(uintptr_t)0x5dd5a8u; r->vf_module = (HMODULE *)(uintptr_t)0x5e6c48u; r->use_wu = (uint8_t *)(uintptr_t)0x5e6c4cu;
    r->eaxl = (gm_eaxl *)(uintptr_t)0x5dd718u; r->listener = (void **)(uintptr_t)0x5dd70cu; r->ds = (void **)(uintptr_t)0x5dd710u;
    r->scratch[0] = (void **)(uintptr_t)0x5e6b34u; r->scratch[1] = (void **)(uintptr_t)0x5e6b30u;
    r->tl = (gqd_tl *)(uintptr_t)0x5e6130u; r->sbufs = (uint8_t *)(uintptr_t)0x5e27b8u; r->rc_lists = (rc_list **)(uintptr_t)0x5e64c8u;
    r->di_kbd = (void **)(uintptr_t)0x5dae24u; r->di_pads = (uint8_t *)(uintptr_t)0x5dae98u;
    r->di_dev2 = (void **)(uintptr_t)0x5dae18u; r->di_dev1 = (void **)(uintptr_t)0x5dae14u; r->di = (void **)(uintptr_t)0x5dae1cu;
    r->d3d_state = (int32_t *)(uintptr_t)0x5d95c0u; r->d3d_dev = (void **)(uintptr_t)0x5da320u; r->d3d = (void **)(uintptr_t)0x5da324u;
    r->vt_stream = (const void *)(uintptr_t)0x539530u; r->vt_ogg = (const void *)(uintptr_t)0x539558u;
    r->vt_listener = (const void *)(uintptr_t)0x538c78u; r->vt_iface = (const void *)(uintptr_t)0x538c6cu;
    gquitdev_calls *c = &g_gquitdev_calls;
    c->td_sound = b_gq_td_sound; c->td_ds = b_gq_td_ds; c->td_rc = b_gq_td_rc;
    c->td_vfree = IAT(__typeof__(*c->td_vfree), 0x52b0b4u); c->td_time_end = IAT(__typeof__(*c->td_time_end), 0x52b3b4u);
    c->ss_enter = IAT(__typeof__(*c->ss_enter), 0x52b0f8u); c->ss_leave = IAT(__typeof__(*c->ss_leave), 0x52b0fcu);
    c->ss_cleanup = b_gq_ss_cleanup; c->sc_banks_free = b_gq_banks_free;
    c->th_resume = IAT(__typeof__(*c->th_resume), 0x52b118u); c->th_wait = IAT(__typeof__(*c->th_wait), 0x52b11cu);
    c->th_close = IAT(__typeof__(*c->th_close), 0x52b240u); c->vu_free = IAT(__typeof__(*c->vu_free), 0x52b124u);
    c->dr_eax_clean = b_gq_dr_eax; c->ld_eax_clean = b_gq_ld_eax; c->ec_env = b_gq_env;
    c->rc_empty = b_gq_rc_empty; c->rc_lists_free = b_gq_lists_free; c->re_model_free = b_gq_model_free;
    c->bk_voices_free = b_gq_voices_free; c->op_delete = b_gq_delete;
}
#undef IAT
static long g_gqdh[GQUITDEV_N];
static void rep_gquitdev(hframe *f)
{
    const uint32_t *a = f->a; (void)a;
    void *o = (void *)(uintptr_t)f->ecx;
    g_gqdh[f->h - &H[H_GQUITDEV_FIRST]]++;
    switch (f->h->va) {
    case 0x4cfa60u: gq_push(GQ_TD, f->esp); gq_platform_teardown(); gq_pop(); break;
    case 0x4c50f0u: gqd_stub_4c50f0(); break;
    case 0x4d3b20u: gqd_stub_4d3b20(); break;
    case 0x4d57b0u: gq_push(GQ_SS, f->esp); gqd_sound_stop(); gq_pop(); break;
    case 0x4d4c80u: gq_push(GQ_SC, f->esp); gqd_sound_cleanup(); gq_pop(); break;
    case 0x4edd70u: f->r_eax = gqd_thread_stop(o, a[0]); break;
    case 0x4eddd0u: f->r_eax = gqd_thread_stop_inf(o); break;
    case 0x4ee040u: gqd_vorbis_unload(); break;
    case 0x4d5d40u: gq_push(GQ_DS, f->esp); f->r_eax = gqd_ds_release(); gq_pop(); break;
    case 0x4eefe0u: gq_push(GQ_EC, f->esp); f->r_eax = gqd_eaxl_clean(o); gq_pop(); break;
    case 0x4d6480u: gq_push(GQ_LD, f->esp); f->r_eax = gqd_eaxl_dtor(o); gq_pop(); break;
    case 0x4d5c40u: f->r_eax = gqd_eax_release(o); break;
    case 0x4eca30u: gqd_bufs_free(); break;
    case 0x4f12b0u: gqd_tl_free(o); break;
    case 0x4d8ee0u: gqd_tl_free_thunk(o); break;
    case 0x4d9060u: gqd_streams_free(); break;
    case 0x4dc880u: gq_push(GQ_RC, f->esp); gqd_rc_cleanup(); gq_pop(); break;
    case 0x4dc160u: gq_push(GQ_RE, f->esp); gqd_rc_empty((int32_t)a[0]); gq_pop(); break;
    case 0x4dbba0u: gqd_rc_list_dtor(o); break;
    case 0x4d0770u: f->r_eax = gqd_input_release(); break;
    case 0x4d80b0u: f->r_eax = gqd_d3d_release(); break;
    case 0x4ee640u: f->r_eax = gqd_stream_dtor(o); break;
    case 0x4ee720u: f->r_eax = gqd_ogg_dtor(o); break;
    case 0x4eeaf0u: f->r_eax = U(gqd_ogg_vdtor(o, a[0])); break;
    case 0x4d6dd0u: case 0x4d49e0u: gq_push(GQ_BK, f->esp); gqd_bank_dtor(o); gq_pop(); break;   /* 0x4d49e0: a jmp (the same entry ESP) */
    case 0x4d6900u: gqd_voice_dtor(o); break;
    case 0x4d3440u: gqd_vfs_release(o); break;
    case 0x4eee40u: f->r_eax = (uint32_t)eaxl_init(o, (IDirectSound8 *)(uintptr_t)a[0], a[1], a[2]); break;
    case 0x4eee90u: f->r_eax = (uint32_t)eaxl_env(o, (const float *)(uintptr_t)a[0]); break;
    default: rh_fatal("rep_gquitdev: no row %08x", f->h->va);
    }
}
#undef U
