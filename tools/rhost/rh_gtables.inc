/* rh_gtables.inc — included by rh_hooks.c after rh_gwnddemo.inc: the app init's game tables (src/gtables.c) — 0x445db0 (once,
 * from app_init 0x40a320), the effect table 0x443630 + preload 0x443db0, the text substitutions 0x4486f0, the bitmap fonts
 * 0x42d4c0 / 0x42d010, the region managers' set-ups 0x43b140 / 0x43b910 / 0x43a920, the image / model name tables 0x443f40 /
 * 0x443eb0. Entry hooks. Retail gates (depths: tools/ida/spdelta.py): the scenario data 0x440c00, the scene list 0x4418f0,
 * the music table 0x443390, the four record files 0x440e90.., the effect meshes 0x427ed0 / list 0x42a070, the text object's
 * set-up 0x4df590, the .sl2 archives 0x42fe00, the map change's start 0x43dcb0, the texture / model loads, the File class
 * (the dictionary: the file whole on 0x4486f0's stack, 0x4fba70 __alloca_probe_16; the depths after it follow its size). The GDI calls through
 * retail's imports. The reset 0x42f400 (gsave.c) with its context. */
#include "gtables.h"
#include "crt_core.h"
#include "crt_locale.h"

enum { GS_SCN, GS_SCENES, GS_BGM, GS_RTA, GS_RTAC, GS_RTA2, GS_RTAC2, GS_EFTTEX, GS_EFTLIST, GS_TEXT, GS_SL2, GS_MAPGO, GS_IMG,
       GS_MODEL, GS_MFLAGS, GS_FOPEN, GS_FSIZE, GS_FDTOR, GS_N };
static const struct { int kind; uint32_t depth, fn; uint8_t n; const char *what; } GT_SITE[GS_N] = {
    [GS_SCN]     = { GC_GTINIT, 0x10c, 0x440c00u, 0, "0x445dc4 → 0x440c00" },
    [GS_SCENES]  = { GC_GTINIT, 0x10c, 0x4418f0u, 0, "0x445dc9 → 0x4418f0" },
    [GS_BGM]     = { GC_GTINIT, 0x10c, 0x443390u, 0, "0x445dce → 0x443390" },
    [GS_RTA]     = { GC_GTINIT, 0x10c, 0x440e90u, 0, "0x445df4 → 0x440e90" },
    [GS_RTAC]    = { GC_GTINIT, 0x10c, 0x441130u, 0, "0x445df9 → 0x441130" },
    [GS_RTA2]    = { GC_GTINIT, 0x10c, 0x4413e0u, 0, "0x445dfe → 0x4413e0" },
    [GS_RTAC2]   = { GC_GTINIT, 0x10c, 0x441670u, 0, "0x445e03 → 0x441670" },
    [GS_EFTTEX]  = { GC_GTINIT, 0x11c, 0x427ed0u, 0, "0x445f35 → 0x427ed0" },
    [GS_EFTLIST] = { GC_GTINIT, 0x11c, 0x42a070u, 0, "0x445f44 → 0x42a070" },
    [GS_TEXT]    = { GC_GTINIT, 0x12c, 0x4df590u, 4, "0x44603c → 0x4df590" },
    [GS_SL2]     = { GC_GTINIT, 0x11c, 0x42fe00u, 0, "0x446041 → 0x42fe00" },
    [GS_MAPGO]   = { GC_GTINIT, 0x124, 0x43dcb0u, 2, "0x446052 → 0x43dcb0" },
    [GS_IMG]     = { GC_GTIMG, 0x3c, 0x4de640u, 6, "0x443fa9 → 0x4de640" },
    [GS_MODEL]   = { GC_GTMODEL, 0x14, 0x4e7f80u, 3, "0x443eca → 0x4e7f80" },
    [GS_MFLAGS]  = { GC_GTMODEL, 0x8, 0x4e6870u, 0, "0x443f08 → 0x4e6870" },
    [GS_FOPEN]   = { GC_GTSUBST, 0x6f8, 0x4c18f0u, 2, "0x448762 → 0x4c18f0" },
    [GS_FSIZE]   = { GC_GTSUBST, 0x6f0, 0x4c1cc0u, 0, "0x4487c0 → 0x4c1cc0" },
    [GS_FDTOR]   = { GC_GTSUBST, 0x6f0, 0x4c1da0u, 0, "0x448c14 → 0x4c1da0 (no alloca on the way: the open failed)" },
};
static long g_gts[GS_N + 8];
/* a builder's entry: its own context (retail called it), or 0x445db0's when the ported init called it (no arguments):
 * 0x445f3a → 0x443f40 and 0x445f3f → 0x443eb0 at depth 0x11c, 0x446046 → 0x4486f0 at 0x11c too (CreateFontA's two argument
 * lists 0x445fe6 / 0x445ff9 are branches of one call) */
static uint32_t gt_entry(int kind, const char *what)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) return g_gc_esp[g_gc_n - 1];
    if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_GTINIT) {
        const uint32_t e = g_gc_esp[g_gc_n - 1];
        if (kind == GC_GTIMG || kind == GC_GTMODEL) return e - 0x11cu - 4u;
        if (kind == GC_GTSUBST) return e - 0x11cu - 4u;
        if (kind == GC_GTEFFECTS) return e - 0x10cu - 4u;             /* 0x445dd3 → 0x443630 */
    }
    rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return 0;
}
static uint32_t gt_gate(int site, uint32_t ecx, const uint32_t *a)
{
    const uint32_t e = gt_entry(GT_SITE[site].kind, GT_SITE[site].what);
    g_gts[site]++;
    return gate_call(GT_SITE[site].fn, e - GT_SITE[site].depth + 4u * GT_SITE[site].n, ecx, a, GT_SITE[site].n);
}
#define GT0(name, site) static void name(void) { gt_gate(site, 0, NULL); }
GT0(b_gt_scn, GS_SCN) GT0(b_gt_scenes, GS_SCENES) GT0(b_gt_bgm, GS_BGM) GT0(b_gt_rta, GS_RTA) GT0(b_gt_rtac, GS_RTAC)
GT0(b_gt_rta2, GS_RTA2) GT0(b_gt_rtac2, GS_RTAC2) GT0(b_gt_efttex, GS_EFTTEX) GT0(b_gt_eftlist, GS_EFTLIST) GT0(b_gt_sl2, GS_SL2)
static int32_t b_gt_text(rtext *t, HFONT f, uint32_t w, uint32_t h, uint8_t hires)
{ const uint32_t a[4] = { A(f), w, h, hires }; return (int32_t)gt_gate(GS_TEXT, A(t), a); }
static int32_t b_gt_mapgo(int32_t m, int32_t b) { const uint32_t a[2] = { (uint32_t)m, (uint32_t)b }; return (int32_t)gt_gate(GS_MAPGO, 0, a); }
static IDirect3DBaseTexture9 *b_gt_img(const char *p, int32_t k, int32_t x, int32_t y, void *i, int32_t c)
{ const uint32_t a[6] = { A(p), (uint32_t)k, (uint32_t)x, (uint32_t)y, A(i), (uint32_t)c }; return (IDirect3DBaseTexture9 *)(uintptr_t)gt_gate(GS_IMG, 0, a); }
static rmesh_ctx *b_gt_model(const char *p, int32_t x, int32_t y)
{ const uint32_t a[3] = { A(p), (uint32_t)x, (uint32_t)y }; return (rmesh_ctx *)(uintptr_t)gt_gate(GS_MODEL, 0, a); }
static void b_gt_mflags(rmesh_ctx *c) { gt_gate(GS_MFLAGS, A(c), NULL); }
static int32_t b_gt_fopen(gt_file *f, const char *p, uint32_t attr) { const uint32_t a[2] = { A(p), attr }; return (int32_t)gt_gate(GS_FOPEN, A(f), a); }
/* 0x4486f0's ESP after its two __alloca_probe_16 (0x4fba70: ESP ← (ESP − n) & ~15): the text (size + 1) at 0x4487ca, the sort's
 * records (12 × n) at 0x448995 */
static uint32_t g_gt_dict_esp;
static uint32_t gt_alloca16(uint32_t esp, uint32_t n) { return (esp - n) & ~15u; }
static uint32_t b_gt_fsize(gt_file *f)
{
    const uint32_t n = gt_gate(GS_FSIZE, A(f), NULL);
    g_gt_dict_esp = gt_alloca16(gt_entry(GC_GTSUBST, "0x4487ca") - GT_SITE[GS_FSIZE].depth, n + 1u);
    return n;
}
static int32_t b_gt_fread(gt_file *f, void *b, uint32_t n, uint32_t *g) { const uint32_t a[3] = { A(b), n, A(g) }; return (int32_t)gate_call(0x4c1aa0u, g_gt_dict_esp, A(f), a, 3); }   /* 0x4487d7 */
static unsigned char *b_gt_dict_line(void) { return (unsigned char *)(uintptr_t)(gt_entry(GC_GTSUBST, "0x4487ca") - 0x6cu); }   /* Str */
static void b_gt_fafter(gt_file *f) { gate_call(0x4c19b0u, g_gt_dict_esp, A(f), NULL, 0); }   /* 0x4487e3 */
static void b_gt_fdtor(gt_file *f) { gate_call(0x4c1da0u, gt_alloca16(g_gt_dict_esp, 12u * (uint32_t)g_gt.substs->n), A(f), NULL, 0); }   /* 0x448c14 */
/* the GDI / kernel calls: retail's imports, read at call time */
static BOOL b_gt_del(const char *p) { g_gts[GS_N]++; return (*(BOOL (WINAPI *volatile *)(LPCSTR))(uintptr_t)0x52b1f0u)(p); }
static BOOL b_gt_scalable(DWORD h, const char *fot, const char *ttf, const char *path)
{ g_gts[GS_N + 1]++; return (*(BOOL (WINAPI *volatile *)(DWORD, LPCSTR, LPCSTR, LPCSTR))(uintptr_t)0x52b03cu)(h, fot, ttf, path); }
static int b_gt_addfont(const char *fot) { g_gts[GS_N + 2]++; return (*(int (WINAPI *volatile *)(LPCSTR))(uintptr_t)0x52b058u)(fot); }
static HFONT b_gt_createfont(int h, int w, int e, int o, int wt, DWORD it, DWORD un, DWORD st, DWORD cs, DWORD op, DWORD cp, DWORD q,
                             DWORD pf, const char *face)
{
    g_gts[GS_N + 3]++;
    return (*(HFONT (WINAPI *volatile *)(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR))(uintptr_t)0x52b05cu)(
        h, w, e, o, wt, it, un, st, cs, op, cp, q, pf, face);
}
static void b_gt_reset(int32_t a, int32_t b)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_GTINIT) rh_fatal("gates: 0x445e2a → 0x42f400 outside 0x445db0");
    gc_push(GC_SVRESET, g_gc_esp[g_gc_n - 1] - 0x114u - 4u);
    game_reset(a, b);
    gc_pop();
}

/* the set-up's entry: its own context (retail called it), or 0x445db0's (0x445e17 / 0x445e21 at depth 0x10c, no arguments) */
static void gt_mgr(int kind, const char *what, int ctx)
{
    uint32_t e;
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) e = g_gc_esp[g_gc_n - 1];
    else if (g_gc_n && g_gc_kind[g_gc_n - 1] == GC_GTINIT) e = g_gc_esp[g_gc_n - 1] - 0x10cu - 4u;
    else { rh_fatal("gates: %s outside its function", what); return; }
    gc_push(ctx, e - 0x1cu - 4u);
}
static void b_gt_fog(gfog *m) { gt_mgr(GC_GTFOG, "0x43b974 → 0x43b290", GC_FOGRESET); fog_reset(m); gc_pop(); }
static void b_gt_cams(gcams *m) { gt_mgr(GC_GTCAMS, "0x43a9b6 → 0x4397e0", GC_GCAMS); gcams_reset(m); gc_pop(); }
/* retail's CRT per-thread data of the main thread: `_token` (strtok's position; arena 0x20000028 under rhost, the product's
 * real heap anywhere: the port CRT's ptd) — the slot the hybrid split showed holding 0x443630's stale buffer pointer */
static void b_gt_token(uint32_t off, uint32_t size)
{
    const uint32_t e = gt_entry(GC_GTEFFECTS, "0x443630's strtok");
    *(uint32_t *)(crt_getptd() + PTD_TOKEN) = (((e - 0x570u) - (size + 1u)) & ~15u) + off;
}
static long g_gth[16];
static void rep_gt(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    g_gth[f->h - &H[H_GT_FIRST]]++;
    switch (f->h - H) {
    case H_GT_INIT: gc_push(GC_GTINIT, f->esp); game_tables_init(); gc_pop(); break;
    case H_GT_EFFECTS: gc_push(GC_GTEFFECTS, f->esp); effect_table_load(); gc_pop(); break;
    case H_GT_PRELOAD: effect_preload(); break;
    case H_GT_SUBST: gc_push(GC_GTSUBST, f->esp); text_subst_load(); gc_pop(); break;
    case H_GT_TFONT: timer_font_init(o); break;
    case H_GT_MFONT: menu_font_init(o); break;
    case H_GT_ENTRIES: entries_init(o); break;
    case H_GT_FOG: gc_push(GC_GTFOG, f->esp); fog_init(o); gc_pop(); break;
    case H_GT_CAMS: gc_push(GC_GTCAMS, f->esp); cams_init(o); gc_pop(); break;
    case H_GT_IMG: gc_push(GC_GTIMG, f->esp); img_table_load(); gc_pop(); break;
    default: gc_push(GC_GTMODEL, f->esp); model_table_load(); gc_pop(); break;
    }
}
static void gtables_bind(void)
{
    g_gt_dict_line = b_gt_dict_line;
    g_gt_calls = (gt_calls){ b_gt_scn, b_gt_scenes, b_gt_bgm, b_gt_rta, b_gt_rtac, b_gt_rta2, b_gt_rtac2, b_gt_efttex, b_gt_eftlist,
                             b_gt_del, b_gt_scalable, b_gt_addfont, b_gt_createfont, b_gt_text, b_gt_sl2, b_gt_mapgo, b_gt_img,
                             b_gt_model, b_gt_mflags, gentry_reset, b_gt_fopen, b_gt_fsize, b_gt_fread, b_gt_fafter, b_gt_fdtor,
                             b_gt_reset, b_gt_fog, b_gt_cams, b_gt_token, crt_atof, crt_atof };
    g_gt.effects = (__typeof__(g_gt.effects))(uintptr_t)0x578a90u;
    g_gt.n_effects = (__typeof__(g_gt.n_effects))(uintptr_t)0x577ce0u;
    g_gt.play_effect = (__typeof__(g_gt.play_effect))(uintptr_t)0x5676abu;
    g_gt.ds = (__typeof__(g_gt.ds))(uintptr_t)0x5dd710u;
    g_gt.substs = (__typeof__(g_gt.substs))(uintptr_t)0x5a0890u;
    g_gt.dict = (__typeof__(g_gt.dict))(uintptr_t)0x5a08a0u;
    g_gt.delim = (__typeof__(g_gt.delim))(uintptr_t)0x5677e4u;
    g_gt.vt_file = (__typeof__(g_gt.vt_file))(uintptr_t)0x52bdc0u;
    g_gt.timer_font = (__typeof__(g_gt.timer_font))(uintptr_t)0x57cba8u;
    g_gt.menu_font = (__typeof__(g_gt.menu_font))(uintptr_t)0x57d378u;
    g_gt.imgtex = (__typeof__(g_gt.imgtex))(uintptr_t)0x578060u;
    g_gt.imgtex_w = (__typeof__(g_gt.imgtex_w))(uintptr_t)0x578064u;
    g_gt.w_timer = (__typeof__(g_gt.w_timer))(uintptr_t)0x52fb40u;
    g_gt.w_menu = (__typeof__(g_gt.w_menu))(uintptr_t)0x52fab8u;
    g_gt.entries = (__typeof__(g_gt.entries))(uintptr_t)0x57980cu;
    g_gt.fog = (__typeof__(g_gt.fog))(uintptr_t)0x5797b8u;
    g_gt.cams = (__typeof__(g_gt.cams))(uintptr_t)0x579708u;
    g_gt.vt_entry = (__typeof__(g_gt.vt_entry))(uintptr_t)0x52ff54u;
    g_gt.vt_zone = (__typeof__(g_gt.vt_zone))(uintptr_t)0x52ff7cu;
    g_gt.vt_cam = (__typeof__(g_gt.vt_cam))(uintptr_t)0x52ff40u;
    g_gt.title_map = (__typeof__(g_gt.title_map))(uintptr_t)0x577cdcu;
    g_gt.flash = (__typeof__(g_gt.flash))(uintptr_t)0x579628u;
    g_gt.bb_format32 = (__typeof__(g_gt.bb_format32))(uintptr_t)0x5da35cu;
    g_gt.bb_height = (__typeof__(g_gt.bb_height))(uintptr_t)0x5da33cu;
    g_gt.hires = (__typeof__(g_gt.hires))(uintptr_t)0x5676b1u;
    g_gt.img = (__typeof__(g_gt.img))(uintptr_t)0x55a32cu;
    g_gt.model = (__typeof__(g_gt.model))(uintptr_t)0x5735ecu;
    g_gt.models = (__typeof__(g_gt.models))(uintptr_t)0x577d34u;
    g_gt.items = (__typeof__(g_gt.items))(uintptr_t)0x57dc08u;
    g_gt.font = (__typeof__(g_gt.font))(uintptr_t)0x577790u;
    g_gt.text = (__typeof__(g_gt.text))(uintptr_t)0x57db48u;
}
static void gtables_note(void)
{
    if (H[H_GT_FIRST].mode != 2) return;
    rh_log("hook-note game tables: retail-entered:");
    for (int i = 0; i <= H_GT_LAST - H_GT_FIRST; i++) if (g_gth[i]) rh_log(" %s %ld;", H[H_GT_FIRST + i].name, g_gth[i]);
    rh_log("\nhook-note game tables' gates:");
    for (int i = 0; i < GS_N; i++) if (g_gts[i]) rh_log(" %s %ld;", GT_SITE[i].what, g_gts[i]);
    rh_log(" DeleteFileA %ld; CreateScalableFontResourceA %ld; AddFontResourceA %ld; CreateFontA %ld\n", g_gts[GS_N], g_gts[GS_N + 1],
           g_gts[GS_N + 2], g_gts[GS_N + 3]);
}
