/* ysf/effect.c — see ysf/effect.h. x87: each retail `fstp dword` forced (xf32). */
#include "ysf/effect.h"
#include "gdata.h"
#include "ghit.h"
#include "gobj.h"
#include "gsound.h"
#include "gupdate.h"
#include "sysapi.h"
#include "ysf/gstats.h"
#include <d3dx9math.h>
#include <string.h>

#define F(T, p, off) (*(T *)((uint8_t *)(p) + (off)))
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
yfx_refs g_yfx;
yfx_calls g_yfx_calls;
static gplayer *s_player;
gplayer *const *g_geffect_player = &s_player;
fxnew_calls g_fxnew_calls = { .child_a = fx_spawn, .child_b = fx_spawn };

/* the hit volume's start: retail's until ghit.c is in the build */
void hit_start(void *o, int32_t side, int32_t n, int32_t a, float b, float c, float r, int32_t id, int32_t d, int32_t e, int32_t l)
{ g_yfx_calls.hit(o, side, n, a, b, c, r, id, d, e, l); }

/* YSF_0040ce10: GoBase's destructor: its vtable */
gobj *ygobase_dtor(gobj *o) { o->vt = g_fxnew.vt_base; return o; }

/* YSF_0040ce20: GoBase's deleting destructor (flag bit 0: operator delete) */
gobj *ygobase_del(gobj *o, int32_t f)
{
    o->vt = g_fxnew.vt_base;
    if (f & 1) g_yfx_calls.del(o);
    return o;
}

/* YSF_00411760: GoEffect's destructor: its end run (+0x19C), GoBase's vtable */
void yeffect_dtor(void *fx)
{
    ((gobj *)fx)->vt = g_fxnew.vt_effect;
    if (!F(uint8_t, fx, 0x19c)) F(uint8_t, fx, 0x19c) = 1;
    ((gobj *)fx)->vt = g_fxnew.vt_base;
}

/* YSF_00411740: GoEffect's deleting destructor (flag bit 0: back to its pool) */
void *yeffect_del(void *fx, int32_t f)
{
    yeffect_dtor(fx);
    if (f & 1) pool_free(&g_gobj.pool[GP_EFFECT], fx);
    return fx;
}

/* YSF_004115e0: the effect table let go: each record's pairs, templates, definitions, then the table */
void yfx_table_free(void)
{
    if (!*g_dl.eft) return;
    for (uint32_t i = 0; i < DL_EFT_ALL; i++) {
        dl_eft *e = *g_dl.eft + i;
        if (e->pairs) { g_sys.delete_arr(e->pairs); (*g_dl.eft)[i].pairs = 0; }
        if (e->tmpl) { g_sys.delete_arr(e->tmpl); (*g_dl.eft)[i].tmpl = 0; }
        if (e->defs) { g_sys.delete_arr(e->defs); (*g_dl.eft)[i].defs = 0; }
    }
    if (*g_dl.eft) {
        g_sys.delete_arr(*g_dl.eft);
        *g_dl.eft = 0;
    }
}

/* YSF_00411660: the effect moves from ab[0..2] to ab[3..5], rate a second */
void yfx_move(void *fx, const float *ab, float rate)
{
    F(float, fx, 0x1a0) = rate;
    F(float, fx, 0x1a4) = 0.0f;
    memcpy((uint8_t *)fx + 0x1a8, ab, 24);
}

/* YSF_00411970: the transform the identity, scaled when a scale is given */
void yfx_place0(void *fx, const float *scale)
{
    D3DMATRIX *m = &F(D3DMATRIX, fx, 0x20);
    memcpy(m, g_identity, 64);
    if (scale) {
        memcpy((uint8_t *)fx + 0x16c, scale, 12);
        D3DXMatrixScaling((D3DXMATRIX *)m, scale[0], scale[1], scale[2]);
    }
    F(void *, fx, 0x160) = m;
}

/* YSF_004117d0 (Ys VI 0x42a680): the effect from its table record — the stats copied when given, the id, side, mode, scale 1; dir's speed from
 * the first template's definition (+0xC); its (template, delay) pairs through fx_child */
void yfx_setup(void *fx, const void *stats, int32_t id, int32_t side, int32_t mode)
{
    const uint8_t *rec = *g_fxnew.table + (uint32_t)id * 20u;
    const uint8_t *base = *(const uint8_t *const *)(rec + 4);
    const int8_t *pairs = *(const int8_t *const *)(rec + 8);
    if (stats) memcpy((uint8_t *)fx + 0xd4, stats, 0x3c);
    F(int16_t, fx, 0x198) = (int16_t)id;
    F(float, fx, 0x16c) = 1.0f;
    F(float, fx, 0x170) = 1.0f;
    F(uint8_t, fx, 0x197) = (uint8_t)side;
    F(float, fx, 0x174) = 1.0f;
    F(uint8_t, fx, 0x19a) = (uint8_t)mode;
    F(float, fx, 0x1c0) = xf32(*(const float *)(*(const uint8_t *const *)(base + 8) + 0xc));
    for (uint32_t i = 0; i < *(const uint32_t *)(rec + 0x10); i++)
        fx_child(fx, (const gpsys *)(base + 0xf0 * pairs[2 * i]), pairs[2 * i + 1], 0);
}

/* YSF_004119f0 (Ys VI 0x4283c0): the effect hung on a matrix: local = at's translation x (rotation x scale); attach 1 the whole matrix,
 * 2 its translation, 3 the player */
uint8_t yfx_attach(void *fx, const void *parent, const float *at, const float *rot, const float *scale, uint8_t attach)
{
    D3DXMATRIX m __attribute__((aligned(16)));                          /* var_80 */
    D3DXMATRIX s __attribute__((aligned(16)));                          /* var_40 */
    D3DXMATRIX *local = &F(D3DXMATRIX, fx, 0x60);
    memcpy(local, g_identity, 64);
    if (at) memcpy((uint8_t *)fx + 0x90, at, 12);
    if (rot) D3DXMatrixRotationYawPitchRoll(&m, rot[1], rot[0], rot[2]);
    else memcpy(&m, g_identity, 64);
    if (scale) {
        D3DXMatrixScaling(&s, scale[0], scale[1], scale[2]);
        D3DXMatrixMultiply(&m, &m, &s);
    }
    D3DXMatrixMultiply(local, local, &m);
    F(const void *, fx, 0x164) = parent;
    F(void *, fx, 0x160) = (uint8_t *)fx + 0x20;
    F(uint8_t, fx, 0x195) = attach;
    return attach;
}

/* YSF_00411d00 (Ys VI 0x4286d0): every live effect whose matrix is m, or marked +0x1D0, ends */
void yfx_end_owned(const void *m)
{
    void *const *live = (void *const *)g_gobj.pool[GP_EFFECT].live;
    const uint32_t n = g_gobj.pool[GP_EFFECT].n;
    for (uint32_t i = 0; i < n; i++) {
        uint8_t *e = live[i];
        if (e[0x11]) continue;
        if (F(const void *, e, 0x160) == m || e[0x1d0] == 1) e[0x194] = 1;
    }
}

/* YSF_004edf40 (Ys VI 0x4a1ec0): GoXx sub 20 (the light), counted; 0x68 bytes cleared, its keys copied */
void yxx_light_init(void *x, const void *rec)
{
    const uint32_t *r = rec;
    F(uint16_t, x, 0x12) = 0x14;
    ++*g_yfx.lights;
    memset((uint8_t *)x + 0x160, 0, 0x68);
    memcpy((uint8_t *)x + 0x160, rec, 0x4c);
    F(uint32_t, x, 0x1c0) = r[0xf];
    F(uint32_t, x, 0x1b4) = r[0xf];
    F(uint32_t, x, 0x1b8) = r[0x10] + r[0xf];
    F(uint8_t, x, 0x1c4) = 0;
}

/* a light record's keys: +0x24 / +0x30 two triples, +0x3C the two spans, +0x44 / +0x48 zero */
static void light_rec(uint8_t *r, uint32_t bit, float x, float y, float z, uint32_t d0, uint32_t d1)
{
    if (*g_yfx.guard & bit) return;
    *g_yfx.guard |= bit;
    const float v[6] = { x, y, z, x, y, z };
    const uint32_t d[4] = { d0, d1, 0, 0 };
    memcpy(r + 0x24, v, 24);
    memcpy(r + 0x3c, d, 16);
}

static void stat10_less(uint8_t *fx, double v) { F(float, fx, 0xe4) = xf32((long double)F(float, fx, 0xe4) - v); }

static int dir_is(const char *a, const char *b)                          /* _stricmp == 0, ASCII */
{
    for (;; a++, b++) {
        int c = (uint8_t)*a, d = (uint8_t)*b;
        if (c >= 'A' && c <= 'Z') c += 32;
        if (d >= 'A' && d <= 'Z') d += 32;
        if (c != d) return 0;
        if (!c) return 1;
    }
}

/* YSF_004107b0 (Ys VI 0x429a20): an effect; none while the particles' pool is full. Then by id: 0x171 0x11E 0x78 0x7A 0x7B 0x79 0x7D 0x7E
 * take their stats from the record table (8 .. 12), +0x10 lowered by 5 in the time attack's rush (0x7B: by 35 more on map s_4513); 4, 23 and
 * 18 make a light: at pos, or at the player (+0x1C4 1) */
void *fx_spawn(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side, const void *stats,
               float h, float i, int32_t j, int32_t k, int32_t l)
{
    const gpool *pp = &g_gobj.pool[GP_PARTICLE];
    if (pp->cap <= pp->n) return 0;
    void *o = pool_alloc(&g_gobj.pool[GP_EFFECT], 0x1d8);
    uint8_t *fx = o ? (uint8_t *)effect_new(o) : 0;
    if (!fx) return 0;
    F(float, fx, 0x184) = xf32(h);
    F(float, fx, 0x188) = xf32(i);
    F(int32_t, fx, 0x180) = k;
    F(uint8_t, fx, 0x196) = (uint8_t)l;
    F(uint8_t, fx, 0x19b) = (uint8_t)j;
    fx_place((geffect *)fx, pos, rot, scale);
    yfx_setup(fx, stats, id, side, under == 0 ? 11 : 9);
    pstats *st = (pstats *)(fx + 0xd4);
    const int32_t kind = id == 0x171 || id == 0x11e ? 8 : id == 0x78 || id == 0x7a ? 9 : id == 0x7b ? 10 : id == 0x79 ? 11
                         : id == 0x7d || id == 0x7e ? 12 : 0;
    if (kind) {
        ystats_by_kind(kind, st);
        if (id == 0x7b && dir_is((const char *)*g_yfx.maps + 0xe8 * *g_yfx.map + 4, "s_45\\s_4513\\")) stat10_less(fx, 35.0);
        if (*g_yfx.rush) stat10_less(fx, 5.0);
        return fx;
    }
    if (id != 4 && id != 23 && id != 18) return fx;
    o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    if (id == 4) {
        uint8_t *x = o ? g_yfx_calls.xx_a(o) : 0;
        if (!x) return fx;
        light_rec(g_yfx.light_a, 1, 8.0f, 16.0f, 0.0f, 30, 30);
        memcpy(x + 0x50, pos, 12);
        yxx_light_init(x, g_yfx.light_a);
        return fx;
    }
    uint8_t *x = o ? (id == 23 ? g_yfx_calls.xx_b : g_yfx_calls.xx_c)(o) : 0;
    if (!x) return fx;
    if (id == 23) light_rec(g_yfx.light_b, 2, 7.5f, 8.5f, 7.5f, 20, 80);
    else light_rec(g_yfx.light_c, 4, 6.0f, 7.0f, 6.0f, 10, 40);
    memset(x + 0x50, 0, 12);
    const uint8_t *pl = (const uint8_t *)*g_geffect_player;
    if (pl) memcpy(x + 0x50, pl + 0x50, 12);
    yxx_light_init(x, id == 23 ? g_yfx.light_b : g_yfx.light_c);
    x[0x1c4] = 1;
    return fx;
}

/* YSF_00411d50, YSF_00411e50 (gobj.c pool_alloc / pool_free over the effects' pool); YSF_004b5590: pool_alloc over a side's hit records */
void *yfx_alloc(void) { return pool_alloc(&g_gobj.pool[GP_EFFECT], 0x1d8); }
void *yfx_new(void *o) { return effect_new(o); }
void yfx_place(void *fx, const float *pos, const float *rot, const float *scale) { fx_place(fx, pos, rot, scale); }
void yfx_attach_v(void *fx, const void *m, const float *pos, const float *rot, const float *scale, int32_t d)
{ yfx_attach(fx, m, pos, rot, scale, (uint8_t)d); }
uint8_t yfx_attach_m(struct geffect *fx, const void *parent, const float *at, const float *rot, const float *scale, uint8_t attach)
{ return yfx_attach(fx, parent, at, rot, scale, attach); }

/* YSF_0040fab0 (ECX the system, EAX its particle, one argument, retn 4): Ys VI's particle_hit_start (gmisc2.c). With `a`, or the definition's
 * +0x894 2 (0: nothing, 0): the system dying, its effect ending at its fade rate; 1. Then the definition's effect (word +0x16), unless its
 * +0x14 >= 2 and the system is culled: a sound by the owner's id; the effect at the particle, turned as the system (id 0x13B: not turned) */
int32_t yparticle_hit(gpsys *s, void *p, int32_t a)
{
    int32_t started = 0;
    if (!a) {
        const uint8_t m = s->def[0x894];
        if (!m) return 0;
        if (m == 2) a = 1;
    }
    if (a) {
        s->dying = 1;
        F(uint8_t, s->owner, 0x194) = 1;
        F(int32_t, s->owner, 0x190) = s->fade_rate;
        started = 1;
    }
    if (!F(const int16_t, s->def, 0x16)) return started;
    if (s->def[0x14] >= 2 && s->stop) return started;
    const float *at = &F(const float, p, 0x90);
    const uint16_t own = F(uint16_t, F(void *, p, 0x160), 0x198);
    const int32_t se = own == 0x13f ? 0x15d : own == 0xf7 || own == 0x85 ? 0x123 : own == 0x3d || own == 0x3c ? 0x188 : 0;
    if (se) gs_play_at(se, at);
    float rot[3];
    memcpy(rot, s->rot, 12);
    const int16_t id = F(const int16_t, s->def, 0x16);
    if (id == 0x13b) rot[0] = rot[1] = rot[2] = 0.0f;                   /* .rdata 0x5582d4, 0x5582d8 */
    const float one[3] = { 1.0f, 1.0f, 1.0f };
    uint8_t *fx = (uint8_t *)s->owner;
    fx_spawn(id, at, rot, one, fx[0x19a] == 9, fx[0x197], fx + 0xd4, 0.0f, 1.0f, 0, 0, -1);
    return started;
}
