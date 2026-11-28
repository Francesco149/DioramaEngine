/* rinput.h — the input poll (retail 0x4d3fe0, once per frame from the pump 0x40ae90): the devices' state into one of two
 * blocks, the cursor, the direction (keys, the pad's sticks or hat), the buttons through the key config, their press
 * edges, time stamps, the double tap and the key repeat — into one of two input slots (gframe.h ginput), flipped each
 * poll. Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "gframe.h"

struct IDirectInputDevice8A;

typedef struct rin_dev {                  /* 352 bytes: one poll of the devices (retail 0x5db290 [2], by the slot index) */
    uint8_t key[256];                     /* +0x000 the keyboard (DIK_ scancodes; bit 7 down) */
    int32_t m_x, m_y, m_z;                /* +0x100 the mouse (DIMOUSESTATE) */
    uint8_t m_btn[4];                     /* +0x10C (0 / 1 swapped with SM_SWAPBUTTON) */
    int32_t j_x, j_y, j_z, j_rx, j_ry, j_rz;   /* +0x110 the pad (DIJOYSTATE) */
    int32_t j_slider[2];                  /* +0x128 */
    uint32_t j_pov[4];                    /* +0x130 hundredths of a degree clockwise from up; −1 centred */
    uint8_t j_btn[32];                    /* +0x140 */
} rin_dev;
/* a binding (rinput_refs.bind) is a byte of the block: < 0x100 a key, 0x100..0x102 the mouse's buttons (m_btn), ≥ 0x107 the
 * pad's (j_btn[k − 0x107], read at k + 0x39), −1 none */
#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(rin_dev) == 0x160 && __builtin_offsetof(rin_dev, m_btn) == 0x10c, "rin_dev");
_Static_assert(__builtin_offsetof(rin_dev, j_x) == 0x110 && __builtin_offsetof(rin_dev, j_pov) == 0x130, "rin_dev");
_Static_assert(__builtin_offsetof(rin_dev, j_btn) == 0x140, "rin_dev");
#endif

typedef struct rinput_refs {              /* where its state lives (retail addresses in the comments) */
    int32_t *idx;                         /* 0x5db224 the current input slot (flipped by each poll) */
    ginput *slots;                        /* 0x5db228 [2] */
    rin_dev *dev;                         /* 0x5db290 [2] the devices' state, by the slot */
    struct IDirectInputDevice8A *const *kbd, *const *mouse, *const *pad;   /* 0x5dae14 / 0x5dae18 / 0x5dae24 (0: none) */
    const uint8_t *pad_on;                /* 0x569dc0 the pad is read (config; .data 1) */
    const int32_t *org;                   /* 0x5daba8 [2] the client area's screen origin (0x4cf230: ClientToScreen) */
    const int32_t *half_w;                /* 0x5dabb0 half the screen's width (0x4cf230) */
    const int32_t *client;                /* 0x569db8 [2] the client area's width, height (0x4cf1b0; .data 640, 480) */
    int32_t *wheel;                       /* 0x5db220 the wheel's delta (the window procedure's WM_MOUSEWHEEL; cleared here) */
    const uint8_t *swap_btn;              /* 0x5db138 GetSystemMetrics(SM_SWAPBUTTON) (0x4d3c20, 0x4d3e60) */
    const int32_t *bind;                  /* 0x5db190 [34] the key config (0x4d3e60): [0..10] buttons 0..10, [11..18] up, down,
                                           * left, right, up-left, up-right, down-left, down-right, [19] button 0x1000, [20..27]
                                           * [28..33] a second / third set for buttons 0..7 / 0..5 */
    uint32_t *dir_mem;                    /* 0x5db18c bit 0: up held without down, bit 1: left without right (last poll) */
    const int32_t *dz2;                   /* 0x5db130 the stick's dead zone (×1024, an int) squared (0x4d3b30) */
    const float *dz;                      /* 0x5db12c … ×1024 */
    const float *dz_scale;                /* 0x5db128 1 / (1024 − it) */
    const uint8_t *digital;               /* 0x5db550 the stick snaps to the 8 directions, magnitude 1 (config) */
    float *ang_tab;                       /* 0x5db554 [13] the directions' angles by dir (a function static, filled once) */
    uint32_t *ang_guard;                  /* 0x5db588 its guard (bit 0) */
    const uint8_t *mouse_fixed;           /* 0x5db139 the mouse's buttons 0 / 1 are buttons 0x10000 / 0x4000 (config) */
    uint32_t *dtap_n;                     /* 0x5db188 polls since button 0x1000's last release */
    const uint32_t *dtap_max;             /* 0x5db120 … at most for a double tap (0x800; config) */
    uint32_t *press_t;                    /* 0x5db140 [17] each button bit's last press (the pacer's last_ms, 0x5e6514) */
    uint32_t *rep_n;                      /* 0x5db218 the key repeat's polls (the lag step 0x4d3bf0 also clears it) */
} rinput_refs;
extern rinput_refs g_rinput;
extern int32_t rinput_idx;                /* the port's own build's slot index and slots (g_gframe's too) */
extern ginput rinput_slots[2];

typedef struct rinput_calls {             /* its ported callees, one per retail call site (defaults: the port's; rhost may
                                           * gate them to retail) */
    void (*devices)(rin_dev *d);          /* 0x4d401f → 0x4d09d0 */
    void (*stick)(float *angle, float *mag, int32_t *dir, float x, float y, float wx, float wy);   /* 0x4d4440 → 0x4d3f00 */
} rinput_calls;
extern rinput_calls g_rinput_calls;

extern const int8_t input_bind_base[3], input_bind_n[3];   /* .rdata 0x538c40 / 0x538c44: the button sets in bind */
extern const uint8_t stick_oct[8];        /* .rdata 0x538c28: an octant (0 left, 1 down-left, 2 down … 6 up, 7 up-left) → dir */

void input_poll(void);                    /* FUN_004d3fe0 (EAX 0, unused by the frame) */
void *input_lag_reset(void);              /* FUN_004d3bf0 (EAX the slots, unread) */
void input_clear(void);                   /* FUN_004d3bc0: the current slot's direction, magnitude and buttons cleared */
void input_devices(rin_dev *d);           /* FUN_004d09d0 (cdecl) */
void input_pad(void *buf);                /* FUN_004d0940 (cdecl): DIJOYSTATE, 0x50 bytes */
void input_kbd(void *buf);                /* FUN_004d08e0 (cdecl): 256 bytes */
void input_mouse(void *buf);              /* FUN_004d0890 (cdecl): DIMOUSESTATE, 16 bytes */
void stick_angle(float *angle, float *mag, int32_t *dir, float x, float y, float wx, float wy);   /* FUN_004d3f00 (cdecl) */
long double input_fsin(float x);          /* FUN_004d3e40 (stdcall; st0) */
long double input_fcos(float x);          /* FUN_004d3e50 (stdcall; st0) */
