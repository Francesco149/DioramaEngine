/* gcache.c — the resource cache and the texture loader. See gcache.h (the cache's layout). Integer code only (no x87).
 * The _SECURE_SCL checks (0x4fbf0e) are not ported (gcache.h). */
#ifndef COBJMACROS
#define COBJMACROS
#endif
#include "gcache.h"
#include "strutil.h"
#include <d3dx9tex.h>
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "nnk.h"
#include "rdevice.h"
#include "unpack.h"
#ifdef DE_GAME_YSF
#include "ysf/cache.h"
#include "gmodel.h"
#include "system.h"
/* the model loader and the DDS decoder are ports there: called directly */
#define MODEL_LOAD(r, param) mdl_entry_load((mdl_rc_entry *)(r), (param))
#define IMG_MEM(d, src) mdl_dds_parse((d), (src))
#define IMG_FILE(d, path) mdl_dds_load((d), (path))
#define IMG_TEX_MEM(d, out, info, one, pool, fmt) mdl_dds_texture((d), (out), (mdl_image_info *)(info), (one), (D3DPOOL)(pool), (D3DFORMAT)(fmt))
#define IMG_TEX_FILE IMG_TEX_MEM
#define IMG_FREE_MEM(d) mdl_dds_free(d)
#define IMG_FREE_FILE(d) mdl_dds_free(d)
typedef mdl_dds rc_img_obj;
#else
#define MODEL_LOAD g_rc_calls.model_load
#define IMG_MEM g_rc_calls.img_mem
#define IMG_FILE g_rc_calls.img_file
#define IMG_TEX_MEM g_rc_calls.img_tex_mem
#define IMG_TEX_FILE g_rc_calls.img_tex_file
#define IMG_FREE_MEM g_rc_calls.img_free_mem
#define IMG_FREE_FILE g_rc_calls.img_free_file
typedef rc_img rc_img_obj;
#endif

/* ---- the port's own build: the cache's globals and the retail callees ---- */
static rc_list *s_lists;
static uint32_t s_seq[2];
static int32_t s_hr;
rc_refs g_rc = { &s_lists, s_seq, &s_hr };

#ifdef DE_GAME_YSF
rc_calls g_rc_calls;
#else
/* PORT-DEBT(rc-calls, stub, 0x4e7ff0): the model loader (0x4e7ff0 / 0x4e7fc0), the path helper 0x4c3c90 and the image
 * decoders (0x4f1870..0x4f2350) are another draft's; until then models fail (E_FAIL), the path variants are the name itself
 * and every texture goes through D3DX */
static int32_t no_model(rc_rec *r, const void *p) { (void)r; (void)p; return (int32_t)0x80004005; }
static void no_model_free(rc_rec *r) { (void)r; }
static void too_long(void) { abort(); }
static void *op_new(uint32_t n) { return malloc(n); }
static void op_delete(void *p) { free(p); }
static void path_name(char *buf, const char *fmt, const char *ext, const char *dir) { path_compose(buf, fmt, ext, dir); }   /* 0x4c3c90 */
static unsigned char *mbs_rchr(const unsigned char *s, unsigned int c) { return (unsigned char *)strrchr((const char *)s, (int)c); }
static void *unpack(void *u, const char *name) { return unpack_load((unpack_buf *)u, name); }
static void unpack_free(void *u) { (void)u; /* REVIEW: scene_file_free((unpack_buf *)u) — port scratch state */ }
static int32_t no_img_mem(rc_img *d, const void *s) { (void)d; (void)s; return (int32_t)0x80004005; }
static int32_t no_img_file(rc_img *d, const char *p) { (void)d; (void)p; return (int32_t)0x80004005; }
static int32_t no_img_tex(rc_img *d, IDirect3DTexture9 **o, D3DXIMAGE_INFO *i, int32_t one, uint32_t pool, uint32_t fmt)
{
    (void)d; (void)o; (void)i; (void)one; (void)pool; (void)fmt;
    return (int32_t)0x80004005;
}
static void no_img_free(rc_img *d) { (void)d; }
rc_calls g_rc_calls = { no_model, no_model_free, too_long, op_new, op_delete,
                        path_name, path_name, path_name, path_name, path_name, path_name, mbs_rchr,
                        unpack, unpack_free, no_img_mem, no_img_tex, D3DXCreateTextureFromFileInMemoryEx, no_img_free,
                        unpack_free, no_img_file, no_img_tex, D3DXCreateTextureFromFileExA, no_img_free };
#endif

/* ---- the element helpers (136-byte records copied whole, retail's element order) ---- */

/* FUN_004db810 / YSF_00519f00: fill [first, last) with *v (assignment); the end */
rc_rec *rc_fill(rc_rec *first, rc_rec *last, const rc_rec *v)
{
    for (; first != last; first++) memcpy(first, v, sizeof *first);
    return first;
}

/* FUN_004db850 / YSF_00519f80: uninitialized fill — n copies of *v from dst (a NULL slot skipped, as the placement new's test) */
void rc_ufill_n(rc_rec *dst, int32_t n, const rc_rec *v)
{
    for (int32_t i = n; i != 0; i--, dst++)
        if (dst) memcpy(dst, v, sizeof *dst);
}

/* FUN_004dba90 / YSF_00519b70 (stdcall; ECX the vector, unread): _Ufill — 0x4db850, then dst + n */
rc_rec *rc_ufill(rc_rec *dst, int32_t n, const rc_rec *v)
{
    rc_ufill_n(dst, n, v);
    return dst + n;
}

/* FUN_004db670 / YSF_0051a070: uninitialized copy [first, last) → dst (a NULL slot skipped); dst's end */
rc_rec *rc_ucopy(const rc_rec *first, const rc_rec *last, rc_rec *dst)
{
    for (; first != last; first++, dst++)
        if (dst) memcpy(dst, first, sizeof *dst);
    return dst;
}

/* FUN_004dbcb0 / YSF_00519ed0 (stdcall; ECX unread): _Umove — 0x4db670 */
rc_rec *rc_umove(const rc_rec *first, const rc_rec *last, rc_rec *dst) { return rc_ucopy(first, last, dst); }

/* FUN_004db580 / YSF_00519f30: std::copy [first, last) → dst, forward; dst + the count (EAX computed first: the signed / 136 of the span) */
rc_rec *rc_copy(const rc_rec *first, const rc_rec *last, rc_rec *dst)
{
    rc_rec *const end = dst + (int32_t)((const char *)last - (const char *)first) / 136;
    for (const rc_rec *i = first; i != last; i++) memcpy((char *)dst + ((const char *)i - (const char *)first), i, sizeof *i);
    return end;
}

/* FUN_004db310: copy [first, last) backward ending at dst_end; the destination's start */
rc_rec *rc_copy_backward_n(const rc_rec *first, const rc_rec *last, rc_rec *dst_end)
{
    while (last != first) {
        last--;
        dst_end--;
        memcpy(dst_end, last, sizeof *dst_end);
    }
    return dst_end;
}

/* FUN_004db600 / YSF_0051a010: std::copy_backward — 0x4db310; dst_end − the count */
rc_rec *rc_copy_backward(const rc_rec *first, const rc_rec *last, rc_rec *dst_end)
{
    rc_copy_backward_n(first, last, dst_end);
    return dst_end - (int32_t)((const char *)last - (const char *)first) / 136;
}

/* FUN_004db9f0: _Unchecked_move_backward — 0x4db600 */
rc_rec *rc_move_backward(const rc_rec *first, const rc_rec *last, rc_rec *dst_end) { return rc_copy_backward(first, last, dst_end); }

/* FUN_004db510 / YSF_00519bb0: _Allocate — operator new(136 × n) (n 0: new(0)). Its bad_alloc (0xFFFFFFFF / n < 136) is dead here: every
 * caller holds n ≤ max_size 0x1E1E1E1 (0x1E1E1E1 × 136 = 0xFFFFFFF8) — not ported */
rc_rec *rc_alloc(uint32_t n)
{
    return g_rc_calls.op_new(n * 136u);
}

/* FUN_004db6b0 / YSF_00519a70 (thiscall on the iterator): the checked dereference — the pointer (its range check not ported) */
rc_rec *rc_iter_deref(const rc_iter *it) { return it->ptr; }

/* the vector's signed element count of a span (retail: imul 0x78787879, sar 6, + the sign: a signed / 136) */
static inline int32_t span(const void *a, const void *b) { return (int32_t)((const char *)b - (const char *)a) / 136; }

/* ---- the vector ---- */

/* FUN_004dc0f0 / YSF_00519a10 (thiscall on the list, retn 0xc): erase(where) — the tail copied down one record (0x4db580), last − 1;
 * *out = {the list's aux, where} */
rc_iter *rc_erase(rc_list *l, rc_iter *out, rc_aux *aux, rc_rec *where)
{
    (void)aux;                            /* the argument iterator's proxy: only its range check read it */
    rc_copy(where + 1, l->last, where);
    l->last--;
    out->aux = NULL;
    out->ptr = where;
    out->aux = l->aux;
    return out;
}

/* FUN_004dc5b0 / YSF_00519c00 (thiscall on the list, retn 0x10): _Insert_n(where, n, *v). With room: *v copied to a local first (it may
 * live in the vector), then the tail moved up — either the last n records into the uninitialized end and the rest moved
 * backward, or (fewer than n behind where) the tail moved past the gap and the gap's uninitialized part filled — and the
 * gap's assigned part filled. Without room: a new block of cap + cap / 2 (0 when that would pass max_size; at least the new
 * size), *v (not the local) filled at where's offset, then the head and the tail copied around it, the old block freed */
void rc_insert_n(rc_list *l, rc_aux *aux, rc_rec *where, uint32_t n, const rc_rec *v)
{
    (void)aux;
    const uint32_t cap = l->first ? (uint32_t)span(l->first, l->end) : 0u;
    if (n == 0) return;
    rc_rec *const last = l->last;
    const uint32_t size = (uint32_t)span(l->first, last);
    if (RC_MAX_SIZE - size < n) g_rc_calls.too_long();
    const uint32_t want = size + n;
    if (cap < want) {
        uint32_t ncap = (RC_MAX_SIZE - (cap >> 1) >= cap) ? cap + (cap >> 1) : 0u;
        if (ncap < want) ncap = want;
        rc_rec *const p = rc_alloc(ncap);
        const int32_t off = span(l->first, where);
        rc_ufill(p + off, (int32_t)n, v);
        rc_ucopy(l->first, where, p);
        rc_ucopy(where, l->last, p + (off + (int32_t)n));
        rc_rec *const old = l->first;
        const uint32_t cnt = n + (uint32_t)span(old, l->last);
        if (old) g_rc_calls.op_delete(old);
        l->end = p + ncap;
        l->last = p + cnt;
        l->first = p;
        return;
    }
    rc_rec tmp;
    memcpy(&tmp, v, sizeof tmp);
    if ((uint32_t)span(where, last) < n) {
        rc_umove(where, last, where + n);
        rc_ufill(l->last, (int32_t)(n - (uint32_t)span(where, l->last)), &tmp);
        l->last += n;
        rc_fill(where, l->last - n, &tmp);
    } else {
        rc_rec *const mid = last - n;
        l->last = rc_umove(mid, last, last);
        rc_move_backward(where, mid, last);
        rc_fill(where, where + n, &tmp);
    }
}

/* FUN_004dc9f0 / YSF_00519aa0 (thiscall on the list, retn 0x10): insert(where, *v) — where's index taken (0 on an empty vector), one
 * record inserted (0x4dc5b0); *out = {the list's aux, first + the index} */
rc_iter *rc_insert(rc_list *l, rc_iter *out, rc_aux *aux, rc_rec *where, const rc_rec *v)
{
    const int32_t off = span(l->first, l->last) != 0 ? span(l->first, where) : 0;
    rc_insert_n(l, aux, where, 1, v);
    rc_aux *const a = l->aux;
    out->ptr = l->first + off;
    out->aux = a;
    return out;
}

/* FUN_004dcb70 / YSF_00519970 (thiscall on the list, retn 4): push_back — at capacity (unsigned size ≥ cap) through insert at last
 * (0x4dc9f0), else the record constructed at last (0x4db850) and last + 1 */
void rc_push_back(rc_list *l, const rc_rec *v)
{
    rc_rec *const first = l->first;
    const uint32_t cap = first ? (uint32_t)span(first, l->end) : 0u;
    rc_rec *const last = l->last;
    if ((uint32_t)span(first, last) >= cap) {
        rc_iter it;
        rc_insert(l, &it, l->aux, last, v);
        return;
    }
    rc_ufill_n(last, 1, v);
    l->last = last + 1;
}

/* ---- the cache ---- */

static inline rc_list *list_of(int32_t list) { return *g_rc.lists + list; }

/* FUN_004dbef0 / YSF_00519260: a free id in the list — ((list | 0x40) << 24) + seq[list]; while a record holds it: seq + 1 (past 0xFFFFFF:
 * 0) and again. seq is left on the id handed out */
uint32_t rc_new_id(int32_t list)
{
    rc_list *const l = list_of(list);
    const uint32_t hi = (uint32_t)(list | 0x40) << 24;
    for (;;) {
        const uint32_t id = hi + g_rc.seq[list];
        rc_rec *r;
        for (r = l->first; r != l->last; r++)
            if (r->id == id) break;
        if (r == l->last) return id;
        if (++g_rc.seq[list] > 0xFFFFFFu) g_rc.seq[list] = 0;
    }
}

/* FUN_004dc000 / YSF_00519610: the record with this id, in the list its bits 24..29 name; NULL */
rc_rec *rc_find(uint32_t id)
{
    rc_list *const l = list_of((int32_t)(id >> 24 & 0x3f));
    for (rc_rec *r = l->first; r != l->last; r++)
        if (r->id == id) return r;
    return NULL;
}

/* FUN_004dc0c0: the resource of the id's record, if the id is non-zero, of `list` and present; else 0 */
void *rc_res(uint32_t id, int32_t list)
{
    if (id != 0 && list == (int32_t)(id >> 24 & 0x3f)) {
        rc_rec *const r = rc_find(id);
        if (r) return r->res;
    }
    return NULL;
}

/* FUN_004de620 (thiscall): a texture record's texture released (IUnknown::Release, vtable +8) and +4 cleared */
void rc_tex_free(rc_rec *r)
{
    IDirect3DTexture9 *const t = (IDirect3DTexture9 *)r->res;
    if (t) {
        IDirect3DTexture9_Release(t);
        r->res = NULL;
    }
}

/* FUN_004dc450 / YSF_00519540: a reference to `res` dropped in `list` (res 0: nothing). The first record holding it: refs − 1; unless
 * resident (keep 2), at refs ≤ 0 its resource released by type (0 texture 0x4de620, 1 model 0x4e7fc0, else none) and the
 * record erased (0x4dc0f0). Not found: nothing */
void rc_release(void *res, int32_t list)
{
    if (!res) return;
    rc_list *const l = list_of(list);
    for (rc_rec *r = l->first; r != l->last; r++) {
        if (r->res != res) continue;
        r->refs--;
        if (r->keep != 2 && r->refs <= 0) {
#ifdef DE_GAME_YSF
            rc_rec_free(r);
#else
            if (r->type == 0) rc_tex_free(r);
            else if (r->type == 1) g_rc_calls.model_free(r);
#endif
            rc_iter it;
            rc_erase(l, &it, l->aux, r);
        }
        return;
    }
}

/* FUN_004dccd0 / YSF_00519370: a resource by name into list `list` (cdecl: name, the loader's parameters, list, keep). An empty / NULL name:
 * 0. A record of that name (crt_stricmp, first to last): refs + 1, its id. Else a record built on the stack — type = list
 * (byte), keep (byte), refs (keep == 2) + 1, the name (zero-filled 80, then copied byte by byte, unbounded) — loaded by type
 * (0 the texture loader 0x4de6e0, 1 the model loader 0x4e7ff0, else E_FAIL), the HRESULT stored in 0x5e64cc; failed: 0;
 * else a fresh id (0x4dbef0) and the record appended (0x4dcb70): the id */
uint32_t rc_load(const char *name, const void *param, int32_t list, int32_t keep)
{
    if (!name || !*name) return 0;
    rc_list *const l = list_of(list);
    for (rc_rec *r = l->first; r != l->last; r++) {
        if (crt_stricmp(name, r->name) == 0) {
            const rc_iter it = { l->aux, r };
            rc_iter_deref(&it)->refs++;
            return rc_iter_deref(&it)->id;
        }
    }
    rc_rec rec;
    /* quirk #15: retail leaves +0..+7 (until written), +0xA..+0xB and +0x60..+0x87 as stack garbage; rhost zeroes the pad
     * and widens the name's memset to 0x78 — the port zeroes the whole record (REVIEW: +0 / +4 are written before any copy
     * (the loader writes +4 on success, the id after)) */
    memset(&rec, 0, sizeof rec);
    rec.keep = (uint8_t)keep;
    rec.type = (uint8_t)list;
    rec.refs = (keep == 2) + 1;
    {
        char *d = rec.name;               /* REVIEW: retail's copy is unbounded (a name ≥ 80 runs into +0x60..): bounded
                                           * by the record here */
        const char *s = name;
        char *const lim = (char *)&rec + sizeof rec - 1;
        while ((*d = *s) != 0 && d < lim) { d++; s++; }
    }
    int32_t hr = (int32_t)0x80004005;     /* E_FAIL */
    if (rec.type == 0) hr = rc_tex_loader(&rec, (const rc_texparam *)param);
    else if (rec.type == 1) hr = MODEL_LOAD(&rec, param);
    *g_rc.hr = hr;
    if (hr != 0) return 0;
    rec.id = rc_new_id(list);
    rc_push_back(l, &rec);
    return rec.id;
}

/* FUN_004de640 / YSF_0051f570: an image's texture (cdecl: name, format, mips, keep, info out or NULL, pool) — the parameters {0, 0, mips,
 * 0, format, pool, 0, 0} into list 0 (0x4dccd0); loaded: the record's info (28 bytes, +0x60) copied out, the texture
 * (0x4dc0c0); else 0 */
IDirect3DTexture9 *rc_tex_load(const char *name, uint32_t format, uint32_t mips, int32_t keep, rc_texinfo *info, uint32_t pool)
{
    rc_texparam p;
    p.mips = mips;
    p.pool = pool;
    p.format = format;
    p.unk_18 = 0;
    p.unk_1a = 0;
    p.unk_00 = 0;
    p.unk_04 = 0;
    p.usage = 0;
    const uint32_t id = rc_load(name, &p, 0, keep);
    if (id == 0) return NULL;
    if (info) memcpy(info, &rc_find(id)->info, sizeof *info);
    return (IDirect3DTexture9 *)rc_res(id, 0);
}

/* FUN_004de6e0 / YSF_0051eea0 (thiscall on the record, retn 4): a texture record's texture from its name. Mips = p->mips (1 with
 * renderer.Mipmap off); the info (+0x60..+0x7B) zeroed. The file: with LowResoTexture the low-res variants first, then the
 * normal ones — each "<dir>\<prefix><file>" (0x4c3c90: "l\\" / "h\\"; with CompressedTexture "…_c_" first), its packed
 * "….z" (0x4c36d0) before it, the first the VFS has (0x4d36e0) wins; none: "<name>.z", then the name itself. A ".z": unpacked
 * (0x4c1f00; absent: 0x80FF0009), decoded (0x4f18e0) and made a texture (0x4f1bd0), else D3DX from memory; otherwise the
 * decoder over the file (0x4f2350 / 0x4f1bd0), else D3DX from the file. D3DX: −1 sizes, the mips, p->usage, the format (0
 * with tex32x), p->pool, filters −1, no colour key. Made: level 0's description and the level count into the info, the
 * image's size (D3DX's / the decoder's) into +0x78. The HRESULT */
int32_t rc_tex_loader(rc_rec *r, const rc_texparam *p)
{
    uint32_t mips = p->mips;
    if (!g_rd->cfg.mipmap) mips = 1;
    memset(&r->info, 0, sizeof r->info);
    D3DXIMAGE_INFO ii;
    memset(&ii, 0, sizeof ii);
    char s[260], b[260];
    const char *const nm = r->name;
    nnk_vfs *v;
#define FIND(x) (v = *g_nnk, nnk_find(v, (x)) != NULL)
    if (g_rd->cfg.lowreso_tex) {
        if (g_rd->cfg.compressed_tex) {
            g_rc_calls.path_l_c(s, nm, NULL, "l\\_c_");
            path_z(b, s);
            if (FIND(b)) { strcpy(s, b); goto found; }                   /* 0x4de7c6 */
            if (FIND(s)) goto found;                                    /* 0x4de7e1 */
            g_rc_calls.path_l2(s, nm, NULL, "l\\");
            path_z(b, s);
            if (FIND(b)) { strcpy(s, b); goto found; }                   /* 0x4de828 */
        } else {
            g_rc_calls.path_l(s, nm, NULL, "l\\");
            path_z(b, s);
            if (FIND(b)) { strcpy(s, b); goto found; }                   /* 0x4de8b5 */
        }
        if (FIND(s)) goto found;                                        /* 0x4de8d0 */
    }
    if (g_rd->cfg.compressed_tex) {
        g_rc_calls.path_h_c(s, nm, NULL, "h\\_c_");
        path_z(b, s);
        if (FIND(b)) { strcpy(s, b); goto found; }                       /* 0x4de927 */
        if (FIND(s)) goto found;                                        /* 0x4de942 */
        g_rc_calls.path_h2(s, nm, NULL, "h\\");
        path_z(b, s);
        if (FIND(b)) { strcpy(s, b); goto found; }                       /* 0x4de989 */
    } else {
        g_rc_calls.path_h(s, nm, NULL, "h\\");
        path_z(b, s);
        if (FIND(b)) { strcpy(s, b); goto found; }                       /* 0x4dea32 */
    }
    if (FIND(s)) goto found;                                            /* 0x4dea49 */
    path_z(s, nm);                                                      /* 0x4dea5b */
    if (!FIND(s)) strcpy(s, nm);                                        /* 0x4dea71 */
#undef FIND
found:;
    const uint32_t fmt = g_rd->tex32x ? 0u : p->format;
    IDirect3DTexture9 **const out = (IDirect3DTexture9 **)&r->res;
    int32_t hr;
    const unsigned char *const dot = g_rc_calls.mbsrchr((const unsigned char *)s, '.');
    if (dot && crt_stricmp((const char *)dot + 1, "z") == 0) {
        unpack_buf u = { NULL, 0 };
        void *const data = g_rc_calls.unpack(&u, s);
        if (!data) {
#ifdef DE_GAME_YSF
            scratch_give(u.data);                                       /* 0x401d60, inlined */
#else
            g_rc_calls.unpack_free0(&u);
#endif
            return (int32_t)0x80FF0009;
        }
        rc_img_obj d;
        memset(&d, 0, sizeof d);
        if (IMG_MEM(&d, data) < 0 ||
            (hr = IMG_TEX_MEM(&d, out, &ii, mips == 1, p->pool, p->format)) < 0)
            hr = g_rc_calls.d3dx_mem(g_rd->dev, data, u.size, (UINT)-1, (UINT)-1, mips, p->usage, (D3DFORMAT)fmt,
                                     (D3DPOOL)p->pool, (DWORD)-1, (DWORD)-1, 0, &ii, NULL, out);
        IMG_FREE_MEM(&d);
#ifdef DE_GAME_YSF
        scratch_give(u.data);                                       /* 0x401d60, inlined */
#else
        g_rc_calls.unpack_free(&u);
#endif
    } else {
        rc_img_obj d;
        memset(&d, 0, sizeof d);
        if (IMG_FILE(&d, s) < 0 ||
            (hr = IMG_TEX_FILE(&d, out, &ii, mips == 1, p->pool, p->format)) < 0)
            hr = g_rc_calls.d3dx_file(g_rd->dev, s, (UINT)-1, (UINT)-1, mips, p->usage, (D3DFORMAT)fmt, (D3DPOOL)p->pool,
                                      (DWORD)-1, (DWORD)-1, 0, &ii, NULL, out);
        IMG_FREE_FILE(&d);
    }
    if (hr >= 0) {
        D3DSURFACE_DESC desc;
        hr = IDirect3DTexture9_GetLevelDesc(*out, 0, &desc);             /* vtable +0x44 */
        if (hr >= 0) {
            r->info.width = desc.Width;
            r->info.height = desc.Height;
            r->info.levels = IDirect3DTexture9_GetLevelCount(*out);    /* vtable +0x34 */
            r->info.usage = desc.Usage;
            r->info.format = (uint32_t)desc.Format;
            r->info.pool = (uint32_t)desc.Pool;
            r->info.img_w = (uint16_t)ii.Width;
            r->info.img_h = (uint16_t)ii.Height;
        }
    }
    return hr;
}
