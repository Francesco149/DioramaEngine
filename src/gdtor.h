/* gdtor.h — the GoBase classes' destructors and their scalar deleting destructors (vtable slot 1, `push 1; call [vt+4]`):
 * each destructor sets its class's vtable, releases what the object owns, and leaves GoBase's (.rdata 0x52f810); the
 * deleting destructor (`push esi; mov esi, ecx; call body; test [esp+8], 1; push esi; mov ecx, pool; call free; ret 4`)
 * then frees the slot to the class's pool (gobj.h GP_*; the free = pool_free, one port function for retail's 25 copies).
 * Also the small shared callees: a text object's release (0x4df270) and its vector-destructor thunk (0x424ae0), the
 * screen channels' sprite textures (0x424eb0) and text object (0x4245b0), the item bar's texture (0x416f30), GoBase's
 * slot 0 (0x426bf0), GoEffect's once-only death check (0x426e10).
 *
 * Retail globals: the ported headers' refs (vtables: g_fxnew.vt_base / vt_effect / vt_particle, g_gmotobj.vt_locus,
 * g_gscr_scene.vt_sky / vt_mesh, g_gpopup.vt, g_wg.script_vt / main2_vt, g_dw.vt, g_gwnddialognew.vt, g_sw.vt,
 * g_gscr_wnd.wt_vt; g_gscr_flow.busy / busy_on (0x5a1d38 / 0x579cd4), g_gpools.hits (0x573548), g_rtext_channel
 * (0x573468), g_rs_sprite_tex (0x573388), g_rt_tabs->objects (0x5e6aa0), g_rm_menu + RM_INFOBAR (0x5b4730),
 * g_sw.tex_back / tex_panel (0x5b530c / 0x5b5308), g_gobj.pool (0x559d38)) plus gdtor_refs; the callees that stay
 * retail or live in other modules one pointer per call site (gdtor_calls). Depths: bytes pushed since the function's
 * entry at the call (spdelta.py), the call's own return address not counted. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include "gobj.h"

struct geffect;
struct glocus;
struct gscr;
struct gwnddemo;
struct rdialog;
struct sh_wnd;
struct rwndtext;
struct rtext;
struct ranim_ctl;
struct rcursor;

typedef struct gdtor_refs {               /* retail globals no ported header exposes (addresses in the comments) */
    struct rcursor *cursor;               /* 0x578c18 the mouse cursor (0x434c00's ECX) */
} gdtor_refs;
extern gdtor_refs g_gdtor;

typedef struct gdtor_calls {              /* one per retail call site (rhost: retail call gates, or a ported callee's entry
                                           * context); `0xSITE → 0xCALLEE (depth, args)` */
    /* 0x426e10 (no frame) */
    uint8_t (*blood)(uint32_t n, uint32_t rgb, int32_t step, int32_t life, float lo, float hi, const float *at, float r,
                     int32_t keep, int32_t white);   /* 0x426e5c → 0x4aaa60 (gxxnew.c xx_blood, ported; cdecl, 10: (1,
                                           * 0x60004468, 2, 0x18, 1.3f, 1.8f, the effect's +0x50, 0.65f, 0, 0); depth 0x28) */
    /* 0x48eee0 GoMesh (SEH; ebx ebp esi edi: 0x28) */
    void (*mesh_release)(void *res, int32_t list);   /* 0x48ef28 → 0x4dc450 (gcache.c rc_release, ported; cdecl: (+0x1E0,
                                           * 1); depth 0x30) */
    void (*part_410a)(void *p);           /* 0x48ef42 → 0x4ead20 (thiscall on +0x410: its +4 block delete[]d, its +8 child
                                           * released (0x4e9560) and deleted; depth 0x28) */
    void (*part_424a)(void *p);           /* 0x48ef4f → 0x4ead20 (thiscall on +0x424; depth 0x28) */
    void (*part_438a)(void *p);           /* 0x48ef5c → 0x4ead20 (thiscall on +0x438; depth 0x28) */
    void (*part_438b)(void *p);           /* 0x48ef68 → 0x4ead20 (the member's destructor: +0x438; depth 0x28) */
    void (*part_424b)(void *p);           /* 0x48ef74 → 0x4ead20 (the member's: +0x424; depth 0x28) */
    void (*part_410b)(void *p);           /* 0x48ef80 → 0x4ead20 (the member's: +0x410; depth 0x28) */
    void (*mesh_ctl)(struct ranim_ctl *c);   /* 0x48ef9f → 0x4e85a0 (thiscall on +0x2E0 (the +0x160 member's +0x180): the
                                           * controller's destructor; depth 0x28) */
    /* 0x491570 GoScript (SEH; esi edi: 0x20) */
    void (*script_file_delete)(void *p);  /* 0x491607 → 0x4f5f4d (cdecl operator delete: the +0x160 file handle; depth 0x20) */
    /* 0x4986b0 GoWndDemo (SEH; esi edi: 0x1c) */
    void (*movie_free)(void *movie);      /* 0x498703 → 0x425d70 (thiscall on +0x2C4, a movie: a jmp to its release 0x425980;
                                           * depth 0x1c) */
    void (*movie_delete)(void *p);        /* 0x498709 → 0x4f5f4d (cdecl operator delete: the movie object; depth 0x20) */
    void (*demo_release)(void *res, int32_t list);   /* 0x498726 → 0x4dc450 (rc_release, ported: the title's picture +0x2C4,
                                           * 0; depth 0x24) */
    /* 0x49baa0 GoWndMain2 (SEH; esi: 0x18) */
    int32_t (*main2_warp)(void *cursor, int32_t x, int32_t y, int32_t a, int32_t b);   /* 0x49baed → 0x434c00 (thiscall, ECX
                                           * 0x578c18, retn 10h: (+0x168, +0x16C, 2, 0) — the cursor back where the open
                                           * found it; depth 0x28) */
    void (*main2_stat)(void);             /* 0x49bb06 → 0x4c03c0 (no arguments: Steam / Galaxy — the items-held stat; depth
                                           * 0x18) */
    /* 0x49c990 GoWndShop2 (SEH; esi: 0x18) */
    void (*shop2_bgm)(int32_t id, int32_t a);   /* 0x49c9ca → 0x43df10 (gload.c bgm_play, ported; cdecl: (−1, 1) the map's
                                           * music; depth 0x20) */
    int32_t (*shop2_warp)(void *cursor, int32_t x, int32_t y, int32_t a, int32_t b);   /* 0x49c9e9 → 0x434c00 (as main2_warp;
                                           * depth 0x28) */
    void (*shop2_release_back)(void *res, int32_t list);    /* 0x49ca01 → 0x4dc450 (rc_release: (*0x5b530c, 0); depth 0x20) */
    void (*shop2_release_panel)(void *res, int32_t list);   /* 0x49ca18 → 0x4dc450 (rc_release: (*0x5b5308, 0); depth 0x28:
                                           * the first call's arguments still pushed) */
    void (*shop2_stat)(void);             /* 0x49ca34 → 0x4c03c0 (depth 0x18) */
    /* the shared callees */
    void (*bar_release)(void *res, int32_t list);   /* 0x416f3c → 0x4dc450 (rc_release: (the item bar's +0xA64, 0); depth 0xc) */
    void (*sprite_release)(void *res, int32_t list);   /* 0x424ebb → 0x4dc450 (rc_release: (0x573388 [i], 0); depth 0xc) */
    BOOL (WINAPI *DeleteDC)(HDC dc);      /* 0x4df291 → import [0x52b04c] (stdcall: the text object's +0x24; depth 0xc) */
} gdtor_calls;
extern gdtor_calls g_gdtor_calls;
#ifdef DE_GAME_YSF
extern BOOL (WINAPI *g_rt_delete_dc)(HDC dc);          /* 0x40c001 → import DeleteDC */
#endif

/* ---------------------------------------------------------------- the shared callees */
uint8_t gobj_get10(const gobj *o);        /* FUN_00426bf0 (thiscall: every class's vtable slot 0; AL +0x10) */
void rt_release(struct rtext *t);         /* FUN_004df270 (thiscall: a text object's texture and DC released) */
void rt_release_thunk(struct rtext *t);   /* FUN_00424ae0 (thiscall: a jmp to 0x4df270 — the vector destructors' callback) */
void chan_text_free(void);                /* FUN_004245b0 (cdecl: the screen channels' text object 0x573468 released, zeroed) */
void sprite_tex_free(void);               /* FUN_00424eb0 (cdecl: the 55 sprite textures 0x573388 released, zeroed) */
void infobar_tex_free(uint8_t *bar);      /* FUN_00416f30 (thiscall on 0x5b4730: its texture +0xA64 released, zeroed) */
uint8_t effect_check(struct geffect *e);  /* FUN_00426e10 (thiscall: once (+0x19B): id 0x9B's death blood; AL junk / 0x4aaa60's) */

/* ---------------------------------------------------------------- the destructors */
void effect_dtor(struct geffect *e);      /* FUN_00428110 (thiscall: GoEffect's; AL 0x426e10's, unread) */
gobj *effect_delete(gobj *o, int32_t flags);   /* FUN_00429030 (thiscall, retn 4; pool 0x559e7c GP_EFFECT) */
void locus_dtor(struct glocus *l);        /* FUN_0048dc40 (thiscall: GoLocusSword's; EAX the owner) */
gobj *locus_delete(gobj *o, int32_t flags);    /* FUN_0048df00 (pool 0x559ec4 GP_LOCUS) */
void mesh_dtor(gobj *m);                  /* FUN_0048eee0 (thiscall: GoMesh's; EAX 0x4e85a0's) */
gobj *mesh_delete(gobj *o, int32_t flags);     /* FUN_0048f1a0 (pool 0x559ee8 GP_MESH) */
void particle_dtor(gobj *p);              /* FUN_0048fc50 (thiscall: GoParticle's) */
gobj *particle_delete(gobj *o, int32_t flags); /* FUN_0048fd90 (pool 0x559f0c GP_PARTICLE) */
void popup_dtor(gobj *p);                 /* FUN_00490120 (thiscall: GoPopup's) */
gobj *popup_delete(gobj *o, int32_t flags);    /* FUN_004901c0 (pool 0x559f30 GP_POPUP) */
void script_dtor(struct gscr *s);         /* FUN_00491570 (thiscall: GoScript's) */
gobj *script_delete(gobj *o, int32_t flags);   /* FUN_00491640 (pool 0x559f54 GP_SCRIPT) */
gobj *sky_delete(gobj *o, int32_t flags); /* FUN_00497b50 (thiscall, retn 4: GoSkyBox's, the destructor inlined; pool
                                           * 0x559d5c GP_SKYBOX) */
void demo_dtor(struct gwnddemo *w);       /* FUN_004986b0 (thiscall: GoWndDemo's) */
gobj *demo_delete(gobj *o, int32_t flags);     /* FUN_00498920 (pool 0x559f9c GP_WNDDEMO) */
void dialog_dtor(struct rdialog *w);      /* FUN_0049a8c0 (thiscall: GoWndDialog's) */
gobj *dialog_delete(gobj *o, int32_t flags);   /* FUN_0049a9d0 (pool 0x559fc0 GP_WNDDIALOG) */
void main2_dtor(gobj *w);                 /* FUN_0049baa0 (thiscall: GoWndMain2's; EAX 0x4c03c0's) */
gobj *main2_delete(gobj *o, int32_t flags);    /* FUN_0049bb40 (pool 0x559fe4 GP_WNDMAIN2) */
void shop2_dtor(struct sh_wnd *w);        /* FUN_0049c990 (thiscall: GoWndShop2's; EAX 0x4df270's) */
gobj *shop2_delete(gobj *o, int32_t flags);    /* FUN_0049d600 (pool 0x55a008 GP_WNDSHOP2) */
void wndtext_dtor(struct rwndtext *w);    /* FUN_0049d8c0 (thiscall: GoWndText's; EAX 0x4df270's) */
gobj *wndtext_delete(gobj *o, int32_t flags);  /* FUN_0049ddc0 (pool 0x55a02c GP_WNDTEXT) */
gobj *xx_delete(gobj *o, int32_t flags);  /* FUN_004a47a0 (thiscall, retn 4: gmisc.c xx_dtor (0x4a2a00), pool 0x559f78 GP_XX) */
