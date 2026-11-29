/* gsstp.c — SSTP's detection and the crash reporter. See gsstp.h. */
#include "gsstp.h"
#include <string.h>
#include "crt_stdio.h"

static uint32_t s_sstp_port;
static char s_sstp_addr[12];
gsstp_refs g_gsstp = { &s_sstp_port, s_sstp_addr };
static DWORD WINAPI thread_of(HWND w, LPDWORD pid) { return GetWindowThreadProcessId(w, pid); }
gsstp_calls g_gsstp_calls = { OpenMutexA, CloseHandle, FindWindowA, CreateProcessA, GlobalAddAtomA, SendMessageA,
                              GlobalDeleteAtom, GetForegroundWindow, thread_of, AttachThreadInput, SystemParametersInfoA,
                              SetForegroundWindow };
#define C g_gsstp_calls

/* FUN_004ba200: OpenMutexA(MUTEX_ALL_ACCESS, FALSE, "sakura") (.rdata 0x5353c4), else "ssp" (0x5353c0); one found: closed,
 * 1; neither: 0 */
int32_t sstp_running(void)
{
    HANDLE h = C.open_mutex(0x1f0001, FALSE, "sakura");               /* 0x4ba213 */
    if (!h) {
        h = C.open_mutex(0x1f0001, FALSE, "ssp");                     /* 0x4ba224 */
        if (!h) return 0;
    }
    C.close(h);                                                       /* 0x4ba22d */
    return 1;
}

/* FUN_00406150: the port 9801 (0x56ec88) and "127.0.0.1" (.rdata 0x52c4f0: 10 bytes, a dword / dword / word copy) into
 * 0x56ec8c */
uint32_t sstp_addr(void)
{
    static const char a[10] = "127.0.0.1";
    *g_gsstp.port = 9801;
    memcpy(g_gsstp.addr, a, 10);
    uint32_t r;
    memcpy(&r, a, 4);
    return r;
}

/* FUN_004c7370: `w` to the front past the foreground lock — the foreground window's thread and w's attached (TRUE), the
 * lock timeout read (SPI 0x2000) and set to 0 (0x2001), SetForegroundWindow, the timeout put back, detached */
void window_force_front(HWND w)
{
    const DWORD fg = C.thread_of(C.fg_get(), NULL);                    /* 0x4c7377 / 0x4c7384 */
    const DWORD own = C.thread_of(w, NULL);                            /* 0x4c738f */
    C.attach(own, fg, TRUE);                                           /* 0x4c7397 */
    DWORD t = 0;   /* retail: the push ecx slot (unwritten when SPI fails) */
    C.spi(0x2000, 0, &t, 0);                                           /* 0x4c73b1 */
    C.spi(0x2001, 0, NULL, 0);                                         /* 0x4c73be */
    C.fg_set(w);                                                       /* 0x4c73c1 */
    C.spi(0x2001, 0, (PVOID)(uintptr_t)t, 0);                          /* 0x4c73d5 */
    C.attach(own, fg, FALSE);                                          /* 0x4c73db */
}

/* FUN_00407310 (/GS): the config tool's window "ClassYs6Config" (.rdata 0x52c92c) open: forced to the front (0x4c7370), the
 * text as a global atom sent (0x401, atom, strlen + 1) and deleted: 1. Else each of the tool's names (.rdata 0x52c924:
 * config.exe, config_dx9.exe) started as `%s -o -v"%s"` (0x52c914; sprintf into 300 bytes, cut at 255), default start-up
 * info (cb 0x44): the first that starts — its handles closed — 1; neither: 0 */
uint8_t crash_report(const char *text)
{
    static const char *const tools[2] = { "config.exe", "config_dx9.exe" };
    HWND w = C.find("ClassYs6Config", NULL);                          /* 0x407336 */
    if (w) {
        window_force_front(w);                                         /* 0x4073ef */
        const uint32_t n = (uint32_t)strlen(text);
        const ATOM a = C.atom_add(text);                               /* 0x40740c */
        C.send(w, 0x401, (WPARAM)(uint16_t)a, (LPARAM)(n + 1));        /* 0x407421 */
        C.atom_del(a);                                                 /* 0x407428 */
        return 1;
    }
    for (int i = 0; i < 2; i++) {
        char cmd[300];
        crt_sprintf(cmd, "%s -o -v\"%s\"", tools[i], text);           /* 0x40735f → 0x4f6444 */
        cmd[255] = 0;
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        memset(&si, 0, sizeof si);                                     /* 0x407375 → 0x4f6a50 */
        memset(&pi, 0, sizeof pi);
        si.cb = 0x44;
        if (C.create(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {   /* 0x4073b7 */
            C.close(pi.hThread);                                       /* 0x4073dc */
            C.close(pi.hProcess);                                      /* 0x4073e3 */
            return 1;
        }
    }
    return 0;
}
