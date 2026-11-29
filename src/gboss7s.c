/* gboss7s.c — GoBoss7 (Galba-Roa): its life cycle and draw. See gboss7s.h. x87: each retail `fstp dword` forced (xf32); the
 * qword constants are hex doubles (their .rdata VA beside), dword ones floats; every compare as retail orders it. The /GS
 * cookie checks and the SEH unwinding are not ported (the members' destructor 0x4820e0 only runs from it). */
#include "gboss7s.h"
#include <stdio.h>
#include <string.h>
#include "gactnew.h"
#include "gboss1.h"
#include "gcache.h"
#include "geffect.h"
#include "gmath.h"
#include "gmodel.h"
#include "gobj.h"
#include "gres.h"
#include "gscr_scene.h"
#include "gxxnew.h"
#include "ranim.h"
#include "rmesh.h"
#include "rstate.h"
#include "rterror.h"
#include "rxform.h"
#include "sysapi.h"
#include "retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

static uint32_t s_seq, s_mirror_tex;
static int32_t s_load_code, s_difficulty;
static const char *const s_models[3] = { "data\\enemy\\boss7\\boss7.ymo", "data\\enemy\\boss7\\s\\boss7_s.ymo",
                                         "data\\enemy\\boss7\\boss7_l.ymo" };   /* .rdata 0x5329b4 0x5329d0 0x5329f0 */
RETAIL_STATIC(0x53295c, const uint16_t, s_sounds, [15]) = { 101, 107, 121, 122, 105, 123, 124, 106, 107, 125, 126, 104, 127,
                                                            102, 103 };
RETAIL_STATIC(0x53299c, const float, s_dif_k, [3]) = { 0x1.99999ap-4f, 0x1.dddddep-4f, 0x1.111112p-3f };   /* 0.1, 0.11666667,
                                                                       * 0.13333334 */
bs7s_refs g_bs7s = { &s_seq, &s_mirror_tex, &s_load_code, &s_difficulty, 0, s_models };

static void queue_c(wg_bqueue *q, const int32_t *d, uint32_t n, gobj *boss) { boss_script_cmd(q, d, n, boss); }
bs7s_calls g_bs7s_calls = { mdl_get, rc_tex_load, anim_ctl_init, ribbon_init, mirror_target, boss7s_dtor, rc_release, mirror_release,
                            mirror_release, anim_ctl_reset, anim_ctl_reset, queue_c };

/* FUN_00482310 (SEH, /GS; the script layer's 0x4967a0 after the constructor 0x482bd0): its three models (0x4e7f80(path, 1,
 * 2); none: RuntimeError at line 202 of ".\yoshi\go_boss7.cpp", the status 0x5e64cc and the path), each one's materials
 * flagged (0x4e6870); alpha 1, alpha2 0; its stats (0x446af0(6)); +0x370 0, +0x380 .rdata 0x53299c[difficulty], +0x394 /
 * the phase 0, the angle and its goal 3π/2 (.rdata 0x5315e0, fst twice), its step π/160 (.rdata 0x532998), dir = (fcos, 0,
 * fsin) of it (the thunks 0x481dc0 / 0x481db0 inlined: the float's fcos / fsin, each kept a float); the 200 ones, +0x78C 4
 * (.rdata 0x532888), +0x3C0 (0, 5, 10), +0x3CC (0, 2, −13); motion 0 (0x4e8b10(ctx[0], 13), 0x4e8650(act, 0, 0, −1));
 * +0x2FC 1; its contacts; its volumes: coll (0x88, mask 3) and the model's points − 1 more (new[] zeroed, chained), each with
 * coll's flags and mask, a sphere, the point's +0x20 its radius (+ 1.2 — qword 0x531690 — on volumes 50, 61, 62, 69, 70);
 * the 6 parts (GoXx sub 16 boss 6, one i, r 0.5: nvol 1, 9, 9, 8, 8, 8; 1..3 quiet) with its stats, atk_add 1, all but 4 / 5
 * DEF 999 (.rdata 0x52fbec), part 3's +0xDC + 20 (qword 0x52fbd8); the three ribbons (new[] with the count cookie; 0x4baf60,
 * then 0x4bafc0(13, 18, −1)); the 16 flame textures (0x4de640(…, 25, 1, 2, 0, 1)); the mirror's 512 × 512 target (its
 * texture → 0x5e6190); its 15 sounds preloaded (.rdata 0x53295c) */
void boss7s_setup(bs7s_boss *o)
{
    for (uint32_t i = 0; i < 3; i++) {
        rmesh_ctx *c = (rmesh_ctx *)(void *)g_bs7s_calls.model(g_bs7s.models[i], 1, 2);   /* (0x48236c, depth 0x5e0) */
        o->ctx[i] = c;
        if (!c) {
            char msg[300];
            rt_format(msg, 300, *g_bs7s.load_code, g_bs7s.models[i], 0);
            rt_throw(202, ".\\yoshi\\go_boss7.cpp", msg);             /* (0x4c4420 + _CxxThrowException) */
        }
        mdl_mats_flag((mdl_ctx *)(void *)c);                          /* (0x482380, depth 0x5d4) */
    }
    o->alpha = 1.0f;
    o->alpha2 = 0.0f;
    stats_by_kind(6, &o->stats);                                      /* (0x4823a7, depth 0x5dc) */
    o->i_370 = 0;
    o->f_380 = s_dif_k[*g_bs7s.difficulty];
    o->i_394 = 0;
    o->phase = 0;
    o->ang_to = 0x1.2d97c8p+2f;                                       /* .rdata 0x5315e0: 3π/2 */
    o->ang = 0x1.2d97c8p+2f;
    o->ang_step = 0x1.41b2f8p-6f;                                     /* .rdata 0x532998: π/160 */
    o->dir[0] = xf32(x87_fcos(0x1.2d97c8p+2f));                       /* (0x4823f6 → 0x481dc0) */
    o->dir[1] = 0.0f;
    o->dir[2] = xf32(x87_fsin(o->ang));                               /* (0x482413 → 0x481db0) */
    for (int i = 0; i < 200; i++) o->ones[i] = 1.0f;                  /* (rep stosd 0x3F800000) */
    o->f_78c = 4.0f;
    o->v_3c0[0] = 0.0f;
    o->v_3c0[1] = 5.0f;                                               /* .rdata 0x5312dc */
    o->v_3c0[2] = 10.0f;                                              /* .rdata 0x52ec60 */
    o->v_3cc[0] = 0.0f;
    o->v_3cc[1] = 2.0f;                                               /* .rdata 0x52eb18 */
    o->v_3cc[2] = -13.0f;                                             /* .rdata 0x532994 */
    o->act = 0;
    g_bs7s_calls.anim_init(&o->ctl, o->ctx[0], 13);
    anim_set(&o->ctl, o->act, 0, 0, (uint32_t)-1);                    /* (0x4824d3, depth 0x5e4) */
    o->f_2fc = 1.0f;
    o->ncontact = 10;
    o->contacts = o->contact;
    o->coll.flags = 0x88;
    o->coll.mask = 3;
    const uint32_t n = o->ctx[0]->npts;
    o->nvol = n;
    if (n > 1) {
        const uint64_t bytes = (uint64_t)(n - 1) * 44u;
        gcoll *v = g_sys.new_arr(bytes >> 32 ? 0xffffffffu : (uint32_t)bytes);   /* (mul; seto: −1 on overflow) 0x48253a →
                                                                       * 0x4f5c68 (depth 0x5d8) */
        o->vols = v;
        memset(v, 0, (o->nvol - 1) * 44u);
        o->coll.next = o->vols;
        for (uint32_t i = 0; i < o->nvol - 2; i++) o->vols[i].next = &o->vols[i + 1];
        const ranim_pt *pt = o->ctx[0]->pts;
        uint32_t k = 0;
        for (gcoll *c = &o->coll; c; c = c->next, pt++, k++) {        /* (retail tests &coll for NULL first) */
            c->flags = o->coll.flags;
            c->mask = o->coll.mask;
            c->cyl = 0;
            const float r = pt->on;                                   /* the point's +0x20 (fstp / fld a temporary) */
            if (k == 50 || k == 61 || k == 62 || k == 69 || k == 70)
                c->r = xf32((long double)r + 0x1.333334p+0);          /* qword 0x531690: (double)1.2f */
            else
                c->r = r;
        }
    }
    gxx_atk_spec s = { 6, 0, 0.5f, 0, 0 };                            /* .rdata 0x52c64c */
    for (uint32_t i = 0; i < 6; i++) {
        s.one = (int32_t)i;
        s.nvol = 1;
        s.quiet = 1;
        if (i == 1 || i == 2) s.nvol = 9;
        else if (i == 3) s.nvol = 8;
        else if (i == 4 || i == 5) { s.nvol = 8; s.quiet = 0; }
        else if (i == 0) s.quiet = 0;
        void *slot = pool_alloc(&g_gobj.pool[GP_XX], 0x260);          /* 0x403680 (0x482737, depth 0x5d8; retail's catch,
                                                                       * 0x403a60, cannot run) */
        gxx *x = slot ? xx_new(slot) : 0;                             /* (0x482751, depth 0x5d4) */
        o->parts[i] = x;
        xx_attack_setup(x, &s);                                       /* (0x482773, depth 0x5d8; retail: no NULL test) */
        memcpy((uint8_t *)o->parts[i] + 0xd4, &o->stats, 0x34);
        o->parts[i]->atk_add = 1.0f;
        if (i != 4 && i != 5) o->parts[i]->def = 999.0f;              /* .rdata 0x52fbec */
        if (i == 3) {
            float *f = (float *)(void *)((uint8_t *)o->parts[3] + 0xdc);
            *f = xf32((long double)*f + 20.0);                        /* qword 0x52fbd8 */
        }
    }
    uint32_t *a = g_sys.new_arr(0x40);                                /* 0x4827ef → 0x4f5c68 (depth 0x5d8) */
    rfx_ribbon *rb = 0;
    if (a) {
        a[0] = 3;                                                     /* new[]'s count cookie */
        rb = (rfx_ribbon *)(void *)(a + 1);
        for (int k = 0; k < 3; k++) ribbon_new(&rb[k]);               /* (the eh vector constructor iterator 0x4fb1ed:
                                                                       * 0x482822, depth 0x5e8) */
    }
    o->ribbons = rb;
    for (uint32_t k = 0; k < 3; k++) g_bs7s_calls.rib_init(&o->ribbons[k], 13, 18, -1);
    for (uint32_t i = 0; i < 16; i++) {
        char name[80];
        sprintf(name, "data\\image\\flame\\flame%03d.dds", i);         /* (0x482871 _sprintf, CRT) */
        o->tex[i] = g_bs7s_calls.tex_load(name, 25, 1, 2, NULL, 1);             /* (0x482888, depth 0x5f8) */
    }
    if (g_bs7s_calls.target(&o->mirror, 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f) >= 0)   /* .rdata 0x52ce58, 0x52fe50,
                                                                                              * 0x52da70 */
        *g_bs7s.mirror_tex = (uint32_t)(uintptr_t)o->mirror.tex;
    for (uint32_t j = 0; j < 15; j++) fx_preload(s_sounds[j]);       /* (0x4828f8, depth 0x5d8) */
}

/* FUN_00482b80 (SEH): the members' constructor — their controller (+0x90: the boss's +0x1F0, 0x4e8ae0) */
void *boss7s_parts_new(void *m)
{
    anim_ctl_new((struct ranim_ctl *)(void *)((uint8_t *)m + 0x90));
    return m;
}

/* FUN_004820e0 (SEH): the members' destructor — their controller's (0x4e85a0). Only the constructor's / destructor's
 * unwinding reaches it */
void boss7s_parts_dtor(void *m)
{
    g_bs7s_calls.parts_ctl_free((ranim_ctl *)(void *)((uint8_t *)m + 0x90));
}

/* FUN_00482bd0 (SEH: the members' unwinding): GoBase class 7, id (++0x5a1300 & 0xFFFFFF) | 0x07000000; GoBoss7's vtable; the
 * members (+0x160: 0x482b80, the controller); the mirror's texture and surfaces (+0x840..+0x84F) 0; then +0x160..+0x7FF
 * zeroed (the controller included) */
bs7s_boss *boss7s_new(void *o)
{
    uint8_t *b = o;
    const uint32_t id = ++*g_bs7s.seq;
    gobase_init(o, 7, (id & 0xffffffu) | 0x7000000u);                 /* (0x482c12) */
    ((gobj *)o)->vt = g_bs7s.vt;
    boss7s_parts_new(b + 0x160);                                      /* (0x482c2b) */
    memset(b + 0x840, 0, 16);
    memset(b + 0x160, 0, 0x6a0);
    return o;
}

/* FUN_00482130 (SEH): GoBoss7's vtable; the volumes freed (delete[]); the ribbons destroyed (0x4baf80 each, last first, by
 * new[]'s count cookie) and freed; its three models dropped (0x4dc450(ctx[i], 1): no test, rc_release skips 0); the 16
 * textures dropped (list 0); each part let go (its hold − 1, dead, not live); the mirror released twice (0x4b9cc0: the call
 * and the member's destructor); the controller's destructor (0x4e85a0); GoBase's vtable */
void boss7s_dtor(bs7s_boss *o)
{
    ((gobj *)o)->vt = g_bs7s.vt;
    if (o->vols) {
        g_sys.delete_arr(o->vols);                                    /* 0x482178 → 0x4f5e66 (depth 0x2c) */
        o->vols = 0;
    }
    if (o->ribbons) {
        uint32_t *a = (uint32_t *)(void *)o->ribbons - 1;
        for (int32_t k = (int32_t)a[0]; --k >= 0;) ribbon_free(&o->ribbons[k]);   /* (the eh vector destructor iterator
                                                                       * 0x4fb2c2: 0x48219f, depth 0x38) */
        g_sys.delete_arr(a);                                          /* 0x4821a5 → 0x4f5e66 (depth 0x2c) */
        o->ribbons = 0;
    }
    for (int i = 0; i < 3; i++) g_bs7s_calls.release(o->ctx[i], 1);  /* (retail tests &ctx for NULL first) */
    for (int i = 0; i < 16; i++)
        if (o->tex[i]) g_bs7s_calls.release(o->tex[i], 0);
    for (int k = 0; k < 6; k++) {
        gobj *x = (gobj *)(void *)o->parts[k];
        if (!x) continue;
        x->hold--;
        x->state |= 2;
        x->flags &= ~0x80u;
    }
    g_bs7s_calls.mirror_free(&o->mirror);
    g_bs7s_calls.mirror_free2(&o->mirror);
    g_bs7s_calls.ctl_free(&o->ctl);
    ((gobj *)o)->vt = g_fxnew.vt_base;                                /* .rdata 0x52f810 */
}

/* FUN_00482b60: the destructor 0x482130; flags bit 0: freed to its pool (0x559e34, the free 0x482290) */
gobj *boss7s_delete(gobj *o, int32_t flags)
{
    g_bs7s_calls.dtor((bs7s_boss *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_BOSS7], o);
    return o;
}

/* FUN_00482930 (cdecl: the type-0 record's callback; arg the boss): the glow as c23 (0x4d8fc0) while non-zero (NaN counts);
 * tree flags 0x100 (0x300 with DP3Bump). At alpha 1: ctx[0] at it, then — alpha2 above 0 — ctx[1] posed (0x4e3b80 at the
 * controller's t) at alpha2. Else: ctx[1] posed unless keep_pose, drawn at alpha2, then ctx[0] at alpha above 0. c23 0 at
 * the end when it glowed */
void boss7s_draw(drawrec *r, bs7s_boss *o)
{
    (void)r;
    uint8_t glow = 0;
    if (o->glow != 0.0f) {                                            /* fcomp; test ah, 44h; jnp (NaN: on) */
        glow = 1;
        rs_upload_glow(o->glow);
    }
    const uint32_t fl = *g_dp3bump ? 0x300u : 0x100u;
    if (o->alpha == 1.0f) {                                           /* fld1; fcomp; test ah, 44h; jp */
        o->ctx[0]->alpha = o->alpha;
        rs_draw_tree_morphed(o->ctx[0], fl, 0);
        if (o->alpha2 > 0.0) {                                        /* fcomp qword 0x52d028 (0); test ah, 41h; jnz */
            anim_pose(o->ctx[1], &o->xform, &o->local, o->ctl.t, 0, 0x7fffffff, 0.0f);
            o->ctx[1]->alpha = o->alpha2;
            rs_draw_tree_morphed(o->ctx[1], fl, 0);
        }
    } else {
        if (!o->keep_pose) anim_pose(o->ctx[1], &o->xform, &o->local, o->ctl.t, 0, 0x7fffffff, 0.0f);
        o->ctx[1]->alpha = o->alpha2;
        rs_draw_tree_morphed(o->ctx[1], fl, 0);
        if (o->alpha > 0.0) {
            o->ctx[0]->alpha = o->alpha;
            rs_draw_tree_morphed(o->ctx[0], fl, 0);
        }
    }
    if (glow) rs_upload_glow(0.0f);
}

/* FUN_00495af0: a script command for it — its queue at +0x2A8 (0x48d520(d, n, the boss)) */
void boss7s_cmd(bs7s_boss *o, const int32_t *d, uint32_t n)
{
    g_bs7s_calls.queue(&o->queue, d, n, (gobj *)(void *)o);
}
