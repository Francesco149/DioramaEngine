/* pacer.h — the frame pacer (retail `FUN_004dd2a0` / `FUN_004dd060` / `FUN_004dcf10` and the
 * stopwatch `FUN_004dcf70` / `FUN_004dcfc0`). Elapsed real time in 60ths of a second, clamped,
 * dealt out as sub-steps of at most one frame. docs/findings/in-process-retail-host.md "Pacing".
 *
 * Both state blocks have retail's exact layout (dx9: 0x56a030 and 0x5e64d0) and are reached
 * through pointers, so tools/rhost can bind the port to retail's own globals and compare the two
 * on identical state. */
#pragma once
#include <stdint.h>

typedef struct pacer_cfg {        /* retail 0x56a030 */
    float step;                   /* +0 flt_56A030: the current sub-step (≤ 1 frame) */
    float remaining;              /* +4 flt_56A034: frames left to deal out this iteration */
    float max;                    /* +8 flt_56A038: 60 / ClampInternalFrameRateMin (static 12.0) */
    float min;                    /* +C flt_56A03C: 60 / ClampInternalFrameRateMax (static 0.006) */
} pacer_cfg;

typedef struct pacer_state {      /* retail 0x5e64d0 */
    int64_t stamp;                /* +00 stopwatch origin (QPC, or timeGetTime) */
    uint32_t lag_t;               /* +08 last lag notification (ms) */
    uint32_t fps_t0;              /* +0C start of the current FPS second (ms) */
    uint32_t t_init;              /* +10 timeGetTime at init */
    uint32_t has_qpc;             /* +14 QueryPerformanceFrequency succeeded */
    int32_t frames_ceil;          /* +18 (int)ceil(frames measured) */
    float quant_acc;              /* +1C quantizer accumulator */
    int64_t last_qpc;             /* +20 */
    double freq;                  /* +28 QPC frequency */
    float quantum;                /* +30 frame quantum (0 = none) */
    uint32_t unk_34;              /* +34 */
    int32_t fps;                  /* +38 Presents counted in the last full second */
    uint32_t substeps;            /* +3C sub-steps dealt this iteration */
    uint32_t delta_ms;            /* +40 */
    uint32_t last_ms;             /* +44 */
    int32_t frames;               /* +48 Presents this second (the pump increments it) */
    int32_t lag;                  /* +4C pending "lagging" frames (each forces a 1.0 step) */
} pacer_state;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(pacer_cfg) == 16, "pacer_cfg");
_Static_assert(__builtin_offsetof(pacer_state, freq) == 0x28, "pacer_state.freq");
_Static_assert(__builtin_offsetof(pacer_state, fps) == 0x38, "pacer_state.fps");
_Static_assert(__builtin_offsetof(pacer_state, lag) == 0x4C, "pacer_state.lag");
#endif

extern pacer_cfg *g_pacer_cfg;
extern pacer_state *g_pacer;
/* 0x4d3bf0, called when the pacer falls behind (rarely: > 12 frames in one iteration) */
extern void (*g_pacer_on_lag)(void);

int pacer_measure(void);                       /* FUN_004dd060: returns 1 on a forced (lag) step */
int pacer_init(uint32_t min_fps, uint32_t max_fps);   /* FUN_004dd2a0 */
int pacer_substep(void);                       /* FUN_004dcf10 */
void pacer_stamp(void);                        /* FUN_004dcf70 */
uint32_t pacer_elapsed_ms(void);               /* FUN_004dcfc0 */
