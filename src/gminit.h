/* gminit.h — the static objects' constructors that the CRT's dynamic initializers run before WinMain (_initterm over
 * the thunks .text 0x529a00..0x529db5): the pause menu's panels (g_rm_menu + RM_*, rmenu.h), the shop's panels (g_sh +
 * SH_*, gshopu.h / gshopp.h), the two bitmap fonts (rfont.h rbmfont 0x57cba8 / 0x57d378), the archive VFS (nnk.h
 * 0x5dac28), the sound thread object (0x5dd6d8) and the EAX listener (0x5dd718). Most thunks are `mov ecx, obj; jmp
 * ctor` (only the ctor is ported); the five that also register an atexit callback are ported as *_static_init.
 * Every ctor takes retail's ECX and returns it (EAX). Objects are addressed by byte offset (the port's convention for
 * the panel objects). */
#pragma once
#include <stdint.h>
#include "nnk.h"
#include "rfont.h"
#include "rsprite.h"

/* the sound thread object (retail 0x5dd6d8, ThreadObj4ED; its lock at +0x14 = 0x5dd6ec is gsound.h's) */
typedef struct gm_thread {
    void *thread;                         /* +0x00 the HANDLE (0x4edd70: closed, then 0) */
    uint32_t unk_04;
    uint32_t flags;                       /* +0x08 bit 0 quit, bit 1 suspended (0x4edd70) */
    uint32_t unk_0c;
    uint32_t unk_10;
} gm_thread;

/* the EAX listener (retail 0x5dd718; RTTI EAXListener : EAXInterface, vtable .rdata 0x538c78 [0x4d64f0, 0x4eefe0]) */
typedef struct gm_eaxl {
    const void *vt;                       /* +0x00 */
    void *iface;                          /* +0x04 a COM interface (0x4d6480 releases it: vtable +8) */
    uint32_t unk_08;
    uint8_t unk_0c[0x38];                 /* +0x0C cleared by memset */
    uint32_t unk_44, unk_48, unk_4c, unk_50;
} gm_eaxl;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gm_thread) == 0x14 && sizeof(gm_eaxl) == 0x54, "gminit");
#endif

typedef struct gminit_refs {              /* retail globals / .rdata / .text addresses (in the comments) */
    rbmfont *timer_font;                  /* 0x57cba8 */
    rbmfont *menu_font;                   /* 0x57d378 */
    nnk_vfs *vfs;                         /* 0x5dac28 (retail's object is 0x1B0 bytes: 0x4d33a0 stores +0x1A8 / +0x1AC) */
    gm_thread *thread;                    /* 0x5dd6d8 */
    gm_eaxl *eaxl;                        /* 0x5dd718 */
    const void *vt_eaxl;                  /* .rdata 0x538c78 EAXListener's vtable */
    /* the atexit callbacks the thunks register (retail .text; port defaults: gminit.c's ports of them) */
    void (*exit_timer_font)(void);        /* .text 0x52a730 (mov ecx, 0x57cba8; jmp 0x42d000: `ret`) */
    void (*exit_menu_font)(void);         /* .text 0x52a740 (mov ecx, 0x57d378; jmp 0x42d000) */
    void (*exit_vfs)(void);               /* .text 0x52a7a0 (mov ecx, 0x5dac28; jmp 0x4d3440 → nnk_release 0x4d30f0) */
    void (*exit_thread)(void);            /* .text 0x52a830 (mov ecx, 0x5dd6d8; jmp 0x4eddd0) */
    void (*exit_eaxl)(void);              /* .text 0x52a870 (mov ecx, 0x5dd718; jmp 0x4d6480) */
} gminit_refs;
extern gminit_refs g_gminit;

typedef struct gminit_calls {             /* the unported / CRT callees, one per retail call site (rhost: retail call gates) */
    int (*atexit_timer_font)(void (*fn)(void));   /* 0x529a0f → 0x4fa514 _atexit (cdecl; depth 0x4) */
    int (*atexit_menu_font)(void (*fn)(void));    /* 0x529a2f → 0x4fa514 (depth 0x4) */
    int (*atexit_vfs)(void (*fn)(void));          /* 0x529c3f → 0x4fa514 (depth 0x4) */
    int (*atexit_thread)(void (*fn)(void));       /* 0x529d6f → 0x4fa514 (depth 0x4) */
    int (*atexit_eaxl)(void (*fn)(void));         /* 0x529daf → 0x4fa514 (depth 0x4) */
    uint32_t (*thread_stop)(gm_thread *t);        /* 0x52a835 → 0x4eddd0 (jmp; thiscall, ECX 0x5dd6d8: 0x4edd70(−1); depth 0x0) */
    void (*eaxl_dtor)(gm_eaxl *l);                /* 0x52a875 → 0x4d6480 (jmp; thiscall, ECX 0x5dd718; depth 0x0) */
    int (*atexit_only)(void (*fn)(void));         /* the 41 atexit-only thunks' call → 0x4fa514 _atexit (depth 0x4) */
} gminit_calls;
extern gminit_calls g_gminit_calls;

/* the pause menu's panels (g_rm_menu + RM_*) */
void *rm_tabs_ctor(void *p);              /* FUN_0041e5e0 (thiscall; RM_TABS 0x5a1db0, thunk 0x529a60) */
void *rm_grid9_ctor(void *p);             /* FUN_004145f0 (thiscall; RM_GRID9 0x5a25d0, thunk 0x529a70) */
void *rm_grid8_ctor(void *p);             /* FUN_00415260 (thiscall; RM_GRID8 0x5a3960, thunk 0x529a80) */
void *rm_grid15_ctor(void *p);            /* FUN_004160b0 (thiscall; RM_GRID15 0x5a4ae8, thunk 0x529a90) */
void *rm_grid20_ctor(void *p);            /* FUN_00412d00 (thiscall; RM_GRID20 0x5a6a90, thunk 0x529aa0) */
void *rm_cgrid12_ctor(void *p);           /* FUN_004138c0 (thiscall; RM_CGRID12 0x5a9448, thunk 0x529ab0) */
void *rm_cgrid32_ctor(void *p);           /* FUN_00417a90 (thiscall; RM_CGRID32 0x5aa680, thunk 0x529ac0) */
void *rm_cgrid24_ctor(void *p);           /* FUN_00419280 (thiscall; RM_CGRID24 0x5ad658, thunk 0x529ad0) */
void *rm_flags_ctor(void *p);             /* FUN_00410be0 (thiscall; RM_FLAGS 0x5afb70, thunk 0x529ae0) */
void *rm_saves_ctor(void *p);             /* FUN_0041d2a0 (thiscall; RM_SAVES 0x5b1bf8, thunk 0x529af0) */
void *rm_panel3a_ctor(void *p);           /* FUN_0040f6d0 (thiscall; RM_PANEL3A 0x5b2820, thunk 0x529b00) */
void *rm_panel3b_ctor(void *p);           /* FUN_0040ffb0 (thiscall; RM_PANEL3B 0x5b2b90, thunk 0x529b10) */
void *rm_panel2_ctor(void *p);            /* FUN_0040eec0 (thiscall; RM_PANEL2 0x5b2f00, thunk 0x529b20) */
void *rm_status_ctor(void *p);            /* FUN_0041b430 (thiscall; RM_STATUS 0x5b31c8, thunk 0x529b30) */
void *rm_gauge_ctor(void *p);             /* FUN_0041ab80 (thiscall; RM_STATUS +0xD24 / +0xFE8) */
void *rm_pair_ctor(void *p);              /* FUN_0041f200 (thiscall; RM_STATUS +0x8C8 / +0xA3C / +0xBB0) */
void *rm_infobar_ctor(void *p);           /* FUN_00416a50 (thiscall; RM_INFOBAR 0x5b4730, thunk 0x529b50) */
/* the shop's panels (g_sh + SH_*) */
void *sh_upgrade_ctor(void *p);           /* FUN_0040e1b0 (thiscall; SH_UPGRADE 0x5b53c0, thunk 0x529b90) */
void *sh_upanel_ctor(void *p);            /* FUN_0040d5c0 (thiscall; SH_UPANEL 0x5b5c88, thunk 0x529ba0) */
void *sh_uresult_ctor(void *p);           /* FUN_0040c3d0 (thiscall; SH_URESULT 0x5b5f48, thunk 0x529bb0: CEmprAnimeCtrl) */
void *sh_panel_ctor(void *p);             /* FUN_00424490 (thiscall; SH_PANEL 0x5b6228, thunk 0x529bc0) */
void *sh_cgrid12_ctor(void *p);           /* FUN_00422880 (thiscall; SH_CGRID12 0x5b66e8, thunk 0x529bd0) */
void *sh_cgrid4_ctor(void *p);            /* FUN_00423310 (thiscall; SH_CGRID4 0x5b7058, thunk 0x529be0) */
void *sh_panel2_ctor(void *p);            /* FUN_00421130 (thiscall; SH_PANEL2 0x5b7468, thunk 0x529bf0) */
void *sh_list_ctor(void *p);              /* FUN_00421aa0 (thiscall; SH_LIST 0x5b7728, thunk 0x529c00) */
void *sh_qty_ctor(void *p);               /* FUN_004202d0 (thiscall; SH_QTY 0x5b8a60, thunk 0x529c10) */
/* the others */
rbmfont *rbmfont_ctor(rbmfont *f);        /* FUN_0042cfc0 (thiscall; 0x57cba8 thunk 0x529a00, 0x57d378 thunk 0x529a20) */
nnk_vfs *nnk_vfs_ctor(nnk_vfs *v);        /* FUN_004d33a0 (thiscall; 0x5dac28, thunk 0x529c30) */
gm_thread *gm_thread_ctor(gm_thread *t);  /* FUN_004edc50 (thiscall; 0x5dd6d8, thunk 0x529d60) */
gm_eaxl *gm_eaxl_ctor(gm_eaxl *l);        /* FUN_004eefa0 (thiscall; 0x5dd718, thunk 0x529da0) */

/* the thunks that do more than `mov ecx, obj; jmp ctor` (return: _atexit's EAX) */
int timer_font_static_init(void);         /* FUN_00529a00 */
int menu_font_static_init(void);          /* FUN_00529a20 */
int vfs_static_init(void);                /* FUN_00529c30 */
int thread_static_init(void);             /* FUN_00529d60 */
int eaxl_static_init(void);               /* FUN_00529da0 */
/* their atexit callbacks (the port defaults of g_gminit.exit_*) */
void timer_font_static_exit(void);        /* FUN_0052a730 */
void menu_font_static_exit(void);         /* FUN_0052a740 */
void vfs_static_exit(void);               /* FUN_0052a7a0 */
void thread_static_exit(void);            /* FUN_0052a830 */
void eaxl_static_exit(void);              /* FUN_0052a870 */

/* the CRT initializers that only register an atexit callback (`push fn; call _atexit 0x4fa514; pop ecx; retn`: 12 bytes,
 * .text 0x529750 … 0x529e70): GM_ATEXIT_N of them, by index; the callbacks (retail .text 0x529ed0 … : the static objects'
 * teardowns) in gm_atexit_fns (tools/rhost: retail's addresses — the CRT keeps them) */
#define GM_ATEXIT_N 41
extern const uint16_t gm_atexit_off[GM_ATEXIT_N];        /* the thunks' VAs − 0x529750 */
#define gm_atexit_thunk_va(k) (0x529750u + gm_atexit_off[k])  /* the thunk's VA */
extern void (*gm_atexit_fns[GM_ATEXIT_N])(void);         /* their callbacks */
int static_atexit_init(uint32_t k);       /* FUN_00529750 … (the 41: gminit.c) */

/* the CRT initializers that are `mov ecx, obj; jmp ctor` with a ported ctor: GM_CTOR_N of them (.text 0x529a60 … 0x529c10);
 * their objects in gm_ctor_obj (tools/rhost: retail's; the port's own build runs no CRT initializer table: NULL) */
#define GM_CTOR_N 26
typedef struct gm_ctor_thunk { uint32_t va; uint32_t obj; void *(*ctor)(void *p); } gm_ctor_thunk;   /* va / obj: retail's */
extern const gm_ctor_thunk gm_ctor_thunks[GM_CTOR_N];
extern void *gm_ctor_obj[GM_CTOR_N];
void *static_ctor_init(uint32_t k);       /* FUN_00529a60 … (the 26: gminit.c) */

/* ================================================================ the CRT's other game initializers (.text 0x5296d0 …
 * 0x529eb0: SEH-framed or more than one call; standalone step 4). Their objects and callbacks: g_gminit2 (tools/rhost:
 * retail's addresses; the port's own build runs no CRT initializer table: NULL / no-ops) */
struct rcursor;
struct rtext;
struct crandom;
typedef void (__attribute__((thiscall)) *gm_member_fn)(void *self);
typedef struct gminit2_refs {
    uint8_t *item56_vec;                  /* 0x56eeb0 std::vector<Item56> (+0 its aux object, +0xC..+0x14 first / last / end) */
    uint8_t *credits;                     /* 0x56ef20 the credits' 94 channels (rcredits.h g_credits) */
    struct rtext *chan_text;              /* 0x573468 the screen channels' text object */
    uint8_t *hit_pools;                   /* 0x573548 [2] 0x24 bytes (gpools.h g_gpools.sides) */
    struct rcursor *cursor;               /* 0x578c18 */
    uint8_t *ani_tab;                     /* 0x57a1d8 [239] 0x20 bytes (ani.h ani_file) */
    uint8_t *aso_tab;                     /* 0x57bfb8 [165] 0x10 bytes (gload.h ASO_N) */
    uint8_t *items52;                     /* 0x57ca08 [8] 0x34 bytes */
    struct rtext *menu_text;              /* 0x57db48 (rmenu.h g_rm_text) */
    uint8_t *panel_5b4478;                /* 0x5b4478 four channels at +8 / +0xB4 / +0x160 / +0x20C */
    uint8_t *top_chan;                    /* 0x5b51a0 (rmenu.h RM_TOP) one channel at +8 */
    uint32_t *zero6;                      /* 0x5dae98 six dwords at stride 0x74 */
    uint32_t *list_a;                     /* 0x5db0e0 [4]: +0 an aux block (new 4: → list_a), +0xC..+0x14 = 0 */
    uint32_t *list_b;                     /* 0x5db0f8 [4]: the same layout */
    void *sound_lock;                     /* 0x5dd6ec a CRITICAL_SECTION (gsound.h's lock) */
    uint8_t *trilists;                    /* 0x5e6130 [10] 0x14 bytes (rquads.h lists) */
    struct crandom *rng;                  /* 0x5e6520 */
    const uint32_t *rng_seed;             /* .data 0x53538c */
    /* the element constructors / destructors handed to the eh vector constructor iterator (retail .text; port defaults:
     * the ports) — the destructors only for its unwind */
    gm_member_fn hp_ctor, hp_dtor;        /* 0x432cd0 / 0x434550 */
    gm_member_fn ani_ctor, ani_dtor;      /* 0x4010a0 / 0x445630 */
    gm_member_fn aso_ctor, aso_dtor;      /* 0x445610 / 0x445d40 */
    gm_member_fn it52_ctor, it52_dtor;    /* 0x445650 / 0x445670 */
    gm_member_fn tl_ctor, tl_dtor;        /* 0x4d8ec0 / 0x4f12b0 (a jmp) */
    /* the atexit callbacks (retail .text: the teardowns, unported — PORT-DEBT static-teardown) */
    void (*exit_item56)(void);            /* 0x529ec0 */
    void (*exit_chan_text)(void);         /* 0x529f10 */
    void (*exit_hit_pools)(void);         /* 0x52a6a0 */
    void (*exit_ani)(void);               /* 0x52a6f0 */
    void (*exit_aso)(void);               /* 0x52a750 */
    void (*exit_items52)(void);           /* 0x52a710 */
    void (*exit_menu_text)(void);         /* 0x52a770 */
    void (*exit_list_a)(void);            /* 0x52a7b0 */
    void (*exit_list_b)(void);            /* 0x52a7f0 */
    void (*exit_lock)(void);              /* 0x52a840 */
    void (*exit_trilists)(void);          /* 0x52a8a0 */
} gminit2_refs;
extern gminit2_refs g_gminit2;

typedef struct gminit2_calls {            /* the CRT / OS callees (rhost: the CRT's ports, retail's IAT) */
    int (*atexit)(void (*fn)(void));      /* → 0x4fa514 _atexit (every initializer's) */
    void *(*op_new)(uint32_t n);          /* 0x409278 / 0x529ca2 / 0x529d12 → 0x4f87fa operator new */
    void (__attribute__((stdcall)) *vec_ctor)(void *p, uint32_t size, int32_t n, gm_member_fn ctor, gm_member_fn dtor);
                                          /* 0x529913 / 0x529986 / 0x5299b6 / 0x5299e3 / 0x529e93 → 0x4fb1ed (stdcall) */
    void (__attribute__((stdcall)) *init_cs)(void *cs);   /* 0x529d85 → InitializeCriticalSection [0x52b0f4] */
} gminit2_calls;
extern gminit2_calls g_gminit2_calls;

/* the element constructors (thiscall; EAX the element) */
void *ani_file_ctor(void *p);             /* FUN_004010a0 ArchiveFile: +0 −1, +4..+0x18 0, byte +0x1C 0 */
void *hit_pool_ctor(void *p);             /* FUN_00432cd0: +0..+0x14 0, +0x1C 0x10, +0x20 0 (+0x18 kept) */
void *aso_ent_ctor(void *p);              /* FUN_00445610: +0 −1, +4..+0xC 0 */
void *item52_ctor(void *p);               /* FUN_00445650: memset 0x34 */
void *trilist_ctor(void *p);              /* FUN_004d8ec0: +0 / +4 0, +8 0x24741, +0xC / +0x10 0 */
/* the Item56 vector's constructor chain (thiscall; the two inner ones pop the allocator argument) */
void *item56_aux_ctor(void *v, uint32_t al);      /* FUN_00409250 */
void *item56_vecval_ctor(void *v, uint32_t al);   /* FUN_004095c0 */
void *item56_vec_ctor(void *v);                   /* FUN_00409f00 */
/* the two panels' constructors reached only by the initializers' tail jumps (no IDA function) */
void *panel_5b4478_ctor(void *p);         /* the body at 0x41c0c0 (thiscall) */
void *top_chan_ctor(void *p);             /* the body at 0x40b170 (thiscall) */
/* the initializers (cdecl; EAX: the last call's, _initterm ignores it) */
int gi_item56(void);                      /* FUN_005296d0 */
void *gi_credits(void);                   /* FUN_00529720 */
int gi_chan_text(void);                   /* FUN_00529760 */
int gi_hit_pools(void);                   /* FUN_00529900 */
struct rcursor *gi_cursor(void);          /* FUN_00529930 (→ cursor_ctor, rcursor.c) */
int gi_ani(void);                         /* FUN_00529970 */
int gi_aso(void);                         /* FUN_005299a0 */
int gi_items52(void);                     /* FUN_005299d0 */
int gi_menu_text(void);                   /* FUN_00529a40 */
void *gi_panel_5b4478(void);              /* FUN_00529b40 */
void *gi_top_chan(void);                  /* FUN_00529b60 */
int gi_zero6(void);                       /* FUN_00529c50 */
int gi_list_a(void);                      /* FUN_00529c80 */
int gi_list_b(void);                      /* FUN_00529cf0 */
int gi_sound_lock(void);                  /* FUN_00529d80 */
int gi_trilists(void);                    /* FUN_00529e80 */
void gi_rng(void);                        /* FUN_00529eb0 */
