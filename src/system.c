/* system.c — see system.h. */
#include "system.h"

uint32_t g_os_index;
void *g_scratch;
uint32_t g_scratch_cap;
void *g_scratch_owner;
uint32_t g_scratch_size;

/* FUN_004cf8f0: hand out the scratch block if it is free and big enough, else NULL */
void *scratch_take(uint32_t size)
{
    if (g_scratch_owner || g_scratch_cap < size) return NULL;
    g_scratch_size = size;
    g_scratch_owner = g_scratch;
    return g_scratch;
}

/* FUN_004cf920: release it (only the block itself; anything else is ignored) */
void *scratch_give(void *p)
{
    if (p && g_scratch_owner == p) {
        g_scratch_owner = NULL;
        g_scratch_size = 0;
    }
    return p;
}
