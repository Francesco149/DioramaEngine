/* gdispatch.c — the class updates that hand off by state. See gdispatch.h. */
#include "gdispatch.h"
#include "gobj.h"

static uint8_t s_paused, s_whole;
gdisp_refs g_gdisp = { &s_paused, &s_whole };
/* PORT-DEBT(dispatch-calls, stub, 0x491660): the interpreter, the demo window's states (0x499cb0 0x499a80), the actors' kind
 * updates (.data 0x567848) and GoXx's sub updates (.text 0x4ae6c8) are not ported — the port's own build runs none */
static void no_run(void *o) {}
static void no_state(void *o, int32_t s) {}
static void no_kind(void *o, uint32_t k) {}
gdisp_calls g_gdisp_calls = { no_run, no_state, no_kind, no_kind };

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
