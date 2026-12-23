/* ysf/engcfg.c — see ysf/engcfg.h. */
#include "ysf/engcfg.h"
#include <stdio.h>
#include <string.h>
#include "gapp.h"
#include "gboot.h"
#include "gfade.h"
#include "gdevice.h"
#include "gobj.h"
#include "gpath.h"
#include "gquit.h"
#include "gscr_scene.h"
#include "rcursor.h"
#include "rdevice.h"
#include "rscene.h"
#include "rterror.h"
#include "ysf/audio.h"
#include "ysf/bootwin.h"
#include "ysf/cache.h"
#include "ysf/corefile.h"
#include "ysf/ggfx.h"
#include "ysf/gtabs.h"
#include "ysf/pools.h"
#include "ysf/sound.h"
#include "ysf/sysboot.h"
#include "crt.h"
#include "gsstp.h"
#include "../ini.h"
#include "mbcs.h"
#include "strutil.h"
#include "ysf/ini.h"
#include "../retail_data.h"

yecfg_refs g_yecfg;
yecfg_calls g_yecfg_calls;
#define R g_yecfg

/* 0x55541c, 0x555404: "Adol Christin" in Shift-JIS (full width), and what a wrong code page made of it */
YSF_TABLE(0x55541c, const char, s_name_sjis, [21]) = "\x83\x41\x83\x68\x83\x8b\x81\x81\x83\x4e\x83\x8a\x83\x58\x83\x65\x83\x42\x83\x93";
YSF_TABLE(0x555404, const char, s_name_q, [22]) = "?A?h?????N???X?e?B?\x81g";
#define PIKA 0x1175f

static void get_u8(cini *f, const char *key, uint8_t *out)
{
    int32_t v = 0;
    if (gini_get_int(f, key, &v) >= 0) *out = (uint8_t)v;
}
static uint8_t ach(const char *const *name)
{
    uint8_t got = 0;
    g_yecfg_calls.ach_get(*name, &got);
    return got;
}
static void one_space(char *sep) { memcpy(sep, " ", 2); }

/* YSF_00406180 (ECX; Ys VI's game_config, gboot.c): the game's keys: the title's picks, the clear flags (raised by the platform's
 * achievements), the player's name with its first and last parts, the text filter; the pad, the sound, the renderer. A string's value is
 * written in quotes: gini_get_str drops its first character without a look (a value without quotes loses a letter) */
void ygame_config(cini *f)
{
    gini_select(f, "game");
    get_u8(f, "BloodyEffectLevel", R.blood);
    get_u8(f, "SaveFileNo", R.save_slot);
    get_u8(f, "TitleCursorIndex", R.title_row);
    get_u8(f, "TitleGameDifficulty", R.title_diff);
    get_u8(f, "TitleTimeAttackIndex", R.title_ta);
    get_u8(f, "GameFirstPlay", R.first_play);
    get_u8(f, "GameClearFlag", R.clear);
    if (*R.clear > 3) *R.clear = 0;
    if (ach(R.ach_1) && *R.clear < 1) *R.clear = 1;
    if (ach(R.ach_2) && *R.clear < 2) *R.clear = 2;
    if (ach(R.ach_3) && *R.clear < 3) *R.clear = 3;
    get_u8(f, "GameClearFlagNightMare", R.clear_nm);
    if (ach(R.ach_nm) && *R.clear_nm < 1) *R.clear_nm = 1;
    get_u8(f, "GameClearFlagEasy", R.clear_easy);
    if (ach(R.ach_easy1)) *R.clear_easy |= 1;
    if (ach(R.ach_easy2)) *R.clear_easy |= 2;
    gini_get_int(f, "PikaLove", R.pika);
    if (ach(R.ach_pika)) *R.pika = PIKA;

    uint8_t reset = 0;
    char str[52];
    strcpy(str, R.name);                                                 /* (unbounded) */
    gini_get_str(f, "PlayerName", str, 50, 0);
    if (crt_stricmp(str, s_name_q) == 0 || crt_stricmp(str, s_name_sjis) == 0) {
        strcpy(str, "Adol Christin");
        reset = 1;
    }
    char sep[12];
    strcpy(sep, R.sep);                                                  /* (unbounded) */
    gini_get_str(f, "AlternateNameSeparator", sep, 10, 0);
    if (str_sjis_lead((uint8_t)sep[0])) ini_strncpy_mb(R.sep, sep, 3);
    if (reset) one_space(R.sep);
    if (crt_stricmp(str, "Adol Christin") == 0 && crt_stricmp(R.sep, "??") == 0) one_space(R.sep);
    uint32_t sc = (uint8_t)R.sep[0];
    if ((uint8_t)R.sep[1]) sc = (sc << 8) + (uint8_t)R.sep[1];
    const uint8_t lead = str_sjis_lead((uint8_t)R.sep[0]) != 0;
    if (str[0]) {
        ini_strncpy_mb(R.name, str, 39);
        unsigned char *cut = mbcs_chr((unsigned char *)str, ' ');
        if (lead) {
            ini_strncpy_mb(R.name, str, 31);
            cut = mbcs_chr((unsigned char *)str, 0x8181);               /* the full-width "=" */
        }
        if (cut || (cut = mbcs_chr((unsigned char *)str, sc))) {
            uint32_t skip = 2;
            unsigned char *p = mbcs_rchr(cut, sc);
            if (!p) {
                skip = (uint32_t)strlen(R.sep);
                p = mbcs_chr(cut, sc);
                if (!lead) p = cut;
            }
            if (p) {
                if (lead) ini_strncpy_mb(R.last, (const char *)p + skip, 19);
                else strncpy(R.last, (const char *)p + 1, 19);
            }
            *cut = 0;
            ini_strncpy_mb(R.first, str, 11);
        }
    }
    /* the name walked as in Ys VI: a double-byte separator rewritten with itself */
    const uint8_t *s = (const uint8_t *)R.name;
    uint8_t *d = (uint8_t *)R.name;
    for (uint32_t ch = *s; ch; ch = *s) {
        if (str_sjis_lead((uint8_t)ch)) {
            const uint32_t w = (ch << 8) + s[1];
            s += 2;
            if (w == sc) {
                d[0] = (uint8_t)R.sep[0];
                d[1] = (uint8_t)R.sep[1];
            }
            d += 2;
        } else {
            if (ch == '\r' || ch == '\n') break;
            d++;
            s++;
            if (!lead && (int32_t)ch == (int32_t)(int8_t)R.sep[0]) break;
        }
    }
    gini_get_str(f, "TextFilter_Dictionary", R.dict, 260, 0);
    gini_get_str(f, "TextFilter_Delimiter", R.delim, 8, 1);
    *R.pad_analog = 0;
    *R.dash = 1;
    *R.atk_magic = 0;
    *R.dash_ok = 0;
    gini_select(f, "input");
    get_u8(f, "ForceFeedback", R.ff);
    get_u8(f, "GamePad", R.gamepad);
    get_u8(f, "PadAnalog", R.pad_analog);
    get_u8(f, "DashControl", R.dash);
    get_u8(f, "AtkBtnMagic", R.atk_magic);
    get_u8(f, "AlwaysDashOK", R.dash_ok);
    *R.pad_on = *R.gamepad;
    *R.ff_on = *R.ff;
    gini_select(f, "audio");
    get_u8(f, "PlayBgm", R.bgm);
    get_u8(f, "PlayEffect", R.effect);
    get_u8(f, "PlayVoice", R.voice);
    get_u8(f, "Reverb", R.reverb);
    get_u8(f, "BGMPack", R.bgm_pack);
    gini_select(f, "renderer");
    get_u8(f, "DP3Bump", R.dp3bump);
    get_u8(f, "ShowFPS", R.show_fps);
    get_u8(f, "LowResoShadow", R.lowreso);
    get_u8(f, "RenderShadow", R.shadow);
    get_u8(f, "FireBlur", R.fire_blur);
    if (!*R.has_dp3) *R.dp3bump = 0;
}

/* YSF_00407fd0 (EAX; Ys VI's gq_cfg_game, gquit.c): the same keys written back; a value of 0 of the four flags is left out */
void ycfg_save_game(cini *f)
{
    gini_select(f, "game");
    gini_set_int(f, "BloodyEffectLevel", *R.blood, 10);
    gini_set_int(f, "SaveFileNo", *R.save_slot, 10);
    gini_set_int(f, "TitleCursorIndex", *R.title_row, 10);
    gini_set_int(f, "TitleGameDifficulty", *R.title_diff, 10);
    if (*R.first_play) gini_set_int(f, "GameFirstPlay", *R.first_play, 10);
    if (*R.clear) gini_set_int(f, "GameClearFlag", *R.clear, 10);
    if (*R.clear_nm) gini_set_int(f, "GameClearFlagNightMare", *R.clear_nm, 10);
    if (*R.clear_easy) gini_set_int(f, "GameClearFlagEasy", *R.clear_easy, 10);
    if (*R.pika == PIKA) gini_set_int(f, "PikaLove", PIKA, 10);
    if (*R.title_ta == 0xff) *R.title_ta = 0;
    gini_set_int(f, "TitleTimeAttackIndex", *R.title_ta, 10);
    gini_set_str(f, "PlayerName", R.name, 0);
    gini_set_str(f, "AlternateNameSeparator", R.sep, 0);
    const int had = gini_find(f, "TextFilter_Dictionary") != 0;
    gini_set_str(f, "TextFilter_Delimiter", R.delim, 1);
    gini_set_str(f, "TextFilter_Dictionary", R.dict, 0);
    YSF_TABLE(0x555ab0, const char, jp_dict, [30]) = "; osaka.exe\x82\xcc\x8e\xab\x8f\x91\x82\xe2\x8a\xdb\x92J\x8cN\x82\xc8\x82\xc7";
    if (!had) gini_set_str(f, NULL, *R.lang == 1 ? "; use osaka.exe for dictionary" : jp_dict, 0);
    gini_select(f, "renderer");
    gini_set_int(f, "ShowFPS", *R.show_fps != 0, 10);
    gini_set_gamma(f, *R.gamma);
    gini_select(f, "audio");
    gini_set_int(f, "BgmVolume", *R.vol_bgm, 10);
    gini_set_int(f, "EffectVolume", *R.vol_effect, 10);
    gini_set_int(f, "VoiceVolume", *R.vol_voice, 10);
    gini_set_int(f, "BGMPack", *R.bgm_pack, 10);
    gini_select(f, "input");
    gini_set_int(f, "PadAnalog", *R.pad_analog, 10);
    gini_set_int(f, "DashControl", *R.dash, 10);
    gini_set_int(f, "AtkBtnMagic", *R.atk_magic, 10);
    gini_set_int(f, "AlwaysDashOK", *R.dash_ok, 10);
}

/* YSF_00408290 (ESI; Ys VI's gq_cfg_kernel): the ini's version, the window's place */
void ycfg_save_kernel(cini *f)
{
    gini_select(f, "");
    gini_set_int(f, "IniVersion", 0x103, 16);
    gini_select(f, "kernel");
    gini_set_int(f, "WindowPosX", R.win_pos[0], 10);
    gini_set_int(f, "WindowPosY", R.win_pos[1], 10);
}

/* YSF_00408670 (ESI; the end of Ys VI's app_main): a failure's text, if any: to an SSTP server, to the configuration tool, or in a box */
void yreport_error(const char *text)
{
    if (!text[0]) return;
    if (*R.sstp && g_yecfg_calls.sstp_send(text) >= 0) return;
    if (!crash_report(text)) g_yecfg_calls.msgbox(NULL, text, "Ys: The Oath in Felghana", 0);
}

/* ================================================================ the app's start and end */
yapp_refs g_yapp;
yapp_calls g_yapp_calls;
#define A g_yapp
#define K g_yapp_calls
#define E_FAIL_ ((int32_t)0x80004005u)

/* the comments of a new common.ini (0x555928, 0x555970; 0x5559b8, 0x555a10) */
YSF_TABLE(0x5559b8, const char, s_here_jp0, [82]) =
      " \x8a\xc2\x8b\xab\x90\xdd\x92\xe8\x82\xe2\x83Z\x81[\x83u\x83" "f\x81[\x83^\x82\xcc\x88\xca\x92u: 0=\"%userprofile%\\Application Data\" 1=exe"
      "\x82\xc6\x93\xaf\x82\xb6\x8f\xea\x8f\x8a";
YSF_TABLE(0x555a10, const char, s_here_jp1, [69]) =
      "\x8e\xe8\x93\xae\x82\xc5\x90\xdd\x92\xe8\x82\xf0\x8f\x89\x8a\xfa\x89\xbb\x82\xb7\x82\xe9\x82\xc9\x82\xcd user\\\x83\x86\x81[\x83U\x96\xbc\\ "
      "\x88\xc8\x89\xba\x82\xcc\x83t\x83@\x83" "C\x83\x8b\x82\xf0\x8f\xc1\x8b\x8e\x82\xb7\x82\xe9\x81" "B";
static const char *const s_here_doc[2][2] = {
    { s_here_jp0, s_here_jp1 },
    { " Location of save data: 0=\"%userprofile%\\Application Data\" 1=EXE folder",
      "To delete data, find the folder under the user\\(username)\\ folder." } };

/* a cloud's virtual functions: has the file, fetch it */
static void cloud_sync(void *const *cloud, int has, int get, const char *name)
{
    typedef uint8_t (__attribute__((thiscall)) *const cloud_fn)(void *, const char *);
    void *o = *cloud;
    if (o && (*(cloud_fn **)o)[has](o, name)) {
        o = *cloud;
        (*(cloud_fn **)o)[get](o, name);
    }
}

/* YSF_00407ab0 (Ys VI's app_init, gapp.c): COM, the platform, the exe's directory, the profile's; common.ini (made when it lacks
 * UserProfileHere); the ini's engine part (IniVersion 0x103); another "Falcom" window: brought up, E_FAIL; the mutex; the command line,
 * the pools, the IME off, the clouds' inis; the window, the engine, a black frame; the game's keys, the tables, the cursor, the fade.
 * The tables' strtok leaves an address of its own frame behind: esp gives it retail's (0x407f88: ((esp - 4) & ~7) - 0x2C0) */
static void unw_ini(void *f) { gini_free(f); }     /* its unwind map: 0x54e910 common.ini, 0x54e91d the game's */
int32_t yapp_init(char *err, uint32_t esp)
{
    rt_unwind u;
    char path[264];
    K.co_init(NULL);
    K.platform();
    exe_dir_cwd();
    user_save_path(path, 0);
    make_dirs(path);
    K.module(NULL, path, 0x104);
    strcpy((char *)mbcs_rchr((const unsigned char *)path, '\\') + 1, "common.ini");
    cini f;
    gini_init(&f, path);
    rt_unwind_push(&u, unw_ini, &f);                                               /* state 0, 0x407b83 */
    gini_load(&f);
    gini_get_str(&f, "BaseDir", A.basedir, 0x104, 0);
    int32_t v = 0;
    if (gini_get_int(&f, "UserProfileHere", &v) < 0) {
        const int en = *R.lang == 1;
        gini_set_str(&f, "BaseDir", A.basedir, 0);
        gini_set_str(&f, NULL, "", 0);
        gini_set_str(&f, NULL, s_here_doc[en][0], 0);
        gini_set_int(&f, "UserProfileHere", 0, 10);
        gini_set_str(&f, NULL, "", 0);
        gini_set_str(&f, NULL, s_here_doc[en][1], 0);
        gini_save(&f);
    } else *A.here = v != 0;
    if (A.basedir[0]) K.cwd(A.basedir);
    rt_unwind_pop(&u);
    gini_free(&f);

    char prof[260];
    yini_path(prof);
    cini y;
    gini_init(&y, prof);
    rt_unwind_push(&u, unw_ini, &y);                                               /* state 1, 0x407d25 */
    gini_load(&y);
    int32_t ver = 0;
    gini_get_int(&y, "IniVersion", &ver);
    if (ver == 0x103) engine_ini(&y);
    HWND other = K.find("Falcom", NULL);
    if (other) {
        if (K.iconic(other)) K.show(other, SW_RESTORE);
        rt_unwind_pop(&u);
        gini_free(&y);
        return E_FAIL_;
    }
    gini_select(&y, "kernel");
    v = 0;
    if (gini_get_int(&y, "Don'tUseMutex", &v) < 0 || !(uint8_t)v) {
        *A.mutex = K.mutex_new(NULL, TRUE, "MutexYsFGame");
        if (!*A.mutex || K.last_error() == ERROR_ALREADY_EXISTS) {
            rt_unwind_pop(&u);
            gini_free(&y);
            return E_FAIL_;
        }
    }
    int32_t r = cmdline_parse();
    if (r >= 0 && (r = pools_build()) >= 0) {
        ime_disable();
        cloud_sync(A.steam_cloud, 13, 6, "config.ini");
        cloud_sync(A.steam_cloud, 13, 6, "ysf_win.ini");
        cloud_sync(A.galaxy_cloud, 4, 3, "config.ini");
        cloud_sync(A.galaxy_cloud, 4, 3, "ysf_win.ini");
        if ((r = app_window(&y)) >= 0 && (r = yengine_config(&y, err, ((esp - 4) & ~7u) - 0x2c8)) >= 0) {
            rd_aspect();
            r = rs_clear(3, 0xff000000u, 0);
            if (r >= 0) {
                IDirect3DDevice9_BeginScene(g_rd->dev);
                IDirect3DDevice9_EndScene(g_rd->dev);
                d3d_present();
            }
            *A.flags = 1;
            if (ver == 0x103) ygame_config(&y);
            ime_attach(*A.hwnd, 0);
            g_ysound_esp = ((esp - 4) & ~7u) - 0x2c0;
            ygame_tables_init();
            cursor_scale(A.cursor, *A.hwnd);
            flash_layout(A.flash);
        }
    }
    rt_unwind_pop(&u);
    gini_free(&y);
    return r;
}

/* YSF_00408300 (Ys VI's gq_shutdown, gquit.c): after a normal end the ini written back; the IME's context, the engine's parts, the window, the
 * pools, the mutex, COM, the platform */
void yapp_shutdown(void)
{
    if (*A.quitting) {
        char path[264];
        yini_path(path);
        cini f;
        gini_init(&f, path);
        gini_load(&f);
        ycfg_save_kernel(&f);
        ycfg_save_game(&f);
        gini_save(&f);
        gini_free(&f);
    }
    const HWND h = *A.hwnd;
    OSVERSIONINFOA o;
    o.dwOSVersionInfoSize = 0x94;
    K.version(&o);
    if ((o.dwPlatformId != 2 || o.dwMajorVersion < 6) && *A.himc) K.ime_assoc(h, *A.himc);
    rs_buffers_release();
    ytex_lost();
    rc_lose_all();
    gq_eng_free();
    ygame_tables_free();
    subsys_stop();
    if (*A.hwnd) {
        if (K.is_window(*A.hwnd)) K.show(*A.hwnd, SW_HIDE);
        *A.hwnd = NULL;
        while (K.cursor(TRUE) < 0) {}
        K.unregister("Falcom", K.exe(NULL));
    }
    ypools_quit();
    if (*A.mutex) {
        K.mutex_release(*A.mutex);
        K.close(*A.mutex);
        *A.mutex = NULL;
    }
    K.co_uninit();
    if (*A.steam_on && !*A.steam_off) (*A.steam_quit)();
    if (*A.galaxy_on && *A.galaxy_in) K.galaxy_clear();
    if (*A.galaxy_on && (*A.galaxy)()) {
        void *g = (*A.galaxy)();
        (*(void (__attribute__((thiscall)) *const **)(void *))g)[4](g);
        (*A.galaxy_quit)();
    }
}

/* ================================================================ the engine's configuration */
yengc_refs g_yengc;
yengc_calls g_yengc_calls;

static void get_f32(cini *f, const char *key, float *out)
{
    gi_item *it = gini_find(f, key);
    if (it) *out = (float)g_str_atof(ms_cstr(&it->value));
}

/* YSF_00406ae0 (Ys VI's engine_config, gengine.c): [audio], [renderer] over the device's defaults, [kernel] (the frame rate's bounds, priority,
 * affinity, the window's place), [input] (each action's Assign{name}, blanks dropped, against the 131 key names; an empty one with FileIndex
 * there: none), [debug], the start-up block to 0x50f880, the collision's tables. Without GamePadID the pad asked for is what the loop over the
 * actions left in the variable: the address of its frame past the last action (esp - 0x240) */
int32_t yengine_config(cini *f, char *err, uint32_t esp)
{
    ya_cfg au;
    ge_incfg in;
    rcfg rc;
    memset(&au, 0, sizeof au);
    memset(&in, 0, sizeof in);
    memset(&rc, 0, sizeof rc);
    rc.gamma = 1.0f;
    rc.hwnd = *A.hwnd;
    rc.device = -1;
    rc.bb_width = 640;
    rc.bb_height = 480;
    rc.tex_filter = 2;
    rc.anisotropy = 1;
    rc.sort_alpha_tex = 1;
    rc.mipmap = 1;
    rc.windowed = *g_yengc.windowed;
    g_yengc_calls.cwd(0x104, au.bgm_dir);
    path_dir(au.bgm_dir, '\\');
    strcat(au.bgm_dir, "release\\music\\");
    au.hwnd = *A.hwnd;
    au.bits = 16;
    au.channels = 2;
    au.rate = 44100;
    au.nbanks = 0x1e4;
    au.use_wu = 1;
    au.vol_bgm = au.vol_bank = au.vol_voice = 0x200;
    gini_select(f, "audio");
    gini_get_int(f, "Device", &au.device);
    gini_get_int(f, "BgmVolume", &au.vol_bgm);
    gini_get_int(f, "EffectVolume", &au.vol_bank);
    gini_get_int(f, "VoiceVolume", &au.vol_voice);
    get_u8(f, "Reverb", &au.eax);
    uint8_t bgm = 1, effect = 1, voice = 1;
    get_u8(f, "PlayBgm", &bgm);
    get_u8(f, "PlayEffect", &effect);
    get_u8(f, "PlayVoice", &voice);                                      /* (read twice) */
    if (!bgm && !effect && !voice) au.off = 1;
    get_u8(f, "UseWuVorbis", &au.use_wu);
    get_u8(f, "ForceSoftwareSoundBuffer", &au.soft_only);
    if (au.soft_only) au.eax = 0;

    gini_select(f, "renderer");
    gini_get_int(f, "Device", &rc.device);
    gini_get_int(f, "Adapter", &rc.adapter);
    gini_get_int(f, "BackBufferWidth", &rc.bb_width);
    gini_get_int(f, "BackBufferHeight", &rc.bb_height);
    get_u8(f, "BackBufferFormat32", &rc.bb_format32);
    get_u8(f, "StretchAspect", &rc.stretch_aspect);
    gini_get_int(f, "RefreshRate", &rc.refresh_rate);
    gini_get_int(f, "MultiSampleType(dx9)", (int32_t *)&rc.msaa_type);
    gini_get_int(f, "MultiSampleQuality(dx9)", (int32_t *)&rc.msaa_quality);
    gini_get_int(f, "TextureFilter", (int32_t *)&rc.tex_filter);
    gini_get_int(f, "Anisotropy", (int32_t *)&rc.anisotropy);
    get_u8(f, "ForceMultiThreaded", &rc.force_mt);
    get_u8(f, "WaitVSync", &rc.wait_vsync);
    get_u8(f, "TripleBuffer", &rc.triple_buffer);
    get_u8(f, "CompressedTexture", &rc.compressed_tex);
    get_u8(f, "LowResoTexture", &rc.lowreso_tex);
    get_u8(f, "SortAlphaTexture", &rc.sort_alpha_tex);
    get_u8(f, "ForceSoftwareVP", &rc.force_swvp);
    gini_get_guid(f, "DeviceIdentifier", (uint8_t *)&rc.device_id);
    get_u8(f, "GammaEnable", &rc.gamma_enable);
    get_f32(f, "GammaValue", &rc.gamma);
    get_u8(f, "WindVS", &rc.wind_vs);
    get_u8(f, "WaterVS", &rc.water_vs);
    get_u8(f, "CloudVS", &rc.cloud_vs);
    get_u8(f, "PointLightVS", &rc.pointlight_vs);
    get_u8(f, "Mipmap", &rc.mipmap);
    get_u8(f, "DisableMovies", &rc.disable_movies);

    int32_t cmin = 5, cmax = 10000;
    gini_select(f, "kernel");
    gini_get_int(f, "ClampInternalFrameRateMin", &cmin);
    gini_get_int(f, "ClampInternalFrameRateMax", &cmax);
    if (cmax < 60) cmax = 60;
    else if (cmax > 10000) cmax = 10000;
    if (cmin > cmax) cmin = cmax;
    int32_t prio = 0, proc_aff = 0, thr_main = 0, thr_bgm = 0, pos_x = 0, pos_y = 0;
    gini_get_int(f, "ProcessPriorityClass", &prio);
    gini_get_int(f, "ProcessAffinityMask", &proc_aff);
    gini_get_int(f, "ThreadAffinityMask_Main", &thr_main);
    gini_get_int(f, "ThreadAffinityMask_BGM", &thr_bgm);
    gini_get_int(f, "WindowPosX", &pos_x);
    gini_get_int(f, "WindowPosY", &pos_y);

    uint8_t *const flags = (uint8_t *)&in + 0x9c;   /* +0 mouse_fixed, +1 PadAnalog, +2 DashControl, +3 AtkBtnMagic, +4 AlwaysDashOK */
    in.c.dead_zone = 0.35f;                                              /* .rdata 0x563160 */
    in.c.unk_94 = 0.5f;
    in.c.unk_98 = 1.0f;
    in.c.devices = 15;
    in.c.dtap_max = 12;
    flags[0] = 1;
    flags[2] = 1;
    *R.pad_analog = 0;
    *R.dash = 1;
    *R.atk_magic = 0;
    *R.dash_ok = 0;
    gini_select(f, "input");
    get_u8(f, "MouseButtonAlwaysOkCancel", &flags[0]);
    get_u8(f, "PadAnalog", &flags[1]);
    get_u8(f, "DashControl", &flags[2]);
    get_u8(f, "AtkBtnMagic", &flags[3]);
    get_u8(f, "AlwaysDashOK", &flags[4]);
    int32_t v = 0;
    const int has_index = gini_get_int(f, "FileIndex", &v) >= 0;
    for (int i = 0; i < 34; i++) {
        char key[32], val[32], name[32];
        sprintf(key, "Assign{%s}", g_yengc.assign[i].name);
        in.c.bind[i] = g_yengc.bind_def[i].code;
        memset(val, 0, sizeof val);
        gini_get_str(f, key, val, 32, 0);
        if (val[0]) {
            str_strip_blanks(val);
            for (int k = 0; k < 131; k++) {
                strcpy(name, g_yengc.keys[k].name);                      /* (unbounded) */
                str_strip_blanks(name);
                if (crt_stricmp(val, name) == 0) {
                    in.c.bind[i] = g_yengc.keys[k].code;
                    break;
                }
            }
        } else if (has_index) in.c.bind[i] = -1;
    }
    v = (int32_t)(esp - 0x240);
    gini_get_int(f, "GamePadID", &v);
    *g_yengc.pad_want = v;
    get_f32(f, "DeadZone", &in.c.dead_zone);
    get_f32(f, "RunWalkThreshold", &in.c.unk_94);
    get_f32(f, "MouseSensitivity", &in.c.unk_98);
    gini_get_int(f, "DoubleClickFrame", (int32_t *)&in.c.dtap_max);
    uint8_t no_ctrl = 0, mapped = 1;
    gini_select(f, "debug");
    get_u8(f, "NoInitializeGameCtrl", &no_ctrl);
    if (no_ctrl) in.c.devices &= ~4u;
    gini_select(f, "kernel");
    get_u8(f, "AccessArchiveViaMemoryMappedFile", &mapped);

    static const uint32_t layers[28] = {                                 /* 14 x {by_depth, cap} */
        0, 32, 0, 32, 0, 32, 0, 32, 1, 40, 0, 0x4000, 1, 0x4000,
        0, 32, 0, 0x2000, 1, 0x5000, 1, 0x800, 1, 0x3c000, 1, 0x500, 0, 0x1400,
    };
    ge_startup st;
    st.flags = 0xe018b1;
    st.hwnd = *A.hwnd;
    st.windowed = *g_yengc.windowed;
    st.pos_x = pos_x;
    st.pos_y = pos_y;
    st.rcfg = &rc;
    st.incfg = &in.c;
    st.audio = (ge_audio *)(void *)&au;
    st.rc_caps = g_yengc.rc_caps;
    st.layers = layers;
    st.base = g_yengc.base;
    st.map = mapped;
    st.clamp_min = (uint32_t)cmin;
    st.clamp_max = (uint32_t)cmax;
    st.priority = (uint32_t)prio;
    st.proc_aff = (uint32_t)proc_aff;
    st.thread_main = (uint32_t)thr_main;
    st.thread_bgm = (uint32_t)thr_bgm;
    const int32_t r = subsys_start(&st, err);
    if (r >= 0) cast_tables_init();
    return r;
}
