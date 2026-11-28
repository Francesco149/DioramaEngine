/* rh_gpath.inc — included by rh_hooks.c after rh_gvfs.inc: src/gpath.c — the save directory 0x4c72b0, the folder pick
 * 0x4d8b40, the known-folder query 0x4f1050 — entry hooks (the save / data / demo ports' gates into 0x4c72b0 land here).
 * Win32 through retail's IAT (rh_files.c: LoadLibraryA / GetProcAddress hand out the fake AppData root). Gates: the
 * unported special-folder 0x4f1100 / Win9x 0x4f0f40 paths (NT 6 with the legacy flag 0x5dd76c, NT 4 / 5, Win9x — never
 * under rhost), at 0x4d8b40's entry − 0xb8 (3 arguments): GC_ADD, or 0x4c72b0's port (GC_USP) calling it at 0x4c7345 —
 * its entry − 0x11c − 4. */
#include "gpath.h"
static long g_gptg[4];
static uint32_t gp_ad(int k, const char *what)
{
    g_gptg[k]++;
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_ADD) return g_gc_esp[g_gc_n - 1];
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_USP) return g_gc_esp[g_gc_n - 1] - 0x11cu - 4u;   /* 0x4c7345 */
    rh_fatal("gates: %s outside 0x4d8b40 (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return 0;
}
#define GP_FOLDER(name, k, fn, what) static int32_t name(char *o, const char *u, char *a4) \
    { const uint32_t a[3] = { A(o), A(u), A(a4) }; return (int32_t)gate_call(fn, gp_ad(k, what) - 0xb8u + 12u, 0, a, 3); }
GP_FOLDER(b_gp_special_nt6, 0, 0x4f1100u, "0x4d8ba5 → 0x4f1100")
GP_FOLDER(b_gp_special_nt4, 1, 0x4f1100u, "0x4d8bc2 → 0x4f1100")
GP_FOLDER(b_gp_win9x, 2, 0x4f0f40u, "0x4d8bd4 → 0x4f0f40")
#undef GP_FOLDER
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gpath_bind(void)
{
    gpath_calls *c = &g_gpath_calls;
    c->us_user = IAT(__typeof__(*c->us_user), 0x52b020u);
    c->ad_version = IAT(__typeof__(*c->ad_version), 0x52b2a0u);
    c->ad_special_nt6 = b_gp_special_nt6; c->ad_special_nt4 = b_gp_special_nt4; c->ad_win9x = b_gp_win9x;
    c->ra_load = IAT(__typeof__(*c->ra_load), 0x52b204u);
    c->ra_proc = IAT(__typeof__(*c->ra_proc), 0x52b208u);
    c->ra_free_fail = c->ra_free = IAT(__typeof__(*c->ra_free), 0x52b124u);
    c->ra_wide = IAT(__typeof__(*c->ra_wide), 0x52b128u);
    c->ra_cofree = IAT(__typeof__(*c->ra_cofree), 0x52b468u);
    g_gpath = (gpath_refs){ (const uint8_t *)(uintptr_t)0x5dd76cu, (const GUID *)(uintptr_t)0x53a8ccu };
}
#undef IAT
static long g_gpth[3];
static void rep_gpath(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x4c72b0u: g_gpth[0]++; gc_push(GC_USP, f->esp); f->r_eax = (uint32_t)user_save_path((char *)(uintptr_t)a[0], (uint8_t)a[1]); gc_pop(); break;
    case 0x4d8b40u: g_gpth[1]++; gc_push(GC_ADD, f->esp);
        f->r_eax = (uint32_t)app_data_dir((char *)(uintptr_t)a[0], (const char *)(uintptr_t)a[1], (const char *)(uintptr_t)a[2], (char *)(uintptr_t)a[3]);
        gc_pop(); break;
    case 0x4f1050u: g_gpth[2]++; f->r_eax = (uint32_t)roaming_app_data((char *)(uintptr_t)a[0]); break;
    default: rh_fatal("rep_gpath: no port for %08x", f->h->va);
    }
}
static void gpath_note(void)
{
    if (g_gpth[0] | g_gpth[1] | g_gpth[2])
        rh_log("hook-note gpath: save path %ld folder %ld known folder %ld; gates special %ld/%ld win9x %ld\n", g_gpth[0], g_gpth[1], g_gpth[2],
               g_gptg[0], g_gptg[1], g_gptg[2]);
}
