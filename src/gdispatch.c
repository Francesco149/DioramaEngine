/* gdispatch.c — the class updates that hand off by state. See gdispatch.h. */
#include "gdispatch.h"
#include "gactor.h"
#include "gbolt.h"
#include "gobj.h"
#include "gscript_vm.h"
#include "gxx.h"
#include "gxx2.h"
#include "gxx17.h"
#include "gxx21.h"
#include "gmisc.h"
#include "gbolt.h"

static uint8_t s_paused, s_whole;
gdisp_refs g_gdisp = { &s_paused, &s_whole };
/* PORT-DEBT(dispatch-calls, stub, 0x499cb0): the demo window's states (0x499cb0 0x499a80) are not ported — the port's
 * own build runs nothing for them */
static void run_port(void *o) { script_run(o); }    /* the interpreter (gscript_vm.c) */
static void no_state(void *o, int32_t s) {}
/* .data 0x567848 [state] (74 entries; retail's index unchecked, the port's past them nothing): 0 actor_state0, 1
 * actor_state1, 2 actor_state2, 73 actor_state73, the template states (g_actor_shells, ascending by state) */
static void port_actor_state(void *o, uint32_t state)
{
    if (state == 0) { actor_state0(o); return; }
    if (state == 1) { actor_state1(o); return; }
    if (state == 2) { actor_state2(o); return; }
    if (state == 73) { actor_state73(o); return; }
    for (uint32_t k = 0; k < AS_N; k++)
        if (g_actor_shells[k].state == state) { actor_shell(o, k); return; }
}
/* .text 0x4ae6c8 [sub]: each case a tail jmp; sub 6 the default's retn (nothing); 0 the unported */
static void (*const s_xx_subs[0x21])(gxx *o) = {
    [0] = xx_drift_update,   [1] = xx_item_update,    [3] = xx_trail_update,   [4] = xx_floor_update,
    [5] = xx_flare_update,   [8] = xx_pic_update,     [14] = xx_banner_update, [15] = xx_spin_update,
    [16] = xx_attack_update, [18] = xx_spring_update, [19] = xx_puff_update,   [20] = xx_light_update,
    [22] = xx_climb_update,  [23] = xx_wakes_update,  [26] = xx_mirror_update,
    [2] = xx_homing_update,  [7] = xx_sprite_update,  [9] = xx_glow_update,    [10] = xx_blow_update,
    [12] = xx_wade_update,   [25] = xx_shade_update,  [27] = xx_glob_update,   [28] = xx_ripples_update,
    [17] = xx_proj_update,   [21] = xx_ribbon_update,  [30] = xx_fade_update,
    [24] = xx_line_update,   [29] = xx_aura_update,   [32] = xx_expire_update,
    [11] = xx_aim_update,    [13] = xx_bolt_update,
    [31] = xx_plunge_update,
};
static void port_xx_state(void *o, uint32_t sub) { if (s_xx_subs[sub]) s_xx_subs[sub](o); }
gdisp_calls g_gdisp_calls = { run_port, no_state, port_actor_state, port_xx_state };

/* FUN_00494700: unfrozen on a whole sub-step, the script runs (a tail call) */
void script_update(void *o)
{
    if (!*g_gdisp.paused && *g_gdisp.whole) g_gdisp_calls.script_run(o);
}

/* FUN_0049a050: by its state +0x2C0 — 0 / 1 (tail calls), else nothing */
void demo_update(void *o)
{
    const int32_t s = *(const int32_t *)((const uint8_t *)o + 0x2c0);
    if (s == 0 || s == 1) g_gdisp_calls.demo_state(o, s);
}

/* FUN_00448f20: by its state +0x160 through the table (unchecked: retail jumps through whatever the index reaches) */
void actor_update(void *o)
{
    g_gdisp_calls.actor_state(o, *(const uint32_t *)((const uint8_t *)o + 0x160));
}

/* FUN_004ae610: by its sub +0x12 (≤ 0x20) through the jump table */
void xx_update(void *o)
{
    const uint32_t sub = ((const gobj *)o)->sub;
    if (sub <= 0x20) g_gdisp_calls.xx_state(o, sub);
}

/* FUN_0044cfc0 */
void actor_state2(void *o) { (void)o; }
