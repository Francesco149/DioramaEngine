/* gregion.c — the regions. See gregion.h. */
#include "gregion.h"
#include <string.h>
#include "crt.h"
#include "gmath.h"
#include "gobj.h"
#include "pacer.h"
#include "rview.h"

/* the port's own build: each manager's one class reset directly (its objects are not built yet: PORT-DEBT app-init) */
gregion_calls g_gregion_calls = { gcam_reset, gcam_reset, gzone_reset, gentry_reset };

static gplayer *s_subject, *s_player;
static int32_t s_boss_on, s_boss1_region;
static uint8_t s_follow, s_listener_on;
gcams_refs g_gcams = { &s_subject, &s_player, &s_boss_on, &s_boss1_region, &s_follow, &s_listener_on };
/* PORT-DEBT(listener, stub, 0x4d67c0): the 3D sound's listener (DirectSound) is not ported — the port's own build sets
 * nothing there */
static void no_listener(const float *pos, float yaw) {}
gcams_calls g_gcams_calls = { no_listener };

static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline double d64(long double x) { volatile double v = (double)x; return v; }

/* FUN_00439940: RegionCamera's reset — off; the look-at 0, 0, 0, the eye 0, 15, −30, the eased look-at 0; snap; +0x60..+0x440
 * zeroed (both specs, the offset, fovy, rate), then: the look-at's spec mode 1 (its fixed point −17, 1, 1 and −9, 1, −4,
 * −4, 1, 4 after it; 0.01, 3), the eye's an orbit (pitch 0.6457718, dist 34; 1), fovy π/10, rate 0.015 */
void gcam_reset(gcam *r)
{
    static const float view[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 15.0f, -30.0f };   /* .rdata 0x52ff04, 0x52ff00 */
    static const float b4[9] = { -17.0f, 1.0f, 1.0f, -9.0f, 1.0f, -4.0f, -4.0f, 1.0f, 4.0f };   /* 0x52fef0, 0x52feec, 0x52fd64, 0x52fbc8 */
    memcpy(r->at, view, sizeof view);
    r->at_smooth[0] = r->at_smooth[1] = r->at_smooth[2] = 0.0f;
    r->on = 0;
    r->keep = 0;
    r->snap = 1;
    memset(&r->spec_at, 0, 0x3e0);
    r->rate = 0x1.eb851ep-7f;                   /* 0.015 (0x52fefc) */
    r->spec_eye.mode = 3;
    r->fovy = 0x1.41b2f8p-2f;                   /* π/10 (0x52fef8) */
    r->spec_at.unk_50 = 3;
    r->spec_eye.pitch = 0x1.4aa29ap-1f;         /* 0.6457718 (0x52fef4) */
    r->spec_at.mode = 1;
    r->spec_eye.unk_50 = 1;
    r->spec_eye.dist = 34.0f;                   /* 0x52dda0 */
    memcpy(r->spec_at.fixed, b4, 12);
    memcpy(r->spec_at.unk_60, b4 + 3, 24);
    r->spec_at.unk_4c = 0x1.47ae14p-7f;         /* 0.01 (0x52fe50) */
}

/* FUN_0043b8e0: RegionFog's reset — off, +0x38 and the parameters zeroed */
void gzone_reset(gzone *z)
{
    z->on = 0;
    z->unk_05[0] = 0;
    memset(&z->unk_38, 0, 0x20);
}

/* FUN_0043b110: RegionEntry's reset */
void gentry_reset(gentry *e)
{
    e->on = 0;
    e->unk_05 = 0;
    e->unk_38 = 0;
    e->unk_3c = 0;
    e->unk_40 = 0;
    e->unk_ac = 0;
    memset(e->unk_48, 0, sizeof e->unk_48);
}

/* FUN_004397e0: with the regions built, every one reset (its slot 0), the camera's terms taken from region 0 and copied to
 * the blend's start; then none in use, the blend done (rate 0.025), reset set, no forced region, the subject's point, the
 * lerp and the weight zeroed */
void gcams_reset(gcams *m)
{
    if (m->r) {
        for (int i = 0; i < 64; i++) g_gregion_calls.cam(&m->r[i]);
        const gcam *r0 = m->r;
        memcpy(m->cur_terms.at, r0->at, 24);
        memcpy(m->cur_terms.ofs, r0->ofs, 12);
        m->cur_terms.fovy = r0->fovy;
        m->cur_terms.pitch = r0->spec_eye.pitch;
        m->from = m->cur_terms;
    }
    m->n = 0;
    m->rate = 0x1.99999ap-6f;                   /* 0.025 (0x52fee8) */
    m->cur = 0;
    m->t = 1.0f;
    m->prev = 0;
    m->w_linear = 0;
    m->reset = 1;
    m->force = -1;
    for (int k = 0; k < 3; k++) m->subj[k] = m->lerp_a[k] = m->lerp_b[k] = 0.0f;
    m->w_target = m->w = m->w_rate = 0.0f;
    m->force_rate = 0.0f;
}

/* FUN_00439160: the first free region of 64 taken (on), n raised past it; none: −1 */
int32_t gcams_slot(gcams *m)
{
    int32_t i = 0;
    while (m->r[i].on)
        if (++i >= 64) return -1;
    m->r[i].on = 1;
    if (m->n < (uint32_t)(i + 1)) m->n = (uint32_t)(i + 1);
    return i;
}

/* FUN_004391e0: region 0 taken if it is free, then reset (a tail call of its slot 0: off again, n stays) */
void gcams_first(gcams *m)
{
    if (!m->r[0].on) gcams_slot(m);
    g_gregion_calls.cam_first(&m->r[0]);
}

/* FUN_0043b290: every zone of 16 reset (its slot 0); reset set, the blend step 0.025, none in use, t 0 */
void fog_reset(gfog *m)
{
    for (int i = 0; i < 16; i++) g_gregion_calls.zone(&m->zone[i]);
    m->reset = 1;
    m->rate = 0x1.99999ap-6f;                   /* 0.025 (0x52fee8) */
    m->n = 0;
    m->t = 0.0f;
}

/* FUN_0043b2d0: a zone's parameters — the colour's bytes (r = bits 16..23) scaled by 1/255 (x87: the double constant,
 * one rounding at the precision in force), alpha 1, the three terms */
void fog_param(float *p, uint32_t rgb, float a, float b, float c)
{
    const double k = 0.003921568859368563;      /* .rdata 0x52ff58 */
    p[0] = (float)((double)(int32_t)((rgb >> 16) & 0xff) * k);
    p[1] = (float)((double)(int32_t)((rgb >> 8) & 0xff) * k);
    p[2] = (float)(k * (double)(int32_t)(rgb & 0xff));
    p[3] = 1.0f;
    p[4] = a;
    p[5] = b;
    p[6] = c;
}

/* FUN_0043b210: the first free zone of 16 taken (on), n raised past it; none: −1 */
int32_t fog_slot(gfog *m)
{
    int32_t i = 0;
    while (m->zone[i].on)
        if (++i >= 16) return -1;
    m->zone[i].on = 1;
    if (m->n < (uint32_t)(i + 1)) m->n = (uint32_t)(i + 1);
    return i;
}

/* FUN_0043b340: zone 0 taken if it is free (0x43b210: the first free one — zone 0 itself), its parameters set */
void fog_put(gfog *m, const float *p)
{
    if (!m->zone[0].on) fog_slot(m);
    memcpy(m->zone[0].param, p, sizeof m->zone[0].param);
}

/* FUN_0043aaa0: every entry of 32 reset (its slot 0), none in use */
void gentries_reset(gentries *m)
{
    for (int i = 0; i < 32; i++) g_gregion_calls.entry(&m->e[i]);
    m->n = 0;
}

/* FUN_00448f30: the subject's camera point — its x, z; y its height (+0x380 + +0x408, stored), raised by how far its
 * position's y is above that past 2.5, or lowered while below by more than +0x408 */
void gcam_subject(const gplayer *a, float *out)
{
    out[0] = a->pos[0];
    out[2] = a->pos[2];
    const float h = f32((long double)a->unk_380 + a->unk_408);
    out[1] = h;
    const float d = f32((long double)a->pos[1] - h);
    if (d > 2.5f) out[1] = f32((long double)h + ((long double)d - 2.5));   /* .rdata 0x530cb8, 0x530cb0 */
    else {
        const float n = -a->unk_408;
        if (n > d) out[1] = f32((long double)h + ((long double)d - n));
    }
}

/* FUN_004394c0: a point clamped into the shape — taken relative to its origin, turned and clamped (0x4c6e10), back */
void gshape_xform(const gshape *s, float *out, const float *in)
{
    const float v[3] = { f32((long double)in[0] - s->origin[0]), f32((long double)in[1] - s->origin[1]),
                         f32((long double)in[2] - s->origin[2]) };
    box_clamp_rot(out, v, s->box, s->angle);
    for (int k = 0; k < 3; k++) out[k] = f32((long double)s->origin[k] + out[k]);
}

/* the subject's point moved from lerp_b toward lerp_a by w (eased unless w_linear), while w is not 0 */
static void subj_point(const gcams *m, float *p)
{
    memcpy(p, m->subj, 12);
    if (m->w != 0.0f) {
        float w = m->w;
        if (!m->w_linear) w = ease01(w);
        for (int k = 0; k < 3; k++) p[k] = f32(((long double)m->lerp_a[k] - m->lerp_b[k]) * w + m->lerp_b[k]);
    }
}

/* FUN_00439ac0: one end of the camera by its spec — 0 the fixed point; 1 the subject's point; 3 an orbit of dist at the
 * pitch about the centre c, its yaw −π/2 − yaw, or (aim) about the subject's point, turned to face away from c (toward it
 * with aim's bit 0 clear) — the CRT's atan2, the x87 fsin / fcos; the pitch's cosine and the centre's x kept as doubles
 * (fstp qword: IDA's listing hides the size); other modes leave out; then clamped into the spec's shape when xform */
void gcam_spec_eval(gcams *m, int32_t which, float *out, const gcam_spec *s, const float *c, const float *unused)
{
    switch (s->mode) {
    case 0: memcpy(out, s->fixed, 12); break;
    case 1: subj_point(m, out); break;
    case 3: {
        float p[3], cc[3];
        subj_point(m, p);
        memcpy(cc, c, 12);
        float yaw = f32(-0x1.921fb6p+0 - (long double)s->yaw);      /* .rdata 0x52ff08 */
        if (s->aim) {
            float dx = f32((long double)p[0] - cc[0]), dz = f32((long double)p[2] - cc[2]);
            if (!(s->aim & 1)) { dx = -dx; dz = -dz; }
            const float t0 = yaw;
            const float a = f32(crt_atan2(dz, dx));
            memcpy(cc, p, 12);
            yaw = f32((long double)t0 - ((long double)a + 0x1.921fb6p+0));   /* 0x52c0a8 */
        }
        const double cp = d64(x87_fcos(s->pitch));
        const double cx = cc[0];
        cc[0] = f32((long double)cx - x87_fcos(yaw) * s->dist * (long double)cp);
        const double cp2 = d64(x87_fcos(s->pitch));
        cc[2] = f32(x87_fsin(yaw) * s->dist * (long double)cp2 + cc[2]);
        cc[1] = f32(x87_fsin(s->pitch) * s->dist + cc[1]);
        memcpy(out, cc, 12);
        break;
    }
    default: break;
    }
    if (s->xform) gshape_xform(&s->shape, out, out);
}

/* FUN_00439d80: a region's look-at (from its spec, about its fixed point) and eye (about the look-at); unless the look-at's
 * spec is 2: the subject's point as the look-at when the eye aims ≥ 3, its y eased toward it by 0.15 a frame (snap: taken
 * whole), kept as the look-at */
void gcam_terms_update(gcam *r, gcams *m)
{
    float t[3];
    memcpy(t, r->at, 12);
    gcam_spec_eval(m, 0, t, &r->spec_at, r->spec_at.fixed, &r->unk_444);
    gcam_spec_eval(m, 1, r->eye, &r->spec_eye, t, &r->unk_448);
    if (r->spec_at.mode == 2) return;
    if (r->spec_eye.aim >= 3) memcpy(t, m->subj, 12);
    if (r->snap) {
        memcpy(r->at_smooth, t, 12);
        r->snap = 0;
    } else {
        const float u = r->at_smooth[1];
        const float k = f32((long double)g_pacer_cfg->step * 0x1.333334p-3);   /* .rdata 0x52fe98 (double)0.15f */
        r->at_smooth[1] = f32(((long double)t[1] - u) * k + u);
        r->at_smooth[0] = t[0];
        r->at_smooth[2] = t[2];
    }
    memcpy(r->at, r->at_smooth, 12);
}

/* FUN_00439e90: the region kept; w moved toward w_target by min(1, step · w_rate) (w_rate 0 once there); then in a boss
 * fight the boss's camera: the first's arena's two regions by the player's distance (y doubled) and height, the fifth's
 * by the player's height (2 above −38.5, else 3; at least 2), the second's dist / pitch (or region 2's look-at centre),
 * the seventh's centres, dist, pitch and fovy into the region — 1; no boss: 0 */
uint8_t gcams_pick(gcams *m, int32_t *region)
{
    *region = (int32_t)m->cur;
    if (m->w_rate != 0.0f) {
        const float step = 1.0f <= m->w_rate ? 1.0f : f32((long double)g_pacer_cfg->step * m->w_rate);
        if (m->w_rate != 0.0f) {
            if (m->w_target < m->w) {
                const float v = f32((long double)m->w - step);
                m->w = v;
                if (m->w_target >= v) {
                    m->w = m->w_target;
                    m->w_rate = 0.0f;
                }
            }
            if (m->w_target > m->w) {
                const float v = f32((long double)step + m->w);
                m->w = v;
                if (m->w_target <= v) {
                    m->w = m->w_target;
                    m->w_rate = 0.0f;
                }
            }
        }
    }
    if (!*g_gcams.boss_on) return 0;
    const gplayer *pl = *g_gcams.player;
    const gplayer *b1 = (const gplayer *)g_gobj.pool[GP_BOSS1].live[0];
    if (b1) {
        int32_t base = *g_gcams.boss1_region;
        if (*region != base && *region != base + 1) *region = base;
        float d[3] = { f32((long double)b1->pos[0] - pl->pos[0]), f32((long double)b1->pos[1] - pl->pos[1]),
                       f32((long double)b1->pos[2] - pl->pos[2]) };
        d[1] = f32((long double)d[1] + d[1]);
        const float r2 = f32((long double)d[0] * d[0] + (long double)d[1] * d[1] + (long double)d[2] * d[2]);
        const float pz = pl->pos[2];
        if ((long double)pz >= 3.5 && r2 <= 81.0f) *region = base + 1;   /* .rdata 0x52ff20, 0x52ff18 */
        else if (pz <= 4.0f) *region = base;                               /* 0x52fbc8 */
        else if (r2 >= 90.25f) *region = base;                             /* 0x52ff14 */
        return 1;
    }
    if (g_gobj.pool[GP_BOSS5].live[0]) {
        if ((uint32_t)*region < 2) *region = 3;
        *region = -38.5f < pl->pos[2] ? 2 : 3;                             /* 0x52ff10 */
        return 1;
    }
    const gboss2 *b2 = (const gboss2 *)g_gobj.pool[GP_BOSS2].live[0];
    if (b2) {
        if (!b2->unk_228) {
            m->r[*region].spec_eye.dist = b2->dist;
            m->r[*region].spec_eye.pitch = b2->pitch;
        } else if (*region == 2) memcpy(m->r[2].spec_at.fixed, b2->pos, 12);
        return 1;
    }
    const gboss7 *b7 = (const gboss7 *)g_gobj.pool[GP_BOSS7].live[0];
    if (b7) {
        gcam *r = &m->r[*region];
        memcpy(r->spec_eye.fixed, b7->eye_fixed, 12);
        memcpy(r->spec_at.fixed, b7->at_fixed, 12);
        r->spec_eye.dist = b7->dist;
        r->spec_eye.pitch = b7->pitch;
        r->fovy = b7->fovy;
        return 1;
    }
    return 0;
}

/* FUN_0043a240: the camera regions' frame. The subject's point; the region — the boss's, else (with a subject) the first
 * in use from 1 whose shape holds the subject (none: the current one if it keeps, else 0), a forced one over both. A
 * change (or a reset): the terms kept as the blend's start; a region whose spec is 2 takes the current terms (no blend);
 * else a blend at the larger of the two regions' rates (forced: force_rate; under FLT_EPSILON: 0.015), a blend already
 * running blended from as well; a rate of 1 or more: no blend. Force −2 holds force_rate until the blend ends. Both
 * regions' terms updated; t advanced by min(1, step · rate); the terms the region's (t 1) or the regions' eased blend
 * (and from `from` by t while blending); then the view (0x439580) and the listener (0.175 of the way from the look-at
 * to the eye, facing π/2 − the view's yaw) */
void gcams_update(gcams *m)
{
    const gplayer *subj = *g_gcams.subject;
    if (subj) gcam_subject(subj, m->subj);
    int32_t pick = (int32_t)m->cur;
    uint32_t reg;
    if (gcams_pick(m, &pick) || !subj) reg = (uint32_t)pick;
    else {
        reg = m->r[m->cur].keep ? (uint32_t)pick : 0;
        for (uint32_t i = 1; i < m->n; i++) {
            const gcam *r = &m->r[i];
            if (!r->on) continue;
            const float d[3] = { f32((long double)subj->pos[0] - r->shape.origin[0]), f32((long double)subj->pos[1] - r->shape.origin[1]),
                                 f32((long double)subj->pos[2] - r->shape.origin[2]) };
            if (box_test_rot(d, r->shape.box, r->shape.angle)) { reg = i; break; }
        }
    }
    if (m->force > -1) reg = (uint32_t)m->force;
    if (m->reset || m->cur != reg) {
        int instant = 0;
        m->cur = reg;
        m->from = m->cur_terms;
        gcam *r = &m->r[reg];
        if (r->spec_at.mode == 2) {
            memcpy(r->at, m->cur_terms.at, 12);
            memcpy(r->at_smooth, r->at, 12);
            instant = 1;
            m->t = 1.0f;
        }
        r = &m->r[m->cur];
        if (r->spec_eye.mode == 2) {
            memcpy(r->eye, m->cur_terms.eye, 12);
            r->spec_eye.pitch = m->cur_terms.pitch;
            memcpy(r->ofs, m->cur_terms.ofs, 12);
            r->fovy = m->cur_terms.fovy;
            instant = 1;
            m->t = 1.0f;
        }
        if (!m->reset && !instant && !(1.0f <= m->r[m->cur].rate)) {
            m->blending = !(1.0f == m->t);
            if (m->blending) m->from = m->cur_terms;
            m->t = 0.0f;
            const float rate = m->r[m->cur].rate;
            m->rate = rate;
            if (m->r[m->prev].rate > rate) m->rate = m->r[m->prev].rate;
            if (m->force > -1) m->rate = m->force_rate;
            if (0x1p-23f > m->rate) m->rate = 0x1.eb851ep-7f;                  /* .rdata 0x52ff38, 0x52fefc */
        } else {
            m->t = 1.0f;
            m->rate = 1.0f;
            m->reset = 0;
            m->r[m->cur].snap = 1;
        }
    }
    if (m->force == -2) {
        if (1.0f == m->t) m->force = -1;
        else m->rate = m->force_rate;
    }
    gcam_terms_update(&m->r[m->cur], m);
    if (m->cur != m->prev) gcam_terms_update(&m->r[m->prev], m);
    if (!(1.0f == m->t)) {
        const float step = 1.0f <= m->rate ? 1.0f : f32((long double)g_pacer_cfg->step * m->rate);
        const float v = f32((long double)m->t + step);
        m->t = v;
        if (v >= 1.0f) m->t = 1.0f;
    }
    gcam_terms *T = &m->cur_terms;
    if (1.0f == m->t) {
        const gcam *c = &m->r[m->cur];
        memcpy(T->at, c->at, 12);
        memcpy(T->eye, c->eye, 12);
        memcpy(T->ofs, c->ofs, 12);
        T->fovy = c->fovy;
        m->prev = m->cur;
        T->pitch = c->spec_eye.pitch;
    } else {
        const float w = m->t;
        float e;
        if (w <= 0.0f) e = 0.0f;
        else if (w >= 1.0f) e = 1.0f;
        else e = ease(w);
        const gcam *c = &m->r[m->cur], *p = &m->r[m->prev];
        for (int k = 0; k < 3; k++) T->at[k] = f32(((long double)c->at[k] - p->at[k]) * e + p->at[k]);
        for (int k = 0; k < 3; k++) T->eye[k] = f32(((long double)c->eye[k] - p->eye[k]) * e + p->eye[k]);
        for (int k = 0; k < 3; k++) T->ofs[k] = f32(((long double)c->ofs[k] - p->ofs[k]) * e + p->ofs[k]);
        T->pitch = f32(((long double)c->spec_eye.pitch - p->spec_eye.pitch) * e + p->spec_eye.pitch);
        T->fovy = f32(((long double)c->fovy - p->fovy) * e + p->fovy);
        if (m->blending) {
            const float tt = m->t;
            const gcam_terms *F = &m->from;
            for (int k = 0; k < 3; k++) T->at[k] = f32(((long double)T->at[k] - F->at[k]) * tt + F->at[k]);
            for (int k = 0; k < 3; k++) T->eye[k] = f32(((long double)T->eye[k] - F->eye[k]) * tt + F->eye[k]);
            for (int k = 0; k < 3; k++) T->ofs[k] = f32(((long double)T->ofs[k] - F->ofs[k]) * tt + F->ofs[k]);
            T->fovy = f32(((long double)T->fovy - F->fovy) * tt + F->fovy);
            T->pitch = f32(((long double)T->pitch - F->pitch) * tt + F->pitch);
        }
    }
    if (!*g_gcams.follow) return;
    rv_follow(T->fovy, T->pitch, T->eye, T->at, T->ofs);
    if (!*g_gcams.listener_on) return;
    float L[3];
    for (int k = 0; k < 3; k++) L[k] = f32(((long double)T->eye[k] - T->at[k]) * 0x1.666666p-3 + T->at[k]);   /* 0x52ff30 */
    const float yaw = f32(0x1.921fb6p+0 - (long double)g_view->yaw);
    g_gcams_calls.listener(L, yaw);
}
