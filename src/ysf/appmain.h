/* ysf/appmain.h — Felghana's WinMain and app_main (app_main.cpp; Ys VI's: gapp.c). */
#pragma once
#include <stdint.h>
#include "win32.h"
#include <dbghelp.h>

typedef void ysteam_comment(const char *t);
typedef void ysteam_dump(uint32_t code, void *ep, uint32_t build);
typedef struct yamain_refs {
    HINSTANCE *hinst;                     /* 0x593484 */
    uint8_t *in_pump;                     /* 0x5b67c7 the pump runs */
    uint8_t *quitting;                    /* 0x593375 set after the pump: a normal end */
    const uint8_t *steam_on, *steam_off;  /* 0x5bdc90, 0x5bdc92 */
    ysteam_comment **steam_comment;       /* 0x592764 SteamAPI_SetMiniDumpComment */
    ysteam_dump **steam_dump;             /* 0x592768 SteamAPI_WriteMiniDump */
} yamain_refs;
extern yamain_refs g_yamain;
typedef struct yamain_calls {
    HANDLE (WINAPI *process)(void);                                                /* 0x408739 GetCurrentProcess */
    BOOL (WINAPI *ws_set)(HANDLE p, SIZE_T mn, SIZE_T mx);                         /* 0x408740 SetProcessWorkingSetSize */
    DWORD (WINAPI *sleep)(DWORD ms, BOOL a);                                       /* 0x40876b SleepEx */
    BOOL (WINAPI *debugger)(void);                                                 /* 0x408a28 IsDebuggerPresent */
    DWORD (WINAPI *module)(HMODULE m, LPSTR p, DWORD n);                           /* 0x408896 GetModuleFileNameA */
    HANDLE (WINAPI *create)(LPCSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD d, DWORD f, HANDLE t);   /* 0x4088fc CreateFileA */
    DWORD (WINAPI *thread_id)(void);                                               /* 0x408915 GetCurrentThreadId */
    DWORD (WINAPI *process_id)(void);                                              /* 0x408950 GetCurrentProcessId */
    BOOL (WINAPI *dump)(HANDLE p, DWORD pid, HANDLE f, MINIDUMP_TYPE t, PMINIDUMP_EXCEPTION_INFORMATION e, PMINIDUMP_USER_STREAM_INFORMATION u,
                        PMINIDUMP_CALLBACK_INFORMATION c);                         /* 0x40895e MiniDumpWriteDump */
    BOOL (WINAPI *close)(HANDLE h);                                                /* 0x40897c 0x4089a7 CloseHandle */
} yamain_calls;
extern yamain_calls g_yamain_calls;
extern uint32_t g_yamain_esp;             /* ESP at app_main's entry: its SEH registration lies at − 0x10 (tools/rhost/ysf/hooks.c) */

int32_t yapp_main(HINSTANCE hinst, uint32_t esp);                                  /* YSF_004086c0 (esp: at its entry) */
int32_t yapp_winmain(HINSTANCE h, uint32_t esp);                                   /* YSF_004089f0 */
void ycrash_dump(uint32_t code, EXCEPTION_POINTERS *ep);                           /* YSF_00408800 */
