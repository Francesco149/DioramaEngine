/* win32_host.h — host (Linux, unit-test) stand-ins for the Win32 calls port modules make.
 * Only what the tested modules use; semantics follow the Win32 contracts closely enough for
 * the tests (file handles over stdio, mappings over a malloc'd copy). Never in the port build. */
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef void *HANDLE;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef int BOOL;
typedef const char *LPCSTR;
typedef void *LPVOID;
typedef const void *LPCVOID;

#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define GENERIC_READ 0x80000000u
#define FILE_SHARE_READ 0x1u
#define OPEN_EXISTING 3u
#define FILE_BEGIN 0u
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
#define FILE_FLAG_SEQUENTIAL_SCAN 0x08000000u
#define FILE_FLAG_RANDOM_ACCESS 0x10000000u
#define FILE_FLAG_OVERLAPPED 0x40000000u
#define PAGE_READONLY 0x2u
#define FILE_MAP_READ 0x4u
#define TRUE 1
#define FALSE 0

HANDLE CreateFileA(LPCSTR name, DWORD access, DWORD share, void *sa, DWORD disp, DWORD flags, HANDLE tmpl);
DWORD GetFileSize(HANDLE h, DWORD *hi);
BOOL ReadFile(HANDLE h, void *buf, DWORD n, DWORD *got, void *ov);
DWORD SetFilePointer(HANDLE h, LONG dist, LONG *hi, DWORD method);
BOOL CloseHandle(HANDLE h);
HANDLE CreateFileMappingA(HANDLE h, void *sa, DWORD prot, DWORD hi, DWORD lo, LPCSTR name);
LPVOID MapViewOfFile(HANDLE m, DWORD access, DWORD hi, DWORD lo, size_t n);
BOOL UnmapViewOfFile(LPCVOID p);
