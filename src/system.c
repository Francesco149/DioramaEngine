/* system.c — see system.h. */
#include "system.h"
#ifdef _WIN32
#include "gcpu.h"
#endif
#include "rterror.h"
#include "crandom.h"
#include "sysapi.h"
#include "win32.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <mmsystem.h>
#endif

uint32_t g_os_index;
void *g_scratch;
uint32_t g_scratch_cap;
void *g_scratch_owner;
uint32_t g_scratch_size;
char g_os_name[400];
static int32_t s_period_refs;
static uint32_t s_tc[2], s_cwd_bps, s_bps, s_drive;
static const uint8_t s_corrupt;
system_refs g_system = { &g_os_index, &g_scratch, &g_scratch_cap, &g_scratch_owner, &g_scratch_size, g_os_name, &s_period_refs, s_tc,
                         &s_cwd_bps, &s_bps, &s_drive, &s_corrupt };

/* FUN_004cf8f0: hand out the scratch block if it is free and big enough, else NULL */
void *scratch_take(uint32_t size)
{
    const system_refs *r = &g_system;
    if (*r->scratch_owner || *r->scratch_cap < size) return NULL;
    *r->scratch_size = size;
    *r->scratch_owner = *r->scratch;
    return *r->scratch;
}

/* FUN_004cf920: release it (only the block itself; anything else is ignored) */
void *scratch_give(void *p)
{
    const system_refs *r = &g_system;
    if (p && *r->scratch_owner == p) {
        *r->scratch_owner = NULL;
        *r->scratch_size = 0;
    }
    return p;
}

#ifdef _WIN32
static void p_srand(uint32_t seed) { srand(seed); }
/* PORT-DEBT(new-handler, stub, 0x4cfc00): the port's own build installs no new handler / CRT mode (C++ runtime calls) */
static void *no_nh_set(void *fn) { (void)fn; return NULL; }
static int32_t no_nh_mode(int32_t m) { (void)m; return 0; }
system_calls g_system_calls = { GetVersionExA, (UINT (WINAPI *)(void *, UINT))timeGetDevCaps, timeBeginPeriod, p_srand, no_nh_set, NULL,
                                no_nh_mode, GetDiskFreeSpaceA, GetModuleFileNameA, GetDiskFreeSpaceA, GetDriveTypeA, VirtualAlloc };

/* FUN_004cfc00 / YSF_0050fd80: _set_new_handler(0x4cfbb0), the CRT's mode 1 (0x4fccfe) */
void sys_handlers(void)
{
    g_system_calls.nh_set(g_system_calls.nh_fn);
    g_system_calls.nh_mode(1);
}

/* FUN_004cf300 / YSF_0050f080: an OS index from GetVersionExA (NT 5+: by MINOR version only — an unmanifested
 * exe sees 6.2 on Windows 8+ ⇒ ".Net Server 2003 Family", index 16) and the display name */
void os_identify(void)
{
    char buf[100] = { 0 }, csd[160], tail[200] = { 0 };   /* retail: csd 50 bytes (a long service-pack string overflows it) */
    uint32_t *const idx = g_system.os_index;
    *idx = 0;
    OSVERSIONINFOA v; memset(&v, 0, sizeof v); v.dwOSVersionInfoSize = sizeof v;
    g_system_calls.ver(&v);
    if (v.dwPlatformId == VER_PLATFORM_WIN32s) {
        snprintf(buf, sizeof buf, "%d.%02d", (int)v.dwMajorVersion, (int)v.dwMinorVersion);
        *idx = 1;
    } else if (v.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS) {
        unsigned minor = (v.dwBuildNumber >> 16) & 0xff, build = v.dwBuildNumber & 0xffff;
        if (minor == 10) { strcpy(buf, "98"); *idx = 8; if (build == 2222) { strcpy(buf, "98 Second Edition"); *idx = 9; } }
        else if (minor == 90) { strcpy(buf, "Millennium Edition"); *idx = 10; }
        else if (!minor) {
            strcpy(buf, "95"); *idx = 3;
            if (build == 1111) { strcpy(buf, "95 OSR2"); *idx = 4; }
            else { strcpy(buf, "OSR2.1"); *idx = 5; }   /* retail's range test is always true */
        }
        snprintf(tail, sizeof tail, " (%d.%02d.%d)", (int)v.dwMajorVersion, (int)v.dwMinorVersion, (int)build);
    } else if (v.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        if (v.dwMajorVersion < 5) {
            snprintf(buf, sizeof buf, "NT %d.%d", (int)v.dwMajorVersion, (int)v.dwMinorVersion);
            *idx = v.dwMajorVersion >= 4 ? 7 : 2;
            snprintf(tail, sizeof tail, " (%d.%02d.%d)", (int)v.dwMajorVersion, (int)v.dwMinorVersion, (int)v.dwBuildNumber);
        } else {
            OSVERSIONINFOEXA x; memset(&x, 0, sizeof x); x.dwOSVersionInfoSize = sizeof x;
            g_system_calls.ver((OSVERSIONINFOA *)&x);
            if (x.dwMinorVersion == 0) {
                if (x.wProductType == VER_NT_WORKSTATION) { strcpy(buf, "2000 Professional"); *idx = 12; }
                else if (x.wProductType == VER_NT_SERVER) { strcpy(buf, "2000 Server"); *idx = 11; }
            } else if (x.dwMinorVersion == 1) {
                if (x.wProductType != VER_NT_WORKSTATION) { strcpy(buf, ".Net"); *idx = 13; }
                else if (x.wSuiteMask & VER_SUITE_PERSONAL) { strcpy(buf, "XP Home Edition"); *idx = 14; }
                else { strcpy(buf, "XP Professional"); *idx = 15; }
            } else if (x.dwMinorVersion == 2) { strcpy(buf, ".Net Server 2003 Family"); *idx = 16; }
            else { strcpy(buf, " Unknown"); *idx = 17; }
            memset(csd, 0, sizeof csd);
            if (x.szCSDVersion[0]) snprintf(csd, sizeof csd, " %s", x.szCSDVersion);
            snprintf(tail, sizeof tail, "%s (%d.%02d.%d)", csd, (int)x.dwMajorVersion, (int)x.dwMinorVersion, (int)x.dwBuildNumber);
        }
    }
    snprintf(g_system.os_name, 400, "Microsoft Windows %s%s", buf, tail);
}

/* FUN_004cf1e0 / YSF_0050ef80 (refcounted with the shutdown in 0x4cfa60): the timer period at its minimum, once */
void time_init_period(void)
{
    if (!*g_system.period_refs) {
        g_system_calls.tm_caps(g_system.tc, 8);
        g_system_calls.tm_begin(g_system.tc[0]);
        (*g_system.period_refs)++;
    }
}

/* FUN_004cfcf0 / YSF_0050f670 (the scratch block's size 0xa00000 folded in): system startup — the CPU (0x4ed790), the OS (Unsupported below index 8: RuntimeError line 241), the timer
 * period, the CRT's rand seeded and the game's RNG stepped (timeGetTime each), the CRT handlers (0x4cfc00), the disk's
 * sector size (the current drive's into 0x5dab80; the exe's "X:\" root: its size into 0x5dab88 and its drive type),
 * the scratch block (VirtualAlloc MEM_COMMIT), the corrupt-executable flag (line 310) */
void system_startup(uint32_t scratch_bytes)
{
    const system_calls *C = &g_system_calls;
    cpu_detect();                         /* 0x4cfd05 → 0x4ed790 (EAX unread) */
    os_identify();
    if (*g_system.os_index < 8) {
        char m[440]; snprintf(m, sizeof m, "Unsupported: %s", g_system.os_name);
        rt_throw(241, ".\\core\\system.cpp", m);
    }
    time_init_period();
    C->srand(g_sys.timeGetTime());
    random_discard(g_sys.timeGetTime() & 0xffffu);   /* retail passes a short */
    sys_handlers();
    DWORD spc = 0, fc, tc;
    C->disk_cwd(NULL, &spc, (LPDWORD)g_system.cwd_sector, &spc, &spc);
    char path[268];
    C->module(NULL, path, 0x104);
    path[3] = 0;
    if (path[1] == ':' && path[2] == '\\') {   /* (dword & 0xFFFF00) == 0x5C3A00 */
        DWORD bps = 0;
        if (C->disk_exe(path, &fc, &bps, &fc, &tc)) *g_system.bytes_per_sector = bps;
        *g_system.drive_type = C->drive(path);
    }
    if (scratch_bytes) {
        *g_system.scratch_cap = scratch_bytes;
        *g_system.scratch = C->valloc(NULL, scratch_bytes, MEM_COMMIT, PAGE_READWRITE);
    }
    if (*g_system.corrupt) rt_throw(310, ".\\core\\system.cpp", "Executable is is corrupted.");
}
#endif
