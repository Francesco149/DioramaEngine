/* gshadow.c — the ground shadows. See gshadow.h. x87: each retail `fstp dword` forced (xf32), values kept on the x87 stack
 * long double; compares decoded as retail branches (each one's NaN case noted); the dword moves retail makes with integer
 * registers are memcpy; the qword constants are doubles (hex, .rdata VA beside). D3DX as retail (d3dx9_43). Retail's four
 * copies of the triangle callback's loop (list mode bit 3 × a world matrix or not) differ only in the vertex colour and the
 * corners' transform and in their x87 register juggling: one loop here, the same operations in the same order. */
#include "gshadow.h"
#include "geffect.h"
#include "gobj.h"
#include "rgoxx.h"
#include "rsprite.h"
#include "rstate.h"
#include <string.h>
#include <d3dx9math.h>
#include "retail_data.h"
#define SH_FULL ((int32_t)0x8007000eu)    /* E_OUTOFMEMORY */

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }

#ifdef DE_GAME_YSF
gshadow_refs g_gshadow;
gshadow_calls g_gshadow_calls;
#else
RETAIL_STATIC(0x559cd8, const float, s_rates, [8]) = {         /* .data 0x559cd8: the blob's rates by kind, then (0x559ce8) the decal's */
    0x1.47ae14p-3f, 0x1.dca01ep-5f, 0x1.dca01ep-5f, 0x1.47ae14p-3f,
    0x1.745d18p-3f, 0x1.0ecf58p-4f, 0x1.0ecf58p-4f, 0x1.745d18p-3f,
};
RETAIL_STATIC(0x569aa0, const float, s_zaxis, [3]) = { 0.0f, 0.0f, 1.0f };               /* .data 0x569aa0 */
gshadow_refs g_gshadow = { &s_rates[0], &s_rates[4], s_zaxis, decal_tris };
static void leaves_call(gdecal_cb *fn, const gcpair *pairs, uint32_t n, void *user) { fn(pairs, n, user); }
gshadow_calls g_gshadow_calls = { shadow_decal, mesh_decal, leaves_call };
#endif

/* a unit value's byte from the float bits of 1 + it (signed compares): from 2.0's bits up 255, to 1.0's (and every negative
 * float) 0, else bits >> 15's low byte — the top 8 mantissa bits */
static uint32_t bits_byte(float a1)
{
    const int32_t b = (int32_t)fbits(a1);
    if (b >= 0x40000000) return 0xff;
    if (b > 0x3f800000) return (uint32_t)b >> 15 & 0xff;
    return 0;
}

/* the colour bits of a byte in grey: 0xFF alpha, the byte in r, g, b ((k | 0xFFFFFF00) << 8 | k) << 8 | k) */
static inline uint32_t grey(uint32_t k) { return 0xff000000u | k << 16 | k << 8 | k; }

/* FUN_00426b50 / YSF_0040cda0 (cdecl): the shadow at a point — with blob 0 the decal (0x431990) first, the blob (0x4307e0) only when that
 * fails (the list full: then the blob, which needs two triangles, fails too); EAX the decal's 0 or the blob's */
int32_t shadow_put(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind, const float *n,
                   int32_t blob)
{
#ifdef DE_GAME_YSF
    if (!blob && !shadow_decal(list, rgba, at, size, ground, kind)) return 0;
#else
    if (!blob && !g_gshadow_calls.decal(list, rgba, at, size, ground, kind)) return 0;
#endif
    return shadow_blob(list, rgba, at, size, ground, kind, n);
}

/* FUN_00431990 / YSF_00416d60 (cdecl; Felghana: the query 6 down): the decal. None (E_OUTOFMEMORY) when the list's room (cap − count) is 0. fade = 1 − (at.y −
 * ground) × the kind's decal rate (a float), 0 below 0, 1 above 1 (NaN kept); a query (0x42fff0) from the point 4 down,
 * radius size, the callback 0x430bc0 on the context (0.5 / size, the colour's alpha as a unit float and its low 24 bits,
 * the room, the kind, the list); then each live mesh with cast_c and collides: the segment in its space (identity: as it
 * is, the context's world 0; else world_inv, world its world), the u, v origin from the segment's start a (a translation
 * by −(a.x + 1 − size), −a.y, −(a.z + 1 − size), D3DX), col_c's leaves to the callback (0x48ece0) */
int32_t shadow_decal(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind)
{
    rtrilist *L = &g_rquads->lists[list];
    const uint32_t room = L->cap - L->count;
    if (!room) return SH_FULL;
    gdecal_ctx c;                                                       /* body + 0x90 */
    gdecal_q q;                                                         /* body + 0x38 */
    float f = xf32(1.0L - ((long double)at[1] - ground) * g_gshadow.rate_decal[kind]);
    if (f < 0.0f) f = 0.0f;                                             /* fcom f, 0: test ah, 5; jp — NaN: kept */
    else if (1.0f < f) f = 1.0f;                                        /* fcom 1, f: test ah, 5; jp — NaN: kept */
    c.fade = f;
    memcpy(c.at, at, 12);
    c.list = L;
    c.rgb = rgba & 0xffffffu;
    c.kind = kind;
    c.room = room;
#ifdef DE_GAME_YSF
    if (size == 0.0f) c.inv2 = 0.0f;                                    /* retail leaves it unwritten (quirk #92; the bench zeroes it) */
    else
#endif
    c.inv2 = xf32(0.5 / (long double)size);                             /* fdivr qword .rdata 0x52dab8 (0.5) */
    c.size = size;
    c.ground = ground;
    c.alpha = g_u8f[rgba >> 24];                                        /* .rdata 0x5373d0 */
    const float s1 = xf32(1.0L - size);                                 /* body + 0xC */
#ifdef DE_GAME_YSF
    const float dir[3] = { 0.0f, -6.0f, 0.0f };                         /* .rdata 0x56336c */
#else
    const float dir[3] = { 0.0f, -4.0f, 0.0f };                         /* .rdata 0x52fd64 */
#endif
    area_ray_init(&q, at, dir, size, (int32_t)(uintptr_t)g_gshadow.cb_tris, (int32_t)(uintptr_t)&c);
    float A[3], B[3];                                                   /* body + 0x14 / + 0x20: the world segment */
    memcpy(A, q.a, 12);
    memcpy(B, q.b, 12);
    void **live = g_gobj.pool[GP_MESH].live;                            /* .data 0x559ef0 */
    const uint32_t nm = g_gobj.pool[GP_MESH].n;                         /* .data 0x559ef4 */
    for (uint32_t i = 0; i < nm; i++) {
        const gmeshobj *m = live[i];
        if (!m->cast_c || !m->collides) continue;
        if (m->identity) {
            c.world = NULL;
            decal_set(&q, A, B);
        } else {
            c.world = &m->world;
            decal_to_local(&q, A, B, &((const gmeshobj *)live[i])->world_inv);
        }
        const float tz = xf32(-((long double)q.a[2] + s1));
        const float ty = xf32(-(long double)q.a[1]);
        const float tx = xf32(-((long double)s1 + q.a[0]));
        D3DXMatrixTranslation((D3DXMATRIX *)&c.m, tx, ty, tz);
        g_gshadow_calls.mesh(live[i], &q);
    }
    return 0;
}

/* FUN_004300a0 (thiscall, retn 0Ch): the query's ends a, b through the matrix (D3DX), from = a, dir = b − a (each a float),
 * the three cached flags cleared */
void decal_to_local(gdecal_q *q, const float *a, const float *b, const D3DMATRIX *m)
{
    D3DXVec3TransformCoord((D3DXVECTOR3 *)q->a, (const D3DXVECTOR3 *)a, (const D3DXMATRIX *)m);
    D3DXVec3TransformCoord((D3DXVECTOR3 *)q->b, (const D3DXVECTOR3 *)b, (const D3DXMATRIX *)m);
    memcpy(q->h.from, q->a, 12);
    q->h.ud_ok = 0;
    const float dx = xf32((long double)q->b[0] - q->a[0]);
    const float dy = xf32((long double)q->b[1] - q->a[1]);
    const float dz = xf32((long double)q->b[2] - q->a[2]);
    q->h.unit_ok = 0;
    q->h.len_ok = 0;
    q->h.ud_ok = 0;
    q->h.dir[0] = dx;
    q->h.dir[1] = dy;
    q->h.dir[2] = dz;
}

/* FUN_00430130 (thiscall, retn 8): the same without a matrix (dword moves in retail's order) */
void decal_set(gdecal_q *q, const float *a, const float *b)
{
    memcpy(&q->a[0], &a[0], 4);
    memcpy(&q->a[1], &a[1], 4);
    memcpy(&q->a[2], &a[2], 4);
    memcpy(&q->b[0], &b[0], 4);
    memcpy(&q->b[1], &b[1], 4);
    uint32_t bz;
    memcpy(&bz, &b[2], 4);
    memcpy(&q->h.from[0], &q->a[0], 4);
    uint32_t fy;
    memcpy(&fy, &q->a[1], 4);
    memcpy(&q->b[2], &bz, 4);
    memcpy(&q->h.from[1], &fy, 4);
    q->h.ud_ok = 0;
    memcpy(&q->h.from[2], &q->a[2], 4);
    const float dx = xf32((long double)q->b[0] - q->a[0]);
    const float dy = xf32((long double)q->b[1] - q->a[1]);
    const float dz = xf32((long double)q->b[2] - q->a[2]);
    q->h.unit_ok = 0;
    q->h.len_ok = 0;
    q->h.ud_ok = 0;
    q->h.dir[0] = dx;
    q->h.dir[1] = dy;
    q->h.dir[2] = dz;
}

/* FUN_0048ece0 / YSF_004b5120 (ECX, ESI; both callees inlined) (retn 4): col_c's leaves to the query's callback, when it has one and collides (a jump into
 * 0x4e9a50) */
void mesh_decal(gmeshobj *m, gdecal_q *q)
{
    const gmeshcol *c = m->col_c;
    if (c && m->collides) coll_decal(c, q);
}

/* the tail at .text 0x4e9a50 (thiscall on the collision object, retn 4): the list emptied, the octree's leaves whose grown
 * box the segment touches collected (0x4e99f0), the callback called with the list, its count, the query's user pointer */
void coll_decal(const gmeshcol *c, gdecal_q *q)
{
    *g_gcast.n = 0;
    cnode_decal(c->root, q);
#ifdef DE_GAME_YSF
    q->cb(*g_gcast.pairs, *g_gcast.n, q->user);                         /* 0x4b515a: the callback hooked at its entry */
#else
    g_gshadow_calls.leaves(q->cb, *g_gcast.pairs, *g_gcast.n, q->user);
#endif
}

/* FUN_004e99f0 / YSF_00526bb0 (thiscall, retn 4; AL unused): a node whose box grown by the radius (0x4e98b0) the segment a → b touches: a
 * leaf's triangles appended to the list, an inner node's children in turn */
void cnode_decal(const gcnode *nd, const gdecal_q *q)
{
    if (!cbox_grown(nd->box, q->a, q->b, q->r)) return;
    if (nd->ntri) {
        cpairs_push(nd->tris, nd->ntri);                                /* 0x4e8c00 */
        return;
    }
    const uint32_t k = nd->nchild;
    for (uint32_t i = 0; i < k; i++) cnode_decal(nd->child[i], q);
}

/* FUN_004e98b0 / YSF_00526a70 (thiscall on the box, retn 0Ch; AL): the box grown by r (its min y by 3 × r; each bound a float) holds a or b,
 * faces included (a NaN coordinate: not within), or the segment crosses it (0x4e9090) */
uint8_t cbox_grown(const float *box, const float *a, const float *b, float r)
{
    float g[6];
    g[0] = xf32((long double)box[0] - r);
    g[1] = xf32((long double)box[1] - (long double)r * 3.0);           /* fmul qword .rdata 0x52ddc0 (3.0) */
    g[2] = xf32((long double)box[2] - r);
    g[3] = xf32((long double)box[3] + r);
    g[4] = xf32((long double)box[4] + r);
    g[5] = xf32((long double)r + box[5]);
    /* a: fcom min x, a.x / a.x, max x: test ah, 41h; jp — then y and z: test ah, 1; jnz / test ah, 41h; jp (NaN: out) */
    if (g[0] <= a[0] && a[0] <= g[3] && a[1] >= g[1] && a[1] <= g[4] && a[2] >= g[2] && a[2] <= g[5]) return 1;
    /* b: each min test ah, 1; jnz, each max test ah, 41h; jp (NaN: out) */
    if (b[0] >= g[0] && b[0] <= g[3] && b[1] >= g[1] && b[1] <= g[4] && b[2] >= g[2] && b[2] <= g[5]) return 1;
    return cbox_seg(a, b, g);
}

/* a collision triangle's float at +0x44 (gcast.h gtri unk_44: the decal's height window is about it) */
static inline float tri_h(const gtri *t)
{
    float h;
    memcpy(&h, t->unk_44, 4);
    return h;
}

/* a decal vertex's alpha byte: a = (fade − (ground − y)) × alpha (a float), above 1 mirrored to 2 − a, the byte from the
 * bits of a + 1 */
static uint32_t decal_alpha(const gdecal_ctx *c, float y)
{
    float a = xf32(((long double)c->fade - ((long double)c->ground - y)) * c->alpha);
    if (a > 1.0f) a = xf32(2.0 - (long double)a);                       /* fcom a, 1: test ah, 41h; jnz (NaN: kept); fsubr
                                                                         * qword .rdata 0x52e900 (2.0) */
    return bits_byte(xf32((long double)a + 1.0));                       /* fadd qword .rdata 0x52c080 (1.0) */
}

/* FUN_00430bc0 / YSF_00415fa0 (cdecl; the decal query's callback, user = 0x431990's context): with room left, every listed triangle's mark
 * cleared, then each one not yet marked marked and kept when at.y (less the world's y translation, without an identity)
 * − its +0x44 lies in [−3.5, 7] ([−0.75, 0.75] for kind 2; NaN kept) and its corners' u = (x + 1 + m._41) × 0.5 / size,
 * v = (z + 1 + m._43) × 0.5 / size (the mesh's space; floats) are neither all < 0 nor all > 1, each axis: appended to the
 * list (count + 1 within cap; past it retail writes through 0), each corner through the world (D3DX; identity: copied),
 * its u, v and its alpha byte (decal_alpha, from its world y) — grey under 0xFF with list mode bit 3, else the colour's
 * rgb —; the room counted down, at 0 stored and done; the room stored at the end */
void decal_tris(const gcpair *pairs, uint32_t n, void *user)
{
    gdecal_ctx *c = user;
    if (!c->room) return;
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t j = 0; j < pairs[i].n; j++) pairs[i].tris[j]->mark = 0;
    const float u0 = xf32((long double)c->m._41 + 1.0);                /* var_58 */
    const float w0 = xf32(1.0 + (long double)c->m._43);                /* var_60 */
    const uint32_t rgb = c->rgb;                                        /* var_38 */
    uint32_t room = c->room;                                            /* var_5C */
    rtrilist *L = c->list;                                              /* var_48 */
    const float k = c->inv2;                                            /* in the third argument's slot */
    const D3DMATRIX *W = c->world;
    float y = c->at[1];                                                 /* var_54 */
    if (W) y = xf32((long double)y - W->_42);
    float lo = -3.5f, hi = 7.0f;                                        /* .rdata 0x52fd5c / 0x52fd58 */
    if (c->kind == 2) lo = -0.75f, hi = 0.75f;                          /* .rdata 0x52fd60 / 0x52dd54 */
    const int gr = (L->mode & 8) != 0;                                  /* test byte [list + 8], 8 */
    for (uint32_t i = 0; i < n; i++) {
        gtri *const *T = pairs[i].tris;
        const uint32_t cnt = pairs[i].n;
        for (uint32_t j = 0; j < cnt; j++) {
            gtri *t = T[j];
            if (t->mark) continue;
            t->mark = 1;
            const float d = xf32((long double)y - tri_h(t));
            if (lo > d) continue;                                       /* fcomp lo, d: test ah, 41h; jz (NaN: kept) */
            if (hi < d) continue;                                       /* fcompp hi, d: test ah, 5; jnp (NaN: kept) */
            const float *cn[3] = { t->v[0], t->v[1], t->pl.p };
            float U[3], V[3];
            for (int q = 0; q < 3; q++) U[q] = xf32(((long double)cn[q][0] + u0) * k);
            /* each compare jp / jnz on unordered: a NaN never culls */
            if (U[0] < 0.0f && U[1] < 0.0f && U[2] < 0.0f) continue;
            if (U[0] > 1.0f && U[1] > 1.0f && U[2] > 1.0f) continue;
            for (int q = 0; q < 3; q++) V[q] = xf32(((long double)cn[q][2] + w0) * k);
            if (V[0] < 0.0f && V[1] < 0.0f && V[2] < 0.0f) continue;
            if (V[0] > 1.0f && V[1] > 1.0f && V[2] > 1.0f) continue;
            const uint32_t used = L->count;
            rvert24 *v = NULL;
            if (used + 1 <= L->cap) {
                v = (rvert24 *)((uintptr_t)L->verts + used * 72u);
                L->count = used + 1;
            }
            for (int q = 0; q < 3; q++) {
                if (W) D3DXVec3TransformCoord((D3DXVECTOR3 *)&v[q].x, (const D3DXVECTOR3 *)cn[q], (const D3DXMATRIX *)W);
                else memcpy(&v[q].x, cn[q], 12);
                const uint32_t a8 = decal_alpha(c, v[q].y);
                v[q].u = U[q];
                v[q].v = V[q];
                v[q].color = gr ? grey(a8) : a8 << 24 | rgb;
            }
            if (!--room) {
                c->room = 0;
                return;
            }
        }
    }
    c->room = room;
}

/* FUN_004307e0 / YSF_00415bd0 (cdecl): the blob — two triangles (count + 2 within cap, unsigned; the count advanced before the vertex
 * pointer is tested: verts + count × 72, 0 fails with the count moved) — f = 1 − (at.y − ground) × the kind's blob rate (a
 * float), 0.25 below 0.25, 1 above 1 (NaN kept); at h = ground + 0.025 a quad about the point: the normal (0, 1, 0) to the
 * bit (+0.0 x and z) flat, x ± size, z ± size; else A = n × (0, 0, 1) and B = n × A normalised (0x4039a0), A.x, A.y, B.y,
 * B.z × size, the corners x ± A.x, z ∓ / ± B.z, y (A.y + h) ± B.y and (h − A.y) ± B.y (B.x, A.z dropped). u, v (0, 0),
 * (0, 1), (1, 0), (1, 1); the colour the alpha of m = its alpha × f — with list mode bit 3 grey under 0xFF (the byte of
 * 1 + m's bits), else the colour's rgb under (alpha × m + 1)'s float-bits alpha (the alpha twice); triangles 0 1 2, 3 2 1 */
int32_t shadow_blob(int32_t list, uint32_t rgba, const float *at, float size, float ground, int32_t kind, const float *n)
{
    rtrilist *L = &g_rquads->lists[list];
    const uint32_t used = L->count;
    if (used + 2 > L->cap) return SH_FULL;
    rvert24 *v = (rvert24 *)((uintptr_t)L->verts + used * 72u);
    L->count = used + 2;
    if (!v) return SH_FULL;
    float f = xf32(1.0L - ((long double)at[1] - ground) * g_gshadow.rate_blob[kind]);   /* in the first argument's slot */
    if (f < 0.25f) f = 0.25f;                                           /* fcom f, 0.25: test ah, 5; jp (NaN: kept); .rdata
                                                                         * 0x52d66c */
    else if (f > 1.0f) f = 1.0f;                                        /* fcomp f, 1: test ah, 41h; jnz (NaN: kept) */
    const float h = xf32((long double)ground + 0x1.99999ap-6);         /* fadd qword .rdata 0x52fd50 ((double)0.025f) */
    uint32_t n0, n1, n2;
    memcpy(&n0, &n[0], 4);
    memcpy(&n1, &n[1], 4);
    memcpy(&n2, &n[2], 4);
    if (!(n2 | n0) && n1 == 0x3f800000u) {
        const float x0 = xf32((long double)at[0] - size);
        v[2].x = x0;
        v[0].x = x0;
        const float x1 = xf32((long double)at[0] + size);
        v[3].x = x1;
        v[1].x = x1;
        const float z0 = xf32((long double)at[2] + size);
        v[1].z = z0;
        v[0].z = z0;
        const float z1 = xf32((long double)at[2] - size);
        v[3].z = z1;
        v[2].z = z1;
        v[0].y = h;
        v[1].y = h;
        v[2].y = h;
        v[3].y = h;
    } else {
        const float *Z = g_gshadow.zaxis;
        float A[3], B[3];                                               /* var_24 (then var_18) / var_1C */
        A[0] = xf32((long double)n[1] * Z[2] - (long double)n[2] * Z[1]);
        A[1] = xf32((long double)n[2] * Z[0] - (long double)n[0] * Z[2]);
        A[2] = xf32((long double)n[0] * Z[1] - (long double)Z[0] * n[1]);
        B[0] = xf32((long double)n[1] * A[2] - (long double)n[2] * A[1]);
        B[1] = xf32((long double)n[2] * A[0] - (long double)n[0] * A[2]);
        B[2] = xf32((long double)n[0] * A[1] - (long double)A[0] * n[1]);
        vec3_normalize(A, A);
        vec3_normalize(B, B);
        const float a0 = xf32((long double)A[0] * size);
        const float a1 = xf32((long double)A[1] * size);
        const float b1 = xf32((long double)B[1] * size);
        const float b2 = xf32((long double)size * B[2]);
        v[0].x = xf32((long double)at[0] + a0);
        v[0].z = xf32((long double)at[2] - b2);
        const long double up = (long double)a1 + h;                     /* kept in st */
        v[0].y = xf32(up - b1);
        v[1].x = xf32((long double)at[0] + a0);
        v[1].z = xf32((long double)at[2] + b2);
        v[1].y = xf32(up + b1);
        v[2].x = xf32((long double)at[0] - a0);
        v[2].z = xf32((long double)at[2] - b2);
        const long double dn = (long double)h - a1;                     /* kept in st */
        v[2].y = xf32(dn - b1);
        v[3].x = xf32((long double)at[0] - a0);
        v[3].z = xf32((long double)b2 + at[2]);
        v[3].y = xf32((long double)b1 + dn);
    }
    const float m = xf32((long double)g_u8f[rgba >> 24] * f);
    uint32_t col;
    if (L->mode & 8) col = grey(bits_byte(xf32(1.0L + m)));
    else {
        const float m2 = xf32((long double)g_u8f[rgba >> 24] * m);
        const uint32_t b = fbits(xf32(1.0L + m2));
        const uint32_t x = b << 9 | (0u - (b >> 30));
        col = ((x ^ rgba) & 0xffffffu) ^ x;
    }
    v[1].color = col;
    v[2].v = 0.0f;
    v[2].color = col;
    v[0].v = 0.0f;
    v[0].color = col;
    v[1].u = 0.0f;
    v[3].color = col;
    v[0].u = 0.0f;
    v[3].v = 1.0f;
    v[1].v = 1.0f;
    v[3].u = 1.0f;
    v[2].u = 1.0f;
    memcpy(&v[4], &v[2], sizeof *v);
    memcpy(&v[5], &v[1], sizeof *v);
    return 0;
}
