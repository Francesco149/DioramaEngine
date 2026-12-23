/* ysf/scrcmd2.c — see ysf/scrcmd2.h. A mesh is found by its script name (+0x25C, scene.c ymesh_find); without one a command does nothing. */
#include "gscr_wnd.h"
#include "ysf/scrcmd2.h"
#include "ysf/boss.h"
#include <d3dx9.h>
#include <stdio.h>
#include <string.h>
#include "ani.h"
#include "crt.h"
#include "fild.h"
#include "gcache.h"
#include "geffect.h"
#include "gmath.h"
#include "gplstate.h"
#include "gpopup.h"
#include "gscr_act.h"
#include "gscr_env.h"
#include "gscr_obj.h"
#include "gscr_scene.h"
#include "gscr_xx.h"
#include "gsound.h"
#include "gxxnew.h"
#include "ranimstep.h"
#include "rdevice.h"
#include "rdialog.h"
#include "rgoxx.h"
#include "rstate.h"
#include "ysf/audio.h"
#include "ysf/damage.h"
#include "ysf/scene.h"
#include "../gwnddialognew.h"
#include "../gscr_wnd.h"
#include "../gmisc2.h"

#define G g_ycmd
#define K g_ycmd_calls
#define F(T, o, off) (*(T *)(void *)((uint8_t *)(o) + (off)))
ycmd_refs g_ycmd;
ycmd_calls g_ycmd_calls;
static inline float f32(long double x) { volatile float v = (float)x; return v; }
#define WND_DIALOG 0x15
#define WND_TEXT 0x16

static gplayer *who(int32_t sid)
{
    const gpool *p = &g_gobj.pool[GP_ACTOR];
    for (uint32_t i = 0; i < p->n; i++)
        if (F(int32_t, p->live[i], 0x168) == sid) return p->live[i];
    return 0;
}
static uint8_t *mesh(const char *name) { return (uint8_t *)(void *)ymesh_find(name); }
static void *xx_make(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}
static const char *here_dir(void) { return (const char *)*G.maps + 0xe8 * *G.map + 4; }

/* YSF_004ba3f0 (ESI): its lock let go; the last one gives the player back */
void yscr_unlock(gscr *s)
{
    if (s->lock == -1) return;
    if (G.busy[s->lock] > 0) {
        G.busy[s->lock]--;
        if (!G.busy[s->lock]) {
            K.free_pl1();
            K.free_pl2();
        }
    }
    *G.nearer = 0;
    *G.busy_on = (G.busy[0] | G.busy[1]) != 0;
    s->lock = -1;
}

/* YSF_004ba300 (EAX s, EDI k): the lock k taken; the first one stops the player */
void yscr_lock(gscr *s, int32_t k)
{
    yscr_unlock(s);
    s->lock = k;
    G.busy[k]++;
    gplayer *p = *G.player;
    if (G.busy[s->lock] == 1 && p) {
        memset((uint8_t *)p + 0x90, 0, 12);
        F(float, p, 0x420) = f32(F(float, p, 0x42c));
        memset((uint8_t *)p + 0x450, 0, 12);
    }
    if (*G.player) {
        K.auras_off();
        K.lock_pl();
        *G.pl_ca8 = 0;
        *G.pl_cac = 0;
    }
    *G.busy_on = (G.busy[0] | G.busy[1]) != 0;
}

/* YSF_004bb210 (ECX sid; mesh, node): the actor held by a mesh's node: a GoXx with its place in the node's space and what it looked like */
void ysa_held(int32_t sid, const char *mname, const char *node)
{
    gplayer *a = who(sid);
    if (!a) return;
    void *x = xx_make();
    if (!x) return;
    struct { float pos[3], yaw; uint32_t s10, s14, s18, s1c; float s20, s24, s28, s2c, s30; const char *mesh, *node; } s;
    memset(&s, 0, sizeof s);
    s.yaw = F(float, a, 0x42c);
    uint8_t *m = mesh(mname), *nd;
    if (m && (nd = model_node(F(void *, m, 0x1e0), node))) {
        D3DXMATRIX inv __attribute__((aligned(16)));
        D3DXVECTOR4 v __attribute__((aligned(16)));
        D3DXMatrixInverse(&inv, 0, (const D3DXMATRIX *)(const void *)(nd + 0x40));
        D3DXVec3Transform(&v, (const D3DXVECTOR3 *)(const void *)a->pos, &inv);
        s.pos[0] = v.x;
        s.pos[1] = v.y;
        s.pos[2] = v.z;
    }
    s.s10 = F(uint32_t, a, 0x90c);
    s.s14 = F(uint32_t, a, 0x910);
    s.s18 = F(uint32_t, a, 0x928);
    s.s1c = F(uint32_t, a, 0x94c);
    s.s20 = F(float, a, 0x3a0);
    s.s24 = F(float, a, 0x3a4);
    s.s28 = F(float, a, 0x43c);
    s.s2c = F(float, a, 0x430);
    s.s30 = F(float, a, 0x184);
    s.mesh = mname;
    s.node = node;
    K.xx_held(x, (const struct gxx_sprite7 *)(const void *)&s);
}

/* YSF_004bbbb0 (ESI sid; 21 dwords): a projectile of the actor's */
void ysa_shot(int32_t sid, const uint32_t *v)
{
    gplayer *a = who(sid);
    if (!a) return;
    float f[21];
    memcpy(f, v, sizeof f);
    xx_projectile(a, (int32_t)v[0], (int32_t)v[1], f[2], f[3], f[4], f[5], f[6], f[7], f[8], f[9], f[10], f[11], f[12], (int32_t)v[13], (int32_t)v[14],
                  (int32_t)v[15], f[16], f[17], f[18], f[19], f[20]);
}

/* YSF_004bbee0 (ECX sid; rgb, text): a popup over the actor */
void ysa_popup(int32_t sid, uint32_t rgb, const char *text)
{
    gplayer *a = who(sid);
    if (!a) return;
    void *o = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);
    void *p = o ? popup_new(o) : 0;
    if (!p) return;
    F(float, p, 0x50) = a->pos[0];
    F(float, p, 0x54) = f32((long double)a->pos[1] + 0.75);            /* .rdata 0x562ef0 */
    F(float, p, 0x58) = a->pos[2];
    popup_set(p, 0, text, rgb, 1.0f);
}

/* YSF_004bbfd0 (ESI): a kind's archives loaded ahead, what three of them turn into too */
void yscr_preload(int32_t kind)
{
    const uint8_t *k = *g_gobj.actor_kinds + ((uint32_t)kind << 9);
    const uint8_t *f = (const uint8_t *)(const void *)aso_get(F(const int32_t, k, 0x68));
    ani_get(F(const int32_t, F(const uint8_t *const, f, 4), 0xc));
    K.kind_pre(kind);
    if (kind == 0x4e) ani_get(0xf0);
    else if (kind == 0x4f) ani_get(0xef);
    else if (kind == 0x50) {
        ani_get(0xd6);
        ani_get(0xd7);
    }
}

/* YSF_004bc050 (stdcall; Ys VI img_bind): "data\image\<name>.dds" on texture stage 0; v200 .. v207 loaded once and only then bound */
void yimg_bind(const char *name)
{
    char path[260];
    sprintf(path, "data\\image\\%s.dds", name);
    const int32_t fmt = K.img_fmt(path);
    int32_t i = 0;
    while (i < 8 && crt_stricmp(G.v2_names[i], path)) i++;
    IDirect3DBaseTexture9 *t;
    if (i == 8) t = (IDirect3DBaseTexture9 *)rc_tex_load(path, (uint32_t)fmt, 1, 2, 0, 1);
    else {
        if (G.v2_tex[i]) return;
        t = (IDirect3DBaseTexture9 *)rc_tex_load(path, (uint32_t)fmt, 1, 0, 0, 1);
        G.v2_tex[i] = t;
    }
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(g_rd->dev, 0, t);
}

/* YSF_004bc130 (ESI at; id: cdecl; Ys VI sx_sub9): a GoXx of sub 9 */
void yxx_sub9(const uint32_t *at, int32_t id)
{
    void *x = xx_make();
    if (!x) return;
    const uint32_t spec[4] = { at[0], at[1], at[2], id == 200 };
    K.sub9_setup(x, spec);
}

/* YSF_004bc240 (EAX name; to, frames): the alpha fades to `to` */
void ysm_fade(const char *name, float to, int32_t frames)
{
    uint8_t *m = mesh(name);
    if (!m) return;
    const float r = frames ? f32(1.0L / (long double)frames) : 1.0f;
    F(float, m, 0x388) = to;
    F(float, m, 0x38c) = r;
}

/* YSF_004bc280 (EAX name; k, at_end, blend): a sequence, at_end below 0: at its last frame */
void ysm_anim(const char *name, uint32_t k, int32_t at_end, int32_t blend)
{
    uint8_t *m = mesh(name);
    if (!m) return;
    const uint8_t *c = F(uint8_t *, m, 0x1e0);
    const uint32_t n = F(const uint32_t, c, 0x58);
    if (!n || k >= n) return;
    ranim_ctl *ctl = (ranim_ctl *)(void *)(m + 0x2e0);
    F(uint32_t, m, 0x380) = k;
    anim_set(ctl, (int32_t)k, blend, 0, 0xffffffffu);
    if (at_end >= 0) return;
    c = F(uint8_t *, m, 0x1e0);
    if (!c || !F(const uint32_t, c, 0x58)) return;
    anim_seek(ctl, f32((long double)(F(const int32_t, F(uint8_t *const, c, 0x1b0), 64 * k + 4) - 1)));
}

/* YSF_004bc310 (EAX name; node, id): an effect on a mesh's node, unturned */
void ysm_node_fx(const char *name, const char *node, int32_t id)
{
    uint8_t *m = mesh(name), *nd;
    if (!m || !(nd = model_node(F(void *, m, 0x1e0), node))) return;
    const float zero[3] = { 0.0f, 0.0f, 0.0f }, rot[3] = { 0.0f, 0.0f, 0.0f }, one[3] = { 1.0f, 1.0f, 1.0f };
    void *fx = fx_spawn(id, zero, rot, one, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
    if (!fx) return;
    F(void *, fx, 0x160) = nd + 0x40;
    F(uint8_t, fx, 0x195) = 1;
}

/* YSF_004bc3d0 (stdcall): 0x480990 on a mesh; on Very Easy half of both values in the maps with moving hazards */
void ysm_hit(const char *name, int32_t a, float b, float c)
{
    static const char *const half[] = { "s_50\\s_5009\\", "s_50\\s_5109\\", "s_53\\s_5301\\", "s_54\\s_5401\\", "s_54\\s_5402\\", "s_54\\s_5403\\",
                                        "s_54\\s_5404\\", "s_61\\s_6101\\", "s_61\\s_6102\\", "s_61\\s_6104\\", "s_61\\s_6105\\", "s_61\\s_6106\\" };
    uint8_t *m = mesh(name);
    if (!m) return;
    if (*G.very_easy > 0) {
        const char *dir = here_dir();
        for (uint32_t i = 0; i < sizeof half / sizeof *half; i++)
            if (!crt_stricmp(dir, half[i])) {
                c = f32((long double)c * 0.5);
                b = f32((long double)b * 0.5);
                break;
            }
    }
    ymesh_send(m, (const float *)(uintptr_t)(uint32_t)a, b, c);
}

/* YSF_004bc5c0 (EAX name; 3 floats): the vector at +0x408, half of it on Very Easy */
void ysm_408(const char *name, float a, float b, float c)
{
    uint8_t *m = mesh(name);
    if (!m) return;
    const int half = *G.very_easy > 0;
    F(float, m, 0x408) = half ? f32((long double)a * 0.5) : a;
    F(float, m, 0x40c) = half ? f32((long double)b * 0.5) : b;
    F(float, m, 0x410) = half ? f32((long double)c * 0.5) : c;
}

/* YSF_004bc630 (EAX name; id, a): an item out of a mesh, half a unit above it */
void ysm_pickup(const char *name, int32_t id, int32_t a)
{
    const uint8_t *m = mesh(name);
    if (!m) return;
    const float at[3] = { F(const float, m, 0x50), f32((long double)F(const float, m, 0x54) + 0.5), F(const float, m, 0x58) };
    K.pickups(&id, 1, 1, at, 0, a, 0);
}

/* YSF_004bc6a0, YSF_004bc6e0 (EAX; AL): its reach 0 (it does not home); its HP not above 0 */
uint8_t ysm_still(const char *name)
{
    const uint8_t *m = mesh(name);
    return m && F(const float, m, 0x3fc) == 0.0f;
}
uint8_t ysm_dead(const char *name)
{
    const uint8_t *m = mesh(name);
    return m && !(0.0f < F(const float, m, 0xd8));
}

/* YSF_004bc720 (EAX name; r; AL): the player nearer than r */
uint8_t ysm_near(const char *name, float r)
{
    const uint8_t *m = mesh(name);
    if (!m) return 0;
    const gplayer *p = *G.player;
    float len = 99999.8984375f;                                       /* .rdata 0x5633f4 */
    if (p) {
        float d[3];
        for (int k = 0; k < 3; k++) d[k] = f32((long double)p->pos[k] - F(const float, m, 0x50 + 4 * k));
        len = f32(vec3_length(d));
    }
    return (long double)r * r > (long double)len * len;
}

/* YSF_004bc7a0 (EAX name; two corners; AL): the player in a box about the mesh */
uint8_t ysm_in_box(const char *name, float x0, float y0, float z0, float x1, float y1, float z1)
{
    const uint8_t *m = mesh(name);
    if (!m) return 0;
    const float *c = &F(const float, m, 0x50);
    float box[6] = { f32((long double)x0 + c[0]), f32((long double)y0 + c[1]), f32((long double)z0 + c[2]),
                     f32((long double)x1 + c[0]), f32((long double)y1 + c[1]), f32((long double)z1 + c[2]) };
    box_order(box);
    float at[3] = { 0.0f, 0.0f, 0.0f };
    if (*G.player) memcpy(at, (*G.player)->pos, 12);
    return (uint8_t)box_test(at, box);
}

/* the bosses' script fields: the motion it plays and the one asked for, its flags, its reach */
static const struct { uint16_t cur, want, flags, reach; } s_boss[7] = {
    { 0x22c, 0x220, 0x200, 0x25c }, { 0x22c, 0x220, 0x200, 0x25c }, { 0x2f0, 0x2e0, 0x210, 0x320 }, { 0x22c, 0x220, 0x200, 0x25c },
    { 0x230, 0x224, 0x200, 0x260 }, { 0x384, 0x370, 0x210, 0x3b4 }, { 0x22c, 0x220, 0x200, 0x25c },
};
static const uint8_t *boss_live(int *k)
{
    for (*k = 0; *k < 7; ++*k) {
        const uint8_t *b = g_gobj.pool[GP_BOSS1 + *k].live[0];
        if (b) return b;
    }
    return 0;
}

/* YSF_004bc890 (AL): the first live boss plays what it was asked to, and to its end; none: 1 */
uint8_t yboss_done(void)
{
    int k;
    const uint8_t *b = boss_live(&k);
    if (!b) return 1;
    if (F(const uint32_t, b, s_boss[k].cur) != F(const uint32_t, b, s_boss[k].want)) return 0;
    return b[s_boss[k].flags] & 1u;
}

/* YSF_004bc950 (AL): it has arrived (its reach 0); none: 1 */
uint8_t yboss_still(void)
{
    int k;
    const uint8_t *b = boss_live(&k);
    return !b || F(const float, b, s_boss[k].reach) == 0.0f;
}

/* YSF_004bca00 (ESI d, n): the boss of the map: d[0] 0: made if there is none, put at d[1..3]; else the command d for the live one */
void yboss_cmd(const int32_t *d, uint32_t n)
{
    static const struct { const char *dir; uint8_t k; } maps[] = {
        { "s_20\\s_2099\\", 0 }, { "s_36\\s_3699\\", 1 }, { "s_25\\s_2599\\", 2 }, { "s_45\\s_4599\\", 3 }, { "s_55\\s_5699\\", 4 },
        { "s_61\\s_6199\\", 4 }, { "s_62\\s_6299\\", 5 }, { "s_62\\s_6298\\", 6 },
    };
    static const uint16_t queue[7] = { 0x228, 0, 0, 0x228, 0x22c, 0x380, 0x228 };
    const char *dir = here_dir();
    uint32_t i = 0;
    while (crt_stricmp(dir, maps[i].dir))
        if (++i == sizeof maps / sizeof *maps) return;
    int k = maps[i].k;
    const int again = k == 6;
    if (again && !*G.boss4_on) k = 5;
    uint8_t *b = g_gobj.pool[GP_BOSS1 + k].live[0];
    if (d[0]) {
        if (!b) return;
        if (k == 1) yboss2_cmd(d, (yboss2 *)b, n);
        else if (k == 2) yboss3_cmd(d, (yboss3 *)b, n);
        else boss_script_cmd((wg_bqueue *)(void *)(b + queue[k]), d, n, (gobj *)(void *)b);
        return;
    }
    if (!b) {
        void *o = pool_alloc(&g_gobj.pool[GP_BOSS1 + k], 0);
        switch (k) {
        case 0: yboss1_setup((yboss1 *)(void *)(b = o ? yobj2_new(o) : 0)); break;
        case 1: b = o ? yboss2_new(o) : 0; yboss2_setup((yboss2 *)(void *)b); break;
        case 2: b = o ? yboss3_new(o) : 0; yboss3_setup((yboss3 *)(void *)b); break;
        case 3: b = o ? yboss4_new(o) : 0; yboss4_setup((yboss4 *)(void *)b); break;
        case 4: b = o ? yboss5_new(o) : 0; yboss5_setup((yboss5 *)(void *)b); break;
        case 5:
            if (again) K.b7_init2(b = o ? yboss7_new(o) : 0);
            else K.b7_init(b = o ? yboss7_new(o) : 0);
            break;
        default: b = o ? yboss8_new(o) : 0; yboss8_setup((yboss8 *)(void *)b); break;
        }
    }
    memcpy(b + 0x50, d + 1, 12);
    if (k == 5) {
        memcpy(b + 0x584, d + 1, 12);
        memcpy(b + 0x4b8, d + 1, 12);
    }
}

/* pool_alloc (gobj.c) serves the bosses' pools: YSF_004bcf20, YSF_004bd020, YSF_004bd120, YSF_004bd220, YSF_004bd320, YSF_004bd420, YSF_004bd520;
 * pool_alloc / pool_free the text window's: YSF_004be430, YSF_004be530 */
/* YSF_004bceb0 (stdcall): a layer of every sky */
void ysky_layer(uint32_t a, uint32_t b, float c, float d, float e, float f, float g, float h)
{
    const gpool *p = &g_gobj.pool[GP_SKYBOX];
    const uint32_t n = p->n;
    void **live = p->live;
    for (uint32_t i = 0; i < n; i++) K.sky_layer(a, b, live[i], c, d, e, f, g, h);
}

static void let_go(gscr *s)
{
    gobj *w = s->wnd;
    if (gobj_cls(w) == WND_DIALOG) ((rdialog *)(void *)w)->dismiss = 1;
    if (gobj_cls(w) == WND_TEXT) ((rwndtext *)(void *)w)->dismiss = 1;
    s->wnd = 0;
}

/* YSF_004bd630 (ESI; Ys VI wnd_drop) */
void ywnd_drop(gscr *s) { if (s->wnd) let_go(s); }

static void take_input(rdialog *d)
{
    if (d->input == 1) return;
    d->input = 1;
    d->t_open = *G.ms;
}

/* YSF_004bd680 (ECX s; 4; Ys VI wnd_text): a line in the text window: the speaker's name and face by its kind */
void ywnd_text(gscr *s, int32_t sid, int32_t expr, const char *name, const char *text)
{
    if (s->wnd && gobj_cls(s->wnd) == WND_DIALOG) {
        ((rdialog *)(void *)s->wnd)->dismiss = 1;
        s->wnd = 0;
    }
    if (!s->wnd) {
        s->wnd = g_gobj.pool[GP_WNDTEXT].live[0];
        if (!s->wnd) {
            void *o = pool_alloc(&g_gobj.pool[GP_WNDTEXT], 0);
            s->wnd = o ? (gobj *)(void *)wndtext_new(o) : 0;
            wndtext_init((rwndtext *)(void *)s->wnd);
        }
        if (s->lock == -1) yscr_lock(s, 0);
    }
    rwndtext *w = (rwndtext *)(void *)s->wnd;
    s->wnd_wait = 0;
    int32_t kind = 0;
    if (sid) {
        const gplayer *a = who(sid);
        if (a) kind = F(const int32_t, a, 0x164);
        else if ((uint32_t)(sid - 1) > 0xa4u) return;
        else kind = sid;
        if (!name) name = (const char *)*g_gobj.actor_kinds + ((uint32_t)kind << 9) + 0x10;
    }
    if (!text) text = "";                                             /* .rdata 0x555baa */
    int32_t face = -1;
    if (kind && expr != -1) {
        if (kind == 0x4a || kind == 0x50 || kind == 0x52) face = kind - 0x18;
        else if (kind - 0x56 <= 0x3b) face = kind - 0x56;
    }
    w->expr = kind ? expr : -1;
    w->face = face;
    ywndtext_set(text, name, w);
}

/* YSF_004bd850 (ESI; AL; Ys VI wnd_wait): the script's wait on its window; none: an advance press (its last argument -99: without a sound) */
uint8_t ywnd_wait(gscr *s)
{
    gobj *w = s->wnd;
    if (!w) {
        if (!(F(const uint32_t, G.in_slots + 0x34 * *G.in_idx, 0x24) & 0x12000u)) return 0;
        if (s->args[15] != 0xffffff9du) gs_play(0, 0x400);
        return 1;
    }
    if (gobj_cls(w) == WND_DIALOG) {
        rdialog *d = (rdialog *)(void *)w;
        if (!s->wnd_wait) {
            s->wnd_wait = 1;
            take_input(d);
        }
        return d->closing;
    }
    if (gobj_cls(w) != WND_TEXT) return 1;
    rwndtext *t = (rwndtext *)(void *)w;
    if (!s->wnd_wait) {
        s->wnd_wait = 1;
        t->wait = 1;
    }
    return t->done;
}

/* YSF_004bd920 (ESI; AL; Ys VI scr_wnd_opening): its window still fades in */
uint8_t ywnd_opening(const gscr *s)
{
    const gobj *w = s->wnd;
    if (!w) return 0;
    if (gobj_cls(w) == WND_DIALOG) return !(((const rdialog *)(const void *)w)->fade >= 1.0f);
    if (gobj_cls(w) == WND_TEXT) return !(((const rwndtext *)(const void *)w)->fade >= 1.0f);
    return 1;
}

/* YSF_004bd9e0 (ECX window, EDX id; AL): that sound does not play */
uint8_t yse_idle(int32_t window, int32_t id)
{
    if (!*G.play_effect || !*G.banks) return 1;
    return (uint8_t)(~ybank_busy((const gs_bank *)(const void *)(*G.banks + 0x74 * id), window) & 1);
}

/* the script's window let go and a new dialog its window; lock 0 when it holds none */
static void dialog_open(gscr *s)
{
    if (s->wnd) let_go(s);
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0);
    s->wnd = o ? (gobj *)(void *)dialog_new(o) : 0;
    if (s->lock == -1) yscr_lock(s, 0);
}

/* YSF_004bda10 (ESI s; at, icon, text; Ys VI scr_msg) */
void yscr_msg(gscr *s, const float *at, int32_t icon, const char *text)
{
    dialog_open(s);
    s->wnd_wait = 0;
    dialog_msg((rdialog *)(void *)s->wnd, at, icon, text);
}

/* YSF_004bdb00 (ECX ops; s, n, e; Ys VI wnd_dialog): a dialog at (x, y) with its message and (n - 3) / 2 choices (text, label) */
void ywnd_dialog(gscr *s, const uint32_t *ops, uint32_t n, const uint32_t *e)
{
    dialog_open(s);
    rdialog *d = (rdialog *)(void *)s->wnd;
    s->wnd_wait = 0;
    const float y = f32(fild_u32(ops[1])), x = f32(fild_u32(ops[0]));
    const float at[2] = { x, y };
    dialog_setup(d, at, (const char *)xso_ptr(s->file, e, (int32_t)ops[2]), 1);
    const uint32_t *p = ops + 3;
    for (uint32_t i = (n - 3) >> 1; i; i--, p += 2) {
        const char *label = (const char *)xso_ptr(s->file, e, (int32_t)p[1]);
        dialog_entry(d, (const char *)xso_ptr(s->file, e, (int32_t)p[0]), label);
    }
    dialog_layout(d);
}

/* YSF_004bdce0 (ESI; Ys VI scr_ask): the prompt */
void yscr_ask(gscr *s)
{
    dialog_open(s);
    const float at[2] = { 320.0f, 176.0f };                           /* .rdata 0x562cc0, 0x56306c */
    s->wnd_wait = 0;
    dialog_setup((rdialog *)(void *)s->wnd, at, "\\p", 1);
}

/* YSF_004bdde0 (EAX s, EDI text; Ys VI wnd_msg): a dialog's message (none: as it is), laid out in the middle, taking input */
void ywnd_msg(gscr *s, const char *text)
{
    if (gobj_cls(s->wnd) != WND_DIALOG) return;
    rdialog *d = (rdialog *)(void *)s->wnd;
    if (text) strcpy((char *)d + 0x160, text);
    dialog_layout(d);
    d->x = 320.0f;
    d->y = f32((480.0 - (long double)d->h) * 0.5);                     /* .rdata 0x562cb8, 0x562ca0 */
    take_input(d);
}

/* YSF_004bdeb0 (ESI name; at): an event picture; the epilogue's (v_200 ..) are read aloud, five of them kept longer for it */
void ypic_new(const char *name, const uint32_t *at)
{
    static const struct { char id[4]; const char *voice; int32_t hold; } say[] = {
        { "200", "vo_12001", 400 }, { "201", "vo_12002", 0 },   { "202", "vo_12003", 525 }, { "203", "vo_12004", 0 },
        { "204", "vo_12005", 500 }, { "205", "vo_12006", 500 }, { "300", "vo_12007", 0 },   { "301", "vo_12008", 0 },
        { "302", "vo_12009", 600 }, { "303", "vo_12010", 200 }, { "304", "vo_12011", 0 },   { "305", "vo_12012", 100 },
        { "306", "vo_12013", 0 },   { "307", "vo_12014", 0 },   { "308", "vo_12015", 200 }, { "309", "vo_12016", 0 },
        { "310", "vo_12017", 0 },
    };
    *G.pic_hold = 0;
    if (name[0] == 'v' && name[1] == '_')
        for (uint32_t i = 0; i < sizeof say / sizeof *say; i++) {
            if (strncmp(name + 2, say[i].id, 3)) continue;
            yvoice_say(say[i].voice, 0x400);
            if (say[i].hold && *G.voice_vol && *G.voice_on) *G.pic_hold = say[i].hold;
            break;
        }
    if (pic_find(name)) return;
    void *x = xx_make();
    if (!x) return;
    struct { uint32_t at[2]; char name[0x50]; } s;
    memset(&s, 0, sizeof s);
    memcpy(s.at, at, 8);
    strcpy(s.name, name);
    K.pic_setup(&s, x);
}

/* YSF_004be340 (ESI name, EDI to; frames, a, b): the picture moves there in so many frames (v_110: as long as it is read) */
void ypic_move(const char *name, const uint32_t *to, int32_t frames, uint32_t a, uint32_t b)
{
    void *x = pic_find(name);
    if (!x) return;
    F(uint32_t, x, 0x1e4) = a;
    F(uint32_t, x, 0x1dc) = b;
    memcpy((uint8_t *)x + 0x1c4, (uint8_t *)x + 0x160, 8);
    memcpy((uint8_t *)x + 0x1cc, to, 8);
    F(float, x, 0x1d4) = 0.0f;
    F(float, x, 0x1d8) = 1.0f;
    if (!strncmp(name, "v_110", 5) && *G.voice_vol && *G.voice_on) frames += 0x785;
    if (frames) F(float, x, 0x1d8) = f32(1.0L / (long double)frames);
}

/* YSF_004be3f0 (EAX name, ESI c; Ys VI sx_colors) */
void ypic_colors(const char *name, const uint32_t *c)
{
    void *x = pic_find(name);
    if (x) memcpy((uint8_t *)x + 0x1e8, c, 16);
}
