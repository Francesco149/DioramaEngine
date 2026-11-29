/* gfade.h — the map transition's fade (Obj442980 at 0x579628, rfx.h rflash): its per-frame update (0x443080: the value
 * toward its target; arrived with a pending map, the map change; the transition's and the flash's draw records queued)
 * and the change it starts (0x43ded0). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "drawlist.h"
#include "rfx.h"

typedef struct gfade_refs {               /* where its inputs live (retail addresses in the comments) */
    uint32_t *key;                        /* 0x573590 the records' batch key (0x09000000 after a reset; the transition's + 1) */
    const uint8_t *follow;                /* 0x578c00 the view follows the camera (no records without it) */
    const uint8_t *transition;            /* 0x579980 (gvisit.unk_980) the transition's record */
    const float *hp;                      /* 0x579a6c the player's HP (pstate.stats): alive, an arrived fade changes the map … */
    const uint8_t *no_exit;               /* 0x577d05 … unless exits are off — */
    const uint8_t *fade_bgm;              /* 0x577d04 — or always while the music fades out */
    uint8_t *visit_spawn;                 /* 0x5798cc [0x64] the visit block's entrance record */
    void (*cb_transition)(drawrec *r, uint32_t arg);   /* the transition's draw: 0x442af0 (rfx.c transition_draw) */
    void (*cb_flash)(drawrec *r, uint32_t arg);        /* the flash's: 0x4429d0 (rfx.c flash_draw) */
} gfade_refs;
extern gfade_refs g_gfade;
typedef struct gfade_calls {              /* the unported callee (rhost: a retail call gate) */
    int32_t (*map_change)(int32_t map, int32_t force);   /* 0x43deda → 0x43dcb0 (Steam rich presence; the flags; 0 or E_FAIL) */
} gfade_calls;
extern gfade_calls g_gfade_calls;

int32_t fade_done(int32_t map, const uint8_t *spawn, int32_t force);   /* FUN_0043ded0 (cdecl) */
void fade_update(rflash *f);                                       /* FUN_00443080 (thiscall) */
void flash_reset(rflash *f);                                       /* FUN_00442980 (thiscall) */
void flash_layout(rflash *f);                                      /* FUN_00442810 (thiscall: the strip over the back buffer) */
void flash_unit(rflash *f);                                        /* FUN_004426d0 (thiscall) */
