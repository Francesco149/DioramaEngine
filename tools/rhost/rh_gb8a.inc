/* rh_gb8a.inc — GoBoss8 (the Ark): the AI 0x48b190 (src/gboss8a.c): its retail call gates, the contexts its ported callees with gates of
 * their own need, its refs bound to retail, its hooks' bodies (rows: rh_gb8a_rows.h). Included by rh_hooks.c after
 * rh_gboss.inc (bs_site / bs_f / BS_FX / gate_call / gc_push); contexts GC_GB8A .. GC_GB8A_END, bs_site counters 250..319. */
static void gb8a_bind(void) {}
static void rep_gb8a(hframe *f)
{
    switch (f->h->va) {
    default: rh_fatal("rep_gb8a: no row %08x", f->h->va);
    }
}
