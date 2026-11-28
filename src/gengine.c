/* gengine.c — the engine config and start-up (0x406960 → 0x4cff00, 0x4cd460), DirectSound's (0x4d6570). See gengine.h.
 * x87: no arithmetic here — the input block's float defaults are `fld dword` / `fld1` + `fstp dword` (0.35f, 0.5f, 1.0f
 * exactly); the EAX environment's {0, 1.0f} an integer 0 store and fld1 / fstp dword. */
#include "gengine.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "app.h"
#include "gcast.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "ini.h"
#include "pacer.h"
#include "rinput.h"
#include "strutil.h"
#include "sysapi.h"

/* ---------- the port's own build's state (tools/rhost binds every pointer to retail's) ---------- */

/* .rdata 0x5385a0 [131]: the key names 0x4d0a30 counts (DIK codes; 0x100.. the mouse's, 0x107.. the pad's) */
static const ge_key s_keys[131] = {
    { 0x1, "Esc" }, { 0x2, "1" }, { 0x3, "2" }, { 0x4, "3" }, { 0x5, "4" }, { 0x6, "5" }, { 0x7, "6" }, { 0x8, "7" },
    { 0x9, "8" }, { 0xa, "9" }, { 0xb, "0" }, { 0xc, "-" }, { 0xd, "=" }, { 0xe, "BackSpace" }, { 0xf, "Tab" },
    { 0x10, "Q" }, { 0x11, "W" }, { 0x12, "E" }, { 0x13, "R" }, { 0x14, "T" }, { 0x15, "Y" }, { 0x16, "U" }, { 0x17, "I" },
    { 0x18, "O" }, { 0x19, "P" }, { 0x1a, "[" }, { 0x1b, "]" }, { 0x1c, "Enter" }, { 0x1d, "L-Ctrl" }, { 0x1e, "A" },
    { 0x1f, "S" }, { 0x20, "D" }, { 0x21, "F" }, { 0x22, "G" }, { 0x23, "H" }, { 0x24, "J" }, { 0x25, "K" }, { 0x26, "L" },
    { 0x27, ";" }, { 0x28, "'" }, { 0x29, "`" }, { 0x2a, "L-Shift" }, { 0x2b, "_" }, { 0x2c, "Z" }, { 0x2d, "X" },
    { 0x2e, "C" }, { 0x2f, "V" }, { 0x30, "B" }, { 0x31, "N" }, { 0x32, "M" }, { 0x33, "," }, { 0x34, "." }, { 0x35, "/" },
    { 0x36, "R-Shift" }, { 0x37, "*" }, { 0x38, "L-Alt" }, { 0x39, "Space" }, { 0x3a, "CapsLock" }, { 0x3b, "F1" },
    { 0x3c, "F2" }, { 0x3d, "F3" }, { 0x3e, "F4" }, { 0x3f, "F5" }, { 0x40, "F6" }, { 0x41, "F7" }, { 0x42, "F8" },
    { 0x43, "F9" }, { 0x44, "F10" }, { 0x45, "NumLock" }, { 0x46, "ScrollLock" }, { 0x47, "Numpad 7" },
    { 0x48, "Numpad 8" }, { 0x49, "Numpad 9" }, { 0x4a, "Numpad -" }, { 0x4b, "Numpad 4" }, { 0x4c, "Numpad 5" },
    { 0x4d, "Numpad 6" }, { 0x4e, "Numpad +" }, { 0x4f, "Numpad 1" }, { 0x50, "Numpad 2" }, { 0x51, "Numpad 3" },
    { 0x52, "Numpad 0" }, { 0x53, "Numpad ." }, { 0x57, "F11" }, { 0x58, "F12" }, { 0x7d, "\\" }, { 0x90, "^" },
    { 0x91, "@" }, { 0x92, ":" }, { 0x9c, "Numpad Enter" }, { 0x9d, "R-Ctrl" }, { 0xb5, "Numpad /" },
    { 0xb7, "Print Screen" }, { 0xb8, "R-Alt" }, { 0xc5, "Pause" }, { 0xc7, "Home" }, { 0xc8, "Up" }, { 0xc9, "Page Down" },
    { 0xcb, "Left" }, { 0xcd, "Right" }, { 0xcf, "End" }, { 0xd0, "Down" }, { 0xd1, "Page Up" }, { 0xd2, "Insert" },
    { 0xd3, "Delete" }, { 0xdb, "L-Win" }, { 0xdc, "R-Win" }, { 0xdd, "Apps" }, { 0x100, "L-Button" },
    { 0x101, "R-Button" }, { 0x102, "M-Button" }, { 0x103, "---" }, { 0x104, "---" }, { 0x105, "---" }, { 0x106, "---" },
    { 0x107, "Button 1" }, { 0x108, "Button 2" }, { 0x109, "Button 3" }, { 0x10a, "Button 4" }, { 0x10b, "Button 5" },
    { 0x10c, "Button 6" }, { 0x10d, "Button 7" }, { 0x10e, "Button 8" }, { 0x10f, "Button 9" }, { 0x110, "Button 10" },
    { 0x111, "Button 11" }, { 0x112, "Button 12" }, { 0x113, "Button 13" }, { 0x114, "Button 14" }, { 0x115, "Button 15" },
    { 0x116, "Button 16" },
};
/* .rdata 0x5389b8 [34]: the key config's ini names (Assign{%s}) by bind slot */
static const ge_assign s_assign[34] = {
    { "KEY_ACTION", 0 }, { "KEY_JUMP", 1 }, { "KEY_SHOT", 2 }, { "KEY_USE", 3 }, { "KEY_MENU", 4 }, { "KEY_WALK", 5 },
    { "KEY_SWORD_REVD", 6 }, { "KEY_SWORD_REVU", 7 }, { "KEY_SWORD0", 8 }, { "KEY_SWORD1", 9 }, { "KEY_SWORD2", 10 },
    { "KEY_UP", 11 }, { "KEY_DOWN", 12 }, { "KEY_LEFT", 13 }, { "KEY_RIGHT", 14 }, { "KEY_UPLEFT", 15 },
    { "KEY_UPRIGHT", 16 }, { "KEY_DOWNLEFT", 17 }, { "KEY_DOWNRIGHT", 18 }, { "MOUSE_DIR", 19 }, { "PAD_ACTION", 20 },
    { "PAD_JUMP", 21 }, { "PAD_SHOT", 22 }, { "PAD_USE", 23 }, { "PAD_MENU", 24 }, { "PAD_WALK", 25 },
    { "PAD_SWORD_REVD", 26 }, { "PAD_SWORD_REVU", 27 }, { "MOUSE_ACTION", 28 }, { "MOUSE_JUMP", 29 }, { "MOUSE_SHOT", 30 },
    { "MOUSE_USE", 31 }, { "MOUSE_MENU", 32 }, { "MOUSE_WALK", 33 },
};
/* .data 0x569b98 [34]: the default codes (and the config tool's labels, .rdata 0x538594 …) */
static const ge_binddef s_bind_def[34] = {
    { 0x2c, "Attack/OK" }, { 0x2d, "Jump/Cancel" }, { 0x2e, "Use Special" }, { 0x2f, "Use Item" }, { 0x39, "Camp Menu" },
    { 0x2a, "Walk/Run" }, { 0x1f, "Prev. Sword" }, { 0x20, "Next Sword" }, { 0x2, "Sword 1" }, { 0x3, "Sword 2" },
    { 0x4, "Sword 3" }, { 0x48, "Move Up" }, { 0x50, "Move Down" }, { 0x4b, "Move Left" }, { 0x4d, "Move Right" },
    { 0x47, "Move Up-Left" }, { 0x49, "Move Up-Right" }, { 0x4f, "Move Dn-Left" }, { 0x51, "Move Dn-Right" },
    { 0x100, "Mouse Movement" }, { 0x107, "Attack/OK" }, { 0x108, "Jump/Cancel" }, { 0x109, "Use Special" },
    { 0x10a, "Use Item" }, { 0x110, "Camp Menu" }, { 0x10f, "Walk/Run" }, { 0x10b, "Prev. Sword" }, { 0x10e, "Next Sword" },
    { 0x103, "Attack/OK" }, { 0x101, "Jump/Cancel" }, { 0x104, "Use Special" }, { 0x102, "Use Item" },
    { 0x105, "Camp Menu" }, { 0x106, "Walk/Run" },
};
static const uint32_t s_rc_caps[2] = { 0x400, 0x100 };   /* .rdata 0x52c56c */
static const char s_base[] = "release\\";                 /* .rdata 0x52c560 */
static const GUID s_iid_listener = { 0x279afa84, 0x4981, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } };   /* .rdata
                                                           * 0x5483b8 */
static HWND s_hwnd;
static uint8_t s_windowed;
static nnk_vfs s_vfs;
static int32_t s_client[2] = { 640, 480 };
static IDirectSound8 *s_ds;
static uint8_t s_hw_static_only;
static IDirectSound3DListener *s_listener;
static DS3DLISTENER s_lis_params = { 0x40, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f },
                                     1.0f, 1.0f, 1.0f };
static gm_eaxl s_eaxl;

gengine_refs g_gengine = {
    &s_hwnd, &s_windowed, s_keys, s_assign, s_bind_def, s_rc_caps, s_base, &s_vfs, s_client,
    &s_ds, &s_hw_static_only, &s_listener, &s_lis_params, &s_eaxl, &s_iid_listener, ds_enum_dev,
};

/* PORT-DEBT(gengine-calls, stub, 0x4d5b90): the audio manager (0x4d5b90: the sound thread, the streams / banks), the EAX
 * listener's init (0x4eee40) and environment (0x4eee90) are not ported — the port's own build calls nothing there (no
 * sound thread, no EAX interface). The OS / COM / CRT calls: the real ones */
static void ini_sel(void *f, const char *s) { ini_select((ini *)f, s); }
static int32_t ini_int(void *f, const char *k, int32_t *o) { return ini_get_int((ini *)f, k, o); }
static int32_t ini_byte(void *f, const char *k, uint8_t *o) { return ini_get_byte((ini *)f, k, o); }
static int32_t ini_flt(void *f, const char *k, float *o) { return ini_get_float((ini *)f, k, o); }
static int32_t ini_guid(void *f, const char *k, uint8_t *o) { return ini_get_guid((ini *)f, k, o); }
static int32_t ini_str(void *f, const char *k, char *o, int32_t n, int32_t e) { return ini_get_str((ini *)f, k, o, n, e); }
static DWORD WINAPI cur_dir(DWORD n, LPSTR b) { return GetCurrentDirectoryA(n, b); }
static HMODULE WINAPI mod_handle(LPCSTR n) { return GetModuleHandleA(n); }
static HANDLE WINAPI cur_proc(void) { return GetCurrentProcess(); }
static BOOL WINAPI prio_class(HANDLE p, DWORD c) { return SetPriorityClass(p, c); }
static BOOL WINAPI proc_aff_get(HANDLE p, PDWORD_PTR pm, PDWORD_PTR sm) { return GetProcessAffinityMask(p, pm, sm); }
static BOOL WINAPI proc_aff_set(HANDLE p, DWORD_PTR m) { return SetProcessAffinityMask(p, m); }
static HANDLE WINAPI cur_thread(void) { return GetCurrentThread(); }
static DWORD_PTR WINAPI thread_aff(HANDLE t, DWORD_PTR m) { return SetThreadAffinityMask(t, m); }
static int32_t no_audio_mgr(ge_audio *a, DWORD_PTR m) { (void)a; (void)m; return 0; }
static HRESULT dsd_coop(IDirectSound8 *d, HWND w, DWORD l) { return IDirectSound8_SetCooperativeLevel(d, w, l); }
static HRESULT dsd_buffer(IDirectSound8 *d, LPCDSBUFFERDESC b, LPDIRECTSOUNDBUFFER *o, IUnknown *u)
{
    return IDirectSound8_CreateSoundBuffer(d, b, o, u);
}
static HRESULT dsb_format(IDirectSoundBuffer *b, const WAVEFORMATEX *wf) { return IDirectSoundBuffer_SetFormat(b, wf); }
static HRESULT dsd_caps(IDirectSound8 *d, DSCAPS *c) { return IDirectSound8_GetCaps(d, c); }
static HRESULT dsb_qi(IDirectSoundBuffer *b, REFIID iid, void **o) { return IDirectSoundBuffer_QueryInterface(b, iid, o); }
static HRESULT lis_all(IDirectSound3DListener *l, LPCDS3DLISTENER p, DWORD a) { return IDirectSound3DListener_SetAllParameters(l, p, a); }
static HRESULT lis_commit(IDirectSound3DListener *l) { return IDirectSound3DListener_CommitDeferredSettings(l); }
static void no_eax_init(gm_eaxl *x, IDirectSound8 *d, uint32_t r, uint32_t b) { (void)x; (void)d; (void)r; (void)b; }
static void no_eax_env(gm_eaxl *x, const float *e) { (void)x; (void)e; }
static HRESULT dsb_play(IDirectSoundBuffer *b, DWORD r, DWORD p, DWORD f) { return IDirectSoundBuffer_Play(b, r, p, f); }
static ULONG dsb_release(IDirectSoundBuffer *b) { return IDirectSoundBuffer_Release(b); }
#ifdef DIORAMA_RHOST                           /* rhost links no dsound: its gate table binds retail's imports */
#define GE_DS_ENUM NULL
#define GE_DS_CREATE NULL
#else
#define GE_DS_ENUM DirectSoundEnumerateA
#define GE_DS_CREATE DirectSoundCreate8
#endif

gengine_calls g_gengine_calls = {
    cur_dir, ini_sel, ini_int, ini_byte, ini_flt, ini_guid, ini_str,
    mod_handle, cur_proc, prio_class, cur_proc, proc_aff_get, cur_proc, proc_aff_set, cur_thread, thread_aff,
    nnk_mount_base, nnk_mount_overlay, nnk_mount_overlay, nnk_mount_overlay, no_audio_mgr,
    GE_DS_ENUM, dsd_coop, dsd_buffer, dsb_format, dsd_caps, dsb_qi, lis_all, lis_commit, no_eax_init, no_eax_env, dsb_play,
    dsb_release,
    GE_DS_CREATE,
};

void gengine_port_defaults(void)
{
#ifndef DIORAMA_RHOST                           /* rhost links no app.c */
    g_gengine.hwnd = &g_hwnd;                                                   /* app.c's */
    g_gengine.windowed = &g_windowed;
#endif
    nnk_vfs_ctor(g_gengine.vfs);                                                /* the CRT initializer 0x529c30's */
    g_gengine.client = (int32_t *)g_rinput.client;
    g_gengine.ds = (IDirectSound8 **)g_gsound.ds;
    g_gengine.hw_static_only = (uint8_t *)g_gsound.hw_static_only;
    g_gengine.listener = (IDirectSound3DListener **)g_gs_listener.listener;
    g_gengine.lis_params = g_gs_listener.params;
}

/* ================= the small ones ================= */

/* FUN_004d0a30 */
int32_t key_count(void) { return 0x83; }

/* FUN_004d0470: the pad the enumeration stops at (gboot.h pad_want 0x5daddc) */
int32_t pad_want_set(int32_t n)
{
    *g_gboot.pad_want = n;
    return n;
}

/* FUN_004c3680: spaces and tabs dropped in place; an SJIS lead byte (0x569930) and its successor copied whole — a lead
 * byte before the NUL copies the NUL and the walk goes on past it (retail's quirk) */
char *str_strip_ws(char *s)
{
    char *r = s, *w = s;
    for (char c = *r; c; c = *++r) {
        if (str_sjis_lead((uint8_t)c)) {
            *w++ = c;
            *w = *++r;
        } else if (c == ' ' || c == '\t') {
            continue;
        } else {
            *w = c;
        }
        w++;
    }
    *w = 0;
    return r;
}

/* ================= 0x406960 ================= */

/* FUN_00406960: [audio] (the music directory from the current one), [renderer] over the device defaults (0x4d2c90),
 * [kernel] (the frame-rate clamps, priority / affinity masks, window position), [input] (the key config: each slot's
 * Assign{name} matched by name, blanks dropped, case-insensitive, against the 131 key names; an empty value with FileIndex
 * present → −1), [debug] NoInitializeGameCtrl (no pad), [kernel] AccessArchiveViaMemoryMappedFile; the start-up block
 * (flags 0xE018B1, the renderer's 14 layer caps) to 0x4cff00, the collision tables after a success */
int32_t engine_config(void *f, char *err)
{
    const gengine_calls *c = &g_gengine_calls;
    ge_audio au;
    ge_incfg in;
    rcfg rc;
    memset(&au, 0, sizeof au);                                                  /* 0x406998 → _memset (0x128; depth 0x3c0) */
    memset(&in, 0, sizeof in);                                                  /* 0x4069ab → _memset (0xa4; depth 0x3cc) */
    rd_cfg_defaults(&rc);                                                       /* 0x4069ba (direct; depth 0x3b4) */
    rc.windowed = *g_gengine.windowed;
    rc.hwnd = *g_gengine.hwnd;
    c->cwd(0x104, au.music_dir);                                                /* 0x4069e5 */
    path_dir(au.music_dir, '\\');                                               /* 0x4069f5 (direct; depth 0x3bc) */
    strcat(au.music_dir, "release\\music\\");                                   /* .rdata 0x52c904 (15 bytes; inline, unbounded) */
    au.hwnd = *g_gengine.hwnd;
    au.bits = 16;
    au.channels = 2;
    au.rate = 44100;
    au.unk_1c = 0x130;
    au.wu_vorbis = 1;
    au.bgm_vol = 0x400;
    au.effect_vol = 0x400;
    au.soft_buffers = 0;
    c->ini_select(f, "audio");
    c->ini_get_int(f, "Device", &au.device);
    c->ini_get_int(f, "BgmVolume", &au.bgm_vol);
    c->ini_get_int(f, "EffectVolume", &au.effect_vol);
    c->ini_get_byte(f, "Reverb", &au.reverb);
    uint8_t play_bgm = 1, play_effect = 1;
    c->ini_get_byte(f, "PlayBgm", &play_bgm);
    c->ini_get_byte(f, "PlayEffect", &play_effect);
    if (!play_bgm && !play_effect) au.silent = 1;
    c->ini_get_byte(f, "UseWuVorbis", &au.wu_vorbis);
    c->ini_get_byte(f, "ForceSoftwareSoundBuffer", &au.soft_buffers);
    if (au.soft_buffers) au.reverb = 0;

    c->ini_select(f, "renderer");
    c->ini_get_int(f, "Device", &rc.device);
    c->ini_get_int(f, "Adapter", &rc.adapter);
    c->ini_get_int(f, "BackBufferWidth", &rc.bb_width);
    c->ini_get_int(f, "BackBufferHeight", &rc.bb_height);
    c->ini_get_byte(f, "BackBufferFormat32", &rc.bb_format32);
    c->ini_get_byte(f, "StretchAspect", &rc.stretch_aspect);
    c->ini_get_int(f, "RefreshRate", &rc.refresh_rate);
    c->ini_get_int(f, "MultiSampleType(dx9)", (int32_t *)&rc.msaa_type);
    c->ini_get_int(f, "MultiSampleQuality(dx9)", (int32_t *)&rc.msaa_quality);
    c->ini_get_int(f, "TextureFilter", (int32_t *)&rc.tex_filter);
    c->ini_get_int(f, "Anisotropy", (int32_t *)&rc.anisotropy);
    c->ini_get_byte(f, "ForceMultiThreaded", &rc.force_mt);
    c->ini_get_byte(f, "WaitVSync", &rc.wait_vsync);
    c->ini_get_byte(f, "TripleBuffer", &rc.triple_buffer);
    c->ini_get_byte(f, "CompressedTexture", &rc.compressed_tex);
    c->ini_get_byte(f, "LowResoTexture", &rc.lowreso_tex);
    c->ini_get_byte(f, "SortAlphaTexture", &rc.sort_alpha_tex);
    c->ini_get_byte(f, "ForceSoftwareVP", &rc.force_swvp);
    c->ini_get_guid(f, "DeviceIdentifier", (uint8_t *)&rc.device_id);
    c->ini_get_byte(f, "GammaEnable", &rc.gamma_enable);
    c->ini_get_float(f, "GammaValue", &rc.gamma);
    c->ini_get_byte(f, "WindVS", &rc.wind_vs);
    c->ini_get_byte(f, "WaterVS", &rc.water_vs);
    c->ini_get_byte(f, "CloudVS", &rc.cloud_vs);
    c->ini_get_byte(f, "PointLightVS", &rc.pointlight_vs);
    c->ini_get_byte(f, "Mipmap", &rc.mipmap);
    c->ini_get_byte(f, "DisableMovies", &rc.disable_movies);

    int32_t cmin = 5, cmax = 10000;
    c->ini_select(f, "kernel");
    c->ini_get_int(f, "ClampInternalFrameRateMin", &cmin);
    c->ini_get_int(f, "ClampInternalFrameRateMax", &cmax);
    if (cmax < 60) cmax = 60;
    else if (cmax > 10000) cmax = 10000;
    if (cmin > cmax) cmin = cmax;
    int32_t prio = 0, proc_aff = 0, thr_main = 0, thr_bgm = 0;
    c->ini_get_int(f, "ProcessPriorityClass", &prio);
    c->ini_get_int(f, "ProcessAffinityMask", &proc_aff);
    c->ini_get_int(f, "ThreadAffinityMask_Main", &thr_main);
    c->ini_get_int(f, "ThreadAffinityMask_BGM", &thr_bgm);
    int32_t pos_x = 0, pos_y = 0;
    c->ini_get_int(f, "WindowPosX", &pos_x);
    c->ini_get_int(f, "WindowPosY", &pos_y);

    in.c.dead_zone = 0.35f;                                                     /* .rdata 0x52c658 0x3eb33333 */
    in.c.unk_94 = 0.5f;                                                         /* .rdata 0x52c64c 0x3f000000 */
    in.c.devices = 15;
    in.c.dtap_max = 12;
    in.c.unk_98 = 1.0f;                                                         /* fld1 */
    in.c.mouse_fixed = 1;
    in.c.digital = 0;
    *g_gboot.pad_analog = 0;                                                    /* 0x5676b2 */
    c->ini_select(f, "input");
    c->ini_get_byte(f, "MouseButtonAlwaysOkCancel", &in.c.mouse_fixed);
    c->ini_get_byte(f, "PadAnalog", &in.c.digital);
    int32_t file_index = 0;
    const uint8_t has_index = c->ini_get_int(f, "FileIndex", &file_index) >= 0;
    const int32_t nkeys = key_count();                                          /* 0x406f1e (direct; depth 0x3cc) */
    for (int32_t i = 0; i < 34; i++) {
        char key[32], val[32], name[32];
        sprintf(key, "Assign{%s}", g_gengine.assign[i].name);                  /* 0x406f54 → _sprintf (CRT; depth 0x3d8) */
        in.c.bind[i] = g_gengine.bind_def[i].code;
        memset(val, 0, sizeof val);
        c->ini_get_str(f, key, val, 32, 0);
        if (val[0]) {
            str_strip_ws(val);                                                  /* 0x406fd8 (direct; depth 0x3d0) */
            for (int32_t k = 0; k < nkeys; k++) {
                strcpy(name, g_gengine.keys[k].name);                           /* (a byte loop, unbounded) */
                str_strip_ws(name);                                             /* 0x407012 (direct; depth 0x3d0) */
                if (crt_stricmp(val, name) == 0) {                              /* 0x407027 (direct; depth 0x3d8) */
                    in.c.bind[i] = g_gengine.keys[k].code;
                    break;
                }
            }
        } else if (has_index) {
            in.c.bind[i] = -1;                                                  /* (0xffffffff) */
        }
    }
    int32_t pad_id = 0;                                                         /* retail: uninitialized (NOTES.md) */
    c->ini_get_int(f, "GamePadID", &pad_id);
    pad_want_set(pad_id);                                                       /* 0x407087 (direct; depth 0x3d0) */
    c->ini_get_float(f, "DeadZone", &in.c.dead_zone);
    c->ini_get_float(f, "RunWalkThreshold", &in.c.unk_94);
    c->ini_get_float(f, "MouseSensitivity", &in.c.unk_98);
    c->ini_get_int(f, "DoubleClickFrame", (int32_t *)&in.c.dtap_max);
    uint8_t no_ctrl = 0;
    c->ini_select(f, "debug");
    c->ini_get_byte(f, "NoInitializeGameCtrl", &no_ctrl);
    if (no_ctrl) in.c.devices &= ~4u;
    uint8_t mapped = 1;
    c->ini_select(f, "kernel");
    c->ini_get_byte(f, "AccessArchiveViaMemoryMappedFile", &mapped);

    /* the renderer's layers (0x4da100): 14 × {by_depth, cap} */
    const uint32_t layers[28] = {
        0, 32, 0, 32, 0, 32, 0, 32, 1, 40, 0, 0x4000, 1, 0x4000,
        0, 32, 0, 0x2000, 1, 0x5000, 1, 0x800, 1, 0x3c000, 1, 0x500, 0, 0x1400,
    };
    ge_startup st;
    st.flags = 0xe018b1;
    st.hwnd = *g_gengine.hwnd;
    st.windowed = *g_gengine.windowed;
    st.pos_x = pos_x;
    st.pos_y = pos_y;
    st.rcfg = &rc;
    st.incfg = &in.c;
    st.audio = &au;
    st.rc_caps = g_gengine.rc_caps;
    st.layers = layers;
    st.base = g_gengine.base;
    st.map = mapped;
    st.clamp_min = (uint32_t)cmin;
    st.clamp_max = (uint32_t)cmax;
    st.priority = (uint32_t)prio;
    st.proc_aff = (uint32_t)proc_aff;
    st.thread_main = (uint32_t)thr_main;
    st.thread_bgm = (uint32_t)thr_bgm;
    const int32_t r = subsys_startup(&st, err);                                 /* 0x4072d6 (direct; depth 0x3d4) */
    if (r >= 0) cast_tables_init();                                             /* 0x4072e4 (direct; depth 0x3cc) */
    return r;
}

/* ================= 0x4cff00 ================= */

/* FUN_004cff00: the engine's window / windowed flag (fullscreen: the saved position = the block's), the window origin; the
 * priority class (above / below normal only from OS index 0xB on); the process affinity masked by the block's (from 0xB
 * on; 0 leaves it), the main thread's and the BGM thread's masks within it; the archives (base + three overlays); then
 * each subsystem the flags ask for, the first failure's text into err and its result returned. Both PlayBgm and
 * PlayEffect off drops DSound and AudioMgr (& ~0x820) */
int32_t subsys_startup(const ge_startup *a, char *err)
{
    const gengine_calls *c = &g_gengine_calls;
    const HINSTANCE hinst = (HINSTANCE)c->module(NULL);                         /* 0x4cff08 */
    uint32_t fl = a->flags;
    const HWND hwnd = a->hwnd;
    *g_gboot.eng_hwnd = hwnd;
    *g_gboot.eng_windowed = a->windowed != 0;
    if (!*g_gboot.eng_windowed) {
        g_gboot.win_pos[0] = a->pos_x;
        g_gboot.win_pos[1] = a->pos_y;
    }
    window_origin(hwnd);                                                        /* 0x4cff46 (direct; depth 0x1c) */
    const uint32_t pr = a->priority;
    if (pr && ((*g_gboot.os_index >= 0xb && (pr == 0x8000 || pr == 0x4000)) || pr == 0x80 || pr == 0x20 || pr == 0x40 ||
               pr == 0x100)) {
        const HANDLE p = c->prio_proc();                                        /* 0x4cff8b */
        c->prio_set(p, pr);                                                     /* 0x4cff8e */
    }
    DWORD_PTR pm = 0, sm = 0;                                                   /* retail: unset when the call fails (NOTES) */
    c->aff_get(c->aff_proc(), &pm, &sm);                                        /* 0x4cff9e, 0x4cffa1 */
    DWORD_PTR m = pm;
    if (*g_gboot.os_index >= 0xb) {
        m = a->proc_aff & pm;
        pm = m;
        if (m) {
            c->aff_set(c->aff_proc2(), m);                                      /* 0x4cffbe, 0x4cffc1 */
            m = pm;
        }
    }
    const DWORD_PTR tm = a->thread_main & m, bgm = a->thread_bgm & m;
    if (tm) c->thr_aff(c->thr_cur(), tm);                                       /* 0x4cffda, 0x4cffe1 */
    if (a->base) {
        int32_t r = c->mount_base(g_gengine.vfs, a->base, a->map);             /* 0x4cfffe (thiscall ECX 0x5dac28, its 4th
                                                                                 * argument 0 dropped; depth 0x24) */
        if (r < 0) {
            strcpy(err, "failed: release\\data.? not found(1).");
            return r;
        }
        r = c->mount_1201(g_gengine.vfs, "data_1201", a->map);              /* 0x4d002f (direct; depth 0x24) */
        if (r < 0) {
            strcpy(err, "failed: release\\data_1201.? not found(3).");
            return r;
        }
        r = c->mount_a00(g_gengine.vfs, "data_a00", a->map);               /* 0x4d0061 (direct; depth 0x24) */
        if (r < 0) {
            strcpy(err, "failed: release\\data_a00.? not found(3).");
            return r;
        }
        r = c->mount_us(g_gengine.vfs, "data_us", a->map);                /* 0x4d0092 (direct; depth 0x24) */
        if (r < 0) {
            strcpy(err, "failed: release\\data_us.? not found(2).");
            return r;
        }
    }
    int32_t r;
    if (fl & 1) {
        r = rd_init(a->rcfg);                                                   /* 0x4d00bd (direct; depth 0x1c) */
        if (r < 0) {
            strcpy(err, "failed: Subsys D3D::Initialize");
            return r;
        }
    }
    if (fl & 0x10) {
        r = dinput_init(hinst, *g_gboot.eng_hwnd, a->incfg->devices);           /* 0x4d00f7 (direct; depth 0x24) */
        if (r < 0) {
            strcpy(err, "failed: Subsys DInput::Initialize");
            return r;
        }
    }
    if (fl & 0x80) {
        r = input_config(a->incfg, *g_gboot.eng_windowed, *g_gboot.eng_hwnd);  /* 0x4d0136 (direct; depth 0x24) */
        if (r < 0) {
            strcpy(err, "failed: Subsys OS version");
            return r;
        }
        if (a->rcfg) {
            g_gengine.client[0] = a->rcfg->bb_width;
            g_gengine.client[1] = a->rcfg->bb_height;
        }
    }
    ge_audio *au = a->audio;
    if (au && au->silent) fl &= 0xfffff7dfu;
    if (fl & 0x20) {
        r = ds_init(au);                                                        /* 0x4d0192 (direct; depth 0x1c) */
        if (r < 0) {
            strcpy(err, "failed: Subsys DSound::Initialize");
            return r;
        }
    }
    if (fl & 0x800) {
        r = c->audio_mgr(a->audio, bgm);                                        /* 0x4d01c6 */
        if (r < 0) {
            strcpy(err, "failed: Subsys AudioMgr::Initialize");
            return r;
        }
    }
    if (fl & 0x1000) {
        r = rc_init(a->rc_caps);                                                /* 0x4d01f7 (direct; depth 0x1c) */
        if (r < 0) {
            strcpy(err, "failed: Subsys ResrcMgr::Initialize");
            return r;
        }
    }
    if (fl & 0x200000) {
        pacer_init(a->clamp_min, a->clamp_max);                                 /* 0x4d022c (direct; depth 0x20; AL unread) */
        frame_quantum(*g_gboot.eng_windowed);                                   /* 0x4d0239 (direct; depth 0x24) */
    }
    if (fl & 0x800000) {
        r = renderer_init(a->layers);                                           /* 0x4d024f (direct; depth 0x1c) */
        if (r < 0) {
            strcpy(err, "failed: Subsys Renderer::Initialize");
            return r;
        }
        view_defaults();                                                        /* 0x4d0272 (direct; depth 0x18) */
        const rcfg *rc = a->rcfg;
        glyph_init((int32_t)((uint32_t)rc->bb_width * 21u / 640u),              /* 0x4d02a1 (direct; depth 0x24): imul 21, the */
                   (int32_t)((uint32_t)rc->bb_height * 21u / 480u), 256);       /* unsigned divides by 640 / 480 */
    }
    return 0;
}

/* ================= 0x4cd460 ================= */

/* FUN_004cd460: the collision lists' blocks through retail's new[] (each count stored before its block; the sizes
 * overflow-checked to 0xffffffff, never here): 0x800 leaf pairs (8 bytes), 0x100 skip entries (4), 0x100 contacts (0x2c) */
void cast_tables_init(void)
{
    *g_gcast.cap = 0x800;                                                       /* 0x5dab78 */
    *g_gcast.pairs = g_sys.new_arr(0x800u * 8u);                                /* 0x4cd47b → 0x4f5c68 (depth 0x4) */
    *g_gcast_sweep.scap = 0x100;                                                /* 0x5dab6c */
    *g_gcast_sweep.skip = g_sys.new_arr(0x100u * 4u);                           /* 0x4cd4a5 (depth 0x8) */
    *g_gcast_sweep.hcap = 0x100;                                                /* 0x5dab60 */
    *g_gcast_sweep.hits = g_sys.new_arr(0x100u * 0x2cu);                        /* 0x4cd4cf (depth 0xc) */
}

/* ================= 0x4d6570 ================= */

/* FUN_004d5d00 (DirectSoundEnumerate's callback): at the configured Device's index the default device is created (the
 * GUID ignored: NULL) into 0x5dd710 — success stops the enumeration; else count and go on */
BOOL CALLBACK ds_enum_dev(LPGUID g, LPCSTR desc, LPCSTR mod, LPVOID ref)
{
    (void)g;
    (void)desc;
    (void)mod;
    ge_dsenum *e = ref;
    if (e->cfg->device == e->n && g_gengine_calls.ds_create(NULL, g_gengine.ds, NULL) >= 0) return FALSE;   /* 0x4d5d18 */
    e->n++;
    return TRUE;
}

/* FUN_004d6570: the device (enumerated to the configured one), priority cooperation; the primary buffer (3D) set to PCM
 * at the config's channels / rate / bits (the words: a rate over 0xffff truncated); the caps' hardware-3D-static-only flag;
 * the listener queried, its parameters set (deferred) and committed; Reverb: the EAX listener's init and, with an
 * interface, its environment {0, 1}; the primary played looping. The primary released either way; EAX the first failure
 * or 0 (no device after the enumeration: the enumeration's result) */
HRESULT ds_init(const ge_audio *a)
{
    const gengine_calls *c = &g_gengine_calls;
    IDirectSoundBuffer *prim = NULL;
    ge_dsenum ctx = { 0, a };
    HRESULT hr = c->ds_enum(g_gengine.ds_enum_cb, &ctx);                        /* 0x4d65a6 */
    if (hr >= 0 && *g_gengine.ds) {
        hr = c->ds_coop(*g_gengine.ds, a->hwnd, 2);                             /* 0x4d65cd */
        if (hr < 0) goto out;
        DSBUFFERDESC d;
        memset(&d, 0, sizeof d);
        d.dwSize = 0x24;
        d.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;                     /* 0x11 */
        hr = c->ds_buffer(*g_gengine.ds, &d, &prim, NULL);                      /* 0x4d6649 */
        if (hr < 0) goto out;
        WAVEFORMATEX wf;
        memset(&wf, 0, sizeof wf);
        const uint16_t ch = (uint16_t)a->channels, bits = (uint16_t)a->bits;
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = ch;
        wf.wBitsPerSample = bits;
        wf.nBlockAlign = (uint16_t)((uint16_t)(bits >> 3) * ch);                /* imul ax, cx (16-bit) */
        wf.nSamplesPerSec = (uint16_t)a->rate;                                  /* movzx word [cfg +0x14] */
        wf.nAvgBytesPerSec = wf.nSamplesPerSec * wf.nBlockAlign;
        hr = c->prim_format(prim, &wf);                                         /* 0x4d66b6 */
        if (hr < 0) goto out;
        DSCAPS caps;
        memset(&caps, 0, sizeof caps);                                          /* retail: only dwSize set (NOTES) */
        caps.dwSize = 0x60;
        c->ds_caps(*g_gengine.ds, &caps);                                       /* 0x4d66da */
        *g_gengine.hw_static_only = 0;
        if (caps.dwMaxHw3DStaticBuffers && !caps.dwMaxHwMixingStreamingBuffers) *g_gengine.hw_static_only = 1;
        hr = c->prim_qi(prim, g_gengine.iid_listener, (void **)g_gengine.listener);   /* 0x4d6708 */
        if (hr < 0) goto out;
        hr = c->lis_params(*g_gengine.listener, g_gengine.lis_params, DS3D_DEFERRED);   /* 0x4d6722 */
        if (hr < 0) goto out;
        c->lis_commit(*g_gengine.listener);                                     /* 0x4d6735 */
        if (a->reverb) {
            c->eax_init(g_gengine.eaxl, *g_gengine.ds, wf.nSamplesPerSec, wf.wBitsPerSample);   /* 0x4d6753 */
            const float env[2] = { 0.0f, 1.0f };                                /* (mov 0; fld1 / fstp dword) */
            if (g_gengine.eaxl->iface) c->eax_env(g_gengine.eaxl, env);         /* 0x5dd71c; 0x4d6774 */
        }
        c->prim_play(prim, 0, 0, DSBPLAY_LOOPING);                              /* 0x4d6787 */
        hr = 0;
    }
out:
    if (prim) c->prim_release(prim);                                            /* 0x4d6799 */
    return hr;
}
