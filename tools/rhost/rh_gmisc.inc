/* rh_gmisc.inc — included by rh_hooks.c after rh_gcache.inc: src/gmisc.c — GoWndMain2's constructor / opening 0x49ba10 /
 * 0x49bb60, GoScript's constructor / set-up / dummy 0x490b30 / 0x490bf0 (aligned to 8) / 0x490bc0, a boss's script queue
 * 0x48d520, the map change's start 0x43dcb0, GoXx sub 31 0x4ad210 and GoXx's destructor body 0x4a2a00. Entry hooks: the
 * existing retail call gates of their ported callers (pause_toggle, script_start, the exits, the fades, the time attack, the
 * bosses' commands) call these VAs and land here with retail's ESP. Retail gates: the info bar's reset 0x416ab0, the top
 * frame's state 0x40b180, Steam's items stat 0x4c03c0, operator new / delete, the .aso open 0x4017b0 (the port's reads its
 * own unpack state), the map's stage 0x43d080, the leaderboard's find 0x49ebe0, the mirror's release 0x4b9cc0; the ported
 * cSprite loaders and rc_release with their contexts; Steam's interface calls fatal (whited out). */
#include "gmisc.h"

static long g_wgg[24];
static uint32_t wg_e(int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return g_gc_esp[g_gc_n - 1];
}
#define U(x) ((uint32_t)(uintptr_t)(x))
static uintptr_t b_wg_sprites(uint32_t set) { gc_push(GC_SHSPR, wg_e(GC_WGOPEN, "0x49bbdd → 0x424af0") - 0x8u - 4u); const uintptr_t r = sh_sprite_load(set); gc_pop(); g_wgg[0]++; return r; }
static int32_t b_wg_font(void) { gc_push(GC_SHTEXT, wg_e(GC_WGOPEN, "0x49bbe5 → 0x424500") - 0x4u - 4u); const int32_t r = sh_chantext_init(); gc_pop(); g_wgg[1]++; return r; }
static uint32_t b_wg_infobar(void *bar) { g_wgg[2]++; return gate_call(0x416ab0u, wg_e(GC_WGOPEN, "0x49bc97 → 0x416ab0") - 0x4u, U(bar), NULL, 0); }
static uint32_t b_wg_top(void *top, int32_t st) { const uint32_t a[1] = { U(st) }; g_wgg[3]++; return gate_call(0x40b180u, wg_e(GC_WGOPEN, "0x49bca8 → 0x40b180") - 0x8u + 4u, U(top), a, 1); }
static void b_wg_stat(void) { g_wgg[4]++; gate_call(0x4c03c0u, wg_e(GC_WGOPEN, "0x49bd24 → 0x4c03c0") - 0x8u, 0, NULL, 0); }
static uint32_t wg_ss_base(const char *what) { return (wg_e(GC_WGSSETUP, what) - 4u) & ~7u; }
static void *b_wg_file_new(uint32_t n) { const uint32_t a[1] = { n }; g_wgg[5]++; return (void *)(uintptr_t)gate_call(0x4f87fau, wg_ss_base("0x490c5c → 0x4f87fa") - 0x568u + 4u, 0, a, 1); }
static int32_t b_wg_file_open(gscr_file *f, const char *p) { const uint32_t a[1] = { U(p) }; g_wgg[6]++; return (int32_t)gate_call(0x4017b0u, wg_ss_base("0x490c9a → 0x4017b0") - 0x568u + 4u, U(f), a, 1); }
static void *b_wg_steam_ctx(const void *key) { g_wgg[7]++; return (*(void *(__cdecl *volatile *)(const void *))(uintptr_t)0x56ec48u)(key); }
static void b_wg_presence_clear(void *i) { rh_fatal("gmisc: Steam's rich presence under rhost"); }
static int32_t b_wg_board(int32_t m) { const uint32_t a[1] = { U(m) }; g_wgg[8]++; return (int32_t)gate_call(0x43d080u, wg_e(GC_WGMAPGO, "0x43dd39 → 0x43d080") - 0xecu + 4u, 0, a, 1); }
static void b_wg_lb_find(int32_t s) { const uint32_t a[1] = { U(s) }; g_wgg[9]++; gate_call(0x49ebe0u, wg_e(GC_WGMAPGO, "0x43dd3f → 0x49ebe0") - 0xf0u + 4u, 0, a, 1); }
static void b_wg_presence_set(void *lb, const char *t) { rh_fatal("gmisc: Steam's leaderboard presence under rhost"); }
static void b_wg_delete(void *p) { const uint32_t a[1] = { U(p) }; g_wgg[10]++; gate_call(0x4f5f4du, wg_e(GC_WGXXDTOR, "0x4a2aeb → 0x4f5f4d") - 0x28u + 4u, 0, a, 1); }
static void wg_rel(int k, const char *what, void *res, int32_t list) { gc_push(GC_RCREL, wg_e(GC_WGXXDTOR, what) - 0x2cu - 4u); rc_release(res, list); gc_pop(); g_wgg[k]++; }
static void b_wg_rel8(void *r, int32_t l) { wg_rel(11, "0x4a2b2b → 0x4dc450", r, l); }
static void b_wg_rel14(void *r, int32_t l) { wg_rel(12, "0x4a2ba5 → 0x4dc450", r, l); }
static void b_wg_rel25(void *r, int32_t l) { wg_rel(13, "0x4a2bf8 → 0x4dc450", r, l); }
static void b_wg_mirror(void *m) { g_wgg[14]++; gate_call(0x4b9cc0u, wg_e(GC_WGXXDTOR, "0x4a2c0e → 0x4b9cc0") - 0x24u, U(m), NULL, 0); }
#undef U
static void gmisc_bind(void)
{
    g_wg_calls = (wg_calls){ b_wg_sprites, b_wg_font, b_wg_infobar, b_wg_top, b_wg_stat, b_wg_file_new, b_wg_file_open, b_wg_steam_ctx,
                             b_wg_presence_clear, b_wg_board, b_wg_lb_find, b_wg_presence_set, b_wg_delete, b_wg_rel8, b_wg_rel14,
                             b_wg_rel25, b_wg_mirror };
    g_wg.main2_seq = (__typeof__(g_wg.main2_seq))(uintptr_t)0x5a1da4u;
    g_wg.main2_vt = (__typeof__(g_wg.main2_vt))(uintptr_t)0x533a84u;
    g_wg.in_idx = (__typeof__(g_wg.in_idx))(uintptr_t)0x5db224u;
    g_wg.in_slots = (__typeof__(g_wg.in_slots))(uintptr_t)0x5db228u;
    g_wg.script_seq = (__typeof__(g_wg.script_seq))(uintptr_t)0x5a1d44u;
    g_wg.script_vt = (__typeof__(g_wg.script_vt))(uintptr_t)0x53361cu;
    g_wg.steam_on = (__typeof__(g_wg.steam_on))(uintptr_t)0x56eeacu;
    g_wg.steam_off = (__typeof__(g_wg.steam_off))(uintptr_t)0x56eeaeu;
    g_wg.steam_key = (__typeof__(g_wg.steam_key))(uintptr_t)0x557710u;
    g_wg.lb = (__typeof__(g_wg.lb))(uintptr_t)0x5b955cu;
    g_wg.ta_mode = (__typeof__(g_wg.ta_mode))(uintptr_t)0x578c10u;
}
static long g_wgh[12];
#define P(i) ((void *)(uintptr_t)f->a[i])
static void rep_wg(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_wgh[f->h - &H[H_WG_FIRST]]++;
    switch (f->h - H) {
    case H_WG_M2NEW: f->r_eax = A(main2_new(o)); break;
    case H_WG_M2OPEN: gc_push(GC_WGOPEN, f->esp); main2_open(o, (int32_t)f->a[0]); gc_pop(); break;
    case H_WG_SNEW: f->r_eax = A(script_new(o)); break;
    case H_WG_SSETUP: gc_push(GC_WGSSETUP, f->esp); script_setup(o, P(0), P(1), f->a[2], P(3)); gc_pop(); break;
    case H_WG_SDUMMY: script_dummy(o); f->r_eax = 0x6d6d7564u; break;
    case H_WG_BQUEUE: boss_script_cmd(o, P(0), f->a[1], P(2)); break;
    case H_WG_MAPGO: gc_push(GC_WGMAPGO, f->esp); f->r_eax = (uint32_t)map_change_start((int32_t)f->a[0], (int32_t)f->a[1]); gc_pop(); break;
    case H_WG_XX31: xx_plunge_update(o); break;
    default: gc_push(GC_WGXXDTOR, f->esp); f->r_eax = xx_dtor(o); gc_pop(); break;
    }
}
#undef P
static void gmisc_note(void)
{
    if (H[H_WG_FIRST].mode != 2) return;
    rh_log("hook-note gmisc: retail-entered:");
    for (int i = 0; i <= H_WG_LAST - H_WG_FIRST; i++) if (g_wgh[i]) rh_log(" %s %ld;", H[H_WG_FIRST + i].name, g_wgh[i]);
    rh_log("\nhook-note gmisc gates:");
    for (int i = 0; i < 15; i++) if (g_wgg[i]) rh_log(" [%d] %ld;", i, g_wgg[i]);
    rh_log("\n");
}
