/* ranimstep.c — the animation controller. See ranimstep.h. x87 at the game's 24-bit control word: retail's operation order,
 * each `fstp dword` forced (xf32), long double where retail keeps a value on the x87 stack (the step's dt stays loaded:
 * exact); compares decoded as retail branches (NaN noted). An unsigned → x87 conversion is retail's fild + 2^32 (.rdata
 * 0x52dd58) when negative (u2ld). The fsin wrapper 0x4e8810 (stdcall, retn 4: fld the float, fsin) is gmath.h's x87_fsin;
 * the CRT's floor (0x4fa5a0) is exact; __ftol2_sse (0x4f6ad0) is crt.h's crt_ftol; memcpy for the CRT's (0x4f6600) and the
 * dword moves. */
#include "ranimstep.h"
#include <math.h>
#include <string.h>
#include "crt.h"
#include "gmath.h"
#include "ranim.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}

/* FUN_004e3100 / YSF_005218e0 (thiscall on the context; EAX junk): every node's blend pose = its sampled one — scale, rotation,
 * translation, as dwords (the count unsigned) */
void anim_snap_blend(rmesh_ctx *ctx)
{
    const uint32_t n = ctx->nnodes;
    for (uint32_t i = 0; i < n; i++) {
        rnode *d = &ctx->root[i];
        memcpy(d->blend_scale, d->scale, 12);
        memcpy(d->blend_rot, d->rot, 16);
        memcpy(d->blend_pos, d->pos, 12);
    }
}

#ifndef DE_GAME_YSF   /* Felghana: the controller with the motion area */
/* FUN_004e8650 (thiscall, retn 10h): motion k set — nothing without motions; the stop flag off; with `blend` the sampled
 * pose snapshotted to blend from (0x4e3100), weight 1 (flag bit 1). The range first .. first + count − 1 (wrapping); the
 * time first + ofs, the stop first + stop_ofs (−1: the last), each clamped into the range (unsigned; the stop not before
 * the time) */
void anim_set(ranim_ctl *c, int32_t k, int32_t blend, uint32_t ofs, uint32_t stop_ofs)
{
    if (!c->seqs) return;
    c->flags &= ~1u;
    c->seq = k;
    if (blend) anim_snap_blend(c->ctx);
    const ranim_seq *s = &c->seqs[c->seq];
    const uint32_t first = s->first, last = s->count + first - 1u;
    c->first = xf32(u2ld(first));
    c->last = xf32(u2ld(last));
    uint32_t t = first + ofs;
    if (t < first) t = first;
    else if (t > last) t = last;
    uint32_t e = last;
    if (stop_ofs != 0xffffffffu) {
        e = first + stop_ofs;
        if (e < t) e = t;
        else if (e > last) e = last;
    }
    c->t = xf32(u2ld(t));
    c->stop = xf32(u2ld(e));
    if (blend) {
        c->flags |= 2u;
        c->blend = 1.0f;
    }
}

/* FUN_004e8850 (thiscall, retn 4): the controller stepped by dt. With motions (the motion's record taken once, before any
 * new set): an ascending range (last > first: fcompp test 41h jne, NaN not) moves the time forward by speed × dt, else back;
 * past the stop (forward: stop ≤ t; back: stop ≥ t; NaN not) the stop flag, and the motion's next: −1 the time at the stop,
 * −2 at the range's other end (forward: first; back: last), else that motion set (0x4e8650: no blend, the whole range). A
 * weight not 0 (fcom test 44h jnp: NaN falls) falls by blend_rate × dt; at 0 or below (NaN not) blending ends, weight 0.
 * Then each working material with flags bit 1 (unsigned count read once): its c2 components val += rate × dt (stored
 * there and into c2), plus sin(phase += freq × dt) × amp when amp is not 0 (NaN too) */
void anim_step(ranim_ctl *c, float dt)
{
    if (c->seqs) {
        const ranim_seq *s = &c->seqs[c->seq];
        if (c->last > c->first) {
            const float t = xf32((long double)s->speed * dt + c->t);
            c->t = t;
            if (c->stop <= t) {
                c->flags |= 1u;
                const int32_t n = s->next;
                if (n == -1) c->t = c->stop;
                else if (n == -2) c->t = c->first;
                else anim_set(c, n, 0, 0, 0xffffffffu);
            }
        } else {
            const float t = xf32((long double)c->t - (long double)s->speed * dt);
            c->t = t;
            if (c->stop >= t) {
                c->flags |= 1u;
                const int32_t n = s->next;
                if (n == -1) c->t = c->stop;
                else if (n == -2) c->t = c->last;
                else anim_set(c, n, 0, 0, 0xffffffffu);
            }
        }
        if (0.0f != c->blend) {
            const float w = xf32((long double)c->blend - (long double)s->blend_rate * dt);
            c->blend = w;
            if (w <= 0.0f) {
                c->flags &= ~2u;
                c->blend = 0.0f;
            }
        }
    }
    if (!c->mats) return;
    const uint32_t n = c->nmats;
    for (uint32_t i = 0; i < n; i++) {
        rmaterial *m = &c->mats[i];
        if (!(*(const uint8_t *)&m->flags & 2)) continue;
        for (int j = 0; j < 4; j++) {
            const float v = xf32((long double)m->c2_anim[j].rate * dt + m->c2_wave[j].val);
            m->c2_wave[j].val = v;
            m->c2[j] = v;
            if (0.0f != m->c2_anim[j].amp) {                          /* fldz; fcomp test 44h jnp */
                const float ph = xf32((long double)dt * m->c2_anim[j].freq + m->c2_wave[j].phase);
                m->c2_wave[j].phase = ph;
                m->c2[j] = xf32(x87_fsin(ph) * m->c2_anim[j].amp + m->c2[j]);
            }
        }
    }
}

#endif
/* FUN_004e3050 / YSF_00521880 (thiscall on the context, retn 8; EAX junk): its world matrix into dst's first 0x40 bytes, its node count at
 * +0x44, +0x48 / +0x4C zero; each node's 0xD0 bytes from +0x40 into buf (stride 0xD0; the count re-read, unsigned) */
void anim_copy(const rmesh_ctx *ctx, ranim_ctl *dst, uint8_t *buf)
{
    memcpy(&dst->world, &ctx->world, sizeof(D3DMATRIX));
    dst->nnodes = ctx->nnodes;
    dst->zero[0] = 0;
    dst->zero[1] = 0;
    const uint32_t n = ctx->nnodes;
    for (uint32_t i = 0; i < n; i++) memcpy(buf + 0xd0u * i, (const uint8_t *)&ctx->root[i] + 0x40, 0xd0);
}

/* FUN_004e3c30 / YSF_00522380 (thiscall on the context): each point placed (on above 0: fcom test 1 je, NaN places) at its node's world
 * translation (dwords), then — a pull not 0 (fucom test 44h jnp: NaN pulls) — moved toward its neighbour's by k:
 * pull > 0 (fcom test 5 jp: ordered) the child's (k = pull; none: the parent's, k = −pull), else the parent's (k = −pull;
 * none: the child's, k = pull); neither: left there. Each difference, product and sum a float */
void anim_points(rmesh_ctx *ctx)
{
    const uint32_t n = ctx->npts;
    for (uint32_t i = 0; i < n; i++) {
        ranim_pt *p = &ctx->pts[i];
        if (0.0f >= p->on) continue;
        const rnode *nd = p->node;
        memcpy(p->pos, &nd->world._41, 12);
        const float w = p->pull;
        if (w == 0.0f) continue;
        const rnode *to;
        float k;
        if (0.0f < w) {
            to = nd->child;
            k = w;
            if (!to) {
                to = nd->parent;
                k = xf32(-(long double)w);                            /* fchs; fstp / fld */
            }
        } else {
            to = nd->parent;
            k = xf32(-(long double)w);
            if (!to) {
                to = nd->child;
                k = w;
            }
        }
        if (!to) continue;
        const float dx = xf32((long double)to->world._41 - p->pos[0]);
        const float dy = xf32((long double)to->world._42 - p->pos[1]);
        const float dz = xf32((long double)to->world._43 - p->pos[2]);
        const float mx = xf32((long double)dx * k);
        const float my = xf32((long double)dy * k);
        const float mz = xf32((long double)dz * k);
        p->pos[0] = xf32((long double)p->pos[0] + mx);
        p->pos[1] = xf32((long double)p->pos[1] + my);
        p->pos[2] = xf32((long double)p->pos[2] + mz);
    }
}

/* FUN_004e2fd0 / YSF_00521840 (thiscall on the context, retn 4): the points' positions into out (dwords, 12 bytes each; unsigned count) */
void anim_points_out(const rmesh_ctx *ctx, float (*out)[3])
{
    const uint32_t n = ctx->npts;
    for (uint32_t i = 0; i < n; i++) memcpy(out[i], ctx->pts[i].pos, 12);
}

#ifndef DE_GAME_YSF
/* FUN_004e8a00 (thiscall, retn 8): with a context, its pose (0x4e3b80) at the time over keys floor(first) ..
 * + floor(last − first) (the difference stored, each floor stored as a float, __ftol2_sse; the count + 1 wrapping) with the
 * weight, world → the context's matrix, local → the root's; then with a snapshot buffer the nodes copied out (0x4e3050),
 * with a points buffer the points placed (0x4e3c30) and copied out (0x4e2fd0), with working materials those copied into
 * the context's (0x184 × its count). Each step re-reads the context pointer */
void anim_ctl_pose(ranim_ctl *c, const D3DMATRIX *world, const D3DMATRIX *local)
{
    rmesh_ctx *m = c->ctx;
    if (!m) return;
    const float blend = c->blend;
    const float span = xf32((long double)c->last - c->first);
    const int32_t count = (int32_t)((uint32_t)crt_ftol(xf32(floor(span))) + 1u);
    const int32_t first = crt_ftol(xf32(floor(c->first)));
    anim_pose(m, world, local, c->t, first, count, blend);
    if (c->snap) anim_copy(c->ctx, c, c->snap);
    if (c->pts) {
        anim_points(c->ctx);
        anim_points_out(c->ctx, c->pts);
    }
    if (c->mats) memcpy(c->ctx->materials, c->mats, 0x184u * c->ctx->nmat);
}
#endif
