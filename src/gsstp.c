/* gsstp.c — SSTP's detection and the crash reporter. See gsstp.h. */
#include <winsock2.h>
#include "gsstp.h"
#include <string.h>
#ifdef DE_GAME_YSF
#include <stdio.h>
#define crt_sprintf sprintf
#else
#include "crt_stdio.h"
#endif

#ifdef DE_GAME_YSF                        /* Felghana: detection and address are inlined elsewhere (gapp.c) */
gsstp_calls g_gsstp_calls;
#else
static uint32_t s_sstp_port;
static char s_sstp_addr[12];
gsstp_refs g_gsstp = { &s_sstp_port, s_sstp_addr };
static DWORD WINAPI thread_of(HWND w, LPDWORD pid) { return GetWindowThreadProcessId(w, pid); }
gsstp_calls g_gsstp_calls = { OpenMutexA, CloseHandle, FindWindowA, CreateProcessA, GlobalAddAtomA, SendMessageA,
                              GlobalDeleteAtom, GetForegroundWindow, thread_of, AttachThreadInput, SystemParametersInfoA,
                              SetForegroundWindow,
                              WSAStartup, WSACleanup, socket, inet_addr, gethostbyname, htons, connect, send, recv, shutdown,
                              closesocket };
#endif
#define C g_gsstp_calls

#ifndef DE_GAME_YSF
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

#endif
/* FUN_004c7370 / YSF_0050a5c0: `w` to the front past the foreground lock — the foreground window's thread and w's attached (TRUE), the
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

#ifdef DE_GAME_YSF
#define CONFIG_CLASS "ClassYsFConfig"
#define SSTP_SENDER "Ysf_win"
#else
#define CONFIG_CLASS "ClassYs6Config"
#define SSTP_SENDER "Ys6_win"
#endif
/* FUN_00407310 / YSF_00408530 (/GS): the config tool's window "ClassYs6Config" (.rdata 0x52c92c) open: forced to the front (0x4c7370), the
 * text as a global atom sent (0x401, atom, strlen + 1) and deleted: 1. Else each of the tool's names (.rdata 0x52c924:
 * config.exe, config_dx9.exe) started as `%s -o -v"%s"` (0x52c914; sprintf into 300 bytes, cut at 255), default start-up
 * info (cb 0x44): the first that starts — its handles closed — 1; neither: 0 */
uint8_t crash_report(const char *text)
{
    static const char *const tools[2] = { "config.exe", "config_dx9.exe" };
    HWND w = C.find(CONFIG_CLASS, NULL);                          /* 0x407336 */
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

/* the local address .rdata 0x52c4f0 ("127.0.0.1", also 0x406150's), "localhost" 0x5353b0, "" 0x52c549 */
static const char s_local[] = "127.0.0.1";

/* FUN_004ba240 / YSF_00506ef0 (every argument but the script folded in): see gsstp.h */
int32_t sstp_post(const char *host, uint16_t port, const char *sender, const char *script, const char *opt)
{
    int32_t r = (int32_t)0x80004005;
    if (!host || !*host || !strcmp(host, s_local) || !strcmp(host, "localhost")) {
        HANDLE h = C.open_mutex(0x1f0001, FALSE, "sakura");               /* 0x4ba2ff */
        if (!h) {
            h = C.open_mutex(0x1f0001, FALSE, "ssp");                     /* 0x4ba310 */
            if (!h) return r;
        }
        C.close(h);                                                       /* 0x4ba31b */
    }
    char buf[2048], cp[2048], reply[200];
    memset(buf, 0, sizeof buf);                                           /* 0x4ba334 */
    strcpy(cp, host && *host ? host : s_local);
    const SOCKET s = C.ws_socket(2, 1, 0);                                /* 0x4ba36f */
    if (s == INVALID_SOCKET) return r;
    unsigned long a = C.ws_inet_addr(cp);                                 /* 0x4ba387 */
    if (a == INADDR_NONE) {
        const struct hostent *he = C.ws_gethost(cp);                      /* 0x4ba399 */
        if (!he) {
            C.ws_close(s);
            return r;
        }
        a = *(const unsigned long *)he->h_addr_list[0];
    }
    struct sockaddr_in name;
    name.sin_addr.s_addr = a;
    name.sin_family = 2;
    name.sin_port = C.ws_htons(port);                                     /* 0x4ba3c4 */
    memset(name.sin_zero, 0, sizeof name.sin_zero);
    if (C.ws_connect(s, (const struct sockaddr *)&name, 16) != SOCKET_ERROR) {   /* 0x4ba3e9 */
        const char *o = "";
        const size_t on = opt ? strlen(opt) : 0;
        char obuf[on + 16];                                               /* retail's _alloca(strlen + 16) */
        if ((int)on > 0) {
            crt_sprintf(obuf, "Options: %s\r\n", opt);                    /* 0x4ba429 */
            o = obuf;
        }
        crt_sprintf(buf, "SEND SSTP/1.1\r\nSender: %s\r\nScript: %s\\e\r\n%sCharset: SJIS\r\n\r\n", sender, script, o);   /* 0x4ba455 */
        if (C.ws_send(s, buf, (int)strlen(buf), 0) != SOCKET_ERROR) {    /* 0x4ba479 */
            for (int n = C.ws_recv(s, reply, 200, 0); n != 0 && n != SOCKET_ERROR; n = C.ws_recv(s, reply, 200, 0))   /* 0x4ba495 / 0x4ba4b4 */
                if (n < 200) reply[n] = 0;   /* retail: [n] = 0 even at 200 — past the buffer, onto the /GS cookie */
            r = 0;
        }
        C.ws_shutdown(s, 2);                                              /* 0x4ba4c3 */
    }
    C.ws_close(s);                                                        /* 0x4ba4ca */
    return r;
}

/* FUN_004ba4f0 / YSF_00507190: see gsstp.h */
int32_t sstp_send(const char *text)
{
    WSADATA d;
    if (C.ws_startup(0x101, &d)) return (int32_t)0x80004005;              /* 0x4ba50d */
    char sc[0x401];                                                       /* retail: 0x400 — an escape at 0x3fe ends at 0x400,
                                                                           * the /GS cookie's first byte */
    memcpy(sc, "\\h\\s0", 6);                                             /* .rdata 0x535430: overwritten from index 0 */
    uint32_t i = 0;
    for (const char *p = text;; p++) {
        const char c = *p;
        if (c == '\\') { sc[i++] = '\\'; sc[i++] = '\\'; }
        else if (c == '\n') { sc[i++] = '\\'; sc[i++] = 'n'; }
        else if (c == '\r') { sc[i++] = '\\'; sc[i++] = 'r'; }
        else if (c == '\t') { sc[i++] = '\\'; sc[i++] = 't'; }
        else {
            sc[i++] = c;
            if (!c) break;
        }
        if (i >= 0x3ff) {
            sc[i] = 0;
            break;
        }
    }
    const int32_t r = sstp_post(s_local, 9801, SSTP_SENDER, sc, "");      /* 0x4ba5fb */
    C.ws_cleanup();                                                       /* 0x4ba605 */
    return r;
}
