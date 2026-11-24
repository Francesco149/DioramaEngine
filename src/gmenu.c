/* gmenu.c — the pause menu's step. See gmenu.h. */
#include <string.h>
#include "gmenu.h"
#include "rinput.h"
#include "rmenu.h"
#include "gmgrid.h"
#include "gmpanel.h"
#include "gmlist.h"
#include "gmitem.h"
#include "pstats.h"

static int32_t s_wheel_hold;
static uint32_t s_577cf8, s_577cfc;
gmenu_refs g_gmenu = { &rinput_idx, rinput_slots, &s_wheel_hold, &s_577cf8, &s_577cfc };

static void *M(uint32_t off) { return g_rm_menu + off; }
static int32_t I32(uint32_t off) { int32_t v; memcpy(&v, g_rm_menu + off, 4); return v; }

/* FUN_0049bd50 (thiscall): GoWndMain2 +0x170 the menu's state (the panels' shared word), +0x174 the steps run (the input is
 * cleared for the first two); the wheel: a turn holds it off for 3 steps; the shade's byte (menu +0x134A4) off: no input.
 * Order (retail's): the tab bar, the 9-grid (Catastrophe: the 8-grid), the 15-, 20- and 12-grids, the counted grid (32;
 * Catastrophe 24) with its rect and selected slot's id for the flags panel, the save list, the shade's channel, the file
 * name and page × 8 + row, the load / save / delete panels (each with the save list's rect), the status panel (0x41c320:
 * an empty callback, not called here); the info bar (the state, the tab, the 9- / 8-grid's row, the 15- / 20- / 12-grids'
 * selected icon or id while they are active (state 1) else −1, the counted grid's selected id); every panel's rect (retail
 * fetches them last to first: the status panel's 29..24 first) into the dispatcher 0x40b1f0. State −1: 0x577cf8 /
 * 0x577cfc cleared, the menu toggled off (0x446380(−1)), the window's +0x11 |= 2 (closing) and +0xA0 &= ~0x80; EAX 0 */
int32_t rm_menu_step(void *w)
{
    uint8_t *o = w;
    ginput in = g_gmenu.slots[*g_gmenu.in_idx];
    uint32_t *steps = (uint32_t *)(o + 0x174);
    if (*steps < 2) {
        memset(&in, 0, sizeof in);
        ++*steps;
    }
    if (*g_gmenu.wheel_hold > 0) {
        --*g_gmenu.wheel_hold;
        in.wheel = 0;
    } else if (in.wheel != 0)
        *g_gmenu.wheel_hold = 3;
    if (!*(g_rm_menu + 0x134a4)) memset(&in, 0, sizeof in);
    int32_t *st = (int32_t *)(o + 0x170);
    const int cata = *g_ps_catastrophe > 0;

    rm_tabs_update(M(RM_TABS), in, st);
    if (cata) rm_grid8_update(M(RM_GRID8), in, st);
    else rm_grid9_update(M(RM_GRID9), in, st);
    rm_grid15_update(M(RM_GRID15), in, st);
    rm_grid20_update(M(RM_GRID20), in, st);
    rm_cgrid12_update(M(RM_CGRID12), in, st);
    float r[18][4];                       /* the rects (retail's locals) */
    const float *anchor;
    int32_t id;
    if (cata) {
        rm_cgrid24_update(M(RM_CGRID24), in, st);
        id = g_rm_cgrid24[I32(RM_CGRID24 + 4)].id;
        anchor = rm_cgrid24_rect(M(RM_CGRID24), r[0]);
    } else {
        rm_cgrid32_update(M(RM_CGRID32), in, st);
        id = g_rm_cgrid32[I32(RM_CGRID32 + 4)].id;
        anchor = rm_cgrid32_rect(M(RM_CGRID32), r[0]);
    }
    rm_flags_update(M(RM_FLAGS), in, st, anchor, id);
    rm_saves_update(M(RM_SAVES), in, st);
    rs_channel_step(M(RM_SHADE));
    char name[260];
    rm_save_name(M(RM_SAVES), name);
    const uint8_t *sv = M(RM_SAVES);
    int32_t slot = (int32_t)(uint8_t)(sv[MP_SAV_SEL] + 8 * sv[MP_SAV_PAGE]);   /* LOBYTE only: the dword's upper bytes are
                                                                                * retail's stale local (read by no one) */
    rm_panel3a_update(M(RM_PANEL3A), in, st, rm_save_rect(M(RM_SAVES), r[0]), name, slot);
    rm_panel3b_update(M(RM_PANEL3B), in, st, rm_save_rect(M(RM_SAVES), r[0]), name, slot);
    rm_panel2_update(M(RM_PANEL2), in, st, rm_save_rect(M(RM_SAVES), r[0]), name);
    rm_status_update(M(RM_STATUS), in, st);

    const int32_t c12 = I32(RM_CGRID12) == 1 ? g_rm_cgrid12[I32(RM_CGRID12 + 4)].id : -1;
    const int32_t g20 = I32(RM_GRID20) == 1 ? (int32_t)g_rm_grid20[I32(RM_GRID20 + 4)].icon : -1;
    const int32_t g15 = I32(RM_GRID15) == 1 ? (int32_t)g_rm_grid15[I32(RM_GRID15 + 4)].icon : -1;
    if (cata)
        rm_infobar_update((rm_infobar *)M(RM_INFOBAR), *st, I32(RM_TABS + 8), I32(RM_GRID8 + 4), (uint32_t)g15, (uint32_t)g20,
                          (uint32_t)c12, (uint32_t)g_rm_cgrid24[I32(RM_CGRID24 + 4)].id);
    else
        rm_infobar_update((rm_infobar *)M(RM_INFOBAR), *st, I32(RM_TABS + 8), I32(RM_GRID9 + 4), (uint32_t)g15, (uint32_t)g20,
                          (uint32_t)c12, (uint32_t)g_rm_cgrid32[I32(RM_CGRID32 + 4)].id);
    void *stp = M(RM_STATUS);
    const float *s29 = rm_status_rect(stp, r[0], 29), *s28 = rm_status_rect(stp, r[1], 28), *s27 = rm_status_rect(stp, r[2], 27);
    const float *s26 = rm_status_rect(stp, r[3], 26), *s25 = rm_status_rect(stp, r[4], 25), *s24 = rm_status_rect(stp, r[5], 24);
    const float *p2 = rm_panel2_rect(M(RM_PANEL2), r[6]);
    const float *p3b = rm_panel3b_rect(M(RM_PANEL3B), r[7]);
    const float *p3a = rm_panel3a_rect(M(RM_PANEL3A), r[8]);
    const float *sav = rm_save_rect(M(RM_SAVES), r[9]);
    const float *fl = rm_flags_rect(M(RM_FLAGS), r[10]);
    const float *cg = cata ? rm_cgrid24_rect(M(RM_CGRID24), r[11]) : rm_cgrid32_rect(M(RM_CGRID32), r[11]);
    const float *c12r = rm_cgrid12_cursor(M(RM_CGRID12), r[12]);
    const float *g20r = rm_grid20_cursor(M(RM_GRID20), r[13]);
    const float *g15r = rm_grid15_cursor(M(RM_GRID15), r[14]);
    const float *list = cata ? rm_grid8_cursor(M(RM_GRID8), r[15]) : rm_grid9_cursor(M(RM_GRID9), r[15]);
    const float *tabs = rm_tabs_rect(M(RM_TABS), r[16]);
    rm_menu_frame(M(RM_TOP), *st, tabs, list, g15r, g20r, c12r, cg, fl, sav, p3a, p3b, p2, s24, s25, s26, s27, s28, s29);
    if (*st != -1) return 1;
    *g_gmenu.f_577cf8 = 0;
    *g_gmenu.f_577cfc = 0;
    pause_toggle(-1);
    o[0x11] |= 2;
    *(uint32_t *)(o + 0xa0) &= ~0x80u;
    return 0;
}
