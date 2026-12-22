/* ysf/cast.c — see cast.h. */
#include "ysf/cast.h"
#include <stdio.h>
#include <string.h>
#include "pacer.h"
#include "rdevice.h"
#include "rfont.h"
#include "rmesh.h"
#include "rstate.h"

#define DEV (g_rd->dev)
ycast_refs g_ycast;
ycast_calls g_ycast_calls;

/* FUN_00437440 / YSF_0041d1b0: the last full second's frames at the screen's top left, 0xC000FFA0, in the system font (Ys VI: the menus'):
 * ShowFPS 1 "FPS: n", else with the device's description */
void yfps_draw(struct drawrec *r, uint32_t arg)
{
    (void)r; (void)arg;
    if (*g_ycast.show_fps == 1) {
        char b[16] = "FPS: ";
        snprintf(b + 5, sizeof b - 5, "%d", g_pacer->fps);          /* _itoa */
        rf_sys_draw(b, 1, 0, 0.0f, 0.0f, 0xC000FFA0u, NULL);
    } else {
        char dev[100], b[16 + 100];                                 /* retail: 100 bytes, unbounded sprintf */
        rd_describe(dev);
        snprintf(b, sizeof b, "FPS: %d %s", g_pacer->fps, dev);
        rf_sys_draw(b, 1, 0, 0.0f, 0.0f, 0xC000FFA0u, NULL);
    }
}

/* pool_alloc / pool_free (gobj.c) serve this area's copies: YSF_0041d8e0, YSF_0041d9e0 (the pool 0x58edc8), YSF_0041d860 (0x58ee7c) */

static void flush(d3dvbuf *vb, const rtlvert1 *v, uint32_t n)
{
    uint32_t start;
    if (!n || !d3dvbuf_put(vb, v, n, &start)) return;
    rs_set_indices_2();
    IDirect3DDevice9_DrawIndexedPrimitive(DEV, D3DPT_TRIANGLELIST, (INT)start, 0, (UINT)n, 0, n >> 1);
}

/* YSF_0041d290 (Ys VI's 0x437d30 with a second object and other quads): texture 0 off, a degenerate strip through shader pair 3 (three of its
 * four vertices zeroed: the fourth is the stack word after them, quirk #10); then in VB 5 with the HUD's texture, unless hidden: mode
 * 0xC1 the main object's gauge, 0x20041 the second's and the main one's quads (that one hidden or not), 0xC1 the second's gauge, the main
 * one's numbers; the fourth object's bar always */
void yhud_task(struct drawrec *r, uint32_t arg)
{
    (void)r; (void)arg;
    rtlvert1 dummy[4], v[200];
    uint32_t start;
    int32_t n = 0;
    const rhud *o = g_ycast.objs;
    if (g_rs->tex[0]) {
        g_rs->tex[0] = 0;
        IDirect3DDevice9_SetTexture(DEV, 0, NULL);
    }
    memset(dummy, 0, sizeof dummy);
    if (g_rs->mode) rs_select(0);
    if (d3dvbuf_put(rs_bind_vb_quads_vs3(), dummy, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 1);
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    IDirect3DBaseTexture9 *tx = *g_ycast.tex;
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tx) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tx;
        IDirect3DDevice9_SetTexture(DEV, 0, tx);
    }
    if (g_rs->mode != 0xc1u) rs_select(0xc1u);
    if (o[0].on && !*g_ycast.hidden) {
        g_ycast_calls.gauge(v, &n);
        flush(vb, v, (uint32_t)n);
    }
    n = 0;
    if (g_rs->mode != 0x20041u) rs_select(0x20041u);
    if (o[1].on && !*g_ycast.hidden) g_ycast_calls.quads1(v, &n);
    if (o[0].on) g_ycast_calls.quads0(&o[0], v, &n);
    flush(vb, v, (uint32_t)n);
    n = 0;
    if (g_rs->mode != 0xc1u) rs_select(0xc1u);
    if (o[1].on && !*g_ycast.hidden) {
        g_ycast_calls.gauge1(v, &n);
        flush(vb, v, (uint32_t)n);
    }
    if (o[0].on && !*g_ycast.hidden) g_ycast_calls.draw(&o[0]);
    if (o[3].on) g_ycast_calls.bar(&o[3]);
}
