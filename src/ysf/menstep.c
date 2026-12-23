/* ysf/menstep.c — the camp menu's step (GoWndMain2, yoshi/go_wndmain2.cpp): the pages' updates. See menstep.h, menu.h.
 * The menu's state (`mode`): 0 the tabs, 1 the equipment, 2 the items, 3 their answers and the places, 4 / 5 a save and its question, 6 / 7 a load,
 * 8 / 9 the title's load, 10 the deletion, 11 the settings (12 .. 14 a slider, 15 / 16 a question), 17 the title's settings, 18 / 19 the extras,
 * 20 the pictures, 21 a picture, 22 the help; −1 closes the menu. */
#include "menkit.h"
#include "../gactnew.h"
#include "../gai.h"
#include "../gdata.h"
#include "../genemy_c.h"
#include "../gobj.h"
#include <stdio.h>
#include <string.h>
#include "../crt.h"
#include "../fild.h"
#include "../gcache.h"
#include "../gscr_scene.h"
#include "../gsound.h"
#include "../rterror.h"
#include "../strutil.h"
#include "audio.h"
#include "gdraw.h"
#include "gstate.h"
#include "scene.h"
#include "sysboot.h"
#include "ysave.h"

ymstep_refs g_yms;
ymstep_calls g_yms_calls;

static IDirect3DBaseTexture9 *tex_load(const char *path, int32_t keep, int line)
{
    return tex_load_in(path, 23, keep, line, ".\\yoshi\\go_wndmain2.cpp");
}

/* the cursor put (the shade's follower and the saves' wheel) */
void ym_warp(int32_t x, int32_t y)
{
    cursor_put(x, y, 2);
    S.cursor_at[0] = (float)x;
    S.cursor_at[1] = (float)y;
}

/* YSF_004c5360: the tabs: 0 opening, 1 gliding in, 2 the pick, 3 .. 4 a page open, 5 .. 6 back */
void ym_tabs_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.tabs;
    const int32_t *def = G.tab_def;
    if (*mode != 0) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x774, 1) | step(p, 0x820, 1) | step(p, 0x214, 8);
    int32_t *sel = &I32(p, 0xc);
    switch (I32(p, 0)) {
    case 0:
        if (*mode == 0) {
            glide(p, 0x820, (float)def[4 * *sel + 2], (float)def[4 * *sel + 3], 16.0f);
            for (uint32_t i = 0; i < 5; i++) glide(p, 0x214 + CH * i, (float)def[4 * i + 2], (float)def[4 * i + 3], 16.0f);
            I32(p, 0) = 1;
        }
        for (int32_t k = 5; k < 8; k++) {
            static const int32_t at[3] = { 4, 8, 17 };
            if (*mode != at[k - 5]) continue;
            I32(p, 0) = 1;
            *sel = k;
            glide(p, 0x214 + CH * (uint32_t)k, (float)def[4 * k + 2], (float)def[4 * k + 3], 16.0f);
        }
        return;
    case 1:
        if (in.pressed & 0x4000) break;
        if (moved) return;
        if (*mode != 0) I32(p, 0) = 4;
        else {
            I32(p, 0) = 2;
            blink(p, 0x820, 1);
        }
        return;
    case 2: {
        if (in.pressed & 0x4000) break;
        const int32_t old = *sel;
        int32_t n = old;
        do n = (n + in.rep_x + 8) % 8;
        while (n >= 5);
        *sel = n = under(p, 0x214, 5, &in, n);
        if (old != n) {
            play(3);
            rect(p, 0x820, (float)def[4 * n + 2], (float)def[4 * n + 3], 96.0f, 32.0f);
        }
        if (!picked(p, 0x214, n, &in)) return;
        I32(p, 0) = 3;
        play(0);
        I32(p, 4) = n;
        rect(p, 0x774, (float)def[4 * n + 2], (float)def[4 * n + 3], 96.0f, 32.0f);
        rs_channel_tex_id(ym_ch(p, 0x774), (uint32_t)def[4 * n + 4]);
        blink(p, 0x820, 0);
        fade(p, 0x774, WHITE, GREY, 24.0f);
        fade(p, 0x820, 0xffffffu, 0, 24.0f);
        const float v = xf32((long double)n * 16.0 + 16.0);
        glide(p, 0x774, 80.0f, 0.0f, v);
        glide(p, 0x820, 80.0f, 0.0f, v);
        for (int32_t i = 0; i < 5; i++) glide(p, 0x214 + CH * (uint32_t)i, 80.0f, 0.0f, xf32((long double)i * 16.0 + 16.0));
        I32(p, 8) = I32(p, 4);
        *mode = def[4 * n + 5];
        return;
    }
    case 3:
        if (moved) return;
        I32(p, 0) = 4;
        fade(p, 0x774, WHITE, 0, 24.0f);
        return;
    case 4:
        if (*mode == 0) I32(p, 0) = 5;
        return;
    case 5:
        fade(p, 0x774, 0xffffffu, 0, 32.0f);
        I32(p, 0) = 6;
        return;
    case 6:
        if (!moved) ym_tabs_reset();
        return;
    default:
        return;
    }
    *mode = -1;
    play(1);
}

/* YSF_004c7530: the cursor's rectangle on the equipment */
float *ym_equip_rect(float *out)
{
    const uint8_t *p = G.equip, *at = (const uint8_t *)(G.equip_slot + 10 * ym_i32(p, 4) - 1);
    out[0] = (float)(ym_i32(p, 8) + 40 * at[0] + 10);
    out[1] = (float)(48 * at[1] + ym_i32(p, 0xc) + 14);
    out[2] = out[3] = 40.0f;
    return out;
}
static void equip_fades(uint8_t *p, int32_t sel, uint32_t spec, float v)
{
    fade(p, 0xbc, WHITE, spec, v);
    fade(p, 0x168 + CH * (uint32_t)sel, WHITE, spec, v);
    fade(p, 0x138c + CH * (uint32_t)sel, WHITE, spec, v);
}
/* YSF_004c6530: the equipment: 0 out of focus, 1 the pick, 2 .. 3 worn (the HP cut to the new maximum) */
void ym_equip_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.equip;
    if (*mode != 1) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x10, 2) | step(p, 0x168, 27) | step(p, 0x138c, 27) | step(p, 0x25b0, 5) | step(p, 0x290c, 9);
    int32_t *sel = &I32(p, 4);
    const int32_t *slot = G.equip_slot;
    switch (I32(p, 0)) {
    case 0:
        if (*mode == 1) {
            I32(p, 0) = 1;
            ym_equip_tint(1, 1);
        }
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = 0;
            play(1);
            ym_equip_reset();
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0x168, 27, &in, slot[10 * slot[10 * old + 3 + in.rep_x] + 6 + in.rep_y]);
        if (old != *sel) {
            float r[4];
            play(3);
            ym_equip_rect(r);
            rect(p, 0xbc, r[0], r[1], r[2], r[3]);
        }
        if (!picked(p, 0x168, *sel, &in)) return;
        if (slot[10 * *sel + 1] <= 0) { play(2); return; }
        I32(p, 0) = 2;
        play(0);
        equip_fades(p, *sel, GREY, 32.0f);
        return;
    }
    case 2:
        if (moved) return;
        I32(p, 0) = 3;
        equip_fades(p, *sel, 0, 24.0f);
        return;
    case 3: {
        const int32_t n = *sel;
        if (n >= 0 && n <= 26) {
            int32_t *worn[5] = { &g_ps->sword, &g_ps->shield, &g_ps->armor, &g_ps->equip.acc[0], &g_ps->equip.acc[2] };
            const uint32_t k = (uint32_t)n / 6;
            float r[4];
            ym_equip_rect(r);
            rect(p, 0x25b0 + CH * k, r[0] + 3.0f, r[1] + 3.0f, 34.0f, 34.0f);
            if (*worn[k] != slot[10 * n]) play(15);
            *worn[k] = slot[10 * n];
            if (g_ps->stats.hp > g_ps->stats.max_hp) g_ps->stats.hp = g_ps->stats.max_hp;
        }
        if (*mode == 1 && !moved) I32(p, 0) = 1;
        return;
    }
    default:
        return;
    }
}

/* YSF_004c8890: the cursor's rectangle on the items */
float *ym_items_rect(float *out)
{
    const uint8_t *p = G.items, *at = (const uint8_t *)(G.item_slot + 9 * ym_i32(p, 4) - 1);
    out[0] = (float)(48 * at[0] + ym_i32(p, 8) + 37);
    out[1] = (float)(ym_i32(p, 0xc) + 40 * at[1] + 10);
    out[2] = out[3] = 40.0f;
    return out;
}
static void items_fades(uint8_t *p, uint32_t spec, float v)
{
    const uint32_t k = CH * (uint32_t)I32(p, 4);
    fade(p, 0xbc, WHITE, spec, v);
    fade(p, 0x168 + k, WHITE, spec, v);
    fade(p, 0x1188 + k, WHITE, spec, v);
}
static int usable(int32_t id) { return id == 44 || id == 45 || id == 46 || id == 60 || id == 61 || id == 63; }
/* YSF_004c7b70: the items: a new one is put on (an item to use asks: the answers' page), one worn that can be used asks at once */
void ym_items_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.items;
    if (*mode != 2) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x10, 2) | step(p, 0x168, 24) | step(p, 0x1188, 24) | step(p, 0x21a8, 1);
    int32_t *sel = &I32(p, 4);
    const int32_t *slot = G.item_slot;
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 2) return;
        I32(p, 0) = 1;
        ym_items_tint(1, 1);
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = 0;
            play(1);
            ym_items_reset();
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0x168, 24, &in, slot[9 * slot[9 * old + 3 + in.rep_x] + 6 + in.rep_y]);
        float r[4];
        ym_items_rect(r);
        if (old != *sel) {
            play(3);
            rect(p, 0xbc, r[0], r[1], r[2], r[3]);
        }
        if (!picked(p, 0x168, *sel, &in)) return;
        const int32_t id = slot[9 * *sel];
        if (slot[9 * *sel + 1] <= 0) { play(2); return; }
        if (id == g_ps->equip.acc[1]) {
            if (!usable(id)) { play(2); return; }
        } else {
            g_ps->equip.acc[1] = id;
            I32(p, 0) = 2;
            rect(p, 0x21a8, r[0] + 3.0f, r[1] + 3.0f, 34.0f, 34.0f);
            items_fades(p, GREY, 32.0f);
            if (!usable(id)) { play(0); return; }
        }
        I32(p, 0) = 2;
        play(0);
        uv(p, 0xbc, 0.15625f, 0.5f, 0.3125f, 0.8125f);
        blink(p, 0xbc, 0);
        items_fades(p, 0x404040u, 64.0f);
        *mode = 3;
        return;
    }
    case 2:
        if (moved) return;
        I32(p, 0) = 3;
        items_fades(p, 0, 64.0f);
        return;
    case 3:
        if (*mode != 2 || moved) return;
        ym_items_reset();
        I32(p, 0) = 1;
        ym_items_tint(1, 0);
        return;
    default:
        return;
    }
}

/* YSF_004c9bd0: the Wing: its script started, the menu closed at the next step */
void ym_wing(void)
{
    play(0);
    const uint8_t *m = map_find("s_00\\s_0000\\", 1);
    if (m) {
        char path[260];
        sprintf(path, "data\\map\\%s%s", (const char *)m + 4, "s_hane.xso");
        yscript_start(path, 0, 0, NULL, 1);
        G.flags[0x43c] = 1;
    }
    if (*S.player) *(int16_t *)(void *)(*S.player + 0x5c4) = 1;
}
/* YSF_004c9da0 */
void ym_map_free(void)
{
    void **t = (void **)(void *)(G.flags + 0x438);
    if (!*t) return;
    rc_release(*t, 0);
    *t = NULL;
}
static void flags_cursor(uint8_t *p)
{
    const int32_t *r = S.flag_rows + 2 * I32(p, 4);
    rect(p, 0xbc, (float)(r[0] + I32(p, 8) - 3), (float)(r[1] + I32(p, 0xc) - 3), 70.0f, 22.0f);
}
static void place_cursors(uint8_t *p, int32_t d)
{
    const rchannel *c = ym_ch(p, 0x8f4 + CH * (uint32_t)d);
    rect(p, 0x1710, c->x, c->y, 64.0f, 24.0f);
    rect(p, 0x25d8, G.place_mark[2 * d], G.place_mark[2 * d + 1], 16.0f, 16.0f);
}
/* YSF_004c9dd0: an item's two answers (1, 5 .. 6), the map with the player's place (2), the Wing's: a region (3), a place there (4) */
void ym_flags_step(ginput in, int32_t *mode, const float *anchor, int32_t id)
{
    uint8_t *p = G.flags;
    if (*mode != 3) memset(&in, 0, sizeof in);
    if (p[0x43c]) {
        p[0x43c] = 0;
        *mode = -1;
    }
    if (p[0x43d]) {
        p[0x43d] = 0;
        *mode = 2;
        ym_flags_reset();
    }
    const int moved = step(p, 0x10, 2) | step(p, 0x2c0, 1) | step(p, 0x384, 1) | step(p, 0x168, 2) | step(p, 0x848, 1) | step(p, 0x1710, 1);
    int32_t *sel = &I32(p, 4), *region = &I32(p, 0x2684), *dest = &I32(p, 0x2688);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 3) return;
        *sel = 0;
        I32(p, 8) = crt_ftol((long double)anchor[0] - 6.0);
        I32(p, 0xc) = crt_ftol((long double)anchor[1] - 18.0);
        rs_channel_rect(ym_ch(p, 0x10), (float)I32(p, 8), (float)I32(p, 0xc), 128.0f, 64.0f, 3, 0);
        rect(p, 0xbc, (float)(I32(p, 8) + 53), (float)(I32(p, 0xc) + 17), 70.0f, 22.0f);
        for (uint32_t i = 0; i < 2; i++)
            rect(p, 0x168 + CH * i, (float)(I32(p, 8) + S.flag_rows[2 * i]), (float)(I32(p, 0xc) + S.flag_rows[2 * i + 1]), 64.0f, 16.0f);
        I32(p, 0) = 1;
        fades(p, 0x10, 4, WHITE, 0, 64.0f);
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            *mode = 2;
            play(1);
            ym_flags_reset();
            return;
        }
        const int32_t old = *sel;
        if (in.rep_y) *sel = (old + 1) % 2;
        *sel = under(p, 0x168, 2, &in, *sel);
        if (old != *sel) {
            play(3);
            flags_cursor(p);
        }
        if (!picked(p, 0x168, *sel, &in)) return;
        I32(p, 0) = 5;
        blink(p, 0xbc, 0);
        fade(p, 0x168 + CH * (uint32_t)*sel, WHITE, GREY, 64.0f);
        play(0);
        if (*sel != 0) { *mode = 2; return; }
        if (id == 44 || id == 45) {
            if (id == 44) {
                I32(p, 0) = 3;
                ym_ch(p, 0x2c0)->tex = *S.map_tex;
            } else {
                I32(p, 0) = 2;
                IDirect3DBaseTexture9 **t = (IDirect3DBaseTexture9 **)(void *)(p + 0x438);
                if (*t) rc_release(*t, 0);
                *t = tex_load("data\\menu\\Map02.dds", 2, 3375);
                ym_ch(p, 0x2c0)->tex = *t;
            }
            play(106);
            fade(p, 0x2c0, WHITE, 0, 24.0f);
            if (id != 44) {
                const int16_t *m = (const int16_t *)(const void *)(*S.maps + 232 * *S.here);
                rect(p, 0x384, (float)(m[113] - 32), (float)(m[114] - 50), 64.0f, 64.0f);
                fade(p, 0x384, WHITE, 0, 24.0f);
            }
            fade(p, 0xbc, WHITE, 0, 64.0f);
            return;
        }
        if ((id == 60 || id == 61) && *S.no_wing) {
            const uint8_t *m = map_find("s_00\\s_0000\\", 1);
            if (m) {
                char path[260];
                sprintf(path, "data\\map\\%s%s", (const char *)m + 4, "s_NotUseItem.xso");
                yscript_start(path, 0, 0, NULL, 1);
            }
        } else {
            yitem_use(id);
            g_ps->count[id]--;
        }
        *mode = -1;
        return;
    }
    case 2:
        if (++I32(p, 0x434) % 6 == 0) {
            int32_t f = ++I32(p, 0x430);
            if (f >= 16) I32(p, 0x430) = f = 0;
            const float u = xf32((long double)(f % 4) * 64.0), v = xf32((long double)(f / 4) * 64.0);
            uv(p, 0x384, xf32(u * 0.00390625), xf32(v * 0.00390625), xf32((u + 64.0) * 0.00390625), xf32((v + 64.0) * 0.00390625));
        }
        if (!(in.pressed & 0x16000) || moved) return;
        I32(p, 0) = 1;
        play(1);
        fade(p, 0x2c0, 0, GREY, 32.0f);
        fade(p, 0x384, 0, GREY, 32.0f);
        *mode = 2;
        ym_map_free();
        ym_flags_reset();
        return;
    case 3: {
        if ((in.pressed & 0x4000) && !moved) {
            I32(p, 0) = 1;
            play(1);
            fade(p, 0x2c0, 0, GREY, 32.0f);
            fade(p, 0x384, 0, GREY, 32.0f);
            ym_map_free();
            *mode = 2;
            ym_flags_reset();
        }
        const int32_t *t = G.region;
        const int32_t old = *region;
        *region = under(p, 0x440, 6, &in, t[10 * t[10 * old + 4 + in.rep_x] + 7 + in.rep_y]);
        const int32_t r = *region;
        if (old != r) {
            float at[2];
            play(3);
            memcpy(at, &t[10 * r], 8);
            rect(p, 0x848, at[0], at[1], 192.0f, 32.0f);
            for (uint32_t i = 0; i < 21; i++)
                if (G.flag[i]) {
                    const double v = (double)i * 24.0;
                    uv(p, 0x8f4 + CH * i, 0.6875f, xf32(v * 0.001953125), 0.75f, xf32((v + 24.0) * 0.001953125));
                }
            for (uint32_t i = 0; i < 21; i++) uv(p, 0x17bc + CH * i, 0.0f, 0.96875f, 0.015625f, 1.0f);
            for (uint32_t i = 0; i < 21; i++) {
                const int32_t g = G.flag_group[10 * i];
                if (ym_region_open(g) && g == r) uv(p, 0x17bc + CH * i, 0.015625f, 0.96875f, 0.03125f, 1.0f);
            }
        }
        if (!picked(p, 0x440, r, &in) || (uint32_t)r > 5) return;
        if (!ym_region_open(r)) { play(2); return; }
        static const int32_t first[6] = { 0, 2, 1, 3, 4, 17 };
        play(0);
        *dest = first[r];
        place_cursors(p, *dest);
        I32(p, 0) = 4;
        return;
    }
    case 4: {
        if ((in.pressed & 0x4000) && !moved) {
            I32(p, 0) = 3;
            play(1);
            return;
        }
        const int32_t *t = G.flag_group;
        const int32_t old = *dest;
        int32_t d = t[10 * t[10 * old + 2 + in.rep_x] + 5 + in.rep_y];
        *dest = d;
        if (*g_ml.moved)
            for (int32_t i = 0; i < 21; i++)
                if (G.flag[i] && hit(p, 0x8f4 + CH * (uint32_t)i, &in)) {
                    if (t[10 * i] == *region) *dest = d = i;
                    break;
                }
        if (old != d) {
            while (!G.flag[d]) *dest = d = t[10 * t[10 * d + 2 + in.rep_x] + 5 + in.rep_y];
            play(3);
            place_cursors(p, d);
        }
        if (!picked(p, 0x8f4, d, &in)) return;
        if (!G.flag[d]) { play(2); return; }
        *S.place = d;
        ym_wing();
        ym_map_free();
        return;
    }
    case 5:
        if (moved) return;
        I32(p, 0) = 6;
        fade(p, 0xbc, WHITE, 0, 64.0f);
        fade(p, 0x168 + CH * (uint32_t)*sel, WHITE, 0, 64.0f);
        return;
    case 6:
        if (moved) return;
        I32(p, 0) = 0;
        blink(p, 0xbc, 1);
        fades(p, 0x10, 4, 0, 0, 64.0f);
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------- the description bar: texts of 0x20 (the description 0x200) as asked for, + 0x340
 * as last laid out, + 0x600 as shown */
enum { BAR_LINE = 0x2b0, BAR_NAME = 0x330, BAR_ADD = 0x350, BAR_TEXT = 0x370, BAR_LV = 0x5b0 };
static void bar_lay(char *t, uint32_t cap)
{
    if (!strcmp(t + 0x340, t)) return;
    strcpy(t + 0x340, t);
    strcpy(t + 0x600, t);
    str_subst_apply(t + 0x600, cap);
}
static void bar_pic(uint8_t *p, uint32_t ch, uint32_t tex, const char *path, int line)
{
    const char **last = (const char **)(void *)(p + tex + 4);
    IDirect3DBaseTexture9 **t = (IDirect3DBaseTexture9 **)(void *)(p + tex);
    if (*last == path) return;
    *last = path;
    rc_release(*t, 0);
    *t = NULL;
    *t = tex_load(path, 0, line);
    ym_ch(p, ch)->tex = *t;
}
/* YSF_004cbae0 (Ys VI: rm_infobar_item): the bar's item (−1: its box out), the key's shadow for one of the four not yet complete */
void ym_info_item(int32_t item)
{
    uint8_t *p = G.info;
    char *b = (char *)p;
    const uint32_t ink = (uint32_t)I32(p, 0xb98);
    if (item == -1) {
        fade(p, 0xb70, 0xffffffu, 0, 16.0f);
        fade(p, 0xc24, 0xffffffu, 0, 16.0f);
        return;
    }
    const char *it = S.item + 184 * item;
    sprintf(b + BAR_NAME, "%s", it);
    bar_lay(b + BAR_NAME, 0x20);
    rs_channel_text(ym_ch(p, 0), b + BAR_NAME + 0x600, ink);
    if (item < 18) {
        const int32_t lv = g_ps->equip.lv[item];
        if (!lv) b[BAR_ADD] = 0;
        else if (item > 5) sprintf(b + BAR_ADD, *S.lang == 1 ? "Add. DEF +%d" : S.def_jp, lv);
        else sprintf(b + BAR_ADD, *S.lang == 1 ? "Add. STR +%d" : S.str_jp, 2 * lv);
    }
    bar_lay(b + BAR_ADD, 0x20);
    rs_channel_text(ym_ch(p, 0xac), b + BAR_ADD + 0x600, ink);
    sprintf(b + BAR_TEXT, "%s", it + 0x4c);
    bar_lay(b + BAR_TEXT, 0x200);
    const int32_t key = item >= 52 && item <= 55 ? item - 52 : -1;
    if (key >= 0 && *G.key_n > key) {
        sprintf(b + BAR_TEXT, "%s", it + 0x32c);
        bar_lay(b + BAR_TEXT, 0x200);
    }
    rs_channel_text(ym_ch(p, 0x158), b + BAR_TEXT + 0x600, ink);
    bar_pic(p, 0xb70, 0xc1c, S.item_pic[item], 4616);
    fade(p, 0xb70, WHITE, 0, 16.0f);
    if (key >= 0 && *G.key_n <= key) {
        bar_pic(p, 0xc24, 0xcd0, S.key_pic[key], 4666);
        fade(p, 0xc24, WHITE, 0, 16.0f);
    } else fade(p, 0xc24, 0xffffffu, 0, 16.0f);
}
static void bar_clear(char *b)
{
    b[BAR_LINE] = b[BAR_NAME] = b[BAR_ADD] = b[BAR_TEXT] = b[0x570] = b[BAR_LV] = b[0x5d0] = 0;
}
static void bar_level(char *b, int32_t item)
{
    if ((uint32_t)item > 17) return;
    const int32_t lv = g_ps->equip.lv[item];
    if (lv == 2) sprintf(b + BAR_LV, "Max");
    else sprintf(b + BAR_LV, "Lv%d", lv + 1);
}
/* YSF_004cb770: the bar by the menu's page: a tab's line, the equipment's slot, the item */
void ym_info_step(int32_t slot, int32_t mode, int32_t tab, int32_t item)
{
    uint8_t *p = G.info;
    char *b = (char *)p;
    step(p, 0xb70, 1);
    step(p, 0xc24, 1);
    step(p, 0x204, 1);
    bar_clear(b);
    const int en = *S.lang == 1;
    int32_t id = -1;
    if (mode == 1) {
        sprintf(b + BAR_LINE, "%s", (en ? S.equip_en : S.equip_jp)[slot]);
        id = G.equip_slot[10 * slot];
        if (g_ps->count[id] < 0) id = -1;
    } else if (mode == 10) {
        if (en) sprintf(b + BAR_LINE, "Delete this data?");
        else sprintf(b + BAR_LINE, "%s", S.del_jp);   /* retail: the text as the format (no % in it) */
    } else if ((uint32_t)mode <= 18) {
        sprintf(b + BAR_LINE, "%s", (en ? S.tab_en : S.tab_jp)[tab]);
        if ((mode == 2 || mode == 3) && item != -1 && g_ps->count[item] >= 0) id = item;
    }
    bar_level(b, id);
    ym_info_item(id);
}
/* YSF_004cb9c0: the shop's: the forge's piece, the goods' */
void ysh_info_step(int32_t item, int32_t mode, int32_t up)
{
    uint8_t *p = G.info;
    char *b = (char *)p;
    step(p, 0xb70, 1);
    step(p, 0xc24, 1);
    bar_clear(b);
    int32_t id = -1;
    if (mode >= 1 && mode <= 3) id = up;                   /* 0x4cba26: an empty line (0x555baa) */
    else if ((mode == 4 || mode == 5) && item != -1 && g_ps->count[item] >= 0) {
        id = item;
        bar_level(b, id);
    }
    ym_info_item(id);
}

/* ---------------------------------------------------------------- the saves */
static void saves_name(char *buf, int32_t row) { sprintf(buf, "ysf_%02d.nacci", row + 8 * I32(G.saves, 0xc1c)); }
static void saves_pick(uint8_t *p, int32_t row)
{
    I32(p, 0) = 2;
    play(0);
    ym_saves_tint(0, 1);
    blink(p, 0xb0, 0);
    colors(p, 0x6bc + CH * (uint32_t)row, 1, WHITE);
}
/* YSF_004ce2c0: the slots: a save, a load, the title's load; eight pages of eight */
void ym_saves_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.saves;
    char name[260];
    if (*mode != 4 && *mode != 6 && *mode != 8) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x4, 2) | step(p, 0x15c, 8) | step(p, 0x6bc, 8);
    int32_t *page = &I32(p, 0xc1c), *row = &I32(p, 0xc20);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 4 && *mode != 6 && *mode != 8) return;
        break;
    case 1: {
        if (in.pressed & 0x4000) {
            play(1);
            if (*mode == 4 || *mode == 8) *mode = -1;
            else {
                *mode = 0;
                ym_saves_reset(0);
            }
            return;
        }
        const int32_t old = *row, old_page = *page;
        *row = (old + in.rep_y + 8) % 8;
        if (old == *row) *page = (old_page + in.rep_x + 8) % 8;
        *row = under(p, 0x6bc, 8, &in, *row);
        if (in.pressed & 0x10000)
            for (int32_t i = 0; i < 8; i++)
                if (hit(p, 0x15c + CH * (uint32_t)i, &in)) { *page = i; break; }
        if (in.wheel) {
            *row = (*row - (in.wheel < 0 ? -1 : 1) + 8) % 8;
            ym_warp(552, 44 * *row + 122);
        }
        if (old_page != *page) {
            play(3);
            for (int32_t i = 0; i < 8; i++) {
                ysaveinfo *s = &G.save[i];
                saves_name(name, i);
                s->status = ysv_info(name, (uint8_t *)s);
                strcpy(s->place, s->raw);
                str_subst_apply(s->place, 0x30);
            }
            const int32_t a = 48 * *page, b = 48 * old_page;
            uv(p, 0x15c + CH * (uint32_t)*page, xf32(a * 0.001953125), 0.875f, xf32((a + 48) * 0.001953125), 0.9375f);
            uv(p, 0x15c + CH * (uint32_t)old_page, xf32(b * 0.001953125), 0.9375f, xf32((b + 48) * 0.001953125), 1.0f);
        }
        const int32_t n = *row;
        if (old != n) {
            play(3);
            rect(p, 0xb0, 88.0f, (float)(44 * n + 82), 464.0f, 40.0f);
        }
        if (!picked(p, 0x6bc, n, &in)) return;
        const int good = G.save[n].status == 1;
        if (*mode == 4) {
            saves_pick(p, n);
            if (good) *mode = 5;
            else {
                saves_name(name, n);
                *g_ml.save_slot = (uint8_t)(n + 8 * *page);
                ysv_save(name);
            }
        } else if (*mode == 6 || *mode == 8) {
            if (!good) { play(2); return; }
            saves_pick(p, n);
            ++*mode;
        }
        return;
    }
    case 2:
        if (!moved) I32(p, 0) = 3;
        return;
    case 3:
        if ((*mode != 4 && *mode != 6 && *mode != 8) || moved) return;
        ym_saves_reset(0);
        break;
    default:
        return;
    }
    I32(p, 0) = 1;
    ym_saves_tint(1, 1);
}

/* ---------------------------------------------------------------- the settings (Ys VI: gmpanel.c's status panel) */
static void slider_knob(rm_slider *s)
{
    const int32_t dx = crt_ftol((long double)(118 * s->value) / (long double)s->max);
    rs_channel_rect(&s->knob, (float)(s->x + dx), (float)s->y, 10.0f, 32.0f, 2, 0);
}
static void voice_vol(int32_t v)
{
    if (!*S.ds) return;
    *S.vol_voice = v;
    yogg_volume(g_yaudio.streams[2]);
}
/* YSF_004d0d60 (Ys VI: rm_slider_update) */
void ym_slider_step(rm_slider *s, ginput in, int32_t *mode)
{
    const int on = *mode == s->id;
    if (!on) memset(&in, 0, sizeof in);
    rs_channel_uv(&s->knob, on ? 0.01953125f : 0.0f, 0.375f, on ? 0.0390625f : 0.01953125f, 0.4375f);
    rs_channel_uv(&s->bar, on ? 0.75f : 0.5f, 0.4375f, on ? 1.0f : 0.75f, 0.5f);
    if (in.pressed & 0x4000) {
        *mode = 11;
        play(1);
        return;
    }
    const int32_t old = s->value;
    if (!(in.held & 0x10000)) s->drag = 0;
    else if (rs_channel_hit(&s->knob, in.cur_x - 16, in.cur_y - 16)) {
        s->drag = 1;
        s->grab = xf32((long double)s->knob.x - (long double)in.cur_x);
    }
    if (s->drag && *g_ml.moved)
        s->value = crt_ftol(((long double)s->grab + (long double)in.cur_x - (long double)s->x) * (long double)s->max / 118.0);
    if (!(in.held & 0x1000) && !*S.mouse) {
        if (in.dir & 2) s->value += s->max / -128;
        if (in.dir & 4) s->value += s->max / 128;
    }
    if (s->value < 0) s->value = 0;
    if (s->max < s->value) s->value = s->max;
    if (old == s->value) return;
    slider_knob(s);
    if (s->id == 12) yvol_music(s->value);
    if (s->id == 13) yvol_banks(s->value);
    if (s->id == 14) voice_vol(s->value);
}
/* YSF_004d1000 (Ys VI: rm_slider_default): half */
void ym_slider_default(rm_slider *s)
{
    if (s->id >= 12 && s->id <= 14) {
        const int32_t v = crt_ftol(yfloor(xf32((long double)s->max * (double)0.1f * 5.0)));
        s->value = v;
        if (s->id == 12) yvol_music(v);
        else if (s->id == 13) yvol_banks(v);
        else voice_vol(v);
    }
    slider_knob(s);
}
/* YSF_004d1a70: the four switches' marks */
void ym_marks_uv(void)
{
    for (uint32_t i = 0; i < 4; i++) {
        const int32_t u = S.opt[i] ? 0 : 32;
        uv(G.config, 0xa1c + CH * i, xf32(u * 0.001953125), 0.75f, xf32((u + 32) * 0.001953125), 0.8125f);
    }
}
static void config_cursor(uint8_t *p)
{
    const int32_t sel = I32(p, 4);
    const rchannel *r = ym_ch(p, 0xb4 + CH * (uint32_t)sel);
    if (sel == 7) rect(p, 0x818, r->x, r->y, 112.0f, r->h);
    else if (sel == 8) rect(p, 0x818, xf32((long double)r->x + 32.0), r->y, xf32((long double)r->w - 64.0), r->h);
    else rect_as(p, 0x818, r);
}
static void run_stop(void)                                 /* the player's own running ended */
{
    uint8_t *a = *S.player;
    if (a) I32(a, 0x994) = I32(a, 0x6e4) = I32(a, 0x6dc) = 0;
    *S.auto_run = 0;
}
/* the music's set: 0, 1, 2, and (retail counts it 4) a fourth when its files are there */
static void next_pack(void)
{
    const int32_t n = ++*S.bgm_pack;
    if (n > 2) {
        void *f = n == 3 ? g_yms_calls.fopen("release\\music\\Y3BG01c.ogg", "r") : NULL;
        if (f) {
            g_yms_calls.fclose(f);
            ++*S.bgm_pack;
        } else *S.bgm_pack = 0;
    }
    const int32_t now = *S.bgm_now;
    ybgm_stop(0);
    ybgm_play(now, 1);
}
/* YSF_004d1b20: the settings: three sliders, four switches, the defaults, the music's set, two questions */
void ym_config_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.config;
    rm_slider *sl = (rm_slider *)(void *)(p + 0xcd0);
    for (int i = 0; i < 3; i++) ym_slider_step(&sl[i], in, mode);
    rm_pick_update((mi_picker *)(void *)(p + 0x112c), in, mode);
    rm_pick_update((mi_picker *)(void *)(p + 0x13f0), in, mode);
    if (*mode != 11 && *mode != 17) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x8, 1) | step(p, 0x8c4, 2) | step(p, 0x818, 1) | step(p, 0xb4, 11) | step(p, 0xa1c, 4);
    int32_t *sel = &I32(p, 4);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 11 && *mode != 17) return;
        I32(p, 0) = 1;
        fades(p, 0xb4, 11, WHITE, 0, 16.0f);
        fades(p, 0xa1c, 4, WHITE, 0, 16.0f);
        I32(p, 0xccc) = *mode;
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            play(1);
            if (*mode == 17) *mode = -1;
            else {
                *mode = 0;
                ym_config_reset();
            }
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0xb4, 11, &in, (old + in.rep_y + 11) % 11);
        const int32_t n = *sel;
        if (old != n) {
            play(3);
            config_cursor(p);
        }
        if (!picked(p, 0xb4, n, &in)) return;
        if (n >= 0 && n <= 2) *mode = 12 + n;
        else if (n == 9 || n == 10) *mode = 6 + n;
        play(0);
        if (n >= 3 && n <= 6) {
            S.opt[n - 3] ^= 1;
            if (n == 3) *S.digital = S.opt[0];
            if (n == 4 || (n == 6 && !S.opt[3])) run_stop();
            ym_marks_uv();
            return;
        }
        if (n == 8) next_pack();
        if (n == 7) {
            for (int i = 0; i < 3; i++) ym_slider_default(&sl[i]);
            S.opt[0] = *S.digital = 0;
            S.opt[1] = 1;
            S.opt[2] = S.opt[3] = 0;
            run_stop();
            ym_marks_uv();
            return;
        }
        I32(p, 0) = 2;
        fades(p, 0xb4, 11, 0xff808080u, 0, 32.0f);
        fade(p, 0xb4 + CH * (uint32_t)n, WHITE, GREY, 32.0f);
        return;
    }
    case 2: {
        if (moved) return;
        const uint32_t c = 0xb4 + CH * (uint32_t)*sel;
        const int32_t u = S.row_uv[2 * *sel + 0], v = S.row_uv[2 * *sel + 1];
        I32(p, 0) = 3;
        fade(p, c, WHITE, 0, 16.0f);
        uv(p, c, xf32((u + 256) * 0.001953125), xf32(v * 0.001953125), xf32((u + 512) * 0.001953125), xf32((v + 32) * 0.001953125));
        return;
    }
    case 3:
        if (*mode != 11 && *mode != 17) return;
        ym_config_reset();
        colors(p, 0xb4, 11, WHITE);
        colors(p, 0xa1c, 4, WHITE);
        *mode = I32(p, 0xccc);
        return;
    default:
        return;
    }
}

/* ---------------------------------------------------------------- the extras */
/* YSF_004d31b0: the extras' first page: the pictures, the other pictures, the help */
void ym_extra_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.extra;
    if (*mode != 18) memset(&in, 0, sizeof in);
    const int moved = step(p, 0xc, 4);
    int32_t *sel = &I32(p, 4);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 18) return;
        I32(p, 0) = 1;
        fades(p, 0xc, 3, WHITE, 0, 16.0f);
        I32(p, 0x2bc) = *mode;
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            play(1);
            *mode = 0;
            ym_extra_reset();
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0xc, 3, &in, (old + in.rep_y + 3) % 3);
        const int32_t n = *sel;
        if (old != n) {
            play(3);
            rect_as(p, 0x210, ym_ch(p, 0xc + CH * (uint32_t)n));
        }
        if (!picked(p, 0xc, n, &in)) return;
        if (n == 0 || n == 1) {
            *mode = 19;
            p[8] = (uint8_t)n;
            ym_pics_open();
        } else if (n == 2) *mode = 22;
        else return;
        play(0);
        I32(p, 0) = 2;
        fades(p, 0xc, 3, 0, 0, 32.0f);
        return;
    }
    case 2:
        if (!moved) I32(p, 0) = 3;
        return;
    case 3:
        if (*mode != 18) return;
        ym_extra_reset();
        colors(p, 0xc, 3, WHITE);
        *mode = I32(p, 0x2bc);
        return;
    default:
        return;
    }
}
/* YSF_004d38f0: the pictures' bar: the chapter before, the list, the next */
void ym_extra2_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.extra2;
    if (*mode != 19) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x8, 4);
    int32_t *sel = &I32(p, 4);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 19) return;
        I32(p, 0) = 1;
        fades(p, 0x8, 3, WHITE, 0, 16.0f);
        I32(p, 0x2b8) = *mode;
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            play(1);
            *mode = 18;
            ym_extra2_reset();
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0x8, 3, &in, (old + in.rep_x + 3) % 3);
        const int32_t n = *sel;
        if (old != n) {
            static const float u[4] = { 0.0f, 0.3333f, 0.6666f, 1.0f };
            play(3);
            for (int32_t i = 0; i < 3; i++) uv(p, 0x8 + CH * (uint32_t)i, u[i], n == i ? 0.5f : 0.0f, u[i + 1], n == i ? 1.0f : 0.5f);
            rect_as(p, 0x20c, ym_ch(p, 0x8 + CH * (uint32_t)n));
        }
        if (!picked(p, 0x8, n, &in)) return;
        if (n == 0 || n == 2) {
            play(0);
            ym_pics_chapter(n - 1);
        } else if (n == 1) {
            *mode = 20;
            play(0);
            I32(p, 0) = 2;
            fades(p, 0x8, 3, 0xff808080u, 0, 32.0f);
        }
        return;
    }
    case 2:
        if (!moved) I32(p, 0) = 3;
        return;
    case 3:
        if (*mode != 19) return;
        ym_extra2_reset();
        colors(p, 0x8, 3, WHITE);
        *mode = I32(p, 0x2b8);
        return;
    default:
        return;
    }
}
/* YSF_004d3e00: the pictures' list set up where its table was left */
void ym_pics_open(void)
{
    uint8_t *p = G.pics;
    const uint32_t k = G.extra[8] ? 0x14 : 0xc;
    I32(p, 4) = I32(p, k);
    I32(p, 8) = I32(p, k + 4);
    ym_pics_reset();
}
static int32_t pics_n(void) { return (G.extra[8] ? G.pic_n2 : G.pic_n)[I32(G.pics, 8)]; }
/* the chapter's sheet, its 32 names (a picture seen: the lit half) */
void ym_pics_sheet(int line)
{
    uint8_t *p = G.pics;
    IDirect3DBaseTexture9 **t = (IDirect3DBaseTexture9 **)(void *)(p + 0x184c);
    if (*t) rc_release(*t, 0);
    *t = tex_load(S.pic_tex[(G.extra[8] != 0) + I32(p, 8)], 2, line);
    for (int32_t i = 0; i < 32; i++) {
        const uint32_t c = 0xc8 + CH * (uint32_t)i;
        ym_ch(p, c)->tex = *t;
        const uint8_t *r = ym_pic_rec(i);
        const int32_t u = S.pic_uv[2 * i + 0], v = S.pic_uv[2 * i + 1] + (r && *r ? 256 : 0);
        uv(p, c, xf32(u * 0.001953125), xf32(v * 0.001953125), xf32((u + 126) * 0.001953125), xf32((v + 32) * 0.001953125));
    }
}
static void pics_cursors(uint8_t *p)
{
    const rchannel *c = ym_ch(p, 0xc8 + CH * (uint32_t)I32(p, 4));
    rect_as(p, 0x16f4, c);
    rect_as(p, 0x17a0, c);
}
/* YSF_004d48c0: d chapters on */
void ym_pics_chapter(int32_t d)
{
    uint8_t *p = G.pics;
    const int32_t n = G.extra[8] ? 3 : 1;
    I32(p, 8) = (d + n + I32(p, 8)) % n;
    ym_pics_sheet(9494);
    if (I32(p, 4) < pics_n()) return;
    I32(p, 4) = pics_n() - 1;
    pics_cursors(p);
}
/* YSF_004d4bd0: d pictures on, over the chapter's ends */
void ym_pics_move(int32_t d)
{
    uint8_t *p = G.pics;
    const int32_t n = G.extra[8] ? 3 : 1;
    I32(p, 4) += d;
    if (I32(p, 4) < 0) {
        I32(p, 8) = (n - 1 + I32(p, 8)) % n;
        ym_pics_sheet(9553);
        I32(p, 4) = pics_n() - 1;
    } else if (I32(p, 4) >= pics_n()) {
        I32(p, 8) = (n + I32(p, 8) + 1) % n;
        ym_pics_sheet(9600);
        I32(p, 4) = 0;
    } else return;
    pics_cursors(p);
}

/* YSF_004d4380: a chapter's pictures, columns of eight */
void ym_pics_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.pics;
    if (*mode != 20) memset(&in, 0, sizeof in);
    const int moved = step(p, 0x1c, 1) | step(p, 0x16f4, 2) | step(p, 0xc8, 32);
    int32_t *sel = &I32(p, 4);
    switch (I32(p, 0)) {
    case 0:
        if (*mode != 20) return;
        fade(p, 0x1c, WHITE, 0, 16.0f);
        I32(p, 0) = 1;
        fades(p, 0xc8, 32, WHITE, 0, 16.0f);
        I32(p, 0x1850) = *mode;
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            play(1);
            *mode = 19;
            ym_pics_reset();
            return;
        }
        const int32_t old = *sel, count = pics_n();
        int32_t n = old;
        if (in.rep_y > 0 && old == count - 1) n = old - old % 8;
        else if (in.rep_y > 0 && old % 8 == 7) n = old - 7;
        else if (in.rep_y < 0 && old % 8 == 0) n = old + 7 >= count ? count - 1 : old + 7;
        else if (in.rep_y) n = (in.rep_y + old + count) % count;
        if (in.rep_x) {
            const int32_t to = n + 8 * in.rep_x;
            if (in.rep_x > 0) n = to >= count ? n % 8 : to;
            else if (to >= 0) n = to;
            else for (n += 32; n >= count;) n -= 8;
        }
        *sel = n = under(p, 0xc8, count, &in, n);
        if (old != n) {
            const uint8_t *seen = ym_pic_rec(n);
            play(3);
            colors(p, 0x16f4, 1, seen && *seen ? WHITE : 0x60ffffffu);
            pics_cursors(p);
        }
        if (!picked(p, 0xc8, n, &in)) return;
        *mode = 21;
        play(0);
        I32(p, 0) = 2;
        fades(p, 0xc8, 32, 0xff808080u, 0, 32.0f);
        fade(p, 0xc8 + CH * (uint32_t)n, WHITE, GREY, 32.0f);
        return;
    }
    case 2:
        if (!moved) I32(p, 0) = 3;
        return;
    case 3:
        if (*mode != 20) return;
        ym_pics_reset();
        colors(p, 0x1c, 1, WHITE);
        colors(p, 0xc8, 32, WHITE);
        *mode = I32(p, 0x1850);
        return;
    default:
        return;
    }
}
/* YSF_004d5430: the page's four pictures freed */
void ym_book_free(void)
{
    static const uint16_t at[4] = { 0x968, 0x96c, 0x970, 0x974 };
    for (int i = 0; i < 4; i++) {
        IDirect3DBaseTexture9 **t = (IDirect3DBaseTexture9 **)(void *)(G.book + at[i]);
        rc_release(*t, 0);
        *t = NULL;
    }
}

static void book_pic(uint8_t *p, uint32_t slot, uint32_t ch, const char *path, int line)
{
    IDirect3DBaseTexture9 **t = (IDirect3DBaseTexture9 **)(void *)(p + slot);
    if (*t) {
        rc_release(*t, 0);
        *t = NULL;
    }
    *t = tex_load(path, 0, line);
    ym_ch(p, ch)->tex = *t;
    fade(p, ch, WHITE, 0, 24.0f);
}
/* an enemy's six values: an actor made for it and its stats read; the pool full: the curves alone */
static void book_stats(char *v, uint32_t rec)
{
    float hp, str, def, exp, gold;
    const uint8_t *r = (const uint8_t *)*g_gai.recs + 0x108u * (rec > 0x53 ? rec - 0x52 : rec);
    const uint32_t lv = *(const uint32_t *)(const void *)(r + 0xe8);
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0);
    gplayer *a = o ? actor_new(o) : NULL;
    if (a) {
        enemy_stats(a, rec, 0);
        hp = a->stats.max_hp;
        str = a->stats.str;
        def = a->stats.def;
        exp = a->stats.exp;
        gold = xf32((long double)a->stats.gold);
        actor_kill((gobj *)a);
    } else {
        float s[5];
        enemy_sheet(r, s);
        hp = s[0], str = s[1], def = s[2], exp = s[3], gold = s[4];
    }
    const float level = xf32(fild_u32(lv));
    snprintf(v, 0x100, "%3d", (int)crt_ftol(hp));
    snprintf(v + 0x100, 0x100, "%3d", (int)crt_ftol(str));
    snprintf(v + 0x200, 0x100, "%4d", (int)crt_ftol(exp));
    snprintf(v + 0x300, 0x100, "%2d", (int)crt_ftol(level));
    snprintf(v + 0x400, 0x100, "%3d", (int)crt_ftol(def));
    snprintf(v + 0x500, 0x100, "%4d", (int)crt_ftol(gold));
}
/* YSF_004d6690: a page's texts and pictures: two half pages (an enemy's with its values), or one page whose picture has a caption's sheet */
void ym_book_fill(void)
{
    uint8_t *p = G.book;
    const int swap = G.extra[8] != 0;
    const int32_t dy = swap ? 24 : -24, pic = I32(G.pics, 4), odd = pic % 2;
    for (uint32_t i = 0; i < 2; i++) {
        rect(p, 0x408 + 0x158 * i, (float)(80 + 264 * (int)i), (float)(198 + dy), 32.0f, 32.0f);
        rect(p, 0x4b4 + 0x158 * i, (float)(80 + 264 * (int)i), (float)(293 + dy), 32.0f, 32.0f);
    }
    int32_t at = (I32(G.pics, 8) ? ym_pic_first() : 0) + pic - odd;
    I32(p, 0x2580) = at;
    const ypic *t = swap ? G.pic2 : G.pic;
    const int one = *(const char *)(uintptr_t)(uint32_t)t[at][2] != 0;
    if (one) I32(p, 0x2580) = at += odd;
    p[0x257c] = (uint8_t)one;
    if (one) {
        const char *k = (const char *)*g_dl.kinds + 512 * t[at][0];
        rs_channel_tex_id(ym_ch(p, 0), 43);
        strcpy((char *)p + 0x978, k + 0x78);
        rs_channel_text(ym_ch(p, 0x810), (char *)p + 0x978, 0xffc0c0c0u);
        strcpy((char *)p + 0xb78, k + 0x178);
        rs_channel_text(ym_ch(p, 0x8bc), (char *)p + 0xb78, 0xffc0c0c0u);
        book_pic(p, 0x974, 0x764, (const char *)(uintptr_t)(uint32_t)t[at][2], 10438);
        book_pic(p, 0x970, 0x6b8, (const char *)(uintptr_t)(uint32_t)t[at][1], 10453);
        for (int i = 0; i < 6; i++) memcpy(p + 0x1978 + 0x100 * i, "\x3f\x3f\x3f", 4);   /* ??? */
        return;
    }
    rs_channel_tex_id(ym_ch(p, 0), swap ? 42 : 44);
    for (uint32_t i = 0; i < 2; i++) {
        const uint32_t kind = (uint32_t)t[at + (int32_t)i][0];
        const char *k = (const char *)*g_dl.kinds + 512 * kind;
        char *s = (char *)p + 0x978 + 0x400 * i, *v = (char *)p + 0x1978 + 0x600 * i;
        strcpy(s, k + 0x78);
        rs_channel_text(ym_ch(p, 0x408 + 0x158 * i), s, 0xffc0c0c0u);
        strcpy(s + 0x200, k + 0x178);
        rs_channel_text(ym_ch(p, 0x4b4 + 0x158 * i), s + 0x200, 0xffc0c0c0u);
        book_pic(p, 0x968 + 4 * i, 0x2b0 + CH * i, (const char *)(uintptr_t)(uint32_t)t[at + (int32_t)i][1], 10343);
        if ((kind < 14 || kind > 83) && kind - 166u > 10)
            for (int j = 0; j < 6; j++) memcpy(v + 0x100 * j, "---", 4);
        else book_stats(v, *(const uint32_t *)(const void *)(k + 0x60) - 14u);
    }
}

/* YSF_004d6290: a picture's page: the one before, the next (two at a time where a leaf shows two) */
void ym_book_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.book;
    if (*mode != 21) memset(&in, 0, sizeof in);
    const int moved = step(p, 0, 4);
    int32_t *state = &I32(p, -8), *sel = &I32(p, -4);
    switch (*state) {
    case 0:
        if (*mode != 21) return;
        fade(p, 0, WHITE, 0, 16.0f);
        *state = 1;
        fades(p, 0xac, 2, WHITE, 0, 16.0f);
        I32(p, 0x2578) = *mode;
        ym_book_fill();
        return;
    case 1: {
        if (in.pressed & 0x4000) {
            play(1);
            *mode = 20;
            ym_book_reset();
            return;
        }
        const int32_t old = *sel;
        *sel = under(p, 0xac, 2, &in, (old + in.rep_x + 2) % 2);
        const int32_t n = *sel;
        if (old != n) {
            play(3);
            uv(p, 0xac, 0.0f, n == 0 ? 0.5f : 0.0f, 0.3333f, n == 0 ? 1.0f : 0.5f);
            uv(p, 0x158, 0.6666f, n == 1 ? 0.5f : 0.0f, 1.0f, n == 1 ? 1.0f : 0.5f);
            rect_as(p, 0x204, ym_ch(p, 0xac + CH * (uint32_t)n));
        }
        if (!picked(p, 0xac, n, &in)) return;
        int32_t d = 2;
        const int32_t pic = I32(G.pics, 4), odd = (pic + 2) % 2;
        if (p[0x257c]) d = 1;
        else if (n == 1) {
            const int32_t first = I32(G.pics, 8) ? ym_pic_first() : 0;
            if (odd) {
                const int32_t k = first + pic + 2 - odd;
                I32(p, 0x2580) = k;
                if ((G.extra[8] ? G.pic2 : G.pic)[k][2] != S.no_text) d = 1;
            }
        }
        if (n == 0) ym_pics_move(-d);
        else if (n == 1) ym_pics_move(d);
        play(0);
        ym_book_fill();
        return;
    }
    case 2:
        if (!moved) *state = 3;
        return;
    case 3:
        if (*mode != 21) return;
        ym_book_reset();
        colors(p, 0, 1, WHITE);
        colors(p, 0xac, 2, WHITE);
        *mode = I32(p, 0x2578);
        return;
    default:
        return;
    }
}
/* YSF_004d7a10: the help's twelve pages */
void ym_help_step(ginput in, int32_t *mode)
{
    uint8_t *p = G.help;
    if (*mode != 22) memset(&in, 0, sizeof in);
    step(p, 0x4, 24);
    step(p, 0x1024, 3);
    int32_t *state = &I32(p, -8), *sel = &I32(p, -4);
    if (*state == 0) {
        if (*mode != 22) return;
        fade(p, 0x10d0, WHITE, 0, 16.0f);
        *state = 1;
        fade(p, 0x117c, WHITE, 0, 16.0f);
        I32(p, 0x122c) = *mode;
        ym_help_load();
        return;
    }
    if (*state != 1) return;
    if (in.pressed & 0x4000) {
        play(1);
        *mode = 18;
        ym_help_reset();
        return;
    }
    const int32_t old = *sel;
    *sel = under(p, 0x4, 12, &in, (old + in.rep_x + 12) % 12);
    const int32_t n = *sel;
    if (old != n) {
        play(3);
        rect_as(p, 0x1024, ym_ch(p, 0x4 + CH * (uint32_t)n));
    }
    if (I32(p, 0) == n || !picked(p, 0x4, n, &in)) return;
    play(0);
    I32(p, 0) = n;
    fades(p, 0x4, 12, 0xff808080u, 0, 16.0f);
    fade(p, 0x4 + CH * (uint32_t)n, WHITE, 0, 16.0f);
    for (uint32_t i = 0; i < 12; i++) fade(p, 0x814 + CH * i, G.help_seen[i] ? 0xff808080u : 0, 0, 16.0f);
    fade(p, 0x814 + CH * (uint32_t)n, G.help_seen[n] ? WHITE : 0, 0, 16.0f);
    ym_help_load();
}

/* ---------------------------------------------------------------- the menu */
static void ask_rect(float *r, const uint8_t *p, const int32_t *rows)
{
    const int32_t *t = rows + 2 * ym_i32(p, 4);
    r[0] = (float)(t[0] + ym_i32(p, 8) - 7);
    r[1] = (float)(t[1] + ym_i32(p, 0xc) - 3);
    r[2] = 70.0f;
    r[3] = 22.0f;
}
/* YSF_004c3f80 (Ys VI: rm_menu_step 0x49bd50): every page with this poll's input, the light to the open one's cursor; closed: the
 * worn set's bonus, 0 */
int32_t ym_step(wg_main2 *w)
{
    ginput in = ((const ginput *)G.in_slots)[*G.in_idx];
    int32_t *mode = &w->state;
    if (w->steps < 2) {
        memset(&in, 0, sizeof in);
        w->steps++;
    }
    if (*S.wheel_wait > 0) {
        --*S.wheel_wait;
        in.wheel = 0;
    } else if (in.wheel) *S.wheel_wait = 3;
    if (!G.top[0xac]) memset(&in, 0, sizeof in);
    float r[4], anchor[4] = { 88.0f, 0, 464.0f, 40.0f };
    ym_tabs_step(in, mode);
    ym_equip_step(in, mode);
    ym_items_step(in, mode);
    const int32_t item = G.item_slot[9 * ym_i32(G.items, 4)];
    ym_flags_step(in, mode, ym_items_rect(r), item);
    ym_info_step(ym_i32(G.equip, 4), *mode, ym_i32(G.tabs, 0xc), G.item_slot[9 * ym_i32(G.items, 4)]);
    ym_saves_step(in, mode);
    char name[260];
    const int32_t row = ym_i32(G.saves, 0xc20), slot = (uint8_t)(row + 8 * ym_i32(G.saves, 0xc1c));
    saves_name(name, row);
    anchor[1] = (float)(44 * row + 82);
    rm_panel3a_update((ml_panel *)(void *)G.ask_a, in, mode, anchor, name, slot);
    rm_panel3b_update((ml_panel *)(void *)G.ask_b, in, mode, anchor, name, slot);
    rm_panel2_update((ml_panel *)(void *)G.ask_c, in, mode, anchor, name);
    ym_config_step(in, mode);
    ym_extra_step(in, mode);
    ym_extra2_step(in, mode);
    ym_pics_step(in, mode);
    ym_book_step(in, mode);
    ym_help_step(in, mode);

    float t[12][4];
    const int32_t *tab = &G.tab_def[4 * ym_i32(G.tabs, 0xc)];
    t[0][0] = (float)tab[2]; t[0][1] = (float)tab[3]; t[0][2] = 96.0f; t[0][3] = 32.0f;
    ym_equip_rect(t[1]);
    ym_items_rect(t[2]);
    const int32_t *f = S.flag_rows + 2 * ym_i32(G.flags, 4);
    t[3][0] = (float)(f[0] + ym_i32(G.flags, 8) - 3); t[3][1] = (float)(f[1] + ym_i32(G.flags, 0xc) - 3); t[3][2] = 70.0f; t[3][3] = 22.0f;
    anchor[1] = (float)(44 * ym_i32(G.saves, 0xc20) + 82);
    ask_rect(t[4], G.ask_a, S.ask_rows);
    ask_rect(t[5], G.ask_b, S.ask_rows);
    ask_rect(t[6], G.ask_c, S.ask_c_rows);
    const rm_slider *sl = (const rm_slider *)(const void *)(G.config + 0xcd0);
    for (int i = 0; i < 3; i++) {
        memcpy(t[7 + i], &sl[i].knob, 16);
        t[7 + i][0] = xf32((long double)sl[i].knob.x + 10.0);
    }
    for (int i = 0; i < 2; i++) {
        const mi_picker *k = (const mi_picker *)(const void *)(G.config + 0x112c + 0x2c4 * i);
        memcpy(t[10 + i], &k->opt[k->choice], 16);
        t[10 + i][1] = xf32((long double)k->opt[k->choice].y + 2.0);
    }
#define AT(o, first, sel) ((const float *)(const void *)((o) + (first) + CH * (uint32_t)(sel)))
    const float *cfg = AT(G.config, 0xb4, ym_i32(G.config, 4));
    const float *src[23] = { t[0], t[1], t[2], t[3], anchor, t[5], anchor, t[4], anchor, t[4], t[6], cfg, t[7], t[8], t[9], t[10], t[11], cfg,
                             AT(G.extra, 0xc, ym_i32(G.extra, 4)), AT(G.extra2, 0x8, ym_i32(G.extra2, 4)), AT(G.pics, 0xc8, ym_i32(G.pics, 4)),
                             AT(G.book, 0xac, ym_i32(G.book - 4, 0)), AT(G.help, 0x4, ym_i32(G.help - 4, 0)) };
#undef AT
    rm_menu_frame(G.top - 8, &I32(G.top, -8), *mode, src);
    if (*mode != -1) return 1;
    const int32_t k = g_ps->sword;
    g_ps->unk_137c = k >= 1 && k <= 5 && g_ps->armor == 12 + k && g_ps->shield == 6 + k ? k : 0;
    *S.hold_a = *S.hold_b = 0;
    ypause_toggle(-1);
    w->base[0x11] |= 2;
    I32(w, 0xa0) &= ~0x80;
    return 0;
}
/* the light's 20 rectangles as retail's stack has them (the saves' in EAX), by the menu's state */
void ym_shade(const float *saves, int32_t mode, const float *const *a)
{
    const float *src[23] = { a[0], a[1], a[2], a[3], saves, a[5], saves, a[4], saves, a[4], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[7],
                             a[13], a[14], a[15], a[16], a[17] };
    rm_menu_frame(G.top - 8, &I32(G.top, -8), mode, src);
}
