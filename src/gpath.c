/* gpath.c — see gpath.h. */
#include "gpath.h"
#include "retail_data.h"
#include <stdio.h>
#include <string.h>

static const uint8_t s_legacy;
#ifdef DE_GAME_YSF   /* the exe's own (src/retail_data.h): no copy in our binaries */
YSF_TABLE(0x5566c0, const GUID, s_roaming, ) = { 0x4C5C32FF, 0xBB9D, 0x43B0, { 0xB5, 0xB4, 0x2D, 0x72, 0xE5, 0x4E, 0xAA, 0xA4 } };
#else
RETAIL_STATIC(0x53a8cc, const GUID, s_roaming, ) = { 0x4C5C32FF, 0xBB9D, 0x43B0, { 0xB5, 0xB4, 0x2D, 0x72, 0xE5, 0x4E, 0xAA, 0xA4 } };
#endif
gpath_refs g_gpath = { &s_legacy, &s_roaming };

/* PORT-DEBT(profile-legacy, stub, 0x4f1100): the shell's special folder (SHGetSpecialFolderLocation, the fsetup.dll walk)
 * and the Win9x path 0x4f0f40 — NT 4 / 5, the legacy flag 0x5dd76c, Win9x; the port's own build fails them (−1) */
static int32_t no_folder(char *out, const char *user, char *a4) { (void)out; (void)user; (void)a4; return -1; }
static int WINAPI wide(UINT cp, DWORD fl, LPCWCH w, int nw, LPSTR m, int nm, LPCCH d, LPBOOL u)
{ return WideCharToMultiByte(cp, fl, w, nw, m, nm, d, u); }
gpath_calls g_gpath_calls = { GetUserNameA, GetVersionExA, no_folder, no_folder, no_folder, LoadLibraryA, GetProcAddress, FreeLibrary,
                              wide, CoTaskMemFree, FreeLibrary };

/* FUN_004c72b0 / YSF_0050a520: the user's name (GetUserNameA into a zeroed 256-byte buffer; failed: ""); `here`: "user\<name>\" (sprintf's
 * count), else the application data folder + "ys6_win\" ("ysf_win\") (0x4d8b40, the name and a NULL passed on) */
int32_t user_save_path(char *out, uint8_t here)
{
    char user[256];
    DWORD n = sizeof user;
    memset(user, 0, sizeof user);
    if (!g_gpath_calls.us_user(user, &n)) user[0] = 0;
    if (here) return sprintf(out, "user\\%s\\", user);
#ifdef DE_GAME_YSF
    return app_data_dir(out, user, "ysf_win\\", NULL);
#else
    return app_data_dir(out, user, "ys6_win\\", NULL);
#endif
}

/* FUN_004d8b40 / YSF_00512cc0: by GetVersionExA — NT 6+: the known folder (0x4f1050), or with the legacy flag the special folder (0x4f1100);
 * NT 4 / 5: the special folder; Win9x: 0x4f0f40; anything else reads an uninitialized local (the port: 0, success). Failed
 * (< 0): −1; else `sub` appended, 0 */
int32_t app_data_dir(char *out, const char *user, const char *sub, char *a4)
{
    OSVERSIONINFOA v;
    v.dwOSVersionInfoSize = 0x94;
    g_gpath_calls.ad_version(&v);
    int32_t r = 0;
    if (v.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        if (v.dwMajorVersion >= 6) r = *g_gpath.legacy ? g_gpath_calls.ad_special_nt6(out, user, a4) : roaming_app_data(out);
        else if (v.dwMajorVersion >= 4) r = g_gpath_calls.ad_special_nt4(out, user, a4);
    } else if (v.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS) {
        r = g_gpath_calls.ad_win9x(out, user, a4);
    }
    if (r < 0) return -1;
    strcat(out, sub);
    return 0;
}

/* FUN_004f1050 / YSF_005281f0: shell32's SHGetKnownFolderPath (looked up by name) for FOLDERID_SavedGames (KF_FLAG_CREATE 0x8000),
 * converted to the ANSI code page (256 bytes) + "\FALCOM\"; the wide string freed (CoTaskMemFree), the library too */
int32_t roaming_app_data(char *out)
{
    const gpath_calls *C = &g_gpath_calls;
    HMODULE m = C->ra_load("shell32.dll");
    if (!m) return -1;
    typedef HRESULT (WINAPI *kfp_t)(const GUID *, DWORD, HANDLE, PWSTR *);
    kfp_t kfp = (kfp_t)(void *)C->ra_proc(m, "SHGetKnownFolderPath");
    PWSTR w = NULL;
    if (!kfp || kfp(g_gpath.roaming, 0x8000, NULL, &w) < 0) {
        C->ra_free_fail(m);
        return -1;
    }
    C->ra_wide(CP_ACP, 0, w, -1, out, 256, NULL, NULL);
    strcat(out, "\\FALCOM\\");
    C->ra_cofree(w);
    C->ra_free(m);
    return 0;
}
