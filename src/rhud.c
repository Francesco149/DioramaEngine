/* rhud.c — the field HUD's overlay. See rhud.h. x87: retail's operand order. */
#include <stdio.h>
#include <string.h>
#include "rhud.h"
#include "rsprite.h"
#include "rstate.h"
#include "rmesh.h"
#include "rmenu.h"
#include "pstats.h"

static int32_t s_hidden_a, s_hidden_b, s_ta_on, s_ta_hold, s_ta_stage;
static uint32_t s_color, s_ta_now, s_ta_split, s_ta_records[3 * 54];
static uint8_t s_ta_unset;
static IDirect3DBaseTexture9 *s_tex, *s_icons[90];
static rbmfont s_timer_font;
rhud_refs g_hud = { &s_hidden_a, &s_hidden_b, &s_color, &s_tex, s_icons, &s_ta_on, &s_ta_hold, &s_ta_unset,
                    &s_ta_now, &s_ta_split, &s_ta_stage, s_ta_records, &s_timer_font };

/* FUN_00444040: a timer-font text (the bitmap font 0x57cba8 on screen) */
void hud_text(const char *s, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, float *size, float scale)
{
    rf_draw(s, anchor_x, anchor_y, x, y, color, g_hud.timer_font, size, 1, scale);
}

/* FUN_00444090: a time — frames (×1000 / 60) or milliseconds — as hh:mm:ss:mmm, or mm:ss:mmm moved right
 * by 34 × scale when under an hour; returns the x it drew at */
float hud_time(uint32_t t, float x, float y, float scale, int32_t frames)
{
    char buf[32];
    uint64_t v = frames ? (uint64_t)t * 1000u / 60u : t;
    uint32_t ms = (uint32_t)(v % 1000u);
    v /= 1000u;
    uint32_t sec = (uint32_t)(v % 60u);
    v /= 60u;
    uint32_t min = (uint32_t)(v % 60u), hours = (uint32_t)(v / 60u);
    if (hours) snprintf(buf, sizeof buf, "%02d:%02d:%02d:%03d", (int)hours, (int)min, (int)sec, (int)ms);
    else {
        snprintf(buf, sizeof buf, "%02d:%02d:%03d", (int)min, (int)sec, (int)ms);
        x = scale * 34.0 + x;
    }
    rf_draw(buf, 3, 0, x, y, 0xffffffffu, g_hud.timer_font, NULL, 1, scale);
    return x;
}

/* FUN_004450b0 (thiscall): unless hidden — the sword frame (a quad from `vb`, render mode 0x20041) and,
 * for a held active item, its icon (a reset channel at 604, 442) with the count in the system font
 * (greyed and red at 0); the HP numbers when the HUD's flag asks; the time-attack timers (now / split at
 * the top, the difficulty's record row below at 0.7 scale). Not in Catastrophe mode: the frame and icon. */
void hud_draw(rhud *h, d3dvbuf *vb)
{
    static const float frame_rect[4] = { 599.5f, 439.5f, 40.0f, 40.0f }, frame_uv[4] = { 0.0f, 0.0f, 0.625f, 0.625f };
    char buf[256];
    if (*g_hud.hidden_a || *g_hud.hidden_b) return;
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    uint32_t col = *g_hud.color;
    rs_set_texture(0, *g_hud.tex);
    if (*g_ps_catastrophe <= 0) {
        rtlvert1 q[4];
        uint32_t start = 0;
        rs_quad(q, frame_rect, col, frame_uv, 3, 0);
        if (d3dvbuf_put(vb, q, 4, &start)) {
            rs_set_indices_2();
            rs_draw_indexed(D3DPT_TRIANGLELIST, (int32_t)start, 0, 4, 0, 2);
        }
        int32_t id = g_ps->equip.active;
        if (id != -1 && g_ps->count[id] >= 0) {
            int32_t n = g_ps->count[id];
            rchannel c;
            float sz[2];
            rs_channel_reset(&c);
            rs_channel_rect(&c, 604.0f, 442.0f, 32.0f, 32.0f, 3, 0);
            rs_channel_mode(&c, 0x24041u);
            rs_channel_tex(&c, g_hud.icons[id]);
            rs_channel_uv(&c, 0.0f, 0.0f, 1.0f, 1.0f);
            rs_channel_colors(&c, col, 0);
            snprintf(buf, sizeof buf, "%d", n);
            rf_sys_measure(buf, sz);
            uint32_t tc = col;
            if (!n) {
                rs_channel_colors(&c, col & 0xff303030u, 0);
                tc = col & 0xffff0000u;
            }
            rs_channel_draw(&c);
            rf_sys_draw(buf, 3, 0, ((32.0 + c.x) - sz[0]) - 1.0, ((c.y + 32.0) - sz[1]) + 3.0, tc, NULL);
        }
    }
    if (h->flags & 4) {
        int32_t mx = (int32_t)h->max_hp, hp = (int32_t)h->hp;
        snprintf(buf, sizeof buf, "%d/%d", hp, mx);
        rf_draw(buf, 1, 0, 244.0f, 449.0f, (col & 0xffa1e4c9u) | 0xa1e4c9u, g_rm_font, NULL, 1, 1.0f);
    }
    if (!*g_hud.ta_on || *g_hud.ta_hold > 0) return;
    float x;
    if (*g_hud.ta_unset) {
        hud_text("--:--:---", 3, 0, 530.0f, 0.0f, 0xffffffffu, NULL, 1.0f);
        x = 530.0f;
    } else x = hud_time(*g_hud.ta_now, 490.0f, 0.0f, 1.0f, 1);
    hud_text("/", 3, 0, x - 14.0, 0.0f, 0xffffffffu, NULL, 1.0f);
    hud_time(*g_hud.ta_split, x - 160.0, 0.0f, 1.0f, 1);
    int32_t d = g_ps->difficulty, k = *g_hud.ta_stage;
    if (*g_hud.ta_unset) {
        hud_text("--:--:---", 3, 0, 563.0f, 20.0f, 0xffffffffu, NULL, 0.7f);
        x = 563.0f;
    } else x = hud_time(g_hud.ta_records[54 * d], 535.0f, 20.0f, 0.7f, 0);
    hud_text("/", 3, 0, x - 9.800000190734863, 20.0f, 0xffffffffu, NULL, 0.7f);
    hud_time(g_hud.ta_records[54 * d + 3 * k], x - 112.0, 20.0f, 0.7f, 0);
}
