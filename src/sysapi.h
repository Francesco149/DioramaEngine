/* sysapi.h — the OS calls port code makes that rhost must be able to redirect.
 * In the port these point at the real APIs; tools/rhost rebinds them (its virtual clock) when
 * port functions run inside retail (shadow/replace hooks), so a port function sees exactly the
 * inputs retail's import table would have handed retail.
 *
 * new_arr / delete_arr = retail's CRT `operator new[]` / `delete[]`: a port function that owns a
 * heap block retail also sees (stores the pointer in its globals, frees it) allocates through
 * these, so under rhost the block comes from retail's own deterministic arena in the same
 * sequence (malloc / free in the port). */
#pragma once
#include <stdint.h>

typedef struct sysapi {
    uint32_t (*timeGetTime)(void);
    int (*QueryPerformanceCounter)(int64_t *out);      /* nonzero = success */
    int (*QueryPerformanceFrequency)(int64_t *out);
    void *(*new_arr)(uint32_t n);
    void (*delete_arr)(void *p);
    uint32_t (*SleepEx)(uint32_t ms, int alertable);   /* rhost: retail's import (its virtual timers fire there) */
    uint32_t (*control87)(uint32_t value, uint32_t mask);   /* the CRT's _control87 (rhost: retail's, 0x4f8054) */
    int (*GetCursorPos)(void *pt);                     /* a POINT (int32 x, y; screen pixels); nonzero = success
                                                        * (rhost: retail's import, 0x52b394) */
} sysapi_t;

extern sysapi_t g_sys;
