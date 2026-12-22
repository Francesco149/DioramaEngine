/* ysf/d3dcore.h — the device files' leftovers with no C in Ys VI's port: the old Windows' profile folders
 * (Ys VI: 0x4f1100 / 0x4f0f40, unported there), the sound thread's start, the stream groups' release. */
#pragma once
#include "gsound.h"
#include <stdint.h>
#include <windows.h>

typedef struct dcore_refs {
    HANDLE *thread;                                         /* 0x601f58 */
    unsigned *tid;                                          /* 0x601f5c */
    const int32_t *priority;                                /* 0x601f68 (0: left as created) */
} dcore_refs;
extern dcore_refs g_dcore;

typedef struct dcore_calls {
    DWORD (WINAPI *module_name)(HMODULE m, LPSTR p, DWORD n);                   /* GetModuleFileNameA */
    unsigned char *(*rchr)(const unsigned char *s, unsigned c);                 /* 0x52fce5 __mbsrchr */
    int (*strnicmp_)(const char *a, const char *b, size_t n);                   /* 0x532c61 */
    HMODULE (WINAPI *load)(LPCSTR name);
    FARPROC (WINAPI *proc)(HMODULE m, LPCSTR name);
    BOOL (WINAPI *unload)(HMODULE m);
    HRESULT (WINAPI *sh_malloc)(void **m);
    HWND (WINAPI *desktop)(void);
    HRESULT (WINAPI *sh_folder)(HWND w, int csidl, void **pidl);                /* SHGetSpecialFolderLocation */
    BOOL (WINAPI *sh_path)(const void *pidl, LPSTR path);                       /* SHGetPathFromIDListA */
    uintptr_t (*thread_new)(void *sec, unsigned stack, unsigned (__stdcall *fn)(void *), void *arg, unsigned fl, unsigned *tid);   /* 0x532ff8 */
    unsigned (__stdcall *thread_fn)(void *arg);                                 /* 0x5145c0 the sound thread's routine */
    BOOL (WINAPI *thread_prio)(HANDLE t, int prio);
    void (*groups_free)(gs_bank *g);                                             /* 0x514393 → 0x5161b0 (EDI) */
} dcore_calls;
extern dcore_calls g_dcore_calls;

int32_t dc_folder_shell(char *out, const char *user, char *unused);             /* YSF_00528070 */
int32_t dc_folder_win9x(char *out, const char *user, char *unused);             /* YSF_005282a0 */
HRESULT dc_thread_start(void);                                                  /* YSF_00529950 */
void dc_groups_free(void *g);                                                   /* YSF_00514390 */
