/* gdevice.c — the device's post-init and reset and their callees. See gdevice.h.
 * x87: retail's float stores forced (f32), long double between them — the arithmetic on the x87 under the caller's control
 * word (24-bit after CreateDevice), as retail's; unsigned → float conversions are `fild` (+ 2^32 below 0: exact in long
 * double); constants written as the double values they are (.rdata in comments). */
#include "gdevice.h"
#include "fild.h"
#include <string.h>
#include "d3dbuf.h"
#include "d3denum.h"
#include "gboot.h"
#include "gboss4.h"
#include "gframe.h"
#include "gmisc2.h"
#include "gobj.h"
#include "gres.h"
#include "rdevice.h"
#include "rinput.h"
#include "rscene.h"
#include "rshader.h"
#include "rsprite.h"
#include "rstate.h"
#include "rterror.h"
#include "rview.h"
#include "retail_data.h"

static inline float f32(long double x) { volatile float v = (float)x; return v; }

#ifndef DE_GAME_YSF   /* Felghana: only the buffers, the reset and the screen scales, until the areas of the rest are ported */
static uint8_t s_windowed;
static HWND s_hwnd;
/* the port's own build: app.c points windowed / hwnd at its g_windowed / g_hwnd (app_main); rhost at retail's */
static uint32_t s_mirror_tex;
gdevice_refs g_gdevice = { &s_windowed, &s_hwnd, &rcursor_obj, &s_mirror_tex };

static HWND WINAPI os_desktop(void) { return GetDesktopWindow(); }
static BOOL WINAPI os_rect(HWND w, RECT *r) { return GetWindowRect(w, r); }
static BOOL WINAPI os_adjust(RECT *r, DWORD s, BOOL m, DWORD x) { return AdjustWindowRectEx(r, s, m, x); }
static LONG WINAPI os_style(HWND w, int i, LONG v) { return SetWindowLongA(w, i, v); }
static BOOL WINAPI os_move(HWND w, int x, int y, int cx, int cy, BOOL p) { return MoveWindow(w, x, y, cx, cy, p); }
static int WINAPI os_metrics(int i) { return GetSystemMetrics(i); }
gdevice_calls g_gdevice_calls = {
    mirror_release, mirror_release, mirror_release, mirror_release, mirror_release, mirror_release,
    os_desktop, os_rect, os_adjust, os_style, os_move, os_metrics,
    mirror_target, mirror_target, mirror_target, mirror_target, mirror_target,
};
#else
gdevice_calls g_gdevice_calls;
#endif
#ifndef DE_GAME_YSF

/* ---------------------------------------------------------------- the device's set-up / reset */

/* FUN_0040ad10: after the engine start-up — the cache's default-pool textures (none yet: 0x4dbd60), the triangle lists' /
 * mirrors' textures (0x430270), the renderer's buffers and targets (a tail jump) */
int32_t gd_post_init(void)
{
    rc_tex_restore_all();
    tex_rehook();
    return rs_buffers_create();
}

/* FUN_0040ae30: with a device — the frame's yield off; the buffers / targets, the mirrors' targets and the cache's
 * default-pool textures released; the mode switch (Reset) to g_windowed; all made again; the screen scales; the cursor's
 * scale; the yield on */
void gd_reset(void)
{
    if (!g_rd->dev) return;
    *g_gframe.yield = 0;
    rs_buffers_release();
    tex_lost();
    rc_tex_lose_all();
    eng_mode_set(*g_gdevice.windowed);
    rc_tex_restore_all();
    tex_rehook();
    rs_buffers_create();
    rs_screen_scales();
    cursor_scale(g_gdevice.cursor, *g_gdevice.hwnd);
    *g_gframe.yield = 1;
}

#endif

/* .rdata 0x53916c [24]: index buffer 3's six triangles (a fan of quads around vertex 0) */
RETAIL_STATIC(0x53916c, const uint16_t, s_ib3, [24]) = { 0, 1, 2, 4, 3, 1, 0, 5, 6, 8, 7, 5, 0, 9, 10, 12, 11, 9, 0, 13, 14, 16, 15, 13 };

static _Noreturn void buffers_throw(int32_t hr, const char *what)
{
    char msg[300];
    rt_format(msg, 0x12c, hr, what, 0);                                /* 0x4daa12 → 0x4c3f70 */
#ifdef DE_GAME_YSF
#define BUFFERS_LINE 661
#else
#define BUFFERS_LINE 526
#endif
    rt_throw(BUFFERS_LINE, ".\\scenegraph\\renderer.cpp", msg);                 /* 0x4daa33 → 0x4c4420, 0x4daa54 _CxxThrowException */
}

/* FUN_004da4b0 / YSF_0051ba50: the 8 fixed vertex buffers (D3DUSAGE_DYNAMIC | WRITEONLY, the default pool); index buffer 0 (dynamic, its
 * result unchecked), 1 (0..2047), 2 (512 quads' two triangles each), 3 (s_ib3) managed and write-only; the backbuffer and
 * the Z buffer (rspecial overlay_rt / overlay_ds); two Z surfaces at the power-of-two size and half of it (0x5e2794 /
 * 0x5e2798), two render-target textures (0x5e27a4 / 0x5e27a8) the same sizes and their level-0 surfaces (0x5e278c /
 * 0x5e2790). A failure throws — except vertex buffers 2..7's, which return their HRESULT (quirk: `jl` to the epilogue) */
int32_t rs_buffers_create(void)
{
    IDirect3DDevice9 *const *dev = &g_rd->dev;
    uint32_t *const sp = (uint32_t *)(void *)g_rspecial;              /* [3] 0x5e278c [6], [9] 0x5e27a4 [4] */
    char what[300];
    memset(what + 1, 0, 0x12b);
    strcpy(what, "Failed to create vertex buffer.\r\nVRAM may be insufficient.");   /* .rdata 0x5391d8 */
    int32_t r;
    if ((r = d3dvbuf_create(&g_vbufs[0], *dev, 0x42, 512, 16, 0, 0x208)) < 0) buffers_throw(r, what);
    if ((r = d3dvbuf_create(&g_vbufs[1], *dev, 0x142, 0x2000, 24, 0, 0x208)) < 0) buffers_throw(r, what);
    if ((r = d3dvbuf_create(&g_vbufs[2], *dev, 0x1c2, 512, 28, 0, 0x208)) < 0) return r;
    if ((r = d3dvbuf_create(&g_vbufs[3], *dev, 0x1d2, 512, 40, 0, 0x208)) < 0) return r;
    if ((r = d3dvbuf_create(&g_vbufs[4], *dev, 0xc4, 32, 24, 0, 0x208)) < 0) return r;
    if ((r = d3dvbuf_create(&g_vbufs[5], *dev, 0x144, 512, 28, 0, 0x208)) < 0) return r;
    if ((r = d3dvbuf_create(&g_vbufs[6], *dev, 0x1c4, 128, 32, 0, 0x208)) < 0) return r;
    if ((r = d3dvbuf_create(&g_vbufs[7], *dev, 0x2c4, 128, 40, 0, 0x208)) < 0) return r;
    strcpy(what, "Failed to create index buffer.\r\nVRAM may be insufficient.");    /* .rdata 0x53919c */
    d3dibuf_create(&g_ibufs[0], *dev, 0x800, 2, 0, 0x208);
    if ((r = d3dibuf_create(&g_ibufs[1], *dev, 0x800, 2, 1, 8)) < 0) buffers_throw(r, what);
    uint32_t start = 0;
    uint16_t *ix = d3dibuf_lock(&g_ibufs[1], 0x800, &start, 2 * g_ibufs[1].pos, 0x1000);
    for (uint32_t i = 0; i < 0x800; i++) ix[i] = (uint16_t)i;
    d3dibuf_unlock(&g_ibufs[1]);
    if ((r = d3dibuf_create(&g_ibufs[2], *dev, 0xc00, 2, 1, 8)) < 0) buffers_throw(r, what);
    start = 0;
    ix = d3dibuf_lock(&g_ibufs[2], 0xc00, &start, 2 * g_ibufs[2].pos, 0x1800);
    for (uint32_t k = 0; k < 0x200; k++, ix += 6) {
        const uint16_t b = (uint16_t)(4 * k);
        ix[0] = b;
        ix[1] = (uint16_t)(b + 1);
        ix[2] = (uint16_t)(b + 2);
        ix[3] = (uint16_t)(b + 2);
        ix[4] = (uint16_t)(b + 1);
        ix[5] = (uint16_t)(b + 3);
    }
    d3dibuf_unlock(&g_ibufs[2]);
    if ((r = d3dibuf_create(&g_ibufs[3], *dev, 24, 2, 1, 8)) < 0) buffers_throw(r, what);
    start = 0;
    memcpy(d3dibuf_lock(&g_ibufs[3], 24, &start, 2 * g_ibufs[3].pos, 0x30), s_ib3, sizeof s_ib3);
    d3dibuf_unlock(&g_ibufs[3]);
    strcpy(what, "Failed to get backbuffer.");                        /* .rdata 0x539150 */
    if ((r = IDirect3DDevice9_GetRenderTarget(*dev, 0, (IDirect3DSurface9 **)(void *)&g_rspecial->overlay_rt)) < 0)
        buffers_throw(r, what);
    strcpy(what, "Failed to get Z buffer.");                          /* .rdata 0x539138 */
    if ((r = IDirect3DDevice9_GetDepthStencilSurface(*dev, (IDirect3DSurface9 **)(void *)&g_rspecial->overlay_ds)) < 0)
        buffers_throw(r, what);
    strcpy(what, "Failed to create Z buffer rendering target.\r\nVRAM may be insufficient.");   /* .rdata 0x5390f0 */
    float pw, ph;
    memcpy(&pw, &g_scene->unk_3c0, 4);                                /* 0x5e63c0 / 0x5e63c4 (0x4d9210's floats) */
    memcpy(&ph, &g_scene->unk_3c4, 4);
    const int32_t w = (int32_t)(int64_t)pw, h = (int32_t)(int64_t)ph;  /* fistp qword, truncating */
    for (uint32_t k = 2; k <= 3; k++) {
        int32_t zw = w, zh = h;
        if (k == 3) { zw = w / 2; zh = h / 2; }
        if ((r = IDirect3DDevice9_CreateDepthStencilSurface(*dev, (UINT)zw, (UINT)zh, g_rd->pp.AutoDepthStencilFormat,
                                                            D3DMULTISAMPLE_NONE, 0, FALSE,
                                                            (IDirect3DSurface9 **)(void *)&sp[3 + k], NULL)) < 0)
            buffers_throw(r, what);
    }
    for (uint32_t j = 0; j <= 1; j++) {
        int32_t tw = w, th = h;
        if (j == 1) { tw = w / 2; th = h / 2; }
        strcpy(what, "Failed to create render target texture.\r\nVRAM may be insufficient.");   /* .rdata 0x5390a8 */
        if ((r = IDirect3DDevice9_CreateTexture(*dev, (UINT)tw, (UINT)th, 1, D3DUSAGE_RENDERTARGET, g_rd->pp.BackBufferFormat,
                                                D3DPOOL_DEFAULT, (IDirect3DTexture9 **)(void *)&sp[9 + j], NULL)) < 0)
            buffers_throw(r, what);
        IDirect3DTexture9 *t = (IDirect3DTexture9 *)(uintptr_t)sp[9 + j];
        if ((r = IDirect3DTexture9_GetSurfaceLevel(t, 0, (IDirect3DSurface9 **)(void *)&sp[3 + j])) < 0)
            buffers_throw(r, what);
    }
    return r;
}

/* FUN_004daa60 / YSF_0051c1d0: index buffers 1, 2, 3, 0, vertex buffers 7..0 released; the scene's layers reset (0x4d9110); the six
 * surfaces 0x5e278c.. and the four textures 0x5e27a4.. released and cleared */
void rs_buffers_release(void)
{
    d3dibuf_release(&g_ibufs[1]);
    d3dibuf_release(&g_ibufs[2]);
    d3dibuf_release(&g_ibufs[3]);
    d3dibuf_release(&g_ibufs[0]);
    for (int32_t k = 7; k >= 0; k--) d3dvbuf_release(&g_vbufs[k]);
    rs_scene_reset();
    uint32_t *const sp = (uint32_t *)(void *)g_rspecial;
    for (uint32_t i = 0; i < 6; i++) {
        IUnknown *u = (IUnknown *)(uintptr_t)sp[3 + i];
        if (u) {
            u->lpVtbl->Release(u);
            sp[3 + i] = 0;
        }
    }
    for (uint32_t i = 0; i < 4; i++) {
        IUnknown *u = (IUnknown *)(uintptr_t)sp[9 + i];
        if (u) {
            u->lpVtbl->Release(u);
            sp[9 + i] = 0;
        }
    }
}

#ifndef DE_GAME_YSF
/* ---------------------------------------------------------------- the cache's default-pool textures */

/* FUN_004dbd60: the cache made — list 0 then 1, each record first to last (`last` re-read): a texture record's lost
 * default-pool texture loaded again (0x4ded60). (The _SECURE_SCL checks 0x4fbf0e not ported: gcache.h) */
void rc_tex_restore_all(void)
{
    if (!*g_rc.lists) return;
    for (uint32_t off = 0; off < 0x30; off += 24) {
        rc_list *l = (rc_list *)(void *)((uint8_t *)*g_rc.lists + off);   /* 0x5e64c8 re-read */
        for (rc_rec *r = l->first; r != l->last; r++)
            if (r->type == 0) rc_tex_restore(r);
    }
}

/* FUN_004dbe30: as 0x4dbd60, list 1 then 0: a texture record's default-pool texture released (0x4de5f0) */
void rc_tex_lose_all(void)
{
    if (!*g_rc.lists) return;
    for (int32_t off = 24; off >= 0; off -= 24) {
        rc_list *l = (rc_list *)(void *)((uint8_t *)*g_rc.lists + off);
        for (rc_rec *r = l->first; r != l->last; r++)
            if (r->type == 0) rc_tex_lose(r);
    }
}

/* FUN_004ded60: no texture and the default pool (info.pool 0) — loaded again with the record's own info as the loader's
 * parameters (0x4de6e0: mips ← levels, format, pool), then AddRef'd up to its references (signed: refs − 1 times) */
int32_t rc_tex_restore(rc_rec *r)
{
    if (r->res || r->info.pool) return 0;
    const int32_t hr = rc_tex_loader(r, (const rc_texparam *)(const void *)&r->info);
    if (hr < 0) return hr;
    for (int32_t i = 1; i < r->refs; i++) {
        IUnknown *u = r->res;                                          /* +4 re-read */
        u->lpVtbl->AddRef(u);
    }
    return hr;
}

/* FUN_004de5f0: a texture in the default pool — Released until its count is 0, +4 cleared */
void rc_tex_lose(rc_rec *r)
{
    if (!r->res || r->info.pool) return;
    for (;;) {
        IUnknown *u = r->res;
        if (!u->lpVtbl->Release(u)) break;
    }
    r->res = NULL;
}

/* ---------------------------------------------------------------- the mirrors' targets */

/* FUN_00430370: the pools built — each boss pool's first live object's mirror target released, then GoXx's live list from
 * the last (sub 26: the mirror). Its mirror of 0x430270 (gmisc2.c tex_rehook) */
void tex_lost(void)
{
    if (!*g_gpools.built) return;
    void *b;
    if ((b = g_gobj.pool[GP_BOSS1].live[0])) boss1_tex_lost(b);       /* 0x430388 */
    if ((b = g_gobj.pool[GP_BOSS2].live[0])) boss2_tex_lost(b);       /* 0x430399 */
    if ((b = g_gobj.pool[GP_BOSS3].live[0])) boss3_tex_lost(b);       /* 0x4303aa */
    if ((b = g_gobj.pool[GP_BOSS4].live[0])) boss4_tex_lost(b);       /* 0x4303ba */
    if ((b = g_gobj.pool[GP_BOSS5].live[0])) boss5_tex_lost(b);       /* 0x4303cb */
    if ((b = g_gobj.pool[GP_BOSS7].live[0])) boss7_tex_lost(b);       /* 0x4303dc */
    const int32_t n = (int32_t)g_gobj.pool[GP_XX].n;                   /* 0x559f84 */
    void **live = g_gobj.pool[GP_XX].live;                             /* 0x559f80 */
    for (int32_t i = n - 1; i >= 0; i--) {                             /* add esi, −1; js */
        gobj *x = live[i];
        if (x->sub == 26) xx_tex_lost(x);                              /* 0x4303fe */
    }
}

static struct gxx_mirror *at(void *o, uint32_t off) { return (struct gxx_mirror *)(void *)((uint8_t *)o + off); }
/* FUN_0046f500: GoBoss1's mirror (+0x4A0, gboss1.h bs1_boss.mirror) released (0x4b9cc0, a tail jump) */
void boss1_tex_lost(void *boss) { g_gdevice_calls.lost_boss1(at(boss, 0x4a0)); }
/* FUN_00472a10: GoBoss2's (+0x3A0, gboss2.h bs2_boss.mirror) */
void boss2_tex_lost(void *boss) { g_gdevice_calls.lost_boss2(at(boss, 0x3a0)); }
/* FUN_004754c0: GoBoss3's (+0x3B0, gboss3.h bs3_boss.mirror) */
void boss3_tex_lost(void *boss) { g_gdevice_calls.lost_boss3(at(boss, 0x3b0)); }
/* FUN_0047d940: GoBoss5's (+0x3A0: gboss5.h bs5_boss.mirror) */
void boss5_tex_lost(void *boss) { g_gdevice_calls.lost_boss5(at(boss, 0x3a0)); }
/* FUN_00481dd0: GoBoss7's (Galba-Roa, +0x800: gboss7s.h bs7s_boss.mirror; IDA's lead name says GoBoss8) */
void boss7_tex_lost(void *boss) { g_gdevice_calls.lost_boss7(at(boss, 0x800)); }
/* FUN_004a20c0: GoXx sub 26's (+0x160, gxx.h gxx_mirror) */
void xx_tex_lost(void *xx) { g_gdevice_calls.lost_xx(at(xx, 0x160)); }

/* a made target: its texture (+0x40) → 0x5e6190 and EAX; else the HRESULT */
static int32_t made(int32_t r, struct gxx_mirror *m)
{
    if (r < 0) return r;
    r = (int32_t)(uintptr_t)m->tex;
    *g_gdevice.mirror_tex = (uint32_t)r;
    return r;
}
/* the bosses' arguments: .rdata 0x52ce58 (16, twice: fst / fstp), 0x52fe50 (0.01f), 0x52da70 (128) */
#define BOSS_TARGET(fn, m) made(g_gdevice_calls.fn((m), 512, 512, 16.0f, 16.0f, 0x1.47ae14p-7f, 128.0f), (m))
/* FUN_0046f650: the device reset (0x430270) — GoBoss1's mirror (+0x4A0) its 512 × 512 target again (16, 16, 0.01, 128); made:
 * its texture → 0x5e6190 (EAX the texture, else the HRESULT) */
int32_t boss1_tex_reset(void *boss) { return BOSS_TARGET(reset_boss1, at(boss, 0x4a0)); }
/* FUN_00472a40: GoBoss2's (+0x3A0) */
int32_t boss2_tex_reset(void *boss) { return BOSS_TARGET(reset_boss2, at(boss, 0x3a0)); }
/* FUN_00475650: GoBoss3's (+0x3B0) */
int32_t boss3_tex_reset(void *boss) { return BOSS_TARGET(reset_boss3, at(boss, 0x3b0)); }
/* FUN_00482090: GoBoss7's (+0x800; pool GP_BOSS7; IDA's lead name says GoBoss8) */
int32_t boss7_tex_reset(void *boss) { return BOSS_TARGET(reset_boss7, at(boss, 0x800)); }
#undef BOSS_TARGET
/* FUN_004a4550: GoXx sub 26's (+0x160): 64 × 64, 2.5 (.rdata 0x530cb8, twice), 0.01, 128 — as its set-up 0x4a7a30 */
int32_t xx_tex_reset(void *xx)
{
    struct gxx_mirror *m = at(xx, 0x160);
    return made(g_gdevice_calls.reset_xx(m, 64, 64, 2.5f, 2.5f, 0x1.47ae14p-7f, 128.0f), m);
}

/* ---------------------------------------------------------------- the mode switch */

/* FUN_004cfb10: the engine's windowed flag (0x5daba0); the device Reset (0x4d8560); the frame quantum at the refresh rate
 * (read after the Reset's validation), vsync-paced only fullscreen with WaitVSync and a rate; the window's origin; the
 * mouse's swapped buttons (pushed (1, windowed): unread) */
uint8_t eng_mode_set(uint8_t windowed)
{
    *g_gboot.eng_windowed = windowed;
    rd_reset(windowed);
    const int32_t hz = g_rd->cfg.refresh_rate;                       /* 0x5da344 */
    uint8_t on = 0;
    if (!windowed && g_rd->cfg.wait_vsync && hz) on = 1;
    pacer_quantum((uint32_t)hz, on);
    window_origin(*g_gboot.eng_hwnd);
    return swap_btn_poll();
}

#endif
/* FUN_004d3c20: GetSystemMetrics(SM_SWAPBUTTON) != 0 → 0x5db138 */
uint8_t swap_btn_poll(void)
{
#ifdef DE_GAME_YSF
    const uint8_t v = g_gboot_calls.swap_buttons(SM_SWAPBUTTON) != 0;
#else
    const uint8_t v = g_gdevice_calls.swap_buttons(SM_SWAPBUTTON) != 0;
#endif
    *(uint8_t *)g_rinput.swap_btn = v;
    return v;
}


/* FUN_004d8560 / YSF_00513fd0: the shaders released; cfg.windowed ← windowed (the old kept); the mode −1; a fresh enumeration validates
 * the config into the present parameters (0x4d8100); Reset. Done: the style — popup (0x90000000) fullscreen; windowed the
 * caption style (0x10CB0000) unless the desktop fits in the backbuffer (then popup), the client rect 0, 0, w, h adjusted to
 * it, moved by the window's position (0x569b90) — set; turned windowed: the window moved there (x, y clamped to
 * 0..w − 1 / 0..h − 1, signed) and sized. Then the state shadow invalidated, the default render mode (the mode −1 around
 * it), the vertex shaders again. EAX Reset's HRESULT */
HRESULT rd_reset(uint8_t windowed)
{
    rd_enum e;                                    /* 443 KB on the stack, as retail (0x6c35c, __alloca_probe) */
    const gdevice_calls *c = &g_gdevice_calls;
    rs_release_shaders();
    const uint8_t old = g_rd->cfg.windowed;
    g_rd->cfg.windowed = windowed;
    g_rs->mode = 0xffffffffu;
    rd_enum_init(&e);
    rd_validate(&e);
    const HRESULT hr = IDirect3DDevice9_Reset(g_rd->dev, &g_rd->pp);
    if (hr < 0) return hr;
    const HWND hwnd = g_rd->cfg.hwnd;
    DWORD style = 0x90000000u;
    RECT rc = { 0, 0, (LONG)g_rd->pp.BackBufferWidth, (LONG)g_rd->pp.BackBufferHeight };
    if (g_rd->cfg.windowed) {
        RECT desk;
        style = 0x10cb0000u;
        c->desktop_rect(c->desktop(), &desk);                          /* 0x4d8613 / 0x4d861a */
        if ((uint32_t)desk.right <= g_rd->pp.BackBufferWidth && (uint32_t)desk.bottom <= g_rd->pp.BackBufferHeight)
            style = 0x90000000u;
        c->adjust(&rc, style, FALSE, 0);                               /* 0x4d8647 */
        rc.right -= rc.left;
        rc.bottom -= rc.top;
        rc.left += g_gboot.win_pos[0];
        rc.top += g_gboot.win_pos[1];
    }
    c->style(hwnd, GWL_STYLE, (LONG)style);                            /* 0x4d8675 */
    if (g_rd->cfg.windowed && old != g_rd->cfg.windowed) {
        int32_t x = rc.left, y = rc.top;
        if (x < 0) x = 0;
        else if (x > (int32_t)g_rd->pp.BackBufferWidth - 1) x = (int32_t)g_rd->pp.BackBufferWidth - 1;
        rc.left = x;
        if (y < 0) y = 0;
        else if (y > (int32_t)g_rd->pp.BackBufferHeight - 1) y = (int32_t)g_rd->pp.BackBufferHeight - 1;
        rc.top = y;
        c->move(hwnd, x, y, rc.right, rc.bottom, TRUE);                /* 0x4d86d2 */
    }
    rs_invalidate();
    g_rs->mode = 0xffffffffu;
    rs_defaults();
    g_rs->mode = 0xffffffffu;
    rs_load_shaders();
    return hr;
}

/* ---------------------------------------------------------------- the screen */

/* FUN_004d9210 / YSF_0051c6a0: the backbuffer over 640 × 480 (g_rscreen sx / sy) and back (isx / isy, divided last); not 640 × 480
 * (0x5e2898: 0 stored first when the width is 640); the sizes' next powers of two as floats (g_scene unk_3c0 / unk_3c4) */
void rs_screen_scales(void)
{
    const uint32_t w = g_rd->pp.BackBufferWidth, h = g_rd->pp.BackBufferHeight;   /* 0x5da4e0 / 0x5da4e4 */
    const float fw = f32((long double)w), fh = f32((long double)h);
    g_rscreen->sx = f32(fw / 640.0L);                                  /* .rdata 0x52dd48 (double) */
    g_rscreen->sy = f32(fh / 480.0L);                                  /* .rdata 0x52d038 (double) */
    if (w != 640 || (*g_rscreen_on = 0, h != 480)) *g_rscreen_on = 1;
    uint32_t pw = w & (0u - w), ph = h & (0u - h);
    while (pw < w) pw += pw;
    const float fpw = f32((long double)pw);
    memcpy(&g_scene->unk_3c0, &fpw, 4);
    while (ph < h) ph += ph;
    const float fph = f32((long double)ph);
    memcpy(&g_scene->unk_3c4, &fph, 4);
    g_rscreen->isx = f32(640.0L / fw);
    g_rscreen->isy = f32(480.0L / fh);
}

/* FUN_004c5140 / YSF_00509710: the viewport matrix m840 from the frame's viewport: x · w/2 + X + w/2, y · −h/2 + Y + h/2, z · (MaxZ −
 * MinZ) + MinZ (w/2, h/2 stored as floats first). EAX vp.Y */
int32_t view_vp_matrix(void)
{
    const D3DVIEWPORT9 *vp = &g_lens->vp;                              /* 0x5da648 */
    D3DMATRIX *m = &g_view->m840;                                      /* 0x5da840 */
    const float hw = f32((long double)vp->Width * 0.5L);               /* .rdata 0x52dab8 (double) */
    const float hh = f32(0.5L * (long double)vp->Height);
    m->_11 = hw;
    m->_12 = 0.0f;
    m->_13 = 0.0f;
    m->_14 = 0.0f;
    m->_21 = 0.0f;
    m->_22 = -hh;
    m->_23 = 0.0f;
    m->_24 = 0.0f;
    m->_31 = 0.0f;
    m->_32 = 0.0f;
    const float zmin = vp->MinZ;
    m->_33 = f32((long double)vp->MaxZ - zmin);
    m->_34 = 0.0f;
    m->_41 = f32((long double)hw + fild_u32(vp->X));
    m->_42 = f32((long double)hh + fild_u32(vp->Y));
    m->_43 = zmin;
    m->_44 = 1.0f;
    return (int32_t)vp->Y;
}
