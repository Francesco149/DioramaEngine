/* gregion.c — the regions. See gregion.h. */
#include "gregion.h"
#include "retail_data.h"
#include <string.h>
#include "crt.h"
#include "gmath.h"
#include "gobj.h"
#ifdef DE_GAME_YSF
#include "ysf/region.h"
#else
#include "gscr_wnd.h"
#endif
#include "pacer.h"
#include "rview.h"
#include "rdevice.h"
#include "rstate.h"
#include "gsound.h"

/* the port's own build: each manager's one class reset directly (its objects are not built yet: PORT-DEBT app-init) */
gregion_calls g_gregion_calls = { gcam_reset, gcam_reset, gzone_reset, gentry_reset };

static gplayer *s_subject, *s_player;
static int32_t s_boss_on, s_boss1_region;
static uint8_t s_follow, s_listener_on;
gcams_refs g_gcams = { &s_subject, &s_player, &s_boss_on, &s_boss1_region, &s_follow, &s_listener_on };
static void port_listener(const float *pos, float yaw) { snd_listener(pos, yaw); }   /* its HRESULT unread */
gcams_calls g_gcams_calls = { port_listener };

static gcams s_cams;
static gfog s_fog;
static gentries s_entries;
static uint8_t s_paused, s_on, s_no_exit, s_dim, s_dim_on, s_spawn[0x64];
static int32_t s_busy_a, s_busy_b, s_exit_lock, s_next_map, s_exit_map;
static float s_fade[2];
genv_refs g_genv = { &s_cams, &s_fog, &s_entries, &s_paused, &s_on, &s_no_exit, &s_busy_a, &s_busy_b, &s_exit_lock, &s_next_map,
                     s_fade, &s_exit_map, s_spawn, &s_dim, &s_dim_on };
#ifndef DE_GAME_YSF
/* PORT-DEBT(exit-script, stub, 0x490b30): a scripted exit's GoScript (constructor, init 0x490bc0) is not ported — the port's
 * own build makes none (its lock 0x491020: gscr_wnd.c scr_lock) */
static void *no_script(void *o) { return 0; }
static void no_script_init(void *o) {}
static void script_lock(void *o, int32_t a) { scr_lock(o, a); }   /* the pointer's untyped GoScript */
genv_calls g_genv_calls = { no_script, no_script_init, script_lock };
#endif

#ifdef DE_GAME_YSF
#define RV_YAW g_lens->yaw
#else
#define RV_YAW g_view->yaw
#endif
static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline double d64(long double x) { volatile double v = (double)x; return v; }

/* FUN_00439940 / YSF_0041ec90: RegionCamera's reset — off; the look-at 0, 0, 0, the eye 0, 15, −30, the eased look-at 0; snap; +0x60..+0x440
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

/* FUN_0043b8e0 / YSF_0041fdc0: RegionFog's reset — off, +0x38 and the parameters zeroed */
void gzone_reset(gzone *z)
{
    z->on = 0;
    z->keep = 0;
    memset(&z->unk_38, 0, 0x20);
}

/* FUN_0043b110 / YSF_0041f470: RegionEntry's reset */
void gentry_reset(gentry *e)
{
    e->on = 0;
    e->unk_05 = 0;
    e->kill = 0;
    e->unk_3c = 0;
    e->next_map = 0;
    e->unk_ac = 0;
    memset(e->spawn, 0, sizeof e->spawn);
}

/* FUN_004397e0 / YSF_0041eaf0: with the regions built, every one reset (its slot 0), the camera's terms taken from region 0 and copied to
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

/* FUN_00439160 / YSF_0041eaa0: the first free region of 64 taken (on), n raised past it; none: −1 */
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

/* FUN_0043b290 / YSF_00420310: every zone of 16 reset (its slot 0); reset set, the blend step 0.025, none in use, t 0 */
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

/* FUN_0043b210 / YSF_004202d0: the first free zone of 16 taken (on), n raised past it; none: −1 */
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

/* FUN_0043aaa0 / YSF_0041f9a0: every entry of 32 reset (its slot 0), none in use */
void gentries_reset(gentries *m)
{
    for (int i = 0; i < 32; i++) g_gregion_calls.entry(&m->e[i]);
    m->n = 0;
}

/* FUN_00448f30 / YSF_0042e320: the subject's camera point — its x, z; y its height (+0x380 + +0x408, stored), raised by how far its
 * position's y is above that past 2.5, or lowered while below by more than +0x408 */
void gcam_subject(const gplayer *a, float *out)
{
    out[0] = a->pos[0];
    out[2] = a->pos[2];
    const float h = f32((long double)a->unk_380 + a->unk_408);
    out[1] = h;
    const float d = f32((long double)a->pos[1] - h);
#ifdef DE_GAME_YSF
    if (d > 5.0f) out[1] = f32((long double)h + ((long double)d - 5.0));
#else
    if (d > 2.5f) out[1] = f32((long double)h + ((long double)d - 2.5));   /* .rdata 0x530cb8, 0x530cb0 */
#endif
    else {
        const float n = -a->unk_408;
        if (n > d) out[1] = f32((long double)h + ((long double)d - n));
    }
}

/* FUN_004394c0 / YSF_0041f3e0: a point clamped into the shape — taken relative to its origin, turned and clamped (0x4c6e10), back */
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

/* FUN_00439ac0 / YSF_0041ee90: one end of the camera by its spec — 0 the fixed point; 1 the subject's point; 3 an orbit of dist at the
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

/* FUN_00439d80 / YSF_0041f160: a region's look-at (from its spec, about its fixed point) and eye (about the look-at); unless the look-at's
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

/* FUN_00439e90 / YSF_0041f250: the region kept; w moved toward w_target by min(1, step · w_rate) (w_rate 0 once there); then in a boss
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
#ifdef DE_GAME_YSF   /* the fifth boss's camera alone, region 0's */
    const uint8_t *b5 = g_gobj.pool[GP_BOSS5].live[0];
    if (!b5 || *region) return 0;
    gcam *r0 = m->r;
    memcpy(r0->spec_eye.fixed, b5 + 0x2c4, 12);
    memcpy(r0->spec_at.fixed, b5 + 0x2d0, 12);
    memcpy(&r0->spec_eye.dist, b5 + 0x2f4, 4);
    memcpy(&r0->spec_eye.pitch, b5 + 0x2f8, 4);
    memcpy(&r0->fovy, b5 + 0x2fc, 4);
    return 1;
#else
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
#endif
}

/* FUN_0043a240 / YSF_0041e2a0: the camera regions' frame. The subject's point; the region — the boss's, else (with a subject) the first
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
#ifndef DE_GAME_YSF
            if (m->r[m->prev].rate > rate) m->rate = m->r[m->prev].rate;
#endif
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
#ifdef DE_GAME_YSF
    g_yregion_calls.follow(T->fovy, T->pitch, T->eye, T->at, T->ofs);
#else
    rv_follow(T->fovy, T->pitch, T->eye, T->at, T->ofs);
#endif
    if (!*g_gcams.listener_on) return;
    float L[3];
    for (int k = 0; k < 3; k++) L[k] = f32(((long double)T->eye[k] - T->at[k]) * 0x1.666666p-3 + T->at[k]);   /* 0x52ff30 */
    const float yaw = f32(0x1.921fb6p+0 - (long double)RV_YAW);
    g_gcams_calls.listener(L, yaw);
}

/* FUN_0043b430 / YSF_004203d0: the fog's colour (D3DRS_FOGCOLOR) — each of r, g, b × 255 truncated (x87 fistp, the precision in force),
 * its low byte; alpha 0xff */
void fog_color(const float *c)
{
    const uint32_t r = (uint32_t)(int64_t)((long double)c[0] * 255.0);   /* .rdata 0x52ff60 */
    const uint32_t g = (uint32_t)(int64_t)((long double)c[1] * 255.0);
    const uint32_t b = (uint32_t)(int64_t)(255.0 * (long double)c[2]);
    g_rd->fog_color[0] = ((((r | 0xffffff00u) << 8) | (g & 0xff)) << 8) | (b & 0xff);
}

/* FUN_0043b520 / YSF_0041fe80: the fog zones' frame, as the camera regions' — the zone the subject stands in (the current one if it keeps,
 * else 0); a switch blends at the mean of the two zones' rates (per frame, unscaled; a rate of 1 or more: at once), a
 * blend already running blended from as well; the parameters the zone's (t 1) or the eased lerp (alpha 1, the rate term
 * left); the colour (× 0.65 with both dim flags), the device's fog start / end, the vertex shaders' −1 / (end − start) and
 * end / (end − start) */
void fog_blend(gfog *m)
{
    const gplayer *subj = *g_gcams.subject;
    uint32_t pick = m->cur;
    if (subj) {
        if (!m->zone[pick].keep) pick = 0;
        for (uint32_t i = 1; i < m->n; i++) {
            const gzone *z = &m->zone[i];
            if (!z->on) continue;
            const float d[3] = { f32((long double)subj->pos[0] - z->shape.origin[0]), f32((long double)subj->pos[1] - z->shape.origin[1]),
                                 f32((long double)subj->pos[2] - z->shape.origin[2]) };
            if (box_test_rot(d, z->shape.box, z->shape.angle)) { pick = i; break; }
        }
    }
    if (m->reset || m->cur != pick) {
        m->prev = m->cur;
        m->cur = pick;
        const float cr = m->zone[pick].param[6];
        if (1.0f <= cr) m->t = 1.0f;
        else {
            m->blending = !(1.0f == m->t);
            if (m->blending) memcpy(m->from, m->param, sizeof m->from);
            m->t = 0.0f;
            m->rate = f32(((long double)m->zone[m->prev].param[6] + cr) * 0.5);   /* .rdata 0x52dab8 */
        }
    }
    if (m->reset) {
        m->t = 1.0f;
        m->reset = 0;
    }
    if (!(1.0f == m->t)) {
        const float v = f32((long double)m->t + m->rate);
        m->t = v;
        if (v >= 1.0f) m->t = 1.0f;
    }
    static const int8_t K[5] = { 0, 1, 2, 4, 5 };   /* bytes: as int32 its first 16 equal an unrelated retail table */
    if (1.0f == m->t) {
        memcpy(m->param, m->zone[m->cur].param, sizeof m->param);
        m->prev = m->cur;
    } else {
        const float w = m->t;
        float e;
        if (w <= 0.0f) e = 0.0f;
        else if (w >= 1.0f) e = 1.0f;
        else e = ease(w);
        const gzone *P = &m->zone[m->prev], *Cz = &m->zone[m->cur];
        for (int i = 0; i < 5; i++) {
            const int k = K[i];
            m->param[k] = f32((long double)P->param[k] + ((long double)Cz->param[k] - P->param[k]) * e);
            if (k == 2) m->param[3] = 1.0f;
        }
        if (m->blending) {
            const float tt = m->t;
            for (int i = 0; i < 5; i++) {
                const int k = K[i];
                m->param[k] = f32((long double)m->from[k] + ((long double)m->param[k] - m->from[k]) * tt);
                if (k == 2) m->param[3] = 1.0f;
            }
        }
    }
    float dim[4];
    const float *col = m->param;
    if (*g_genv.fog_dim && *g_genv.fog_dim_on) {
        const long double K65 = 0x1.4cccccp-1;                   /* .rdata 0x52ff70 (double)0.65f */
        for (int k = 0; k < 3; k++) dim[k] = f32((long double)m->param[k] * K65);
        dim[3] = f32(K65 * m->param[3]);
        col = dim;
    }
    fog_color(col);
    const float end = m->param[5];
    g_rd->fog_start = m->param[4];
    RD_FOG_END = end;
    const float d = f32((long double)end - g_rd->fog_start);
    g_rd_fogvs[0] = f32(-1.0 / (long double)d);                 /* .rdata 0x52ff68 */
    g_rd_fogvs[1] = f32((long double)end / d);
}

#ifndef DE_GAME_YSF   /* Felghana: ysf/region.c */
/* FUN_0043acd0: an exit — unless a map change is pending or locked: the fade set (0, 1) (0x4426e0), the next map and the
 * entrance record taken; with the player: a GoScript started (kind 1: the pool, its constructor, init, start(0)), or
 * the player walks 100 along its heading (+0x16c bit 5 cleared unless +0x58e) */
void gentry_exit(gentry *e)
{
    if (*g_genv.next_map || *g_genv.exit_lock) return;
    g_genv.fade[0] = 0.0f;
    g_genv.fade[1] = 1.0f;
    *g_genv.exit_map = e->next_map;
    memcpy(g_genv.spawn, e->spawn, sizeof e->spawn);
    *g_genv.next_map = e->next_map;
    gplayer *pl = *g_gcams.player;
    if (!pl) return;
    if (e->kind == 1) {
        void *o = pool_alloc(&g_gobj.pool[GP_SCRIPT], 0x210);
        o = o ? g_genv_calls.script_new(o) : 0;
        if (o) {
            g_genv_calls.script_init(o);
            g_genv_calls.script_start(o, 0);
        }
        return;
    }
    pl->walk_to[0] = f32(x87_fcos(pl->heading) * 100.0 + pl->pos[0]);   /* .rdata 0x52ff48 */
    pl->flags16c &= ~0x20u;
    const uint32_t fl = pl->flags16c;
    pl->walk_to[1] = f32(x87_fsin(pl->heading) * 100.0 + pl->pos[2]);
    pl->unk_448 = 0x1.f5c28ep-4f;                                       /* 0x52ff44 (0x3dfae147, not 0.1225's nearest) */
    pl->unk_44c = 1.0f;
    if (pl->unk_58e) pl->flags16c = fl | 0x20u;
}

#endif
/* the point p relative to a shape's origin, inside the turned box */
static int in_shape(const gshape *s, const float *p)
{
    const float d[3] = { f32((long double)p[0] - s->origin[0]), f32((long double)p[1] - s->origin[1]), f32((long double)p[2] - s->origin[2]) };
    return box_test_rot(d, s->box, s->angle);
}

/* FUN_0043aeb0 / YSF_0041f540: the entries' frame — each in use: the player inside it exits (0x43acd0) unless exits are off or busy; a kill
 * zone kills the live actors other than the player (0x448ed0) and the live GoXx of sub 1 inside it (the pools' counts
 * and lists read once per pass) */
void gentries_update(gentries *m)
{
    const gplayer *pl = *g_gcams.player;
    for (uint32_t i = 0; i < m->n; i++) {
        gentry *e = &m->e[i];
        if (!e->on) continue;
        if (pl && in_shape(&e->shape, pl->pos) && !*g_genv.no_exit && (uint32_t)*g_genv.busy_a + (uint32_t)*g_genv.busy_b == 0)
            gentry_exit(e);
        if (!e->kill) continue;
        const gpool *ap = &g_gobj.pool[GP_ACTOR];
        const uint32_t an = ap->n;
        void **alive = ap->live;
        for (uint32_t j = 0; j < an; j++) {
            gobj *a = (gobj *)alive[j];
#ifdef DE_GAME_YSF
            if (!a->state && (const void *)a != (const void *)pl && in_shape(&e->shape, a->pos)) {
                g_yregion_calls.fx_end_owned((const uint8_t *)a + 0x20);
                g_yregion_calls.actor_kill(alive[j]);
            }
#else
            if (!a->state && (const void *)a != (const void *)pl && in_shape(&e->shape, a->pos)) actor_kill((gobj *)alive[j]);
#endif
        }
        const gpool *xp = &g_gobj.pool[GP_XX];
        const uint32_t xn = xp->n;
        void **xlive = xp->live;
        for (uint32_t j = 0; j < xn; j++) {
            gobj *o = (gobj *)xlive[j];
            if (!o->state && o->sub == 1 && in_shape(&e->shape, o->pos)) {
                gobj *k = (gobj *)xlive[j];
                k->state |= 2;
                k->flags &= ~0x80u;
            }
        }
    }
}

#ifndef DE_GAME_YSF
/* FUN_00435a30: the environment's frame — unless paused: the entries and the fog (when on), then the camera regions */
void genv_update(void)
{
    if (*g_genv.paused) return;
    if (*g_genv.on) {
        gentries_update(g_genv.entries);
        fog_blend(g_genv.fog);
    }
    gcams_update(g_genv.cams);
}
#endif
