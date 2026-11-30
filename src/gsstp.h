/* gsstp.h — the app's two outlets for a start-up failure text, and SSTP's detection (ini [kernel] SSTPEnable):
 *   0x4ba200 an SSTP host running (the mutex "sakura" or "ssp": the ukagaka desktop mascots), 0x406150 its address
 *   (127.0.0.1:9801 into 0x56ec8c / 0x56ec88 — the low byte non-zero = app_main's "send the text there");
 *   0x407310 the crash reporter: the config tool's window ("ClassYs6Config": brought forward 0x4c7370, the text as a
 *   global atom by message 0x401) or the config tool started (config.exe, then config_dx9.exe: `%s -o -v"text"`).
 *   0x4ba4f0 SSTP's send of a failure text (escaped, through 0x4ba240: an SSTP/1.1 SEND request over WSOCK32 to the host).
 * Every OS call through gsstp_calls (rhost: retail's IAT slots). */
#pragma once
#include <stdint.h>
#include <windows.h>

struct WSAData;                           /* winsock2.h's (gsstp.c includes it; the header stays winsock-free) */
struct hostent;
struct sockaddr;

typedef struct gsstp_refs {
    uint32_t *port;                       /* 0x56ec88 SSTP's port (9801) */
    char *addr;                           /* 0x56ec8c [10] its address ("127.0.0.1": gapp.h's sstp flag = its low byte) */
} gsstp_refs;
extern gsstp_refs g_gsstp;

typedef struct gsstp_calls {              /* the imports (rhost: retail's IAT, addresses in the comments) */
    HANDLE (WINAPI *open_mutex)(DWORD a, BOOL inh, LPCSTR n);            /* 0x52b154 OpenMutexA */
    BOOL (WINAPI *close)(HANDLE h);                                      /* 0x52b240 CloseHandle */
    HWND (WINAPI *find)(LPCSTR cls, LPCSTR title);                       /* 0x52b304 FindWindowA */
    BOOL (WINAPI *create)(LPCSTR app, LPSTR cmd, LPSECURITY_ATTRIBUTES pa, LPSECURITY_ATTRIBUTES ta, BOOL inh, DWORD fl,
                          LPVOID env, LPCSTR dir, LPSTARTUPINFOA si, LPPROCESS_INFORMATION pi);   /* 0x52b23c CreateProcessA */
    ATOM (WINAPI *atom_add)(LPCSTR s);                                   /* 0x52b244 GlobalAddAtomA */
    LRESULT (WINAPI *send)(HWND w, UINT m, WPARAM wp, LPARAM lp);        /* 0x52b300 SendMessageA */
    ATOM (WINAPI *atom_del)(ATOM a);                                     /* 0x52b298 GlobalDeleteAtom */
    HWND (WINAPI *fg_get)(void);                                         /* 0x52b374 GetForegroundWindow */
    DWORD (WINAPI *thread_of)(HWND w, LPDWORD pid);                      /* 0x52b370 GetWindowThreadProcessId */
    BOOL (WINAPI *attach)(DWORD a, DWORD b, BOOL on);                    /* 0x52b36c AttachThreadInput */
    BOOL (WINAPI *spi)(UINT a, UINT b, PVOID p, UINT w);                 /* 0x52b368 SystemParametersInfoA */
    BOOL (WINAPI *fg_set)(HWND w);                                       /* 0x52b360 SetForegroundWindow */
    /* WSOCK32 (imported by ordinal) */
    int (WINAPI *ws_startup)(WORD v, struct WSAData *d);                       /* 0x52b3d4 WSAStartup (115) */
    int (WINAPI *ws_cleanup)(void);                                      /* 0x52b3d8 WSACleanup (116) */
    UINT_PTR (WINAPI *ws_socket)(int af, int type, int proto);             /* 0x52b3dc socket (23) */
    unsigned long (WINAPI *ws_inet_addr)(const char *cp);                /* 0x52b3e0 inet_addr (10) */
    struct hostent *(WINAPI *ws_gethost)(const char *name);              /* 0x52b3bc gethostbyname (52) */
    unsigned short (WINAPI *ws_htons)(unsigned short v);                               /* 0x52b3d0 htons (9) */
    int (WINAPI *ws_connect)(UINT_PTR s, const struct sockaddr *a, int n); /* 0x52b3cc connect (4) */
    int (WINAPI *ws_send)(UINT_PTR s, const char *b, int n, int fl);       /* 0x52b3e4 send (19) */
    int (WINAPI *ws_recv)(UINT_PTR s, char *b, int n, int fl);             /* 0x52b3c4 recv (16) */
    int (WINAPI *ws_shutdown)(UINT_PTR s, int how);                        /* 0x52b3c0 shutdown (22) */
    int (WINAPI *ws_close)(UINT_PTR s);                                    /* 0x52b3c8 closesocket (3) */
} gsstp_calls;
extern gsstp_calls g_gsstp_calls;

int32_t sstp_running(void);               /* FUN_004ba200 (cdecl: 1 when an SSTP host's mutex exists, else 0) */
uint32_t sstp_addr(void);                 /* FUN_00406150 (cdecl: EAX the address's first dword, unread) */
uint8_t crash_report(const char *text);   /* FUN_00407310 (cdecl: AL 1 handed over / started, 0 not) */
/* FUN_004ba4f0 (cdecl): WSAStartup(1.1) (failed: E_FAIL); the text escaped (\\ \n \r \t) into a 1 KiB script — over retail's
 * "\h\s0" prefix, which the loop's index 0 overwrites (quirk #88) — and sent (0x4ba240: "127.0.0.1", 9801, "Ys6_win", the
 * script, no options); WSACleanup; EAX 0x4ba240's (0 sent, E_FAIL not) */
int32_t sstp_send(const char *text);
/* FUN_004ba240 (cdecl): a local host (NULL, "", "127.0.0.1", "localhost") needs a running SSTP host's mutex (else E_FAIL);
 * a TCP socket to host:port (inet_addr, else gethostbyname's first address); connected: "SEND SSTP/1.1\r\nSender: %s\r\n
 * Script: %s\\e\r\n%sCharset: SJIS\r\n\r\n" (%s 3: "Options: <opt>\r\n" when opt is not empty) sent, the replies read in
 * 200-byte pieces until 0 / an error (each piece's end NUL-ed), 0; shut down (when sent or not), closed. EAX 0 / E_FAIL */
int32_t sstp_post(const char *host, uint16_t port, const char *sender, const char *script, const char *opt);
void window_force_front(HWND w);          /* FUN_004c7370 (cdecl) */
