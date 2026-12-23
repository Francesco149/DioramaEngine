/* ysf/xx3.c — see ysf/xx3.h. The mists' particles are sub 0 (gxxnew.c xx_drift_setup); the draws of the generator come in retail's order, one of
 * them (random_scaled(2 pi)) for nothing. */
#include "ysf/xx3.h"
#include "ysf/effect.h"
#include <d3dx9math.h>
#include <stdio.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gactdraw.h"
#include "gactnew.h"
#include "gai.h"
#include "gcache.h"
#include "gdamage.h"
#include "geffect.h"
#include "gmath.h"
#include "gobj.h"
#include "gshadow.h"
#include "gsound.h"
#include "gxxnew.h"
#include "pstats.h"
#include "ranim.h"
#include "rfx.h"
#include "rscene.h"
#include "rtext.h"
#include "rview.h"
#include "sysapi.h"

yxx3_refs g_yxx3;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline long double u2ld(uint32_t u) { return (long double)u; }
static void xx_dies(gxx *o) { o->state |= 2; o->flags &= ~0x80u; }
static gxx *xx_alloc(void)
{
    void *m = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return m ? xx_new(m) : NULL;
}
#define TAU 6.2831855f
#define DEG 0x1.1df46ap-6                 /* (double)(float)(pi / 180) */

/* k of the way from the eye to the look-at */
static void ahead(float *p, float k)
{
    const rview *v = g_view;
    for (int i = 0; i < 3; i++) p[i] = xf32(((long double)v->at[i] - v->eye[i]) * k + v->eye[i]);
}
/* a whole sub-step counted (dead past `count`); 0: nothing more to do */
static int mist_step(gxx *o, yxx_mist *m)
{
    if (*g_gxx.paused || !*g_gxx.whole) return 0;
    if (m->n >= m->count) { xx_dies(o); return 0; }
    m->n++;
    return ((void *const *)g_gobj.pool[GP_MESH].live)[0] != NULL;
}

/* YSF_004f0010: one particle that keeps its place before the eye, drifting a little */
void yxx_mist29_update(gxx *o)
{
    yxx_mist *m = (yxx_mist *)(void *)&o->u;
    if (!mist_step(o, m)) return;
    const rview *v = g_view;
    if (!m->made) {
        m->made = 1;
        m->k = random_range(0.35f, 0.45f);
        ahead(m->off, m->k);
        for (int i = 0; i < 3; i++) m->off[i] = xf32((long double)m->off[i] - v->at[i]);
        gxx_drift_spec s;
        memset(&s, 0, sizeof s);
        s.key = (uint32_t)(uintptr_t)g_imgtex[43];                      /* 0x593b44 */
        s.mode = 0x46c1u;
        s.layer = 11;
        s.rgba = 0x80ffffffu;
        s.depth = -1.75f;
        s.k1 = xf32(u2ld(m->count) * 0x1.555582p-2);
        s.k2 = xf32((long double)s.k1 + s.k1);
        s.size[0] = s.size[1] = s.size[2] = s.size[3] = 7.0f;
        s.alpha[1] = 0.8f;
        s.alpha[2] = 0.6f;
        gxx *x = xx_alloc();
        if (!x) return;
        (void)random_scaled(TAU);
        m->all = random_range(-2.0f, 2.0f);
        m->off[0] = xf32((long double)m->off[0] + m->all);
        m->off[2] = xf32((long double)m->off[2] + m->all);
        m->off[1] = xf32((long double)m->all + m->off[1]);
        m->rate[0] = random_range(-0.005f, 0.005f);
        m->rate[2] = random_range(-0.0001f, 0.0001f);
        m->rate[1] = random_range(-0.001f, 0.001f);
        for (int i = 0; i < 3; i++) m->sum[i] = xf32((long double)m->rate[i] + m->sum[i]);
        s.end = xf32(u2ld(m->count));
        xx_drift_setup(x, &s);
        for (int j = 0; j < 4; j++) {
            x->u.drift.v[j].u = xf32((long double)x->u.drift.v[j].u * 4.0);
            x->u.drift.v[j].v = xf32((long double)x->u.drift.v[j].v * 4.0);
        }
        m->child = x;
        return;
    }
    for (int i = 0; i < 3; i++) m->sum[i] = xf32((long double)m->rate[i] + m->sum[i]);
    static const int ord[3] = { 0, 2, 1 };
    for (int j = 0; j < 3; j++) {                                       /* (retail does not ask whether the particle still lives) */
        const int i = ord[j];
        m->child->pos[i] = xf32((long double)m->all + ((long double)m->sum[i] + ((long double)m->off[i] + v->at[i])));
    }
}

/* the spec subs 30 .. 32 share: fading in over a tenth of the life, out from `last` tenths on, turned at random */
static void mist_spec(gxx_drift_spec *s, const yxx_mist *m, int tex, uint32_t mode, uint32_t rgba, float depth, float size)
{
    memset(s, 0, sizeof *s);
    s->key = (uint32_t)(uintptr_t)g_imgtex[tex];
    s->mode = mode;
    s->layer = 11;
    s->rgba = rgba;
    s->depth = depth;
    s->k1 = xf32(u2ld(m->count) * 0x1.99999ap-4);
    s->size[0] = s->size[1] = s->size[2] = s->size[3] = size;
    s->alpha[1] = s->alpha[2] = 1.0f;
}
/* at `p` + a random offset (x, z, y) */
static void mist_place(gxx_drift_spec *s, const float *p, float rx, float rz, float ry)
{
    (void)random_scaled(TAU);
    s->pos[0] = xf32((long double)random_range(-rx, rx) + p[0]);
    s->pos[2] = xf32((long double)random_range(-rz, rz) + p[2]);
    s->pos[1] = xf32((long double)random_range(-ry, ry) + p[1]);
}

/* YSF_004f0520: one particle, on its first sub-step */
void yxx_mist30_update(gxx *o)
{
    yxx_mist *m = (yxx_mist *)(void *)&o->u;
    if (!mist_step(o, m)) return;
    m->model = ((gxx_mesh *const *)g_gobj.pool[GP_MESH].live)[0]->model;
    if (m->n != 1) return;
    float p[3];
    ahead(p, random_range(0.5f, 0.55f));
    const float size = xf32((long double)random_range(0.1f, 0.25f) + 1.0);
    gxx_drift_spec s;
    mist_spec(&s, m, 458, 0x46c1u, 0x60ffffffu, xf32((long double)size * -0x1.99999ap-3), size);     /* 0x5941c0 */
    const float q = s.k1;
    s.k1 = xf32((long double)q + q);
    s.k2 = xf32((long double)q * 3.0);
    s.angle = xf32((long double)random_range(0.0f, 360.0f) * DEG);
    gxx *x = xx_alloc();
    if (!x) return;
    mist_place(&s, p, 3.0f, 2.0f, 3.0f);
    s.vel[0] = random_range(0.001f, 0.003f);
    s.vel[2] = random_range(0.001f, 0.003f);
    s.vel[1] = random_range(0.006f, 0.018f);
    const uint32_t r = random_mod(12);
    s.end = xf32(u2ld(m->count) + u2ld(r));
    xx_drift_setup(x, &s);
    m->last = x;
}

/* YSF_004f0890: each 16th sub-step a flake falling (render mode 0x4641) */
void yxx_mist31_update(gxx *o)
{
    yxx_mist *m = (yxx_mist *)(void *)&o->u;
    if (!mist_step(o, m) || (m->n & 15)) return;
    float p[3];
    ahead(p, random_range(0.5f, 0.55f));
    p[1] = xf32((long double)p[1] + 3.0);
    gxx_drift_spec s;
    mist_spec(&s, m, 44, 0x4641u, 0xffffffffu, -0.01f, 0.04f);          /* 0x593b48 */
    s.k2 = xf32((long double)s.k1 * 4.0);
    s.angle = xf32((long double)random_range(0.0f, 360.0f) * DEG);
    gxx *x = xx_alloc();
    if (!x) return;
    mist_place(&s, p, 6.0f, 6.0f, 6.0f);
    s.vel[1] = -random_range(0.012f, 0.024f);
    const uint32_t r = random_mod(3);
    s.end = xf32(u2ld(m->count) + u2ld(r));
    xx_drift_setup(x, &s);
    m->last32 = x;
}

/* YSF_004f0ba0: each 16th sub-step a spark rising */
void yxx_mist32_update(gxx *o)
{
    yxx_mist *m = (yxx_mist *)(void *)&o->u;
    if (!mist_step(o, m) || (m->n & 15)) return;
    float p[3];
    ahead(p, random_range(0.5f, 0.55f));
    p[1] = xf32((long double)p[1] + 3.0);
    gxx_drift_spec s;
    mist_spec(&s, m, 26, 0x46c1u, 0xffffffffu, -0x1.70a3d8p-8f, 0x1.70a3d8p-6f);                     /* 0x593b00 */
    s.k2 = xf32((long double)s.k1 * 4.0);
    s.angle = xf32((long double)random_range(0.0f, 360.0f) * DEG);
    gxx *x = xx_alloc();
    if (!x) return;
    mist_place(&s, p, 6.0f, 6.0f, 6.0f);
    s.vel[0] = random_range(-0.024f, 0.024f);
    s.vel[2] = random_range(-0.024f, 0.024f);
    s.vel[1] = random_range(0.012f, 0.024f);
    const uint32_t r = random_mod(3);
    s.end = xf32(u2ld(m->count) + u2ld(r));
    xx_drift_setup(x, &s);
    m->last32 = x;
}

/* YSF_004eaf80: the marker from the actor's channel (gscr_xx.c xx_sprite_setup's second half) */
void yxx_mark_setup(gxx *o, const void *spec)
{
    yxx_mark *d = (yxx_mark *)(void *)&o->u;
    o->sub = 6;
    g_fxnew.xx_live[6]++;
    memcpy(d, spec, 0x34);
    memcpy(o->pos, spec, 12);
    d->verts = g_sys.new_arr(0x70);
    gchan *c = g_sys.new_arr(0x108);
    if (c) memset(c, 0, 0x108);
    d->chan = c;
    if (c->tab) return;
    chan_init(c, d->aso);
    memset(&d->chan->mark, 0, 0x60);
    d->chan->stop = -1;
    chan_set(d->chan, d->mot);
    d->chan->frame = d->frame;
    d->chan->ani = d->ani;
    chan_quad(d->chan, d->verts, 1.0f, 0xffffffffu, 0, 0, 1.0f);
}

/* YSF_004eb0e0: its sprite and its ground shadow. x takes the sprite's lift too: retail's own */
void yxx_mark_update(gxx *o)
{
    yxx_mark *d = (yxx_mark *)(void *)&o->u;
    if (!*g_gxx.follow) return;
    float q[3];
    q[0] = xf32((long double)o->pos[0] + d->spr_y);
    q[1] = xf32(((long double)o->pos[1] - d->base) + d->spr_y);
    q[2] = o->pos[2];
    const float b = xf32((long double)chan_bias(d->chan) + d->unk_184);
    const float fx = xf32((long double)g_view->view_t._31 * b);
    const float fy = xf32((long double)g_view->view_t._32 * b);
    const float fz = xf32((long double)b * g_view->view_t._33);
    q[0] = xf32((long double)q[0] - fx);
    q[1] = xf32((long double)q[1] - fy);
    q[2] = xf32((long double)q[2] - fz);
    if (!rs_frustum_sphere(q, 3.0f)) return;
    D3DXMATRIX T;
    D3DXMatrixTranslation(&T, q[0], q[1], q[2]);
    D3DMATRIX *world = (D3DMATRIX *)(void *)((uint8_t *)o + 0x60);
    D3DXMatrixMultiply((D3DXMATRIX *)world, (const D3DXMATRIX *)&g_view->yaw_rot, &T);
    chan_face(d->chan, d->yaw);
    chan_upload(d->chan);
    chan_quad(d->chan, d->verts, *g_gactdraw.skew, 0xffffffffu, 0, 0, 1.0f);
    const float dx = xf32((long double)g_view->eye[0] - o->pos[0]);
    const float dy = xf32((long double)g_view->eye[1] - o->pos[1]);
    const float dz = xf32((long double)g_view->eye[2] - o->pos[2]);
    drawrec_quad *r = draw_alloc(11, 2, 28);
    if (r) {
        r->h.key0 = 0;
        r->h.key1 = crt_ftol((((long double)dy * dy + (long double)dx * dx) + (long double)dz * dz) * 10000.0);
        r->mode = 0x47c1;
        r->world = world;
        r->tex = (uint32_t)(uintptr_t)d->chan->tex[0].tex;
        r->verts = d->verts;
    }
    float at[3];
    at[0] = o->pos[0];
    at[1] = xf32((long double)o->pos[1] - d->base);
    at[2] = o->pos[2];
    shadow_blob(3, 0xffffffffu, at, d->shadow, d->ground, 0, g_rview.up);
}

/* YSF_004ed6d0: a spring (Ys VI: gxx.c xx_spring_update): the player within 1.4 and half a step of its height is healed, his three companions too */
void yxx_spring_update(gxx *o)
{
    if (*g_gxx.paused || !*g_gxx.whole) return;
    if (o->u.spring.cool) { o->u.spring.cool--; return; }
    gplayer *p = g_yxx3.players[0];
    if (!p) return;
    const float dx = xf32((long double)o->pos[0] - p->pos[0]);
    const float dy = xf32((long double)o->pos[1] - p->pos[1]);
    const float dz = xf32((long double)o->pos[2] - p->pos[2]);
    if (!((long double)dz * dz + (long double)dx * dx < 1.96f)) { *g_yxx3.inside = 0; return; }
    if (!(xf32(__builtin_fabsl(xf32((long double)dy + 1.0))) < 0.5f)) return;
    if (!*g_yxx3.inside) {
        *g_yxx3.inside = 1;
        gs_play(18, 0x400);
    }
    if (!(*g_yxx3.fx_guard & 1)) {
        *g_yxx3.fx_guard |= 1;
        g_yxx3.fx_at[0] = 0.0f;
        g_yxx3.fx_at[1] = -1.0f;
        g_yxx3.fx_at[2] = 0.0f;
    }
    o->u.spring.cool = 15;
    if (g_ps->stats.hp >= 1.0f && hp_add(999.0f)) {
        hp_hud();
        g_ps->dirty |= 0x75u;
        ps_update();
        gs_play(102, 0x400);
        const float zero[3] = { 0.0f, 0.0f, 0.0f }, one[3] = { 1.0f, 1.0f, 1.0f };
        void *fx = fx_spawn(100, g_yxx3.fx_at, zero, one, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        if (fx) yfx_attach(fx, (uint8_t *)p + 0x20, g_yxx3.fx_at, zero, one, 2);
    }
    for (int i = 1; i < 4; i++) {
        gplayer *a = g_yxx3.players[i];
        if (a && a->stats.hp >= 1.0f) a->stats.hp = a->stats.max_hp;
    }
}

static const char s_img_fmt[] = "data\\image\\%s.dds";
static const struct { const char *name; int32_t kind; } s_img[85] = {       /* .rdata 0x55fd70 */
    { "t_200a", 25 }, { "t_200b", 25 }, { "t_200c", 25 }, { "t_200d", 25 }, { "t_200e", 25 }, { "t_200f", 25 }, { "t_200g", 25 }, { "t_200h", 25 }, {
    "t_200i", 25 }, { "t_200j", 25 }, { "t_210a", 25 }, { "t_210b", 25 }, { "t_210c", 25 }, { "t_300a", 25 }, { "t_310a", 25 }, { "t_320a", 25 }, {
    "t_350a", 25 }, { "t_360a", 25 }, { "t_370a", 25 }, { "t_380a", 25 }, { "t_380b", 25 }, { "t_390a", 25 }, { "t_500a", 25 }, { "t_500b", 25 }, {
    "t_600a", 25 }, { "t_610a", 25 }, { "t_610b", 25 }, { "t_620a", 25 }, { "t_630a", 25 }, { "t_640a", 25 }, { "t_640b", 25 }, { "t_640c", 25 }, {
    "t_700a", 25 }, { "t_700b", 25 }, { "t_700c", 25 }, { "t_760a", 25 }, { "t_760b", 25 }, { "t_760c", 25 }, { "t_760d", 25 }, { "v_000", 25 }, {
    "v_001", 25 }, { "v_002", 25 }, { "v_003", 25 }, { "v_004", 25 }, { "v_005", 25 }, { "v_006", 25 }, { "v_007", 25 }, { "v_008", 25 }, { "v_009",
    25 }, { "v_010", 25 }, { "v_011", 25 }, { "v_100", 26 }, { "v_101", 26 }, { "v_110", 23 }, { "v_111", 23 }, { "v_120", 26 }, { "v_200", 26 }, {
    "v_201", 26 }, { "v_202", 26 }, { "v_203", 26 }, { "v_204", 26 }, { "v_205", 26 }, { "v_300", 26 }, { "v_301", 26 }, { "v_302", 26 }, { "v_303",
    26 }, { "v_304", 26 }, { "v_305", 26 }, { "v_306", 26 }, { "v_307", 26 }, { "v_308", 26 }, { "v_309", 26 }, { "v_310", 26 }, { "v_400", 26 }, {
    "v_401", 26 }, { "v_402", 26 }, { "v_403", 26 }, { "v_404", 26 }, { "v_405", 26 }, { "v_406", 26 }, { "v_407", 26 }, { "v_408", 26 }, { "v_500",
    23 }, { "v_999", 25 }, { "fin", 26 },
};
/* YSF_004eb750: Ys VI's img_kind over Felghana's 85 pictures */
int32_t yimg_kind(const char *path)
{
    for (int i = 0; i < 85; i++) {
        char s[0x100];
        sprintf(s, s_img_fmt, s_img[i].name);
        if (!crt_stricmp(s, path)) return s_img[i].kind;
    }
    return 25;
}

/* YSF_004eb810: gscr_obj.c pic_setup without the second language's names */
void yxx_pic_setup(const void *spec, void *xx)
{
    gxx *o = xx;
    o->sub = 8;
    g_fxnew.xx_live[8]++;
    memcpy(&o->u, spec, 0x58);
    o->u.pic.fade_speed = 1.0f;
    for (int i = 0; i < 4; i++) o->u.pic.color[i] = 0xffffffffu;
    char path[0x100];
    sprintf(path, s_img_fmt, o->u.pic.file);
    const int32_t kind = yimg_kind(path);
    int32_t v = -1;
    for (int32_t i = 0; i < 8; i++) {
        char s[0x20];
        sprintf(s, "data\\image\\v20%d.dds", (int)i);
        if (!crt_stricmp(s, path)) { v = i; break; }
    }
    rc_texinfo info;
    void *t = rc_tex_load(path, (uint32_t)kind, 1, v != -1 ? 0 : 2, &info, 1);
    o->u.pic.tex = t;
    if (!t) return;
    uint16_t w, h;
    memcpy(&w, (const uint8_t *)&info + 0x18, 2);
    memcpy(&h, (const uint8_t *)&info + 0x1a, 2);
    *(uint32_t *)(void *)&o->u.raw[0x9c] = w;
    *(uint32_t *)(void *)&o->u.raw[0xa0] = h;
}

/* YSF_004eb7e0: the eight kept pictures given back */
void yxx_pics_free(void)
{
    for (int i = 0; i < 8; i++)
        if (g_yxx3.v2_tex[i]) {
            rc_release(g_yxx3.v2_tex[i], 0);
            g_yxx3.v2_tex[i] = NULL;
        }
}

/* YSF_004ef5a0: the mirror's target given back (the surface, then the texture) */
void yxx_mirror_release(gxx *o)
{
    gxx_mirror *m = &o->u.mirror;
    if (m->surf) { IDirect3DSurface9_Release((IDirect3DSurface9 *)m->surf); m->surf = NULL; }
    if (m->tex) { IDirect3DTexture9_Release((IDirect3DTexture9 *)m->tex); m->tex = NULL; }
}
