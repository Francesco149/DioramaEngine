/* test_pacer.c — src/pacer.c on a scripted clock: sub-step dealing, clamps, quantizer, FPS
 * rollover, lag forcing, stopwatch. The values are exact in any x87 precision. */
#include "t.h"
#include "pacer.h"
#include "sysapi.h"

static uint32_t c_ms;
static int64_t c_qpc;
static int c_has_qpc = 1;
static uint32_t f_ms(void) { return c_ms; }
static int f_qpc(int64_t *o) { *o = c_qpc; return 1; }
static int f_qpf(int64_t *o) { *o = 6000000; return c_has_qpc; }
static int lag_calls;
static void on_lag(void) { lag_calls++; }

static void setup(void)
{
    static pacer_cfg cfg; static pacer_state st;
    cfg = (pacer_cfg){ 1.0f, 1.0f, 12.0f, 0.006f };
    st = (pacer_state){ 0 };
    g_pacer_cfg = &cfg; g_pacer = &st;
    g_sys.timeGetTime = f_ms; g_sys.QueryPerformanceCounter = f_qpc; g_sys.QueryPerformanceFrequency = f_qpf;
    g_pacer_on_lag = on_lag; lag_calls = 0;
    c_ms = 1000000; c_qpc = 6000000000LL; c_has_qpc = 1;
}
/* one pump iteration: frames of time elapse, measure, deal sub-steps */
static int iterate(int64_t qpc_ticks, uint32_t ms, float *steps, int max)
{
    c_qpc += qpc_ticks; c_ms += ms;
    pacer_measure();
    int n = 0;
    while (pacer_substep() && n < max) steps[n++] = g_pacer_cfg->step;
    return n;
}

TEST(pacer_one_frame_per_present)
{
    setup();
    CHECK_EQ(pacer_init(5, 10000), 0);        /* retail defaults: Min 5, Max 10000 */
    CHECK(g_pacer_cfg->max == 12.0f);
    CHECK(g_pacer_cfg->min == 0.006f);
    CHECK_EQ(g_pacer->has_qpc, 1);
    float st[16];
    for (int i = 0; i < 5; i++) {             /* rhost's clock: exactly 1/60 s per Present */
        int n = iterate(100000, 16, st, 16);
        CHECK_EQ(n, 1);
        CHECK(st[0] == 1.0f);
        CHECK_EQ(g_pacer->frames_ceil, 1);
    }
}

TEST(pacer_substeps_and_clamps)
{
    setup();
    pacer_init(5, 10000);
    float st[32];
    int n = iterate(250000, 41, st, 32);       /* 2.5 frames → 1, 1, 0.5 */
    CHECK_EQ(n, 3);
    CHECK(st[0] == 1.0f && st[1] == 1.0f && st[2] == 0.5f);
    CHECK_EQ(g_pacer->frames_ceil, 3);
    n = iterate(0, 0, st, 32);                 /* no time: still one (zero-length) sub-step */
    CHECK_EQ(n, 1);
    CHECK(st[0] == 0.006f);                    /* clamped up to min */
    n = iterate(2000000, 333, st, 32);         /* 20 frames: clamped to max 12, lag forced */
    CHECK_EQ(n, 1);
    CHECK(st[0] == 1.0f);                      /* the lag step */
    CHECK_EQ(lag_calls, 1);
    n = iterate(2000000, 333, st, 32);         /* still behind but within 3 s: no new notification */
    CHECK_EQ(lag_calls, 1);
}

TEST(pacer_quantizer)
{
    setup();
    pacer_init(5, 10000);
    g_pacer->quantum = 0.5f;
    float st[8];
    int n = iterate(130000, 21, st, 8);        /* 1.3 frames → whole quanta 1.0, 0.3 carried */
    CHECK_EQ(n, 1);
    CHECK(st[0] == 1.0f);
    n = iterate(30000, 5, st, 8);              /* 0.3 + 0.3 = 0.6 → 0.5 */
    CHECK(st[0] == 0.5f);
}

TEST(pacer_fps_second_and_no_qpc)
{
    setup();
    c_has_qpc = 0;
    pacer_init(0, 0);                          /* zero args leave the static clamps */
    CHECK_EQ(g_pacer->has_qpc, 0);
    CHECK(g_pacer->freq == 0.0);
    g_pacer->frames = 57;
    float st[4];
    iterate(0, 1000, st, 4);                   /* a second passed: fps = 57 */
    CHECK_EQ(g_pacer->fps, 57);
    CHECK_EQ(g_pacer->frames, 0);
    iterate(0, 50, st, 4);                     /* timeGetTime path: 50 ms · 0.06 = 3 frames */
    CHECK_EQ(g_pacer->frames_ceil, 3);
    pacer_stamp();
    c_ms += 1234;
    CHECK_EQ(pacer_elapsed_ms(), 1234);
}

TEST(pacer_stopwatch_qpc)
{
    setup();
    pacer_init(5, 10000);
    pacer_stamp();
    c_qpc += 6000000 * 3 + 5999;               /* 3.000999 s → 3000 ms (truncated) */
    CHECK_EQ(pacer_elapsed_ms(), 3000);
}
