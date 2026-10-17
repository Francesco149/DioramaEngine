/* rh_gmotobj.inc — included by rh_hooks.c after rh_gplstate.inc and rh_glocus.inc (it uses gate_call, gc_push, fx_spawn_at,
 * gate_sp_mstep, gate_sp_mesh, g_lst, GC_GL_AIM): the retail call gates of src/gmotobj.c (the AniScript's object handlers),
 * the contexts its ported callees with gates need, the wrappers that replaced gmotion.c's / GoMesh's / the camera's gates
 * with the ports (src/gmotobj.c, src/ranimstep.c, gupdate.c mesh_draw, gsound.c snd_listener), and the hook rows' replace /
 * shadow code.
 * Contexts — the entry ESP of the function whose call sites run next; a call site's ESP = it − the frame there (before the
 * argument pushes):
 *   GC_MO_CREATE 0x4044c0: push −1 / handler / fs:0, sub esp 34h, ebx esi edi, the cookie (0x50) — its sub 11 / sub 12
 *                call sites at − 0x50 (one push each: sub 11's port, glocus.c, enters at − 0x58, GC_GL_AIM). From the step's
 *                port: its frame − 3 pushes − 4 (− 0x10).
 *   GC_MO_EFFECT 0x403ca0: sub esp 3Ch, esi edi (0x44) — d5 0: 0x429a20's 12 pushes start there (− 0x44); else ebx is
 *                pushed first (− 0x48). From the step's port: − 2 pushes − 4 (− 0xC).
 *   GC_MO_SPAWN  0x403f30: sub esp 18h, ebx ebp esi edi (0x28) — 0x4b1fd0's 22 arguments (its entry 0x5C below: GC_XN_PROJ).
 *                From the step's port: − 0x10.
 * 0x44fb50 (the locus) calls only ported code without gates (0x44ede0, 0x48df40, 0x48dca0 → 0x44c3c0, D3DX); so do the
 * animation controller (0x4e8850 → 0x4e8650 → 0x4e3100; 0x4e8a00 → 0x4e3b80, 0x4e3050, 0x4e3c30, 0x4e2fd0, the CRT's floor /
 * ftol / memcpy), the mesh's draw 0x48f050 (→ 0x4e8a00, 0x4e4ee0) and the listener 0x4d67c0 (→ rh_sound.c's fake
 * listener, stateless). */
#include "gmotobj.h"
#include "glocus.h"
#include "ranimstep.h"
static long g_mob[8];                     /* the ports' callees: sub 11, sub 12, fx orbit, fx held, shot */
static uint32_t gate_sp_mob(int k, int kind, uint32_t below, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (%d; context %d)", what, k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_mob[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static float mob_f32(uint32_t v) { float x; memcpy(&x, &v, 4); return x; }
static uint32_t mob_bits(float x) { uint32_t b; memcpy(&b, &x, 4); return b; }
/* 0x404673 → 0x4b0680 (glocus.c xx_aim_setup, ported: its gates need its entry context — one push below the site) */
static void b_mob_aim(gxx *x, const gmo_aim_spec *s)
{
    gc_push(GC_GL_AIM, gate_sp_mob(0, GC_MO_CREATE, 0x50u, "0x4044c0's sub 11") - 8u);
    xx_aim_setup(x, s);
    gc_pop();
}
/* 0x40454c → 0x4ae810 (gxxnew.c xx_wade_setup, ported: no gates) */
static void b_mob_tie(gxx *x, gplayer *const *owner)
{
    (void)gate_sp_mob(1, GC_MO_CREATE, 0x50u, "0x4044c0's sub 12");
    xx_wade_setup(x, owner);
}
/* 0x403da9 / 0x403e4d → 0x429a20 (ported): fx_spawn at the entry a retail call would have (fx_spawn_at) */
static void *mob_fx(int k, uint32_t below, int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f,
                    const void *g, float h, float i, int32_t j, int32_t kk, int32_t l)
{
    const uint32_t v[12] = { (uint32_t)id, A(pos), A(rot), A(scale), (uint32_t)e, (uint32_t)f, A(g), mob_bits(h), mob_bits(i),
                             (uint32_t)j, (uint32_t)kk, (uint32_t)l };
    return (void *)(uintptr_t)fx_spawn_at(gate_sp_mob(k, GC_MO_EFFECT, below, "0x403ca0's effect"), v);
}
static void *b_mob_fx_orbit(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                            float h, float i, int32_t j, int32_t kk, int32_t l)
{ return mob_fx(2, 0x44u, id, pos, rot, scale, e, f, g, h, i, j, kk, l); }
static void *b_mob_fx_held(int32_t id, const float *pos, const float *rot, const float *scale, int32_t e, int32_t f, const void *g,
                           float h, float i, int32_t j, int32_t kk, int32_t l)
{ return mob_fx(3, 0x48u, id, pos, rot, scale, e, f, g, h, i, j, kk, l); }
/* 0x4040b0 → 0x4b1fd0 (ported): xx_projectile at a retail call's entry context (22 arguments: the site's ESP − 0x5C) */
static void *b_mob_shot(gplayer *o, int32_t b, int32_t kind, float x, float y, float z, float dx, float dy, float dz, float f10,
                        float f11, float f12, float f13, float f14, int32_t i15, int32_t i16, int32_t i17, float f18, float f19,
                        float f20, float f21, float f22)
{
    gc_push(GC_XN_PROJ, gate_sp_mob(4, GC_MO_SPAWN, 0x28u, "0x403f30's projectile") - 0x5cu);
    void *r = xx_projectile(o, b, kind, x, y, z, dx, dy, dz, f10, f11, f12, f13, f14, i15, i16, i17, f18, f19, f20, f21, f22);
    gc_pop();
    return r;
}
/* the AniScript step's object handlers (0x404790's funcids 10 / 26 / 27 / 37, formerly gates): the ports, those with gates
 * under their entry context (the step's frame − 4 × pushes − 4) */
static void b_mo_create(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{ gc_push(GC_MO_CREATE, gate_sp_mstep(10) - 0x10u); mot_object(c, a, d, n); gc_pop(); }
static void b_mo_locus(gchan *c, gplayer *a, const int32_t *d) { (void)gate_sp_mstep(11); mot_locus(c, a, d); }   /* no gates */
static void b_mo_effect(gchan *c, gplayer *a, const int32_t *d) { gc_push(GC_MO_EFFECT, gate_sp_mstep(12) - 0xcu); mot_effect(c, a, d); gc_pop(); }
static void b_mo_spawn(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{ gc_push(GC_MO_SPAWN, gate_sp_mstep(14) - 0x10u); mot_shot(c, a, d, n); gc_pop(); }
/* GoMesh's update's animation step / pose / direct draw (formerly gates): the ports (no gates) */
static void b_anim_step(ranim_ctl *c, float dt) { (void)gate_sp_mesh(0, 0x20); anim_step(c, dt); }
static void b_anim_pose(ranim_ctl *c, const D3DMATRIX *x, const D3DMATRIX *p) { (void)gate_sp_mesh(1, 0x10); anim_ctl_pose(c, x, p); }
static void b_mesh_draw_now(drawrec *r, uint32_t m) { (void)gate_sp_mesh(2, 0x14); mesh_draw(r, m); }
/* the camera regions' listener (formerly a gate): the port (no gates) */
static void b_listener(const float *pos, float yaw)
{
    /* 0x43a240 replaced, or the port's 0x435a30 calling it (its tail call: the same entry ESP) */
    if (!g_gc_n || (g_gc_kind[g_gc_n - 1] != GC_CAMUPD && g_gc_kind[g_gc_n - 1] != GC_ENVUPD))
        rh_fatal("gates: the listener's call site outside 0x43a240");
    g_lst++;
    snd_listener(pos, yaw);
}

/* ---- hook rows: the object handlers (replace only: allocations, the effect spawner, gates — each pushes its context),
 * GoLocusSword's constructor and set-up (full-state shadows: the object; the id sequence / the owner's hold count), the
 * animation controller (full-state shadows over the controller and what it writes: the context's nodes, world, points,
 * materials, the snapshot / positions buffers), the mesh's draw (replace only: the D3D stream; an entry hook — the records'
 * callback), the listener (full-state shadow: the parameter block 0x569dd0 and the commit flag 0x5dd708; EAX) ---- */
static long g_mobh[16];                   /* object locus effect shot locus-new locus-setup; set snap step pose copy points out draw
                                           * listener */
static void rep_mob(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    gplayer *pl = (gplayer *)(uintptr_t)a[0];
    const int32_t *d = (const int32_t *)(uintptr_t)a[1];
    switch (f->h - H) {
    case H_MO_OBJECT: g_mobh[0]++; gc_push(GC_MO_CREATE, f->esp); mot_object(o, pl, d, a[2]); gc_pop(); break;
    case H_MO_LOCUS: g_mobh[1]++; mot_locus(o, pl, d); break;
    case H_MO_EFFECT: g_mobh[2]++; gc_push(GC_MO_EFFECT, f->esp); mot_effect(o, pl, d); gc_pop(); break;
    case H_MO_SHOT: g_mobh[3]++; gc_push(GC_MO_SPAWN, f->esp); mot_shot(o, pl, d, a[2]); gc_pop(); break;
    case H_LOCUS_NEW: g_mobh[4]++; f->r_eax = A(locus_new(o)); break;
    case H_LOCUS_SETUP:
        g_mobh[5]++;
        locus_setup(o, pl, (int32_t)a[1], (int32_t)a[2], (int32_t)a[3], a[4], mob_f32(a[5]), mob_f32(a[6]), (int32_t)a[7],
                    (int32_t)a[8], (int32_t)a[9], (int32_t)a[10], (int32_t)a[11], (int32_t)a[12]);
        f->r_eax = G32(f->ecx + 0x58u);                               /* retail's EAX: its +0x58 */
        break;
    case H_ANIM_SET: g_mobh[6]++; anim_set(o, (int32_t)a[0], (int32_t)a[1], a[2], a[3]); break;
    case H_ANIM_SNAP: g_mobh[7]++; anim_snap_blend(o); break;
    case H_ANIM_STEP: g_mobh[8]++; anim_step(o, mob_f32(a[0])); break;
    case H_ANIM_CPOSE: g_mobh[9]++; anim_ctl_pose(o, (const D3DMATRIX *)(uintptr_t)a[0], (const D3DMATRIX *)(uintptr_t)a[1]); break;
    case H_ANIM_COPY: g_mobh[10]++; anim_copy(o, (ranim_ctl *)(uintptr_t)a[0], (uint8_t *)(uintptr_t)a[1]); break;
    case H_ANIM_PTS: g_mobh[11]++; anim_points(o); break;
    case H_ANIM_PTS_OUT: g_mobh[12]++; anim_points_out(o, (float (*)[3])(uintptr_t)a[0]); break;
    case H_MESH_DRAW: g_mobh[13]++; mesh_draw((drawrec *)(uintptr_t)a[0], a[1]); break;
    case H_LISTENER: g_mobh[14]++; f->r_eax = (uint32_t)snd_listener((const float *)(uintptr_t)a[0], mob_f32(a[1])); break;
    }
}
typedef struct { uint8_t *p[8]; size_t n[8]; int k; } mob_regs;
static void mr_add(mob_regs *r, const void *p, size_t n) { if (p && n) { r->p[r->k] = (uint8_t *)(uintptr_t)p; r->n[r->k++] = n; } }
static size_t mr_size(const mob_regs *r) { size_t m = 0; for (int i = 0; i < r->k; i++) m += r->n[i]; return m; }
static void mr_get(uint8_t *b, const mob_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(b, r->p[i], r->n[i]); b += r->n[i]; } }
static void mr_put(const uint8_t *b, const mob_regs *r) { for (int i = 0; i < r->k; i++) { memcpy(r->p[i], b, r->n[i]); b += r->n[i]; } }
/* what each shadowed row writes, from the state at its entry (the counts and pointers it reads are not among its writes) */
static void mob_regions(hframe *f, mob_regs *r)
{
    memset(r, 0, sizeof *r);
    const uint32_t *a = f->a;
    switch (f->h - H) {
    case H_LOCUS_NEW: mr_add(r, (void *)(uintptr_t)f->ecx, 0x220); mr_add(r, g_gmotobj.locus_seq, 4); break;
    case H_LOCUS_SETUP: mr_add(r, (void *)(uintptr_t)f->ecx, 0x220); mr_add(r, (void *)(uintptr_t)(a[0] + 0x18u), 4); break;
    case H_ANIM_SET: {
        const ranim_ctl *c = (const ranim_ctl *)(uintptr_t)f->ecx;
        mr_add(r, c, sizeof *c);
        if (a[1] && c->seqs) mr_add(r, c->ctx->root, 0x170u * c->ctx->nnodes);
        break;
    }
    case H_ANIM_SNAP: { const rmesh_ctx *m = (const rmesh_ctx *)(uintptr_t)f->ecx; mr_add(r, m->root, 0x170u * m->nnodes); break; }
    case H_ANIM_STEP: {
        const ranim_ctl *c = (const ranim_ctl *)(uintptr_t)f->ecx;
        mr_add(r, c, sizeof *c);
        if (c->mats) mr_add(r, c->mats, 0x184u * c->nmats);
        break;
    }
    case H_ANIM_CPOSE: {
        const ranim_ctl *c = (const ranim_ctl *)(uintptr_t)f->ecx;
        const rmesh_ctx *m = c->ctx;
        mr_add(r, c, sizeof *c);
        if (!m) break;
        mr_add(r, m, sizeof(D3DMATRIX));
        mr_add(r, m->root, 0x170u * m->nnodes);
        if (c->snap) mr_add(r, c->snap, 0xd0u * m->nnodes);
        if (c->pts) { mr_add(r, m->pts, sizeof(ranim_pt) * m->npts); mr_add(r, c->pts, 12u * m->npts); }
        if (c->mats) mr_add(r, m->materials, 0x184u * m->nmat);
        break;
    }
    case H_ANIM_COPY: {
        const rmesh_ctx *m = (const rmesh_ctx *)(uintptr_t)f->ecx;
        mr_add(r, (void *)(uintptr_t)a[0], 0x50);
        mr_add(r, (void *)(uintptr_t)a[1], 0xd0u * m->nnodes);
        break;
    }
    case H_ANIM_PTS: { const rmesh_ctx *m = (const rmesh_ctx *)(uintptr_t)f->ecx; mr_add(r, m->pts, sizeof(ranim_pt) * m->npts); break; }
    case H_ANIM_PTS_OUT: { const rmesh_ctx *m = (const rmesh_ctx *)(uintptr_t)f->ecx; mr_add(r, (void *)(uintptr_t)a[0], 12u * m->npts); break; }
    case H_LISTENER: mr_add(r, (void *)(uintptr_t)0x569dd0u, 0x40); mr_add(r, (void *)(uintptr_t)0x5dd708u, 1); break;
    }
}
static void pre_mob(hframe *f)
{
    mob_regs r;
    mob_regions(f, &r);
    const size_t m = mr_size(&r);
    if ((f->buf = malloc(3 * m + 1))) { f->n = m; mr_get(f->buf, &r); }
}
static void post_mob(hframe *f)
{
    mob_regs r;
    mob_regions(f, &r);
    const size_t m = mr_size(&r);
    if (!f->buf || m != f->n) { f->h->skipped++; return; }
    uint8_t *pre = f->buf, *ret = pre + m, *port = ret + m;
    mr_get(ret, &r);
    mr_put(pre, &r);
    const uint32_t eax = f->r_eax;
    rep_mob(f);
    const uint32_t peax = f->r_eax;
    f->r_eax = eax;
    mr_get(port, &r);
    mr_put(ret, &r);
    f->h->compared++;
    const int h = (int)(f->h - H);
    if ((h == H_LOCUS_NEW || h == H_LISTENER) && eax != peax) { diverged(f->h, "EAX: retail %08x port %08x", eax, peax); return; }
    if (memcmp(port, ret, m)) {
        size_t i = 0;
        while (port[i] == ret[i]) i++;
        int k = 0;
        size_t o = i;
        while (o >= r.n[k]) { o -= r.n[k]; k++; }
        diverged(f->h, "%08x (region %d +%x): retail %02x port %02x", A(r.p[k]) + (uint32_t)o, k, (unsigned)o, ret[i], port[i]);
    }
}
static void bind_gmotobj(void)
{
    g_gmotobj = (gmotobj_refs){ (uint32_t *)(uintptr_t)0x56ec84u, (const float *)(uintptr_t)0x569aacu, (uint32_t *)(uintptr_t)0x5a1d28u,
                                (const gobj_vt *)(uintptr_t)0x53348cu };
    g_gmotobj_calls = (gmotobj_calls){ b_mob_aim, b_mob_tie, b_mob_fx_orbit, b_mob_fx_held, b_mob_shot };
    g_gs_listener = (gs_listener_refs){ (DS3DLISTENER *)(uintptr_t)0x569dd0u, (IDirectSound3DListener *const *)(uintptr_t)0x5dd70cu,
                                        (uint8_t *)(uintptr_t)0x5dd708u };
}
