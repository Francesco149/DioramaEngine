/* rh_gaistep.inc — included by rh_hooks.c: the retail call gates of src/gaistep.c. Each function's entry hook pushes its
 * context (GC_AISTEP for 0x454f10, GC_AIHIT for 0x454a00, GC_AIDIE for 0x4556d0) with its entry ESP; a gate's ESP = that −
 * the site's frame (before its argument pushes). Frames: 0x454f10 sub esp, 0ECh + esi (0xF0); 0x454a00 sub esp, 34h + ebx,
 * esi, edi (0x40; its drop loop + ebp: 0x44; 0x46c840 after 0x46c880's unpopped argument: 0x44); 0x4556d0 push ecx + ebx,
 * esi, edi (0x10; kind 72's loop + ebp: 0x14; its tail jmp to 0x437790 at its entry ESP). The port-to-port calls into
 * 0x454a00 (`sub esp, 8` + fstp: two dwords) give it the entry ESP retail's call would: 0x454f10's − 0xF0 − 8 − 4,
 * 0x4556d0's − 0x10 − 8 − 4. */
static long g_gsg[18];   /* hit_se fx_dead fx_dead2 burst drop drop_extra blood_dead gold emel fx blood die_se fx_free end_se
                         * fx_free_n end; hit_p hit_d */
static uint32_t gate_sp_gs(int k, int kind, uint32_t below)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: a gaistep call site outside its function (%d)", k);
    g_gsg[k]++;
    return g_gc_esp[g_gc_n - 1] - below;
}
static void *gs_fx(uint32_t sp, int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c,
                   const void *stats, float d, float e, int32_t f, int32_t g, int32_t h)
{
    uint32_t w[12] = { (uint32_t)id, A(at), A(rot), A(scale), (uint32_t)b, (uint32_t)c, A(stats), 0, 0, (uint32_t)f, (uint32_t)g,
                       (uint32_t)h };
    memcpy(&w[7], &d, 4); memcpy(&w[8], &e, 4);
    return (void *)(uintptr_t)gate_call(0x429a20u, sp, 0, w, 12);
}
static void gs_drop(uint32_t sp, const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t b, int32_t c, int32_t d)
{
    const uint32_t v[7] = { A(ids), n, count, A(at), (uint32_t)b, (uint32_t)c, (uint32_t)d };
    gate_call(0x4a87a0u, sp, 0, v, 7);
}
static uint8_t gs_blood(uint32_t sp, uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at,
                        float a8, int32_t a9, int32_t a10)
{
    uint32_t v[10] = { kind, rgb, (uint32_t)a3, (uint32_t)a4, 0, 0, A(at), 0, (uint32_t)a9, (uint32_t)a10 };
    memcpy(&v[4], &a5, 4); memcpy(&v[5], &a6, 4); memcpy(&v[7], &a8, 4);
    return (uint8_t)gate_call(0x4aaa60u, sp, 0, v, 10);
}
static void gs_se(uint32_t sp, int32_t id, const float *at) { const uint32_t v[2] = { (uint32_t)id, A(at) }; gate_call(0x4432f0u, sp, 0, v, 2); }
/* 0x454f10 */
static void b_gs_se_454f51(int32_t id, const float *at) { gs_se(gate_sp_gs(0, GC_AISTEP, 0xf0), id, at); }
/* 0x454a00 */
static void *b_gs_fx_454b5f(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats,
                            float d, float e, int32_t f, int32_t g, int32_t h)
{ return gs_fx(gate_sp_gs(1, GC_AIHIT, 0x40), id, at, rot, scale, b, c, stats, d, e, f, g, h); }
static void *b_gs_fx_454b9b(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats,
                            float d, float e, int32_t f, int32_t g, int32_t h)
{ return gs_fx(gate_sp_gs(2, GC_AIHIT, 0x40), id, at, rot, scale, b, c, stats, d, e, f, g, h); }
static void b_gs_burst_454bfa(int32_t a, uint32_t b, int32_t c, int32_t d, int32_t e, int32_t f, const float *at, float yaw, float g,
                              float h, float i)
{
    uint32_t v[11] = { (uint32_t)a, b, (uint32_t)c, (uint32_t)d, (uint32_t)e, (uint32_t)f, A(at), 0, 0, 0, 0 };
    memcpy(&v[7], &yaw, 4); memcpy(&v[8], &g, 4); memcpy(&v[9], &h, 4); memcpy(&v[10], &i, 4);
    gate_call(0x4ab970u, gate_sp_gs(3, GC_AIHIT, 0x40), 0, v, 11);
}
static void b_gs_drop_454ced(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t b, int32_t c, int32_t d)
{ gs_drop(gate_sp_gs(4, GC_AIHIT, 0x44), ids, n, count, at, b, c, d); }
static void b_gs_drop_454d6d(const int32_t *ids, uint32_t n, uint32_t count, const float *at, int32_t b, int32_t c, int32_t d)
{ gs_drop(gate_sp_gs(5, GC_AIHIT, 0x40), ids, n, count, at, b, c, d); }
static uint8_t b_gs_blood_454dc7(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                                 int32_t a9, int32_t a10)
{ return gs_blood(gate_sp_gs(6, GC_AIHIT, 0x40), kind, rgb, a3, a4, a5, a6, at, a8, a9, a10); }
static uint8_t b_gs_gold_454dd6(int32_t x) { const uint32_t v[1] = { (uint32_t)x }; return (uint8_t)gate_call(0x46c880u, gate_sp_gs(7, GC_AIHIT, 0x40), 0, v, 1); }
static uint8_t b_gs_emel_454de2(int32_t x) { const uint32_t v[1] = { (uint32_t)x }; return (uint8_t)gate_call(0x46c840u, gate_sp_gs(8, GC_AIHIT, 0x44), 0, v, 1); }
static void *b_gs_fx_454df8(int32_t id, const float *at, const float *rot, const float *scale, int32_t b, int32_t c, const void *stats,
                            float d, float e, int32_t f, int32_t g, int32_t h)
{ return gs_fx(gate_sp_gs(9, GC_AIHIT, 0x40), id, at, rot, scale, b, c, stats, d, e, f, g, h); }
static uint8_t b_gs_blood_454e71(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                                 int32_t a9, int32_t a10)
{ return gs_blood(gate_sp_gs(10, GC_AIHIT, 0x40), kind, rgb, a3, a4, a5, a6, at, a8, a9, a10); }
/* 0x4556d0 */
static void b_gs_se_455758(int32_t id, const float *at) { gs_se(gate_sp_gs(11, GC_AIDIE, 0x10), id, at); }
static void b_gs_free_455776(void *o) { const uint32_t v[1] = { A(o) }; gate_call(0x4286d0u, gate_sp_gs(12, GC_AIDIE, 0x10), 0, v, 1); }
static void b_gs_se_45597c(int32_t id, const float *at) { gs_se(gate_sp_gs(13, GC_AIDIE, 0x10), id, at); }
static void b_gs_free_455a62(void *o) { const uint32_t v[1] = { A(o) }; gate_call(0x4286d0u, gate_sp_gs(14, GC_AIDIE, 0x14), 0, v, 1); }
static void b_gs_end_455c0b(void)   /* a tail jmp: the callee's entry ESP = 0x4556d0's (a call at entry + 4); its return slot
                                     * [entry] kept around the gate (as tail_gate) */
{
    const uint32_t sp = gate_sp_gs(15, GC_AIDIE, (uint32_t)-4), ret = G32(sp - 4);
    gate_call(0x437790u, sp, 0, NULL, 0);
    G32(sp - 4) = ret;
}
/* the port's own calls into the hit reaction: its entry context from the caller's */
static void b_gs_hit_p(gplayer *a, float lo, float hi) { gc_push(GC_AIHIT, gate_sp_gs(16, GC_AISTEP, 0xf0) - 8u - 4u); ai_hit(a, lo, hi); gc_pop(); }
static void b_gs_hit_d(gplayer *a, float lo, float hi) { gc_push(GC_AIHIT, gate_sp_gs(17, GC_AIDIE, 0x10) - 8u - 4u); ai_hit(a, lo, hi); gc_pop(); }
static void bind_gaistep(void)
{
    g_gaistep = (gaistep_refs){ (const uint8_t *)(uintptr_t)0x5676b3u, (int32_t *)(uintptr_t)0x579ac8u };
    g_gaistep_calls = (gaistep_calls){ b_gs_se_454f51, b_gs_fx_454b5f, b_gs_fx_454b9b, b_gs_burst_454bfa, b_gs_drop_454ced,
                                       b_gs_drop_454d6d, b_gs_blood_454dc7, b_gs_gold_454dd6, b_gs_emel_454de2, b_gs_fx_454df8,
                                       b_gs_blood_454e71, b_gs_se_455758, b_gs_free_455776, b_gs_se_45597c, b_gs_free_455a62,
                                       b_gs_end_455c0b, b_gs_hit_p, b_gs_hit_d };
}
