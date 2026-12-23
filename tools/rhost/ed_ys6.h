/* ed_ys6.h — Ys VI: The Ark of Napishtim, ys6_win_dx9.exe (XSEED Steam 2018-04-12). See ed.h. */
#pragma once
#define ED_TAG     "dx9"
#define ED_EXE     "ys6_win_dx9.exe"
#define ED_PROFILE "ys6_win"             /* the folder under AppData\FALCOM\ */
#define ED_INI     "ys6_win.ini"
#define ED_SHARE   "ys6_win_share"       /* the screenshot's mapping, handed to… */
#define ED_CONFIG_SHOT "config.exe -s"
/* rh_edition_t:   tag    SizeOfImage entry       d3d        device     hwnd slots              fps_frames mt_index   mt_state */
#define ED_EDITION { ED_TAG, 0x1ed000u, 0x4fc75bu, 0x5da324u, 0x5da320u, { 0x56eea4u, 0x5da328u }, 0x5e6518u, 0x5e6a9cu, 0x5e6520u }
#define ED_COOKIE      0x56c064u         /* ___security_cookie; its complement follows */
#define ED_COOKIE_INIT 0x511b89u         /* ___security_init_cookie */
#define ED_CPUID_FN    0x4ece20u         /* the CPUID helper (mov eax,[ebp+0Ch] at +4, cpuid at +7) */
#define ED_CPUID_S     "0x4ece20"
#define ED_ERRNO       0x501280u         /* _errno */
#define ED_CLIENT_ORG  0x5daba8u         /* the window's client origin on the screen (x, y): WM_MOVE */
#define ED_MOVIE_TEX_LO 0x425e00u        /* the movie class's texture code: the per-frame copy, the first fill */
#define ED_MOVIE_TEX_HI 0x426241u
#define ED_SCRUB_AFTER { 0x425940, 0x425a10, 0x425a60, 0x425ab0, 0x425d70, 0x425e00, 0x426770, 0 }   /* Object_425A10 entry points */
/* interface GUIDs, read from retail's .rdata */
#define ED_GUID_AT(va) (*(const GUID *)(uintptr_t)(va))
#define ED_CLSID_AMMultiMediaStream   ED_GUID_AT(0x54a8dcu)
#define ED_CLSID_FilterGraph          ED_GUID_AT(0x54a9ccu)
#define ED_IID_IDirectDrawMediaStream ED_GUID_AT(0x54a88cu)
#define ED_MSPID_PrimaryVideo         ED_GUID_AT(0x54bf2cu)
#define ED_GUID_SysKeyboard           ED_GUID_AT(0x548128u)
#define ED_GUID_SysMouse              ED_GUID_AT(0x548118u)
#define ED_GUID_Axes                  ((const GUID *)(uintptr_t)0x548068u)   /* X Y Z Rx Ry Rz */
#define ED_GUID_Button                ED_GUID_AT(0x5480d8u)
#define ED_GUID_Pov                   ED_GUID_AT(0x5480f8u)
#define ED_IID_IDirectSoundBuffer     ED_GUID_AT(0x548388u)
#define ED_IID_IDirectSoundBuffer8    ED_GUID_AT(0x548398u)
#define ED_IID_IDirectSound3DBuffer   ED_GUID_AT(0x5483c8u)
#define ED_IID_IDirectSound3DListener ED_GUID_AT(0x5483b8u)
/* the product (rh_product.c, docs/reference/vendor-exe.md): the one supported file, and how its messages name things */
#define ED_EXE_SIZE    1510400u
#define ED_EXE_SHA256  "8f759b0238796d5eb978c2dd347b711ea9ac4087bde9e67732a01445e116b7ef"
#define ED_EXE_BUILD   "Steam 2683341"
#define ED_EXE_RELEASE "the Steam release (app 312540, build 2683341)"
#define ED_GAME_TITLE  "Ys VI"
#define ED_GAME_DIR    "Ys VI"             /* steamapps\common\… */
#define ED_PRODUCT     "diorama-standalone"
#define ED_OTHER_EXE     "ysf_win_dx9.exe"   /* the other game, whose folder a player may have put this product into */
#define ED_OTHER_TITLE   "Ys: The Oath in Felghana"
#define ED_OTHER_PRODUCT "diorama-standalone-felghana"
#define ED_PRODUCT_LAD "standalone"        /* the log's folder under LOCALAPPDATA\DioramaEngine */
#define iat_override_ed iat_override     /* imports the other game lacks */
