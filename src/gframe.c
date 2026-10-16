/* gframe.c — the frame glue. See gframe.h. */
#include "gframe.h"
#include "gfade.h"
#include "gload.h"
#include "gobj.h"
#include "pacer.h"
#include "rscene.h"
#include "sysapi.h"

static uint32_t s_flags, s_saved_lights[20], s_578c08;
static uint8_t s_yield, s_timer_on, s_timer_held;
static ginput s_in_slots[2];
static int32_t s_in_idx;
static rflash s_fade;
/* PORT-DEBT(game-update, stub, 0x438230): the game's update (regions' scripts, actors, the HUD, …) is not ported — the
 * port's own build updates only what is ported around it */
static void no_game_update(void) {}
gframe_refs g_gframe = { &s_flags, s_saved_lights, &s_578c08, &s_yield, &s_timer_on, &s_timer_held, objs_reset, gload,
                         s_in_slots, &s_in_idx, &s_fade, no_game_update };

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

/* FUN_004461d0: bit 1 — the object pools reset (0x436900), the renderer's scene reset, c3 and the default lights,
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
        timer_hold();
        g_gframe.load();
        timer_release();
        g_pacer->lag = 1;
        *g_gframe.yield = 1;
    }
    return 0;
}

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
