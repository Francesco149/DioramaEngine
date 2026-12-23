/* gpath.h — the profile's directories (retail `.\core\`): the save directory 0x4c72b0 ("user\<user name>\" with
 * common.ini UserProfileHere, else the per-user application data folder + "ys6_win\"), the folder pick 0x4d8b40 (by
 * GetVersionExA: NT 6+ SHGetKnownFolderPath 0x4f1050 unless the legacy flag 0x5dd76c; NT 4 / 5 and that flag: the shell's
 * special folder 0x4f1100; Win9x 0x4f0f40 — those two unported) and the known-folder query 0x4f1050 ("<Saved Games>
 * \FALCOM\"). Every Win32 call one gpath_calls field per retail call site (tools/rhost binds retail's IAT: rh_files.c's
 * hermetic overrides — its LoadLibraryA / GetProcAddress hand out the fake AppData root). */
#pragma once
#include <stdint.h>
#include <windows.h>

typedef struct gpath_refs {               /* retail addresses in the comments */
    const uint8_t *legacy;                /* 0x5dd76c NT 6+: the special-folder path 0x4f1100 instead of the known folder */
    const GUID *roaming;                  /* .rdata 0x53a8cc FOLDERID_SavedGames (both exes; the names here say roaming) */
} gpath_refs;
extern gpath_refs g_gpath;

typedef struct gpath_calls {              /* one per retail call site (depth below the function's entry ESP) */
    /* 0x4c72b0 (cdecl; sub esp 108h, cookie) */
    BOOL (WINAPI *us_user)(LPSTR b, LPDWORD n);           /* 0x4c72f7 → [0x52b020] GetUserNameA (256); depth 0x114 */
    /* 0x4d8b40 (cdecl; sub esp 9Ch, cookie, 4 pushes) */
    BOOL (WINAPI *ad_version)(LPOSVERSIONINFOA v);        /* 0x4d8b81 → [0x52b2a0] GetVersionExA (0x94 bytes); 0xb0 */
    int32_t (*ad_special_nt6)(char *out, const char *user, char *a4);   /* 0x4d8ba5 → 0x4f1100 (cdecl; unported); 0xb8 */
    int32_t (*ad_special_nt4)(char *out, const char *user, char *a4);   /* 0x4d8bc2 → 0x4f1100 (unported); 0xb8 */
    int32_t (*ad_win9x)(char *out, const char *user, char *a4);         /* 0x4d8bd4 → 0x4f0f40 (unported); 0xb8 */
    /* 0x4f1050 (cdecl; push ecx, 2 pushes) */
    HMODULE (WINAPI *ra_load)(LPCSTR name);               /* 0x4f1057 → [0x52b204] LoadLibraryA ("shell32.dll"); 0xc */
    FARPROC (WINAPI *ra_proc)(HMODULE m, LPCSTR name);    /* 0x4f1069 → [0x52b208] GetProcAddress ("SHGetKnownFolderPath") */
    BOOL (WINAPI *ra_free_fail)(HMODULE m);               /* 0x4f1074 → [0x52b124] FreeLibrary (no proc / it failed) */
    int (WINAPI *ra_wide)(UINT cp, DWORD fl, LPCWCH w, int nw, LPSTR m, int nm, LPCCH d, LPBOOL u);   /* 0x4f10b9 →
                                           * [0x52b128] WideCharToMultiByte (CP_ACP, 0, the path, −1, out, 256) */
    void (WINAPI *ra_cofree)(LPVOID p);                   /* 0x4f10ea → [0x52b468] CoTaskMemFree */
    BOOL (WINAPI *ra_free)(HMODULE m);                    /* 0x4f10f1 → [0x52b124] FreeLibrary */
} gpath_calls;
extern gpath_calls g_gpath_calls;

int32_t user_save_path(char *out, uint8_t here);                    /* FUN_004c72b0 (EAX: sprintf's count, or 0x4d8b40's) */
int32_t app_data_dir(char *out, const char *user, const char *sub, char *a4);   /* FUN_004d8b40: 0, or −1 */
int32_t roaming_app_data(char *out);                                /* FUN_004f1050: 0, or −1 */
