/* ysf/textsub.c — see ysf/textsub.h. */
#include "ysf/textsub.h"
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "gfile.h"
#include "mbcs.h"
#include "rterror.h"
#include "sysapi.h"

ytextsub_refs g_ytextsub;
ytextsub_calls g_ytextsub_calls;
uint32_t g_ytextsub_esp;

/* this unit's copies of the vector's members serve the ini files' too (ginifile.c, ysf/ini.c, ysf/stl.c, gobj.c): YSF_0042c360 item_make,
 * YSF_0042cda0 gi_items_push_back, YSF_0042ce50 items_insert_it, YSF_0042cfe0 items_insert_n, YSF_0042cf80 / YSF_0042d320 stl_aux_init (the
 * proxy), YSF_0042d490 items_copy_back_a; YSF_0042c1e0 pool_alloc, YSF_0042c2e0 pool_free of the pause windows' pool 0x58edec */

/* YSF_0042cc50 (ECX v): reserve(1024): a new block, the pairs copied, the old ones and their block gone */
void items_reserve(gi_items *v)
{
    if (v->first && (uint32_t)(v->end - v->first) >= 0x400) return;
    gi_item *const p = items_alloc(0x400);                                       /* 0x42ccae */
    items_ucopy(v->first, v->last, p);                                           /* 0x42ccfc */
    const uint32_t n = (uint32_t)(v->last - v->first);
    if (v->first) {
        items_destroy(v->first, v->last);                                        /* 0x42cd33 */
        g_gini_calls.in56_delete(v->first);                                      /* 0x42cd44 */
    }
    v->end = p + 0x400;
    v->last = p + n;
    v->first = p;
}

typedef struct { const gi_item *p; uint32_t from_len, to_len; } sortrec;          /* the _alloca'd array */
/* YSF_0042c470: longest first */
int32_t ytextsub_cmp(const void *a, const void *b) { return (int32_t)(((const sortrec *)b)->from_len - ((const sortrec *)a)->from_len); }
static int by_len(const void *a, const void *b) { return ytextsub_cmp(a, b); }

/* YSF_0042c480 (Ys VI 0x4486f0, gtables.c text_subst_load: the format there): the pairs in the ini files' vector here */
void ytextsub_load(void)
{
    const ytextsub_refs *g = &g_ytextsub;
    if (!g->dict[0]) return;
    gfile fh = { g->file_vt, INVALID_HANDLE_VALUE, 0, 0, 0 };
    const int32_t r = file_open_read(&fh, g->dict, 0x8000000);                   /* 0x42c4f5 */
    if (r < 0) {
        char msg[0x12c];
        rt_format(msg, 0x12c, r, g->dict, 0);                                    /* 0x42c511 */
        rt_throw(97, ".\\game\\g_tf.cpp", msg);                                  /* 0x42c52e, 0x42c552 */
    }
    const uint32_t size = file_size(&fh);
    uint8_t *const text = malloc(size + 1);                                      /* retail: _alloca */
    file_read(&fh, text, size, NULL);                                            /* 0x42c59a */
    text[size] = 0;
    file_close(&fh);
    gi_items v;
    items_init(&v);                                                              /* 0x42c5d2 */
    items_reserve(&v);                                                           /* 0x42c5e1 */
    char from[100] = { 0 }, to[100] = { 0 };
    unsigned char line[100] = { 0 };
    const uint8_t *p = text;
    for (;;) {
        uint32_t k = 0;
        int8_t c;
        for (;;) {
            c = (int8_t)*p;
            if (c == 0 || c == '\r' || c == '\n') break;
            p++;
            if (str_sjis_lead((uint8_t)c)) {                                     /* the table 0x57ca08 */
                const uint8_t t = *p;
                if (t) {
                    p++;
                    if (k < 0x62) { line[k++] = (uint8_t)c; line[k++] = t; }
                }
            } else if (k < 0x63) {
                line[k++] = (uint8_t)c;
            }
        }
        line[k] = 0;
        from[0] = 0;
        to[0] = 0;
        int32_t ti = 0;
        for (unsigned char *t = g_ytextsub_calls.mbstok(line, (const unsigned char *)g->delim); t;   /* 0x42c699 */
             t = g_ytextsub_calls.mbstok(NULL, (const unsigned char *)g->delim)) {                   /* 0x42c6e2 */
            if (ti == 0) strcpy(from, (const char *)t);
            else if (ti == 1) strcpy(to, (const char *)t);
            else break;
            ti++;
        }
        if (from[0] && from[0] != '#') {
            gi_item t;
            item_make(&t, from, to);                                             /* 0x42c710 → 0x42c360 */
            gi_items_push_back(&v, &t);                                          /* 0x42c721 → 0x42cda0 */
            item_free(&t);                                                       /* 0x42c731 */
        }
        if (c == 0) break;
        int8_t d = (int8_t)*++p;
        while (d == '\r' || d == '\n') d = (int8_t)*++p;
        if (d == 0) break;
        line[0] = 0;
    }
    uint32_t *const pos = (uint32_t *)(void *)(g_ytextsub_calls.getptd() + 0x20);   /* _mbstok's position: into retail's line buffer */
    if (*pos) *pos = *pos - (uint32_t)(uintptr_t)line + (g_ytextsub_esp - 0x7c);
    const int32_t n = (int32_t)(v.last - v.first);
    sortrec *const idx = malloc((n > 0 ? (uint32_t)n : 1u) * sizeof *idx);       /* retail: _alloca */
    uint32_t total = 0;
    for (int32_t i = 0; i < n; i++) {
        idx[i].p = &v.first[i];
        idx[i].from_len = v.first[i].key.size;
        idx[i].to_len = v.first[i].value.size;
        total += idx[i].from_len + idx[i].to_len + 2;
    }
    crt_qsort(idx, (uint32_t)n, 12, by_len);                                     /* 0x42c8c7 */
    char *s = g_sys.new_arr(total);                                              /* 0x42c8d3 */
    g->tab->unk_4 = (uint32_t)(uintptr_t)s;
    g->tab->n = n;
    str_subst *const e = g_sys.new_arr(16 * (uint32_t)n);                        /* 0x42c915 */
    g->tab->rec = e;
    for (int32_t i = 0; i < n; i++) {
        e[i].from_len = (int32_t)idx[i].from_len;
        e[i].to_len = (int32_t)idx[i].to_len;
        e[i].from = s;
        memcpy(s, ms_cstr(&idx[i].p->key), idx[i].from_len + 1);
        s += idx[i].from_len + 1;
        e[i].to = s;
        memcpy(s, ms_cstr(&idx[i].p->value), idx[i].to_len + 1);
        s += idx[i].to_len + 1;
    }
    if (g->tab->n) *g->on = 1;
    items_free(&v);                                                              /* 0x42ca09, 0x42ca1c, 0x42ca42 */
    free(idx);
    free(text);
    file_dtor(&fh);
}
