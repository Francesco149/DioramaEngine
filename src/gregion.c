/* gregion.c — the regions. See gregion.h. */
#include "gregion.h"
#include <string.h>

/* the port's own build: each manager's one class reset directly (its objects are not built yet: PORT-DEBT app-init) */
gregion_calls g_gregion_calls = { gcam_reset, gcam_reset, gzone_reset, gentry_reset };

/* FUN_00439940: RegionCamera's reset — off; the look-at 0, 0, 0, the eye 0, 15, −30; +0x50 zeroed, +0x5c set;
 * +0x60..+0x440 zeroed, then its defaults */
void gcam_reset(gcam *r)
{
    static const float view[6] = { 0.0f, 0.0f, 0.0f, 0.0f, 15.0f, -30.0f };   /* .rdata 0x52ff04, 0x52ff00 */
    static const float b4[9] = { -17.0f, 1.0f, 1.0f, -9.0f, 1.0f, -4.0f, -4.0f, 1.0f, 4.0f };   /* 0x52fef0, 0x52feec, 0x52fd64, 0x52fbc8 */
    memcpy(r->at, view, sizeof view);
    r->unk_050[0] = r->unk_050[1] = r->unk_050[2] = 0.0f;
    r->on = 0;
    r->unk_005 = 0;
    r->unk_05c = 1;
    memset(r->unk_060, 0, 0x3e0);
    r->rate = 0x1.eb851ep-7f;                   /* 0.015 (0x52fefc) */
    r->unk_268 = 3;
    r->fovy = 0x1.41b2f8p-2f;                   /* π/10 (0x52fef8) */
    r->unk_0b0 = 3;
    r->sway = 0x1.4aa29ap-1f;                   /* 0.6457718 (0x52fef4) */
    r->unk_094 = 1;
    r->unk_284 = 1;
    r->unk_274 = 34.0f;                         /* 0x52dda0 */
    memcpy(r->unk_0b4, b4, sizeof b4);
    r->unk_0ac = 0x1.47ae14p-7f;                /* 0.01 (0x52fe50) */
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
 * the blend's start; then none in use, the blend done (rate 0.025), reset set, no forced region, the rest zeroed */
void gcams_reset(gcams *m)
{
    if (m->r) {
        for (int i = 0; i < 64; i++) g_gregion_calls.cam(&m->r[i]);
        const gcam *r0 = m->r;
        memcpy(m->cur_terms.at, r0->at, 24);
        memcpy(m->cur_terms.ofs, r0->ofs, 12);
        m->cur_terms.fovy = r0->fovy;
        m->cur_terms.sway = r0->sway;
        m->from = m->cur_terms;
    }
    m->n = 0;
    m->rate = 0x1.99999ap-6f;                   /* 0.025 (0x52fee8) */
    m->cur = 0;
    m->t = 1.0f;
    m->unk_0c = 0;
    m->unk_a4 = 0;
    m->reset = 1;
    m->force = -1;
    for (int i = 0; i < 12; i++) m->unk_74[i] = 0.0f;
    m->unk_ac = 0.0f;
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
