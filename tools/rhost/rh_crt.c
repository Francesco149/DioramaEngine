/* rh_crt.c — crtcheck: the port's CRT math (src/crtm.c) against retail's own __CIacos / __CIasin / __CIatan / __CIpow /
 * __CIlog on identical inputs, in-process. Opt-in only (`rhost --crtcheck`, `rhost.py crtcheck`): it calls retail's CRT
 * (errno, the MXCSR flags) and ends the run, so it never runs in boot / run / corpus / hybrid. It runs at the first
 * Present: retail's CRT initialisers have run (__use_sse2_mathfcns set as in game), D3D's CreateDevice too.
 *
 * Each retail call goes through the dispatch stub exactly as game code calls it (st0 in — pow: st1 = x, st0 = y — st0
 * out, stored as 80 bits) with garbage in xmm0..7 (the bodies keep some callers' high lanes: none may reach a result);
 * the port's long double result is compared bit for bit. Inputs: edge values (±0, denormals, ±inf, NaNs with payloads,
 * domain edges and each body's branch thresholds ± a few ulps), every exponent, uniform random bit patterns, random
 * floats (game callers pass floats), domain-focused ranges; pow: their pairs, integral / odd / even y for x < 0, the
 * over- / underflow boundaries. All of it under each x87 control word: 0x007F (in-game, 24-bit), 0x027F (the CRT's
 * default, 53-bit), 0x037F (64-bit: the title before the first map change), MXCSR 0x1FA1 (in-game).
 * Log: `crtcheck <fn> cw=XXXX: N inputs, M mismatches[ (first: x=… y=… port=… retail=…)]`, then
 * `crtcheck: PASS|FAIL total=… mismatches=…`. */
#pragma GCC target("sse2")                /* the xmm garbage loads */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "crtm.h"

typedef void (*crt_log_fn)(const char *fmt, ...);

#define VA_ACOS 0x4fa710u   /* __CIacos */
#define VA_ASIN 0x4fa860u   /* __CIasin */
#define VA_ATAN 0x4fc2c0u   /* __CIatan */
#define VA_POW  0x4fa9e0u   /* __CIpow */
#define VA_LOG  0x4fcf70u   /* __CIlog */

static uint64_t g_rs = 0x9e3779b97f4a7c15u;
static uint64_t rnd(void) { g_rs ^= g_rs >> 12; g_rs ^= g_rs << 25; g_rs ^= g_rs >> 27; return g_rs * 0x2545f4914f6cdd1du; }
static double dbl(uint64_t b) { double d; memcpy(&d, &b, 8); return d; }
static uint64_t bits(double d) { uint64_t b; memcpy(&b, &d, 8); return b; }

static uint8_t g_junk[128] __attribute__((aligned(16)));
static void junk_next(void)
{
    uint32_t k = (uint32_t)rnd() & 3u;
    for (int i = 0; i < 16; i++) {
        uint64_t v = k == 0 ? 0 : k == 1 ? ~0ull : k == 2 ? 0x7ff8000000000000ull | (rnd() >> 13) : rnd();
        memcpy(g_junk + 8 * i, &v, 8);
    }
}

static long double __attribute__((noinline)) r_call1(uint32_t fn, double x)
{
    long double r;
    const uint8_t *j = g_junk;
    __asm__ volatile(
        "movdqu 0(%[j]), %%xmm0\n\tmovdqu 16(%[j]), %%xmm1\n\tmovdqu 32(%[j]), %%xmm2\n\tmovdqu 48(%[j]), %%xmm3\n\t"
        "movdqu 64(%[j]), %%xmm4\n\tmovdqu 80(%[j]), %%xmm5\n\tmovdqu 96(%[j]), %%xmm6\n\tmovdqu 112(%[j]), %%xmm7\n\t"
        "fldl %[x]\n\t"
        "call *%[fn]\n\t"
        "fstpt %[r]\n\t"
        : [r] "=m"(r) : [x] "m"(x), [fn] "r"(fn), [j] "r"(j)
        : "eax", "ecx", "edx", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "memory", "cc");
    return r;
}
static long double __attribute__((noinline)) r_call2(uint32_t fn, double x, double y)
{
    long double r;
    const uint8_t *j = g_junk;
    __asm__ volatile(
        "movdqu 0(%[j]), %%xmm0\n\tmovdqu 16(%[j]), %%xmm1\n\tmovdqu 32(%[j]), %%xmm2\n\tmovdqu 48(%[j]), %%xmm3\n\t"
        "movdqu 64(%[j]), %%xmm4\n\tmovdqu 80(%[j]), %%xmm5\n\tmovdqu 96(%[j]), %%xmm6\n\tmovdqu 112(%[j]), %%xmm7\n\t"
        "fldl %[x]\n\t"
        "fldl %[y]\n\t"
        "call *%[fn]\n\t"
        "fstpt %[r]\n\t"
        : [r] "=m"(r) : [x] "m"(x), [y] "m"(y), [fn] "r"(fn), [j] "r"(j)
        : "eax", "ecx", "edx", "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7", "memory", "cc");
    return r;
}

/* the port through pointers (nothing folded) */
static double (*volatile p_acos)(double) = crt_ci_acos;
static double (*volatile p_asin)(double) = crt_ci_asin;
static long double (*volatile p_atan)(double) = crt_ci_atan;
static double (*volatile p_pow)(double, double) = crt_ci_pow;
static double (*volatile p_log)(double) = crt_ci_log;

typedef struct { const char *name; uint32_t va; int fn; uint64_t n, bad, ebad; uint64_t fx, fy; uint8_t fp[10], fr[10]; int fpe, fre; } crt_stat;

static int *(*g_retail_errno)(void);                  /* retail's _errno 0x501280 (the caller passes it) */
static int g_port_errno;
static int *port_errno(void) { return &g_port_errno; }

static void ld10(uint8_t o[10], long double v) { memcpy(o, &v, 10); }
static void put80(char *s, const uint8_t b[10]) { snprintf(s, 24, "%02x%02x:%02x%02x%02x%02x%02x%02x%02x%02x", b[9], b[8], b[7], b[6], b[5], b[4], b[3], b[2], b[1], b[0]); }

static void one(crt_stat *s, double x, double y)
{
    long double p, r;
    junk_next();
    *g_retail_errno() = 0x5a5a;
    g_port_errno = 0x5a5a;
    switch (s->fn) {
    case 0: p = p_acos(x); r = r_call1(s->va, x); break;
    case 1: p = p_asin(x); r = r_call1(s->va, x); break;
    case 2: p = p_atan(x); r = r_call1(s->va, x); break;
    case 3: p = p_pow(x, y); r = r_call2(s->va, x, y); break;
    default: p = p_log(x); r = r_call1(s->va, x); break;
    }
    uint8_t pb[10], rb[10];
    ld10(pb, p); ld10(rb, r);
    int re = *g_retail_errno(), pe = g_port_errno;
    s->n++;
    if (memcmp(pb, rb, 10) || re != pe) {
        if (re != pe) s->ebad++;
        if (!s->bad++) { s->fx = bits(x); s->fy = bits(y); memcpy(s->fp, pb, 10); memcpy(s->fr, rb, 10); s->fpe = pe; s->fre = re; }
    }
}

/* edge values every function sees, plus each body's thresholds */
static const uint64_t k_edge[] = {
    0x0000000000000000u, 0x0000000000000001u, 0x0000000000000002u, 0x00000000ffffffffu, 0x0000000100000000u,
    0x0007ffffffffffffu, 0x0008000000000000u, 0x000fffffffffffffu, 0x0010000000000000u, 0x0010000000000001u,
    0x001fffffffffffffu, 0x0020000000000000u, 0x0200000000000000u, 0x3c90000000000000u, 0x3ca0000000000000u,
    0x3cb0000000000000u, 0x3e40000000000000u, 0x3e3fffffffffffffu, 0x3e50000000000000u, 0x3f50000000000000u,
    0x3fa0000000000000u, 0x3f9fffffffffffffu, 0x3fb0000000000000u, 0x3fd8000000000000u, 0x3fd7ffffffffffffu,
    0x3fe0000000000000u, 0x3fdfffffffffffffu, 0x3fe0000000000001u, 0x3fe8000000000000u, 0x3fec000000000000u,
    0x3fee000000000000u, 0x3fef000000000000u, 0x3fef800000000000u, 0x3fefc00000000000u, 0x3fefe00000000000u,
    0x3feff00000000000u, 0x3feffffffffffffeu, 0x3fefffffffffffffu, 0x3ff0000000000000u, 0x3ff0000000000001u,
    0x3ff0000000000002u, 0x3ff0000100000000u, 0x3ff8000000000000u, 0x4000000000000000u, 0x4008000000000000u,
    0x401fffffffffffffu, 0x4020000000000000u, 0x4020000000000001u, 0x4024000000000000u, 0x400921fb54442d18u,
    0x3ff921fb54442d18u, 0x434d02967c31cdb5u, 0x434d02967c31cdb4u, 0x434d02967c31cdb6u, 0x4330000000000000u,
    0x4340000000000000u, 0x4350000000000000u, 0x43e0000000000000u, 0x43f0000000000000u, 0x7fdfffffffffffffu,
    0x7fe0000000000000u, 0x7feffffffffffffeu, 0x7fefffffffffffffu, 0x7ff0000000000000u, 0x7ff0000000000001u,
    0x7ff0000000000002u, 0x7ff4000000000000u, 0x7ff7ffffffffffffu, 0x7ff8000000000000u, 0x7ff8000000000001u,
    0x7ffc000000000000u, 0x7fffffffffffffffu, 0x3f80000000000000u, 0x40862e42fefa39efu, 0x408ff00000000000u,
    0x4090000000000000u, 0x4090c80000000000u, 0x40c0000000000000u, 0x3fb999999999999au, 0x3feccccccccccccdu,
    0x3ff199999999999au, 0x4059000000000000u, 0x408f400000000000u, 0x41dfffffffc00000u, 0x41e0000000000000u,
};

static void edges_unary(crt_stat *s)
{
    int n = (int)(sizeof k_edge / sizeof k_edge[0]);
    for (int i = 0; i < n; i++)
        for (int sg = 0; sg < 2; sg++)
            for (int d = -4; d <= 4; d++) {
                uint64_t b = k_edge[i] + (uint64_t)(int64_t)d;
                one(s, dbl(b | (sg ? 0x8000000000000000u : 0)), 0);
            }
    for (uint32_t e = 0; e < 2048; e++)                  /* every exponent, both signs */
        for (int k = 0; k < 24; k++) {
            uint64_t m = k == 0 ? 0 : k == 1 ? 0x000fffffffffffffu : rnd() & 0x000fffffffffffffu;
            one(s, dbl(((uint64_t)e << 52) | m), 0);
            one(s, dbl(0x8000000000000000u | ((uint64_t)e << 52) | m), 0);
        }
}

static double rand_float(void)
{
    uint32_t u = (uint32_t)rnd(); float f; memcpy(&f, &u, 4); return (double)f;
}
static double rand_unit(void) { return (double)(rnd() >> 11) * 0x1p-53; }

static void randoms_unary(crt_stat *s, uint32_t nrand)
{
    for (uint32_t i = 0; i < nrand; i++) one(s, dbl(rnd()), 0);                     /* every bit pattern */
    for (uint32_t i = 0; i < nrand / 2; i++) one(s, rand_float(), 0);               /* floats */
    for (uint32_t i = 0; i < nrand; i++) {                                          /* the domain: |x| <= 1 / > 0 */
        double u = rand_unit();
        switch (s->fn) {
        case 0: case 1: one(s, (rnd() & 1) ? u : -u, 0); one(s, (double)(float)((rnd() & 1) ? u : -u), 0); break;
        case 2: one(s, (rnd() & 1 ? 1 : -1) * u * 16.0, 0); one(s, dbl(rnd() & 0x7fffffffffffffffu), 0); break;
        default: one(s, u * 4.0, 0); one(s, dbl(rnd() & 0x7fffffffffffffffu), 0); break;
        }
    }
}

static void pow_inputs(crt_stat *s, uint32_t nrand)
{
    static const double ys[] = { 0.0, -0.0, 1.0, -1.0, 2.0, -2.0, 3.0, -3.0, 0.5, -0.5, 1.5, 0.25, 10.0, -10.0, 100.0,
                                 1023.0, 1024.0, 1025.0, -1022.0, -1074.0, -1075.0, 0x1p52, 0x1p52 + 1, 0x1p53, 0x1p53 + 2,
                                 0x1p63, 1e20, 1e300, -1e300, 4.5, 7.0, 1.0 / 3.0, 2.2, 1.8, 0.1 };
    int ne = (int)(sizeof k_edge / sizeof k_edge[0]);
    for (int i = 0; i < ne; i++)
        for (int j = 0; j < ne; j++)
            for (int sg = 0; sg < 4; sg++) {
                uint64_t bx = k_edge[i] | ((sg & 1) ? 0x8000000000000000u : 0), by = k_edge[j] | ((sg & 2) ? 0x8000000000000000u : 0);
                one(s, dbl(bx), dbl(by));
                one(s, dbl(bx + 1), dbl(by));
                one(s, dbl(bx), dbl(by - 1));
            }
    for (int i = 0; i < ne; i++)
        for (int j = 0; j < (int)(sizeof ys / sizeof ys[0]); j++)
            for (int sg = 0; sg < 2; sg++) {
                double x = dbl(k_edge[i] | (sg ? 0x8000000000000000u : 0));
                one(s, x, ys[j]); one(s, x, -ys[j]);
            }
    for (int k = -40; k <= 40; k++)                                                  /* x < 0, integral y: odd / even */
        for (int i = 0; i < 200; i++) {
            double x = -(rand_unit() * 8.0);
            one(s, x, (double)k);
            one(s, -dbl(rnd() & 0x7fffffffffffffffu), (double)k);
            one(s, x, (double)k + 0.5);
        }
    for (uint32_t i = 0; i < nrand / 8; i++) {                                       /* the over- / underflow boundaries */
        double x = 1.0 + rand_unit() * 15.0, l2 = 0;
        for (double t = x; t >= 2.0; t /= 2.0) l2 += 1.0;                            /* rough log2 */
        double edge = (rnd() & 1) ? 1024.0 : ((rnd() & 1) ? -1022.0 : -1074.0);
        double y = edge / (l2 + 0.5 + rand_unit() * 0.5) * (1.0 + (rand_unit() - 0.5) * 0x1p-8);
        one(s, x, y); one(s, 1.0 / x, y); one(s, -x, (double)(int64_t)y); one(s, -x, (double)((int64_t)y | 1));
    }
    for (uint32_t i = 0; i < nrand / 8; i++) {                                       /* x near 1, huge y */
        double x = dbl(0x3ff0000000000000u + (rnd() & 0xffffffu) - 0x800000u), y = dbl(0x4300000000000000u + (rnd() & 0x00ffffffffffffffu));
        one(s, x, y); one(s, x, -y);
    }
    for (uint32_t i = 0; i < nrand; i++) one(s, dbl(rnd()), dbl(rnd()));             /* every bit pattern */
    for (uint32_t i = 0; i < nrand; i++) one(s, rand_float(), rand_float());         /* floats */
    for (uint32_t i = 0; i < nrand; i++) {                                           /* the game's ranges */
        one(s, (double)(float)(rand_unit() * 10.0), (double)(float)(rand_unit() * 4.0));
        one(s, rand_unit() * 0x1p20 + 0x1p-20, (rand_unit() - 0.5) * 200.0);
        one(s, dbl(rnd() & 0x7fffffffffffffffu), (rand_unit() - 0.5) * 8.0);
    }
}

/* run every function under each control word; returns the mismatch total */
uint64_t crt_check_run(crt_log_fn log, uint32_t nrand, int *(*retail_errno)(void))
{
    static const uint16_t cws[] = { 0x007f, 0x027f, 0x037f };
    static const char *names[] = { "acos", "asin", "atan", "pow", "log" };
    static const uint32_t vas[] = { VA_ACOS, VA_ASIN, VA_ATAN, VA_POW, VA_LOG };
    uint16_t cw0; uint32_t mx0, mx = 0x1fa1u;
    __asm__ volatile("fnstcw %0\n\tstmxcsr %1" : "=m"(cw0), "=m"(mx0));
    log("crtcheck: start cw=%04x mxcsr=%08x use_sse2_mathfcns=%u nrand=%u\n", cw0, mx0, *(volatile uint32_t *)(uintptr_t)0x5e782cu, nrand);
    for (int b = 0; b < g_crtm_nblocks; b++)
        if (memcmp(g_crtm_blocks[b].p, (const void *)(uintptr_t)g_crtm_blocks[b].va, g_crtm_blocks[b].n))
            log("crtcheck: table at %08x differs from retail\n", g_crtm_blocks[b].va);
    uint64_t total = 0, bad = 0;
    int *(*keep)(void) = g_crtm_errno;
    g_retail_errno = retail_errno;
    g_crtm_errno = port_errno;
    for (int c = 0; c < 3; c++)
        for (int f = 0; f < 5; f++) {
            crt_stat s = { names[f], vas[f], f, 0, 0, 0, 0, 0, { 0 }, { 0 }, 0, 0 };
            g_rs = 0x9e3779b97f4a7c15u ^ (uint64_t)(f * 7919 + 1);
            uint16_t cw = cws[c];
            __asm__ volatile("fldcw %0\n\tldmxcsr %1" : : "m"(cw), "m"(mx));
            if (f == 3) pow_inputs(&s, nrand); else { edges_unary(&s); randoms_unary(&s, nrand); }
            __asm__ volatile("fldcw %0\n\tldmxcsr %1" : : "m"(cw0), "m"(mx0));
            total += s.n; bad += s.bad;
            if (!s.bad) log("crtcheck %s cw=%04x: %llu inputs, 0 mismatches (errno too)\n", s.name, cw, (unsigned long long)s.n);
            else {
                char pp[24], rr[24];
                put80(pp, s.fp); put80(rr, s.fr);
                log("crtcheck %s cw=%04x: %llu inputs, %llu mismatches, %llu of them errno (first: x=%016llx y=%016llx port=%s errno %d retail=%s errno %d)\n", s.name, cw, (unsigned long long)s.n, (unsigned long long)s.bad, (unsigned long long)s.ebad,
                    (unsigned long long)s.fx, (unsigned long long)s.fy, pp, s.fpe, rr, s.fre);
            }
        }
    g_crtm_errno = keep;
    log("crtcheck: %s total=%llu mismatches=%llu\n", bad ? "FAIL" : "PASS", (unsigned long long)total, (unsigned long long)bad);
    return bad;
}
