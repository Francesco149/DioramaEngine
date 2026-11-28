/* rh_gactnew.inc — included by rh_hooks.c after rh_gplstate.inc (it uses gate_call, gc_push, gate_sp_ee / gate_sp_ef /
 * gate_sp_mapload): the retail call gates of src/gactnew.c (GoActor's creation and placement), the contexts its ported callees
 * with gates of their own need, and the ported callers' 0x453e80 / 0x43f4a0 calls into the port. Contexts — the entry ESP of
 * the function whose call sites run next; a call site's ESP = it − the frame there (before the argument pushes), a callee's
 * entry = that − 4 × its arguments − 4:
 *   GC_ACTINIT  0x449d20: push −1 / SEH / fs:0, sub esp 0Ch, ebx ebp esi edi, cookie (0x2C) — 0x449b20's entry − 0x30.
 *   GC_ACTANIM  0x449b20: ebx esi edi (0xC) — 0x4042c0's entry − 0x14 (one argument), 0x4020a0's − 0x14, 0x401cd0's − 0x18
 *               (0x4020a0's argument still pushed), 0x449050's − 0x1C (both still pushed).
 *   GC_CHANINIT 0x4042c0: push ebp; and esp, ~7; sub esp 544h; ebx esi edi — its body ((entry − 4) & ~7) − 0x550; 0x4020a0's
 *               and 0x401cd0's entries body − 8 (the first's argument popped before the second).
 *   GC_PRELOAD  0x449050: 4 pushes (0x10; its early return before them) — 0x4020a0's entry − 0x18, 0x401cd0's − 0x1C.
 *   GC_SPAWNC   0x453e80 and GC_SPAWN 0x453bf0: push −1 / SEH / fs:0, sub esp 10h, 4 pushes, cookie (0x30) — 0x449d20's
 *               entry − 0x48 (5 arguments), 0x42f5e0's − 0x40 (3).
 *   GC_PLPLACE  0x43f4a0: push −1 / SEH / fs:0, sub esp 10h, 3 pushes, cookie (0x2C) — 0x449d20's entry − 0x44, 0x434c40's
 *               − 0x34 (its float), 0x42ecf0's − 0x30.
 *   GC_CURTURN  0x434c40: push ecx, esi, edi (0xC; the fsin / fcos wrappers' slots popped by their retn 4) — the gate 0x434ca1
 *               (→ 0x4d3c40, 4 arguments) at − 0xC.
 *   GC_MAPPLACE 0x43f670: push −1 / SEH / fs:0, sub esp 130h (a cookie inside), 4 pushes, cookie (0x150) — the gate 0x43f707
 *               (→ 0x43d210: ECX the handle, EDX the header, 5 arguments) at − 0x164 (sprintf's 5 still pushed), 0x43f762 /
 *               0x43f951 (→ 0x4c1de0, ECX the handle) at − 0x150; 0x43f4a0's entry − 0x15C (2), 0x449d20's − 0x168, 0x42f5e0's
 *               − 0x160.
 * 0x43d210 is the port's scene_file_load and 0x4c1de0 its scene_file_free, but both run on retail's scratch block (the port's
 * system.c block is its own): gated, never hook rows. */
#include "gactnew.h"
static long g_an[32];                     /* one counter per call pointer, in the struct's order; 23.. the callers' */
static uint32_t an_ctx(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (%d; context %d)", what, k, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_an[k]++;
    return g_gc_esp[g_gc_n - 1];
}
/* gate_call with EDX too (0x43d210 takes the handle in ECX, the header in EDX) */
static uint32_t __attribute__((noinline)) gate_call_cd(uint32_t fn, uint32_t sp, uint32_t ecx, uint32_t edx, const uint32_t *a, int n)
{
    RH_GATE_NOTE(fn);
    rh_scrub_gate(sp);
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    uint32_t here, old = g_hook_top, r;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    g_hook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        : "=a"(r), "+c"(ecx), "+d"(edx) : [top] "r"(top), [fn] "r"(fn) : "esi", "memory", "cc");
    g_hook_top = old;
    return r;
}
static aso_file *an_aso(uint32_t e, int32_t k) { gc_push(GC_ASO, e); aso_file *r = aso_get(k); gc_pop(); return r; }
static ani_file *an_ani(uint32_t e, int32_t id) { gc_push(GC_ANI, e); ani_file *r = ani_get(id); gc_pop(); return r; }
static int32_t an_init(uint32_t e, gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)
{ gc_push(GC_ACTINIT, e); const int32_t r = actor_init(a, id, st, kind, aso, side); gc_pop(); return r; }
static void an_stats(uint32_t e, gplayer *a, uint32_t rec, uint32_t lv) { gc_push(GC_ESTAT, e); enemy_stats(a, rec, lv); gc_pop(); }
/* 0x449d20 */
static void b_an_anim(gplayer *a)                                                                   /* 0x44a1db → 0x449b20 */
{ gc_push(GC_ACTANIM, an_ctx(0, GC_ACTINIT, "the actor init's sprite") - 0x30u); actor_anim_init(a); gc_pop(); }
/* 0x449b20 */
static int32_t b_an_chan(gchan *c, int32_t aso)                                                     /* 0x449b4c → 0x4042c0 */
{ gc_push(GC_CHANINIT, an_ctx(1, GC_ACTANIM, "the sprite's channel init") - 0x14u); const int32_t r = chan_init(c, aso); gc_pop(); return r; }
static aso_file *b_an_anim_aso(int32_t k) { return an_aso(an_ctx(2, GC_ACTANIM, "the sprite's .aso") - 0x14u, k); }   /* 0x449b73 */
static ani_file *b_an_anim_ani(int32_t id) { return an_ani(an_ctx(3, GC_ACTANIM, "the sprite's archive") - 0x18u, id); }   /* 0x449b7f */
static void b_an_preload(int32_t kind)                                                              /* 0x449b8b → 0x449050 */
{ gc_push(GC_PRELOAD, an_ctx(4, GC_ACTANIM, "the kind's preload") - 0x1cu); actor_preload(kind); gc_pop(); }
/* 0x4042c0 */
static uint32_t an_chan_body(int k, const char *what) { return ((an_ctx(k, GC_CHANINIT, what) - 4u) & ~7u) - 0x550u; }
static aso_file *b_an_chan_aso(int32_t k) { return an_aso(an_chan_body(5, "the channel's .aso") - 8u, k); }        /* 0x4042eb */
static ani_file *b_an_chan_ani(int32_t id) { return an_ani(an_chan_body(6, "the channel's archive") - 8u, id); }   /* 0x4043f6 */
/* 0x449050 */
static aso_file *b_an_pre_aso(int32_t k) { return an_aso(an_ctx(7, GC_PRELOAD, "a preload's .aso") - 0x18u, k); }      /* 0x449495 */
static ani_file *b_an_pre_ani(int32_t id) { return an_ani(an_ctx(8, GC_PRELOAD, "a preload's archive") - 0x1cu, id); }  /* 0x4494a1 */
/* 0x453e80, 0x453bf0 */
static int32_t b_an_child_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)          /* 0x453f1b */
{ return an_init(an_ctx(9, GC_SPAWNC, "the child spawn's init") - 0x48u, a, id, st, kind, aso, side); }
static void b_an_child_stats(gplayer *a, uint32_t rec, uint32_t lv)                                  /* 0x453f64 */
{ an_stats(an_ctx(10, GC_SPAWNC, "the child spawn's stats") - 0x40u, a, rec, lv); }
static int32_t b_an_spawn_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)          /* 0x453c92 */
{ return an_init(an_ctx(11, GC_SPAWN, "the spawn's init") - 0x48u, a, id, st, kind, aso, side); }
static void b_an_spawn_stats(gplayer *a, uint32_t rec, uint32_t lv)                                  /* 0x453cd5 */
{ an_stats(an_ctx(12, GC_SPAWN, "the spawn's stats") - 0x40u, a, rec, lv); }
/* 0x43f4a0 */
static int32_t b_an_pl_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)             /* 0x43f597 */
{ return an_init(an_ctx(13, GC_PLPLACE, "the player placement's init") - 0x44u, a, id, st, kind, aso, side); }
static void b_an_pl_cursor(rcursor *o, float yaw)                                                   /* 0x43f5ed → 0x434c40 */
{ gc_push(GC_CURTURN, an_ctx(14, GC_PLPLACE, "the player placement's cursor") - 0x34u); cursor_turn(o, yaw); gc_pop(); }
static void b_an_pl_stats(void)                                                                     /* 0x43f649 → 0x42ecf0 */
{ gc_push(GC_PSUPD, an_ctx(15, GC_PLPLACE, "the player placement's stats update") - 0x30u); ps_update(); gc_pop(); }
/* 0x434c40 */
static int32_t b_an_cursor_set(int32_t x, int32_t y, int32_t a, int32_t b)                          /* 0x434ca1 → 0x4d3c40 */
{
    const uint32_t v[4] = { (uint32_t)x, (uint32_t)y, (uint32_t)a, (uint32_t)b };
    return (int32_t)gate_call(0x4d3c40u, an_ctx(16, GC_CURTURN, "the cursor turn's placement") - 0xcu, 0, v, 4);
}
/* 0x43f670 */
static void *b_an_sct_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size,
                           int32_t missing_ok)                                                      /* 0x43f707 → 0x43d210 */
{
    const uint32_t v[5] = { A(name), magic, ver, size, (uint32_t)missing_ok };
    return (void *)(uintptr_t)gate_call_cd(0x43d210u, an_ctx(17, GC_MAPPLACE, "the placements' file load") - 0x164u, A(u), A(hdr), v, 5);
}
static void an_sct_free(int k, unpack_buf *u) { gate_call(0x4c1de0u, an_ctx(k, GC_MAPPLACE, "the placements' file release") - 0x150u, A(u), NULL, 0); }
static void b_an_sct_free(unpack_buf *u) { an_sct_free(18, u); }                                    /* 0x43f762 → 0x4c1de0 */
static void b_an_map_player(const float *pos, float yaw)                                            /* 0x43f7e8 → 0x43f4a0 */
{ gc_push(GC_PLPLACE, an_ctx(19, GC_MAPPLACE, "the placements' player") - 0x15cu); player_place(pos, yaw); gc_pop(); }
static int32_t b_an_map_init(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side)            /* 0x43f885 */
{ return an_init(an_ctx(20, GC_MAPPLACE, "a placement's init") - 0x168u, a, id, st, kind, aso, side); }
static void b_an_map_stats(gplayer *a, uint32_t rec, uint32_t lv)                                    /* 0x43f8b1 */
{ an_stats(an_ctx(21, GC_MAPPLACE, "a placement's stats") - 0x160u, a, rec, lv); }
static void b_an_sct_free2(unpack_buf *u) { an_sct_free(22, u); }                                   /* 0x43f951 → 0x4c1de0 */
/* the ported callers into the port: the enemy routines' 0x453e80 (their gates' ESP: rh_enemy_e.inc / rh_enemy_f.inc, the same
 * counters) — its entry = that − 5 arguments − 4; the map load's 0x43f4a0 (gate_sp_mapload's site ESP − 2 arguments − 4) */
static gplayer *an_child(uint32_t sp, gplayer *a, int32_t kind, float dx, float dy, float dz, uint32_t lv)
{ gc_push(GC_SPAWNC, sp - 0x18u); gplayer *r = actor_spawn_child(a, kind, dx, dy, dz, lv); gc_pop(); return r; }
#define AN_EE(name, k, below) \
    static gplayer *name(gplayer *a, int32_t kind, float x, float y, float z, uint32_t lv) { return an_child(gate_sp_ee(k, below), a, kind, x, y, z, lv); }
#define AN_EF(name, k, below) \
    static gplayer *name(gplayer *a, int32_t kind, float x, float y, float z, uint32_t lv) { return an_child(gate_sp_ef(k, below), a, kind, x, y, z, lv); }
AN_EE(b_an_ee_463a82, 23, 0xe8)           /* 0x463a82 */
AN_EE(b_an_ee_46410c, 24, 0x24)           /* 0x46410c */
AN_EE(b_an_ee_46413b, 25, 0x24)           /* 0x46413b */
AN_EE(b_an_ee_46416a, 26, 0x24)           /* 0x46416a */
AN_EE(b_an_ee_464199, 27, 0x24)           /* 0x464199 */
AN_EE(b_an_ee_4641cc, 28, 0x24)           /* 0x4641cc */
AN_EF(b_an_ef_45d659, 4, 0x3c)            /* 0x45d659 */
AN_EF(b_an_ef_45d822, 5, 0x3c)            /* 0x45d822 */
AN_EF(b_an_ef_45d86f, 6, 0x3c)            /* 0x45d86f */
AN_EF(b_an_ef_45dd77, 9, 0x28)            /* 0x45dd77 */
AN_EF(b_an_ef_465917, 18, 0x28)           /* 0x465917 */
AN_EF(b_an_ef_465f8d, 21, 0x24)           /* 0x465f8d */
AN_EF(b_an_ef_467d75, 23, 0x14)           /* 0x467d75 */
AN_EF(b_an_ef_469757, 24, 0xf0)           /* 0x469757 */
#undef AN_EE
#undef AN_EF
static void b_an_place(gvisit *v, float yaw)                                                        /* 0x440128 → 0x43f4a0 */
{ gc_push(GC_PLPLACE, gate_sp_mapload(7, 0) - 0xcu); player_place(v->spawn, yaw); gc_pop(); }
/* the hook rows' replace handler (by the row's VA; rows: see the report — replace only, the contexts pushed here) */
static long g_anh[20];
static void rep_actnew(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    float x[6]; memcpy(x, a, sizeof x);
    switch (f->h->va) {
    case 0x449c80u: g_anh[0]++; f->r_eax = A(actor_new(o)); break;
    case 0x43ec30u: g_anh[1]++; f->r_eax = (uint32_t)actor_id((int32_t)a[0]); break;
    case 0x449d20u: g_anh[2]++; gc_push(GC_ACTINIT, f->esp);
        f->r_eax = (uint32_t)actor_init(o, (int32_t)a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3], (int32_t)a[4]); gc_pop(); break;
    case 0x449b20u: g_anh[3]++; gc_push(GC_ACTANIM, f->esp); actor_anim_init(o); gc_pop(); break;
    case 0x4042c0u: g_anh[4]++; gc_push(GC_CHANINIT, f->esp); f->r_eax = (uint32_t)chan_init(o, (int32_t)a[0]); gc_pop(); break;
    case 0x402390u: g_anh[5]++; chan_release(o); break;
    case 0x449050u: g_anh[6]++; gc_push(GC_PRELOAD, f->esp); actor_preload((int32_t)a[0]); gc_pop(); break;
    case 0x443270u: g_anh[7]++; fx_preload((int32_t)a[0]); break;
    case 0x4a7610u: g_anh[8]++; xx_ribbon_setup(o, (const uint32_t *)(uintptr_t)a[0]); break;
    case 0x453e80u: g_anh[9]++; gc_push(GC_SPAWNC, f->esp);
        f->r_eax = A(actor_spawn_child(o, (int32_t)a[0], x[1], x[2], x[3], a[4])); gc_pop(); break;
    case 0x453bf0u: g_anh[10]++; gc_push(GC_SPAWN, f->esp);
        f->r_eax = A(actor_spawn((int32_t)a[0], a[1], a[2], a[3], (int32_t)a[4], a[5])); gc_pop(); break;
    case 0x43f4a0u: g_anh[11]++; gc_push(GC_PLPLACE, f->esp); player_place((const float *)(uintptr_t)a[0], x[1]); gc_pop(); break;
    case 0x43f670u: g_anh[12]++; gc_push(GC_MAPPLACE, f->esp); f->r_eax = (uint32_t)map_place((const char *)(uintptr_t)a[0]); gc_pop(); break;
    case 0x440ac0u: g_anh[13]++; f->r_eax = A(kind_find((const char *)(uintptr_t)a[0])); break;
    case 0x448fb0u: g_anh[14]++; actor_path_set(o, (const float *)(uintptr_t)a[0], a[1], (const float *)(uintptr_t)a[2]); break;
    case 0x44b650u: g_anh[15]++; f->r_eax = A(actor_path_pick(o, (uint8_t)a[0])); break;
    case 0x434c40u: g_anh[16]++; gc_push(GC_CURTURN, f->esp); cursor_turn(o, x[0]); gc_pop(); break;
    case 0x448e20u: g_anh[17]++; actor_dtor(o); break;
    case 0x4498a0u: g_anh[18]++; f->r_eax = A(actor_delete(o, (int32_t)a[0])); break;
    default: rh_fatal("rep_actnew: no port for %08x", f->h->va);
    }
}
static void bind_gactnew(void)
{
    if (memcmp(act_preload_ids, (const void *)(uintptr_t)0x530cbcu, sizeof act_preload_ids)) rh_fatal("port table: the actor preload lists differ from retail");
    static const struct { uint32_t va; const char *s; } as[] = {
        { 0x5304b0u, act_cast_adol }, { 0x530f54u, "s_20\\s_2016\\" }, { 0x530f44u, "s_20\\s_2017\\" }, { 0x530f34u, "s_20\\s_2098\\" },
        { 0x530f24u, "s_20\\s_2099\\" }, { 0x530478u, "data\\map\\%s%s%s.z" }, { 0x5304bcu, ".sct" }, { 0x52be54u, "data\\ani\\%s.aso" } };
    for (int k = 0; k < ASO_N; k++)
        if (strcmp(aso_names[k], (const char *)(uintptr_t)G32(0x5573c0u + 4u * (uint32_t)k))) rh_fatal("port table: .aso name %d differs from retail", k);
    for (size_t k = 0; k < sizeof as / sizeof *as; k++)
        if (strcmp(as[k].s, (const char *)(uintptr_t)as[k].va)) rh_fatal("port table: the actor creation's string at %08x differs from retail", as[k].va);
    static const struct { uint32_t va; double d; } ad[] = {
        { 0x530f80u, 0x1.ccccccp-1 }, { 0x530f78u, 0x1.333334p-4 }, { 0x530f70u, 0x1.2147aep+0 }, { 0x530f68u, 0x1.3ae148p-1 },
        { 0x5304a8u, 0x1.cb91f4p+0 }, { 0x52fd88u, 96.0 }, { 0x52fd80u, 216.0 }, { 0x52fd78u, 320.0 }, { 0x52ece8u, 40.0 },
        { 0x534c20u, 39.0 }, { 0x534c18u, 72.0 } };
    for (size_t k = 0; k < sizeof ad / sizeof *ad; k++)
        if (memcmp(&ad[k].d, (const void *)(uintptr_t)ad[k].va, 8)) rh_fatal("port table: the actor creation's double at %08x differs from retail", ad[k].va);
    static const struct { uint32_t va; float f; } af[] = {
        { 0x52c64cu, 0.5f }, { 0x530f64u, 0x1.19999ap-1f }, { 0x52dd54u, 0.75f }, { 0x52f81cu, 0x1.4cccccp+0f }, { 0x53129cu, -3.0f },
        { 0x531298u, 3.0f } };
    for (size_t k = 0; k < sizeof af / sizeof *af; k++)
        if (memcmp(&af[k].f, (const void *)(uintptr_t)af[k].va, 4)) rh_fatal("port table: the actor creation's float at %08x differs from retail", af[k].va);
    g_gactnew = (gactnew_refs){ (const gobj_vt *)(uintptr_t)0x530ca4u, (gplayer **)(uintptr_t)0x578a80u, (gplayer **)(uintptr_t)0x578a7cu,
                                (gplayer **)(uintptr_t)0x578a84u, (gplayer **)(uintptr_t)0x578a88u, (const int32_t *)(uintptr_t)0x579944u,
                                (rcursor *)(uintptr_t)0x578c18u, (const int32_t *)(uintptr_t)0x5db224u, (const ginput *)(uintptr_t)0x5db228u };
    g_gactnew_calls = (gactnew_calls){
        b_an_anim,
        b_an_chan, b_an_anim_aso, b_an_anim_ani, b_an_preload,
        b_an_chan_aso, b_an_chan_ani,
        b_an_pre_aso, b_an_pre_ani,
        b_an_child_init, b_an_child_stats, b_an_spawn_init, b_an_spawn_stats,
        b_an_pl_init, b_an_pl_cursor, b_an_pl_stats,
        b_an_cursor_set,
        b_an_sct_load, b_an_sct_free, b_an_map_player, b_an_map_init, b_an_map_stats, b_an_sct_free2,
    };
    /* the ported callers' gates into retail's 0x453e80 / 0x43f4a0 (rh_enemy_e.inc, rh_enemy_f.inc, rh_hooks.c b_place) now run
     * the port */
    g_genemy_e_calls.spawn22 = b_an_ee_463a82;
    g_genemy_e_calls.spawn23a = b_an_ee_46410c;
    g_genemy_e_calls.spawn23b = b_an_ee_46413b;
    g_genemy_e_calls.spawn23c = b_an_ee_46416a;
    g_genemy_e_calls.spawn23d = b_an_ee_464199;
    g_genemy_e_calls.spawn23e = b_an_ee_4641cc;
    g_genemy_f_calls.sp68a = b_an_ef_45d659;
    g_genemy_f_calls.sp68b = b_an_ef_45d822;
    g_genemy_f_calls.sp68c = b_an_ef_45d86f;
    g_genemy_f_calls.sp69 = b_an_ef_45dd77;
    g_genemy_f_calls.sp28 = b_an_ef_465917;
    g_genemy_f_calls.sp29 = b_an_ef_465f8d;
    g_genemy_f_calls.sp38 = b_an_ef_467d75;
    g_genemy_f_calls.sp45 = b_an_ef_469757;
    g_gmapload_calls.place = b_an_place;
}
