/* gframe.h — the game's frame glue around the pump (retail `0x4461d0` …): what runs before each frame's update when a
 * scene was replaced or a game continued / loaded. Retail layout behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>

typedef struct gframe_refs {
    uint32_t *flags;                      /* 0x578bf4: bit 1 a new scene (set by 0x43cf70 / 0x43dcb0 / 0x4456f0), bit 0 a
                                           * map change to make (0x4405c0, gload.h) */
    uint32_t *saved_lights;               /* 0x57a184 [5][4]: the scene's light terms as the save block keeps them */
    uint32_t *unk_578c08;                 /* 0x578c08 bit 0 the main menu is open (0x446380 toggles it), bit 1 (cleared on
                                           * opening); 0x438230 / 0x446490 read it */
    uint8_t *yield;                       /* 0x5db114 (cleared around the load) */
    uint8_t *timer_on, *timer_held;       /* 0x56eed0 / 0x56eed1: the credits roll's multimedia timer, held */
    void (*objs_reset)(void);             /* the call 0x4461ed (→ 0x436900 objs_reset; rhost: a retail call gate) */
    int32_t (*load)(void);                /* the call 0x446314 (→ 0x4405c0 gload: the map change; its result unused) */
    struct ginput *in_slots;              /* 0x5db228 the input state's slots (52 bytes each) */
    const int32_t *in_idx;                /* 0x5db224 the current one */
    struct rflash *fade;                  /* 0x579628 the transition's fade (gfade.h) */
    void (*game_update)(void);            /* the call 0x4390d9 (→ 0x438230 game_update; rhost: a retail call gate: its entry hook) */
} gframe_refs;
typedef struct ginput {                   /* 52 bytes: one input state (written by the input poll FUN_004d3fe0, rinput.c) */
    union {
        uint32_t w[13];
        struct {
            int32_t cur_x, cur_y;         /* [0] [1] the cursor in the virtual 640×480 (GetCursorPos, scaled) */
            int32_t wheel;                /* [2] the mouse wheel since the previous poll (WM_MOUSEWHEEL's delta) */
            int32_t stick_x, stick_y;     /* [3] [4] the pad's stick past the dead zone, else 0 (the hat: ±1024) */
            uint32_t dir;                 /* [5] the direction: 8 up, 1 down, 2 left, 4 right (opposites resolved) */
            float angle;                  /* [6] its angle, atan2(−y, x) (0 right, π/2 up) */
            float mag;                    /* [7] its magnitude (0..1; keys and the hat 1) */
            uint32_t held;                /* [8] the buttons held */
            uint32_t pressed;             /* [9] … pressed this poll */
            uint32_t repeat;              /* [10] the held buttons, on the key repeat's beats */
            int32_t rep_x, rep_y;         /* [11] [12] the direction there (no button held): −1 left / up, 1 right / down */
        };
    };
} ginput;
_Static_assert(sizeof(ginput) == 52 && __builtin_offsetof(ginput, held) == 0x20, "ginput");
extern gframe_refs g_gframe;

void timer_hold(void);                    /* FUN_0040bce0 */
void timer_release(void);                 /* FUN_0040bd00 */
typedef struct gpump_refs {               /* the frame's own state (retail addresses in the comments) */
    uint32_t *iter;                       /* 0x56ee98 frames run (every 16th sleeps) */
    float *acc;                           /* 0x578c04 the sub-steps' accumulator: each whole one runs the environment */
    const int32_t *h559fa8;               /* 0x559fa8 (with the HUD's two hidden flags: the pause key held, not taken) */
    const uint8_t *steam_on, *steam_off;  /* 0x56eeac / 0x56eeae */
    const uint8_t *galaxy_on, *galaxy_ok; /* 0x56eead / 0x557840 */
    void (**steam_run)(void);             /* 0x56ec5c SteamAPI_RunCallbacks (resolved at startup) */
    void *(**galaxy_get)(void);           /* 0x56ec38 galaxy::api::GalaxyFactory::GetInstance */
} gpump_refs;
extern gpump_refs g_gpump;
typedef struct gpump_calls {              /* its callees, one per retail call site (rhost: retail call gates — for the ported
                                           * ones with gates of their own, into their hooks) */
    void (*device_reset)(void);           /* 0x40aebb → 0x40ae30 */
    int32_t (*frame_pre)(void);           /* 0x40aec5 → 0x4461d0 */
    void (*lag)(void);                    /* 0x40aedb → 0x4d3bf0 */
    void (*input_poll)(void);             /* 0x40af6f → 0x4d3fe0 */
    void (*pause_open)(int32_t a);        /* 0x40afcb → 0x446380 (cdecl) */
    void (*step)(void);                   /* 0x40affe → 0x4390c0 */
    uint8_t (*flush)(void);               /* 0x40b03e → 0x4dd9b0 */
    void (*sweep)(void);                  /* 0x40b043 → 0x436500 */
    void (*credits_update)(void);         /* 0x40b048 → 0x40bfc0 */
    void (*credits_draw)(void);           /* 0x40b04d → 0x40bd20 */
} gpump_calls;
extern gpump_calls g_gpump_calls;
extern uint32_t g_gpump_presents;         /* the port's own count of Presents (dev: DIORAMA_FRAMES; not retail state) */

int32_t frame_pre(void);                  /* FUN_004461d0 (cdecl; returns 0) */
int32_t pump_frame(void);                 /* FUN_0040ae90: one iteration of the pump */
void gstep_update(void);                  /* FUN_004390c0 (the update of one sub-step) */

typedef struct gpause_calls {             /* the menu toggle's unported callees, one per retail call site (rhost: retail call gates) */
    void *(*menu_new)(void *o);           /* 0x446411 → 0x49ba10 (thiscall: GoWndMain2's constructor) */
    void (*menu_open)(void *o, int32_t a);   /* 0x44642d → 0x49bb60 (thiscall) */
} gpause_calls;
extern gpause_calls g_gpause_calls;
void pause_toggle(int32_t a);             /* FUN_00446380 (cdecl): the main menu opened, or closed */
