/* ysf/bootwin.h — the start's parts Ys VI has not (or as functions of their own). */
#pragma once
#include <stdint.h>
#include <windows.h>

typedef struct ybootwin_refs {
    void *sstp_addr;                      /* 0x593270 sockaddr_in's first 14 bytes: AF_INET, port 9801, "127.0.0.1" as text */
    HANDLE (WINAPI *open_mutex)(DWORD access, BOOL inherit, LPCSTR name);          /* OpenMutexA */
    BOOL (WINAPI *close)(HANDLE h);                                                /* CloseHandle */
} ybootwin_refs;
extern ybootwin_refs g_ybootwin;
void yboot_sstp(void);
