/* ysf/skybox.c — see skybox.h. */
#include "skybox.h"
#include <string.h>
#include "../gcache.h"
#include "../geffect.h"
#include "../gmovie.h"
#include "../gscr_scene.h"
#include "audio.h"
#include "gstats.h"

ysky_refs g_ysky;
ysky_calls g_ysky_calls;
#define G g_ysky
#define K g_ysky_calls

/* YSF_004be660: the sky's destructor — its six textures (+0x178) let go */
void ysky_dtor(gobj *s)
{
    s->vt = g_gscr_scene.vt_sky;
    void **t = (void **)((uint8_t *)s + 0x178);
    for (int i = 0; i < 6; i++) rc_release(t[i], 0);
    s->vt = G.vt_base;
}

/* YSF_004be640: … and its deletion */
gobj *ysky_delete(gobj *s, int32_t f)
{
    ysky_dtor(s);
    if (f & 1) pool_free((gpool *)&g_gobj.pool[GP_SKYBOX], s);
    return s;
}

/* YSF_004bf3f0: Steam's first interface (Ys VI 0x498670) */
void *ysteam_first(void) { return *(void **)(*G.steam_ctx)(G.steam_key); }

/* FUN_00498350 / YSF_004bf440: GoWndDemo's constructor; the banks' fade without a time of its own */
gwnddemo *ydemo_new(void *o)
{
    const uint32_t n = ++*G.demo_seq;
    gobase_init(o, 20, (n & 0xffffffu) | 0x14000000u);
    gwnddemo *w = o;
    ((gobj *)o)->vt = G.vt_demo;
    rs_channel_reset(&w->side_l);
    rs_channel_reset(&w->side_r);
    memset(&w->end_req, 0, 0x10c);
    *G.demo_on = 1;
    ybanks_fade(1);
    G.fx->rank = 0.0f;
    G.fx->extra = 0.0f;
    G.fx->rank_on = 0;
    G.fx->extra_on = 0;
    return w;
}

/* FUN_004986b0 / YSF_004bf530: the destructor — a title: its picture, its mesh killed; a movie: the movie object */
void ydemo_dtor(gwnddemo *w)
{
    ((gobj *)(void *)w)->vt = G.vt_demo;
    if (w->state == 0) {
        rc_release(w->pic, 0);
        gobj *m = (gobj *)(uintptr_t)w->t0;
        if (m) {
            m->state |= 2;
            m->flags &= ~0x80u;
        }
    } else if (w->state == 1 && w->pic) {
        mv_release(w->pic);
        K.op_delete(w->pic);
        w->pic = 0;
    }
    ((gobj *)(void *)w)->vt = G.vt_base;
}

/* FUN_00498920 / YSF_004bf510 */
gobj *ydemo_delete(gobj *o, int32_t f)
{
    ydemo_dtor((gwnddemo *)(void *)o);
    if (f & 1) pool_free(&g_gobj.pool[GP_WNDDEMO], o);
    return o;
}

/* FUN_00498440 / YSF_004bf620: the map that follows */
void ydemo_map_set(gwnddemo *w, const char *map)
{
    const uint16_t *r = map_find(map, 1);
    if (r) w->map = *r;
}

/* FUN_00498940 / YSF_004bf640: the window's end, once — the fade to its map, from white to the first scene's. The entrance's record is retail's own frame, only
 * +0xC .. +0x14 written (the rest: the dead stack, zeroed) */
void ydemo_end(gwnddemo *w)
{
    if (w->ended) return;
    uint8_t rec[0x64];
    memset(rec, 0, sizeof rec);
    w->ended = 1;
    const uint16_t *m = map_find("s_00\\s_0000\\", 1);
    if (m && w->map == (int32_t)*m) {
        G.flash->rgb = 0xffffffu;
        G.flash->rgb2 = 0;
    }
    G.flash->alpha = 0.0f;
    G.flash->target = 1.0f;
    G.flash->pending_map = w->map;
    memcpy(G.flash->spawn, rec, sizeof rec);
}

/* YSF_004bf6e0 (Ys VI title_run): the run starts — the achievement of the second-lowest difficulty's double setting, the new game's block, the window's end */
void ytitle_run(void)
{
    if ((*G.steam_on || *G.galaxy_on) && *G.diff == 0 && *G.rush == 1 && *G.very_easy == 1 && *G.inferno == 0) K.achieve(2);
    ygame_reset();
    gwnddemo *d = (gwnddemo *)g_gobj.pool[GP_WNDDEMO].live[0];
    if (!d) return;
    ydemo_end(d);
    ymusic_fade(1500);
}

static void pick(uint8_t diff, uint8_t rush, uint8_t very_easy, uint8_t inferno)
{
    *G.diff = diff;
    *G.rush = rush;
    *G.very_easy = very_easy;
    *G.inferno = inferno;
    if (*G.attack == 1) {
        *G.ps_rush = 0;
        *G.ps_half = 0;
        *G.ps_inferno = 0;
        *G.title_mode = 2;
    } else ytitle_run();
}
void ytitle_diff0(void) { pick(0, 1, 1, 0); }                          /* YSF_004bf750 */
void ytitle_diff1(void) { pick(0, 1, 0, 0); }                          /* YSF_004bf7a0 */
void ytitle_diff2(void) { pick(0, 0, 0, 0); }                          /* YSF_004bf7f0 */
void ytitle_diff3(void) { pick(1, 0, 0, 0); }                          /* YSF_004bf830 */
void ytitle_diff4(void) { pick(2, 0, 0, 0); }                          /* YSF_004bf880 */
void ytitle_diff5(void) { pick(2, 0, 0, 1); }                          /* YSF_004bf8d0 */

/* FUN_00498470 / YSF_004bf920: Cancel — the main menu again */
void ytitle_back(void)
{
    *G.title_mode = 0;
    G.fx->rank_on = 0;
    G.fx->extra_on = 0;
}

/* FUN_00498490 / YSF_004bf940: New Game — the difficulties */
void ytitle_new(void)
{
    *G.row = 0;
    *G.attack = 0;
    *G.title_mode = 1;
    G.fx->rank_on = 1;
}

/* FUN_004984b0 / YSF_004bf960: a time attack — its difficulties */
void ytitle_ta(void)
{
    *G.story = 0;
    *G.rush = 0;
    *G.very_easy = 0;
    G.fx->extra_on = 1;
    *G.row = 2;
    *G.attack = 1;
    *G.title_mode = 1;
}

/* YSF_004bf990: the story's time attack: the stages at once */
void ytitle_ta_story(void)
{
    G.fx->extra_on = 1;
    G.fx->rank_on = 0;
    *G.row = 2;
    *G.attack = 0;
    *G.title_mode = 2;
    *G.story = 1;
}

/* YSF_004bf9c0: Achievements — Steam's overlay (the interface's slot 0x70); the row after the time attack's */
void ytitle_ach(void)
{
    if (!*G.steam_on || *G.steam_off) return;
    void *f = ysteam_first();
    typedef void __attribute__((thiscall)) open_fn(void *o, const char *page);
    ((open_fn *)(*(void ***)f)[0x70 / 4])(f, "Achievements");
    *G.row = 2;
    if (ta_unlocked()) ++*G.row;
}

/* FUN_004984d0 / YSF_004bfd10: Exit */
void ytitle_quit(void) { K.PostMessageA(*G.hwnd, WM_CLOSE, 0, 0); }
