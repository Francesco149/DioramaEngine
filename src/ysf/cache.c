/* ysf/cache.c — see ysf/cache.h. (The _SECURE_SCL checks 0x53226a not ported: gcache.h) */
#include "ysf/cache.h"
#include "sysapi.h"
#include "gboot.h"

rcy_calls g_rcy_calls;

static void tex_free(rc_rec *r)
{
    IUnknown *const t = r->res;
    if (!t) return;
    t->lpVtbl->Release(t);
    r->res = NULL;
}
static void model_free(rc_rec *r, void (*fin)(void *))
{
    void *const m = r->res;
    if (!m) return;
    fin(m);
    g_rcy_calls.aligned_free(m);
    r->res = NULL;
}

/* YSF_005196d0 (ESI the record): the resource released by its type: 0 a texture, 1 a model, else nothing */
void rc_rec_free(rc_rec *r)
{
    if (r->type == 0) tex_free(r);
    else if (r->type == 1) model_free(r, g_rcy_calls.mdl_free);
}

/* YSF_00518d90 (Ys VI: 0x4dc880): both lists emptied, 1 then 0; the vectors destroyed (the last first), the array deleted */
void rc_quit(void)
{
    if (!*g_rc.lists) return;
    for (int32_t i = 1; i >= 0; i--) rc_empty(i);
    rc_list *const l = *g_rc.lists;
    if (!l) return;
    int32_t *const blk = (int32_t *)(void *)l - 1;          /* the count, then the vectors */
    for (int32_t i = *blk - 1; i >= 0; i--) rc_list_dtor(&l[i]);
    g_sys.delete_arr(blk);
    *(rc_list **)g_rc.lists = NULL;
}

/* YSF_00518df0 (EAX the list; Ys VI: 0x4dc160): erase(begin()) until it is empty, each record's resource released */
void rc_empty(int32_t list)
{
    if (!*g_rc.lists) return;
    rc_list *const l = *g_rc.lists + list;
    rc_rec *const r = l->first;
    while (r != l->last) {
        if (r->type == 0) tex_free(r);
        else if (r->type == 1) model_free(r, g_rcy_calls.mdl_free_empty);
        for (rc_rec *s = r + 1, *const end = l->last; s != end; s++) s[-1] = *s;
        l->last--;
    }
}

/* YSF_00518ef0 (Ys VI: 0x4dc250): list 1 then 0 — each resident record (keep 2) with refs ≤ 1 released and erased */
void rc_purge_resident(void)
{
    if (!*g_rc.lists) return;
    for (int32_t i = 1; i >= 0; i--) {
        rc_list *const l = *g_rc.lists + i;
        rc_rec *r = l->first;
        while (r != l->last) {
            if (r->keep != 2 || r->refs > 1) { r++; continue; }
            if (r->type == 0) tex_free(r);
            else if (r->type == 1) model_free(r, g_rcy_calls.mdl_free_purge);
            for (rc_rec *s = r + 1, *const end = l->last; s != end; s++) s[-1] = *s;
            l->last--;
        }
    }
}

/* YSF_00519080 (Ys VI: 0x4dbd60 + 0x4ded60): after a device reset, list 0 then 1 — a texture record of the default pool with no
 * texture loaded again with its own info as the parameters, AddRef'd up to its references */
void rc_restore_all(void)
{
    if (!*g_rc.lists) return;
    for (int32_t i = 0; i < 2; i++) {
        rc_list *const l = *g_rc.lists + i;
        for (rc_rec *r = l->first; r != l->last; r++) {
            if (r->type != 0 || r->res || r->info.pool) continue;
            if (g_rcy_calls.restore_tex(r, (const rc_texparam *)(const void *)&r->info) < 0) continue;
            for (int32_t k = 1; k < r->refs; k++) {
                IUnknown *const u = r->res;
                u->lpVtbl->AddRef(u);
            }
        }
    }
}

/* YSF_00519180 (Ys VI: 0x4dbe30 + 0x4de5f0): before it, list 1 then 0 — a default-pool texture Released until its count is 0 */
void rc_lose_all(void)
{
    if (!*g_rc.lists) return;
    for (int32_t i = 1; i >= 0; i--) {
        rc_list *const l = *g_rc.lists + i;
        for (rc_rec *r = l->first; r != l->last; r++) {
            if (r->type != 0 || !r->res || r->info.pool) continue;
            IUnknown *u;
            do u = r->res; while (u->lpVtbl->Release(u));
            r->res = NULL;
        }
    }
}

/* YSF_00519790 (thiscall; Ys VI: 0x4dbba0): the vector's destructor */
void rc_list_dtor(rc_list *l)
{
    if (l->first) g_gboot_calls.rc_delete(l->first);
    l->first = l->last = l->end = NULL;
    g_gboot_calls.rc_delete(l->aux);
}

/* YSF_00519930 / YSF_00519950 (ESI out, EDI the vector): begin() / end() */
rc_iter *rc_begin(rc_iter *out, const rc_list *l)
{
    rc_rec *const p = l->first;
    out->aux = l->aux;
    out->ptr = p;
    return out;
}
rc_iter *rc_end(rc_iter *out, const rc_list *l)
{
    rc_rec *const p = l->last;
    out->aux = l->aux;
    out->ptr = p;
    return out;
}

/* YSF_0051a160 (thiscall; Ys VI: 0x4d8ec0): a triangle list's constructor (+8: the FVF, 0x24741) */
void rc_tl_ctor(uint32_t *t)
{
    t[0] = t[1] = 0;
    t[2] = 0x24741u;
    t[3] = t[4] = 0;
}

/* YSF_0051a180 (thiscall; Ys VI: 0x4f12b0): its block deleted, the count 0 */
void rc_tl_free(uint32_t *t)
{
    if (t[0]) {
        g_sys.delete_arr((void *)(uintptr_t)t[0]);
        t[0] = 0;
    }
    t[4] = 0;
}
