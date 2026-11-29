/* gminit.c — the static objects' constructors the CRT's dynamic initializers run (thunks .text 0x529a00..0x529db5).
 * See gminit.h. No float arithmetic: the only float stores are constants (fld1 / fldz → their bit patterns). Channel runs
 * are retail's countdown loops (`mov ebx, n−1 … sub ebx, 1; jns`): n resets at stride 0xAC, in address order. */
#include "gminit.h"
#include "rsprite.h"
#include <stdlib.h>
#include <string.h>

static inline rchannel *CH(void *o, uint32_t off) { return (rchannel *)((uint8_t *)o + off); }
static inline uint32_t *U32(void *o, uint32_t off) { return (uint32_t *)((uint8_t *)o + off); }
static inline void RUN(void *o, uint32_t off, int32_t n) { for (int32_t i = 0; i < n; i++) rs_channel_reset(CH(o, off + 0xacu * (uint32_t)i)); }

/* ---- port defaults */
/* PORT-DEBT(gminit-calls, stub, 0x4eddd0): the sound thread's stop (0x4eddd0 → 0x4edd70) and the EAX listener's
 * destructor (0x4d6480) are not ported; the port's EAXListener vtable is a placeholder (retail .rdata 0x538c78) */
static uint32_t no_stop(gm_thread *t) { (void)t; return 0xffffffffu; }
static void no_eaxl_dtor(gm_eaxl *l) { (void)l; }
static const void *const s_vt_eaxl[2] = { 0, 0 };
gminit_refs g_gminit = { 0, 0, 0, 0, 0, s_vt_eaxl, timer_font_static_exit, menu_font_static_exit, vfs_static_exit,
                         thread_static_exit, eaxl_static_exit };
gminit_calls g_gminit_calls = { atexit, atexit, atexit, atexit, atexit, no_stop, no_eaxl_dtor, atexit };

/* ================================================================ the pause menu's panels */

/* FUN_0041e5e0 (thiscall): the tab bar's constructor — channels +0x10, +0xBC, +0x168, +0x214, +0x2C0 and 7 from +0x36C;
 * then +0xC = 0, +8 = 0, +4 = −1 (stores downward) */
void *rm_tabs_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    rs_channel_reset(CH(p, 0x168));
    rs_channel_reset(CH(p, 0x214));
    rs_channel_reset(CH(p, 0x2c0));
    RUN(p, 0x36c, 7);
    *U32(p, 0xc) = 0;
    *U32(p, 0x8) = 0;
    *U32(p, 0x4) = 0xffffffffu;
    return p;
}

/* FUN_004145f0 (thiscall): the 9-slot grid's — channels +0x10, +0xBC, 9 from +0x168, 9 from +0x774, 9 from +0xD80;
 * +4 (the selected row) = 0 */
void *rm_grid9_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 9);
    RUN(p, 0x774, 9);
    RUN(p, 0xd80, 9);
    *U32(p, 0x4) = 0;
    return p;
}

/* FUN_00415260 (thiscall): the 8-slot grid's — channels +0x10, +0xBC, 8 from +0x168, 8 from +0x6C8, 8 from +0xC28; +4 = 0 */
void *rm_grid8_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 8);
    RUN(p, 0x6c8, 8);
    RUN(p, 0xc28, 8);
    *U32(p, 0x4) = 0;
    return p;
}

/* FUN_004160b0 (thiscall): the 15-slot grid's — channels +0x10, +0xBC, 15 from +0x168, 15 from +0xB7C, 15 from +0x1590 */
void *rm_grid15_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 15);
    RUN(p, 0xb7c, 15);
    RUN(p, 0x1590, 15);
    return p;
}

/* FUN_00412d00 (thiscall): the 20-slot grid's — channels +0x10, +0xBC, 20 from +0x168, 20 from +0xED8, 20 from +0x1C48 */
void *rm_grid20_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 20);
    RUN(p, 0xed8, 20);
    RUN(p, 0x1c48, 20);
    return p;
}

/* FUN_004138c0 (thiscall): the counted 12-grid's — channels +0x10, +0xBC, 12 from +0x168, 12 from +0x978, +0x1188; +4 = 0 */
void *rm_cgrid12_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 12);
    RUN(p, 0x978, 12);
    rs_channel_reset(CH(p, 0x1188));
    *U32(p, 0x4) = 0;
    return p;
}

/* FUN_00417a90 (thiscall): the counted 32-grid's — channels +0x10, +0xBC, 32 from +0x168, 32 from +0x16E8, then +0x2C68,
 * +0x2D14, +0x2DC4, +0x2E78, +0x2F24 (not one stride: other fields between); +4 = 20 */
void *rm_cgrid32_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 32);
    RUN(p, 0x16e8, 32);
    rs_channel_reset(CH(p, 0x2c68));
    rs_channel_reset(CH(p, 0x2d14));
    rs_channel_reset(CH(p, 0x2dc4));
    rs_channel_reset(CH(p, 0x2e78));
    rs_channel_reset(CH(p, 0x2f24));
    *U32(p, 0x4) = 20;
    return p;
}

/* FUN_00419280 (thiscall): the counted 24-grid's — channels +0x10, +0xBC, 24 from +0x168, 24 from +0x1188, then +0x21A8,
 * +0x2254, +0x2304, +0x23B8, +0x2464; +4 = 20 */
void *rm_cgrid24_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 24);
    RUN(p, 0x1188, 24);
    rs_channel_reset(CH(p, 0x21a8));
    rs_channel_reset(CH(p, 0x2254));
    rs_channel_reset(CH(p, 0x2304));
    rs_channel_reset(CH(p, 0x23b8));
    rs_channel_reset(CH(p, 0x2464));
    *U32(p, 0x4) = 20;
    return p;
}

/* FUN_00410be0 (thiscall): the flags panel's — channels +0x10, +0xBC, 2 from +0x168, +0x2C0, +0x388, 7 from +0x444,
 * +0x8F8, 15 from +0x9A4, +0x13B8, 15 from +0x1464, +0x1E78, +0x1F2C, +0x1FD8; +0x43C = 0 */
void *rm_flags_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 2);
    rs_channel_reset(CH(p, 0x2c0));
    rs_channel_reset(CH(p, 0x388));
    RUN(p, 0x444, 7);
    rs_channel_reset(CH(p, 0x8f8));
    RUN(p, 0x9a4, 15);
    rs_channel_reset(CH(p, 0x13b8));
    RUN(p, 0x1464, 15);
    rs_channel_reset(CH(p, 0x1e78));
    rs_channel_reset(CH(p, 0x1f2c));
    rs_channel_reset(CH(p, 0x1fd8));
    *U32(p, 0x43c) = 0;
    return p;
}

/* FUN_0041d2a0 (thiscall): the save list's — channels +0x4, +0xB0, 8 from +0x15C, 8 from +0x6BC */
void *rm_saves_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x4));
    rs_channel_reset(CH(p, 0xb0));
    RUN(p, 0x15c, 8);
    RUN(p, 0x6bc, 8);
    return p;
}

/* FUN_0040f6d0 (thiscall): the load panel's (three rows) — channels +0x10, +0xBC, 3 from +0x168 */
void *rm_panel3a_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 3);
    return p;
}

/* FUN_0040ffb0 (thiscall): the save panel's (three rows) — the same body as 0x40f6d0 */
void *rm_panel3b_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 3);
    return p;
}

/* FUN_0040eec0 (thiscall): the two-row panel's — channels +0x10, +0xBC, 2 from +0x168 */
void *rm_panel2_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 2);
    return p;
}

/* FUN_0041ab80 (thiscall): a gauge's (ChannelObj11) — channels +0x14, +0xC0, 2 from +0x16C */
void *rm_gauge_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x14));
    rs_channel_reset(CH(p, 0xc0));
    RUN(p, 0x16c, 2);
    return p;
}

/* FUN_0041f200 (thiscall): a channel pair's (ChannelObj_174) — channels +0x1C, +0xC8 */
void *rm_pair_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x1c));
    rs_channel_reset(CH(p, 0xc8));
    return p;
}

/* FUN_0041b430 (thiscall): the status panel's — channels +0x8, 8 from +0xB4, +0x614, 2 from +0x6C0, +0x818; the pairs
 * +0x8C8, +0xA3C, +0xBB0 (0x41f200); the gauges +0xD24, +0xFE8 (0x41ab80); +4 = 0 */
void *rm_status_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    RUN(p, 0xb4, 8);
    rs_channel_reset(CH(p, 0x614));
    RUN(p, 0x6c0, 2);
    rs_channel_reset(CH(p, 0x818));
    rm_pair_ctor((uint8_t *)p + 0x8c8);
    rm_pair_ctor((uint8_t *)p + 0xa3c);
    rm_pair_ctor((uint8_t *)p + 0xbb0);
    rm_gauge_ctor((uint8_t *)p + 0xd24);
    rm_gauge_ctor((uint8_t *)p + 0xfe8);
    *U32(p, 0x4) = 0;
    return p;
}

/* FUN_00416a50 (thiscall): the item description bar's — channels frame (+0), back (+0xAC), box (+0x9B8); the two dwords
 * past the struct (+0xA64, +0xA68) = 0; the first bytes of laid (+0x478), laid + 0x80, laid + 0xA0, shown (+0x718),
 * shown + 0x80, shown + 0xA0 = 0 */
void *rm_infobar_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x0));
    rs_channel_reset(CH(p, 0xac));
    rs_channel_reset(CH(p, 0x9b8));
    *U32(p, 0xa64) = 0;
    *U32(p, 0xa68) = 0;
    uint8_t *b = p;
    b[0x478] = 0;
    b[0x4f8] = 0;
    b[0x518] = 0;
    b[0x718] = 0;
    b[0x798] = 0;
    b[0x7b8] = 0;
    return p;
}

/* ================================================================ the shop's panels */

/* FUN_0040e1b0 (thiscall): the upgrade list's — 3 rows from +0x8, 3 icons from +0x20C, then +0x410 (cursor), +0x4BC,
 * +0x568, +0x614, +0x6C0, +0x76C, +0x818; +0 (the sword selected) = 0 */
void *sh_upgrade_ctor(void *p)
{
    RUN(p, 0x8, 3);
    RUN(p, 0x20c, 3);
    rs_channel_reset(CH(p, 0x410));
    rs_channel_reset(CH(p, 0x4bc));
    rs_channel_reset(CH(p, 0x568));
    rs_channel_reset(CH(p, 0x614));
    rs_channel_reset(CH(p, 0x6c0));
    rs_channel_reset(CH(p, 0x76c));
    rs_channel_reset(CH(p, 0x818));
    *U32(p, 0x0) = 0;
    return p;
}

/* FUN_0040d5c0 (thiscall): the upgrade's yes / no panel's — channels +0x10, +0xBC, 2 rows from +0x168 */
void *sh_upanel_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 2);
    return p;
}

/* FUN_0040c3d0 (thiscall; CEmprAnimeCtrl): the upgrade result's — channels +0x18, +0xC4, +0x170, +0x21C; the texture
 * (+4) and the four sheets (+8..+0x14) = 0; the frame last shown (+0x2DC) = −1 */
void *sh_uresult_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x18));
    rs_channel_reset(CH(p, 0xc4));
    rs_channel_reset(CH(p, 0x170));
    rs_channel_reset(CH(p, 0x21c));
    *U32(p, 0x4) = 0;
    *U32(p, 0x8) = 0;
    *U32(p, 0xc) = 0;
    *U32(p, 0x10) = 0;
    *U32(p, 0x14) = 0;
    *U32(p, 0x2dc) = 0xffffffffu;
    return p;
}

/* FUN_00424490 (thiscall): the shop's menu panel's — channels +0x8, +0xB4, +0x160, 3 rows from +0x20C, +0x410 */
void *sh_panel_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    rs_channel_reset(CH(p, 0xb4));
    rs_channel_reset(CH(p, 0x160));
    RUN(p, 0x20c, 3);
    rs_channel_reset(CH(p, 0x410));
    return p;
}

/* FUN_00422880 (thiscall): the held 12-grid's — channels +0x8, +0xB4, 12 cells from +0x160; +4 = 0 */
void *sh_cgrid12_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    rs_channel_reset(CH(p, 0xb4));
    RUN(p, 0x160, 12);
    *U32(p, 0x4) = 0;
    return p;
}

/* FUN_00423310 (thiscall): the Catastrophe 4-slot grid's — channels +0x8, +0xB4, 4 cells from +0x160; +4 = 1 */
void *sh_cgrid4_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    rs_channel_reset(CH(p, 0xb4));
    RUN(p, 0x160, 4);
    *U32(p, 0x4) = 1;
    return p;
}

/* FUN_00421130 (thiscall): the sell panel's — channels +0x10, +0xBC, 2 buttons from +0x168 */
void *sh_panel2_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x10));
    rs_channel_reset(CH(p, 0xbc));
    RUN(p, 0x168, 2);
    return p;
}

/* FUN_00421aa0 (thiscall): the item list's — channels +0x8, +0xB4, 8 icons from +0x160, 8 rows from +0x6C0, +0xC20,
 * +0xCCC, +0xD78 */
void *sh_list_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    rs_channel_reset(CH(p, 0xb4));
    RUN(p, 0x160, 8);
    RUN(p, 0x6c0, 8);
    rs_channel_reset(CH(p, 0xc20));
    rs_channel_reset(CH(p, 0xccc));
    rs_channel_reset(CH(p, 0xd78));
    return p;
}

/* FUN_004202d0 (thiscall): the quantity box's — channels +0x8, +0xB4, +0x160, +0x20C, 2 buttons from +0x2B8 */
void *sh_qty_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    rs_channel_reset(CH(p, 0xb4));
    rs_channel_reset(CH(p, 0x160));
    rs_channel_reset(CH(p, 0x20c));
    RUN(p, 0x2b8, 2);
    return p;
}

/* ================================================================ the others */

/* FUN_0042cfc0 (thiscall): a bitmap font's — the glyphs (0x7BC bytes) cleared (memset 0x4f6a50); then fld1 stored to
 * +0x7C4, +0x7C0, +0x7C8 (the texture) = 0, +0x7BC (line_h) = 1.0 — retail's store order */
rbmfont *rbmfont_ctor(rbmfont *f)
{
    memset(f, 0, 0x7bc);
    f->unk_7c4 = 0x3f800000u;             /* 1.0f (fst dword) */
    f->space = 1.0f;
    f->tex = NULL;
    f->line_h = 1.0f;
    return f;
}

/* FUN_004d33a0 (thiscall): the archive VFS's — each slot's mapping / view / flags 0, its file −1; tab, names, count,
 * names_size 0; nslots and the two dwords past it (+0x1A8, +0x1AC) 0. Retail's store order (zeros, then the −1s) */
nnk_vfs *nnk_vfs_ctor(nnk_vfs *v)
{
    for (int i = 0; i < NNK_MAX_SLOTS; i++) {
        v->slot[i].mapping = 0;
        v->slot[i].view = 0;
        v->slot[i].flags = 0;
    }
    for (int i = 0; i < NNK_MAX_SLOTS; i++) v->slot[i].file = INVALID_HANDLE_VALUE;
    v->tab = 0;
    v->names = 0;
    v->count = 0;
    v->names_size = 0;
    v->nslots = 0;
    *U32(v, 0x1a8) = 0;                   /* past nnk.h's struct: retail's object is 0x1B0 bytes (see gminit.h) */
    *U32(v, 0x1ac) = 0;
    return v;
}

/* FUN_004edc50 (thiscall): the sound thread object's — its five dwords 0 */
gm_thread *gm_thread_ctor(gm_thread *t)
{
    t->thread = 0;
    t->unk_04 = 0;
    t->flags = 0;
    t->unk_0c = 0;
    t->unk_10 = 0;
    return t;
}

/* FUN_004eefa0 (thiscall): the EAX listener's — +8 = 0, the vtable (.rdata 0x538c78), +0xC..+0x43 cleared (memset
 * 0x4f6a50), +0x44..+0x50 = 0, +4 (the interface) = 0 — retail's store order */
gm_eaxl *gm_eaxl_ctor(gm_eaxl *l)
{
    l->unk_08 = 0;
    l->vt = g_gminit.vt_eaxl;
    memset(l->unk_0c, 0, sizeof l->unk_0c);
    l->unk_44 = 0;
    l->unk_48 = 0;
    l->unk_4c = 0;
    l->unk_50 = 0;
    l->iface = 0;
    return l;
}

/* ================================================================ the initializer thunks with an atexit */

/* FUN_00529a00: the timer font (0x57cba8) constructed (0x42cfc0); atexit(0x52a730) */
int timer_font_static_init(void)
{
    rbmfont_ctor(g_gminit.timer_font);
    return g_gminit_calls.atexit_timer_font(g_gminit.exit_timer_font);   /* 0x529a0f */
}

/* FUN_00529a20: the menus' font (0x57d378) constructed (0x42cfc0); atexit(0x52a740) */
int menu_font_static_init(void)
{
    rbmfont_ctor(g_gminit.menu_font);
    return g_gminit_calls.atexit_menu_font(g_gminit.exit_menu_font);     /* 0x529a2f */
}

/* FUN_00529c30: the archive VFS (0x5dac28) constructed (0x4d33a0); atexit(0x52a7a0) */
int vfs_static_init(void)
{
    nnk_vfs_ctor(g_gminit.vfs);
    return g_gminit_calls.atexit_vfs(g_gminit.exit_vfs);                 /* 0x529c3f */
}

/* FUN_00529d60: the sound thread object (0x5dd6d8) constructed (0x4edc50); atexit(0x52a830) */
int thread_static_init(void)
{
    gm_thread_ctor(g_gminit.thread);
    return g_gminit_calls.atexit_thread(g_gminit.exit_thread);           /* 0x529d6f */
}

/* FUN_00529da0: the EAX listener (0x5dd718) constructed (0x4eefa0); atexit(0x52a870) */
int eaxl_static_init(void)
{
    gm_eaxl_ctor(g_gminit.eaxl);
    return g_gminit_calls.atexit_eaxl(g_gminit.exit_eaxl);               /* 0x529daf */
}

/* FUN_0052a730: the timer font's destructor — 0x42d000 is a bare `ret` */
void timer_font_static_exit(void) {}

/* FUN_0052a740: the menus' font's — 0x42d000 (`ret`) */
void menu_font_static_exit(void) {}

/* FUN_0052a7a0: the archive VFS's — 0x4d3440 jumps to nnk_release (FUN_004d30f0) */
void vfs_static_exit(void) { nnk_release(g_gminit.vfs); }

/* FUN_0052a830: the sound thread object's — 0x4eddd0 (stop, wait forever) */
void thread_static_exit(void) { g_gminit_calls.thread_stop(g_gminit.thread); }   /* 0x52a835 */

/* FUN_0052a870: the EAX listener's — 0x4d6480 */
void eaxl_static_exit(void) { g_gminit_calls.eaxl_dtor(g_gminit.eaxl); }         /* 0x52a875 */

/* ================================================================ the atexit-only initializers */
const uint32_t gm_atexit_thunk[GM_ATEXIT_N] = {
    0x529750u,
    0x529780u,
    0x529790u,
    0x5297a0u,
    0x5297b0u,
    0x5297c0u,
    0x5297d0u,
    0x5297e0u,
    0x5297f0u,
    0x529800u,
    0x529810u,
    0x529820u,
    0x529830u,
    0x529840u,
    0x529850u,
    0x529860u,
    0x529870u,
    0x529880u,
    0x529890u,
    0x5298a0u,
    0x5298b0u,
    0x5298c0u,
    0x5298d0u,
    0x5298e0u,
    0x5298f0u,
    0x529940u,
    0x529950u,
    0x529960u,
    0x529c20u,
    0x529dc0u,
    0x529dd0u,
    0x529de0u,
    0x529df0u,
    0x529e00u,
    0x529e10u,
    0x529e20u,
    0x529e30u,
    0x529e40u,
    0x529e50u,
    0x529e60u,
    0x529e70u };
/* PORT-DEBT(static-teardown, stub, 0x529ed0): the static objects' teardowns these register (.text 0x529ed0 …, run at exit)
 * are not ported — the port's own build registers a no-op */
static void no_teardown(void) {}
void (*gm_atexit_fns[GM_ATEXIT_N])(void) = { no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown, no_teardown };

/* the atexit-only thunks (k: gm_atexit_thunk's index):
 * FUN_00529750 FUN_00529780 FUN_00529790 FUN_005297a0 FUN_005297b0 FUN_005297c0 FUN_005297d0 FUN_005297e0 FUN_005297f0
 * FUN_00529800 FUN_00529810 FUN_00529820 FUN_00529830 FUN_00529840 FUN_00529850 FUN_00529860 FUN_00529870 FUN_00529880
 * FUN_00529890 FUN_005298a0 FUN_005298b0 FUN_005298c0 FUN_005298d0 FUN_005298e0 FUN_005298f0 FUN_00529940 FUN_00529950
 * FUN_00529960 FUN_00529c20 FUN_00529dc0 FUN_00529dd0 FUN_00529de0 FUN_00529df0 FUN_00529e00 FUN_00529e10 FUN_00529e20
 * FUN_00529e30 FUN_00529e40 FUN_00529e50 FUN_00529e60 FUN_00529e70
 * — each `atexit(its callback)`, _atexit's EAX */
int static_atexit_init(uint32_t k) { return g_gminit_calls.atexit_only(gm_atexit_fns[k]); }

/* ================================================================ the ctor-only initializers */
static void *channel_reset(void *p) { return rs_channel_reset((rchannel *)p); }
#define rs_channel_reset channel_reset
const gm_ctor_thunk gm_ctor_thunks[GM_CTOR_N] = {
    { 0x529a60u, 0x5a1db0u, (void *(*)(void *))rm_tabs_ctor },
    { 0x529a70u, 0x5a25d0u, (void *(*)(void *))rm_grid9_ctor },
    { 0x529a80u, 0x5a3960u, (void *(*)(void *))rm_grid8_ctor },
    { 0x529a90u, 0x5a4ae8u, (void *(*)(void *))rm_grid15_ctor },
    { 0x529aa0u, 0x5a6a90u, (void *(*)(void *))rm_grid20_ctor },
    { 0x529ab0u, 0x5a9448u, (void *(*)(void *))rm_cgrid12_ctor },
    { 0x529ac0u, 0x5aa680u, (void *(*)(void *))rm_cgrid32_ctor },
    { 0x529ad0u, 0x5ad658u, (void *(*)(void *))rm_cgrid24_ctor },
    { 0x529ae0u, 0x5afb70u, (void *(*)(void *))rm_flags_ctor },
    { 0x529af0u, 0x5b1bf8u, (void *(*)(void *))rm_saves_ctor },
    { 0x529b00u, 0x5b2820u, (void *(*)(void *))rm_panel3a_ctor },
    { 0x529b10u, 0x5b2b90u, (void *(*)(void *))rm_panel3b_ctor },
    { 0x529b20u, 0x5b2f00u, (void *(*)(void *))rm_panel2_ctor },
    { 0x529b30u, 0x5b31c8u, (void *(*)(void *))rm_status_ctor },
    { 0x529b50u, 0x5b4730u, (void *(*)(void *))rm_infobar_ctor },
    { 0x529b70u, 0x5b5258u, (void *(*)(void *))rs_channel_reset },
    { 0x529b80u, 0x5b5310u, (void *(*)(void *))rs_channel_reset },
    { 0x529b90u, 0x5b53c0u, (void *(*)(void *))sh_upgrade_ctor },
    { 0x529ba0u, 0x5b5c88u, (void *(*)(void *))sh_upanel_ctor },
    { 0x529bb0u, 0x5b5f48u, (void *(*)(void *))sh_uresult_ctor },
    { 0x529bc0u, 0x5b6228u, (void *(*)(void *))sh_panel_ctor },
    { 0x529bd0u, 0x5b66e8u, (void *(*)(void *))sh_cgrid12_ctor },
    { 0x529be0u, 0x5b7058u, (void *(*)(void *))sh_cgrid4_ctor },
    { 0x529bf0u, 0x5b7468u, (void *(*)(void *))sh_panel2_ctor },
    { 0x529c00u, 0x5b7728u, (void *(*)(void *))sh_list_ctor },
    { 0x529c10u, 0x5b8a60u, (void *(*)(void *))sh_qty_ctor } };
#undef rs_channel_reset
void *gm_ctor_obj[GM_CTOR_N];

/* the ctor-only thunks (k: gm_ctor_thunks' index):
 * FUN_00529a60 FUN_00529a70 FUN_00529a80 FUN_00529a90 FUN_00529aa0 FUN_00529ab0 FUN_00529ac0 FUN_00529ad0 FUN_00529ae0
 * FUN_00529af0 FUN_00529b00 FUN_00529b10 FUN_00529b20 FUN_00529b30 FUN_00529b50 FUN_00529b70 FUN_00529b80 FUN_00529b90
 * FUN_00529ba0 FUN_00529bb0 FUN_00529bc0 FUN_00529bd0 FUN_00529be0 FUN_00529bf0 FUN_00529c00 FUN_00529c10
 * — each a tail jump into its object's constructor (EAX the ctor's) */
void *static_ctor_init(uint32_t k) { return gm_ctor_thunks[k].ctor(gm_ctor_obj[k]); }

/* ================================================================ the CRT's other game initializers (0x5296d0 … 0x529eb0) */
#include "crandom.h"
#include "gwnddialognew.h"
#include "rcursor.h"
#include "crt_core.h"

static void __attribute__((thiscall)) member_noop(void *p) { (void)p; }
static void __attribute__((stdcall)) port_vec_ctor(void *p, uint32_t size, int32_t n, gm_member_fn ctor, gm_member_fn dtor)
{
    crt_vec_ctor((uint8_t *)p, size, n, (crt_member_fn)ctor, (crt_member_fn)dtor);
}
static void __attribute__((stdcall)) no_init_cs(void *cs) { (void)cs; }
static void *port_new(uint32_t n) { return crt_new(n); }
static void __attribute__((thiscall)) m_hp(void *p) { hit_pool_ctor(p); }
static void __attribute__((thiscall)) m_ani(void *p) { ani_file_ctor(p); }
static void __attribute__((thiscall)) m_aso(void *p) { aso_ent_ctor(p); }
static void __attribute__((thiscall)) m_it52(void *p) { item52_ctor(p); }
static void __attribute__((thiscall)) m_tl(void *p) { trilist_ctor(p); }
gminit2_refs g_gminit2 = { .hp_ctor = m_hp, .hp_dtor = member_noop, .ani_ctor = m_ani, .ani_dtor = member_noop, .aso_ctor = m_aso,
                           .aso_dtor = member_noop, .it52_ctor = m_it52, .it52_dtor = member_noop, .tl_ctor = m_tl, .tl_dtor = member_noop,
                           .exit_item56 = no_teardown, .exit_chan_text = no_teardown, .exit_hit_pools = no_teardown,
                           .exit_ani = no_teardown, .exit_aso = no_teardown, .exit_items52 = no_teardown,
                           .exit_menu_text = no_teardown, .exit_list_a = no_teardown, .exit_list_b = no_teardown,
                           .exit_lock = no_teardown, .exit_trilists = no_teardown };
gminit2_calls g_gminit2_calls = { atexit, port_new, port_vec_ctor, no_init_cs };
#define K2 (&g_gminit2_calls)
#define R2 (&g_gminit2)

/* ---- the element constructors */

/* FUN_004010a0 (thiscall): ArchiveFile's — +0 = −1, +4..+0x18 = 0, the byte +0x1C = 0 */
void *ani_file_ctor(void *p)
{
    *U32(p, 0x0) = 0xffffffffu;
    for (uint32_t o = 0x4; o <= 0x18; o += 4) *U32(p, o) = 0;
    *((uint8_t *)p + 0x1c) = 0;
    return p;
}

/* FUN_00432cd0 (thiscall): a hit-record pool's — +0..+0x14 = 0, +0x1C = 16, +0x20 = 0 (+0x18 left) */
void *hit_pool_ctor(void *p)
{
    for (uint32_t o = 0x0; o <= 0x14; o += 4) *U32(p, o) = 0;
    *U32(p, 0x1c) = 0x10;
    *U32(p, 0x20) = 0;
    return p;
}

/* FUN_00445610 (thiscall): an .aso table entry's — +0 = −1, +4 / +8 / +0xC = 0 */
void *aso_ent_ctor(void *p)
{
    *U32(p, 0x0) = 0xffffffffu;
    *U32(p, 0x4) = 0;
    *U32(p, 0x8) = 0;
    *U32(p, 0xc) = 0;
    return p;
}

/* FUN_00445650 (thiscall): an effect archive's (0x34 bytes) — memset 0 (_memset 0x4f6a50) */
void *item52_ctor(void *p)
{
    memset(p, 0, 0x34);
    return p;
}

/* FUN_004d8ec0 (thiscall): a triangle list's — +0 / +4 = 0, +8 = 0x24741, +0xC / +0x10 = 0 */
void *trilist_ctor(void *p)
{
    *U32(p, 0x0) = 0;
    *U32(p, 0x4) = 0;
    *U32(p, 0x8) = 0x24741u;
    *U32(p, 0xc) = 0;
    *U32(p, 0x10) = 0;
    return p;
}

/* ---- the Item56 vector (VC9's _HAS_ITERATOR_DEBUGGING container base: an aux object pointing back) */

/* FUN_00409250 (thiscall, retn 4: the allocator, unread; SEH): the aux object — operator new(4); it points at v (when
 * the new returned one), v+0 = it (or 0). EAX v */
void *item56_aux_ctor(void *v, uint32_t al)
{
    (void)al;
    uint32_t *x = K2->op_new(4);                                         /* 0x409278 */
    if (x) *x = (uint32_t)(uintptr_t)v;
    *U32(v, 0) = (uint32_t)(uintptr_t)x;
    return v;
}

/* FUN_004095c0 (thiscall, retn 4; SEH): _Vector_val's — the aux object (0x409250, the allocator passed on). EAX v */
void *item56_vecval_ctor(void *v, uint32_t al) { return item56_aux_ctor(v, al); }

/* FUN_00409f00 (thiscall; SEH): vector<Item56>'s — _Vector_val (0x4095c0: one argument pushed, its value ECX's), first /
 * last / end (+0xC / +0x10 / +0x14) = 0. EAX v */
void *item56_vec_ctor(void *v)
{
    item56_vecval_ctor(v, (uint32_t)(uintptr_t)v);
    *U32(v, 0xc) = 0;
    *U32(v, 0x10) = 0;
    *U32(v, 0x14) = 0;
    return v;
}

/* ---- the panels the initializers tail-jump into */

/* the body at 0x41c0c0 (thiscall): channels +8, +0xB4, +0x160, +0x20C. EAX p */
void *panel_5b4478_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    rs_channel_reset(CH(p, 0xb4));
    rs_channel_reset(CH(p, 0x160));
    rs_channel_reset(CH(p, 0x20c));
    return p;
}

/* the body at 0x40b170 (thiscall): the channel at +8. EAX p */
void *top_chan_ctor(void *p)
{
    rs_channel_reset(CH(p, 0x8));
    return p;
}

/* ---- the initializers */

/* FUN_005296d0 (SEH): the Item56 vector 0x56eeb0 constructed (0x409f00); atexit(0x529ec0) */
int gi_item56(void)
{
    item56_vec_ctor(R2->item56_vec);
    return K2->atexit(R2->exit_item56);                                  /* 0x529707 */
}

/* FUN_00529720: the credits' 94 channels (0x56ef20, stride 0xAC) reset in address order (0x4245d0). EAX the last reset's */
void *gi_credits(void)
{
    void *r = 0;
    for (int32_t i = 0; i < 94; i++) r = rs_channel_reset(CH(R2->credits, 0xacu * (uint32_t)i));
    return r;
}

/* FUN_00529760: the screen channels' text object 0x573468 constructed (0x4df220); atexit(0x529f10) */
int gi_chan_text(void)
{
    rt_init(R2->chan_text);
    return K2->atexit(R2->exit_chan_text);                               /* 0x52976f */
}

/* FUN_00529900: the two hit-record pools 0x573548 (0x24 bytes) through the eh vector constructor iterator (0x432cd0;
 * unwind 0x434550); atexit(0x52a6a0) */
int gi_hit_pools(void)
{
    K2->vec_ctor(R2->hit_pools, 0x24, 2, R2->hp_ctor, R2->hp_dtor);      /* 0x529913 */
    return K2->atexit(R2->exit_hit_pools);                               /* 0x52991d */
}

/* FUN_00529930: `mov ecx, 0x578c18; jmp 0x434f80` — the cursor's static constructor (rcursor.c). EAX the cursor */
struct rcursor *gi_cursor(void) { return cursor_ctor(R2->cursor); }

/* FUN_00529970: the archive table 0x57a1d8 (239 × 0x20) through the iterator (0x4010a0; unwind 0x445630); atexit(0x52a6f0) */
int gi_ani(void)
{
    K2->vec_ctor(R2->ani_tab, 0x20, 0xef, R2->ani_ctor, R2->ani_dtor);   /* 0x529986 */
    return K2->atexit(R2->exit_ani);                                     /* 0x529990 */
}

/* FUN_005299a0: the .aso table 0x57bfb8 (165 × 0x10) through the iterator (0x445610; unwind 0x445d40); atexit(0x52a750) */
int gi_aso(void)
{
    K2->vec_ctor(R2->aso_tab, 0x10, 0xa5, R2->aso_ctor, R2->aso_dtor);   /* 0x5299b6 */
    return K2->atexit(R2->exit_aso);                                     /* 0x5299c0 */
}

/* FUN_005299d0: the effect archives 0x57ca08 (8 × 0x34) through the iterator (0x445650; unwind 0x445670); atexit(0x52a710) */
int gi_items52(void)
{
    K2->vec_ctor(R2->items52, 0x34, 8, R2->it52_ctor, R2->it52_dtor);    /* 0x5299e3 */
    return K2->atexit(R2->exit_items52);                                 /* 0x5299ed */
}

/* FUN_00529a40: the menus' text object 0x57db48 constructed (0x4df220); atexit(0x52a770) */
int gi_menu_text(void)
{
    rt_init(R2->menu_text);
    return K2->atexit(R2->exit_menu_text);                               /* 0x529a4f */
}

/* FUN_00529b40: `mov ecx, 0x5b4478; jmp 0x41c0c0`. EAX the object */
void *gi_panel_5b4478(void) { return panel_5b4478_ctor(R2->panel_5b4478); }

/* FUN_00529b60: `mov ecx, 0x5b51a0; jmp 0x40b170`. EAX the object */
void *gi_top_chan(void) { return top_chan_ctor(R2->top_chan); }

/* FUN_00529c50: six dwords 0 (0x5dae98, stride 0x74). EAX 0 */
int gi_zero6(void)
{
    for (uint32_t k = 0; k < 6; k++) R2->zero6[k * (0x74u / 4)] = 0;
    return 0;
}

/* the two list heads' shared body: operator new(4) → it points at the head (when the new returned one), head+0 = it
 * (or 0), +0xC / +0x10 / +0x14 = 0 */
static void list_head(uint32_t *h)
{
    uint32_t *x = K2->op_new(4);
    if (x) *x = (uint32_t)(uintptr_t)h;
    h[0] = (uint32_t)(uintptr_t)x;
    h[3] = 0;
    h[4] = 0;
    h[5] = 0;
}

/* FUN_00529c80 (SEH): the list head 0x5db0e0 (new 0x529ca2); atexit(0x52a7b0) */
int gi_list_a(void)
{
    list_head(R2->list_a);
    return K2->atexit(R2->exit_list_a);                                  /* 0x529cd6 */
}

/* FUN_00529cf0 (SEH): the list head 0x5db0f8 (new 0x529d12); atexit(0x52a7f0) */
int gi_list_b(void)
{
    list_head(R2->list_b);
    return K2->atexit(R2->exit_list_b);                                  /* 0x529d46 */
}

/* FUN_00529d80: the sound lock 0x5dd6ec initialized (InitializeCriticalSection [0x52b0f4]); atexit(0x52a840) */
int gi_sound_lock(void)
{
    K2->init_cs(R2->sound_lock);                                         /* 0x529d85 */
    return K2->atexit(R2->exit_lock);                                    /* 0x529d90 */
}

/* FUN_00529e80: the ten triangle lists 0x5e6130 (0x14 bytes) through the iterator (0x4d8ec0; unwind 0x4f12b0);
 * atexit(0x52a8a0) */
int gi_trilists(void)
{
    K2->vec_ctor(R2->trilists, 0x14, 10, R2->tl_ctor, R2->tl_dtor);      /* 0x529e93 */
    return K2->atexit(R2->exit_trilists);                                /* 0x529e9d */
}

/* FUN_00529eb0: the generator 0x5e6520 seeded from .data 0x53538c (0x4dedf0) */
void gi_rng(void) { crandom_init(R2->rng, R2->rng_seed); }
#undef K2
#undef R2
