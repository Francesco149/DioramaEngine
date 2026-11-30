/* crt_special_diff.c — differential test of the port's _CIatan2 / _CIfmod (src/crt.c: the class dispatch, every handler,
 * cintrinexit, _87except, _handle_exc) and _strnicmp / _strnicmp_l / __ascii_strnicmp (src/crt_ctype.c) against retail's
 * own code: the user's ys6_win_dx9.exe mapped at its image base (0x400000; this exe lives at 0x10000000), retail's
 * functions called by address beside the ports on the same inputs. Nothing of retail's is in this source or the binary.
 *
 *   tools/crtdiff/run_crt_special_diff.sh [N] [NSTR]    (build + run on the Windows box; see there)
 *   crt_special_diff.exe <ys6_win_dx9.exe> [n_random_pairs_per_cw] [n_string_pairs]
 *   crt_special_diff.exe <ys6_win_dx9.exe> show <atan2|fmod> <cw hex> <st1 se:mant> <st0 se:mant> ...   (single cases)
 *
 * Retail is patched in memory (the mapped copy only) where it would reach its uninitialised CRT: _getptd_noexit 0x4feb2f
 * returns a fake per-thread block (retail's errno = its +8; its locale pointers the test's), _invalid_parameter 0x4fbee8
 * counts and returns. The port's errno / ptd / handler are this file's.
 *
 * atan2 / fmod: retail called as game code calls it (fldt st1, fldt st0, call, st0 out) and the port (crt_atan2 / crt_fmod)
 * under the same caller word, the status flags cleared before: compared, the 80-bit result, errno, the control word after
 * and the sticky status flags (sw & 0x7f: IE DE ZE OE UE PE SF; the condition codes after a call are not a contract — the
 * next compare overwrites them — and depend on the compiler's moves after the port returns). Inputs: every special class
 * × every other (±0, 80-bit denormals and pseudo-denormals, double / float denormals and edges, ±inf, quiet / signalling
 * NaNs with payloads, pseudo-NaN / pseudo-inf / unnormals, the largest and smallest normals), then random 80-bit patterns
 * (edge exponents), doubles and floats as the callers load them (fld qword / dword), and correlated pairs (the exponent
 * gap of fpatan's double underflow — the truncating denormal path — and of fprem's long loops), under the caller words
 * 0x007F (in game: 24-bit), 0x027F (the CRT's default), 0x037F, and the rounding modes 0x047F / 0x087F / 0x0C7F.
 *
 * strnicmp: random byte strings (letters in both cases, bytes ≥ 0x80, embedded NULs, equal prefixes, case-flipped copies)
 * with n = 0 / small / around the length / huge / > INT_MAX, NULL operands; __ascii_strnicmp; _strnicmp_l with an explicit
 * locale (the C ctype → the ascii path; CP932-like tables with mb_cur_max 2 → _isctype_l; random fold tables, mb_cur_max
 * 1 and 2); _strnicmp with __locale_changed 0 (the "C" path) and 1 (WinMain's "jpn": the thread's locale, through the
 * fake ptd, owned / not owned). Compared: the result, errno, the handler calls, the ptd's _ownlocale after. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "crtm.h"
#include "crt_locale.h"

/* ---- the port's externs this harness provides (crt_core.c / crtm.c in the real builds) ---- */
static int32_t g_perr;
static int g_pinv;
static uint8_t g_pptd[0x400] __attribute__((aligned(16)));
int32_t *crt_errno(void) { return &g_perr; }
void crt_invalid_parameter(void) { g_pinv++; }
uint8_t *crt_getptd(void) { return g_pptd; }
static int *p_errno(void) { return (int *)&g_perr; }
int *(*g_crtm_errno)(void);
/* never reached by the tested paths: symbols for the linker (crt_locale.c / crt_ctype.c reference the rest of the CRT) */
#define STUB(n) __asm__(".globl _" #n "\n_" #n ":\n\tud2\n");
STUB(crt_amsg_exit) STUB(crt_calloc_crt) STUB(crt_free) STUB(crt_freea) STUB(crt_invoke_watson) STUB(crt_itoa_s)
STUB(crt_lock) STUB(crt_unlock) STUB(crt_malloc) STUB(crt_malloc_crt) STUB(crt_memcmp) STUB(crt_memcpy) STUB(crt_memset)
STUB(crt_strcat_s) STUB(crt_strcmp) STUB(crt_strcpy_s) STUB(crt_strcspn) STUB(crt_strlen) STUB(crt_strncpy_s)
STUB(crt_updatetmbcinfo) STUB(crt_fltin2)

/* ---- retail's image ---- */
static int map_exe(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc((size_t)n);
    if (fread(d, 1, (size_t)n, f) != (size_t)n) return -1;
    fclose(f);
    const uint32_t pe = *(uint32_t *)(d + 0x3c);
    const uint16_t nsec = *(uint16_t *)(d + pe + 6), opt = *(uint16_t *)(d + pe + 20);
    const uint32_t base = *(uint32_t *)(d + pe + 24 + 28), size = *(uint32_t *)(d + pe + 24 + 56);
    if (base != 0x400000u) return -2;
    uint8_t *img = VirtualAlloc((void *)(uintptr_t)base, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (img != (uint8_t *)(uintptr_t)base) img = VirtualAlloc((void *)(uintptr_t)base, size, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (img != (uint8_t *)(uintptr_t)base) return -3;
    memcpy(img, d, 0x1000);
    for (int i = 0; i < nsec; i++) {
        const uint8_t *s = d + pe + 24 + opt + 40 * i;
        const uint32_t vs = *(uint32_t *)(s + 8), va = *(uint32_t *)(s + 12), rs = *(uint32_t *)(s + 16), ra = *(uint32_t *)(s + 20);
        memcpy(img + va, d + ra, rs < vs ? rs : vs);
    }
    free(d);
    return 0;
}

static uint8_t g_rptd[0x400] __attribute__((aligned(16)));
static volatile int32_t g_rinv;
static void patch(void)
{
    uint8_t *p = (uint8_t *)0x4feb2f;                       /* _getptd_noexit: mov eax, g_rptd; ret */
    p[0] = 0xb8, memcpy(p + 1, &(uint32_t){ (uint32_t)(uintptr_t)g_rptd }, 4), p[5] = 0xc3;
    p = (uint8_t *)0x4fbee8;                                /* _invalid_parameter: inc dword [g_rinv]; ret */
    p[0] = 0xff, p[1] = 0x05, memcpy(p + 2, &(uint32_t){ (uint32_t)(uintptr_t)&g_rinv }, 4), p[6] = 0xc3;
    FlushInstructionCache(GetCurrentProcess(), (void *)0x400000, 0x200000);
}
#define R_ERRNO (*(int32_t *)(g_rptd + 8))

static uint64_t g_rs = 0x6a09e667f3bcc909u;
static uint64_t rnd(void) { g_rs ^= g_rs >> 12; g_rs ^= g_rs << 25; g_rs ^= g_rs >> 27; return g_rs * 0x2545f4914f6cdd1du; }

/* ================= atan2 / fmod ================= */
typedef struct { uint8_t b[10]; } f80;
typedef struct { uint8_t r[10]; uint16_t sw, cw; int32_t err; } outc;

static f80 mk(int s, uint32_t e, uint64_t m)
{
    f80 v;
    memcpy(v.b, &m, 8);
    const uint16_t se = (uint16_t)((e & 0x7fff) | (s ? 0x8000 : 0));
    memcpy(v.b + 8, &se, 2);
    return v;
}
static f80 from_dbl(uint64_t bits)
{
    double d;
    f80 v;
    memcpy(&d, &bits, 8);
    __asm__ volatile("fldl %1\n\tfstpt %0" : "=m"(v) : "m"(d));
    return v;
}
static f80 from_flt(uint32_t bits)
{
    float d;
    f80 v;
    memcpy(&d, &bits, 4);
    __asm__ volatile("flds %1\n\tfstpt %0" : "=m"(v) : "m"(d));
    return v;
}

static void __attribute__((noinline)) r_call(uint32_t fn, const f80 *a1, const f80 *a0, uint16_t cw, outc *o)
{
    R_ERRNO = 0x5a5a;
    __asm__ volatile("fldcw %[cw]\n\tfnclex\n\t"
                     "fldt %[a1]\n\tfldt %[a0]\n\t"
                     "call *%[fn]\n\t"
                     "fnstsw %[sw]\n\tfnstcw %[ocw]\n\tfstpt %[r]\n\t"
                     : [r] "=m"(o->r), [sw] "=m"(o->sw), [ocw] "=m"(o->cw)
                     : [a1] "m"(*a1), [a0] "m"(*a0), [fn] "r"(fn), [cw] "m"(cw)
                     : "eax", "ecx", "edx", "memory", "cc");
    o->err = R_ERRNO;
}
static void __attribute__((noinline)) p_call(int fm, const f80 *a1, const f80 *a0, uint16_t cw, outc *o)
{
    long double x1, x0, r;
    memset(&x1, 0, sizeof x1), memset(&x0, 0, sizeof x0);
    memcpy(&x1, a1, 10), memcpy(&x0, a0, 10);
    g_perr = 0x5a5a;
    __asm__ volatile("fldcw %0\n\tfnclex" : : "m"(cw) : "memory");
    r = fm ? crt_fmod(x1, x0) : crt_atan2(x1, x0);
    __asm__ volatile("fnstsw %0\n\tfnstcw %1" : "=m"(o->sw), "=m"(o->cw) : : "memory");
    memcpy(o->r, &r, 10);
    o->err = g_perr;
}

static long g_fn_n[2], g_fn_bad[2], g_fn_cbits[2];
static const char *g_fn_name[2] = { "_CIatan2", "_CIfmod" };
static void hex80(char *o, const uint8_t *x)
{
    for (int i = 9; i >= 0; i--) o += sprintf(o, "%02x", x[i]);
}
static void t_pair(int fm, const f80 *a1, const f80 *a0, uint16_t cw)
{
    outc p, r;
    memset(&p, 0, sizeof p), memset(&r, 0, sizeof r);
    r_call(fm ? 0x4fbd4au : 0x4fb33au, a1, a0, cw, &r);
    p_call(fm, a1, a0, cw, &p);
    g_fn_n[fm]++;
    if ((p.sw ^ r.sw) & 0x4700) g_fn_cbits[fm]++;
    if (memcmp(p.r, r.r, 10) || p.err != r.err || p.cw != r.cw || ((p.sw ^ r.sw) & 0x7f)) {
        if (g_fn_bad[fm]++ < 12) {
            char h1[24], h0[24], hp[24], hr[24];
            hex80(h1, a1->b), hex80(h0, a0->b), hex80(hp, p.r), hex80(hr, r.r);
            printf("MISMATCH %s cw %04x st1 %s st0 %s: port %s err %d cw %04x sw %04x | retail %s err %d cw %04x sw %04x\n",
                   g_fn_name[fm], cw, h1, h0, hp, p.err, p.cw, p.sw, hr, r.err, r.cw, r.sw);
        }
    }
}

static f80 g_sp[160];
static int g_nsp;
static void sp_both(uint32_t e, uint64_t m)
{
    g_sp[g_nsp++] = mk(0, e, m);
    g_sp[g_nsp++] = mk(1, e, m);
}
static void specials(void)
{
    const uint64_t J = 0x8000000000000000u;
    sp_both(0, 0);                                   /* zero */
    sp_both(0, 1);                                   /* 80-bit denormals */
    sp_both(0, 0x7fffffffffffffffu);
    sp_both(0, 0x0000123456789abcu);
    sp_both(0, J);                                   /* pseudo-denormals */
    sp_both(0, J | 0x1234u);
    sp_both(1, J);                                   /* the smallest 80-bit normal */
    sp_both(0x3fff - 1074, J);                       /* the double's smallest denormal, its largest, its smallest normal */
    sp_both(0x3fff - 1023, 0xfffffffffffff000u);
    sp_both(0x3fff - 1022, J);
    sp_both(0x3fff - 149, J);                        /* float: the smallest denormal, the smallest normal, the largest */
    sp_both(0x3fff - 126, J);
    sp_both(0x3fff + 127, 0xffffff0000000000u);
    sp_both(0x3fff, J);                              /* 1, 1.5, π-ish, 2^63, 0.75 · 2^−600 */
    sp_both(0x3fff, 0xc000000000000000u);
    sp_both(0x4000, 0xc90fdaa22168c235u);
    sp_both(0x3fff + 63, J);
    sp_both(0x3fff - 600, 0xc000000000000000u);
    sp_both(0x3fff + 1023, 0xfffffffffffff800u);     /* DBL_MAX */
    sp_both(0x7ffe, 0xffffffffffffffffu);            /* the largest 80-bit normal */
    sp_both(0x7fff, J);                              /* inf */
    sp_both(0x7fff, 0xc000000000000000u);            /* quiet NaNs: the indefinite's pattern, payloads */
    sp_both(0x7fff, 0xc000000000000001u);
    sp_both(0x7fff, 0xc000000000000800u);
    sp_both(0x7fff, 0xffffffffffffffffu);
    sp_both(0x7fff, 0xd555555555555555u);
    sp_both(0x7fff, 0x8000000000000001u);            /* signalling NaNs */
    sp_both(0x7fff, 0x8000000000000800u);
    sp_both(0x7fff, 0xbfffffffffffffffu);
    sp_both(0x7fff, 0xaaaaaaaaaaaaaaaau);
    sp_both(0x7fff, 0x4000000000000000u);            /* pseudo-NaN, pseudo-inf */
    sp_both(0x7fff, 0);
    sp_both(0x3fff, 0x4000000000000000u);            /* unnormals */
    sp_both(1, 1);
    sp_both(0x7ffe, 0x7fffffffffffffffu);
}

static f80 r80(void)
{
    const uint64_t a = rnd(), b = rnd();
    static const uint32_t ex[5] = { 0, 1, 2, 0x7ffe, 0x7fff };
    uint32_t e;
    const int32_t o = (int32_t)(b >> 8 & 0xff) - 128;
    switch (b & 15) {
    case 0: case 1: case 2: e = (uint32_t)(b >> 16) & 0x7fff; break;
    case 3: e = ex[(b >> 16) % 5]; break;
    case 4: case 5: case 6: e = (uint32_t)(0x3fff + o); break;
    case 7: case 8: e = (uint32_t)(0x3fff - 1022 + o / 2); break;
    case 9: e = (uint32_t)(0x3fff - 1074 + o / 4); break;
    case 10: e = (uint32_t)(0x3fff + 1023 + o / 16); break;
    case 11: e = (uint32_t)(0x3fff - 126 + o / 4); break;
    case 12: e = (uint32_t)(0x3fff - 149 + o / 8); break;
    case 13: e = (uint32_t)(1 + (o & 0x3f)); break;
    default: e = (uint32_t)(0x7ffe - (o & 0x3f)); break;
    }
    uint64_t m = a;
    if (b >> 20 & 15) m |= 0x8000000000000000u;
    if (!(b >> 24 & 3)) m &= ~0x7ffull;
    if (!(b >> 26 & 7)) m &= 0xffffff0000000000ull;
    if (!(b >> 29 & 15)) m = 0x8000000000000000u | (a & 1);
    return mk((int)(b >> 63), e, m);
}
static f80 rdbl(void)
{
    uint64_t v = rnd();
    const uint32_t k = (uint32_t)(v >> 59) & 7;
    if (k == 0) v &= 0x800fffffffffffffu;                                   /* denormal / zero */
    else if (k == 1) v |= 0x7ff0000000000000u;                              /* inf / NaN */
    else if (k == 2) v = (v & 0x800fffffffffffffu) | (uint64_t)(0x3ff + (int)(v >> 40 & 0x3f) - 32) << 52;
    return from_dbl(v);
}
static f80 rflt(void)
{
    uint32_t v = (uint32_t)rnd();
    const uint32_t k = v & 7;
    if (k == 0) v &= 0x807ffff8u;
    else if (k == 1) v |= 0x7f800000u;
    return from_flt(v);
}
static void rpair(f80 *a1, f80 *a0)
{
    const uint32_t k = (uint32_t)(rnd() % 20);
    if (k < 8) *a1 = r80(), *a0 = r80();
    else if (k < 12) *a1 = rdbl(), *a0 = rdbl();
    else if (k < 15) *a1 = rflt(), *a0 = rflt();
    else {   /* correlated: a1's exponent a gap from a0's (fpatan's underflow edge, fprem's loops) */
        *a0 = r80();
        uint16_t se0;
        memcpy(&se0, a0->b + 8, 2);
        const int32_t e0 = se0 & 0x7fff;
        const uint64_t r = rnd();
        int32_t gap;
        switch (r & 3) {
        case 0: gap = -1022 - (int32_t)(r >> 8 & 63); break;        /* |a1 / a0| ≈ 2^−1022 .. −1085 */
        case 1: gap = -1000 - (int32_t)(r >> 8 & 127); break;
        case 2: gap = (int32_t)(r >> 8 & 0x3fff) - 0x2000; break;
        default: gap = (int32_t)(r >> 8 & 127) - 64; break;
        }
        int32_t e1 = e0 + gap;
        if (e1 < 1) e1 = 1 + (int32_t)(r >> 32 & 7);
        if (e1 > 0x7ffe) e1 = 0x7ffe - (int32_t)(r >> 32 & 7);
        *a1 = mk((int)(r >> 63), (uint32_t)e1, rnd() | 0x8000000000000000u);
        if (r >> 40 & 1) { const f80 t = *a1; *a1 = *a0; *a0 = t; }
    }
}

static const uint16_t g_cws[6] = { 0x007f, 0x027f, 0x037f, 0x047f, 0x087f, 0x0c7f };

static void t_tran(long nrand)
{
    specials();
    for (int c = 0; c < 6; c++)
        for (int fm = 0; fm < 2; fm++)
            for (int i = 0; i < g_nsp; i++)
                for (int j = 0; j < g_nsp; j++) t_pair(fm, &g_sp[i], &g_sp[j], g_cws[c]);
    for (int c = 0; c < 6; c++)
        for (long i = 0; i < nrand; i++) {
            f80 a1, a0;
            rpair(&a1, &a0);
            t_pair(0, &a1, &a0, g_cws[c]);
            t_pair(1, &a1, &a0, g_cws[c]);
        }
}

/* ================= strnicmp ================= */
typedef int32_t (__cdecl *ascii_fn)(const char *, const char *, uint32_t);
typedef int32_t (__cdecl *strnicmp_l_fn)(const char *, const char *, uint32_t, const void *);
typedef int32_t (__cdecl *strnicmp_fn)(const char *, const char *, uint32_t);
#define R_ASCII ((ascii_fn)0x5130f0)
#define R_STRNICMP_L ((strnicmp_l_fn)0x4fde24)
#define R_STRNICMP ((strnicmp_fn)0x4fdf16)

static crt_locinfo g_li[4];
static uint16_t g_ct[4][257];
static uint8_t g_lm[4][256], g_um[4][256];
static crt_mbcinfo g_mbc;
static crt_localeinfo g_loc[4];
static const char *g_li_name[4] = { "C ctype", "cp932-like mb2", "random folds mb2", "random folds mb1" };
static void loc_init(void)
{
    for (int k = 0; k < 4; k++) {
        crt_locinfo *li = &g_li[k];
        memset(li, 0, sizeof *li);
        for (int c = 0; c < 256; c++) {
            uint16_t m = 0;
            uint8_t lo = (uint8_t)c, up = (uint8_t)c;
            if (c >= 'A' && c <= 'Z') m |= 0x101, lo = (uint8_t)(c + 32);
            if (c >= 'a' && c <= 'z') m |= 0x102, up = (uint8_t)(c - 32);
            if (k == 1 && ((c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc))) m |= 0x8000;
            if (k == 1 && c >= 0xa6 && c <= 0xdf) m |= 0x100;
            if (k >= 2 && !(rnd() % 3)) {   /* random _UPPER bits and fold targets (a target 0 included) */
                m |= 1;
                lo = (uint8_t)(rnd() % 7 ? rnd() : 0);
            }
            g_ct[k][c + 1] = m;
            g_lm[k][c] = lo, g_um[k][c] = up;
        }
        li->lc_handle[CRT_LC_CTYPE] = k ? 0x411 : 0;
        li->lc_codepage = k ? 932 : 0;
        li->mb_cur_max = k == 1 || k == 2 ? 2 : 1;
        li->pctype = g_ct[k] + 1;
        li->pclmap = g_lm[k];
        li->pcumap = g_um[k];
        g_loc[k].locinfo = li;
        g_loc[k].mbcinfo = &g_mbc;
    }
}

static long g_s_n[3], g_s_bad[3];
static const char *g_s_name[3] = { "__ascii_strnicmp", "_strnicmp_l", "_strnicmp" };
static void s_bad(int k, const char *a, const char *b, uint32_t n, const char *ctx, int32_t pr, int32_t rr, int32_t pe,
                  int32_t re, int pi, int ri, uint32_t po, uint32_t ro)
{
    if (g_s_bad[k]++ >= 12) return;
    printf("MISMATCH %s [%s] n %u a %s b %s: port %d err %d inv %d own %08x | retail %d err %d inv %d own %08x\n", g_s_name[k],
           ctx, n, a ? "str" : "NULL", b ? "str" : "NULL", pr, pe, pi, po, rr, re, ri, ro);
}

static char g_sa[96], g_sb[96];
static void gen_strings(void)
{
    const uint32_t la = (uint32_t)(rnd() % 40), mode = (uint32_t)(rnd() % 8);
    for (uint32_t i = 0; i < la; i++) {
        const uint32_t k = (uint32_t)(rnd() % 10);
        uint8_t c;
        if (k < 4) c = (uint8_t)('A' + rnd() % 26 + (rnd() & 1) * 32);
        else if (k < 6) c = (uint8_t)(0x80 + rnd() % 128);
        else if (k < 7) c = (uint8_t)("@[`{\\_ 0"[rnd() % 8]);   /* the bytes around the letter ranges */
        else if (k < 8 && !(rnd() % 4)) c = 0;
        else c = (uint8_t)rnd();
        g_sa[i] = (char)c;
    }
    g_sa[la] = 0;
    memcpy(g_sb, g_sa, la + 1);
    if (mode < 5) {   /* a case-flipped copy, maybe one byte changed, maybe cut or extended */
        for (uint32_t i = 0; i < la; i++)
            if (rnd() & 1) {
                const uint8_t c = (uint8_t)g_sb[i];
                if ((c | 32) >= 'a' && (c | 32) <= 'z') g_sb[i] = (char)(c ^ 32);
            }
        if (la && (rnd() & 1)) g_sb[rnd() % la] = (char)rnd();
        if (la && !(rnd() % 4)) g_sb[rnd() % la] = 0;
        if (!(rnd() % 4)) {
            const uint32_t lb = (uint32_t)strlen(g_sb);
            for (uint32_t i = lb; i < lb + 3; i++) g_sb[i] = (char)('a' + i % 26);
            g_sb[lb + 3] = 0;
        }
    } else {
        const uint32_t lb = (uint32_t)(rnd() % 40);
        for (uint32_t i = 0; i < lb; i++) g_sb[i] = (char)(rnd() % 3 ? 'A' + rnd() % 58 : rnd());
        g_sb[lb] = 0;
    }
    g_sa[la + 1] = g_sa[la + 2] = 0, g_sb[95] = 0;
}
static uint32_t gen_n(void)
{
    static const uint32_t big[6] = { 0x7fffffffu, 0x80000000u, 0xffffffffu, 0x7ffffffeu, 0x80000001u, 1000u };
    const uint32_t k = (uint32_t)(rnd() % 16);
    if (k < 2) return 0;
    if (k < 9) return 1 + (uint32_t)(rnd() % 8);
    if (k < 13) return (uint32_t)strlen(g_sa) + (uint32_t)(rnd() % 3);
    return big[rnd() % 6];
}

static void t_str(void)
{
    gen_strings();
    const uint32_t n = gen_n();
    const uint32_t nm = (uint32_t)(rnd() % 16);
    const char *a = nm == 0 ? NULL : g_sa, *b = nm == 1 ? NULL : g_sb;
    char ctx[64];
    /* __ascii_strnicmp (no NULLs: it would fault on both sides; n > INT_MAX is fine, the NUL stops it) */
    if (a && b) {
        const int32_t pr = crt_ascii_strnicmp(a, b, n), rr = R_ASCII(a, b, n);
        g_s_n[0]++;
        if (pr != rr) s_bad(0, a, b, n, "", pr, rr, 0, 0, 0, 0, 0, 0);
    }
    /* _strnicmp_l, an explicit locale */
    for (int k = 0; k < 4; k++) {
        g_perr = R_ERRNO = 0x5a5a, g_pinv = g_rinv = 0;
        const int32_t pr = crt_strnicmp_l(a, b, n, &g_loc[k]), rr = R_STRNICMP_L(a, b, n, &g_loc[k]);
        g_s_n[1]++;
        if (pr != rr || g_perr != R_ERRNO || g_pinv != g_rinv) {
            snprintf(ctx, sizeof ctx, "%s", g_li_name[k]);
            s_bad(1, a, b, n, ctx, pr, rr, g_perr, R_ERRNO, g_pinv, g_rinv, 0, 0);
        }
    }
    /* _strnicmp: __locale_changed 0 / 1 (the thread's locale through the ptd, owned with or without the scope bit) */
    for (int lc = 0; lc < 2; lc++)
        for (int k = 0; k < (lc ? 4 : 1); k++) {
            const uint32_t own = rnd() & 1 ? 0xffffffffu : 0xfffffffdu;
            *(int32_t *)0x5e6d4c = lc;
            *(uint32_t *)(g_pptd + 0x6c) = *(uint32_t *)(g_rptd + 0x6c) = (uint32_t)(uintptr_t)&g_li[k];
            *(uint32_t *)(g_pptd + 0x68) = *(uint32_t *)(g_rptd + 0x68) = (uint32_t)(uintptr_t)&g_mbc;
            *(uint32_t *)(g_pptd + 0x70) = *(uint32_t *)(g_rptd + 0x70) = own;
            g_perr = R_ERRNO = 0x5a5a, g_pinv = g_rinv = 0;
            const int32_t pr = crt_strnicmp_x(a, b, n), rr = R_STRNICMP(a, b, n);
            const uint32_t po = *(uint32_t *)(g_pptd + 0x70), ro = *(uint32_t *)(g_rptd + 0x70);
            g_s_n[2]++;
            if (pr != rr || g_perr != R_ERRNO || g_pinv != g_rinv || po != ro) {
                snprintf(ctx, sizeof ctx, "locale_changed %d, %s, own %08x", lc, g_li_name[k], own);
                s_bad(2, a, b, n, ctx, pr, rr, g_perr, R_ERRNO, g_pinv, g_rinv, po, ro);
            }
        }
    *(int32_t *)0x5e6d4c = 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: crt_special_diff <ys6_win_dx9.exe> [n_random_pairs_per_cw] [n_string_pairs]\n");
        return 2;
    }
    const int r = map_exe(argv[1]);
    if (r) {
        fprintf(stderr, "map_exe %s: %d\n", argv[1], r);
        return 2;
    }
    patch();
    g_crtm_errno = p_errno;
    /* the port's locale globals bound to retail's (both sides read the same) */
    g_crtloc.globallocalestatus = (int32_t *)0x56cd30;
    g_crtloc.ptlocinfo = (crt_locinfo **)0x56ce18;
    g_crtloc.ptmbcinfo = (crt_mbcinfo **)0x56cc38;
    g_crtloc.locale_changed = (int32_t *)0x5e6d4c;
    if (argc > 2 && !strcmp(argv[2], "show")) {   /* show <atan2|fmod> <cw> <st1 se:mant> <st0 se:mant> ...: one case, both sides */
        for (int i = 3; i + 3 < argc; i += 4) {
            const int fm = !strcmp(argv[i], "fmod");
            const uint16_t cw = (uint16_t)strtoul(argv[i + 1], 0, 16);
            unsigned se1, se0;
            unsigned long long m1, m0;
            if (sscanf(argv[i + 2], "%x:%llx", &se1, &m1) != 2 || sscanf(argv[i + 3], "%x:%llx", &se0, &m0) != 2) return 2;
            const f80 a1 = mk(se1 >> 15, se1, m1), a0 = mk(se0 >> 15, se0, m0);
            outc p, q;
            r_call(fm ? 0x4fbd4au : 0x4fb33au, &a1, &a0, cw, &q);
            p_call(fm, &a1, &a0, cw, &p);
            char hp[24], hr[24];
            hex80(hp, p.r), hex80(hr, q.r);
            printf("%s cw %04x %s %s: retail %s err %d sw %04x | port %s err %d sw %04x\n", argv[i], cw, argv[i + 2], argv[i + 3],
                   hr, q.err, q.sw, hp, p.err, p.sw);
        }
        return 0;
    }
    const long nr = argc > 2 ? atol(argv[2]) : 200000;
    const long ns = argc > 3 ? atol(argv[3]) : 500000;
    t_tran(nr);
    loc_init();
    for (long i = 0; i < ns; i++) t_str();
    long tb = 0;
    for (int i = 0; i < 2; i++) {
        printf("%-18s %ld cases, %ld mismatches (condition codes differ in %ld: not compared)\n", g_fn_name[i], g_fn_n[i],
               g_fn_bad[i], g_fn_cbits[i]);
        tb += g_fn_bad[i];
    }
    for (int i = 0; i < 3; i++) {
        printf("%-18s %ld cases, %ld mismatches\n", g_s_name[i], g_s_n[i], g_s_bad[i]);
        tb += g_s_bad[i];
    }
    printf("crt_special_diff: %s (%d specials, CWs 007f 027f 037f 047f 087f 0c7f)\n", tb ? "FAIL" : "PASS", g_nsp);
    return tb ? 1 : 0;
}
