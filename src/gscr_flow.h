/* gscr_flow.h — GoScript's own small methods the event-script interpreter (0x491660) calls: its image's string table
 * (0x490a80), a variable's slot (0x490af0), its busy lock let go (0x490db0), a name no running script holds (0x491140), the
 * first live boss's motion done (0x496660: kinds 1, 2, 3, 5, 7; the tail 0x496560 for kind 7), no window up (0x497470), the
 * flash at its target (0x490a50). Retail globals behind pointers (also gobj.h's pools); tools/rhost binds them
 * (rh_gscrb.inc). The GoScript layout here is the one definition (half A's gscr_wnd.c and the interpreter use it too). */
#pragma once
#include <stdint.h>
#include "gobj.h"

typedef struct gscr_file {                /* 0x10 bytes: the script's image handle (0x490bf0: new, {−1, 0, 0, 0}; 0x4017b0 opens it) */
    int32_t id;                           /* +0x00 */
    uint8_t *data;                        /* +0x04 */
    uint32_t unk_08;
    uint8_t *image;                       /* +0x0C the code image the tables index (0x490a80) */
} gscr_file;

typedef struct gscr {                     /* GoScript (0x210 bytes, pool 15 0x559f54; ctor 0x490b30: class 16, +0x160..+0x20B zero, lock
                                           * −1) */
    uint8_t unk_000[0x160];
    gscr_file *file;                      /* +0x160 (0x490bf0) */
    char name[0x50];                      /* +0x164 (0x490bf0; 0x43e070 / 0x491140 match it case-insensitively) */
    uint32_t pc;                          /* +0x1B4 the interpreter's position: the next dword */
    int32_t wait;                         /* +0x1B8 frames it waits */
    int32_t reg;                          /* +0x1BC the register: the last test's result */
    uint32_t args[16];                    /* +0x1C0 the start's arguments (0x490bf0; variables 0x180.. : 0x490af0) */
    int32_t lock;                         /* +0x200 the busy counter it holds (0x5a1d38 [lock]; −1: none) */
    int32_t wnd_wait;                     /* +0x204 its window's wait armed (0x4973c0 sets it; 0x497190 / 0x497490 / 0x497590 /
                                           * 0x497770 zero it) */
    gobj *wnd;                            /* +0x208 its window: a GoWndDialog (class 0x15) or a GoWndText (0x16) */
    uint8_t unk_20c[4];
} gscr;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gscr_file) == 0x10 && __builtin_offsetof(gscr_file, image) == 0xc, "gscr_file");
_Static_assert(__builtin_offsetof(gscr, file) == 0x160 && __builtin_offsetof(gscr, name) == 0x164 &&
               __builtin_offsetof(gscr, pc) == 0x1b4 && __builtin_offsetof(gscr, wait) == 0x1b8 &&
               __builtin_offsetof(gscr, reg) == 0x1bc && __builtin_offsetof(gscr, args) == 0x1c0 &&
               __builtin_offsetof(gscr, lock) == 0x200 && __builtin_offsetof(gscr, wnd_wait) == 0x204 &&
               __builtin_offsetof(gscr, wnd) == 0x208 && sizeof(gscr) == 0x210, "gscr");
#endif

typedef struct gscr_flow_refs {           /* retail addresses in the comments */
    int32_t *busy;                        /* 0x5a1d38 [2] the busy counters (gload.h gmapload busy_a / busy_b) */
    int32_t *busy_on;                     /* 0x579cd4 either counter non-zero */
} gscr_flow_refs;
extern gscr_flow_refs g_gscr_flow;

/* the class byte (GoBase +0x10): every class's vtable slot 0 is 0x426bf0, which returns it — the port reads it directly */
static inline uint8_t gobj_cls(const gobj *o) { return ((const uint8_t *)o)[0x10]; }

uint8_t *xso_ptr(const gscr_file *f, const uint32_t *hdr, int32_t i);   /* FUN_00490a80 (thiscall, retn 8; 0: i −1) */
uint32_t *scr_var(gscr *s, uint32_t *vars, uint32_t i);                /* FUN_00490af0 (thiscall, retn 8) */
int32_t scr_unlock(gscr *s);                                           /* FUN_00490db0 (thiscall; EAX unread) */
uint8_t scr_name_free(const char *name);                               /* FUN_00491140 (stdcall, retn 4; AL) */
uint8_t boss_idle(void);                                               /* FUN_00496660 (AL) */
uint8_t no_window(void);                                               /* FUN_00497470 (AL) */
uint32_t flash_at_target(const float *f);                              /* FUN_00490a50 (thiscall: f[1] == f[0]; EAX) */
