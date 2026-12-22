/* ranim.c — the model pose chain. See ranim.h. x87: retail's operand order; long double where retail keeps
 * a value on the x87 stack (the in-game 24-bit precision control rounds each operation alike), f32() where
 * it stores a float (fstp dword) and later reloads it: gnu11's fast excess precision would otherwise keep
 * the unrounded register value. Flag tests: the C form named per site keeps retail's unordered branch. */
#include <string.h>
#include <d3dx9math.h>
#include "ranim.h"

static const D3DXQUATERNION s_quat_identity = { 0.0f, 0.0f, 0.0f, 1.0f };   /* .data 0x569ac8 */

static int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }   /* lea: wraps */

/* fstp dword (+ fld dword): rounded to float through memory */
static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* (b − a) × f + a, stored: fld b; fsub a; fmul f; fadd a; fstp dword */
static inline float lerp(float a, float b, float f) { return f32(((long double)b - a) * f + a); }

/* the key bisection retail inlines per key array (0x4e3269..0x4e32b5 combined, 0x4e35cc..0x4e3618 matrix,
 * 0x4e36c5..0x4e370a scale, 0x4e388d..0x4e38d7 rotation, 0x4e3a2e..0x4e3a76 translation): lo and hi clamped
 * to n − 1 (cmp; jl: signed), then while lo + 1 != hi the midpoint (sar of the wrapped sum) becomes lo when
 * its key time is not after t (fld key; fcomp t; test ah, 41h; jnz: less, equal or unordered), else hi.
 * *lo_io: the key at or before t; returns the next one (lo itself when lo >= hi). Key i's time is at
 * time0 + i × stride bytes. */
static int32_t key_search(const float *time0, uint32_t stride, int32_t n, float t, int32_t *lo_io, int32_t hi)
{
    int32_t lo = *lo_io;
    if (!(lo < n)) lo = add32(n, -1);
    if (!(hi < n)) hi = add32(n, -1);
    int32_t next = lo;
    if (lo < hi) {
        while (add32(lo, 1) != hi) {
            const int32_t mid = add32(hi, lo) >> 1;
            const float k = *(const float *)((const uint8_t *)time0 + (uint32_t)mid * stride);
            if (!(k > t)) lo = mid;
            else hi = mid;
        }
        next = add32(lo, 1);
    }
    *lo_io = lo;
    return next;
}

/* a key pair's fraction at t (0x4e32b8..0x4e3316, 0x4e370d..0x4e3771, 0x4e38da..0x4e393d, 0x4e3a79..0x4e3adf):
 * tt = t, or the next key's time when that is before t (fld k1; fcompp; test ah, 5; jp skips greater, equal,
 * unordered); dt = k1 − k0 stored; (tt − k0) / dt stored when dt > 0 or unordered (fcom; test ah, 41h; jp),
 * else 0 (fldz) */
static float key_frac(float k0, float k1, float t)
{
    float tt = t;
    if (k1 < t) tt = k1;
    const float dt = f32((long double)k1 - k0);
    if (!(dt <= 0.0f)) return f32(((long double)tt - k0) / dt);
    return 0.0f;
}

/* the scale onto the local matrix (0x4e3360..0x4e33f2 combined, 0x4e37b8..0x4e383d separate): blended toward
 * blend_scale unless blend == 0 (fucom; test ah, 44h; jnp: only equal skips; unordered blends) */
static void pose_scale(rnode *n, float blend)
{
    float x, y, z;
    if (blend != 0.0f) {
        x = lerp(n->scale[0], n->blend_scale[0], blend);
        y = lerp(n->scale[1], n->blend_scale[1], blend);
        z = lerp(n->scale[2], n->blend_scale[2], blend);
    } else {
        x = n->scale[0];
        y = n->scale[1];
        z = n->scale[2];
    }
    D3DXMatrixScaling(&n->local, x, y, z);
}

/* the sampled rotation's tail (0x4e341b..0x4e34b6 combined, 0x4e395a..0x4e39e5 separate): w negated; slerped
 * toward blend_rot into *qb unless blend == 0 (fucom; test ah, 44h; jnp); then times slerp(identity, rot_ex,
 * rot_ex_w), in place, unless that weight is 0 (fldz; fcomp w; test ah, 44h; jnp: only equal skips).
 * Returns the rotation: the node's, or *qb. */
static D3DXQUATERNION *pose_rot(rnode *n, float blend, D3DXQUATERNION *qb)
{
    n->rot[3] = -n->rot[3];
    D3DXQUATERNION *q = (D3DXQUATERNION *)n->rot;
    if (blend != 0.0f) {
        D3DXQuaternionSlerp(qb, (const D3DXQUATERNION *)n->rot, (const D3DXQUATERNION *)n->blend_rot, blend);
        q = qb;
    }
    if (0.0f != n->rot_ex_w) {
        D3DXQUATERNION r __attribute__((aligned(16)));   /* var_60 */
        D3DXQuaternionSlerp(&r, &s_quat_identity, (const D3DXQUATERNION *)n->rot_ex, n->rot_ex_w);
        D3DXQuaternionMultiply(q, q, &r);
    }
    return q;
}

/* the translation onto the local matrix (0x4e351f..0x4e35ba → 0x4e3b52..0x4e3b7a; the separate path joins at
 * 0x4e352a from 0x4e3b23): blended toward blend_pos unless blend == 0 (fucom(p); test ah, 44h; jnp) */
static void pose_translate(rnode *n, float blend)
{
    D3DXMATRIX m __attribute__((aligned(16)));           /* var_40 */
    float x, y, z;
    if (blend != 0.0f) {
        x = lerp(n->pos[0], n->blend_pos[0], blend);
        y = lerp(n->pos[1], n->blend_pos[1], blend);
        z = lerp(n->pos[2], n->blend_pos[2], blend);
    } else {
        x = n->pos[0];
        y = n->pos[1];
        z = n->pos[2];
    }
    D3DXMatrixTranslation(&m, x, y, z);
    D3DXMatrixMultiply(&n->local, &n->local, &m);        /* in place, as retail */
}

/* FUN_004e3250 / YSF_005219a0: sample one track at t over keys [lo, hi] into its node's local matrix. Combined keys: scale,
 * rotation, translation from one key pair. Else matrix keys: the nearer key's matrix (fraction > 0.5: the
 * next). Else separate scale / rotation / translation keys (identity / none / base_pos when absent). The
 * blend weight mixes scale, rotation and keyed translation toward the node's blend pose. */
void anim_track_sample(ranim_track *tr, float t, int32_t lo, int32_t hi, float blend)
{
    D3DXMATRIX m __attribute__((aligned(16)));           /* var_40 */
    D3DXQUATERNION qb __attribute__((aligned(16)));      /* var_50 */
    rnode *n = tr->node;

    if (tr->keys) {                                      /* 0x4e3263 */
        int32_t k = lo;
        const int32_t nx = key_search(&tr->keys->time, sizeof(ranim_key), tr->nkeys, t, &k, hi);
        const ranim_key *a = &tr->keys[k], *b = &tr->keys[nx];
        const float f = key_frac(a->time, b->time, t);   /* var_64 */
        n->scale[0] = lerp(a->scale[0], b->scale[0], f);
        n->scale[1] = lerp(a->scale[1], b->scale[1], f);
        n->scale[2] = lerp(a->scale[2], b->scale[2], f);
        pose_scale(n, blend);
        D3DXQuaternionSlerp((D3DXQUATERNION *)n->rot, (const D3DXQUATERNION *)a->rot, (const D3DXQUATERNION *)b->rot, f);
        D3DXQUATERNION *q = pose_rot(n, blend, &qb);
        D3DXMatrixRotationQuaternion(&m, q);
        D3DXMatrixMultiply(&n->local, &n->local, &m);
        n->pos[0] = lerp(a->pos[0], b->pos[0], f);
        n->pos[1] = lerp(a->pos[1], b->pos[1], f);
        n->pos[2] = lerp(a->pos[2], b->pos[2], f);
        pose_translate(n, blend);
        return;
    }

    if (tr->mat_keys) {                                  /* 0x4e35bf */
        int32_t k = lo;
        const int32_t nx = key_search(&tr->mat_keys->time, sizeof(ranim_mkey), tr->nmat, t, &k, hi);
        const float k0 = tr->mat_keys[k].time, k1 = tr->mat_keys[nx].time;
        float tt = t;                                    /* var_64 */
        if (k1 < t) tt = k1;                             /* 0x4e362c fcompp; test ah, 5; jp */
        const float dt = f32((long double)k1 - k0);      /* var_68 */
        if (!(dt <= 0.0f)) {                             /* 0x4e3665 fcom; test ah, 41h; jnp: equal / less skip */
            const float f = f32(((long double)tt - k0) / dt);
            if (0.5f < f) k = nx;                        /* 0x4e3682 fld 0.5f; fcomp f; test ah, 5; jp: only less moves */
        }
        memcpy(&n->local, &tr->mat_keys[k].m, sizeof(D3DMATRIX));   /* rep movsd */
        return;
    }

    if (tr->scale_keys) {                                /* 0x4e36b4 */
        int32_t k = lo;
        const int32_t nx = key_search(&tr->scale_keys->time, sizeof(ranim_vkey), tr->nscale, t, &k, hi);
        const ranim_vkey *a = &tr->scale_keys[k], *b = &tr->scale_keys[nx];
        const float f = key_frac(a->time, b->time, t);
        n->scale[0] = lerp(a->v[0], b->v[0], f);
        n->scale[1] = lerp(a->v[1], b->v[1], f);
        n->scale[2] = lerp(a->v[2], b->v[2], f);
        pose_scale(n, blend);
    } else {                                             /* 0x4e3847: identity, retail's store order */
        n->local._43 = 0.0f; n->local._42 = 0.0f; n->local._41 = 0.0f; n->local._34 = 0.0f;
        n->local._32 = 0.0f; n->local._31 = 0.0f; n->local._24 = 0.0f; n->local._23 = 0.0f;
        n->local._21 = 0.0f; n->local._14 = 0.0f; n->local._13 = 0.0f; n->local._12 = 0.0f;
        n->local._44 = 1.0f; n->local._33 = 1.0f; n->local._22 = 1.0f; n->local._11 = 1.0f;
    }

    if (tr->rot_keys) {                                  /* 0x4e3882 */
        int32_t k = lo;
        const int32_t nx = key_search(&tr->rot_keys->time, sizeof(ranim_qkey), tr->nrot, t, &k, hi);
        const ranim_qkey *a = &tr->rot_keys[k], *b = &tr->rot_keys[nx];
        const float f = key_frac(a->time, b->time, t);
        D3DXQuaternionSlerp((D3DXQUATERNION *)n->rot, (const D3DXQUATERNION *)a->q, (const D3DXQUATERNION *)b->q, f);
        D3DXQUATERNION *q = pose_rot(n, blend, &qb);
        if (tr->scale_keys) {                            /* 0x4e39ea */
            D3DXMatrixRotationQuaternion(&m, q);
            D3DXMatrixMultiply(&n->local, &n->local, &m);
        } else {
            D3DXMatrixRotationQuaternion(&n->local, q);
        }
    }

    if (tr->pos_keys) {                                  /* 0x4e3a23 */
        int32_t k = lo;
        const int32_t nx = key_search(&tr->pos_keys->time, sizeof(ranim_vkey), tr->npos, t, &k, hi);
        const ranim_vkey *a = &tr->pos_keys[k], *b = &tr->pos_keys[nx];
        const float f = key_frac(a->time, b->time, t);
        n->pos[0] = lerp(a->v[0], b->v[0], f);
        n->pos[1] = lerp(a->v[1], b->v[1], f);
        n->pos[2] = lerp(a->v[2], b->v[2], f);
        pose_translate(n, blend);
    } else {                                             /* 0x4e3b2c: base_pos, unblended */
        D3DXMatrixTranslation(&m, n->base_pos[0], n->base_pos[1], n->base_pos[2]);
        D3DXMatrixMultiply(&n->local, &n->local, &m);
    }
}

/* FUN_004e31c0 / YSF_005224b0: world = local × parent, then the children (child, next siblings) under it; ctx only passed on */
void anim_node_world(rmesh_ctx *ctx, rnode *node, const D3DMATRIX *parent)
{
    D3DXMatrixMultiply(&node->world, &node->local, parent);
    for (rnode *c = node->child; c; c = c->next) anim_node_world(ctx, c, &node->world);
}

/* FUN_004e3b80 / YSF_005222d0: pose a model at t — every track over keys [first, first + count − 1] with the blend weight;
 * local → the root's local matrix, world → the context's; root world = local × world, then the tree */
void anim_pose(rmesh_ctx *ctx, const D3DMATRIX *world, const D3DMATRIX *local, float t, int32_t first, int32_t count,
               float blend)
{
    const int32_t last = add32(add32(count, first), -1);   /* lea ecx, [eax+ebp-1] */
    const uint32_t n = ctx->ntracks;                         /* read once; test; jbe / sub; jnz: unsigned */
    for (uint32_t i = 0; i < n; i++) anim_track_sample(&ctx->tracks[i], t, first, last, blend);
    memcpy(&ctx->root->local, local, sizeof(D3DMATRIX));     /* rep movsd */
    memcpy(&ctx->world, world, sizeof(D3DMATRIX));           /* rep movsd */
    rnode *root = ctx->root;
    D3DXMatrixMultiply(&root->world, &root->local, &ctx->world);
    for (rnode *c = root->child; c; c = c->next) anim_node_world(ctx, c, &root->world);
}
