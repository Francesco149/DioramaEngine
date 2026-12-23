/* ed_ysf.h — Ys: The Oath in Felghana, ysf_win_dx9.exe (XSEED Steam 2020-02-19, md5 ce30313ea706dba1c974fbf29af03e8b).
 * See ed.h. "B" / "M" / "A" = the crosswalk's tier of the function pair the address comes from (tools/xgame/crosswalk.py);
 * each one read in the disassembly. */
#pragma once
#define ED_TAG     "ysf"
#define ED_EXE     "ysf_win_dx9.exe"
#define ED_PROFILE "ysf_win"
#define ED_INI     "ysf_win.ini"
#define ED_SHARE   "ysf_win_share"       /* 0x415780 */
#define ED_CONFIG_SHOT "config_dx9.exe -s"
/* rh_edition_t:   tag    SizeOfImage entry       d3d        device     hwnd slots              fps_frames mt_index   mt_state
 */
#define ED_EDITION { ED_TAG, 0x22b000u, 0x5325f4u, 0x596100u, 0x5960fcu, { 0x593488u, 0x596108u }, 0x5b8a18u, 0x601abcu, 0x601540u }
#define ED_COOKIE      0x5796e0u
#define ED_COOKIE_INIT 0x53dc55u         /* B */
#define ED_CPUID_FN    0x5270c0u         /* B: the same 26 bytes */
#define ED_CPUID_S     "0x5270c0"
#define ED_ERRNO       0x534c5cu         /* B */
#define ED_CLIENT_ORG  0x5b67ccu         /* 0x50efb0 (WM_MOVE): ClientToScreen's POINT */
#define ED_MOVIE_TEX_LO 0x40c5c0u        /* A 0x40c5c0 (← 0x425e00), A 0x40c7c0 (← 0x426000), 580 bytes */
#define ED_MOVIE_TEX_HI 0x40ca04u
/* the movie's code: open 0x40c140, release 0x40c4a0, sample update 0x40c530, copy 0x40c5c0, and GoWndDemo's two functions with its
 * inlined run / state calls: start 0x4c0f60, update 0x4c12c0. All reached by direct calls whose callers reload ecx. */
#define ED_SCRUB_AFTER { 0x40c140, 0x40c4a0, 0x40c530, 0x40c5c0, 0x4c0f60, 0x4c12c0, 0 }
#define ED_GUID_AT(va) (*(const GUID *)(uintptr_t)(va))
#define ED_GUID_LIT(...) (*(const GUID[]){ { __VA_ARGS__ } })
#define ED_CLSID_AMMultiMediaStream   ED_GUID_AT(0x55444cu)
#define ED_CLSID_FilterGraph          ED_GUID_AT(0x5543dcu)
#define ED_IID_IDirectDrawMediaStream ED_GUID_AT(0x5543fcu)
#define ED_MSPID_PrimaryVideo         ED_GUID_AT(0x55442cu)
#define ED_GUID_SysKeyboard           ED_GUID_AT(0x553d78u)
#define ED_GUID_SysMouse              ED_GUID_AT(0x553d68u)
#define ED_GUID_Axes                  ((const GUID *)(uintptr_t)0x553cd8u)
#define ED_GUID_Pov                   ED_GUID_AT(0x553d58u)
/* not in Felghana's image: the SDK's public values (dinput.h, dsound.h) */
#define ED_GUID_Button                ED_GUID_LIT(0xA36D02F0, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 })
#define ED_IID_IDirectSoundBuffer     ED_GUID_LIT(0x279AFA85, 0x4981, 0x11CE, { 0xA5, 0x21, 0x00, 0x20, 0xAF, 0x0B, 0xE5, 0x60 })
#define ED_IID_IDirectSoundBuffer8    ED_GUID_LIT(0x6825A449, 0x7524, 0x4D82, { 0x92, 0x0F, 0x50, 0xE3, 0x6A, 0xB3, 0xAB, 0x1E })
#define ED_IID_IDirectSound3DBuffer   ED_GUID_AT(0x553da8u)
#define ED_IID_IDirectSound3DListener ED_GUID_AT(0x553d98u)
/* the product (rh_product.c, docs/reference/vendor-exe.md): the one supported file, and how its messages name things */
#define ED_EXE_SIZE    1782784u
#define ED_EXE_SHA256  "94e33171740a94896fffde4c20a9c6c3ea43de69aa7fdf0b69a69e2002f7d393"
#define ED_EXE_BUILD   "Steam, 2020-02-19"
#define ED_EXE_RELEASE "the Steam release (app 207320, exe of 2020-02-19)"
#define ED_GAME_TITLE  "Ys: The Oath in Felghana"
#define ED_GAME_DIR    "Ys The Oath in Felghana"
#define ED_PRODUCT     "diorama-standalone-felghana"
#define ED_OTHER_EXE     "ys6_win_dx9.exe"
#define ED_OTHER_TITLE   "Ys VI"
#define ED_OTHER_PRODUCT "diorama-standalone"
#define ED_PRODUCT_LAD "standalone-felghana"
#define iat_override_ed iat_try          /* Felghana does not import: RegCreateKeyExA, GetTimeZoneInformation, FindFirstFileA,
                                          * TerminateThread, timeSetEvent, timeKillEvent */
