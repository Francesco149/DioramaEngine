/* gsstp.h — the app's two outlets for a start-up failure text, and SSTP's detection (ini [kernel] SSTPEnable):
 *   0x4ba200 an SSTP host running (the mutex "sakura" or "ssp": the ukagaka desktop mascots), 0x406150 its address
 *   (127.0.0.1:9801 into 0x56ec8c / 0x56ec88 — the low byte non-zero = app_main's "send the text there");
 *   0x407310 the crash reporter: the config tool's window ("ClassYs6Config": brought forward 0x4c7370, the text as a
 *   global atom by message 0x401) or the config tool started (config.exe, then config_dx9.exe: `%s -o -v"text"`).
 * SSTP's send itself (0x4ba4f0 → 0x4ba240: Winsock to the mascot) is not ported (PORT-DEBT sstp-send). Every OS call
 * through gsstp_calls (rhost: retail's IAT slots). */
#pragma once
#include <stdint.h>
#include <windows.h>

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
} gsstp_calls;
extern gsstp_calls g_gsstp_calls;

int32_t sstp_running(void);               /* FUN_004ba200 (cdecl: 1 when an SSTP host's mutex exists, else 0) */
uint32_t sstp_addr(void);                 /* FUN_00406150 (cdecl: EAX the address's first dword, unread) */
uint8_t crash_report(const char *text);   /* FUN_00407310 (cdecl: AL 1 handed over / started, 0 not) */
void window_force_front(HWND w);          /* FUN_004c7370 (cdecl) */
