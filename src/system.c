/* system.c — see system.h. */
#include "system.h"
#include "rterror.h"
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

char g_os_name[400];

#ifdef _WIN32
/* FUN_004cf300: an OS index from GetVersionExA (NT 5+: by MINOR version only — an unmanifested
 * exe sees 6.2 on Windows 8+ ⇒ ".Net Server 2003 Family", index 16) and the display name */
void os_identify(void)
{
    char buf[100] = { 0 }, csd[160], tail[200] = { 0 };   /* retail: csd 50 bytes (a long service-pack string overflows it) */
    g_os_index = 0;
    OSVERSIONINFOA v; memset(&v, 0, sizeof v); v.dwOSVersionInfoSize = sizeof v;
    GetVersionExA(&v);
    if (v.dwPlatformId == VER_PLATFORM_WIN32s) {
        snprintf(buf, sizeof buf, "%d.%02d", (int)v.dwMajorVersion, (int)v.dwMinorVersion);
        g_os_index = 1;
    } else if (v.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS) {
        unsigned minor = (v.dwBuildNumber >> 16) & 0xff, build = v.dwBuildNumber & 0xffff;
        if (minor == 10) { strcpy(buf, "98"); g_os_index = 8; if (build == 2222) { strcpy(buf, "98 Second Edition"); g_os_index = 9; } }
        else if (minor == 90) { strcpy(buf, "Millennium Edition"); g_os_index = 10; }
        else if (!minor) {
            strcpy(buf, "95"); g_os_index = 3;
            if (build == 1111) { strcpy(buf, "95 OSR2"); g_os_index = 4; }
            else { strcpy(buf, "OSR2.1"); g_os_index = 5; }   /* retail's range test is always true */
        }
        snprintf(tail, sizeof tail, " (%d.%02d.%d)", (int)v.dwMajorVersion, (int)v.dwMinorVersion, (int)build);
    } else if (v.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        if (v.dwMajorVersion < 5) {
            snprintf(buf, sizeof buf, "NT %d.%d", (int)v.dwMajorVersion, (int)v.dwMinorVersion);
            g_os_index = v.dwMajorVersion >= 4 ? 7 : 2;
            snprintf(tail, sizeof tail, " (%d.%02d.%d)", (int)v.dwMajorVersion, (int)v.dwMinorVersion, (int)v.dwBuildNumber);
        } else {
            OSVERSIONINFOEXA x; memset(&x, 0, sizeof x); x.dwOSVersionInfoSize = sizeof x;
            GetVersionExA((OSVERSIONINFOA *)&x);
            if (x.dwMinorVersion == 0) {
                if (x.wProductType == VER_NT_WORKSTATION) { strcpy(buf, "2000 Professional"); g_os_index = 12; }
                else if (x.wProductType == VER_NT_SERVER) { strcpy(buf, "2000 Server"); g_os_index = 11; }
            } else if (x.dwMinorVersion == 1) {
                if (x.wProductType != VER_NT_WORKSTATION) { strcpy(buf, ".Net"); g_os_index = 13; }
                else if (x.wSuiteMask & VER_SUITE_PERSONAL) { strcpy(buf, "XP Home Edition"); g_os_index = 14; }
                else { strcpy(buf, "XP Professional"); g_os_index = 15; }
            } else if (x.dwMinorVersion == 2) { strcpy(buf, ".Net Server 2003 Family"); g_os_index = 16; }
            else { strcpy(buf, " Unknown"); g_os_index = 17; }
            memset(csd, 0, sizeof csd);
            if (x.szCSDVersion[0]) snprintf(csd, sizeof csd, " %s", x.szCSDVersion);
            snprintf(tail, sizeof tail, "%s (%d.%02d.%d)", csd, (int)x.dwMajorVersion, (int)x.dwMinorVersion, (int)x.dwBuildNumber);
        }
    }
    snprintf(g_os_name, sizeof g_os_name, "Microsoft Windows %s%s", buf, tail);
}

/* FUN_004cf1e0 (refcounted with the shutdown in FUN_004cfa60) */
static TIMECAPS g_tc; static int g_period_refs;
void time_init_period(void)
{
    if (!g_period_refs) {
        timeGetDevCaps(&g_tc, sizeof g_tc);
        timeBeginPeriod(g_tc.wPeriodMin);
        g_period_refs++;
    }
}

/* FUN_004cfcf0: system startup */
void system_startup(uint32_t scratch_bytes)
{
    /* PORT-DEBT(cpu-detect, stub, 0x4ed790): CPUID feature detection (and whatever it selects) */
    os_identify();
    if (g_os_index < 8) {
        char m[440]; snprintf(m, sizeof m, "Unsupported: %s", g_os_name);
        rt_throw(241, ".\\core\\system.cpp", m);
    }
    time_init_period();
    srand(g_sys.timeGetTime());
    /* PORT-DEBT(crandom-discard, stub, 0x4dee40): the CRandom generator and its time-seeded discard */
    (void)g_sys.timeGetTime();
    /* PORT-DEBT(new-handler, stub, 0x4cfc00): _set_new_handler / invalid-parameter handler */
    /* PORT-DEBT(disk-info, stub, 0x4cfcf0): GetDiskFreeSpaceA / GetDriveTypeA of the exe's drive */
    if (scratch_bytes) {
        g_scratch_cap = scratch_bytes;
        g_scratch = VirtualAlloc(NULL, scratch_bytes, MEM_COMMIT, PAGE_READWRITE);
    }
}
#endif
