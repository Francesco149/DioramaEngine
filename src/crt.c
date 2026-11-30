/* crt.c — see crt.h. */
#include "crt.h"
#include <string.h>
#include "crtm.h"
#include "retail_data.h"

/* FUN_004fbf30 (_swap) */
static void swap(uint8_t *a, uint8_t *b, uint32_t width)
{
    if (a == b) return;
    while (width--) { uint8_t t = *a; *a++ = *b; *b++ = t; }
}

/* FUN_004fbf60 (_shortsort): selection sort, the largest to the end */
static void shortsort(uint8_t *lo, uint8_t *hi, uint32_t width, crt_cmp cmp)
{
    while (hi > lo) {
        uint8_t *max = lo;
        for (uint8_t *p = lo + width; p <= hi; p += width)
            if (cmp(p, max) > 0) max = p;
        swap(max, hi, width);
        hi -= width;
    }
}

/* FUN_004fbff0 (_qsort, VC 2005+): median of three, the middle element tracked through the
 * partition, ranges of at most 8 by shortsort, the smaller side first via an explicit stack.
 * Retail's invalid-parameter paths (NULL base with elements, zero width, no comparator) return. */
void crt_qsort(void *base, uint32_t num, uint32_t width, crt_cmp cmp)
{
    uint8_t *lostk[30], *histk[30];
    int sp = 0;
    if ((!base && num) || !width || !cmp || num < 2) return;
    uint8_t *lo = base, *hi = (uint8_t *)base + width * (num - 1);
    for (;;) {
        uint32_t size = (uint32_t)(hi - lo) / width + 1;
        if (size <= 8) {
            shortsort(lo, hi, width, cmp);
        } else {
            uint8_t *mid = lo + (size >> 1) * width;
            if (cmp(lo, mid) > 0) swap(lo, mid, width);
            if (cmp(lo, hi) > 0) swap(lo, hi, width);
            if (cmp(mid, hi) > 0) swap(mid, hi, width);
            uint8_t *loguy = lo, *higuy = hi;
            for (;;) {
                if (mid > loguy)
                    do loguy += width; while (loguy < mid && cmp(loguy, mid) <= 0);
                if (mid <= loguy)
                    do loguy += width; while (loguy <= hi && cmp(loguy, mid) <= 0);
                do higuy -= width; while (higuy > mid && cmp(higuy, mid) > 0);
                if (higuy < loguy) break;
                swap(loguy, higuy, width);
                if (mid == higuy) mid = loguy;
            }
            higuy += width;
            if (mid < higuy)
                do higuy -= width; while (higuy > mid && cmp(higuy, mid) == 0);
            if (mid >= higuy)
                do higuy -= width; while (higuy > lo && cmp(higuy, mid) == 0);
            if ((int32_t)(higuy - lo) >= (int32_t)(hi - loguy)) {
                if (lo < higuy) { lostk[sp] = lo; histk[sp] = higuy; sp++; }
                if (loguy < hi) { lo = loguy; continue; }
            } else {
                if (loguy < hi) { lostk[sp] = loguy; histk[sp] = hi; sp++; }
                if (lo < higuy) { hi = higuy; continue; }
            }
        }
        if (--sp < 0) return;
        lo = lostk[sp]; hi = histk[sp];
    }
}

/* 0x4f8ded (_stricmp; its full port: crt_ctype.c crt_stricmp_x — NULL checks, the locale paths) for non-NULL strings: with the locale changed (WinMain's setlocale(LC_ALL, "jpn")) _stricmp_l, whose CP932 tolower
 * maps only A..Z — the same as __ascii_stricmp: bytes lowered A..Z → a..z, compared to the first difference or NUL */
int crt_stricmp(const char *a, const char *b)
{
    int f, l;
    do {
        f = (unsigned char)*a++;
        if (f >= 'A' && f <= 'Z') f += 'a' - 'A';
        l = (unsigned char)*b++;
        if (l >= 'A' && l <= 'Z') l += 'a' - 'A';
    } while (f && f == l);
    return f - l;
}

/* ---- the x87 two-operand intrinsics: _CIatan2 / _CIfmod (libcmt tran/i386 87cdisp / 87disp, fpexcept, 87except) ----
 * Operands in st1, st0 (atan2: st1 y, st0 x; fmod: st1 x, st0 y), the result in st0. Each step is the asm's own x87
 * instruction (inline asm), so the result, the sticky status flags and the control word come out as retail's. */

/* __trandisp2's handler constants */
RETAIL_STATIC(0x56cfb0, const uint8_t, s_tr_indef, [10]) = { 0, 0, 0, 0, 0, 0, 0, 0xc0, 0xff, 0xff };   /* −QNaN c000… */
RETAIL_STATIC(0x56cfba, const uint8_t, s_tr_piby2, [10]) = { 0x35, 0xc2, 0x68, 0x21, 0xa2, 0xda, 0x0f, 0xc9, 0xff, 0x3f };
/* fxam's C2 C1 C0 C3 (the status word's high byte: shl 1, sar 1, rol 1, & 15) → the class: 0 normal (a double's or float's
 * denormal included: it is normal in 80 bits), 4 zero or an 80-bit denormal, 8 NaN / unsupported / empty, 12 infinity */
RETAIL_STATIC(0x56cfcc, const uint8_t, s_tr_class, [16]) = { 8, 4, 8, 8, 8, 4, 8, 8, 0, 4, 12, 8, 0, 4, 12, 8 };
/* _set_statfp's operands: 2^1041 (fistp dword → invalid; fstp qword → overflow), 2^−4095 (1 + 2^−63) (fstp qword → underflow) */
RETAIL_STATIC(0x56ce30, const uint8_t, s_sf_big, [10]) = { 0, 0, 0, 0, 0, 0, 0, 0x80, 0x10, 0x44 };
RETAIL_STATIC(0x56ce3c, const uint8_t, s_sf_tiny, [10]) = { 1, 0, 0, 0, 0, 0, 0, 0x80, 0x00, 0x30 };
RETAIL_STATIC(0x5445a0, const double, k_tr_wrap, [2]) = { -1536.0, 1536.0 };   /* the IEEE trap's exponent wrap */
RETAIL_STATIC(0x544590, const double, k_tr_dmaxmin, [2]) = { 1.7976931348623157e308, 2.2250738585072014e-308 };
RETAIL_STATIC(0x5445b0, const double, k_tr_infzero, [2]) = { __builtin_inf(), 0.0 };
#define k_tr_dmax k_tr_dmaxmin[0]
#define k_tr_dmin k_tr_dmaxmin[1]
#define k_tr_inf k_tr_infzero[0]
#define k_tr_zero k_tr_infzero[1]

typedef struct crt_tran {     /* __cintrindisp2's frame */
    uint16_t savcw;           /* [ebp−0xA4] the caller's control word */
    int8_t typ;               /* [ebp−0x90] the handler's verdict: 0, 1 _DOMAIN, 7 a quiet NaN operand (_DOMAIN without the
                                 invalid flag), −2 (fpatan's: the result's double exponent decides) */
    uint8_t op;               /* the table's opcode byte (+0xE): 0x10 atan2, 0x16 fmod */
    uint32_t sgn;             /* ecx & 0x404: 4 = ST0 negative, 0x400 = ST1 negative */
} crt_tran;
typedef struct crt_exception { int32_t type; uint32_t name; double arg1, arg2, retval; } crt_exception;   /* [ebp−0x8E] */

enum { TH_PATAN, TH_PIBY2, TH_ZPI, TH_NAN0, TH_NAN1, TH_NAN2, TH_INDEF, TH_ZERO, TH_PREM };
typedef struct crt_trantab { uint8_t op; uint8_t h[16]; } crt_trantab;   /* the jump table's handlers, [ST1 class][ST0 class] */
/* .data 0x56d040 "atan2" (op 0x10) — ST1 y, ST0 x */
static const crt_trantab s_tr_atan2 = { 0x10, {
    TH_PATAN, TH_PIBY2, TH_NAN0, TH_ZPI,       /* y normal: x normal 0x50e52c, zero 0x50e5a8, NaN 0x50bb6f, inf 0x50e585 */
    TH_ZPI, TH_ZPI, TH_NAN0, TH_ZPI,           /* y zero */
    TH_NAN1, TH_NAN1, TH_NAN2, TH_NAN1,        /* y NaN: 0x50bb6d, both 0x50bb97 */
    TH_PIBY2, TH_PIBY2, TH_NAN0, TH_INDEF } };  /* y inf: x inf → 0x50bbd6 */
/* .data 0x56c3b0 "fmod" (op 0x16) — ST1 x, ST0 y */
static const crt_trantab s_tr_fmod = { 0x16, {
    TH_PREM, TH_INDEF, TH_NAN0, TH_INDEF,      /* x normal: y normal 0x4fbd54, zero / inf 0x50bbd6, NaN 0x50bb6f */
    TH_ZERO, TH_INDEF, TH_NAN0, TH_INDEF,      /* x zero: y normal 0x50bb34 */
    TH_NAN1, TH_NAN1, TH_NAN2, TH_NAN1,
    TH_INDEF, TH_INDEF, TH_NAN0, TH_INDEF } };

static inline long double tr_ld80(const uint8_t *p)
{
    long double r;
    __asm__ volatile("fldt %1" : "=t"(r) : "m"(*(const uint8_t(*)[10])p));
    return r;
}
static inline uint32_t tr_fxam(long double v)   /* fxam; fstsw; the high byte shl 1, sar 1, rol 1 */
{
    uint16_t sw;
    __asm__ volatile("fxam\n\tfnstsw %0" : "=a"(sw) : "t"(v));
    const uint8_t c = (uint8_t)((int8_t)(uint8_t)((sw >> 8) << 1) >> 1);
    return (uint8_t)(c << 1 | c >> 7);
}
static inline int tr_quiet(long double v)   /* fstp / fld tbyte [ebp−0x9E]; test byte [ebp−0x97], 0x40 */
{
    uint8_t b[sizeof(long double)];
    memcpy(b, &v, sizeof b);
    return b[7] & 0x40;
}
static inline long double tr_faddp(long double st1, long double st0)   /* faddp st(1), st: the x87's NaN propagation */
{
    long double r;
    __asm__ volatile(".byte 0xde, 0xc1" : "=t"(r) : "0"(st0), "u"(st1) : "st(1)");
    return r;
}
static inline uint8_t tr_cmpz(const double *p)   /* fldz; fcomp qword [p]; fnstsw ax → ah */
{
    uint16_t sw;
    __asm__ volatile("fldz\n\tfcompl %1\n\tfnstsw %0" : "=a"(sw) : "m"(*p) : "cc");
    return (uint8_t)(sw >> 8);
}

/* FUN_00504393 (_set_statfp): raises the requested IEEE flags with an instruction that raises them (masked: the sticky
 * bits) — 1 invalid, 8 overflow, 0x10 underflow, 4 zero divide, 0x20 inexact, in that order */
static void tr_set_statfp(uint32_t f)
{
    int32_t i;
    double d;
    if (f & 1) __asm__ volatile("fldt %1\n\tfistpl %0\n\tfwait" : "=m"(i) : "m"(*(const uint8_t(*)[10])s_sf_big));
    if (f & 8)
        __asm__ volatile("fnstsw %%ax\n\tfldt %1\n\tfstpl %0\n\tfwait\n\tfnstsw %%ax" : "=m"(d)
                         : "m"(*(const uint8_t(*)[10])s_sf_big) : "ax");
    if (f & 0x10) __asm__ volatile("fldt %1\n\tfstpl %0\n\tfwait" : "=m"(d) : "m"(*(const uint8_t(*)[10])s_sf_tiny));
    if (f & 4) __asm__ volatile("fldz\n\tfld1\n\t.byte 0xde, 0xf1\n\tfstp %%st(0)\n\tfwait" ::: "cc");   /* fdivrp st(1), st: 1/0 */
    if (f & 0x20) __asm__ volatile("fldpi\n\tfstpl %0\n\tfwait" : "=m"(d));
}

/* FUN_0050436a (_ctrlfp(new, mask)): the word's mask bits from new, the rest kept; the old word returned */
static int32_t tr_ctrlfp(uint32_t cw, uint32_t mask)
{
    uint16_t old, w;
    __asm__ volatile("fstcw %0" : "=m"(old));
    w = (uint16_t)((cw & mask) | (~mask & old));
    __asm__ volatile("fldcw %0" : : "m"(w));
    return (int16_t)old;
}

/* FUN_0050e9f2 (_set_exp(x, e)): x with its exponent field e + 0x3FE (a 16-bit store: the sign and the top 4 mantissa bits
 * kept) */
static double tr_set_exp(double x, int32_t e)
{
    double t;
    uint64_t b;
    __asm__ volatile("fldl %1\n\tfstpl %0" : "=m"(t) : "m"(x));
    memcpy(&b, &t, 8);
    const uint16_t w = (uint16_t)(((uint32_t)(e + 0x3fe) << 4) | ((uint32_t)(b >> 48) & 0x800f));
    b = (b & 0x0000ffffffffffffu) | (uint64_t)w << 48;
    memcpy(&t, &b, 8);
    return t;
}

/* FUN_0050eaea (_decomp(x, &e)): x = m · 2^e with 0.5 ≤ |m| < 1 (+0, e 0 for a zero); a denormal normalized by hand (its
 * sign from fcomp with 0) */
static double tr_decomp(double x, int32_t *e)
{
    uint16_t sw;
    uint64_t b;
    double t;
    __asm__ volatile("fldz\n\tfcoml %1\n\tfnstsw %0\n\tfstp %%st(0)" : "=a"(sw) : "m"(x) : "cc");
    if (__builtin_parity((sw >> 8) & 0x44)) {   /* equal */
        *e = 0;
        return 0.0;
    }
    memcpy(&b, &x, 8);
    if (!(b >> 48 & 0x7ff0) && (b & 0x000fffffffffffffu)) {
        __asm__ volatile("fldz\n\tfcompl %1\n\tfnstsw %0" : "=a"(sw) : "m"(x) : "cc");
        const int neg = !(sw >> 8 & 0x41);
        int32_t k = -1021;
        while (!(b & 0x0010000000000000u)) b <<= 1, k--;
        b &= ~0x0010000000000000u;
        if (neg) b |= 0x8000000000000000u;
        memcpy(&x, &b, 8);
        *e = k;
    } else {
        *e = (int32_t)(b >> 52 & 0x7ff) - 0x3fe;
    }
    __asm__ volatile("fldl %1\n\tfstpl %0" : "=m"(t) : "m"(x));
    return tr_set_exp(t, 0);
}

/* FUN_0050eec5 (_handle_exc(flags, &retval, cw)): flags 8 invalid, 4 zero divide, 1 overflow, 2 underflow, 0x10 inexact.
 * The first masked one of invalid / zero divide / overflow / underflow is raised (_set_statfp) and given its default
 * result — overflow: ±inf or ±DBL_MAX by the rounding control and retval's sign; underflow: retval (the 2^1536-wrapped
 * double) unwrapped to its denormal by a right shift that TRUNCATES (±0 below 2^−1074) — then a masked inexact.
 * 1 = every raised flag masked (handled) */
static int tr_handle_exc(uint32_t flags, double *rv, uint32_t cw)
{
    uint32_t left = flags & 0x1f;
    if ((flags & 8) && (cw & 1)) {
        tr_set_statfp(1);
        left &= ~8u;
    } else if ((flags & 4) && (cw & 4)) {
        tr_set_statfp(4);
        left &= ~4u;
    } else if ((flags & 1) && (cw & 8)) {
        tr_set_statfp(8);
        const int pos = __builtin_parity(tr_cmpz(rv) & 5);   /* test ah, 5; jnp: C0 alone = retval > 0 */
        switch (cw & 0xc00) {
        case 0: *rv = pos ? k_tr_inf : -k_tr_inf; break;
        case 0x400: *rv = pos ? k_tr_dmax : -k_tr_inf; break;
        case 0x800: *rv = pos ? k_tr_inf : -k_tr_dmax; break;
        default: *rv = pos ? k_tr_dmax : -k_tr_dmax; break;
        }
        left &= ~1u;
    } else if ((flags & 2) && (cw & 0x10)) {
        int inex = (flags & 0x10) != 0;
        if (__builtin_parity(tr_cmpz(rv) & 0x44)) {   /* retval == 0 */
            inex = 1;
        } else {
            int32_t e;
            double m = tr_decomp(*rv, &e);
            e -= 0x600;
            if (e < -1074) {
                __asm__ volatile("fldl %1\n\tfmull %2\n\tfstpl %0" : "=m"(m) : "m"(m), "m"(k_tr_zero));
                inex = 1;
            } else {
                const int neg = !(tr_cmpz(&m) & 0x41);   /* 0 < m or 0 == m: positive */
                uint64_t b;
                memcpy(&b, &m, 8);
                b = (b & 0x000fffffffffffffu) | 0x0010000000000000u;   /* the word at +6: & 0xF | 0x10 */
                if (e < -1021)
                    for (int32_t k = -1021 - e; k; k--) {
                        if (b & 1) inex = 1;
                        b >>= 1;
                    }
                memcpy(&m, &b, 8);
                if (neg) __asm__ volatile("fldl %1\n\tfchs\n\tfstpl %0" : "=m"(m) : "m"(m));
            }
            __asm__ volatile("fldl %1\n\tfstpl %0" : "=m"(*rv) : "m"(m));
        }
        if (inex) tr_set_statfp(0x10);
        left = (flags & 0x1f) & ~2u;
    }
    if ((flags & 0x10) && (cw & 0x20)) {
        tr_set_statfp(0x20);
        left &= ~0x10u;
    }
    return !left;
}

/* FUN_0050f0a7 (_set_errno_from_matherr): _DOMAIN → EDOM, _SING / _OVERFLOW → ERANGE, else untouched */
static void tr_set_errno(int32_t type)
{
    if (!g_crtm_errno) return;
    if (type == 1) *g_crtm_errno() = 33;
    else if (type == 2 || type == 3) *g_crtm_errno() = 34;
}

/* FUN_0051e77f (_87except(opcode, &exception, &cw)): the error type's IEEE flags through _handle_exc under the caller's
 * word, the caller's word reloaded (_ctrlfp), errno. Type 7 (a quiet NaN operand) becomes _DOMAIN with no flag raised;
 * 6 (_PLOSS) raises nothing. _matherr_flag (.data 0x56d4d0) is 9876 and never written, so the default _matherr 0x51e768
 * (which returns 0) is never called: errno is set from the type either way */
static void tr_87except(uint32_t op, crt_exception *x, const uint16_t *pcw)
{
    const uint32_t cw = *pcw;
    uint32_t f;
    (void)op;
    switch (x->type) {
    case 1: case 5: f = 8; break;
    case 2: f = 4; break;
    case 3: f = 0x11; break;
    case 4: f = 0x12; break;
    case 7: x->type = 1; goto tail;
    case 8: f = 0x10; break;
    default: goto tail;
    }
    if (!tr_handle_exc(f, &x->retval, cw)) {
        /* PORT-DEBT(crt-fpieee-raise, stub, 0x50eba3): an unmasked exception (a caller's word that unmasks one: no game word
         * does — 0x007F / 0x027F / 0x037F mask all) goes to _raise_exc (via 0x50ee7f: the _FPIEEE_RECORD — op 0x10 /
         * 0x16 / 0x1d with operand 2 — and RaiseException); here retval stays */
    }
tail:
    tr_ctrlfp(cw, 0xffff);
    tr_set_errno(x->type);
}

/* FUN_0050ba97 (__trandisp2): the working word — 0x133F (64-bit precision, round to nearest, all masked; op 5 instead: the
 * caller's rounding at 53 bits) — fxam of ST0 then ST1, the handler at [ST1 class][ST0 class] */
static long double tr_dispatch2(crt_tran *t, const crt_trantab *tab, long double st1, long double st0)
{
    const uint16_t w = tab->op == 5 ? (uint16_t)(((t->savcw | 0x200u) & 0xfe00u) | 0x3fu) : 0x133f;
    long double r;
    __asm__ volatile("fldcw %0" : : "m"(w));
    t->op = tab->op;
    t->typ = 0;
    const uint32_t c0 = tr_fxam(st0), c1 = tr_fxam(st1);
    t->sgn = (c1 << 8 | c0) & 0x404;
    switch (tab->h[(s_tr_class[c0 & 15] | s_tr_class[c1 & 15] << 2) >> 2]) {
    case TH_PATAN:   /* 0x50e52c: fpatan(|y|, |x|), π − it for a negative x (fldpi; fsubrp), negated for a negative y */
        t->typ = -2;
        __asm__ volatile("fabs\n\tfxch %%st(1)\n\tfabs\n\tfxch %%st(1)\n\tfpatan\n\t"
                         "testl $4, %[s]\n\tjz 1f\n\tfldpi\n\t.byte 0xde, 0xe1\n"   /* fsubrp st(1), st */
                         "1:\n\ttestl $0x400, %[s]\n\tjz 2f\n\tfchs\n2:"
                         : "=t"(r) : "0"(st0), "u"(st1), [s] "r"(t->sgn) : "st(1)", "cc");
        break;
    case TH_PIBY2:   /* 0x50e5a8 → 0x50e57c, chsifneg 0x50bbf3: ±π/2 by ST1's (y's) sign */
        r = tr_ld80(s_tr_piby2);
        if (t->sgn & 0x400) r = -r;
        break;
    case TH_ZPI:     /* 0x50e585: +0 for a positive x, π (fldpi) for a negative one; y's sign */
        if (t->sgn & 4) __asm__ volatile("fldpi" : "=t"(r));
        else r = 0.0L;
        if (t->sgn & 0x400) r = -r;
        break;
    case TH_NAN1: {  /* 0x50bb6d: fxch (ST1's NaN on top), then 0x50bb6f */
        const long double s = st0;
        st0 = st1;
        st1 = s;
    }
        /* fallthrough */
    case TH_NAN0:    /* 0x50bb6f: the top NaN quiet → 7, signalling → 1; faddp: the x87's NaN propagation (quieted) */
        t->typ = tr_quiet(st0) ? 7 : 1;
        r = tr_faddp(st1, st0);
        break;
    case TH_NAN2:    /* 0x50bb97: both NaN: 7 only if both are quiet */
        t->typ = tr_quiet(st0) && tr_quiet(st1) ? 7 : 1;
        r = tr_faddp(st1, st0);
        break;
    case TH_INDEF:   /* 0x50bbd6: the indefinite; _DOMAIN unless the handler set a positive type */
        r = tr_ld80(s_tr_indef);
        if (t->typ <= 0) t->typ = 1;
        break;
    case TH_ZERO:    /* 0x50bb34: +0 (fldz: the dividend's sign dropped) */
        r = 0.0L;
        break;
    default:         /* TH_PREM 0x4fbd54: fxch; fprem until C2 clears; fstp st(1). Retail calls _adj_fprem 0x510d2c instead
                        when _adjust_fdiv (0x5e6cfc) is 1: never — the FDIV probe answers 0 wherever
                        IsProcessorFeaturePresent exists (crt_start.c ms_p5_mp_test_fdiv) */
        __asm__ volatile("fxch %%st(1)\n1:\n\tfprem\n\tfnstsw %%ax\n\tsahf\n\tjp 1b\n\tfstp %%st(1)"
                         : "=t"(r) : "0"(st0), "u"(st1) : "ax", "cc", "st(1)");
        break;
    }
    return r;
}

/* FUN_0050e68a (cintrinexit): fst qword (the double's exponent; its flags as retail's); the verdict: 0 → the inexact check
 * (only when the caller's word unmasks precision), −2 → _UNDERFLOW for a zero / denormal double, _OVERFLOW for inf,
 * 1 / 7 → that type. An error: the result (wrapped by 2^±1536 for under- / overflow, flushed when still out of range)
 * stored as the double retval, _87except, retval reloaded — the 80-bit result is lost (a NaN keeps a double's payload).
 * The caller's word restored. 0x5e6cf8 (nonzero: no checks at all) is written only by 0x4f69c6, which nothing calls */
static long double tr_exit(crt_tran *t, long double r)
{
    double d;
    uint64_t b;
    uint16_t sw;
    int32_t type;
    crt_exception x;
    __asm__ volatile("fstl %0" : "=m"(d) : "t"(r));
    memcpy(&b, &d, 8);
    const uint32_t e = (uint32_t)(b >> 48) & 0x7ff0;
    switch ((uint8_t)t->typ) {
    case 0: goto prec;
    case 0xff:
        if (e == 0x7ff0) goto ovf;
        goto prec;
    case 0xfe:
        if (!e) goto unf;
        if (e == 0x7ff0) goto ovf;
        goto prec;
    default: type = t->typ; goto exc;
    }
prec:
    if (t->savcw & 0x20) goto done;
    __asm__ volatile("fnstsw %0" : "=a"(sw));
    if (!(sw & 0x20)) goto done;
    type = 8;
    goto exc;
unf:
    type = 4;
    __asm__ volatile("fldl %[c]\n\tfxch %%st(1)\n\tfscale\n\tfstp %%st(1)\n\t"
                     "fld %%st(0)\n\tfabs\n\tfcompl %[m]\n\tfnstsw %%ax\n\tsahf\n\tjae 1f\n\tfmull %[z]\n1:"
                     : "=t"(r) : "0"(r), [c] "m"(k_tr_wrap[1]), [m] "m"(k_tr_dmin), [z] "m"(k_tr_zero) : "ax", "cc");
    goto exc;
ovf:
    type = 3;
    __asm__ volatile("fldl %[c]\n\tfxch %%st(1)\n\tfscale\n\tfstp %%st(1)\n\t"
                     "fld %%st(0)\n\tfabs\n\tfcompl %[m]\n\tfnstsw %%ax\n\tsahf\n\tjbe 1f\n\tfmull %[z]\n1:"
                     : "=t"(r) : "0"(r), [c] "m"(k_tr_wrap[0]), [m] "m"(k_tr_dmax), [z] "m"(k_tr_inf) : "ax", "cc");
exc:
    x.type = type;
    __asm__ volatile("fstpl %0" : "=m"(x.retval) : "t"(r) : "st");
    tr_87except(t->op, &x, &t->savcw);
    __asm__ volatile("fldl %1" : "=t"(r) : "m"(x.retval));
done:
    __asm__ volatile("fldcw %0\n\tfwait" : : "m"(t->savcw));
    return r;
}

/* FUN_0050e5c0 (__cintrindisp2): the caller's word saved, __trandisp2, cintrinexit. The operands are kept as doubles for
 * _matherr (fst qword: flags) only when _matherr_flag (0x56d4d0) is 0 — it is 9876, never written */
static long double tr_cintrindisp2(const crt_trantab *tab, long double st1, long double st0)
{
    crt_tran t;
    __asm__ volatile("fstcw %0" : "=m"(t.savcw));
    const long double r = tr_dispatch2(&t, tab, st1, st0);
    return tr_exit(&t, r);
}

/* FUN_004fb33a (_CIatan2: st1 y, st0 x): finite non-zero → fpatan at 64-bit precision (π − it for x < 0, negated for
 * y < 0), the 80-bit result; y ±0 or x ±inf (the other finite) → ±0 / ±π by x's sign; x ±0 or y ±inf (the other finite)
 * → ±π/2; both inf → the indefinite, EDOM; a NaN → the x87's NaN sum rounded to double, EDOM. A result below the double
 * range: _UNDERFLOW → the truncated double denormal, no errno. An 80-bit denormal counts as a zero */
long double crt_atan2(long double y, long double x)
{
    return tr_cintrindisp2(&s_tr_atan2, y, x);
}

/* FUN_004fbd4a (_CIfmod: st1 x, st0 y): both finite non-zero → fprem's exact remainder (x's sign); x ±0 (or an 80-bit
 * denormal) with y finite non-zero → +0; y ±0 (or an 80-bit denormal), y ±inf or x ±inf → the indefinite, EDOM
 * (fmod(x, ±inf) too); a NaN as atan2's */
long double crt_fmod(long double x, long double y)
{
    return tr_cintrindisp2(&s_tr_fmod, x, y);
}

