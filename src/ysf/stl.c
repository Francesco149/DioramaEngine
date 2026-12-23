/* ysf/stl.c — see ysf/stl.h. */
#include "ysf/stl.h"
#include "rterror.h"
#include <string.h>

#define C g_stl_calls
stl_refs g_stl;
stl_calls g_stl_calls;

/* YSF_00409b70: string::erase(off, n) (EAX s: no caller reads it) */
void ms_erase(ms_string *s, uint32_t off, uint32_t n)
{
    if (s->size < off) C.xran();                                                 /* 0x409b7e */
    const uint32_t left = s->size - off;
    if (left < n) n = left;
    if (n) {
        char *p = s->res < 16 ? s->bx.buf : s->bx.ptr;
        C.memmove_s(p + off, s->res - off, p + off + n, left - n);               /* 0x409bcd */
        s->size -= n;
        (s->res < 16 ? s->bx.buf : s->bx.ptr)[s->size] = 0;
    }
}

/* YSF_00409b00: string(const char *) */
ms_string *ms_init_cstr(ms_string *s, const char *p)
{
    s->res = 15;
    s->size = 0;
    s->bx.buf[0] = 0;
    ms_assign(s, p, (uint32_t)strlen(p));                                        /* 0x409b2d */
    return s;
}

/* YSF_00409b40: memmove_s, the destination returned */
void *stl_move(void *d, uint32_t dn, const void *s, uint32_t n)
{
    C.memmove_s(d, dn, s, n);                                                    /* 0x409b55 */
    return d;
}

/* YSF_004098a0: allocator<4 bytes>::allocate. Over 2^30 − 1 elements: bad_alloc thrown (not ported: no caller asks for more than its
 * container's max_size) */
void *stl_alloc4(uint32_t n) { return C.op_new(4 * n); }                         /* 0x4098ae */

/* YSF_0040a220 (YSF_00409780: of the static vector; YSF_0050e730, YSF_0050e780: of 0x601ac0, 0x601ad8): a container's proxy deleted */
void stl_aux_free(void **v) { C.op_delete(*v); }                                 /* 0x40a24f, 0x4097ae */

/* YSF_00409830 (YSF_004097d0: the same through _Vector_val's constructor; YSF_0050e890, YSF_0050e7d0: of 0x601ac0,
 * YSF_0050e900, YSF_0050e830: of 0x601ad8): the static vector's proxy */
void *stl_aux_init(void *v)
{
    void **a = C.op_new(4);                                                      /* 0x409852 */
    if (a) *a = v;
    *(void **)v = a;
    return v;
}

/* YSF_00409700 (YSF_0050e5c0, YSF_0050e6b0: 0x601ac0's, 0x601ad8's): the static vector's destructor (its constructor, YSF_00409690;
 * YSF_0050e550, YSF_0050e640: items_init) */
void stl_vec_free(gi_items *v)
{
    if (v->first) C.op_delete(v->first);                                         /* 0x409731 */
    v->first = v->last = v->end = NULL;
    C.op_delete(v->aux);                                                         /* 0x409759 */
}

/* ---------- std::bad_alloc ---------- */

/* YSF_00409c00 */
stl_exc *bad_alloc_init(stl_exc *e, const char *msg)
{
    C.exc_msg(e, &msg);                                                          /* 0x409c2d */
    e->vt = g_stl.vt_bad_alloc;
    return e;
}
/* YSF_00409d10 */
stl_exc *bad_alloc_copy(stl_exc *e, const stl_exc *r)
{
    C.exc_copy(e, r);                                                            /* 0x409d3d */
    e->vt = g_stl.vt_bad_alloc;
    return e;
}
/* YSF_00409c60 */
void bad_alloc_free(stl_exc *e)
{
    e->vt = g_stl.vt_bad_alloc;
    C.exc_free(e);                                                               /* 0x409c93 */
}
/* YSF_00409cb0: the deleting destructor */
stl_exc *bad_alloc_del(stl_exc *e, uint32_t flags)
{
    bad_alloc_free(e);
    if (flags & 1) C.op_delete(e);                                               /* 0x409cf3 */
    return e;
}

/* ---------- std::logic_error, std::length_error ---------- */

static void msg_init(stl_logic *e, const ms_string *msg)
{
    e->msg.res = 15;
    e->msg.size = 0;
    e->msg.bx.buf[0] = 0;
    ms_assign_sub(&e->msg, msg, 0, MS_NPOS);                                     /* 0x40a041, 0x4099f6 */
}
/* YSF_00409ff0 */
stl_logic *logic_init(stl_logic *e, const ms_string *msg)
{
    C.exc_init(e);                                                               /* 0x40a018 */
    e->e.vt = g_stl.vt_logic;
    msg_init(e, msg);
    return e;
}
/* YSF_004099a0 */
stl_logic *logic_copy(stl_logic *e, const stl_logic *r)
{
    C.exc_copy(e, r);                                                            /* 0x4099ce */
    e->e.vt = g_stl.vt_logic;
    msg_init(e, &r->msg);
    return e;
}
/* YSF_0040a090 */
void logic_free(stl_logic *e)
{
    e->e.vt = g_stl.vt_logic;
    if (e->msg.res >= 16) C.op_delete(e->msg.bx.ptr);                            /* 0x40a0d0 */
    e->msg.res = 15;
    e->msg.size = 0;
    e->msg.bx.buf[0] = 0;
    C.exc_free(e);                                                               /* 0x40a0f4 */
}
/* YSF_0040a070 */
stl_logic *logic_del(stl_logic *e, uint32_t flags)
{
    logic_free(e);
    if (flags & 1) C.op_delete(e);                                               /* 0x40a080 */
    return e;
}
/* YSF_0040a180 */
stl_logic *length_init(stl_logic *e, const ms_string *msg)
{
    logic_init(e, msg);
    e->e.vt = g_stl.vt_length;
    return e;
}
/* YSF_00409940 */
stl_logic *length_copy(stl_logic *e, const stl_logic *r)
{
    logic_copy(e, r);
    e->e.vt = g_stl.vt_length;
    return e;
}
/* YSF_004098f0 */
void length_free(stl_logic *e)
{
    e->e.vt = g_stl.vt_length;
    logic_free(e);
}
/* YSF_0040a110 */
stl_logic *length_del(stl_logic *e, uint32_t flags)
{
    length_free(e);
    if (flags & 1) C.op_delete(e);                                               /* 0x40a153 */
    return e;
}

/* ---- the library's throws: no return (nothing in the game catches a logic_error; app_main's catch takes RuntimeError and bad_alloc) */
#define TI_LENGTH 0x56f048u                                                      /* .rdata _TI3?AVlength_error@std@@ */
#define TI_RANGE 0x56e7e4u                                                       /* .rdata _TI3?AVout_of_range@std@@ */
static void too_long(const char *what)
{
    ms_string m;
    stl_logic e;
    ms_init_cstr(&m, what);
    length_init(&e, &m);
    rt_cxx_throw(&e, TI_LENGTH);
}
/* YSF_0052ef07 (FUN_004f5d11) */
void stl_xlen(void) { too_long("string too long"); }
/* YSF_0050ccf0 (FUN_004c94d0) */
void stl_vec_xlen(void) { too_long("vector<T> too long"); }
/* YSF_0052ef3f (FUN_004f5d49; the exception's constructor 0x52eeb8 is logic_init with its own table) */
void stl_xran(void)
{
    ms_string m;
    stl_logic e;
    ms_init_cstr(&m, "invalid string position");
    logic_init(&e, &m);
    e.e.vt = g_stl.vt_range;
    rt_cxx_throw(&e, TI_RANGE);
}
