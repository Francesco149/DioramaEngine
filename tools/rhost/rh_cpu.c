/* rh_cpu.c — the instructions whose result depends on who made the CPU, pinned to the reference machine (the Windows box,
 * AMD Ryzen 9 5900X): docs/findings/headless-devices.md §5.
 *
 * D3DX's SSE2 path normalizes with RSQRTSS / RCPSS / RCPPS (26 sites in d3dx9_43.dll), approximations that AMD and Intel
 * answer differently in the low bits (retail's own two users, 0x4e2db0 / 0x4e2dd0, have no caller). rh_cpu_pin: where the
 * host's answers differ from the reference's (rh_recip_ref.h), each site's instruction (with the next one or two, up to
 * 5 bytes) becomes a jmp to a stub that computes the reference's answer from the table. On the reference CPU nothing is
 * patched (--cpu-emulate patches anyway: the proof that the stubs change nothing).
 *
 * --cpu-probe: record the host's tables, check the emulation against the instructions on ALL 2^32 inputs, and hash the x87
 * transcendentals (FSINCOS, FSIN, FCOS over all 2^32 floats; FPATAN, FYL2X, F2XM1 sampled) → cpu_probe.txt and
 * recip_ref.h in the run dir, then end. */
#include "rhost.h"
#include <windows.h>
#include <string.h>
#include <stdlib.h>

#include "rh_recip_ref.h"    /* RECIP_K (0: none), RSQ_REF[2 << RECIP_K], RCP_REF[1 << RECIP_K] */

/* ---------------- the instructions ---------------- */
static inline uint32_t hw_rsqrt(uint32_t x)
{
    uint32_t r;
    __asm__ volatile(".arch push\n .arch .sse\n movd %1, %%xmm0\n rsqrtss %%xmm0, %%xmm0\n movd %%xmm0, %0\n .arch pop"
                     : "=r"(r) : "r"(x));
    return r;
}
static inline uint32_t hw_rcp(uint32_t x)
{
    uint32_t r;
    __asm__ volatile(".arch push\n .arch .sse\n movd %1, %%xmm0\n rcpss %%xmm0, %%xmm0\n movd %%xmm0, %0\n .arch pop"
                     : "=r"(r) : "r"(x));
    return r;
}

/* ---------------- their reference results from the tables: integer code only ---------------- */
static inline uint32_t em_rsqrt(uint32_t x, const uint32_t *tab, int k)
{
    uint32_t e = x >> 23 & 0xff, m = x & 0x7fffff, s = x & 0x80000000u;
    if (e == 0xff && m) return x | 0x400000;
    if (!e) return s | 0x7f800000;            /* zero and denormals */
    if (s) return 0xffc00000;
    if (e == 0xff) return 0;
    int32_t n = (int32_t)e - 127, p = n & 1, q = (n - p) / 2;
    return tab[(uint32_t)p << k | m >> (23 - k)] - ((uint32_t)q << 23);
}
static inline uint32_t em_rcp(uint32_t x, const uint32_t *tab, int k)
{
    uint32_t e = x >> 23 & 0xff, m = x & 0x7fffff, s = x & 0x80000000u;
    if (e == 0xff && m) return x | 0x400000;
    if (!e) return s | 0x7f800000;
    if (e == 0xff) return s;
    uint32_t t = tab[m >> (23 - k)];
    int32_t re = (int32_t)(t >> 23) - ((int32_t)e - 127);
    if (re <= 0) return s;                    /* a tiny result is flushed */
    return s | (uint32_t)re << 23 | (t & 0x7fffff);
}

/* ---------------- the patch ---------------- */
#define D3DX_STAMP 0x4bf7318du   /* d3dx9_43.dll 9.29.952.3111 (sha256 0b28546b…) */
static const struct { uint32_t rva; uint8_t len, total, op[4]; } D3DX_SITES[] = {
#define S(rva, len, total, a, b, c, d) { rva, len, total, { a, b, c, d } }
    S(0x1b18d5, 3, 6, 0x0f, 0x53, 0xe5, 0), S(0x1b1f8f, 3, 6, 0x0f, 0x53, 0xe5, 0), S(0x1ba165, 3, 6, 0x0f, 0x53, 0xc0, 0),
    S(0x1ba3cc, 4, 7, 0xf3, 0x0f, 0x52, 0xf0), S(0x1ba469, 4, 7, 0xf3, 0x0f, 0x52, 0xf0), S(0x1ba592, 4, 8, 0xf3, 0x0f, 0x52, 0xec),
    S(0x1bab35, 4, 8, 0xf3, 0x0f, 0x53, 0xc5), S(0x1bacef, 4, 8, 0xf3, 0x0f, 0x52, 0xc0), S(0x1bad7c, 4, 7, 0xf3, 0x0f, 0x52, 0xd6),
    S(0x1bae9a, 4, 8, 0xf3, 0x0f, 0x52, 0xc9), S(0x1bb018, 4, 10, 0xf3, 0x0f, 0x52, 0xd2), S(0x1bb110, 4, 7, 0xf3, 0x0f, 0x53, 0xd2),
    S(0x1bb879, 3, 6, 0x0f, 0x53, 0xd1, 0), S(0x1bc1c5, 3, 9, 0x0f, 0x53, 0xe9, 0), S(0x1bca6d, 4, 7, 0xf3, 0x0f, 0x52, 0xf0),
    S(0x1bcb0a, 4, 7, 0xf3, 0x0f, 0x52, 0xf0), S(0x1bcdae, 4, 7, 0xf3, 0x0f, 0x53, 0xc0), S(0x1bd07e, 4, 8, 0xf3, 0x0f, 0x52, 0xc0),
    S(0x1bd10b, 4, 7, 0xf3, 0x0f, 0x52, 0xd6), S(0x1bd229, 4, 8, 0xf3, 0x0f, 0x52, 0xc9), S(0x1bd3d9, 3, 6, 0x0f, 0x53, 0xca, 0),
    S(0x1bd43b, 4, 7, 0xf3, 0x0f, 0x53, 0xd2), S(0x1bdb40, 3, 6, 0x0f, 0x53, 0xd1, 0), S(0x1be48c, 3, 9, 0x0f, 0x53, 0xe9, 0),
#undef S
};

#if RECIP_K
/* op: 0 rsqrtss, 1 rcpss, 2 rcpps */
__attribute__((target("no-sse"), force_align_arg_pointer)) static void __cdecl emu(const uint32_t *src, uint32_t *dst, int op)
{
    if (op == 0) dst[0] = em_rsqrt(src[0], RSQ_REF, RECIP_K);
    else for (int i = 0; i < (op == 2 ? 4 : 1); i++) dst[i] = em_rcp(src[i], RCP_REF, RECIP_K);
}

static uint8_t *movups_esp(uint8_t *p, int store, int xmm, int off)   /* movups [esp+off], xmm / movups xmm, [esp+off] */
{
    *p++ = 0x0f; *p++ = store ? 0x11 : 0x10; *p++ = (uint8_t)(0x44 | xmm << 3); *p++ = 0x24; *p++ = (uint8_t)off;
    return p;
}

static void patch(uint8_t *base)
{
    uint8_t *mem = VirtualAlloc(NULL, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE), *p = mem;
    if (!mem) rh_fatal("cpu: no stub page");
    for (size_t i = 0; i < sizeof D3DX_SITES / sizeof *D3DX_SITES; i++) {
        uint8_t *at = base + D3DX_SITES[i].rva;
        int len = D3DX_SITES[i].len, total = D3DX_SITES[i].total;
        if (memcmp(at, D3DX_SITES[i].op, (size_t)len)) rh_fatal("cpu: d3dx9_43+%x: unexpected bytes", D3DX_SITES[i].rva);
        int op = len == 3 ? 2 : at[2] == 0x52 ? 0 : 1, modrm = at[len - 1], dst = modrm >> 3 & 7, src = modrm & 7;
        uint8_t *stub = p;
        static const uint8_t sub[] = { 0x8d, 0x64, 0x24, 0xd0 };           /* lea esp, [esp-30h]: flags kept */
        memcpy(p, sub, sizeof sub); p += sizeof sub;
        p = movups_esp(p, 1, src, 0x00);
        p = movups_esp(p, 1, dst, 0x10);
        *p++ = 0x9c; *p++ = 0x60; *p++ = 0xfc;                             /* pushfd; pushad; cld */
        *p++ = 0x6a; *p++ = (uint8_t)op;                                   /* push op */
        *p++ = 0x8d; *p++ = 0x44; *p++ = 0x24; *p++ = 4 + 36 + 0x10;       /* lea eax, [dst] */
        *p++ = 0x50;                                                       /* push eax */
        *p++ = 0x8d; *p++ = 0x44; *p++ = 0x24; *p++ = 8 + 36 + 0x00;       /* lea eax, [src] */
        *p++ = 0x50;
        *p++ = 0xe8; { int32_t rel = (int32_t)((uint8_t *)emu - (p + 4)); memcpy(p, &rel, 4); p += 4; }
        *p++ = 0x83; *p++ = 0xc4; *p++ = 12;                               /* add esp, 12 */
        *p++ = 0x61; *p++ = 0x9d;                                          /* popad; popfd */
        p = movups_esp(p, 0, dst, 0x10);
        static const uint8_t add[] = { 0x8d, 0x64, 0x24, 0x30 };           /* lea esp, [esp+30h] */
        memcpy(p, add, sizeof add); p += sizeof add;
        memcpy(p, at + len, (size_t)(total - len)); p += total - len;      /* the displaced instructions (no branches) */
        *p++ = 0xe9; { int32_t rel = (int32_t)(at + total - (p + 4)); memcpy(p, &rel, 4); p += 4; }
        DWORD old;
        if (!VirtualProtect(at, (SIZE_T)total, PAGE_EXECUTE_READWRITE, &old)) rh_fatal("cpu: d3dx9_43 not writable");
        at[0] = 0xe9; { int32_t rel = (int32_t)(stub - (at + 5)); memcpy(at + 1, &rel, 4); }
        memset(at + 5, 0xcc, (size_t)(total - 5));
        VirtualProtect(at, (SIZE_T)total, old, &old);
    }
    VirtualProtect(mem, 0x1000, PAGE_EXECUTE_READ, &(DWORD){ 0 });
    FlushInstructionCache(GetCurrentProcess(), NULL, 0);
}

static int host_is_reference(void)
{
    for (uint32_t i = 0; i < 2u << RECIP_K; i++)
        if (hw_rsqrt((127u + (i >> RECIP_K)) << 23 | (i & ((1u << RECIP_K) - 1)) << (23 - RECIP_K)) != RSQ_REF[i]) return 0;
    for (uint32_t i = 0; i < 1u << RECIP_K; i++)
        if (hw_rcp(127u << 23 | i << (23 - RECIP_K)) != RCP_REF[i]) return 0;
    return 1;
}
#endif

/* D3DX's generic paths (quaternion slerp, …) take sin / atan2 / acos from msvcrt: wine's are other code than Microsoft's and
 * round otherwise. Where farm.py staged the reference box's own msvcrt.dll beside the exe (as msvcrt_ref.dll: its _CI*
 * entry points are SSE2 polynomials, the same on every CPU), d3dx9_43's _CI* imports are pointed at it. */
static void math_pin(uint8_t *base)
{
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, sizeof path);
    while (n && path[n - 1] != '\\') n--;
    snprintf(path + n, sizeof path - n, "msvcrt_ref.dll");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return;   /* the reference box: d3dx9_43 has it already */
    HMODULE m = LoadLibraryA(path);
    if (!m) rh_fatal("cpu: cannot load %s (%lu)", path, GetLastError());
    const IMAGE_NT_HEADERS32 *nt = (const void *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_IMPORT_DESCRIPTOR *d = (const void *)(base + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
    unsigned done = 0;
    for (; d->Name; d++) {
        if (_stricmp((const char *)base + d->Name, "msvcrt.dll")) continue;
        const IMAGE_THUNK_DATA32 *names = (const void *)(base + d->OriginalFirstThunk);
        uint32_t *iat = (uint32_t *)(base + d->FirstThunk);
        for (unsigned i = 0; names[i].u1.AddressOfData; i++) {
            if (IMAGE_SNAP_BY_ORDINAL32(names[i].u1.Ordinal)) continue;
            const char *fn = (const char *)((const IMAGE_IMPORT_BY_NAME *)(base + names[i].u1.AddressOfData))->Name;
            if (strncmp(fn, "_CI", 3)) continue;
            FARPROC p = GetProcAddress(m, fn);
            DWORD old;
            if (!p || !VirtualProtect(&iat[i], 4, PAGE_READWRITE, &old)) rh_fatal("cpu: cannot rebind d3dx9_43's %s", fn);
            iat[i] = (uint32_t)(uintptr_t)p;
            VirtualProtect(&iat[i], 4, old, &old);
            done++;
        }
    }
    rh_log("cpu: %u msvcrt math imports of d3dx9_43 answered by the reference box's msvcrt\n", done);
}

/* after retail's imports are resolved (they load d3dx9_43.dll), before anything calls it */
void rh_cpu_pin(void)
{
    uint8_t *base = (uint8_t *)GetModuleHandleA("d3dx9_43.dll");
    if (!base) rh_fatal("cpu: d3dx9_43.dll not loaded");
    math_pin(base);
#if RECIP_K
    int ref = host_is_reference();
    if (ref && !O.cpu_emulate) { rh_log("cpu: the host's RSQRTSS / RCPSS are the reference's: d3dx9_43 as is\n"); return; }
    const IMAGE_NT_HEADERS32 *nt = (const void *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != D3DX_STAMP)
        rh_fatal("cpu: this CPU's RSQRTSS / RCPSS differ from the reference's and d3dx9_43.dll is not the reference build "
                 "(stamp %08lx): its sites are unknown", nt->FileHeader.TimeDateStamp);
    patch(base);
    rh_log("cpu: %u RSQRTSS / RCPSS / RCPPS sites of d3dx9_43 answer the reference CPU's tables (%s)\n",
           (unsigned)(sizeof D3DX_SITES / sizeof *D3DX_SITES), ref ? "--cpu-emulate on the reference CPU" : "the host's differ");
#endif
}

/* ======================================================================== the probe */
#define THREADS 8
typedef void chunk_fn(uint32_t chunk, void *ctx);
static struct { chunk_fn *fn; void *ctx; uint32_t n; volatile LONG next; } g_par;
static DWORD WINAPI par_main(LPVOID arg)
{
    for (uint32_t c; (c = (uint32_t)InterlockedIncrement(&g_par.next) - 1) < g_par.n; ) g_par.fn(c, g_par.ctx);
    return 0;
}
static void parallel(chunk_fn *fn, void *ctx, uint32_t n)
{
    g_par.fn = fn; g_par.ctx = ctx; g_par.n = n; g_par.next = 0;
    HANDLE t[THREADS];
    for (int i = 0; i < THREADS; i++) t[i] = CreateThread(NULL, 0, par_main, NULL, 0, NULL);
    WaitForMultipleObjects(THREADS, t, TRUE, INFINITE);
    for (int i = 0; i < THREADS; i++) CloseHandle(t[i]);
}

typedef struct { const uint32_t *tab; int k, op; volatile LONG bad; volatile LONG first; } check_t;
static void check_chunk(uint32_t c, void *ctx)   /* 2^32 inputs in 256 chunks */
{
    check_t *k = ctx;
    uint32_t x = c << 24;
    LONG bad = 0;
    for (uint32_t i = 0; i < 1u << 24; i++, x++) {
        uint32_t h = k->op ? hw_rcp(x) : hw_rsqrt(x), e = k->op ? em_rcp(x, k->tab, k->k) : em_rsqrt(x, k->tab, k->k);
        if (h != e) { if (!bad++) InterlockedCompareExchange(&k->first, (LONG)x, 0); }
    }
    if (bad) InterlockedExchangeAdd(&k->bad, bad);
}
static volatile LONG g_rcpps_bad;
static void rcpps_chunk(uint32_t c, void *ctx)   /* every lane of RCPPS = RCPSS of it: 2^30 vectors over all 2^32 inputs */
{
    (void)ctx;
    uint32_t x = c << 22;
    LONG bad = 0;
    for (uint32_t i = 0; i < 1u << 22; i++, x++) {
        uint32_t v[4] = { x, x + 0x40000000u, x + 0x80000000u, x + 0xc0000000u }, r[4];
        __asm__ volatile(".arch push\n .arch .sse\n movups (%0), %%xmm0\n rcpps %%xmm0, %%xmm0\n movups %%xmm0, (%1)\n .arch pop"
                         :: "r"(v), "r"(r) : "memory");
        for (int j = 0; j < 4; j++) bad += r[j] != hw_rcp(v[j]);
    }
    if (bad) InterlockedExchangeAdd(&g_rcpps_bad, bad);
}

/* the output's low bits depend on the input's top k mantissa bits only: the smallest such k over all 2^23 mantissas */
static int fit_k(uint32_t (*f)(uint32_t), uint32_t base, uint32_t *all, int k)
{
    for (uint32_t m = 0; m < 1u << 23; m++) {
        all[m] = f(base | m);
        while (all[m] != all[m & ~((1u << (23 - k)) - 1)]) k++;
    }
    return k;
}

/* x87: op 0 fsincos, 1 fsin, 2 fcos over floats; 3 fpatan, 4 fyl2x, 5 f2xm1 over pseudo-random doubles */
static inline uint64_t mix(uint64_t h, uint64_t v) { h ^= v; h *= 0x9e3779b97f4a7c15ull; return h ^ h >> 29; }
static uint64_t mix80(uint64_t h, const long double *v)
{
    uint64_t lo; uint16_t hi;
    memcpy(&lo, v, 8); memcpy(&hi, (const uint8_t *)v + 8, 2);
    return mix(mix(h, lo), hi);
}
static const char *const X87_NAME[] = { "fsincos", "fsin", "fcos", "fpatan", "fyl2x", "f2xm1" };
static void x87_chunk(uint32_t c, void *ctx)
{
    uint64_t *out = ctx;
    int op = (int)(c >> 8);
    uint32_t block = c & 0xff;
    uint64_t h = 1469598103934665603ull, seed = (uint64_t)block * 0x2545f4914f6cdd1dull + (uint64_t)op + 1;
    uint32_t n = op < 3 ? 1u << 24 : 1u << 20;
    for (uint32_t i = 0; i < n; i++) {
        long double a, b;
        if (op < 3) {
            uint32_t bits = block << 24 | i;
            float f; memcpy(&f, &bits, 4);
            if (op == 0) __asm__ volatile("fsincos" : "=t"(b), "=u"(a) : "0"((long double)f));
            else if (op == 1) __asm__ volatile("fsin" : "=t"(a) : "0"((long double)f));
            else __asm__ volatile("fcos" : "=t"(a) : "0"((long double)f));
            h = mix80(h, &a);
            if (op == 0) h = mix80(h, &b);
            continue;
        }
        seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
        uint64_t s2 = seed * 0x9e3779b97f4a7c15ull;
        double u = (double)(int64_t)seed * 0x1p-63, v = (double)(int64_t)s2 * 0x1p-63;   /* [-1, 1) */
        if (op == 3) __asm__ volatile("fpatan" : "=t"(a) : "0"((long double)v), "u"((long double)u * (1 + (double)(seed & 1023))) : "st(1)");
        else if (op == 4) __asm__ volatile("fyl2x" : "=t"(a) : "0"((long double)(v < 0 ? -v : v) * (1 + (double)(seed & 0xffff))), "u"((long double)u) : "st(1)");
        else __asm__ volatile("f2xm1" : "=t"(a) : "0"((long double)u));
        h = mix80(h, &a);
    }
    out[c] = h;
}

void rh_cpu_probe(void)
{
    char path[MAX_PATH];
    snprintf(path, sizeof path, "%s\\cpu_probe.txt", O.rundir);
    FILE *f = fopen(path, "w");
    if (!f) rh_fatal("cpu-probe: cannot write %s", path);
    uint32_t *all = malloc(4u << 23);
    if (!all) rh_fatal("cpu-probe: out of memory");
    int k = 4, prev;
    do {   /* one k for both instructions and both exponent parities */
        prev = k;
        k = fit_k(hw_rsqrt, 127u << 23, all, k);
        k = fit_k(hw_rsqrt, 128u << 23, all, k);
        k = fit_k(hw_rcp, 127u << 23, all, k);
    } while (k != prev && k < 20);
    fprintf(f, "recip K=%d\n", k);
    rh_log("cpu-probe: RSQRTSS / RCPSS depend on %d mantissa bits\n", k);
    uint32_t *rsq = malloc(4u << (k + 1)), *rcp = malloc(4u << k);
    for (uint32_t i = 0; i < 2u << k; i++) rsq[i] = hw_rsqrt((127u + (i >> k)) << 23 | (i & ((1u << k) - 1)) << (23 - k));
    for (uint32_t i = 0; i < 1u << k; i++) rcp[i] = hw_rcp(127u << 23 | i << (23 - k));
    for (int op = 0; op < 2; op++) {
        check_t c = { op ? rcp : rsq, k, op, 0, 0 };
        parallel(check_chunk, &c, 256);
        fprintf(f, "emulation %s: %ld mismatches of 4294967296 (first %08lx)\n", op ? "rcpss" : "rsqrtss", c.bad, c.first);
        rh_log("cpu-probe: emulation %s: %ld mismatches\n", op ? "rcpss" : "rsqrtss", c.bad);
    }
    parallel(rcpps_chunk, NULL, 256);
    fprintf(f, "rcpps lanes vs rcpss: %ld mismatches\n", g_rcpps_bad);
    fflush(f);
    static uint64_t h[6 * 256];
    parallel(x87_chunk, h, 6 * 256);
    for (int op = 0; op < 6; op++)
        for (int b = 0; b < 256; b++) fprintf(f, "x87 %s %02x %016llx\n", X87_NAME[op], b, (unsigned long long)h[op * 256 + b]);
    fclose(f);
    snprintf(path, sizeof path, "%s\\recip_ref.h", O.rundir);
    if ((f = fopen(path, "w"))) {
        char brand[52] = { 0 };
        for (uint32_t i = 0; i < 3; i++) {
            uint32_t *w = (uint32_t *)(brand + 16 * i);
            __asm__ volatile("cpuid" : "=a"(w[0]), "=b"(w[1]), "=c"(w[2]), "=d"(w[3]) : "a"(0x80000002u + i), "c"(0));
        }
        fprintf(f, "/* rh_recip_ref.h — RSQRTSS / RCPSS of the reference CPU (rh_cpu.c), measured on \"%s\" by `rhost.py boot\n"
                   " * --extra=--cpu-probe` (recip_ref.h of the run): inputs 1.m (RSQ: [p] also 2·1.m), m = the top RECIP_K mantissa bits. */\n"
                   "#define RECIP_K %d\n", brand, k);
        for (int t = 0; t < 2; t++) {
            uint32_t n = t ? 1u << k : 2u << k;
            fprintf(f, "static const uint32_t %s[%u] = {", t ? "RCP_REF" : "RSQ_REF", n);
            for (uint32_t i = 0; i < n; i++) fprintf(f, "%s0x%08x,", i % 8 ? " " : "\n    ", (t ? rcp : rsq)[i]);
            fprintf(f, "\n};\n");
        }
        fclose(f);
    }
    rh_log("RESULT status=ok reason=cpu-probe frame=0\n");
    ExitProcess(0);
}
