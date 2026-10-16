/* gframe.h — the game's frame glue around the pump (retail `0x4461d0` …): what runs before each frame's update when a
 * scene was replaced or a game continued / loaded. Retail layout behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>

typedef struct gframe_refs {
    uint32_t *flags;                      /* 0x578bf4: bit 1 a new scene (set by 0x43cf70 / 0x43dcb0 / 0x4456f0), bit 0 a
                                           * map change to make (0x4405c0, gload.h) */
    uint32_t *saved_lights;               /* 0x57a184 [5][4]: the scene's light terms as the save block keeps them */
    uint32_t *unk_578c08;                 /* 0x578c08 (0x438230 / 0x446380 / 0x446490 read it) */
    uint8_t *yield;                       /* 0x5db114 (cleared around the load) */
    uint8_t *timer_on, *timer_held;       /* 0x56eed0 / 0x56eed1: the credits roll's multimedia timer, held */
    void (*objs_reset)(void);             /* the call 0x4461ed (→ 0x436900 objs_reset; rhost: a retail call gate) */
    int32_t (*load)(void);                /* the call 0x446314 (→ 0x4405c0 gload: the map change; its result unused) */
    struct ginput *in_slots;              /* 0x5db228 the input state's slots (52 bytes each) */
    const int32_t *in_idx;                /* 0x5db224 the current one */
    struct rflash *fade;                  /* 0x579628 the transition's fade (gfade.h) */
    void (*game_update)(void);            /* the call 0x4390d9 (→ 0x438230 game_update; rhost: a retail call gate: its entry hook) */
} gframe_refs;
typedef struct ginput { uint32_t w[13]; } ginput;   /* 52 bytes: one input state (written by the input poll 0x4d3fe0) */
extern gframe_refs g_gframe;

void timer_hold(void);                    /* FUN_0040bce0 */
void timer_release(void);                 /* FUN_0040bd00 */
int32_t frame_pre(void);                  /* FUN_004461d0 (cdecl; returns 0) */
void gstep_update(void);                  /* FUN_004390c0 (the update of one sub-step) */
