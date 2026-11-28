/* rh_gcpu.inc — included by rh_hooks.c after rh_zinflate.inc: src/gcpu.c — the CPU detection 0x4ed790 (retail's system
 * start-up 0x4cfcf0 calls it, retail under rhost) and its callees 0x4ecdf0 / 0x4ecea0 / 0x4ed520 — entry hooks, once a boot.
 The CPUID helper 0x4ece20 is the port's too (its entry hooked; every CPUID site calls it directly): its instruction
 * through g_gcpu_hw = rhost.c rh_cpuid_ref, the same reference machine's table cpuid_install patches into retail's helper
 * for the pure runs (the same answers either way). GetSystemInfo through retail's IAT 0x52b10c. No gates left. */
#include "gcpu.h"
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gcpu_bind(void)
{
    gcpu_calls *c = &g_gcpu_calls;
    c->id_vendor = c->id_sig = c->id_ext = cpu_cpuid;     /* the port's helper (its instruction: rh_cpuid_ref) */
    c->sysinfo = IAT(__typeof__(*c->sysinfo), 0x52b10cu);
    c->id_desc = c->id_l1 = c->id_l2 = c->id_brand0 = c->id_brand1 = c->id_brand2 = cpu_cpuid;
    g_gcpu_hw.cpuid = rh_cpuid_ref;
    g_gcpu.s = (gcpu_state *)(uintptr_t)0x5e6b50u;
}
#undef IAT
static long g_cpuh[H_CPU_LAST - H_CPU_FIRST + 1];
static void rep_cpu(hframe *f)
{
    g_cpuh[f->h - &H[H_CPU_FIRST]]++;
    switch (f->h - H) {
    case H_CPU_DETECT: gc_push(GC_CPU_DETECT, f->esp); f->r_eax = (uint32_t)cpu_detect(); gc_pop(); break;
    case H_CPU_HAS_CPUID: f->r_eax = cpu_has_cpuid(); break;
    case H_CPU_CACHES: gc_push(GC_CPU_CACHES, f->esp); cpu_caches(); gc_pop(); break;
    case H_CPU_BRAND: gc_push(GC_CPU_BRAND, f->esp); cpu_brand(); gc_pop(); break;
    case H_CPU_CPUID: f->r_eax = (uint32_t)cpu_cpuid((uint32_t *)(uintptr_t)f->a[0], f->a[1]); break;
    default: break;
    }
}
static void gcpu_note(void)
{
    if (H[H_CPU_FIRST].mode != 2) return;
    rh_log("hook-note gcpu: retail-entered:");
    for (int i = 0; i <= H_CPU_LAST - H_CPU_FIRST; i++) if (g_cpuh[i]) rh_log(" %s %ld;", H[H_CPU_FIRST + i].name, g_cpuh[i]);
    rh_log("\n");
}
