/* gquit.c — see gquit.h. */
#include "gquit.h"
#include "gteardown.h"
#include "gquitdev.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>
#include "sysapi.h"
#include "gapp.h"
#include "gboot.h"
#include "gpath.h"
#include "gplatform.h"
#include "gaudio.h"
#include "rdevice.h"
#include "gobj.h"
#include "gdevice.h"
#include "gdtor.h"
#include "gregion.h"
#include "ani.h"
#include "gcache.h"
#include "gmisc2.h"

/* the port's own defaults (app.c's shell never reaches the shutdown: its PORT-DEBT(shutdown)); rhost binds retail's */
static void *s_null;
static HFONT s_font;
gquit_refs g_gquit = {
    { &s_null, &s_null, &s_null, &s_null }, &s_null, NULL, NULL, NULL, &s_null,
    { &s_null, &s_null, &s_null, &s_null, &s_null, &s_null }, NULL, { &s_null, &s_null }, NULL, NULL, NULL, NULL, NULL, &s_font,
    "; use osaka.exe for dictionary", "; use osaka.exe for dictionary",
};
static void no_enter(int k, uint32_t d) { (void)k; (void)d; }
static void no_leave(void) {}
static void no_call(void) {}
static void *no_get(void) { return NULL; }
static void galaxy_shutdown(void *g)
{
    typedef void (__attribute__((thiscall)) *vfn)(void *);
    (*(vfn *)(*(uint8_t **)g + 0x10))(g);
}
#ifdef DIORAMA_RHOST                      /* rhost links no imm32: rh_gquit.inc binds it */
#define GQ_IME_ASSOC NULL
#else
#define GQ_IME_ASSOC ImmAssociateContext
#endif
gquit_calls g_gquit_calls = {
    no_enter, no_leave,
    GetVersionExA, GQ_IME_ASSOC, gq_platform_teardown, IsWindow, ShowWindow, ShowCursor, GetModuleHandleA, UnregisterClassA,
    ReleaseMutex, CloseHandle, CoUninitialize, no_call, gt_listeners_clear, no_get,
    galaxy_shutdown, no_call,
    sprintf, DeleteObject, free, _aligned_free, PostMessageA,
};
#define C g_gquit_calls
#define R g_gquit
#define GQ_E(k, d, x) ({ C.enter((k), (d)); __typeof__(x) r_ = (x); C.leave(); r_; })
#define GQ_EV(k, d, x) do { C.enter((k), (d)); x; C.leave(); } while (0)
static void del_arr(void **p) { if (*p) { g_sys.delete_arr(*p); *p = NULL; } }

/* FUN_0040a820: the shutdown */
void gq_shutdown(void)
{
    union { OSVERSIONINFOA v; char path[0x114]; } u;
    if (*g_gapp_init.quitting) {
        GQ_EV(GQ_K_USP, 0x160, user_save_path(u.path, *g_gapp_init.profile_here));        /* 0x40a872 */
        strcat(u.path, "ys6_win.ini");
        cini f;
        GQ_EV(GQ_K_GI_INIT, 0x15c, gini_init(&f, u.path));                                /* 0x40a8ab */
        GQ_EV(GQ_K_GI_LOAD, 0x158, gini_load(&f));                                        /* 0x40a8bf (its result unread) */
        GQ_EV(GQ_K_KCFG, 0x15c, gq_cfg_kernel(&f));                                       /* 0x40a8c9 */
        GQ_EV(GQ_K_GCFG, 0x160, gq_cfg_game(&f));                                         /* 0x40a8d3 */
        GQ_EV(GQ_K_GI_SAVE, 0x158, gini_save(&f));                                        /* 0x40a8df */
        GQ_EV(GQ_K_GI_FREE, 0x158, gini_free(&f));                                        /* 0x40a8f3 */
    }
    const HWND h = *g_gapp.hwnd;
    u.v.dwOSVersionInfoSize = sizeof u.v;                                                  /* 0x94 */
    C.version(&u.v);
    if ((u.v.dwPlatformId != VER_PLATFORM_WIN32_NT || u.v.dwMajorVersion < 6) && *g_gboot.himc)
        C.ime_assoc(h, *g_gboot.himc);
    gq_dev_lose();                                                                         /* 0x40a92f */
    gq_eng_free();                                                                         /* 0x40a934 */
    GQ_EV(GQ_K_TABLES, 0x158, gq_tables_free());                                           /* 0x40a939 */
    C.platform();                                                                          /* 0x40a93e → 0x4cfa60 */
    if (*g_gapp.hwnd) {
        if (C.is_window(*g_gapp.hwnd)) C.show(*g_gapp.hwnd, SW_HIDE);
        *g_gapp.hwnd = NULL;
        while (C.cursor(TRUE) < 0) {}
        C.unregister("Falcom", C.module(NULL));
    }
    gq_pools_free();                                                                       /* 0x40a992 */
    if (*g_gapp_init.mutex) {
        C.mutex_release(*g_gapp_init.mutex);
        C.close(*g_gapp_init.mutex);
        *g_gapp_init.mutex = NULL;
    }
    C.co_uninit();
    if (*g_gplatform.steam && !*g_gplatform.steam_off) C.steam_shutdown();
    if (*g_gplatform.galaxy) {
        if (*g_gplatform.galaxy_on) C.listeners_clear(g_gplatform.ach_list);              /* 0x40a9f3 → 0x4bef20 */
        if (*g_gplatform.galaxy && C.galaxy_get()) {
            C.galaxy_shutdown(C.galaxy_get());
            C.galaxy_reset();
        }
    }
}

/* FUN_004086c0: [""] IniVersion = 0x103 (radix 16), [kernel] WindowPosX / Y (0x569b90 [2]) */
void gq_cfg_kernel(cini *f)
{
    GQ_EV(GQ_K_GI_SELECT, 0x8, gini_select(f, ""));
    GQ_EV(GQ_K_GI_SINT, 0x10, gini_set_int(f, "IniVersion", 0x103, 16));
    GQ_EV(GQ_K_GI_SELECT, 0x8, gini_select(f, "kernel"));
    GQ_EV(GQ_K_GI_SINT, 0x10, gini_set_int(f, "WindowPosX", g_gboot.win_pos[0], 10));
    GQ_EV(GQ_K_GI_SINT, 0x10, gini_set_int(f, "WindowPosY", g_gboot.win_pos[1], 10));
}

#define SB(key, v) GQ_EV(GQ_K_SBYTE, d, gq_ini_set_byte(f, key, (v), 10))
/* FUN_004084c0: the game's settings written back (0x407c70 reads them) */
void gq_cfg_game(cini *f)
{
    uint32_t d = 0x14;                                     /* the SetByte calls' depth (0x18 while EBX is saved) */
    GQ_EV(GQ_K_GI_SELECT, 0xc, gini_select(f, "game"));
    SB("BloodyEffectLevel", *g_gboot.blood);
    SB("SaveFileNo", *g_gboot.save_slot);
    SB("TitleCursorIndex", *g_gboot.title_row);
    SB("TitleGameDifficulty", *g_gboot.title_diff);
    if (*g_gboot.first_play) SB("GameFirstPlay", *g_gboot.first_play);
    if (*g_gboot.clear_flag) SB("GameClearFlag", *g_gboot.clear_flag);
    if (*g_gboot.title_ta == 0xff) *g_gboot.title_ta = 0;
    d = 0x18;
    SB("TitleTimeAttackIndex", *g_gboot.title_ta);
    SB("OldAlmaWing", *g_gboot.old_wing);
    GQ_EV(GQ_K_GI_SSTR, 0x18, gini_set_str(f, "PlayerName", g_gboot.names->full, 0));
    GQ_EV(GQ_K_GI_SSTR, 0x18, gini_set_str(f, "AlternateNameSeparator", g_gboot.names->sep, 0));
    const uint8_t had = GQ_E(GQ_K_HAS, 0x10, gq_ini_has(f, "TextFilter_Dictionary"));   /* 0x4085c6 */
    GQ_EV(GQ_K_GI_SSTR, 0x18, gini_set_str(f, "TextFilter_Delimiter", g_gboot.delim, 1));
    GQ_EV(GQ_K_GI_SSTR, 0x18, gini_set_str(f, "TextFilter_Dictionary", g_gboot.dict, 0));
    if (!had) GQ_EV(GQ_K_GI_SSTR, 0x14, gini_set_str(f, NULL, *g_gapp_init.lang == 1 ? R.osaka_en : R.osaka_ja, 0));   /* 0x408613 */
    d = 0x14;
    GQ_EV(GQ_K_GI_SELECT, 0xc, gini_select(f, "renderer"));
    SB("ShowFPS", *g_gboot.show_fps != 0);
    GQ_EV(GQ_K_SFLT, 0x10, gq_ini_set_float(f, "GammaValue", g_rd->cfg.gamma));
    GQ_EV(GQ_K_GI_SELECT, 0xc, gini_select(f, "audio"));
    GQ_EV(GQ_K_GI_SINT, 0x14, gini_set_int(f, "BgmVolume", *g_gaudio.vol_music, 10));
    GQ_EV(GQ_K_GI_SINT, 0x14, gini_set_int(f, "EffectVolume", *g_gaudio.vol_se, 10));
    GQ_EV(GQ_K_GI_SELECT, 0xc, gini_select(f, "input"));
    SB("PadAnalog", *g_gboot.pad_analog);
}
#undef SB

/* FUN_004c9040: the key is in the current section */
uint8_t gq_ini_has(cini *f, const char *key) { return GQ_E(GQ_K_GI_FIND, 0x4, gini_find(f, key)) != NULL; }

/* FUN_004cb410: the item (found or appended) = sprintf("%0.8f", v); dirty */
ms_string *gq_ini_set_float(cini *f, const char *key, float v)
{
    char buf[0x40];
    gi_item *it = GQ_E(GQ_K_GI_ITEM, 0x50, gini_item(f, key));
    C.sprintf_(buf, "%0.8f", (double)v);                                                   /* 0x4cb442 */
    ms_string *r = GQ_E(GQ_K_GI_ASSIGN, 0x54, ms_assign(&it->value, buf, (uint32_t)strlen(buf)));
    f->dirty = 1;
    return r;
}

/* FUN_004cb8a0: the byte widened, then (jmp) 0x4cb480 */
ms_string *gq_ini_set_byte(cini *f, const char *key, uint8_t v, int32_t radix)
{
    return GQ_E(GQ_K_GI_SINT, GQ_JMP, gini_set_int(f, key, v, radix));
}

/* FUN_0040ad20: the renderer's buffers released (0x4daa60), the textures' lost (0x430370, jmp 0x4dbe30) */
void gq_dev_lose(void)
{
    rs_buffers_release();
    tex_lost();
    rc_tex_lose_all();
}

/* FUN_004cc4d0 / YSF_005107f0 */
void gq_eng_free(void)
{
    for (int i = 0; i < 4; i++) del_arr(R.eng_blocks[i]);
}

/* FUN_00446080: the game's tables freed */
void gq_tables_free(void)
{
    if (g_gobj.pool[GP_ACTOR].slots) GQ_EV(GQ_K_OBJRESET, 0x4, objs_reset());
    rt_release(R.menu_text);
    del_arr(R.blk_577cf0);
    GQ_EV(GQ_K_CAMS, 0x4, gq_cams_free(R.cams));
    gq_cut_free(R.cut);
    gq_zones_free(R.zones);
    for (int i = 0; i < 6; i++) del_arr(R.blocks6[i]);
    gq_items20_free();
    gq_subst_free();
    gq_swords_free();
    for (int i = 164; i >= 0; i--) del_arr((void **)(R.recs16 + 16 * i));
    for (int i = 238; i >= 0; i--) ani_free((ani_file *)(R.anis + 32 * i));
    GQ_EV(GQ_K_RTAB, 0x8, gq_res_tex_free());
    GQ_EV(GQ_K_MTAB, 0x8, gq_res_mdl_free());
    if (*R.font) {
        C.delete_object(*R.font);
        *R.font = NULL;
    }
    GQ_EV(GQ_K_PURGE, GQ_JMP, rc_purge());                                                 /* jmp 0x4dc250 */
}

/* FUN_00426d20: the 256 20-byte records' three blocks (+8, +4, +0), then the array */
void gq_items20_free(void)
{
    if (!*R.items20) return;
    for (int i = 0; i < 256; i++) {
        del_arr(&(*R.items20)[i].c);
        del_arr(&(*R.items20)[i].b);
        del_arr(&(*R.items20)[i].a);
    }
    del_arr((void **)R.items20);
}

/* FUN_0042fed0: the 8 sword records, from the last */
void gq_swords_free(void)
{
    for (int i = 7; i >= 0; i--) gq_sword_free(&R.swords[i]);
}
/* FUN_004ba630 */
void gq_sword_free(gq_sword *s) { del_arr(&s->buf); }
/* FUN_0043a220 */
void gq_cams_free(void *cams)
{
    GQ_EV(GQ_K_GCAMS, 0x4, gcams_reset((gcams *)cams));
    del_arr((void **)cams);
}
/* FUN_0043a9e0 */
void gq_zones_free(void **z) { del_arr(z); }
/* FUN_0043b1f0 */
void gq_cut_free(gq_cut *c) { del_arr(&c->buf); }

/* FUN_00443fd0: rc_release(·, 0) on all 643 slots (NULL ones too), each cleared */
void gq_res_tex_free(void)
{
    for (int i = 0; i < 643; i++) {
        GQ_EV(GQ_K_RCREL, 0xc, rc_release(R.res_tex[i], 0));
        R.res_tex[i] = NULL;
    }
}
/* FUN_00444000: rc_release(·, 1) on the 200 non-NULL slots */
void gq_res_mdl_free(void)
{
    for (int i = 0; i < 200; i++)
        if (R.res_mdl[i]) {
            GQ_EV(GQ_K_RCREL, 0xc, rc_release(R.res_mdl[i], 1));
            R.res_mdl[i] = NULL;
        }
}
/* FUN_00446fd0 */
void gq_subst_free(void)
{
    del_arr(R.subst[0]);
    del_arr(R.subst[1]);
}

static void pool_free_blocks(gpool *p)
{
    if (!p->slots) return;
    C.free_(p->slots);
    C.free_(p->live - 1);
    C.aligned_free(p->block);
    p->slots = NULL;
    p->live = NULL;
    p->base = NULL;
}
/* FUN_00433810: the 24 pools at 0x559d38 and the 2 at 0x573548 (yeti mempools' teardown inlined), the built flag cleared */
void gq_pools_free(void)
{
    for (int k = 0; k < GP_N; k++) pool_free_blocks(&g_gobj.pool[k]);
    for (int k = 0; k < 2; k++) pool_free_blocks(&g_gpools.hits[k]);
    *g_gpools.built = 0;
}

/* FUN_004984d0: the title's Exit */
BOOL gq_title_exit(void) { return C.post(*g_gapp.hwnd, WM_CLOSE, 0, 0); }
