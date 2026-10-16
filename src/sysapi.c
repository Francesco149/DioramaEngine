/* sysapi.c — see sysapi.h. */
#include "sysapi.h"
#include "win32.h"
#include <stdlib.h>

#ifdef _WIN32
#include <mmsystem.h>
static uint32_t real_timeGetTime(void) { return timeGetTime(); }
static int real_qpc(int64_t *o) { LARGE_INTEGER v; int r = QueryPerformanceCounter(&v); *o = v.QuadPart; return r; }
static int real_qpf(int64_t *o) { LARGE_INTEGER v; int r = QueryPerformanceFrequency(&v); *o = v.QuadPart; return r; }
#else
#include <time.h>
static uint32_t real_timeGetTime(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
static int real_qpc(int64_t *o) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); *o = (int64_t)t.tv_sec * 10000000 + t.tv_nsec / 100; return 1; }
static int real_qpf(int64_t *o) { *o = 10000000; return 1; }
#endif

static void *real_new_arr(uint32_t n) { return malloc(n ? n : 1); }   /* MSVC new[](0) is a valid block */
static void real_delete_arr(void *p) { free(p); }

#ifdef _WIN32
#include <float.h>
static uint32_t real_SleepEx(uint32_t ms, int alertable) { return SleepEx(ms, alertable); }
static uint32_t real_control87(uint32_t v, uint32_t m) { return _control87(v, m); }
static int real_GetCursorPos(void *pt) { return GetCursorPos((POINT *)pt); }
#else
static uint32_t real_SleepEx(uint32_t ms, int alertable) { (void)ms; (void)alertable; return 0; }
static uint32_t real_control87(uint32_t v, uint32_t m) { (void)v; (void)m; return 0; }   /* host tests: no x87 control */
static int real_GetCursorPos(void *pt) { int32_t *p = pt; p[0] = p[1] = 0; return 1; }   /* host tests: at the origin */
#endif

sysapi_t g_sys = { real_timeGetTime, real_qpc, real_qpf, real_new_arr, real_delete_arr, real_SleepEx, real_control87,
                   real_GetCursorPos };
