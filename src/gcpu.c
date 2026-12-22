/* gcpu.c — the CPU feature detection 0x4ed790 (system startup 0x4cfcf0's first call) and its helpers. See gcpu.h.
 * No floats. The CPUID probes are retail's instruction sequences (inline asm); the leaf helper runs only through
 * g_gcpu_calls; the instruction itself through g_gcpu_hw (rhost: the reference machine's answers). */
#include "gcpu.h"
#include <string.h>

/* ---------- the port's own build's state (tools/rhost binds the pointer to retail's 0x5e6b50) ---------- */

static gcpu_state s_cpu;                  /* .bss: zero, as retail's (vendor_nul, brand[0x30..] stay 0) */
gcpu_refs g_gcpu = { &s_cpu };

gcpu_calls g_gcpu_calls = {
    cpu_cpuid, cpu_cpuid, GetSystemInfo, cpu_cpuid,
    cpu_cpuid, cpu_cpuid, cpu_cpuid,
    cpu_cpuid, cpu_cpuid, cpu_cpuid,
};

/* FUN_004ecdf0 / YSF_00527090: CPUID present ⇔ EFLAGS.ID (bit 21) can be flipped. Retail's exact sequence — it does NOT restore EFLAGS:
 * the thread leaves with ID toggled. var_4 = 1, cleared when the flags read back unchanged; AL = var_4 & 1. */
uint8_t cpu_has_cpuid(void)
{
    uint32_t diff, r = 1;
    __asm__ volatile(
        "pushfl\n\t"
        "popl %%eax\n\t"
        "movl %%eax, %%ecx\n\t"
        "xorl $0x200000, %%eax\n\t"
        "pushl %%eax\n\t"
        "popfl\n\t"
        "pushfl\n\t"
        "popl %%eax\n\t"
        "xorl %%ecx, %%eax"
        : "=a"(diff) : : "ecx", "cc");
    if (diff == 0) r = 0;
    return (uint8_t)(r & 1);
}

static void hw_cpuid(uint32_t leaf, uint32_t out[4])
{
    uint32_t a, b, c, d;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(c), "=d"(d) : "a"(leaf), "c"(0));
    out[0] = a; out[1] = b; out[2] = c; out[3] = d;
}
gcpu_hw g_gcpu_hw = { hw_cpuid };

/* FUN_004ece20 / YSF_005270c0 (cdecl): `mov eax,[ebp+0Ch]; cpuid` — ECX is whatever the caller left (every leaf retail asks ignores it),
 * then EAX, EBX, ECX, EDX stored to out[0..3]; EAX returned. Retail saves only EDI: its callers lose EBX (none uses it). */
int32_t cpu_cpuid(uint32_t out[4], uint32_t leaf)
{
    uint32_t r[4];
    g_gcpu_hw.cpuid(leaf, r);
    out[0] = r[0];
    out[1] = r[1];
    out[2] = r[2];
    out[3] = r[3];
    return (int32_t)r[0];
}

/* MSVC's inlined strcmp (FUN_004ecea0 / YSF_005273a0 ×3, FUN_004ed520 / YSF_00527a20 ×1): the vendor block (+0x98, its terminator +0xa4 never written)
 * against a literal, two bytes a step; only == 0 is tested. */
static int vendor_is(const char *lit)
{
    const unsigned char *a = (const unsigned char *)lit, *b = (const unsigned char *)g_gcpu.s->vendor;
    for (;;) {
        if (a[0] != b[0]) return 0;
        if (a[0] == 0) return 1;
        if (a[1] != b[1]) return 0;
        if (a[1] == 0) return 1;
        a += 2;
        b += 2;
    }
}

/* FUN_004ecea0: cache sizes. GenuineIntel: leaf 2's bytes 15..1 (EDX byte 3 down to EAX byte 1; AL, the count, and
 * every register's bit 31 not looked at) as descriptors, the last match per word winning in that order. Others: leaf
 * 0x80000005 (when its own EAX > 0x80000005: L1 data / code = ECX / EDX >> 24), leaf 0x80000006 (when its own EAX >
 * 0x80000006: L2 = ECX >> 16, Centaur family 6 model 7 / 8: ECX >> 24, AMD 6/3/0 (Duron): 64; then L1 data / code =
 * leaf 0x80000006's ECX / EDX >> 24 — retail overwrites the L1 sizes with the L2 / L3 fields' top bytes). The leaves'
 * own EAX are compared, not the max extended leaf. */
void cpu_caches(void)
{
    gcpu_state *s = g_gcpu.s;
    uint32_t r[4];
    if (vendor_is("GenuineIntel")) {
        g_gcpu_calls.id_desc(r, 2);
        const uint8_t *b = (const uint8_t *)r;
        for (int32_t i = 0; i < 15; i++) {
            switch (b[15 - i]) {
            case 0x06: s->l1i_kb = 8; break;
            case 0x08: s->l1i_kb = 16; break;
            case 0x0a: s->l1d_kb = 8; break;
            case 0x0c: s->l1d_kb = 16; break;
            case 0x10: s->l1d_kb = 16; break;
            case 0x15: s->l1i_kb = 16; break;
            case 0x1a: s->l2_kb = 96; break;
            case 0x22: s->l3_kb = 512; break;
            case 0x23: s->l3_kb = 1024; break;
            case 0x25: s->l3_kb = 2048; break;
            case 0x29: s->l3_kb = 4096; break;
            case 0x39: s->l2_kb = 128; break;
            case 0x3b: s->l2_kb = 128; break;
            case 0x3c: s->l2_kb = 256; break;
            case 0x40:                    /* "no L2, or (family 15) no L3" */
                if (s->family == 15) s->l3_kb = 0;
                else s->l2_kb = 0;
                break;
            case 0x41: s->l2_kb = 128; break;
            case 0x42: s->l2_kb = 256; break;
            case 0x43: s->l2_kb = 512; break;
            case 0x44: s->l2_kb = 1024; break;
            case 0x45: s->l2_kb = 2048; break;
            case 0x66: s->l1d_kb = 8; break;
            case 0x67: s->l1d_kb = 16; break;
            case 0x68: s->l1d_kb = 32; break;
            case 0x70: s->trace_k = 12; break;
            case 0x71: s->trace_k = 16; break;
            case 0x72: s->trace_k = 32; break;
            case 0x77: s->l1i_kb = 16; break;
            case 0x79: s->l2_kb = 128; break;
            case 0x7a: s->l2_kb = 256; break;
            case 0x7b: s->l2_kb = 512; break;
            case 0x7c: s->l2_kb = 1024; break;
            case 0x7e: s->l2_kb = 256; break;
            case 0x81: s->l2_kb = 128; break;
            case 0x82: s->l2_kb = 256; break;
            case 0x83: s->l2_kb = 512; break;
            case 0x84: s->l2_kb = 1024; break;
            case 0x85: s->l2_kb = 2048; break;
            case 0x86: s->l2_kb = 512; break;
            case 0x87: s->l2_kb = 1024; break;
            case 0x88: s->l3_kb = 2048; break;
            case 0x89: s->l3_kb = 4096; break;
            case 0x8a: s->l3_kb = 0x2000; break;
            case 0x8d: s->l3_kb = 0xc18; break;   /* retail's 3096 (3 MB would be 3072) */
            default: break;
            }
        }
        return;
    }
    g_gcpu_calls.id_l1(r, 0x80000005u);
    if (r[0] > 0x80000005u) {
        s->l1d_kb = (uint16_t)(r[2] >> 24);
        s->l1i_kb = (uint16_t)(r[3] >> 24);
    }
    g_gcpu_calls.id_l2(r, 0x80000006u);
    if (r[0] > 0x80000006u) {
        if (vendor_is("CentaurHauls") && s->family == 6 && (s->model == 7 || s->model == 8))
            s->l2_kb = (uint16_t)(r[2] >> 24);
        else if (vendor_is("AuthenticAMD") && s->family == 6 && s->model == 3 && s->stepping == 0)
            s->l2_kb = 64;
        else
            s->l2_kb = (uint16_t)(r[2] >> 16);
        s->l1d_kb = (uint16_t)(r[2] >> 24);
        s->l1i_kb = (uint16_t)(r[3] >> 24);
    }
}

/* .rdata 0x5393a0..0x539424 (byte_52c549 = "" for the rest); FUN_004ed520's jump table 0x4ed738, brand index 1..22 */
static const char *const s_intel_brand[23] = {
    "", "Celeron", "Pentium III", "Pentium III Xeon", "Pentium III", "", "Mobile Pentium III-M", "Mobile Celeron",
    "Pentium 4", "Pentium 4", "Celeron", "Xeon", "Xeon MP", "", "Mobile Pentium 4-M", "Xeon", "Mobile Celeron", "", "",
    "Celeron", "", "", "Pentium M",
};

/* FUN_004ed520: the brand string. Not GenuineIntel: leaves 0x80000002..4 (EAX, EBX, ECX, EDX each) → brand[0..0x2f] when
 * the max extended leaf > 0x80000000 (not ≥ 0x80000004); no terminator written. GenuineIntel: the name for leaf 1's brand
 * index (0 and 5, 13, 17, 18, 20, 21, > 22: ""), copied byte by byte with its NUL — the brand leaves never run. */
void cpu_brand(void)
{
    gcpu_state *s = g_gcpu.s;
    if (!vendor_is("GenuineIntel")) {
        if (s->ext_max > 0x80000000u) {
            uint32_t r[4];
            g_gcpu_calls.id_brand0(r, 0x80000002u);
            memcpy(s->brand + 0x00, r, 16);
            g_gcpu_calls.id_brand1(r, 0x80000003u);
            memcpy(s->brand + 0x10, r, 16);
            g_gcpu_calls.id_brand2(r, 0x80000004u);
            memcpy(s->brand + 0x20, r, 16);
        }
        return;
    }
    const char *n = s->brand_id <= 22 ? s_intel_brand[s->brand_id] : "";
    char *d = s->brand, c;
    do {
        c = *n++;
        *d++ = c;
    } while (c != 0);
}

/* FUN_004ed790 / YSF_005270e0: CPU detection. −1 without CPUID; 0 (nothing else written) when leaf 0's max leaf is 0. Leaf 1: signature
 * fields, brand index, features (EDX); GetSystemInfo's processor count (with HTT: divided by the logical count, idiv — a
 * 0 logical count faults as retail's); leaf 0x80000000: max extended leaf, and — retail's slip — ITS EDX as the extended
 * features (0x80000001 is never asked). Then the flag bytes, the caches 0x4ecea0, the brand 0x4ed520. */
int32_t cpu_detect(void)
{
    gcpu_state *s = g_gcpu.s;
    uint32_t r[4];
    if (!cpu_has_cpuid()) return -1;
    g_gcpu_calls.id_vendor(r, 0);
    s->max_leaf = r[0];
    if (s->max_leaf == 0) return 0;
    s->vendor[0] = r[1];
    s->vendor[1] = r[3];
    s->vendor[2] = r[2];
    g_gcpu_calls.id_sig(r, 1);
    s->signature = (uint16_t)(r[0] & 0x3fff);
    s->type = (uint8_t)((r[0] & 0x3000) >> 12);
    s->family = (uint8_t)((r[0] & 0xf00) >> 8);
    s->model = (uint8_t)((r[0] & 0xf0) >> 4);
    s->stepping = (uint8_t)(r[0] & 0xf);
    s->ext_family = (uint8_t)((r[0] & 0xff00000) >> 20);
    s->ext_model = (uint8_t)((r[0] & 0xf0000) >> 16);
    s->brand_id = (uint8_t)(r[1] & 0xff);
    s->edx1 = r[3];
    SYSTEM_INFO si;
    memset(&si, 0, sizeof si);            /* retail: 9 dword stores */
    g_gcpu_calls.sysinfo(&si);
    s->cores = (uint8_t)si.dwNumberOfProcessors;
    s->logical = 1;
    if (s->edx1 & 0x10000000u) {
        s->logical = (uint8_t)((r[1] & 0xff0000) >> 16);
        s->cores = (uint8_t)((int32_t)s->cores / (int32_t)s->logical);   /* movzx ×2, cdq, idiv; AL */
    }
    if (s->edx1 & 0x80000u) s->clflush = (uint8_t)(((r[1] >> 8) & 0xff) << 3);
    if (s->edx1 & 0x10000000u) s->apic_id = (uint8_t)((r[1] >> 24) & 0xff);
    g_gcpu_calls.id_ext(r, 0x80000000u);
    s->ext_max = r[0];
    if (s->ext_max > 0x80000000u) s->ext_edx = r[3];
    s->has_mmx = (s->edx1 & 0x800000u) != 0;
    s->has_cmov = (s->edx1 & 0x8000u) != 0;
    s->has_tsc = (s->edx1 & 0x10u) != 0;
    s->has_sse = (s->edx1 & 0x2000000u) != 0;
    s->has_sse2 = (s->edx1 & 0x4000000u) != 0;
    s->has_3dnow = (s->ext_edx & 0x80000000u) != 0;
    s->has_3dnow_ext = (s->ext_edx & 0x40000000u) != 0;
    s->has_mmxext = (s->edx1 & 0x2000000u) != 0 || (s->ext_edx & 0x400000u) != 0;   /* `and edx, offset __ImageBase` */
    cpu_caches();
    cpu_brand();
    return 0;
}
