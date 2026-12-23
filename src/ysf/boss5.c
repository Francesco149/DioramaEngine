/* ysf/boss5.c — GoBoss5 (s_55\s_5699 and the story's): its set-up and end, what follows each motion, the draw; see ysf/boss.h. Its update: boss5u.c. */
#include "ysf/boss.h"
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gmodel.h"
#include "gscr_obj.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rscene.h"
#include "rstate.h"
#include "rxform.h"
#include "sysapi.h"
#include "ysf/audio.h"
#include "ysf/effect.h"
#include "ysf/gplayer.h"
#include "ysf/gstats.h"
#include "ysf/mesh.h"
#include "ysf/plstate.h"
#include "ysf/scene.h"
#include "ysf/sound.h"
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F(T, p, off) (*(T *)(void *)((uint8_t *)(p) + (off)))
#define G g_yboss
#define PL (*G.player)
#define HEAD(o) ((yboss *)(void *)(o))
static const float s_o[3] = { 0.0f, 0.0f, 0.0f }, s_i[3] = { 1.0f, 1.0f, 1.0f };

static const char *const s_mdl[2] = { "data\\enemy\\boss5\\boss5.ymo", "data\\enemy\\boss5\\l\\boss5_l.ymo" };     /* .rdata 0x55c9bc */
YSF_TABLE(0x559e7c, const uint16_t, s_se, [22]) = { 170, 171, 172, 173, 174, 176, 177, 178, 194, 180, 185, 186, 187, 188, 189, 177, 191, 192, 193, 194, 195, 196 };   /* 0x559e7c */

/* YSF_0049eaf0 */
void *yboss5_new(void *p)
{
    yboss5 *o = p;
    const uint32_t id = ++*G.seq6;
    gobase_init(p, 6, (id & 0xffffffu) | 0x6000000u);
    *(const void **)p = G.vt5;
    yboss_parts_new((uint8_t *)p + 0x160);
    memset(&o->mirror.tex, 0, 16);
    memset((uint8_t *)p + 0x160, 0, 0x290);
    memset(o->mesh, 0, sizeof o->mesh);
    memset(o->unk_3f0, 0, 0x20);
    return p;
}

/* YSF_004a7070 (EDI i, the rest on the stack): the mesh i made new. Retail writes 0 over its own y */
void yboss5_mesh(yboss5 *o, int32_t i, const char *model, float x, float y, float z, float size)
{
    (void)y;
    if (o->mesh[i]) {
        gobj *old = (gobj *)(void *)o->mesh[i];
        old->state |= 2;
        old->flags &= ~0x80u;
        o->mesh[i] = 0;
    }
    void *slot = pool_alloc(&g_gobj.pool[GP_MESH], 0);
    uint8_t *m = slot ? mesh_new(slot) : 0;
    const float at[3] = { x, 0.0f, z };
    ymesh_setup(m, s_o, model, at, s_i, 0, 1, 0, "LABEL", 0, 0);
    uint8_t *c = F(uint8_t *, m, 0x338);
    F(float, c, 0x28) = 0.0f;
    F(uint32_t, c, 0) |= 2;
    F(float, c, 0x18) = 0.0f;
    F(float, m, 0x20) = size;
    F(float, m, 0x34) = size;
    F(float, m, 0x48) = size;
    F(float, m, 0xe4) = 1.0f;
    F(float, m, 0xe8) = 0.0f;
    F(float, m, 0x384) = 0.01f;
    F(float, m, 0x388) = 1.0f;
    F(float, m, 0x38c) = 0.033333335f;
    memset(m + 0x394, 0, 12);
    F(float, m, 0xa8) = 1.0f;
    F(float, m, 0xb8) = 4.0f;
    F(uint32_t, m, 0xa0) = 160;
    F(uint32_t, m, 0xa4) = 41;
    F(uint32_t, m, 0xbc) = 1;
    F(float, m, 0xf4) = 1.0f;
    F(float, m, 0xf8) = 0.0f;
    F(float, m, 0xfc) = 1.0f;
    F(float, m, 0x100) = 1.0f;
    F(uint8_t, m, 0x10e) = 0;
    F(float, m, 0xd8) = 0.0f;
    F(float, m, 0xd4) = 1.0f;
    o->mesh[i] = m;
}

/* YSF_0049eab0 (ESI) */
void yboss5_mirror_free(yboss5 *o) { mirror_release(&o->mirror); }

/* YSF_004a7250 (EAX) */
void yboss5_meshes_free(yboss5 *o)
{
    for (int i = 0; i < 8; i++) {
        gobj *m = (gobj *)(void *)o->mesh[i];
        if (!m) continue;
        m->state |= 2;
        m->flags &= ~0x80u;
        o->mesh[i] = 0;
    }
}

/* YSF_0049ec30 */
void yboss5_dtor(yboss5 *o)
{
    ((gobj *)(void *)o)->vt = G.vt5;
    yboss5_meshes_free(o);
    yse_fade(196, 0);
    yse_fade(195, 0);
    yse_fade(187, 0);
    yboss_free(HEAD(o), 2, &o->vols, o->parts, 4, &o->mirror);
}

/* YSF_0049ec10 (YSF_004a7330 is pool_free) */
gobj *yboss5_delete(gobj *o, int32_t f)
{
    yboss5_dtor((yboss5 *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_BOSS5], o);
    return o;
}

static void volumes(yboss5 *o)
{
    ranim_ctl *c = &o->h.ctl;
    o->state = 0;
    anim_ctl_init(c, o->h.mdl[0], 13);
    anim_set(c, o->state, 0, 0, 0xffffffffu);
    o->prev = 0;
    memset(&o->q, 0, sizeof o->q);
    o->h.ncontact = 10;
    o->h.contacts = o->contact;
    o->h.coll.flags = 0x88;
    o->h.coll.mask = 3;
    const uint32_t n = o->h.mdl[0]->npts;
    o->nvol = n;
    if (n <= 1) return;
    const uint64_t bytes = (uint64_t)(n - 1) * 44u;
    gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);
    o->vols = v;
    memset(v, 0, (o->nvol - 1) * 44u);
    o->h.coll.next = o->vols;
    for (uint32_t i = 0; i < o->nvol - 2; i++) o->vols[i].next = &o->vols[i + 1];
    const ranim_pt *pt = o->h.mdl[0]->pts;
    int32_t k = 0;
    for (gcoll *p = &o->h.coll; p; p = p->next, k++) {
        p->flags = o->h.coll.flags;
        p->mask = o->h.coll.mask;
        p->cyl = 0;
        p->r = k == 70 ? 2.1f : pt[k].on;
    }
}

/* a mesh's fields after yboss5_mesh */
static void shield(uint8_t *m, float r, float b)
{
    if (!m) return;
    memset(m + 0x394, 0, 12);
    F(float, m, 0xa8) = 6.0f;
    F(uint32_t, m, 0xa0) = 160;
    F(uint32_t, m, 0xa4) = 41;
    F(float, m, 0xb8) = 7.0f;
    F(uint32_t, m, 0xbc) = 1;
    F(float, m, 0xf4) = r;
    F(float, m, 0xf8) = b;
    F(float, m, 0xfc) = b;
    F(float, m, 0x100) = r;
    F(uint8_t, m, 0x10e) = 0;
    F(float, m, 0xd8) = 1.0f;
}
static void broken(uint8_t *m)
{
    if (!m) return;
    memset(m + 0x394, 0, 12);
    F(float, m, 0xa8) = 0.0f;
    F(uint32_t, m, 0xa0) = 160;
    F(uint32_t, m, 0xa4) = 41;
    F(float, m, 0xb8) = 0.0f;
    F(uint32_t, m, 0xbc) = 1;
    for (int k = 0; k < 4; k++) F(float, m, 0xf4 + 4 * k) = 1.0f;
    F(uint8_t, m, 0x10e) = 0;
    F(float, m, 0x384) = 0.0f;
    F(float, m, 0x388) = 0.0f;
    F(float, m, 0x38c) = 0.011111111f;
}

/* YSF_0049ef30 */
void yboss5_setup(yboss5 *o)
{
    static const char k_leg[] = "data\\map\\mapobj\\gil_ashi\\gil_ashi.ymo";
    pstats *s = &o->h.stats;
    yboss_models(HEAD(o), s_mdl, 2, 295, ".\\object\\go_boss5.cpp");
    o->arena = crt_stricmp((const char *)*G.maps + *G.map * 0xe8 + 4, "s_55\\s_5699\\") == 0;
    o->h.alpha = 1.0f;
    o->face = o->face_to = -0x1.921fb6p+0f;
    ystats_by_kind(4, s);
    if (o->arena) s->str = xf32((long double)s->str + 30.0f);
    if (!g_ps->difficulty && g_ps->rush == 1) {
        if (!g_ps->ta_on && g_ps->tries > 10) {
            int32_t n = g_ps->tries - 10;
            if (n > 50) n = 50;
            s->str = xf32((long double)s->str - (float)n);
            s->def = xf32((long double)s->def - (float)n);
        }
        s->str = xf32((long double)s->str + 7.0f);
        s->def = xf32((long double)s->def + 4.0f);
    } else {
        s->str = xf32((long double)s->str + 9.0f);
        s->def = xf32((long double)s->def + 8.0f);
    }
    volumes(o);
    {
        static const float k_res[4] = { 0.2f, 0.3f, 0.3f, 0.0f };        /* .rdata 0x559ea8: with the last sword; 1 without (0x559ee8), its DEF 999 */
        gxx *x = o->parts[0] = yboss_part(HEAD(o), 4, 0, 0.5f, 1, 11, 10.0f);
        if (g_ps->sword == 5) memcpy(&F(float, x, 0xf4), k_res, 16);
        else {
            F(float, x, 0x13c) = 0.0f;
            F(float, x, 0xe8) = 999.0f;
        }
    }
    yboss_mirror(&o->mirror, 1.0f, 0x1.919192p-1f, 0x1.818182p-1f);
    o->flash = 0.0f;
    o->hold = 0;
    o->rage = 0;
    o->t = 0;
    o->next_act = o->next_state = 255;
    o->half = 0;
    o->shield = 1;
    o->ring = 1.0f;
    memset(o->kick, 0, 12);
    o->unk_28c = 0;
    o->cam_n = 0;
    yboss5_mesh(o, 0, k_leg, 0.0f, 0.0f, 0.0f, 0.0f);
    shield(o->mesh[0], 0.0f, 1.0f);
    yboss5_mesh(o, 3, k_leg, 0.0f, 0.0f, 0.0f, 0.0f);
    shield(o->mesh[3], 1.0f, 0.0f);
    yboss5_mesh(o, 1, "data\\map\\mapobj\\g_brek01_end\\g_brek01_end.ymo", 1000.0f, -1000.0f, 1000.0f, 1.0f);
    broken(o->mesh[1]);
    yboss5_mesh(o, 2, "data\\map\\mapobj\\g_brek02_end\\g_brek02_end.ymo", 1000.0f, -1000.0f, 1000.0f, 1.0f);
    broken(o->mesh[2]);
    for (int k = 0; k < 22; k++) yfx_preload(s_se[k]);
    yvoice_say(o->arena ? "vo_06102" : "vo_06103", 1024);
}

/* YSF_004a6fd0 (ESI o): to the player: k hundredths of what is left a call */
void yboss5_face(yboss5 *o, float k)
{
    const float *p = &o->h.xform._41, *to = PL->pos;
    const float dz = xf32((long double)to[2] - p[2]), dx = xf32((long double)to[0] - p[0]);
    const float a = xf32(x87_rt(-0x1.921fb6p+0) - xf32(crt_atan2(dz, dx)));
    o->q.yaw = a;
    if (a == o->h.yaw) return;
    const float d = xf32(__builtin_fabsl(ang_delta(a, o->h.yaw)));
    o->q.f_3c = xf32((long double)d * 0.01f * k);
}

static void next(yboss5 *o, uint32_t act, int32_t state)
{
    o->act = act;
    o->state = state;
}

/* what follows a motion that is over */
static void pick(yboss5 *o)
{
    const float *p = &o->h.xform._41, *to = PL->pos;
    const float v[3] = { xf32((long double)to[0] - p[0]), xf32((long double)to[1] - p[1]), xf32((long double)to[2] - p[2]) };
    const float dist = vec3_length(v);
    const int32_t r = (int32_t)random_u15();
    const uint32_t was = o->act;
    if (o->next_state != 255) {
        if (o->next_act != 255) {
            o->act = (uint32_t)o->next_act;
            o->cue = 0;
            o->t = 0;
        }
        o->state = o->next_state;
        o->next_state = 255;
        o->next_act = 255;
        return;
    }
    if (o->again) {
        o->again--;
        return;
    }
    o->cue = 0;
    o->t = 0;
    if (o->unk_298 == 1) {
        next(o, r % 2 ? 8 : 7, 8);
        o->again = r % 2 ? 3 : 1;
        return;
    }
    if (o->half == 2) {
        if (20.0f < dist) {
            int32_t k = was == 13 ? r % 2 : r % 3;
            if (k == 0 && was == 0) k = 2;
            if (k == 0) {
                next(o, 0, 11);
                o->next_state = 0;
                o->again = 2;
            } else if (k == 1) next(o, 11, 12);
            else {
                next(o, 14, 0);
                o->next_act = 12;
                o->next_state = 13;
            }
            return;
        }
        if (vec3_length(p) > 25.0f) {
            if (was == 13) next(o, 11, 12);
            else next(o, 13, 0);
            return;
        }
        const int32_t k = was == 14 ? r % 2 : r % 3;
        if (was != 5 && o->rage && (int32_t)random_u15() % 3 == 0) {
            next(o, 5, 0);
            o->again = 1;
        } else if (k == 0) next(o, 12, 13);
        else if (k == 1) {
            next(o, 16, 10);
            o->next_act = 6;
            o->next_state = 0;
        } else next(o, 13, 0);
        return;
    }
    if (dist > 13.0f) {
        const int32_t k = r % 3;
        if (k == 0) {
            next(o, 0, 11);
            o->next_state = 0;
            o->again = 1;
        } else if (k == 1) next(o, 1, 0);
        else next(o, 2, 10);
        return;
    }
    if (r % 2 == 0 && o->rage && was != 5) {
        next(o, 5, 0);
        o->again = 1;
        return;
    }
    next(o, 3, 10);
    if (!o->arena) return;
    if (o->clock < 400) next(o, 6, 0);
    else if (o->clock <= 1400) {
        if ((int32_t)random_u15() % 2 == 0) {
            next(o, 5, 0);
            o->again = 1;
        } else next(o, 1, 0);
    }
}

/* YSF_0049fc20 */
void yboss5_think(yboss5 *o)
{
    if (!*G.whole) return;
    if (!(1.0f <= o->h.stats.hp)) {                                     /* beaten: motion 14, then 21 */
        yse_fade(196, 1000);
        yse_fade(195, 1000);
        yse_fade(187, 1000);
        anim_snap_blend(o->h.mdl[0]);
        o->act = 6;
        o->next_act = 6;
        o->state = 14;
        o->next_state = 21;
        if (o->fx_ring2) F(uint8_t, o->fx_ring2, 0x194) = 1;
        if (o->fx_hand && F(int16_t, o->fx_hand, 0x198) == 231) F(uint8_t, o->fx_hand, 0x194) = 1;
        anim_set(&o->h.ctl, o->state, 1, 0, 0xffffffffu);
        o->q.alpha_rate = 0.05f;
        o->q.alpha = 1.0f;
        o->h.stats.hp = 1.0f;
        const uint32_t id = ++*G.seq6;
        o->prev = o->state;
        o->hold = 0;
        o->cue = 0;
        o->t = 0;
        o->rage = 0;
        o->atk_id = (id & 0xffffffu) | 0x6000000u;
        G.fade->target = 0.0f;
        G.fade->rgb = 0xffffffu;
        G.fade->speed = 0.01f;
        G.fade->rgb2 = 0;
    } else if (o->h.ctl.flags & 1) {
        pick(o);
        anim_set(&o->h.ctl, o->state, 0, 0, 0xffffffffu);
        o->atk_id = (++*G.seq6 & 0xffffffu) | 0x6000000u;
        o->prev = o->state;
    }
    yboss_hud(HEAD(o));
}

/* YSF_004a6ec0 (cdecl: the draw record's) */
void yboss5_draw(drawrec *r, yboss5 *o)
{
    (void)r;
    const uint8_t on = yboss_flash_on(HEAD(o), o->flash);
    yboss_body(o->h.mdl[0], o->h.alpha, *g_dp3bump ? 0x300u : 0x100u);
    yboss_flash_off(on, o->flash);
}

/* YSF_004a73d0 (EAX n) */
void yboss_shake(int32_t n, float x, float y, float z)
{
    *G.shake_t = n;
    G.shake[0] = x;
    G.shake[1] = y;
    G.shake[2] = z;
}

/* ---- GoBoss7's that lie here ---- */
/* YSF_004a7510 */
void *yboss7_new(void *p)
{
    const uint32_t id = ++*G.seq7;
    gobase_init(p, 7, (id & 0xffffffu) | 0x7000000u);
    *(const void **)p = G.vt7;
    g_yboss_calls.parts7((uint8_t *)p + 0x160);
    memset((uint8_t *)p + 0x160, 0, 0x8a0);
    memset((uint8_t *)p + 0xa40, 0, 16);
    memset((uint8_t *)p + 0xa90, 0, 16);
    return p;
}

/* YSF_004a7400 (EDI) */
void yboss7_mirrors(void *o)
{
    gxx_mirror *a = (gxx_mirror *)(void *)((uint8_t *)o + 0xa00), *b = (gxx_mirror *)(void *)((uint8_t *)o + 0xa50);
    if (mirror_target(a, 512, 512, 16.0f, 16.0f, 0.01f, 128.0f) >= 0) *G.mirror_tex = (uint32_t)(uintptr_t)a->tex;
    if (mirror_target(b, 512, 512, 16.0f, 16.0f, 0.01f, 128.0f) >= 0) *G.mirror_tex2 = (uint32_t)(uintptr_t)b->tex;
}

/* YSF_004a74a0 (ESI) */
void yboss7_mirrors_free(void *o)
{
    mirror_release((gxx_mirror *)(void *)((uint8_t *)o + 0xa00));
    mirror_release((gxx_mirror *)(void *)((uint8_t *)o + 0xa50));
}
