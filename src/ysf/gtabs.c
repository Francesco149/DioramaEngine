/* ysf/gtabs.c — see ysf/gtabs.h. */
#include "ysf/gtabs.h"
#include <stdio.h>
#include <string.h>
#include "gcache.h"
#include "gdata.h"
#include "gfade.h"
#include "gobj.h"
#include "gres.h"
#include "gscr_scene.h"
#include "sysapi.h"
#include "ysf/cache.h"
#include "ysf/gstats.h"
#include "ysf/sound.h"
#include "ysf/textsub.h"

ygtabs_refs g_ygtabs;
ygtabs_calls g_ygtabs_calls;
#define T (&g_ygtabs)
#define K (&g_ygtabs_calls)

static void drop(uint8_t **p)
{
    if (!*p) return;
    g_sys.delete_arr(*p);
    *p = NULL;
}

/* FUN_00445610 / YSF_0042a7b0 (the start-up's array constructor): no record */
yaso *yaso_ctor(yaso *a)
{
    a->id = -1;
    a->buf = NULL;
    a->unk_8 = a->unk_c = 0;
    return a;
}

/* FUN_00445d40 / YSF_0042a7d0 */
void yaso_free(yaso *a) { drop(&a->buf); }

/* FUN_004010c0 / YSF_0042a7f0: the block freed, not loaded */
void yani_free(uint8_t *a)
{
    drop((uint8_t **)(void *)(a + 4));
    a[0x1c] = 0;
}

/* YSF_0042a810 */
ysword *ysword_ctor(ysword *s) { return memset(s, 0, 0x34); }

/* FUN_004ba630 / YSF_0042a830 */
void ysword_free(ysword *s) { drop(&s->buf); }

/* YSF_0042a870 (Ys VI 0x445db0): the start's tables — the scenario's, the scenes', the music's and the effects' (the preloaded ones), the title's
 * map, the time attack's records, the regions, the new game's state, the fade; the items' icon names, four more; the effect meshes, images,
 * models, effect list, the two bitmap fonts; the GDI font, the first that CreateFontW makes, unless there is one; the menus' text object;
 * the effect archives, the text substitutions; the attract map. The table loaders' ESP: entry − 0x114 − 4 pushes − the return address */
void ygame_tables_init(void)
{
    const uint32_t esp = g_ysound_esp - 0x128u;
    scn_data_load();
    scene_list_load();
    g_ysound_esp = esp;
    bgm_table_load();
    g_ysound_esp = esp;
    effect_table_load();
    effect_preload();
    *T->title_map = *(const uint16_t *)map_find("title\\", 1);
    ta_records_load();
    ta2_records_load();
    entries_init(g_gt.entries);
    fog_init(g_gt.fog);
    cams_init(g_gt.cams);
    ygame_reset();
    const int32_t demo6 = *(const uint16_t *)map_find("demo6\\", 1);
    flash_reset(T->flash);
    char dir[260];
    if (*T->bb_format32) sprintf(dir, "%sz_", "data\\menu\\icon\\");   /* dead: 0x42a904 writes the plain name over it, its NUL too */
    memcpy(dir, "data\\menu\\icon\\", 16);
    gt_name *r = T->img + YGT_ICON0;
    for (int32_t i = 0; i < YGT_ICONS; i++, r++) {
        r->kind = 25;
        sprintf(r->path, "%s%s.dds", dir, (const char *)&T->items[i] + GT_ITEM_ICON);
    }
    static const char *const more[4] = { "raval", "jewel_00", "jewel_01", "jewel_02" };
    for (int32_t i = 0; i < 4; i++, r++) {
        r->kind = 25;
        sprintf(r->path, "%s%s.dds", dir, more[i]);
    }
    K->eft_names();
    img_table_load();
    K->models();
    K->eft_list();
    const int32_t h = *T->hires ? (int32_t)((uint32_t)*T->bb_height * 20u / 480u) : 20;
    K->timer_font(g_gt.timer_font);
    K->menu_font(g_gt.menu_font);
    K->DeleteFileA("Release\\im02.fot");
    K->CreateScalableFontResourceA(1, "Release\\im02.fot", "Release\\im02.dt", NULL);
    const int added = K->AddFontResourceA("Release\\im02.fot");
    static const struct { const wchar_t *face; DWORD charset; } try[6] = {
        { L"Felghana", 0x80 }, { L"Felghana", 1 }, { L"MS PGothic", 0x80 }, { L"MS PGothic", 1 }, { L"Verdana", 1 }, { NULL, 1 }
    };
    for (int i = added ? 0 : 2; i < 6 && !*T->font; i++)
        *T->font = K->CreateFontW(h, 0, 0, 0, 400, 0, 0, 0, try[i].charset, 7, 0x80, 2, 0x32, try[i].face);
    rt_setup(T->text, *T->font, 0x200, 0x1e, *T->hires);
    K->effects_sl2();
    g_ytextsub_esp = esp;                                                        /* 0x42abaf: the same depth */
    K->text_subst();
    K->map_go(demo6, 0);
}

/* YSF_0042abe0 (Ys VI 0x446080): all of it let go at the end, the live objects first */
void ygame_tables_free(void)
{
    if (g_gobj.pool[GP_ACTOR].slots) K->objs_reset();
    rtext *t = T->text;
    if (t->tex) {
        IDirect3DTexture9_Release(t->tex);
        const HDC dc = t->dc;
        --*g_rt_objects;
        t->tex = NULL;
        K->DeleteDC(dc);
        t->dc = NULL;
    }
    drop(T->blk);
    gcams_reset(g_gt.cams);
    drop(T->cams);
    drop(T->fog);
    drop(T->entries);
    for (int i = 0; i < 4; i++) drop(&T->blocks4[i]);
    drop(T->scenes);
    drop(T->scn);
    K->items20_free();
    drop(&T->subst[1]);
    drop(&T->subst[0]);
    for (int i = 5; i >= 0; i--) ysword_free(&T->swords[i]);
    for (int i = 175; i >= 0; i--) yaso_free(&T->aso[i]);
    for (int i = 251; i >= 0; i--) yani_free(T->ani + 32 * i);
    for (int i = 0; i < YGT_N_IMG; i++) {
        rc_release(T->imgtex[i], 0);
        T->imgtex[i] = NULL;
    }
    for (int i = 0; i < YGT_N_MODEL; i++) {
        if (!T->models[i]) continue;
        rc_release(T->models[i], 1);
        T->models[i] = NULL;
    }
    if (*T->font) {
        K->DeleteObject(*T->font);
        *T->font = NULL;
    }
    rc_purge_resident();
}
