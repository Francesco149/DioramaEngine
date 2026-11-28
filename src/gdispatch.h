/* gdispatch.c — the class updates that hand off by state with a tail call: GoScript's (0x494700: the interpreter while
 * unfrozen on a whole sub-step — gscript_vm.c, ported), GoWndDemo's (0x49a050: by +0x2C0), GoActor's (0x448f20: by its
 * state +0x160 through the table .data 0x567848), GoXx's (0x4ae610: by sub +0x12 ≤ 0x20 through the jump table .text
 * 0x4ae6c8). tools/rhost binds the inputs and gates the targets (the interpreter: its port); the port's own build runs the
 * ported states / subs (gactor.c, gxx.c). */
#pragma once
#include <stdint.h>

typedef struct gdisp_refs {
    const uint8_t *paused;                /* 0x577d07 */
    const uint8_t *whole;                 /* 0x578c01 */
} gdisp_refs;
extern gdisp_refs g_gdisp;
typedef struct gdisp_calls {              /* the tail calls (rhost: retail call gates at the dispatcher's entry ESP) */
    void (*script_run)(void *o);          /* 0x494712 → 0x491660 (gscript_vm.c script_run, ported; rhost: its entry context) */
    void (*demo_state)(void *o, int32_t state);   /* 0x49a065 → 0x499cb0 (state 0) / 0x49a060 → 0x499a80 (1) */
    void (*actor_state)(void *o, uint32_t state); /* 0x448f2d → .data 0x567848 [state] (gactor.c: 0, 1, the templates,
                                                   * ported) */
    void (*xx_state)(void *o, uint32_t sub);      /* 0x4ae61d → .text 0x4ae6c8 [sub] (gxx.c: 15 of the 33, ported) */
} gdisp_calls;
extern gdisp_calls g_gdisp_calls;

void script_update(void *o);              /* FUN_00494700 (thiscall: GoScript's virtual update) */
void demo_update(void *o);                /* FUN_0049a050 (thiscall: GoWndDemo's) */
void actor_update(void *o);               /* FUN_00448f20 (thiscall: GoActor's) */
void xx_update(void *o);                  /* FUN_004ae610 (thiscall: GoXx's) */

void actor_state2(void *o);               /* FUN_0044cfc0: GoActor's state 2 — `retn` */
