/* ysf/boss.c — see ysf/boss.h: the bosses' shared pieces and GoBoss8, which no scenario reaches so far. */
#include "ysf/boss.h"
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gboss2.h"
#include "gcache.h"
#include "gdamage.h"
#include "geffect.h"
#include "ghit.h"
#include "gmath.h"
#include "gmodel.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gshadow.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rdevice.h"
#include "rflush.h"
#include "rhud.h"
#include "rscene.h"
#include "rstate.h"
#include "rterror.h"
#include "rview.h"
#include "rxform.h"
#include "sysapi.h"
#include "ysf/effect.h"
#include "ysf/gstats.h"

yboss_refs g_yboss;
yboss_calls g_yboss_calls;
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
_Static_assert(__builtin_offsetof(rview, proj_t) == 0xc0, "rview");

float *yboss_pos(yboss *o) { return &o->xform._41; }

/* ---- the set-up's and the end's pieces ---- */
void yboss_models(yboss *o, const char *const *names, uint32_t n, int line, const char *file)
{
    for (uint32_t i = 0; i < n; i++) {
        o->mdl[i] = (rmesh_ctx *)(void *)mdl_get(names[i], 1, 2);
        if (!o->mdl[i]) {
            char msg[300];
            rt_format(msg, 300, *g_rc.hr, names[i], 0);
            rt_throw(line, file, msg);
        }
        if (i == 0) mdl_mats_flag((mdl_ctx *)(void *)o->mdl[0]);
    }
}

/* the first motion started, the script's fields 0, the body's points as volumes, k their radii's factor */
void yboss_volumes(yboss *o, uint32_t *nvol, gcoll **vols, gcontact *contact, int32_t first, float k)
{
    o->state = first;
    anim_ctl_init(&o->ctl, o->mdl[0], 13);
    anim_set(&o->ctl, o->state, 0, 0, 0xffffffffu);
    o->prev = first;
    memset(&o->q, 0, sizeof o->q);
    o->q.act = 0;
    o->ncontact = 10;
    o->contacts = contact;
    o->coll.flags = 0x88;
    o->coll.mask = 3;
    const uint32_t n = o->mdl[0]->npts;
    *nvol = n;
    if (n <= 1) return;
    const uint64_t bytes = (uint64_t)(n - 1) * 44u;
    gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);
    *vols = v;
    memset(v, 0, (*nvol - 1) * 44u);
    o->coll.next = *vols;
    for (uint32_t i = 0; i < *nvol - 2; i++) (*vols)[i].next = &(*vols)[i + 1];
    const ranim_pt *pt = o->mdl[0]->pts;
    for (gcoll *c = &o->coll; c; c = c->next, pt++) {
        c->flags = o->coll.flags;
        c->mask = o->coll.mask;
        c->cyl = 0;
        c->r = xf32((long double)pt->on * k);
    }
}

/* YSF_00480990 (ECX m, EDX to): a mesh sent to a place */
void ymesh_send(uint8_t *m, const float *to, float reach, float speed)
{
    if (speed > reach) reach = speed;
    memcpy(&F(float, m, 0x3f0), to, 12);
    F(float, m, 0x3fc) = reach;
    F(float, m, 0x400) = speed;
}

/* a weak spot / an attack area with the boss's stats, its HP × hp */
gxx *yboss_part(yboss *o, int32_t boss, int32_t one, float r, int32_t quiet, uint32_t nvol, float hp)
{
    const gxx_atk_spec s = { boss, one, r, quiet, nvol };
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = slot ? xx_new(slot) : 0;
    xx_attack_setup(x, &s);
    F(pstats, x, 0xd4) = o->stats;
    F(float, x, 0xd8) = xf32((long double)F(float, x, 0xd8) * hp);
    for (int k = 0; k < 4; k++) F(float, x, 0xf4 + 4 * k) = 1.0f;
    F(float, x, 0x13c) = 1.0f;
    return x;
}

void yboss_mirror(gxx_mirror *m, float r, float g, float b)
{
    if (mirror_target(m, 512, 512, 16.0f, 16.0f, 0.01f, 128.0f) >= 0) *g_yboss.mirror_tex = (uint32_t)(uintptr_t)m->tex;
    if (*g_dp3bump) {
        g_yboss.light[0] = r;
        g_yboss.light[1] = g;
        g_yboss.light[2] = b;
        g_yboss.light[3] = 1.0f;
    }
}

void yboss_free(yboss *o, uint32_t nmdl, gcoll **vols, gxx **parts, uint32_t nparts, gxx_mirror *m)
{
    if (*vols) {
        g_sys.delete_arr(*vols);
        *vols = 0;
    }
    for (uint32_t i = 0; i < nmdl; i++) rc_release(o->mdl[i], 1);
    for (uint32_t i = 0; i < nparts; i++) {
        gobj *x = (gobj *)(void *)parts[i];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    mirror_release(m);
    mirror_release(m);
    anim_ctl_reset(&o->ctl);
    ((gobj *)(void *)o)->vt = g_fxnew.vt_base;
}

/* YSF_004b1470: the members' constructor (o + 0x160): the controller */
void yboss_parts_new(void *m)
{
    anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x10));
}

/* ---- the update's pieces ---- */
/* the script's motion, when it is another one */
void yboss_script(yboss *o)
{
    if (o->state == o->q.act) return;
    anim_set(&o->ctl, o->q.act, o->q.blend, o->q.ofs, o->q.stop);
    o->state = o->q.act;
}

/* toward what the script asked for: the alpha, the place, the yaw */
void yboss_ease_alpha(yboss *o)
{
    const float *dt = g_yboss.step;
    if (!(o->q.alpha == o->alpha)) {
        if (1.0f <= o->q.alpha_rate) o->alpha = o->q.alpha;
        else approach(&o->alpha, o->q.alpha, xf32((long double)*dt * o->q.alpha_rate));
    }
}
void yboss_ease_yaw(yboss *o)
{
    if (o->q.yaw == o->yaw) return;
    o->yaw = ang_turn(xf32((long double)*g_yboss.step * o->q.f_3c), o->yaw, o->q.yaw);
    D3DXMatrixRotationY((D3DXMATRIX *)&o->local, o->yaw);
}
void yboss_ease(yboss *o)
{
    const float *dt = g_yboss.step;
    float *p = yboss_pos(o);
    yboss_ease_alpha(o);
    if (!(0.0f == o->q.r)) {
        for (int k = 0; k < 3; k++) p[k] = xf32((long double)*dt * o->q.vel[k] + p[k]);
        const float dx = xf32((long double)o->q.to[0] - p[0]), dy = xf32((long double)o->q.to[1] - p[1]), dz = xf32((long double)o->q.to[2] - p[2]);
        if ((long double)dy * dy + (long double)dx * dx + (long double)dz * dz <= (long double)o->q.r * o->q.r) o->q.r = 0.0f;
    }
    yboss_ease_yaw(o);
}

void yboss_glow(yboss *o)
{
    if (0.0f == o->glow) return;
    o->glow = xf32((long double)o->glow - xf32((long double)*g_yboss.step * 0.075f));
    if (o->glow < 0.0f) o->glow = 0.0f;
}

void yboss_hud(yboss *o)
{
    if (o->stats.hp == o->hud_hp) return;
    o->hud_hp = o->stats.hp;
    hud_set(g_yboss.bar, o->id, 6, o->stats.hp, o->stats.max_hp);
}

/* its volumes on the points */
void yboss_points(yboss *o)
{
    anim_points(o->mdl[0]);
    const ranim_pt *pt = o->mdl[0]->pts;
    for (gcoll *c = &o->coll; c; c = c->next, pt++) memcpy(c->at, pt, 12);
}

/* YSF_004e2fb0: xx_dust with one image */
void yxx_dust(int32_t n, uint32_t rgba, int32_t add, const float *at, float size, float spread, float speed, float drag, int32_t under)
{
    xx_dust((uint32_t)n, 458, rgba, add, 2, 1, at, size, spread, speed, drag, under);
}

/* dead: by volume (the first n), at most max times, 1 in one_in a call: sweat (1 in 8) or an effect of a drawn size. The draws in retail's order */
void yboss_debris(yboss *o, uint8_t *done, int32_t n, uint8_t max, int32_t one_in, int32_t fx)
{
    int32_t k = 0;
    for (gcoll *c = &o->coll; c; c = c->next, k++) {
        if ((int32_t)random_u15() % one_in) continue;
        if (done[k] >= max || k >= n) continue;
        const uint32_t rz = random_u15(), ry = random_u15(), rx = random_u15();
        if (random_u15() % 8 == 0) {
            const float size = xf32((long double)(int32_t)(random_u15() % 100) * x87_rt(0.005f) + 0.55f);
            yxx_dust(7, 0xc0bda684u, 0, c->at, size, 0.32f, 0.012f, 0.0f, 0);
        } else {
            const float rot[3] = { 0.0f, 0.0f, 0.0f };
            const float scale[3] = { xf32((long double)(int32_t)(rx % 50) * 0.01f + 0.3f), xf32((long double)(int32_t)(ry % 50) * 0.01f + 0.3f),
                                     xf32((long double)(int32_t)(rz % 50) * 0.01f + 0.3f) };
            fx_spawn(fx, c->at, rot, scale, 0, 1, &o->stats, 0.0f, 1.0f, 255, 0, -1);
        }
        done[k]++;
    }
}

/* a light at its place. The record's end is a function static of retail's (its guard's bit 0): two radii, two times */
void yboss_light(yboss *o, uint32_t *set, uint8_t *r, float r1, uint32_t n0, uint32_t n1)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = slot ? xx_new(slot) : 0;
    if (!x) return;
    if (!(*set & 1)) {
        *set |= 1;
        F(float, r, 0x24) = 10.0f;
        F(float, r, 0x28) = r1;
        F(float, r, 0x2c) = 10.0f;
        F(float, r, 0x30) = 10.0f;
        F(float, r, 0x34) = r1;
        F(float, r, 0x38) = 10.0f;
        F(uint32_t, r, 0x3c) = n0;
        F(uint32_t, r, 0x40) = n1;
        F(int32_t, r, 0x44) = 1;
        F(int32_t, r, 0x48) = 0;
    }
    memcpy(x->pos, yboss_pos(o), 12);
    yxx_light_init(x, r);
}

/* turned to the player from (x, z) away: the speed 0.1 or, slow, 0.075 of what is left */
void yboss_face(yboss *o, float dx, float dz, int32_t slow)
{
    const float a = xf32(x87_rt(-0x1.921fb6p+0) - xf32(crt_atan2(dz, dx)));
    o->q.yaw = a;
    if (a == o->yaw) return;
    const float d = xf32(__builtin_fabsl(ang_delta(a, o->yaw)));
    o->q.f_3c = slow ? xf32((long double)d * 0.05f * 1.5f) : xf32((long double)d * 0.05f + (long double)d * 0.05f);
}

uint8_t yboss_seen(const yboss *o)
{
    const uint8_t *m = (const uint8_t *)o->mdl[0];
    const float *p = &o->xform._41;
    const float c[3] = { xf32((long double)F(const float, m, 0x94) + p[0]), xf32((long double)F(const float, m, 0x98) + p[1]),
                         xf32((long double)F(const float, m, 0x9c) + p[2]) };
    return rs_frustum_sphere(c, F(const float, m, 0xa0));
}

void yboss_queue(yboss *o, void (*fn)(drawrec *, uint32_t)) { yboss_queue_at(o, o->alpha, yboss_pos(o), fn); }
void yboss_queue_at(void *o, float alpha, const float *p, void (*fn)(drawrec *, uint32_t))
{
    if (!(0.0f < alpha)) return;
    const float *e = g_view->eye;
    const uint32_t layer = 1.0f == alpha && !*g_yboss.faded ? 6 : 11;
    const float dx = xf32((long double)e[0] - p[0]), dy = xf32((long double)e[1] - p[1]), dz = xf32((long double)e[2] - p[2]);
    drawrec_cb *r = draw_alloc(layer, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
    r->h.key1 = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * x87_rt(10000.0L));
    r->fn = fn;
    r->arg = (uint32_t)(uintptr_t)o;
}

/* the mirror's target drawn from below; 0: it has none */
int32_t yboss_reflect(yboss *o, gxx_mirror *m, rmesh_ctx *x, float h)
{
    if (mirror_rt_begin(m) < 0) return 0;
    anim_pose(x, &o->xform, &o->local, o->ctl.t, 0, 0x7fffffff, 0.0f);
    mirror_pass((const D3DMATRIX *)(const void *)m, x, yboss_pos(o), h, 0, NULL);
    IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 4, (const float *)&g_view->proj_t, 4);
    rs_rt_restore();
    return 1;
}

/* alpha × by, its integer's low byte as an alpha */
uint32_t yboss_rgba(float alpha, float by) { return (uint32_t)(uint8_t)(int32_t)((long double)alpha * by) << 24; }

static void vs23(float v)
{
    for (int k = 0; k < 4; k++) g_glow[k] = v;
    IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 23, g_glow, 1);
}
uint8_t yboss_flash_on(const yboss *o, float flash)
{
    const uint8_t on = !(0.0f == o->glow);
    if (on) rs_upload_glow(o->glow);
    if (!(0.0f == flash)) vs23(flash);
    return on;
}
void yboss_flash_off(uint8_t on, float flash)
{
    if (!(0.0f == flash)) rs_upload_glow(0.0f);
    if (on) rs_upload_glow(0.0f);
}
void yboss_body(rmesh_ctx *x, float alpha, uint32_t flags)
{
    x->alpha = alpha;
    rs_draw_tree_morphed(x, flags, 0);
}

/* ---- GoBoss8 (the last form, s_62\s_6298): it only lies there; what fights are its parts, made elsewhere ---- */
static const char *const s_mdl8[2] = { "data\\enemy\\boss8\\boss8.ymo", "data\\enemy\\boss8\\l\\boss8_l.ymo" };

/* YSF_004b1670 (EDI o, handed back; the stack argument the same) */
yboss8 *yboss8_setup(yboss8 *o)
{
    yboss *b = &o->b;
    yboss_models(b, s_mdl8, 2, 80, ".\\object\\go_boss8.cpp");
    b->alpha = 1.0f;
    o->face = -0x1.921fb6p+0f;
    o->face_to = -0x1.921fb6p+0f;
    ystats_by_kind(7, &b->stats);
    if (g_ps->rush && !g_ps->ta_on && g_ps->tries >= 20) {
        const float k = g_ps->tries >= 50 ? 10.0f : 5.0f;
        b->stats.str = xf32((long double)b->stats.str - k);
        b->stats.def = xf32((long double)b->stats.def - k);
        b->stats.hp = b->stats.max_hp;
    }
    yboss_volumes(b, &o->nvol, &o->vols, o->contact, 0, 1.0f);
    yboss_mirror(&o->mirror, 1.0f, 0x1.919192p-1f, 0x1.818182p-1f);
    o->flash = 0.0f;
    return o;
}

/* YSF_004b13a0 */
void *yboss8_new(void *p)
{
    const uint32_t id = ++*g_yboss.seq8;
    gobase_init(p, 8, (id & 0xffffffu) | 0x8000000u);
    *(const void **)p = g_yboss.vt8;
    yboss_parts_new((uint8_t *)p + 0x160);
    memset((uint8_t *)p + 0x3a0, 0, 16);
    memset((uint8_t *)p + 0x160, 0, 0x200);
    return p;
}

/* YSF_004b14e0 */
void yboss8_dtor(yboss8 *o)
{
    ((gobj *)(void *)o)->vt = g_yboss.vt8;
    yboss_free(&o->b, 2, &o->vols, &o->held, 1, &o->mirror);
}

/* YSF_004b1450 (YSF_004b2520 is pool_free) */
gobj *yboss8_delete(gobj *o, int32_t f)
{
    yboss8_dtor((yboss8 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS8], o);
    return o;
}

/* YSF_004b1360 (ESI): the device lost: its mirror goes */
void yboss8_lost(yboss8 *o) { mirror_release(&o->mirror); }

/* YSF_004b1bc0 (ESI): its motion again and again, the HUD */
void yboss8_idle(yboss8 *o)
{
    yboss *b = &o->b;
    if (!*g_yboss.whole) return;
    if (1.0f <= b->stats.hp && (b->ctl.flags & 1)) {
        anim_set(&b->ctl, b->state, 0, 0, 0xffffffffu);
        b->atk_id = (++*g_yboss.seq8 & 0xffffffu) | 0x8000000u;
        b->prev = b->state;
    }
    yboss_hud(b);
}

/* YSF_004b1c70 (ECX): GoBoss8's update */
void yboss8_update(yboss8 *o)
{
    yboss *b = &o->b;
    if (!*g_yboss.paused) {
        if (b->alpha > 0.8f) anim_step(&b->ctl, *g_yboss.step);
        if (!b->q.on) yboss8_idle(o);
        else yboss_script(b);
        yboss_ease(b);
        yboss_glow(b);
        anim_ctl_pose(&b->ctl, &b->xform, &b->local);
        *g_yboss.faded = 1;
        if (1.0f > b->stats.hp) yboss_debris(b, o->debris, 36, 1, 32, 64);
    }
    if (!*g_yboss.drawn || !yboss_seen(b)) return;
    yboss_queue(b, g_yboss.cb_draw8);
    float at[3];
    memcpy(at, yboss_pos(b), 12);
    int32_t list = 3;
    float size = 2.1f, k = 192.0f;
    if (yboss_reflect(b, &o->mirror, b->mdl[1], 18.0f)) {
        list = 4;
        size = 8.0f;
        k = b->q.on ? 160.0f : 144.0f;
    }
    at[1] = 0.0f;
    const uint32_t c = yboss_rgba(b->alpha, k);
    if (shadow_decal(list, c, at, size, 0.0f, 2)) shadow_blob(list, c, at, size, 0.0f, 2, g_yboss.up);
}

/* YSF_004b2410 (cdecl: the draw record's) */
void yboss8_draw(drawrec *r, yboss8 *o)
{
    (void)r;
    const uint8_t on = yboss_flash_on(&o->b, o->flash);
    yboss_body(o->b.mdl[0], o->b.alpha, *g_dp3bump ? 0x300u : 0x100u);
    yboss_flash_off(on, o->flash);
}
