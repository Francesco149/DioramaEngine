/* gmodel.c — the model loader (.ymo) and the DDS decoder. See gmodel.h. Heap blocks retail also sees go through
 * g_sys.new_arr / delete_arr (rhost: retail's CRT new[] / delete[]); every new[] count retail computes with `mul; seto`
 * saturates to 0xFFFFFFFF here too (sat()), the few it computes with a plain shift / imul wrap (noted). x87: the only
 * float arithmetic is 0x4e6b60's centroids (each sum stored as a float, × (double)(1/3f) kept in st, stored as a float). */
#include "gmodel.h"
#include <string.h>
#include "crt.h"
#include "gfile.h"
#include "mbcs.h"
#include "nnk.h"
#include "rdevice.h"
#include "sysapi.h"
#include "gscr_xx.h"
#include "system.h"

#define DEV (g_rd->dev)

static void *new_arr(uint32_t n) { return g_sys.new_arr(n); }
static void delete_arr(void *p) { g_sys.delete_arr(p); }
static uint32_t sat(uint64_t n) { return (n >> 32) ? 0xffffffffu : (uint32_t)n; }      /* mul; seto; neg; or */
static uint32_t sat4(uint64_t n) { const uint32_t s = sat(n); return s > 0xfffffffbu ? 0xffffffffu : s + 4u; }   /* add 4;
                                           * setb; neg; or (the eh-vector block's count dword) */
static inline float wf32(long double x) { volatile float v = (float)x; return v; }
static void cpy_str(char *d, const char *s) { while ((*d++ = *s++) != 0) {} }   /* the inline byte loop (unbounded) */

/* FUN_004e6400 / YSF_00524290 (thiscall on the context, retn 8): a material's three textures — each named slot (+0x94 + 80 k, first byte
 * non-zero) loaded from dir (NULL: "") + the name when it starts with '.', else + its part after the last '\' (_mbsrchr), as
 * the texture kind (0x4de640 (path, 0x19, 0, the context's +0x1CC, NULL, 1)) into +0x88 [k]. An empty slot keeps the file's
 * dword. EAX 0 */
int32_t mdl_mat_textures(mdl_ctx *c, rmaterial *m, const char *dir)
{
    uint32_t *tex = &m->tex_a;
    const char *name = (const char *)m + 0x94;
    for (int32_t k = 3; k != 0; k--, tex++, name += 80) {
        const char first = name[0];
        if (!first) continue;
        char path[260];
        path[0] = 0;
        if (dir) cpy_str(path, dir);
        const char *src = name;
        if (first != '.') {
            const unsigned char *bs = mbcs_rchr((const unsigned char *)name, 0x5c);
            src = bs ? (const char *)bs + 1 : name;
        }
        memcpy(path + strlen(path), src, strlen(src) + 1);     /* the rep movs of strlen + 1 bytes after the end */
        *tex = (__typeof__(*tex))rc_tex_load(path, 0x19, 0, c->life, NULL, 1);
    }
    return 0;
}

/* FUN_004e6520 / YSF_00524a70 (stdcall, retn 8; the caller's ECX unread): a node's 240-byte file record at *p (*p += 240): +0x30 the
 * matrix into +0x80 (local), +0x70 the one into +0x00, +0xB0 the base translation (+0xC0), the names (+0x00 own → +0x140,
 * +0x08 child → +0x148, +0x10 next → +0x150, +0x18 parent → +0x158, +0x20 model → +0x160; strcpy each), +0xBC the scale
 * into +0xD8 and +0xCC, +0xC8 the translation into +0xF0 and +0xE4, +0xD4 the rotation into +0x10C and +0xFC (dword
 * moves). EAX 0 */
int32_t mdl_read_node(const uint8_t **p, rnode *n)
{
    const uint8_t *s = *p;
    uint8_t *d = (uint8_t *)n;
    *p = s + 0xf0;
    memcpy(d + 0x80, s + 0x30, 0x40);
    memcpy(d + 0x00, s + 0x70, 0x40);
    memcpy(d + 0xc0, s + 0xb0, 12);
    cpy_str((char *)d + 0x140, (const char *)s);
    cpy_str((char *)d + 0x148, (const char *)s + 0x08);
    cpy_str((char *)d + 0x150, (const char *)s + 0x10);
    cpy_str((char *)d + 0x158, (const char *)s + 0x18);
    cpy_str((char *)d + 0x160, (const char *)s + 0x20);
    memcpy(d + 0xd8, s + 0xbc, 12);
    memcpy(d + 0xcc, s + 0xbc, 12);
    memcpy(d + 0xf0, s + 0xc8, 12);
    memcpy(d + 0xe4, s + 0xc8, 12);
    memcpy(d + 0x10c, s + 0xd4, 16);
    memcpy(d + 0xfc, s + 0xd4, 16);
    return 0;
}

/* FUN_004e6760 / YSF_00525900 (thiscall, retn 4): the model named name (+0x74, strcmp); NULL: none */
mdl_model *mdl_model_by_name(const mdl_ctx *c, const char *name)
{
    const uint32_t n = c->nmodels;
    if (!n) return 0;
    mdl_model *ms = c->models;
    for (uint32_t i = 0; i < n; i++)
        if (!strcmp(ms[i].name, name)) return &ms[i];
    return 0;
}

/* FUN_004e6870 / YSF_00525a00 (thiscall): every material's render-mode bits (+0x08) |= 0x100000 (unsigned count). EAX: the last
 * material's &mode (none: unset) — read by no caller */
void mdl_mats_flag(mdl_ctx *c)
{
    for (uint32_t i = 0; i < c->nmat; i++) c->mats[i].mode |= 0x100000u;
}

/* FUN_004e68f0 / YSF_00523df0 (thiscall): a node zeroed (0x170), its three matrices (+0x00, +0x40 world, +0x80 local) identity, the
 * scale and the blend scale (+0xCC, +0xD8) 1, the rotations' w (+0x108 rot, +0x118 blend_rot, +0x128 rot_ex) 1. EAX: 1.0f's
 * bits — read by no caller */
void mdl_node_init(rnode *n)
{
    float *f = (float *)n;
    memset(n, 0, 0x170);
    for (int b = 0; b < 48; b += 16)
        for (int k = 0; k < 16; k++) f[b + k] = (k % 5 == 0) ? 1.0f : 0.0f;
    for (int k = 0; k < 3; k++) { n->scale[k] = 1.0f; n->blend_scale[k] = 1.0f; }
    n->rot[3] = 1.0f;
    n->blend_rot[3] = 1.0f;
    n->rot_ex[3] = 1.0f;
}

/* FUN_004e6b00 / YSF_00524e50 (thiscall, retn 8): an attachment point's 52-byte record at *p (*p += 52): +0x08..+0x10 into +0x0C..+0x14
 * (dwords), +0x14 / +0x18 / +0x1C into +0x18 / +0x1C (pull) / +0x20 (on) (floats: fld / fstp — an SNaN would come out
 * quiet), +0x20 into +0x24, the name (+0x00) into +0x28 (strcpy), its node (0x4e67d0) into +0x30. +0x00..+0x0B (pos) not
 * written: the block is a plain new[] (uninitialised until 0x4e3c30 places it). EAX 0 */
int32_t mdl_read_point(mdl_ctx *c, const uint8_t **p, ranim_pt *pt)
{
    const uint8_t *s = *p;
    uint8_t *d = (uint8_t *)pt;
    float f;
    *p = s + 0x34;
    memcpy(d + 0x0c, s + 0x08, 12);
    memcpy(&f, s + 0x14, 4); f = wf32(f); memcpy(d + 0x18, &f, 4);
    memcpy(&f, s + 0x1c, 4); f = wf32(f); memcpy(d + 0x20, &f, 4);
    memcpy(&f, s + 0x18, 4); f = wf32(f); memcpy(d + 0x1c, &f, 4);
    memcpy(d + 0x24, s + 0x20, 4);
    cpy_str((char *)d + 0x28, (const char *)s);
    pt->node = model_node(c, (const char *)d + 0x28);
    return 0;
}

/* a buffer's bytes into a locked D3D buffer (Lock(0, n, &p, 0); copied; Unlock — a failed lock: nothing) */
static void vb_fill(IDirect3DVertexBuffer9 *vb, const void *src, uint32_t n)
{
    void *lock = 0;
    if (IDirect3DVertexBuffer9_Lock(vb, 0, n, &lock, 0) >= 0) {
        memcpy(lock, src, n);
        IDirect3DVertexBuffer9_Unlock(vb);
    }
}
static void ib_fill(IDirect3DIndexBuffer9 *ib, const void *src, uint32_t n)
{
    void *lock = 0;
    if (IDirect3DIndexBuffer9_Lock(ib, 0, n, &lock, 0) >= 0) {
        memcpy(lock, src, n);
        IDirect3DIndexBuffer9_Unlock(ib);
    }
}

/* new[] of n 32-byte entries (saturated), zeroed when the block came (`add n, −1; js`: n > 0x80000000 skips it), then the
 * file's n × 32 bytes over it */
static void *read_entries(const uint8_t **p, uint32_t n)
{
    uint8_t *b = new_arr(sat((uint64_t)n * 32u));
    if (b && (int32_t)(n - 1u) >= 0) memset(b, 0, n << 5);
    memcpy(b, *p, n << 5);
    *p += n << 5;
    return b;
}

/* a triangle's vertex k position (the stream's first 12 bytes) */
static const float *vpos(const uint8_t *base, uint32_t stride, uint16_t k) { return (const float *)(base + (uint32_t)k * stride); }

/* FUN_004e6b60 / YSF_00524eb0 (thiscall, retn 0xc; the third argument — the caller's &p again — unread): a model's record at *p. Its
 * 96-byte header (*p += 96): +0x00..+0x24 into the same (bound), +0x40 nsub, +0x44 nvb, +0x48 nib, +0x4C nbones, +0x50
 * vs_base, +0x54 nbone_names (dword moves), alpha 1, the name (+0x58) into +0x74. With bone names: bone_nodes new[]
 * zeroed (4 n, saturated), the names (8 n, a plain shift) copied, each name's node (0x4e67d0; signed count) when found.
 * The submeshes (32 each, saturated), each followed by its nbones dwords (+0x14, saturated new[]). Usage 8
 * (D3DUSAGE_WRITEONLY) with context flag 1, | 0x10 (software processing) with pool 2 (system memory) under software vertex
 * processing (0x5da318), else pool 1 (managed). The vertex streams (32 each): each with a count a buffer of count × stride
 * (CreateVertexBuffer(len, usage, fvf, pool, &vb, NULL); failed: nothing read); with context flag 2 the bytes kept (+0x14,
 * new[] len) and copied in from there, else straight from the file; *p += len. The index buffers likewise (format at +8,
 * flag 4), then with flag 8 and both the index copy and the SAME-NUMBERED vertex stream's copy (+0x14): each triangle's
 * centroid (count / 3 of them, +0x18, 12 each saturated). Then the kind (+0x58). EAX 0 on every path */
int32_t mdl_read_model(mdl_ctx *c, const uint8_t **p, mdl_model *m, const uint8_t **unused)
{
    const uint8_t *h = *p;
    *p = h + 0x60;
    memcpy(m->bound, h, 0x28);
    memcpy(&m->nsub, h + 0x40, 4);
    memcpy(&m->nbones, h + 0x4c, 4);
    memcpy(&m->vs_base, h + 0x50, 4);
    memcpy(&m->nbone_names, h + 0x54, 4);
    memcpy(&m->nvb, h + 0x44, 4);
    m->alpha = 1.0f;
    memcpy(&m->nib, h + 0x48, 4);
    cpy_str(m->name, (const char *)h + 0x58);

    if (m->nbone_names) {
        m->bone_nodes = new_arr(sat((uint64_t)(uint32_t)m->nbone_names * 4u));
        memset(m->bone_nodes, 0, (uint32_t)m->nbone_names * 4u);
        const uint32_t nb = (uint32_t)m->nbone_names * 8u;   /* add ×3: no saturation */
        m->bone_names = new_arr(nb);
        memcpy(m->bone_names, *p, nb);
        *p += nb;
        for (int32_t i = 0; i < m->nbone_names; i++) {
            rnode *nd = model_node(c, m->bone_names[i]);
            if (nd) m->bone_nodes[i] = nd;
        }
    }

    if (m->nsub) {
        m->subs = new_arr(sat((uint64_t)m->nsub * 32u));
        for (uint32_t i = 0; i < m->nsub; i++) {
            memcpy(&m->subs[i], *p, 32);
            *p += 32;
            if (m->nbones) {
                int32_t *b = new_arr(sat((uint64_t)m->nbones * 4u));
                m->subs[i].bones = b;
                memcpy(b, *p, m->nbones * 4u);
                *p += m->nbones * 4u;
            }
        }
    }

    D3DPOOL pool = D3DPOOL_MANAGED;
    DWORD usage = (c->flags & 1) ? D3DUSAGE_WRITEONLY : 0;
    if (g_rd->swvp) {
        usage |= D3DUSAGE_SOFTWAREPROCESSING;
        pool = D3DPOOL_SYSTEMMEM;
    }

    if (m->nvb) {
        m->vbs = read_entries(p, m->nvb);
        for (uint32_t i = 0; i < m->nvb; i++) {
            mdl_vbuf *v = &m->vbs[i];
            if (!v->count) continue;
            const uint32_t len = v->stride * v->count;
            if (IDirect3DDevice9_CreateVertexBuffer(DEV, len, usage, v->fvf, pool, &v->vb, NULL) < 0) continue;
            if (c->flags & 2) {
                v->sys = new_arr(len);
                memcpy(v->sys, *p, len);
                vb_fill(v->vb, v->sys, len);
            } else {
                vb_fill(v->vb, *p, len);
            }
            *p += len;
        }
    }

    if (m->nib) {
        m->ibs = read_entries(p, m->nib);
        for (uint32_t i = 0; i < m->nib; i++) {
            mdl_ibuf *x = &m->ibs[i];
            if (!x->count) continue;
            const uint32_t len = x->stride * x->count;
            if (IDirect3DDevice9_CreateIndexBuffer(DEV, len, usage, (D3DFORMAT)x->format, pool, &x->ib, NULL) < 0) continue;
            if (c->flags & 4) {
                x->sys = new_arr(len);
                memcpy(x->sys, *p, len);
                ib_fill(x->ib, x->sys, len);
            } else {
                ib_fill(x->ib, *p, len);
            }
            *p += len;
            /* REVIEW: vbs[i] — the index buffer's own number into the vertex streams (retail's [ebx + vbs] with ebx = i · 32);
             * nvb < nib would read past the streams */
            if (!(c->flags & 8) || !m->vbs[i].sys || !x->sys) continue;
            const uint32_t ntri = x->count / 3u;
            x->centroids = new_arr(sat((uint64_t)ntri * 12u));
            const uint8_t *base = m->vbs[i].sys;
            const uint32_t stride = m->vbs[i].stride;
            const long double third = (double)0x1.555556p-2f;   /* .rdata 0x52f920 (double) (1/3f), held in st(1) */
            for (uint32_t t = 0; t < ntri; t++) {
                const uint16_t *tri = x->sys + 3u * t;
                const float *v0 = vpos(base, stride, tri[0]), *v1 = vpos(base, stride, tri[1]), *v2 = vpos(base, stride, tri[2]);
                const float sx = wf32((long double)v1[0] + v0[0]);
                const float sy = wf32((long double)v1[1] + v0[1]);
                const float sz = wf32((long double)v1[2] + v0[2]);
                const float tx = wf32((long double)v2[0] + sx);
                const float ty = wf32((long double)v2[1] + sy);
                const float tz = wf32((long double)v2[2] + sz);
                x->centroids[t][0] = wf32(tx * third);
                x->centroids[t][1] = wf32(ty * third);
                x->centroids[t][2] = wf32(tz * third);
            }
        }
    }

    if (m->nbone_names) {
        m->kind = 0x6a;
        return 0;
    }
    m->kind = 0;                          /* (a float 0.0 store) */
    if (m->vbs) {
        switch (m->vbs[0].fvf) {
        case 0x152: m->kind = 0x49; break;
        case 0x42: m->kind = 1; break;
        case 0x142: m->kind = 0x11; break;
        case 0x1c2: m->kind = 3; break;
        case 0x1d2: m->kind = 0x1a; break;
        default: break;
        }
    }
    return 0;
}

/* FUN_004e7590 (thiscall): the context zeroed (0x1F0); EAX it */
mdl_ctx *mdl_ctx_init(mdl_ctx *c)
{
    memset(c, 0, 0x1f0);
    return c;
}

/* FUN_004e75b0 / YSF_00523f90 (thiscall): everything the parse made freed — the motions (delete[]), the models (each destroyed last first
 * by 0x4e62a0, then the block from its count dword), the nodes (_aligned_free, NULL too), the tracks (0x4e6170 each, last
 * first; the block), the points; the materials' textures (last material first, slot 2..0: a named slot's non-zero texture
 * released, 0x4dc450 (tex, 0), and zeroed; signed count) and the materials; then the context zeroed. EAX it (memset's) */
mdl_ctx *mdl_ctx_free(mdl_ctx *c)
{
    const mdl_calls *k = &g_mdl_calls;
    if (c->seqs) {
        delete_arr(c->seqs);
        c->seqs = 0;
    }
    if (c->models) {
        uint32_t *blk = (uint32_t *)c->models - 1;
#ifdef DE_GAME_YSF
        for (uint32_t i = blk[0]; i-- > 0;) mdl_model_dtor(&c->models[i]);     /* the iterator over 0x523de0 */
#else
        k->model_dtor(c->models, blk[0]);              /* the eh vector iterator: last to first */
#endif
        delete_arr(blk);
        c->models = 0;
    }
    k->nodes_free(c->nodes);
    c->nodes = 0;
    if (c->tracks) {
        uint32_t *blk = (uint32_t *)c->tracks - 1;
#ifdef DE_GAME_YSF
        for (uint32_t i = blk[0]; i-- > 0;) mdl_track_dtor(&c->tracks[i]);
#else
        k->track_dtor(c->tracks, blk[0]);
#endif
        delete_arr(blk);
        c->tracks = 0;
    }
    if (c->pts) {
        delete_arr(c->pts);
        c->pts = 0;
    }
    if (c->mats) {
        for (int32_t i = (int32_t)c->nmat - 1; i >= 0; i--) {
            for (int32_t j = 2; j >= 0; j--) {
                rmaterial *m = &c->mats[i];
                uint32_t *tex = &m->tex_a + j;
                if (((const char *)m)[0x94 + 80 * j] && *tex) {
                    rc_release((void *)*tex, 0);
                    *tex = 0;
                }
            }
        }
        if (c->mats) {
            delete_arr(c->mats);
            c->mats = 0;
        }
    }
    return memset(c, 0, 0x1f0);
}

/* FUN_004e7900 (a jmp to 0x4e75b0) */
mdl_ctx *mdl_ctx_free_fwd(mdl_ctx *c) { return mdl_ctx_free(c); }

/* FUN_004e7750 / YSF_00524c30 (thiscall, retn 8): an animation track's 28-byte record at *p (*p += 28): the name (strcpy into +0x00),
 * +0x08..+0x18 the key counts, the node by the name (0x4e67d0) into +0x1C. Matrix keys: 80 each, 16-aligned (+0x30);
 * else combined keys: 44 each (+0x20); else scale keys 16 each (+0x24), rotation keys 20 each (+0x2C), translation keys
 * 16 each (+0x28), in that file order (each new[] saturated). EAX 0 */
int32_t mdl_read_track(mdl_ctx *c, const uint8_t **p, ranim_track *t)
{
    const uint8_t *s = *p;
    *p = s + 0x1c;
    cpy_str((char *)t, (const char *)s);
    memcpy(&t->nkeys, s + 0x08, 4);
    memcpy(&t->nscale, s + 0x0c, 4);
    memcpy(&t->nrot, s + 0x10, 4);
    memcpy(&t->npos, s + 0x14, 4);
    memcpy(&t->nmat, s + 0x18, 4);
    t->node = model_node(c, (const char *)t);
    const uint32_t nm = (uint32_t)t->nmat;
    if (nm) {
        void *b = g_mdl_calls.mkeys_alloc(sat((uint64_t)nm * 80u), 16);
        t->mat_keys = b;
        memcpy(b, *p, (uint32_t)t->nmat * 80u);
        *p += (uint32_t)t->nmat * 80u;
        return 0;
    }
    if (t->nkeys) {
        void *b = new_arr(sat((uint64_t)(uint32_t)t->nkeys * 44u));
        t->keys = b;
        memcpy(b, *p, (uint32_t)t->nkeys * 44u);
        *p += (uint32_t)t->nkeys * 44u;
        return 0;
    }
    if (t->nscale) {
        void *b = new_arr(sat((uint64_t)(uint32_t)t->nscale * 16u));
        t->scale_keys = b;
        memcpy(b, *p, (uint32_t)t->nscale * 16u);
        *p += (uint32_t)t->nscale * 16u;
    }
    if (t->nrot) {
        void *b = new_arr(sat((uint64_t)(uint32_t)t->nrot * 20u));
        t->rot_keys = b;
        memcpy(b, *p, (uint32_t)t->nrot * 20u);
        *p += (uint32_t)t->nrot * 20u;
    }
    if (t->npos) {
        void *b = new_arr(sat((uint64_t)(uint32_t)t->npos * 16u));
        t->pos_keys = b;
        memcpy(b, *p, (uint32_t)t->npos * 16u);
        *p += (uint32_t)t->npos * 16u;
    }
    return 0;
}

/* FUN_004e7910 / YSF_00524680 (thiscall, retn 0xc): the model image parsed into the context — the old one freed (0x4e75b0), +0x1CC life,
 * the 0x170-byte header copied to +0x40 (before the checks: a bad image leaves it there); magic "YMO\0" (else 0x80FF0001)
 * and version 9 (else 0x80FF0003); alpha 1, +0x1C8 flags; the motions (64 each), the materials (0x184 each: new[]
 * saturated, the file's bytes), the nodes (0x170 each, _aligned_malloc 16 — imul, no saturation; constructed, then read),
 * the models (an eh-vector block: count dword + 0x80 each, zeroed by 0x4e68c0; NULL block: models NULL, the reads go on),
 * the tracks (likewise, 0x34 each, 0x4e6150 zeroing), the points (0x34 each, plain new[]); with header flag bit 0 the wave
 * pair (two floats, fld / fstp; the pointer not advanced); the nodes linked by name (child +0x148, next +0x150, parent
 * +0x158 → 0x4e67d0; model +0x160 → 0x4e6760); alpha 1 again. EAX 0 */
int32_t mdl_parse(mdl_ctx *c, const uint8_t *data, int32_t life, uint32_t flags)
{
    mdl_ctx_free(c);
    c->life = life;
    memcpy(&c->magic, data, 0x170);
    const uint8_t *p = data + 0x170;
    if (c->magic != 0x4f4d59u) return (int32_t)0x80ff0001u;
    if (c->version != 9) return (int32_t)0x80ff0003u;
    c->alpha = 1.0f;
    c->flags = flags;

    if (c->nseqs) {
        c->seqs = new_arr(sat((uint64_t)c->nseqs * 64u));
        memcpy(c->seqs, p, c->nseqs << 6);
        p += c->nseqs << 6;
    }
    if (c->nmat) {
        c->mats = new_arr(sat((uint64_t)c->nmat * 0x184u));
        memcpy(c->mats, p, c->nmat * 0x184u);
        p += c->nmat * 0x184u;
    }
    if (c->nnodes) {
        c->nodes = g_mdl_calls.nodes_alloc(c->nnodes * 0x170u, 16);
        for (uint32_t i = 0; i < c->nnodes; i++) mdl_node_init(&c->nodes[i]);
        for (uint32_t i = 0; i < c->nnodes; i++) mdl_read_node(&p, &c->nodes[i]);
    }
    const uint32_t nmod = c->nmodels;
    if (nmod) {
        uint32_t *blk = new_arr(sat4((uint64_t)nmod * 0x80u));
        mdl_model *ms = 0;
        if (blk) {
            blk[0] = nmod;
            ms = (mdl_model *)(blk + 1);
            for (uint32_t i = 0; i < nmod; i++) memset(&ms[i], 0, 0x80);   /* 0x4fb1ed with 0x4e68c0 (a memset 0x80;
                                           * REVIEW: inlined, the constructor unported — trivially a memset) */
        }
        c->models = ms;
        for (uint32_t i = 0; i < c->nmodels; i++) mdl_read_model(c, &p, &c->models[i], &p);
    }
    const uint32_t ntr = c->ntracks;
    if (ntr) {
        uint32_t *blk = new_arr(sat4((uint64_t)ntr * 0x34u));
        ranim_track *ts = 0;
        if (blk) {
            blk[0] = ntr;
            ts = (ranim_track *)(blk + 1);
            for (uint32_t i = 0; i < ntr; i++) memset(&ts[i], 0, 0x34);    /* 0x4fb1ed with 0x4e6150 (memset 0x34;
                                           * REVIEW: inlined likewise) */
        }
        c->tracks = ts;
        for (uint32_t i = 0; i < c->ntracks; i++) mdl_read_track(c, &p, &c->tracks[i]);
    }
    if (c->npts) {
        c->pts = new_arr(sat((uint64_t)c->npts * 0x34u));
        for (uint32_t i = 0; i < c->npts; i++) mdl_read_point(c, &p, &c->pts[i]);
    }
    if (c->hdr_flags & 1) {
        float f;
        memcpy(&f, p, 4); c->wave_a = wf32(f);
        memcpy(&f, p + 4, 4); c->wave_b = wf32(f);
    }
    for (uint32_t i = 0; i < c->nnodes; i++) {
        rnode *n = &c->nodes[i];
        const char *nm = (const char *)n;
        n->child = model_node(c, nm + 0x148);
        n = &c->nodes[i];
        n->next = model_node(c, nm + 0x150);
        n = &c->nodes[i];
        n->parent = model_node(c, nm + 0x158);
        n = &c->nodes[i];
        n->model = (rmodel *)mdl_model_by_name(c, nm + 0x160);
    }
    c->alpha = 1.0f;
    return 0;
}

/* FUN_004e7cd0 / YSF_005243b0 (thiscall, retn 0xc): the model file read and parsed. An extension (_mbsrchr '.') of ".z" (_stricmp): the
 * archive entry unpacked (0x4c1f00; absent: 0x80FF0009), parsed, the block given back (0x4c1de0 twice: the call and the
 * handle's destructor); else through a File object (open with FILE_FLAG_SEQUENTIAL_SCAN; failed: its result), the size,
 * new[] it, read, close, parsed, delete[], destroyed. Then the materials' textures from the name's directory (up to and
 * with the last '\': _mbsrchr; none: the whole name) — signed count, run whatever the parse returned (a failed parse:
 * the header's count over a NULL materials block). EAX the parse's */
int32_t mdl_load_file(mdl_ctx *c, const char *name, int32_t life, uint32_t flags)
{
#ifndef DE_GAME_YSF
    const mdl_calls *k = &g_mdl_calls;
#endif
    int32_t r;
    const unsigned char *ext = mbcs_rchr((const unsigned char *)name, '.');
    if (ext && crt_stricmp((const char *)ext, ".z") == 0) {       /* .rdata 0x539368 ".z" */
        unpack_buf u = { 0, 0 };
#ifdef DE_GAME_YSF
        const uint8_t *data = unpack_load(&u, name);
#else
        const uint8_t *data = k->unpack(&u, name);
#endif
        if (!data) {
#ifdef DE_GAME_YSF
            scratch_give(u.data);         /* 0x401d60, inlined (below twice) */
#else
            k->unpack_free_fail(&u);
#endif
            return (int32_t)0x80ff0009u;
        }
        r = mdl_parse(c, data, life, flags);
#ifdef DE_GAME_YSF
        scratch_give(u.data);
        scratch_give(u.data);
#else
        k->unpack_free(&u);
        k->unpack_free2(&u);
#endif
    } else {
#ifdef DE_GAME_YSF   /* the File class is a port there (its closes inlined) */
        gfile f = { g_mdl.file_vt, INVALID_HANDLE_VALUE, 0, 0, 0 };
        const int32_t o = file_open_read(&f, name, 0x8000000u);
        if (o < 0) {
            file_dtor(&f);
            return o;
        }
        const uint32_t size = file_size(&f);
        uint8_t *buf = new_arr(size);
        file_read(&f, buf, size, NULL);
        file_close(&f);
        r = mdl_parse(c, buf, life, flags);
        if (buf) delete_arr(buf);
        file_dtor(&f);
#else
        mdl_file f = { g_mdl.file_vt, (void *)(intptr_t)-1, { 0, 0, 0 } };
        const int32_t o = k->file_open(&f, name, 0x8000000u);
        if (o < 0) {
            k->file_dtor_fail(&f);
            return o;
        }
        const uint32_t size = k->file_size(&f);
        uint8_t *buf = new_arr(size);
        k->file_read(&f, buf, size, NULL);
        k->file_close(&f);
        r = mdl_parse(c, buf, life, flags);
        if (buf) delete_arr(buf);
        k->file_dtor(&f);
#endif
    }
    char dir[260];
    cpy_str(dir, name);
    unsigned char *bs = mbcs_rchr((unsigned char *)dir, 0x5c);
    if (bs) bs[1] = 0;
    for (int32_t i = 0; i < (int32_t)c->nmat; i++) mdl_mat_textures(c, &c->mats[i], dir);
    return r;
}

/* FUN_004e7f50 (cdecl; a jmp to _aligned_free 0x4fad2d — 0x4e7ff0's unwind for its aligned new) */
void mdl_aligned_delete(void *p) { g_mdl_calls.ctx_free_unwind(p); }

/* FUN_004e7f80 (cdecl): the model named name from the resource cache (0x4dccd0 kind 1, with &flags as the load's
 * parameter block — 0x4e7ff0 reads its first dword; made and loaded on a miss), its context (0x4dc0c0 (h, 1)); 0: none */
mdl_ctx *mdl_get(const char *name, int32_t flags, int32_t life)
{
    int32_t f = flags;                    /* retail stores it back into its own argument slot and passes that */
    const uint32_t h = rc_load(name, &f, 1, life);
    if (!h) return 0;
    return (mdl_ctx *)rc_res(h, 1);
}

/* FUN_004e7fc0 (thiscall): a cache entry's model freed (0x4e7900, _aligned_free) and its +4 zeroed */
void mdl_entry_free(mdl_rc_entry *e)
{
    mdl_ctx *c = e->data;
    if (c) {
        mdl_ctx_free_fwd(c);
        g_mdl_calls.ctx_free_entry(c);
        e->data = 0;
    }
}

/* FUN_004e7ff0 / YSF_00523c80 (thiscall, retn 4): a cache entry's model made — a context (_aligned_malloc 0x1F0, 16; zeroed by 0x4e7590;
 * NULL: the load runs on NULL) into +4, loaded (0x4e7cd0) from "<name>.z" when the archive has it (0x4c36d0, 0x4d36e0),
 * else from the name; life = the entry's +9, flags = *flags. Failed: the context freed and +4 zeroed. EAX the load's */
int32_t mdl_entry_load(mdl_rc_entry *e, const uint32_t *flags)
{
    void *mem = g_mdl_calls.ctx_alloc(0x1f0, 16);
    mdl_ctx *c = mem ? mdl_ctx_init(mem) : 0;
    e->data = c;
    char buf[260];
    path_z(buf, e->name);
    if (!nnk_find(*g_nnk, buf)) cpy_str(buf, e->name);
    const int32_t r = mdl_load_file(c, buf, e->life, *flags);
    if (r < 0) {
        mdl_ctx *d = e->data;
        if (d) {
            mdl_ctx_free_fwd(d);
            g_mdl_calls.ctx_free_fail(d);
            e->data = 0;
        }
    }
    return r;
}

/* ---------- DDS ---------- */

/* FUN_004f1870 / YSF_0052b410 (thiscall): the levels' pixel blocks freed (unsigned count) and the levels' array */
void mdl_dds_free(mdl_dds *d)
{
    for (uint32_t i = 0; i < d->nlevels; i++) {
        if (d->levels[i].data) {
            delete_arr(d->levels[i].data);
            d->levels[i].data = 0;
        }
    }
    if (d->levels) {
        delete_arr(d->levels);
        d->levels = 0;
    }
}

/* FUN_004f18e0 / YSF_0052b540 (thiscall, retn 4): a DDS image parsed — "DDS " (else 0x80FF0001); the 0x7C-byte header copied; size 124,
 * flags ⊇ 0x1007 and a 32-byte pixel format (else 0x80FF0002). RGB (pf flags & 0x44 = 0x40): 32 bits → 21, 24 → 20, 16 by
 * masks (A 0 / F800 / 7E0 / 1F → 23; 8000 / 7C00 / 3E0 / 1F → 25; F000 / F00 / F0 / F → 26). FourCC (= 4): DXT1 / DXT3
 * (stored; the device's cap 0x5da398 / 0x5da399 off: 0x80FF0002). Format still 0: 0x80FF0002 (no other path clears it). The
 * levels (mip count, 0 → 1; 16 each, saturated, zeroed): width / height >> level (shr), RGB: the row pitch (max(w, 1)
 * signed × bpp / 8 + 3 & ~3) × max(h, 1) (unsigned) bytes; DXT: (8 DXT1 / 16 DXT3) × max(w / 4, 1) × max(h / 4, 1) (signed
 * divides) bytes; each new[] and copied from the data after the header. EAX 0 */
int32_t mdl_dds_parse(mdl_dds *d, const uint8_t *src)
{
    uint32_t magic;
    memcpy(&magic, src, 4);
    if (magic != 0x20534444u) return (int32_t)0x80ff0001u;
    memcpy(d->hdr, src + 4, 0x7c);
    const uint8_t *s = src + 0x80;
    const uint32_t *h = d->hdr;
    if (h[0] != 0x7c || (h[1] & 0x1007u) != 0x1007u || h[18] != 0x20) return (int32_t)0x80ff0002u;
    const uint32_t pf = h[19] & 0x44u;
    if (pf == 0x40) {
        const uint32_t bits = h[21];
        if (bits == 0x20) d->format = 0x15;
        else if (bits == 0x18) d->format = 0x14;
        else if (bits == 0x10) {
            if (h[25] == 0 && h[22] == 0xf800 && h[23] == 0x7e0 && h[24] == 0x1f) d->format = 0x17;
            else if (h[25] == 0x8000 && h[22] == 0x7c00 && h[23] == 0x3e0 && h[24] == 0x1f) d->format = 0x19;
            else if (h[25] == 0xf000 && h[22] == 0xf00 && h[23] == 0xf0 && h[24] == 0xf) d->format = 0x1a;
        }
    } else if (pf == 4) {
        if (h[20] == 0x31545844u) {
            d->format = 0x31545844u;
            if (!g_rd->cfg.tex_dxt1) return (int32_t)0x80ff0002u;
        } else if (h[20] == 0x33545844u) {
            d->format = 0x33545844u;
            if (!g_rd->cfg.tex_dxt3) return (int32_t)0x80ff0002u;
        }
    }
    if (!d->format) return (int32_t)0x80ff0002u;
    d->nlevels = h[6] ? h[6] : 1;
    d->levels = new_arr(sat((uint64_t)d->nlevels * 16u));
    memset(d->levels, 0, d->nlevels << 4);
    uint32_t blk = 0;
    if (pf != 0x40) blk = (d->format != 0x31545844u) * 8u + 8u;
    for (uint32_t i = 0; i < d->nlevels; i++) {
        mdl_dds_level *l = &d->levels[i];
        const uint32_t sh = i & 31u;      /* shr r, cl */
        l->width = (int32_t)(h[3] >> sh);
        l->height = (int32_t)(h[2] >> sh);
        uint32_t n;
        if (pf == 0x40) {
            const int32_t w = l->width < 1 ? 1 : l->width;
            l->size = ((uint32_t)w * (h[21] >> 3) + 3u) & ~3u;
            uint32_t hh = h[2] >> sh;
            if (hh < 1) hh = 1;
            n = hh * l->size;
        } else {
            const int32_t bw = l->width / 4, bh = l->height / 4;
            l->size = (uint32_t)((bh < 1 ? 1 : bh) * (bw < 1 ? 1 : bw)) * blk;
            n = l->size;
        }
        l->data = new_arr(n);
        memcpy(l->data, s, n);
        s += n;
    }
    return 0;
}

/* the conversions of 0x4f1bd0 — two source pixels (A8R8G8B8 dwords, or R8G8B8 byte triples read high byte first) into one
 * dword of two 16-bit pixels, or one R8G8B8 triple into A8R8G8B8 */
static uint32_t to565_lo(uint32_t p) { return ((((p >> 3) & 0x1f0000u) | (p & 0xfc00u)) >> 2 | (p & 0xf8u)) >> 3; }
static uint32_t to565_hi(uint32_t p) { return ((((p & 0xf8u) << 2) | (p & 0xfc00u)) << 3 | (p & 0xfff80000u)) << 8; }
static uint32_t to1555_lo(uint32_t p)
{
    return ((((((p >> 7) & 0x1000000u) | (p & 0xf80000u)) >> 3) | (p & 0xf800u)) >> 3 | (p & 0xf8u)) >> 3;
}
static uint32_t to1555_hi(uint32_t p)
{
    return ((((p & 0xf8u) << 3 | (p & 0xf800u)) << 3 | (p & 0xf80000u)) << 7) | (p & 0x80000000u);
}
static uint32_t to4444_lo(uint32_t p)
{
    return ((((((p >> 4) & 0xf000000u) | (p & 0xf00000u)) >> 4) | (p & 0xf000u)) >> 4 | (p & 0xf0u)) >> 4;
}
static uint32_t to4444_hi(uint32_t p)
{
    return ((((p & 0xf0u) << 4 | (p & 0xf000u)) << 4 | (p & 0xf00000u)) << 4) | (p & 0xf0000000u);
}
static uint32_t rgb24(const uint8_t *b) { return ((((uint32_t)b[0] | 0xffffff00u) << 8 | b[1]) << 8) | b[2]; }

/* FUN_004f1bd0 / YSF_0052b830 (thiscall, retn 0x14 — IDA's __userpurge / EBP argument is a misread: five stack arguments): the D3D
 * texture of a parsed DDS. No levels: E_FAIL. The target format: the image's, R8G8B8 (20) → A8R8G8B8 (21) with 32-bit
 * textures (0x5da31b) else A1R5G5B5 (25); A8R8G8B8 without them → fallback. A conversion when they differ (level 0 width
 * 1: 0x80FF0002): 20 → 21 / 23 / 25 modes 4 / 5 / 6; 21 → 23 / 25 / 26 modes 1 / 2 / 3; else 0x80FF0002.
 * CreateTexture(w, h, one_level ? 1 : the image's levels, 0, target, pool, &tex, NULL) (failed: its result). Each level
 * (unsigned): LockRect(level, &lr, NULL, 0) (failed: the texture released, its result); RGB images by the mode, rows
 * (signed) of the level height: 1 / 2 / 3 width / 2 (signed) A8R8G8B8 pairs, 4 width R8G8B8 triples, 5 / 6 width / 2 pairs of
 * triples; mode 0 one memcpy of pitch × height when the locked pitch equals the level's, else per row `pitch` bytes (the
 * LOCKED pitch: the source row read past its end when wider); DXT: the level's bytes whole. UnlockRect (unread). Then
 * *out = tex, info (when given) = the image's width, height, 1, the header's mip count, its format, 3, 4. EAX the last
 * LockRect's (no level: CreateTexture's) */
HRESULT mdl_dds_texture(mdl_dds *d, IDirect3DTexture9 **out, mdl_image_info *info, int32_t one_level, D3DPOOL pool,
                        D3DFORMAT fallback)
{
    mdl_dds_level *lv = d->levels;
    if (!lv) return (HRESULT)0x80004005u;
    const uint32_t src = d->format;
    const uint8_t tex32 = g_rd->tex32;
    uint32_t tgt = src;
    if (tgt == 0x14) tgt = tex32 ? 0x15 : 0x19;
    if (tgt == 0x15 && !tex32) tgt = (uint32_t)fallback;
    int32_t mode = 0;
    if (src != tgt) {
        if (lv[0].width == 1) return (HRESULT)0x80ff0002u;
        if (src == 0x14 && tgt == 0x15) mode = 4;
        else if (src == 0x14 && tgt == 0x17) mode = 5;
        else if (src == 0x14 && tgt == 0x19) mode = 6;
        else if (src != 0x15) return (HRESULT)0x80ff0002u;
        else if (tgt == 0x17) mode = 1;
        else if (tgt == 0x19) mode = 2;
        else if (tgt == 0x1a) mode = 3;
        else return (HRESULT)0x80ff0002u;
    }
    const uint32_t levels = one_level ? 1u : d->nlevels;
    IDirect3DTexture9 *tex = (IDirect3DTexture9 *)(uintptr_t)pool;   /* the pool's argument slot receives the texture */
    HRESULT hr = IDirect3DDevice9_CreateTexture(DEV, (UINT)lv[0].width, (UINT)lv[0].height, levels, 0, (D3DFORMAT)tgt,
                                                pool, &tex, NULL);
    if (hr < 0) return hr;
    const uint32_t pf = d->hdr[19] & 0x44u;
    for (uint32_t level = 0; level < levels; level++) {
        D3DLOCKED_RECT lr;
        hr = IDirect3DTexture9_LockRect(tex, level, &lr, NULL, 0);
        if (hr < 0) {
            IDirect3DTexture9_Release(tex);
            return hr;
        }
        mdl_dds_level *l = &d->levels[level];
        if (pf == 0x40) {
            uint8_t *dst = lr.pBits;
            const uint8_t *s = l->data;
            const uint32_t pitch = (uint32_t)lr.Pitch;
            switch (mode) {
            case 1: case 2: case 3:
                for (int32_t y = 0; y < d->levels[level].height; y++) {
                    const int32_t pairs = d->levels[level].width / 2;
                    for (int32_t x = 0; x < pairs; x++) {
                        uint32_t p0, p1, o;
                        memcpy(&p0, s + 8 * x, 4);
                        memcpy(&p1, s + 8 * x + 4, 4);
                        if (mode == 1) o = to565_lo(p0) | to565_hi(p1);
                        else if (mode == 2) o = to1555_lo(p0) | to1555_hi(p1);
                        else o = to4444_lo(p0) | to4444_hi(p1);
                        memcpy(dst + 4 * x, &o, 4);
                    }
                    dst += pitch;
                    s += d->levels[level].size;
                }
                break;
            case 4:
                for (int32_t y = 0; y < d->levels[level].height; y++) {
                    const int32_t w = d->levels[level].width;
                    for (int32_t x = 0; x < w; x++) {
                        const uint32_t o = rgb24(s + 3 * x);
                        memcpy(dst + 4 * x, &o, 4);
                    }
                    dst += pitch;
                    s += d->levels[level].size;
                }
                break;
            case 5: case 6:
                for (int32_t y = 0; y < d->levels[level].height; y++) {
                    const int32_t pairs = d->levels[level].width / 2;
                    for (int32_t x = 0; x < pairs; x++) {
                        const uint32_t p0 = rgb24(s + 6 * x), p1 = rgb24(s + 6 * x + 3);
                        const uint32_t o = mode == 5 ? (to565_lo(p0) | to565_hi(p1)) : (to1555_lo(p0) | to1555_hi(p1));
                        memcpy(dst + 4 * x, &o, 4);
                    }
                    dst += pitch;
                    s += d->levels[level].size;
                }
                break;
            default:
                if (pitch == l->size) {
                    memcpy(dst, s, pitch * (uint32_t)l->height);
                } else {
                    for (int32_t y = 0; y < d->levels[level].height; y++) {
                        memcpy(dst, s, pitch);    /* REVIEW: retail copies the locked pitch, not the level's row */
                        s += d->levels[level].size;
                        dst += pitch;
                    }
                }
                break;
            }
        } else {
            memcpy(lr.pBits, l->data, l->size);
        }
        IDirect3DTexture9_UnlockRect(tex, level);
    }
    *out = tex;
    if (info) {
        info->width = d->hdr[3];
        info->height = d->hdr[2];
        info->depth = 1;
        info->mips = d->hdr[6];
        info->format = d->format;
        info->rtype = 3;
        info->file_format = 4;
    }
    return hr;
}

/* FUN_004f2350 / YSF_0052b470 (thiscall, retn 4): a DDS file from the archive — nnk_open (failed: its result), new[] the entry's size (no
 * entry: 0), nnk_read (got NULL), parsed when the read succeeded, delete[]; the handle reset (0x4d31e0) on both paths. EAX
 * the open's / read's / parse's */
int32_t mdl_dds_load(mdl_dds *d, const char *name)
{
    nnk_file f = { 0, 0 };
    const int32_t o = nnk_open(&f, name);
    if (o < 0) {
        f.e = NULL;                       /* 0x4d31e0 (gsound.c file_reset, static there: inlined) */
        return o;
    }
    const uint32_t size = f.e ? f.e->size : 0;
    uint8_t *buf = new_arr(size);
    int32_t r = nnk_read(&f, buf, size, NULL);
    if (r >= 0) r = mdl_dds_parse(d, buf);
    if (buf) delete_arr(buf);
    f.e = NULL;                           /* 0x4d31e0 */
    return r;
}

/* FUN_004e62a0 / YSF_00524130 (thiscall; 0x4e68e0 jumps here: the eh vector destructor iterator's element destructor): a model's buffers —
 * with streams: each stream's vertex buffer released (vtable +8) and zeroed, its system copy delete[]d and zeroed (count
 * re-read each turn), the array delete[]d, 0, the count 0; the index buffers likewise (+0x14 and +0x18 both); the bone
 * nodes and the bone names delete[]d and zeroed; with submeshes: each one's bone slots (+0x14) delete[]d and zeroed, the
 * array delete[]d and zeroed (the counts +0x40 kept); +0x50, +0x4C = 0 */
void mdl_model_dtor(mdl_model *m)
{
    if (m->vbs) {
        for (uint32_t i = 0; i < m->nvb; i++) {
            mdl_vbuf *v = &m->vbs[i];
            if (v->vb) {
                IDirect3DVertexBuffer9_Release(v->vb);
                v->vb = 0;
            }
            if (v->sys) {
                delete_arr(v->sys);
                v->sys = 0;
            }
        }
        if (m->vbs) {
            delete_arr(m->vbs);
            m->vbs = 0;
        }
        m->nvb = 0;
    }
    if (m->ibs) {
        for (uint32_t i = 0; i < m->nib; i++) {
            mdl_ibuf *b = &m->ibs[i];
            if (b->ib) {
                IDirect3DIndexBuffer9_Release(b->ib);
                b->ib = 0;
            }
            if (b->sys) {
                delete_arr(b->sys);
                b->sys = 0;
            }
            if (b->centroids) {
                delete_arr(b->centroids);
                b->centroids = 0;
            }
        }
        if (m->ibs) {
            delete_arr(m->ibs);
            m->ibs = 0;
        }
        m->nib = 0;
    }
    if (m->bone_nodes) {
        delete_arr(m->bone_nodes);
        m->bone_nodes = 0;
    }
    if (m->bone_names) {
        delete_arr(m->bone_names);
        m->bone_names = 0;
    }
    if (m->subs) {
        for (uint32_t i = 0; i < m->nsub; i++) {
            rsubmesh *u = &m->subs[i];
            if (u->bones) {
                delete_arr((void *)u->bones);
                u->bones = 0;
            }
        }
    }
    if (m->subs) {
        delete_arr(m->subs);
        m->subs = 0;
    }
    m->vs_base = 0;
    m->nbones = 0;
}

/* FUN_004e6170 / YSF_00523f20 (thiscall; Obj4E6170::Release): an animation track's keys — the combined keys (+0x20), the position (+0x28),
 * rotation (+0x2C) and scale (+0x24) keys delete[]d and zeroed in that order, the matrix keys (+0x30) _aligned_free'd
 * (0x4fad2d) and zeroed */
void mdl_track_dtor(ranim_track *t)
{
    if (t->keys) {
        delete_arr((void *)t->keys);
        t->keys = 0;
    }
    if (t->pos_keys) {
        delete_arr((void *)t->pos_keys);
        t->pos_keys = 0;
    }
    if (t->rot_keys) {
        delete_arr((void *)t->rot_keys);
        t->rot_keys = 0;
    }
    if (t->scale_keys) {
        delete_arr((void *)t->scale_keys);
        t->scale_keys = 0;
    }
    if (t->mat_keys) {
        g_mdl_dtor_calls.aligned_free((void *)t->mat_keys);   /* 0x4e61ca → 0x4fad2d */
        t->mat_keys = 0;
    }
}

/* ---------- the port's own bindings ---------- */

static void *no_alloc(uint32_t n, uint32_t align) { return 0; }
static void no_free(void *p) {}
static void no_model_dtor(mdl_model *m, uint32_t n) {}
static void no_track_dtor(ranim_track *t, uint32_t n) {}
static void *no_unpack(unpack_buf *u, const char *name) { return 0; }
static void no_unpack_free(unpack_buf *u) {}
static int32_t no_open(mdl_file *f, const char *name, uint32_t flags) { return (int32_t)0x80004005u; }
static void no_file(mdl_file *f) {}
static uint32_t no_size(mdl_file *f) { return 0; }
static int32_t no_read(mdl_file *f, void *buf, uint32_t n, uint32_t *got) { return (int32_t)0x80004005u; }
/* REVIEW: placeholders only — the reviewer binds the port's own: _aligned_malloc / _aligned_free, the model / track
 * destructors (0x4e62a0 / 0x4e6170, unported), unpack_load / scene_file_free (port scratch state: LESSON), the File class */
mdl_refs g_mdl = { 0 };
mdl_dtor_calls g_mdl_dtor_calls = { no_free };
mdl_calls g_mdl_calls = { no_alloc, no_free, no_free, no_free, no_alloc, no_free, no_alloc, no_model_dtor, no_track_dtor,
                          no_unpack, no_unpack_free, no_unpack_free, no_unpack_free, no_open, no_file, no_size, no_read,
                          no_file, no_file };
