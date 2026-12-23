/* ysf/update.c — see ysf/update.h. x87 as in gupdate.c: retail's float stores forced (f32), its constants the doubles of float values. */
#include "ysf/update.h"
#include <d3d9.h>
#include <d3dx9math.h>
#include <string.h>
#include "crandom.h"
#include "crt.h"
#include "drawlist.h"
#include "gactidle.h"
#include "gactnew.h"
#include "gfade.h"
#include "gframe.h"
#include "gmath.h"
#include "pacer.h"
#include "pstats.h"
#include "rcursor.h"
#include "rdevice.h"
#include "rdialog.h"
#include "rflush.h"
#include "rfx.h"
#include "rhud.h"
#include "rmesh.h"
#include "rparticles.h"
#include "rscene.h"
#include "ysf/frame.h"
#include "ysf/motion.h"
#include "ysf/region.h"
#include "ysf/scene.h"
#include "../gwnddialognew.h"

#define G g_yupd
#define K g_yupd_calls
#define F(T, o, off) (*(T *)(void *)((uint8_t *)(o) + (off)))
yupd_refs g_yupd;
yupd_calls g_yupd_calls;
static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }

/* the visit's block by address (0x5c4238 ..) */
#define YV(T, va) F(T, G.vis, (va) - 0x5c4238)
#define V_LAYER3   YV(int32_t, 0x5c4248)
#define V_FADE     YV(float, 0x5c4250)
#define V_FADE_R   YV(float, 0x5c4254)
#define V_BLUR     YV(float, 0x5c4258)
#define V_BLUR_R   YV(float, 0x5c425c)
#define V_GRID     YV(float, 0x5c4260)     /* the heat haze */
#define V_GRID_R   YV(float, 0x5c4264)
#define V_GRID_A   YV(float, 0x5c4268)
#define V_AMP      (&YV(float, 0x5c4274))
#define V_SHAKE    (&YV(float, 0x5c4280))
#define V_SHAKE_N  YV(int32_t, 0x5c428c)
#define V_TRANS    YV(uint8_t, 0x5c4294)
#define V_TRANS_ON YV(uint8_t, 0x5c4295)
#define V_WAVE_ON  YV(uint8_t, 0x5c4296)
#define V_LANTERN  YV(uint8_t, 0x5c4297)
#define V_COUNT    YV(uint8_t, 0x5c4298)
#define V_WATER_T  YV(float, 0x5c42a0)
#define V_WAVE_T   YV(float, 0x5c42a4)
#define V_WAVE     YV(float, 0x5c42a8)
#define V_LAN_T    YV(float, 0x5c42ac)
#define V_LAN      YV(float, 0x5c42b0)
#define V_SCR_X    YV(float, 0x5c42b4)
#define V_SCR_Y    YV(float, 0x5c42b8)
#define V_SCR_Z    YV(uint32_t, 0x5c42bc)
#define V_SCR_RX   YV(float, 0x5c42c0)
#define V_SCR_RY   YV(float, 0x5c42c4)
#define V_SCENE    YV(uint8_t, 0x5c42cc)

void yobjs_destroy(gobj *o, uint32_t site)
{
    if (site < 0x436900u) K.del_sweep(o, 1);
    else if (site < 0x436ea0u) K.del_reset(o, 1);
    else K.del_reset2(o, 1);
}

/* YSF_0041a110 (stdcall): a mesh on its way — Ys VI's mesh_home (gupdate.c), then its turning: +0x408 [3] degrees a step into its rotation
 * (+0x1F4), the matrix (scale, then the turn) made again */
void ymesh_home(gmeshobj *m)
{
    if (*G.paused) return;
    float *const pos = &F(float, m, 0x50), *const vel = &F(float, m, 0x2c8);
    const float *const to = &F(float, m, 0x3f0), *const turn = &F(float, m, 0x408);
    if (0.0f == F(float, m, 0x3fc)) vel[0] = vel[1] = vel[2] = 0.0f;
    else {
        float d[3];
        for (int k = 0; k < 3; k++) d[k] = f32((long double)to[k] - pos[k]);
        const float l2 = f32((long double)d[0] * d[0] + (long double)d[1] * d[1] + (long double)d[2] * d[2]);
        if (F(float, m, 0x3fc) >= l2) F(float, m, 0x3fc) = 0.0f;
        else {
            const float s = f32((long double)inv_sqrt(l2) * F(float, m, 0x400));
            const float st = g_pacer_cfg->step;
            float t[3];
            for (int k = 0; k < 3; k++) vel[k] = f32((long double)s * d[k]);
            for (int k = 0; k < 3; k++) t[k] = f32((long double)st * vel[k]);
            for (int k = 0; k < 3; k++) pos[k] = f32((long double)pos[k] + t[k]);
        }
        mesh_xform(m);
    }
    if (0.0f == turn[0] && 0.0f == turn[1] && 0.0f == turn[2]) return;
    float *const rot = &F(float, m, 0x1f4);
    const float *const sc = &F(float, m, 0x200);
    float r[3];
    for (int k = 0; k < 3; k++)
        r[k] = f32((long double)turn[k] * x87_rt(0x1.1df46ap-6) * g_pacer_cfg->step + rot[k]);   /* .rdata 0x562d60 */
    D3DXMATRIX S, R, M;
    D3DXMatrixScaling(&S, sc[0], sc[1], sc[2]);
    D3DXMatrixRotationYawPitchRoll(&R, r[1], r[0], r[2]);
    D3DXMatrixMultiply(&M, &S, &R);
    memcpy((uint8_t *)m + 0x60, &M, 64);
    memcpy(rot, r, 12);
    mesh_xform(m);
}

/* YSF_0041a400 (a dialog's callback): the game over's "Retry": the same map again, "continue" */
void yretry(void)
{
    G.flash->alpha = 0.0f;
    G.flash->target = 1.0f;
    G.flash->pending_map = *G.map;
    memset(G.flash->spawn, 0, sizeof G.flash->spawn);
    memcpy(G.flash->spawn + 0x14, "continue", 9);
    *G.fade_bgm = 1;
}

/* YSF_0041a490 (the same): "Return to Title" (Ys VI's game_title, gplitem.c) */
void ytitle(void)
{
    G.flash->target = 1.0f;
    G.flash->rgb = 0;
    G.flash->rgb2 = 0;
    G.flash->pending_map = *G.title_map;
    memset(G.flash->spawn, 0, sizeof G.flash->spawn);
    *G.ta_split = 0;
    *G.ta_now = 0;
    *G.fade_bgm = 1;
}

/* YSF_0041a510 (cdecl): the game over — a third of black at 0.01, the death's voice, the boss's word by map, the image, the dialog, music 14 */
void ygame_over(void)
{
    if (*G.no_exit) return;
    *G.no_exit = 1;
    G.flash->speed = 0.01f;                                            /* .rdata 0x562eb8 */
    G.flash->rgb = 0;
    G.flash->rgb2 = 0;
    G.flash->target = 0.333333f;                                       /* 0x5641c4 */
    if (!(0.0f < g_ps->stats.hp)) {
        const char *v = G.hurt_by[0] ? "vo_04225" : G.hurt_by[1] ? "vo_02276" : G.hurt_by[2] ? "vo_33004" : 0;
        if (v) yvoice_say(v, 0x400);
    }
    if (*G.fell) {
        const char *v = 0;
        switch (*G.map) {
        case 12: v = "vo_10091"; break;
        case 69: v = "vo_07085"; break;
        case 108: v = "vo_03227"; break;
        case 206: v = "vo_03228"; break;
        case 213: v = "vo_07086"; break;
        case 226: v = "vo_06128"; break;
        case 229: v = "vo_11015"; break;
        case 142: {                                                    /* three of them: the last one alive in the list speaks */
            int who = 0;
            const gpool *p = &g_gobj.pool[GP_ACTOR];
            for (uint32_t i = 0; i < p->n; i++) {
                const int32_t kind = F(int32_t, p->live[i], 0x164);
                if (kind >= 71 && kind <= 73 && 1.0f <= F(float, p->live[i], 0xd8)) who = kind - 70;
            }
            if (who == 2) yvoice_say("vo_35014", 0x400);               /* quirk: both */
            v = who == 3 ? "vo_35114" : "vo_35214";
            break;
        }
        }
        if (v) yvoice_say(v, 0x400);
    }
    if (!*G.ta_on) {
        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0);
        void *x = o ? K.xx_new(o) : 0;
        if (x) {
            struct { char name[0x50]; int32_t a, b; } s;
            memset(&s, 0, sizeof s);
            strcpy(s.name, "data\\image\\gameover.dds");
            s.a = s.b = 1;
            K.xx_image(x, &s);
        }
    }
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0);
    rdialog *d = o ? dialog_new(o) : 0;
    if (!d) return;
    const float at[2] = { 320.0f, 320.0f };                            /* .rdata 0x562cc0 */
    dialog_setup(d, at, " ", 0);
    if (*G.lang == 1) {
        dialog_add(d, "Retry", (uint32_t)(uintptr_t)G.cb_retry);
        dialog_add(d, "Return to Title", (uint32_t)(uintptr_t)G.cb_title);
    } else {
        dialog_add(d, G.t_retry, (uint32_t)(uintptr_t)G.cb_retry);
        dialog_add(d, G.t_title, (uint32_t)(uintptr_t)G.cb_title);
    }
    dialog_layout(d);
    if (d->input != 1) {
        d->input = 1;
        d->t_open = g_pacer->last_ms;
    }
    if (!*G.ta_on) ybgm_play(14, 1);
}

static void update_pool(int pool)
{
    const gpool *p = &g_gobj.pool[pool];
    const uint32_t n = p->n;
    void **live = p->live;
    for (uint32_t i = 0; i < n; i++) {
        ((gobj *)live[i])->state &= ~1;
        gobj *o = (gobj *)live[i];
        if (!o->state) K.update(o);
    }
}
static void update_one(int pool)
{
    gobj *o = (gobj *)g_gobj.pool[pool].live[0];
    if (!o) return;
    o->state &= ~1;
    if (!o->state) K.update(o);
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

/* a running frame's screen effects: Ys VI's, and the haze (the ini's FireBlur) — the flush's grid, its vertices swung by two sines */
static void effects(void)
{
    const float step = g_pacer_cfg->step;
    if (V_BLUR != 0.0f) {
        const float t = f32((long double)step * V_BLUR_R);
        V_BLUR = f32((long double)V_BLUR + t);
        if (V_BLUR > 0.0f) {
            if (V_BLUR > 1.0f) V_BLUR = 1.0f;
            g_scene->blur = V_BLUR;
            g_scene->overlay = 1;
            g_scene->blur_n = 4;
            g_scene->blur_step = 0x1.47ae14p-6f;                       /* .rdata 0x563740 */
        } else {
            V_BLUR = 0.0f;
            g_scene->blur = 0.0f;
            g_scene->blur_n = 0;
            g_scene->blur_step = 0.0f;
            g_scene->blur_cx = (float)(int32_t)(g_rd->pp.BackBufferWidth >> 1);
            g_scene->blur_cy = (float)(int32_t)(g_rd->pp.BackBufferHeight >> 1);
        }
    }
    if (V_FADE != 0.0f) {
        const float t = f32((long double)step * V_FADE_R);
        V_FADE = f32((long double)V_FADE + t);
        if (!(V_FADE > 0.0f)) V_FADE = 0.0f;
        else if (V_FADE > 1.0f) V_FADE = 1.0f;
        g_scene->fade = V_FADE;
    }
    if (*G.fire_blur) {
        g_scene->grid_on = *G.fire_blur;
        if (V_GRID != 0.0f) {
            const float t = f32((long double)step * V_GRID_R);
            V_GRID = f32((long double)V_GRID + t);
            if (V_GRID > 0.0f) {
                g_scene->overlay = 1;
                if (V_GRID > 1.0f) V_GRID = 1.0f;
                g_scene->grid_fade = V_GRID_A;
                if (*G.whole && g_scene->grid_drawn) {
                    g_scene->grid_drawn = 0;
                    for (int i = 0; i < 36; i++) {
                        float *const v = (float *)(void *)g_scene->grid[i], *const v0 = (float *)(void *)g_scene->grid[i + 36];
                        memcpy(v, v0, 28);
                        g_scene->grid_ofs[i]++;
                        g_scene->grid_ofs[i + 36] += 6;
                        const float a = f32(input_fsin(f32((long double)g_scene->grid_ofs[i] * x87_rt(0x1.1df46ap-6))));
                        const float b = f32(input_fsin(f32((long double)g_scene->grid_ofs[i + 36] * x87_rt(0x1.1df46ap-6))));
                        memcpy(v0, v, 28);
                        v[0] = f32((long double)a * G.grid_amp[i] + v[0]);
                        v[1] = f32((long double)b * G.grid_amp[i] * 1.25 + v[1]);   /* .rdata 0x5632e8 */
                    }
                }
            } else {
                V_GRID = 0.0f;
                g_scene->grid_fade = 0.0f;
            }
        }
    }
    if (*G.whole) {
        if (V_SHAKE_N) {
            for (int k = 0; k < 3; k++) {
                const float r = random_f();
                const float r2 = f32((long double)r + r);
                const float r3 = f32((long double)r2 - 1.0);
                V_SHAKE[k] = f32((long double)r3 * V_AMP[k]);
            }
            V_SHAKE_N--;
        }
        if (V_COUNT) V_COUNT--;
    }
    V_TRANS = V_TRANS_ON;
    if (V_TRANS) g_scene->overlay = 1;
    V_WATER_T = f32((long double)step + V_WATER_T);
    g_rmatfx->water_t = V_WATER_T;
}

/* the lantern: Ys VI's (gupdate.c), its range 30 farther, the bright one's colour its own */
static void lantern(void)
{
    int draw = 1;
    const float t = f32((long double)g_pacer_cfg->step * x87_rt(0x1.c28f5cp-5));   /* .rdata 0x564320 (double)0.055f */
    V_LAN_T = f32((long double)t + V_LAN_T);
    if (!*G.lantern_on) {
        V_LAN = 0.0f;
        g_scene->alt_lights = 0;
    } else {
        g_scene->alt_lights = 1;
        const gplayer *pl = *G.player;
        if (pl) {
            const float s = f32(input_fsin(V_LAN_T));
            float L[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, R, H, I;
            if (*G.equip & 0x100u) {
                draw = 0;
                L[0] = f32((long double)s * x87_rt(0x1.eb851ep-6) + x87_rt(0x1.47ae14p-6));   /* 0x5630e0, 0x5632b8 */
                L[1] = f32((long double)s * x87_rt(0x1.47ae14p-4) + x87_rt(0x1.1eb852p-4));   /* 0x564318, 0x564310 */
                L[2] = L[0];
                R = f32(((long double)s + s) + 18.0 + 30.0);           /* 0x563878, 0x5630c8 */
                H = f32((long double)s * 0.5 + 1.5 + 30.0);            /* 0x562ca0, 0x563570 */
                I = 0x1.ccccccp-1f;                                    /* 0x56384c */
            } else {
                R = f32((long double)s * 0.25 + 5.5 + 30.0);           /* 0x563618, 0x563f40 */
                H = 30.0f;                                             /* 0x56305c */
                I = 0x1.666666p-2f;                                    /* 0x563160 */
            }
            if (!(1.0f == V_LAN)) {
                const float d = f32(x87_rt(0x1.99999ap-5) * (long double)g_pacer_cfg->step);   /* 0x563158 */
                if (V_LAN < 1.0f) {
                    V_LAN = f32((long double)V_LAN + d);
                    if (V_LAN >= 1.0f) V_LAN = 1.0f;
                } else {
                    V_LAN = f32((long double)V_LAN - d);
                    if (V_LAN <= 1.0f) V_LAN = 1.0f;
                }
                const float l = V_LAN;
                for (int k = 0; k < 3; k++) L[k] = f32((long double)L[k] * l);
                L[3] = f32((long double)l * 0.0);
            }
            const float Y = f32(((long double)F(float, pl, 0x390) + pl->pos[1]) * 0.5);
            const int32_t i = crt_ftol((long double)F(float, pl, 0x42c) * x87_rt(0x1.45f306p+5));   /* 0x562e40 */
            const float c = g_cos256[(uint32_t)i & 0xff], sn = g_cos256[(uint32_t)(i - 64) & 0xff];
            rplight *lp = &g_rplights[3];
            lp->pos[0] = f32((long double)c * I + pl->pos[0]);
            lp->pos[1] = Y;
            lp->pos[2] = f32((long double)I * sn + pl->pos[2]);
            memcpy(lp->color, L, sizeof L);
            g_rquads->unk_61f8[0][3] = fbits(R);
            g_rquads->unk_61f8[1][3] = fbits(H);
        }
    }
    if (draw) queue(0x0e000000u, G.cb_lantern);
}

/* YSF_0041aa10 (cdecl): the frame's update. Ys VI's order (gupdate.h); its own: the clocks stop with a half step, the rush's clock starts with
 * a fight and ends 180 frames after it, the haze */
void ygame_update(void)
{
    const uint8_t frozen = *G.open != 0;
    *G.paused = frozen;
    *G.paused2 = frozen;
    if (*G.busy) *G.paused2 = 1;
    const uint8_t live = g_pacer->substeps == 1;
    *G.follow = live;
    *G.active = live || *G.whole;
    g_scene->unk_2a8 = V_SCENE;
    const int32_t layers = (V_LAYER3 != 0) + 2;
    if (live) {
        IDirect3DDevice9_BeginScene(g_rd->dev);
        rs_scene_reset();
    }
    if (!frozen && *G.whole) {
        ++*G.frames;
        int32_t ta = *G.ta_on;
        if (ta) {
            if (*G.fell) {
                if (!*G.ta_run) *G.ta_run = 1;
                else if (1.0f <= g_ps->stats.hp) {
                    ++*G.ta_now;
                    ++*G.ta_split;
                }
            } else if (*G.ta_split && ++*G.ta_wait > 180) *G.ta_on = ta = 2;
            if (ta == 2 && *G.ta_wait > 180) {
                *G.ta_on = 1;
                K.ta_end();
                *G.ta_wait = 0;
            }
        }
    }
    update_pool(GP_SCRIPT);
    if (!frozen) effects();
    if (*G.follow) rs_render_setup((uint32_t)layers);
    const float step = g_pacer_cfg->step;
    g_scene->unk_2a8 = V_SCENE;
    if (V_WAVE_ON) {
        if (!*G.paused) {
            const float t = f32(x87_rt(0x1.6872bp-7) * (long double)step);   /* .rdata 0x564328 (double)0.011f */
            V_WAVE_T = f32((long double)t + V_WAVE_T);
            const int32_t i = crt_ftol((long double)V_WAVE_T * x87_rt(0x1.45f306p+5));
            const float u = f32(((long double)g_cos256[(uint32_t)(3 * i) & 0xff] + g_cos256[(uint32_t)i & 0xff]) * x87_rt(0x1.99999ap-3)
                                + 0.5);                                /* 0x562c88, 0x562ca0 */
            const float w = f32((long double)step * u);
            V_WAVE = f32((long double)w + V_WAVE);
        }
        g_rmatfx->wind_t = f32((long double)V_WAVE * x87_rt(0x1.921fb6p-6));   /* 0x5639e0 */
    }
    cursor_update(G.cursor);
    ps_update();
    if (!frozen && *G.whole)
        for (int k = 0; k < 4; k++)
            if (G.huds[k].on) hud_update(&G.huds[k]);
    update_one(GP_WNDZZZ);
    uint8_t first = 1;
    {   /* the dialogs, the newest first and focused */
        const gpool *p = &g_gobj.pool[GP_WNDDIALOG];
        const uint32_t n = p->n;
        void **lv = p->live;
        uint32_t key[2];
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
            K.update((gobj *)lv[idx]);
            first = 0;
        }
    }
    if (g_gobj.pool[GP_WNDTEXT].n && g_gobj.pool[GP_WNDTEXT].live[0]) F(uint8_t, g_gobj.pool[GP_WNDTEXT].live[0], 0x2b2) = first;
    update_one(GP_WNDTEXT);
    update_one(GP_WNDMAIN2);
    update_one(GP_WNDSHOP2);
    update_one(GP_WNDDEMO);
    const uint8_t follow_saved = *G.follow;
    if (*G.open & 3) *G.follow = 0;
    float tgt = f32(1.0L - *G.hud_dim);
    if (!*G.hud_on) tgt = 0.0f;
    const float c = *G.hud_alpha;
    if (!(tgt == c)) {
        const float d = f32((long double)g_pacer_cfg->step * x87_rt(0x1.99999ap-4));   /* 0x5632c8 */
        if (c < tgt) {
            *G.hud_alpha = f32((long double)c + d);
            if (*G.hud_alpha >= tgt) *G.hud_alpha = tgt;
        } else {
            *G.hud_alpha = f32((long double)c - d);
            if (*G.hud_alpha <= tgt) *G.hud_alpha = tgt;
        }
        const uint32_t s = fbits(f32(1.0L + *G.hud_alpha));
        *G.hud_color = (uint32_t)-(int32_t)(s >> 30) | (s << 9) | 0xffffffu;
    }
    const uint8_t paused_saved = *G.paused;
    if (*G.fade_bgm) {
        *G.paused = 1;
        *G.paused2 = 1;
    }
    {
        const gpool *p = &g_gobj.pool[GP_MESH];
        const uint32_t n = p->n;
        void **lv = p->live;
        for (uint32_t i = 0; i < n; i++) ymesh_home((gmeshobj *)lv[i]);
    }
    gobj *subj = (gobj *)*G.subject;
    if (subj) {
        if (subj->state & 1) subj->state &= ~1;
        K.update(subj);
    }
    if (*G.follow) {
        if (V_LANTERN) lantern();
        g_scene->c3[2] = 0;
        if (V_SCR_Z && *G.scroll_on) {
            if (!*G.paused) {
                const float st = g_pacer_cfg->step;
                const float k1 = f32((long double)st * V_SCR_RX);
                V_SCR_X = f32((long double)k1 + V_SCR_X);
                const float k2 = f32((long double)st * V_SCR_RY);
                V_SCR_Y = f32((long double)k2 + V_SCR_Y);
            }
            g_scene->c3[0] = fbits(V_SCR_X);
            g_scene->c3[1] = fbits(V_SCR_Y);
            g_scene->c3[2] = V_SCR_Z;
        }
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
    {
        const gpool *p = &g_gobj.pool[GP_ACTOR];
        const uint32_t n = p->n;
        void **lv = p->live;
        for (uint32_t i = 0; i < n; i++) {
            gobj *o = (gobj *)lv[i];
            if (o == subj) continue;
            if (o->state & 1) o->state &= ~1;
            K.update((gobj *)lv[i]);
        }
    }
    update_pool(GP_XX);
    for (int k = GP_BOSS1; k <= GP_BOSS8; k++) update_pool(k);
    rs_lights_upload();
    update_pool(GP_MESH);
    update_pool(GP_SKYBOX);
    *G.paused = paused_saved;
    update_pool(GP_LOCUS);
    update_pool(GP_POPUP);
    update_pool(GP_EMOTION);
    update_pool(GP_EFFECT);
    update_pool(GP_PARTICLE);
    ripples_update();
    G.zero3[0] = G.zero3[1] = G.zero3[2] = 0;
    *G.follow = follow_saved;
    if (!follow_saved) return;
    if (*G.hud_color) queue(0x07000001u, G.cb_hud);
    if (*G.show_fps) queue(0x01000000u, G.cb_fps);
}

/* YSF_0041bb30 (cdecl): the update between the input slot's copy and its way back; the fade */
void ygstep_update(void)
{
    ginput in;
    memcpy(&in, yinput_slot(), sizeof in);
    ygame_update();
    ysf_5c4118();
    fade_update(G.flash);
    yinput_put(&in);
}
