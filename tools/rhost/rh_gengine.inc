/* rh_gengine.inc — included by rh_hooks.c after rh_gdevice.inc: src/gengine.c — the subsystem start-up 0x4cff00, the
 * collision tables' init 0x4cd460, DirectSound's init 0x4d6570 + its enumeration callback 0x4d5d00, the pad pick 0x4d0470,
 * the key-table count 0x4d0a30, the whitespace strip 0x4c3680 — entry hooks, once a boot. Not hooked: the engine config
 * 0x406960 (its ~60 ini getter calls read retail's CIniFile under rhost through one call-struct field per getter, at a
 * different depth each — as gboot's game config 0x407c70). Imports through retail's IAT; DirectSound through the objects
 * (rhost's silent DSound8); gates for the VFS mounts (retail's archives are its hermetic files), AudioMgr 0x4d5b90 and the
 * EAX listener 0x4eee40 / 0x4eee90. 0x4cff00's ported callees with gates of their own find their context through GB_PARENT
 * (rh_gboot.inc: the renderer / cache / view / pad edges from GC_GE_SUB). */
#include "gengine.h"
static const struct { int kind, parent; uint32_t depth; } GE_PARENT[] = {
    { GC_GE_DS, GC_GE_SUB, 0x1c },            /* 0x4d0192 */
};
static int ge_try(int kind, uint32_t *out, int depth)
{
    if (g_gc_n && (int)g_gc_kind[g_gc_n - 1] == kind) { *out = g_gc_esp[g_gc_n - 1]; return 1; }
    if (depth > 3) return 0;
    for (size_t i = 0; i < sizeof GE_PARENT / sizeof GE_PARENT[0]; i++) {
        uint32_t e;
        if (GE_PARENT[i].kind != kind || !ge_try(GE_PARENT[i].parent, &e, depth + 1)) continue;
        *out = e - GE_PARENT[i].depth - 4u;
        return 1;
    }
    return 0;
}
static long g_geg[8];
static uint32_t ge_site(int k, int kind, uint32_t depth, uint32_t n, const char *what)
{
    uint32_t e;
    if (!ge_try(kind, &e, 0)) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_geg[k]++;
    return e - depth + 4u * n;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
static int32_t ge_mount(int k, uint32_t fn, const char *what, nnk_vfs *v, const char *name, uint32_t map)
{
    const uint32_t a[3] = { U(name), map, 0 };
    return (int32_t)gate_call(fn, ge_site(k, GC_GE_SUB, 0x24, 3, what), U(v), a, 3);
}
static int32_t b_ge_mount_base(nnk_vfs *v, const char *n, uint32_t m) { return ge_mount(0, 0x4d3450u, "0x4cfffe → 0x4d3450", v, n, m); }
static int32_t b_ge_mount_1201(nnk_vfs *v, const char *n, uint32_t m) { return ge_mount(1, 0x4d3850u, "0x4d002f → 0x4d3850", v, n, m); }
static int32_t b_ge_mount_a00(nnk_vfs *v, const char *n, uint32_t m) { return ge_mount(2, 0x4d3850u, "0x4d0061 → 0x4d3850", v, n, m); }
static int32_t b_ge_mount_us(nnk_vfs *v, const char *n, uint32_t m) { return ge_mount(3, 0x4d3850u, "0x4d0092 → 0x4d3850", v, n, m); }
static int32_t b_ge_audio_mgr(ge_audio *cfg, DWORD_PTR aff)
{ const uint32_t a[2] = { U(cfg), (uint32_t)aff }; return (int32_t)gate_call(0x4d5b90u, ge_site(4, GC_GE_SUB, 0x20, 2, "0x4d01c6 → 0x4d5b90"), 0, a, 2); }
static void b_ge_eax_init(gm_eaxl *x, IDirectSound8 *ds, uint32_t rate, uint32_t bits)
{ const uint32_t a[3] = { U(ds), rate, bits }; gate_call(0x4eee40u, ge_site(5, GC_GE_DS, 0xc8, 3, "0x4d6753 → 0x4eee40"), U(x), a, 3); }
static void b_ge_eax_env(gm_eaxl *x, const float *env)
{ const uint32_t a[1] = { U(env) }; gate_call(0x4eee90u, ge_site(6, GC_GE_DS, 0xc0, 1, "0x4d6774 → 0x4eee90"), U(x), a, 1); }
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gengine_bind(void)
{
    gengine_calls *c = &g_gengine_calls;
    c->module = IAT(__typeof__(*c->module), 0x52b274u);
    c->prio_proc = c->aff_proc = c->aff_proc2 = IAT(__typeof__(*c->prio_proc), 0x52b230u);
    c->prio_set = IAT(__typeof__(*c->prio_set), 0x52b0f0u);
    c->aff_get = IAT(__typeof__(*c->aff_get), 0x52b0ecu);
    c->aff_set = IAT(__typeof__(*c->aff_set), 0x52b0e8u);
    c->thr_cur = IAT(__typeof__(*c->thr_cur), 0x52b0e4u);
    c->thr_aff = IAT(__typeof__(*c->thr_aff), 0x52b0e0u);
    c->mount_base = b_ge_mount_base; c->mount_1201 = b_ge_mount_1201; c->mount_a00 = b_ge_mount_a00; c->mount_us = b_ge_mount_us;
    c->audio_mgr = b_ge_audio_mgr;
    c->ds_enum = IAT(__typeof__(*c->ds_enum), 0x52b030u);
    c->ds_create = IAT(__typeof__(*c->ds_create), 0x52b034u);
    c->eax_init = b_ge_eax_init; c->eax_env = b_ge_eax_env;
    c->cwd = IAT(__typeof__(*c->cwd), 0x52b29cu);
    gengine_refs *r = &g_gengine;
    r->hwnd = (HWND *)(uintptr_t)0x56eea4u;
    r->windowed = (uint8_t *)(uintptr_t)0x56ed8eu;
    r->keys = (const ge_key *)(uintptr_t)0x5385a0u;
    r->assign = (const ge_assign *)(uintptr_t)0x5389b8u;
    r->bind_def = (const ge_binddef *)(uintptr_t)0x569b98u;
    r->rc_caps = (const uint32_t *)(uintptr_t)0x52c56cu;
    r->base = (const char *)(uintptr_t)0x52c560u;
    r->vfs = (nnk_vfs *)(uintptr_t)0x5dac28u;
    r->client = (int32_t *)(uintptr_t)0x569db8u;
    r->ds = (IDirectSound8 **)(uintptr_t)0x5dd710u;
    r->hw_static_only = (uint8_t *)(uintptr_t)0x5dd709u;
    r->listener = (IDirectSound3DListener **)(uintptr_t)0x5dd70cu;
    r->lis_params = (DS3DLISTENER *)(uintptr_t)0x569dd0u;
    r->eaxl = (gm_eaxl *)(uintptr_t)0x5dd718u;
    r->iid_listener = (const GUID *)(uintptr_t)0x5483b8u;
    r->ds_enum_cb = (__typeof__(r->ds_enum_cb))(uintptr_t)0x4d5d00u;
}
#undef IAT
#undef U
static long g_geh[H_GE_LAST - H_GE_FIRST + 1];
static void rep_ge(hframe *f)
{
    const uint32_t *a = f->a;
    g_geh[f->h - &H[H_GE_FIRST]]++;
    switch (f->h - H) {
    case H_GE_SUBSYS: gc_push(GC_GE_SUB, f->esp); f->r_eax = (uint32_t)subsys_startup((const ge_startup *)(uintptr_t)a[0], (char *)(uintptr_t)a[1]); gc_pop(); break;
    case H_GE_CAST_TABLES: cast_tables_init(); break;
    case H_GE_DS_INIT: gc_push(GC_GE_DS, f->esp); f->r_eax = (uint32_t)ds_init((const ge_audio *)(uintptr_t)a[0]); gc_pop(); break;
    case H_GE_DS_ENUM_DEV: f->r_eax = (uint32_t)ds_enum_dev((LPGUID)(uintptr_t)a[0], (LPCSTR)(uintptr_t)a[1], (LPCSTR)(uintptr_t)a[2], (LPVOID)(uintptr_t)a[3]); break;
    case H_GE_PAD_WANT: f->r_eax = (uint32_t)pad_want_set((int32_t)a[0]); break;
    case H_GE_KEY_COUNT: f->r_eax = (uint32_t)key_count(); break;
    case H_GE_STRIP_WS: f->r_eax = (uint32_t)(uintptr_t)str_strip_ws((char *)(uintptr_t)a[0]); break;
    default: break;
    }
}
static void gengine_note(void)
{
    if (H[H_GE_FIRST].mode != 2) return;
    rh_log("hook-note gengine: retail-entered:");
    for (int i = 0; i <= H_GE_LAST - H_GE_FIRST; i++) if (g_geh[i]) rh_log(" %s %ld;", H[H_GE_FIRST + i].name, g_geh[i]);
    rh_log("\nhook-note gengine gated:");
    for (int i = 0; i < 8; i++) if (g_geg[i]) rh_log(" [%d] %ld;", i, g_geg[i]);
    rh_log("\n");
}
