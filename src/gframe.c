/* gframe.c — the frame glue. See gframe.h. */
#include "gframe.h"
#include "gmovie.h"
#include "gdevice.h"
#include "rinput.h"
#include "pstats.h"
#include "gfade.h"
#include "gload.h"
#include "gupdate.h"
#include <d3d9.h>
#include "gregion.h"
#include "rcredits.h"
#include "rdevice.h"
#include "rflush.h"
#include "rhud.h"
#include "gobj.h"
#include "pacer.h"
#include "rscene.h"
#include "sysapi.h"

#ifdef DE_GAME_YSF
gframe_refs g_gframe;
#endif
#ifndef DE_GAME_YSF   /* Felghana: only the functions with a YSF_ address so far */
static uint32_t s_flags, s_saved_lights[20], s_578c08;
static uint8_t s_yield, s_timer_on, s_timer_held;
static rflash s_fade;
gframe_refs g_gframe = { &s_flags, s_saved_lights, &s_578c08, &s_yield, &s_timer_on, &s_timer_held, objs_reset, gload,
                         rinput_slots, &rinput_idx, &s_fade, game_update };

/* FUN_0040bce0: with the credits roll's timer running, one alertable 1 ms sleep (its callback may run); held */
void timer_hold(void)
{
    if (*g_gframe.timer_on) g_sys.SleepEx(1, 1);
    *g_gframe.timer_held = 1;
}

/* FUN_0040bd00: the same, released */
void timer_release(void)
{
    if (*g_gframe.timer_on) g_sys.SleepEx(1, 1);
    *g_gframe.timer_held = 0;
}

#endif
/* FUN_004461d0 / YSF_0042ae20 (no timer): bit 1 — the object pools reset (0x436900), the renderer's scene reset, c3 and the default lights,
 * the light terms copied into the save block in the order 4, 3, 0, 1, 2, 0x578c08 = 0, one forced lag step; bit 0
 * (the flags re-read after bit 1) — around the map change (gload) the timer held and the yield flag off, one
 * forced lag step */
int32_t frame_pre(void)
{
    uint32_t f = *g_gframe.flags;
    if (!f) return 0;
    if (f & 2) {
        *g_gframe.flags = f & ~2u;
        g_gframe.objs_reset();
        rs_scene_reset();
        rs_c3_reset();
        rs_lights_reset();
        static const int order[5] = { 4, 3, 0, 1, 2 };
        for (int k = 0; k < 5; k++)
            for (int j = 0; j < 4; j++) {
                uint32_t v;
                __builtin_memcpy(&v, &g_scene->light[order[k]][j], 4);
                g_gframe.saved_lights[4 * k + j] = v;
            }
        f = *g_gframe.flags;
        *g_gframe.unk_578c08 = 0;
        g_pacer->lag = 1;
    }
    if (f & 1) {
        *g_gframe.flags = f & ~1u;
        *g_gframe.yield = 0;
#ifndef DE_GAME_YSF
        timer_hold();
#endif
        g_gframe.load();
#ifndef DE_GAME_YSF
        timer_release();
#endif
        g_pacer->lag = 1;
        *g_gframe.yield = 1;
    }
    return 0;
}
#ifndef DE_GAME_YSF

/* FUN_0040ad60: the current input state */
static ginput *input_slot(void) { return &g_gframe.in_slots[*g_gframe.in_idx]; }

/* FUN_004390c0: one sub-step — the current input state kept, the game's update (0x438230), the transition's fade
 * (0x443080), the input state put back (FUN_00436200, into the slot current by then). 0x402270's result (the game block)
 * goes to a local nothing reads. */
void gstep_update(void)
{
    const ginput saved = *input_slot();
    g_gframe.game_update();
    fade_update(g_gframe.fade);
    *input_slot() = saved;
}

static uint32_t s_iter;
static float s_acc;
static int32_t s_h559fa8;
static uint8_t s_steam_on, s_steam_off, s_galaxy_on, s_galaxy_ok;
static void (*s_steam_run)(void);
static void *(*s_galaxy_get)(void);
gpump_refs g_gpump = { &s_iter, &s_acc, &s_h559fa8, &s_steam_on, &s_steam_off, &s_galaxy_on, &s_galaxy_ok, &s_steam_run, &s_galaxy_get };
static void lag(void) { input_lag_reset(); }          /* 0x4d3bf0 (rinput.c) */
gpump_calls g_gpump_calls = { gd_reset, frame_pre, lag, input_poll, pause_toggle, gstep_update, rs_flush, objs_sweep, credits_update, credits_draw };
uint32_t g_gpump_presents;

/* FUN_0040ae90: the device lost: 0 (not reset: reset it); frame_pre; a lagging measure notices; every 16th frame one
 * alertable sleep (1 ms with vsync waits); then each sub-step: the accumulator by the step — a whole one runs the environment
 * and, the frame's first, polls the input (the pause key, outside a boss fight and transitions, opens the pause menu, or is
 * held while the HUD hides); later whole ones clear the poll's edge words — the step's update, Steam's and Galaxy's
 * callbacks, and when it draws: the flush, the sweep, the credits roll, EndScene, Present */
int32_t pump_frame(void)
{
    const gpump_calls *c = &g_gpump_calls;
    const HRESULT hr = IDirect3DDevice9_TestCooperativeLevel(g_rd->dev);
    if (hr < 0) {
        if (hr == D3DERR_DEVICELOST) return 0;
        if (hr != D3DERR_DEVICENOTRESET) return hr;
        c->device_reset();
        return 0;
    }
    const int32_t r = c->frame_pre();
    if (r < 0) return r;
    if (pacer_measure()) c->lag();
    if (!(*g_gpump.iter & 0xf)) g_sys.SleepEx(g_rd->cfg.wait_vsync != 0, 1);
    ++*g_gpump.iter;
    uint8_t polled = 0;
    if (!pacer_substep()) return 0;
    do {
        *g_genv.on = 0;
        *g_gpump.acc = (float)((long double)g_pacer_cfg->step + *g_gpump.acc);
        if (*g_gpump.acc >= 1.0f) {
            *g_gpump.acc = (float)((long double)*g_gpump.acc - 1.0);
            *g_genv.on = 1;
            ginput *in = &g_gframe.in_slots[*g_gframe.in_idx];
            if (polled) {
                in->w[9] = 0;
                in->w[11] = 0;
                in->w[12] = 0;
            } else {
                polled = 1;
                c->input_poll();
                in = &g_gframe.in_slots[*g_gframe.in_idx];
                if ((in->w[9] & 0x10) && !*g_gcams.boss_on && (uint32_t)*g_genv.busy_a + (uint32_t)*g_genv.busy_b == 0 &&
                    0.0f == g_gframe.fade->alpha) {
                    if (*g_hud.hidden_a || *g_hud.hidden_b || *g_gpump.h559fa8) {
                        in->w[9] &= ~0x10u;
                        in->w[9] |= 0x4000u;
                    } else c->pause_open(0);
                }
            }
        }
        c->step();
        if (*g_gpump.steam_on && !*g_gpump.steam_off) (*g_gpump.steam_run)();
        if (*g_gpump.galaxy_on && *g_gpump.galaxy_ok && (*g_gpump.galaxy_get)()) {
            void *inst = (*g_gpump.galaxy_get)();
            typedef void (__attribute__((thiscall)) *vfn)(void *);
            ((vfn)(*(void ***)inst)[0x48 / 4])(inst);
        }
        if (*g_gupdate.follow) {
            c->flush();
            c->sweep();
            c->credits_update();
            c->credits_draw();
            IDirect3DDevice9_EndScene(g_rd->dev);
            IDirect3DDevice9_Present(g_rd->dev, NULL, NULL, g_rd->cfg.hwnd, NULL);
            g_pacer->frames++;
            g_gpump_presents++;
        }
    } while (pacer_substep());
    return 0;
}

/* PORT-DEBT(pause-calls, stub, 0x49ba10): GoWndMain2's constructor and opening (0x49bb60) are not ported — the port's own build
 * opens no menu */
static void *no_menu_new(void *o) { return 0; }
static void no_menu_open(void *o, int32_t a) {}
gpause_calls g_gpause_calls = { no_menu_new, no_menu_open };

/* FUN_00446380: open → closed (an open main menu asked to close: its +0x160); closed with a main menu still up → it is
 * asked to close; dead → nothing to open; else the shop window asked to close, bit 1 cleared, GoWndMain2 built and
 * opened with `a`, bit 0 set */
void pause_toggle(int32_t a)
{
    uint32_t *m = g_gframe.unk_578c08;
    const gpool *main2 = &g_gobj.pool[GP_WNDMAIN2], *shop2 = &g_gobj.pool[GP_WNDSHOP2];
    if (*m & 1) {
        if (main2->n) ((uint8_t *)main2->live[0])[0x160] = 1;
    } else if (main2->n) {
        ((uint8_t *)main2->live[0])[0x160] = 1;
    } else if (g_ps->stats.hp >= 1.0f) {
        if (shop2->n) ((uint8_t *)shop2->live[0])[0x160] = 1;
        *m &= ~2u;
        void *o = pool_alloc(&g_gobj.pool[GP_WNDMAIN2], 0x180);     /* 0x445a40 */
        /* (retail's EH frame frees the slot if the constructor throws: as the map load's, PORT-DEBT ctor-unwind) */
        o = o ? g_gpause_calls.menu_new(o) : 0;
        if (o) g_gpause_calls.menu_open(o, a);
        *m |= 1;
        return;
    }
    *m &= ~1u;
}
#endif
