/* rh_ginifile.inc — included by rh_hooks.c after rh_gaudmgr.inc: src/ginifile.c — retail's CIniFile (ys6_win.ini /
 * common.ini; app_init 0x40a320, the shutdown 0x40a820, 0x40bda0, the effect manager 0x42e600) on retail's own MSVC 2008
 * std::string / std::vector objects — entry hooks for every function retail calls from outside the class: the constructor
 * 0x4cbfe0, load 0x4cc310, save 0x4c98e0, the destructor 0x40a2a0, select 0x4cc2f0, the getters 0x4c8f10 (ini_int's row) /
 * 0x4c91d0 / 0x4c8f80 (ini_float) / 0x4c8ca0 (ini_str) / 0x4c9060, the setters 0x4cb2f0 / 0x4cb480, the key lookup 0x4c8b90
 * and its find-or-append 0x4cb110 (retail's 0x4c9040 / 0x4cb240 / 0x4cb410 / 0x4cb5a0 call them). Not hooked: the class's
 * internals (only hooked callers) and the std::string members 0x409440 / 0x4098d0 / 0x4099b0 / … (callers all over the exe).
 * Gates: every operator new / delete / new[] / delete[], memcpy_s, memset, _stricmp, _mbschr / _mbsrchr, strtol, atof (st0),
 * _itoa, the throws and string::erase 0x4093b0, and the File class (OpenRead / GetSize / Read / Close / the destructor /
 * Create / GetPosition / Write; the File object on the port's stack) — each into retail at its site's ESP: its function's
 * entry − depth (+ the _alloca's real size after one). Context: the hooked entry pushes f->esp; every port → port call goes
 * through g_gini_calls.enter(callee, the call's depth) / leave(), pushing the callee's entry (caller's − depth − 4); one kind
 * per ported function (GC_GI_FIRST + GI_*), checked by each gate. */
static uint32_t g_gi_ax[32];               /* the running frame's _alloca bytes past spdelta's depths, by context level */
static long g_gig[96], g_gie[GI_N], g_gix;
static int gi_top(void) { return g_gc_n ? (int)g_gc_kind[g_gc_n - 1] - GC_GI_FIRST : -1; }
static void b_gi_enter(int k, uint32_t depth)
{
    const int t = gi_top();
    if (t < 0 || t >= GI_N) rh_fatal("ginifile: an edge to %d outside the class (context %d)", k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gie[k]++;
    gc_push(GC_GI_FIRST + k, g_gc_esp[g_gc_n - 1] - depth - 4u);
    g_gi_ax[g_gc_n - 1] = 0;
}
static void b_gi_leave(void) { gc_pop(); }
/* _alloca(size) via __alloca_probe_16 0x4fba70 at `depth`: ESP → (ESP − size) & ~15 */
static uint32_t b_gi_alloca(uint32_t depth, uint32_t size)
{
    const int t = gi_top();
    if (t < 0 || t >= GI_N) rh_fatal("ginifile: an _alloca outside the class");
    const uint32_t sp = g_gc_esp[g_gc_n - 1] - depth, x = sp - ((sp - size) & ~15u);
    g_gix++;
    return g_gi_ax[g_gc_n - 1] = x;
}
static uint32_t gi_sp(int k, int fn, uint32_t depth, uint32_t n, int ax, const char *what)
{
    if (gi_top() != fn) rh_fatal("gates: %s outside its function (context %d, want %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1, GC_GI_FIRST + fn);
    g_gig[k]++;
    return g_gc_esp[g_gc_n - 1] - depth - (ax ? g_gi_ax[g_gc_n - 1] : 0) + 4u * n;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
/* gate_call for a callee returning in st0 (atof) */
static double __attribute__((noinline)) gate_call_st0(uint32_t fn, uint32_t sp, const uint32_t *a, int n)
{
    RH_GATE_NOTE(fn);
    rh_scrub_gate(sp);
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    uint32_t here, old = g_hook_top;
    double d;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    g_hook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        "fstpl %[d]\n\t"
        : [d] "=m"(d) : [top] "r"(top), [fn] "r"(fn) : "eax", "ecx", "esi", "edx", "memory", "cc");
    g_hook_top = old;
    return d;
}
#define GDEL(name, k, fn, depth, va, what) \
    static void name(void *p) { const uint32_t a[1] = { U(p) }; gate_call(va, gi_sp(k, fn, depth, 1, 0, what), 0, a, 1); }
#define GNEW(name, k, fn, depth, va, what) \
    static void *name(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(va, gi_sp(k, fn, depth, 1, 0, what), 0, a, 1); }
#define GCPY(name, k, fn, depth, what) \
    static int name(void *d, size_t dn, const void *s, size_t n) \
    { const uint32_t a[4] = { U(d), (uint32_t)dn, U(s), (uint32_t)n }; return (int)gate_call(0x4f720du, gi_sp(k, fn, depth, 4, 0, what), 0, a, 4); }
#define GX0(name, k, fn, depth, va, what) \
    static void name(void) { gate_call(va, gi_sp(k, fn, depth, 0, 0, what), 0, NULL, 0); rh_fatal("ginifile: %s returned", what); }
#define GTHROW(name, k, fn, depth, what) \
    static void name(void *o, const void *ti) \
    { const uint32_t a[2] = { U(o), U(ti) }; gate_call(0x4f69feu, gi_sp(k, fn, depth, 2, 0, what), 0, a, 2); rh_fatal("ginifile: %s returned", what); }
#define GERASE(name, k, depth, what) \
    static void name(ms_string *s, uint32_t off, uint32_t n) \
    { const uint32_t a[2] = { off, n }; gate_call(0x4093b0u, gi_sp(k, GI_ASUB, depth, 2, 0, what), U(s), a, 2); }
#define GMBS(name, k, fn, depth, ax, va, what) \
    static unsigned char *name(const unsigned char *s, unsigned c) \
    { const uint32_t a[2] = { U(s), c }; return (unsigned char *)(uintptr_t)gate_call(va, gi_sp(k, fn, depth, 2, ax, what), 0, a, 2); }
#define GSET(name, k, fn, depth, what) \
    static void *name(void *d, int c, size_t n) \
    { const uint32_t a[3] = { U(d), (uint32_t)c, (uint32_t)n }; return (void *)(uintptr_t)gate_call(0x4f6a50u, gi_sp(k, fn, depth, 3, 0, what), 0, a, 3); }
#define GATOF(name, k, depth, what) \
    static double name(const char *s) { const uint32_t a[1] = { U(s) }; return gate_call_st0(0x4fbc08u, gi_sp(k, GI_GFLT, depth, 1, 0, what), a, 1); }
#define GF0(name, R, k, fn, depth, va, what) \
    static R name(gi_file *f) { return (R)gate_call(va, gi_sp(k, fn, depth, 0, 0, what), U(f), NULL, 0); }
#define GFOPEN(name, k, fn, depth, va, what) \
    static int32_t name(gi_file *f, const char *p, uint32_t at) \
    { const uint32_t a[2] = { U(p), at }; return (int32_t)gate_call(va, gi_sp(k, fn, depth, 2, 0, what), U(f), a, 2); }
#define GFIO(name, k, fn, depth, va, what, CONST) \
    static int32_t name(gi_file *f, CONST void *b, uint32_t n, uint32_t *d) \
    { const uint32_t a[3] = { U(b), n, U(d) }; return (int32_t)gate_call(va, gi_sp(k, fn, depth, 3, 0, what), U(f), a, 3); }
#define NEW_ 0x4f87fau
#define DEL_ 0x4f5f4du
/* std::string */
GNEW(b_gi_str_new, 0, GI_ALLOC, 0x10, NEW_, "0x408e9e")
static void b_gi_str_exc(void *o, const char *m) { const uint32_t a[1] = { U(m) }; gate_call(0x406550u, gi_sp(1, GI_ALLOC, 0x10, 1, 0, "0x408ebe"), U(o), a, 1); }
GTHROW(b_gi_str_throw, 2, GI_ALLOC, 0x14, "0x408ecd")
GCPY(b_gi_cp_memcpy, 3, GI_COPY, 0x3c, "0x40950f")
GDEL(b_gi_cp_delete, 4, GI_COPY, 0x30, DEL_, "0x409524")
GX0(b_gi_as_xran, 5, GI_ASUB, 0x10, 0x4f5d49u, "0x4098e3")
GERASE(b_gi_as_erase_tail, 6, 0x18, "0x409902")
GERASE(b_gi_as_erase_head, 7, 0x18, "0x40990c")
GX0(b_gi_as_xlen, 8, GI_ASUB, 0x10, 0x4f5d11u, "0x40991f")
GCPY(b_gi_as_memcpy, 9, GI_ASUB, 0x20, "0x40998a")
GX0(b_gi_ab_xlen, 10, GI_ASSIGN, 0xc, 0x4f5d11u, "0x409a0c")
GCPY(b_gi_ab_memcpy, 11, GI_ASSIGN, 0x20, "0x409a66")
GDEL(b_gi_tidy_delete, 12, GI_TIDY, 0x8, DEL_, "0x40962d")
GX0(b_gi_ps_xran, 13, GI_APSUB, 0x10, 0x4f5d49u, "0x4c88c3")
GX0(b_gi_ps_xlen, 14, GI_APSUB, 0x10, 0x4f5d11u, "0x4c88ea")
GX0(b_gi_ps_xlen2, 15, GI_APSUB, 0x10, 0x4f5d11u, "0x4c8901")
GCPY(b_gi_ps_memcpy, 16, GI_APSUB, 0x20, "0x4c897a")
GX0(b_gi_pb_xlen, 17, GI_AP, 0x10, 0x4f5d11u, "0x4c8a1b")
GX0(b_gi_pb_xlen2, 18, GI_AP, 0x10, 0x4f5d11u, "0x4c8a32")
GCPY(b_gi_pb_memcpy, 19, GI_AP, 0x20, "0x4c8a98")
GDEL(b_gi_sc_delete, 20, GI_CATC, 0x3c, DEL_, "0x4c936c")
GDEL(b_gi_cs_delete, 21, GI_CCAT, 0x3c, DEL_, "0x4c9665")
/* items / sections / vectors */
GDEL(b_gi_it_del_value, 22, GI_ITFREE, 0x20, DEL_, "0x409749")
GDEL(b_gi_it_del_key, 23, GI_ITFREE, 0x20, DEL_, "0x409770")
GDEL(b_gi_its_tidy_delete, 24, GI_ITTIDY, 0x10, DEL_, "0x40a015")
GDEL(b_gi_its_aux_delete, 25, GI_ITSFREE, 0x1c, DEL_, "0x40a080")
GDEL(b_gi_sec_del_name, 26, GI_SFREE, 0x1c, DEL_, "0x40a0ea")
GDEL(b_gi_secs_tidy_delete, 27, GI_STIDY, 0x10, DEL_, "0x40a215")
GDEL(b_gi_secs_aux_delete, 28, GI_SSFREE, 0x1c, DEL_, "0x40a280")
GDEL(b_gi_ini_del_path, 29, GI_FREE, 0x1c, DEL_, "0x40a2ea")
GNEW(b_gi_a56_new, 30, GI_ITALLOC, 0x10, NEW_, "0x4c7f1d")
static void b_gi_a56_exc(void *o, const char **m) { const uint32_t a[1] = { U(m) }; gate_call(0x4f72f8u, gi_sp(31, GI_ITALLOC, 0x10, 1, 0, "0x4c7f46"), U(o), a, 1); }
GTHROW(b_gi_a56_throw, 32, GI_ITALLOC, 0x14, "0x4c7f5d")
GNEW(b_gi_a52_new, 33, GI_SALLOC, 0x10, NEW_, "0x4c7f91")
static void b_gi_a52_exc(void *o, const char **m) { const uint32_t a[1] = { U(m) }; gate_call(0x4f72f8u, gi_sp(34, GI_SALLOC, 0x10, 1, 0, "0x4c7fba"), U(o), a, 1); }
GTHROW(b_gi_a52_throw, 35, GI_SALLOC, 0x14, "0x4c7fd1")
GNEW(b_gi_its_aux_new, 36, GI_ITINIT, 0x1c, NEW_, "0x4ca1a6")
GNEW(b_gi_secs_aux_new, 37, GI_SINIT, 0x1c, NEW_, "0x4ca206")
GNEW(b_gi_itc_aux_new, 38, GI_ITINITC, 0x30, NEW_, "0x4ca3e2")
GX0(b_gi_buy_xlen, 39, GI_ITBUY, 0x8, 0x4c94d0u, "0x4c9ee6")
GX0(b_gi_in56_xlen, 40, GI_ITINSN, 0xb0, 0x4c94d0u, "0x4ca82c")
GDEL(b_gi_in56_delete, 41, GI_ITINSN, 0xc4, DEL_, "0x4ca958")
GX0(b_gi_in52_xlen, 42, GI_SINSN, 0xa4, 0x4c9550u, "0x4cbb3f")
GDEL(b_gi_in52_delete, 43, GI_SINSN, 0xb8, DEL_, "0x4cbc59")
GDEL(b_gi_va_delete, 44, GI_ITASG, 0x14, DEL_, "0x4cacad")
/* CIniFile */
GDEL(b_gi_init_del_name, 45, GI_INIT, 0x5c, DEL_, "0x4cc082")
GDEL(b_gi_sel_del_name, 46, GI_SECSEL, 0x54, DEL_, "0x4cc118")
static int b_gi_sec_stricmp(const char *x, const char *y) { const uint32_t a[2] = { U(x), U(y) }; return (int)gate_call(0x4f8dedu, gi_sp(47, GI_SECFIND, 0x1c, 2, 0, "0x4c8b2b"), 0, a, 2); }
GSET(b_gi_tok_memset, 48, GI_TOK, 0x428, "0x4c7a42")
GMBS(b_gi_ln_mbschr_br, 49, GI_LINE, 0x49c, 1, 0x4f7123u, "0x4cc1e4")
GMBS(b_gi_ln_mbschr_eq, 50, GI_LINE, 0x49c, 0, 0x4f7123u, "0x4cc25a")
static long b_gi_int_strtol(const char *s, char **e, int b)
{ const uint32_t a[3] = { U(s), U(e), (uint32_t)b }; return (long)(int32_t)gate_call(0x4fcc6du, gi_sp(51, GI_GINT, 0xc, 3, 0, "0x4c8f6b"), 0, a, 3); }
GATOF(b_gi_flt_atof_sso, 52, 0x4, "0x4c8fa0")
GATOF(b_gi_flt_atof_heap, 53, 0x4, "0x4c8fb7")
GMBS(b_gi_str_mbsrchr, 54, GI_GSTR, 0x1c, 1, 0x4f71f6u, "0x4c8d22")
GDEL(b_gi_get_del_value, 55, GI_ITEM, 0x58, DEL_, "0x4cb1c0")
GDEL(b_gi_get_del_key, 56, GI_ITEM, 0x58, DEL_, "0x4cb1e8")
GSET(b_gi_seti_memset, 57, GI_SINT, 0xa0, "0x4cb4b6")
static char *b_gi_seti_itoa(int32_t v, char *buf, int32_t r)
{ const uint32_t a[3] = { (uint32_t)v, U(buf), (uint32_t)r }; return (char *)(uintptr_t)gate_call(0x4fb86cu, gi_sp(58, GI_SINT, 0xac, 3, 0, "0x4cb4d0"), 0, a, 3); }
/* load */
GFOPEN(b_gi_ld_open, 59, GI_LOAD, 0x3c, 0x4c18f0u, "0x4cc372")
GF0(b_gi_ld_dtor_open_, uint32_t, 60, GI_LOAD, 0x34, 0x4c1da0u, "0x4cc383")
GF0(b_gi_ld_size, uint32_t, 61, GI_LOAD, 0x34, 0x4c1cc0u, "0x4cc3a1")
GNEW(b_gi_ld_new, 62, GI_LOAD, 0x38, 0x4f5c68u, "0x4cc3ac")
GFIO(b_gi_ld_read, 63, GI_LOAD, 0x40, 0x4c1aa0u, "0x4cc3bd", )
GDEL(b_gi_ld_del_bad, 64, GI_LOAD, 0x38, 0x4f5e66u, "0x4cc3cb")
GF0(b_gi_ld_dtor_bad_, uint32_t, 65, GI_LOAD, 0x34, 0x4c1da0u, "0x4cc3df")
GF0(b_gi_ld_close_, uint32_t, 66, GI_LOAD, 0x34, 0x4c19b0u, "0x4cc401")
GDEL(b_gi_ld_delete, 67, GI_LOAD, 0x38, 0x4f5e66u, "0x4cc420")
GF0(b_gi_ld_dtor_, uint32_t, 68, GI_LOAD, 0x34, 0x4c1da0u, "0x4cc434")
static void b_gi_ld_dtor_open(gi_file *f) { (void)b_gi_ld_dtor_open_(f); }
static void b_gi_ld_dtor_bad(gi_file *f) { (void)b_gi_ld_dtor_bad_(f); }
static void b_gi_ld_close(gi_file *f) { (void)b_gi_ld_close_(f); }
static void b_gi_ld_dtor(gi_file *f) { (void)b_gi_ld_dtor_(f); }
/* save */
GFOPEN(b_gi_sv_create, 69, GI_SAVE, 0xc4, 0x4c1870u, "0x4c9968")
GF0(b_gi_sv_pos, uint32_t, 70, GI_SAVE, 0xbc, 0x4c19e0u, "0x4c9a0f")
GFIO(b_gi_sv_write_sec, 71, GI_SAVE, 0xc8, 0x4c1ba0u, "0x4c9af4", const)
GFIO(b_gi_sv_write_key, 72, GI_SAVE, 0xc8, 0x4c1ba0u, "0x4c9ca2", const)
GFIO(b_gi_sv_write_cmt, 73, GI_SAVE, 0xc8, 0x4c1ba0u, "0x4c9d70", const)
GDEL(b_gi_sv_del_hdr_b, 74, GI_SAVE, 0xc0, DEL_, "0x4c9aa2")
GDEL(b_gi_sv_del_hdr_a, 75, GI_SAVE, 0xc0, DEL_, "0x4c9acd")
GDEL(b_gi_sv_del_hdr, 76, GI_SAVE, 0xc0, DEL_, "0x4c9b19")
GDEL(b_gi_sv_del_hdr_fail, 77, GI_SAVE, 0xc0, DEL_, "0x4c9dfb")
GDEL(b_gi_sv_del_key_b, 78, GI_SAVE, 0xc0, DEL_, "0x4c9c40")
GDEL(b_gi_sv_del_key_a, 79, GI_SAVE, 0xc0, DEL_, "0x4c9c6b")
GDEL(b_gi_sv_del_key, 80, GI_SAVE, 0xc0, DEL_, "0x4c9ccb")
GDEL(b_gi_sv_del_key_fail, 81, GI_SAVE, 0xc0, DEL_, "0x4c9e2a")
GDEL(b_gi_sv_del_cmt, 82, GI_SAVE, 0xc0, DEL_, "0x4c9d98")
GDEL(b_gi_sv_del_cmt_fail, 83, GI_SAVE, 0xc0, DEL_, "0x4c9e5c")
GF0(b_gi_sv_dtor_, uint32_t, 84, GI_SAVE, 0xbc, 0x4c1da0u, "0x4c9e8c")
static void b_gi_sv_dtor(gi_file *f) { (void)b_gi_sv_dtor_(f); }
#undef GDEL
#undef GNEW
#undef GCPY
#undef GX0
#undef GTHROW
#undef GERASE
#undef GMBS
#undef GSET
#undef GATOF
#undef GF0
#undef GFOPEN
#undef GFIO
#undef NEW_
#undef DEL_
/* ---- the configs: the game config 0x407c70 (gboot.c game_config) and the engine config 0x406960 (gengine.c
 * engine_config), entry hooks. Their getters go through one field per callee (gboot.h / gengine.h): each call's site is
 * its index in the fixed call order (no getter call sits under a branch: the asm's 26 / 95 calls; 0x406960's key loop
 * runs exactly 34 times, its one site 0x406fc2) → the getter's frame at the config's entry − the site's depth − 4, then
 * the port's getter on retail's CIniFile. 0x407c70's achievement queries (0x4bfc80) and _mbschr / _mbsrchr gated at
 * their sites; 0x406960's call into the ported start-up 0x4cff00 through gengine's subsys field (GC_GE_SUB at 0x4072d6's
 * depth, as the hooked entry would push it). ---- */
enum { CF_SEL, CF_BYTE, CF_INT, CF_FLT, CF_GUID, CF_STR };
typedef struct { uint8_t t; uint16_t d; } cf_site;
#define R2(x) x, x
#define R3(x) x, x, x
#define R4(x) x, x, x, x
#define R5(x) R4(x), x
#define R6(x) R3(x), R3(x)
#define R7(x) R4(x), R3(x)
#define R8(x) R4(x), R4(x)
#define R34(x) R8(x), R8(x), R8(x), R8(x), R2(x)
static const cf_site GB_CFG[] = {
    { CF_SEL, 0x58 }, R7(((cf_site){ CF_BYTE, 0x60 })), { CF_BYTE, 0x60 }, R4(((cf_site){ CF_STR, 0x68 })),
    { CF_SEL, 0x5c }, R3(((cf_site){ CF_BYTE, 0x64 })), { CF_SEL, 0x60 }, R3(((cf_site){ CF_BYTE, 0x68 })),
    { CF_SEL, 0x64 }, R4(((cf_site){ CF_BYTE, 0x6c })),
};
static const cf_site GE_CFG[] = {
    { CF_SEL, 0x3b8 }, R3(((cf_site){ CF_INT, 0x3c0 })), R5(((cf_site){ CF_BYTE, 0x3c0 })),
    { CF_SEL, 0x3bc }, R4(((cf_site){ CF_INT, 0x3c4 })), R2(((cf_site){ CF_BYTE, 0x3c4 })), R5(((cf_site){ CF_INT, 0x3c4 })),
    R7(((cf_site){ CF_BYTE, 0x3c4 })), { CF_GUID, 0x3c4 }, { CF_BYTE, 0x3c4 }, { CF_FLT, 0x3c4 }, R6(((cf_site){ CF_BYTE, 0x3c4 })),
    { CF_SEL, 0x3c0 }, R8(((cf_site){ CF_INT, 0x3c8 })),
    { CF_SEL, 0x3c4 }, R2(((cf_site){ CF_BYTE, 0x3cc })), { CF_INT, 0x3cc }, R34(((cf_site){ CF_STR, 0x3dc })),
    { CF_INT, 0x3d4 }, R3(((cf_site){ CF_FLT, 0x3d4 })), { CF_INT, 0x3d4 },
    { CF_SEL, 0x3d0 }, { CF_BYTE, 0x3d8 }, { CF_SEL, 0x3cc }, { CF_BYTE, 0x3d4 },
};
#undef R2
#undef R3
#undef R4
#undef R5
#undef R6
#undef R7
#undef R8
#undef R34
static const cf_site *g_cf;
static int g_cf_n, g_cf_len, g_cf_kind;
static long g_cfc[2];
/* the next getter call of the running config: its frame pushed (popped by the wrapper) */
static void cf_next(int t, int k)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != g_cf_kind || !g_cf)
        rh_fatal("ginifile: a config getter outside its config (context %d)", g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    if (g_cf_n >= g_cf_len || g_cf[g_cf_n].t != t)
        rh_fatal("ginifile: config call %d is a %d, the table says %d", g_cf_n, t, g_cf_n < g_cf_len ? g_cf[g_cf_n].t : -1);
    const uint32_t d = g_cf[g_cf_n++].d;
    gc_push(GC_GI_FIRST + k, g_gc_esp[g_gc_n - 1] - d - 4u);
    g_gi_ax[g_gc_n - 1] = 0;
}
static void b_cf_select(void *f, const char *s) { cf_next(CF_SEL, GI_SELECT); gini_select(f, s); gc_pop(); }
static int32_t b_cf_int(void *f, const char *k, int32_t *o) { cf_next(CF_INT, GI_GINT); const int32_t r = gini_get_int(f, k, o); gc_pop(); return r; }
static int32_t b_cf_byte(void *f, const char *k, uint8_t *o) { cf_next(CF_BYTE, GI_GBYTE); const int32_t r = gini_get_byte(f, k, o); gc_pop(); return r; }
static int32_t b_cf_float(void *f, const char *k, float *o) { cf_next(CF_FLT, GI_GFLT); const int32_t r = gini_get_float(f, k, o); gc_pop(); return r; }
static int32_t b_cf_guid(void *f, const char *k, uint8_t *o) { cf_next(CF_GUID, GI_GGUID); const int32_t r = gini_get_guid(f, k, o); gc_pop(); return r; }
static int32_t b_cf_str(void *f, const char *k, char *o, int32_t n, int32_t e) { cf_next(CF_STR, GI_GSTR); const int32_t r = gini_get_str(f, k, o, n, e); gc_pop(); return r; }
static uint32_t cf_sp(int k, uint32_t depth, uint32_t n, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != GC_GI_GAMECFG) rh_fatal("gates: %s outside 0x407c70 (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gig[k]++;
    return g_gc_esp[g_gc_n - 1] - depth + 4u * n;
}
#define ACH(name, k, what) \
    static void name(const char *s, uint8_t *got) { const uint32_t a[2] = { U(s), U(got) }; gate_call(0x4bfc80u, cf_sp(k, 0x60, 2, what), 0, a, 2); }
ACH(b_cf_ach_nightmare, 85, "0x407d29 → 0x4bfc80")
ACH(b_cf_ach_napishtim, 86, "0x407d58 → 0x4bfc80")
ACH(b_cf_ach_catastrophe, 87, "0x407d88 → 0x4bfc80")
#undef ACH
#define MBS(name, k, va, depth, what) \
    static unsigned char *name(const unsigned char *s, unsigned c) \
    { const uint32_t a[2] = { U(s), c }; return (unsigned char *)(uintptr_t)gate_call(va, cf_sp(k, depth, 2, what), 0, a, 2); }
MBS(b_cf_name_space, 88, 0x4f7123u, 0x6c, "0x407f1b → _mbschr")
MBS(b_cf_name_sep, 89, 0x4f7123u, 0x60, "0x407f2f → _mbschr")
MBS(b_cf_name_sep_last, 90, 0x4f71f6u, 0x64, "0x407f49 → _mbsrchr")
MBS(b_cf_name_sep_next, 91, 0x4f7123u, 0x64, "0x407f6d → _mbschr")
#undef MBS
static int32_t b_cf_subsys(const ge_startup *st, char *err)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != GC_GI_ENGCFG) rh_fatal("ginifile: 0x4072d6 outside 0x406960");
    g_gig[92]++;
    gc_push(GC_GE_SUB, g_gc_esp[g_gc_n - 1] - 0x3d4u - 4u);
    const int32_t r = subsys_startup(st, err);
    gc_pop();
    return r;
}
static void cf_bind(void)
{
    gboot_calls *b = &g_gboot_calls;
    b->ini_select = b_cf_select; b->ini_get_byte = b_cf_byte; b->ini_get_str = b_cf_str;
    b->ach_nightmare = b_cf_ach_nightmare; b->ach_napishtim = b_cf_ach_napishtim; b->ach_catastrophe = b_cf_ach_catastrophe;
    b->name_space = b_cf_name_space; b->name_sep = b_cf_name_sep; b->name_sep_last = b_cf_name_sep_last;
    b->name_sep_next = b_cf_name_sep_next;
    gengine_calls *e = &g_gengine_calls;
    e->ini_select = b_cf_select; e->ini_get_int = b_cf_int; e->ini_get_byte = b_cf_byte; e->ini_get_float = b_cf_float;
    e->ini_get_guid = b_cf_guid; e->ini_get_str = b_cf_str; e->subsys = b_cf_subsys;
}
static void cf_run(hframe *f, int kind, const cf_site *t, int n)
{
    gc_push(kind, f->esp);
    g_cf = t; g_cf_len = n; g_cf_n = 0; g_cf_kind = kind;
    if (kind == GC_GI_GAMECFG) f->r_eax = (uint32_t)game_config((void *)(uintptr_t)f->a[0]);
    else f->r_eax = (uint32_t)engine_config((void *)(uintptr_t)f->a[0], (char *)(uintptr_t)f->a[1]);
    if (g_cf_n != n) rh_fatal("ginifile: config %d made %d getter calls, the table has %d", kind, g_cf_n, n);
    g_cfc[kind == GC_GI_ENGCFG]++;
    g_cf = NULL;
    gc_pop();
}
static void ginifile_bind(void)
{
    cf_bind();
    gini_calls *c = &g_gini_calls;
    c->enter = b_gi_enter; c->leave = b_gi_leave; c->alloca_extra = b_gi_alloca;
    c->str_new = b_gi_str_new; c->str_exc = b_gi_str_exc; c->str_throw = b_gi_str_throw;
    c->cp_memcpy = b_gi_cp_memcpy; c->cp_delete = b_gi_cp_delete;
    c->as_xran = b_gi_as_xran; c->as_erase_tail = b_gi_as_erase_tail; c->as_erase_head = b_gi_as_erase_head;
    c->as_xlen = b_gi_as_xlen; c->as_memcpy = b_gi_as_memcpy; c->ab_xlen = b_gi_ab_xlen; c->ab_memcpy = b_gi_ab_memcpy;
    c->tidy_delete = b_gi_tidy_delete;
    c->ps_xran = b_gi_ps_xran; c->ps_xlen = b_gi_ps_xlen; c->ps_xlen2 = b_gi_ps_xlen2; c->ps_memcpy = b_gi_ps_memcpy;
    c->pb_xlen = b_gi_pb_xlen; c->pb_xlen2 = b_gi_pb_xlen2; c->pb_memcpy = b_gi_pb_memcpy;
    c->sc_delete = b_gi_sc_delete; c->cs_delete = b_gi_cs_delete;
    c->it_del_value = b_gi_it_del_value; c->it_del_key = b_gi_it_del_key; c->its_tidy_delete = b_gi_its_tidy_delete;
    c->its_aux_delete = b_gi_its_aux_delete; c->sec_del_name = b_gi_sec_del_name; c->secs_tidy_delete = b_gi_secs_tidy_delete;
    c->secs_aux_delete = b_gi_secs_aux_delete; c->ini_del_path = b_gi_ini_del_path;
    c->a56_new = b_gi_a56_new; c->a56_exc = b_gi_a56_exc; c->a56_throw = b_gi_a56_throw;
    c->a52_new = b_gi_a52_new; c->a52_exc = b_gi_a52_exc; c->a52_throw = b_gi_a52_throw;
    c->its_aux_new = b_gi_its_aux_new; c->secs_aux_new = b_gi_secs_aux_new; c->itc_aux_new = b_gi_itc_aux_new;
    c->buy_xlen = b_gi_buy_xlen; c->in56_xlen = b_gi_in56_xlen; c->in56_delete = b_gi_in56_delete;
    c->in52_xlen = b_gi_in52_xlen; c->in52_delete = b_gi_in52_delete; c->va_delete = b_gi_va_delete;
    c->init_del_name = b_gi_init_del_name; c->sel_del_name = b_gi_sel_del_name; c->sec_stricmp = b_gi_sec_stricmp;
    c->tok_memset = b_gi_tok_memset; c->ln_mbschr_br = b_gi_ln_mbschr_br; c->ln_mbschr_eq = b_gi_ln_mbschr_eq;
    c->int_strtol = b_gi_int_strtol; c->flt_atof_sso = b_gi_flt_atof_sso; c->flt_atof_heap = b_gi_flt_atof_heap;
    c->str_mbsrchr = b_gi_str_mbsrchr; c->get_del_value = b_gi_get_del_value; c->get_del_key = b_gi_get_del_key;
    c->seti_memset = b_gi_seti_memset; c->seti_itoa = b_gi_seti_itoa;
    c->ld_open = b_gi_ld_open; c->ld_dtor_open = b_gi_ld_dtor_open; c->ld_size = b_gi_ld_size; c->ld_new = b_gi_ld_new;
    c->ld_read = b_gi_ld_read; c->ld_del_bad = b_gi_ld_del_bad; c->ld_dtor_bad = b_gi_ld_dtor_bad; c->ld_close = b_gi_ld_close;
    c->ld_delete = b_gi_ld_delete; c->ld_dtor = b_gi_ld_dtor;
    c->sv_create = b_gi_sv_create; c->sv_pos = b_gi_sv_pos; c->sv_write_sec = b_gi_sv_write_sec;
    c->sv_write_key = b_gi_sv_write_key; c->sv_write_cmt = b_gi_sv_write_cmt;
    c->sv_del_hdr_b = b_gi_sv_del_hdr_b; c->sv_del_hdr_a = b_gi_sv_del_hdr_a; c->sv_del_hdr = b_gi_sv_del_hdr;
    c->sv_del_hdr_fail = b_gi_sv_del_hdr_fail; c->sv_del_key_b = b_gi_sv_del_key_b; c->sv_del_key_a = b_gi_sv_del_key_a;
    c->sv_del_key = b_gi_sv_del_key; c->sv_del_key_fail = b_gi_sv_del_key_fail; c->sv_del_cmt = b_gi_sv_del_cmt;
    c->sv_del_cmt_fail = b_gi_sv_del_cmt_fail; c->sv_dtor = b_gi_sv_dtor;
    g_gini = (gini_refs){ (const void *)(uintptr_t)0x52bdc0u, (const void *)(uintptr_t)0x52c510u, (const void *)(uintptr_t)0x54dce8u };
}
static long g_gih[H_GI_LAST - H_GI_FIRST + 1 + 3];
#define P(i) ((void *)(uintptr_t)a[i])
static void rep_gi(hframe *f)
{
    const uint32_t *a = f->a;
    cini *o = (cini *)(uintptr_t)f->ecx;
    const int h = (int)(f->h - H);
    g_gih[h == H_INI_INT ? H_GI_LAST - H_GI_FIRST + 1 : h == H_INI_FLOAT ? H_GI_LAST - H_GI_FIRST + 2 : h == H_INI_STR ? H_GI_LAST - H_GI_FIRST + 3 : h - H_GI_FIRST]++;
#define CTX(k, expr) do { gc_push(GC_GI_FIRST + (k), f->esp); g_gi_ax[g_gc_n - 1] = 0; expr; gc_pop(); } while (0)
    switch (h) {
    case H_GI_INIT: CTX(GI_INIT, f->r_eax = U(gini_init(o, (const char *)P(0)))); break;
    case H_GI_LOAD: CTX(GI_LOAD, f->r_eax = (uint32_t)gini_load(o)); break;
    case H_GI_SAVE: CTX(GI_SAVE, f->r_eax = (uint32_t)gini_save(o)); break;
    case H_GI_FREE: CTX(GI_FREE, gini_free(o)); break;
    case H_GI_SELECT: CTX(GI_SELECT, f->r_eax = U(gini_select(o, (const char *)P(0)))); break;
    case H_GI_FIND: CTX(GI_FIND, f->r_eax = U(gini_find(o, (const char *)P(0)))); break;
    case H_GI_ITEM: CTX(GI_ITEM, f->r_eax = U(gini_item(o, (const char *)P(0)))); break;
    case H_INI_INT: CTX(GI_GINT, f->r_eax = (uint32_t)gini_get_int(o, (const char *)P(0), (int32_t *)P(1))); break;
    case H_GI_BYTE: CTX(GI_GBYTE, f->r_eax = (uint32_t)gini_get_byte(o, (const char *)P(0), (uint8_t *)P(1))); break;
    case H_INI_FLOAT: CTX(GI_GFLT, f->r_eax = (uint32_t)gini_get_float(o, (const char *)P(0), (float *)P(1))); break;
    case H_INI_STR: CTX(GI_GSTR, f->r_eax = (uint32_t)gini_get_str(o, (const char *)P(0), (char *)P(1), (int32_t)a[2], (int32_t)a[3])); break;
    case H_GI_GUID: CTX(GI_GGUID, f->r_eax = (uint32_t)gini_get_guid(o, (const char *)P(0), (uint8_t *)P(1))); break;
    case H_GI_SET_STR: CTX(GI_SSTR, f->r_eax = U(gini_set_str(o, (const char *)P(0), (const char *)P(1), (int32_t)a[2]))); break;
    case H_GI_GAMECFG: cf_run(f, GC_GI_GAMECFG, GB_CFG, (int)(sizeof GB_CFG / sizeof GB_CFG[0])); break;
    case H_GI_ENGCFG: cf_run(f, GC_GI_ENGCFG, GE_CFG, (int)(sizeof GE_CFG / sizeof GE_CFG[0])); break;
    case H_GI_SET_INT: CTX(GI_SINT, f->r_eax = U(gini_set_int(o, (const char *)P(0), (int32_t)a[1], (int32_t)a[2]))); break;
    default: break;
    }
#undef CTX
}
#undef P
#undef U
static void ginifile_note(void)
{
    int on = H[H_INI_INT].mode == 2 || H[H_INI_FLOAT].mode == 2 || H[H_INI_STR].mode == 2;
    for (int i = H_GI_FIRST; i <= H_GI_LAST; i++) on |= H[i].mode == 2;
    if (!on) return;
    rh_log("hook-note ginifile: retail-entered:");
    for (int i = 0; i <= H_GI_LAST - H_GI_FIRST; i++) if (g_gih[i]) rh_log(" %s %ld;", H[H_GI_FIRST + i].name, g_gih[i]);
    static const int x[3] = { H_INI_INT, H_INI_FLOAT, H_INI_STR };
    for (int i = 0; i < 3; i++) if (g_gih[H_GI_LAST - H_GI_FIRST + 1 + i]) rh_log(" %s %ld;", H[x[i]].name, g_gih[H_GI_LAST - H_GI_FIRST + 1 + i]);
    rh_log("\nhook-note ginifile gated:");
    for (int i = 0; i < 96; i++) if (g_gig[i]) rh_log(" [%d] %ld;", i, g_gig[i]);
    rh_log("\nhook-note ginifile edges:");
    for (int i = 0; i < GI_N; i++) if (g_gie[i]) rh_log(" [%d] %ld;", i, g_gie[i]);
    rh_log("\nhook-note ginifile: _alloca %ld; configs game %ld engine %ld\n", g_gix, g_cfc[0], g_cfc[1]);
}
