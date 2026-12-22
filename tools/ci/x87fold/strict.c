/* strict.c — LD_PRELOAD for gcc's cc1 (tools/ci/x87_fold_check.py): real_arithmetic (gcc/real.cc), the one routine every constant
 * + - * / goes through (tree folding, RTL simplification, ranges), also reports "inexact" when the exact result does not fit the
 * x87's 24-bit precision (cw 007f). With -frounding-math gcc drops every inexact fold, so nothing is folded that the CPU would
 * round differently under 007f. frange_arithmetic (gcc/range-op-float.cc: the bounds of a value range) rounds its bound outwards to
 * 24 bits as well, so no comparison is decided from a range the 24-bit result can leave. X87FOLD_LOG=file: one line per such operation (function, operation, operands, result, caller). */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <execinfo.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

typedef bool arith_fn(void *r, int code, const void *a, const void *b);
static arith_fn *g_arith;
static void (*g_hex)(char *, const void *, size_t, size_t, int);
typedef struct { const char *file; int line, column; void *data; bool sysp; } xloc;
static xloc (*g_expand)(uint64_t);
static uint64_t *g_loc;
static const char *(*g_fname)(void);
static const char *(*g_code_name)(int);
typedef struct { uint64_t w[4]; } real;   /* gcc 15's real_value: class / sign / exponent, 192 bits */
typedef void range_fn(int code, void *type, real *r, const real *a, const real *b, const real *inf);
static range_fn *g_range;
static void (*g_convert)(real *, const void *fmt, const real *);
static bool (*g_nextafter)(real *, const void *fmt, const real *, const real *);
static bool (*g_less)(const real *, const real *);
static const void *g_single;
typedef struct { void *at; uint8_t old[14], new[14]; } patch;
static patch g_pa, g_pr;
static void on(patch *p) { memcpy(p->at, p->new, 14); }
static void off(patch *p) { memcpy(p->at, p->old, 14); }
static FILE *g_log;

/* significant bits of real_to_hexadecimal's "[-]0x0.hhhhp+e" */
static int sig_bits(const char *s)
{
    int first = -1, last = -1, bit = 0;
    if (*s == '-' || *s == '+') s++;
    if (s[0] != '0' || s[1] != 'x') return 0;   /* Inf / NaN */
    for (s += 2; *s && *s != 'p'; s++) {
        int c = *s;
        if (c == '.') continue;
        c = c <= '9' ? c - '0' : (c | 32) - 'a' + 10;
        for (int i = 3; i >= 0; i--, bit++)
            if (c >> i & 1) { if (first < 0) first = bit; last = bit; }
    }
    return first < 0 ? 0 : last - first + 1;
}

static bool hook(void *r, int code, const void *a, const void *b)
{
    char ha[96] = "", hb[96] = "", hr[96];
    if (g_log) { g_hex(ha, a, sizeof ha, 0, 1); if (b) g_hex(hb, b, sizeof hb, 0, 1); }   /* before: r may alias a */
    off(&g_pa);
    bool inexact = g_arith(r, code, a, b);
    on(&g_pa);
    g_hex(hr, r, sizeof hr, 0, 1);
    bool wide = inexact || sig_bits(hr) > 24;
    if (wide && g_log) {
        void *bt[6] = { 0 };
        int n = backtrace(bt, 6);
        xloc x = g_expand(*g_loc);
        fprintf(g_log, "%s:%d\t%s\t%s\t%s\t%s\t%s\t%s\t", x.file ? x.file : "?", x.line, g_fname(), g_code_name(code), ha, hb, hr, inexact ? "inexact" : "exact>24");
        for (int i = 1; i < n; i++) { Dl_info d; fprintf(g_log, "%s ", dladdr(bt[i], &d) && d.dli_sname ? d.dli_sname : "?"); }
        fputc('\n', g_log);
    }
    return wide;
}

static void range_hook(int code, void *type, real *r, const real *a, const real *b, const real *inf)
{
    off(&g_pr);
    g_range(code, type, r, a, b, inf);
    on(&g_pr);
    real x = *r, f, z;
    g_convert(&f, g_single, &x);
    bool up = g_less(&x, inf);            /* inf = +Inf: an upper bound */
    if (up ? g_less(&f, &x) : g_less(&x, &f) && g_less(inf, &x)) { g_nextafter(&z, g_single, &f, inf); f = z; }
    *r = f;
}

static void hook_at(patch *p, void *at, void *to)
{
    long pg = sysconf(_SC_PAGESIZE);
    uintptr_t b = (uintptr_t)at & ~(uintptr_t)(pg - 1);
    if (mprotect((void *)b, 2 * pg, PROT_READ | PROT_WRITE | PROT_EXEC)) { perror("x87fold: mprotect"); _exit(3); }
    p->at = at;
    memcpy(p->old, at, 14);
    p->new[0] = 0xff; p->new[1] = 0x25; memset(p->new + 2, 0, 4);   /* jmp [rip] */
    memcpy(p->new + 6, &to, 8);
    on(p);
}

__attribute__((constructor)) static void init(void)
{
    g_arith = (arith_fn *)dlsym(RTLD_DEFAULT, "_Z15real_arithmeticP10real_valueiPKS_S2_");
    if (!g_arith) return;   /* not cc1 (the driver, as): nothing to do; the checker's self-test proves that cc1 was hooked */
    g_hex = dlsym(RTLD_DEFAULT, "_Z19real_to_hexadecimalPcPK10real_valuemmi");
    g_expand = dlsym(RTLD_DEFAULT, "_Z15expand_locationm");
    g_loc = dlsym(RTLD_DEFAULT, "input_location");
    g_fname = dlsym(RTLD_DEFAULT, "_Z21current_function_namev");
    g_code_name = dlsym(RTLD_DEFAULT, "_Z18get_tree_code_name9tree_code");
    g_range = (range_fn *)dlsym(RTLD_DEFAULT, "_Z17frange_arithmetic9tree_codeP9tree_nodeR10real_valueRKS2_S5_S5_");
    g_convert = dlsym(RTLD_DEFAULT, "_Z12real_convertP10real_value13format_helperPKS_");
    g_nextafter = dlsym(RTLD_DEFAULT, "_Z14real_nextafterP10real_value13format_helperPKS_S3_");
    g_less = dlsym(RTLD_DEFAULT, "_Z9real_lessPK10real_valueS1_");
    g_single = dlsym(RTLD_DEFAULT, "ieee_single_format");
    if (!g_range || !g_convert || !g_nextafter || !g_less || !g_single || !g_hex || !g_expand || !g_loc || !g_fname || !g_code_name) { fputs("x87fold: cc1 without the expected symbols\n", stderr); _exit(3); }
    const char *l = getenv("X87FOLD_LOG");
    if (l && *l) g_log = fopen(l, "a");
    hook_at(&g_pa, (void *)g_arith, (void *)hook);
    hook_at(&g_pr, (void *)g_range, (void *)range_hook);
}
