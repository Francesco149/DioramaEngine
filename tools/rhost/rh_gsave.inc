/* rh_gsave.inc — included by rh_hooks.c after rh_gboss.inc: the save files (src/gsave.c) — the delete 0x43c2c0, the save
 * 0x43c3d0, the summary read 0x43c740 (frame aligned to 8), the load 0x43ca80, the new game's reset 0x42f400, the CRC-32
 * 0x4e4f60 / 0x4e4ff0 / 0x4e5030, the seed draw 0x4e5a30. Entry hooks (the menus' gates, the title's calls enter them).
 * Retail gates (depths: tools/ida/spdelta.py with the clouds' vtable calls' pops given): the save directory 0x4c72b0, the
 * File class (create 0x4c1870, open 0x4c18f0, read 0x4c1aa0, write 0x4c1ba0, close 0x4c1da0) — 18 scrub-before sites; the
 * Win32 calls (GetLocalTime, DeleteFileA, MessageBoxA) through retail's imports (rhost's IAT thunks switch stacks); the
 * clouds (Steam 0x5b9558, Galaxy 0x5b9554) are whited out under rhost: their calls are fatal. The load's "Data is corrupt."
 * dialog layout is the port's under GC_DLGLAYOUT. */
#include "gsave.h"

enum { SV_DELPATH, SV_SVPATH, SV_CREATE, SV_WRITE, SV_SVCLOSE, SV_INPATH, SV_INOPEN, SV_INCLOSE0, SV_INREAD, SV_INCLOSEB, SV_INCLOSE,
       SV_LDPATH, SV_LDOPEN, SV_LDCLOSE0, SV_LDREAD, SV_LDCLOSEB, SV_LDCLOSE, SV_N };
static const struct { int kind; uint32_t depth, fn, mask; uint8_t n; const char *what; } SV_SITE[SV_N] = {
    [SV_DELPATH]  = { GC_SVDEL, 0x114, 0x4c72b0u, 0, 2, "0x43c367 → 0x4c72b0" },
    [SV_SVPATH]   = { GC_SVSAVE, 0x148, 0x4c72b0u, 0, 2, "0x43c671 → 0x4c72b0" },
    [SV_CREATE]   = { GC_SVSAVE, 0x148, 0x4c1870u, 0, 2, "0x43c6db → 0x4c1870" },
    [SV_WRITE]    = { GC_SVSAVE, 0x14c, 0x4c1ba0u, 0, 3, "0x43c6f1 → 0x4c1ba0" },
    [SV_SVCLOSE]  = { GC_SVSAVE, 0x140, 0x4c1da0u, 0, 0, "0x43c707 → 0x4c1da0" },
    [SV_INPATH]   = { GC_SVINFO, 0x224, 0x4c72b0u, ~7u, 2, "0x43c7b5 → 0x4c72b0" },
    [SV_INOPEN]   = { GC_SVINFO, 0x20c, 0x4c18f0u, ~7u, 2, "0x43c8ff → 0x4c18f0" },
    [SV_INCLOSE0] = { GC_SVINFO, 0x204, 0x4c1da0u, ~7u, 0, "0x43c93c → 0x4c1da0" },
    [SV_INREAD]   = { GC_SVINFO, 0x210, 0x4c1aa0u, ~7u, 3, "0x43c955 → 0x4c1aa0" },
    [SV_INCLOSEB] = { GC_SVINFO, 0x204, 0x4c1da0u, ~7u, 0, "0x43c998 → 0x4c1da0" },
    [SV_INCLOSE]  = { GC_SVINFO, 0x204, 0x4c1da0u, ~7u, 0, "0x43c9b1 → 0x4c1da0" },
    [SV_LDPATH]   = { GC_SVLOAD, 0x1b0, 0x4c72b0u, 0, 2, "0x43cb8d → 0x4c72b0" },
    [SV_LDOPEN]   = { GC_SVLOAD, 0x1b0, 0x4c18f0u, 0, 2, "0x43cbff → 0x4c18f0" },
    [SV_LDCLOSE0] = { GC_SVLOAD, 0x1a8, 0x4c1da0u, 0, 0, "0x43cc17 → 0x4c1da0" },
    [SV_LDREAD]   = { GC_SVLOAD, 0x1b4, 0x4c1aa0u, 0, 3, "0x43cc2e → 0x4c1aa0" },
    [SV_LDCLOSEB] = { GC_SVLOAD, 0x1a8, 0x4c1da0u, 0, 0, "0x43cc46 → 0x4c1da0" },
    [SV_LDCLOSE]  = { GC_SVLOAD, 0x1a8, 0x4c1da0u, 0, 0, "0x43cc5d → 0x4c1da0" },
};
static long g_svg[SV_N + 4];
static uint32_t sv_gate(int site, uint32_t ecx, const uint32_t *a)
{
    const uint32_t e = mn_entry(SV_SITE[site].kind, SV_SITE[site].what);
    const uint32_t base = SV_SITE[site].mask ? ((e - 4u) & SV_SITE[site].mask) : e;
    g_svg[site]++;
    return gate_call(SV_SITE[site].fn, base - SV_SITE[site].depth + 4u * SV_SITE[site].n, ecx, a, SV_SITE[site].n);
}
#define SV_PATH(name, site) static int32_t name(char *out, int32_t flag) { const uint32_t a[2] = { A(out), (uint32_t)flag }; return (int32_t)sv_gate(site, 0, a); }
#define SV_OPEN(name, site) static int32_t name(sv_file *f, const char *p, uint32_t attr) { const uint32_t a[2] = { A(p), attr }; return (int32_t)sv_gate(site, A(f), a); }
#define SV_RW(name, site, T) static int32_t name(sv_file *f, T buf, uint32_t n, uint32_t *done) { const uint32_t a[3] = { A(buf), n, A(done) }; return (int32_t)sv_gate(site, A(f), a); }
#define SV_CLOSE(name, site) static void name(sv_file *f) { sv_gate(site, A(f), NULL); }
SV_PATH(b_sv_delpath, SV_DELPATH) SV_PATH(b_sv_svpath, SV_SVPATH) SV_PATH(b_sv_inpath, SV_INPATH) SV_PATH(b_sv_ldpath, SV_LDPATH)
SV_OPEN(b_sv_create, SV_CREATE) SV_OPEN(b_sv_inopen, SV_INOPEN) SV_OPEN(b_sv_ldopen, SV_LDOPEN)
SV_RW(b_sv_write, SV_WRITE, const void *) SV_RW(b_sv_inread, SV_INREAD, void *) SV_RW(b_sv_ldread, SV_LDREAD, void *)
SV_CLOSE(b_sv_svclose, SV_SVCLOSE) SV_CLOSE(b_sv_inclose0, SV_INCLOSE0) SV_CLOSE(b_sv_inclose_b, SV_INCLOSEB) SV_CLOSE(b_sv_inclose, SV_INCLOSE)
SV_CLOSE(b_sv_ldclose0, SV_LDCLOSE0) SV_CLOSE(b_sv_ldclose_b, SV_LDCLOSEB) SV_CLOSE(b_sv_ldclose, SV_LDCLOSE)
/* the Win32 calls: retail's imports, read at call time */
static int32_t b_sv_delfile(const char *path) { g_svg[SV_N]++; return (int32_t)(*(BOOL (WINAPI *volatile *)(LPCSTR))(uintptr_t)0x52b1f0u)(path); }
static void b_sv_time(sv_systime *t) { g_svg[SV_N + 1]++; (*(void (WINAPI *volatile *)(void *))(uintptr_t)0x52b1ecu)(t); }
static int32_t b_sv_msg(void *w, const char *t, const char *c, uint32_t type)
{ g_svg[SV_N + 2]++; return (*(int (WINAPI *volatile *)(void *, LPCSTR, LPCSTR, UINT))(uintptr_t)0x52b308u)(w, t, c, type); }
/* the clouds: whited out under rhost (0x5b9558 / 0x5b9554 stay 0) */
static uint8_t b_sv_cloud_has(void *o, const char *n) { rh_fatal("gsave: a cloud's call under rhost"); return 0; }
static void b_sv_cloud_del(void *o, const char *n) { rh_fatal("gsave: a cloud's call under rhost"); }
static uint8_t b_sv_cloud_wr(void *o, const char *n, const void *b, uint32_t k) { rh_fatal("gsave: a cloud's call under rhost"); return 0; }
static void b_sv_cloud_wr2(void *o, const char *n, const void *b, uint32_t k) { rh_fatal("gsave: a cloud's call under rhost"); }
static int32_t b_sv_cloud_rd(void *o, const char *n, void *b, uint32_t k) { rh_fatal("gsave: a cloud's call under rhost"); return 0; }
/* the load's dialog layout: the port's, at the entry a retail call gives it */
static void b_sv_layout(rdialog *w) { gc_push(GC_DLGLAYOUT, mn_entry(GC_SVLOAD, "0x43cefc → 0x49a500") - 0x1a8u - 4u); dialog_layout(w); gc_pop(); }

/* the ported callees with gates: their contexts (0x42f400 has no frame: its entry ESP − the depth − 4) */
static void b_sv_reset_ok(int32_t a, int32_t b) { gc_push(GC_SVRESET, mn_entry(GC_SVLOAD, "0x43cd36 → 0x42f400") - 0x1bcu - 4u); game_reset(a, b); gc_pop(); }
static void b_sv_reset_bad(int32_t a, int32_t b) { gc_push(GC_SVRESET, mn_entry(GC_SVLOAD, "0x43cf13 → 0x42f400") - 0x1b0u - 4u); game_reset(a, b); gc_pop(); }
static void b_sv_level(uint32_t lv) { gc_push(GC_SC_LEVEL, mn_entry(GC_SVRESET, "0x42f55f → 0x42f310") - 0x10u - 4u); pl_level_set(lv); gc_pop(); }
static void b_sv_stats_sword(void) { gc_push(GC_PSUPD, mn_entry(GC_SVRESET, "0x42f579 → 0x42ecf0") - 0xcu - 4u); ps_update(); gc_pop(); }
static void b_sv_stats_all(void) { gc_push(GC_PSUPD, mn_entry(GC_SVRESET, "0x42f58f → 0x42ecf0") - 0xcu - 4u); ps_update(); gc_pop(); }

static void gsave_bind(void)
{
    g_sv = (sv_refs){ (uint8_t *)(uintptr_t)0x579818u, (uint8_t *)(uintptr_t)0x578cb8u, (void *const *)(uintptr_t)0x5b9558u,
                      (void *const *)(uintptr_t)0x5b9554u, (const uint8_t *)(uintptr_t)0x56ed8cu, (const int32_t *)(uintptr_t)0x55783cu,
                      (const char *)(uintptr_t)0x577d10u, (const void *)(uintptr_t)0x52bdc0u, (const uint32_t *)(uintptr_t)0x52ffb8u,
                      (const uint32_t *)(uintptr_t)0x52ffecu, (float *)(uintptr_t)0x57a0e8u, (float *)(uintptr_t)0x57a0f4u,
                      (uint8_t *)(uintptr_t)0x57a16cu, (rflash *)(uintptr_t)0x579628u, (const int32_t *)(uintptr_t)0x579930u,
                      (uint8_t *)(uintptr_t)0x5a1d40u, 0x43c3c0u, (const uint8_t *)(uintptr_t)0x578c0fu, (const uint8_t *)(uintptr_t)0x578c10u,
                      (const int8_t *)(uintptr_t)0x578c12u, (int32_t *)(uintptr_t)0x579cf0u, (int32_t *)(uintptr_t)0x579cf8u,
                      (char *)(uintptr_t)0x5798e0u, (uint32_t *)(uintptr_t)0x577cfcu, (uint32_t *)(uintptr_t)0x577cf8u,
                      (float *)(uintptr_t)0x578a74u, (uint32_t *)(uintptr_t)0x578a78u, (int32_t *)(uintptr_t)0x57a128u,
                      (const int8_t *)(uintptr_t)0x578aa0u, (const int32_t *)(uintptr_t)0x577cdcu };
    g_sv_calls = (sv_calls){ b_sv_cloud_has, b_sv_cloud_del, b_sv_cloud_has, b_sv_cloud_del, b_sv_delpath, b_sv_delfile,
                             b_sv_time, b_sv_cloud_wr, b_sv_msg, b_sv_cloud_wr2, b_sv_cloud_wr2, b_sv_svpath, b_sv_create, b_sv_write,
                             b_sv_svclose, b_sv_inpath, b_sv_cloud_has, b_sv_cloud_rd, b_sv_cloud_has, b_sv_cloud_rd, b_sv_msg,
                             b_sv_inopen, b_sv_inclose0, b_sv_inread, b_sv_inclose_b, b_sv_inclose, b_sv_cloud_has, b_sv_cloud_rd,
                             b_sv_msg, b_sv_cloud_has, b_sv_cloud_rd, b_sv_msg, b_sv_ldpath, b_sv_ldopen, b_sv_ldclose0, b_sv_ldread,
                             b_sv_ldclose_b, b_sv_ldclose, b_sv_layout, b_sv_reset_ok, b_sv_reset_bad, b_sv_level, b_sv_stats_sword,
                             b_sv_stats_all };
}

static long g_svh[16];
#define P(i) ((void *)(uintptr_t)f->a[i])
static void rep_sv(hframe *f)
{
    g_svh[f->h - &H[H_SV_FIRST]]++;
    switch (f->h - H) {
    case H_SV_DEL: gc_push(GC_SVDEL, f->esp); f->r_eax = (uint32_t)sv_delete(P(0)); gc_pop(); break;
    case H_SV_SAVE: gc_push(GC_SVSAVE, f->esp); f->r_eax = (uint32_t)sv_save(P(0)); gc_pop(); break;
    case H_SV_INFO: gc_push(GC_SVINFO, f->esp); f->r_eax = (uint32_t)sv_info(P(0), P(1)); gc_pop(); break;
    case H_SV_LOAD: gc_push(GC_SVLOAD, f->esp); f->r_eax = (uint32_t)sv_load(P(0)); gc_pop(); break;
    case H_SV_RESET: gc_push(GC_SVRESET, f->esp); game_reset((int32_t)f->a[0], (int32_t)f->a[1]); gc_pop(); break;
    case H_SV_CRCT: f->r_eax = crc32_table(P(0)); break;
    case H_SV_CRCW: f->r_eax = crc32_with(P(0), f->a[1], P(2)); break;
    case H_SV_CRC: f->r_eax = crc32_of(P(0), f->a[1]); break;
    default: f->r_eax = random_bits(f->a[0], f->a[1]); break;
    }
}
#undef P
static void gsave_note(void)
{
    if (H[H_SV_FIRST].mode != 2) return;
    rh_log("hook-note saves: deletes %ld saves %ld infos %ld loads %ld resets %ld crc %ld/%ld/%ld seeds %ld; gates:", g_svh[0], g_svh[1],
           g_svh[2], g_svh[3], g_svh[4], g_svh[5], g_svh[6], g_svh[7], g_svh[8]);
    for (int i = 0; i < SV_N; i++) if (g_svg[i]) rh_log(" %s %ld;", SV_SITE[i].what, g_svg[i]);
    rh_log(" DeleteFileA %ld; GetLocalTime %ld; MessageBoxA %ld\n", g_svg[SV_N], g_svg[SV_N + 1], g_svg[SV_N + 2]);
}
