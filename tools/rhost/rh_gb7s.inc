/* rh_gb7s.inc — GoBoss7 (Galba-Roa): set-up, constructor / destructors, draw, script command (src/gboss7s.c): its retail call gates, the contexts its ported callees with gates of
 * their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb7s_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB7S .. GC_GB7S_END, bs_site counters 200..249. */
static void gb7s_bind(void) {}
static void rep_gb7s(hframe *f)
{
    switch (f->h->va) {
    default: rh_fatal("rep_gb7s: no row %08x", f->h->va);
    }
}
