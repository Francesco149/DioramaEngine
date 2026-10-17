/* gscr_actor.h — the event scripts' actor handlers (the interpreter 0x491660's): an actor by its script id (0x43ebf0, GoActor
 * +0x168), killed (0x4947d0), its talk script (0x4947f0), a jump (0x4949a0), still walking (0x494b90), flags16c bits 4 / 6
 * (0x494bd0 / 0x494d00), its sprite's entry / frame override (0x494d40), the player's attack queued (0x494da0), its turn rate
 * (0x494ed0), its quads' mode bit 10 (0x495020), plain (0x495080), a kind's archives preloaded (0x4950e0), created and placed
 * (0x4952a0), inside a box (0x495500), a popup over it (0x495580); the player reset to its placement (0x4504c0) and its level
 * set (0x42f310). Retail globals behind pointers (also gactnew.h g_gactnew's player / subject, pstats.h g_ps / g_ps_update,
 * gobj.h's pools and kinds); the callees with retail call gates under rhost one pointer per call site; tools/rhost binds
 * both (rh_gscrb.inc). */
#pragma once
#include <stdint.h>
#include "gload.h"
#include "gregion.h"

/* GoActor's fields these handlers touch that gregion.h's gplayer leaves unnamed (retail offsets) */
#define GACT_SID(a) (*(int32_t *)(void *)((uint8_t *)(a) + 0x168))   /* +0x168 its script id (0x43ebf0; 0x449d20's a1) */
#define GACT_U79C(a) (((uint8_t *)(a))[0x79c])                        /* +0x79C gai.unk_79c (0x4952a0 sets it for an enemy) */

typedef struct gscr_actor_calls {         /* one per retail call site (rhost: gates / the ported callees' contexts; frame: the
                                           * function's entry ESP − it = the ESP before the site's argument pushes) */
    /* 0x4950e0 (push esi: 4) */
    aso_file *(*pre_aso)(int32_t k);      /* 0x4950f4 → 0x4020a0 (gplstate.c aso_get; − 4) */
    ani_file *(*pre_ani)(int32_t id);     /* 0x495100 → 0x401cd0 (ani_get; − 8: aso_get's argument still pushed) */
    void (*pre_kind)(int32_t kind);       /* 0x495106 → 0x449050 (gactnew.c actor_preload; − 0xC) */
    ani_file *(*pre_ani48)(int32_t id);   /* 0x495118 → 0x401cd0 (− 4) */
    ani_file *(*pre_ani48b)(int32_t id);  /* 0x495129 → 0x401cd0 (a tail jmp: its entry ESP is 0x4950e0's) */
    ani_file *(*pre_ani49)(int32_t id);   /* 0x495138 → 0x401cd0 (− 4) */
    ani_file *(*pre_ani49b)(int32_t id);  /* 0x495149 → 0x401cd0 (tail jmp) */
    /* 0x4952a0 (SEH, 3 pushes, cookie: 0x1C) */
    int32_t (*new_init)(gplayer *a, int32_t id, int32_t st, int32_t kind, int32_t aso, int32_t side);   /* 0x495353 → 0x449d20
                                           * (gactnew.c actor_init; − 0x1C) */
    void (*new_stats)(void);              /* 0x49538e → 0x42ecf0 (pstats.c ps_update; − 0x1C) */
    void (*new_estats)(gplayer *a, uint32_t rec, uint32_t lv);   /* 0x4953bd → 0x42f5e0 (genemy_c.c enemy_stats; − 0x1C) */
    /* 0x42f310 (no frame) */
    void (*lv_stats)(void);               /* 0x42f3d0 → 0x42ecf0 (ps_update; a tail jmp: its entry ESP is 0x42f310's) */
} gscr_actor_calls;
extern gscr_actor_calls g_gscr_actor_calls;

gplayer *actor_by_sid(int32_t sid);                                    /* FUN_0043ebf0 (cdecl) */
void scr_actor_kill(int32_t sid);                                      /* FUN_004947d0 (stdcall, retn 4; EAX unread) */
void scr_actor_talk(int32_t sid, const char *name);                    /* FUN_004947f0 (stdcall, retn 8) */
void scr_actor_jump(int32_t sid, float vy);                            /* FUN_004949a0 (stdcall, retn 8) */
uint32_t scr_actor_walking(int32_t sid);                               /* FUN_00494b90 (stdcall, retn 4; EAX 0 / 1) */
void scr_actor_flag10(int32_t sid, int32_t on);                        /* FUN_00494bd0 (stdcall, retn 8) */
void scr_actor_flag40(int32_t sid, int32_t off);                       /* FUN_00494d00 (stdcall, retn 8) */
void scr_actor_pose(int32_t sid, int32_t ent, uint32_t frame);         /* FUN_00494d40 (stdcall, retn 0Ch) */
void scr_actor_attack(int32_t sid, int32_t unused);                    /* FUN_00494da0 (stdcall, retn 8) */
void scr_actor_turn(int32_t sid, float rate);                          /* FUN_00494ed0 (stdcall, retn 8) */
void scr_actor_mode400(int32_t sid, int32_t on);                       /* FUN_00495020 (stdcall, retn 8) */
void scr_actor_plain(int32_t sid);                                     /* FUN_00495080 (stdcall, retn 4) */
void scr_kind_preload(int32_t kind);                                   /* FUN_004950e0 (cdecl; EAX unread) */
void scr_actor_new(int32_t sid, int32_t kind, const float *pos, float deg);   /* FUN_004952a0 (stdcall, retn 10h; EAX unread) */
uint8_t scr_actor_in_box(int32_t sid, const float *lo, const float *hi);      /* FUN_00495500 (stdcall, retn 0Ch; AL) */
void scr_actor_popup(int32_t sid, uint32_t rgb, const char *s);        /* FUN_00495580 (stdcall, retn 0Ch) */
int32_t pl_reset(gplayer *a, uint8_t place);                           /* FUN_004504c0 (thiscall, retn 4; EAX −1) */
void pl_level_set(uint32_t level);                                     /* FUN_0042f310 (cdecl) */
