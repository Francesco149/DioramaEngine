/* gshot.c — see gshot.h. */
#include "gshot.h"
#include "gmovie.h"
#include "gfile.h"
#include "sysapi.h"
#include <stdio.h>
#include <string.h>
#ifdef DE_GAME_YSF
#include "ysf/ggfx.h"
#define SHOT_N 100000
#define SHOT_MAPPING "ysf_win_share"
#define SHOT_CLASS "ClassYsFConfig"
#define SHOT_TOOL "config_dx9.exe -s"
#else
#define SHOT_N 100
#define SHOT_MAPPING "ys6_win_share"
#define SHOT_CLASS "ClassYs6Config"
#define SHOT_TOOL "config.exe -s"
#endif

static IDirect3DDevice9 *s_dev;
static int32_t s_bb[2];
gshot_refs g_gshot = { &s_dev, &s_bb[0], &s_bb[1] };
gshot_calls g_gshot_calls = { path_mkdirs, sprintf, gfile_exists, GetActiveWindow, GetDC, GetDeviceCaps, ReleaseDC,
                              GetClientRect, ClientToScreen, CreateFileMappingA, MapViewOfFile, UnmapViewOfFile, CloseHandle,
                              FindWindowA, SendMessageA, CreateProcessA, SleepEx };

/* FUN_004c2210 (thiscall): vt[0] (Image32's / ImageHandler's: 0x4c2270, the reset), then an owned block of h·w·bpp + 7
 * bytes (operator new[]; none → E_OUTOFMEMORY), pitch w·bpp, w, h, bits = the block rounded up to 8 */
int32_t img_alloc(rimage *m, int32_t bpp, int32_t w, int32_t h)
{
    img_reset(m);
    uint8_t *b = g_sys.new_arr((uint32_t)h * (uint32_t)w * (uint32_t)bpp + 7u);
    m->owned = b;
    if (!b) return (int32_t)0x8007000Eu;
    m->pitch = w * bpp;
    m->w = w;
    m->h = h;
    m->bits = (uint8_t *)(((uintptr_t)b + 7u) & ~(uintptr_t)7u);
    return 0;
}

/* FUN_00430410 / YSF_00415780 (Felghana: NN < 100000, its own names): "screenshot\" made; the first free "screenshot\imgNN.png" (NN < 100; none → 0); the screen's size
 * (GetDeviceCaps HORZRES / VERTRES of the active window's DC); a D3DPOOL_SCRATCH A8R8G8B8 surface of it, the front buffer
 * into it, locked: an Image32 view (bits, pitch, the back buffer's w / h 0x5da4e0 / 0x5da4e4) whose client rect (in
 * screen coordinates) is copied into an owned Image32 (0x4c2210, 0x4c2520), unlocked; the mapping "ys6_win_share" of
 * 4·w·h + 96 bytes: the name at +16, pitch / w / h at +4 / +8 / +12, the flag +0 = 0, the pixels at +96; the tool's
 * window (class "ClassYs6Config") gets 0x402, else `config.exe -s` is started (its handles closed); alertable 100 ms sleeps
 * until the flag is set; unmapped, closed; both images reset (0x4c2270), the surface released. Returns the last HRESULT
 * (the surface's creation's when it failed). */
int32_t gshot_capture(HWND h)
{
    const gshot_calls *C = &g_gshot_calls;
    const gshot_refs *R = &g_gshot;
    char name[260];
    uint32_t n;
    C->mkdirs("screenshot\\", 0);
    for (n = 0;; n++) {
        if (n >= SHOT_N) return 0;
        C->sprintf_(name, "screenshot\\img%02u.png", n);
        if (!C->exists(name, 3)) break;
    }
    IDirect3DSurface9 *surf = NULL;
    HWND aw = C->active();
    HDC dc = C->get_dc(aw);
    int sw = C->caps(dc, HORZRES), sh = C->caps(dc, VERTRES);
    C->release_dc(aw, dc);
    IDirect3DDevice9 *dev = *R->device;
    int32_t r = (int32_t)IDirect3DDevice9_CreateOffscreenPlainSurface(dev, (UINT)sw, (UINT)sh, D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH,
                                                                        &surf, NULL);
    if (r >= 0) {
        int32_t r2 = (int32_t)IDirect3DDevice9_GetFrontBufferData(*R->device, 0, surf);
        if (r2 >= 0) {
            D3DLOCKED_RECT lr;
            r2 = (int32_t)IDirect3DSurface9_LockRect(surf, &lr, NULL, 0);
            if (r2 >= 0) {
                rimage src, dst;
                img32_init_view(&src, lr.pBits, lr.Pitch, *R->bb_w, *R->bb_h);
                RECT rc;
                C->client_rect(h, &rc);
                int32_t w = rc.right - rc.left, ht = rc.bottom - rc.top;
                C->client_to_screen(h, (POINT *)&rc);
                rc.right = rc.left + w;
                rc.bottom = rc.top + ht;
                img32_init(&dst);
                img_alloc(&dst, 4, w, ht);
#ifdef DE_GAME_YSF
                g_yggfx_calls.blit(&dst, (const int32_t *)&rc, &src);
#else
                img32_blit(&dst, &src, 0, 0, NULL, (const int32_t *)&rc);
#endif
                IDirect3DSurface9_UnlockRect(surf);
                HANDLE m = C->mapping(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)(4 * w * ht + 0x60), SHOT_MAPPING);
                if (m) {
                    uint8_t *v = C->map_view(m, FILE_MAP_ALL_ACCESS, 0, 0, 0);
                    if (v) {
                        strcpy((char *)v + 16, name);
                        *(int32_t *)(v + 4) = 4 * w;
                        *(int32_t *)(v + 8) = w;
                        *(int32_t *)(v + 12) = ht;
                        *(volatile uint32_t *)v = 0;
                        memcpy(v + 0x60, dst.bits, (size_t)(*(int32_t *)(v + 4) * ht));
                        HWND cfg = C->find_window(SHOT_CLASS, NULL);
                        if (cfg) C->send(cfg, 0x402, 0, 0);
                        else {
                            STARTUPINFOA si;
                            PROCESS_INFORMATION pi;
                            memset(&si, 0, sizeof si);
                            memset(&pi, 0, sizeof pi);
                            si.cb = sizeof si;
                            static char cmd[] = SHOT_TOOL;
                            if (C->create_process(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
                                C->close(pi.hThread);
                                C->close(pi.hProcess);
                            }
                        }
                        while (!*(volatile uint32_t *)v) C->sleep_ex(100, TRUE);
                        C->unmap(v);
                    }
                    C->close(m);
                }
                img32_fini(&dst);
                img32_fini(&src);
            }
        }
        r = r2;
    }
    if (surf) IDirect3DSurface9_Release(surf);
    return r;
}
