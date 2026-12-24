/* gboot.c — the boot path's remaining pieces (app_init 0x40a320's and the engine start-up 0x4cff00's callees). See gboot.h.
 * x87: retail's float / double stores forced (f32 / f64), long double between them — the arithmetic runs on the x87 under
 * the caller's control word (24-bit after CreateDevice), as retail's; int → float conversions are `fild` (+ 2^32 for the
 * unsigned ones: exact in long double); its constants written as the float / double values they are (hex in comments). */
#include "gboot.h"
#include "fild.h"
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "drawlist.h"
#include "gdata.h"
#include "gdamage.h"
#include "gdevice.h"
#include "gframe.h"
#include "ini.h"
#include "mbcs.h"
#include "pacer.h"
#include "rdevice.h"
#include "rinput.h"
#include "rscene.h"
#include "rterror.h"
#include "rtext.h"
#include "rview.h"
#include "strutil.h"
#include "system.h"
#include "sysapi.h"
#include "retail_data.h"
#ifdef DE_GAME_YSF
#include "ysf/cursor.h"
#endif

static inline float f32(long double x) { volatile float v = (float)x; return v; }
static inline double f64(long double x) { volatile double v = (double)x; return v; }
static inline float fbits(uint32_t b) { float f; memcpy(&f, &b, 4); return f; }

#ifndef DE_GAME_YSF   /* Felghana: only what its build uses so far; the state below is the port's own build's */
/* ---------- the port's own build's state (tools/rhost binds every pointer to retail's) ---------- */

static int32_t s_argc;
static char **s_argv;
static char s_pgm[MAX_PATH];
static char *s_pgmptr = s_pgm;
static HIMC s_himc;
static uint8_t s_blood = 2, s_save_slot, s_title_row, s_title_diff, s_title_ta, s_first_play, s_clear_flag, s_old_wing;
RETAIL_STATIC(0x5676b4, gb_names, s_names, ) = { "Adol Christin", "Adol", "Christin", " " };
static char s_dict[260];
static char s_delim[8] = " \t";
static uint8_t s_ff = 1, s_gamepad = 1, s_pad_analog, s_pad_on = 1, s_ff_on = 1, s_play_bgm = 1, s_play_effect = 1, s_reverb,
               s_dp3bump, s_show_fps, s_lowreso_shadow, s_render_shadow = 1;
static const char *const s_ach_nightmare = "CLEAR_NIGHTMARE", *const s_ach_napishtim = "BOSS_NAPISHTIM",
                         *const s_ach_catastrophe = "CLEAR_CATASTROPHE";
static HWND s_eng_hwnd, s_in_hwnd, s_pad_hwnd;
static uint8_t s_eng_windowed, s_pad_first;
static int32_t s_win_pos[2], s_half_h, s_5db124, s_pad_found, s_pad_want;
static float s_5db21c;
static IDirectInput8A *s_di;
static DIDEVCAPS s_pad_caps;
static uint32_t s_pad_ff_axes;
static const uint32_t s_pad_enum_flags[1] = { DIEDFL_ATTACHEDONLY };
RETAIL_STATIC(0x569e68, D3DVIEWPORT9, s_overlay_vp, ) = { 0, 0, 640, 480, 0.0f, 1.0f };
RETAIL_STATIC(0x569e80, D3DVIEWPORT9, s_half_vp, ) = { 0, 0, 256, 256, 0.0f, 1.0f };

#ifdef DIORAMA_RHOST                           /* rhost scripts DirectInput itself and links no dinput8: rh_gboot.inc binds these */
#define GB_DF_MOUSE NULL
#define GB_DF_KBD NULL
#define GB_DF_JOY NULL
#define GB_DI_CREATE NULL
#define GB_IID_DI8 NULL
#define GB_GUID_MOUSE NULL
#define GB_GUID_KBD NULL
#define GB_IME_ASSOC NULL
#else
#define GB_DF_MOUSE &c_dfDIMouse
#define GB_DF_KBD &c_dfDIKeyboard
#define GB_DF_JOY &c_dfDIJoystick
#define GB_DI_CREATE DirectInput8Create
#define GB_IID_DI8 &IID_IDirectInput8A
#define GB_GUID_MOUSE &GUID_SysMouse
#define GB_GUID_KBD &GUID_SysKeyboard
#define GB_IME_ASSOC ImmAssociateContext
#endif
gboot_refs g_gboot = {
    &s_argc, &s_argv, &s_pgmptr, &g_os_index, &s_himc,
    &s_blood, &s_save_slot, &s_title_row, &s_title_diff, &s_title_ta, &s_first_play, &s_clear_flag, &s_old_wing, &s_names,
    s_dict, s_delim, &s_ff, &s_gamepad, &s_pad_analog, &s_pad_on, &s_ff_on, &s_play_bgm, &s_play_effect, &s_reverb,
    &s_dp3bump, &s_show_fps, &s_lowreso_shadow, &s_render_shadow, &s_ach_nightmare, &s_ach_napishtim, &s_ach_catastrophe,
    &s_eng_hwnd, &s_eng_windowed, s_win_pos, &s_half_h,
    &s_in_hwnd, &s_5db124, &s_5db21c,
    &s_di, GB_IID_DI8, GB_GUID_MOUSE, GB_GUID_KBD, GB_DF_MOUSE, GB_DF_KBD, GB_DF_JOY,
    s_pad_enum_flags, &s_pad_found, &s_pad_want, &s_pad_hwnd, &s_pad_caps, &s_pad_ff_axes, &s_pad_first,
    pad_enum_dev, pad_enum_axis,
    &s_overlay_vp, &s_half_vp,
};

/* .rdata 0x539074 [10]: the scene triangle lists' capacities (0x4da100; the loop ends at the string 0x539088) */
RETAIL_STATIC(0x539074, const uint16_t, s_tri_caps, [10]) = { 0xc00, 0x1000, 0x2000, 0x1000, 0x1000, 0x800, 0x800, 0x800, 0x800, 0x1000 };
/* .rdata 0x52cab4 (the source's SJIS name lost to '?' — compared as is) and 0x52ca9c (アドル＝クリスティン) */
RETAIL_STATIC(0x52cab4, const char, s_name_q, [22]) = "?A?h?????N???X?e?B?\x81g";
RETAIL_STATIC(0x52ca9c, const char, s_name_sjis, [21]) = "\x83\x41\x83\x68\x83\x8b\x81\x81\x83\x4e\x83\x8a\x83\x58\x83\x65\x83\x42\x83\x93";

void gboot_port_defaults(void)
{
    s_argc = __argc;
    s_argv = __argv;
    GetModuleFileNameA(NULL, s_pgm, sizeof s_pgm);
}

/* FUN_00406210: a "-R<state>" argument — with Steam up (0x56eeac set, 0x56eeae clear) its connection state through the
 * context's interface slot 21: on when atol(state) > 1, else off; without Steam nothing. Always 0 */
static const uint8_t s_no_steam;
static void *no_steam_ctx(const void *k) { (void)k; return NULL; }
static void no_conn(void *i, int32_t on) { (void)i, (void)on; }
gb_net g_gb_net = { &s_no_steam, &s_no_steam, NULL, atol, no_steam_ctx, no_conn };
int32_t net_state(const char *arg)
{
    const gb_net *n = &g_gb_net;
    if (!*n->steam_on || *n->steam_off) return 0;
    const int32_t on = n->atol_(arg) > 1;                                      /* 0x406227 */
    const uint8_t *ctx = n->steam_ctx(n->steam_key);                           /* 0x406239 / 0x406251 */
    void *iface;
    memcpy(&iface, ctx + 0x14, sizeof iface);
    n->conn_set(iface, on);                                                    /* 0x40624c / 0x406264 */
    return 0;
}

/* PORT-DEBT(gboot-calls, stub, 0x4bfc80): the achievements query (0x4bfc80), the
 * viewport matrix (0x4c5140), the screen scales (0x4d9210), the triangle lists' blocks (0x4f12e0) and the heap touch
 * (0x4cfc20; NT 5 and older only) are not ported — the port's own build calls nothing there (the lists
 * get no vertex block). The OS / COM / CRT calls: the real ones */
static void ini_sel(void *f, const char *s) { ini_select((ini *)f, s); }
static int32_t ini_byte(void *f, const char *k, uint8_t *o) { return ini_get_byte((ini *)f, k, o); }
static int32_t ini_str(void *f, const char *k, char *o, int32_t n, int32_t e) { return ini_get_str((ini *)f, k, o, n, e); }
static void no_ach(const char *n, uint8_t *got) { (void)n; (void)got; }
static unsigned char *mbs_chr(const unsigned char *s, unsigned c) { return mbcs_chr(s, c); }
static unsigned char *mbs_rchr(const unsigned char *s, unsigned c) { return mbcs_rchr(s, c); }
static void *op_new(uint32_t n) { return malloc(n); }
static void op_delete(void *p) { free(p); }
static void too_long(void) { abort(); }
static void no_touch(uint32_t pages) { (void)pages; }
#endif
static HRESULT di_enum(IDirectInput8A *di, DWORD cls, LPDIENUMDEVICESCALLBACKA cb, void *ref, DWORD fl)
{
    return IDirectInput8_EnumDevices(di, cls, cb, ref, fl);
}
static HRESULT di_dev(IDirectInput8A *di, REFGUID g, IDirectInputDevice8A **out, IUnknown *outer)
{
    return IDirectInput8_CreateDevice(di, g, out, outer);
}
static HRESULT dev_format(IDirectInputDevice8A *d, const DIDATAFORMAT *f) { return IDirectInputDevice8_SetDataFormat(d, f); }
static HRESULT dev_coop(IDirectInputDevice8A *d, HWND w, DWORD fl) { return IDirectInputDevice8_SetCooperativeLevel(d, w, fl); }
static HRESULT dev_caps(IDirectInputDevice8A *d, DIDEVCAPS *c) { return IDirectInputDevice8_GetCapabilities(d, c); }
static HRESULT dev_prop(IDirectInputDevice8A *d, REFGUID p, const DIPROPHEADER *h) { return IDirectInputDevice8_SetProperty(d, p, h); }
static HRESULT dev_objs(IDirectInputDevice8A *d, LPDIENUMDEVICEOBJECTSCALLBACKA cb, void *ref, DWORD fl)
{
    return IDirectInputDevice8_EnumObjects(d, cb, ref, fl);
}
static HRESULT dev_acquire(IDirectInputDevice8A *d) { return IDirectInputDevice8_Acquire(d); }
#ifndef DE_GAME_YSF
static BOOL WINAPI ver_ex(OSVERSIONINFOA *vi) { return GetVersionExA(vi); }
#ifdef DIORAMA_RHOST
static BOOL WINAPI ime_off(DWORD tid) { (void)tid; return FALSE; }   /* rh_gboot.inc binds retail's import */
#else
static BOOL WINAPI ime_off(DWORD tid) { return ImmDisableIME(tid); }
#endif
static BOOL WINAPI client_rect(HWND w, RECT *r) { return GetClientRect(w, r); }
static BOOL WINAPI set_cwd(const char *p) { return SetCurrentDirectoryA(p); }
static BOOL WINAPI mk_dir(const char *p, SECURITY_ATTRIBUTES *sa) { return CreateDirectoryA(p, sa); }
static BOOL WINAPI to_screen(HWND w, POINT *p) { return ClientToScreen(w, p); }
static void WINAPI mem_status(MEMORYSTATUS *ms) { GlobalMemoryStatus(ms); }

gboot_calls g_gboot_calls = {
    net_state, ver_ex, ime_off, ver_ex, GB_IME_ASSOC, GB_IME_ASSOC,
    ini_sel, ini_byte, ini_str, no_ach, no_ach, no_ach, mbs_chr, mbs_chr, mbs_rchr, mbs_chr,
    client_rect, mbs_rchr, set_cwd, mbs_chr, mbs_chr, mk_dir,
    view_vp_matrix, rs_screen_scales, view_vp_matrix, trilist_alloc,
    op_new, too_long, op_delete,
    GetSystemMetrics, GB_DI_CREATE,
    di_enum, dev_format, dev_coop, dev_caps, dev_prop, dev_objs, pad_fx_create, dev_acquire,
    di_dev, dev_prop,
    di_dev, dev_coop, dev_format, dev_prop, dev_acquire,
    di_dev, dev_format, dev_coop, dev_acquire,
    to_screen, mem_status, GetProcessHeap, HeapCompact, no_touch,
};

/* ================= app_init 0x40a320's ================= */

#endif
/* FUN_00406270 / YSF_00405a50: every argument from argv[1] on must be "-R<state>" or "/R<state>" (the R case-insensitive, 0x4c3560;
 * 0x406210 takes what follows); anything else — or a negative state result after the last — throws RuntimeError("Wha? ->
 * " + argv[1], bounded 300: always the FIRST argument, whichever failed) with line 0 and no file. argc / argv are re-read
 * each pass */
int32_t cmdline_parse(void)
{
    int32_t r = 0;
    if (*g_gboot.argc < 2) return r;
    int32_t i = 1;
    if (*g_gboot.argc <= i) return r;
    do {
        char *a = (*g_gboot.argv)[i];
        const int32_t c0 = (int8_t)a[0];
        if (c0 != '-' && c0 != '/') goto bad;
        if (str_prefix_nocase(a + 1, "R") != 0) goto bad;                     /* 0x4062ce (direct; depth 0x548) */
        r = g_gboot_calls.net_state(a + 2);                                     /* 0x4062dc */
        i++;
    } while (i < *g_gboot.argc);
    if (r >= 0) return r;
bad:;
    char msg[308];
    strcpy(msg, "Wha? -> ");                                                    /* .rdata 0x52c4fc (9 bytes) */
    str_cat_n(msg, (*g_gboot.argv)[1], 300);                                    /* 0x40632e → 0x4c3520 (direct; depth 0x54c) */
    rt_throw(0, NULL, msg);                                                     /* 0x406349 → 0x4c4420 (0, NULL, msg), 0x40636a →
                                                                                 * _CxxThrowException (RuntimeError) */
}

/* FUN_00406840 / YSF_00405d60: on NT 6.0 and later the process's IME disabled (ImmDisableIME(0)). The version block's other fields are
 * read even when GetVersionExA fails (retail: stale stack; here zero) */
void ime_disable(void)
{
    OSVERSIONINFOA vi = { 0 };
    vi.dwOSVersionInfoSize = 148;
    g_gboot_calls.ver_ime_off(&vi);
    if (vi.dwPlatformId == 2 && vi.dwMajorVersion >= 6) g_gboot_calls.ime_disable(0);
}

/* FUN_004067b0 / YSF_00405cd0: before NT 6.0 only — restore: the saved context put back (when there is one); else the window's context
 * detached and saved (0x56eec8) */
void ime_attach(HWND hwnd, uint8_t restore)
{
    OSVERSIONINFOA vi = { 0 };
    vi.dwOSVersionInfoSize = 148;
    g_gboot_calls.ver_ime_ctx(&vi);
    if (vi.dwPlatformId == 2 && vi.dwMajorVersion >= 6) return;
    if (restore) {
        if (*g_gboot.himc) g_gboot_calls.ime_restore(hwnd, *g_gboot.himc);
        return;
    }
    *g_gboot.himc = g_gboot_calls.ime_detach(hwnd, NULL);
}

#ifndef DE_GAME_YSF
/* FUN_00407c70 (IniVersion 259 only): [game] — the title's picks, the clear flag (raised by the Steam / Galaxy achievements:
 * Nightmare cleared → 3, Napishtim beaten or Catastrophe cleared → at least 1), the player's name split into first / last at
 * a space or the AlternateNameSeparator (the default and the two Adol spellings reset it to "Adol Christin" and " "), the text
 * filter; [input], [audio], [renderer] flags (DP3Bump off without the device's DOT3) */
int32_t game_config(void *f)
{
    const gboot_calls *c = &g_gboot_calls;
    gb_names *n = g_gboot.names;
    c->ini_select(f, "game");
    c->ini_get_byte(f, "BloodyEffectLevel", g_gboot.blood);
    c->ini_get_byte(f, "SaveFileNo", g_gboot.save_slot);
    c->ini_get_byte(f, "TitleCursorIndex", g_gboot.title_row);
    c->ini_get_byte(f, "TitleGameDifficulty", g_gboot.title_diff);
    c->ini_get_byte(f, "TitleTimeAttackIndex", g_gboot.title_ta);
    c->ini_get_byte(f, "GameFirstPlay", g_gboot.first_play);
    uint8_t got = 0;
    c->ini_get_byte(f, "GameClearFlag", g_gboot.clear_flag);
    if (*g_gboot.clear_flag > 3) *g_gboot.clear_flag = 0;
    c->ach_nightmare(*g_gboot.ach_nightmare, &got);
    if (got && *g_gboot.clear_flag < 3) *g_gboot.clear_flag = 3;
    got = 0;
    c->ach_napishtim(*g_gboot.ach_napishtim, &got);
    if (got && *g_gboot.clear_flag < 1) *g_gboot.clear_flag = 1;
    got = 0;
    c->ach_catastrophe(*g_gboot.ach_catastrophe, &got);
    if (got && *g_gboot.clear_flag < 1) *g_gboot.clear_flag = 1;
    c->ini_get_byte(f, "OldAlmaWing", g_gboot.old_wing);

    uint8_t reset = 0;
    char str[52];
    strcpy(str, n->full);                                                       /* (a byte loop, unbounded) */
    c->ini_get_str(f, "PlayerName", str, 50, 0);
    if (crt_stricmp(str, s_name_q) == 0 || crt_stricmp(str, s_name_sjis) == 0) {   /* 0x407dee / 0x407e04 (direct) */
        strcpy(str, "Adol Christin");                                           /* .rdata 0x52ca8c (14 bytes) */
        reset = 1;
    }
    char sep[12];
    strcpy(sep, n->sep);                                                        /* (unbounded) */
    c->ini_get_str(f, "AlternateNameSeparator", sep, 10, 0);
    if (str_sjis_lead((uint8_t)sep[0])) ini_strncpy_mb(n->sep, sep, 3);        /* 0x407e7e (direct; depth 0x64) */
    if (reset) memcpy(n->sep, " ", 2);                                          /* (a word store) */
    if (crt_stricmp(str, "Adol Christin") == 0 && crt_stricmp(n->sep, "??") == 0) memcpy(n->sep, " ", 2);
    uint32_t sc = (uint8_t)n->sep[0];
    if ((uint8_t)n->sep[1]) sc = (sc << 8) + (uint8_t)n->sep[1];
    const uint8_t lead = str_sjis_lead((uint8_t)n->sep[0]) != 0;
    if (str[0]) {
        ini_strncpy_mb(n->full, str, 0x27);                                     /* 0x407f0f (quirk: 39 into the 32-byte name) */
        unsigned char *cut = c->name_space((unsigned char *)str, ' ');
        if (cut || (cut = c->name_sep((unsigned char *)str, sc))) {
            uint32_t skip = 2;
            unsigned char *p = c->name_sep_last(cut, sc);
            if (!p) {
                skip = (uint32_t)strlen(n->sep);
                p = c->name_sep_next(cut, sc);
                if (!lead) p = cut;
            }
            if (p) {
                if (lead) ini_strncpy_mb(n->last, (const char *)p + skip, 0x13);   /* 0x407fa1 (direct; depth 0x68) */
                else strncpy(n->last, (const char *)p + 1, 0x13);               /* 0x407f92 → 0x4f8860 _strncpy (CRT) */
            }
            *cut = 0;
            ini_strncpy_mb(n->first, str, 0xb);                                 /* 0x407fb8 (direct; depth 0x68) */
        }
    }
    /* the full name walked: a double-byte separator rewritten in place (with itself); stops at CR / LF or, with a
     * single-byte separator, just past its first match (signed: a byte ≥ 0x80 never matches) */
    const uint8_t *s = (const uint8_t *)n->full;
    uint8_t *d = (uint8_t *)n->full;
    for (uint32_t ch = *s; ch; ch = *s) {
        if (str_sjis_lead((uint8_t)ch)) {
            const uint32_t w = (ch << 8) + s[1];
            s += 2;
            if (w == sc) {
                d[0] = (uint8_t)n->sep[0];
                d[1] = (uint8_t)n->sep[1];
            }
            d += 2;
        } else {
            if (ch == '\r' || ch == '\n') break;
            d++;
            s++;
            if (!lead && (int32_t)ch == (int32_t)(int8_t)n->sep[0]) break;
        }
    }
    c->ini_get_str(f, "TextFilter_Dictionary", g_gboot.dict, 260, 0);
    c->ini_get_str(f, "TextFilter_Delimiter", g_gboot.delim, 8, 1);
    *g_gboot.pad_analog = 0;
    c->ini_select(f, "input");
    c->ini_get_byte(f, "ForceFeedback", g_gboot.ff);
    c->ini_get_byte(f, "GamePad", g_gboot.gamepad);
    c->ini_get_byte(f, "PadAnalog", g_gboot.pad_analog);
    *g_gboot.pad_on = *g_gboot.gamepad;
    *g_gboot.ff_on = *g_gboot.ff;
    c->ini_select(f, "audio");
    c->ini_get_byte(f, "PlayBgm", g_gboot.play_bgm);
    c->ini_get_byte(f, "PlayEffect", g_gboot.play_effect);
    c->ini_get_byte(f, "Reverb", g_gboot.reverb);
    c->ini_select(f, "renderer");
    c->ini_get_byte(f, "DP3Bump", g_gboot.dp3bump);
    c->ini_get_byte(f, "ShowFPS", g_gboot.show_fps);
    c->ini_get_byte(f, "LowResoShadow", g_gboot.lowreso_shadow);
    const int32_t r = c->ini_get_byte(f, "RenderShadow", g_gboot.render_shadow);
    if (!g_rd->cfg.dp3) *g_gboot.dp3bump = 0;                                   /* 0x5da39d */
    return r;
}

#endif
/* FUN_00434e80 / YSF_00419d20 (YSF_00419d80 the limits): the cursor's scale = the configured backbuffer (cfg.bb_width / bb_height, unsigned) over the client area,
 * then its limits over the scale (fild / fidiv / fstp; fld / fadd / fdiv / fstp) */
void cursor_scale(rcursor *o, HWND hwnd)
{
    RECT r;
    g_gboot_calls.cursor_client(hwnd, &r);
    o->scale[0] = f32(fild_u32(g_rd->cfg.bb_width) / (long double)r.right);
    o->scale[1] = f32(fild_u32(g_rd->cfg.bb_height) / (long double)r.bottom);
#ifdef DE_GAME_YSF
    ycursor_limits(o);
#else
    o->lo[0] = f32((long double)o->clip[0] / o->scale[0]);
    o->hi[0] = f32(((long double)o->clip[2] + o->clip[0]) / o->scale[0]);
    o->lo[1] = f32((long double)o->clip[1] / o->scale[1]);
    o->hi[1] = f32(((long double)o->clip[3] + o->clip[1]) / o->scale[1]);
#endif
}

/* FUN_004c76e0 / YSF_0050a640: the current directory ← the exe's directory (_pgmptr up to its last '\\'; none: unchanged) */
void exe_dir_cwd(void)
{
    char path[260];
    strcpy(path, *g_gboot.pgmptr);                                              /* (unbounded) */
    unsigned char *p = g_gboot_calls.exe_dir_cut((unsigned char *)path, '\\');
    if (!p) return;
    *p = 0;
    g_gboot_calls.exe_dir_set(path);
}

#ifdef DE_GAME_YSF
#include "ysf/sysboot.h"
gboot_refs g_gboot;
gboot_calls g_gboot_calls = {             /* Felghana: the COM calls; the registry binds the rest */
    .pad_enum = di_enum, .pad_format = dev_format, .pad_coop = dev_coop, .pad_caps = dev_caps, .pad_prop = dev_prop,
    .pad_objs = dev_objs, .pad_ff = pad_fx_create, .pad_acquire = dev_acquire, .pad_create = di_dev, .pad_range = dev_prop,
    .mouse_create = di_dev, .mouse_coop = dev_coop, .mouse_format = dev_format, .mouse_prop = dev_prop, .mouse_acquire = dev_acquire,
    .kbd_create = di_dev, .kbd_format = dev_format, .kbd_coop = dev_coop, .kbd_acquire = dev_acquire,
};
#endif

/* FUN_004d6ff0 / YSF_005130b0: how much wider ([0]: than 4:3, [2]: than 2:1) / taller ([1]: than 4:3, [3]: than 1:2) the backbuffer is
 * (1.0 when not; the integer thresholds truncated); StretchAspect: [0] = [1] = 1 */
void rd_aspect(void)
{
    rdevice *d = g_rd;
    const int32_t w = (int32_t)d->pp.BackBufferWidth, h = (int32_t)d->pp.BackBufferHeight;
    const long double t0 = (long double)((int32_t)((uint32_t)h * 4u) / 3);
    d->cfg.aspect[0] = 1.0;
    if ((long double)w > t0) d->cfg.aspect[0] = f64((long double)w / t0);
    const long double t1 = (long double)(int32_t)((uint32_t)h * 2u);
    d->cfg.aspect[2] = 1.0;
    if (t1 < (long double)w) d->cfg.aspect[2] = f64((long double)w / t1);
    const long double t2 = (long double)((int32_t)((uint32_t)w * 3u) / 4);
    d->cfg.aspect[1] = 1.0;
    if ((long double)h > t2) d->cfg.aspect[1] = f64((long double)h / t2);
    const long double t3 = (long double)(w / 2);
    d->cfg.aspect[3] = 1.0;
    if (t3 < (long double)h) d->cfg.aspect[3] = f64((long double)h / t3);
    if (d->cfg.stretch_aspect) {
        d->cfg.aspect[0] = 1.0;
        d->cfg.aspect[1] = 1.0;
    }
}

/* FUN_004d8c40 / YSF_00512da0: path's directories created one by one from the first '\\' on (each prefix up to the next '\\', the copy
 * restored between); a path of one character or less: nothing. EAX 0 */
int32_t make_dirs(const char *path)
{
    if (strlen(path) <= 1) return 0;
    char buf[260];
    strcpy(buf, path);
    unsigned char *p = g_gboot_calls.dirs_first((unsigned char *)buf, '\\');
    if (!p) return 0;
    for (unsigned char *s = p + 1; s;) {
        unsigned char *q = g_gboot_calls.dirs_next(s, '\\');
        if (q) *q = 0;
        g_gboot_calls.dirs_create(buf, NULL);
        if (!q) break;
        s = q + 1;
        strcpy(buf, path);
    }
    return 0;
}

#ifndef DE_GAME_YSF
/* FUN_004456f0 (a dword store: gframe.h's flags) */
void scene_flag_set(void) { *g_gframe.flags = 1; }
#endif

/* ================= the engine start-up 0x4cff00's ================= */

/* FUN_004cf230 / YSF_0050efb0 (EDX hwnd): with the engine's window — the client origin zeroed, the backbuffer's half size (unsigned shr); windowed:
 * the origin in screen pixels (a minimized window's −32000 replaced by the saved position), clamped to 0..size − 1 and
 * saved */
void window_origin(HWND hwnd)
{
    if (!*g_gboot.eng_hwnd) return;
    int32_t *org = (int32_t *)g_rinput.org;
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;
    org[0] = 0;
    org[1] = 0;
    *(int32_t *)g_rinput.half_w = (int32_t)(bw >> 1);
    *g_gboot.half_h = (int32_t)(bh >> 1);
    if (!*g_gboot.eng_windowed) return;
    g_gboot_calls.origin(hwnd, (POINT *)org);
    int32_t x = org[0];
    if (x == -32000) {
        x = g_gboot.win_pos[0];
        org[0] = x;
    }
    if (x < 0) {
        x = 0;
        org[0] = x;
    } else if (x > (int32_t)g_rd->pp.BackBufferWidth - 1) {
        x = (int32_t)g_rd->pp.BackBufferWidth - 1;
        org[0] = x;
    }
    g_gboot.win_pos[0] = x;
    int32_t y = org[1];
    if (y == -32000) {
        y = g_gboot.win_pos[1];
        org[1] = y;
    }
    if (y < 0) {
        org[1] = 0;
        g_gboot.win_pos[1] = 0;
        return;
    }
    if (y > (int32_t)g_rd->pp.BackBufferHeight - 1) {
        y = (int32_t)g_rd->pp.BackBufferHeight - 1;
        org[1] = y;
    }
    g_gboot.win_pos[1] = y;
}

#ifndef DE_GAME_YSF   /* Felghana: src/ysf/sysboot.c */
/* FUN_004d0670: DirectInput8 (its failure returned), then the devices asked for and not yet made — mouse, pad, keyboard
 * (their results unread); 0 */
HRESULT dinput_init(HINSTANCE hinst, HWND hwnd, uint32_t devices)
{
    const HRESULT hr = g_gboot_calls.di_create(hinst, 0x800, g_gboot.iid_di8, (void **)g_gboot.di, NULL);   /* 0x4d0686 */
    if (hr < 0) return hr;
    if ((devices & 2) && !*g_rinput.mouse) mouse_open(hwnd, (devices >> 5) & 1);   /* 0x4d06b4 (direct; depth 0x10) */
    if ((devices & 4) && !*g_rinput.pad) pad_open(hwnd);                          /* 0x4d06cd (direct; depth 0x10) */
    if ((devices & 1) && !*g_rinput.kbd) kbd_open(hwnd, (devices >> 4) & 1);      /* 0x4d06ee (direct; depth 0x10) */
    return 0;
}

#endif

/* FUN_004d0420 / YSF_0050eaa0 (EnumDevices' callback): the pad created from the instance (into rinput's pad 0x5dae24 — a later hit
 * overwrites it, unreleased); failed: continue; else count it and stop at the wanted one */
BOOL CALLBACK pad_enum_dev(LPCDIDEVICEINSTANCEA d, LPVOID ref)
{
    (void)ref;
    if (g_gboot_calls.pad_create(*g_gboot.di, &d->guidInstance, (IDirectInputDevice8A **)g_rinput.pad, NULL) < 0) return TRUE;
    const int32_t n = ++*g_gboot.pad_found;
    return *g_gboot.pad_want != n;
}

/* FUN_004d0490 / YSF_0050eaf0 (EnumObjects' callback): a force-feedback actuator counted (ref); an axis ranged −1024..1024 by its id */
BOOL CALLBACK pad_enum_axis(LPCDIDEVICEOBJECTINSTANCEA o, LPVOID ref)
{
    if (o->dwFlags & DIDOI_FFACTUATOR) ++*(uint32_t *)ref;
    if (o->dwType & 3) {
        DIPROPRANGE p;
        p.diph.dwSize = 24;
        p.diph.dwHeaderSize = 16;
        p.diph.dwObj = o->dwType;
        p.diph.dwHow = DIPH_BYID;
        p.lMin = -1024;
        p.lMax = 1024;
        g_gboot_calls.pad_range(*(IDirectInputDevice8A **)g_rinput.pad, DIPROP_RANGE, &p.diph);
    }
    return TRUE;
}

/* FUN_004d0500 / YSF_0050eb60: the pad — the attached game controllers enumerated (one pass) until one is made; its data format and
 * exclusive foreground mode (failures: E_FAIL), the caps, the auto-centre off, the axes ranged and the actuators counted (at
 * most 2); found on the first pass: the force-feedback effects, then Acquire */
/* FUN_004eda50 / YSF_00527000 (thiscall, retn 4; Felghana: ESI, `kind` 0 only): a rumble record's effect description — the directions +0x4C / +0x50 0, the axes +0x54 /
 * +0x58 = 0 / 4 (DIJOFS_X / _Y), the constant force +0x5C 0, the periodic +0x60..+0x6C 0; DIEFFECT at +0x14 (memset 0x38):
 * 0x38 bytes, flags 0x12 (CARTESIAN | OBJECTOFFSETS), 500,000 µs, period 0, gain 10,000, no trigger (−1), the actuator axes
 * (0x5dade0), the axes / directions; `kind` 0: the periodic's 16 bytes, 1: the constant force's 4 (else none) */
void pad_fx_desc(gpad_fx *f, uint32_t kind)
{
    uint8_t *b = (uint8_t *)f;
    uint32_t *d = (uint32_t *)(void *)b;
    d[0x4c / 4] = 0;
    d[0x50 / 4] = 0;
    d[0x54 / 4] = 0;
    d[0x58 / 4] = 4;
    d[0x5c / 4] = 0;
    d[0x60 / 4] = d[0x64 / 4] = d[0x68 / 4] = d[0x6c / 4] = 0;
    memset(b + 0x14, 0, 0x38);                                                  /* 0x4eda97 → 0x4f6a50 */
    d[0x14 / 4] = 0x38;
    d[0x18 / 4] = 0x12;
    d[0x1c / 4] = 500000;
    d[0x20 / 4] = 0;
    d[0x24 / 4] = 10000;
    d[0x28 / 4] = 0xffffffffu;
    d[0x2c / 4] = 0;
    d[0x30 / 4] = *g_gboot.pad_ff_axes;
    d[0x34 / 4] = (uint32_t)(uintptr_t)(b + 0x54);
    d[0x38 / 4] = (uint32_t)(uintptr_t)(b + 0x4c);
    if (kind == 0) {
        d[0x44 / 4] = (uint32_t)(uintptr_t)(b + 0x60);
        d[0x40 / 4] = 16;
    } else if (kind == 1) {
        d[0x40 / 4] = 4;
        d[0x44 / 4] = (uint32_t)(uintptr_t)(b + 0x5c);
    }
}

RETAIL_STATIC(0x53942c, const uint32_t, s_pad_fx_tab, [12]) = {   /* [k] = { magnitude, duration µs } */
    5000, 200000, 10000, 200000, 5000, 400000, 10000, 400000, 5000, 1000000, 10000, 1000000 };
RETAIL_STATIC(0x5481b8, const GUID, s_guid_sine, [1]) = {          /* GUID_Sine */
    { 0x13541c23, 0x8e33, 0x11d0, { 0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35 } } };

/* FUN_004edbe0 / YSF_00526fa0 (cdecl): the six rumble records (0x5dae28, 0x74 bytes each): each a periodic description (0x4eda50), its
 * duration and magnitude from .rdata 0x53942c, the period 50,000 µs, and a sine effect made on the pad (CreateEffect, vt
 * +0x48, into +0x70). Returns the last CreateEffect's HRESULT */
int32_t pad_fx_create(void)
{
    IDirectInputDevice8A *const *pad = (IDirectInputDevice8A *const *)g_rinput.pad;
    HRESULT r = 0;
    for (uint32_t k = 0; k < 6; k++) {
#ifndef DE_GAME_YSF
        gpad_fx *f = &g_gdamage.pad_fx[k];
#else
        gpad_fx *f = &g_ysys.pad_fx[k];                                         /* (gdamage.c is not in its build) */
#endif
        uint32_t *d = (uint32_t *)(void *)f;
        pad_fx_desc(f, 0);                                                      /* 0x4edbf5 */
        d[0x1c / 4] = s_pad_fx_tab[2 * k + 1];
        d[0x60 / 4] = s_pad_fx_tab[2 * k];
        d[0x6c / 4] = 50000;
        r = IDirectInputDevice8_CreateEffect(*pad, s_guid_sine, (LPCDIEFFECT)(void *)(d + 0x14 / 4),
                                             (LPDIRECTINPUTEFFECT *)(void *)&f->fx, NULL);   /* 0x4edc25 */
    }
    return r;
}

int32_t pad_open(HWND hwnd)
{
    const gboot_calls *c = &g_gboot_calls;
    IDirectInputDevice8A *const *pad = (IDirectInputDevice8A *const *)g_rinput.pad;
    uint32_t i = 0;
    *g_gboot.pad_hwnd = hwnd;
    if (*g_gboot.pad_want <= 0) *g_gboot.pad_want = 1;
    for (;;) {
        c->pad_enum(*g_gboot.di, DI8DEVCLASS_GAMECTRL, g_gboot.pad_enum_cb, NULL, g_gboot.pad_enum_flags[i]);   /* 0x4d054b */
        if (*pad) break;
        if (++i >= 1) return (int32_t)0x80004005;
    }
    if (*g_gboot.pad_found < *g_gboot.pad_want) *g_gboot.pad_want = *g_gboot.pad_found;
    *g_gboot.pad_first = i == 0;
    if (c->pad_format(*pad, g_gboot.df_joy) < 0) return (int32_t)0x80004005;    /* 0x4d0592 */
    if (c->pad_coop(*pad, hwnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND) < 0) return (int32_t)0x80004005;   /* 0x4d05a6 */
    g_gboot.pad_caps->dwSize = 44;
    c->pad_caps(*pad, g_gboot.pad_caps);                                        /* 0x4d05c6 */
    DIPROPDWORD p;
    p.diph.dwSize = 20;
    p.diph.dwHeaderSize = 16;
    p.diph.dwObj = 0;
    p.diph.dwHow = DIPH_DEVICE;
    p.dwData = DIPROPAUTOCENTER_OFF;
    c->pad_prop(*pad, DIPROP_AUTOCENTER, &p.diph);                              /* 0x4d060c */
    *g_gboot.pad_ff_axes = 0;
    c->pad_objs(*pad, g_gboot.pad_axis_cb, g_gboot.pad_ff_axes, DIDFT_AXIS);    /* 0x4d062b */
    if (*g_gboot.pad_ff_axes > 2) *g_gboot.pad_ff_axes = 2;
    if (*g_gboot.pad_first && c->pad_ff() >= 0) c->pad_acquire(*pad);           /* 0x4d0647, 0x4d065b */
    return 0;
}

/* FUN_004d02f0 / YSF_0050e970: the mouse — created, cooperative (exclusive: 5, else 6 — foreground), DIMOUSESTATE, absolute axes; each
 * failure's HRESULT returned, but the axis mode's failure returns 0 (unacquired); else Acquire and the axis mode's result */
int32_t mouse_open(HWND hwnd, uint8_t exclusive)
{
    const gboot_calls *c = &g_gboot_calls;
    IDirectInputDevice8A **m = (IDirectInputDevice8A **)g_rinput.mouse;
    HRESULT hr = c->mouse_create(*g_gboot.di, g_gboot.guid_mouse, m, NULL);    /* 0x4d030a */
    if (hr < 0) return hr;
    hr = c->mouse_coop(*m, hwnd, (DWORD)(exclusive == 0) + 5);                   /* 0x4d0331 */
    if (hr < 0) return hr;
    hr = c->mouse_format(*m, g_gboot.df_mouse);                                 /* 0x4d0347 */
    if (hr < 0) return hr;
    DIPROPDWORD p;
    p.diph.dwSize = 20;
    p.diph.dwHeaderSize = 16;
    p.diph.dwObj = 0;
    p.diph.dwHow = DIPH_DEVICE;
    p.dwData = DIPROPAXISMODE_REL;   /* 1 (0x4d0378) */
    hr = c->mouse_prop(*m, DIPROP_AXISMODE, &p.diph);                           /* 0x4d0388 */
    if (hr < 0) return 0;
    c->mouse_acquire(*m);                                                       /* 0x4d03a2 */
    return hr;
}

/* FUN_004d03b0 / YSF_0050ea30: the keyboard — created, its 256-byte format, cooperative (as the mouse's), Acquire; a failure E_FAIL */
int32_t kbd_open(HWND hwnd, uint8_t exclusive)
{
    const gboot_calls *c = &g_gboot_calls;
    IDirectInputDevice8A **k = (IDirectInputDevice8A **)g_rinput.kbd;
    if (c->kbd_create(*g_gboot.di, g_gboot.guid_kbd, k, NULL) < 0 ||             /* 0x4d03c7 */
        c->kbd_format(*k, g_gboot.df_kbd) < 0 ||                                /* 0x4d03e3 */
        c->kbd_coop(*k, hwnd, (DWORD)(exclusive == 0) + 5) < 0)                 /* 0x4d0406 */
        return (int32_t)0x80004005;
    c->kbd_acquire(*k);                                                         /* 0x4d0417 */
    return 0;
}

/* FUN_004d3e60 / YSF_0050d8d0: the key config, the mouse / stick modes, the window, the swapped buttons, the double tap, 0x5db124, the
 * stick's dead zone, 0x5db21c (the input block's floats: fld; fadd st0; fmul 65536.0 (double); _ftol2) */
int32_t input_config(const gb_incfg *cfg, uint8_t windowed, HWND hwnd)
{
    (void)windowed;
    memcpy((int32_t *)g_rinput.bind, cfg->bind, 0x88);
    *(uint8_t *)g_rinput.mouse_fixed = cfg->mouse_fixed;
    *(uint8_t *)g_rinput.digital = cfg->digital;
    *g_gboot.in_hwnd = hwnd;
    *(uint8_t *)g_rinput.swap_btn = g_gboot_calls.swap_buttons(SM_SWAPBUTTON) != 0;   /* 0x4d3e99 */
    *(uint32_t *)g_rinput.dtap_max = cfg->dtap_max;
    *g_gboot.unk_5db124 = crt_ftol(((long double)cfg->unk_98 + cfg->unk_98) * 65536.0L);   /* .rdata 0x535918; 0x4d3ec3 */
    stick_deadzone(cfg->dead_zone);                                             /* 0x4d3ed7 (direct; depth 0x10) */
    *g_gboot.unk_5db21c = cfg->unk_94;
    return 0;
}

/* FUN_004d3b30 / YSF_0050d970: the dead zone clamped to 0.2f..1 (compared as the double of 0.2f, .rdata 0x52feb8; a NaN kept), ×1024
 * truncated (dz2 its square, dz the float), dz_scale = 1 / (1024 − dz) (1 when that is 0) */
void stick_deadzone(float zone)
{
    if ((long double)zone < (long double)0.2f) zone = 0.2f;                     /* .rdata 0x531350 0x3e4ccccd */
    else if (1.0L < (long double)zone) zone = 1.0f;
    const int32_t v = crt_ftol((long double)zone * 1024.0L);                    /* .rdata 0x538c20 (double); 0x4d3b6e */
    float *dz = (float *)g_rinput.dz, *dzs = (float *)g_rinput.dz_scale;
    *dz = f32((long double)v);
    *dzs = 1.0f;
    *(int32_t *)g_rinput.dz2 = (int32_t)((uint32_t)v * (uint32_t)v);
    const float rem = f32(1024.0L - *dz);
    if (rem != 0.0f) *dzs = f32(1.0L / rem);
}

/* FUN_004dcb10 / YSF_00519720: the vector — its container proxy (operator new(4) → this; NULL when that fails), empty */
void rc_list_init(rc_list *l)
{
    rc_aux *a = g_gboot_calls.rc_aux_new(4);                                    /* 0x4dcb36 */
    if (a) a->cont = l;
    else a = NULL;
    l->aux = a;
    l->first = NULL;
    l->last = NULL;
    l->end = NULL;
}

/* FUN_004dc8d0 / YSF_00519800: reserve(n) — over max_size: the length error; capacity below n: a new block (0x4db510), the records moved
 * (0x4db670), the old block deleted, first / last / end set */
void rc_list_reserve(rc_list *l, uint32_t n)
{
    if (n > RC_MAX_SIZE) g_gboot_calls.rc_too_long();                           /* 0x4dc908 */
    uint32_t cap = 0;
    if (l->first) cap = (uint32_t)((int32_t)((const char *)l->end - (const char *)l->first) / 136);
    if (cap >= n) return;
    rc_rec *nb = rc_alloc(n);                                                   /* 0x4dc935 (direct; depth 0x34) */
    rc_ucopy(l->first, l->last, nb);                                            /* 0x4dc977 (direct; depth 0x44; the _SECURE_SCL
                                                                                 * range checks 0x4fbf0e not ported) */
    rc_rec *old = l->first;
    const int32_t cnt = (int32_t)((const char *)l->last - (const char *)old) / 136;
    if (old) g_gboot_calls.rc_delete(old);                                      /* 0x4dc99d */
    l->end = nb + n;
    l->last = nb + cnt;
    l->first = nb;
}

/* FUN_004dcc20 / YSF_00518ce0: the cache's lists — new[](0x34): the count 2, then the two vectors constructed (the CRT's `eh vector
 * constructor iterator` 0x4fb1ed with 0x4dcb10; its unwind 0x4dbba0 unreachable); NULL when new[] fails (the reserves then
 * fault, as retail's) — each reserved to its capacity. EAX 0 */
int32_t rc_init(const uint32_t caps[2])
{
    uint32_t *blk = g_sys.new_arr(0x34);                                        /* 0x4dcc45 → 0x4f5c68 (depth 0x20) */
    rc_list *lists = NULL;
    if (blk) {
        blk[0] = 2;
        lists = (rc_list *)(blk + 1);
        for (int i = 0; i < 2; i++) rc_list_init(&lists[i]);                    /* 0x4dcc75 → 0x4fb1ed (depth 0x30) */
    }
    *(rc_list **)g_rc.lists = lists;
    for (uint32_t i = 0; i < 2; i++) rc_list_reserve(*g_rc.lists + i, caps[i]);   /* 0x4dcc9d (direct; depth 0x20) */
    return 0;
}

/* FUN_004cfae0 / YSF_0050fce0 (0x4dcec0 inside): the frame quantum at the refresh rate when fullscreen with WaitVSync and a RefreshRate */
void frame_quantum(uint8_t windowed)
{
    uint8_t on = 0;
    const int32_t hz = g_rd->cfg.refresh_rate;                                  /* 0x5da344 */
    if (!windowed && g_rd->cfg.wait_vsync && hz) on = 1;                        /* 0x5da35e */
    pacer_quantum((uint32_t)hz, on);                                            /* 0x4cfb07 (direct; depth 0xc) */
}

/* FUN_004dcec0: the pacer's quantum (0x5e6500) 0, or with on: 60 / hz (hz 0 → 60, kept in unk_34 0x5e6504; fdivr the
 * double 60.0, .rdata 0x52ebe0) */
void pacer_quantum(uint32_t hz, uint8_t on)
{
    g_pacer->quantum = 0.0f;
    if (!on) return;
    uint32_t v = hz;
    g_pacer->unk_34 = hz;
    if (!hz) {
        v = 60;
        g_pacer->unk_34 = 60;
    }
    g_pacer->quantum = f32(60.0L / (long double)v);
}

#ifndef DE_GAME_YSF
/* the four corners of a full-screen pre-transformed quad (x, y, z 0, rhw 1, white, u, v) */
static void quad_corners(uint8_t *dst, float x1, float y1, float u1, float v1)
{
    const rtlvert1 q[4] = {
        { -0.5f, -0.5f, 0.0f, 1.0f, 0xffffffffu, 0.0f, 0.0f },
        { -0.5f, y1, 0.0f, 1.0f, 0xffffffffu, 0.0f, v1 },
        { x1, -0.5f, 0.0f, 1.0f, 0xffffffffu, u1, 0.0f },
        { x1, y1, 0.0f, 1.0f, 0xffffffffu, u1, v1 },
    };
    memcpy(dst, q, sizeof q);                                                   /* (four `rep movsd` of 7 dwords) */
}

/* FUN_004da100: the 14 draw layers (sort flag, capacity, new[] block: E_OUTOFMEMORY when one fails), the screen scales
 * (0x4d9210), the viewport at the backbuffer (0x4c5140), the overlay / half viewports' sizes (the backbuffer as floats,
 * truncated through fistp qword), the two full-screen quads (rscene quad2 0x5e6350, quad 0x5e62c4: x / y size − 0.5, u / v
 * size / the power-of-two sizes rscene unk_3c0 / unk_3c4), the blur centre, the 10 triangle lists' blocks, list 9's mode
 * |= 0x80 and list 4's = 0x20449 (gres.h rflags 0x5e6188) */
int32_t renderer_init(const uint32_t *layers)
{
    for (uint32_t i = 0; i < DRAW_LAYERS; i++) {
        drawlayer *l = &g_drawlayers[i];
        l->by_depth = (int32_t)layers[0];
        l->cap = layers[1];
        l->base = g_sys.new_arr(layers[1]);                                     /* 0x4da122 → 0x4f5c68 (depth 0x4c) */
        if (!l->base) return (int32_t)0x8007000E;
        layers += 2;
    }
    g_gboot_calls.scr_scale();                                                  /* 0x4da146 */
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;
    const float wf = f32((long double)bw), hf = f32((long double)bh);
    g_view->vp.Width = bw;
    g_view->vp.Height = bh;
    g_gboot_calls.scr_vp();                                                     /* 0x4da191 */
    g_gboot.overlay_vp->Width = (uint32_t)(int64_t)(long double)wf;
    g_gboot.overlay_vp->Height = (uint32_t)(int64_t)(long double)hf;
    const long double hw = (long double)wf * 0.5L, hh = (long double)hf * 0.5L;   /* .rdata 0x52dab8 0.5 (double) */
    const double hwd = f64(hw), hhd = f64(hh);                                  /* (fst qword: kept for the blur centre) */
    g_gboot.half_vp->Width = (uint32_t)(int64_t)hw;
    g_gboot.half_vp->Height = (uint32_t)(int64_t)hh;
    const float x1 = f32((long double)wf - 0.5L), y1 = f32((long double)hf - 0.5L);
    uint32_t pw, ph;
    memcpy(&pw, &g_scene->unk_3c0, 4);
    memcpy(&ph, &g_scene->unk_3c4, 4);
    const float u1 = f32((long double)wf / fbits(pw)), v1 = f32((long double)hf / fbits(ph));   /* (floats, 0x4d9210's) */
    quad_corners(g_scene->quad2, x1, y1, u1, v1);
    quad_corners(g_scene->quad, x1, y1, u1, v1);
    g_scene->blur_cx = f32((long double)hwd - 0.5L);
    g_scene->blur_cy = f32((long double)hhd - 0.5L);
    for (uint32_t i = 0; i < 10; i++) g_gboot_calls.tri_alloc(&g_rquads->lists[i], s_tri_caps[i]);   /* 0x4da46d */
    g_rquads->lists[9].mode |= 0x80;                                            /* 0x5e61ec */
    g_rquads->lists[4].mode = 0x20449;                                          /* 0x5e6188 */
    return 0;
}

#endif
static void mat_ident(D3DMATRIX *m)
{
    for (int i = 0; i < 16; i++) (&m->_11)[i] = (i % 5 == 0) ? 1.0f : 0.0f;
}

/* FUN_004c5850 / YSF_00509190: the camera's defaults — proj, view, viewproj, billboard, yaw_rot, m940, proj2, viewproj2 and their
 * transposes proj2_t / viewproj2_t identity (proj_t / view_t / viewproj_t / view_inv / m840 / m880 untouched), dir (0, 0,
 * 1), up (0, 1, 0), unk_a8c (1, 0, 0), eye (0, 0, 1), at 0, yaw 0, unk_664 1, aspect 4:3 (unless StretchAspect is off: the
 * backbuffer's, fdiv of the unsigned sizes), fovy 0.2π, unk_668, the viewport at the backbuffer, depth 0..1, clip 1..500
 * (range 499; the second 1.005..500.015), then the viewport matrix (0x4c5140: a tail jmp) */
int32_t view_defaults(void)
{
    rview *v = g_view;
#ifdef DE_GAME_YSF
    rview_lens *const l = g_lens;
#else
    rview *const l = v;
#endif
    D3DMATRIX *const ids[10] = { &v->proj, &v->view, &v->viewproj, &v->billboard, &v->yaw_rot, &v->m940, &v->proj2,
                                 &v->viewproj2, &v->proj2_t, &v->viewproj2_t };
    for (int i = 0; i < 10; i++) mat_ident(ids[i]);
    v->dir[0] = 0.0f; v->dir[1] = 0.0f; v->dir[2] = 1.0f;
    v->up[0] = 0.0f; v->up[1] = 1.0f; v->up[2] = 0.0f;
    v->unk_a8c[0] = 1.0f; v->unk_a8c[1] = 0.0f; v->unk_a8c[2] = 0.0f;
    v->eye[0] = 0.0f; v->eye[1] = 0.0f; v->eye[2] = 1.0f;
    v->at[0] = 0.0f; v->at[1] = 0.0f; v->at[2] = 0.0f;
    l->yaw = 0.0f;
    l->unk_664 = 1.0f;
    l->aspect = fbits(0x3faaaaabu);                                             /* .rdata 0x53737c 1.3333334 */
    const uint32_t bw = g_rd->pp.BackBufferWidth, bh = g_rd->pp.BackBufferHeight;
    if (rd_stretch_off()) l->aspect = f32(fild_u32(bw) / fild_u32(bh));   /* 0x4c5d06 (direct; depth 0x10) */
    l->fovy = fbits(0x3f20d97cu);                                               /* .rdata 0x537378 0.62831855 */
    l->vp.X = 0;
    l->vp.Y = 0;
    l->unk_668 = fbits(0x3efa3923u);                                            /* .rdata 0x537374 0.48871717 */
    l->vp.Width = bw;
    l->vp.Height = bh;
    l->znear = 1.0f;
    l->zfar = 500.0f;                                                           /* .rdata 0x530590 */
    l->range = 499.0f;                                                          /* .rdata 0x537370 */
    l->znear2 = fbits(0x3f80a3d7u);                                             /* .rdata 0x53736c 1.005 */
    RV_ZFAR2(l) = fbits(0x43fa01ecu);                                              /* .rdata 0x537368 500.01501 */
    l->vp.MinZ = 0.0f;
    l->vp.MaxZ = 1.0f;
    return g_gboot_calls.view_vp();                                             /* 0x4c5dc0 (jmp) */
}

/* FUN_004d6fd0 */
uint8_t rd_stretch_off(void) { return g_rd->cfg.stretch_aspect == 0; }

/* FUN_004ec970 / YSF_00527cf0 (EAX w, ECX h; n 0x100): the glyph cache — slot w × h, n slots: the pool (new[] w·h·n, zeroed), the records (new[] 52·n, 0xFFFFFFFF
 * on overflow) each free with its slot; need −1. EAX 0 */
int32_t glyph_init(int32_t w, int32_t h, int32_t n)
{
    rglyphs *g = g_rglyphs;
    g->slot_w = w;
    g->slot_h = h;
    g->slot_bytes = (int32_t)((uint32_t)w * (uint32_t)h);
    g->cap = n;
    g->pool = g_sys.new_arr((uint32_t)g->slot_bytes * (uint32_t)n);             /* 0x4ec999 → 0x4f5c68 (depth 0x4) */
    memset(g->pool, 0, (uint32_t)g->cap * (uint32_t)g->slot_bytes);             /* 0x4ec9b4 → 0x4f6a50 _memset (CRT) */
    const uint64_t rb = (uint64_t)(uint32_t)g->cap * 52u;
    g->recs = g_sys.new_arr((rb >> 32) ? 0xffffffffu : (uint32_t)rb);           /* 0x4ec9cf → 0x4f5c68 (depth 0x14) */
    for (int32_t i = 0; i < g->cap; i++) {
        g->recs[i].ch = 0;
        g->recs[i].bits = g->pool + (uint32_t)g->slot_bytes * (uint32_t)i;
    }
    g->need = 0xffffffffu;
    return 0;
}

/* FUN_004cfc60 / YSF_0050fde0: with free physical memory at least a third of the total — NT 6+ (index ≥ 0xB): the process heap compacted;
 * else a heap of (total − 32 MiB) / 4 (at most 32 MiB) touched (0x4cfc20) */
void mem_trim(void)
{
    MEMORYSTATUS ms;
    memset(&ms, 0, sizeof ms);
    ms.dwLength = 32;
    g_gboot_calls.mem_status(&ms);                                              /* 0x4cfc8d */
    if ((uint32_t)ms.dwTotalPhys > (uint32_t)ms.dwAvailPhys * 3u) return;
    if (*g_gboot.os_index >= 0xB) {
        g_gboot_calls.mem_compact(g_gboot_calls.mem_heap(), 0);                 /* 0x4cfcad, 0x4cfcb4 */
        return;
    }
    uint32_t v = ((uint32_t)ms.dwTotalPhys - 0x2000000u) >> 2;
    if (v > 0x2000000u) v = 0x2000000u;
    g_gboot_calls.mem_touch(v >> 12);                                           /* 0x4cfcd6 */
}

/* FUN_004f12e0 / YSF_0052b3a0 (EDI l, ESI n; the block's size saturated: no caller comes near): the list's vertex block (new[] of 24 × n bytes) and its capacity n / 3 triangles */
void trilist_alloc(rtrilist *l, uint32_t n)
{
    l->verts = g_sys.new_arr(24u * n);
    l->cap = n / 3u;
}
