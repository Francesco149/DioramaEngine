/* gcast.c — the ray casts at the meshes' collision. See gcast.h. x87: each retail `fstp dword` forced (xf32), everything
 * else kept in long double as retail keeps it in st; compares decoded as retail branches (each one's NaN case noted); the
 * dword moves retail makes with integer registers are memcpy (no x87 load: a NaN's bits travel as they are). */
#include "gcast.h"
#include "gobj.h"
#include "rgoxx.h"
#include "sysapi.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#include <d3dx9math.h>

/* the port's own build's list: empty until 0x4cd460 (gengine.c cast_tables_init) gives it its new[] block (retail .bss) */
static gcpair *s_pairs;
static uint32_t s_cap, s_n;
gcast_refs g_gcast = { &s_pairs, &s_cap, &s_n };

#ifdef DE_GAME_YSF
const gpool *g_gcast_meshes;                         /* 0x58ecf0 */
#define MESHES (*g_gcast_meshes)
#else
#define MESHES g_gobj.pool[GP_MESH]
#endif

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
#ifdef DE_GAME_YSF
    gray keep;                                                          /* (0xC0 bytes) the ray before the mesh's cast */
#endif
    float best = FLT_MAX_F;                                             /* var_24 */
    float a[3], b[3];                                                   /* var_C, var_18: the ray's ends as given */
    memcpy(a, r->a, sizeof a);
    memcpy(b, r->b, sizeof b);
    void **live = MESHES.live;                            /* .data 0x559ef0 */
    const uint32_t n = MESHES.n;                          /* .data 0x559ef4 */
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
#ifdef DE_GAME_YSF
        memcpy(&keep, r, sizeof keep);
#endif
        if (c) mesh_ray_c(live[i], r);
        else mesh_ray_a(live[i], r);
#ifdef DE_GAME_YSF
        if (!(r->t < best)) {                                           /* no nearer hit: the ray as it was, whole */
            memcpy(r, &keep, sizeof keep);
            continue;
        }
#endif
        if (r->t < best) {                                              /* fcompp t, best: test ah,5 jp — NaN keeps best */
            best = r->t;
            r->idx = (int32_t)i;
            if (!ident) ray_hit_to_world(r, &((const gmeshobj *)live[i])->world);
            else if (r->rec) memcpy((uint8_t *)r + offsetof(gray, v), r->rec, sizeof(gtri));   /* rep movsd 0x18 */
        }
    }
    return r->rec != NULL;                                              /* xor eax, eax; setnz al */
}

/* FUN_00437aa0 / YSF_0041c870 (cdecl; AL: the ray holds a hit record): the ray cast at every live mesh with cast_a and collides — its
 * ends (a, b) into the mesh's local space (world_inv; identity: as they are), col_a's test (0x48ed20), the nearest t kept
 * with the mesh's index and the hit taken back to world space (0x4376b0; identity: the record copied). Felghana: a mesh with no nearer hit
 * leaves the ray (its ends, record) as it was before that mesh */
uint8_t ray_cast_a(gray *r) { return cast_meshes(r, 0); }

/* FUN_00437bd0 / YSF_0041ca20 (cdecl; AL): the same at cast_c / col_c (0x48ed60), the ray's ends put back to the world ones before each
 * mesh */
uint8_t ray_cast_c(gray *r) { return cast_meshes(r, 1); }

/* FUN_00435f00 / YSF_0041de00 (thiscall, retn 0Ch): the ray's ends a, b through the matrix (D3DX), from = a, dir = b − a (each a float),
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

/* FUN_00435f90 / YSF_00416ff0 (thiscall, retn 8): the same without a matrix (dword moves in retail's order) */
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

/* FUN_004376b0 / YSF_0041dda0 (thiscall, retn 4): with a hit record, the record copied into the ray (+0x5C, 0x60 bytes), its corners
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

/* FUN_004375f0 / YSF_0041dcd0 (thiscall): the plane from (v0 − v1) × (v1 − v2) through corner 2 (0x437540), then the centre (0x435e90,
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

/* FUN_00437540 / YSF_0041dbd0 (thiscall, retn 4): len = |v| (stored as a float, in its argument slot); 0 < len: n = v × (1/len as a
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

/* FUN_00435e90 / YSF_0041dc60 (thiscall): center = ((v0 + v1) + v2) × (double)(1/3.f), each step stored as a float */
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

/* FUN_004e9810 / YSF_005269e0 (thiscall, retn 4; AL unused): a node an end of the segment is in (0x4e8d10), or the segment crosses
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

/* FUN_004cc540 / YSF_00510860: cap doubled (stored first), a new[] block of cap pairs (the size −1 when cap × 8 overflows), the n pairs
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

/* FUN_004e8d10 / YSF_00526780 (thiscall on the node, retn 8; AL): p or q within the box, faces included (a NaN coordinate: not within) */
uint8_t cbox_ends_in(const float *box, const float *p, const float *q)
{
    /* each axis: fcompp min, x: test ah,41h jp; fcompp max, x: test ah,1 jnz — out unless min ≤ x and max ≥ x, ordered */
    if (box[0] <= p[0] && box[3] >= p[0] && box[1] <= p[1] && box[4] >= p[1] && box[2] <= p[2] && box[5] >= p[2]) return 1;
    if (box[0] <= q[0] && box[3] >= q[0] && box[1] <= q[1] && box[4] >= q[1] && box[2] <= q[2] && box[5] >= q[2]) return 1;
    return 0;
}

/* FUN_004e9090 / YSF_00526c30 (cdecl; AL): the segment p → q crosses a face of the box — d = q − p (floats); per axis, y then z then x,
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

/* FUN_004cd0e0 / YSF_00512750 (cdecl): the listed leaves' triangles cast at — marks cleared, *t = FLT_MAX; each triangle once (marked):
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

/* FUN_004cc9e0 / YSF_00510190 (thiscall on the plane, retn 8; AL): *t = 0; unit cached; den = n·unit (a float, in the argument slot t)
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

/* FUN_004ccb80 / YSF_00510330 (thiscall on the triangle, retn 8; AL): p within the triangle — for each edge (v0 → v2, v1 → v0,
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

/* FUN_004e8140 / YSF_00525a30 (cdecl; AL): the ray from + s·dir against the triangle v0 v1 v2, front faces only (Möller–Trumbore):
 * e1 = v1 − v0, e2 = v2 − v0, p = dir × e2, det = p · e1 below 2^-23 (.rdata 0x52ff38) misses; w = from − v0, u = p · w
 * (stored to *u first) below 0 or above det misses, q = w × e1, v = dir · q (stored to *v) below 0 or u + v (st, not
 * stored) above det misses; else inv = 1 / det (a float), *t = (q · e2) · inv, *u ·= inv, *v = inv · *v. Every vector and
 * dot a float; NaN compares pass (fcomp: test ah,41h je / test ah,5 jnp) */
uint8_t ray_tri(const float *from, const float *dir, const float *v0, const float *v1, const float *v2, float *t, float *u,
                float *v)
{
    float e1[3], e2[3], p[3], w[3], q[3];
    for (int i = 0; i < 3; i++) e1[i] = xf32((long double)v1[i] - v0[i]);
    for (int i = 0; i < 3; i++) e2[i] = xf32((long double)v2[i] - v0[i]);
    cross3(p, dir, e2);
    const float det = ndot(p, e1);
    if (0x1p-23f > det) return 0;                                       /* fld eps; fcomp det: test ah,41h je */
    for (int i = 0; i < 3; i++) w[i] = xf32((long double)from[i] - v0[i]);
    const float uu = ndot(p, w);
    *u = uu;
    if (0.0f > uu) return 0;                                            /* fldz; fcomp u: test ah,41h je */
    if (det < uu) return 0;                                             /* fld det; fcompp: test ah,5 jnp */
    cross3(q, w, e1);
    const float vv = ndot(dir, q);
    *v = vv;
    if (0.0f > vv) return 0;
    if (det < (long double)vv + *u) return 0;                           /* fadd [u]; fld det; fcom: test ah,5 jnp */
    const float inv = xf32(1.0L / det);
    *t = xf32((long double)ndot(q, e2) * inv);
    *u = xf32((long double)*u * inv);
    *v = xf32((long double)inv * *v);
    return 1;
}

/* ===== the collision sweep (0x437020 and its callees). gseg is the 0x30-byte head gray, gsweep and the stack planes
 * share; a stack head handed to plane_ray (typed on gray; it reads only the head) is a gsegray. ===== */

typedef union gsegray {                   /* port-only: a stack head plane_ray can take (retail: 0x30 bytes) */
    gseg s;
    gray r;
} gsegray;

/* the contacts' and the skip list's blocks: 0x4cd460's (gengine.c cast_tables_init); the scaled triangles' block starts empty */
static gscontact *s_hits;
static gtri **s_skip;
static gtri *s_tris;
static uint32_t s_ntris, s_tcap, s_hcap, s_nskip, s_scap, s_nhits;
gcast_sweep_refs g_gcast_sweep = { &s_tris, &s_ntris, &s_tcap, &s_hits, &s_hcap, &s_skip, &s_nskip, &s_scap, &s_nhits };

/* the head's unit, as 0x4cc950 and the inlined copies cache it */
static void seg_unit_ok(gseg *h)
{
    if (!h->unit_ok) {
        vec3_normalize(h->unit, h->dir);
        h->unit_ok = 1;
    }
}

/* the mesh's model (+0x1E0, a pointer gupdate.h's gmeshobj keeps in unk_1e0): its bounding radius at +0xA0 */
static float mesh_radius(const gmeshobj *m)
{
    const uint8_t *mdl;
    memcpy(&mdl, m->unk_1e0, sizeof mdl);
    float r;
    memcpy(&r, mdl + 0xa0, 4);
    return r;
}

#ifdef DE_GAME_YSF
/* the new push is shorter than the kept one (both squared lengths floats; fcompp old, new: test ah,41h jnz; NaN: not) */
static int sweep_shorter(const gsweep *old, const gsweep *s)
{
    const float n2 = xf32(((long double)s->push[1] * s->push[1] + (long double)s->push[0] * s->push[0]) + (long double)s->push[2] * s->push[2]);
    const float o2 = xf32(((long double)old->push[1] * old->push[1] + (long double)old->push[0] * old->push[0]) + (long double)old->push[2] * old->push[2]);
    return o2 > n2;
}
#endif

/* FUN_00437020 / YSF_0041cc00 (cdecl; AL: push ends (0, 0, 0), full EAX 0 / 1): the sphere swept at every live mesh with cast_a and
 * collides — the live list and its count read once, a and b (the world start and end) saved, r² as a float; per mesh a
 * put back; past live[0] (the list's index, not the first swept) one whose model radius is not 0 (NaN: measured) is
 * skipped when 1.5 × (radius² + r²) < |position − a|² (NaN: swept); the start / end into its local space (world_inv;
 * identity: as they are), col_a's sweep
 * (0x48ed40), res / push back to world space (identity: as they are), the next end b = a + push. Retail keeps the radius,
 * the squared distance and the radius² in its own argument slot (the caller's pushed `gsweep *`). Felghana (both sweeps): live[0]'s result is left
 * in its local space and b unchanged; a later mesh's counts only when its push is shorter than before it, else the sweep is put back */
uint8_t sweep_meshes(gsweep *s)
{
    void **live = MESHES.live;                            /* ebp, .data 0x559ef0 */
    float a[3], b[3];                                                   /* var_30, var_24 */
    memcpy(a, s->a, sizeof a);
    const float rr = xf32((long double)s->r[0] * s->r[0]);              /* var_38 */
    memcpy(b, s->b, sizeof b);
    const uint32_t n = MESHES.n;                          /* .data 0x559ef4, var_34 */
#ifdef DE_GAME_YSF
    gsweep keep;                                                        /* (0x6C bytes) the sweep before the mesh's */
#endif
    for (uint32_t i = 0; i < n; i++) {
        gmeshobj *m = live[i];
        if (!m->cast_a || !m->collides) continue;
        memcpy(s->a, a, sizeof a);
        m = live[i];
        const float rad = mesh_radius(m);                               /* arg_0 */
        if (i > 0 && rad != 0.0f) {                                     /* fucom rad, 0: test ah,44h jnp — NaN measures */
            float d[3];                                                 /* var_18 */
            d[0] = xf32((long double)m->xform._41 - s->a[0]);
            d[1] = xf32((long double)m->xform._42 - s->a[1]);
            d[2] = xf32((long double)m->xform._43 - s->a[2]);
            const float dd = xf32(((long double)d[0] * d[0] + (long double)d[1] * d[1]) + (long double)d[2] * d[2]);
            const float r2 = xf32((long double)rad * rad);
            if (((long double)r2 + rr) * 1.5L < dd) continue;           /* fmul qword 1.5 (.rdata 0x52fde8); fcompp:
                                                                         * test ah,5 jnp — NaN sweeps */
        }
        const uint8_t ident = m->identity;                              /* bl */
        if (!ident) sweep_to_local(s, a, b, &m->world_inv);
        else sweep_set(s, a, b);
#ifdef DE_GAME_YSF
        memcpy(&keep, s, sizeof keep);
#endif
        mesh_sweep_a(live[i], s);
#ifdef DE_GAME_YSF
        if (i == 0) continue;                                           /* its result stays in its local space */
        if (!sweep_shorter(&keep, s)) {
            memcpy(s, &keep, sizeof keep);
            continue;
        }
#endif
        if (!ident) sweep_to_world(s, &((gmeshobj *)live[i])->world);
        b[0] = xf32((long double)s->push[0] + a[0]);
        b[1] = xf32((long double)s->push[1] + a[1]);
        b[2] = xf32((long double)s->push[2] + a[2]);
    }
    /* fldz; fcom push: test ah,44h jp — unequal or NaN: 0 */
    return s->push[0] == 0.0f && s->push[1] == 0.0f && s->push[2] == 0.0f;
}

/* FUN_00437220 / YSF_0041ced0 (cdecl; EAX 0 / 1: push ends (0, 0, 0)): the sphere swept at every live mesh with cast_c and collides (col_c)
 * — 0x437020's twin with three differences: no put-back of a per mesh (the distance test past live[0] measures from the
 * sweep's a as the previous mesh left it: its local space), no identity shortcut (always pre × xform, D3DXMatrixMultiply,
 * and its inverse, D3DXMatrixInverse), and col_c's sweep (0x48ed80). r² a float; a model radius of 0 (fucom: equal; NaN
 * measures) sweeps; else 1.5 × (radius² + r²) < |position − a|² (fcompp: test ah,5 jnp — NaN sweeps) skips; the next end b
 * = a + push (floats) */
uint8_t sweep_meshes_c(gsweep *s)
{
    float a[3], b[3];
    const float rr = xf32((long double)s->r[0] * s->r[0]);
    memcpy(a, s->a, sizeof a);
    memcpy(b, s->b, sizeof b);
    void **live = MESHES.live;                            /* .data 0x559ef0 */
    const uint32_t n = MESHES.n;                          /* .data 0x559ef4 */
#ifdef DE_GAME_YSF
    gsweep keep;                                                        /* (0x6C bytes) the sweep before the mesh's */
#endif
    for (uint32_t i = 0; i < n; i++) {
        gmeshobj *m = live[i];
        if (!m->cast_c || !m->collides) continue;
        const float rad = mesh_radius(m);
        if (i > 0 && rad != 0.0f) {
            float d[3];
            d[0] = xf32((long double)m->xform._41 - s->a[0]);
            d[1] = xf32((long double)m->xform._42 - s->a[1]);
            d[2] = xf32((long double)m->xform._43 - s->a[2]);
            const float dd = xf32(((long double)d[1] * d[1] + (long double)d[0] * d[0]) + (long double)d[2] * d[2]);
            const float r2 = xf32((long double)rad * rad);
            if (((long double)r2 + rr) * 1.5L < dd) continue;           /* qword .rdata 0x52fde8 */
        }
        D3DXMATRIX P, Q, R;
        D3DXMatrixMultiply(&P, (const D3DXMATRIX *)&m->pre, (const D3DXMATRIX *)&m->xform);
        Q = P;
        D3DXMatrixInverse(&R, NULL, &Q);
        sweep_to_local(s, a, b, (const D3DMATRIX *)&R);
#ifdef DE_GAME_YSF
        memcpy(&keep, s, sizeof keep);
#endif
        mesh_sweep_c(live[i], s);
#ifdef DE_GAME_YSF
        if (i == 0) continue;                                           /* its result stays in its local space */
        if (!sweep_shorter(&keep, s)) {
            memcpy(s, &keep, sizeof keep);
            continue;
        }
#endif
        sweep_to_world(s, (const D3DMATRIX *)&Q);
        b[0] = xf32((long double)s->push[0] + a[0]);
        b[1] = xf32((long double)s->push[1] + a[1]);
        b[2] = xf32((long double)s->push[2] + a[2]);
    }
    return s->push[0] == 0.0f && s->push[1] == 0.0f && s->push[2] == 0.0f;
}

/* FUN_0048ed80 (thiscall, retn 4): col_c's sweep, when it has one and collides */
void mesh_sweep_c(gmeshobj *m, gsweep *s)
{
    const gmeshcol *c = m->col_c;
    if (c && m->collides) coll_sweep(c, s);
}

/* FUN_00436040 / YSF_0041db50 (thiscall, retn 0Ch): a, b through the matrix into the sweep's a, b (D3DX), from = a, move = b − a (each a
 * float), the three cached flags cleared (ray_to_local's twin at the sweep's offsets) */
void sweep_to_local(gsweep *s, const float *a, const float *b, const D3DMATRIX *m)
{
    xform(s->a, a, m);
    xform(s->b, b, m);
    memcpy(s->from, s->a, sizeof s->from);
    s->ud_ok = 0;
    const float dx = xf32((long double)s->b[0] - s->a[0]);
    const float dy = xf32((long double)s->b[1] - s->a[1]);
    const float dz = xf32((long double)s->b[2] - s->a[2]);
    s->unit_ok = 0;
    s->len_ok = 0;
    s->ud_ok = 0;
    s->move[0] = dx;
    s->move[1] = dy;
    s->move[2] = dz;
}

/* FUN_004360d0 / YSF_0041da60 (thiscall, retn 4): push = res + push (floats), res and push through the matrix in place (D3DX), push −=
 * res (floats): the end and the move back to world space */
void sweep_to_world(gsweep *s, const D3DMATRIX *m)
{
    s->push[0] = xf32((long double)s->res[0] + s->push[0]);
    s->push[1] = xf32((long double)s->res[1] + s->push[1]);
    s->push[2] = xf32((long double)s->res[2] + s->push[2]);
    xform(s->res, s->res, m);
    xform(s->push, s->push, m);
    s->push[0] = xf32((long double)s->push[0] - s->res[0]);
    s->push[1] = xf32((long double)s->push[1] - s->res[1]);
    s->push[2] = xf32((long double)s->push[2] - s->res[2]);
}

/* FUN_00436130 / YSF_0041dac0 (thiscall, retn 8): the same without a matrix (dword moves in retail's order) */
void sweep_set(gsweep *s, const float *a, const float *b)
{
    memcpy(&s->a[0], &a[0], 4);
    memcpy(&s->a[1], &a[1], 4);
    memcpy(&s->a[2], &a[2], 4);
    memcpy(&s->b[0], &b[0], 4);
    memcpy(&s->b[1], &b[1], 4);
    uint32_t bz;
    memcpy(&bz, &b[2], 4);
    memcpy(&s->from[0], &s->a[0], 4);
    uint32_t fy;
    memcpy(&fy, &s->a[1], 4);
    memcpy(&s->b[2], &bz, 4);
    memcpy(&s->from[1], &fy, 4);
    s->ud_ok = 0;
    memcpy(&s->from[2], &s->a[2], 4);
    const float dx = xf32((long double)s->b[0] - s->a[0]);
    const float dy = xf32((long double)s->b[1] - s->a[1]);
    const float dz = xf32((long double)s->b[2] - s->a[2]);
    s->unit_ok = 0;
    s->len_ok = 0;
    s->ud_ok = 0;
    s->move[0] = dx;
    s->move[1] = dy;
    s->move[2] = dz;
}

/* FUN_0048ed40 (thiscall, retn 4): col_a's sweep, when it has one and collides */
void mesh_sweep_a(gmeshobj *m, gsweep *s)
{
    const gmeshcol *c = m->col_a;
    if (c && m->collides) coll_sweep(c, s);
}

/* the shared tail at .text 0x4e97a0 (thiscall on the collision object, retn 4; 0x48ed40 / 0x48ed80 jump into it): the
 * pair list emptied, the leaves whose grown box holds an end collected (0x4e9740), the slide (0x4ce4d0: res, push, the
 * sweep's head, its radii) */
void coll_sweep(const gmeshcol *c, gsweep *s)
{
    *g_gcast.n = 0;
    cnode_sweep(c->root, s);
    sweep_slide(s->res, s->push, (const gseg *)(const void *)s, s->r);
}

/* FUN_004e9740 / YSF_00526960 (thiscall, retn 4): a node whose box grown by r[0] holds a or b (0x4e9620; no segment test, unlike the
 * ray's walk): a leaf's triangles appended to the list, an inner node's children in turn */
void cnode_sweep(const gcnode *nd, const gsweep *s)
{
    if (!cbox_ends_in_r(nd->box, s->a, s->b, s->r[0])) return;
    if (nd->ntri) {
        cpairs_push(nd->tris, nd->ntri);
        return;
    }
    const uint32_t k = nd->nchild;
    for (uint32_t i = 0; i < k; i++) cnode_sweep(nd->child[i], s);
}

/* FUN_004e9620 / YSF_00526840 (thiscall on the box, retn 0Ch; AL): the box grown by r (each bound a float: min − r, max + r) holds p or
 * q, faces included (a NaN coordinate: not held) */
uint8_t cbox_ends_in_r(const float *box, const float *p, const float *q, float r)
{
    const float lx = xf32((long double)box[0] - r), ly = xf32((long double)box[1] - r), lz = xf32((long double)box[2] - r);
    const float hx = xf32((long double)box[3] + r), hy = xf32((long double)box[4] + r), hz = xf32((long double)r + box[5]);
    /* p: fcom lo, x: test ah,41h jp; the rest test ah,1 jnz (x below lo) / ah,41h jp (x above hi): out unless ordered */
    if (lx <= p[0] && p[0] <= hx && p[1] >= ly && p[1] <= hy && p[2] >= lz && p[2] <= hz) return 1;
    if (q[0] >= lx && q[0] <= hx && q[1] >= ly && q[1] <= hy && q[2] >= lz && q[2] <= hz) return 1;
    return 0;
}

/* FUN_004ce4d0 / YSF_00511980 (cdecl; EAX: res): the slide, in the space where the sphere is a unit one — r[0] kept, the head copied,
 * 1 / r per axis (floats); the listed leaves' triangle total (pairs summed two at a time, signed n ≥ 2) sizes the scaled
 * block (grown to twice the total when short: old deleted first, new[] of cap × 0x60, −1 on overflow; then all cap × 0x60
 * bytes zeroed), each listed triangle once (marks) scaled by 1 / r[0] into it; the head's move and from scaled per axis,
 * its flags cleared, kept as it starts (var_30); the skip list and the scaled marks cleared. Up to 15 passes: |move|
 * (cached) < 1e-5: done; push = move; the contacts (0x4cd810); none: from += move, done; skip list and marks cleared;
 * the first contact embedded: from −= n × t; else from += unit × t, then one contact: move = the plane's projections of
 * from + move and from, differenced, its triangle skipped; more: the two contacts whose normals face the move most
 * (n · unit least, from 2, strict), the crease w = (|c.x| × move.x, |c.y| × move.y, |c.z| × move.z) for c the normals'
 * cross product — scaled to |move| / |w| (|w| not > 0: (0, |move|, 0)) —, move = w × (w · unit), both triangles
 * skipped; a move turned against the start's (dot < 0) zeroed; push = move. Then push and from × r into push and res. */
float *sweep_slide(float *res, float *push, const gseg *s, const float *r)
{
    const gcast_refs *g = &g_gcast;
    const gcast_sweep_refs *w = &g_gcast_sweep;
    const float r0 = r[0];                                              /* var_8C */
    const uint32_t np = *g->n;                                          /* ebx, var_108 */
    gseg h;                                                             /* var_104 */
    memcpy(&h, s, sizeof h);
    const float inv0 = xf32(1.0L / r[0]);                               /* var_C0 */
    const float inv1 = xf32(1.0L / r[1]);                               /* var_BC */
    const float inv2 = xf32(1.0L / r[2]);                               /* var_B8 */

    uint32_t sa = 0, sb = 0, sc = 0, k = 0;                             /* edx, ebp, esi, edi */
    if ((int32_t)np >= 2) {                                             /* cmp ebx, 2: jl */
        const gcpair *p = *g->pairs;
        const uint32_t c = ((np - 2u) >> 1) + 1u;
        k = 2u * c;
        for (uint32_t i = 0; i < c; i++) {
            sa += p[2 * i].n;
            sb += p[2 * i + 1].n;
        }
    }
    if (k < np) sc = (*g->pairs)[k].n;
    const uint32_t total = sc + (sa + sb);
    uint32_t cap = *w->tcap;
    if (total > cap) {
        if (*w->tris) {
            g_sys.delete_arr(*w->tris);
            *w->tris = NULL;
        }
        *w->tcap = total * 2u;
        const uint64_t size = (uint64_t)(total * 2u) * 0x60u;
        *w->tris = g_sys.new_arr(size >> 32 ? 0xffffffffu : (uint32_t)size);
        cap = *w->tcap;
    }
    *w->ntris = total;
    const uint32_t zsize = cap * 0x60u;
    if (zsize) memset(*w->tris, 0, zsize);                              /* _memset (0 bytes: nothing) */
    {
        const gcpair *p = *g->pairs;
        for (uint32_t i = 0; i < np; i++) {
            const uint32_t n = p[i].n;
            gtri **t = p[i].tris;
            for (uint32_t j = 0; j < n; j++) t[j]->mark = 0;
            if (n) p = *g->pairs;
        }
    }
    {
        uint32_t used = 0;                                              /* ebp */
        const gcpair *p = *g->pairs;
        for (uint32_t i = 0; i < np; i++) {                             /* var_D4 */
            const uint32_t n = p[i].n;
            gtri **t = p[i].tris;                                       /* var_B4 */
            for (uint32_t j = 0; j < n; j++) {
                gtri *src = t[j];
                if (src->mark) continue;
                src->mark = 1;
                gtri *dst = &(*w->tris)[used++];
                tri_scale(dst, src, inv0);
            }
            if (n) p = *g->pairs;
        }
    }
    h.unit_ok = 0;
    h.len_ok = 0;
    h.ud_ok = 0;
    h.dir[0] = xf32((long double)h.dir[0] * inv0);
    h.dir[1] = xf32((long double)h.dir[1] * inv1);
    h.dir[2] = xf32((long double)h.dir[2] * inv2);
    h.from[0] = xf32((long double)inv0 * h.from[0]);
    h.from[1] = xf32((long double)inv1 * h.from[1]);
    h.from[2] = xf32((long double)inv2 * h.from[2]);
    gseg h0;                                                            /* var_30: the head as it starts */
    memcpy(&h0, &h, sizeof h0);
    *w->nskip = 0;
    for (uint32_t i = 0; i < *w->ntris; i++) (*w->tris)[i].mark = 0;

    int32_t left = 15;                                                  /* var_D4 */
    do {
        left--;
        if (!h.len_ok) {
            h.len_ok = 1;
            h.len = sqrt_tab(xf32(((long double)h.dir[0] * h.dir[0] + (long double)h.dir[1] * h.dir[1]) +
                                  (long double)h.dir[2] * h.dir[2]));
        }
        if (1e-5f > h.len) break;                                       /* fcomp 1e-5f, len: test ah,41h jz — NaN goes on */
        memcpy(push, h.dir, sizeof h.dir);
        *w->nhits = 0;
        sweep_contacts(r0, &h);
        uint32_t nh = *w->nhits;                                        /* ebp */
        if (nh < 1) {                                                   /* no contact: the whole move */
            h.from[0] = xf32((long double)h.from[0] + h.dir[0]);
            h.from[1] = xf32((long double)h.dir[1] + h.from[1]);
            h.from[2] = xf32((long double)h.dir[2] + h.from[2]);
            break;
        }
        *w->nskip = 0;
        for (uint32_t i = 0; i < *w->ntris; i++) (*w->tris)[i].mark = 0;
        nh = *w->nhits;
        const gscontact *hb = *w->hits;                                  /* edx */
        if (hb[0].kind == 4) {                                          /* embedded: pushed out along the normal */
            const float t = hb[0].t;                                    /* var_108 */
            const float sx = xf32((long double)hb[0].pl.n[0] * t);
            const float sy = xf32((long double)hb[0].pl.n[1] * t);
            const float sz = xf32((long double)t * hb[0].pl.n[2]);
            h.ud_ok = 0;
            h.from[0] = xf32((long double)h.from[0] - sx);
            h.from[1] = xf32((long double)h.from[1] - sy);
            h.from[2] = xf32((long double)h.from[2] - sz);
            continue;
        }
        seg_unit_ok(&h);                                                /* inlined (0x4ce8a4..0x4ce924) */
        {
            const float t = hb[0].t;                                    /* var_108 */
            h.ud_ok = 0;
            const float sx = xf32((long double)t * h.unit[0]);
            const float sy = xf32((long double)t * h.unit[1]);
            const float sz = xf32((long double)t * h.unit[2]);
            h.from[0] = xf32((long double)sx + h.from[0]);
            h.from[1] = xf32((long double)sy + h.from[1]);
            h.from[2] = xf32((long double)sz + h.from[2]);
        }
        if (nh < 2) {                                                   /* one plane: the move projected onto it */
            float e[3];                                                 /* var_54 */
            e[0] = xf32((long double)h.dir[0] + h.from[0]);
            e[1] = xf32((long double)h.dir[1] + h.from[1]);
            e[2] = xf32((long double)h.dir[2] + h.from[2]);
            float pa[3], pb[3];                                         /* var_3C, var_48 */
            plane_project(&hb[0].pl, pa, h.from);
            plane_project(&(*w->hits)[0].pl, pb, e);
            h.unit_ok = 0;
            h.len_ok = 0;
            h.ud_ok = 0;
            h.dir[0] = xf32((long double)pb[0] - pa[0]);
            h.dir[1] = xf32((long double)pb[1] - pa[1]);
            h.dir[2] = xf32((long double)pb[2] - pa[2]);
            skip_push((*w->hits)[0].tri);
        } else {                                                        /* the crease of the two most facing planes */
            float best = 2.0f;                                          /* var_C4 (.rdata 0x52eb18) */
            int32_t i1 = -1;                                            /* ebx */
            if ((int32_t)nh <= 0) continue;                             /* cmp ebp, 0: jle */
            for (int32_t i = 0; i < (int32_t)nh; i++) {
                seg_unit_ok(&h);                                        /* inlined (0x4ce9df..; already cached) */
                const float d = xf32(((long double)hb[i].pl.n[1] * h.unit[1] + (long double)hb[i].pl.n[0] * h.unit[0]) +
                                     (long double)h.unit[2] * hb[i].pl.n[2]);
                if (best > d) {                                         /* fcomp best, d: test ah,41h jnz — NaN keeps */
                    best = d;
                    i1 = i;
                }
            }
            if (i1 == -1) continue;
            float best2 = 2.0f;                                         /* var_C4 */
            int32_t i2 = -1;                                            /* var_108 */
            for (int32_t j = 0; j < (int32_t)*w->nhits; j++) {
                if (j == i1) continue;
                seg_unit_ok(&h);                                        /* inlined (0x4ceafd..) */
                const float d = xf32(((long double)hb[j].pl.n[1] * h.unit[1] + (long double)hb[j].pl.n[0] * h.unit[0]) +
                                     (long double)hb[j].pl.n[2] * h.unit[2]);
                if (best2 > d) {
                    best2 = d;
                    i2 = j;
                }
            }
            if (i2 == -1) continue;
            const gscontact *A = &hb[i1], *B = &hb[i2];
            const float c0 = xf32((long double)A->pl.n[2] * B->pl.n[1] - (long double)B->pl.n[2] * A->pl.n[1]);
            const float c1 = xf32((long double)A->pl.n[0] * B->pl.n[2] - (long double)A->pl.n[2] * B->pl.n[0]);
            const float c2 = xf32((long double)B->pl.n[0] * A->pl.n[1] - (long double)B->pl.n[1] * A->pl.n[0]);
            float cw[3];                                                /* var_D0, var_CC, var_C8 */
            cw[0] = xf32((long double)fabsf(c0) * h.dir[0]);
            cw[1] = xf32((long double)fabsf(c1) * h.dir[1]);
            cw[2] = xf32((long double)fabsf(c2) * h.dir[2]);
            const float wl = sqrt_tab(xf32(((long double)cw[0] * cw[0] + (long double)cw[1] * cw[1]) +
                                           (long double)cw[2] * cw[2]));   /* var_B4 */
            if (0.0f < wl) {                                            /* fcom 0, wl: test ah,5 jp — NaN: (0, len, 0) */
                if (!h.len_ok) h.len = vec3_length(h.dir);              /* inlined; len_ok not set (sic) */
                const float sk = xf32((long double)h.len / wl);
                cw[0] = xf32((long double)sk * cw[0]);
                cw[1] = xf32((long double)sk * cw[1]);
                cw[2] = xf32((long double)sk * cw[2]);
            } else {
                cw[0] = 0.0f;
                if (!h.len_ok) h.len = vec3_length(h.dir);              /* inlined; len_ok not set (sic) */
                cw[1] = h.len;
                cw[2] = 0.0f;
            }
            if (!h.unit_ok) vec3_normalize(h.unit, h.dir);              /* inlined; unit_ok not set (cleared next) */
            h.unit_ok = 0;
            h.len_ok = 0;
            h.ud_ok = 0;
            const float d = xf32(((long double)cw[1] * h.unit[1] + (long double)cw[0] * h.unit[0]) + (long double)cw[2] * h.unit[2]);
            h.dir[0] = xf32((long double)cw[0] * d);
            h.dir[1] = xf32((long double)cw[1] * d);
            h.dir[2] = xf32((long double)d * cw[2]);
            skip_push(A->tri);
            skip_push((*w->hits)[i2].tri);
        }
        /* a move turned against the start's stops: fcomp dot, 0.0f: test ah,5 jp — NaN keeps */
        const float od = xf32(((long double)h0.dir[0] * h.dir[0] + (long double)h0.dir[1] * h.dir[1]) + (long double)h0.dir[2] * h.dir[2]);
        if (od < 0.0f) {
            h.unit_ok = 0;
            h.len_ok = 0;
            h.ud_ok = 0;
            h.dir[0] = 0.0f;                                            /* .rdata 0x537390 / 0x537394 / 0x537398 */
            h.dir[1] = 0.0f;
            h.dir[2] = 0.0f;
        }
        memcpy(push, h.dir, sizeof h.dir);
    } while (left);

    push[0] = xf32((long double)push[0] * r[0]);
    push[1] = xf32((long double)r[1] * push[1]);
    push[2] = xf32((long double)push[2] * r[2]);
    res[0] = xf32((long double)h.from[0] * r[0]);
    res[1] = xf32((long double)r[1] * h.from[1]);
    res[2] = xf32((long double)h.from[2] * r[2]);
    return res;
}

/* the contact into the list (0x4ce3b8..0x4ce49c): with contacts listed, one whose t differs from the first's by more than
 * 1e-5 (|t − t0| a float; NaN: the same) replaces them when earlier, is dropped when later; at the same t it is dropped
 * when its normal is within 0.99999 (dot) of a listed one's */
static void hits_add(gtri *tri, const gplane *pl, float t, int32_t kind)
{
    const gcast_sweep_refs *w = &g_gcast_sweep;
    const uint32_t n = *w->nhits;                                       /* esi */
    if (n) {
        const gscontact *hb = *w->hits;                                  /* edx */
        const float dt = fabsf(xf32((long double)t - hb[0].t));        /* var_2A4, twice (fabs) */
        if (dt > 1e-5f) {                                               /* fcomp 1e-5f: test ah,41h jnz — NaN: the same t */
            if (hb[0].t > t) *w->nhits = 0;                             /* fcomp t0, t: test ah,41h jnz */
            else if (hb[0].t < t) return;                               /* test ah,5 jnp */
        } else {
            for (uint32_t i = 0; i < n; i++) {
                const float d = xf32(((long double)hb[i].pl.n[0] * pl->n[0] + (long double)hb[i].pl.n[1] * pl->n[1]) +
                                     (long double)hb[i].pl.n[2] * pl->n[2]);
                if (d > 0x1.fffebp-1) return;                           /* fld qword .rdata 0x537c78: test ah,41h jz */
            }
        }
    }
    gscontact c;                                                         /* var_BC */
    c.tri = tri;
    memcpy(&c.pl, pl, sizeof c.pl);
    c.t = t;
    c.kind = kind;
    hits_push(&c);
}

/* FUN_004cd810 / YSF_00510c10 (cdecl; r unused but passed on): each scaled triangle (the block and its count read once; the zero tail
 * included) not marked (then marked) and not on the skip list, the head's start in front of its plane (0 < dist, NaN
 * too): the ray from the start's nearest sphere point (from − n) along the move's unit at the plane (0x4cc9e0; parallel:
 * none) gives t; the sphere already touching it (0x4cd4e0): kind 4, t = |nearest − from| − 1, the plane through the
 * nearest point facing from. Else the plane's point p = (from − n) + unit × t: inside the face (1e-5 slack) kind 1 when
 * t ≥ −2e-5, the triangle's plane; outside, the nearest edge point c (0x4ccdb0; ea its edge's start, eb the corner off the
 * edge — the edge case's e = eb − ea is the start's other side, sic) and a plane through c with the face's normal: a
 * corner (c not within its edge) kind 3 — the ray back from c along −unit at the sphere (0x4ccfe0) gives t, the plane
 * through c facing the sphere centre there, kept when the move does not leave it, its normal is not against the face's
 * and both ea and eb are behind it; within the edge kind 2 — the edge's plane through eb (normal unit × e), from
 * projected onto it within 0.999² of from, the line ea → eb's nearest point to that, the ray from it back at the sphere,
 * the centre there (q); q's move hits the plane through ea across the edge at a point between ea and eb (2^-23 slack),
 * the plane through c facing q has the triangle's centre behind it, faces with the face, and the ray from q along unit
 * at it has t ≥ 1. Kinds 1-3 then need t ≤ |move| (cached) and the move into the plane (unit · n < 0, NaN too). The
 * contact goes to the list (hits_add). */
void sweep_contacts(float r, gseg *h)
{
    const gcast_sweep_refs *w = &g_gcast_sweep;
    const uint32_t n = *w->ntris;
    gtri *tri = *w->tris;                                               /* the cursor var_294 (its mark) */
    for (uint32_t left = n; left; left--, tri++) {                      /* var_234 */
        if (tri->mark) continue;
        tri->mark = 1;
        {
            const uint32_t ns = *w->nskip;
            if (ns) {
                gtri *const *sk = *w->skip;
                uint32_t k;
                for (k = 0; k < ns; k++)
                    if (sk[k] == tri) break;
                if (k < ns) continue;
            }
        }
        if (0.0f >= plane_dist(&tri->pl, h->from)) continue;           /* fldz; fcom d: test ah,1 jz — NaN goes on */
        float q[3];                                                     /* var_2A0 (v45) */
        q[0] = xf32((long double)h->from[0] - tri->pl.n[0]);
        q[1] = xf32((long double)h->from[1] - tri->pl.n[1]);
        q[2] = xf32((long double)h->from[2] - tri->pl.n[2]);
        seg_unit_ok(h);
        gsegray rq;                                                     /* var_218 */
        memcpy(rq.s.from, q, sizeof q);
        rq.s.unit[0] = rq.s.unit[1] = rq.s.unit[2] = rq.s.ud = rq.s.len = 0.0f;
        memcpy(rq.s.dir, h->unit, sizeof rq.s.dir);
        rq.s.unit_ok = rq.s.len_ok = rq.s.ud_ok = 0;
        float t;                                                        /* var_2A8 */
        if (!plane_ray(&tri->pl, &rq.r, &t)) continue;
        gplane pl;                                                      /* var_290 (v49) */
        int32_t kind;                                                   /* var_2AC / ebx */
        float c[3];                                                     /* var_260 */
        if (tri_sphere_near(r, tri, h->from, c)) {                      /* already touching */
            float d[3];                                                 /* var_134 */
            d[0] = xf32((long double)c[0] - h->from[0]);
            d[1] = xf32((long double)c[1] - h->from[1]);
            d[2] = xf32((long double)c[2] - h->from[2]);
            t = xf32((long double)vec3_length(d) - 1.0L);               /* fsub qword .rdata 0x52c080 */
            float e[3];                                                 /* var_140 */
            e[0] = xf32((long double)h->from[0] - c[0]);
            e[1] = xf32((long double)h->from[1] - c[1]);
            e[2] = xf32((long double)h->from[2] - c[2]);
            memcpy(pl.p, c, sizeof c);                                  /* retail builds it in var_218, copies 0x20 */
            plane_set(&pl, e);
            hits_add(tri, &pl, t, 4);
            continue;
        }
        seg_unit_ok(h);
        float pp[3];                                                    /* var_164 */
        {
            const float sx = xf32((long double)h->unit[0] * t);
            const float sy = xf32((long double)h->unit[1] * t);
            const float sz = xf32((long double)t * h->unit[2]);
            pp[0] = xf32((long double)sx + q[0]);
            pp[1] = xf32((long double)sy + q[1]);
            pp[2] = xf32((long double)sz + q[2]);
        }
        if (tri_has_point(tri, pp, 1e-5f)) {                            /* .rdata 0x532bc0 */
            if (t < -2e-5f) continue;                                   /* fcom t, .rdata 0x537c80: test ah,5 jnp — NaN on */
            memcpy(&pl, &tri->pl, sizeof pl);
            kind = 1;
        } else {
            const float *ea, *eb;                                       /* var_238, var_23C */
            float ce[3];                                                /* var_26C */
            const uint8_t on_edge = tri_edge_near(tri, ce, pp, &ea, &eb);
            pl.len = tri->pl.len;
            memcpy(pl.n, tri->pl.n, sizeof pl.n);
            memcpy(pl.p, ce, sizeof ce);
            pl.d = -xf32(((long double)ce[0] * pl.n[0] + (long double)ce[1] * pl.n[1]) + (long double)ce[2] * pl.n[2]);
            if (!on_edge) {                                             /* a corner */
                seg_unit_ok(h);
                float nu[3] = { -h->unit[0], -h->unit[1], -h->unit[2] };   /* var_14C */
                gseg rv;                                                /* var_EC */
                seg_init(&rv, pl.p, nu);
                if (!seg_sphere(r, h->from, &rv, &t)) continue;
                seg_unit_ok(h);
                const float sx = xf32((long double)h->unit[0] * t);     /* var_194.. */
                const float sy = xf32((long double)h->unit[1] * t);
                const float sz = xf32((long double)t * h->unit[2]);
                q[0] = xf32((long double)ce[0] - sx);                   /* var_248.. */
                q[1] = xf32((long double)ce[1] - sy);
                q[2] = xf32((long double)ce[2] - sz);
                float e[3];                                             /* var_11C */
                e[0] = xf32((long double)h->from[0] - q[0]);
                e[1] = xf32((long double)h->from[1] - q[1]);
                e[2] = xf32((long double)h->from[2] - q[2]);
                plane_set(&pl, e);
                float f[3];                                             /* var_188 */
                f[0] = xf32((long double)h->from[0] - pl.p[0]);
                f[1] = xf32((long double)h->from[1] - pl.p[1]);
                f[2] = xf32((long double)h->from[2] - pl.p[2]);
                const float dd = xf32(((long double)h->dir[1] * f[1] + (long double)h->dir[0] * f[0]) + (long double)h->dir[2] * f[2]);
                if (0.0f < dd) continue;                                /* fldz; fcom dd: test ah,5 jnp — NaN goes on */
                const float nn = xf32(((long double)tri->pl.n[1] * pl.n[1] + (long double)tri->pl.n[0] * pl.n[0]) +
                                      (long double)tri->pl.n[2] * pl.n[2]);
                if (0.0f > nn) continue;                                /* fcomp 0, nn: test ah,41h jz — NaN goes on */
                if (plane_dist(&pl, ea) > 0.0f) continue;               /* fcomp .rdata 0x52be64: test ah,41h jz */
                if (plane_dist(&pl, eb) > 0.0f) continue;
                kind = 3;
            } else {                                                    /* within an edge */
                float e[3];                                             /* var_230 */
                e[0] = xf32((long double)eb[0] - ea[0]);
                e[1] = xf32((long double)eb[1] - ea[1]);
                e[2] = xf32((long double)eb[2] - ea[2]);
                vec3_normalize(e, e);
                seg_unit_ok(h);
                float nr[3];                                            /* var_128: unit × e */
                nr[0] = xf32((long double)h->unit[1] * e[2] - (long double)e[1] * h->unit[2]);
                nr[1] = xf32((long double)e[0] * h->unit[2] - (long double)e[2] * h->unit[0]);
                nr[2] = xf32((long double)e[1] * h->unit[0] - (long double)e[0] * h->unit[1]);
                gseg pe;                                                /* var_60 */
                seg_init(&pe, eb, nr);
                float pr[3];                                            /* var_224 */
                seg_plane_project(&pe, pr, h->from);
                float f[3];                                             /* var_1C4 */
                f[0] = xf32((long double)pr[0] - h->from[0]);
                f[1] = xf32((long double)pr[1] - h->from[1]);
                f[2] = xf32((long double)pr[2] - h->from[2]);
                const float sq = xf32(((long double)f[0] * f[0] + (long double)f[1] * f[1]) + (long double)f[2] * f[2]);
                if (sq >= 0x1.ff7ceep-1) continue;                      /* fcomp qword .rdata 0x537c70: test ah,1 jz */
                float lp[3];                                            /* var_158 */
                line_near(lp, ea, eb, pr);
                float ld[3];                                            /* var_F8 */
                ld[0] = xf32((long double)pr[0] - lp[0]);
                ld[1] = xf32((long double)pr[1] - lp[1]);
                ld[2] = xf32((long double)pr[2] - lp[2]);
                seg_init(&rq.s, lp, ld);
                float t2;                                               /* var_270 */
                if (!seg_sphere(r, h->from, &rq.s, &t2)) continue;
                const float *u = seg_unit(&rq.s);
                {
                    const float sx = xf32((long double)u[0] * t2);      /* var_17C.. */
                    const float sy = xf32((long double)u[1] * t2);
                    const float sz = xf32((long double)t2 * u[2]);
                    q[0] = xf32((long double)rq.s.from[0] + sx);        /* var_254.. */
                    q[1] = xf32((long double)rq.s.from[1] + sy);
                    q[2] = xf32((long double)rq.s.from[2] + sz);
                }
                float d[3];                                             /* var_1E8 */
                d[0] = xf32((long double)eb[0] - ea[0]);
                d[1] = xf32((long double)eb[1] - ea[1]);
                d[2] = xf32((long double)eb[2] - ea[2]);
                u = seg_unit(h);
                const float m0 = xf32((long double)u[2] * d[1] - (long double)u[1] * d[2]);   /* var_1A0: d × unit */
                const float m1 = xf32((long double)u[0] * d[2] - (long double)d[0] * u[2]);
                const float m2 = xf32((long double)d[0] * u[1] - (long double)u[0] * d[1]);
                float kv[3];                                            /* var_1D0: m × d */
                kv[0] = xf32((long double)m1 * d[2] - (long double)m2 * d[1]);
                kv[1] = xf32((long double)m2 * d[0] - (long double)m0 * d[2]);
                kv[2] = xf32((long double)m0 * d[1] - (long double)m1 * d[0]);
                vec3_normalize(kv, kv);
                gseg pk;                                                /* var_90 */
                seg_init(&pk, ea, kv);
                u = seg_unit(h);
                gseg rw;                                                /* var_EC */
                seg_init(&rw, q, u);
                seg_plane_ray(&pk, &rw, &t2);
                u = seg_unit(&rw);
                float x[3];                                             /* var_104 */
                {
                    const float sx = xf32((long double)u[0] * t2);      /* var_1B8.. */
                    const float sy = xf32((long double)u[1] * t2);
                    const float sz = xf32((long double)t2 * u[2]);
                    x[0] = xf32((long double)rw.from[0] + sx);
                    x[1] = xf32((long double)rw.from[1] + sy);
                    x[2] = xf32((long double)rw.from[2] + sz);
                }
                if (!seg_within(ea, eb, x, 0x1p-23f)) continue;         /* .rdata 0x52ff38 */
                float e2[3];                                            /* var_110 */
                e2[0] = xf32((long double)h->from[0] - q[0]);
                e2[1] = xf32((long double)h->from[1] - q[1]);
                e2[2] = xf32((long double)h->from[2] - q[2]);
                plane_set(&pl, e2);
                if (0.0f < plane_dist(&pl, tri->center)) continue;      /* fldz; fcom: test ah,5 jnp — NaN goes on */
                const float nn = xf32(((long double)tri->pl.n[1] * pl.n[1] + (long double)tri->pl.n[0] * pl.n[0]) +
                                      (long double)tri->pl.n[2] * pl.n[2]);
                if (0.0f > nn) continue;                                /* test ah,41h jz — NaN goes on */
                u = seg_unit(h);
                gsegray rs;                                             /* var_30 */
                seg_init(&rs.s, q, u);
                plane_ray(&pl, &rs.r, &t);                              /* AL unused */
                if (t < 1.0f) continue;                                 /* fld1; fcom: test ah,5 jnp — NaN goes on */
                kind = 2;
            }
        }
        if (!h->len_ok) {
            h->len = vec3_length(h->dir);
            h->len_ok = 1;
        }
        if (h->len < t) continue;                                       /* fcomp len, t: test ah,5 jnp — NaN goes on */
        seg_unit_ok(h);
        const float dn = xf32(((long double)h->unit[1] * pl.n[1] + (long double)pl.n[0] * h->unit[0]) + (long double)h->unit[2] * pl.n[2]);
        if (dn >= 0.0f) continue;                                       /* fcomp .rdata 0x52be64: test ah,1 jz — NaN on */
        hits_add(tri, &pl, t, kind);
    }
}

/* FUN_004cca70 / YSF_00510230 (thiscall, retn 8): the triangle scaled by s into dst — s = 1: the 0x60 bytes copied; else (NaN too) the
 * corners × s (floats), the centre redone (0x435e90), the normal copied, len × s and d × s (floats; len scales by s, not
 * s², sic), the rest (+0x44..+0x60: the mark, kind, colours) copied */
void tri_scale(gtri *dst, const gtri *src, float s)
{
    if (s == 1.0f) {                                                    /* fucom s, 1: test ah,44h jnp */
        memcpy(dst, src, sizeof *dst);
        return;
    }
    for (int i = 0; i < 2; i++)
        for (int j = 0; j < 3; j++) dst->v[i][j] = xf32((long double)src->v[i][j] * s);
    dst->pl.p[0] = xf32((long double)s * src->pl.p[0]);
    dst->pl.p[1] = xf32((long double)src->pl.p[1] * s);
    dst->pl.p[2] = xf32((long double)s * src->pl.p[2]);
    tri_center(dst);
    memcpy(dst->pl.n, src->pl.n, sizeof dst->pl.n);
    dst->pl.len = xf32((long double)src->pl.len * s);
    dst->pl.d = xf32((long double)s * src->pl.d);
    memcpy(dst->unk_44, src->unk_44, sizeof *dst - offsetof(gtri, unk_44));   /* rep movsd 7 */
}

/* FUN_004cc5a0 / YSF_005108c0 (cdecl): the triangle appended to the skip list (grown when full: n ≥ cap, unsigned — cap doubled stored
 * first, new[] of cap × 4 (−1 on overflow), the n pointers copied, the old block deleted) */
void skip_push(gtri *t)
{
    const gcast_sweep_refs *w = &g_gcast_sweep;
    if (*w->nskip >= *w->scap) {
        const uint32_t cap = *w->scap * 2u;
        *w->scap = cap;
        const uint64_t size = (uint64_t)cap * 4u;
        gtri **p = g_sys.new_arr(size >> 32 ? 0xffffffffu : (uint32_t)size);
        gtri **old = *w->skip;
        const uint32_t used = *w->nskip * 4u;
        if (used) memcpy(p, old, used);                                 /* _memcpy */
        if (old) g_sys.delete_arr(old);
        *w->skip = p;
    }
    (*w->skip)[*w->nskip] = t;
    ++*w->nskip;
}

/* FUN_004ccf50 / YSF_00510950 (cdecl): the contact appended (grown when full: n ≥ cap — cap doubled stored first, new[] of cap × 0x2C
 * (−1 on overflow), the n contacts copied, the old block deleted); n raised before the copy (rep movsd 0xB) */
void hits_push(const gscontact *c)
{
    const gcast_sweep_refs *w = &g_gcast_sweep;
    if (*w->nhits >= *w->hcap) {
        const uint32_t cap = *w->hcap * 2u;
        *w->hcap = cap;
        const uint64_t size = (uint64_t)cap * 0x2cu;
        gscontact *p = g_sys.new_arr(size >> 32 ? 0xffffffffu : (uint32_t)size);
        gscontact *old = *w->hits;
        const uint32_t used = *w->nhits * 0x2cu;
        if (used) memcpy(p, old, used);                                 /* _memcpy */
        if (old) g_sys.delete_arr(old);
        *w->hits = p;
    }
    const uint32_t n = *w->nhits;
    *w->nhits = n + 1u;
    memcpy(&(*w->hits)[n], c, sizeof *c);
}

/* FUN_004cc950 / YSF_005100d0 (thiscall; EAX): the head's unit, cached (0x4039a0 once unit_ok is 0) */
float *seg_unit(gseg *h)
{
    seg_unit_ok(h);
    return h->unit;
}

/* FUN_004cd2c0 / YSF_00510070 (thiscall; st0): ud = −((unit.y·from.y + unit.x·from.x) + unit.z·from.z) (the sum a float), cached */
float seg_ud(gseg *h)
{
    if (!h->ud_ok) {
        seg_unit_ok(h);
        const float s = xf32(((long double)h->unit[1] * h->from[1] + (long double)h->unit[0] * h->from[0]) +
                             (long double)h->unit[2] * h->from[2]);
        h->ud_ok = 1;
        h->ud = -s;
    }
    return h->ud;
}

/* FUN_004cd350 / YSF_00510100 (thiscall on the plane, retn 4; st0): p's distance to the plane along −n — a stack head from p along −n
 * (unit, ud, len 0, flags clear) cast at it (0x4cc9e0; parallel: 0); retail returns t from its own argument slot */
float plane_dist(const gplane *pl, const float *p)
{
    gsegray h;                                                          /* var_30 */
    memcpy(h.s.from, p, sizeof h.s.from);
    h.s.dir[0] = -pl->n[0];
    h.s.dir[1] = -pl->n[1];
    h.s.dir[2] = -pl->n[2];
    h.s.unit[0] = h.s.unit[1] = h.s.unit[2] = h.s.ud = h.s.len = 0.0f;
    h.s.unit_ok = h.s.len_ok = h.s.ud_ok = 0;
    float t;                                                            /* arg_0 */
    plane_ray(pl, &h.r, &t);
    return t;
}

/* FUN_004cd3e0 (thiscall on the plane, retn 8): out = p − n × dist (0x4cd350; each a float; p read before out is
 * written); retail keeps dist in the argument slot p */
void plane_project(const gplane *pl, float *out, const float *p)
{
    const float t = plane_dist(pl, p);
    const float sx = xf32((long double)pl->n[0] * t);
    const float sy = xf32((long double)pl->n[1] * t);
    const float sz = xf32((long double)t * pl->n[2]);
    const float ox = xf32((long double)p[0] - sx);
    const float oy = xf32((long double)p[1] - sy);
    const float oz = xf32((long double)p[2] - sz);
    out[0] = ox;
    out[1] = oy;
    out[2] = oz;
}

/* FUN_004cd5f0 / YSF_0050ff10 (thiscall on a plane head, retn 8; AL): *t = 0; both units cached (r's first); den = pl.unit · r.unit (a
 * float, in the argument slot t) — 0: no (NaN goes on); else *t = −((ud as cached) + pl.unit · r.from (a float, in the
 * slot r)) / den */
uint8_t seg_plane_ray(gseg *pl, gseg *r, float *t)
{
    *t = 0.0f;
    seg_unit_ok(r);
    seg_unit_ok(pl);
    const float den = xf32(((long double)pl->unit[1] * r->unit[1] + (long double)pl->unit[0] * r->unit[0]) +
                           (long double)pl->unit[2] * r->unit[2]);
    if (0.0f == den) return 0;                                          /* fldz; fcomp den: test ah,44h jp */
    seg_unit_ok(pl);
    const float num = xf32(((long double)pl->unit[1] * r->from[1] + (long double)r->from[0] * pl->unit[0]) +
                           (long double)pl->unit[2] * r->from[2]);
    *t = xf32(-(((long double)seg_ud(pl) + num) / den));
    return 1;
}

/* FUN_004cd6c0 / YSF_0050fe60 (thiscall on a plane head, retn 4; st0): p's distance to it along −unit — a stack head from p along
 * −unit cast at it (0x4cd5f0; parallel: 0); retail returns t from its own argument slot */
float seg_plane_dist(gseg *pl, const float *p)
{
    seg_unit_ok(pl);
    gseg h;                                                             /* var_30 */
    memcpy(h.from, p, sizeof h.from);
    h.dir[0] = -pl->unit[0];
    h.dir[1] = -pl->unit[1];
    h.dir[2] = -pl->unit[2];
    h.unit[0] = h.unit[1] = h.unit[2] = h.ud = h.len = 0.0f;
    h.unit_ok = h.len_ok = h.ud_ok = 0;
    float t;                                                            /* arg_0 */
    seg_plane_ray(pl, &h, &t);
    return t;
}

/* FUN_004cd770 / YSF_0050ffd0 (thiscall on a plane head, retn 8; EAX: out): out = p − unit × dist (0x4cd6c0; floats; p read before out
 * is written); retail keeps dist in the argument slot p */
float *seg_plane_project(gseg *pl, float *out, const float *p)
{
    const float t = seg_plane_dist(pl, p);
    seg_unit_ok(pl);
    const float sx = xf32((long double)pl->unit[0] * t);
    const float sy = xf32((long double)pl->unit[1] * t);
    const float sz = xf32((long double)t * pl->unit[2]);
    const float ox = xf32((long double)p[0] - sx);
    const float oy = xf32((long double)p[1] - sy);
    const float oz = xf32((long double)p[2] - sz);
    out[0] = ox;
    out[1] = oy;
    out[2] = oz;
    return out;
}

/* FUN_00427590 / YSF_00412160 (thiscall, retn 8): from, dir copied (dwords), unit / ud / len 0, the flags cleared */
void seg_init(gseg *h, const float *from, const float *dir)
{
    memcpy(h->from, from, sizeof h->from);
    memcpy(h->dir, dir, sizeof h->dir);
    h->unit[0] = 0.0f;
    h->unit[1] = 0.0f;
    h->unit[2] = 0.0f;
    h->unit_ok = 0;
    h->ud = 0.0f;
    h->len_ok = 0;
    h->len = 0.0f;
    h->ud_ok = 0;
}

/* FUN_004ccfe0 / YSF_00510a20 (cdecl; AL; r unused): the head's ray at the unit sphere about c — w = c − from (floats), |w|² (a float,
 * in the argument slot h), b = unit · w (cached unit; a float, in the slot c), disc = 1 − (|w|² − b²) (a float): below 0
 * no (NaN goes on); else *t = b − table root (disc) */
uint8_t seg_sphere(float r, const float *c, gseg *h, float *t)
{
    float w[3];                                                         /* var_C */
    w[0] = xf32((long double)c[0] - h->from[0]);
    w[1] = xf32((long double)c[1] - h->from[1]);
    w[2] = xf32((long double)c[2] - h->from[2]);
    const float sq = xf32(((long double)w[0] * w[0] + (long double)w[1] * w[1]) + (long double)w[2] * w[2]);
    seg_unit_ok(h);                                                     /* its flag read before w (no aliasing) */
    const float b = xf32(((long double)h->unit[1] * w[1] + (long double)h->unit[0] * w[0]) + (long double)h->unit[2] * w[2]);
    const float disc = xf32(1.0L - ((long double)sq - (long double)b * b));
    if (0.0f > disc) return 0;                                          /* fldz; fcomp disc: test ah,41h jnz */
    *t = xf32((long double)b - sqrt_tab(disc));
    return 1;
}

/* FUN_004cc840 / YSF_00512a00 (cdecl; EAX: out): the line a → b's nearest point to p — u = b − a normalised (in place), d = (p − a) · u
 * (floats; d in the argument slot b), out = a + u × d (floats; read before written) */
float *line_near(float *out, const float *a, const float *b, const float *p)
{
    float u[3];                                                         /* var_18 */
    u[0] = xf32((long double)b[0] - a[0]);
    u[1] = xf32((long double)b[1] - a[1]);
    u[2] = xf32((long double)b[2] - a[2]);
    vec3_normalize(u, u);
    float v[3];                                                         /* var_C */
    v[0] = xf32((long double)p[0] - a[0]);
    v[1] = xf32((long double)p[1] - a[1]);
    v[2] = xf32((long double)p[2] - a[2]);
    const float d = xf32(((long double)v[0] * u[0] + (long double)u[1] * v[1]) + (long double)v[2] * u[2]);
    const float sx = xf32((long double)u[0] * d);
    const float sy = xf32((long double)u[1] * d);
    const float sz = xf32((long double)u[2] * d);
    const float ox = xf32((long double)a[0] + sx);
    const float oy = xf32((long double)sy + a[1]);
    const float oz = xf32((long double)a[2] + sz);
    out[0] = ox;
    out[1] = oy;
    out[2] = oz;
    return out;
}

/* FUN_004cc6f0 / YSF_00512b30 (cdecl; AL: within): the segment a → b's nearest point to p — u = b − a normalised (its length in the
 * argument slot a), d = (p − a) · u (a float, in the slot b): d < 0: out = a, 0; len < d² (the length against d², sic):
 * out = b, 0 (NaN goes on in both); else out = a + u × d (floats), 1 */
uint8_t seg_near(float *out, const float *a, const float *b, const float *p)
{
    float u[3];                                                         /* var_18 */
    u[0] = xf32((long double)b[0] - a[0]);
    u[1] = xf32((long double)b[1] - a[1]);
    u[2] = xf32((long double)b[2] - a[2]);
    float v[3];                                                         /* var_C */
    v[0] = xf32((long double)p[0] - a[0]);
    v[1] = xf32((long double)p[1] - a[1]);
    v[2] = xf32((long double)p[2] - a[2]);
    const float len = vec3_normalize(u, u);
    const float d = xf32(((long double)v[0] * u[0] + (long double)u[1] * v[1]) + (long double)v[2] * u[2]);
    if (d < 0.0f) {                                                     /* fldz; fld d; fcom: test ah,5 jp */
        memcpy(out, a, 12);
        return 0;
    }
    if ((long double)len < (long double)d * d) {                        /* fcompp len, d²: test ah,5 jp */
        memcpy(out, b, 12);
        return 0;
    }
    const float sx = xf32((long double)u[0] * d);
    const float sy = xf32((long double)u[1] * d);
    const float sz = xf32((long double)u[2] * d);
    const float ox = xf32((long double)a[0] + sx);
    const float oy = xf32((long double)sy + a[1]);
    const float oz = xf32((long double)a[2] + sz);
    out[0] = ox;
    out[1] = oy;
    out[2] = oz;
    return 1;
}

/* |c − p|², each difference and the sum stored as floats (0x4ccdb0 / 0x4cd4e0's copies: the order of the squares'
 * sum does not change it) */
static float dist2(const float *c, const float *p)
{
    const float x = xf32((long double)c[0] - p[0]);
    const float y = xf32((long double)c[1] - p[1]);
    const float z = xf32((long double)c[2] - p[2]);
    return xf32(((long double)x * x + (long double)y * y) + (long double)z * z);
}

/* FUN_004ccdb0 / YSF_00510560 (thiscall on the triangle, retn 10h; AL: the kept point within its edge): the edges v2 → v0, v0 → v1,
 * v1 → v2 (0x4cc6f0), the nearest to p kept (a later one only when strictly nearer; NaN keeps): out = its point, *ea =
 * its start, *eb = the corner off it (v1, v2, v0 — not the edge's end, sic). Retail keeps the kept AL in the low byte of
 * its argument slot p */
uint8_t tri_edge_near(const gtri *t, float *out, const float *p, const float **ea, const float **eb)
{
    const float *v0 = t->v[0], *v1 = t->v[1], *v2 = t->pl.p;
    float c0[3], c1[3], c2[3];                                          /* var_24, var_18, var_C */
    uint8_t k = seg_near(c0, v2, v0, p);
    float best = dist2(c0, p);                                          /* var_40 */
    const float *bp = c0, *a = v2, *b = v1;                             /* ebx, var_38, var_3C */
    const uint8_t k1 = seg_near(c1, v0, v1, p);
    const float d1 = dist2(c1, p);
    if (best > d1) {                                                    /* fcomp best, d1: test ah,41h jnz */
        best = d1;
        bp = c1;
        a = v0;
        b = v2;
        k = k1;
    }
    const uint8_t k2 = seg_near(c2, v1, v2, p);
    const float d2 = dist2(c2, p);
    if (best > d2) {                                                    /* fcompp best, d2: test ah,41h jnz */
        bp = c2;
        a = v1;
        b = v0;
        k = k2;
    }
    *ea = a;
    *eb = b;
    memcpy(out, bp, 12);
    return k;
}

/* FUN_004cc660 / YSF_00512980 (cdecl; EAX 1 / 0): (a − c) · (b − c) (floats; the dot in the argument slot b) not above k (NaN: 0) */
uint32_t seg_within(const float *a, const float *b, const float *c, float k)
{
    const float bx = xf32((long double)b[0] - c[0]);                    /* var_C.. */
    const float by = xf32((long double)b[1] - c[1]);
    const float bz = xf32((long double)b[2] - c[2]);
    const float ax = xf32((long double)a[0] - c[0]);                    /* var_18.. */
    const float ay = xf32((long double)a[1] - c[1]);
    const float az = xf32((long double)a[2] - c[2]);
    const float d = xf32(((long double)ax * bx + (long double)by * ay) + (long double)az * bz);
    return k >= d ? 1u : 0u;                                            /* fcompp k, d: test ah,1 jnz */
}

/* FUN_004cd4e0 / YSF_00510b10 (cdecl; AL; r unused): the triangle's nearest point to c within the unit sphere — dist (0x4cd350; in
 * the argument slot t) above 0.99999: no (NaN goes on); out = c − n × dist (floats); inside the face (no slack): yes;
 * else out = its nearest edge point (0x4ccdb0 on out itself), yes when |out − c|² (a float) ≤ 0.999 (NaN too) */
uint8_t tri_sphere_near(float r, const gtri *t, const float *c, float *out)
{
    const float d = plane_dist(&t->pl, c);
    if (d > 0x1.fffebp-1) return 0;                                     /* fcom qword .rdata 0x537c78: test ah,41h jnz */
    const float sx = xf32((long double)t->pl.n[0] * d);
    const float sy = xf32((long double)t->pl.n[1] * d);
    const float sz = xf32((long double)d * t->pl.n[2]);
    const float ox = xf32((long double)c[0] - sx);
    const float oy = xf32((long double)c[1] - sy);
    const float oz = xf32((long double)c[2] - sz);
    out[0] = ox;
    out[1] = oy;
    out[2] = oz;
    if (tri_has_point(t, out, 0.0f)) return 1;
    const float *ea, *eb;                                               /* var_1C, arg_4 */
    tri_edge_near(t, out, out, &ea, &eb);
    if (dist2(out, c) > 0x1.ff7ceep-1) return 0;                        /* fcomp qword .rdata 0x537c70: test ah,41h jnz */
    return 1;
}

/* FUN_00437970 / YSF_0041c6c0 (cdecl; AL: the ray holds a hit record): byte-identical to 0x437aa0 but the flag (cast_b, +0x2C1) and the
 * dispatcher (0x48ed00: col_b; Felghana: no nearer hit puts the ray back) — the ends into each mesh's space (world_inv; identity: as they are), the nearest t kept
 * with the mesh's index (fcompp t, best: test ah,5 jp — NaN keeps best), the hit back in world space (0x4376b0; identity:
 * the record copied); the identity flag kept in the low byte of its own argument's slot (entry ESP + 4) */
uint8_t ray_cast_b(gray *r)
{
    float best = FLT_MAX_F;                                             /* var_24 */
    float a[3], b[3];                                                   /* var_C, var_18 */
    memcpy(a, r->a, sizeof a);
    memcpy(b, r->b, sizeof b);
    void **live = MESHES.live;                            /* .data 0x559ef0 */
    const uint32_t n = MESHES.n;                          /* .data 0x559ef4 */
#ifdef DE_GAME_YSF
    gray keep;
#endif
    for (uint32_t i = 0; i < n; i++) {
        const gmeshobj *m = live[i];
        if (!m->cast_b || !m->collides) continue;
        const uint8_t ident = m->identity;
        if (!ident) ray_to_local(r, a, b, &m->world_inv);
        else ray_set(r, a, b);
#ifdef DE_GAME_YSF
        memcpy(&keep, r, sizeof keep);
        mesh_ray_b(live[i], r);
        if (!(r->t < best)) {
            memcpy(r, &keep, sizeof keep);
            continue;
        }
#else
        mesh_ray_b(live[i], r);
#endif
        if (r->t < best) {
            best = r->t;
            r->idx = (int32_t)i;
            if (!ident) ray_hit_to_world(r, &((const gmeshobj *)live[i])->world);
            else if (r->rec) memcpy((uint8_t *)r + offsetof(gray, v), r->rec, sizeof(gtri));   /* rep movsd 0x18 */
        }
    }
    return r->rec != NULL;                                              /* xor eax, eax; setnz al */
}

/* FUN_0048ed00 (thiscall, retn 4): col_b's cast, when it has one and collides (a jump into 0x4e9880) */
void mesh_ray_b(gmeshobj *m, gray *r)
{
    const gmeshcol *c = m->col_b;
    if (c && m->collides) coll_ray(c, r);
}
