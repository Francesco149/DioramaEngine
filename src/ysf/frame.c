/* ysf/frame.c — see ysf/frame.h. */
#include "ysf/frame.h"
#include "gxxnew.h"
#include <d3d9.h>
#include <string.h>
#include "gactnew.h"
#include "gboot.h"
#include "gdevice.h"
#include "gframe.h"
#include "gmodel.h"
#include "gobj.h"
#include "gwndproc.h"
#include "pacer.h"
#include "rcursor.h"
#include "rdevice.h"
#include "rflush.h"
#include "rfx.h"
#include "sysapi.h"
#include "ysf/cache.h"
#include "ysf/ggfx.h"
#include "ysf/gstate.h"

yframe_refs g_yframe;
yframe_calls g_yframe_calls;
#define G g_yframe
#define QSAVE_POS(a) ((uint8_t *)(a) + 0x74c)   /* behind unk_748 */

/* YSF_0040a9a0: the current input state */
ginput *yinput_slot(void) { return &g_rinput.slots[*g_rinput.idx]; }

/* YSF_0040a8f0: after the engine start-up */
int32_t ygd_post_init(void)
{
    rc_restore_all();                                                            /* 0x40a8f6 */
    ytex_rehook();                                                               /* 0x40a8fb */
    return rs_buffers_create();                                                  /* 0x40a900 */
}

/* YSF_0040a910: with a device: everything in the default pool released, Reset, made again */
void ygd_reset(void)
{
    if (!g_rd->dev) return;
    *G.yield = 0;
    rs_buffers_release();                                                        /* 0x40a929 */
    ytex_lost();                                                                 /* 0x40a92e */
    rc_lose_all();                                                               /* 0x40a933 */
    const uint8_t w = *G.windowed;
    *G.mode = w;
    rd_reset(w);                                                                 /* 0x40a946 */
    frame_quantum(w);                                                            /* 0x40a950 */
    window_origin(*G.eng_hwnd);                                                  /* 0x40a95e */
    swap_btn_poll();                                                             /* 0x40a965 */
    ygd_post_init();                                                             /* 0x40a976 .. 0x40a980 */
    rs_screen_scales();                                                          /* 0x40a985 */
    cursor_scale(G.cursor, *G.hwnd);                                             /* 0x40a98a */
    *G.yield = 1;
}

/* YSF_0040a5d0 (Ys VI 0x40ae90, gframe.c pump_frame: the frame there). Here the pacer's lag clears the input itself; the time attack closes the
 * pause key too; a clock of a second (cd_on) counts after each step; no credits roll of its own */
int32_t ypump_frame(void)
{
    const HRESULT hr = IDirect3DDevice9_TestCooperativeLevel(g_rd->dev);         /* 0x40a5e1 */
    if (hr < 0) {
        if (hr == D3DERR_DEVICELOST) return 0;
        if (hr != D3DERR_DEVICENOTRESET) return hr;
        ygd_reset();                                                             /* 0x40a5ff */
        return 0;
    }
    const int32_t r = frame_pre();                                               /* 0x40a60d */
    if (r < 0) return r;
    if (pacer_measure()) {                                                       /* 0x40a61a */
        memset(g_rinput.dev, 0, 0x2c0);
        memset(g_rinput.slots, 0, 0x68);
        *g_rinput.rep_n = 0;
    }
    if (!(*G.iter & 0xf)) g_sys.SleepEx(g_rd->cfg.wait_vsync != 0, 1);           /* 0x40a663 */
    ++*G.iter;
    uint8_t polled = 0;
    if (!pacer_substep()) return 0;                                              /* 0x40a673 */
    do {
        *G.whole = 0;
        *G.acc = (float)((long double)g_pacer_cfg->step + *G.acc);
        if (*G.acc >= 1.0f) {
            *G.whole = 1;
            *G.acc = (float)((long double)*G.acc - 1.0);
            if (!polled) {
                polled = 1;
                input_poll();                                                    /* 0x40a6d9 */
                uint32_t *const edge = &yinput_slot()->w[9];
                if ((*edge & 0x10) && !*G.ta_on && !*G.boss_on && G.busy[1] + G.busy[0] == 0 && 0.0f == G.fade->alpha) {
                    if (*G.pause_n || *G.shop_n || *G.third_n) {
                        *edge &= ~0x10u;
                        *edge |= 0x4000u;
                    } else {
                        ypause_toggle(0);                                        /* 0x40a73d */
                    }
                }
            } else {
                yinput_slot()->w[9] = 0;
                yinput_slot()->w[11] = 0;
                yinput_slot()->w[12] = 0;
            }
        }
        g_yframe_calls.step();                                                   /* 0x40a770 */
        if (*G.cd_on > 0) {
            const uint32_t ms = (uint32_t)((uint64_t)*G.frames60 * 1000u / 60u);
            if (ms - *G.cd_from > 1000u) { *G.cd_on = 0; *G.cd_from = 0; }
        }
        if (*G.steam_on && !*G.steam_off) (*G.steam_run)();                      /* 0x40a7bc */
        if (*G.galaxy_on && *G.galaxy_ok && (*G.galaxy_get)()) {
            void *const o = (*G.galaxy_get)();
            typedef void (__attribute__((thiscall)) *vfn)(void *);
            ((vfn)(*(void ***)o)[0x48 / 4])(o);                                  /* 0x40a7dd */
        }
        if (*G.follow) {
            rs_flush();                                                          /* 0x40a7e7 */
            g_yframe_calls.sweep();                                              /* 0x40a7ec */
            IDirect3DDevice9_EndScene(g_rd->dev);
            IDirect3DDevice9_Present(g_rd->dev, NULL, NULL, g_rd->cfg.hwnd, NULL);
            g_pacer->frames++;
        }
    } while (pacer_substep());                                                   /* 0x40a81e */
    return 0;
}

/* in a game, nothing over it: no time attack, window, fade or script */
static int in_play(void)
{
    return *G.in_game && *G.k5738 && *G.k5734 && !*G.ta_on && !*G.k5654 && !*G.k5700 && !*G.boss_on && G.busy[1] + G.busy[0] == 0 &&
           0.0f == G.fade->alpha && !*G.pause_n && !*G.shop_n && !*G.third_n;
}
/* the marker of the saved position (GoXx sub 6), the last one alive: to be swept */
static void mark_end(void)
{
    void **const live = *G.xx_live;
    for (int32_t i = *G.xx_n - 1; i >= 0; i--) {
        uint8_t *const o = live[i];
        if (o[0x11] || *(uint16_t *)(void *)(o + 0x12) != 6) continue;
        o[0x11] |= 2;
        *(uint32_t *)(void *)(o + 0xa0) &= ~0x80u;
        return;
    }
}

/* YSF_00408c70: a key's first press. The numpad with NumLock on, Shift+F1: as Ys VI's (gwndproc.c numpad_key). F1 in a game: a counter over
 * 0 / 1 (the stores hear of it); F2 .. F5 with the cheats open: a flag each; F11: a saved position forgotten; F12: the position saved, or
 * gone back to */
int32_t ykey_down(int32_t vk)
{
    if ((uint32_t)(vk - 0x60) <= 9u) return numpad_key(vk);
    gplayer *a;
    switch (vk) {
    case VK_F1:
        if (g_gwndproc_calls.key_async(VK_SHIFT) < 0) {                          /* 0x408d3f */
            if (++*G.show_fps > 2) *G.show_fps = 0;
            break;
        }
        if (G.busy[1] + G.busy[0] != 0 || *G.in_game != 1) break;
        ++*G.f1;
        if (*G.steam_on || *G.galaxy_on) g_yframe_calls.ach(3);                  /* 0x408da2 */
        if (*G.f1 > 1) *G.f1 = 0;
        break;
    case VK_F2: case VK_F3: case VK_F4: case VK_F5:
        if (*G.cheats && *G.cheats_lv == 3 && !*G.ta_on) G.f2_5[vk - VK_F2] = 1;
        break;
    case VK_F11:
        if (!in_play() || !(a = *G.player) || a->unk_748 != 1) break;
        a->unk_748 = 0;
        mark_end();
        break;
    case VK_F12:
        if (!in_play() || !(a = *G.player)) break;
        if (!a->unk_748) {
            a->unk_748 = 1;
            memcpy(QSAVE_POS(a), a->pos, 12);
            void *const o = pool_alloc(&g_gobj.pool[GP_XX], 0);                  /* 0x409076 */
            void *const x = o ? xx_new(o) : NULL;                 /* 0x40908f */
            if (!x) break;
            const uint8_t *const p = (const uint8_t *)a;
            yxx_spec s;
#define D(f, off) memcpy(&s.f, p + (off), 4)
            memcpy(s.pos, a->pos, 12);
            D(yaw, 0x42c); D(v43c, 0x43c); D(v430, 0x430); D(v184, 0x184); D(v3a0, 0x3a0); D(v3a4, 0x3a4);
            D(v90c, 0x90c); D(v910, 0x910); D(act, 0x928); D(v94c, 0x94c);
#undef D
            g_yframe_calls.xx_mark(x, &s);                                       /* 0x40913c */
        } else {
            a->unk_748 = 0;
            memcpy((uint8_t *)a + 0x4d0, QSAVE_POS(a), 12);
            memcpy(a->pos, QSAVE_POS(a), 12);
            mark_end();
        }
        break;
    default: break;
    }
    return 0;
}
