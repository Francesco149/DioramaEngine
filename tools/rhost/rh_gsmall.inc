/* rh_gsmall.inc — included by rh_hooks.c after rh_gapp.inc: small leaves the standalone survey found behind gates (the
 * ported callers' gates into them now land on their ports): the lag reset 0x4d3bf0 (rinput.c), the top frame's state
 * 0x40b180 (gmisc.c), the extension 0x4c3de0 (strutil.c; _mbsrchr: the port's mbcs.c), the triangle lists' blocks 0x4f12e0
 * (gboot.c; new[] through g_sys), DisableMovies 0x4d6fe0 (rdevice.c), the empty 0x4bb5b0 (gwnddemo.c) and GoActor's empty
 * state 2 0x44cfc0 (gdispatch.c), GoXx sub 28's set-up 0x4a2600 and sub 30 (0x4a7a90, its record callback 0x4a4750: gxx2.c)
 * — entry hooks, no gates; the path composer 0x4c3c90 (strutil.c) too; and the collision part's file (gres.c: the load
 * 0x4eb2c0, the parse 0x4eb110 — gated below; the tree's init 0x4e8cd0, FLIRT-flagged as the CRT's, called by the port
 * directly, no row). */
static long g_smh[16], g_cpg[8];
/* the collision part's load 0x4eb2c0 (GC_COLL) and parse 0x4eb110 (GC_COLP): gres.c — their callees with gates of their own
 * (and the CRT's operator new / delete) gated at the sites (tools/ida/spdelta.py) */
static uint32_t cp_sp(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (context %d, want %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1, kind);
    g_cpg[k]++;
    return g_gc_esp[g_gc_n - 1] - depth + 4u * n;
}
static void b_cp_tree_free(coct_tree *t) { gate_call(0x4e9560u, cp_sp(0, GC_COLP, 0x38, 0, "0x4eb158 → 0x4e9560"), A(t), NULL, 0); }
static void b_cp_delete(void *p) { const uint32_t a[1] = { A(p) }; gate_call(0x4f5f4du, cp_sp(1, GC_COLP, 0x3c, 1, "0x4eb15e → 0x4f5f4d"), 0, a, 1); }
static void *b_cp_tree_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, cp_sp(2, GC_COLP, 0x4c, 1, "0x4eb215 → 0x4f87fa"), 0, a, 1); }
static void *b_cp_root_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, cp_sp(3, GC_COLP, 0x3c, 1, "0x4eb266 → 0x4f87fa"), 0, a, 1); }
static int32_t b_cp_load(coct_node *nd, const uint8_t **src, uint8_t *tris)
{ const uint32_t a[2] = { A(src), A(tris) }; return (int32_t)gate_call(0x4eaef0u, cp_sp(4, GC_COLP, 0x40, 2, "0x4eb298 → 0x4eaef0"), A(nd), a, 2); }
static void *b_cl_unpack(void *u, const char *n) { const uint32_t a[1] = { A(n) }; return (void *)(uintptr_t)gate_call(0x4c1f00u, cp_sp(5, GC_COLL, 0x40, 1, "0x4eb321 → 0x4c1f00"), A(u), a, 1); }
static int32_t b_cl_parse_z(cpart *p, const uint8_t *s, void *o)
{ const uint32_t a[2] = { A(s), A(o) }; return (int32_t)gate_call(0x4eb110u, cp_sp(6, GC_COLL, 0x44, 2, "0x4eb34d → 0x4eb110"), A(p), a, 2); }
static int32_t b_cl_parse(cpart *p, const uint8_t *s, void *o)
{ const uint32_t a[2] = { A(s), A(o) }; return (int32_t)gate_call(0x4eb110u, cp_sp(7, GC_COLL, 0x44, 2, "0x4eb3e0 → 0x4eb110"), A(p), a, 2); }
static void gsmall_bind(void)
{
    g_gres_col_calls = (gres_col_calls){ b_cp_tree_free, b_cp_delete, b_cp_tree_new, b_cp_root_new, b_cp_load, b_cl_unpack, b_cl_parse_z, b_cl_parse };
}
static void rep_gsmall(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x4d3bf0u: g_smh[0]++; f->r_eax = A(input_lag_reset()); break;
    case 0x40b180u: g_smh[1]++; f->r_eax = top_set0((void *)(uintptr_t)f->ecx, (int32_t)a[0]); break;
    case 0x4c3de0u: g_smh[2]++; path_set_ext((char *)(uintptr_t)a[0], (const char *)(uintptr_t)a[1]); break;
    case 0x4f12e0u: g_smh[3]++; trilist_alloc((rtrilist *)(uintptr_t)f->ecx, a[0]); f->r_eax = 0; break;
    case 0x4d6fe0u: g_smh[4]++; f->r_eax = (f->r_eax & ~0xffu) | rd_no_video(); break;
    case 0x4bb5b0u: g_smh[5]++; store_stub(); break;
    case 0x44cfc0u: g_smh[6]++; actor_state2((void *)(uintptr_t)f->ecx); break;
    case 0x4c3c90u: g_smh[10]++; f->r_eax = path_compose((char *)(uintptr_t)a[0], (const char *)(uintptr_t)a[1], (const char *)(uintptr_t)a[2],
                                          (const char *)(uintptr_t)a[3]); break;
    case 0x4eb2c0u: g_smh[11]++; gc_push(GC_COLL, f->esp); f->r_eax = (uint32_t)col_load((cpart *)(uintptr_t)f->ecx, (const char *)(uintptr_t)a[0],
                                                                         (void *)(uintptr_t)a[1]); gc_pop(); break;
    case 0x4eb110u: g_smh[12]++; gc_push(GC_COLP, f->esp); f->r_eax = (uint32_t)col_parse((cpart *)(uintptr_t)f->ecx, (const uint8_t *)(uintptr_t)a[0],
                                                                          (void *)(uintptr_t)a[1]); gc_pop(); break;
    case 0x4a2600u: g_smh[7]++; f->r_eax = xx_ripples_setup((gxx *)(uintptr_t)f->ecx, (const uint32_t *)(uintptr_t)a[0]); break;
    case 0x4a7a90u: g_smh[8]++; xx_fade_update((gxx *)(uintptr_t)f->ecx); break;
    case 0x4a4750u: g_smh[9]++; xx_fade_draw((drawrec *)(uintptr_t)a[0], (gxx *)(uintptr_t)a[1]); break;
    default: rh_fatal("rep_gsmall: no port for %08x", f->h->va);
    }
}
static void gsmall_note(void)
{
    long any = 0;
    for (int i = 0; i < 14; i++) any |= g_smh[i];
    if (any)
        rh_log("hook-note gsmall: lag %ld top %ld ext %ld tris %ld no_video %ld stub %ld actor_state2 %ld xx28 %ld xx30 %ld/%ld path %ld col %ld/%ld/%ld\n", g_smh[0],
               g_smh[1], g_smh[2], g_smh[3], g_smh[4], g_smh[5], g_smh[6], g_smh[7], g_smh[8], g_smh[9], g_smh[10], g_smh[11], g_smh[12], g_smh[13]);
}
