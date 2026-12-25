/* rhost — in-process retail host for Ys VI (ys6_win_dx9.exe).
 * Runs the user's own retail exe inside this process, deterministically: one virtual clock
 * advanced per Present, fixed-address heap/stacks/objects, the sound thread as a fiber
 * scheduled at frame boundaries, scripted input through a fake DirectInput8 keyboard, a
 * virtual-cursor fake DirectSound8, hermetic file overlay. Modeled on openrecet /
 * OpenSummoners tools/rhost (2026-10-13/14 methodology). See README.md. */
#pragma once
#include "retail_map.h"
#include "ed.h"
#include <stdarg.h>

#define G32(va) (*(volatile uint32_t *)(uintptr_t)(va))
#define G16(va) (*(volatile uint16_t *)(uintptr_t)(va))
#define G8(va)  (*(volatile uint8_t *)(uintptr_t)(va))

/* retail image layout, set from the PE headers at map time (rhost.c) */
extern uint32_t RT_TEXT_LO, RT_TEXT_SZ, RT_DATA_LO, RT_DATA_HI;
#define RT_IMG_LO 0x400000u
extern uint32_t RT_IMG_HI;

/* ---- per-edition engine VAs (rhost.c: g_ed); 0 = unknown/unsupported ---- */
typedef struct {
    const char *tag;            /* "dx9", ... */
    uint32_t image_size;        /* SizeOfImage — the identity check */
    uint32_t entry;             /* AddressOfEntryPoint VA */
    uint32_t d3d_slot;          /* DAT_ IDirect3D9* */
    uint32_t device_slot;       /* DAT_ IDirect3DDevice9* */
    uint32_t hwnd_slot[2];      /* DAT_ game HWND copies (kernel handle values: always masked) */
    uint32_t fps_frames;        /* DAT_ Presents this second (FUN_004dd060 FPS counter) */
    uint32_t mt_index;          /* DAT_ CRandom (MT, N=351) index — status line */
    uint32_t mt_state;          /* DAT_ CRandom state block */
} rh_edition_t;
extern const rh_edition_t *g_ed;

typedef struct {
    const char *exe, *gamedir, *rundir, *edition;
    uint32_t frames;            /* stop after this many Presents (0 = trace end + tail) */
    const char *trace;          /* input trace (.jsonl: {"frame":N,"keys":[DIK..]} levels) */
    const char *record;         /* realtime human play: write a flat trace */
    uint32_t dump_at[16]; int n_dump;
    uint32_t shot_at[64]; int n_shot; uint32_t shot_every, shot_from;
    uint32_t draw_near;         /* --draw-near N: drawing reaches the device only in the N frames before a --shot-at (0 = always): rh_draw_near */
    uint32_t hash_every;        /* log state hash every N frames (0 = only at end) */
    uint64_t expect_sem; int has_expect_sem;   /* --expect-sem H: the end's state_sem ≠ H ⇒ state_mismatch.rhs (a flake's dump) */
    uint32_t log_every;         /* status line every N frames */
    uint32_t tail;              /* frames after the last trace entry */
    int realtime;               /* pace Presents at 60 Hz wall clock (human play) */
    int quiet;                  /* window off-screen, never activated, no taskbar button */
    int audible;                /* real DirectSound output (default: only in --record) */
    int silent;                 /* force audible off (also in --record) */
    int no_arena, no_overlay, no_fiber, no_d3dpx, no_uninit;
    int d3d_stream;             /* per-frame D3D call-stream hashes → d3d_stream.txt (rh_d3dpx.c) */
    int d3d_log; uint32_t d3d_log_lo, d3d_log_hi;   /* text log of every D3D call in these frames → d3d_log.txt */
    int log_files, log_heap, log_ext, log_sound, log_input, log_thread;
    int dev_census;                  /* --dev-census: count every IAT call per slot (rh_scrub.c) */
    int d3d_probe;                   /* --d3d-probe: the real D3D9's answers → d3d_probe.txt (rh_d3dprobe.c) */
    int headless;                    /* --headless: the fake Direct3D 9 (rh_dev.c) under the proxies */
    int fake_movie;                  /* --fake-movie: the headless movies on a real device too (wine: no MPEG-1 decoder) */
    int no_coro;                     /* --no-coro: the boundary work on the system stack inside Present (old) */
    int serve, serve_port, serve_idle; uint32_t serve_until;   /* --serve PORT [--serve-idle S] [--serve-until F] (rh_serve.c) */
    const char *snap_test;           /* --snap-test A:B[:K] (rh_snap.c) */
    const char *coverage;
    int api_log;                     /* --api-log: the calls into Windows and their arguments → api.txt (rh_api.c) */
    int live;                   /* the product (-DRH_PRODUCT, rh_product.c): the real platform — real clock, input, sound,
                                 * files, threads' sleeps, CPUID, window messages; none of the determinism layers installed */
    int standalone;             /* --standalone: retail's DATA only (code INT3 + entry thunks into the hooks); rh_sa.c */
    int survey;                 /* --standalone-survey: full image, every unhooked entry of --funcs traps (rh_sa.c) */
    const char *funcs;          /* --funcs FILE: IDA's function entries ("va size" lines; rhost.py writes it) */
    uint32_t survey_cap;        /* --survey-cap N: entries counted per function before its trap is left off (default 1000) */
    uint32_t stall_ms;
    const char *hooks;          /* hook spec, see rh_hooks.c */
    const char *perturb;        /* --perturb FILE (tools/rhost/perturb.py writes it): rh_perturb.c */
    uint32_t watch[16]; int n_watch;   /* dwords appended to each status line */
    uint32_t qpf;               /* virtual QueryPerformanceFrequency (a multiple of 60) */
    uint32_t stall_wall_ms;     /* watchdog: no Present for this long (wall) → RESULT status=stalled */
    uint32_t trap_max;          /* --trap: log the first N hits (default 50) */
    uint32_t scrub_kb;          /* system stack for external calls (0 = off) */
    uint32_t stack_fill;        /* experiment: the per-Present dead-stack scrub writes this word, not 0 */
    uint32_t slow_ms;           /* experiment: sleep this long at every Present (wall-clock leaks) */
    const char *cmdline_hex;    /* --cmdline-hex HEX: the game's own command line (GetCommandLineA; bytes in hex), else
                                 * "\"<gamedir>\\ys6_win_dx9.exe\"" (scenarios: a trace's {"cmdline": …} header) */
    uint32_t acp;               /* --acp N: the ANSI code page retail sees (GetACP / GetOEMCP, CP_ACP conversions, the
                                 * overlay's A paths → W; rh_files.c); 0 = the box's own (every run before 2026-11-30) */
    const char *user_hex;       /* --user-hex HEX: the Windows user name (UTF-16LE in hex): GetUserNameA (in --acp), the
                                 * known folder's path <game>\appdata\<name> (scenarios: a trace's {"user": …} header) */
    uint32_t profile_here;      /* --profile-here: common.ini UserProfileHere=1 — the staged profile (appdata\FALCOM\ys6_win)
                                 * moved to user\<name>\ at start and back at the end (rh_files.c; a trace's {"common"}) */
    const char *missing[16]; int n_missing;   /* --missing REL (repeatable): a game file absent for this run — opens, attribute
                                 * queries and LoadLibraryA of it fail as on an install without it (rh_files.c; a trace's
                                 * {"missing": [...]}: the RuntimeError path, PORT-DEBT rterror-report) */
    uint32_t sstp_host;         /* --sstp-host: a virtual SSTP host (ukagaka mascot) — the mutex "sakura" exists and WSOCK32's
                                 * socket calls to 127.0.0.1:9801 reach rhost, which keeps what is sent (<rundir>\outbox\
                                 * sstp.txt) and answers "SSTP/1.4 200 OK" (rh_handles.c; a trace's {"sstp_host": true}) */
    uint32_t crtcheck;          /* --crtcheck N: rh_crt.c (the port's CRT math vs retail's, N random inputs per kind) at
                                 * the first Present, then the run ends; 0 = off */
    int cpu_probe, cpu_emulate; /* --cpu-probe: record the host's CPU-dependent answers (rh_cpu.c), then end; --cpu-emulate:
                                 * patch D3DX's approximation sites even on the reference CPU */
    int log_locale;             /* --log-locale: record the box's GetLocaleInfo answers (rh_locale.c) */
    const char *glyphs;         /* --glyphs FILE: GDI's answers from a recording of the reference machine (rh_glyph.c) */
    const char *glyph_record, *glyph_scales, *glyph_fonts;   /* --glyph-record NAME [--glyph-scales V,..] [--glyph-fonts H:W,..] */
} rh_opts_t;

extern rh_opts_t O;
extern volatile uint32_t g_frame;      /* Presents completed */
extern FILE *g_log;
void rh_log(const char *fmt, ...);
#ifdef RH_PRODUCT
#define rh_api_inner(f) (f)
#define rh_api_vtbl(i, v, a, n) ((void)0)
#define rh_api_table(i, v, a, n) ((void)0)
#else
void rh_api_install(void), rh_api_dump(void), *rh_api_inner(void *f), rh_api_vtbl(const char *iface, void **vt, const char *args, const char *names),
     rh_api_table(const char *iface, void **vt, const uint8_t *nargs, int n);
#endif
void rh_cpu_pin(void), rh_cpu_probe(void);   /* rh_cpu.c: instructions that differ between CPU vendors */
/* rh_locale.c: the reference machine's GetLocaleInfo answers */
extern uint32_t g_locale_miss;
void rh_locale_install(void);
/* rh_glyph.c: the reference machine's glyphs */
extern uint32_t g_glyph_miss, g_glyph_hit;
void rh_glyph_open(void), rh_glyph_close(void);
void rh_glyph_font(HFONT f, int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q,
                   DWORD pf, const char *face);
#ifdef DE_GAME_YSF
void rh_glyph_font_w(HFONT f, int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD so, DWORD cs, DWORD op, DWORD cp, DWORD q,
                     DWORD pf, const wchar_t *face);
#endif
int rh_glyph_outline(HDC dc, UINT c, UINT fmt, GLYPHMETRICS *gm, DWORD n, void *buf, const MAT2 *m, DWORD *ret);
int rh_glyph_text_metrics(HDC dc, TEXTMETRICA *tm);
void rh_fatal(const char *fmt, ...);
void rh_outbox(const char *name, const void *data, size_t n);   /* <rundir>\outbox\name += data (rhost.c) */
void rh_finish(const char *why);   /* end the run now: hash, dumps, RESULT, ExitProcess */
void rh_post_keydown(int vk, int scan);   /* a numpad digit's / F1's press → WM_KEYDOWN to the game window */
int rh_trace_numlock(void);                /* the trace's {"numlock": 1} header (0: NumLock off) */
int rh_post_known(const char *name);       /* a {"post": NAME}'s number, −1 */
const char *rh_trace_running(void);        /* {"running": "window" | "iconic" | "mutex"}: another instance; "" = none */
int rh_trace_msgbox(void);                 /* what MessageBoxA answers: {"msgbox": N}, default IDOK */
void rh_trace_pokes(uint32_t frame);       /* the trace's {"poke"} lines due after that frame's Present */
uint64_t rh_trace_time(uint32_t frame, uint32_t rate);   /* `frame` Presents' time in units of 1/rate s: 60 a second, or the trace's {"fps"} */
int rh_trace_post(uint32_t frame);         /* the next post due after that frame's Present, −1 */
void rh_post_snapshot_keyup(void);   /* the trace's Print Screen release → WM_KEYUP VK_SNAPSHOT to the game window */
int rh_config_shot(void);            /* rh_handles.c: `config.exe -s` emulated (the screenshot's PNG writer) */
void iat_override(const char *name, void *fn);
int  iat_try(const char *name, void *fn);
void *iat_lookup(const char *name);
void *iat_override_ord(const char *dll, int ord, void *fn);
int  redirect_calls(uint32_t va, void *hook);
int  rh_uninit_install(int reserve);   /* reserve: the standalone — the stub room only, nothing patched */
int  redirect_calls_chain(uint32_t va, void *hook);
int redirect_jumps(uint32_t va, void *hook);   /* E9 tail calls to va (hooks with .tail) */
void *rh_fixed_alloc(size_t n);   /* host objects retail may point at: fixed VA (0x5f080000..) */
void *rh_fixed_code(const void *code, size_t n);   /* host CODE retail may point at: the fixed stub page */
void rh_patch_vtbl(void *obj, int slot, void *fn, void **orig);

/* ---- the virtual clock (rhost.c): one tick = one Present = exactly 1/60 s ---- */
uint64_t rh_vqpc(void);            /* virtual QueryPerformanceCounter */
uint32_t rh_vms(void);             /* virtual milliseconds (timeGetTime/GetTickCount) */
void rh_clock_save(uint32_t s[4]);
void rh_clock_restore(const uint32_t s[4]);

/* rh_heap.c */
int  rh_heap_init(void);
void rh_heap_install(void);
int  rh_heap_ranges(uint32_t (*out)[2], int max);
void rh_heap_stats(char *buf, size_t n);
int  rh_is_det_addr(uint32_t v);
void *rh_heap_meta_save(void);
void rh_heap_meta_restore(void *m);
void rh_heap_meta_free(void *m);

/* rh_files.c */
void rh_files_install(void);
const char *rh_files_resolve(const char *path, int want_write, char *out, size_t n);
const char *rh_files_appdata(void);   /* the fake roaming AppData dir (inside the game dir) */

/* rh_d3dpx.c — Direct3D 9 COM proxies at fixed addresses */
int  rh_d3dpx_reserve(void);
void rh_d3dpx_install(void);
void *rh_d3dpx_device(void *real);
void *rh_d3dpx_d3d(void *real);
uint32_t rh_d3dpx_retail_esp(void);
void rh_d3dpx_report(void);
uint64_t rh_d3dpx_stream_hash(void);

/* rh_movie.c — retail's movies without a clock */
void rh_movie_install(void);
void rh_movie_report(void);

/* rh_gdi.c — fake GDI handle numbering */
void rh_gdi_install(void);
void *rh_gdi_real(void *h);

/* rh_handles.c */
void rh_handles_install(void);
HANDLE rh_handle_fake(HANDLE real);   /* register a real handle, get the fake retail sees */

/* rh_state.c */
typedef struct { uint64_t full, semantic; uint32_t masked, ranges, bytes; } rh_hash_t;
void rh_state_hash(rh_hash_t *h);
void rh_state_blocks_log(void);           /* the end's per-block semantic hashes (STATE-BLOCKS lines) */
int  rh_state_dump(const char *path);
void rh_state_volatile_add(uint32_t va);
void rh_state_ext_report(void);
int  rh_shadow_begin(void);
int  rh_shadow_end(const char *name, void (*port)(void *), void *ctx, char *why, size_t whyn);

/* rh_trace.c — input script / recorder (DIK scancode levels per frame; the virtual pad's levels) */
typedef struct { int32_t axis[8]; uint32_t pov[4]; uint8_t btn[32]; } rh_padstate;   /* X Y Z Rx Ry Rz S0 S1 in −1024..1024 */
typedef struct { int count, axes, ff, buttons, povs, driven; } rh_padcfg;
void rh_trace_init(void);
const rh_padcfg *rh_trace_gamepad(void);              /* NULL: the trace declares no pad */
const rh_padstate *rh_trace_pad(uint32_t frame);
void rh_padstate_neutral(rh_padstate *s);
const uint8_t *rh_trace_keys(uint32_t frame);
uint32_t rh_trace_devlost(uint32_t frame);
uint32_t rh_trace_blur(uint32_t frame);
typedef struct { int32_t x, y, wheel; uint8_t btn[4]; } rh_mouse;
const rh_mouse *rh_trace_mouse(uint32_t frame);       /* NULL: the trace has no mouse (the fixed one) */
const rh_mouse *rh_dinput_mouse(void);                /* the mouse latched for the running frame (NULL: none) */
void rh_post_wheel(int32_t notches);               /* a {"blur": K} line after this frame's Present: K */            /* a {"device_lost": K} line after this frame's Present: K */
void rh_d3d_snapreg(void);
uint32_t rh_trace_last_frame(void);
void rh_trace_record(uint32_t frame, const uint8_t keys[256]);
void rh_trace_finish(void);
const char *rh_trace_status(void);

/* rh_files.c — the virtual user name / code page */
const wchar_t *rh_user_w(void);     /* NULL: none set (the user is "rhost", ASCII) */
void rh_files_finish(void);         /* the run's end: the profile moved back where rhost.py fetches it */
/* rh_dinput.c — fake DirectInput8 (keyboard fed by rh_trace; a virtual game pad only when the trace declares one) */
void rh_dinput_install(void);
void rh_dinput_frame(uint32_t frame);
void rh_dinput_report(void);

/* rh_sound.c — fake DirectSound8 on the virtual clock (silent unless --audible) */
int  rh_sound_reserve(void);        /* at startup: the fixed buffer pool */
void rh_sound_install(void);
void rh_sound_report(void);

/* rh_thread.c — retail threads as fibers, timer callbacks, sleeps/waits */
void rh_thread_install(void);
void rh_thread_frame(void);          /* frame boundary: due timers, then each runnable fiber once */
void rh_thread_report(void);
int  rh_in_retail_fiber(void);       /* 1 while a retail worker fiber runs */

/* rh_d3d.c — Direct3D 9: device hooks, Present = the frame boundary, back-buffer shots */
void rh_d3d_install(void (*on_present)(void));
void rh_shot(const char *tag);
int rh_draw_near(void);     /* rh_d3dpx.c */
uint32_t rh_d3d_create_flags(void);

/* rh_scrub.c — external calls on a system stack */
void rh_scrub_iat(void);
long rh_scrub_thunks(void);
void rh_scrub_census(void);
/* rh_dev.c — --headless */
#define RH_DEV_LO 0xD0000000u   /* 576 MB: leg-04b's Leav (Brillante's upgrade) exhausted 192 MB — ~745 live textures + the window's frames */
#define RH_DEV_HI 0xF4000000u
int rh_dev_reserve(void);
void *rh_dev_d3d_create(unsigned sdk);
uint32_t *rh_dev_px_slot(void *o);
int rh_dev_is_fake(const void *o);
uint32_t rh_dev_ref_mode_count(uint32_t ad, uint32_t f);        /* the reference machine's adapter answers (rh_dev_ref.h) */
long rh_dev_ref_enum_mode(uint32_t ad, uint32_t f, uint32_t m, void *o);
long rh_dev_ref_display_mode(uint32_t ad, void *o);
int rh_dev_range(uint32_t *lo, uint32_t *hi);
void rh_dev_committed_hook(uint32_t lo, uint32_t hi);
void rh_dev_report(void);
/* rh_snap.c — savestates (--headless) */
void rh_snap_register(const char *name, void *p, size_t n);
void rh_snap_module(const char *name, void *(*save)(void), void (*restore)(const void *), void (*release)(void *));
void rh_snap_install(void);
void rh_snap_selftest(void);
const char *rh_snap_test_status(void);
int rh_snap_anchor(void); int rh_snap_take(void); int rh_snap_restore(int id); void rh_snap_free(int id);
void rh_snap_touch(const void *p, size_t n);
unsigned long rh_ww(void);                                  /* MEM_WRITE_WATCH for the tracked regions while functions are shadowed, else 0 */
int rh_snap_take_mem(void); int rh_snap_restore_mem(int id); int rh_snap_live(void);   /* mid-call: without the stacks / fibers / hook frames */
void rh_snap_host_diff(int id, void (*cb)(const char *name, void *u), void *u);
void rh_snap_stats(char *b, size_t n);
void rh_snap_trim(void);
void *rh_xmalloc(size_t n); void *rh_xcalloc(size_t n, size_t sz); void *rh_xrealloc(void *p, size_t n);   /* rh_fatal with the free address space, never NULL */
int rh_snap_frame(int id); int rh_snap_anchored(void); uint32_t rh_snap_dirty(void);
long rh_snap_diff(int id, uint32_t lo, uint32_t hi, void (*cb)(uint32_t va, uint32_t was, uint32_t now, void *u), void *u);
int rh_snap_mark(int id);   /* pin savestate ID as the mark (0: none): kept across re-anchors, diffable only */
long rh_snap_diff_mark(uint32_t lo, uint32_t hi, void (*cb)(uint32_t va, uint32_t was, uint32_t now, void *u), void *u);
/* rh_serve.c */
int rh_serve_owns_input(void);
extern volatile long rh_serve_waiting;
void rh_dinput_set(uint32_t frame, const uint8_t keys[256]);
int rh_trace_done(uint32_t frame);
uint64_t rh_d3dpx_stream_hash(void);
int rh_heap_ranges(uint32_t (*out)[2], int max);
void *rh_heap_meta_save(void); void rh_heap_meta_restore(void *p); void rh_heap_meta_free(void *p); void rh_heap_snap_restore(const void *p);
void rh_snap_committed(uint32_t lo, uint32_t hi); void rh_snap_decommitted(uint32_t lo, uint32_t hi);
void rh_d3dprobe_d3d(void *d3d);
void rh_d3dprobe_dev(void *dev);
void rh_d3dprobe_tex(void *tex);
void rh_d3dprobe_pitch(int kind, uint32_t fmt, uint32_t w, uint32_t h, uint32_t lv, uint32_t pool, int32_t pitch);
void rh_scrub_here(void);
void rh_scrub_after_install(void);
long rh_scrub_after_calls(void);
void rh_scrub_before_install(void);
void rh_scrub_gate(uint32_t hi);
long rh_scrub_gate_calls(void);
uint64_t rh_scrub_pages(void);

/* rh_hooks.c */
void rh_hooks_install(void);
void rh_hooks_late(void);             /* Felghana (ysf/hooks.c): binds, after every IAT wrapper */
/* rh_sa.c — --standalone / --standalone-survey */
void rh_sa_thunk(uint32_t va, void *to, const char *name);   /* a 5-byte jmp at a hooked entry (standalone, survey) */
void rh_sa_thunks_done(void);
void rh_sa_install(const char *exe_abs, const void *img); /* after every patch: standalone = seal + audit + the trap; survey = arm */
void rh_sa_gate(uint32_t fn, uint32_t site);              /* a retail call gate fired: count (target, host site) */
void rh_sa_report(void);
extern int rh_sa_counting;                                 /* --standalone / --standalone-survey: gates are counted */
/* every retail call gate variant (rh_hooks.c gate_call & co, noinline) notes its target and its caller's site */
void rh_cpuid_ref(uint32_t leaf, uint32_t out[4]);   /* rhost.c: the reference machine's CPUID (rh_gcpu.inc) */
#define RH_GATE_NOTE(fn) do { if (rh_sa_counting) rh_sa_gate((fn), (uint32_t)(uintptr_t)__builtin_return_address(0)); } while (0)
void rh_hooks_report(void);
/* rh_product.c — the product exe only (-DRH_PRODUCT): find + verify the user's ys6_win_dx9.exe, the live platform's few
 * overrides, the user-facing errors */
void rh_product_paths(int argc, char **argv);       /* O.exe / O.gamedir / O.rundir from the args, the ini, the exe's folder */
void rh_product_verify(const char *exe_abs);        /* the exe's sha256 = the supported build, else a message box + exit */
void rh_product_install(void);                      /* the live platform's IAT overrides (after the map) */
void rh_product_error(const char *text);            /* a message box (the log has the details) */
/* rh_perturb.c — the port vs retail on altered states (`--hook perturb:NAME --perturb FILE`) */
typedef struct {
    const char *name; uint32_t va, retail;   /* the function; where its body starts (past a hook's patch) */
    uint32_t reg[7], esp;                    /* eax ecx edx ebx esi edi ebp at the entry; ESP → the return address */
    uint32_t pops; int fret;
    int decl;                                /* the row declares its results (Felghana): the register `out`, its bits, edx's, `nstk` stack arguments */
    int out, nstk; uint32_t mask, edx_mask; const uint8_t *fpu;   /* fpu: the entry's x87 state as an fnsave image (NULL: still loaded) */
    void (*port)(void *ctx, uint32_t out[2], double *st0); void *ctx;   /* the port as a replaced call runs it; out[0] untouched = void */
    volatile uint32_t *hook_top;
    uint32_t *in[7];                         /* where port() finds those registers (NULL: they are not changed) */
} rh_pt_call;
extern int rh_pt_on; extern volatile int rh_pt_active; extern volatile int rh_pt_run __asm__("_rh_pt_run");
void rh_pt_install(const char *file); void rh_pt_report(void);
int rh_pt_wants(uint32_t va, uint32_t esp); void rh_pt_call_hook(const rh_pt_call *c); int rh_pt_steal(uint32_t va); int rh_pt_knows(uint32_t va);
void rh_pt_abort(const char *why);           /* an attempt is running: it ends here (no return); else nothing */
void rh_pt_commit(uint32_t n);
/* rh_crt.c */
uint64_t crt_check_run(void (*log)(const char *fmt, ...), uint32_t nrand, int *(*retail_errno)(void));   /* → mismatches */
