/* rh_gxx21.inc — included by rh_hooks.c after rh_ginifile.inc: src/gxx21.c's GoXx sub 21
 * (the ribbon, 0x4abff0), its helper 0x4040d0 (spr_point; its one caller sub 21) and its record callback 0x4a7860. Contexts:
 *   GC_XX21  0x4abff0 (sub 21): sub esp, 40h; ebx ebp esi edi — the call 0x4ac1ca at depth 0x64 (sub esp, 0Ch + 2 pushes):
 *            0x4040d0's entry = sub 21's − 0x68; inside it 0x4040ed (ani_get) at depth 0x70: ani_get's entry 0x4040d0's
 *            − 0x74 — from sub 21's entry − 0xDC.
 *   GC_SPRPT 0x4040d0 when retail's sub 21 calls it (the shadow / replace row below): ani_get's entry = its entry − 0x74.
 * Every other callee is ported and runs without a context (draw_alloc, D3DX, crt_ftol, rs_select, the VB / IB binds, the
 * ring lock / unlock): no scrub-before site. */
#include "gxx21.h"
static long g_x21[6];                     /* hooked: update, point (shadow compared / replaced), draw; gates: ani */
static ani_file *b_x21_ani(int32_t id)    /* 0x4040ed → 0x401cd0 */
{
    if (!g_gc_n) rh_fatal("gates: sub 21's sprite point outside its callers (no context)");
    uint32_t e = g_gc_esp[g_gc_n - 1];
    if (g_gc_kind[g_gc_n - 1] == GC_XX21) e = e - 0x68u - 0x74u;
    else if (g_gc_kind[g_gc_n - 1] == GC_SPRPT) e = e - 0x74u;
    else rh_fatal("gates: sub 21's sprite point in context %d", (int)g_gc_kind[g_gc_n - 1]);
    g_x21[4]++;
    gc_push(GC_ANI, e);
    ani_file *r = ani_get(id);
    gc_pop();
    return r;
}

/* ---- the hook rows (rh_hooks.c's table, H_X21_*):
 *   [H_X21_UPDATE] = { "xx_ribbon_update", 0x4abff0u, 0, NULL, NULL, rep_gxx21, .entry = 1 }   thiscall; the dispatcher's tail
 *                                                                                    jump (replace only: the draw record)
 *   [H_X21_POINT]  = { "spr_point",        0x4040d0u, 0, NULL, post_gxx21, rep_gxx21 }      cdecl, 5; pure: shadow + replace
 *   [H_X21_DRAW]   = { "xx_ribbon_draw",   0x4a7860u, 0, NULL, NULL, rep_gxx21, .entry = 1 } cdecl, 2; the flush calls it by
 *                                                                                    register (replace only: D3D) ---- */
static float x21_f(uint32_t u) { float x; memcpy(&x, &u, 4); return x; }
static void rep_gxx21(hframe *f)
{
    switch (f->h->va) {
    case 0x4abff0u: g_x21[0]++; gc_push(GC_XX21, f->esp); xx_ribbon_update((gxx *)(uintptr_t)f->ecx); gc_pop(); break;
    case 0x4040d0u: {
        g_x21[2]++;
        gc_push(GC_SPRPT, f->esp);
        const uint8_t al = spr_point((float *)(uintptr_t)f->a[0], (const gplayer *)(uintptr_t)f->a[1], x21_f(f->a[2]), x21_f(f->a[3]),
                                     x21_f(f->a[4]));
        gc_pop();
        f->r_eax = (f->r_eax & ~0xffu) | al;
        break;
    }
    case 0x4a7860u: g_x21[3]++; xx_ribbon_draw((drawrec *)(uintptr_t)f->a[0], (gxx *)(uintptr_t)f->a[1]); break;   /* EAX unread */
    default: rh_fatal("rep_gxx21: no port for %08x", f->h->va);
    }
}
/* 0x4040d0's shadow: it only writes out [4] (no read) — the port into a private vector on the same actor, view and archive;
 * AL and the four floats (bits) compared */
static void post_gxx21(hframe *f)
{
    float mine[4] = { 0, 0, 0, 0 };
    gc_push(GC_SPRPT, f->esp);
    const uint8_t al = spr_point(mine, (const gplayer *)(uintptr_t)f->a[1], x21_f(f->a[2]), x21_f(f->a[3]), x21_f(f->a[4]));
    gc_pop();
    f->h->compared++;
    g_x21[1]++;
    if ((uint8_t)f->r_eax != al) { diverged(f->h, "AL: retail %02x port %02x", (unsigned)(uint8_t)f->r_eax, al); return; }
    if (!al) return;
    const uint32_t *ret = (const uint32_t *)(uintptr_t)f->a[0];
    for (int i = 0; i < 4; i++) {
        uint32_t p;
        memcpy(&p, &mine[i], 4);
        if (ret[i] != p) { diverged(f->h, "out[%d]: retail %08x port %08x", i, ret[i], p); return; }
    }
}
static void gxx21_note(void)
{
    long any = 0;
    for (int i = 0; i < 6; i++) any |= g_x21[i];
    if (any)
        rh_log("hook-note gxx21: hooked update %ld point (shadowed %ld replaced %ld) draw %ld; gates ani %ld\n", g_x21[0], g_x21[1],
               g_x21[2], g_x21[3], g_x21[4]);
}
static void gxx21_bind(void)
{
    g_gxx21 = (gxx21_refs){ (const uint32_t *)(uintptr_t)0x534100u, (void (*)(drawrec *, uint32_t))(uintptr_t)0x4a7860u };
    g_gxx21_calls = (gxx21_calls){ b_x21_ani };
    if (memcmp(g_xx21_pts, (const void *)(uintptr_t)0x534100u, sizeof g_xx21_pts))
        rh_fatal("port table: sub 21's sprite points differ from retail");
}
