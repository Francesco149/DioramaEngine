/* gshot.h — the Print Screen screenshot 0x430410: the front buffer (a screen-sized A8R8G8B8 scratch surface) → the
 * window's client rect copied into an Image32 → handed to `config.exe -s` (Falcom's configuration tool writes the PNG)
 * through the named mapping "ys6_win_share" (+0 done flag, +4 pitch, +8 w, +12 h, +16 the file name, +96 the pixels);
 * retail sleeps (100 ms, alertable) until the tool sets the flag. */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <d3d9.h>
#include "image.h"

typedef struct gshot_refs {
    IDirect3DDevice9 *const *device;      /* 0x5da320 */
    const int32_t *bb_w, *bb_h;           /* 0x5da4e0 / 0x5da4e4: the source view's size */
} gshot_refs;
extern gshot_refs g_gshot;

typedef struct gshot_calls {
    uint32_t (*mkdirs)(const char *path, uint8_t strip_name);                 /* 0x43045c → 0x4c7740 */
    int32_t (*sprintf_)(char *buf, const char *fmt, ...);                      /* 0x43047e → _sprintf */
    uint8_t (*exists)(const char *path, uint32_t share);                      /* 0x43048d → 0x4c1cf0 */
    HWND (WINAPI *active)(void);
    HDC (WINAPI *get_dc)(HWND w);
    int (WINAPI *caps)(HDC dc, int i);
    int (WINAPI *release_dc)(HWND w, HDC dc);
    BOOL (WINAPI *client_rect)(HWND w, RECT *r);
    BOOL (WINAPI *client_to_screen)(HWND w, POINT *p);
    HANDLE (WINAPI *mapping)(HANDLE f, SECURITY_ATTRIBUTES *sa, DWORD prot, DWORD hi, DWORD lo, const char *name);
    void *(WINAPI *map_view)(HANDLE m, DWORD acc, DWORD hi, DWORD lo, SIZE_T n);
    BOOL (WINAPI *unmap)(const void *v);
    BOOL (WINAPI *close)(HANDLE h);
    HWND (WINAPI *find_window)(const char *cls, const char *name);
    LRESULT (WINAPI *send)(HWND w, UINT m, WPARAM wp, LPARAM lp);
    BOOL (WINAPI *create_process)(const char *app, char *cmd, SECURITY_ATTRIBUTES *pa, SECURITY_ATTRIBUTES *ta, BOOL inh,
                                  DWORD fl, void *env, const char *dir, STARTUPINFOA *si, PROCESS_INFORMATION *pi);
    DWORD (WINAPI *sleep_ex)(DWORD ms, BOOL alertable);
} gshot_calls;
extern gshot_calls g_gshot_calls;

int32_t gshot_capture(HWND h);                                   /* FUN_00430410 (cdecl) */
int32_t img_alloc(rimage *m, int32_t bpp, int32_t w, int32_t h);   /* FUN_004c2210 (thiscall, retn 0xc) */
