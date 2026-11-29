/* gboss8s.c — GoBoss8 (the Ark): set-up, constructor / destructors, draw, script command. See gboss8s.h. x87: each retail
 * `fstp dword` forced (xf32); the double constants (20 / 35 / 55 / 25 / 15: qwords 0x52fbd8 0x5316e8 0x5330c0 0x52dd18
 * 0x52bf50, exact) added in extended precision; every compare as retail orders it. The /GS cookies and SEH frames are not
 * ported. */
#include "gboss8s.h"
#include <string.h>
#include <d3dx9math.h>
#include "crt_stdio.h"
#include "gactnew.h"
#include "gboss1.h"
#include "gcache.h"
#include "geffect.h"
#include "genemy_d.h"
#include "gmodel.h"
#include "gobj.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gupdate.h"
#include "gxxnew.h"
#include "rdevice.h"
#include "rmesh.h"
#include "rstate.h"
#include "rterror.h"
#include "rxform.h"
#include "sysapi.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define F32(p, off) (*(float *)(void *)((uint8_t *)(p) + (off)))

static uint32_t s_seq;
static int32_t s_fx_on[3], s_5a133c, s_5a1340, s_5a1348[60], s_diff, s_load_code;
static float s_fx_mtx[3][16], s_fx_s3[3][3], s_vs23[4];
bs8s_refs g_bs8s = { &s_seq, s_fx_on, &s_5a133c, &s_5a1340, s_5a1348, &s_fx_mtx[0][0], &s_fx_s3[0][0], &s_diff, &s_load_code,
                     s_vs23, 0 };

/* .rdata 0x533100: the 34 models (data\enemy\boss8\%s) */
static const char *const s_models[BS8_NPARTS] = {
    "boss8.ymo", "boss8p_b.ymo", "boss8p_r.ymo", "boss8p_g.ymo", "boss8r_b.ymo", "boss8r_r.ymo", "boss8r_g.ymo",
    "boss8_opt00.ymo", "boss8_opt00.ymo", "boss8_opt00.ymo", "boss8_opt00.ymo",
    "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo",
    "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo",
    "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo",
    "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8_opt01.ymo", "boss8.ymo" };
/* .rdata 0x532e78: each part's GoXx +0xEC..+0xF8 (float bits; part 33's run past the table into 0x533088..: the RTTI
 * locator 0x54c614 and the vtable's three slots, denormals copied as they are — quirk) */
RETAIL_STATIC(0x532e78, const uint32_t, s_part_k, [BS8_NPARTS * 4]) = {
    0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0, 0x3f800000u, 0x3f800000u, 0x3f800000u,
    0x3f800000u, 0, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0, 0x3f800000u,
    0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u,
    0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0, 0, 0, 0x3f800000u,
    0, 0, 0, 0x3f800000u, 0x54c614u, 0x426bf0u, 0x48b070u, 0x48ce10u,
};
/* .data 0x5680b0: the parts 11..32's places (in pairs), then 7..10's (0x5681b8) */
RETAIL_STATIC(0x5680b0, const float, s_part_at, [26 * 3]) = {
    45.0f, 22.5f, -7.0f, 47.0f, 13.5f, 9.0f, -31.0f, 4.5f, -37.0f, -31.0f, -4.5f, -27.0f, 9.0f, -9.0f, 45.0f, 31.0f, -13.5f,
    -27.0f, 45.0f, -13.5f, -9.0f, 33.0f, -18.0f, 37.0f, 41.0f, -18.0f, 3.0f, -9.0f, -18.0f, 45.0f, -45.0f, -22.5f, 9.0f,
    -33.0f, -27.0f, 27.0f, 33.0f, -27.0f, 29.0f, -45.0f, -31.5f, -9.0f, 43.0f, -31.5f, -3.0f, 13.0f, -45.0f, 45.0f, -3.0f,
    -49.5f, 41.0f, -45.0f, -58.5f, 9.0f, 3.0f, -63.0f, 41.0f, -41.0f, -63.0f, -3.0f, -27.0f, -63.0f, -33.0f, 37.0f, -72.0f,
    -33.0f, 10.0f, 40.0f, 0.0f, -10.0f, 40.0f, 0.0f, 0.0f, 40.0f, 10.0f, 0.0f, 40.0f, -10.0f };
RETAIL_STATIC(0x5330b4, const int32_t, s_orb_fx, [3]) = { 95, 96, 97 };
RETAIL_STATIC(0x533098, const uint16_t, s_sounds, [13]) = { 140, 141, 136, 137, 144, 143, 145, 146, 148, 138, 139, 142, 147 };
static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f };   /* .rdata 0x537390 */
static const float s_ones3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537380 */

/* the CRT's `eh vector destructor iterator' (0x4fb2c2) over the controllers: the last first */
static void ctls_free_c(ranim_ctl *first, uint32_t stride, int32_t n)
{
    for (int32_t i = n - 1; i >= 0; i--) anim_ctl_reset((ranim_ctl *)(void *)((uint8_t *)first + stride * (uint32_t)i));
}
static void queue_c(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss) { boss_script_cmd(q, d, n, boss); }
static void anim_init_c(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl) { anim_ctl_init(c, ctx, fl); }
bs8s_calls g_bs8s_calls = { mdl_get, anim_init_c, fx_spawn, rc_release, ctls_free_c, ctls_free_c, boss8s_dtor, queue_c };

static pstats *xstats(gxx *x) { return (pstats *)(void *)((uint8_t *)x + 0xd4); }   /* a part's stats copy */
/* a GoXx (pool 16, 0x260: 0x403680 + 0x4a12e0; retail's catch, 0x403a60, cannot run) */
static gxx *xx_make(void)
{
    void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return slot ? xx_new(slot) : 0;
}

/* FUN_00487e70 (SEH, /GS; the script layer's 0x4967a0 after the constructor 0x48b0f0): its 34 models ("data\enemy\boss8\%s",
 * .rdata 0x533100: 0x4e7f80(path, 1, 2); none: RuntimeError at line 288 of ".\object\go_boss8.cpp", the status 0x5e64cc and
 * the name), the first 11's materials flagged (0x4e6870); +0x1FB0 1; its stats (0x446af0(8)); per part: +0x2AA0 0, +0x2908
 * / +0x2990 / +0x2A18 / +0x2BEC 0, the alpha +0x2B28 1; the ring's angles 0 (0 × 2π / 3), 2π/3, 4π/3 (.rdata 0x5327a8,
 * 0x5330d0); a few counters 0 (and 0x5a133c / 0x5a1340, 0x5a1348.. 60 dwords, the orbs' effects 0x5a1330..); 0.1 × 4 at
 * +0x3090; per 22: +0x2C9C 10 / 1000 / 3000 (0..7 / ..15 / ..21), +0x2CF4 0, +0x2F5C 0.01; each controller (motion 13 slots,
 * 0x4e8b10) at motion 0 (0x4e8650); its contacts; the volumes as GoBoss5's (coll 0x88 / mask 3, the body's points − 1 more
 * new[]'d, chained, each a sphere of the point's +0x20); the 34 parts: a GoXx sub 16 (boss 7, part k, 1 volume, r 1 / 0 for
 * 4..6 / 0.5 for 7..10) with its stats, +0x134 1, its volume r (+0xA8 / +0x110), the boss's stats into part_stats[k], an id
 * (++0x5a1320), live, +0xEC.. from .rdata 0x532e78; all but the orbs 1..3: DEF 999, part HP / max 0, not live; STR: 0 / 33
 * + 20, 4 − 20, 5 − 25, 6 − 15 (4..6 each + 55 on Normal and up), 7..10 − 20, 11..32 − 25; the orbs: DEF − 35 (orb_def) and
 * part max HP = HP = the boss's HP; the boss's HP / max = the orbs' sum; the orbs' three effects (95 96 97: zero place / turn,
 * scale (1, 1, 1) at 0x5a1438) tied to the matrices 0x5a1c20.. (0x4283c0), each the orb's place, scaled fx_scale (1); the
 * parts' places from .data 0x5680b0; its 13 sounds preloaded (.rdata 0x533098) */
void boss8s_setup(bs8_boss *o)
{
    char path[264], msg[300];
    for (uint32_t i = 0; i < BS8_NPARTS; i++) {
        crt_sprintf(path, "data\\enemy\\boss8\\%s", s_models[i]);
        rmesh_ctx *c = (rmesh_ctx *)(void *)g_bs8s_calls.model(path, 1, 2);
        o->ctx[i] = c;
        if (!c) {
            rt_format(msg, 300, *g_bs8s.load_code, s_models[i], 0);
            rt_throw(288, ".\\object\\go_boss8.cpp", msg);             /* (0x4c4420 + _CxxThrowException) */
        }
        if (i < 11) mdl_mats_flag((mdl_ctx *)(void *)c);
    }
    o->one_1fb0 = 1.0f;
    stats_by_kind(8, &o->stats);
    for (int k = 0; k < BS8_NPARTS; k++) {
        o->i_2aa0[k] = 0;
        o->f_2908[k] = 0.0f;
        o->ang[k] = 0.0f;
        o->f_2a18[k] = 0.0f;
        o->alpha[k] = 1.0f;
        o->glow[k] = 0.0f;
    }
    *g_bs8s.g_5a1340 = 0;
    *g_bs8s.g_5a133c = 0;
    o->ang[1] = xf32(0.0L * 0x1.921fb6p+2 / 3.0);                     /* fldz; fmul qword 0x52c0a0; fdiv qword 0x52ddc0 */
    o->ang[2] = 0x1.0c1524p+1f;                                       /* .rdata 0x5327a8 */
    o->ang[3] = 0x1.0c1524p+2f;                                       /* .rdata 0x5330d0 */
    o->i_2900 = 1;
    o->i_2904 = 0;
    o->f_1fbc = 0.0f;
    o->state = 0;
    o->i_28f4 = 0;
    for (int i = 0; i < 60; i++) g_bs8s.g_5a1348[i] = 0;
    for (int j = 0; j < 3; j++) g_bs8s.fx_on[j] = 0;
    for (int i = 0; i < 8; i++) o->f_3010[i] = 0.0f;
    for (int i = 0; i < 4; i++) o->f_3090[i] = 0x1.99999ap-4f;      /* .rdata 0x530fa0 */
    for (uint32_t i = 0; i < 22; i++) {
        o->f_2cf4[i] = 0.0f;
        o->f_2f5c[i] = 0x1.47ae14p-7f;                                /* .rdata 0x52fe50 */
        o->f_2c9c[i] = i < 8 ? 10.0f : i < 16 ? 1000.0f : 3000.0f;   /* .rdata 0x52ec60 0x5330cc 0x5330c8 */
    }
    o->i_2c74 = 0;
    o->i_2c78 = 0;
    for (int i = 0; i < 4; i++) o->f_2c7c[i] = 0.0f;
    for (int k = 0; k < BS8_NPARTS; k++) {
        o->act[k] = 0;
        g_bs8s_calls.anim_init(&o->ctl[k], o->ctx[k], 13);
        anim_set(&o->ctl[k], o->act[k], 0, 0, (uint32_t)-1);
    }
    o->ncontact = 10;
    o->contacts = o->contact;
    const uint32_t n = o->ctx[0]->npts;
    o->nvol = n;
    o->coll.flags = 0x88;
    o->coll.mask = 3;
    if (n > 1) {
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);   /* (mul; seto: −1 on overflow) 0x4f5c68 */
        o->vols = v;
        memset(v, 0, (o->nvol - 1) * 44u);
        o->coll.next = o->vols;
        for (uint32_t i = 0; i < o->nvol - 2; i++) o->vols[i].next = &o->vols[i + 1];
        const ranim_pt *pt = o->ctx[0]->pts;
        for (gcoll *c = &o->coll; c; c = c->next, pt++) {            /* (retail tests &coll for NULL first) */
            c->flags = o->coll.flags;
            c->mask = o->coll.mask;
            c->cyl = 0;
            c->r = pt->on;                                            /* the point's +0x20 */
        }
    }
    gxx_atk_spec s = { 7, 0, 0.5f, 0, 0 };                            /* .rdata 0x52c64c */
    for (uint32_t k = 0; k < BS8_NPARTS; k++) {
        s.one = (int32_t)k;
        s.nvol = 1;
        s.quiet = 0;
        if (k <= 3 || k == 33) s.r = 1.0f;
        else if (k <= 6) s.r = 0.0f;
        else if (k <= 10) s.r = 0.5f;
        else s.r = 1.0f;                                              /* 11..32 */
        gxx *x = xx_make();
        o->parts[k] = x;
        xx_attack_setup(x, &s);                                       /* (retail: no NULL test — a full pool crashes) */
        memcpy(xstats(o->parts[k]), &o->stats, 0x34);
        F32(o->parts[k], 0x134) = 1.0f;
        F32(o->parts[k], 0xa8) = s.r;
        F32(o->parts[k], 0x110) = s.r;
        memcpy(&o->part_stats[k], &o->stats, 0x34);
        o->part_id[k] = (++*g_bs8s.seq & 0xffffffu) | 0x8000000u;
        o->live[k] = 1;
        memcpy((uint8_t *)o->parts[k] + 0xec, &s_part_k[4 * k], 16);  /* (fld / fstp dword: the bits kept) */
        if (k < 1 || k > 3) {                                         /* 0, 33, 4..6, 7..10, 11..32 */
            o->parts[k]->def = 999.0f;                                /* .rdata 0x52fbec */
            o->part_stats[k].max_hp = 0.0f;
            o->part_stats[k].hp = 0.0f;
            ((gobj *)(void *)o->parts[k])->flags &= ~0x80u;
            o->live[k] = 0;
        }
        gxx *x2 = o->parts[k];
        if (k == 0 || k == 33) F32(x2, 0xdc) = xf32((long double)F32(x2, 0xdc) + 20.0);   /* qword 0x52fbd8 */
        if (k >= 1 && k <= 3) {
            x2->def = xf32((long double)x2->def - 35.0);              /* qword 0x5316e8 */
            o->orb_def[k - 1] = x2->def;
            const float hp = o->stats.hp;
            o->part_stats[k].max_hp = hp;
            o->part_stats[k].hp = hp;
        } else if (k >= 4 && k <= 6) {
            static const double dn[3] = { 20.0, 25.0, 15.0 };         /* 20 (the one on the stack), qwords 0x52dd18 0x52bf50 */
            F32(x2, 0xdc) = xf32((long double)F32(x2, 0xdc) - dn[k - 4]);
            if (*g_bs8s.diff > 0) F32(x2, 0xdc) = xf32((long double)F32(x2, 0xdc) + 55.0);   /* qword 0x5330c0 */
        } else {
            if (k - 7u <= 3u) F32(x2, 0xdc) = xf32((long double)F32(x2, 0xdc) - 20.0);
            if (k - 11u <= 21u) F32(x2, 0xdc) = xf32((long double)F32(x2, 0xdc) - 25.0);
        }
    }
    o->stats.hp = 0.0f;
    o->stats.max_hp = 0.0f;
    for (int j = 1; j <= 3; j++) {
        o->stats.hp = xf32((long double)o->part_stats[j].hp + o->stats.hp);
        o->stats.max_hp = xf32((long double)o->part_stats[j].max_hp + o->stats.max_hp);
    }
    for (int j = 0; j < 3; j++) {
        float *sc = &g_bs8s.fx_s3[3 * j], *m = &g_bs8s.fx_mtx[16 * j];
        memcpy(sc, s_ones3, 12);
        o->fx_scale[j] = 1.0f;
        if (!g_bs8s.fx_on[j]) {
            float pos[3], rot[3];
            memcpy(pos, s_zero3, 12);
            memcpy(rot, s_zero3, 12);
            void *fx = g_bs8s_calls.fx_spawn(s_orb_fx[j], pos, rot, sc, 0, 1, &o->stats, 0.0f, 1.0f, -1, 0, -1);
            g_bs8s.fx_on[j] = (int32_t)(uintptr_t)fx;
            if (fx) {
                float at[3], r2[3];
                memcpy(r2, s_zero3, 12);
                memcpy(at, s_zero3, 12);
                fx_attach(fx, m, at, r2, sc, 1);
                *((uint8_t *)fx + 0x1cc) = 1;
            }
        }
        if (g_bs8s.fx_on[j]) {
            const float f = o->fx_scale[j];
            D3DXMatrixScaling((D3DXMATRIX *)(void *)m, f, f, f);
            const uint8_t *orb = (const uint8_t *)o->parts[j + 1];
            memcpy(&m[12], orb + 0x50, 12);
        }
    }
    for (int t = 0; t < 11; t++) {
        memcpy((uint8_t *)o->parts[11 + 2 * t] + 0x50, &s_part_at[6 * t], 12);
        memcpy((uint8_t *)o->parts[12 + 2 * t] + 0x50, &s_part_at[6 * t + 3], 12);
    }
    for (int t = 0; t < 4; t++) memcpy((uint8_t *)o->parts[7 + t] + 0x50, &s_part_at[66 + 3 * t], 12);
    for (uint32_t j = 0; j < 13; j++) fx_preload(s_sounds[j]);
}

/* FUN_0048b090 (SEH: the CRT's `eh vector constructor iterator' 0x4fb1ed): the members' 34 controllers (+0x910: the boss's
 * +0xA70, 0xA0 apart: 0x4e8ae0) */
void *boss8s_parts_new(void *m)
{
    for (int i = 0; i < BS8_NPARTS; i++) anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x910 + 0xa0 * i));
    return m;
}

/* FUN_00487c90 (SEH): the members' destructor — their controllers' (0x4e85a0 through 0x46f600, the last first). Only the
 * constructor's unwinding reaches it; the destructor 0x487cf0 inlines it */
void boss8s_parts_dtor(void *m)
{
    g_bs8s_calls.parts_ctls_free((ranim_ctl *)(void *)((uint8_t *)m + 0x910), 0xa0, BS8_NPARTS);
}

/* FUN_0048b0f0 (SEH: the members' unwinding): GoBase class 8, id (++0x5a1320 & 0xFFFFFF) | 0x08000000; GoBoss8's vtable; the
 * members (+0x160: 0x48b090); then +0x160..+0x30BF zeroed (the controllers included) */
bs8_boss *boss8s_new(void *o)
{
    uint8_t *b = o;
    const uint32_t id = ++*g_bs8s.seq;
    gobase_init(o, 8, (id & 0xffffffu) | 0x8000000u);
    ((gobj *)o)->vt = g_bs8s.vt;
    boss8s_parts_new(b + 0x160);
    memset(b + 0x160, 0, 0x2f60);
    return o;
}

/* FUN_00487cf0 (SEH): GoBoss8's vtable; its 34 models dropped (0x4dc450(ctx[i], 1): no test, rc_release skips 0); each part
 * let go (its hold − 1, dead, not live); the controllers' destructors (0x4e85a0, the last first); GoBase's vtable. (Unlike
 * GoBoss4 / 5 it never frees its volumes' new[] block, nor touches the orbs' effects.) */
void boss8s_dtor(bs8_boss *o)
{
    ((gobj *)o)->vt = g_bs8s.vt;
    for (int i = 0; i < BS8_NPARTS; i++) g_bs8s_calls.release(o->ctx[i], 1);   /* (retail tests &ctx for NULL first) */
    for (int k = 0; k < BS8_NPARTS; k++) {
        gobj *x = (gobj *)(void *)o->parts[k];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    g_bs8s_calls.ctls_free(&o->ctl[0], 0xa0, BS8_NPARTS);
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* .rdata 0x52f810 */
}

/* FUN_0048b070: the destructor 0x487cf0; flags bit 0: freed to its pool (0x559e58, the free 0x487df0) */
gobj *boss8s_delete(gobj *o, int32_t flags)
{
    g_bs8s_calls.dtor((bs8_boss *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_BOSS8], o);
    return o;
}

/* FUN_0048af40 (cdecl; the update's draw record): the flash (+0x1FB8) as c23 (0x4d8fc0) while non-zero (NaN counts) — the
 * flag kept in its second argument's low byte; parts 0..32 (not 33): a glow (+0x2BEC, non-zero incl. NaN) into vs c23 (×4 at
 * 0x569918) first; the pose (0x4e8a00: its matrix, the identity), the alpha, the tree (0x4e4ee0: flags 0x100, 0x300 with
 * DP3Bump; no morph); after a glow c23 0. c23 0 at the end when flashing. Returns the flag */
uint8_t boss8s_draw(drawrec *r, bs8_boss *o)
{
    (void)r;
    uint8_t fl = 0;
    if (!(0.0f == o->flash)) {                                        /* fcom 44h; jnp */
        fl = 1;
        rs_upload_glow(o->flash);
    }
    const uint32_t tf = *g_dp3bump ? 0x300u : 0x100u;
    for (int i = 0; i < BS8_NPARTS - 1; i++) {
        if (!(0.0f == o->glow[i])) {                                  /* fcomp 44h; jnp */
            for (int j = 0; j < 4; j++) g_bs8s.vs23[j] = o->glow[i];
            IDirect3DDevice9_SetVertexShaderConstantF(g_rd->dev, 23, g_bs8s.vs23, 1);
        }
        anim_ctl_pose(&o->ctl[i], &o->mtx[i], (const D3DMATRIX *)(const void *)g_identity);
        o->ctx[i]->alpha = o->alpha[i];
        rs_draw_tree_morphed(o->ctx[i], tf, 0);
        if (!(0.0f == o->glow[i])) rs_upload_glow(0.0f);
    }
    if (fl) rs_upload_glow(0.0f);
    return fl;
}

/* FUN_00495b30: a script command for it — its queue at +0x20D4 (0x48d520(d, n, the boss)) */
void boss8s_cmd(bs8_boss *o, const int32_t *d, uint32_t n)
{
    g_bs8s_calls.queue(&o->queue, d, n, (gobj *)(void *)o);
}
