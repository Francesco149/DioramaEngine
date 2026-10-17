/* rh_gscrb.inc — included by rh_hooks.c after rh_gplitem.inc (it uses gate_call, gate_call_cd (rh_gactnew.inc), gc_push,
 * fx_spawn_at, gate_sp_tick, gate_sp_mapload): the event-script interpreter's callees, half B (src/gscr_flow.c gscr_env.c
 * gscr_actor.c gscr_mesh.c gscr_scene.c gscr_xx.c gscr_win.c) — their retail call gates, the contexts their ported callees with
 * gates need, the ported callers' pointers into them, the hook rows' replace handler (rep_gscrb, by the row's VA) and a shadow
 * pair for the pure ones (pre_gscrb / post_gscrb). Contexts — the entry ESP of the function whose call sites run next; a call
 * site's ESP = it − the frame there (before the argument pushes), a callee's entry = that − 4 × its arguments − 4:
 *   GC_SC_SOB     0x43ecd0: SEH (0xC), sub 164h, 4 pushes, cookie — body − 0x184; the scene file's load 0x43ed6c at − 0x198
 *                 (sprintf's 5 arguments still pushed); the frees, the set-ups (0x497bd0, 0x48f1c0) and the effect at − 0x184.
 *   GC_SC_SEF     0x43f110: SEH, sub 130h, 4 pushes, cookie — − 0x150; the load at − 0x164.
 *   GC_SC_SEN     0x4402c0: SEH, sub 858h, 4 pushes, cookie — − 0x878; the load at − 0x88C.
 *   GC_SC_WARP    0x42e4f0: sub 0Ch (a cookie) — − 0xC; script_start's entry − 0x34 (sprintf's 4 still pushed, 5 arguments).
 *   GC_SC_PRELOAD 0x4950e0: push esi — aso_get's entry − 0xC, ani_get's − 0x10 (aso_get's argument still pushed), the
 *                 preload's − 0x14, ani_get 0xEC / 0xD6 − 0xC, ani_get 0xED / 0xD7 a tail jmp: the entry itself.
 *   GC_SC_ANEW    0x4952a0: SEH, 3 pushes, cookie — − 0x1C; actor_init's entry − 0x34, ps_update's − 0x20, enemy_stats' − 0x2C.
 *   GC_SC_LEVEL   0x42f310: no frame; ps_update a tail jmp (its entry the same).
 *   GC_SC_BANNER  0x4914a0: SEH, sub 60h, 2 pushes, cookie — − 0x78; banner_setup's entry − 0x80.
 *   GC_SC_FXMV    0x491190: sub 18h, esi — the effect's site − 0x1C.   GC_SC_FXAT 0x491240: sub 18h — − 0x18.
 *   GC_SC_NODE    0x495730: push ebp; and esp, ~0Fh; SEH, sub 98h, 3 pushes, cookie — body ((entry − 4) & ~0xF) − 0xB4;
 *                 0x4a3810's entry body − 8.
 *   GC_SC_SPR7    0x4a3810: SEH, sub 10h, 4 pushes, cookie — − 0x30; chan_init's entry − 0x38.
 *   GC_SC_SHADE   0x4a1ff0: esi, edi — the model's load at − 8.   GC_SC_MIRROR 0x4a7a30: esi — its target's at − 4.
 *   GC_SC_MSG / GC_SC_ASK 0x497490 / 0x497770: SEH, push ecx, esi, cookie — − 0x18 (0x491020, 0x49a0f0).
 *   GC_SC_SHOP    0x496fc0 / GC_SC_ACH 0x4c01c0 0x4c0250 0x4c02b0 0x4c0310: no frame — their gates at the entry.
 *   GC_SC_MENU    0x496fd0: no frame — pause_toggle's entry − 8.
 * The rest have no gates: their pointers call the ported callees straight. */
#include "gscr_actor.h"
#include "gscr_env.h"
#include "gscr_flow.h"
#include "gscr_mesh.h"
#include "gscr_scene.h"
#include "gscr_win.h"
#include "gscr_xx.h"
static long g_scb[48];                    /* one counter per call pointer (the structs' order), then the callers' */
static uint32_t scb_ctx(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (%d; context %d)", what, k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_scb[k]++;
    return g_gc_esp[g_gc_n - 1];
}
static uint32_t scb_f(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* ---- gscr_env.c: the achievements' unlock 0x4c00d0 (Steam / Galaxy; rhost: never reached, both flags 0) ---- */
static void scb_ach(int k, int32_t a) { const uint32_t v[1] = { (uint32_t)a }; gate_call(0x4c00d0u, scb_ctx(k, GC_SC_ACH, "an achievement's unlock"), 0, v, 1); }
static void b_scb_ach9(int32_t a) { scb_ach(0, a); }       /* 0x4c01dd */
static void b_scb_ach10(int32_t a) { scb_ach(1, a); }      /* 0x4c01ff */
static void b_scb_ach1(int32_t a) { scb_ach(2, a); }       /* 0x4c026d */
static void b_scb_ach3(int32_t a) { scb_ach(3, a); }       /* 0x4c02cd */
static void b_scb_ach5(int32_t a) { scb_ach(4, a); }       /* 0x4c032d */
/* ---- gscr_actor.c ---- */
static aso_file *b_scb_pre_aso(int32_t k)                                                          /* 0x4950f4 → 0x4020a0 */
{ gc_push(GC_ASO, scb_ctx(5, GC_SC_PRELOAD, "the kind preload's .aso") - 0xcu); aso_file *r = aso_get(k); gc_pop(); return r; }
static ani_file *scb_pre_ani(int k, uint32_t below, int32_t id)
{ gc_push(GC_ANI, scb_ctx(k, GC_SC_PRELOAD, "the kind preload's archive") - below); ani_file *r = ani_get(id); gc_pop(); return r; }
static ani_file *b_scb_pre_ani(int32_t id) { return scb_pre_ani(6, 0x10, id); }                   /* 0x495100 */
static void b_scb_pre_kind(int32_t kind)                                                            /* 0x495106 → 0x449050 */
{ gc_push(GC_PRELOAD, scb_ctx(7, GC_SC_PRELOAD, "the kind preload's preload") - 0x14u); actor_preload(kind); gc_pop(); }
static ani_file *b_scb_pre_ani48(int32_t id) { return scb_pre_ani(8, 0xc, id); }                  /* 0x495118 */
/* the tail jmps: retail first writes the archive into its own argument slot (entry + 4), ani_get's argument */
static ani_file *scb_pre_tail(int k, int32_t id)
{
    const uint32_t e = scb_ctx(k, GC_SC_PRELOAD, "the kind preload's tail archive");
    G32(e + 4u) = (uint32_t)id;
    gc_push(GC_ANI, e);
    ani_file *r = ani_get(id);
    gc_pop();
    return r;
}
static ani_file *b_scb_pre_ani48b(int32_t id) { return scb_pre_tail(9, id); }                     /* 0x495129 (jmp) */
static ani_file *b_scb_pre_ani49(int32_t id) { return scb_pre_ani(10, 0xc, id); }                 /* 0x495138 */
static ani_file *b_scb_pre_ani49b(int32_t id) { return scb_pre_tail(11, id); }                    /* 0x495149 (jmp) */
static int32_t b_scb_new_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)   /* 0x495353 */
{
    gc_push(GC_ACTINIT, scb_ctx(12, GC_SC_ANEW, "the script actor's init") - 0x34u);
    const int32_t r = actor_init(a, id, st, kind, aso, side);
    gc_pop();
    return r;
}
static void b_scb_new_stats(void) { gc_push(GC_PSUPD, scb_ctx(13, GC_SC_ANEW, "the script actor's stats update") - 0x20u); ps_update(); gc_pop(); }   /* 0x49538e */
static void b_scb_new_estats(gplayer *a, uint32_t rec, uint32_t lv)                                 /* 0x4953bd → 0x42f5e0 */
{ gc_push(GC_ESTAT, scb_ctx(14, GC_SC_ANEW, "the script actor's enemy stats") - 0x2cu); enemy_stats(a, rec, lv); gc_pop(); }
static void b_scb_lv_stats(void) { gc_push(GC_PSUPD, scb_ctx(15, GC_SC_LEVEL, "the level set's stats update")); ps_update(); gc_pop(); }   /* 0x42f3d0 (jmp) */
/* ---- gscr_scene.c ---- */
static void *scb_load(int k, int kind, uint32_t below, unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic,
                      uint32_t ver, uint32_t size, int32_t missing_ok)
{
    const uint32_t v[5] = { A(name), magic, ver, size, (uint32_t)missing_ok };
    return (void *)(uintptr_t)gate_call_cd(0x43d210u, scb_ctx(k, kind, "a scene file's load") - below, A(u), A(hdr), v, 5);
}
static void scb_free(int k, int kind, uint32_t below, unpack_buf *u)
{ gate_call(0x4c1de0u, scb_ctx(k, kind, "a scene file's release") - below, A(u), NULL, 0); }
static void *b_scb_sob_load(unpack_buf *u, uint32_t *hdr, const char *n, uint32_t m, uint32_t v, uint32_t s, int32_t ok)   /* 0x43ed6c */
{ return scb_load(16, GC_SC_SOB, 0x198, u, hdr, n, m, v, s, ok); }
static void b_scb_sob_free(unpack_buf *u) { scb_free(17, GC_SC_SOB, 0x184, u); }                  /* 0x43edbf */
static void b_scb_sky_setup(void *sky, int32_t a, const uint8_t *rec, const float *scale)          /* 0x43ee47 → 0x497bd0 */
{
    const uint32_t v[3] = { (uint32_t)a, A(rec), A(scale) };
    gate_call(0x497bd0u, scb_ctx(18, GC_SC_SOB, "the sky's set-up") - 0x184u, A(sky), v, 3);
}
static void b_scb_mesh_setup(void *mesh, const char *model, const float *pos, const float *scale, const float *rot, uint32_t flags,
                             int32_t type, int32_t a, const uint8_t *b, const uint8_t *c, const uint8_t *d)   /* 0x43eecf → 0x48f1c0 */
{
    const uint32_t v[10] = { A(model), A(pos), A(scale), A(rot), flags, (uint32_t)type, (uint32_t)a, A(b), A(c), A(d) };
    gate_call(0x48f1c0u, scb_ctx(19, GC_SC_SOB, "the mesh's set-up") - 0x184u, A(mesh), v, 10);
}
static void *scb_fx(uint32_t sp, int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,
                    const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)under, (uint32_t)side, A(stats), scb_f(h), scb_f(i),
                             (uint32_t)j, (uint32_t)k, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(sp, v);   /* the port spawner at its retail entry */
}
#define SCB_FX(name, n, kind, below, what)                                                                                    \
    static void *name(int32_t id, const float *pos, const float *rot, const float *scale, int32_t under, int32_t side,       \
                      const void *stats, float h, float i, int32_t j, int32_t k, int32_t l)                                  \
    { return scb_fx(scb_ctx(n, kind, what) - (below), id, pos, rot, scale, under, side, stats, h, i, j, k, l); }
SCB_FX(b_scb_sob_fx, 20, GC_SC_SOB, 0x184u, "the save point's effect")      /* 0x43f09c */
SCB_FX(b_scb_sef_fx, 24, GC_SC_SEF, 0x150u, "a map effect")                 /* 0x43f275 */
SCB_FX(b_scb_mv_fx, 34, GC_SC_FXMV, 0x1cu, "a moving effect")               /* 0x4911f0 */
SCB_FX(b_scb_at_fx, 35, GC_SC_FXAT, 0x18u, "an effect")                     /* 0x49129e */
#undef SCB_FX
static void b_scb_sob_free2(unpack_buf *u) { scb_free(21, GC_SC_SOB, 0x184, u); }                 /* 0x43f0d7 */
static void *b_scb_sef_load(unpack_buf *u, uint32_t *hdr, const char *n, uint32_t m, uint32_t v, uint32_t s, int32_t ok)   /* 0x43f1a4 */
{ return scb_load(22, GC_SC_SEF, 0x164, u, hdr, n, m, v, s, ok); }
static void b_scb_sef_free(unpack_buf *u) { scb_free(23, GC_SC_SEF, 0x150, u); }                  /* 0x43f1fb */
static void b_scb_sef_free2(unpack_buf *u) { scb_free(25, GC_SC_SEF, 0x150, u); }                 /* 0x43f2a9 */
static void *b_scb_sen_load(unpack_buf *u, uint32_t *hdr, const char *n, uint32_t m, uint32_t v, uint32_t s, int32_t ok)   /* 0x44035d */
{ return scb_load(26, GC_SC_SEN, 0x88c, u, hdr, n, m, v, s, ok); }
static void b_scb_sen_free(unpack_buf *u) { scb_free(27, GC_SC_SEN, 0x878, u); }                  /* 0x4403b7 */
static void b_scb_sen_free2(unpack_buf *u) { scb_free(28, GC_SC_SEN, 0x878, u); }                 /* 0x440504 */
static void b_scb_sen_free3(unpack_buf *u) { scb_free(29, GC_SC_SEN, 0x878, u); }                 /* 0x4405a5 */
static void *b_scb_warp_start(const char *name, int32_t quiet, int32_t a, int32_t b, int32_t raw)   /* 0x42e560 → 0x43e070 */
{
    gc_push(GC_SSTART, scb_ctx(30, GC_SC_WARP, "the warp's script start") - 0x34u);
    void *r = script_start(name, quiet, a, b, raw);
    gc_pop();
    return r;
}
static void b_scb_warp_rec(void) { gate_call(0x49eef0u, scb_ctx(31, GC_SC_WARP, "the warp's record") - 0xcu, 0, NULL, 0); }    /* 0x42e568 */
static void b_scb_warp_rec2(void) { gate_call(0x49efa0u, scb_ctx(32, GC_SC_WARP, "the warp's record") - 0xcu, 0, NULL, 0); }   /* 0x42e56d */
/* ---- gscr_xx.c ---- */
static void b_scb_bn_setup(gxx *x, const gxx_banner_spec *s)                                       /* 0x491544 → 0x4b7180 */
{ gc_push(GC_BANNER, scb_ctx(33, GC_SC_BANNER, "the script banner's set-up") - 0x80u); banner_setup(x, s); gc_pop(); }
static uint32_t scb_node_body(uint32_t e) { return ((e - 4u) & ~0xfu) - 0xb4u; }
static void b_scb_nd_setup(gxx *x, const gxx_sprite7 *s)                                           /* 0x495897 → 0x4a3810 */
{ gc_push(GC_SC_SPR7, scb_node_body(scb_ctx(36, GC_SC_NODE, "the node sprite's set-up")) - 8u); xx_sprite_setup(x, s); gc_pop(); }
static int32_t b_scb_sp_chan(gchan *c, int32_t aso)                                                 /* 0x4a3903 → 0x4042c0 */
{
    gc_push(GC_CHANINIT, scb_ctx(37, GC_SC_SPR7, "the node sprite's channel") - 0x38u);
    const int32_t r = chan_init(c, aso);
    gc_pop();
    return r;
}
static uint32_t b_scb_s25_model(const char *path, int32_t a, int32_t b)                             /* 0x4a200c → 0x4e7f80 */
{
    const uint32_t v[3] = { A(path), (uint32_t)a, (uint32_t)b };
    return gate_call(0x4e7f80u, scb_ctx(38, GC_SC_SHADE, "the floor shadow's model") - 8u, 0, v, 3);
}
static int32_t b_scb_s26_target(void *t, int32_t w, int32_t h, float a, float b, float c, float d)  /* 0x4a7a7c → 0x4b9e00 */
{
    const uint32_t v[6] = { (uint32_t)w, (uint32_t)h, scb_f(a), scb_f(b), scb_f(c), scb_f(d) };
    return (int32_t)gate_call(0x4b9e00u, scb_ctx(39, GC_SC_MIRROR, "the mirror's target") - 4u, A(t), v, 6);
}
/* ---- gscr_win.c ---- */
static void scb_lock(int k, int kind, gscr *s, int32_t n)
{ const uint32_t v[1] = { (uint32_t)n }; gate_call(0x491020u, scb_ctx(k, kind, "a window's busy lock") - 0x18u, A(s), v, 1); }
static void b_scb_msg_lock(gscr *s, int32_t n) { scb_lock(40, GC_SC_MSG, s, n); }                 /* 0x49754a */
static void b_scb_msg_set(rdialog *w, const float *at, int32_t icon, const char *s)                 /* 0x49756e → 0x49a0f0 */
{
    const uint32_t v[3] = { A(at), (uint32_t)icon, A(s) };
    gate_call(0x49a0f0u, scb_ctx(41, GC_SC_MSG, "the message's set-up") - 0x18u, A(w), v, 3);
}
static void b_scb_ask_lock(gscr *s, int32_t n) { scb_lock(42, GC_SC_ASK, s, n); }                 /* 0x49782a */
static void b_scb_shop(int32_t k)                                                                   /* 0x496fc5 → 0x446490 */
{ const uint32_t v[1] = { (uint32_t)k }; gate_call(0x446490u, scb_ctx(43, GC_SC_SHOP, "the shop window"), 0, v, 1); }
static void b_scb_menu(int32_t a) { gc_push(GC_PAUSE, scb_ctx(44, GC_SC_MENU, "the main menu") - 8u); pause_toggle(a); gc_pop(); }   /* 0x496fd2 */
/* ---- the ported callers' gates into these (retired: the same counters and context checks, the port called straight — none of
 * these two has gates of its own) ---- */
static const void *b_scb_at_map(const char *name, int32_t slash) { (void)gate_sp_tick(4); g_scb[45]++; return map_find(name, slash); }   /* 0x44baf0 */
static void b_scb_ml_climb(void *o, const float *v) { (void)gate_sp_mapload(6, 0); g_scb[46]++; xx_climb_setup(o, v); }   /* 0x4400fa */
/* ---- the hook rows' replace handler, by the row's VA (replace; the functions with gates push their context) ---- */
static long g_scbh[96];          /* calls by row (the handler's k) */
static void rep_gscrb(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    float x[10]; memcpy(x, a, sizeof x);
#define P(i) ((void *)(uintptr_t)a[i])
#define I(i) ((int32_t)a[i])
#define AL(v) (f->r_eax = (f->r_eax & ~0xffu) | (uint8_t)(v))
#define CTX(kind, call) do { gc_push((kind), f->esp); call; gc_pop(); } while (0)
    int k = 0;
    switch (f->h->va) {
    /* gscr_flow.c */
    case 0x490a80u: k = 0; f->r_eax = A(xso_ptr(o, P(0), I(1))); break;
    case 0x490af0u: k = 1; f->r_eax = A(scr_var(o, P(0), a[1])); break;
    case 0x490db0u: k = 2; f->r_eax = (uint32_t)scr_unlock(o); break;
    case 0x491140u: k = 3; AL(scr_name_free(P(0))); break;
    case 0x496660u: k = 4; AL(boss_idle()); break;
    case 0x497470u: k = 5; AL(no_window()); break;
    case 0x490a50u: k = 6; f->r_eax = flash_at_target(o); break;
    /* gscr_env.c */
    case 0x490990u: k = 7; cams_lerp_set(o, P(0), x[1], I(2)); break;
    case 0x490e20u: k = 8; cam_lerp_to(P(0), I(1), I(2)); break;
    case 0x490e60u: k = 9; cam_lerp_back(I(0), I(1)); break;
    case 0x490f00u: k = 10; cam_force_blend(I(0)); break;
    case 0x43d540u: k = 11; lantern_set(I(0)); break;
    case 0x43d560u: k = 12; clip_set(x[0], x[1]); break;
    case 0x4c7560u: k = 13; rgba_unpack(P(0), a[1]); break;
    case 0x4458a0u: k = 14; light_amb_set(a[0], a[1], P(2)); break;
    case 0x446d10u: k = 15; light_dir_set(a[0], P(1)); break;
    case 0x443340u: k = 16; gs_fade_out(I(0), I(1)); break;
    case 0x4c01c0u: k = 17; CTX(GC_SC_ACH, ach_hp()); break;
    case 0x4c0250u: k = 18; CTX(GC_SC_ACH, ach_1()); break;
    case 0x4c02b0u: k = 19; CTX(GC_SC_ACH, ach_3()); break;
    case 0x4c0310u: k = 20; CTX(GC_SC_ACH, ach_5()); break;
    /* gscr_actor.c */
    case 0x43ebf0u: k = 21; f->r_eax = A(actor_by_sid(I(0))); break;
    case 0x4947d0u: k = 22; scr_actor_kill(I(0)); break;
    case 0x4947f0u: k = 23; scr_actor_talk(I(0), P(1)); break;
    case 0x4949a0u: k = 24; scr_actor_jump(I(0), x[1]); break;
    case 0x494b90u: k = 25; f->r_eax = scr_actor_walking(I(0)); break;
    case 0x494bd0u: k = 26; scr_actor_flag10(I(0), I(1)); break;
    case 0x494d00u: k = 27; scr_actor_flag40(I(0), I(1)); break;
    case 0x494d40u: k = 28; scr_actor_pose(I(0), I(1), a[2]); break;
    case 0x494da0u: k = 29; scr_actor_attack(I(0), I(1)); break;
    case 0x494ed0u: k = 30; scr_actor_turn(I(0), x[1]); break;
    case 0x495020u: k = 31; scr_actor_mode400(I(0), I(1)); break;
    case 0x495080u: k = 32; scr_actor_plain(I(0)); break;
    case 0x4950e0u: k = 33; CTX(GC_SC_PRELOAD, scr_kind_preload(I(0))); break;
    case 0x4952a0u: k = 34; CTX(GC_SC_ANEW, scr_actor_new(I(0), I(1), P(2), x[3])); break;
    case 0x495500u: k = 35; AL(scr_actor_in_box(I(0), P(1), P(2))); break;
    case 0x495580u: k = 36; scr_actor_popup(I(0), a[1], P(2)); break;
    case 0x4504c0u: k = 37; f->r_eax = (uint32_t)pl_reset(o, (uint8_t)a[0]); break;
    case 0x42f310u: k = 38; CTX(GC_SC_LEVEL, pl_level_set(a[0])); break;
    /* gscr_mesh.c */
    case 0x495b50u: k = 39; scr_mesh_kill(P(0)); break;
    case 0x495bb0u: k = 40; scr_mesh_fade(P(0), x[1], I(2)); break;
    case 0x495c00u: k = 41; scr_mesh_alpha(P(0), x[1]); break;
    case 0x495cb0u: k = 42; scr_mesh_home(P(0), P(1), x[2], x[3]); break;
    case 0x495d10u: k = 43; scr_mesh_move(P(0), P(1)); break;
    case 0x495d40u: k = 44; scr_mesh_drop(I(0), I(1), P(2)); break;
    case 0x495d70u: k = 45; scr_mesh_coll(P(0), I(1)); break;
    case 0x495da0u: k = 46; AL(scr_mesh_still(P(0))); break;
    /* gscr_scene.c */
    case 0x4c3640u: k = 47; path_slashes(P(0)); break;
    case 0x4c3c20u: k = 48; path_dir(P(0), (char)a[1]); break;
    case 0x4c6580u: k = 49; box_order(P(0)); break;
    case 0x445700u: k = 50; f->r_st0 = deg_wrap_rad(x[0]); break;
    case 0x440b30u: k = 51; f->r_eax = A(map_find(P(0), I(1))); break;
    case 0x4e8ae0u: k = 52; anim_ctl_new(o); f->r_eax = f->ecx; break;
    case 0x497f80u: k = 53; f->r_eax = A(sky_new(o)); break;
    case 0x48f090u: k = 54; f->r_eax = A(mesh_new(o)); break;
    case 0x48ec70u: k = 55; mesh_coll_set(o, I(0), x[1], x[2], P(3)); break;
    case 0x43ecd0u: k = 56; CTX(GC_SC_SOB, f->r_eax = (uint32_t)map_objs_load(P(0))); break;
    case 0x43f110u: k = 57; CTX(GC_SC_SEF, f->r_eax = (uint32_t)map_fx_load(P(0))); break;
    case 0x43ae30u: k = 58; region_bounds(o, P(0), P(1), P(2), x[3]); break;
    case 0x43aad0u: k = 59; gentry_setup(o, I(0), I(1), P(2), P(3), I(4), P(5), x[6], I(7), I(8)); break;
    case 0x43b070u: k = 60; AL(gentries_add(o, P(0), P(1), P(2), P(3), x[4], (uint8_t)a[5])); break;
    case 0x4402c0u: k = 61; CTX(GC_SC_SEN, f->r_eax = (uint32_t)map_exits_load(P(0))); break;
    case 0x42e4f0u: k = 62; CTX(GC_SC_WARP, scr_warp()); break;
    /* gscr_xx.c */
    case 0x4914a0u: k = 63; CTX(GC_SC_BANNER, xx_banner_by_name(P(0))); break;
    case 0x426dc0u: k = 64; fx_move_set(o, x[0], P(1)); break;
    case 0x491190u: k = 65; CTX(GC_SC_FXMV, f->r_eax = A(fx_moving(I(0), x[1], a[2], P(3)))); break;
    case 0x491240u: k = 66; CTX(GC_SC_FXAT, f->r_eax = A(fx_at(I(0), P(1), x[2]))); break;
    case 0x4e67d0u: k = 67; f->r_eax = A(model_node(o, P(0))); break;
    case 0x48eda0u: k = 68; f->r_eax = A(mesh_node(o, P(0))); break;
    case 0x4a3810u: k = 69; CTX(GC_SC_SPR7, xx_sprite_setup(o, P(0))); break;
    case 0x495730u: k = 70; CTX(GC_SC_NODE, xx_node_sprite(I(0), P(1), P(2))); break;
    case 0x4a88f0u: k = 71; xx_item_drop(I(0), I(1), P(2)); break;
    case 0x4a1730u: k = 72; xx_flare_setup(o, P(0)); break;
    case 0x4a1f90u: k = 73; xx_s24_setup(o, P(0)); break;
    case 0x4a1ff0u: k = 74; CTX(GC_SC_SHADE, xx_shade_setup(o, P(0))); break;
    case 0x4a4070u: k = 75; xx_climb_setup(o, P(0)); break;
    case 0x4a7a30u: k = 76; CTX(GC_SC_MIRROR, f->r_eax = (uint32_t)xx_mirror_setup(o)); break;
    case 0x497860u: k = 77; f->r_eax = A(pic_find(P(0))); break;
    case 0x4978e0u: k = 78; pic_move(P(0), P(1), I(2), I(3), a[4]); break;
    case 0x4979a0u: k = 79; pic_order(P(0), a[1]); break;
    /* gscr_win.c */
    case 0x496de0u: k = 80; AL(scr_wnd_opening(o)); break;
    case 0x496f60u: k = 81; scr_wnd_pick(o); break;
    case 0x49a360u: k = 82; dialog_cancel_label(o, P(0)); break;
    case 0x496f90u: k = 83; scr_wnd_cancel(o, P(0)); break;
    case 0x49a950u: k = 84; dialog_prompt(o); break;
    case 0x497490u: k = 85; CTX(GC_SC_MSG, scr_msg(o, P(0), I(1), P(2))); break;
    case 0x497770u: k = 86; CTX(GC_SC_ASK, scr_ask(o)); break;
    case 0x496fc0u: k = 87; CTX(GC_SC_SHOP, scr_shop(I(0))); break;
    case 0x496fd0u: k = 88; CTX(GC_SC_MENU, scr_menu()); break;
    default: rh_fatal("rep_gscrb: no port for %08x", f->h->va);
    }
    g_scbh[k]++;
#undef CTX
#undef AL
#undef I
#undef P
}
/* ---- the pure ones' shadows: the port on retail's inputs (saved before retail ran where retail writes them), compared ---- */
static char g_scb_str[600];
static float g_scb_box[6];
static void pre_gscrb(hframe *f)
{
    switch (f->h->va) {
    case 0x4c3640u: case 0x4c3c20u: {
        const char *s = (const char *)(uintptr_t)f->a[0];
        const size_t n = strlen(s);
        f->aux[0] = n < sizeof g_scb_str - 2;
        if (f->aux[0]) memcpy(g_scb_str, s, n + 1);
        break;
    }
    case 0x4c6580u: memcpy(g_scb_box, (const void *)(uintptr_t)f->a[0], 24); break;
    default: break;
    }
}
static void post_gscrb(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    float x[4]; memcpy(x, a, sizeof x);
#define P(i) ((void *)(uintptr_t)a[i])
#define I(i) ((int32_t)a[i])
#define EQ(port) do { const uint32_t p_ = (port); if (p_ != f->r_eax) diverged(f->h, "(%08x %08x %08x) retail %08x port %08x", a[0], a[1], a[2], f->r_eax, p_); } while (0)
#define EQ8(port) do { const uint8_t p_ = (port); if (p_ != (uint8_t)f->r_eax) diverged(f->h, "(%08x %08x %08x) retail %u port %u", a[0], a[1], a[2], (uint8_t)f->r_eax, p_); } while (0)
    f->h->compared++;
    switch (f->h->va) {
    case 0x43ebf0u: EQ(A(actor_by_sid(I(0)))); break;
    case 0x440b30u: EQ(A(map_find(P(0), I(1)))); break;
    case 0x491140u: EQ8(scr_name_free(P(0))); break;
    case 0x497860u: EQ(A(pic_find(P(0)))); break;
    case 0x490a80u: EQ(A(xso_ptr(o, P(0), I(1)))); break;
    case 0x490af0u: EQ(A(scr_var(o, P(0), a[1]))); break;
    case 0x496660u: EQ8(boss_idle()); break;
    case 0x497470u: EQ8(no_window()); break;
    case 0x496de0u: EQ8(scr_wnd_opening(o)); break;
    case 0x494b90u: EQ(scr_actor_walking(I(0))); break;
    case 0x495500u: EQ8(scr_actor_in_box(I(0), P(1), P(2))); break;
    case 0x495da0u: EQ8(scr_mesh_still(P(0))); break;
    case 0x490a50u: EQ(flash_at_target(o)); break;
    case 0x4e67d0u: EQ(A(model_node(o, P(0)))); break;
    case 0x48eda0u: EQ(A(mesh_node(o, P(0)))); break;
    case 0x445700u: {
        const double r = deg_wrap_rad(x[0]);
        if (memcmp(&r, &f->r_st0, 8)) diverged(f->h, "(%08x) retail %.9g port %.9g", a[0], f->r_st0, r);
        break;
    }
    case 0x4c7560u: {
        float out[4];
        rgba_unpack(out, a[1]);
        if (memcmp(out, P(0), 16)) diverged(f->h, "(%08x) the floats differ", a[1]);
        break;
    }
    case 0x4c6580u:
        box_order(g_scb_box);
        if (memcmp(g_scb_box, P(0), 24)) diverged(f->h, "the box differs");
        break;
    case 0x4c3640u: case 0x4c3c20u:
        if (!f->aux[0]) { f->h->compared--; f->h->skipped++; break; }
        if (f->h->va == 0x4c3640u) path_slashes(g_scb_str);
        else path_dir(g_scb_str, (char)a[1]);
        if (strcmp(g_scb_str, P(0))) diverged(f->h, "retail '%s' port '%s'", (const char *)P(0), g_scb_str);
        break;
    default: f->h->compared--; break;
    }
#undef EQ8
#undef EQ
#undef I
#undef P
}
/* the strings and constants the port spells out must be retail's */
static void scb_check(void)
{
    static const struct { uint32_t va; const char *s; } ks[] = {
        { 0x530478u, "data\\map\\%s%s%s.z" }, { 0x53048cu, ".sob" }, { 0x530494u, ".sef" }, { 0x530598u, ".sen" },
        { 0x530454u, "data\\map\\mapobj\\save_00\\save_00.ymo" }, { 0x5300d8u, ".\\game\\g_scene.cpp" }, { 0x52fbc0u, "warp" },
        { 0x52fbb8u, "%s%d" }, { 0x533648u, "data\\image\\%s.dds" }, { 0x534a58u, "data\\map\\mapobj\\10_yukakage\\10_yukakage.ymo" },
        { 0x533a04u, "\\p" } };
    for (size_t i = 0; i < sizeof ks / sizeof *ks; i++)
        if (strcmp((const char *)(uintptr_t)ks[i].va, ks[i].s)) rh_fatal("port table: the scripts' string at %08x differs from retail", ks[i].va);
    static const struct { uint32_t va; double d; } kd[] = {
        { 0x52f928u, 0.75 }, { 0x52fc08u, 59.0 }, { 0x52f920u, 0x1.5555560000000p-2 }, { 0x52ff80u, 0x1.47ae140000000p-6 },
        { 0x52c010u, 0x1.1df46a0000000p-6 }, { 0x5308b8u, 360.0 }, { 0x52ff58u, 0x1.0101020000000p-8 }, { 0x52fea0u, 0x1.99999a0000000p-5 },
        { 0x5311f8u, 0x1.921fb60000000p+1 }, { 0x5311d8u, 0x1.3333340000000p-2 } };
    for (size_t i = 0; i < sizeof kd / sizeof *kd; i++)
        if (memcmp(&kd[i].d, (const void *)(uintptr_t)kd[i].va, 8)) rh_fatal("port table: the scripts' double at %08x differs from retail", kd[i].va);
    static const struct { uint32_t va; float f; } kf[] = {
        { 0x5311a8u, 0x1.387f34p+13f }, { 0x5308c4u, 180.0f }, { 0x52fe90u, 0x1.ccccccp-1f }, { 0x534c48u, 210.0f },
        { 0x5315a0u, -100.0f }, { 0x530cb8u, 2.5f }, { 0x52fe50u, 0x1.47ae14p-7f }, { 0x52da70u, 128.0f }, { 0x52fe30u, 320.0f },
        { 0x52ecf0u, 176.0f }, { 0x52fbc8u, 4.0f }, { 0x537380u, 1.0f }, { 0x537390u, 0.0f } };
    for (size_t i = 0; i < sizeof kf / sizeof *kf; i++)
        if (memcmp(&kf[i].f, (const void *)(uintptr_t)kf[i].va, 4)) rh_fatal("port table: the scripts' float at %08x differs from retail", kf[i].va);
}
static void bind_gscrb(void)
{
    scb_check();
    g_gscr_flow = (gscr_flow_refs){ (int32_t *)(uintptr_t)0x5a1d38u, (int32_t *)(uintptr_t)0x579cd4u };
    g_gscr_env = (gscr_env_refs){ (float *)(uintptr_t)0x5777c4u, (float *)(uintptr_t)0x577cd8u, (const uint8_t *)(uintptr_t)0x56eeacu,
                                  (const uint8_t *)(uintptr_t)0x56eeadu, (const int32_t *)(uintptr_t)0x57a01cu, (const float *)(uintptr_t)0x579a6cu,
                                  (int32_t *)(uintptr_t)0x57a020u, (const int32_t *)(uintptr_t)0x579cf0u };
    g_gscr_env_calls = (gscr_env_calls){ b_scb_ach9, b_scb_ach10, b_scb_ach1, b_scb_ach3, b_scb_ach5 };
    g_gscr_actor_calls = (gscr_actor_calls){ b_scb_pre_aso, b_scb_pre_ani, b_scb_pre_kind, b_scb_pre_ani48, b_scb_pre_ani48b,
                                             b_scb_pre_ani49, b_scb_pre_ani49b, b_scb_new_init, b_scb_new_stats, b_scb_new_estats,
                                             b_scb_lv_stats };
    g_gscr_scene = (gscr_scene_refs){ (const uint32_t *)(uintptr_t)0x578bf8u, (uint32_t *)(uintptr_t)0x5a1d48u, (const gobj_vt *)(uintptr_t)0x5337e4u,
                                      (uint32_t *)(uintptr_t)0x5a1d2cu, (const gobj_vt *)(uintptr_t)0x5334c8u, (const void *)(uintptr_t)0x52ff54u,
                                      (const uint8_t *)(uintptr_t)0x578c12u, (const int32_t *)(uintptr_t)0x579d10u,
                                      (gplayer *const *)(uintptr_t)0x578a80u };
    g_gscr_scene_calls = (gscr_scene_calls){ b_scb_sob_load, b_scb_sob_free, b_scb_sky_setup, b_scb_mesh_setup, b_scb_sob_fx, b_scb_sob_free2,
                                             b_scb_sef_load, b_scb_sef_free, b_scb_sef_fx, b_scb_sef_free2,
                                             b_scb_sen_load, b_scb_sen_free, b_scb_sen_free2, b_scb_sen_free3,
                                             b_scb_warp_start, b_scb_warp_rec, b_scb_warp_rec2 };
    g_gscr_xx = (gscr_xx_refs){ (uint32_t *)(uintptr_t)0x5e6190u };
    g_gscr_xx_calls = (gscr_xx_calls){ b_scb_bn_setup, b_scb_mv_fx, b_scb_at_fx, b_scb_nd_setup, b_scb_sp_chan, b_scb_s25_model, b_scb_s26_target };
    g_gscr_win_calls = (gscr_win_calls){ b_scb_msg_lock, b_scb_msg_set, b_scb_ask_lock, b_scb_shop, b_scb_menu };
    /* the ported callers (bound earlier in bind_port to their retired gates) */
    g_gact_tick_calls.map_find = b_scb_at_map;
    g_gmapload_calls.xx_setup = b_scb_ml_climb;
}
/* ---- the hook rows (rh_hooks.c H[]; names = the port's): every row rep_gscrb; the pure ones also shadow (pre_gscrb /
 * post_gscrb). Pops = the retail retn. The interpreter 0x491660 still runs retail: these rows are how its calls reach the port.
 *   S = shadow + replace, R = replace only.
 *   gscr_flow.c  xso_ptr 0x490a80 8 S · scr_var 0x490af0 8 S · scr_unlock 0x490db0 0 R · scr_name_free 0x491140 4 S ·
 *                boss_idle 0x496660 0 S · no_window 0x497470 0 S · flash_at_target 0x490a50 0 S
 *   gscr_env.c   cams_lerp_set 0x490990 12 R · cam_lerp_to 0x490e20 12 R · cam_lerp_back 0x490e60 8 R · cam_force_blend 0x490f00
 *                4 R · lantern_set 0x43d540 0 R · clip_set 0x43d560 0 R · rgba_unpack 0x4c7560 0 S · light_amb_set 0x4458a0 0 R ·
 *                light_dir_set 0x446d10 0 R · gs_fade_out 0x443340 0 R · ach_hp 0x4c01c0 0 R · ach_1 0x4c0250 0 R · ach_3 0x4c02b0
 *                0 R · ach_5 0x4c0310 0 R
 *   gscr_actor.c actor_by_sid 0x43ebf0 0 S · scr_actor_kill 0x4947d0 4 R · scr_actor_talk 0x4947f0 8 R · scr_actor_jump 0x4949a0
 *                8 R · scr_actor_walking 0x494b90 4 S · scr_actor_flag10 0x494bd0 8 R · scr_actor_flag40 0x494d00 8 R ·
 *                scr_actor_pose 0x494d40 12 R · scr_actor_attack 0x494da0 8 R · scr_actor_turn 0x494ed0 8 R · scr_actor_mode400
 *                0x495020 8 R · scr_actor_plain 0x495080 4 R · scr_kind_preload 0x4950e0 0 R · scr_actor_new 0x4952a0 16 R ·
 *                scr_actor_in_box 0x495500 12 S · scr_actor_popup 0x495580 12 R · pl_reset 0x4504c0 4 R · pl_level_set
 *                0x42f310 0 R
 *   gscr_mesh.c  scr_mesh_kill 0x495b50 4 R · scr_mesh_fade 0x495bb0 12 R · scr_mesh_alpha 0x495c00 8 R · scr_mesh_home 0x495cb0
 *                16 R · scr_mesh_move 0x495d10 8 R · scr_mesh_drop 0x495d40 12 R · scr_mesh_coll 0x495d70 8 R · scr_mesh_still
 *                0x495da0 4 S
 *   gscr_scene.c path_slashes 0x4c3640 0 S · path_dir 0x4c3c20 0 S · box_order 0x4c6580 0 S · deg_wrap_rad 0x445700 0 S
 *                (.fret = 1) · map_find 0x440b30 0 S · anim_ctl_new 0x4e8ae0 0 R (.entry = 1: 3 vector-constructor pointer
 *                pushes) · sky_new 0x497f80 0 R · mesh_new 0x48f090 0 R · mesh_coll_set 0x48ec70 16 R · map_objs_load 0x43ecd0 0 R ·
 *                map_fx_load 0x43f110 0 R · region_bounds 0x43ae30 16 R · gentry_setup 0x43aad0 36 R · gentries_add 0x43b070 24
 *                R · map_exits_load 0x4402c0 0 R · scr_warp 0x42e4f0 0 R
 *   gscr_xx.c    xx_banner_by_name 0x4914a0 4 R · fx_move_set 0x426dc0 8 R · fx_moving 0x491190 16 R · fx_at 0x491240 12 R ·
 *                model_node 0x4e67d0 4 S · mesh_node 0x48eda0 4 S · xx_sprite_setup 0x4a3810 4 R · xx_node_sprite 0x495730 12 R ·
 *                xx_item_drop 0x4a88f0 0 R · xx_flare_setup 0x4a1730 4 R · xx_s24_setup 0x4a1f90 4 R · xx_shade_setup 0x4a1ff0
 *                4 R · xx_climb_setup 0x4a4070 4 R · xx_mirror_setup 0x4a7a30 0 R · pic_find 0x497860 0 S · pic_move 0x4978e0 20
 *                R · pic_order 0x4979a0 8 R
 *   gscr_win.c   scr_wnd_opening 0x496de0 0 S · scr_wnd_pick 0x496f60 0 R · dialog_cancel_label 0x49a360 4 R · scr_wnd_cancel
 *                0x496f90 4 R · dialog_prompt 0x49a950 0 R · scr_msg 0x497490 12 R · scr_ask 0x497770 0 R · scr_shop 0x496fc0 4
 *                R · scr_menu 0x496fd0 0 R
 * e.g. [H_SCB_ACTOR_SID] = { "actor_by_sid", 0x43ebf0u, 0, pre_gscrb, post_gscrb, rep_gscrb },
 *      [H_SCB_DEG_WRAP]  = { "deg_wrap_rad", 0x445700u, 0, pre_gscrb, post_gscrb, rep_gscrb, .fret = 1 },
 *      [H_SCB_SEN]       = { "map_exits_load", 0x4402c0u, 0, NULL, NULL, rep_gscrb }, … */
