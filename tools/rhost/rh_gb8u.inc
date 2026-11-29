/* rh_gb8u.inc — GoBoss8 (the Ark): the update 0x48ce10 and its combat helpers (src/gboss8.c): its retail call gates, the contexts its ported callees with gates of
 * their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb8u_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB8U .. GC_GB8U_END, bs_site counters 360..429. */
static void gb8u_bind(void) {}
static void rep_gb8u(hframe *f)
{
    switch (f->h->va) {
    default: rh_fatal("rep_gb8u: no row %08x", f->h->va);
    }
}
