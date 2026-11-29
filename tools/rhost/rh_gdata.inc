/* rh_gdata.inc — included by rh_hooks.c after rh_gmisc.inc: the boot data loaders (src/gdata.c) — the scenario data 0x440c00,
 * the scene list 0x4418f0, the music table 0x443390, the four time-attack record files 0x440e90 / 0x441130 / 0x4413e0 /
 * 0x441670, the effect names 0x427ed0 and table 0x42a070 (its .ef2 loads 0x429dc0: a usercall, called by the port only).
 * Entry hooks: the ported app-init tables' gates call these VAs. Retail gates (depths: tools/ida/spdelta.py; most frames
 * aligned to 8): the unpack 0x4c1f00 / 0x4c1de0, the File class, the save directory 0x4c72b0; the music table's destructor
 * site sits below its two _allocas (the file's size: kept from the size gate); the clouds are whited out (fatal); strtok's
 * leftover position into retail's CRT slot (as gtables). */
#include "gdata.h"
#include "crt_core.h"

static long g_dlgate[64];
static uint32_t dl_e(int kind, const char *what)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) return g_gc_esp[g_gc_n - 1];
    if (kind == GC_DLEF2 && g_gc_n && g_gc_kind[g_gc_n - 1] == GC_DLEFTL)     /* 0x42a1fc → 0x429dc0 (aligned caller) */
        return ((g_gc_esp[g_gc_n - 1] - 4u) & ~7u) - 0x574u - 4u;
    rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return 0;
}
static uint32_t dl_sp(int k, int kind, int aligned, uint32_t depth, uint32_t n, const char *what)
{
    const uint32_t e = dl_e(kind, what);
    g_dlgate[k]++;
    return (aligned ? ((e - 4u) & ~7u) : e) - depth + 4u * n;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
#define DL_UNPACK(name, k, kind, al, depth, what) static void *name(unpack_buf *u, const char *n) \
    { const uint32_t a[1] = { U(n) }; return (void *)(uintptr_t)gate_call(0x4c1f00u, dl_sp(k, kind, al, depth, 1, what), U(u), a, 1); }
#define DL_UFREE(name, k, kind, al, depth, what) static void name(unpack_buf *u) { gate_call(0x4c1de0u, dl_sp(k, kind, al, depth, 0, what), U(u), NULL, 0); }
DL_UNPACK(b_dl_scn_unpack, 0, GC_DLSCN, 1, 0x578, "0x440c71 → 0x4c1f00")
DL_UFREE(b_dl_scn_free, 1, GC_DLSCN, 1, 0x574, "0x440d9f → 0x4c1de0")
DL_UFREE(b_dl_scn_free_none, 2, GC_DLSCN, 1, 0x574, "0x440de6 → 0x4c1de0")
DL_UFREE(b_dl_scn_free_bad, 3, GC_DLSCN, 1, 0x574, "0x440e01 → 0x4c1de0")
DL_UNPACK(b_dl_sl_unpack, 4, GC_DLSL, 1, 0x598, "0x44194a → 0x4c1f00")
DL_UFREE(b_dl_sl_free_bad, 5, GC_DLSL, 1, 0x594, "0x441974 → 0x4c1de0")
DL_UFREE(b_dl_sl_free, 6, GC_DLSL, 1, 0x594, "0x441b08 → 0x4c1de0")
static uint32_t g_dl_bgm_size;
static int32_t b_dl_bgm_open(sv_file *f, const char *p, uint32_t attr)
{ const uint32_t a[2] = { U(p), attr }; return (int32_t)gate_call(0x4c18f0u, dl_sp(7, GC_DLBGM, 0, 0x69c, 2, "0x4433f2 → 0x4c18f0"), U(f), a, 2); }
static uint32_t b_dl_bgm_size(sv_file *f) { return g_dl_bgm_size = gate_call(0x4c1cc0u, dl_sp(8, GC_DLBGM, 0, 0x694, 0, "0x443450 → 0x4c1cc0"), U(f), NULL, 0); }
/* after the first _alloca (size + 1, the probe's rounding to 16): the read's ESP */
static uint32_t dl_bgm_buf(void) { return ((dl_e(GC_DLBGM, "0x443390's _alloca") - 0x694u) - (g_dl_bgm_size + 1u)) & ~15u; }
static int32_t b_dl_bgm_read(sv_file *f, void *b, uint32_t n, uint32_t *g)
{ const uint32_t a[3] = { U(b), n, U(g) }; g_dlgate[9]++; return (int32_t)gate_call(0x4c1aa0u, dl_bgm_buf(), U(f), a, 3); }
static void b_dl_bgm_dtor(sv_file *f) { g_dlgate[10]++; gate_call(0x4c1da0u, (dl_bgm_buf() - (g_dl_bgm_size + 1u)) & ~15u, U(f), NULL, 0); }
/* retail's ptd->_token (strtok's position): the port CRT's per-thread data — rhost's arena puts the main thread's at 0x20000010
 * (_token 0x20000028); the product's real heap anywhere */
static void b_dl_bgm_token(uint32_t off, uint32_t size) { *(uint32_t *)(crt_getptd() + PTD_TOKEN) = dl_bgm_buf() + off; g_dlgate[11]++; (void)size; }
DL_UNPACK(b_dl_tex_unpack, 12, GC_DLEFTN, 1, 0x570, "0x427f2a → 0x4c1f00")
DL_UFREE(b_dl_eft_free_err, 13, GC_DLEFTN, 1, 0x56c, "0x427f47 → 0x4c1de0")
DL_UFREE(b_dl_tex_free, 14, GC_DLEFTN, 1, 0x56c, "0x428019 → 0x4c1de0")
DL_UNPACK(b_dl_mesh_unpack, 15, GC_DLEFTN, 1, 0x570, "0x42803a → 0x4c1f00")
DL_UFREE(b_dl_mesh_free, 16, GC_DLEFTN, 1, 0x56c, "0x4280d5 → 0x4c1de0")
DL_UNPACK(b_dl_list_unpack, 17, GC_DLEFTL, 1, 0x568, "0x42a0e8 → 0x4c1f00")
DL_UFREE(b_dl_list_free_err, 18, GC_DLEFTL, 1, 0x564, "0x42a107 → 0x4c1de0")
DL_UFREE(b_dl_list_free, 19, GC_DLEFTL, 1, 0x564, "0x42a1c1 → 0x4c1de0")
DL_UFREE(b_dl_list_free2, 20, GC_DLEFTL, 1, 0x564, "0x42a22c → 0x4c1de0")
DL_UNPACK(b_dl_ef2_unpack, 21, GC_DLEF2, 0, 0x14c, "0x429e5a → 0x4c1f00")
DL_UFREE(b_dl_ef2_free_none, 22, GC_DLEF2, 0, 0x148, "0x429e74 → 0x4c1de0")
DL_UFREE(b_dl_ef2_free, 23, GC_DLEF2, 0, 0x148, "0x42a042 → 0x4c1de0")
/* the record files: the clouds whited out; the save directory and the File class through gates */
static uint8_t b_dl_cl_has(void *o, const char *n) { rh_fatal("gdata: a cloud's call under rhost"); return 0; }
static int32_t b_dl_cl_size(void *o, const char *n) { rh_fatal("gdata: a cloud's call under rhost"); return 0; }
static int32_t b_dl_cl_read(void *o, const char *n, void *b, uint32_t k) { rh_fatal("gdata: a cloud's call under rhost"); return 0; }
static int32_t b_dl_msg(void *w, const char *t, const char *c, uint32_t type)
{ return (*(int (WINAPI *volatile *)(void *, LPCSTR, LPCSTR, UINT))(uintptr_t)0x52b308u)(w, t, c, type); }
#define DL_REC(tag, k, kind, dp, dr, dd) \
    static int32_t b_dl_##tag##_path(char *o, int32_t fl) { const uint32_t a[2] = { U(o), U(fl) }; return (int32_t)gate_call(0x4c72b0u, dl_sp(k, kind, 0, dp, 2, #tag " path"), 0, a, 2); } \
    static int32_t b_dl_##tag##_open(sv_file *f, const char *p, uint32_t at) { const uint32_t a[2] = { U(p), at }; return (int32_t)gate_call(0x4c18f0u, dl_sp(k + 1, kind, 0, dp, 2, #tag " open"), U(f), a, 2); } \
    static int32_t b_dl_##tag##_read(sv_file *f, void *b, uint32_t n, uint32_t *g) { const uint32_t a[3] = { U(b), n, U(g) }; return (int32_t)gate_call(0x4c1aa0u, dl_sp(k + 2, kind, 0, dr, 3, #tag " read"), U(f), a, 3); } \
    static void b_dl_##tag##_dtor(sv_file *f) { gate_call(0x4c1da0u, dl_sp(k + 3, kind, 0, dd, 0, #tag " dtor"), U(f), NULL, 0); }
DL_REC(ta, 24, GC_DLTA, 0x3f8, 0x3fc, 0x3f0)
DL_REC(tac, 28, GC_DLTAC, 0x3f8, 0x3fc, 0x3f0)
DL_REC(ta2, 32, GC_DLTA2, 0x184, 0x188, 0x17c)
DL_REC(ta2c, 36, GC_DLTA2C, 0x184, 0x188, 0x17c)
#define DL_RECCALLS(tag) (dl_rec_calls){ b_dl_cl_has, b_dl_cl_size, b_dl_cl_read, b_dl_msg, b_dl_cl_has, b_dl_cl_size, b_dl_cl_read, b_dl_msg, \
                                         b_dl_##tag##_path, b_dl_##tag##_open, b_dl_##tag##_read, b_dl_##tag##_dtor }
#undef U
static void gdata_bind(void)
{
    g_dl_calls.scn_unpack = b_dl_scn_unpack; g_dl_calls.scn_free = b_dl_scn_free; g_dl_calls.scn_free_none = b_dl_scn_free_none;
    g_dl_calls.scn_free_bad = b_dl_scn_free_bad; g_dl_calls.sl_unpack = b_dl_sl_unpack; g_dl_calls.sl_free_bad = b_dl_sl_free_bad;
    g_dl_calls.sl_free = b_dl_sl_free; g_dl_calls.bgm_open = b_dl_bgm_open; g_dl_calls.bgm_size = b_dl_bgm_size;
    g_dl_calls.bgm_read = b_dl_bgm_read; g_dl_calls.bgm_dtor = b_dl_bgm_dtor; g_dl_calls.bgm_token_out = b_dl_bgm_token;
    g_dl_calls.ta = DL_RECCALLS(ta); g_dl_calls.ta_cat = DL_RECCALLS(tac); g_dl_calls.ta2 = DL_RECCALLS(ta2); g_dl_calls.ta2_cat = DL_RECCALLS(ta2c);
    g_dl_calls.tex_unpack = b_dl_tex_unpack; g_dl_calls.eft_free_err = b_dl_eft_free_err; g_dl_calls.tex_free = b_dl_tex_free;
    g_dl_calls.mesh_unpack = b_dl_mesh_unpack; g_dl_calls.mesh_free = b_dl_mesh_free; g_dl_calls.list_unpack = b_dl_list_unpack;
    g_dl_calls.list_free_err = b_dl_list_free_err; g_dl_calls.list_free = b_dl_list_free; g_dl_calls.list_free2 = b_dl_list_free2;
    g_dl_calls.ef2_unpack = b_dl_ef2_unpack; g_dl_calls.ef2_free_none = b_dl_ef2_free_none; g_dl_calls.ef2_free = b_dl_ef2_free;
    g_dl.scn_names = (__typeof__(g_dl.scn_names))(uintptr_t)0x5305d4u;
    g_dl.scn_rec_size = (__typeof__(g_dl.scn_rec_size))(uintptr_t)0x55a248u;
    g_dl.n_kinds = (__typeof__(g_dl.n_kinds))(uintptr_t)0x577cecu;
    g_dl.kinds = (__typeof__(g_dl.kinds))(uintptr_t)0x578bf0u;
    g_dl.n_enemies = (__typeof__(g_dl.n_enemies))(uintptr_t)0x577ce4u;
    g_dl.enemies = (__typeof__(g_dl.enemies))(uintptr_t)0x578a9cu;
    g_dl.items = (__typeof__(g_dl.items))(uintptr_t)0x57dc08u;
    g_dl.curve = (__typeof__(g_dl.curve))(uintptr_t)0x578aa0u;
    g_dl.n_eex = (__typeof__(g_dl.n_eex))(uintptr_t)0x577ce8u;
    g_dl.eex = (__typeof__(g_dl.eex))(uintptr_t)0x578a98u;
    g_dl.n_maps = (__typeof__(g_dl.n_maps))(uintptr_t)0x578bf8u;
    g_dl.maps = (__typeof__(g_dl.maps))(uintptr_t)0x578bfcu;
    g_dl.n_bgm = (__typeof__(g_dl.n_bgm))(uintptr_t)0x578a8cu;
    g_dl.bgms = (__typeof__(g_dl.bgms))(uintptr_t)0x578a94u;
    g_dl.steam = (__typeof__(g_dl.steam))(uintptr_t)0x5b9558u;
    g_dl.gog = (__typeof__(g_dl.gog))(uintptr_t)0x5b9554u;
    g_dl.profile_here = (__typeof__(g_dl.profile_here))(uintptr_t)0x56ed8cu;
    g_dl.file_vt = (__typeof__(g_dl.file_vt))(uintptr_t)0x52bdc0u;
    g_dl.ta = (__typeof__(g_dl.ta))(uintptr_t)0x577a50u;
    g_dl.ta_cat = (__typeof__(g_dl.ta_cat))(uintptr_t)0x5777c8u;
    g_dl.ta2 = (__typeof__(g_dl.ta2))(uintptr_t)0x5777acu;
    g_dl.ta2_cat = (__typeof__(g_dl.ta2_cat))(uintptr_t)0x577794u;
    g_dl.img = (__typeof__(g_dl.img))(uintptr_t)0x55a32cu;
    g_dl.model = (__typeof__(g_dl.model))(uintptr_t)0x5735ecu;
    g_dl.eft = (__typeof__(g_dl.eft))(uintptr_t)0x578a70u;
}
static long g_dlh[12];
static void rep_dl(hframe *f)
{
    g_dlh[f->h - &H[H_DL_FIRST]]++;
    switch (f->h - H) {
    case H_DL_SCN: gc_push(GC_DLSCN, f->esp); scn_data_load(); gc_pop(); break;
    case H_DL_SL: gc_push(GC_DLSL, f->esp); scene_list_load(); gc_pop(); break;
    case H_DL_BGM: gc_push(GC_DLBGM, f->esp); bgm_table_load(); gc_pop(); break;
    case H_DL_TA: gc_push(GC_DLTA, f->esp); ta_records_load(); gc_pop(); break;
    case H_DL_TAC: gc_push(GC_DLTAC, f->esp); ta_records_cat_load(); gc_pop(); break;
    case H_DL_TA2: gc_push(GC_DLTA2, f->esp); ta2_records_load(); gc_pop(); break;
    case H_DL_TA2C: gc_push(GC_DLTA2C, f->esp); ta2_records_cat_load(); gc_pop(); break;
    case H_DL_EFTN: gc_push(GC_DLEFTN, f->esp); eft_names_load(); gc_pop(); break;
    default: gc_push(GC_DLEFTL, f->esp); eft_table_load(); gc_pop(); break;
    }
}
static void gdata_note(void)
{
    if (H[H_DL_FIRST].mode != 2) return;
    rh_log("hook-note data loaders: retail-entered:");
    for (int i = 0; i <= H_DL_LAST - H_DL_FIRST; i++) if (g_dlh[i]) rh_log(" %s %ld;", H[H_DL_FIRST + i].name, g_dlh[i]);
    rh_log("\nhook-note data loaders' gates:");
    for (int i = 0; i < 40; i++) if (g_dlgate[i]) rh_log(" [%d] %ld;", i, g_dlgate[i]);
    rh_log("\n");
}
