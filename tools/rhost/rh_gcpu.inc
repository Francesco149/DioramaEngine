/* rh_gcpu.inc — included by rh_hooks.c after rh_zinflate.inc: src/gcpu.c — the CPU detection 0x4ed790 (retail's system
 * start-up 0x4cfcf0 calls it, retail under rhost) and its callees 0x4ecdf0 / 0x4ecea0 / 0x4ed520 — entry hooks, once a boot.
 * NOT hooked: the CPUID helper 0x4ece20 — rhost's cpuid_install (rhost.c) patches its `mov eax,[ebp+0Ch]; cpuid` into the
 * reference machine's table; a hook at its entry would bypass that. Every CPUID site gates into retail's 0x4ece20 instead
 * (gate_call_bx: the helper saves only EDI and the table stub loads EBX — gate_call does not declare EBX); GetSystemInfo
 * through retail's IAT 0x52b10c. The port's 0x4ed790 → 0x4ecea0 / 0x4ed520 edges (direct calls) find their context through
 * GCPU_PARENT. */
#include "gcpu.h"
static const struct { int kind, parent; uint32_t depth; } GCPU_PARENT[] = {
    { GC_CPU_CACHES, GC_CPU_DETECT, 0x3c },   /* 0x4eda34 */
    { GC_CPU_BRAND, GC_CPU_DETECT, 0x3c },    /* 0x4eda39 */
};
static int gcpu_ctx(int kind, uint32_t *out)
{
    if (!g_gc_n) return 0;
    const int top = (int)g_gc_kind[g_gc_n - 1];
    if (top == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    for (size_t i = 0; i < sizeof GCPU_PARENT / sizeof GCPU_PARENT[0]; i++)
        if (GCPU_PARENT[i].kind == kind && GCPU_PARENT[i].parent == top) { *out = g_gc_esp[g_gc_n - 1] - GCPU_PARENT[i].depth - 4u; return 1; }
    return 0;
}
static long g_cpug[10];
static uint32_t gcpu_site(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!gcpu_ctx(kind, &e)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_cpug[k]++;
    return e - depth + 4u * n;
}
/* gate_call with EBX declared clobbered (saved / restored around the call by the compiler): retail's 0x4ece20 and the
 * cpuid table stub overwrite EBX, which the port's frames (callee-saved under cdecl) may hold live */
static uint32_t __attribute__((noinline)) gate_call_bx(uint32_t fn, uint32_t sp, const uint32_t *a, int n)
{
    RH_GATE_NOTE(fn);
    rh_scrub_gate(sp);
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    uint32_t here, old = g_hook_top, r, ecx = 0;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    g_hook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        : "=a"(r), "+c"(ecx) : [top] "r"(top), [fn] "r"(fn) : "esi", "edx", "ebx", "memory", "cc");
    g_hook_top = old;
    return r;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
#define CPUID_GATE(name, k, kind, depth, what) \
    static int32_t name(uint32_t out[4], uint32_t leaf) \
    { const uint32_t a[2] = { U(out), leaf }; return (int32_t)gate_call_bx(0x4ece20u, gcpu_site(k, kind, depth, 2, what), a, 2); }
CPUID_GATE(b_cpu_id_vendor, 0, GC_CPU_DETECT, 0x44, "0x4ed7b0 → 0x4ece20")
CPUID_GATE(b_cpu_id_sig, 1, GC_CPU_DETECT, 0x44, "0x4ed7f1 → 0x4ece20")
CPUID_GATE(b_cpu_id_ext, 2, GC_CPU_DETECT, 0x44, "0x4ed938 → 0x4ece20")
CPUID_GATE(b_cpu_id_desc, 3, GC_CPU_CACHES, 0x60, "0x4ecf0f → 0x4ece20")
CPUID_GATE(b_cpu_id_l1, 4, GC_CPU_CACHES, 0x60, "0x4ed247 → 0x4ece20")
CPUID_GATE(b_cpu_id_l2, 5, GC_CPU_CACHES, 0x60, "0x4ed27a → 0x4ece20")
CPUID_GATE(b_cpu_id_brand0, 6, GC_CPU_BRAND, 0x48, "0x4ed6a1 → 0x4ece20")
CPUID_GATE(b_cpu_id_brand1, 7, GC_CPU_BRAND, 0x48, "0x4ed6d5 → 0x4ece20")
CPUID_GATE(b_cpu_id_brand2, 8, GC_CPU_BRAND, 0x48, "0x4ed709 → 0x4ece20")
#undef CPUID_GATE
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gcpu_bind(void)
{
    gcpu_calls *c = &g_gcpu_calls;
    c->id_vendor = b_cpu_id_vendor; c->id_sig = b_cpu_id_sig; c->id_ext = b_cpu_id_ext;
    c->sysinfo = IAT(__typeof__(*c->sysinfo), 0x52b10cu);
    c->id_desc = b_cpu_id_desc; c->id_l1 = b_cpu_id_l1; c->id_l2 = b_cpu_id_l2;
    c->id_brand0 = b_cpu_id_brand0; c->id_brand1 = b_cpu_id_brand1; c->id_brand2 = b_cpu_id_brand2;
    g_gcpu.s = (gcpu_state *)(uintptr_t)0x5e6b50u;
}
#undef IAT
#undef U
static long g_cpuh[H_CPU_LAST - H_CPU_FIRST + 1];
static void rep_cpu(hframe *f)
{
    g_cpuh[f->h - &H[H_CPU_FIRST]]++;
    switch (f->h - H) {
    case H_CPU_DETECT: gc_push(GC_CPU_DETECT, f->esp); f->r_eax = (uint32_t)cpu_detect(); gc_pop(); break;
    case H_CPU_HAS_CPUID: f->r_eax = cpu_has_cpuid(); break;
    case H_CPU_CACHES: gc_push(GC_CPU_CACHES, f->esp); cpu_caches(); gc_pop(); break;
    case H_CPU_BRAND: gc_push(GC_CPU_BRAND, f->esp); cpu_brand(); gc_pop(); break;
    default: break;
    }
}
static void gcpu_note(void)
{
    if (H[H_CPU_FIRST].mode != 2) return;
    rh_log("hook-note gcpu: retail-entered:");
    for (int i = 0; i <= H_CPU_LAST - H_CPU_FIRST; i++) if (g_cpuh[i]) rh_log(" %s %ld;", H[H_CPU_FIRST + i].name, g_cpuh[i]);
    rh_log("\nhook-note gcpu gated:");
    for (int i = 0; i < 10; i++) if (g_cpug[i]) rh_log(" [%d] %ld;", i, g_cpug[i]);
    rh_log("\n");
}
