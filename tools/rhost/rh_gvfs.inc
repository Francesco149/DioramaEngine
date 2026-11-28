/* rh_gvfs.inc — included by rh_hooks.c after rh_gfile.inc: the archive VFS's mounts (src/nnk.c: 0x4d3450 base, 0x4d3850
 * overlay, 0x4d2d80 the index load, 0x4d3020 the slot open, 0x4d2f50 the grow, 0x4d2f40 the qsort order, 0x4d30f0 the
 * release), the scratch block (src/system.c 0x4cf8f0 / 0x4cf920 on retail's globals), the unpack (src/unpack.c 0x4c1f00,
 * src/gactnew.c's release 0x4c1de0, the name 0x4c36d0) and its loaders: the sprite archive 0x401540 (src/ani.c), the .aso
 * open 0x4017b0 / load 0x401e90 and the scene file 0x43d210 (src/gactnew.c). Entry hooks (replace): the callers' gates
 * (rh_gengine.inc's mounts now call the port directly; rh_gdata / rh_gcache / rh_gmisc2 / rh_gactnew / rh_gplstate /
 * rh_gmisc / ani_get's b_ani_load) land on these. Every Win32 call through retail's IAT (rh_files.c's hermetic overrides);
 * heap blocks through g_sys (retail's new[] / delete[]). One kind of gate left: the unpack's inflate 0x4c1df0 (its zlib's
 * alloc gates need their context, rh_zinflate.inc) and the loaders' unpack 0x4c1f00 (the same, below it), each gated at the
 * call site's emulated ESP (tools/ida/spdelta.py depths):
 *   GC_UL    0x4c1f00: push ebp; and esp, ~7 — 0x4c1fbe → 0x4c1df0 at the aligned base − 0x57c (2 arguments).
 *   GC_ANIL  0x401540: SEH, sub 228h, 4 pushes, cookie — 0x40163d → 0x4c1f00 at entry − 0x24c (1; ECX the handle).
 *   GC_SCNF  0x43d210: push ebp; and esp, ~7 — 0x43d232 → 0x4c1f00 at the aligned base − 0x544 (1).
 *   GC_AOPEN 0x4017b0: SEH, sub 110h, 3 pushes, cookie — 0x40182e → 0x4c1f00 at entry − 0x130 (1); entered from 0x401e90's
 *            port (GC_ALOAD) at 0x401ed1: its entry − 0x110 − 4. */
#include "gactnew.h"
#define U(x) ((uint32_t)(uintptr_t)(x))
static long g_vfg[8];
static uint32_t vf_ctx(int kind, const char *what)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) return g_gc_esp[g_gc_n - 1];
    if (kind == GC_AOPEN && g_gc_n && g_gc_kind[g_gc_n - 1] == GC_ALOAD) return g_gc_esp[g_gc_n - 1] - 0x110u - 4u;   /* 0x401ed1 */
    rh_fatal("gates: %s outside its function (context %d, want %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1, kind);
    return 0;
}
static int32_t b_vf_inflate(void *dst, nnk_file *f)                                                 /* 0x4c1fbe → 0x4c1df0 */
{
    g_vfg[0]++;
    const uint32_t a[2] = { U(dst), U(f) };
    return (int32_t)gate_call(0x4c1df0u, ((vf_ctx(GC_UL, "the unpack's inflate") - 4u) & ~7u) - 0x57cu + 8u, 0, a, 2);
}
static void *b_vf_ani_unpack(void *u, const char *n)                                                /* 0x40163d → 0x4c1f00 */
{
    g_vfg[1]++;
    const uint32_t a[1] = { U(n) };
    return (void *)(uintptr_t)gate_call(0x4c1f00u, vf_ctx(GC_ANIL, "the sprite archive's unpack") - 0x24cu + 4u, U(u), a, 1);
}
static void *b_vf_sf_unpack(unpack_buf *u, const char *n)                                          /* 0x43d232 → 0x4c1f00 */
{
    g_vfg[2]++;
    const uint32_t a[1] = { U(n) };
    return (void *)(uintptr_t)gate_call(0x4c1f00u, ((vf_ctx(GC_SCNF, "the scene file's unpack") - 4u) & ~7u) - 0x544u + 4u, U(u), a, 1);
}
static void *b_vf_ao_unpack(unpack_buf *u, const char *n)                                          /* 0x40182e → 0x4c1f00 */
{
    g_vfg[3]++;
    const uint32_t a[1] = { U(n) };
    return (void *)(uintptr_t)gate_call(0x4c1f00u, vf_ctx(GC_AOPEN, "the .aso's unpack") - 0x130u + 4u, U(u), a, 1);
}
/* the ani_load shadow's private unpack (rh_hooks.c post_ani_load): the port's own chain, no gates (zlib: the host heap) */
static void *vf_direct_unpack(void *u, const char *n) { return unpack_load((unpack_buf *)u, n); }
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gvfs_bind(void)
{
    nnk_calls *c = &g_nnk_calls;
    c->li_open = c->so_open = IAT(__typeof__(*c->li_open), 0x52b224u);
    c->li_size = IAT(__typeof__(*c->li_size), 0x52b07cu);
    c->li_read = c->rd_read = IAT(__typeof__(*c->li_read), 0x52b084u);
    c->li_close = c->rl_close_map = c->rl_close_file = IAT(__typeof__(*c->li_close), 0x52b240u);
    c->so_map = IAT(__typeof__(*c->so_map), 0x52b1f4u);
    c->so_view = IAT(__typeof__(*c->so_view), 0x52b1f8u);
    c->rl_unmap = IAT(__typeof__(*c->rl_unmap), 0x52b1fcu);
    c->rd_readex = IAT(__typeof__(*c->rd_readex), 0x52b088u);
    c->rd_wait = c->rd_yield = IAT(__typeof__(*c->rd_wait), 0x52b20cu);
    c->rd_done = (LPOVERLAPPED_COMPLETION_ROUTINE)(uintptr_t)0x4c1a80u;
    c->rd_seek = IAT(__typeof__(*c->rd_seek), 0x52b080u);
    g_nnk_os_index = (const uint32_t *)(uintptr_t)0x5dac1cu;
    /* g_system: rh_gsystem.inc */
    g_unpack_ld_calls.inflate = b_vf_inflate;
    g_ani_calls.unpack = b_vf_ani_unpack;
    g_gactnew_ld_calls = (gactnew_ld_calls){ b_vf_sf_unpack, b_vf_ao_unpack };
}
#undef IAT
/* ---- the hook rows: H_VF_* (replace, entry hooks; pops = retn bytes) ---- */
static long g_vfh[16];
static void rep_vfs(hframe *f)
{
    const uint32_t *a = f->a;
#define P(i) ((void *)(uintptr_t)a[i])
#define CTX(kind, expr) do { gc_push(kind, f->esp); expr; gc_pop(); } while (0)
    switch (f->h->va) {
    case 0x4d3450u: g_vfh[0]++; f->r_eax = (uint32_t)nnk_mount_base((nnk_vfs *)(uintptr_t)f->ecx, (const char *)P(0), a[1]); break;
    case 0x4d3850u: g_vfh[1]++; f->r_eax = (uint32_t)nnk_mount_overlay((nnk_vfs *)(uintptr_t)f->ecx, (const char *)P(0), a[1]); break;
    case 0x4d2d80u: g_vfh[2]++;
        f->r_eax = (uint32_t)nnk_load_index((const char *)P(0), (nnk_rec **)P(1), (char **)P(2), (uint32_t *)P(3), (uint32_t *)P(4)); break;
    case 0x4d3020u: g_vfh[3]++; f->r_eax = (uint32_t)nnk_slot_open((nnk_slot *)(uintptr_t)f->ecx, (const char *)P(0), a[1]); break;
    case 0x4d2f50u: g_vfh[4]++; nnk_grow((nnk_vfs *)(uintptr_t)f->ecx, a[0], a[1]); break;
    case 0x4d2f40u: g_vfh[5]++; f->r_eax = (uint32_t)nnk_cmp_hash(P(0), P(1)); break;
    case 0x4d30f0u: g_vfh[6]++; nnk_release((nnk_vfs *)(uintptr_t)f->ecx); break;
    case 0x4cf8f0u: g_vfh[7]++; f->r_eax = U(scratch_take(a[0])); break;
    case 0x4cf920u: g_vfh[8]++; f->r_eax = U(scratch_give(P(0))); break;
    case 0x4c1f00u: g_vfh[9]++; CTX(GC_UL, f->r_eax = U(unpack_load((unpack_buf *)(uintptr_t)f->ecx, (const char *)P(0)))); break;
    case 0x4c1de0u: g_vfh[10]++; scene_file_free((unpack_buf *)(uintptr_t)f->ecx); f->r_eax = A(((unpack_buf *)(uintptr_t)f->ecx)->data); break;
    case 0x4c36d0u: g_vfh[11]++; path_z((char *)P(0), (const char *)P(1)); f->r_eax = (uint32_t)strlen((const char *)P(0)); break;
    case 0x401540u: g_vfh[12]++; CTX(GC_ANIL, f->r_eax = (uint32_t)ani_load((ani_file *)(uintptr_t)f->ecx, (int32_t)a[0])); break;
    case 0x4017b0u: g_vfh[13]++; CTX(GC_AOPEN, f->r_eax = (uint32_t)aso_open((aso_file *)(uintptr_t)f->ecx, (const char *)P(0))); break;
    case 0x401e90u: g_vfh[14]++; CTX(GC_ALOAD, f->r_eax = (uint32_t)aso_load((aso_file *)(uintptr_t)f->ecx, (int32_t)a[0])); break;
    case 0x43d210u: g_vfh[15]++;
        CTX(GC_SCNF, f->r_eax = U(scene_file_load((unpack_buf *)(uintptr_t)f->ecx, (uint32_t *)(uintptr_t)f->edx, (const char *)P(0), a[1], a[2],
                                                  a[3], (int32_t)a[4]))); break;
    default: rh_fatal("rep_vfs: no port for %08x", f->h->va);
    }
#undef CTX
#undef P
}
static void gvfs_note(void)
{
    long any = 0;
    for (int i = 0; i < 16; i++) any |= g_vfh[i];
    if (any)
        rh_log("hook-note gvfs: mount %ld overlay %ld index %ld slot %ld grow %ld cmp %ld release %ld take %ld give %ld unpack %ld free %ld "
               "path_z %ld ani_load %ld aso_open %ld aso_load %ld scene_file %ld; gates inflate %ld ani %ld scene %ld aso %ld\n",
               g_vfh[0], g_vfh[1], g_vfh[2], g_vfh[3], g_vfh[4], g_vfh[5], g_vfh[6], g_vfh[7], g_vfh[8], g_vfh[9], g_vfh[10], g_vfh[11],
               g_vfh[12], g_vfh[13], g_vfh[14], g_vfh[15], g_vfg[0], g_vfg[1], g_vfg[2], g_vfg[3]);
}
#undef U
