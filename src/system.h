/* system.h — retail `.\core\system.cpp`: OS identification, timer period, the unpack scratch
 * block, system startup. */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* DAT_005dac1c — OS version index set by the OS identification (0x4cf300); readers test
 * `>= 8` (supported) and `>= 0xB` (overlapped archive reads, priority/affinity knobs) */
extern uint32_t g_os_index;

/* the one unpack scratch block (VirtualAlloc'd at startup by FUN_004cfcf0) */
extern void *g_scratch;            /* DAT_005dab8c lpAddress */
extern uint32_t g_scratch_cap;     /* DAT_005dab9c */
extern void *g_scratch_owner;      /* DAT_005dab94 — the block while handed out, else 0 */
extern uint32_t g_scratch_size;    /* DAT_005dab98 — the size asked for */

void *scratch_take(uint32_t size);   /* FUN_004cf8f0 */
void *scratch_give(void *p);         /* FUN_004cf920 */

extern char g_os_name[400];          /* DAT_005dabb8 "Microsoft Windows …" */
void os_identify(void);              /* FUN_004cf300 */
void time_init_period(void);         /* FUN_004cf1e0 */
void system_startup(uint32_t scratch_bytes);   /* FUN_004cfcf0 */
