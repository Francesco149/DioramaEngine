/* ginifile.c — retail's CIniFile on retail's MSVC 2008 containers. See ginifile.h. */
#include "ginifile.h"
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "ini.h"        /* ini_strncpy_mb 0x4c34c0 (moves here when this replaces ini.c) */
#include "mbcs.h"
#include "strutil.h"    /* str_sjis_lead (DAT_00569930), str_hexdigit 0x4c35b0 */
#include "win32.h"

#define C g_gini_calls
#define MS_MAX 0xfffffffeu                /* basic_string::max_size() */
#define IT_MAX 0x4924924u                 /* vector<gi_item>::max_size() (76695844) */
#define SEC_MAX 0x4ec4ec4u                /* vector<gi_section>::max_size() (82595524) */
/* sizes below as sizeof: retail's 56 / 52 / 4 on the 32-bit build (ginifile.h asserts); the host suite runs 64-bit */

#ifdef DE_GAME_YSF
#define GI_LOCAL                          /* Felghana's registry calls the containers' members by name */
#else
#define GI_LOCAL static
#endif

static const char s_empty[] = "";         /* .rdata 0x52c549 */

/* ---------- the port's own build: the real CRT / Win32 (rhost binds every field to retail's) ---------- */

/* PORT-DEBT(gini-calls, stub, 0x4093b0): string::erase (self-assignment only) and the C++ throws are not ported — the
 * port's own build: a plain erase, abort() for a throw (rhost gates both into retail) */
static void *op_new(uint32_t n) { return malloc(n ? n : 1); }
static void op_delete(void *p) { free(p); }
static void no_exc(void *o, const char *m) { (void)o; (void)m; }
static void no_exc2(void *o, const char **m) { (void)o; (void)m; }
static void do_throw(void *o, const void *ti) { (void)o; (void)ti; abort(); }
static void do_abort(void) { abort(); }
static int mem_cpy(void *d, size_t dn, const void *s, size_t n) { (void)dn; memmove(d, s, n); return 0; }
static void erase(ms_string *s, uint32_t off, uint32_t n)
{
    if (s->size - off < n) n = s->size - off;
    char *p = s->res < 16 ? s->bx.buf : s->bx.ptr;
    memmove(p + off, p + off + n, s->size - off - n);
    s->size -= n;
    p[s->size] = 0;
}
static int str_icmp(const char *a, const char *b) { return crt_stricmp(a, b); }
static unsigned char *mbs_chr(const unsigned char *s, unsigned c) { return mbcs_chr(s, c); }
static unsigned char *mbs_rchr(const unsigned char *s, unsigned c) { return mbcs_rchr(s, c); }
static void *mem_set(void *d, int c, size_t n) { return memset(d, c, n); }
static long str_tol(const char *s, char **e, int b) { return strtol(s, e, b); }
static double str_tof(const char *s) { return atof(s); }
static char *int_toa(int32_t v, char *buf, int32_t radix)   /* _itoa: radix 10 signed, otherwise unsigned */
{
    char t[33];
    int n = 0;
    uint32_t u = (radix == 10 && v < 0) ? 0u - (uint32_t)v : (uint32_t)v;
    char *o = buf;
    if (radix == 10 && v < 0) *o++ = '-';
    do { uint32_t d = u % (uint32_t)radix; t[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); u /= (uint32_t)radix; } while (u);
    while (n) *o++ = t[--n];
    *o = 0;
    return buf;
}
/* the File class (gfile.c) through gi_file's view; the host suite (no gfile.c) installs its own (stdio) */
#ifdef _WIN32
#include "gfile.h"
GFILE_VIEW(gi_file, gif)
#define f_open gif_open
#define f_create gif_create
#define f_size gif_size
#define f_read gif_read
#define f_write gif_write
#define f_pos gif_tell
#define f_close gif_close
#define f_dtor gif_dtor
#else                                      /* the host suite installs its own (stdio) */
static int32_t f_open(gi_file *f, const char *p, uint32_t a) { (void)f; (void)p; (void)a; return GINI_E_OPEN; }
static int32_t f_create(gi_file *f, const char *p, uint32_t a) { (void)f; (void)p; (void)a; return GINI_E_OPEN; }
static uint32_t f_size(gi_file *f) { (void)f; return 0; }
static int32_t f_read(gi_file *f, void *b, uint32_t n, uint32_t *g) { (void)f; (void)b; (void)n; (void)g; return GINI_E_READ; }
static int32_t f_write(gi_file *f, const void *b, uint32_t n, uint32_t *d) { (void)f; (void)b; (void)n; (void)d; return GINI_E_READ; }
static uint32_t f_pos(gi_file *f) { (void)f; return 0; }
static void f_close(gi_file *f) { f->handle = -1; }
#define f_dtor f_close
#endif
static void *arr_new(uint32_t n) { return malloc(n ? n : 1); }

static const uint32_t s_file_vt[1];       /* the port's own build: a stand-in (nothing calls through it) */
gini_refs g_gini = { s_file_vt, NULL, NULL };

static void no_enter(int k, uint32_t d) { (void)k; (void)d; }
static void no_leave(void) {}
static uint32_t no_alloca(uint32_t d, uint32_t n) { (void)d; (void)n; return 0; }

gini_calls g_gini_calls = {
    .enter = no_enter, .leave = no_leave, .alloca_extra = no_alloca,
    .str_new = op_new, .str_exc = no_exc, .str_throw = do_throw,
    .cp_memcpy = mem_cpy, .cp_delete = op_delete,
    .as_xran = do_abort, .as_erase_tail = erase, .as_erase_head = erase, .as_xlen = do_abort, .as_memcpy = mem_cpy,
    .ab_xlen = do_abort, .ab_memcpy = mem_cpy, .tidy_delete = op_delete,
    .ps_xran = do_abort, .ps_xlen = do_abort, .ps_xlen2 = do_abort, .ps_memcpy = mem_cpy,
    .pb_xlen = do_abort, .pb_xlen2 = do_abort, .pb_memcpy = mem_cpy,
    .sc_delete = op_delete, .cs_delete = op_delete,
    .it_del_value = op_delete, .it_del_key = op_delete, .its_tidy_delete = op_delete, .its_aux_delete = op_delete,
    .sec_del_name = op_delete, .secs_tidy_delete = op_delete, .secs_aux_delete = op_delete, .ini_del_path = op_delete,
    .a56_new = op_new, .a56_exc = no_exc2, .a56_throw = do_throw, .a52_new = op_new, .a52_exc = no_exc2, .a52_throw = do_throw,
    .its_aux_new = op_new, .secs_aux_new = op_new, .itc_aux_new = op_new,
    .buy_xlen = do_abort, .in56_xlen = do_abort, .in56_delete = op_delete, .in52_xlen = do_abort, .in52_delete = op_delete,
    .va_delete = op_delete,
    .init_del_name = op_delete, .sel_del_name = op_delete, .sec_stricmp = str_icmp, .tok_memset = mem_set,
    .ln_mbschr_br = mbs_chr, .ln_mbschr_eq = mbs_chr, .int_strtol = str_tol, .flt_atof_sso = str_tof, .flt_atof_heap = str_tof,
    .str_mbsrchr = mbs_rchr, .get_del_value = op_delete, .get_del_key = op_delete, .seti_memset = mem_set, .seti_itoa = int_toa,
    .ld_open = f_open, .ld_dtor_open = f_dtor, .ld_size = f_size, .ld_new = arr_new, .ld_read = f_read,
    .ld_del_bad = op_delete, .ld_dtor_bad = f_dtor, .ld_close = f_close, .ld_delete = op_delete, .ld_dtor = f_dtor,
    .sv_create = f_create, .sv_pos = f_pos, .sv_write_sec = f_write, .sv_write_key = f_write, .sv_write_cmt = f_write,
    .sv_del_hdr_b = op_delete, .sv_del_hdr_a = op_delete, .sv_del_hdr = op_delete, .sv_del_hdr_fail = op_delete,
    .sv_del_key_b = op_delete, .sv_del_key_a = op_delete, .sv_del_key = op_delete, .sv_del_key_fail = op_delete,
    .sv_del_cmt = op_delete, .sv_del_cmt_fail = op_delete, .sv_dtor = f_dtor,
};

/* the port → port edges: the callee's frame at `d` below the caller's entry (rhost: its context) */
#define GI_E(k, d, x) ({ C.enter((k), (d)); __typeof__(x) r_ = (x); C.leave(); r_; })
#define GI_EV(k, d, x) do { C.enter((k), (d)); x; C.leave(); } while (0)

/* ---------- std::string ---------- */

static inline char *ms_ptr(ms_string *s) { return s->res < 16 ? s->bx.buf : s->bx.ptr; }
static inline void ms_empty(ms_string *s) { s->res = 15; s->size = 0; s->bx.buf[0] = 0; }   /* inlined _Tidy(false) */
static inline int ms_inside(ms_string *s, const char *p)   /* _Inside (pointer compares as the asm's unsigned) */
{
    const uintptr_t d = (uintptr_t)ms_ptr(s);
    return p && (uintptr_t)p >= d && d + s->size > (uintptr_t)p;
}

/* FUN_00408e90 / YSF_00409d70: allocator<char>::allocate — operator new(n) (n · 1 cannot overflow: the bad_alloc branch is dead) */
void *ms_alloc(uint32_t n)
{
    if (n && 0xffffffffu / n < 1) {
        uint32_t exc[3];
        C.str_exc(exc, NULL);                                                    /* 0x408ebe */
        C.str_throw(exc, g_gini.ti_bad_alloc);                                   /* 0x408ecd */
    }
    return C.str_new(n);                                                         /* 0x408e9e */
}

/* FUN_00409440 / YSF_00409dc0 (_Copy): the new capacity newsize | 15 (over max_size: newsize), raised to res + res/2 when res/2 is over
 * that / 3 and fits; a block of capacity + 1, the old oldlen bytes copied in, the old heap block freed */
void ms_copy(ms_string *s, uint32_t newsize, uint32_t oldlen)
{
    uint32_t nres = newsize | 15;
    if (nres > MS_MAX) nres = newsize;
    else {
        const uint32_t res = s->res, half = res >> 1;
        if (nres / 3 < half && res <= MS_MAX - half) nres = half + res;
    }
    char *p = GI_E(GI_ALLOC, 0x30, ms_alloc(nres + 1));                         /* 0x4094b0 */
    if (oldlen) C.cp_memcpy(p, nres + 1, ms_ptr(s), oldlen);                     /* 0x40950f */
    if (s->res >= 16) C.cp_delete(s->bx.ptr);                                    /* 0x409524 */
    s->bx.buf[0] = 0;
    s->bx.ptr = p;
    s->res = nres;
    s->size = oldlen;
    (nres >= 16 ? p : s->bx.buf)[oldlen] = 0;
}

/* FUN_004098d0 / YSF_00409f10: assign(r, off, n) — self: the two erases; n over max_size: _Xlen; capacity short: _Copy */
ms_string *ms_assign_sub(ms_string *s, const ms_string *r, uint32_t off, uint32_t n)
{
    if (r->size < off) C.as_xran();                                              /* 0x4098e3 */
    if (r->size - off < n) n = r->size - off;
    if (s == r) {
        C.as_erase_tail(s, off + n, MS_NPOS);                                    /* 0x409902 */
        C.as_erase_head(s, 0, off);                                              /* 0x40990c */
        return s;
    }
    if (n > MS_MAX) C.as_xlen();                                                 /* 0x40991f */
    if (s->res < n) GI_EV(GI_COPY, 0x18, ms_copy(s, n, s->size));                /* 0x409932 */
    else if (!n) { s->size = 0; ms_ptr(s)[0] = 0; return s; }
    if (n) {
        const char *src = r->res < 16 ? r->bx.buf : r->bx.ptr;
        C.as_memcpy(ms_ptr(s), s->res, src + off, n);                            /* 0x40998a */
        s->size = n;
        ms_ptr(s)[n] = 0;
    }
    return s;
}

/* FUN_004099b0 / YSF_00409a20: assign(p, n) — p inside the string: assign(*this, p − data, n) */
ms_string *ms_assign(ms_string *s, const char *p, uint32_t n)
{
    if (ms_inside(s, p)) return GI_E(GI_ASUB, 0x18, ms_assign_sub(s, s, (uint32_t)(p - ms_ptr(s)), n));   /* 0x4099f8 */
    if (n > MS_MAX) C.ab_xlen();                                                 /* 0x409a0c */
    if (s->res < n) GI_EV(GI_COPY, 0x14, ms_copy(s, n, s->size));                /* 0x409a1f */
    else if (!n) { s->size = 0; ms_ptr(s)[0] = 0; return s; }
    if (n) {
        C.ab_memcpy(ms_ptr(s), s->res, p, n);                                    /* 0x409a66 */
        s->size = n;
        ms_ptr(s)[n] = 0;
    }
    return s;
}

/* FUN_00409620 / YSF_0040a270: _Tidy(true) */
void ms_tidy(ms_string *s)
{
    if (s->res >= 16) C.tidy_delete(s->bx.ptr);                                  /* 0x40962d */
    ms_empty(s);
}

/* FUN_004c88b0 / YSF_0050c460: append(r, off, n) */
ms_string *ms_append_sub(ms_string *s, const ms_string *r, uint32_t off, uint32_t n)
{
    if (r->size < off) C.ps_xran();                                              /* 0x4c88c3 */
    if (r->size - off < n) n = r->size - off;
    if (0xffffffffu - s->size <= n || s->size + n < s->size) C.ps_xlen();        /* 0x4c88ea */
    if (!n) return s;
    const uint32_t ns = s->size + n;
    if (ns > MS_MAX) C.ps_xlen2();                                               /* 0x4c8901 */
    if (s->res < ns) GI_EV(GI_COPY, 0x18, ms_copy(s, ns, s->size));              /* 0x4c8914 */
    else if (!ns) { s->size = 0; ms_ptr(s)[0] = 0; return s; }
    if (ns) {
        const char *src = r->res < 16 ? r->bx.buf : r->bx.ptr;                   /* after the growth (r may be s) */
        C.ps_memcpy(ms_ptr(s) + s->size, s->res - s->size, src + off, n);        /* 0x4c897a */
        s->size = ns;
        ms_ptr(s)[ns] = 0;
    }
    return s;
}

/* FUN_004c89b0 / YSF_0050c550: append(p, n) — p inside the string: append(*this, p − data, n) */
ms_string *ms_append(ms_string *s, const char *p, uint32_t n)
{
    if (ms_inside(s, p)) return GI_E(GI_APSUB, 0x18, ms_append_sub(s, s, (uint32_t)(p - ms_ptr(s)), n));   /* 0x4c89f8 */
    if (0xffffffffu - s->size <= n || s->size + n < s->size) C.pb_xlen();        /* 0x4c8a1b */
    if (!n) return s;
    const uint32_t ns = s->size + n;
    if (ns > MS_MAX) C.pb_xlen2();                                               /* 0x4c8a32 */
    if (s->res < ns) GI_EV(GI_COPY, 0x18, ms_copy(s, ns, s->size));              /* 0x4c8a45 */
    else if (!ns) { s->size = 0; ms_ptr(s)[0] = 0; return s; }
    if (ns) {
        C.pb_memcpy(ms_ptr(s) + s->size, s->res - s->size, p, n);                /* 0x4c8a98 */
        s->size = ns;
        ms_ptr(s)[ns] = 0;
    }
    return s;
}

/* FUN_004c92d0 / YSF_0050d0b0: operator+(a, b) — a local copy of a, b appended, the result copied into out, the local freed */
ms_string *ms_cat_cstr(ms_string *out, const ms_string *a, const char *b)
{
    ms_string t;
    ms_empty(&t);
    GI_EV(GI_ASUB, 0x44, ms_assign_sub(&t, a, 0, MS_NPOS));                      /* 0x4c9317 */
    ms_string *r = GI_E(GI_AP, 0x40, ms_append(&t, b, (uint32_t)strlen(b)));     /* 0x4c933f */
    ms_empty(out);
    GI_EV(GI_ASUB, 0x44, ms_assign_sub(out, r, 0, MS_NPOS));                     /* 0x4c935b */
    if (t.res >= 16) C.sc_delete(t.bx.ptr);                                      /* 0x4c936c */
    return out;
}

/* FUN_004c95d0 / YSF_0050cfd0: operator+(a, b) */
ms_string *ms_cstr_cat(ms_string *out, const char *a, const ms_string *b)
{
    ms_string t;
    ms_empty(&t);
    GI_EV(GI_ASSIGN, 0x40, ms_assign(&t, a, (uint32_t)strlen(a)));              /* 0x4c9623 */
    ms_string *r = GI_E(GI_APSUB, 0x44, ms_append_sub(&t, b, 0, MS_NPOS));       /* 0x4c9638 */
    ms_empty(out);
    GI_EV(GI_ASUB, 0x44, ms_assign_sub(out, r, 0, MS_NPOS));                     /* 0x4c9654 */
    if (t.res >= 16) C.cs_delete(t.bx.ptr);                                      /* 0x4c9665 */
    return out;
}

/* ---------- gi_item (56) and vector<gi_item> ---------- */

/* FUN_004c9250 / YSF_0042d380: the copy constructor */
GI_LOCAL gi_item *item_copy(gi_item *d, const gi_item *s)
{
    ms_empty(&d->key);
    GI_EV(GI_ASUB, 0x2c, ms_assign_sub(&d->key, &s->key, 0, MS_NPOS));          /* 0x4c9291 */
    ms_empty(&d->value);
    GI_EV(GI_ASUB, 0x2c, ms_assign_sub(&d->value, &s->value, 0, MS_NPOS));      /* 0x4c92b1 */
    return d;
}

/* FUN_004c9420 / YSF_0050a810: (key, value) — both emptied, then assigned */
GI_LOCAL gi_item *item_make(gi_item *d, const char *key, const char *value)
{
    ms_empty(&d->key);
    ms_empty(&d->value);
    GI_EV(GI_ASSIGN, 0x2c, ms_assign(&d->key, key, (uint32_t)strlen(key)));     /* 0x4c948d */
    GI_EV(GI_ASSIGN, 0x2c, ms_assign(&d->value, value, (uint32_t)strlen(value)));   /* 0x4c94ad */
    return d;
}

/* FUN_00409710 / YSF_0040a2a0: the destructor — value, then key */
GI_LOCAL void item_free(gi_item *it)
{
    if (it->value.res >= 16) C.it_del_value(it->value.bx.ptr);                   /* 0x409749 */
    ms_empty(&it->value);
    if (it->key.res >= 16) C.it_del_key(it->key.bx.ptr);                         /* 0x409770 */
    ms_empty(&it->key);
}

/* FUN_00409e50 / YSF_0040a330 (cdecl) / FUN_00409f70 (stdcall): _Destroy over [f, l) */
GI_LOCAL void items_destroy(gi_item *f, gi_item *l) { for (; f != l; f++) GI_EV(GI_ITFREE, 0x8, item_free(f)); }       /* 0x409e62 */
static void items_destroy_std(gi_item *f, gi_item *l) { for (; f != l; f++) GI_EV(GI_ITFREE, 0x8, item_free(f)); }   /* 0x409f82 */

/* FUN_004c96e0 / FUN_004c97e0 / YSF_0050d660: _Uninitialized_copy (copy-constructed; a NULL destination skipped); the end */
static gi_item *items_ucopy_ci(const gi_item *f, const gi_item *l, gi_item *d)
{
    for (; f != l; f++, d++) if (d) GI_EV(GI_ITCOPY, 0x30, item_copy(d, f));   /* 0x4c9736 */
    return d;
}
GI_LOCAL gi_item *items_ucopy(const gi_item *f, const gi_item *l, gi_item *d)
{
    for (; f != l; f++, d++) if (d) GI_EV(GI_ITCOPY, 0x30, item_copy(d, f));   /* 0x4c9836 */
    return d;
}
/* FUN_004ca630 (_Ucopy) / FUN_004ca340 / YSF_0042d400 (_Umove): → 0x4c97e0 */
static gi_item *items_ucopy_v(const gi_item *f, const gi_item *l, gi_item *d) { return GI_E(GI_ITUC, 0x1c, items_ucopy(f, l, d)); }   /* 0x4ca651 */
GI_LOCAL gi_item *items_umove(const gi_item *f, const gi_item *l, gi_item *d) { return GI_E(GI_ITUC, 0x1c, items_ucopy(f, l, d)); }     /* 0x4ca361 */

/* FUN_004c9f70 / YSF_0050d210: _Uninitialized_fill_n */
GI_LOCAL void items_ufill_n(gi_item *d, uint32_t n, const gi_item *val)
{
    for (; n; n--, d++) if (d) GI_EV(GI_ITCOPY, 0x30, item_copy(d, val));      /* 0x4c9fc8 */
}
/* FUN_004ca370 / YSF_0050c330 (_Ufill): the end */
GI_LOCAL gi_item *items_ufill(gi_item *d, uint32_t n, const gi_item *val)
{
    GI_EV(GI_ITUFN, 0x24, items_ufill_n(d, n, val));                             /* 0x4ca395 */
    return d + n;
}

/* FUN_004c9890 / YSF_0050d890: copy, assigning; the end */
GI_LOCAL gi_item *items_copy_a(const gi_item *f, const gi_item *l, gi_item *d)
{
    for (; f != l; f++, d++) {
        GI_EV(GI_ASUB, 0x18, ms_assign_sub(&d->key, &f->key, 0, MS_NPOS));      /* 0x4c98aa */
        GI_EV(GI_ASUB, 0x18, ms_assign_sub(&d->value, &f->value, 0, MS_NPOS));  /* 0x4c98ba */
    }
    return d;
}
/* FUN_004ca120 / YSF_0050d780: → 0x4c9890; FUN_004ca310 / YSF_0050d710: → 0x4ca120 */
GI_LOCAL gi_item *items_copy(const gi_item *f, const gi_item *l, gi_item *d)
{
    GI_EV(GI_ITCPA, 0x2c, items_copy_a(f, l, d));                                /* 0x4ca14e */
    return d + (l - f);
}
GI_LOCAL gi_item *items_copy_t(const gi_item *f, const gi_item *l, gi_item *d) { return GI_E(GI_ITCP, 0x1c, items_copy(f, l, d)); }   /* 0x4ca332 */
/* FUN_004c9790: copy_backward, assigning; the new start */
GI_LOCAL gi_item *items_copy_back_a(const gi_item *f, const gi_item *l, gi_item *d)
{
    while (l != f) {
        --l; --d;
        GI_EV(GI_ASUB, 0x18, ms_assign_sub(&d->key, &l->key, 0, MS_NPOS));      /* 0x4c97b0 */
        GI_EV(GI_ASUB, 0x18, ms_assign_sub(&d->value, &l->value, 0, MS_NPOS));  /* 0x4c97c0 */
    }
    return d;
}
/* FUN_004ca080: → 0x4c9790; FUN_004ca4a0 / YSF_0042d430: → 0x4ca080 */
static gi_item *items_copy_back(const gi_item *f, const gi_item *l, gi_item *d)
{
    GI_EV(GI_ITCBA, 0x2c, items_copy_back_a(f, l, d));                           /* 0x4ca0ae */
    return d - (l - f);
}
GI_LOCAL gi_item *items_copy_back_t(const gi_item *f, const gi_item *l, gi_item *d) { return GI_E(GI_ITCB, 0x1c, items_copy_back(f, l, d)); }   /* 0x4ca4c2 */
/* FUN_004ca010 / YSF_0050d350: fill [f, l) with val, assigning */
GI_LOCAL void items_fill(gi_item *f, gi_item *l, const gi_item *val)
{
    for (; f != l; f++) {
        GI_EV(GI_ASUB, 0x1c, ms_assign_sub(&f->key, &val->key, 0, MS_NPOS));    /* 0x4ca02e */
        GI_EV(GI_ASUB, 0x1c, ms_assign_sub(&f->value, &val->value, 0, MS_NPOS));   /* 0x4ca03b */
    }
}

/* FUN_004c7f00 / YSF_0050c9a0 (_Allocate<gi_item>): operator new(56 · n); n over 0xFFFFFFFF / 56: bad_alloc */
GI_LOCAL gi_item *items_alloc(uint32_t n)
{
    if (n && 0xffffffffu / n < sizeof(gi_item)) {          /* 56 */
        uint32_t exc[3];
        const char *msg = NULL;
        C.a56_exc(exc, &msg);                                                    /* 0x4c7f46 */
        exc[0] = (uint32_t)(uintptr_t)g_gini.bad_alloc_vt;
        C.a56_throw(exc, g_gini.ti_bad_alloc);                                   /* 0x4c7f5d */
    }
    return C.a56_new((uint32_t)sizeof(gi_item) * n);                            /* 0x4c7f1d (56 · n) */
}

/* FUN_004c9ec0 / YSF_0050c300 (_Buy): emptied; n 0: false; over max_size: _Xlen; else the block */
GI_LOCAL int items_buy(gi_items *v, uint32_t n)
{
    v->first = v->last = v->end = NULL;
    if (!n) return 0;
    if (n > IT_MAX) C.buy_xlen();                                                /* 0x4c9ee6 */
    gi_item *p = GI_E(GI_ITALLOC, 0x10, items_alloc(n));                         /* 0x4c9eed */
    v->first = v->last = p;
    v->end = p + n;
    return 1;
}

/* FUN_004ca180 / YSF_0042cbe0: the constructor — the proxy (operator new(4) → this; NULL when that fails), empty */
GI_LOCAL gi_items *items_init(gi_items *v)
{
    ms_aux *a = C.its_aux_new(sizeof(ms_aux));                                   /* 0x4ca1a6 */
    if (a) a->cont = v;
    else a = NULL;
    v->aux = a;
    v->first = v->last = v->end = NULL;
    return v;
}

/* FUN_004ca3b0 / YSF_0050ce30: the copy constructor — the proxy, then _Buy(r's size) and the copies */
GI_LOCAL gi_items *items_init_copy(gi_items *v, const gi_items *r)
{
    ms_aux *a = C.itc_aux_new(sizeof(ms_aux));                                   /* 0x4ca3e2 */
    if (a) a->cont = v;
    else a = NULL;
    v->aux = a;
    if (GI_E(GI_ITBUY, 0x30, items_buy(v, (uint32_t)(r->last - r->first))))     /* 0x4ca41c */
        v->last = GI_E(GI_ITUC_CI, 0x44, items_ucopy_ci(r->first, r->last, v->first));   /* 0x4ca45f */
    return v;
}

/* FUN_00409ff0 / YSF_0040a350: _Tidy */
GI_LOCAL void items_tidy(gi_items *v)
{
    if (v->first) {
        for (gi_item *p = v->first; p != v->last; p++) GI_EV(GI_ITFREE, 0xc, item_free(p));   /* 0x40a005 */
        C.its_tidy_delete(v->first);                                             /* 0x40a015 */
    }
    v->first = v->last = v->end = NULL;
}

/* FUN_0040a040 / YSF_0040a3a0: the destructor — _Tidy, the proxy deleted */
GI_LOCAL void items_free(gi_items *v)
{
    GI_EV(GI_ITTIDY, 0x18, items_tidy(v));                                       /* 0x40a070 */
    C.its_aux_delete(v->aux);                                                    /* 0x40a080 */
}

/* FUN_004ca500: erase(where, last) — the tail copied down (assigning), the leftovers destroyed */
GI_LOCAL gi_item *items_erase(gi_items *v, gi_item *where, gi_item *last)
{
    if (where != last) {
        gi_item *e = GI_E(GI_ITCP, 0x24, items_copy(last, v->last, where));     /* 0x4ca57a */
        GI_EV(GI_ITDES, 0x34, items_destroy(e, v->last));                        /* 0x4ca58f */
        v->last = e;
    }
    return where;
}
/* FUN_004ca660 / YSF_0050d560: clear */
GI_LOCAL void items_clear(gi_items *v) { GI_EV(GI_ITERASE, 0x2c, items_erase(v, v->first, v->last)); }   /* 0x4ca692 */

/* FUN_004cab70 / YSF_0050d3d0: operator= */
gi_items *gi_items_assign(gi_items *v, const gi_items *r)
{
    if (v == r) return v;
    const uint32_t n = (uint32_t)(r->last - r->first);
    if (!n) { GI_EV(GI_ITCLEAR, 0xc, items_clear(v)); return v; }               /* 0x4caba0 */
    gi_item *f = v->first;
    const uint32_t size = (uint32_t)(v->last - f);
    if (n <= size) {
        gi_item *e = GI_E(GI_ITCP, 0x28, items_copy(r->first, r->last, f));     /* 0x4cabea */
        GI_EV(GI_ITDES, 0x38, items_destroy(e, v->last));                        /* 0x4cabfd */
        v->last = v->first + n;
        return v;
    }
    const uint32_t cap = f ? (uint32_t)(v->end - f) : 0;
    if (n <= cap) {
        const gi_item *mid = r->first + size;
        GI_EV(GI_ITCP_T, 0x1c, items_copy_t(r->first, mid, f));                  /* 0x4cac75 */
        v->last = GI_E(GI_ITUMOVE, 0x1c, items_umove(mid, r->last, v->last));   /* 0x4cac88 */
        return v;
    }
    if (f) {
        GI_EV(GI_ITDES_S, 0x18, items_destroy_std(f, v->last));                  /* 0x4caca4 */
        C.va_delete(v->first);                                                   /* 0x4cacad */
    }
    if (GI_E(GI_ITBUY, 0x14, items_buy(v, n)))                                   /* 0x4cacd1 */
        v->last = GI_E(GI_ITUMOVE, 0x1c, items_umove(r->first, r->last, v->first));   /* 0x4cace8 */
    return v;
}

/* FUN_004ca790 / YSF_0050c660: _Insert_n(where, n, val) — room: the tail moved up and val (copied first) filled in; none: a new block of
 * capacity cap + cap/2 (0 when that overflows max_size), at least size + n: val's copies at where's offset, then the
 * head, then the tail copy-constructed; the old destroyed and deleted */
GI_LOCAL void items_insert_n(gi_items *v, gi_item *where, uint32_t n, const gi_item *val)
{
    const uint32_t cap = v->first ? (uint32_t)(v->end - v->first) : 0;
    if (!n) return;
    const uint32_t size = (uint32_t)(v->last - v->first);
    if (IT_MAX - size < n) C.in56_xlen();                                        /* 0x4ca82c */
    if (cap >= size + n) {
        gi_item t;
        gi_item *old = v->last;
        if ((uint32_t)(old - where) >= n) {
            GI_EV(GI_ITCOPY, 0xb4, item_copy(&t, val));                          /* 0x4caae3 */
            v->last = GI_E(GI_ITUCV, 0xbc, items_ucopy_v(old - n, old, old));    /* 0x4cab0d */
            GI_EV(GI_ITCB_T, 0xbc, items_copy_back_t(where, old - n, old));      /* 0x4cab21 */
            GI_EV(GI_ITFILL, 0xc8, items_fill(where, where + n, &t));            /* 0x4cab34 */
        } else {
            GI_EV(GI_ITCOPY, 0xb4, item_copy(&t, val));                          /* 0x4caa19 */
            GI_EV(GI_ITUCV, 0xbc, items_ucopy_v(where, old, where + n));         /* 0x4caa45 */
            GI_EV(GI_ITUF, 0xbc, items_ufill(old, n - (uint32_t)(old - where), &t));   /* 0x4caa77 */
            v->last += n;
            GI_EV(GI_ITFILL, 0xbc, items_fill(where, v->last - n, &t));          /* 0x4caa97 */
        }
        GI_EV(GI_ITFREE, 0xb0, item_free(&t));                                   /* 0x4cab3f */
        return;
    }
    uint32_t ncap = IT_MAX - (cap >> 1) >= cap ? cap + (cap >> 1) : 0;
    if (ncap < size + n) ncap = size + n;
    gi_item *nb = GI_E(GI_ITALLOC, 0xb8, items_alloc(ncap));                     /* 0x4ca86a */
    const uint32_t off = (uint32_t)(where - v->first);
    GI_EV(GI_ITUF, 0xbc, items_ufill(nb + off, n, val));                         /* 0x4ca8b2 */
    GI_EV(GI_ITUC, 0xc8, items_ucopy(v->first, where, nb));                      /* 0x4ca8dd */
    GI_EV(GI_ITUC, 0xc8, items_ucopy(where, v->last, nb + n + off));             /* 0x4ca919 */
    const uint32_t cnt = (uint32_t)(v->last - v->first) + n;
    if (v->first) {
        GI_EV(GI_ITDES, 0xc0, items_destroy(v->first, v->last));                 /* 0x4ca94f */
        C.in56_delete(v->first);                                                 /* 0x4ca958 */
    }
    v->end = nb + ncap;
    v->last = nb + cnt;
    v->first = nb;
}

/* FUN_004c7e90: the checked iterator's += (the _SECURE_SCL range check not ported) */
static gi_item *items_iter_add(gi_item *p, int32_t n) { return p + n; }

/* FUN_004cad20: insert(where, val) → the inserted element */
GI_LOCAL gi_item *items_insert(gi_items *v, gi_item *where, const gi_item *val)
{
    const int32_t off = v->last != v->first ? (int32_t)(where - v->first) : 0;
    GI_EV(GI_ITINSN, 0x24, items_insert_n(v, where, 1, val));                    /* 0x4cad93 */
    return items_iter_add(v->first, off);                                        /* 0x4cadb4 */
}

/* FUN_004caeb0 / YSF_0050c0f0: push_back — room: copy-constructed at last; none: insert(last, val) */
void gi_items_push_back(gi_items *v, const gi_item *val)
{
    const uint32_t cap = v->first ? (uint32_t)(v->end - v->first) : 0;
    gi_item *l = v->last;
    if ((uint32_t)(l - v->first) >= cap) { GI_EV(GI_ITINS, 0x28, items_insert(v, l, val)); return; }   /* 0x4caf46 */
    GI_EV(GI_ITUFN, 0x30, items_ufill_n(l, 1, val));                             /* 0x4caf15 */
    v->last = l + 1;
}

/* ---------- gi_section (52) and vector<gi_section> ---------- */

/* FUN_004ca5b0 / YSF_0050cdb0: the copy constructor — the name, then the items' copy constructor */
GI_LOCAL gi_section *sec_copy(gi_section *d, const gi_section *s)
{
    ms_empty(&d->name);
    GI_EV(GI_ASUB, 0x28, ms_assign_sub(&d->name, &s->name, 0, MS_NPOS));        /* 0x4ca5f4 */
    GI_EV(GI_ITINITC, 0x20, items_init_copy(&d->items, &s->items));             /* 0x4ca608 */
    return d;
}

/* FUN_004ca700 / YSF_0050a8c0: (name) — the name emptied, the items constructed (their proxy allocated first), the name assigned */
GI_LOCAL gi_section *sec_make(gi_section *d, const char *name)
{
    ms_empty(&d->name);
    GI_EV(GI_ITINIT, 0x1c, items_init(&d->items));                               /* 0x4ca746 */
    GI_EV(GI_ASSIGN, 0x24, ms_assign(&d->name, name, (uint32_t)strlen(name)));   /* 0x4ca76d */
    return d;
}

/* FUN_0040a0a0 / YSF_0040a400: the destructor — the items, then the name */
GI_LOCAL void sec_free(gi_section *s)
{
    GI_EV(GI_ITSFREE, 0x18, items_free(&s->items));                              /* 0x40a0d3 */
    if (s->name.res >= 16) C.sec_del_name(s->name.bx.ptr);                       /* 0x40a0ea */
    ms_empty(&s->name);
}

/* FUN_0040a160 / YSF_0040a480: _Destroy (its stdcall twin 0x40a1c0 runs only on 0x4cbab0's unwind: not ported) */
GI_LOCAL void secs_destroy(gi_section *f, gi_section *l) { for (; f != l; f++) GI_EV(GI_SFREE, 0x8, sec_free(f)); }   /* 0x40a172 */

/* FUN_004cb060 / YSF_0050d7e0: _Uninitialized_copy; FUN_004cba40 / YSF_0050d180 (_Ucopy): → it */
GI_LOCAL gi_section *secs_ucopy(const gi_section *f, const gi_section *l, gi_section *d)
{
    for (; f != l; f++, d++) if (d) GI_EV(GI_SCOPY, 0x30, sec_copy(d, f));     /* 0x4cb0b6 */
    return d;
}
GI_LOCAL gi_section *secs_ucopy_v(const gi_section *f, const gi_section *l, gi_section *d) { return GI_E(GI_SUC, 0x1c, secs_ucopy(f, l, d)); }   /* 0x4cba61 */

/* FUN_004cb700 / YSF_0050d2b0: _Uninitialized_fill_n; FUN_004cb940 / YSF_0050c430 (_Ufill): the end */
GI_LOCAL void secs_ufill_n(gi_section *d, uint32_t n, const gi_section *val)
{
    for (; n; n--, d++) if (d) GI_EV(GI_SCOPY, 0x30, sec_copy(d, val));        /* 0x4cb758 */
}
GI_LOCAL gi_section *secs_ufill(gi_section *d, uint32_t n, const gi_section *val)
{
    GI_EV(GI_SUFN, 0x24, secs_ufill_n(d, n, val));                               /* 0x4cb965 */
    return d + n;
}

/* FUN_004cae10: copy, assigning (the name; the items' operator=); FUN_004cb690: → it */
static gi_section *secs_copy_a(const gi_section *f, const gi_section *l, gi_section *d)
{
    for (; f != l; f++, d++) {
        GI_EV(GI_ASUB, 0x18, ms_assign_sub(&d->name, &f->name, 0, MS_NPOS));    /* 0x4cae2a */
        GI_EV(GI_ITASG, 0x10, gi_items_assign(&d->items, &f->items));           /* 0x4cae36 */
    }
    return d;
}
static gi_section *secs_copy(const gi_section *f, const gi_section *l, gi_section *d)
{
    GI_EV(GI_SCPA, 0x2c, secs_copy_a(f, l, d));                                  /* 0x4cb6be */
    return d + (l - f);
}
/* FUN_004cae60 / YSF_0050d740: copy_backward, assigning; FUN_004cb000: → it; FUN_004cb8e0 / YSF_0050d1b0: → 0x4cb000 */
GI_LOCAL gi_section *secs_copy_back_a(const gi_section *f, const gi_section *l, gi_section *d)
{
    while (l != f) {
        --l; --d;
        GI_EV(GI_ASUB, 0x18, ms_assign_sub(&d->name, &l->name, 0, MS_NPOS));    /* 0x4cae80 */
        GI_EV(GI_ITASG, 0x10, gi_items_assign(&d->items, &l->items));           /* 0x4cae8c */
    }
    return d;
}
static gi_section *secs_copy_back(const gi_section *f, const gi_section *l, gi_section *d)
{
    GI_EV(GI_SCBA, 0x2c, secs_copy_back_a(f, l, d));                             /* 0x4cb02e */
    return d - (l - f);
}
GI_LOCAL gi_section *secs_copy_back_t(const gi_section *f, const gi_section *l, gi_section *d) { return GI_E(GI_SCB, 0x1c, secs_copy_back(f, l, d)); }   /* 0x4cb902 */
/* FUN_004cafc0 / YSF_0050d390: fill, assigning */
GI_LOCAL void secs_fill(gi_section *f, gi_section *l, const gi_section *val)
{
    for (; f != l; f++) {
        GI_EV(GI_ASUB, 0x1c, ms_assign_sub(&f->name, &val->name, 0, MS_NPOS));  /* 0x4cafde */
        GI_EV(GI_ITASG, 0x14, gi_items_assign(&f->items, &val->items));         /* 0x4cafe7 */
    }
}

/* FUN_004c7f80 / YSF_0050cd70 (_Allocate<gi_section>): operator new(52 · n) */
GI_LOCAL gi_section *secs_alloc(uint32_t n)
{
    if (n && 0xffffffffu / n < sizeof(gi_section)) {       /* 52 */
        uint32_t exc[3];
        const char *msg = NULL;
        C.a52_exc(exc, &msg);                                                    /* 0x4c7fba */
        exc[0] = (uint32_t)(uintptr_t)g_gini.bad_alloc_vt;
        C.a52_throw(exc, g_gini.ti_bad_alloc);                                   /* 0x4c7fd1 */
    }
    return C.a52_new((uint32_t)sizeof(gi_section) * n);                         /* 0x4c7f91 (52 · n) */
}

/* FUN_004ca1e0: the constructor */
static gi_sections *secs_init(gi_sections *v)
{
    ms_aux *a = C.secs_aux_new(sizeof(ms_aux));                                  /* 0x4ca206 */
    if (a) a->cont = v;
    else a = NULL;
    v->aux = a;
    v->first = v->last = v->end = NULL;
    return v;
}

/* FUN_0040a1f0 / YSF_0040a4a0: _Tidy; FUN_0040a240 / YSF_0040a4f0: the destructor */
GI_LOCAL void secs_tidy(gi_sections *v)
{
    if (v->first) {
        for (gi_section *p = v->first; p != v->last; p++) GI_EV(GI_SFREE, 0xc, sec_free(p));   /* 0x40a205 */
        C.secs_tidy_delete(v->first);                                            /* 0x40a215 */
    }
    v->first = v->last = v->end = NULL;
}
GI_LOCAL void secs_free(gi_sections *v)
{
    GI_EV(GI_STIDY, 0x18, secs_tidy(v));                                         /* 0x40a270 */
    C.secs_aux_delete(v->aux);                                                   /* 0x40a280 */
}

/* FUN_004cbab0 / YSF_0050c9f0: _Insert_n (as 0x4ca790; 52-byte elements) */
GI_LOCAL void secs_insert_n(gi_sections *v, gi_section *where, uint32_t n, const gi_section *val)
{
    const uint32_t cap = v->first ? (uint32_t)(v->end - v->first) : 0;
    if (!n) return;
    const uint32_t size = (uint32_t)(v->last - v->first);
    if (SEC_MAX - size < n) C.in52_xlen();                                       /* 0x4cbb3f */
    if (cap >= size + n) {
        gi_section t;
        gi_section *old = v->last;
        if ((uint32_t)(old - where) >= n) {
            GI_EV(GI_SCOPY, 0xa8, sec_copy(&t, val));                            /* 0x4cbda2 */
            v->last = GI_E(GI_SUCV, 0xb0, secs_ucopy_v(old - n, old, old));      /* 0x4cbdc0 */
            GI_EV(GI_SCB_T, 0xb0, secs_copy_back_t(where, old - n, old));        /* 0x4cbdd1 */
            GI_EV(GI_SFILL, 0xbc, secs_fill(where, where + n, &t));              /* 0x4cbde1 */
        } else {
            GI_EV(GI_SCOPY, 0xa8, sec_copy(&t, val));                            /* 0x4cbd00 */
            GI_EV(GI_SUCV, 0xb0, secs_ucopy_v(where, old, where + n));           /* 0x4cbd1f */
            GI_EV(GI_SUF, 0xb0, secs_ufill(old, n - (uint32_t)(old - where), &t));   /* 0x4cbd4b */
            v->last += n;
            GI_EV(GI_SFILL, 0xb0, secs_fill(where, v->last - n, &t));            /* 0x4cbd68 */
        }
        GI_EV(GI_SFREE, 0xa4, sec_free(&t));                                     /* 0x4cbdec */
        return;
    }
    uint32_t ncap = SEC_MAX - (cap >> 1) >= cap ? cap + (cap >> 1) : 0;
    if (ncap < size + n) ncap = size + n;
    gi_section *nb = GI_E(GI_SALLOC, 0xac, secs_alloc(ncap));                    /* 0x4cbb6d */
    const uint32_t off = (uint32_t)(where - v->first);
    GI_EV(GI_SUF, 0xb0, secs_ufill(nb + off, n, val));                           /* 0x4cbbb2 */
    GI_EV(GI_SUC, 0xbc, secs_ucopy(v->first, where, nb));                        /* 0x4cbbe0 */
    GI_EV(GI_SUC, 0xbc, secs_ucopy(where, v->last, nb + n + off));               /* 0x4cbc1c */
    const uint32_t cnt = (uint32_t)(v->last - v->first) + n;
    if (v->first) {
        GI_EV(GI_SDES, 0xb4, secs_destroy(v->first, v->last));                   /* 0x4cbc50 */
        C.in52_delete(v->first);                                                 /* 0x4cbc59 */
    }
    v->end = nb + ncap;
    v->last = nb + cnt;
    v->first = nb;
}

/* FUN_004cbe70: insert(where, val) */
GI_LOCAL gi_section *secs_insert(gi_sections *v, gi_section *where, const gi_section *val)
{
    const int32_t off = v->last != v->first ? (int32_t)(where - v->first) : 0;
    GI_EV(GI_SINSN, 0x28, secs_insert_n(v, where, 1, val));                      /* 0x4cbee0 */
    return v->first + off;
}

/* FUN_004cbf40 / YSF_0050c1a0: push_back */
void gi_secs_push_back(gi_sections *v, const gi_section *val)
{
    const uint32_t cap = v->first ? (uint32_t)(v->end - v->first) : 0;
    gi_section *l = v->last;
    if ((uint32_t)(l - v->first) >= cap) { GI_EV(GI_SINS, 0x24, secs_insert(v, l, val)); return; }   /* 0x4cbfd0 */
    GI_EV(GI_SUFN, 0x2c, secs_ufill_n(l, 1, val));                               /* 0x4cbfa0 */
    v->last = l + 1;
}

/* FUN_004cb9b0: erase(where, last) */
static gi_section *secs_erase(gi_sections *v, gi_section *where, gi_section *last)
{
    if (where != last) {
        gi_section *e = GI_E(GI_SCP, 0x18, secs_copy(last, v->last, where));    /* 0x4cba16 */
        GI_EV(GI_SDES, 0x28, secs_destroy(e, v->last));                          /* 0x4cba2b */
        v->last = e;
    }
    return where;
}
/* FUN_004cba70: clear */
void gi_secs_clear(gi_sections *v) { GI_EV(GI_SERASE, 0x2c, secs_erase(v, v->first, v->last)); }   /* 0x4cbaa2 */

/* ---------- CIniFile ---------- */

static inline uint32_t n_secs(const cini *f) { return (uint32_t)(f->secs.last - f->secs.first); }

/* FUN_004cbfe0 / YSF_0050a950: the path emptied, the sections constructed, cur 0, the path assigned, the unnamed section "" pushed
 * (a temporary: made, copied in, destroyed — its proxy and name freed), not dirty */
cini *gini_init(cini *f, const char *path)
{
    ms_empty(&f->path);
    GI_EV(GI_SINIT, 0x58, secs_init(&f->secs));                                  /* 0x4cc025 */
    f->cur = 0;
    GI_EV(GI_ASSIGN, 0x60, ms_assign(&f->path, path, (uint32_t)strlen(path)));   /* 0x4cc04d */
    gi_section t;
    GI_EV(GI_SMAKE, 0x5c, sec_make(&t, s_empty));                                /* 0x4cc05b */
    GI_EV(GI_SPUSH, 0x5c, gi_secs_push_back(&f->secs, &t));                      /* 0x4cc068 */
    GI_EV(GI_ITSFREE, 0x58, items_free(&t.items));                               /* 0x4cc071 */
    if (t.name.res >= 16) C.init_del_name(t.name.bx.ptr);                        /* 0x4cc082 */
    f->dirty = 0;
    return f;
}

/* FUN_0040a2a0 / YSF_0040a550: the destructor — the sections, then the path */
void gini_free(cini *f)
{
    GI_EV(GI_SSFREE, 0x18, secs_free(&f->secs));                                 /* 0x40a2d3 */
    if (f->path.res >= 16) C.ini_del_path(f->path.bx.ptr);                       /* 0x40a2ea */
    ms_empty(&f->path);
}

/* FUN_004c8ac0 / YSF_0050b580: the first section whose name _stricmp-matches → selected (cur); NULL: none (cur kept) */
gi_section *gini_sec_find(cini *f, const char *name)
{
    uint32_t i = 0;
    for (gi_section *s = f->secs.first; s != f->secs.last; s++, i++)
        if (!C.sec_stricmp(name, ms_cstr(&s->name))) { f->cur = i; return s; }   /* 0x4c8b2b */
    return NULL;
}

/* FUN_004cc0b0 / YSF_0050b650: find, else push a new one (a temporary) and select it */
gi_section *gini_sec_select(cini *f, const char *name)
{
    gi_section *r = GI_E(GI_SECFIND, 0x54, gini_sec_find(f, name));              /* 0x4cc0dd */
    if (r) return r;
    gi_section t;
    GI_EV(GI_SMAKE, 0x54, sec_make(&t, name));                                   /* 0x4cc0eb */
    GI_EV(GI_SPUSH, 0x54, gi_secs_push_back(&f->secs, &t));                      /* 0x4cc0fe */
    GI_EV(GI_ITSFREE, 0x50, items_free(&t.items));                               /* 0x4cc107 */
    if (t.name.res >= 16) C.sel_del_name(t.name.bx.ptr);                         /* 0x4cc118 */
    f->cur = n_secs(f) - 1;
    return f->secs.first + f->cur;
}

/* FUN_004cc2f0: NULL → ""; a tail jmp into 0x4cc0b0 (its frame at this one's entry: depth −4) */
gi_section *gini_select(cini *f, const char *name)
{
    return GI_E(GI_SECSEL, (uint32_t)-4, gini_sec_select(f, name ? name : s_empty));
}

/* FUN_004c8b90 / YSF_0050b720: the current section's first item whose key equals key (strcmp, inlined) */
gi_item *gini_find(cini *f, const char *key)
{
    gi_items *v = &f->secs.first[f->cur].items;
    for (gi_item *it = v->first; it != v->last; it++)
        if (!strcmp(key, ms_cstr(&it->key))) return it;
    return NULL;
}

/* FUN_004c7a00 / YSF_0050abc0: split into lines; per line: ';' at column 0 starts a comment (kept verbatim minus CR), "…" and '…' runs
 * and everything after '[' copied verbatim, CR / TAB → space, runs of spaces collapse, trailing spaces go (not in a
 * comment). Every line (empty ones too) reaches the handler (port: the callback's frame through GI_LINE). */
void gini_tokenize(const uint8_t *text, int (*line)(uint8_t *buf, void *ctx), void *ctx)
{
    uint8_t buf[1024];
    int c;
    do {
        C.tok_memset(buf, 0, sizeof buf);                                        /* 0x4c7a42 */
        c = *text++;
        int pos = 0, prev = 0;
        uint8_t comment = 0, dq = 0, sq = 0, br = 0;
        for (; c != 0; c = *text++) {
            if (c == '\n') break;
            if (comment) {
                if (c != '\r') buf[pos++] = (uint8_t)c;
            } else if (dq) {
                buf[pos++] = (uint8_t)c;
                if (c == '"') dq = 0;
            } else if (sq) {
                buf[pos++] = (uint8_t)c;
                if (c == '\'') sq = 0;
            } else if (br) {
                buf[pos++] = (uint8_t)c;
            } else if (c == '"') {
                dq = 1; buf[pos++] = '"';
            } else if (c == '\'') {
                sq = 1; buf[pos++] = '\'';
            } else if (c == '[') {
                br = 1; buf[pos++] = '[';
            } else if (pos == 0 && c == ';') {
                comment = 1; buf[0] = ';'; pos = 1;
            } else if (c == ' ') {
                if (prev != ' ') buf[pos++] = ' ';
            } else {
                if (c == '\r' || c == '\t') c = ' ';
                buf[pos++] = (uint8_t)c;
            }
            prev = c;
            /* PORT-DEBT(gini-line, simplified, 0x4c7a00): retail's 1 KB stack buffer is unchecked (a longer line overruns
             * its frame); the port clamps */
            if (pos >= (int)sizeof buf) pos = (int)sizeof buf - 1;
        }
        buf[pos] = 0;
        if (!comment)
            while (pos > 0 && buf[pos - 1] == ' ') buf[--pos] = 0;
        GI_EV(GI_LINE, 0x424, line(buf, ctx));                                   /* 0x4c7b75 (indirect) */
    } while (c != 0);
}

/* FUN_004cc180 / YSF_0050ad50: "[name…" → the name up to its first ']' selected / created (1); else the current section gets ";…" as
 * ("", line), or "key=value" as (everything before '=' through the bounded MBCS copy, the value after blanks — spaces,
 * then tabs, then spaces again …) (1); a line without '=' is dropped (0). The temporary item copied in, destroyed. */
int gini_line(uint8_t *buf, void *ctx)
{
    cini *f = ctx;
    if (buf[0] == '[') {
        const size_t len = strlen((char *)buf);
        const uint32_t x = C.alloca_extra(0x494, (uint32_t)len);                 /* 0x4cc1c9 _alloca(len) */
        char name[len];
        const uint8_t *p = buf + 1;
        char *o = name;
        while ((*o++ = (char)*p++) != 0) {}
        unsigned char *e = C.ln_mbschr_br((unsigned char *)name, ']');           /* 0x4cc1e4 (depth 0x49c + x) */
        if (e) *e = 0;
        GI_EV(GI_SECSEL, 0x498 + x, gini_sec_select(f, name));                   /* 0x4cc1f6 */
        return 1;
    }
    gi_items *v = &f->secs.first[f->cur].items;
    gi_item t;
    if (buf[0] == ';') {
        GI_EV(GI_ITMAKE, 0x49c, item_make(&t, s_empty, (char *)buf));            /* 0x4cc23a */
        GI_EV(GI_ITPUSH, 0x498, gi_items_push_back(v, &t));                      /* 0x4cc24a */
    } else {
        char *eq = (char *)C.ln_mbschr_eq(buf, '=');                             /* 0x4cc25a */
        if (!eq) return 0;
        char key[1024];
        int n = (int)(eq - (char *)buf) + 1;
        if (n > 1024) n = 1024;
        ini_strncpy_mb(key, (char *)buf, n);                                     /* 0x4cc284 (pure; depth 0x4a0) */
        char c;
        do { do c = *++eq; while (c == ' '); } while (c == '\t');
        GI_EV(GI_ITMAKE, 0x49c, item_make(&t, key, eq));                         /* 0x4cc2a6 */
        GI_EV(GI_ITPUSH, 0x498, gi_items_push_back(v, &t));                      /* 0x4cc2b6 */
    }
    GI_EV(GI_ITFREE, 0x494, item_free(&t));                                      /* 0x4cc2c1 */
    return 1;
}

void gini_parse(cini *f, const char *text)
{
    gini_tokenize((const uint8_t *)text, gini_line, f);
    f->cur = 0;
}

/* FUN_004cc310 / YSF_0050aa10: File::OpenRead (FILE_FLAG_SEQUENTIAL_SCAN), the whole file into new[](size + 1), NUL appended, parsed;
 * cur 0. No file: 0x80FF0009; a failed read: 0x80FF000A */
int32_t gini_load(cini *f)
{
    gi_file fl = { g_gini.file_vt, -1, 0, 0, 0 };
    if (C.ld_open(&fl, ms_cstr(&f->path), 0x8000000u) < 0) {                     /* 0x4cc372 */
        C.ld_dtor_open(&fl);                                                     /* 0x4cc383 */
        return GINI_E_OPEN;
    }
    const uint32_t size = C.ld_size(&fl);                                        /* 0x4cc3a1 */
    uint8_t *b = C.ld_new(size + 1);                                             /* 0x4cc3ac */
    if (C.ld_read(&fl, b, size, NULL) < 0) {                                     /* 0x4cc3bd */
        if (b) C.ld_del_bad(b);                                                  /* 0x4cc3cb */
        C.ld_dtor_bad(&fl);                                                      /* 0x4cc3df */
        return GINI_E_READ;
    }
    C.ld_close(&fl);                                                             /* 0x4cc401 */
    b[size] = 0;
    GI_EV(GI_TOK, 0x40, gini_tokenize(b, gini_line, f));                          /* 0x4cc410 */
    f->cur = 0;
    if (b) C.ld_delete(b);                                                       /* 0x4cc420 */
    C.ld_dtor(&fl);                                                              /* 0x4cc434 */
    return 0;
}

/* FUN_004c8f10 / YSF_0050c070: "0x…"/"0X…" base 16, "0b…"/"0B…" base 2 (prefix skipped), else base 10; strtol */
int32_t gini_get_int(cini *f, const char *key, int32_t *out)
{
    gi_item *it = gini_find(f, key);                                             /* 0x4c8f15 (no gates) */
    if (!it) return GINI_E_NOKEY;
    const char *v = ms_cstr(&it->value);
    int base = 10;
    if (v[0] == '0') {
        const char c = v[1];
        if (c == 'x' || c == 'X') { base = 16; v += 2; }
        else if (c == 'b' || c == 'B') { base = 2; v += 2; }
    }
    char *end;
    *out = (int32_t)C.int_strtol(v, &end, base);                                 /* 0x4c8f6b */
    return 0;
}

/* FUN_004c91d0: through a local 0 */
int32_t gini_get_byte(cini *f, const char *key, uint8_t *out)
{
    int32_t v = 0;
    const int32_t r = GI_E(GI_GINT, 0xc, gini_get_int(f, key, &v));             /* 0x4c91e2 */
    if (r >= 0) *out = (uint8_t)v;
    return r;
}

/* FUN_004c8f80: atof (st0), stored as a float */
int32_t gini_get_float(cini *f, const char *key, float *out)
{
    gi_item *it = gini_find(f, key);                                             /* 0x4c8f85 (no gates) */
    if (!it) return GINI_E_NOFLOAT;
    const double d = it->value.res < 16 ? C.flt_atof_sso(it->value.bx.buf)       /* 0x4c8fa0 */
                                        : C.flt_atof_heap(it->value.bx.ptr);     /* 0x4c8fb7 */
    *out = (float)d;
    return 0;
}

/* FUN_004c8ca0 / YSF_0050bde0: the value from its 2nd character (an empty value: from past its NUL, as retail) into an _alloca copy,
 * cut at the last '"' (_mbsrchr), then into out (n bytes): \\ \t \r \n escapes when asked (another escape: both
 * characters dropped; no escapes: '\' kept, the next read normally), SJIS pairs whole (with fewer than 3 left the lead is
 * skipped, its trail then read as a character) */
int32_t gini_get_str(cini *f, const char *key, char *out, int32_t n, int32_t escapes)
{
    gi_item *it = gini_find(f, key);                                             /* 0x4c8cb5 (no gates) */
    if (!it) return GINI_E_NOKEY;
#ifndef DE_GAME_YSF                     /* 0x4c8cca; Felghana does not ask (0x50be0c): out[0] = 0, 0 */
    if (!n) return GINI_E_FAIL;
#endif
    const char *v = ms_cstr(&it->value);
    const size_t len = strlen(v + 1);
    (void)C.alloca_extra(0x14, (uint32_t)len + 1);                               /* 0x4c8cfa _alloca(len + 1) */
    /* PORT-DEBT(gini-str, simplified, 0x4c8ca0): _alloca(len + 1) rounded to 16; a trailing '\' with escapes reads past the
     * copy's NUL into the frame's padding — the port's copy carries 16 zero bytes there */
    uint8_t t[len + 17];
    memset(t + len + 1, 0, 16);
    const char *s = v + 1;
    uint8_t *d = t;
    while ((*d++ = (uint8_t)*s++) != 0) {}
    unsigned char *q = C.str_mbsrchr(t, '"');                                    /* 0x4c8d22 (depth 0x1c + the alloca) */
    if (q) *q = 0;
    uint8_t *o = (uint8_t *)out;
    const uint8_t *p = t;
    int32_t left = n;
    while (left > 1) {
        const int c = (int8_t)*p++;
        if (c == 0 || left <= 0) break;
        if (c == '\\') {
            left--;
            int e;
            if (!escapes || (e = (int8_t)*p++, e == '\\')) { *o++ = '\\'; continue; }
            if (e == 't') { *o++ = '\t'; continue; }
            if (e == 'r') { *o++ = '\r'; continue; }
            if (e == 'n') { *o++ = '\n'; continue; }
            continue;
        }
        if (!str_sjis_lead((uint8_t)c)) { left--; *o++ = (uint8_t)c; continue; }
        if (left >= 3) { *o++ = (uint8_t)c; *o++ = *p++; left -= 2; continue; }
    }
    *o = 0;
    return 0;
}

/* FUN_004c9060 / YSF_0050b930: a GUID string read as a quoted value (40 bytes, no escapes); 38 characters or more parsed by position —
 * Data1 [1..8], Data2 [10..13], Data3 [15..18], Data4 [20..23] and [25..36] — each digit through 0x4c35b0 (−1 for a
 * non-digit, accumulated as is); shorter: 0x80004005 */
int32_t gini_get_guid(cini *f, const char *key, uint8_t out[16])
{
    char s[40];
    const int32_t r = GI_E(GI_GSTR, 0x48, gini_get_str(f, key, s, sizeof s, 0));   /* 0x4c9085 */
    if (r < 0) return r;
    if (strlen(s) < 0x26) return GINI_E_FAIL;
    uint32_t d1 = 0;
    for (int i = 0; i < 8; i++) d1 = (uint32_t)str_hexdigit((uint8_t)s[1 + i]) + 16u * d1;
    memcpy(out, &d1, 4);
    uint16_t w = 0;
    for (int i = 0; i < 4; i++) w = (uint16_t)(str_hexdigit((uint8_t)s[10 + i]) + 16 * w);
    memcpy(out + 4, &w, 2);
    w = 0;
    for (int i = 0; i < 4; i++) w = (uint16_t)(str_hexdigit((uint8_t)s[15 + i]) + 16 * w);
    memcpy(out + 6, &w, 2);
    for (int k = 0; k < 2; k++) {
        uint8_t b = 0;
        for (int i = 0; i < 2; i++) b = (uint8_t)(str_hexdigit((uint8_t)s[20 + 2 * k + i]) + 16 * b);
        out[8 + k] = b;
    }
    for (int k = 0; k < 6; k++) {
        uint8_t b = 0;
        for (int i = 0; i < 2; i++) b = (uint8_t)(str_hexdigit((uint8_t)s[25 + 2 * k + i]) + 16 * b);
        out[10 + k] = b;
    }
    return r;
}

/* FUN_004cb110 / YSF_0050b830: key's item in the current section (a NULL key: never looked up, "" used) — none: (key, "") appended
 * (a temporary, its strings freed after), the new last item */
gi_item *gini_item(cini *f, const char *key)
{
    const char *k = key;
    if (key) {
        gi_item *it = gini_find(f, key);                                         /* 0x4cb141 (no gates) */
        if (it) return it;
    } else k = s_empty;
    gi_items *v = &f->secs.first[f->cur].items;
    gi_item t;
    GI_EV(GI_ITMAKE, 0x5c, item_make(&t, k, s_empty));                           /* 0x4cb19b */
    GI_EV(GI_ITPUSH, 0x58, gi_items_push_back(v, &t));                           /* 0x4cb1ab */
    if (t.value.res >= 16) C.get_del_value(t.value.bx.ptr);                      /* 0x4cb1c0 */
    ms_empty(&t.value);
    if (t.key.res >= 16) C.get_del_key(t.key.bx.ptr);                            /* 0x4cb1e8 */
    return v->first + ((v->last - v->first) - 1);
}

/* FUN_004cb2f0 / YSF_0050bcc0: value (control characters: with escapes \t \r \n, the rest dropped; '\' and '"' escaped; SJIS pairs
 * whole — the trail copied even when NUL), quoted when key is non-NULL, into the item's value; dirty */
ms_string *gini_set_str(cini *f, const char *key, const char *value, int32_t escapes)
{
    gi_item *it = GI_E(GI_ITEM, 0x20, gini_item(f, key));                        /* 0x4cb30a */
    const uint32_t x = C.alloca_extra(0x1c, 2 * (uint32_t)strlen(value) + 3);    /* 0x4cb32d _alloca */
    char b[2 * strlen(value) + 3];
    char *o = b;
    if (key) *o++ = '"';
    const uint8_t *p = (const uint8_t *)value;
    for (;;) {
        const uint32_t c = *p++;
        if (c < 0x20) {
            if (!c) break;
            if (!escapes) continue;
            if (c == '\t') { *o++ = '\\'; *o++ = 't'; }
            else if (c == '\r') { *o++ = '\\'; *o++ = 'r'; }
            else if (c == '\n') { *o++ = '\\'; *o++ = 'n'; }
            continue;
        }
        if (str_sjis_lead((uint8_t)c)) { *o++ = (char)c; *o++ = (char)*p++; continue; }
        if (escapes && c == '\\') { *o++ = '\\'; *o++ = '\\'; continue; }
        if (escapes && c == '"') { *o++ = '\\'; *o++ = '"'; continue; }
        *o++ = (char)c;
    }
    if (key) *o++ = '"';
    *o = 0;
    ms_string *r = GI_E(GI_ASSIGN, 0x24 + x, ms_assign(&it->value, b, (uint32_t)strlen(b)));   /* 0x4cb3e4 */
    f->dirty = 1;
    return r;
}

/* FUN_004cb480 / YSF_0050bf70: _itoa in radix; "0b" / "0x" prefixed for 2 / 16; another radix but 10: "(error)" */
ms_string *gini_set_int(cini *f, const char *key, int32_t value, int32_t radix)
{
    gi_item *it = GI_E(GI_ITEM, 0x98, gini_item(f, key));                        /* 0x4cb4a1 */
    char s[68], b[64];
    s[0] = 0;
    C.seti_memset(s + 1, 0, 0x41);                                               /* 0x4cb4b6 */
    C.seti_itoa(value, b, radix);                                                /* 0x4cb4d0 */
#ifndef DE_GAME_YSF   /* Felghana: a binary number is "(error)" */
    if (radix == 2) memcpy(s, "0b", 3);                                          /* .rdata 0x537c48 */
    else
#endif
    if (radix == 16) memcpy(s, "0x", 3);                                    /* 0x537c44 */
    else if (radix != 10) memcpy(b, "(error)", 8);                               /* 0x537c3c */
    strcat(s, b);
    ms_string *r = GI_E(GI_ASSIGN, 0x9c, ms_assign(&it->value, s, (uint32_t)strlen(s)));   /* 0x4cb572 */
    f->dirty = 1;
    return r;
}

/* FUN_004c98e0 / YSF_0050aec0: dirty only (cleared first): File::Create(path), per section — a named one: "[name]\r\n" (preceded by
 * "\r\n" past the file's start) — per item: "key=value\r\n", or (key "") ";value\r\n" (no ';' added when the value has
 * one; an empty value: "\r\n"). The first failed write ends it; EAX the last HRESULT (Create's, then Write's) */
int32_t gini_save(cini *f)
{
    int32_t hr = 0;
    if (!f->dirty) return hr;
    f->dirty = 0;
    gi_file fl = { g_gini.file_vt, -1, 0, 0, 0 };
    hr = C.sv_create(&fl, ms_cstr(&f->path), 0x8000000u);                        /* 0x4c9968 */
    if (hr < 0) goto out;
    const int32_t ns = (int32_t)n_secs(f);
    for (int32_t i = 0; i < ns; i++) {
        if (f->secs.first[i].name.size) {
            ms_string line, a, b;
            ms_empty(&line);
            GI_EV(GI_ASSIGN, 0xc4, ms_assign(&line, s_empty, 0));                /* 0x4c99fe */
            if (C.sv_pos(&fl)) GI_EV(GI_AP, 0xc4, ms_append(&line, "\r\n", 2));  /* 0x4c9a0f, 0x4c9a23 (.rdata 0x535a34) */
            GI_EV(GI_CCAT, 0xc8, ms_cstr_cat(&a, "[", &f->secs.first[i].name));  /* 0x4c9a5a */
            GI_EV(GI_CATC, 0xd4, ms_cat_cstr(&b, &a, "]\r\n"));                  /* 0x4c9a72 */
            GI_EV(GI_APSUB, 0xc8, ms_append_sub(&line, &b, 0, MS_NPOS));         /* 0x4c9a8d */
            if (b.res >= 16) C.sv_del_hdr_b(b.bx.ptr);                           /* 0x4c9aa2 */
            ms_empty(&b);
            if (a.res >= 16) C.sv_del_hdr_a(a.bx.ptr);                           /* 0x4c9acd */
            hr = C.sv_write_sec(&fl, ms_cstr(&line), line.size, NULL);           /* 0x4c9af4 */
            if (hr < 0) {
                if (line.res >= 16) C.sv_del_hdr_fail(line.bx.ptr);              /* 0x4c9dfb */
                ms_empty(&line);
                goto out;
            }
            if (line.res >= 16) C.sv_del_hdr(line.bx.ptr);                       /* 0x4c9b19 */
        }
        gi_section *sec = &f->secs.first[i];
        const int32_t ni = (int32_t)(sec->items.last - sec->items.first);
        for (int32_t k = 0; k < ni; k++) {
            gi_item *it = &f->secs.first[i].items.first[k];
            if (it->key.size) {
                ms_string a, b, line;
                GI_EV(GI_CATC, 0xc8, ms_cat_cstr(&a, &it->key, "="));            /* 0x4c9be8 (.rdata 0x537c14) */
                GI_EV(GI_CATC, 0xc8, ms_cat_cstr(&b, &a, ms_cstr(&it->value)));  /* 0x4c9c0d */
                GI_EV(GI_CATC, 0xd4, ms_cat_cstr(&line, &b, "\r\n"));            /* 0x4c9c28 */
                if (b.res >= 16) C.sv_del_key_b(b.bx.ptr);                       /* 0x4c9c40 */
                ms_empty(&b);
                if (a.res >= 16) C.sv_del_key_a(a.bx.ptr);                       /* 0x4c9c6b */
                ms_empty(&a);
                hr = C.sv_write_key(&fl, ms_cstr(&line), line.size, NULL);       /* 0x4c9ca2 */
                if (hr < 0) {
                    if (line.res >= 16) C.sv_del_key_fail(line.bx.ptr);          /* 0x4c9e2a */
                    ms_empty(&line);
                    goto out;
                }
                if (line.res >= 16) C.sv_del_key(line.bx.ptr);                   /* 0x4c9ccb */
            } else {
                ms_string line;
                ms_empty(&line);
                if (it->value.size) {
                    if (*ms_cstr(&it->value) != ';') GI_EV(GI_AP, 0xc4, ms_append(&line, ";", 1));   /* 0x4c9d22 (.rdata 0x537c10) */
                    GI_EV(GI_APSUB, 0xc8, ms_append_sub(&line, &it->value, 0, MS_NPOS));   /* 0x4c9d32 */
                }
                GI_EV(GI_AP, 0xc4, ms_append(&line, "\r\n", 2));                 /* 0x4c9d45 */
                hr = C.sv_write_cmt(&fl, ms_cstr(&line), line.size, NULL);       /* 0x4c9d70 */
                if (hr < 0) {
                    if (line.res >= 16) C.sv_del_cmt_fail(line.bx.ptr);          /* 0x4c9e5c */
                    ms_empty(&line);
                    goto out;
                }
                if (line.res >= 16) C.sv_del_cmt(line.bx.ptr);                   /* 0x4c9d98 */
                ms_empty(&line);
            }
        }
    }
out:
    C.sv_dtor(&fl);                                                              /* 0x4c9e8c */
    return hr;
}

/* FUN_004cbe10: every section erased (the unnamed one too), cur 0, dirty */
void gini_clear(cini *f)
{
    GI_EV(GI_SERASE, 0x2c, secs_erase(&f->secs, f->secs.first, f->secs.last));   /* 0x4cbe4d */
    f->cur = 0;
    f->dirty = 1;
}
