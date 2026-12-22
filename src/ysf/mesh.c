/* ysf/mesh.c — see ysf/mesh.h. x87: floats 24-bit, each retail `fstp dword` a volatile store (xf32). */
#include "ysf/mesh.h"
#include <stdio.h>
#include <string.h>
#include <d3dx9.h>
#include "gactmove.h"
#include "gcache.h"
#include "gcast.h"
#include "gdamage.h"
#include "geffect.h"
#include "gmodel.h"
#include "gpopup.h"
#include "gregion.h"
#include "gres.h"
#include "gscr_env.h"
#include "gscr_scene.h"
#include "gscr_xx.h"
#include "gshadow.h"
#include "mbcs.h"
#include "ranimstep.h"
#include "rlocus.h"
#include "rterror.h"
#include "rview.h"
#include "ysf/gstats.h"
#include "ysf/hud.h"

ymesh_refs g_ymesh;

#define F(T, o, off) (*(T *)(void *)((uint8_t *)(o) + (off)))
static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* YSF_004b3ca0 (Ys VI 0x48ee40): the member at +0x160 made: its animation controller */
void *ymesh_part_ctor(uint8_t *part)
{
    anim_ctl_new((struct ranim_ctl *)(void *)(part + 0x180));
    return part;
}

/* YSF_004b3d10: ... unmade */
void ymesh_part_dtor(uint8_t *part)
{
    anim_ctl_reset((ranim_ctl *)(void *)(part + 0x180));
}

/* YSF_004b3d60 (Ys VI 0x48eee0): GoMesh's destructor: the model released, the three collision holders freed twice (by hand, then as members in
 * reverse), the member at +0x160 */
void ymesh_dtor(gobj *m)
{
    uint8_t *b = (uint8_t *)m;
    m->vt = g_gscr_scene.vt_mesh;
    void *model = F(void *, m, 0x1e0);
    if (model) {
        rc_release(model, 1);
        F(void *, m, 0x1e0) = 0;
    }
    cpart_free((cpart *)(void *)(b + 0x420));
    cpart_free((cpart *)(void *)(b + 0x434));
    cpart_free((cpart *)(void *)(b + 0x448));
    cpart_free((cpart *)(void *)(b + 0x448));
    cpart_free((cpart *)(void *)(b + 0x434));
    cpart_free((cpart *)(void *)(b + 0x420));
    ymesh_part_dtor(b + 0x160);
    m->vt = g_fxnew.vt_base;
}

/* YSF_004b3c80 */
gobj *ymesh_delete(gobj *m, int32_t f)
{
    ymesh_dtor(m);
    if (f & 1) pool_free(&g_gobj.pool[GP_MESH], m);
    return m;
}

static _Noreturn void setup_fail(int line, const char *what)
{
    static char msg[300];
    rt_format(msg, 0x12c, *g_rc.hr, what, 0);
    rt_throw(line, ".\\object\\go_mesh.cpp", msg);
}

/* YSF_004b3e40 (Ys VI 0x48f1c0, gwnddemo.c mesh_setup, which see): the same but the flags are read — 0x20 / 0x40 / 0x80 / 0x200: the immunities
 * +0xF4 / +0xF8 / +0xFC / +0x100 1.0, 0x400: +0x10E — and the hit volume's fields lie 8 bytes later (+0xE4 / +0xE8, +0x108) */
void ymesh_setup(uint8_t *m, const float *rot, const char *model, const float *pos, const float *scale, uint32_t flags, uint32_t type,
                 int32_t a, const char *b, const char *c, const char *d)
{
    gmeshobj *gm = (gmeshobj *)(void *)m;
    gm->collides = 1;
    if (!F(rmesh_ctx *, m, 0x1e0)) {
        char *name = (char *)m + 0x20c;
        strcpy(name, model);
        rmesh_ctx *ctx = (rmesh_ctx *)(void *)mdl_get(name, 15, 2);
        F(rmesh_ctx *, m, 0x1e0) = ctx;
        if (!ctx) setup_fail(39, name);
        if (type < 2) mdl_mats_flag((void *)ctx);
        m[0x2bf] = 1;
        const rmaterial *mat = ctx->materials;
        const uint32_t n = ctx->nmat;
        if (mat && n) {
            for (uint32_t i = 0; i < n; i++) {
                const rmaterial *t = &mat[i];
                if (1.0f > t->alpha || (t->mode & 0x80) || ((t->mode & 0x1000) && (t->tf & 0xff000000u) != 0xff000000u) ||
                    F(const int32_t, ctx, 0x7c) == 11) {
                    m[0x2bf] = 0;
                    break;
                }
            }
            for (uint32_t i = 0; i < n; i++)
                if (ctx->materials[i].flags & 0x40) *g_ymesh.wind_on = 1;
        }
    }
    F(uint32_t, m, 0x1e4) = type;
    D3DXMATRIX s, r, sr;
    D3DXMatrixScaling(&s, scale[0], scale[1], scale[2]);
    D3DXMatrixRotationYawPitchRoll(&r, rot[1], rot[0], rot[2]);
    D3DXMatrixMultiply(&sr, &s, &r);
    memcpy(&gm->pre, &sr, 64);
    D3DXMatrixTranslation((D3DXMATRIX *)&gm->xform, pos[0], pos[1], pos[2]);
    memcpy(m + 0x1e8, pos, 12);
    memcpy(m + 0x1f4, rot, 12);
    memcpy(m + 0x200, scale, 12);
    F(int32_t, m, 0xcc) = 10;
    F(uint8_t *, m, 0xd0) = m + 0x3a0;
    rmesh_ctx *ctx = F(rmesh_ctx *, m, 0x1e0);
    const int32_t kind = F(const int32_t, ctx, 0x7c);
    F(int32_t, m, 0x404) = kind ? kind : 11;
    F(int32_t, m, 0x108) = 1;
    if (type == 1) {
        F(float, m, 0xe4) = 999.0f;
        F(float, m, 0xe8) = 999.0f;
    } else {
        F(float, m, 0xe4) = 0.0f;
        F(float, m, 0xe8) = 0.0f;
        F(float, m, 0xd8) = 0.0f;
        F(float, m, 0xd4) = 0.0f;
    }
    char dir[264];
    strcpy(dir, model);
    unsigned char *sl = mbcs_rchr((const unsigned char *)dir, '\\');
    if (sl) sl[1] = 0;
    F(int32_t, m, 0x2d4) = a;
    if (b) strcpy((char *)m + 0x25c, b);
    if (c) {
        strcpy((char *)m + 0x27c, c);
        if (m[0x27c] && F(int32_t, m, 0x2d4) == 0) F(int32_t, m, 0x2d4) = 1;
    }
    if (d) strcpy((char *)m + 0x29c, d);
    char path[264 + 0x54];                    /* retail's is 264 bytes (the model's names: 80 each) */
    const char *z = (const char *)ctx + 0xbc;
    if (*z) {
        sprintf(path, "%s%s.z", dir, z);
        if (col_load((cpart *)(void *)(m + 0x448), path, (void *)2) < 0) setup_fail(140, path);
        gm->cast_c = 1;
    }
    z = (const char *)ctx + 0x10c;
    if (*z) {
        sprintf(path, "%s%s.z", dir, z);
        if (col_load((cpart *)(void *)(m + 0x434), path, (void *)2) >= 0) {
            *g_map_z = 1;
            gm->cast_b = 1;
        }
    }
    z = (const char *)ctx + 0x15c;
    if (*z) {
        sprintf(path, "%s%s.z", dir, z);
        if (col_load((cpart *)(void *)(m + 0x420), path, (void *)2) >= 0) gm->cast_a = 1;
    }
    F(float, m, 0x384) = 1.0f;
    F(float, m, 0x388) = 1.0f;
    F(int32_t, m, 0x380) = 0;
    m[0x2c4] = 1;
    ranim_ctl *ctl = (ranim_ctl *)(void *)(m + 0x2e0);
    anim_ctl_init(ctl, ctx, (uint32_t)(ctx->nseqs != 0) | 4u);
    anim_set(ctl, F(int32_t, m, 0x380), 0, 0, 0xffffffffu);
    anim_ctl_pose(ctl, &gm->xform, &gm->pre);
    if (flags & 0x20) F(float, m, 0xf4) = 1.0f;
    if (flags & 0x40) F(float, m, 0xf8) = 1.0f;
    if (flags & 0x80) F(float, m, 0xfc) = 1.0f;
    if (flags & 0x200) F(float, m, 0x100) = 1.0f;
    if (flags & 0x400) m[0x10e] = 1;
    mesh_xform(gm);
}

/* the position of the model's node name; 0: none */
static int node_at(gmeshobj *m, const char *name, float *at)
{
    const uint8_t *n = (const uint8_t *)model_node(F(void *, m, 0x1e0), name);
    if (!n) return 0;
    memcpy(at, n + 0x70, 12);
    return 1;
}

static void node_effect(gmeshobj *m, const char *name, int32_t id, float str, float str_rush)
{
    static const float rot[3] = { 0.0f, 0.0f, 0.0f };                  /* .rdata 0x5582d4 .. */
    static const float one[3] = { 1.0f, 1.0f, 1.0f };
    float at[3];
    if (!node_at(m, name, at)) return;
    F(float, m, 0xe4) = *g_yhud.rush ? str_rush : str;
    fx_spawn(id, at, rot, one, 0, 1, (const uint8_t *)m + 0xd4, 0.0f, 1.0f, 2, 0, 0xff);   /* inlined at 0x4b48f6, 0x4b4a54, 0x4b4be8 */
}

/* 0x4b484a: its flags' effects (+0x414), its strength (+0xE4) set before each: bit 0 0x79 at the node f_0002, bit 3 0x7D there, bit 4 0x7E at
 * each of f_0003, 5, 7, 9, 11 */
void ymesh_effects(gmeshobj *m)
{
    static const char *const names[5] = { "f_0003", "f_0005", "f_0007", "f_0009", "f_0011" };
    if (F(uint8_t, m, 0x414) & 1) node_effect(m, "f_0002", 0x79, 195.0f, 185.0f);
    if (F(uint8_t, m, 0x414) & 8) node_effect(m, "f_0002", 0x7d, 230.0f, 220.0f);
    if (F(uint8_t, m, 0x414) & 0x10)
        for (int k = 0; k < 5; k++) node_effect(m, names[k], 0x7e, 230.0f, 220.0f);
}

/* the shadow of a thing at `from` on the ground under it (100 down), itself put at 0.3 of its height above the ground's mirror */
static void ground_shadow(const float *from)
{
    static const float down[3] = { 0.0f, -100.0f, 0.0f };
    gray r;
    ray_init(&r, from, down);
    if (!ray_cast_c(&r)) return;
    const float h = r.hit[1];
    const long double d = (long double)from[1] - h;
    const float low = xf32(from[1] - d);
    const float at[3] = { from[0], xf32(d * 0x1.333334p-2 + low), from[2] };   /* .rdata 0x563840 (double)0.3f */
    shadow_put(3, 0x99000000u, at, 1.0f, h, 0, g_rview.up, 0);          /* 0x4b4f46: inlined, its decal, then its blob */
}

/* 0x4b4dcb: its flags' shadows: bit 0 a blob 2.2 wide under the node f_0002, bit 1 one under itself, bit 2 four in a row 9 apart */
void ymesh_shadows(gmeshobj *m)
{
    float at[3];
    if ((F(uint8_t, m, 0x414) & 1) && node_at(m, "f_0002", at)) {
        static const float down[3] = { 0.0f, -100.0f, 0.0f };
        gray r;
        ray_init(&r, at, down);
        if (ray_cast_c(&r)) shadow_put(3, 0x99000000u, at, 0x1.19999ap+1f, r.hit[1], 1, g_rview.up, 0);
    }
    const float *pos = &m->xform._41;
    if (F(uint8_t, m, 0x414) & 2) ground_shadow(pos);
    if (F(uint8_t, m, 0x414) & 4)
        for (int32_t i = 0; i < 4; i++) {
            const float p[3] = { xf32((long double)i * 9.0 + pos[0]), pos[1], pos[2] };
            ground_shadow(p);
        }
}

/* YSF_004b5fd0 (Ys VI: in 0x490e60, gscr_env.c cam_lerp_back): the subject point eased back at rate a frame */
void ycams_back(float rate, int32_t linear)
{
    gcams *m = g_genv.cams;
    m->w_rate = rate;
    m->w_target = 0.0f;
    memcpy(m->lerp_b, m->subj, 12);
    m->w_linear = linear;
    if (rate == 1.0f) m->reset = 1;
}

/* YSF_004b60a0 (Ys VI 0x490b30, gmisc.c): GoScript's constructor */
void *yscript_new(void *o)
{
    const uint32_t n = ++*g_ymesh.script_seq;
    gobase_init(o, 0x10, (n & 0xffffffu) | 0x10000000u);
    ((gobj *)o)->vt = g_ymesh.vt_script;
    memset((uint8_t *)o + 0x160, 0, 0xac);
    F(int32_t, o, 0x200) = -1;
    return o;
}

void ypopup_set(void *o, const char *s, uint32_t rgb, float scale) { popup_set(o, 0, s, rgb, scale); }
void yparticle_hit0(void *o, int32_t a) { particle_hit(o, a, 0, 0); }
