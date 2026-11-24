/* rh_gwnddemo.inc — included by rh_hooks.c after rh_gsave.inc: the title's / demos' window (src/gwnddemo.c) — GoWndDemo's
 * constructor 0x498350, its demo start 0x498da0, the title's start 0x499520 (frame aligned to 64), its two states 0x499cb0
 * (the title's menus) and 0x499a80 (a movie; no IDA function: 0x49a060's jmp target), its end 0x498940, GoMesh's set-up
 * 0x48f1c0 (aligned to 16; also the scripts' and a boss's), the title pictures' free 0x4a3bc0, the time attack's unlock
 * 0x42e760, Steam's stats 0x498670. Entry hooks: the map load's and the dispatcher's gates enter them. Retail gates (depths:
 * tools/ida/spdelta.py): the sounds' fade, the video flag, operator new, the movie object (0x425940 / 0x426770 /
 * 0x425a10 / 0x425a60 / 0x425ab0 / 0x425e00: DirectShow, rhost's movie layer), the File class, the texture cache, the save
 * directory, the memory trim, the store stub, the model / collision / animation loaders, the achievements' query; the
 * dialog layouts are the port's under GC_DLGLAYOUT; SteamInternal_ContextInit through its import pointer. */
#include "gwnddemo.h"

static const struct { int kind, parent; uint32_t depth, mask; } DW_PARENT[] = {
    { GC_DWMESH, GC_DWTITLE, 0x2ec, ~0x3fu },   /* 0x499a4e */
    { GC_DWPICS, GC_DWTITLE, 0x2c4, ~0x3fu },   /* 0x499983 */
    { GC_DWTAUNL, GC_DWTSTEP, 0x30, 0 },        /* 0x499f5f */
};
static int dw_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 4) return 0;
    for (size_t i = 0; i < sizeof DW_PARENT / sizeof DW_PARENT[0]; i++) {
        uint32_t e;
        if (DW_PARENT[i].kind != kind || !dw_try(DW_PARENT[i].parent, &e, depth + 1)) continue;
        *out = (DW_PARENT[i].mask ? ((e - 4u) & DW_PARENT[i].mask) : e) - DW_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
enum { DS_FADE, DS_VIDEO, DS_ALLOC, DS_MVNEW, DS_OPENMV, DS_READMV, DS_CLOSEMV, DS_OPENOGG, DS_READOGG, DS_CLOSEOGG, DS_MVOPEN,
       DS_MVPLAY, DS_FDTOR, DS_MVDONE, DS_MVSTEP, DS_MVTEX, DS_PIC, DS_SAVEDIR, DS_TRIM, DS_STUB, DS_PICFREE, DS_ACH1, DS_ACH2,
       DS_ACH3, DS_MODEL, DS_MFLAGS, DS_COLC, DS_COLB, DS_COLA, DS_ANIM, DS_N };
static const struct { int kind; uint32_t depth, fn, mask; uint8_t n; const char *what; } DW_SITE[DS_N] = {
    [DS_FADE]     = { GC_DWNEW, 0x2c, 0x4d54f0u, 0, 2, "0x4983dd → 0x4d54f0" },
    [DS_VIDEO]    = { GC_DWSTART, 0x140, 0x4d6fe0u, 0, 0, "0x498e08 → 0x4d6fe0" },
    [DS_ALLOC]    = { GC_DWSTART, 0x144, 0x4f87fau, 0, 1, "0x498e2d → 0x4f87fa" },
    [DS_MVNEW]    = { GC_DWSTART, 0x140, 0x425940u, 0, 0, "0x498e46 → 0x425940" },
    [DS_OPENMV]   = { GC_DWSTART, 0x148, 0x4c18f0u, 0, 2, "0x498ebd → 0x4c18f0" },
    [DS_READMV]   = { GC_DWSTART, 0x14c, 0x4c1aa0u, 0, 3, "0x498ed1 → 0x4c1aa0" },
    [DS_CLOSEMV]  = { GC_DWSTART, 0x140, 0x4c19b0u, 0, 0, "0x498eda → 0x4c19b0" },
    [DS_OPENOGG]  = { GC_DWSTART, 0x148, 0x4c18f0u, 0, 2, "0x498f1a → 0x4c18f0" },
    [DS_READOGG]  = { GC_DWSTART, 0x14c, 0x4c1aa0u, 0, 3, "0x498f2e → 0x4c1aa0" },
    [DS_CLOSEOGG] = { GC_DWSTART, 0x140, 0x4c19b0u, 0, 0, "0x498f37 → 0x4c19b0" },
    [DS_MVOPEN]   = { GC_DWSTART, 0x148, 0x426770u, 0, 2, "0x498f5a → 0x426770" },
    [DS_MVPLAY]   = { GC_DWSTART, 0x140, 0x425a10u, 0, 0, "0x498f80 → 0x425a10" },
    [DS_FDTOR]    = { GC_DWSTART, 0x140, 0x4c1da0u, 0, 0, "0x498fdd → 0x4c1da0" },
    [DS_MVDONE]   = { GC_DWMOVIE, 0x4, 0x425a60u, 0, 0, "0x499b30 → 0x425a60" },
    [DS_MVSTEP]   = { GC_DWMOVIE, 0x4, 0x425ab0u, 0, 0, "0x499b4f → 0x425ab0" },
    [DS_MVTEX]    = { GC_DWMOVIE, 0x4, 0x425e00u, 0, 0, "0x499b5a → 0x425e00" },
    [DS_PIC]      = { GC_DWTITLE, 0x2dc, 0x4de640u, ~0x3fu, 6, "0x49959f → 0x4de640" },
    [DS_SAVEDIR]  = { GC_DWTITLE, 0x2cc, 0x4c72b0u, ~0x3fu, 2, "0x499931 → 0x4c72b0" },
    [DS_TRIM]     = { GC_DWTITLE, 0x2c4, 0x4cfc60u, ~0x3fu, 0, "0x499988 → 0x4cfc60" },
    [DS_STUB]     = { GC_DWTITLE, 0x2c4, 0x4bb5b0u, ~0x3fu, 0, "0x499a53 → 0x4bb5b0" },
    [DS_PICFREE]  = { GC_DWPICS, 0xc, 0x4dc450u, 0, 2, "0x4a3bd0 → 0x4dc450" },
    [DS_ACH1]     = { GC_DWTAUNL, 0xc, 0x4bfc80u, 0, 2, "0x42e77f → 0x4bfc80" },
    [DS_ACH2]     = { GC_DWTAUNL, 0xc, 0x4bfc80u, 0, 2, "0x42e79e → 0x4bfc80" },
    [DS_ACH3]     = { GC_DWTAUNL, 0xc, 0x4bfc80u, 0, 2, "0x42e7be → 0x4bfc80" },
    [DS_MODEL]    = { GC_DWMESH, 0x83c, 0x4e7f80u, ~15u, 3, "0x48f224 → 0x4e7f80" },
    [DS_MFLAGS]   = { GC_DWMESH, 0x830, 0x4e6870u, ~15u, 0, "0x48f29d → 0x4e6870" },
    [DS_COLC]     = { GC_DWMESH, 0x838, 0x4eb2c0u, ~15u, 2, "0x48f57d → 0x4eb2c0" },
    [DS_COLB]     = { GC_DWMESH, 0x838, 0x4eb2c0u, ~15u, 2, "0x48f635 → 0x4eb2c0" },
    [DS_COLA]     = { GC_DWMESH, 0x838, 0x4eb2c0u, ~15u, 2, "0x48f689 → 0x4eb2c0" },
    [DS_ANIM]     = { GC_DWMESH, 0x838, 0x4e8b10u, ~15u, 2, "0x48f6d3 → 0x4e8b10" },
};
static long g_dws[DS_N + 4];
static uint32_t dw_entry(int kind, const char *what)
{
    uint32_t e;
    if (!dw_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return e;
}
static uint32_t dw_gate(int site, uint32_t ecx, const uint32_t *a)
{
    const uint32_t e = dw_entry(DW_SITE[site].kind, DW_SITE[site].what);
    const uint32_t base = DW_SITE[site].mask ? ((e - 4u) & DW_SITE[site].mask) : e;
    g_dws[site]++;
    return gate_call(DW_SITE[site].fn, base - DW_SITE[site].depth + 4u * DW_SITE[site].n, ecx, a, DW_SITE[site].n);
}
#define U(x) ((uint32_t)(uintptr_t)(x))
static void b_dw_fade(int32_t ms, int32_t all) { const uint32_t a[2] = { U(ms), U(all) }; dw_gate(DS_FADE, 0, a); }
static uint8_t b_dw_video(void) { return (uint8_t)dw_gate(DS_VIDEO, 0, NULL); }
static void *b_dw_alloc(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)dw_gate(DS_ALLOC, 0, a); }
static void *b_dw_mvnew(void *o) { return (void *)(uintptr_t)dw_gate(DS_MVNEW, U(o), NULL); }
#define DW_OPEN(name, site) static int32_t name(dw_file *f, const char *n, uint32_t fl) { const uint32_t a[2] = { U(n), fl }; return (int32_t)dw_gate(site, U(f), a); }
#define DW_READ(name, site) static int32_t name(dw_file *f, void *b, uint32_t n, uint32_t *g) { const uint32_t a[3] = { U(b), n, U(g) }; return (int32_t)dw_gate(site, U(f), a); }
#define DW_THIS(name, site) static void name(dw_file *f) { dw_gate(site, U(f), NULL); }
DW_OPEN(b_dw_openmv, DS_OPENMV) DW_OPEN(b_dw_openogg, DS_OPENOGG) DW_READ(b_dw_readmv, DS_READMV) DW_READ(b_dw_readogg, DS_READOGG)
DW_THIS(b_dw_closemv, DS_CLOSEMV) DW_THIS(b_dw_closeogg, DS_CLOSEOGG) DW_THIS(b_dw_fdtor, DS_FDTOR)
static int32_t b_dw_mvopen(void *mv, const char *n, int32_t x) { const uint32_t a[2] = { U(n), U(x) }; return (int32_t)dw_gate(DS_MVOPEN, U(mv), a); }
static void b_dw_mvplay(void *mv) { dw_gate(DS_MVPLAY, U(mv), NULL); }
static uint8_t b_dw_mvdone(void *mv) { return (uint8_t)dw_gate(DS_MVDONE, U(mv), NULL); }
static void b_dw_mvstep(void *mv) { dw_gate(DS_MVSTEP, U(mv), NULL); }
static void b_dw_mvtex(void *mv) { dw_gate(DS_MVTEX, U(mv), NULL); }
static void b_dw_layout_diff(rdialog *w) { gc_push(GC_DLGLAYOUT, dw_entry(GC_DWTSTEP, "0x499e66 → 0x49a500") - 0x30u - 4u); dialog_layout(w); gc_pop(); }
static void b_dw_layout_main(rdialog *w) { gc_push(GC_DLGLAYOUT, dw_entry(GC_DWTSTEP, "0x499fb2 → 0x49a500") - 0x30u - 4u); dialog_layout(w); gc_pop(); }
static uint8_t b_dw_ach_avail(void *stats) { rh_fatal("gwnddemo: Steam's achievements query under rhost (Steam is off)"); return 0; }
static void *b_dw_pic(const char *n, int32_t p, int32_t q, int32_t r, void *d, int32_t e)
{ const uint32_t a[6] = { U(n), U(p), U(q), U(r), U(d), U(e) }; return (void *)(uintptr_t)dw_gate(DS_PIC, 0, a); }
static void b_dw_savedir(char *out, uint32_t here) { const uint32_t a[2] = { U(out), here }; dw_gate(DS_SAVEDIR, 0, a); }
static void b_dw_trim(void) { dw_gate(DS_TRIM, 0, NULL); }
static void b_dw_stub(void) { dw_gate(DS_STUB, 0, NULL); }
static void *b_dw_steam_ctx(const void *key)
{ g_dws[DS_N]++; return (*(void *(__cdecl *volatile *)(const void *))(uintptr_t)0x56ec48u)(key); }   /* [0x56ec48] SteamInternal_ContextInit */
static void b_dw_picfree(void *t, int32_t l) { const uint32_t a[2] = { U(t), U(l) }; dw_gate(DS_PICFREE, 0, a); }
#define DW_ACH(name, site) static uint8_t name(const char *n, uint8_t *g) { const uint32_t a[2] = { U(n), U(g) }; return (uint8_t)dw_gate(site, 0, a); }
DW_ACH(b_dw_ach1, DS_ACH1) DW_ACH(b_dw_ach2, DS_ACH2) DW_ACH(b_dw_ach3, DS_ACH3)
static rmesh_ctx *b_dw_model(const char *p, int32_t a1, int32_t b1) { const uint32_t a[3] = { U(p), U(a1), U(b1) }; return (rmesh_ctx *)(uintptr_t)dw_gate(DS_MODEL, 0, a); }
static void b_dw_mflags(rmesh_ctx *c) { dw_gate(DS_MFLAGS, U(c), NULL); }
#define DW_COL(name, site) static int32_t name(void *col, const char *p, int32_t b) { const uint32_t a[2] = { U(p), U(b) }; return (int32_t)dw_gate(site, U(col), a); }
DW_COL(b_dw_colc, DS_COLC) DW_COL(b_dw_colb, DS_COLB) DW_COL(b_dw_cola, DS_COLA)
static void b_dw_anim(ranim_ctl *c, rmesh_ctx *ctx, uint32_t fl) { const uint32_t a[2] = { U(ctx), fl }; dw_gate(DS_ANIM, U(c), a); }
#undef U
static void b_dw_bgm(int32_t id, int32_t a) { gc_push(GC_BGM, dw_entry(GC_DWSTART, "0x498fbe → 0x43df10") - 0x148u - 4u); bgm_play(id, a); gc_pop(); }
static void b_dw_pick_title(void)
{ gc_push(GC_TPICK, ((dw_entry(GC_DWTITLE, "0x4995d8 → 0x499bb0") - 4u) & ~0x3fu) - 0x2c4u - 4u); title_mode_pick(); gc_pop(); }
static void b_dw_pick_step(void) { gc_push(GC_TPICK, dw_entry(GC_DWTSTEP, "0x499e95 → 0x499bb0") - 0x30u - 4u); title_mode_pick(); gc_pop(); }
static uintptr_t b_dw_sprites(uint32_t set)
{
    gc_push(GC_SHSPR, ((dw_entry(GC_DWTITLE, "0x499628 → 0x424af0") - 4u) & ~0x3fu) - 0x2c8u - 4u);
    const uintptr_t r = sh_sprite_load(set);
    gc_pop();
    return r;
}

/* 0x499962 → 0x4c1cf0 (cdecl, 2: the file's existence through retail's file layer; depth 0x2dc below 0x499520's base) */
static int b_dw_exists(const char *path, uint32_t share)
{
    const uint32_t a[2] = { (uint32_t)(uintptr_t)path, share };
    g_dws[DS_N + 1]++;
    return (int)gate_call(0x4c1cf0u, ((dw_entry(GC_DWTITLE, "0x499962 → 0x4c1cf0") - 4u) & ~0x3fu) - 0x2dcu + 8u, 0, a, 2);
}

static long g_dwh[16];
#define P(i) ((void *)(uintptr_t)mn_arg(f, i))
#define I(i) ((int32_t)mn_arg(f, i))
static void rep_dw(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_dwh[f->h - &H[H_DW_FIRST]]++;
    switch (f->h - H) {
    case H_DW_NEW: gc_push(GC_DWNEW, f->esp); f->r_eax = A(demo_new(o)); gc_pop(); break;
    case H_DW_END: demo_end(o); break;
    case H_DW_START: gc_push(GC_DWSTART, f->esp); demo_start(o, P(0), I(1)); gc_pop(); break;
    case H_DW_TITLE: gc_push(GC_DWTITLE, f->esp); title_start(o, P(0)); gc_pop(); break;
    case H_DW_MOVIE: gc_push(GC_DWMOVIE, f->esp); demo_movie_step(o); gc_pop(); break;
    case H_DW_TSTEP: gc_push(GC_DWTSTEP, f->esp); demo_title_step(o); gc_pop(); break;
    case H_DW_STEAM: f->r_eax = A(steam_stats()); break;
    case H_DW_TAUNL: { gc_push(GC_DWTAUNL, f->esp); const uint8_t r = ta_unlocked(); gc_pop(); f->r_eax = (f->r_eax & ~0xffu) | r; break; }
    case H_DW_PICS: gc_push(GC_DWPICS, f->esp); title_pics_free(); gc_pop(); break;
    default:
        gc_push(GC_DWMESH, f->esp);
        mesh_setup(o, P(0), P(1), P(2), P(3), (uint32_t)I(4), I(5), I(6), P(7), P(8), P(9));
        gc_pop();
        break;
    }
}
#undef P
#undef I
static void gwnddemo_bind(void)
{
    g_dw.seq = (__typeof__(g_dw.seq))(uintptr_t)0x5a1d4cu;
    g_dw.vt = (__typeof__(g_dw.vt))(uintptr_t)0x533830u;
    g_dw.demo_on = (__typeof__(g_dw.demo_on))(uintptr_t)0x579940u;
    g_dw.fx = (__typeof__(g_dw.fx))(uintptr_t)0x577d00u;
    g_dw.flash = (__typeof__(g_dw.flash))(uintptr_t)0x579628u;
    g_dw.paused = (__typeof__(g_dw.paused))(uintptr_t)0x577d07u;
    g_dw.whole = (__typeof__(g_dw.whole))(uintptr_t)0x578c01u;
    g_dw.follow = (__typeof__(g_dw.follow))(uintptr_t)0x578c00u;
    g_dw.in_idx = (__typeof__(g_dw.in_idx))(uintptr_t)0x5db224u;
    g_dw.in_slots = (__typeof__(g_dw.in_slots))(uintptr_t)0x5db228u;
    g_dw.map = (__typeof__(g_dw.map))(uintptr_t)0x579930u;
    g_dw.maps = (__typeof__(g_dw.maps))(uintptr_t)0x578bfcu;
    g_dw.cleared = (__typeof__(g_dw.cleared))(uintptr_t)0x578c0du;
    g_dw.clear_rank = (__typeof__(g_dw.clear_rank))(uintptr_t)0x578c0eu;
    g_dw.movies = (__typeof__(g_dw.movies))(uintptr_t)0x53387cu;
    g_dw.movie_bgm = (__typeof__(g_dw.movie_bgm))(uintptr_t)0x533864u;
    g_dw.vt_file = (__typeof__(g_dw.vt_file))(uintptr_t)0x52bdc0u;
    g_dw.story = (__typeof__(g_dw.story))(uintptr_t)0x577cf6u;
    g_dw.title_mode = (__typeof__(g_dw.title_mode))(uintptr_t)0x577cf7u;
    g_dw.main_row = (__typeof__(g_dw.main_row))(uintptr_t)0x578c11u;
    g_dw.lift = (__typeof__(g_dw.lift))(uintptr_t)0x578c10u;
    g_dw.difficulty = (__typeof__(g_dw.difficulty))(uintptr_t)0x578c0fu;
    g_dw.bb_height = (__typeof__(g_dw.bb_height))(uintptr_t)0x5da4e4u;
    g_dw.profile_here = (__typeof__(g_dw.profile_here))(uintptr_t)0x56ed8cu;
    g_dw.steam_on = (__typeof__(g_dw.steam_on))(uintptr_t)0x56eeacu;
    g_dw.steam_off = (__typeof__(g_dw.steam_off))(uintptr_t)0x56eeaeu;
    g_dw.steam_key = (__typeof__(g_dw.steam_key))(uintptr_t)0x557710u;
    g_dw.diff_names = (__typeof__(g_dw.diff_names))(uintptr_t)0x530b30u;
    g_dw.pics = (__typeof__(g_dw.pics))(uintptr_t)0x5b8f80u;
    g_dw.ach_boss = (__typeof__(g_dw.ach_boss))(uintptr_t)0x559c70u;
    g_dw.ach_nightmare = (__typeof__(g_dw.ach_nightmare))(uintptr_t)0x559c84u;
    g_dw.ach_cata = (__typeof__(g_dw.ach_cata))(uintptr_t)0x559c88u;
    g_dw.title_cb = (__typeof__(g_dw.title_cb))(uintptr_t)0x498a20u;
    g_dw.movie_cb = (__typeof__(g_dw.movie_cb))(uintptr_t)0x499010u;
    g_dw.load_code = (__typeof__(g_dw.load_code))(uintptr_t)0x5e64ccu;
    g_dw.wave_on = (__typeof__(g_dw.wave_on))(uintptr_t)0x579982u;
    g_dw.cb_diff[0] = 0x4993b0u; g_dw.cb_diff[1] = 0x4993d0u; g_dw.cb_diff[2] = 0x4993f0u; g_dw.cb_cancel = 0x498470u;
    g_dw.cb_new = 0x498490u; g_dw.cb_load = 0x4987d0u; g_dw.cb_ta = 0x4984b0u; g_dw.cb_ach = 0x498770u; g_dw.cb_opt = 0x498860u;
    g_dw.cb_exit = 0x4984d0u;
    g_dw_calls = (dw_calls){ b_dw_fade, b_dw_video, b_dw_alloc, b_dw_mvnew, b_dw_openmv, b_dw_readmv, b_dw_closemv, b_dw_openogg,
                             b_dw_readogg, b_dw_closeogg, b_dw_mvopen, b_dw_mvplay, b_dw_fdtor, b_dw_mvdone, b_dw_mvstep, b_dw_mvtex,
                             b_dw_layout_diff, b_dw_ach_avail, b_dw_layout_main, b_dw_pic, b_dw_savedir, b_dw_trim, b_dw_stub,
                             b_dw_steam_ctx, b_dw_picfree, b_dw_ach1, b_dw_ach2, b_dw_ach3, b_dw_model, b_dw_mflags, b_dw_colc,
                             b_dw_colb, b_dw_cola, b_dw_anim, b_dw_bgm, b_dw_pick_title, b_dw_pick_step, b_dw_sprites,
                             (void *(*)(uint32_t))(uintptr_t)0x4cf8f0u, (void *(*)(void *))(uintptr_t)0x4cf920u, b_dw_exists };   /* retail's scratch: leaves */
}
static void gwnddemo_note(void)
{
    if (H[H_DW_FIRST].mode != 2) return;
    rh_log("hook-note demo windows: retail-entered:");
    for (int i = 0; i <= H_DW_LAST - H_DW_FIRST; i++) if (g_dwh[i]) rh_log(" %s %ld;", H[H_DW_FIRST + i].name, g_dwh[i]);
    rh_log("\nhook-note demo windows' gates:");
    for (int i = 0; i < DS_N; i++) if (g_dws[i]) rh_log(" %s %ld;", DW_SITE[i].what, g_dws[i]);
    rh_log(" SteamInternal_ContextInit %ld\n", g_dws[DS_N]);
}
