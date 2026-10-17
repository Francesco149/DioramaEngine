/* gactidle.h — GoActor's motion select (0x44d380, thiscall on the actor; reached by the idle 0x44e4c0 and the AI's move
 * 0x453b60, both tail jumps): the walk toward a point (walk_to, or walk3_to in 3D: the heading, the pitch), the moving
 * mode (still / walk / run / airborne) and its sprite motion through the motion channel (+0x870: 0x403b10 sets, 0x405d30
 * starts, 0x404790 steps), the jump (its wait, take-off, rise, landing), the velocity (the walk's eased toward speed ×
 * the heading / pitch, then move_v + push_v capped at 0.36 and damped), the yaw turned toward the heading / a yaw / a
 * point (0x4e5f10) and the object matrix's rotation from it (0x44ec80). The idle first wanders (0x44e320: a random point
 * in a box about home, in turns) and hovers (0x44cfd0, flying actors). Retail globals behind pointers; tools/rhost binds
 * them. */
#pragma once
#include <stdint.h>
#include "gregion.h"

typedef struct gactidle_refs {            /* its inputs (retail addresses in the comments; also pacer.h g_pacer_cfg->step
                                           * 0x56a030, rview.h g_view->yaw 0x5da660, .rdata tables g_cos256 0x5377d0,
                                           * g_sqrt_tab 0x535f68 and the motion by mode 0x5310cc) */
    gplayer *const *players;              /* 0x578a80 [3]: [0] faces relative to the view */
    const float *zero3;                   /* .rdata 0x537390 [3] zeros (the stop's move_v / push_v) */
} gactidle_refs;
extern gactidle_refs g_gactidle;

typedef struct gactidle_calls {           /* one per retail call site (rhost: retail call gates). Frames: entry ESP − N before
                                           * the argument pushes (README: retail call gates) */
    /* the unported callees */
    int32_t (*mot_frames)(gchan *c, int32_t id, uint32_t b, uint32_t d);   /* 0x44d650 → 0x402980 (thiscall, retn 0Ch;
                                           * EAX: + 1 the jump's wait; − 0x5C) */
    void (*mot_rise)(gchan *c, gplayer *a, int32_t k);         /* 0x44d7d1 → 0x405d30 (thiscall, retn 8; − 0x5C) */
    void (*mot_land)(gchan *c, gplayer *a, int32_t k);         /* 0x44d800 → 0x405d30 (− 0x5C) */
    void (*mot_run)(gchan *c, gplayer *a);                     /* 0x44d846 → 0x404790 (thiscall, retn 4; − 0x5C) */
    /* the motion select's tail calls (default: the port; rhost gives it its context: the caller's entry ESP) */
    void (*idle_motion)(gplayer *a);                           /* 0x44e50d jmp → act_motion (− 0: a tail jump) */
    void (*run_motion)(gplayer *a);                            /* 0x453b80 jmp → act_motion (− 0) */
    void (*walk_motion)(gplayer *a);                           /* 0x453ba4 jmp (− 0) */
    void (*still_motion)(gplayer *a);                          /* 0x453bbd jmp (− 0) */
} gactidle_calls;
extern gactidle_calls g_gactidle_calls;

void act_motion(gplayer *a);              /* FUN_0044d380 (thiscall; EAX: 0x44ec80's, read by none of its callers) */
void act_idle(gplayer *a);                /* FUN_0044e4c0 (thiscall) */
void act_ai_move(gplayer *a);             /* FUN_00453b60 (thiscall) */
void act_wander(gplayer *a);              /* FUN_0044e320 (thiscall) */
void act_hover(gplayer *a);               /* FUN_0044cfd0 (thiscall) */
uint8_t act_near_ground(const gplayer *a);   /* FUN_0044fdb0 (thiscall; AL) */
float ang_toward(float rate, float cur, float target, uint8_t snap);   /* FUN_004e5f10 (cdecl; st0) */
uint32_t act_rot_y(gplayer *a, float yaw);   /* FUN_0044ec80 (thiscall, retn 4; EAX: the sine's table index) */
