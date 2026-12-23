/* ysf/stl.h — the MSVC 2008 template instances only Felghana's exe has as functions of their own: std's exception classes (thrown on
 * paths no well-formed call reaches), string::erase, the static vector 0x5c2140's (de)construction. The strings, the ini items and
 * their vectors are ginifile.c's. The linker folded equal instances: one function here may serve several classes. */
#pragma once
#include "ginifile.h"

typedef struct stl_exc { const void *vt; char *what; uint32_t owned; } stl_exc;                /* std::exception (12) */
typedef struct stl_logic { stl_exc e; ms_string msg; } stl_logic;                              /* std::logic_error / length_error (40) */

typedef struct stl_refs {
    const void *vt_bad_alloc, *vt_logic, *vt_length, *vt_range;   /* .rdata 0x55185c, 0x551868, 0x551874, 0x551880 */
    gi_items *vec;                                     /* 0x5c2140: a static vector (its elements need no destructor) */
} stl_refs;
extern stl_refs g_stl;

typedef struct stl_calls {
    void *(__thiscall *exc_msg)(void *e, const char *const *msg);   /* 0x5314a4 exception(const char *const &) */
    void *(__thiscall *exc_copy)(void *e, const void *r);           /* 0x531514 exception(const exception &) */
    void *(__thiscall *exc_init)(void *e);                          /* 0x531493 exception() */
    void (__thiscall *exc_free)(void *e);                           /* 0x531571 ~exception() */
    int (*memmove_s)(void *d, size_t dn, const void *s, size_t n);                 /* 0x5315b5 */
    void *(*op_new)(uint32_t n);                                                   /* 0x52fee5 */
    void (*op_delete)(void *p);                                                    /* 0x52f0b2 */
    void (*xran)(void);                                                            /* 0x52ef3f _Xran (no return) */
} stl_calls;
extern stl_calls g_stl_calls;

void ms_erase(ms_string *s, uint32_t off, uint32_t n);          /* YSF_00409b70 */
ms_string *ms_init_cstr(ms_string *s, const char *p);                 /* YSF_00409b00 */
void *stl_move(void *d, uint32_t dn, const void *s, uint32_t n);      /* YSF_00409b40 */
void *stl_alloc4(uint32_t n);                                         /* YSF_004098a0 */
void stl_aux_free(void **v);                                          /* YSF_0040a220 */
void *stl_aux_init(void *v);                                          /* YSF_00409830 */
void stl_vec_free(gi_items *v);                                       /* YSF_00409700 */
stl_exc *bad_alloc_init(stl_exc *e, const char *msg);                 /* YSF_00409c00 */
stl_exc *bad_alloc_copy(stl_exc *e, const stl_exc *r);                /* YSF_00409d10 */
void bad_alloc_free(stl_exc *e);                                      /* YSF_00409c60 */
stl_exc *bad_alloc_del(stl_exc *e, uint32_t flags);                   /* YSF_00409cb0 */
stl_logic *logic_init(stl_logic *e, const ms_string *msg);            /* YSF_00409ff0 */
stl_logic *logic_copy(stl_logic *e, const stl_logic *r);              /* YSF_004099a0 */
void logic_free(stl_logic *e);                                        /* YSF_0040a090 */
stl_logic *logic_del(stl_logic *e, uint32_t flags);                   /* YSF_0040a070 */
stl_logic *length_init(stl_logic *e, const ms_string *msg);           /* YSF_0040a180 */
stl_logic *length_copy(stl_logic *e, const stl_logic *r);             /* YSF_00409940 */
void stl_xlen(void);                                                  /* YSF_0052ef07 _Xlen: throws (as the next two) */
void stl_xran(void);                                                  /* YSF_0052ef3f _Xran */
void stl_vec_xlen(void);                                              /* YSF_0050ccf0 vector<T>::_Xlen */
void length_free(stl_logic *e);                                       /* YSF_004098f0 */
stl_logic *length_del(stl_logic *e, uint32_t flags);                  /* YSF_0040a110 */
