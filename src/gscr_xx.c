/* gscr_xx.c — the GoXx objects and effects the event scripts make. See gscr_xx.h. x87: each retail `fstp dword` forced
 * (xf32), the float copies retail moves through fld / fstp plain copies; float → int through __ftol2_sse (crt_ftol). Every
 * `new` is the pool's alloc + the constructor; retail's catches (the pool's free 0x403a60) cannot run: the constructors cannot
 * throw here (as gxxnew.c's). Blocks from g_sys.new_arr (rhost: retail's CRT new[]; its operator new 0x4f5c68 is a jmp to
 * the scalar one). D3DX math: the system DLL's (CLAUDE.md). */
#include "gscr_xx.h"
#ifdef DE_GAME_YSF
#include "gactnew.h"
#include "gmodel.h"
#include "gres.h"
#include "ranim.h"
#include "sysapi.h"
gscr_xx_refs g_gscr_xx;
#endif
#include "fild.h"
#include <stdio.h>
#include <string.h>
#include <d3dx9math.h>
#include "crt.h"
#include "gactdraw.h"
#include "gactnew.h"
#include "gai.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gobj.h"
#include "gscr_actor.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "rhud.h"
#include "sysapi.h"

#ifndef DE_GAME_YSF   /* Felghana: only model_node so far (the rest with xx1 / xx2) */
static uint32_t s_mirror_tex;
gscr_xx_refs g_gscr_xx = { &s_mirror_tex };

/* PORT-DEBT(scrxx-calls, stub, 0x4e7f80): the floor shadow's model (0x4e7f80) and the mirror's render target (0x4b9e00: its
 * D3D texture and surface) are not made — the port's own build gets none (the target fails as retail's does without a
 * device) */
static uint32_t no_model(const char *path, int32_t a, int32_t b) { return 0; }
static int32_t no_target(void *t, int32_t w, int32_t h, float a, float b, float c, float d) { return (int32_t)0x80004005; }
gscr_xx_calls g_gscr_xx_calls = { banner_setup, fx_spawn, fx_spawn, xx_sprite_setup, chan_init, no_model, no_target };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */

static gxx *xx_make(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);                 /* 0x403680 */
    return o ? xx_new(o) : 0;
}

/* FUN_004914a0 (stdcall): a banner (a GoXx, 0x4b7180) of the image "data\image\<name>.dds" (.rdata 0x533648; sprintf into the
 * spec's 0x58 bytes, hold and alt zeroed after it), hold 0, alt 0 */
void xx_banner_by_name(const char *name)
{
    gxx *x = xx_make();
    if (!x) return;
    gxx_banner_spec s;
    memset(&s, 0, sizeof s);
    char t[512];
    const int n = snprintf(t, sizeof t, "data\\image\\%s.dds", name);
    memcpy((char *)&s, t, (size_t)n + 1 < sizeof s ? (size_t)n + 1 : sizeof s);   /* (retail's sprintf runs on past 0x58) */
    s.hold = 0;
    s.alt = 0;
    g_gscr_xx_calls.bn_setup(x, &s);
}

/* FUN_00426dc0 (thiscall on a GoEffect): its move from ab[0..2] to ab[3..5] at rate, t 0 */
void fx_move_set(geffect *fx, float rate, const float *ab)
{
    fx->rate = rate;
    fx->t = 0.0f;
    memcpy(fx->a, ab, 12);
    memcpy(fx->b, ab + 3, 12);
}

/* FUN_00491190 (stdcall): effect id at ab[0..2] (still, scale × 3, `under` 0); over frames above 1 (unsigned) it moves to
 * ab[3..5] at 1 / frames a frame (0x426dc0) */
void *fx_moving(int32_t id, float scale, uint32_t frames, const float *ab)
{
    float sc[3] = { scale, scale, scale }, rot[3];
    memcpy(rot, s_zero3, 12);
    void *fx = g_gscr_xx_calls.mv_fx(id, ab, rot, sc, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
    if (fx && frames > 1u) fx_move_set(fx, xf32(1.0L / fild_u32(frames)), ab);
    return fx;
}

/* FUN_00491240 (stdcall): effect id at pos (still, scale × 3, `under` 0) */
void *fx_at(int32_t id, const float *pos, float scale)
{
    float sc[3] = { scale, scale, scale }, rot[3];
    memcpy(rot, s_zero3, 12);
    return g_gscr_xx_calls.at_fx(id, pos, rot, sc, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
}

#endif
/* FUN_004e67d0 / YSF_00525970 (thiscall on a model): its node (0x170 bytes, gxx_model.frames [frame]) named name (+0x140, strcmp); NULL: none */
void *model_node(void *model, const char *name)
{
    const gxx_model *md = model;
    const uint32_t n = (uint32_t)md->frame;
    uint8_t *nodes = md->frames;
    for (uint32_t i = 0; i < n; i++)
        if (!strcmp((const char *)nodes + 0x170 * i + 0x140, name)) return nodes + 0x170 * i;
    return 0;
}

/* FUN_0048eda0 (Felghana: inlined; thiscall on a GoMesh): its model's node named name (0x4e67d0) — its matrix (+0x40); NULL: none */
void *mesh_node(void *mesh, const char *name)
{
    uint8_t *n = model_node(((gxx_mesh *)mesh)->model, name);
    return n ? n + 0x40 : 0;
}

/* FUN_004a3810 / YSF_004eb340 (thiscall): sub 7 — the spec's 0x3C bytes; at the mesh's node (0x43eba0, 0x48eda0) its position the node's
 * matrix × at (D3DXVec3Transform); its quad (new[] 0x70) and channel (new 0x108, zeroed); a channel without a motion table
 * (always): its init from the actor's .aso (0x4042c0), its script state zeroed (+0xA0, 0x60 bytes), no stop mark, the motion
 * (0x402930), frame and archive set, its quad built (0x4025b0: skew 1, white, scale 1) */
void xx_sprite_setup(gxx *x, const gxx_sprite7 *s)
{
    gxx_sprite7 *d = (gxx_sprite7 *)(void *)&x->u;
    x->sub = 7;
    g_fxnew.xx_live[7]++;
    memcpy(d, s, 0x3c);
    gxx_mesh *m = mesh_find(s->mesh);
    if (m) {
        const D3DXMATRIX *nm = mesh_node(m, s->node);
        if (nm) {
            D3DXVECTOR4 o;
            D3DXVec3Transform(&o, (const D3DXVECTOR3 *)(const void *)s->at, nm);
            x->pos[0] = o.x;
            x->pos[1] = o.y;
            x->pos[2] = o.z;
        }
    }
    d->verts = g_sys.new_arr(0x70);
    gchan *c = g_sys.new_arr(0x108);                                  /* operator new (0x4f5c68 jmps to it) */
    if (c) memset(c, 0, 0x108);
    d->chan = c;
    if (c->tab) return;
#ifdef DE_GAME_YSF
    chan_init(c, d->aso);
#else
    g_gscr_xx_calls.sp_chan(c, d->aso);
#endif
    memset(&d->chan->mark, 0, 0x60);
    d->chan->stop = -1;
    chan_set(d->chan, d->mot);
    d->chan->frame = d->frame;
    d->chan->ani = d->ani;
    chan_quad(d->chan, d->verts, 1.0f, 0xffffffffu, 0, 0, 1.0f);
}
#ifndef DE_GAME_YSF

/* FUN_00495730 (stdcall): the actor sid's sprite frozen at a mesh's node — a GoXx (0x4a12e0) set up as sub 7 (0x4a3810) from a
 * spec: the actor's position through the node's inverse (D3DXMatrixInverse, D3DXVec3Transform; no mesh / node: 0), its yaw,
 * its channel's .aso, archive, motion and frame, spr_y, +0x394, unk_408, ground_y, shadow_size, the names */
void xx_node_sprite(int32_t sid, const char *mesh, const char *node)
{
    const gplayer *a = actor_by_sid(sid);
    if (!a) return;
    gxx *x = xx_make();
    if (!x) return;
    gxx_sprite7 s;
    memset(&s, 0, sizeof s);
    s.yaw = a->yaw;
    gxx_mesh *m = mesh_find(mesh);
    if (m) {
        const D3DXMATRIX *nm = mesh_node(m, node);
        if (nm) {
            D3DXMATRIX inv;
            D3DXVECTOR4 o;
            D3DXMatrixInverse(&inv, 0, nm);
            D3DXVec3Transform(&o, (const D3DXVECTOR3 *)(const void *)a->pos, &inv);
            s.at[0] = o.x;
            s.at[1] = o.y;
            s.at[2] = o.z;
        }
    }
    s.base = a->unk_408;
    s.ani = a->spr.ani;
    memcpy(&s.aso, a->spr.unk_5c, 4);                                 /* GoActor +0x8CC */
    s.ground = a->ground_y;
    s.mot = a->spr.id;
    s.shadow = a->shadow_size;
    s.spr_y = a->spr_y;
    s.frame = a->spr.frame;
    memcpy(&s.unk_184, a->unk_394, 4);
    s.mesh = mesh;
    s.node = node;
    g_gscr_xx_calls.nd_setup(x, &s);
}

#else
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static gxx *xx_make(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);                 /* 0x403680 */
    return o ? xx_new(o) : 0;
}
#endif
/* FUN_004a88f0 / YSF_004e5830 (cdecl): item `item` dropped at `at` 0.3 up (qword 0x5311d8; a float) — a GoXx (0x4a12e0) set up as sub 1
 * (0x4a8250): its icon (0x578940), mode 0x14641, white, no slot, kind 2 (water: bits | 0x28), size 0.9, end 210 */
void xx_item_drop(int32_t item, int32_t water, const float *at)
{
    gxx_item_spec s;
    memset(&s, 0, sizeof s);
    s.size = 0x1.cccccc0000000p-1f;                                   /* .rdata 0x52fe90 */
    s.mode = 0x14641;
    s.color = 0xffffffffu;
    s.slot = -1;
    gxx *x = xx_make();
    if (!x) return;
    s.id = (uint32_t)item;
    s.tex = g_hud.icons[item];
    s.kind = 2;
    if (water) s.bits |= 0x28;
    s.end = 210.0f;                                                   /* .rdata 0x534c48 */
    s.pos[0] = at[0];
    s.pos[1] = xf32((long double)at[1] + 0x1.3333340000000p-2);       /* .rdata 0x5311d8 */
    s.pos[2] = at[2];
    xx_item_setup(x, &s);
}

/* FUN_004a1730 / YSF_004ea5f0 (thiscall): sub 5, a flare — following the spec's object (its position) or the spec's point, frames, the
 * occlusion test; the object's position and velocity from the spec */
void xx_flare_setup(gxx *x, const gxx_flare_spec *s)
{
    gxx_flare *f = &x->u.flare;
    x->sub = 5;
    g_fxnew.xx_live[5]++;
    f->follow = s->follow;
    const float *p = s->follow ? s->follow->pos : s->pos;
    memcpy(f->follow_pos, p, 12);
    f->frames = s->frames;
    f->test_occlusion = s->occl;
    memcpy(x->pos, s->pos, 12);
    memcpy(x->vel, s->vel, 12);
}

/* FUN_004a1f90 / YSF_004ef170 (thiscall): sub 24 — 11 dwords from the spec; yaw = atan2(p[6] − p[2], p[4] − p[0]) (_CIatan2; each a float)
 * + π (qword 0x5311f8) */
void xx_s24_setup(gxx *x, const float *spec)
{
    gxx_s24 *d = (gxx_s24 *)(void *)&x->u;
    x->sub = 24;
    g_fxnew.xx_live[24]++;
    memcpy(d->p, spec, 0x2c);
    const float dy = xf32((long double)d->p[6] - d->p[2]);
    const float dx = xf32((long double)d->p[4] - d->p[0]);
    const float a = xf32(crt_atan2(dy, dx));
    d->yaw = xf32((long double)a + 0x1.921fb60000000p+1);
}

/* FUN_004a1ff0 / YSF_004ef340 (thiscall): sub 25, the floor shadow — its model "…10_yukakage.ymo" (.rdata 0x534a58; 0x4e7f80(15, 2)), scale
 * 1, the mesh's name kept (strcpy); at the mesh (0x43eba0) its position */
void xx_shade_setup(gxx *x, const char *mesh)
{
    gxx_shade25 *d = (gxx_shade25 *)(void *)&x->u;
    x->sub = 25;
    g_fxnew.xx_live[25]++;
#ifdef DE_GAME_YSF
    const uint32_t mdl = (uint32_t)(uintptr_t)mdl_get("data\\map\\mapobj\\10_yukakage\\10_yukakage.ymo", 15, 2);
#else
    const uint32_t mdl = g_gscr_xx_calls.s25_model("data\\map\\mapobj\\10_yukakage\\10_yukakage.ymo", 15, 2);
#endif
    d->scale = 1.0f;
    d->model = mdl;
    strcpy(d->mesh, mesh);
    const gxx_mesh *m = mesh_find(d->mesh);
    if (m) memcpy(x->pos, m->pos, 12);
}

/* FUN_004a4070 / YSF_004ee970 (thiscall): sub 22, a climb — 44 bytes from the spec; rate 0.05 (qword 0x52fea0) / |b − a| (each a float;
 * 0x403940); the angle and the yaw from degrees (truncated, 0x446eb0) */
void xx_climb_setup(gxx *x, const float *spec)
{
    gxx_climb *c = &x->u.climb;
    x->sub = 22;
    g_fxnew.xx_live[22]++;
    memcpy(c->at, spec, 0x2c);
    float v[3];
    v[0] = xf32((long double)c->b[0] - c->a[0]);
    v[1] = xf32((long double)c->b[1] - c->a[1]);
    v[2] = xf32((long double)c->b[2] - c->a[2]);
    c->rate = xf32(0x1.99999a0000000p-5 / (long double)vec3_length(v));
    c->angle = xf32(ang_from_deg(crt_ftol(c->angle)));
    c->yaw = xf32(ang_from_deg(crt_ftol(c->yaw)));
}

/* FUN_004a7a30 / YSF_004ef540 (thiscall): sub 26, the mirror — its height −100 (.rdata 0x5315a0) until drawn; its render target (+0x160,
 * 0x4b9e00: 64 × 64, 2.5, 2.5, 0.01, 128); made: its texture → 0x5e6190; EAX the target's HRESULT */
int32_t xx_mirror_setup(gxx *x)
{
    gxx_mirror *mr = &x->u.mirror;
    x->sub = 26;
    g_fxnew.xx_live[26]++;
    mr->h = -100.0f;
#ifdef DE_GAME_YSF
    const int32_t r = mirror_target(mr, 64, 64, 2.5f, 2.5f, 0x1.47ae14p-7f, 128.0f);
#else
    const int32_t r = g_gscr_xx_calls.s26_target(&x->u, 64, 64, 2.5f, 2.5f, 0x1.47ae14p-7f, 128.0f);   /* .rdata 0x530cb8,
                                                                                                      * 0x52fe50, 0x52da70 */
#endif
    if (r >= 0) *g_gscr_xx.mirror_tex = (uint32_t)(uintptr_t)mr->tex;
    return r;
}

/* FUN_00497860 / YSF_004bde60 (cdecl): the newest live GoXx (pool 16, from the end) of sub 8 whose file is name (_stricmp); NULL: none */
gxx *pic_find(const char *name)
{
    const gpool *p = &g_gobj.pool[GP_XX];
    void *const *live = p->live;
    for (int32_t i = (int32_t)p->n - 1; i >= 0; i--) {
        gxx *x = live[i];
        if (x->sub == 8 && !crt_stricmp(x->u.pic.file, name)) return x;
    }
    return 0;
}

#ifndef DE_GAME_YSF
/* FUN_004978e0 (stdcall): the picture moved from where it is to `to` (2 floats) over frames (s 0, rate 1 / frames, a float;
 * 0: 1), linear or eased; +0x1DC v1dc */
void pic_move(const char *name, const float *to, int32_t frames, int32_t linear, uint32_t v1dc)
{
    gxx *x = pic_find(name);
    if (!x) return;
    gxx_pic *p = &x->u.pic;
    p->linear = linear;
    memcpy(p->unk_1dc, &v1dc, 4);
    p->from[0] = p->x;
    p->from[1] = p->y;
    p->to[0] = to[0];
    p->s = 0.0f;
    p->to[1] = to[1];
    p->rate = 1.0f;
    if (frames) p->rate = xf32(1.0L / fild_u32(frames));
}

/* FUN_004979a0 (stdcall): the picture's record order */
void pic_order(const char *name, uint32_t order)
{
    gxx *x = pic_find(name);
    if (x) x->u.pic.order = order;
}
#endif
