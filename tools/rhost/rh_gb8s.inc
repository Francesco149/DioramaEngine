/* rh_gb8s.inc — GoBoss8 (the Ark): set-up, constructor / destructors, draw, script command (src/gboss8s.c): its retail call gates, the contexts its ported callees with gates of
 * their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb8s_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB8S .. GC_GB8S_END, bs_site counters 430..499. */
static void gb8s_bind(void) {}
static void rep_gb8s(hframe *f)
{
    switch (f->h->va) {
    default: rh_fatal("rep_gb8s: no row %08x", f->h->va);
    }
}
