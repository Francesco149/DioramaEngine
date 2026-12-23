/* gdtor.c — the GoBase classes' destructors and scalar deleting destructors (gdtor.h). Retail is MSVC 2008: each
 * destructor body sits in an SEH frame (push −1 / handler / fs:0, the cookie) whose state only covers the member
 * destructors; nothing here throws, so the port keeps the calls and their order, not the frame. */
#include "gdtor.h"
#include <stdlib.h>
#include <string.h>
#include <d3d9.h>
#include "gcache.h"
#include "geffect.h"
#include "gload.h"
#include "gmisc.h"
#include "gmotobj.h"
#include "gpopup.h"
#include "gscr_flow.h"
#include "gscr_scene.h"
#include "gscr_wnd.h"
#include "gshop.h"
#include "gwnddemo.h"
#include "gwnddialognew.h"
#include "gxxnew.h"
#include "rcursor.h"
#include "rdialog.h"
#include "rfx.h"
#include "rmenu.h"
#include "rsprite.h"
#include "rtext.h"
#include "rwndtext.h"
#include "sysapi.h"
#include "gmovie.h"

static void *ptr_at(const void *o, uint32_t off)
{
    void *p;
    memcpy(&p, (const uint8_t *)o + off, sizeof p);
    return p;
}
static void ptr_clear(void *o, uint32_t off)
{
    void *z = 0;
    memcpy((uint8_t *)o + off, &z, sizeof z);
}

#ifdef DE_GAME_YSF   /* Felghana: rt_release so far (the rest with its own areas) */
BOOL (WINAPI *g_rt_delete_dc)(HDC dc);
#else
gdtor_refs g_gdtor = { &rcursor_obj };

/* the unported callees' port defaults: nothing (the port's own build never made what they free) */
static void no_part(void *p) { (void)p; }                                       /* 0x4ead20 unported */
static void no_ctl(struct ranim_ctl *c) { (void)c; }                            /* 0x4e85a0 unported (gboss1.c: the same) */
static void movie_free(void *m) { mv_free(m); }                                 /* 0x425d70 (gmovie.c) */
static int32_t warp(void *c, int32_t x, int32_t y, int32_t a, int32_t b) { return cursor_warp(c, x, y, a, b); }   /* 0x434c00 */
static void no_stat(void) {}                                                    /* 0x4c03c0 unported: the port has no Steam */
static void op_free(void *p) { free(p); }                                       /* 0x4f5f4d: the port's blocks are malloc's
                                                                                 * (gmisc.c file_alloc) */

gdtor_calls g_gdtor_calls = {
    xx_blood,
    rc_release, no_part, no_part, no_part, no_part, no_part, no_part, no_ctl,
    op_free,
    movie_free, op_free, rc_release,
    warp, no_stat,
    bgm_play, warp, rc_release, rc_release, no_stat,
    rc_release, rc_release, DeleteDC,
};

/* ================================================================ the shared callees */

/* FUN_00426bf0 (thiscall): GoBase's vtable slot 0 (every class's) — the class byte +0x10 */
uint8_t gobj_get10(const gobj *o)
{
    return ((const uint8_t *)o)[0x10];
}

#endif
/* FUN_004df270 / YSF_0040bfe0 (thiscall): a text object's release — a texture: Release ([vt+8]), zeroed, the live count (0x5e6aa0) down,
 * its memory DC deleted (DeleteDC), zeroed. No texture: nothing (the DC is left) */
void rt_release(rtext *t)
{
    if (!t->tex) return;
    IDirect3DTexture9_Release(t->tex);                                  /* 0x4df27f (depth 0x8) */
    t->tex = 0;
#ifdef DE_GAME_YSF
    --*g_rt_objects;
    g_rt_delete_dc(t->dc);
#else
    g_rt_tabs->objects--;
    g_gdtor_calls.DeleteDC(t->dc);                                      /* 0x4df291 */
#endif
    t->dc = 0;
}

#ifndef DE_GAME_YSF
/* FUN_00424ae0 (thiscall): a jmp to 0x4df270 (the `eh vector destructor iterator`'s callback for the text arrays) */
void rt_release_thunk(rtext *t)
{
    rt_release(t);
}

/* FUN_004245b0 (cdecl): the screen channels' text object (0x573468) released (0x4df270, depth 0) and its 0xBC bytes zeroed */
void chan_text_free(void)
{
    rt_release(g_rtext_channel);                                        /* 0x4245b5 */
    memset(g_rtext_channel, 0, 0xbc);                                   /* 0x4245c6 → 0x4f6a50 */
}

/* FUN_00424eb0 (cdecl): the sprite textures 0x573388..0x573463 (55) each released (0x4dc450, list 0; null included) and
 * zeroed, in order */
void sprite_tex_free(void)
{
    for (uint32_t i = 0; i < (0x573464u - 0x573388u) / 4; i++) {
        g_gdtor_calls.sprite_release(g_rs_sprite_tex[i], 0);            /* 0x424ebb */
        g_rs_sprite_tex[i] = 0;
    }
}

/* FUN_00416f30 (thiscall on the item bar 0x5b4730 = g_rm_menu + RM_INFOBAR): its texture +0xA64 released (0x4dc450, list 0;
 * no null test) and zeroed */
void infobar_tex_free(uint8_t *bar)
{
    g_gdtor_calls.bar_release(ptr_at(bar, 0xa64), 0);                   /* 0x416f3c */
    ptr_clear(bar, 0xa64);
}

/* FUN_00426e10 (thiscall): once (+0x19B set, whatever the id): an effect of id 0x9B (+0x198) bleeds — 0x4aaa60(1,
 * 0x60004468, 2, 24, 1.3f, 1.8f, its position +0x50, 0.65f, 0, 0) (.rdata 0x52f81c / 0x52f820 / 0x52f824). AL: the
 * blood's, else junk (unread) */
uint8_t effect_check(geffect *e)
{
    if (e->checked) return 0;
    const int hit = e->id == 0x9b;
    e->checked = 1;
    if (!hit) return 0;
    return g_gdtor_calls.blood(1, 0x60004468u, 2, 0x18, 1.3f, 1.8f, &e->xform._41, 0.65f, 0, 0);   /* 0x426e5c */
}

/* ================================================================ the destructors */

/* FUN_00428110 (thiscall): GoEffect's destructor — its vtable (.rdata 0x52f8b0), the death check (0x426e10), GoBase's */
void effect_dtor(geffect *e)
{
    ((gobj *)(void *)e)->vt = g_fxnew.vt_effect;
    effect_check(e);                                                    /* 0x428146 (depth 0x18) */
    ((gobj *)(void *)e)->vt = g_fxnew.vt_base;
}

/* FUN_00429030 (thiscall, retn 4): 0x428110; flags bit 0: freed to its pool (0x559e7c, the free 0x427070) */
gobj *effect_delete(gobj *o, int32_t flags)
{
    effect_dtor((geffect *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_EFFECT], o);
    return o;
}

#endif
/* FUN_0048dc40 / YSF_004b2c20 (thiscall): GoLocusSword's destructor — its vtable (.rdata 0x53348c); the owner's (+0x160, no null test) +0x18
 * hold down; GoBase's */
void locus_dtor(glocus *l)
{
    ((gobj *)(void *)l)->vt = g_gmotobj.vt_locus;
    ((gobj *)(void *)l->owner)->hold--;
    ((gobj *)(void *)l)->vt = g_fxnew.vt_base;
}
#ifndef DE_GAME_YSF

#endif
/* FUN_0048df00 / YSF_004b2c00 (thiscall, retn 4): 0x48dc40; flags bit 0: its pool (0x559ec4, the free 0x44eed0) */
gobj *locus_delete(gobj *o, int32_t flags)
{
    locus_dtor((glocus *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_LOCUS], o);
    return o;
}
#ifndef DE_GAME_YSF

/* FUN_0048eee0 (thiscall): GoMesh's destructor — its vtable (.rdata 0x5334c8); the model +0x1E0 released (0x4dc450, list 1)
 * and zeroed; the three parts +0x410 / +0x424 / +0x438 cleaned (0x4ead20), then again as their member destructors in
 * reverse (+0x438, +0x424, +0x410); the +0x160 member's destructor inlined: its controller +0x2E0 (0x4e85a0); GoBase's */
void mesh_dtor(gobj *m)
{
    const gdtor_calls *c = &g_gdtor_calls;
    uint8_t *b = (uint8_t *)m;
    m->vt = g_gscr_scene.vt_mesh;
    void *model = ptr_at(m, 0x1e0);
    if (model) {
        c->mesh_release(model, 1);                                      /* 0x48ef28 */
        ptr_clear(m, 0x1e0);
    }
    c->part_410a(b + 0x410);                                            /* 0x48ef42 */
    c->part_424a(b + 0x424);                                            /* 0x48ef4f */
    c->part_438a(b + 0x438);                                            /* 0x48ef5c */
    c->part_438b(b + 0x438);                                            /* 0x48ef68 */
    c->part_424b(b + 0x424);                                            /* 0x48ef74 */
    c->part_410b(b + 0x410);                                            /* 0x48ef80 */
    c->mesh_ctl((struct ranim_ctl *)(void *)(b + 0x2e0));               /* 0x48ef9f */
    m->vt = g_fxnew.vt_base;
}

/* FUN_0048f1a0 (thiscall, retn 4): 0x48eee0; flags bit 0: its pool (0x559ee8, the free 0x43d840) */
gobj *mesh_delete(gobj *o, int32_t flags)
{
    mesh_dtor(o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_MESH], o);
    return o;
}

#endif
/* FUN_0048fc50 / YSF_004b5220 (thiscall): GoParticle's destructor — its vtable (.rdata 0x5334f8); its hit record +0x264 (the system's
 * +0x104) freed to its side's pool (0x573548 + 0x24 · record +4; the free 0x427240) and zeroed; with an owner effect (the
 * system's +0x00, +0x160): the effect's live particles (+0x178) down, the system's vertices (+0x16C) delete[]d unless the
 * inline ones (+0x1D8) or none, zeroed either way; GoBase's */
void particle_dtor(gobj *p)
{
    p->vt = g_fxnew.vt_particle;
    uint8_t *rec = ptr_at(p, 0x264);
    if (rec) {
        int32_t side;
        memcpy(&side, rec + 4, 4);
        pool_free(&g_gpools.hits[side], rec);                           /* 0x48fc9d (depth 0x20) */
        ptr_clear(p, 0x264);
    }
    geffect *e = ptr_at(p, 0x160);
    if (e) {
        e->alive--;
        uint8_t *v = ptr_at(p, 0x16c);
        if (v != (uint8_t *)p + 0x1d8 && v) {
            g_sys.delete_arr(v);                                        /* 0x48fccd → 0x4f5e66 */
            ptr_clear(p, 0x16c);
        }
        ptr_clear(p, 0x16c);
    }
    p->vt = g_fxnew.vt_base;
}
#ifndef DE_GAME_YSF

#endif
/* FUN_0048fd90 / YSF_004b5200 (thiscall, retn 4): 0x48fc50; flags bit 0: its pool (0x559f0c, the free 0x4271d0) */
gobj *particle_delete(gobj *o, int32_t flags)
{
    particle_dtor(o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_PARTICLE], o);
    return o;
}
#ifndef DE_GAME_YSF

#endif
/* FUN_00490120 / YSF_004b5730 (thiscall): GoPopup's destructor — its vtable (.rdata 0x533508); the vertices +0x298 delete[]d and zeroed;
 * GoBase's */
void popup_dtor(gobj *p)
{
    rpopup *r = (rpopup *)(void *)p;
    p->vt = g_gpopup.vt;
    if (r->verts) {
        g_sys.delete_arr(r->verts);                                     /* 0x490161 → 0x4f5e66 */
        r->verts = 0;
    }
    p->vt = g_fxnew.vt_base;
}
#ifndef DE_GAME_YSF

#endif
/* FUN_004901c0 / YSF_004b5710 (thiscall, retn 4): 0x490120; flags bit 0: its pool (0x559f30, the free 0x42ec10) */
gobj *popup_delete(gobj *o, int32_t flags)
{
    popup_dtor(o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_POPUP], o);
    return o;
}
#ifndef DE_GAME_YSF

/* FUN_00491570 (thiscall): GoScript's destructor — its vtable (.rdata 0x53361c); a lock held (+0x200 not −1): that busy
 * counter (0x5a1d38 [lock]) down unless already ≤ 0, the either-busy flag (0x579cd4) recomputed, the lock −1; the file
 * handle +0x160: its +4 block delete[]d (zeroed), the handle deleted, zeroed; GoBase's */
void script_dtor(gscr *s)
{
    ((gobj *)(void *)s)->vt = g_wg.script_vt;
    if (s->lock != -1) {
        int32_t *busy = g_gscr_flow.busy;
        if (busy[s->lock] > 0) busy[s->lock]--;
        *g_gscr_flow.busy_on = (busy[0] | busy[1]) != 0;
        s->lock = -1;
    }
    gscr_file *f = s->file;
    if (f) {
        if (f->data) {
            g_sys.delete_arr(f->data);                                  /* 0x4915f7 → 0x4f5e66 */
            f->data = 0;
        }
        g_gdtor_calls.script_file_delete(f);                            /* 0x491607 */
        s->file = 0;
    }
    ((gobj *)(void *)s)->vt = g_fxnew.vt_base;
}

/* FUN_00491640 (thiscall, retn 4): 0x491570; flags bit 0: its pool (0x559f54, the free 0x43ac40) */
gobj *script_delete(gobj *o, int32_t flags)
{
    script_dtor((gscr *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_SCRIPT], o);
    return o;
}

/* FUN_00497b50 (thiscall, retn 4): GoSkyBox's deleting destructor, its destructor inlined (its vtable .rdata 0x5337e4, then
 * GoBase's); flags bit 0: its pool (0x559d5c, the free 0x43d9a0, depth 0x1c) */
gobj *sky_delete(gobj *o, int32_t flags)
{
    o->vt = g_gscr_scene.vt_sky;
    o->vt = g_fxnew.vt_base;
    if (flags & 1) pool_free(&g_gobj.pool[GP_SKYBOX], o);
    return o;
}

/* FUN_004986b0 (thiscall): GoWndDemo's destructor — its vtable (.rdata 0x533830); by +0x2C0: 0 the title: its picture
 * +0x2C4 released (0x4dc450, list 0; no null test, not zeroed), its backdrop mesh (+0x2D8) killed (+0x11 |= 2, +0xA0 bit 7
 * off; no hold change); 1 a movie: the movie object +0x2C4 (non-zero) released (0x425d70) and deleted, zeroed; else
 * nothing; GoBase's */
void demo_dtor(gwnddemo *w)
{
    const gdtor_calls *c = &g_gdtor_calls;
    ((gobj *)(void *)w)->vt = g_dw.vt;
    if (w->state == 0) {
        c->demo_release(w->pic, 0);                                     /* 0x498726 */
        gobj *mesh = (gobj *)(uintptr_t)w->t0;
        if (mesh) {
            mesh->state |= 2;
            mesh->flags &= ~0x80u;
        }
    } else if (w->state == 1) {
        void *mv = w->pic;
        if (mv) {
            c->movie_free(mv);                                          /* 0x498703 */
            c->movie_delete(mv);                                        /* 0x498709 */
            w->pic = 0;
        }
    }
    ((gobj *)(void *)w)->vt = g_fxnew.vt_base;
}

/* FUN_00498920 (thiscall, retn 4): 0x4986b0; flags bit 0: its pool (0x559f9c, the free 0x43db00) */
gobj *demo_delete(gobj *o, int32_t flags)
{
    demo_dtor((gwnddemo *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_WNDDEMO], o);
    return o;
}

#endif
/* FUN_0049a8c0 / YSF_004c1af0 (thiscall): GoWndDialog's destructor — its vtable (.rdata 0x5339f8); the 17 text objects +0x18DC (0xBC
 * apart) released in order (0x4df270, depth 0x24), then the member array's destructor: the CRT's `eh vector destructor
 * iterator` (0x4fb2c2: (+0x18DC, 0xBC, 17, 0x424ae0), depth 0x34) — 0x424ae0 on each from the last to the first (all
 * already released: nothing); GoBase's */
void dialog_dtor(rdialog *w)
{
    ((gobj *)(void *)w)->vt = g_gwnddialognew.vt;
    for (int i = 0; i < RDIALOG_LINES; i++) rt_release(&w->text[i]);    /* 0x49a908 */
#ifndef DE_GAME_YSF   /* (released already: nothing) */
    for (int i = RDIALOG_LINES; i-- > 0;) rt_release_thunk(&w->text[i]);   /* 0x49a929 → 0x4fb2c2 (inlined) */
#endif
    ((gobj *)(void *)w)->vt = g_fxnew.vt_base;
}

/* FUN_0049a9d0 / YSF_004c1ad0 (thiscall, retn 4): 0x49a8c0; flags bit 0: its pool (0x559fc0, the free 0x435e10) */
gobj *dialog_delete(gobj *o, int32_t flags)
{
    dialog_dtor((rdialog *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_WNDDIALOG], o);
    return o;
}
#ifndef DE_GAME_YSF

/* FUN_0049baa0 (thiscall): GoWndMain2's destructor — its vtable (.rdata 0x533a84); the cursor back to where the open found
 * it (0x434c00(+0x168, +0x16C, 2, 0) on 0x578c18); the sprite textures (0x424eb0), the channels' text object (0x4245b0),
 * the item bar's texture (0x416f30); Steam's items stat (0x4c03c0); GoBase's */
void main2_dtor(gobj *o)
{
    const gdtor_calls *c = &g_gdtor_calls;
    wg_main2 *w = (wg_main2 *)(void *)o;
    o->vt = g_wg.main2_vt;
    c->main2_warp(g_gdtor.cursor, w->cur_x, w->cur_y, 2, 0);            /* 0x49baed */
    sprite_tex_free();                                                  /* 0x49baf2 (depth 0x18) */
    chan_text_free();                                                   /* 0x49baf7 (depth 0x18) */
    infobar_tex_free(g_rm_menu + RM_INFOBAR);                           /* 0x49bb01 (depth 0x18) */
    c->main2_stat();                                                    /* 0x49bb06 */
    o->vt = g_fxnew.vt_base;
}

/* FUN_0049bb40 (thiscall, retn 4): 0x49baa0; flags bit 0: its pool (0x559fe4, the free 0x445b30) */
gobj *main2_delete(gobj *o, int32_t flags)
{
    main2_dtor(o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_WNDMAIN2], o);
    return o;
}

/* FUN_0049c990 (thiscall): GoWndShop2's destructor — its vtable (.rdata 0x533b24); the map's music back (0x43df10(−1, 1));
 * the cursor back (0x434c00(+0x168, +0x16C, 2, 0)); the sprite textures (0x424eb0), the channels' text object (0x4245b0);
 * the back's and the panels' textures (0x5b530c, 0x5b5308) released (0x4dc450, list 0) and zeroed; the item bar's texture
 * (0x416f30); Steam's items stat (0x4c03c0); its text object +0x174 released (0x4df270: the member's destructor); GoBase's */
void shop2_dtor(sh_wnd *w)
{
    const gdtor_calls *c = &g_gdtor_calls;
    ((gobj *)(void *)w)->vt = g_sw.vt;
    c->shop2_bgm(-1, 1);                                                /* 0x49c9ca */
    c->shop2_warp(g_gdtor.cursor, w->cur_x, w->cur_y, 2, 0);            /* 0x49c9e9 */
    sprite_tex_free();                                                  /* 0x49c9ee (depth 0x18) */
    chan_text_free();                                                   /* 0x49c9f3 (depth 0x18) */
    c->shop2_release_back(*g_sw.tex_back, 0);                           /* 0x49ca01 */
    void *panel = *g_sw.tex_panel;                                      /* (read before the back's zero) */
    *g_sw.tex_back = 0;
    c->shop2_release_panel(panel, 0);                                   /* 0x49ca18 */
    *g_sw.tex_panel = 0;
    infobar_tex_free(g_rm_menu + RM_INFOBAR);                           /* 0x49ca2f (depth 0x18) */
    c->shop2_stat();                                                    /* 0x49ca34 */
    rt_release(&w->text);                                               /* 0x49ca44 (depth 0x18) */
    ((gobj *)(void *)w)->vt = g_fxnew.vt_base;
}

/* FUN_0049d600 (thiscall, retn 4): 0x49c990; flags bit 0: its pool (0x55a008, the free 0x445c90) */
gobj *shop2_delete(gobj *o, int32_t flags)
{
    shop2_dtor((sh_wnd *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_WNDSHOP2], o);
    return o;
}

#endif
/* FUN_0049d8c0 / YSF_004dd5b0 (thiscall): GoWndText's destructor — its vtable (.rdata 0x533b64); the face textures +0x21C / +0x248 (0x2C
 * apart) each Released ([vt+8], depth 0x24) and zeroed; its text object +0x160 released (0x4df270), then again as the
 * member's destructor; GoBase's */
void wndtext_dtor(rwndtext *w)
{
    ((gobj *)(void *)w)->vt = g_gscr_wnd.wt_vt;
    for (int i = 0; i < 2; i++) {
        if (w->tex[i].tex) {
            IDirect3DTexture9_Release(w->tex[i].tex);                   /* 0x49d90f */
            w->tex[i].tex = 0;
        }
    }
    rt_release(&w->text);                                               /* 0x49d927 (depth 0x20) */
    rt_release(&w->text);                                               /* 0x49d932 (depth 0x20: the member's destructor) */
    ((gobj *)(void *)w)->vt = g_fxnew.vt_base;
}

/* FUN_0049ddc0 / YSF_004dd590 (thiscall, retn 4): 0x49d8c0; flags bit 0: its pool (0x55a02c, the free 0x497100) */
gobj *wndtext_delete(gobj *o, int32_t flags)
{
    wndtext_dtor((rwndtext *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_WNDTEXT], o);
    return o;
}

#ifndef DE_GAME_YSF
#endif
/* FUN_004a47a0 / YSF_004e2630 (thiscall, retn 4; no SEH): GoXx's deleting destructor — 0x4a2a00 (gmisc.c xx_dtor, depth 0x4); flags bit 0:
 * its pool (0x559f78, the free 0x403770, depth 0x8) */
gobj *xx_delete(gobj *o, int32_t flags)
{
    xx_dtor((gxx *)(void *)o);                                          /* 0x4a47a3 */
    if (flags & 1) pool_free(&g_gobj.pool[GP_XX], o);                   /* 0x4a47b5 */
    return o;
}
