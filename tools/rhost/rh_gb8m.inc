/* rh_gb8m.inc — GoBoss8 (the Ark): the pose / transforms 0x488b30 and the contexts' material step 0x4e3d60 (src/gboss8m.c):
 * no retail call gates (every callee is ported without gates of its own: 0x4e8850, 0x420050, 0x41fad0, 0x4039a0's body,
 * d3dx9_43), its refs bound to retail, its hooks' bodies (rows: rh_gb8m_rows.h). Included by rh_hooks.c after rh_gboss.inc;
 * context GC_B8POSE (= GC_GB8M) pushed at the pose's entry for any later gate; bs_site counters 320..359 unused. */
#include "gboss8m.h"
enum { GC_B8POSE = GC_GB8M };
static void gb8m_bind(void)
{
    bs8m_refs *r = &g_bs8m;
    r->ring_mats = (float *)(uintptr_t)0x5a1460u;
    r->orb_mats = (float *)(uintptr_t)0x5a1c20u;
    r->beam_mat = (float *)(uintptr_t)0x5a1be0u;
    r->axis_beam = (float *)(uintptr_t)0x5a1ce0u;
    r->axis_ring = (float *)(uintptr_t)0x5a1cecu;
    r->guard = (uint32_t *)(uintptr_t)0x5a1cf8u;
    r->orb_on = (const int32_t *)(uintptr_t)0x5a1330u;
    r->beam_on = (const int32_t *)(uintptr_t)0x5a1340u;
}
static void rep_gb8m(hframe *f)
{
    switch (f->h->va) {
    case 0x488b30u: gc_push(GC_B8POSE, f->esp); boss8m_pose((void *)(uintptr_t)f->ecx); gc_pop(); break;
    case 0x4e3d60u: { float dt; memcpy(&dt, &f->a[0], 4); boss8m_mat_step((rmesh_ctx *)(uintptr_t)f->ecx, dt); break; }
    default: rh_fatal("rep_gb8m: no row %08x", f->h->va);
    }
}
