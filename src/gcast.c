/* gcast.c — the ray casts at the meshes' collision. See gcast.h. x87: each retail `fstp dword` forced (xf32), everything
 * else kept in long double as retail keeps it in st; compares decoded as retail branches (each one's NaN case noted); the
 * dword moves retail makes with integer registers are memcpy (no x87 load: a NaN's bits travel as they are). */
#include "gcast.h"
#include "gobj.h"
#include "rgoxx.h"
#include "sysapi.h"
#include <stddef.h>
#include <string.h>
#include <d3dx9math.h>

/* PORT-DEBT(cast-pairs, scaffold, 0x4cd460): the list's init (0x800 pairs through new[]) is not ported — the port's own
 * build starts from this static block of the same size; growing past it would hand a static block to delete_arr */
static gcpair s_pairs0[0x800];
static gcpair *s_pairs = s_pairs0;
static uint32_t s_cap = 0x800, s_n;
gcast_refs g_gcast = { &s_pairs, &s_cap, &s_n };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static const float FLT_MAX_F = 0x1.fffffep+127f;     /* .rdata 0x52f8d8 */

static void xform(float *out, const float *in, const D3DMATRIX *m)
{
    D3DXVec3TransformCoord((D3DXVECTOR3 *)out, (const D3DXVECTOR3 *)in, (const D3DXMATRIX *)m);
}

/* c = a × b in retail's x87 order (0x4375f0's and 0x4ccb80's inlined copies): each product and difference at the
 * precision control's width, each component stored as a float */
static void cross3(float *c, const float *a, const float *b)
{
    c[0] = xf32((long double)a[1] * b[2] - (long double)a[2] * b[1]);
    c[1] = xf32((long double)a[2] * b[0] - (long double)a[0] * b[2]);
    c[2] = xf32((long double)a[0] * b[1] - (long double)a[1] * b[0]);
}

/* (n.y·v.y + n.x·v.x) + n.z·v.z, stored as a float (the order 0x437540, 0x4cc9e0 and 0x4ccb80 sum in) */
static float ndot(const float *n, const float *v)
{
    return xf32((long double)n[1] * v[1] + (long double)n[0] * v[0] + (long double)n[2] * v[2]);
}

/* the cast over the live meshes (0x437aa0 and 0x437bd0 differ in the flag, the dispatcher and the per-mesh reset of the
 * ray's ends): the live list and its count read once; per mesh the identity flag kept in the argument slot (retail
 * writes it into the low byte of its own `gray *` argument) */
static uint8_t cast_meshes(gray *r, int c)
{
    float best = FLT_MAX_F;                                             /* var_24 */
    float a[3], b[3];                                                   /* var_C, var_18: the ray's ends as given */
    memcpy(a, r->a, sizeof a);
    memcpy(b, r->b, sizeof b);
    void **live = g_gobj.pool[GP_MESH].live;                            /* .data 0x559ef0 */
    const uint32_t n = g_gobj.pool[GP_MESH].n;                          /* .data 0x559ef4 */
    for (uint32_t i = 0; i < n; i++) {
        const gmeshobj *m = live[i];
        if (!(c ? m->cast_c : m->cast_a) || !m->collides) continue;
        if (c) {
            memcpy(r->a, a, sizeof a);
            memcpy(r->b, b, sizeof b);
        }
        const uint8_t ident = ((const gmeshobj *)live[i])->identity;
        if (!ident) ray_to_local(r, a, b, &((const gmeshobj *)live[i])->world_inv);
        else ray_set(r, a, b);
        if (c) mesh_ray_c(live[i], r);
        else mesh_ray_a(live[i], r);
        if (r->t < best) {                                              /* fcompp t, best: test ah,5 jp — NaN keeps best */
            best = r->t;
            r->idx = (int32_t)i;
            if (!ident) ray_hit_to_world(r, &((const gmeshobj *)live[i])->world);
            else if (r->rec) memcpy((uint8_t *)r + offsetof(gray, v), r->rec, sizeof(gtri));   /* rep movsd 0x18 */
        }
    }
    return r->rec != NULL;                                              /* xor eax, eax; setnz al */
}

/* FUN_00437aa0 (cdecl; AL: the ray holds a hit record): the ray cast at every live mesh with cast_a and collides — its
 * ends (a, b) into the mesh's local space (world_inv; identity: as they are), col_a's test (0x48ed20), the nearest t kept
 * with the mesh's index and the hit taken back to world space (0x4376b0; identity: the record copied) */
uint8_t ray_cast_a(gray *r) { return cast_meshes(r, 0); }

/* FUN_00437bd0 (cdecl; AL): the same at cast_c / col_c (0x48ed60), the ray's ends put back to the world ones before each
 * mesh */
uint8_t ray_cast_c(gray *r) { return cast_meshes(r, 1); }

/* FUN_00435f00 (thiscall, retn 0Ch): the ray's ends a, b through the matrix (D3DX), from = a, dir = b − a (each a float),
 * the three cached flags cleared */
void ray_to_local(gray *r, const float *a, const float *b, const D3DMATRIX *m)
{
    xform(r->a, a, m);
    xform(r->b, b, m);
    memcpy(r->from, r->a, sizeof r->from);
    r->unk_2e = 0;
    const float dx = xf32((long double)r->b[0] - r->a[0]);
    const float dy = xf32((long double)r->b[1] - r->a[1]);
    const float dz = xf32((long double)r->b[2] - r->a[2]);
    r->unit_ok = 0;
    r->len_ok = 0;
    r->unk_2e = 0;
    r->dir[0] = dx;
    r->dir[1] = dy;
    r->dir[2] = dz;
}

/* FUN_00435f90 (thiscall, retn 8): the same without a matrix (dword moves in retail's order) */
void ray_set(gray *r, const float *a, const float *b)
{
    memcpy(&r->a[0], &a[0], 4);
    memcpy(&r->a[1], &a[1], 4);
    memcpy(&r->a[2], &a[2], 4);
    memcpy(&r->b[0], &b[0], 4);
    memcpy(&r->b[1], &b[1], 4);
    uint32_t bz;
    memcpy(&bz, &b[2], 4);
    memcpy(&r->from[0], &r->a[0], 4);
    uint32_t fy;
    memcpy(&fy, &r->a[1], 4);
    memcpy(&r->b[2], &bz, 4);
    memcpy(&r->from[1], &fy, 4);
    r->unk_2e = 0;
    memcpy(&r->from[2], &r->a[2], 4);
    const float dx = xf32((long double)r->b[0] - r->a[0]);
    const float dy = xf32((long double)r->b[1] - r->a[1]);
    const float dz = xf32((long double)r->b[2] - r->a[2]);
    r->unit_ok = 0;
    r->len_ok = 0;
    r->unk_2e = 0;
    r->dir[0] = dx;
    r->dir[1] = dy;
    r->dir[2] = dz;
}

/* FUN_004376b0 (thiscall, retn 4): with a hit record, the record copied into the ray (+0x5C, 0x60 bytes), its corners
 * through the matrix in place, its normal / plane / centre redone (0x4375f0), the hit point through the matrix */
void ray_hit_to_world(gray *r, const D3DMATRIX *m)
{
    if (!r->rec) return;
    memcpy((uint8_t *)r + offsetof(gray, v), r->rec, sizeof(gtri));
    xform(r->v[0], r->v[0], m);
    xform(r->v[1], r->v[1], m);
    xform(r->v[2], r->v[2], m);
    tri_finish((gtri *)(void *)r->v);
    xform(r->hit, r->hit, m);
}

/* FUN_004375f0 (thiscall): the plane from (v0 − v1) × (v1 − v2) through corner 2 (0x437540), then the centre (0x435e90,
 * a tail jump) */
void tri_finish(gtri *t)
{
    const float *v2 = t->pl.p;
    float e1[3], e0[3], c[3];
    e1[0] = xf32((long double)t->v[1][0] - v2[0]);                      /* var_24.. */
    e1[1] = xf32((long double)t->v[1][1] - v2[1]);
    e1[2] = xf32((long double)t->v[1][2] - v2[2]);
    e0[0] = xf32((long double)t->v[0][0] - t->v[1][0]);                 /* var_18.. */
    e0[1] = xf32((long double)t->v[0][1] - t->v[1][1]);
    e0[2] = xf32((long double)t->v[0][2] - t->v[1][2]);
    cross3(c, e0, e1);
    plane_set(&t->pl, c);
    tri_center(t);
}

/* FUN_00437540 (thiscall, retn 4): len = |v| (stored as a float, in its argument slot); 0 < len: n = v × (1/len as a
 * float), each component a float; else (len ≤ 0, NaN) n = (0, 1, 0); d = −(n·p) stored as a float first (the argument
 * slot again) */
void plane_set(gplane *pl, const float *v)
{
    const float len = vec3_length(v);
    pl->len = len;
    if (0.0f < len) {                                                   /* fldz; fcom len: test ah,5 jp — NaN: (0, 1, 0) */
        const float inv = xf32(1.0L / len);
        const float nx = xf32((long double)v[0] * inv);
        const float ny = xf32((long double)v[1] * inv);
        const float nz = xf32((long double)inv * v[2]);
        pl->n[0] = nx;
        pl->n[1] = ny;
        pl->n[2] = nz;
    } else {
        pl->n[0] = 0.0f;
        pl->n[1] = 1.0f;
        pl->n[2] = 0.0f;
    }
    pl->d = -ndot(pl->n, pl->p);
}

/* FUN_00435e90 (thiscall): center = ((v0 + v1) + v2) × (double)(1/3.f), each step stored as a float */
void tri_center(gtri *t)
{
    float *c = t->center;
    memcpy(c, t->v[0], 12);
    c[0] = xf32((long double)t->v[1][0] + c[0]);
    c[1] = xf32((long double)t->v[1][1] + c[1]);
    c[2] = xf32((long double)t->v[1][2] + c[2]);
    c[0] = xf32((long double)t->pl.p[0] + c[0]);
    c[1] = xf32((long double)t->pl.p[1] + c[1]);
    c[2] = xf32((long double)t->pl.p[2] + c[2]);
    c[0] = xf32((long double)c[0] * 0x1.555556p-2);                     /* fld qword .rdata 0x52f920 */
    c[1] = xf32((long double)c[1] * 0x1.555556p-2);
    c[2] = xf32((long double)c[2] * 0x1.555556p-2);
}

/* the shared tail at .text 0x4e9880 (thiscall on the collision object, retn 4; 0x48ed00 / 0x48ed20 / 0x48ed60 jump into
 * it): the list emptied, the octree's leaves the segment a → b touches collected (0x4e9810), their triangles cast at
 * (0x4cd0e0: the ray's hit, t, rec) */
void coll_ray(const gmeshcol *c, gray *r)
{
    *g_gcast.n = 0;
    cnode_ray(c->root, r);
    cpairs_ray(r->hit, &r->t, &r->rec, r);
}

/* FUN_0048ed20 (thiscall, retn 4): col_a's cast, when it has one and collides */
void mesh_ray_a(gmeshobj *m, gray *r)
{
    const gmeshcol *c = m->col_a;
    if (c && m->collides) coll_ray(c, r);
}

/* FUN_0048ed60 (thiscall, retn 4): col_c's */
void mesh_ray_c(gmeshobj *m, gray *r)
{
    const gmeshcol *c = m->col_c;
    if (c && m->collides) coll_ray(c, r);
}

/* FUN_004e9810 (thiscall, retn 4; AL unused): a node an end of the segment is in (0x4e8d10), or the segment crosses
 * (0x4e9090): a leaf's triangles appended to the list, an inner node's children in turn */
void cnode_ray(const gcnode *nd, gray *r)
{
    if (!cbox_ends_in(nd->box, r->a, r->b) && !cbox_seg(r->a, r->b, nd->box)) return;
    if (nd->ntri) {
        cpairs_push(nd->tris, nd->ntri);
        return;
    }
    const uint32_t k = nd->nchild;
    for (uint32_t i = 0; i < k; i++) cnode_ray(nd->child[i], r);
}

/* FUN_004e8c00 (cdecl): the pair appended (the list grown when full: n ≥ cap, unsigned) */
void cpairs_push(gtri **tris, uint32_t n)
{
    const gcast_refs *g = &g_gcast;
    if (*g->n >= *g->cap) cpairs_grow();
    (*g->pairs)[*g->n].tris = tris;
    (*g->pairs)[*g->n].n = n;
    ++*g->n;
}

/* FUN_004cc540: cap doubled (stored first), a new[] block of cap pairs (the size −1 when cap × 8 overflows), the n pairs
 * copied over, the old block (if any) deleted */
void cpairs_grow(void)
{
    const gcast_refs *g = &g_gcast;
    const uint32_t cap = *g->cap * 2u;
    *g->cap = cap;
    const uint64_t size = (uint64_t)cap * 8u;
    gcpair *p = g_sys.new_arr(size >> 32 ? 0xffffffffu : (uint32_t)size);
    gcpair *old = *g->pairs;
    const uint32_t used = *g->n * 8u;
    if (used) memcpy(p, old, used);                                     /* _memcpy (0 bytes: nothing to copy) */
    if (old) g_sys.delete_arr(old);
    *g->pairs = p;
}

/* FUN_004e8d10 (thiscall on the node, retn 8; AL): p or q within the box, faces included (a NaN coordinate: not within) */
uint8_t cbox_ends_in(const float *box, const float *p, const float *q)
{
    /* each axis: fcompp min, x: test ah,41h jp; fcompp max, x: test ah,1 jnz — out unless min ≤ x and max ≥ x, ordered */
    if (box[0] <= p[0] && box[3] >= p[0] && box[1] <= p[1] && box[4] >= p[1] && box[2] <= p[2] && box[5] >= p[2]) return 1;
    if (box[0] <= q[0] && box[3] >= q[0] && box[1] <= q[1] && box[4] >= q[1] && box[2] <= q[2] && box[5] >= q[2]) return 1;
    return 0;
}

/* FUN_004e9090 (cdecl; AL): the segment p → q crosses a face of the box — d = q − p (floats); per axis, y then z then x,
 * the one face the direction faces (d > 0: the max face, d < 0: the min one; d = 0 or NaN: none) when p and q straddle
 * its plane (the product of their distances < 0, or NaN), the point p + s·d (s a float, the other two coordinates
 * floats) tested against the face's rectangle. Retail quirks kept: s is the negated parameter ((p − plane) / d, so the
 * point lies mirrored behind p); the z max face's test is inverted (a hit when the point is outside the x range and
 * outside the y range). Retail's rectangle bounds are min − 0 / max + 0 (a zero kept in st): the same compares. */
uint8_t cbox_seg(const float *p, const float *q, const float *box)
{
    const float dx = xf32((long double)q[0] - p[0]);
    const float dy = xf32((long double)q[1] - p[1]);
    const float dz = xf32((long double)q[2] - p[2]);
    float s, x, y, z;

    if (dy > 0.0f) {                                                    /* fcom dy, 0: test ah,41h jnz — NaN: below */
        if (((long double)p[1] - box[4]) * ((long double)q[1] - box[4]) >= 0) goto zf;   /* test ah,1 jz: NaN goes on */
        s = xf32(((long double)p[1] - box[4]) / dy);                    /* in its argument slot q */
    } else {
        if (!(-0.0f > dy)) goto zf;                                     /* fcomp −0.0f .rdata 0x531170: test ah,41h jnz */
        if (((long double)box[1] - p[1]) * ((long double)box[1] - q[1]) >= 0) goto zf;
        s = xf32(-(((long double)box[1] - p[1]) / dy));
    }
    x = xf32((long double)dx * s + p[0]);
    if (x < box[0]) goto zf;                                            /* test ah,5 jnp: an ordered less misses */
    if (box[3] < x) goto zf;
    z = xf32((long double)s * dz + p[2]);
    if (z < box[2]) goto zf;
    if (box[5] < z) goto zf;
    return 1;

zf:
    if (0.0f < dz) {                                                    /* fldz; fcomp dz: test ah,5 jp — NaN: below */
        if (((long double)p[2] - box[5]) * ((long double)q[2] - box[5]) >= 0) goto xf;
        s = xf32(((long double)p[2] - box[5]) / dz);
        x = xf32((long double)s * dx + p[0]);
        if (x >= box[0] && box[3] >= x) goto xf;                        /* test ah,1 jnz / jz: an ordered x within skips */
        y = xf32((long double)s * dy + p[1]);
        if (y >= box[1] && box[4] >= y) goto xf;
        return 1;
    }
    if (!(-0.0f > dz)) goto xf;
    if (((long double)box[2] - p[2]) * ((long double)box[2] - q[2]) >= 0) goto xf;
    s = xf32(-(((long double)box[2] - p[2]) / dz));
    x = xf32((long double)s * dx + p[0]);
    if (x < box[0]) goto xf;
    if (box[3] < x) goto xf;
    y = xf32((long double)s * dy + p[1]);
    if (y < box[1]) goto xf;
    if (box[4] < y) goto xf;
    return 1;

xf:
    if (0.0f < dx) {                                                    /* fldz; fcomp dx: test ah,5 jp */
        if (((long double)p[0] - box[3]) * ((long double)q[0] - box[3]) >= 0) return 0;
        s = xf32(((long double)p[0] - box[3]) / dx);                    /* fdivrp st(2) */
    } else {
        if (!(-0.0f > dx)) return 0;
        const long double a = (long double)box[0] - p[0];               /* kept in st for the product and the quotient */
        if (((long double)box[0] - q[0]) * a >= 0) return 0;
        s = xf32(-(a / dx));
    }
    y = xf32((long double)dy * s + p[1]);
    if (y < box[1]) return 0;
    if (box[4] < y) return 0;
    z = xf32((long double)dz * s + p[2]);
    if (z < box[2]) return 0;
    if (z > box[5]) return 0;                                           /* fcompp z, max: test ah,41h jz — NaN: a hit */
    return 1;
}

/* FUN_004cd0e0 (cdecl): the listed leaves' triangles cast at — marks cleared, *t = FLT_MAX; each triangle once (marked):
 * its plane's distance tt along the unit direction (0x4cc9e0), kept when 0 < tt ≤ |dir| (len, unit cached in the ray);
 * the point from + unit·tt (floats) within its edges (0x4ccb80, 1e-5 slack); the nearest: *t, the point, the record */
void cpairs_ray(float *hit, float *t, const void **rec, gray *r)
{
    const gcast_refs *g = &g_gcast;
    const uint32_t np = *g->n;                                          /* var_1C, read once */
    const gcpair *pairs = *g->pairs;
    for (uint32_t i = 0; i < np; i++) {
        const uint32_t n = pairs[i].n;
        gtri **tris = pairs[i].tris;
        for (uint32_t j = 0; j < n; j++) tris[j]->mark = 0;
        if (n) pairs = *g->pairs;                                       /* edi reloaded after a non-empty run */
    }
    *t = FLT_MAX_F;
    pairs = *g->pairs;                                                  /* eax (4cd145) */
    for (uint32_t i = 0; i < np; i++) {
        const uint32_t n = pairs[i].n;                                  /* var_20 */
        gtri **tris = pairs[i].tris;
        for (uint32_t j = 0; j < n; j++) {
            gtri *tr = tris[j];
            if (tr->mark) continue;
            tr->mark = 1;
            float tt;                                                   /* var_28 */
            if (!plane_ray(&tr->pl, r, &tt)) continue;
            if (tt <= 0.0f) continue;                                   /* fcom tt, 0: test ah,41h jnp — NaN goes on */
            if (!r->len_ok) {
                r->len = vec3_length(r->dir);
                r->len_ok = 1;
            }
            if (r->len < tt) continue;                                  /* fcomp len, tt: test ah,5 jnp — NaN goes on */
            if (!r->unit_ok) {
                vec3_normalize(r->unit, r->dir);
                r->unit_ok = 1;
            }
            const float ox = xf32((long double)r->unit[0] * tt);
            const float oy = xf32((long double)r->unit[1] * tt);
            const float oz = xf32((long double)tt * r->unit[2]);
            float at[3];                                                /* var_18 */
            at[0] = xf32((long double)r->from[0] + ox);
            at[1] = xf32((long double)r->from[1] + oy);
            at[2] = xf32((long double)r->from[2] + oz);
            if (!tri_has_point(tr, at, 1e-5f)) continue;                /* .rdata 0x532bc0 */
            if (tt < *t) {                                              /* fcom tt, *t: test ah,5 jp — NaN: no */
                *t = tt;
                memcpy(hit, at, sizeof at);
                *rec = tr;
            }
        }
        if (n) pairs = *g->pairs;                                       /* eax reloaded after a run (4cd298) */
    }
}

/* FUN_004cc9e0 (thiscall on the plane, retn 8; AL): *t = 0; unit cached; den = n·unit (a float, in the argument slot t)
 * — 0: no; else *t = −((n·from as a float) + d) / den */
uint8_t plane_ray(const gplane *pl, gray *r, float *t)
{
    *t = 0.0f;
    if (!r->unit_ok) {
        vec3_normalize(r->unit, r->dir);
        r->unit_ok = 1;
    }
    const float den = ndot(pl->n, r->unit);
    if (den == 0.0f) return 0;                                          /* fucom den, 0: test ah,44h jp — NaN goes on */
    const float num = ndot(pl->n, r->from);
    *t = xf32(-(((long double)num + pl->d) / den));
    return 1;
}

/* FUN_004ccb80 (thiscall on the triangle, retn 8; AL): p within the triangle — for each edge (v0 → v2, v1 → v0,
 * v2 → v1) n · ((p − vi) × (vj − vi)) (a float, in the argument slot p) not below −eps (in the slot eps); NaN passes */
uint8_t tri_has_point(const gtri *t, const float *p, float eps)
{
    const float *v0 = t->v[0], *v1 = t->v[1], *v2 = t->pl.p, *n = t->pl.n;
    float e[3], w[3], c[3];
    e[0] = xf32((long double)v2[0] - v0[0]);
    e[1] = xf32((long double)v2[1] - v0[1]);
    e[2] = xf32((long double)v2[2] - v0[2]);
    w[0] = xf32((long double)p[0] - v0[0]);
    w[1] = xf32((long double)p[1] - v0[1]);
    w[2] = xf32((long double)p[2] - v0[2]);
    cross3(c, w, e);
    const float neg = -eps;
    if (neg > ndot(n, c)) return 0;                                     /* fcom −eps, s: test ah,41h jnz */
    e[0] = xf32((long double)v0[0] - v1[0]);
    e[1] = xf32((long double)v0[1] - v1[1]);
    e[2] = xf32((long double)v0[2] - v1[2]);
    w[0] = xf32((long double)p[0] - v1[0]);
    w[1] = xf32((long double)p[1] - v1[1]);
    w[2] = xf32((long double)p[2] - v1[2]);
    cross3(c, w, e);
    if (ndot(n, c) < neg) return 0;                                     /* fcomp s, −eps: test ah,5 jnp */
    e[0] = xf32((long double)v1[0] - v2[0]);
    e[1] = xf32((long double)v1[1] - v2[1]);
    e[2] = xf32((long double)v1[2] - v2[2]);
    w[0] = xf32((long double)p[0] - v2[0]);
    w[1] = xf32((long double)p[1] - v2[1]);
    w[2] = xf32((long double)p[2] - v2[2]);
    cross3(c, w, e);
    if (ndot(n, c) < neg) return 0;                                     /* fcompp s, −eps: test ah,5 jnp */
    return 1;
}
