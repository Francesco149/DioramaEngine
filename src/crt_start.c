/* crt_start.c — the process entry and what VC9's startup does before WinMain (docs/findings/msvc-crt.md "The start-up"):
 * the security cookie, __tmainCRTStartup (heap, _mtinit, _RTC_Initialize, _ioinit, the command line and environment,
 * argv / envp, _cinit: floating point, the C initializers (__xi), the C++ static constructors (__xc), WinMain, exit), the
 * PE-image checks those use, and the floating-point control (_control87 / _controlfp_s / _fpmath / the SSE2 probes). */
#include "crt_core.h"
#include "crt_locale.h"
#include "crt_stdio.h"

#define C g_crt_calls

/* the xi / xc / xp / xt / RTC table entries are retail VAs; those whose function this CRT ports are run as the port
 * (the standalone has no thunks for CRT-internal entries), every other one (the game's static constructors 0x529xxx,
 * the unported terminators _endstdio 0x4f8be1 / __termconout 0x521850) through its VA (a thunk onto its port in the
 * standalone, retail itself under the hybrid) */
static void rtc_terminate(void);
static const struct { uint32_t va; int32_t (*fn)(void); } s_ported[] = {
    { CRT_VA(0x4f8b30u), crt_initstdio },            /* __initstdio */
    { CRT_VA(0x4fa4a7u), crt_initonexit },           /* __initonexit */
    { CRT_VA(0x501a24u), crt_init_sse2_available },      /* __sse2_available = __get_sse2_info() */
    { CRT_VA(0x503ee7u), crt_initmbctable },         /* __initmbctable */
    { CRT_VA(0x50b3c1u), crt_sse2_mathfcns_init },   /* __sse2_mathfcns_init */
    { CRT_VA(0x5116a3u), crt_init_cxx_uef },             /* SetUnhandledExceptionFilter(__CxxUnhandledExceptionFilter) */
};
static uint32_t run_entry(uint32_t va, crt_entry_call call)
{
    for (unsigned i = 0; i < sizeof s_ported / sizeof s_ported[0]; i++)
        if (s_ported[i].va == va) return (uint32_t)s_ported[i].fn();
    if (va == CRT_VA(0x502c17u)) {
        rtc_terminate();
        return 0;
    }
    return call(va);
}

/* FUN_004f6ccd (_initterm; usercall: EAX = first, [esp+4] = last): every non-NULL entry, in order; `call` = the call
 * field of the retail call site the table belongs to (rhost: a gate at retail's ESP there) */
void crt_initterm(const uint32_t *a, const uint32_t *z, crt_entry_call call)
{
    for (; a && a < z; a++)
        if (*a) run_entry(*a, call);
}

/* FUN_004f6cea (_initterm_e): stops at the first non-zero return (the error code) */
int32_t crt_initterm_e(const uint32_t *a, const uint32_t *z, crt_entry_call call)
{
    int32_t r = 0;
    for (; a && a < z && !r; a++)
        if (*a) r = (int32_t)run_entry(*a, call);
    return r;
}

/* FUN_00502bf1 (_RTC_Initialize) / FUN_00502c17 (_RTC_Terminate): __rtc_iaa..__rtc_izz (0x54da4c, empty), __rtc_taa..
 * __rtc_tzz (0x54da54, empty) */
static void rtc_initialize(void) { crt_initterm(g_crt.rtc_ia, g_crt.rtc_iz, C.rt_call); }
static void rtc_terminate(void) { crt_initterm(g_crt.rtc_ta, g_crt.rtc_tz, C.rt_call); }

/* FUN_00501a24 / YSF_005366e2 (an xi entry): __sse2_available = __get_sse2_info() */
int32_t crt_init_sse2_available(void)
{
    *g_crt.sse2_available = (uint32_t)crt_get_sse2_info();
    return 0;
}

/* FUN_005116a3 / YSF_0053d77e (an xi entry): SetUnhandledExceptionFilter(__CxxUnhandledExceptionFilter 0x511661) */
int32_t crt_init_cxx_uef(void)
{
    C.xu_setuef((LPTOP_LEVEL_EXCEPTION_FILTER)CRT_P(g_crt.cxx_uef));
    return 0;
}

/* ================================ the PE image ================================ */

/* FUN_00502c40 (_ValidateImageBase): MZ, PE\0\0, the PE32 optional-header magic 0x10b */
static int32_t validate_image_base(const uint8_t *b)
{
    if (*(const uint16_t *)b != 0x5a4d) return 0;
    const uint8_t *nt = b + *(const int32_t *)(b + 0x3c);
    return *(const uint32_t *)nt == 0x4550 && *(const uint16_t *)(nt + 0x18) == 0x10b;
}

/* FUN_00502c80 (_FindPESection): the section holding rva, or NULL */
static const uint8_t *find_pe_section(const uint8_t *b, uint32_t rva)
{
    const uint8_t *nt = b + *(const int32_t *)(b + 0x3c);
    uint32_t n = *(const uint16_t *)(nt + 6);
    const uint8_t *s = nt + 0x18 + *(const uint16_t *)(nt + 0x14);
    for (uint32_t i = 0; i < n; i++, s += 40) {
        uint32_t va = *(const uint32_t *)(s + 12);
        if (rva >= va && rva < va + *(const uint32_t *)(s + 8)) return s;
    }
    return NULL;
}

/* FUN_00502cd0 (_IsNonwritableInCurrentImage): va lies in a section without IMAGE_SCN_MEM_WRITE (characteristics ≥ 0).
 * PORT-DEBT(crt-seh-image, simplified, 0x502cd0): retail's __try (any fault → FALSE) is not reproduced; the headers are retail's (mapped) */
int32_t crt_is_nonwritable(uint32_t va)
{
    const uint8_t *b = g_crt.image_base;
    if (!b || !validate_image_base(b)) return 0;
    const uint8_t *s = find_pe_section(b, va - CRT_A(b));
    return s && *(const int32_t *)(s + 36) >= 0;
}

/* ================================ the security cookie ================================ */

/* FUN_00511b89 (__security_init_cookie): unless already set (≠ 0xBB40E64E and high half ≠ 0): FILETIME lo ^ hi ^ pid ^
 * tid ^ GetTickCount ^ QPC lo ^ hi; the default value bumped, a zero high half filled from the low one; the complement */
void crt_security_init_cookie(void)
{
    uint32_t c = *g_crt.security_cookie;
    if (c != 0xbb40e64eu && (c & 0xffff0000u)) {
        *g_crt.security_cookie_c = ~c;
        return;
    }
    FILETIME ft = { 0, 0 };
    LARGE_INTEGER pc;
    C.ck_ft(&ft);
    uint32_t v = ft.dwLowDateTime ^ ft.dwHighDateTime;
    v ^= C.ck_pid();
    v ^= C.ck_tid();
    v ^= C.ck_tick();
    C.ck_qpc(&pc);
    v ^= pc.LowPart ^ (uint32_t)pc.HighPart;
    if (v == 0xbb40e64eu) v = 0xbb40e64fu;
    else if (!(v & 0xffff0000u)) v |= v << 16;
    *g_crt.security_cookie = v;
    *g_crt.security_cookie_c = ~v;
}

/* ================================ floating point ================================ */

/* the abstract control word (_MCW_EM | _MCW_RC | _MCW_PC | _MCW_IC | _EM_DENORMAL) of an x87 control word */
static uint32_t abstract_cw(uint16_t cw)
{
    uint32_t r = 0;
    if (cw & 0x01) r |= 0x10;       /* _EM_INVALID */
    if (cw & 0x04) r |= 0x08;       /* _EM_ZERODIVIDE */
    if (cw & 0x08) r |= 0x04;       /* _EM_OVERFLOW */
    if (cw & 0x10) r |= 0x02;       /* _EM_UNDERFLOW */
    if (cw & 0x20) r |= 0x01;       /* _EM_INEXACT */
    if (cw & 0x02) r |= 0x80000;    /* _EM_DENORMAL */
    switch (cw & 0xc00) {           /* RC */
    case 0x400: r |= 0x100; break;
    case 0x800: r |= 0x200; break;
    case 0xc00: r |= 0x300; break;
    }
    switch (cw & 0x300) {           /* PC: 00 → _PC_24, 10 → _PC_53, 11 → _PC_64 (0), 01 → 0 */
    case 0x000: r |= 0x20000; break;
    case 0x200: r |= 0x10000; break;
    }
    if (cw & 0x1000) r |= 0x40000;  /* _IC_AFFINE */
    return r;
}

/* FUN_004f76e2 (_hw_cw; usercall EBX): the x87 control word of an abstract one */
static uint16_t hw_cw(uint32_t a)
{
    uint32_t r = (a & 0x10) != 0;
    if (a & 0x08) r |= 0x04;
    if (a & 0x04) r |= 0x08;
    if (a & 0x02) r |= 0x10;
    if (a & 0x01) r |= 0x20;
    if (a & 0x80000) r |= 0x02;
    switch (a & 0x300) {
    case 0x100: r |= 0x400; break;
    case 0x200: r |= 0x800; break;
    case 0x300: r |= 0xc00; break;
    }
    if (!(a & 0x30000)) r |= 0x300;
    else if ((a & 0x30000) == 0x10000) r |= 0x200;
    if (a & 0x40000) r |= 0x1000;
    return (uint16_t)r;
}

/* the abstract word of an MXCSR (masks, DM, RC, FZ / DAZ: 0x8040 → _DN_FLUSH 0x1000000? see the table below) */
static uint32_t abstract_mxcsr(uint32_t m)
{
    uint32_t r = 0;
    if (m & 0x80) r |= 0x10;
    if (m & 0x200) r |= 0x08;
    if (m & 0x400) r |= 0x04;
    if (m & 0x800) r |= 0x02;
    if (m & 0x1000) r |= 0x01;
    if (m & 0x100) r |= 0x80000;
    switch (m & 0x6000) {
    case 0x2000: r |= 0x100; break;
    case 0x4000: r |= 0x200; break;
    case 0x6000: r |= 0x300; break;
    }
    switch (m & 0x8040) {           /* DAZ 0x40 / FZ 0x8000 → _DN_FLUSH_OPERANDS_SAVE_RESULTS 0x2000000, _DN_SAVE_OPERANDS_
                                     * FLUSH_RESULTS 0x3000000, _DN_FLUSH 0x1000000 */
    case 0x0040: r |= 0x2000000; break;
    case 0x8000: r |= 0x3000000; break;
    case 0x8040: r |= 0x1000000; break;
    }
    return r;
}

/* FUN_004f7853 (__hw_cw_sse2; fastcall EDX): the MXCSR bits of an abstract word */
static uint32_t hw_cw_sse2(uint32_t a)
{
    uint32_t r = 0;
    if (a & 0x10) r = 0x80;
    if (a & 0x08) r |= 0x200;
    if (a & 0x04) r |= 0x400;
    if (a & 0x02) r |= 0x800;
    if (a & 0x01) r |= 0x1000;
    if (a & 0x80000) r |= 0x100;
    switch (a & 0x300) {
    case 0x100: r |= 0x2000; break;
    case 0x200: r |= 0x4000; break;
    case 0x300: r |= 0x6000; break;
    }
    switch (a & 0x3000000) {
    case 0x1000000: return r | 0x8040;
    case 0x2000000: return r | 0x40;
    case 0x3000000: return r | 0x8000;
    }
    return r;
}

static uint32_t get_mxcsr(void)
{
    uint32_t m;
    __asm__ volatile("stmxcsr %0" : "=m"(m));
    return m;
}

/* FUN_00504409 (__set_fpsr_sse2): ldmxcsr, DAZ (0x40) dropped unless the CPU took it once (0x56ce48)
 * PORT-DEBT(crt-seh-daz, simplified, 0x504409): retail's __except clears the flag when the ldmxcsr faults; every SSE2 CPU this runs on accepts DAZ */
static void set_fpsr_sse2(uint32_t m)
{
    if (!*g_crt.sse2_available) return;
    if (!(m & 0x40) || !*g_crt.daz_ok) m &= ~0x40u;
    __asm__ volatile("ldmxcsr %0" : : "m"(m));
}

/* FUN_004f8054 / YSF_0052f7c0 (_control87): x87 — the abstract word of fstcw, (new & mask) | (old & ~mask), written (fldcw) and read
 * back only when it changed; with __sse2_available the MXCSR the same way (mask & 0x308031F), and the two words
 * combined (|), _EM_AMBIGUOUS 0x80000000 when they disagree in 0x8031F */
uint32_t crt_control87(uint32_t nv, uint32_t mask)
{
    uint16_t cw;
    __asm__ volatile("fstcw %0" : "=m"(cw));
    uint32_t x87 = abstract_cw(cw);
    uint32_t want = (nv & mask) | (x87 & ~mask);
    if (want != x87) {
        uint16_t w = hw_cw(want);
        __asm__ volatile("fldcw %0\n\tfstcw %0" : "+m"(w));
        x87 = abstract_cw(w);
    }
    if (!*g_crt.sse2_available) return x87;
    uint32_t sm = mask & 0x308031fu;
    uint32_t sse = abstract_mxcsr(get_mxcsr());
    uint32_t swant = (nv & sm) | (sse & ~sm);
    if (swant != sse) {
        set_fpsr_sse2(hw_cw_sse2(swant));
        sse = abstract_mxcsr(get_mxcsr());
    }
    uint32_t r = x87 | sse;
    if ((x87 ^ sse) & 0x8031fu) r |= 0x80000000u;
    return r;
}

/* FUN_005042dd / YSF_005365c4 (_controlfp_s): the denormal-control bit is masked out of `mask`; invalid bits → the current word to
 * *cur, EINVAL + _invalid_parameter */
int32_t crt_controlfp_s(uint32_t *cur, uint32_t nv, uint32_t mask)
{
    if (mask & 0xfff7ffffu & nv & 0xfcf0fce0u) {
        if (cur) *cur = crt_control87(0, 0);
        *crt_errno() = CRT_EINVAL;
        crt_invalid_parameter();
        return CRT_EINVAL;
    }
    uint32_t r = crt_control87(nv, mask & 0xfff7ffffu);
    if (cur) *cur = r;
    return 0;
}

/* FUN_0050258a (_setdefaultprecision): _controlfp_s(NULL, _PC_53, _MCW_PC) — the startup x87 word 0x27F already has
 * PC = 53 bits; D3D's CreateDevice later drops it to 24 (CLAUDE.md x87) */
static void setdefaultprecision(void)
{
    if (crt_controlfp_s(NULL, 0x10000u, 0x30000u)) crt_invoke_watson();
}

/* FUN_005025f3 (_ms_p5_mp_test_fdiv): IsProcessorFeaturePresent(PF_FLOATING_POINT_PRECISION_ERRATA = 0), else the
 * Pentium FDIV test _ms_p5_test_fdiv 0x502??? (unported: kernel32 always exports the function on NT —
 * PORT-DEBT(crt-fdiv, hardcode, 0x5025f3): the fallback answers 0) */
static uint32_t ms_p5_mp_test_fdiv(void)
{
    HMODULE k = C.pf_gmh("KERNEL32");
    FARPROC f;
    if (k && (f = C.pf_gpa(k, "IsProcessorFeaturePresent"))) return ((BOOL (WINAPI *)(DWORD))f)(0);
    return 0;
}

/* FUN_004f69db (_fpmath): printf's float hooks (_cfltcvt_init), _adjust_fdiv, the 53-bit default precision, fnclex */
void crt_fpmath(int32_t floatinit)
{
    crt_cfltcvt_init();
    *g_crt.adjust_fdiv = ms_p5_mp_test_fdiv();
    if (floatinit) setdefaultprecision();
    __asm__ volatile("fnclex");
}

/* FUN_00501972 (_has_osfxsr_set): retail executes movapd xmm0, xmm1 under __try (#UD → 0) — the OS has FXSR enabled on
 * every NT this runs on: 1 */
static int32_t has_osfxsr_set(void) { return 1; }

/* FUN_005019c2 (__get_sse2_info): CPUID available (EFLAGS.ID toggles) and leaf 1 EDX bit 26, and the OS saves XMM */
int32_t crt_get_sse2_info(void)
{
    uint32_t f0, f1, edx = 0;
    __asm__ volatile("pushfl\n\tpopl %0\n\tmovl %0, %1\n\txorl $0x200000, %1\n\tpushl %1\n\tpopfl\n\tpushfl\n\tpopl %1"
                     : "=&r"(f0), "=&r"(f1) : : "cc");
    if (f0 != f1) {
        __asm__ volatile("pushl %0\n\tpopfl" : : "r"(f0) : "cc");
        uint32_t a = 0, b, c;
        __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(edx));
        a = 1;
        __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(edx));
    }
    return (edx & 0x4000000u) && has_osfxsr_set();
}

/* FUN_0050b3c1 / YSF_0053d653 (__sse2_mathfcns_init, an xi entry): __use_sse2_mathfcns = __get_sse2_info() (src/crtm.c's SSE2 bodies) */
int32_t crt_sse2_mathfcns_init(void)
{
    *g_crt.use_sse2_mathfcns = 0;
    *g_crt.use_sse2_mathfcns = (uint32_t)crt_get_sse2_info();
    return 0;
}

/* FUN_00502569 (_initp_misc_cfltcvt_tab): the 10 float-conversion pointers __cfltcvt_init stored, encoded in place */
static void initp_misc_cfltcvt_tab(void)
{
    for (unsigned i = 0; i < 10; i++) g_crt.cfltcvt_tab[i] = crt_encode_pointer(g_crt.cfltcvt_tab[i]);
}

/* ================================ _cinit ================================ */

/* FUN_004f6d86 (_cinit): _FPinit (= __fpmath, in .rdata: non-writable) — the float support; the cfltcvt table
 * encoded; the C initializers (__xi: stop at an error); _RTC_Terminate atexit'd; the C++ constructors (__xc); the TLS
 * callback (__dyn_tls_init_callback 0x5e8974: NULL in this exe) */
int32_t crt_cinit(int32_t floatinit)
{
    if (*g_crt.fpmath_hook && crt_is_nonwritable(CRT_A(g_crt.fpmath_hook))) crt_fpmath(floatinit);
    initp_misc_cfltcvt_tab();
    int32_t r = crt_initterm_e(g_crt.xi_a, g_crt.xi_z, C.ci_xi);
    if (r) return r;
    crt_atexit(g_crt.rtc_terminate);
    crt_initterm(g_crt.xc_a, g_crt.xc_z, C.ci_xc);
    if (*g_crt.dyn_tls_init && crt_is_nonwritable(CRT_A(g_crt.dyn_tls_init)))
        ((void (WINAPI *)(void *, DWORD, void *))CRT_P(*g_crt.dyn_tls_init))(NULL, DLL_THREAD_ATTACH, NULL);
    return 0;
}

/* ================================ argv / environment ================================ */

/* FUN_005117fd (parse_cmdline; usercall EDX = cmdstart, EDI = &numchars): argv[] / the strings or (args NULL) only
 * the counts; the program name ends at a space or tab outside quotes (no backslash rules), the arguments follow
 * VC9's 2n backslashes + quote rules; DBCS lead bytes pair with their trail (_ismbblead: the startup code page) */
static void parse_cmdline(const char *p, char **argv, char *args, uint32_t *numargs, uint32_t *numchars)
{
    int32_t inquote = 0;
    uint8_t c;
    *numchars = 0;
    *numargs = 1;
    if (argv) *argv++ = args;
    do {
        if (*p == '"') {
            inquote = !inquote;
            c = '"';
            p++;
            continue;
        }
        ++*numchars;
        if (args) *args++ = *p;
        c = (uint8_t)*p++;
        if (crt_ismbblead(c)) {
            ++*numchars;
            if (args) *args++ = *p;
            p++;
        }
    } while (c && (inquote || (c != ' ' && c != '\t')));
    if (!c) p--;
    else if (args) args[-1] = 0;
    inquote = 0;
    for (;;) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        if (argv) *argv++ = args;
        ++*numargs;
        for (;;) {
            int32_t copy = 1;
            uint32_t slashes = 0;
            while (*p == '\\') {
                p++;
                slashes++;
            }
            if (*p == '"') {
                if (!(slashes & 1)) {
                    if (inquote && p[1] == '"') p++;
                    else {
                        copy = 0;
                        inquote = !inquote;
                    }
                }
                slashes >>= 1;
            }
            while (slashes--) {
                if (args) *args++ = '\\';
                ++*numchars;
            }
            if (!*p || (!inquote && (*p == ' ' || *p == '\t'))) break;
            if (copy) {
                if (args) {
                    if (crt_ismbblead((uint8_t)*p)) {
                        *args++ = *p++;
                        ++*numchars;
                    }
                    *args++ = *p;
                } else if (crt_ismbblead((uint8_t)*p)) {
                    p++;
                    ++*numchars;
                }
                ++*numchars;
            }
            p++;
        }
        if (args) *args++ = 0;
        ++*numchars;
    }
    if (argv) *argv = NULL;
    ++*numargs;
}

/* FUN_00511997 (_setargv): _pgmname = GetModuleFileNameA (_pgmptr → it), the command line (empty → the program name)
 * parsed twice: the sizes, then one _malloc_crt block = argv[] + the strings; __argc / __argv */
int32_t crt_setargv(void)
{
    uint32_t nargs, nchars;
    if (!*g_crt.mbctype_initialized) crt_initmbctable();
    g_crt.pgmname[0x104] = 0;
    C.sa_modname(NULL, g_crt.pgmname, 0x104u);
    *g_crt.pgmptr = g_crt.pgmname;
    const char *cmd = *g_crt.acmdln;
    if (!cmd || !*cmd) cmd = g_crt.pgmname;
    parse_cmdline(cmd, NULL, NULL, &nargs, &nchars);
    if (nargs >= 0x3fffffffu || nchars == 0xffffffffu) return -1;
    uint32_t n = 4 * nargs + nchars;
    if (n < nchars) return -1;
    char **argv = crt_malloc_crt(n);
    if (!argv) return -1;
    parse_cmdline(cmd, argv, (char *)(argv + nargs), &nargs, &nchars);
    *g_crt.argc = (int32_t)nargs - 1;
    *g_crt.argv = argv;
    return 0;
}

/* FUN_00511710 (_setenvp): _environ = one _calloc_crt'd copy per "NAME=value" (the drive entries "=C:=…" skipped), the
 * _aenvptr block freed */
int32_t crt_setenvp(void)
{
    if (!*g_crt.mbctype_initialized) crt_initmbctable();
    char *p = *g_crt.aenvptr;
    uint32_t n = 0;
    if (!p) return -1;
    for (; *p; p += crt_strlen(p) + 1)
        if (*p != '=') n++;
    char **env = crt_calloc_crt(n + 1, 4);
    *g_crt.environ_ = env;
    if (!env) return -1;
    for (p = *g_crt.aenvptr; *p;) {
        uint32_t len = crt_strlen(p) + 1;
        if (*p != '=') {
            char *s = crt_calloc_crt(len, 1);
            *env = s;
            if (!s) {
                crt_free(*g_crt.environ_);
                *g_crt.environ_ = NULL;
                return -1;
            }
            if (crt_strcpy_s(s, len, p)) crt_invoke_watson();
            env++;
        }
        p += len;
    }
    crt_free(*g_crt.aenvptr);
    *g_crt.aenvptr = NULL;
    *env = NULL;
    *g_crt.env_initialized = 1;
    return 0;
}

/* FUN_00511a52 (__crtGetEnvironmentStringsA): the wide block converted (CP_ACP) into a _malloc_crt copy (f_use 1), or —
 * GetEnvironmentStringsW unimplemented (ERROR_CALL_NOT_IMPLEMENTED 120: f_use 2) — the ANSI block copied */
char *crt_get_environment_strings(void)
{
    uint32_t mode = *g_crt.envstr_mode;
    LPWCH w = NULL;
    if (!mode) {
        w = C.es_getw();
        if (w) {
            *g_crt.envstr_mode = mode = 1;
        } else if (C.es_lasterr() == ERROR_CALL_NOT_IMPLEMENTED) {
            *g_crt.envstr_mode = mode = 2;
        } else {
            mode = *g_crt.envstr_mode;
        }
    }
    if (mode == 1) {
        char *r = NULL;
        if (!w && !(w = C.es_getw())) return NULL;
        LPWCH e = w;
        while (*e) {
            while (*e) e++;
            e++;
        }
        int32_t wn = (int32_t)(e - w) + 1;
        int32_t n = C.es_w2mb(CP_ACP, 0, w, wn, NULL, 0, NULL, NULL);
        if (n) {
            char *b = crt_malloc_crt((uint32_t)n);
            if (b && !C.es_w2mb(CP_ACP, 0, w, wn, b, n, NULL, NULL)) {
                crt_free(b);
                b = NULL;
            }
            r = b;
        }
        C.es_freew(w);
        return r;
    }
    if (mode != 2 && mode != 0) return NULL;
    LPCH a = C.es_geta();
    if (!a) return NULL;
    LPCH e = a;
    while (*e) {
        while (*e) e++;
        e++;
    }
    uint32_t n = (uint32_t)(e - a) + 1;
    char *b = crt_malloc_crt(n);
    if (!b) {
        C.es_freea1(a);
        return NULL;
    }
    crt_memcpy(b, a, n);
    C.es_freea2(a);
    return b;
}

/* FUN_005116b1 (_wincmdln): the command line past the program name (quotes toggle, DBCS pairs) and the blanks after it */
char *crt_wincmdln(void)
{
    static char s_empty[1];   /* retail: .rdata 0x52c549 "" */
    int32_t inquote = 0;
    if (!*g_crt.mbctype_initialized) crt_initmbctable();
    const unsigned char *p = (const unsigned char *)*g_crt.acmdln;
    if (!p) p = (const unsigned char *)s_empty;
    for (;;) {
        unsigned char c = *p;
        if (c <= ' ') {
            if (!c) return (char *)p;
            if (!inquote) break;
        }
        if (c == '"') inquote = !inquote;
        if (crt_ismbblead(c)) p++;
        p++;
    }
    while (*p && *p <= ' ') p++;
    return (char *)p;
}

/* ================================ the entry ================================ */

/* FUN_004fc56d (fast_error_exit): banner (console error mode), message, ExitProcess(255) */
static __attribute__((noreturn)) void fast_error_exit(int32_t code)
{
    if (*g_crt.error_mode == 1) crt_ff_msgbanner();
    crt_nmsg_write(code);
    crt_exit_process(0xff);
}

/* the managed-app test (__tmainCRTStartup's check_managed_app, inlined): a PE32 image with a COM descriptor directory */
static int32_t managed_app(void)
{
    const uint8_t *b = g_crt.image_base;
    if (!b || *(const uint16_t *)b != 0x5a4d) return 0;
    const uint8_t *nt = b + *(const int32_t *)(b + 0x3c);
    if (*(const uint32_t *)nt != 0x4550 || *(const uint16_t *)(nt + 0x18) != 0x10b) return 0;
    return *(const uint32_t *)(nt + 0x74) > 14 && *(const uint32_t *)(nt + 0xe8) != 0;
}

/* FUN_004fc5dd (__tmainCRTStartup): GetStartupInfoA; the heap (_heap_init(1): R6028 fatal), _mtinit (R6016), _RTC_
 * Initialize, _ioinit (R6027), _acmdln / _aenvptr, _setargv (R6008), _setenvp (R6009), _cinit(TRUE), _wincmdln, WinMain
 * (nCmdShow: STARTUPINFO's wShowWindow under STARTF_USESHOWWINDOW, else SW_SHOWDEFAULT 10), exit (a managed app: _cexit
 * and return).
 * PORT-DEBT(crt-seh-start, simplified, 0x4fc5dd): the __except(_XcptFilter) around it is not reproduced */
int32_t crt_tmain_startup(void)
{
    STARTUPINFOA si;
    C.st_startinfo(&si);
    int32_t managed = managed_app();
    if (!crt_heap_init(1)) fast_error_exit(28);
    if (!crt_mtinit()) fast_error_exit(16);
    rtc_initialize();
    if (crt_ioinit() < 0) crt_amsg_exit(27);
    *g_crt.acmdln = C.st_cmdline();
    *g_crt.aenvptr = crt_get_environment_strings();
    if (crt_setargv() < 0) crt_amsg_exit(8);
    if (crt_setenvp() < 0) crt_amsg_exit(9);
    int32_t r = crt_cinit(1);
    if (r) crt_amsg_exit(r);
    char *cmd = crt_wincmdln();
    int show = (si.dwFlags & STARTF_USESHOWWINDOW) ? si.wShowWindow : SW_SHOWDEFAULT;
    int ret = C.st_winmain((HINSTANCE)g_crt.image_base, NULL, cmd, show);
    if (!managed) crt_exit(ret);
    crt_cexit();
    return ret;
}

/* FUN_004fc75b / YSF_005325f4 (the PE entry): __security_init_cookie, then __tmainCRTStartup (jmp: never returns here) */
void crt_entry(void)
{
    C.ep_cookie();   /* crt_security_init_cookie (rhost: its deterministic stand-in — the default cookie kept) */
    crt_tmain_startup();
    crt_exit_process(0);   /* unreachable for this exe (managed_app() = 0: exit inside) */
}
