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

/* the retail globals the ported functions read and write, behind pointers (defaults: the statics above; tools/rhost binds
 * them to retail's addresses, in the comments) */
typedef struct system_refs {
    uint32_t *os_index;                /* 0x5dac1c */
    void **scratch;                    /* 0x5dab8c */
    uint32_t *scratch_cap;             /* 0x5dab9c */
    void **scratch_owner;              /* 0x5dab94 */
    uint32_t *scratch_size;            /* 0x5dab98 */
    char *os_name;                     /* 0x5dabb8 [400] */
    int32_t *period_refs;              /* 0x5e6b28 the timer period's count (0x4cf1e0 / 0x4cf210) */
    uint32_t *tc;                      /* 0x5e6b20 TIMECAPS { wPeriodMin, wPeriodMax } */
    uint32_t *cwd_sector;              /* 0x5dab80 the current drive's sector size (GetDiskFreeSpaceA(NULL)) */
    uint32_t *bytes_per_sector;        /* 0x5dab88 the exe's drive's */
    uint32_t *drive_type;              /* 0x5dab84 the exe's drive (GetDriveTypeA) */
    const uint8_t *corrupt;            /* 0x5dac20 nonzero: "Executable is is corrupted." */
} system_refs;
extern system_refs g_system;

#ifdef _WIN32
#include <windows.h>
typedef struct system_calls {          /* one per retail call site (Win32: rhost binds retail's IAT; the CRT: retail's) */
    BOOL (WINAPI *ver)(LPOSVERSIONINFOA v);        /* 0x4cf362 / 0x4cf63d → [0x52b2a0] GetVersionExA (0x94, then 0x9c) */
    UINT (WINAPI *tm_caps)(void *tc, UINT n);      /* 0x4cf1f0 → [0x52b3b0] timeGetDevCaps (8) */
    UINT (WINAPI *tm_begin)(UINT ms);              /* 0x4cf1fc → [0x52b3ac] timeBeginPeriod (wPeriodMin) */
    void (*srand)(uint32_t seed);                  /* 0x4cfd7d → 0x4fb12b _srand (the CRT's per-thread seed) */
    void *(*nh_set)(void *fn);                     /* 0x4cfc05 → 0x4fcd52 _set_new_handler (C++) */
    void *nh_fn;                                   /* .text 0x4cfbb0 the handler (bad_alloc "nh:Cannot allocate memory") */
    int32_t (*nh_mode)(int32_t m);                 /* 0x4cfc0c → 0x4fccfe (the CRT's invalid-parameter / new mode, 1) */
    BOOL (WINAPI *disk_cwd)(LPCSTR r, LPDWORD spc, LPDWORD bps, LPDWORD fc, LPDWORD tc);   /* 0x4cfdbf → [0x52b0dc]
                                                    * GetDiskFreeSpaceA (NULL; the sector size into 0x5dab80) */
    DWORD (WINAPI *module)(HMODULE m, LPSTR p, DWORD n);   /* 0x4cfdd3 → [0x52b270] GetModuleFileNameA */
    BOOL (WINAPI *disk_exe)(LPCSTR r, LPDWORD spc, LPDWORD bps, LPDWORD fc, LPDWORD tc);   /* 0x4cfe21 (the exe's root) */
    UINT (WINAPI *drive)(LPCSTR r);                /* 0x4cfe3e → [0x52b0d8] GetDriveTypeA */
    LPVOID (WINAPI *valloc)(LPVOID a, SIZE_T n, DWORD t, DWORD p);   /* 0x4cfe64 → [0x52b0d4] VirtualAlloc (MEM_COMMIT,
                                                    * PAGE_READWRITE) */
} system_calls;
extern system_calls g_system_calls;
#endif
void sys_handlers(void);             /* FUN_004cfc00 */

void *scratch_take(uint32_t size);   /* FUN_004cf8f0 */
void *scratch_give(void *p);         /* FUN_004cf920 */

extern char g_os_name[400];          /* DAT_005dabb8 "Microsoft Windows …" */
void os_identify(void);              /* FUN_004cf300 */
void time_init_period(void);         /* FUN_004cf1e0 */
void system_startup(uint32_t scratch_bytes);   /* FUN_004cfcf0 */
