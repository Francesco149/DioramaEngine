/* ysf/ini.c — see ysf/ini.h. */
#include "ysf/ini.h"
#include <string.h>

yini_calls g_yini_calls;

/* YSF_0050bf00 (ESI f): GammaValue in the current section = "%0.8f" of v (no quotes) */
void gini_set_gamma(cini *f, float v)
{
    char b[72];
    gi_item *it = gini_item(f, "GammaValue");                                    /* 0x50bf16 */
    g_yini_calls.sprintf(b, "%0.8f", (double)v);                                 /* 0x50bf31 */
    ms_assign(&it->value, b, (uint32_t)strlen(b));                               /* 0x50bf52 */
    f->dirty = 1;
}

/* YSF_0050c240 (EAX v): the inserted element as an iterator */
gi_iter *items_insert_it(gi_iter *out, gi_items *v, gi_item *where, const gi_item *val)
{
    gi_item *p = items_insert(v, where, val);
    out->aux = v->aux;
    out->p = p;
    return out;
}
/* YSF_0050c360 (EAX v) */
gi_iter *secs_insert_it(gi_iter *out, gi_sections *v, gi_section *where, const gi_section *val)
{
    gi_section *p = secs_insert(v, where, val);
    out->aux = v->aux;
    out->p = p;
    return out;
}
/* YSF_0050d5a0 (ESI v) */
gi_iter *items_erase_it(gi_iter *out, gi_items *v, gi_item *where, gi_item *last)
{
    out->aux = v->aux;
    out->p = where;
    items_erase(v, where, last);
    return out;
}
/* YSF_0050cf70 (EDI it) */
gi_iter *items_iter_add_it(gi_iter *it, int32_t n)
{
    it->p = (gi_item *)it->p + n;
    return it;
}
