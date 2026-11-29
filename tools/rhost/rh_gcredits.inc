/* rh_gcredits.inc — included by rh_hooks.c after rh_gscript_vm.inc (endgame): src/gcredits.c — the credits roll's start
 * 0x40c0c0, its end 0x40bda0, its timer callback 0x40c070 (stdcall, pops 0x14), the ini path 0x406890 — and src/gtarec.c's
 * record.ta2 0x4420e0; plus the pacer's stopwatch read 0x4dcfc0 (src/pacer.c; its callers 0x40bfc0 / 0x491660 are ports:
 * a row for any retail caller left). Entry hooks (the timer reaches 0x40c070 by address; the rest by retail's own callers
 * when their ports are off). Contexts (GC_CR_BASE + CR_K_*, outside rh_hooks.c's GC_ enum): each row pushes its entry ESP;
 * every ported callee is called directly under the kind its own row pushes, at the entry ESP retail's call would give it:
 *   0x40c0c0 E: push ebp; and esp, ~7; sub 540h; esi edi — body B = ((E − 4) & ~7) − 0x548: 0x40bda0 at B − 4 (GC_CR_END),
 *            0x4de640 at B − 0x1C (GC_RCTEXLOAD).
 *   0x40bda0 E: SEH (0xC); sub 24Ch; ebx esi; the cookie — body E − 0x264: 0x4dc450 at E − 0x270 (GC_RCREL), 0x4c0150 at
 *            E − 0x268 (GC_SS_ACHV), 0x4420e0 E − 0x268, 0x4c72b0 E − 0x270 (GC_USP), 0x406890 E − 0x274, 0x4cbfe0 E − 0x26C,
 *            0x4cc310 / 0x4c98e0 / 0x40a2a0 E − 0x268 (GC_GI_FIRST + GI_*), 0x4084c0 E − 0x26C (GC_GQ_BASE + GQ_K_GCFG).
 *   0x40c070 E: 0x40bfc0 at E − 4 (GC_MVCRED; its tail jmp to 0x40bda0 keeps that ESP: the update's cred_end lands here).
 *   0x406890 E: esi + 2 arguments — 0x4c72b0 at E − 0x10 (GC_USP).
 *   0x4420e0 E: SEH (0xC); sub 15Ch; ebx; the cookie — every call pushes from E − 0x170: retail call gates to the File
 *            class's / 0x4c72b0's hooked entries (their rows push their own contexts), as gtarec.c's 0x441b40 does.
 * 0x40c2b0's tail jmps (GC_SS_CLEAR: its entry ESP is 0x40c0c0's) and 0x40bfc0's (GC_MVCRED) rebound here to the ports (the
 * retired gates b_ss_clear_save* / the update's old gate). Off retail's stack (the timer fires at a frame boundary from rhost's
 * Present, on the system stack, under rhost's own frames): a context there would put the callees' retail call gates on top of
 * the live port frames — cr_base moves such a chain's base 256 KiB below the running frame (nothing live there). The
 * Steam leaderboard 0x4c1230 never runs (no Steam under rhost): fatal. */
#include "gcredits.h"
#include "gtarec.h"
#define GC_CR_BASE 0x52000u
enum { CR_K_START, CR_K_END, CR_K_TICK, CR_K_INI, CR_K_TA2, CR_K_N };
static long g_crh[8], g_cre[24];
#define CR_SLOT(T, va) (*(T const volatile *)(uintptr_t)(va))
static uint32_t cr_base(uint32_t e)
{
    if (e >= RETAIL_STACK_LO) return e;
    uint32_t here;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    g_cre[23]++;
    return (here - 0x40000u) & ~15u;
}
static uint32_t cr_ctx(int kind, const char *what)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != (uint32_t)kind)
        rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return g_gc_esp[g_gc_n - 1];
}
static uint32_t cr_e(int k, const char *what) { return cr_ctx((int)(GC_CR_BASE + (uint32_t)k), what); }
static void cr_push(uint32_t kind, uint32_t esp) { gc_push((int)kind, esp); g_gi_ax[g_gc_n - 1] = 0; }
#define CR_EV(i, kind, esp, x) do { g_cre[i]++; cr_push((kind), (esp)); x; gc_pop(); } while (0)
#define CR_EX(i, kind, esp, x) ({ g_cre[i]++; cr_push((kind), (esp)); __typeof__(x) r_ = (x); gc_pop(); r_; })
/* 0x40c0c0 */
static uint32_t cr_st_body(void) { return ((cr_e(CR_K_START, "0x40c0c0's callees") - 4u) & ~7u) - 0x548u; }
static void b_cr_st_end(void) { CR_EV(0, GC_CR_BASE + CR_K_END, cr_st_body() - 4u, credits_end()); }                     /* 0x40c0e5 */
static IDirect3DTexture9 *b_cr_st_tex(const char *n, uint32_t fmt, uint32_t mips, int32_t keep, rc_texinfo *i, uint32_t pool)
{ return CR_EX(1, GC_RCTEXLOAD, cr_st_body() - 0x1cu, rc_tex_load(n, fmt, mips, keep, i, pool)); }                       /* 0x40c102 */
static MMRESULT WINAPI b_cr_caps(LPTIMECAPS tc, UINT n) { return CR_SLOT(__typeof__(g_gcredits_calls.st_caps), 0x52b3b0u)(tc, n); }
static MMRESULT WINAPI b_cr_begin(UINT ms) { return CR_SLOT(__typeof__(g_gcredits_calls.st_begin), 0x52b3acu)(ms); }
static MMRESULT WINAPI b_cr_event(UINT d, UINT r, LPTIMECALLBACK cb, DWORD_PTR u, UINT fl)
{ return CR_SLOT(__typeof__(g_gcredits_calls.st_event), 0x52b3a8u)(d, r, cb, u, fl); }
/* 0x40bda0 */
#define CR_END(d) (cr_e(CR_K_END, "0x40bda0's callees") - (d))
static MMRESULT WINAPI b_cr_kill(UINT id) { return CR_SLOT(__typeof__(g_gcredits_calls.en_kill), 0x52b3a0u)(id); }
static MMRESULT WINAPI b_cr_endp(UINT ms) { return CR_SLOT(__typeof__(g_gcredits_calls.en_end), 0x52b3b4u)(ms); }
static DWORD WINAPI b_cr_sleep(DWORD ms, BOOL al) { return CR_SLOT(__typeof__(g_gcredits_calls.en_sleep), 0x52b20cu)(ms, al); }
static void b_cr_rel(void *r, int32_t l) { CR_EV(2, GC_RCREL, CR_END(0x270u), rc_release(r, l)); }                       /* 0x40be3b */
static void b_cr_achv(void) { CR_EV(3, GC_SS_ACHV, CR_END(0x268u), achv_rank()); }                                      /* 0x40bebc */
static void b_cr_lb(void *lb, uint32_t ms, int32_t *z) { rh_fatal("credits: Steam's leaderboard upload (0x4c1230) under rhost"); }
static void b_cr_ta2(void) { CR_EV(4, GC_CR_BASE + CR_K_TA2, CR_END(0x268u), ta2_records_save()); }                    /* 0x40bf26 */
static int32_t b_cr_usp(char *o, uint8_t h) { return CR_EX(5, GC_USP, CR_END(0x270u), user_save_path(o, h)); }          /* 0x40bf3b */
static char *b_cr_ini(char *o) { return CR_EX(6, GC_CR_BASE + CR_K_INI, CR_END(0x274u), ini_path(o)); }                  /* 0x40bf45 */
static cini *b_cr_gi_init(cini *f, const char *p) { return CR_EX(7, GC_GI_FIRST + GI_INIT, CR_END(0x26cu), gini_init(f, p)); }
static int32_t b_cr_gi_load(cini *f) { return CR_EX(8, GC_GI_FIRST + GI_LOAD, CR_END(0x268u), gini_load(f)); }
static void b_cr_gcfg(cini *f) { CR_EV(9, GC_GQ_BASE + GQ_K_GCFG, CR_END(0x26cu), gq_cfg_game(f)); }                    /* 0x40bf70 */
static int32_t b_cr_gi_save(cini *f) { return CR_EX(10, GC_GI_FIRST + GI_SAVE, CR_END(0x268u), gini_save(f)); }
static void b_cr_gi_free(cini *f) { CR_EV(11, GC_GI_FIRST + GI_FREE, CR_END(0x268u), gini_free(f)); }
/* 0x40c070 */
static void b_cr_tk_update(void) { CR_EV(12, GC_MVCRED, cr_e(CR_K_TICK, "0x40c070's update") - 4u, credits_update()); }  /* 0x40c080 */
/* 0x406890 */
static int32_t b_cr_ip_usp(char *o, uint8_t h) { return CR_EX(13, GC_USP, cr_e(CR_K_INI, "0x406890's path") - 0x10u, user_save_path(o, h)); }
/* the update's tail jmp 0x40c063 → 0x40bda0 (gmovie.c cred_end): 0x40bfc0's entry ESP */
static void b_cr_upd_end(void) { CR_EV(14, GC_CR_BASE + CR_K_END, cr_base(cr_ctx(GC_MVCRED, "0x40c063 → 0x40bda0")), credits_end()); }
/* 0x40c2b0's tail jmps 0x40c2e4 / 0x40c2fa / 0x40c30e / 0x40c324 → 0x40c0c0 (gscr_sys.c clear_save): 0x40c2b0's entry ESP */
static uint32_t b_cr_clear_start(void)
{ return CR_EX(15, GC_CR_BASE + CR_K_START, cr_base(cr_ctx(GC_SS_CLEAR, "0x40c2b0 → 0x40c0c0")), (uint32_t)credits_start()); }
/* 0x4420e0's gates (gtarec.c ta2_*): from E − 0x170 */
static uint32_t cr_ta2_sp(const char *what) { g_cre[16]++; return cr_e(CR_K_TA2, what) - 0x170u; }
static int32_t b_cr_ta2_path(char *o, uint8_t h) { const uint32_t a[2] = { A(o), h }; return (int32_t)gate_call(0x4c72b0u, cr_ta2_sp("0x44223f → 0x4c72b0"), 0, a, 2); }
static int32_t b_cr_ta2_create(gfile *f, const char *p, uint32_t at)
{ const uint32_t a[2] = { A(p), at }; return (int32_t)gate_call(0x4c1870u, cr_ta2_sp("0x4422ae → 0x4c1870"), A(f), a, 2); }
static int32_t b_cr_ta2_write(gfile *f, const void *b, uint32_t n, uint32_t *d)
{ const uint32_t a[3] = { A(b), n, A(d) }; return (int32_t)gate_call(0x4c1ba0u, cr_ta2_sp("0x44239b → 0x4c1ba0"), A(f), a, 3); }
static uint32_t b_cr_ta2_dtor(gfile *f) { return gate_call(0x4c1da0u, cr_ta2_sp("0x4423af → 0x4c1da0"), A(f), NULL, 0); }
static void gcredits_bind(void)
{
#define GV(T, va) ((T)(uintptr_t)(va))
    g_gcredits = (gcredits_refs){ GV(uint32_t *, 0x56ef1cu), GV(int32_t *, 0x56ef14u), GV(TIMECAPS *, 0x56ef0cu),
                                  GV(uint8_t *, 0x56eed0u), GV(uint8_t *, 0x56eed1u), GV(IDirect3DTexture9 **, 0x56eed4u),
                                  GV(uint32_t *, 0x5777acu), GV(uint32_t *, 0x577794u), GV(void *const *, 0x5b955cu),
                                  GV(const uint8_t *, 0x56ed8cu) };
    g_gcredits_calls = (gcredits_calls){
        b_cr_st_end, b_cr_st_tex, b_cr_caps, b_cr_begin, b_cr_event, GV(LPTIMECALLBACK, 0x40c070u),
        b_cr_kill, b_cr_endp, b_cr_sleep, b_cr_rel, b_cr_achv, b_cr_lb, b_cr_ta2, b_cr_usp, b_cr_ini,
        b_cr_gi_init, b_cr_gi_load, b_cr_gcfg, b_cr_gi_save, b_cr_gi_free,
        b_cr_tk_update,
        b_cr_ip_usp,
    };
    /* gtarec.c's record.ta2 (gplatform_bind's compound literals left these zero) */
    g_gtarec.ta2 = GV(const uint32_t *, 0x5777acu);
    g_gtarec_calls.ta2_path = b_cr_ta2_path;
    g_gtarec_calls.ta2_create = b_cr_ta2_create;
    g_gtarec_calls.ta2_write = b_cr_ta2_write;
    g_gtarec_calls.ta2_dtor = b_cr_ta2_dtor;
    g_gtarec_calls.ta2_msgbox = CR_SLOT(__typeof__(g_gtarec_calls.ta2_msgbox), 0x52b308u);
    /* the ported callers' retired gates (rh_gmovie.inc's 0x40c063, rh_gscra.inc's 0x40c2b0 tail jmps) */
    g_gmovie_calls.cred_end = b_cr_upd_end;
    for (int i = 0; i < 4; i++) g_gscr_sys_calls.clear_save[i] = b_cr_clear_start;
#undef GV
}
static void rep_gcredits(hframe *f)
{
    const uint32_t *a = f->a;
    g_crh[f->h - &H[H_CR_FIRST]]++;
    switch (f->h - H) {
    case H_CR_START: CR_EV(17, GC_CR_BASE + CR_K_START, cr_base(f->esp), f->r_eax = (uint32_t)credits_start()); break;
    case H_CR_END: CR_EV(18, GC_CR_BASE + CR_K_END, cr_base(f->esp), credits_end()); break;
    case H_CR_TICK: CR_EV(19, GC_CR_BASE + CR_K_TICK, cr_base(f->esp), credits_tick(a[0], a[1], a[2], a[3], a[4])); break;
    case H_CR_INI: CR_EV(20, GC_CR_BASE + CR_K_INI, cr_base(f->esp), f->r_eax = A(ini_path((char *)(uintptr_t)a[0]))); break;
    case H_CR_TA2: CR_EV(21, GC_CR_BASE + CR_K_TA2, cr_base(f->esp), ta2_records_save()); break;
    case H_CR_PACER: f->r_eax = pacer_elapsed_ms(); break;
    default: rh_fatal("rep_gcredits: no row %08x", f->h->va);
    }
}
static void gcredits_note(void)
{
    long any = 0;
    for (int i = 0; i < 8; i++) any |= g_crh[i];
    for (int i = 0; i < 24; i++) any |= g_cre[i];
    if (!any) return;
    rh_log("hook-note credits: rows start %ld end %ld tick %ld ini %ld ta2 %ld pacer %ld; edges", g_crh[0], g_crh[1], g_crh[2],
           g_crh[3], g_crh[4], g_crh[5]);
    for (int i = 0; i < 24; i++) if (g_cre[i]) rh_log(" %d:%ld", i, g_cre[i]);
    rh_log("\n");
}
#undef CR_SLOT
#undef CR_EV
#undef CR_EX
#undef CR_END
