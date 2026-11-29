/* rh_gb8m.inc — GoBoss8 (the Ark): the pose / transforms 0x488b30 (src/gboss8m.c): its retail call gates, the contexts its ported callees with gates of
 * their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb8m_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB8M .. GC_GB8M_END, bs_site counters 320..359. */
static void gb8m_bind(void) {}
static void rep_gb8m(hframe *f)
{
    switch (f->h->va) {
    default: rh_fatal("rep_gb8m: no row %08x", f->h->va);
    }
}
