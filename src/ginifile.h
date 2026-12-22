/* ginifile.h — retail's ini file class (CIniFile, 60 bytes) on retail's own MSVC 2008 (VC9, _SECURE_SCL) std::string /
 * std::vector layouts, so the port can run on retail's objects under rhost. Replaces ini.h's behaviour-only version
 * (plain arrays) once integrated; API mirrors ini.h (gini_* ↔ ini_*).
 *   CIniFile: path (std::string) +0x00, sections (vector<gi_section>) +0x1c, the current section +0x34, dirty +0x38.
 *   gi_section (52): name +0x00, items (vector<gi_item>) +0x1c.   gi_item (56): key +0x00, value +0x1c (key "" = a kept
 *   comment / blank line).
 * Retail quirks kept (docs/findings/engine-quirks.md; each confirmed in the asm, NOTES.md):
 *   - a key is everything before '=' — "Windowed = 1" defines the key "Windowed " (never found);
 *   - sections match case-insensitively (_stricmp), keys exactly (inlined strcmp; first match wins);
 *   - string values are read from their 2nd character to the last '"' (must be quoted); an empty value is read from
 *     past its NUL (the SSO buffer's stale bytes);
 *   - the bounded copy stops at a lead byte followed by the character '0' (0x30) (ini_strncpy_mb 0x4c34c0);
 *   - the string setter quotes the value only when the key is non-NULL; a NULL key always appends a new "" item (a
 *     comment / blank line, written back as ";<value>" or an empty line); control characters other than TAB / CR / LF
 *     are dropped (all of them without escapes).
 * Every operator new / delete / CRT call / C++ throw through g_gini_calls, one field per retail call site (rhost: retail
 * call gates). Depths: the call instruction's ESP below the function's entry ESP (tools/ida/spdelta.py).
 * Port → port calls: each through GI_E / GI_EV (ginifile.c) — `enter(callee, the call's depth)` / `leave()` around it, so
 * rhost can keep every retail frame's entry ESP (the gates' context) on its context stack; one call, one depth (no shared
 * parent edge: the string helpers have callers at a dozen depths). After an _alloca the depths grow by alloca_extra().
 * The _SECURE_SCL checks (_invalid_parameter_noinfo 0x4fbf0e) never fire on well-formed containers: not ported (as
 * gcache.h). Calling conventions in the comments are retail's (thiscall ECX = the object). */
#pragma once
#include <stddef.h>
#include <stdint.h>

#define GINI_E_NOKEY   ((int32_t)0x80FF0008)
#define GINI_E_NOFLOAT ((int32_t)0x80FF000A)
#define GINI_E_FAIL    ((int32_t)0x80004005)
#define GINI_E_OPEN    ((int32_t)0x80FF0009)
#define GINI_E_READ    ((int32_t)0x80FF000A)
#define MS_NPOS        0xffffffffu

/* ---------- MSVC 2008 std::string (basic_string<char>, 28 bytes) ---------- */
typedef struct ms_string {
    uint32_t alloc;                       /* +0x00 the allocator / container base (empty): never read or written here */
    union { char buf[16]; char *ptr; } bx;   /* +0x04 the SSO buffer while res < 16, else the heap block */
    uint32_t size;                        /* +0x14 _Mysize */
    uint32_t res;                         /* +0x18 _Myres (15 = SSO) */
} ms_string;

typedef struct ms_aux { void *cont; } ms_aux;   /* the vector's container proxy (operator new(4) → the vector) */

typedef struct gi_item { ms_string key, value; } gi_item;   /* 56 bytes (ys6-decomp "Item56") */

typedef struct gi_items {                 /* 24 bytes: std::vector<gi_item> (VC9, as gcache.h rc_list) */
    ms_aux *aux;                          /* +0x00 */
    uint32_t alloc[2];                    /* +0x04 the allocators (empty) */
    gi_item *first, *last, *end;          /* +0x0C +0x10 +0x14 */
} gi_items;

typedef struct gi_section { ms_string name; gi_items items; } gi_section;   /* 52 bytes ("Elem52") */

typedef struct gi_sections {              /* 24 bytes: std::vector<gi_section> */
    ms_aux *aux;
    uint32_t alloc[2];
    gi_section *first, *last, *end;
} gi_sections;

typedef struct cini {                     /* CIniFile, 60 bytes (0x40a320's two locals 0x3c apart) */
    ms_string path;                       /* +0x00 */
    gi_sections secs;                     /* +0x1C */
    uint32_t cur;                         /* +0x34 the selected section */
    uint8_t dirty;                        /* +0x38 a setter ran (0x4c98e0 writes only then) */
    uint8_t pad[3];
} cini;

typedef struct gi_file {                  /* retail's File (vtable .rdata 0x52bdc0), on the stack: 5 dwords (gsave.h sv_file) */
    const void *vt;                       /* +0x00 */
    int32_t handle;                       /* +0x04 −1 */
    uint32_t flags, pos, size;            /* +0x08 the CreateFile flags (0x40000000 overlapped), +0x0C, +0x10 */
} gi_file;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(ms_string) == 0x1c && offsetof(ms_string, bx) == 4 && offsetof(ms_string, size) == 0x14 &&
               offsetof(ms_string, res) == 0x18, "ms_string");
_Static_assert(sizeof(gi_items) == 0x18 && offsetof(gi_items, first) == 0xc && offsetof(gi_items, end) == 0x14, "gi_items");
_Static_assert(sizeof(gi_item) == 0x38 && offsetof(gi_item, value) == 0x1c, "gi_item");
_Static_assert(sizeof(gi_section) == 0x34 && offsetof(gi_section, items) == 0x1c, "gi_section");
_Static_assert(sizeof(gi_sections) == 0x18, "gi_sections");
_Static_assert(sizeof(cini) == 0x3c && offsetof(cini, secs) == 0x1c && offsetof(cini, cur) == 0x34 &&
               offsetof(cini, dirty) == 0x38, "cini");
_Static_assert(sizeof(gi_file) == 0x14, "gi_file");
#endif

/* one per ported retail function: the context kinds of GI_E (rhost: GC_GI_FIRST + k) */
enum {
    GI_ALLOC, GI_COPY, GI_ASUB, GI_ASSIGN, GI_TIDY, GI_APSUB, GI_AP, GI_CATC, GI_CCAT,
    GI_ITCOPY, GI_ITMAKE, GI_ITFREE, GI_ITDES, GI_ITDES_S, GI_ITUC_CI, GI_ITUC, GI_ITUCV, GI_ITUMOVE, GI_ITUFN, GI_ITUF,
    GI_ITCPA, GI_ITCP, GI_ITCP_T, GI_ITCBA, GI_ITCB, GI_ITCB_T, GI_ITFILL, GI_ITALLOC, GI_ITBUY, GI_ITINIT, GI_ITINITC,
    GI_ITTIDY, GI_ITSFREE, GI_ITERASE, GI_ITCLEAR, GI_ITASG, GI_ITINSN, GI_ITINS, GI_ITPUSH,
    GI_SCOPY, GI_SMAKE, GI_SFREE, GI_SDES, GI_SUC, GI_SUCV, GI_SUFN, GI_SUF, GI_SCPA, GI_SCP, GI_SCBA, GI_SCB, GI_SCB_T,
    GI_SFILL, GI_SALLOC, GI_SINIT, GI_STIDY, GI_SSFREE, GI_SINSN, GI_SINS, GI_SPUSH, GI_SERASE, GI_SCLEAR,
    GI_INIT, GI_FREE, GI_SECFIND, GI_SECSEL, GI_SELECT, GI_FIND, GI_TOK, GI_LINE, GI_LOAD, GI_GINT, GI_GBYTE, GI_GFLT,
    GI_GSTR, GI_GGUID, GI_ITEM, GI_SSTR, GI_SINT, GI_SAVE, GI_CLEAR,
    GI_N
};

typedef struct gini_refs {                /* retail addresses in the comments */
    const void *file_vt;                  /* .rdata 0x52bdc0 File's vtable */
    const void *bad_alloc_vt;             /* .rdata 0x52c510 std::bad_alloc's vtable */
    const void *ti_bad_alloc;             /* .rdata 0x54dce8 _TI2?AVbad_alloc@std@@ */
} gini_refs;
extern gini_refs g_gini;

typedef struct gini_calls {               /* one per retail call site (rhost: retail call gates) */
    /* the port → port edges (no retail counterpart: the port's own build leaves them no-ops) */
    void (*enter)(int callee, uint32_t depth);   /* a direct call at `depth` below the running function's entry */
    void (*leave)(void);
    uint32_t (*alloca_extra)(uint32_t depth, uint32_t size);   /* _alloca(size) (0x4fba70) called at depth: the bytes it
                                           * moves ESP past spdelta's zero (rounded to 16 from the real ESP) */
    /* std::string — 0x408e90 allocator<char>::allocate (stdcall, retn 4) */
    void *(*str_new)(uint32_t n);         /* 0x408e9e → 0x4f87fa operator new (depth 0x10; from 0x409440's 0x4094b0, 0x30) */
    void (*str_exc)(void *obj, const char *msg);   /* 0x408ebe → 0x406550 bad_alloc(NULL) (thiscall; depth 0x10) */
    void (*str_throw)(void *obj, const void *ti);  /* 0x408ecd → 0x4f69fe _CxxThrowException (depth 0x14; no return) */
    /* 0x409440 (_Copy; its catch path 0x4094c3..0x409587 not ported: reached only from a bad_alloc) */
    int (*cp_memcpy)(void *d, size_t dn, const void *s, size_t n);   /* 0x40950f → 0x4f720d memcpy_s (depth 0x3c) */
    void (*cp_delete)(void *p);           /* 0x409524 → 0x4f5f4d operator delete (the old block; depth 0x30) */
    /* 0x4098d0 assign(str, off, count) */
    void (*as_xran)(void);                /* 0x4098e3 → 0x4f5d49 _Xran (out_of_range; no return; depth 0x10) */
    void (*as_erase_tail)(ms_string *s, uint32_t off, uint32_t n);   /* 0x409902 → 0x4093b0 erase (thiscall retn 8; self
                                           * assignment only; depth 0x18) */
    void (*as_erase_head)(ms_string *s, uint32_t off, uint32_t n);   /* 0x40990c → 0x4093b0 (depth 0x18) */
    void (*as_xlen)(void);                /* 0x40991f → 0x4f5d11 _Xlen (length_error; no return; depth 0x10) */
    int (*as_memcpy)(void *d, size_t dn, const void *s, size_t n);   /* 0x40998a → 0x4f720d (depth 0x20) */
    /* 0x4099b0 assign(ptr, count) */
    void (*ab_xlen)(void);                /* 0x409a0c → 0x4f5d11 (depth 0xc) */
    int (*ab_memcpy)(void *d, size_t dn, const void *s, size_t n);   /* 0x409a66 → 0x4f720d (depth 0x20) */
    /* 0x409620 _Tidy(true) */
    void (*tidy_delete)(void *p);         /* 0x40962d → 0x4f5f4d (depth 0x8) */
    /* 0x4c88b0 append(str, off, count) */
    void (*ps_xran)(void);                /* 0x4c88c3 → 0x4f5d49 (depth 0x10) */
    void (*ps_xlen)(void);                /* 0x4c88ea → 0x4f5d11 (size + n overflows; depth 0x10) */
    void (*ps_xlen2)(void);               /* 0x4c8901 → 0x4f5d11 (the new size over max_size; depth 0x10) */
    int (*ps_memcpy)(void *d, size_t dn, const void *s, size_t n);   /* 0x4c897a → 0x4f720d (depth 0x20) */
    /* 0x4c89b0 append(ptr, count) */
    void (*pb_xlen)(void);                /* 0x4c8a1b → 0x4f5d11 (depth 0x10) */
    void (*pb_xlen2)(void);               /* 0x4c8a32 → 0x4f5d11 (depth 0x10) */
    int (*pb_memcpy)(void *d, size_t dn, const void *s, size_t n);   /* 0x4c8a98 → 0x4f720d (depth 0x20) */
    /* 0x4c92d0 / 0x4c95d0 operator+ */
    void (*sc_delete)(void *p);           /* 0x4c936c → 0x4f5f4d (the local; depth 0x3c) */
    void (*cs_delete)(void *p);           /* 0x4c9665 → 0x4f5f4d (depth 0x3c) */

    /* items / sections / vectors */
    void (*it_del_value)(void *p);        /* 0x409749 → 0x4f5f4d (0x409710; depth 0x20) */
    void (*it_del_key)(void *p);          /* 0x409770 → 0x4f5f4d (depth 0x20) */
    void (*its_tidy_delete)(void *p);     /* 0x40a015 → 0x4f5f4d (0x409ff0: the block; depth 0x10) */
    void (*its_aux_delete)(void *p);      /* 0x40a080 → 0x4f5f4d (0x40a040: the proxy, even NULL; depth 0x1c) */
    void (*sec_del_name)(void *p);        /* 0x40a0ea → 0x4f5f4d (0x40a0a0; depth 0x1c) */
    void (*secs_tidy_delete)(void *p);    /* 0x40a215 → 0x4f5f4d (0x40a1f0; depth 0x10) */
    void (*secs_aux_delete)(void *p);     /* 0x40a280 → 0x4f5f4d (0x40a240; depth 0x1c) */
    void (*ini_del_path)(void *p);        /* 0x40a2ea → 0x4f5f4d (0x40a2a0; depth 0x1c) */
    void *(*a56_new)(uint32_t n);         /* 0x4c7f1d → 0x4f87fa (0x4c7f00 _Allocate: 56·n; depth 0x10) */
    void (*a56_exc)(void *obj, const char **msg);   /* 0x4c7f46 → 0x4f72f8 exception(&NULL) (thiscall; depth 0x10) */
    void (*a56_throw)(void *obj, const void *ti);   /* 0x4c7f5d → 0x4f69fe (bad_alloc; depth 0x14) */
    void *(*a52_new)(uint32_t n);         /* 0x4c7f91 → 0x4f87fa (0x4c7f80: 52·n; depth 0x10) */
    void (*a52_exc)(void *obj, const char **msg);   /* 0x4c7fba → 0x4f72f8 (depth 0x10) */
    void (*a52_throw)(void *obj, const void *ti);   /* 0x4c7fd1 → 0x4f69fe (depth 0x14) */
    void *(*its_aux_new)(uint32_t n);     /* 0x4ca1a6 → 0x4f87fa (0x4ca180: 4; depth 0x1c) */
    void *(*secs_aux_new)(uint32_t n);    /* 0x4ca206 → 0x4f87fa (0x4ca1e0: 4; depth 0x1c) */
    void *(*itc_aux_new)(uint32_t n);     /* 0x4ca3e2 → 0x4f87fa (0x4ca3b0, the copy constructor: 4; depth 0x30) */
    void (*buy_xlen)(void);               /* 0x4c9ee6 → 0x4c94d0 ("vector<T> too long"; no return; depth 0x8) */
    void (*in56_xlen)(void);              /* 0x4ca82c → 0x4c94d0 (depth 0xb0) */
    void (*in56_delete)(void *p);         /* 0x4ca958 → 0x4f5f4d (0x4ca790: the old block; depth 0xc4) */
    void (*in52_xlen)(void);              /* 0x4cbb3f → 0x4c9550 (depth 0xa4) */
    void (*in52_delete)(void *p);         /* 0x4cbc59 → 0x4f5f4d (0x4cbab0; depth 0xb8) */
    void (*va_delete)(void *p);           /* 0x4cacad → 0x4f5f4d (0x4cab70 operator=; depth 0x14) */

    /* CIniFile */
    void (*init_del_name)(void *p);       /* 0x4cc082 → 0x4f5f4d (0x4cbfe0: the temporary section's name; depth 0x5c) */
    void (*sel_del_name)(void *p);        /* 0x4cc118 → 0x4f5f4d (0x4cc0b0; depth 0x54) */
    int (*sec_stricmp)(const char *a, const char *b);   /* 0x4c8b2b → 0x4f8ded _stricmp (depth 0x1c) */
    void *(*tok_memset)(void *d, int c, size_t n);      /* 0x4c7a42 → 0x4f6a50 memset (buf, 0, 1024; depth 0x428) */
    unsigned char *(*ln_mbschr_br)(const unsigned char *s, unsigned c);   /* 0x4cc1e4 → 0x4f7123 _mbschr (']'; depth 0x49c) */
    unsigned char *(*ln_mbschr_eq)(const unsigned char *s, unsigned c);   /* 0x4cc25a → 0x4f7123 ('='; depth 0x49c) */
    long (*int_strtol)(const char *s, char **end, int base);   /* 0x4c8f6b → 0x4fcc6d strtol (depth 0xc) */
    double (*flt_atof_sso)(const char *s);   /* 0x4c8fa0 → 0x4fbc08 atof (the SSO value; depth 0x4) */
    double (*flt_atof_heap)(const char *s);  /* 0x4c8fb7 → 0x4fbc08 (the heap value; depth 0x4) */
    unsigned char *(*str_mbsrchr)(const unsigned char *s, unsigned c);    /* 0x4c8d22 → 0x4f71f6 _mbsrchr ('"'; depth 0x1c) */
    void (*get_del_value)(void *p);       /* 0x4cb1c0 → 0x4f5f4d (0x4cb110: the temporary item; depth 0x58) */
    void (*get_del_key)(void *p);         /* 0x4cb1e8 → 0x4f5f4d (depth 0x58) */
    void *(*seti_memset)(void *d, int c, size_t n);     /* 0x4cb4b6 → 0x4f6a50 (buf + 1, 0, 0x41: buf[0] stored first; depth 0xa0) */
    char *(*seti_itoa)(int32_t v, char *buf, int32_t radix);   /* 0x4cb4d0 → 0x4fb86c _itoa (depth 0xac) */
    /* 0x4cc310 load (the File class, thiscall) */
    int32_t (*ld_open)(gi_file *f, const char *path, uint32_t attr);   /* 0x4cc372 → 0x4c18f0 OpenRead (retn 8; 0x8000000
                                           * FILE_FLAG_SEQUENTIAL_SCAN; depth 0x3c) */
    void (*ld_dtor_open)(gi_file *f);     /* 0x4cc383 → 0x4c1da0 (no file; depth 0x34) */
    uint32_t (*ld_size)(gi_file *f);      /* 0x4cc3a1 → 0x4c1cc0 GetSize (depth 0x34) */
    void *(*ld_new)(uint32_t n);          /* 0x4cc3ac → 0x4f5c68 operator new[] (size + 1; depth 0x38) */
    int32_t (*ld_read)(gi_file *f, void *buf, uint32_t n, uint32_t *got);   /* 0x4cc3bd → 0x4c1aa0 Read (retn 0xc; got
                                           * NULL; depth 0x40) */
    void (*ld_del_bad)(void *p);          /* 0x4cc3cb → 0x4f5e66 operator delete[] (the read failed; depth 0x38) */
    void (*ld_dtor_bad)(gi_file *f);      /* 0x4cc3df → 0x4c1da0 (depth 0x34) */
    void (*ld_close)(gi_file *f);         /* 0x4cc401 → 0x4c19b0 Close (depth 0x34) */
    void (*ld_delete)(void *p);           /* 0x4cc420 → 0x4f5e66 (after the parse; depth 0x38) */
    void (*ld_dtor)(gi_file *f);          /* 0x4cc434 → 0x4c1da0 (depth 0x34) */
    /* 0x4c98e0 save */
    int32_t (*sv_create)(gi_file *f, const char *path, uint32_t attr);   /* 0x4c9968 → 0x4c1870 Create (retn 8; 0x8000000;
                                           * depth 0xc4) */
    uint32_t (*sv_pos)(gi_file *f);       /* 0x4c9a0f → 0x4c19e0 GetPosition (depth 0xbc) */
    int32_t (*sv_write_sec)(gi_file *f, const void *b, uint32_t n, uint32_t *done);   /* 0x4c9af4 → 0x4c1ba0 Write (retn 0xc;
                                           * done NULL; depth 0xc8) */
    int32_t (*sv_write_key)(gi_file *f, const void *b, uint32_t n, uint32_t *done);   /* 0x4c9ca2 → 0x4c1ba0 (depth 0xc8) */
    int32_t (*sv_write_cmt)(gi_file *f, const void *b, uint32_t n, uint32_t *done);   /* 0x4c9d70 → 0x4c1ba0 (depth 0xc8) */
    void (*sv_del_hdr_b)(void *p);        /* 0x4c9aa2 → 0x4f5f4d ("[name]\r\n"; depth 0xc0) */
    void (*sv_del_hdr_a)(void *p);        /* 0x4c9acd → 0x4f5f4d ("[name"; depth 0xc0) */
    void (*sv_del_hdr)(void *p);          /* 0x4c9b19 → 0x4f5f4d (the header line, written; depth 0xc0) */
    void (*sv_del_hdr_fail)(void *p);     /* 0x4c9dfb → 0x4f5f4d (its write failed; depth 0xc0) */
    void (*sv_del_key_b)(void *p);        /* 0x4c9c40 → 0x4f5f4d ("key=value"; depth 0xc0) */
    void (*sv_del_key_a)(void *p);        /* 0x4c9c6b → 0x4f5f4d ("key="; depth 0xc0) */
    void (*sv_del_key)(void *p);          /* 0x4c9ccb → 0x4f5f4d (the key line, written; depth 0xc0) */
    void (*sv_del_key_fail)(void *p);     /* 0x4c9e2a → 0x4f5f4d (depth 0xc0) */
    void (*sv_del_cmt)(void *p);          /* 0x4c9d98 → 0x4f5f4d (the comment line, written; depth 0xc0) */
    void (*sv_del_cmt_fail)(void *p);     /* 0x4c9e5c → 0x4f5f4d (depth 0xc0) */
    void (*sv_dtor)(gi_file *f);          /* 0x4c9e8c → 0x4c1da0 (depth 0xbc) */
} gini_calls;
extern gini_calls g_gini_calls;

/* std::string members (used all over the exe; general helpers) */
void *ms_alloc(uint32_t n);                                       /* FUN_00408e90 (stdcall) */
void ms_copy(ms_string *s, uint32_t newsize, uint32_t oldlen);    /* FUN_00409440 (_Copy: the growth; retn 8) */
ms_string *ms_assign_sub(ms_string *s, const ms_string *r, uint32_t off, uint32_t n);   /* FUN_004098d0 (retn 0xc) */
ms_string *ms_assign(ms_string *s, const char *p, uint32_t n);    /* FUN_004099b0 (thiscall, retn 8) */
void ms_tidy(ms_string *s);                                       /* FUN_00409620 */
ms_string *ms_append_sub(ms_string *s, const ms_string *r, uint32_t off, uint32_t n);   /* FUN_004c88b0 (retn 0xc) */
ms_string *ms_append(ms_string *s, const char *p, uint32_t n);    /* FUN_004c89b0 (retn 8) */
ms_string *ms_cat_cstr(ms_string *out, const ms_string *a, const char *b);   /* FUN_004c92d0 (cdecl: a + b) */
ms_string *ms_cstr_cat(ms_string *out, const char *a, const ms_string *b);   /* FUN_004c95d0 (cdecl: a + b) */
static inline const char *ms_cstr(const ms_string *s) { return s->res < 16 ? s->bx.buf : s->bx.ptr; }

/* CIniFile (thiscall unless noted) */
cini *gini_init(cini *f, const char *path);                       /* FUN_004cbfe0 (retn 4) */
void gini_free(cini *f);                                          /* FUN_0040a2a0 (the destructor) */
int32_t gini_load(cini *f);                                       /* FUN_004cc310 */
void gini_parse(cini *f, const char *text);   /* the port's: tokenize + line handler over a NUL-terminated text, cur 0 */
void gini_tokenize(const uint8_t *text, int (*line)(uint8_t *buf, void *ctx), void *ctx);   /* FUN_004c7a00 (cdecl) */
int gini_line(uint8_t *buf, void *f);                             /* FUN_004cc180 (cdecl; AL) */
gi_section *gini_sec_find(cini *f, const char *name);             /* FUN_004c8ac0 (retn 4) */
gi_section *gini_sec_select(cini *f, const char *name);           /* FUN_004cc0b0 (retn 4) */
gi_section *gini_select(cini *f, const char *name);               /* FUN_004cc2f0 (retn 4) */
gi_item *gini_find(cini *f, const char *key);                     /* FUN_004c8b90 (retn 4) */
int32_t gini_get_int(cini *f, const char *key, int32_t *out);     /* FUN_004c8f10 (retn 8) */
int32_t gini_get_byte(cini *f, const char *key, uint8_t *out);    /* FUN_004c91d0 (retn 8) */
int32_t gini_get_float(cini *f, const char *key, float *out);     /* FUN_004c8f80 (retn 8) */
int32_t gini_get_str(cini *f, const char *key, char *out, int32_t n, int32_t escapes);   /* FUN_004c8ca0 (retn 0x10) */
int32_t gini_get_guid(cini *f, const char *key, uint8_t out[16]); /* FUN_004c9060 (retn 8) */
gi_item *gini_item(cini *f, const char *key);                     /* FUN_004cb110 (retn 4: find or append) */
ms_string *gini_set_str(cini *f, const char *key, const char *value, int32_t escapes);   /* FUN_004cb2f0 (retn 0xc) */
ms_string *gini_set_int(cini *f, const char *key, int32_t value, int32_t radix);          /* FUN_004cb480 (retn 0xc) */
int32_t gini_save(cini *f);                                       /* FUN_004c98e0 */
void gini_clear(cini *f);                                         /* FUN_004cbe10 */

/* the containers (exposed for the host test / rhost wrappers) */
void gi_items_push_back(gi_items *v, const gi_item *val);         /* FUN_004caeb0 (retn 4) */
void gi_secs_push_back(gi_sections *v, const gi_section *val);    /* FUN_004cbf40 (retn 4) */
gi_items *gi_items_assign(gi_items *v, const gi_items *r);        /* FUN_004cab70 (operator=; retn 4) */
void gi_secs_clear(gi_sections *v);                               /* FUN_004cba70 */
#ifdef DE_GAME_YSF   /* the members themselves (ginifile.c: static in Ys VI's build) */
gi_item *item_copy(gi_item *d, const gi_item *s);
gi_item *item_make(gi_item *d, const char *key, const char *value);
void item_free(gi_item *it);
void items_destroy(gi_item *f, gi_item *l);
gi_item *items_ucopy(const gi_item *f, const gi_item *l, gi_item *d);
gi_item *items_umove(const gi_item *f, const gi_item *l, gi_item *d);
void items_ufill_n(gi_item *d, uint32_t n, const gi_item *val);
gi_item *items_ufill(gi_item *d, uint32_t n, const gi_item *val);
gi_item *items_copy_a(const gi_item *f, const gi_item *l, gi_item *d);
gi_item *items_copy(const gi_item *f, const gi_item *l, gi_item *d);
gi_item *items_copy_t(const gi_item *f, const gi_item *l, gi_item *d);
gi_item *items_copy_back_a(const gi_item *f, const gi_item *l, gi_item *d);
gi_item *items_copy_back_t(const gi_item *f, const gi_item *l, gi_item *d);
void items_fill(gi_item *f, gi_item *l, const gi_item *val);
gi_item *items_alloc(uint32_t n);
int items_buy(gi_items *v, uint32_t n);
gi_items *items_init(gi_items *v);
gi_items *items_init_copy(gi_items *v, const gi_items *r);
void items_tidy(gi_items *v);
void items_free(gi_items *v);
gi_item *items_erase(gi_items *v, gi_item *where, gi_item *last);
void items_clear(gi_items *v);
void items_insert_n(gi_items *v, gi_item *where, uint32_t n, const gi_item *val);
gi_item *items_insert(gi_items *v, gi_item *where, const gi_item *val);
gi_section *sec_copy(gi_section *d, const gi_section *s);
gi_section *sec_make(gi_section *d, const char *name);
void sec_free(gi_section *s);
void secs_destroy(gi_section *f, gi_section *l);
gi_section *secs_ucopy(const gi_section *f, const gi_section *l, gi_section *d);
gi_section *secs_ucopy_v(const gi_section *f, const gi_section *l, gi_section *d);
void secs_ufill_n(gi_section *d, uint32_t n, const gi_section *val);
gi_section *secs_ufill(gi_section *d, uint32_t n, const gi_section *val);
gi_section *secs_copy_back_a(const gi_section *f, const gi_section *l, gi_section *d);
gi_section *secs_copy_back_t(const gi_section *f, const gi_section *l, gi_section *d);
void secs_fill(gi_section *f, gi_section *l, const gi_section *val);
gi_section *secs_alloc(uint32_t n);
void secs_tidy(gi_sections *v);
void secs_free(gi_sections *v);
void secs_insert_n(gi_sections *v, gi_section *where, uint32_t n, const gi_section *val);
gi_section *secs_insert(gi_sections *v, gi_section *where, const gi_section *val);
#endif
