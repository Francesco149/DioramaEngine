/* ysf/sysboot.c — see ysf/sysboot.h. */
#include "ysf/sysboot.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "gquitdev.h"
#include "nnk.h"
#include "pacer.h"
#include "rinput.h"
#include "rshader.h"
#include "rsprite.h"
#include "sysapi.h"
#include "system.h"
#include "ysf/cache.h"
#include "ysf/stl.h"
#include "ysf/xform.h"

#define K g_ysys_calls
ysys_refs g_ysys;
ysys_calls g_ysys_calls;

static uint32_t com0(void *o, uint32_t off)
{
    void *const *vt = *(void *const *const *)o;
    return ((ULONG (WINAPI *)(void *))vt[off / 4])(o);
}

/* YSF_0050e3c0 (Ys VI 0x4d3c40, gmovie.c's cursor_set_pos, without the mode for y): both devices' mouse (x, y) cleared, both slots'
 * cursor (x, y), the OS cursor at the screen's point: x by the client's width / 640, or with mode_x on a backbuffer other than 4:3
 * fitted (0x5131d0); y by its height / 480; both back through the 368 / 320 and 288 / 240 of the poll */
void cursor_put(int32_t x, int32_t y, int32_t mode_x)
{
    const rinput_refs *in = &g_rinput;
    for (int i = 0; i < 2; i++) {
        in->dev[i].m_x = 0;
        in->dev[i].m_y = 0;
        in->slots[i].cur_x = x;
        in->slots[i].cur_y = y;
    }
    const uint32_t hw = (uint32_t)*in->half_w;
    int32_t sx;
    if (mode_x && *g_ysys.aspect_x != 1.0) sx = crt_ftol(rs_fit((double)x, 0, mode_x, 0));        /* 0x50e422 */
    else sx = (int32_t)((uint32_t)in->client[0] * (uint32_t)x) / 640;
    const int32_t sy = (int32_t)((uint32_t)in->client[1] * (uint32_t)y) / 480;
    const uint32_t py = (uint32_t)((int32_t)((uint32_t)sy * 240u) / 288) + (uint32_t)in->org[1];
    const uint32_t px = (uint32_t)((int32_t)(((uint32_t)sx - hw) * 320u) / 368) + (uint32_t)in->org[0] + hw;
    K.cur_set((int)px, (int)py);                                                 /* 0x50e4ad */
}

/* a cue's effect: IDirectInputEffect::Start(1, 0) +0x1c */
static void fx_start(int32_t cue)
{
    void *e = g_ysys.pad_fx[cue].fx;
    if (e) ((HRESULT (WINAPI *)(void *, DWORD, DWORD))(*(void ***)e)[7])(e, 1, 0);
}

/* YSF_0050e4c0 (ESI): the cue played last stopped; this one started when the pad and its rumble are on (twice when there was one
 * before); remembered */
void rumble_play(int32_t cue)
{
    const int32_t last = *g_ysys.rumble;
    if (last != -1) {
        void *e = g_ysys.pad_fx[last].fx;
        if (e) com0(e, 0x20);                                                    /* 0x50e4df Stop */
        if (*g_ysys.pad_on && *g_ysys.ff_on) fx_start(cue);                      /* 0x50e50e */
    }
    if (*g_ysys.pad_on && *g_ysys.ff_on) fx_start(cue);                          /* 0x50e53d */
    *g_ysys.rumble = cue;
}

/* YSF_0050ecc0 (EAX hwnd): 0x4d0670's second half: the devices asked for and not yet made — mouse, pad, keyboard (their results unread) */
int32_t dinput_devices(HWND hwnd, uint32_t devices)
{
    if ((devices & 2) && !*g_rinput.mouse) mouse_open(hwnd, (devices >> 5) & 1);
    if ((devices & 4) && !*g_rinput.pad) pad_open(hwnd);
    if ((devices & 1) && !*g_rinput.kbd) kbd_open(hwnd, (devices >> 4) & 1);
    return 0;
}

/* YSF_0050f880 (Ys VI 0x4cff00, gengine.c's subsys_startup): the engine's window / windowed flag (fullscreen: the saved position = the
 * block's), the window origin; the priority class (above / below normal only from OS index 0xB on); the affinity masks; the archives
 * (release\data, then release\data_us when its .na opens: its failure writes the text and goes on); then each subsystem the flags ask
 * for, the first failure's text into err and its result returned. PlayBgm and PlayEffect both off: no DSound, no AudioMgr */
int32_t subsys_start(const ge_startup *a, char *err)
{
    const HINSTANCE hinst = (HINSTANCE)K.module(NULL);                           /* 0x50f88d */
    uint32_t fl = a->flags;
    *g_gboot.eng_hwnd = a->hwnd;
    *g_gboot.eng_windowed = a->windowed != 0;
    if (!*g_gboot.eng_windowed) {
        g_gboot.win_pos[0] = a->pos_x;
        g_gboot.win_pos[1] = a->pos_y;
    }
    window_origin(a->hwnd);
    const uint32_t pr = a->priority;
    if (pr && ((*g_system.os_index >= 0xb && (pr == 0x8000 || pr == 0x4000)) || pr == 0x80 || pr == 0x20 || pr == 0x40 || pr == 0x100))
        K.prio_set(K.proc(), pr);
    DWORD_PTR m = 0, sm = 0;                                                     /* retail: unset when the call fails */
    K.aff_get(K.proc(), &m, &sm);
    if (*g_system.os_index >= 0xb) {
        m &= a->proc_aff;
        if (m) K.aff_set(K.proc(), m);
    }
    const DWORD_PTR tm = a->thread_main & m, bgm = a->thread_bgm & m;
    if (tm) K.thr_aff(K.thr_cur(), tm);
    int32_t r;
    if (a->base) {
        r = nnk_mount_base(g_ysys.vfs, a->base, 0);                              /* 0x50f970 (the map flag not passed) */
        if (r < 0) {
            strcpy(err, "failed: release\\data.? not found(1).");
            return r;
        }
        void *f = K.fopen("release\\data_us.na", "r");
        if (f) {
            K.fclose(f);
            if (nnk_mount_overlay(g_ysys.vfs, "data_us", a->map) < 0) strcpy(err, "failed: release\\data_us.? not found(3).");
        }
    }
    if (fl & 1) {
        r = rd_init(a->rcfg);
        if (r < 0) {
            strcpy(err, "failed: Subsys D3D::Initialize");
            return r;
        }
    }
    if (fl & 0x10) {
        const uint32_t dev = a->incfg->devices;
        const HWND hwnd = *g_gboot.eng_hwnd;
        r = K.di_create(hinst, 0x800, g_gboot.iid_di8, (void **)g_gboot.di, NULL);   /* 0x50fa28 */
        if (r >= 0) r = dinput_devices(hwnd, dev);
        if (r < 0) {
            strcpy(err, "failed: Subsys DInput::Initialize");
            return r;
        }
    }
    if (fl & 0x80) {
        r = input_config(a->incfg, 0, *g_gboot.eng_hwnd);
        if (r < 0) {
            strcpy(err, "failed: Subsys OS version");
            return r;
        }
        if (a->rcfg) {
            ((int32_t *)g_rinput.client)[0] = a->rcfg->bb_width;
            ((int32_t *)g_rinput.client)[1] = a->rcfg->bb_height;
        }
    }
    void *au = a->audio;
    if (au && ((const uint8_t *)au)[0x25]) fl &= 0xfffff7dfu;                    /* (Ys VI +0x21) */
    if (fl & 0x20) {
        r = K.ds_init(au);                                                       /* 0x50fabf */
        if (r < 0) {
            strcpy(err, "failed: Subsys DSound::Initialize");
            return r;
        }
    }
    if (fl & 0x800) {
        r = K.audio_init(au, bgm);                                               /* 0x50faf1 */
        if (r < 0) {
            strcpy(err, "failed: Subsys AudioMgr::Initialize");
            return r;
        }
    }
    if (fl & 0x1000) {
        r = rc_init(a->rc_caps);
        if (r < 0) {
            strcpy(err, "failed: Subsys ResrcMgr::Initialize");
            return r;
        }
    }
    if (fl & 0x200000) {
        pacer_init(a->clamp_min, a->clamp_max);
        frame_quantum(*g_gboot.eng_windowed);
    }
    if (fl & 0x800000) {
        r = xf_renderer_init(a->layers);
        if (r < 0) {
            strcpy(err, "failed: Subsys Renderer::Initialize");
            return r;
        }
        K.view_defaults();                                                       /* 0x50fb9a */
        const uint32_t w = (uint32_t)a->rcfg->bb_width, h = (uint32_t)a->rcfg->bb_height;
        glyph_init((int32_t)(w * 21u / 640u), (int32_t)(h * 21u / 480u), 0x100);
    }
    return 0;
}

static void drop(void **p)
{
    if (*p) {
        com0(*p, 8);
        *p = NULL;
    }
}

/* YSF_0050fbe0 (Ys VI 0x4cfa60, gquitdev.c's gq_platform_teardown, its callees inlined): the sound, the EAX listener's interfaces, the 3D
 * listener and the device, the two scratch buffers, the renderer's lists, the cache, DirectInput, the shaders, the D3D device and
 * object; the arena (its owner 0, MEM_RELEASE); a timeBeginPeriod reference dropped (> 0 only), timeEndPeriod when it reaches 0 */
void subsys_stop(void)
{
    const ysys_refs *R = &g_ysys;
    K.audio_quit();                                                              /* 0x50fbe1 */
    K.eax_clean(R->eaxl);                                                        /* 0x50fbeb */
    drop(R->listener);
    drop(R->ds);
    for (int i = 0; i < 2; i++)
        if (*R->scratch[i]) {
            g_sys.delete_arr(*R->scratch[i]);
            *R->scratch[i] = NULL;
        }
    xf_lists_free();
    rc_quit();
    gqd_input_release();
    rs_release_shaders();
    *R->vs = -1;
    drop(R->d3d_dev);
    drop(R->d3d);
    void *arena = *g_system.scratch;
    *g_system.scratch_owner = NULL;
    if (arena) {
        K.vfree(arena, 0, MEM_RELEASE);
        *g_system.scratch = NULL;
    }
    if (*g_system.period_refs > 0 && --*g_system.period_refs == 0) K.time_end(g_system.tc[0]);
}

/* YSF_0050fd40 (cdecl, the CRT's new handler): bad_alloc thrown with the size in its text */
int new_handler(size_t n)
{
    char msg[100];
    stl_exc e;
    snprintf(msg, sizeof msg, "nh:Cannot allocate memory[%u byte]\n", (unsigned)n);
    bad_alloc_init(&e, msg);
    K.throw_(&e, K.bad_alloc_info);
    return 0;
}

/* YSF_0050fda0 (EAX; Ys VI 0x4cfc20): a private heap of that many pages, a block of all of it, both freed */
void heap_touch(uint32_t pages)
{
    const uint32_t n = pages << 12;
    const HANDLE h = K.heap_new(1, n, 0);
    if (!h) return;
    void *p = K.heap_alloc(h, 1, n);
    if (p) K.heap_free(h, 1, p);
    K.heap_del(h);
}
