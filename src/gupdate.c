/* gupdate.c — the game's update. See gupdate.h. x87: retail's float stores forced (f32), its constants are the doubles
 * of float values (hex literals). */
#include "gupdate.h"
#include "ghit.h"
#include "rview.h"
#include "rcursor.h"
#include "rdialog.h"
#include "pstats.h"
#include <string.h>
#include <d3d9.h>
#include <d3dx9math.h>
#include "crandom.h"
#include "crt.h"
#include "gframe.h"
#include "gload.h"
#include "gmath.h"
#include "gregion.h"
#include "pacer.h"
#include "rdevice.h"
#include "rflush.h"
#include "rhud.h"
#include "rmesh.h"
#include "rscene.h"
#include "rtext.h"
#include "rparticles.h"
#include "ranimstep.h"
#include "gparticle.h"

static uint8_t s_paused, s_paused2, s_follow, s_active, s_b5799b8, s_fade_bgm, s_lantern_on, s_scroll_on, s_hud_extra;
static int32_t s_frames, s_ta_on, s_ta_run, s_hud_on;
static uint32_t s_ta_now, s_ta_split, s_hud_color, s_equip, s_zero3[3];
static float s_hp, s_blur, s_blur_rate, s_fade, s_fade_rate, s_hud_alpha, s_hud_dim;
/* PORT-DEBT(update-draws, stub, 0x437f50): the lantern's draw and the second HUD record's 0x437440 are not ported — the
 * port's own build queues no record for them */
static void cb_hud(drawrec *r, uint32_t arg) { hud_task(r, arg); }
gupdate_refs g_gupdate = { &s_paused, &s_paused2, &s_follow, &s_active, &s_b5799b8, &s_frames, &s_ta_on, &s_ta_run, &s_hp,
                           &s_ta_now, &s_ta_split, &s_blur, &s_blur_rate, &s_fade, &s_fade_rate, &s_hud_alpha, &s_hud_color,
                           &s_hud_dim, &s_hud_on, &s_fade_bgm, &s_lantern_on, &s_scroll_on, &s_equip, s_zero3, &s_hud_extra, &rcursor_obj,
                           0, cb_hud, 0 };
/* PORT-DEBT(update-calls, stub, 0x4a0a20): the time attack's start (0x4a0a20) is not ported — the port's own build calls
 * nothing there */
static void no_call(void) {}
static void call_vupdate(gobj *o, uint32_t site) { o->vt->update(o); }   /* the port's own vtables (gobj.h slot 2) */
gupdate_calls g_gupdate_calls = { no_call, call_vupdate };
static const float s_identity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
const float *g_identity = s_identity;

const uint32_t gupdate_sites[GU_SITES] = {
    0x43833bu, 0x438672u, 0x43872cu, 0x438766u, 0x438788u, 0x4387aau, 0x4387c3u, 0x43891eu, 0x438d39u, 0x438d68u, 0x438d95u,
    0x438dc4u, 0x438df4u, 0x438e24u, 0x438e54u, 0x438e84u, 0x438eb4u, 0x438ee6u, 0x438f14u, 0x438f56u, 0x438f86u, 0x438fb4u,
    0x438fe4u, 0x439014u };

static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }

/* the pools whose live objects update alike: bit 0 of the state cleared, the virtual update while the state is 0 (the
 * count and list read once) */
static void update_pool(int pool, int site)
{
    const gpool *p = &g_gobj.pool[pool];
    const uint32_t n = p->n;
    void **live = p->live;
    for (uint32_t i = 0; i < n; i++) {
        ((gobj *)live[i])->state &= ~1;
        gobj *o = (gobj *)live[i];
        if (!o->state) g_gupdate_calls.vupdate(o, gupdate_sites[site]);
    }
}

/* a one-slot pool's object alike */
static void update_one(int pool, int site)
{
    gobj *o = (gobj *)g_gobj.pool[pool].live[0];
    if (!o) return;
    o->state &= ~1;
    if (!o->state) g_gupdate_calls.vupdate(o, gupdate_sites[site]);
}

static void queue(uint32_t key, void (*cb)(drawrec *, uint32_t))
{
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = (int32_t)key;
    r->h.key1 = 0;
    r->fn = cb;
    r->arg = 0;
}

/* the screen effects of a running frame (not frozen) */
static void effects(gvisit *v)
{
    gupdate_refs *g = &g_gupdate;
    float step = g_pacer_cfg->step;
    const float a = *g->blur;
    if (a != 0.0f) {
        const float t = f32((long double)*g->blur_rate * step);
        *g->blur = f32((long double)a + t);
        const float a2 = *g->blur;
        if (a2 > 0.0f) {
            float o = a2;
            if (a2 > 1.0f) {
                *g->blur = 1.0f;
                o = *g->blur;
            }
            g_scene->blur = o;
            g_scene->overlay = 1;
            g_scene->blur_n = 4;
            g_scene->blur_step = 0x1.47ae14p-6f;                 /* .rdata 0x52fec8 (0.02f) */
        } else {
            *g->blur = 0.0f;
            g_scene->blur = 0.0f;
            g_scene->blur_step = 0.0f;
            g_scene->blur_n = 0;
            g_scene->blur_cx = (float)(int32_t)(g_rd->pp.BackBufferWidth >> 1);
            g_scene->blur_cy = (float)(int32_t)(g_rd->pp.BackBufferHeight >> 1);
        }
    }
    const float b = *g->fade;
    if (b != 0.0f) {
        const float t = f32((long double)*g->fade_rate * step);
        *g->fade = f32((long double)b + t);
        const float b2 = *g->fade;
        float o;
        if (b2 > 0.0f) {
            if (b2 > 1.0f) {
                *g->fade = 1.0f;
                o = *g->fade;
            } else o = b2;
        } else {
            *g->fade = 0.0f;
            o = 0.0f;
        }
        g_scene->fade = o;
    }
    if (*g_genv.on) {
        if (v->unk_978) {
            for (int k = 0; k < 3; k++) {
                const float r = random_f();                     /* 0x4290a0 */
                const float r2 = f32((long double)r + r);
                const float r3 = f32((long double)r2 - 1.0);
                v->unk_96c[k] = f32((long double)r3 * v->shake_amp[k]);
            }
            v->unk_978--;
            step = g_pacer_cfg->step;
        }
        if (v->unk_984) v->unk_984--;
    }
    v->unk_980 = v->unk_981;
    if (v->unk_980) g_scene->overlay = 1;
    v->unk_98c = f32((long double)v->unk_98c + step);
    g_rmatfx->water_t = v->unk_98c;
}

/* the lantern of a catastrophe run (following the camera): its flicker, the alt-light shaders, the point light at the
 * player (R / H its range terms); the brighter one (equipment bit 8) queues no draw */
static void lantern(gvisit *v)
{
    gupdate_refs *g = &g_gupdate;
    int draw = 1;
    const float t = f32((long double)g_pacer_cfg->step * 0x1.c28f5cp-5);   /* .rdata 0x52fea8 (double)0.055f */
    v->lantern_t = f32((long double)t + v->lantern_t);
    if (!*g->lantern_on) {
        g_scene->alt_lights = 0;
        v->lantern = 0.0f;
    } else {
        g_scene->alt_lights = 1;
        const gplayer *pl = *g_gcams.player;
        if (pl) {
            const float s = f32(x87_fsin(v->lantern_t));         /* 0x435920 */
            float L[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, R, H, I;
            const long double K05 = 0x1.99999ap-5;               /* 0x52fea0 (double)0.05f */
            if (*g->equip_flags & 0x100) {
                draw = 0;
                L[0] = f32((long double)s * 0x1.99999ap-4 + 0.25);   /* 0x52fde0, 0x52ec78 */
                L[1] = f32((long double)s * K05 + 0x1.333334p-3);     /* 0x52fe98 */
                R = f32(((long double)s + s) + 18.0);                /* 0x52dd78 */
                H = f32((long double)s * 0.5 + 1.5);                 /* 0x52dab8, 0x52fde8 */
                I = 0x1.ccccccp-1f;                                  /* 0x52fe90 (0.9f) */
            } else {
                R = f32((long double)s * 0.25 + 5.5);                /* 0x52fe88 */
                H = 0.0f;
                I = 0x1.666666p-2f;                                  /* 0x52c658 (0.35f) */
            }
            if (!(1.0f == v->lantern)) {
                approach(&v->lantern, 1.0f, f32(K05 * g_pacer_cfg->step));
                const float lv = v->lantern;
                L[0] = f32((long double)lv * L[0]);
                L[1] = f32((long double)lv * L[1]);
                const float m = f32((long double)lv * 0.0);          /* 0x52d028 */
                L[2] = L[3] = m;
            }
            const float Y = f32(((long double)pl->unk_380 + pl->pos[1]) * 0.5);
            const int32_t i = crt_ftol((long double)pl->yaw * 0x1.45f306p+5);   /* 0x52f8c0 */
            const float c = g_cos256[(uint32_t)i & 0xff], sn = g_cos256[(uint32_t)(i - 64) & 0xff];
            rplight *lp = &g_rplights[3];
            lp->pos[1] = Y;
            lp->pos[0] = f32((long double)c * I + pl->pos[0]);
            lp->pos[2] = f32((long double)I * sn + pl->pos[2]);
            memcpy(lp->color, L, sizeof L);
            g_rquads->unk_61f8[0][3] = fbits(R);
            g_rquads->unk_61f8[1][3] = fbits(H);
        }
    }
    if (draw) queue(0x0e000000u, g->cb_lantern);
}

/* FUN_0048efd0: world = pre × xform (D3DX), whether it is the identity (dword equality), its inverse */
void mesh_xform(gmeshobj *m)
{
    D3DXMATRIX t;
    D3DXMatrixMultiply(&t, (const D3DXMATRIX *)&m->pre, (const D3DXMATRIX *)&m->xform);
    memcpy(&m->world, &t, sizeof t);
    m->identity = !memcmp(&m->world, g_identity, 64);
    D3DXMatrixInverse((D3DXMATRIX *)&m->world_inv, NULL, (const D3DXMATRIX *)&m->world);
}

/* FUN_004362f0: unless paused — not homing: no velocity; homing: within reach of the target (squared): stops (reach 0),
 * else a velocity of speed toward it (0x4e2e10) moving the position by it × step; then (both but the first) 0x48efd0 */
void mesh_home(gmeshobj *m)
{
    if (*g_gupdate.paused) return;
    if (0.0f == m->reach) {
        m->vel[0] = m->vel[1] = m->vel[2] = 0.0f;
        return;
    }
    float *pos = &m->xform._41;
    const float d[3] = { f32((long double)m->target[0] - pos[0]), f32((long double)m->target[1] - pos[1]),
                         f32((long double)m->target[2] - pos[2]) };
    const float l2 = f32((long double)d[0] * d[0] + (long double)d[1] * d[1] + (long double)d[2] * d[2]);
    if (m->reach >= l2) {
        m->reach = 0.0f;
        mesh_xform(m);
        return;
    }
    const float s = f32((long double)inv_sqrt(l2) * m->speed);
    for (int k = 0; k < 3; k++) m->vel[k] = f32((long double)s * d[k]);
    const float st = g_pacer_cfg->step;
    const float t[3] = { f32((long double)st * m->vel[0]), f32((long double)st * m->vel[1]), f32((long double)st * m->vel[2]) };
    pos[0] = f32((long double)t[0] + pos[0]);
    pos[1] = f32((long double)t[1] + pos[1]);
    pos[2] = f32((long double)pos[2] + t[2]);
    mesh_xform(m);
}

/* FUN_00438230: see gupdate.h for the order */
void game_update(void)
{
    gupdate_refs *g = &g_gupdate;
    gvisit *v = g_gload.visit;
    const uint8_t frozen = *g_gframe.unk_578c08 != 0;
    *g->paused = frozen;
    *g->paused2 = frozen;
    if (*g_genv.busy_b) *g->paused2 = 1;
    const uint8_t live = g_pacer->substeps == 1;
    *g->follow = live;
    *g->active = live || *g_genv.on;
    g_scene->unk_2a8 = *g->b5799b8;
    const int32_t layers = (v->unk_940 != 0) + 2;
    if (live) {
        IDirect3DDevice9_BeginScene(g_rd->dev);
        rs_scene_reset();                                       /* 0x4d9110 */
    }
    if (!frozen) {
        const int32_t ta = *g->ta_on;
        ++*g->frames;
        if (ta) {
            if (*g->ta_run && 1.0f <= *g->hp) {
                ++*g->ta_now;
                ++*g->ta_split;
            }
            if (ta == 2) {
                g_gupdate_calls.ta_start();
                *g->ta_on = 1;
            }
        }
    }
    update_pool(GP_SCRIPT, GU_SCRIPT);
    if (!frozen) effects(v);
    if (*g->follow) rs_render_setup((uint32_t)layers);              /* 0x4dd770 */
    const float step = g_pacer_cfg->step;
    g_scene->unk_2a8 = *g->b5799b8;
    if (v->wave_on) {
        if (!*g->paused) {
            const float t = f32(0x1.6872bp-7 * (long double)step);  /* .rdata 0x52fec0 (double)0.011f */
            v->wave_t = f32((long double)t + v->wave_t);
            const int32_t i = crt_ftol((long double)v->wave_t * 0x1.45f306p+5);
            const float u = f32(((long double)g_cos256[(uint32_t)(3 * i) & 0xff] + g_cos256[(uint32_t)i & 0xff]) * 0x1.99999ap-3 + 0.5);
            const float w = f32((long double)step * u);
            v->wave = f32((long double)w + v->wave);
        }
        g_rmatfx->wind_t = f32((long double)v->wave * 0x1.921fb6p-6);   /* 0x52feb0 (2π/256) */
    }
    cursor_update((rcursor *)g->obj578c18);                      /* 0x4352c0 */
    ps_update();                                                /* 0x42ecf0 */
    if (!frozen && *g_genv.on)
        for (int k = 0; k < 3; k++)
            if (g_hud.objs[k].on) hud_update(&g_hud.objs[k]);   /* 0x4442c0 */
    update_one(GP_WNDZZZ, GU_WNDZZZ);
    /* the dialogs: the open ones' bit 0 cleared; ordered by |(last_ms − opened) << 8| (their index in the low byte), the
     * first focused (rdialog.focus); each updated (whatever its state) */
    uint8_t first = 1;
    {
        const gpool *p = &g_gobj.pool[GP_WNDDIALOG];
        const uint32_t n = p->n;
        void **lv = p->live;
        uint32_t key[2];                                         /* the pool's cap */
        for (uint32_t i = 0; i < n; i++) {
            gobj *o = (gobj *)lv[i];
            const uint8_t s = o->state;
            if (s && !(s & 2) && (s & 1)) o->state &= ~1;
            const uint32_t x = (g_pacer->last_ms - ((const rdialog *)lv[i])->t_open) << 8;
            const uint32_t m = (uint32_t)((int32_t)x >> 31);
            key[i] = ((x ^ m) - m) + i;
        }
        for (uint32_t i = 0; i < n; i++)
            for (uint32_t j = i + 1; j < n; j++)
                if (key[i] > key[j]) {
                    const uint32_t t = key[i];
                    key[i] = key[j];
                    key[j] = t;
                }
        for (uint32_t i = 0; i < n; i++) {
            const uint32_t idx = key[i] & 0xff;
            ((rdialog *)lv[idx])->focus = first;
            g_gupdate_calls.vupdate((gobj *)lv[idx], gupdate_sites[GU_DIALOG]);
            first = 0;
        }
    }
    if (g_gobj.pool[GP_WNDTEXT].n && g_gobj.pool[GP_WNDTEXT].live[0]) ((uint8_t *)g_gobj.pool[GP_WNDTEXT].live[0])[0x2b2] = first;
    update_one(GP_WNDTEXT, GU_WNDTEXT);
    update_one(GP_WNDMAIN2, GU_WNDMAIN2);                        /* (0x49bb30: bit 0 cleared) */
    update_one(GP_WNDSHOP2, GU_WNDSHOP2);                        /* (0x49c890) */
    update_one(GP_WNDDEMO, GU_WNDDEMO);
    /* the HUD overlay's alpha toward 1 − dim (0 while off) by 0.1 a frame; its colour: alpha's bits of 1 + alpha */
    const uint8_t follow_saved = *g->follow;
    if (*g_gframe.unk_578c08 & 3) *g->follow = 0;
    float tgt = f32(1.0L - *g->hud_dim);
    if (!*g->hud_on) tgt = 0.0f;
    const float c = *g->hud_alpha;
    if (!(tgt == c)) {
        const float d = f32(0x1.99999ap-4 * (long double)g_pacer_cfg->step);   /* 0x52fde0 (double)0.1f */
        if (c < tgt) {
            *g->hud_alpha = f32((long double)c + d);
            if (*g->hud_alpha >= tgt) *g->hud_alpha = tgt;
        } else {
            *g->hud_alpha = f32((long double)c - d);
            if (*g->hud_alpha <= tgt) *g->hud_alpha = tgt;
        }
        const uint32_t s = fbits(f32(1.0L + *g->hud_alpha));
        *g->hud_color = (uint32_t)-(int32_t)(s >> 30) | (s << 9) | 0xffffffu;
    }
    const uint8_t paused_saved = *g->paused;
    if (*g->fade_bgm) {
        *g->paused = 1;
        *g->paused2 = 1;
    }
    {
        const gpool *p = &g_gobj.pool[GP_MESH];
        const uint32_t n = p->n;
        void **lv = p->live;
        for (uint32_t i = 0; i < n; i++) mesh_home((gmeshobj *)lv[i]);   /* 0x4362f0 */
    }
    gobj *subj = (gobj *)*g_gcams.subject;
    if (subj) {
        if (subj->state & 1) subj->state &= ~1;
        g_gupdate_calls.vupdate(subj, gupdate_sites[GU_SUBJECT]);
    }
    if (*g->follow) {
        if (v->lantern_on) lantern(v);
        g_scene->c3[2] = 0;
        if (v->unk_9a8 && *g->scroll_on) {
            if (!*g->paused) {
                const float st = g_pacer_cfg->step;
                const float k1 = f32((long double)v->unk_9ac * st);
                v->unk_9a0 = f32((long double)k1 + v->unk_9a0);
                const float k2 = f32((long double)st * v->unk_9b0);
                v->unk_9a4 = f32((long double)k2 + v->unk_9a4);
            }
            g_scene->c3[0] = fbits(v->unk_9a0);
            g_scene->c3[1] = fbits(v->unk_9a4);
            g_scene->c3[2] = v->unk_9a8;
        }
        /* the scene's light terms from the save block's (frame_pre's order back), the fifth's direction normalized */
        const uint32_t *sv = g_gframe.saved_lights;
        memcpy(g_scene->light[4], sv + 0, 16);
        memcpy(g_scene->light[3], sv + 4, 16);
        memcpy(g_scene->light[2], sv + 16, 16);
        memcpy(g_scene->light[0], sv + 8, 16);
        memcpy(g_scene->light[1], sv + 12, 16);
        D3DXVec4Normalize((D3DXVECTOR4 *)g_scene->light[4], (const D3DXVECTOR4 *)g_scene->light[4]);
        const float z = 0.0f;
        memcpy(&g_gframe.saved_lights[3], &z, 4);
    }
    {   /* the actors but the subject: bit 0 cleared, updated whatever their state */
        const gpool *p = &g_gobj.pool[GP_ACTOR];
        const uint32_t n = p->n;
        void **lv = p->live;
        for (uint32_t i = 0; i < n; i++) {
            gobj *o = (gobj *)lv[i];
            if (o == subj) continue;
            if (o->state & 1) o->state &= ~1;
            g_gupdate_calls.vupdate((gobj *)lv[i], gupdate_sites[GU_ACTOR]);
        }
    }
    update_pool(GP_XX, GU_XX);
    update_pool(GP_BOSS1, GU_BOSS1);
    update_pool(GP_BOSS2, GU_BOSS2);
    update_pool(GP_BOSS3, GU_BOSS3);
    update_pool(GP_BOSS4, GU_BOSS4);
    update_pool(GP_BOSS5, GU_BOSS5);
    update_pool(GP_BOSS7, GU_BOSS7);
    update_pool(GP_BOSS8, GU_BOSS8);
    rs_lights_upload();                                         /* 0x4daf50 */
    update_pool(GP_MESH, GU_MESH);
    update_pool(GP_SKYBOX, GU_SKYBOX);
    *g->paused = paused_saved;
    update_pool(GP_LOCUS, GU_LOCUS);
    update_pool(GP_POPUP, GU_POPUP);
    update_pool(GP_EMOTION, GU_EMOTION);
    update_pool(GP_EFFECT, GU_EFFECT);
    update_pool(GP_PARTICLE, GU_PARTICLE);
    ripples_update();                                           /* 0x43c1e0 */
    g->zero3[0] = g->zero3[1] = g->zero3[2] = 0;
    *g->follow = follow_saved;
    if (!follow_saved) return;
    if (*g->hud_color) queue(0x07000001u, g->cb_hud);
    if (*g->hud_extra) queue(0x01000000u, g->cb_hud2);
}

static uint8_t s_gm_paused, s_gm_whole, s_gm_follow;
gmesh_refs g_gmesh = { &s_gm_paused, &s_gm_whole, &s_gm_follow, mesh_draw };
gmesh_calls g_gmesh_calls = { anim_step, anim_ctl_pose, mesh_draw };

#define MF(T, m, off) (*(T *)((uint8_t *)(m) + (off)))   /* a GoMesh field by its offset (gmeshobj names the rest) */

/* FUN_0048f050 (cdecl: the records' callback, r unread; 0x48f720 calls it with r 0): the mesh's controller (+0x2E0) posed
 * with its transform and pre-transform (0x4e8a00), its alpha (+0x384) into the model's (+0x1D0: fld / fstp), the model's
 * tree drawn (0x4e4ee0: flags 0, no morph; its HRESULT returned, unread) */
void mesh_draw(drawrec *r, uint32_t arg)
{
    gmeshobj *m = (gmeshobj *)(uintptr_t)arg;
    anim_ctl_pose((ranim_ctl *)((uint8_t *)m + 0x2e0), &m->xform, &m->pre);
    MF(rmesh_ctx *, m, 0x1e0)->alpha = f32(MF(float, m, 0x384));   /* fld / fstp */
    rs_draw_tree_morphed(MF(rmesh_ctx *, m, 0x1e0), 0, NULL);
}

/* FUN_00448da0 */
void obj_dec_counts(void *o)
{
    const uint32_t n = MF(uint32_t, o, 0xcc);
    for (uint32_t i = 0; i < n; i++) {
        uint32_t *c = (uint32_t *)(MF(uint8_t *, o, 0xd0) + 8 * i + 4);
        if (*c) --*c;
    }
}

/* the record (layer, the sequence's key, 10000 × the squared distance to the eye; the callback 0x48f050: g_gmesh.cb) */
static void mesh_record(gmeshobj *m, uint32_t layer)
{
    drawrec_cb *r = draw_alloc(layer, 0, 36);
    if (!r) return;
    const float dx = f32((long double)g_view->eye[0] - m->xform._41);
    const float dy = f32((long double)g_view->eye[1] - m->xform._42);
    const float dz = f32((long double)g_view->eye[2] - m->xform._43);
    r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
    r->h.key1 = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
    r->fn = g_gmesh.cb;
    r->arg = (uint32_t)(uintptr_t)m;
}

/* FUN_0048f800 (kind 0): opaque (+0x384 ≥ 1): posed and its tree drawn now; else a record on layer 6 */
static void mesh_queue0(gmeshobj *m)
{
    if (MF(float, m, 0x384) >= 1.0f) {
        g_gmesh_calls.anim_pose((ranim_ctl *)((uint8_t *)m + 0x2e0), &m->xform, &m->pre);
        rs_draw_tree(MF(rmesh_ctx *, m, 0x1e0), 0);                    /* 0x4e4e70 */
    } else mesh_record(m, 6);
}

/* FUN_0048f720 (kind 1): direct (+0x2BF) and opaque without the layer-12 overlay: drawn now; else a record on its layer
 * (+0x404) */
static void mesh_queue1(gmeshobj *m)
{
    if (MF(uint8_t, m, 0x2bf) && MF(float, m, 0x384) >= 1.0f && !(g_scene->overlay | g_scene->unk_2a8)) {
        g_gmesh_calls.draw_now(NULL, (uint32_t)(uintptr_t)m);
        return;
    }
    mesh_record(m, MF(uint32_t, m, 0x404));
}

/* FUN_0048f8d0: on (+0x2BC): unfrozen — the animation stepped; a whole sub-step with the object's flag 0x80: its hit
 * sphere's centre (+0xAC: the position + its offset +0x394 + the model's centre) and the records' counts down; the model
 * animated (+0x58): +0x390 follows +0xD8; +0x384 approaches +0x388 at +0x38C × the step —; drawing: culled to the frustum
 * (+0x2BD, the model's sphere) or queued by kind (+0x1E4: 0 / 1) */
void mesh_update(gmeshobj *m)
{
    const gmesh_refs *g = &g_gmesh;
    if (!MF(uint8_t, m, 0x2bc)) return;
    const uint8_t *model;
    const float *pos = &m->xform._41;
    if (!*g->paused) {
        g_gmesh_calls.anim_step((ranim_ctl *)((uint8_t *)m + 0x2e0), g_pacer_cfg->step);
        if (*g->whole && (MF(uint32_t, m, 0xa0) & 0x80)) {
            const float *c = (const float *)(MF(const uint8_t *, m, 0x1e0) + 0x94);   /* (each use reloads +0x1E0) */
            const float a = f32((long double)MF(float, m, 0x394) + pos[0]);
            const float b = f32((long double)MF(float, m, 0x398) + pos[1]);
            const float e = f32((long double)MF(float, m, 0x39c) + pos[2]);
            MF(float, m, 0xac) = f32((long double)a + c[0]);
            MF(float, m, 0xb0) = f32((long double)c[1] + b);
            MF(float, m, 0xb4) = f32((long double)c[2] + e);
            obj_dec_counts(m);                                          /* 0x448da0 */
        }
        model = MF(const uint8_t *, m, 0x1e0);
        if (*(const uint32_t *)(model + 0x58) && MF(float, m, 0xd8) != MF(float, m, 0x390)) MF(float, m, 0x390) = MF(float, m, 0xd8);
        if (MF(float, m, 0x388) != MF(float, m, 0x384))
            approach(&MF(float, m, 0x384), MF(float, m, 0x388), f32((long double)MF(float, m, 0x38c) * g_pacer_cfg->step));   /* 0x4c6460 */
    }
    if (!*g->follow) return;
    model = MF(const uint8_t *, m, 0x1e0);
    const float *c = (const float *)(model + 0x94);
    const float p[3] = { f32((long double)c[0] + pos[0]), f32((long double)pos[1] + c[1]), f32((long double)pos[2] + c[2]) };
    if (MF(uint8_t, m, 0x2bd) && !rs_frustum_sphere(p, c[3])) {        /* 0x427720 (+0xA0: the radius) */
        MF(uint8_t, m, 0x2be) = 1;
        return;
    }
    MF(uint8_t, m, 0x2be) = 0;
    const uint32_t kind = MF(uint32_t, m, 0x1e4);
    if (kind == 0) mesh_queue0(m);                                      /* 0x48f800 (a tail call) */
    else if (kind == 1) mesh_queue1(m);                                 /* 0x48f720 */
}

/* PORT-DEBT(particle-calls, stub, 0x48fe50): 0x48fe50 (+0x250, a whole sub-step) is not ported — the port's own build skips
 * it */
static void port_pstep(void *sys, void *p) { particle_step(sys, p); }
static void no_p48fe50(void *p) {}
static void port_phit(void *a, void *p, const float *at, float r) { hit_test((int32_t)(uintptr_t)a, p, at, r); }
gparticle_calls g_gparticle_calls = { port_pstep, no_p48fe50, port_phit };

/* FUN_0048ff70: its system stepped; none left (+0x180): dead; unless held (+0x17B) or frozen: its transform from the
 * local one, 0x48fe50 (+0x250, a whole sub-step), and with an attack (+0x264) on (+0x150): the hit sphere — the position
 * raised by +0x14C, the radius the mean of the system's scale × its extent (+0x190) × its owner's +0x87C — and its hit
 * test (a whole sub-step, 0x577d06 clear) */
void particle_update(void *p)
{
    g_gparticle_calls.step((uint8_t *)p + 0x160, p);
    gobj *o = p;
    if (!MF(int32_t, p, 0x180)) {
        o->state |= 2;
        o->flags &= ~0x80u;
        return;
    }
    if (MF(uint8_t, p, 0x17b) | *g_gmesh.paused) return;
    memcpy((uint8_t *)p + 0x20, (uint8_t *)p + 0x60, 0x40);
    if (MF(uint8_t, p, 0x250) && *g_gmesh.whole) g_gparticle_calls.u48fe50(p);
    uint8_t *atk = MF(uint8_t *, p, 0x264);
    if (!atk || !MF(int32_t, p, 0x150)) return;
    memcpy((uint8_t *)p + 0x114, o->pos, 12);
    MF(float, p, 0x118) = f32((long double)MF(float, p, 0x14c) + MF(float, p, 0x118));
    const float *d = MF(const float *, (uint8_t *)p + 0x160, 0);        /* the system's definition */
    const float m = f32(((long double)d[0x170 / 4] * MF(float, p, 0x194) + (long double)d[0x16c / 4] * MF(float, p, 0x190)
                         + (long double)d[0x174 / 4] * MF(float, p, 0x198)) * 0x1.555556p-2);   /* .rdata 0x52f920 (1/3) */
    MF(float, p, 0x110) = f32((long double)m * MF(float, MF(uint8_t *, p, 0x168), 0x87c));
    if (*g_gmesh.whole && !*g_gupdate.paused2) g_gparticle_calls.hit(MF(void *, atk, 4), p, 0, 0.0f);
}
