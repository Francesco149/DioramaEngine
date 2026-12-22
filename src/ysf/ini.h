/* ysf/ini.h — the ini parser (ginifile.c) where Felghana's exe has functions Ys VI's has not: the float setter, and the vectors' insert /
 * erase with VC9's checked iterators (the proxy, the element) in and out. */
#pragma once
#include "ginifile.h"

typedef struct gi_iter { ms_aux *aux; void *p; } gi_iter;             /* _Vector_const_iterator: the container's proxy, the element */

typedef struct yini_calls {
    int (*sprintf)(char *b, const char *fmt, ...);                    /* 0x52f00b */
} yini_calls;
extern yini_calls g_yini_calls;

void gini_set_gamma(cini *f, float v);                                /* YSF_0050bf00 */
gi_iter *items_insert_it(gi_iter *out, gi_items *v, gi_item *where, const gi_item *val);          /* YSF_0050c240 */
gi_iter *secs_insert_it(gi_iter *out, gi_sections *v, gi_section *where, const gi_section *val);  /* YSF_0050c360 */
gi_iter *items_erase_it(gi_iter *out, gi_items *v, gi_item *where, gi_item *last);                /* YSF_0050d5a0 */
gi_iter *items_iter_add_it(gi_iter *it, int32_t n);                   /* YSF_0050cf70 */
