/* pacer.c — the frame pacer. See pacer.h.
 * x87: retail computes in x87 registers at the thread's precision-control setting and rounds
 * to float exactly where it stores a float (fstp dword / fld). The port keeps the same
 * operation order: long double for register values, volatile float where retail stores. */
#include "pacer.h"
#include "retail_data.h"
#include "sysapi.h"
#include <math.h>

RETAIL_STATIC(0x56a030, pacer_cfg, s_cfg, ) = { 1.0f, 1.0f, 12.0f, 0.006f };   /* retail's static initializers */
static pacer_state s_st;
pacer_cfg *g_pacer_cfg = &s_cfg;
pacer_state *g_pacer = &s_st;
static void no_lag(void) {}
/* PORT-DEBT(pacer-lag-hook, stub, 0x4d3bf0): the lag notification is not ported yet */
void (*g_pacer_on_lag)(void) = no_lag;

static uint32_t abs32(int32_t v) { return v < 0 ? (uint32_t)-(uint32_t)v : (uint32_t)v; }   /* cdq; xor; sub */

/* FUN_004dd060 / YSF_00517530: measure the frames elapsed since the previous call (QPC Δ·60/freq, or
 * timeGetTime Δ·0.06), optionally quantize, clamp to [min, max] (lag mode above max), and set
 * up the sub-step dealer. Also rolls the per-second FPS counter. */
int pacer_measure(void)
{
    pacer_state *s = g_pacer;
    pacer_cfg *c = g_pacer_cfg;
    uint32_t prev = s->last_ms;
    uint32_t now = g_sys.timeGetTime();
    uint32_t delta = now - prev;
    s->last_ms = now;
    s->delta_ms = delta;
    if (abs32((int32_t)(now - s->fps_t0)) >= 1000u) {
        s->fps_t0 = now;
        s->fps = s->frames;
        if (s->frames < 0) s->fps = 0;
        s->frames = 0;
    }
    long double x;
    if (s->has_qpc) {
        int64_t pc;
        g_sys.QueryPerformanceCounter(&pc);
        int64_t d = pc - s->last_qpc;
        s->last_qpc = pc;
        x = (long double)d;
        x *= 60.0;                /* fmul m64 */
        x /= s->freq;             /* fdiv m64 */
    } else {
        x = (long double)(int32_t)delta;   /* fild m32 */
        if ((int32_t)delta < 0) x += 4294967296.0;
        x *= 0.06;
    }
    volatile float v11;           /* [esp+var_C] */
    float q = s->quantum;
    if (q == 0.0f) {
        v11 = (float)x;
    } else {
        v11 = 0.0f;
        volatile float t = (float)x, *acc = &s->quant_acc;   /* 0x4dd155 / 0x4dd16e: every round goes through memory (a float) */
        *acc = t + *acc;
        while (*acc >= q) {
            *acc = *acc - q;
            v11 = q + v11;
        }
    }
    float v = v11;
    if (c->max < v) {
        if (c->remaining <= 2.0f) {
            s->lag = 1;
            if ((int32_t)abs32((int32_t)(now - s->lag_t)) > 3000) {
                s->lag_t = now;
                g_pacer_on_lag();
            }
        }
        v11 = c->max;
        v = v11;
    }
    if (c->min > v) {
        v11 = c->min;
        v = v11;
    }
    int forced = 0;
    if (s->lag) {
        s->lag--;
        v11 = 1.0f;
        v = v11;
        forced = 1;
    }
    c->remaining = v;
    c->step = v;
    s->substeps = 0;
    volatile float cf = (float)ceil((double)v);
    s->frames_ceil = (int32_t)(int64_t)cf;   /* fistp qword with RC = chop, low dword */
    return forced;
}

/* FUN_004dd2a0 / YSF_00517450: QPC setup, the clamps from [kernel] ClampInternalFrameRateMin/Max, first measure */
int pacer_init(uint32_t min_fps, uint32_t max_fps)
{
    pacer_state *s = g_pacer;
    pacer_cfg *c = g_pacer_cfg;
    int64_t f;
    if (g_sys.QueryPerformanceFrequency(&f)) {
        s->has_qpc = 1;
        s->freq = (double)f;
        g_sys.QueryPerformanceCounter(&f);
        s->last_qpc = f;
    } else {
        s->has_qpc = 0;
        s->freq = 0.0;
        s->last_qpc = 0;
    }
    s->t_init = g_sys.timeGetTime();
    if (min_fps) {
        long double d = (long double)(int32_t)min_fps;
        if ((int32_t)min_fps < 0) d += 4294967296.0f;
        c->max = (float)(60.0L / d);
    }
    if (max_fps) {
        long double d = (long double)(int32_t)max_fps;
        if ((int32_t)max_fps < 0) d += 4294967296.0f;
        c->min = (float)(60.0L / d);
    }
    return pacer_measure();
}

/* FUN_004dcf10 / YSF_00517790: deal out the next sub-step (≤ 1 frame); 0 when nothing is left (the first call
 * of an iteration always deals one, possibly of 0 frames) */
int pacer_substep(void)
{
    pacer_state *s = g_pacer;
    pacer_cfg *c = g_pacer_cfg;
    float r = c->remaining;
    if (r == 0.0f && s->substeps > 0) return 0;
    s->substeps++;
    if (!(r <= 1.0f)) {           /* fcom: unordered takes this branch too */
        c->step = 1.0f;
        c->remaining = (float)(r - 1.0);
    } else {
        c->step = r;
        c->remaining = 0.0f;
    }
    return 1;
}

/* FUN_004dcf70: stopwatch start */
void pacer_stamp(void)
{
    pacer_state *s = g_pacer;
    if (s->has_qpc) {
        int64_t pc;
        g_sys.QueryPerformanceCounter(&pc);
        s->stamp = pc;
    } else {
        s->stamp = (int64_t)(uint64_t)g_sys.timeGetTime();
    }
}

/* FUN_004dcfc0 / YSF_005177f0: milliseconds since pacer_stamp (truncated) */
uint32_t pacer_elapsed_ms(void)
{
    pacer_state *s = g_pacer;
    if (!s->has_qpc) return g_sys.timeGetTime() - (uint32_t)s->stamp;
    int64_t pc;
    g_sys.QueryPerformanceCounter(&pc);
    long double x = (long double)(pc - s->stamp);
    x /= s->freq;
    x *= 1000.0;
    return (uint32_t)(int64_t)x;   /* fistp qword, RC = chop */
}
