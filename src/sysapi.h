/* sysapi.h — the OS calls port code makes that rhost must be able to redirect.
 * In the port these point at the real APIs; tools/rhost rebinds them (its virtual clock) when
 * port functions run inside retail (shadow/replace hooks), so a port function sees exactly the
 * inputs retail's import table would have handed retail. */
#pragma once
#include <stdint.h>

typedef struct sysapi {
    uint32_t (*timeGetTime)(void);
    int (*QueryPerformanceCounter)(int64_t *out);      /* nonzero = success */
    int (*QueryPerformanceFrequency)(int64_t *out);
} sysapi_t;

extern sysapi_t g_sys;
