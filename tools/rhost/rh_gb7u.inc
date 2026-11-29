/* rh_gb7u.inc — GoBoss7 (Galba-Roa): the update 0x4831c0 and its helpers (src/gboss7.c): its retail call gates, the contexts its ported callees with gates of
 * their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb7u_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB7U .. GC_GB7U_END, bs_site counters 100..199. */
static void gb7u_bind(void) {}
static void rep_gb7u(hframe *f)
{
    switch (f->h->va) {
    default: rh_fatal("rep_gb7u: no row %08x", f->h->va);
    }
}
