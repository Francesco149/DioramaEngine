/* rpicture.c — the event picture's draw. See rpicture.h. x87: retail's operand order. */
#include "rpicture.h"
#include "rsprite.h"
#include "rstate.h"
#include "rxform.h"
#include "d3dbuf.h"

#define DEV (g_rd->dev)

/* a colour with its alpha scaled by `a` (the product truncated) */
static uint32_t faded(uint32_t c, float a) { return (c & 0xffffffu) | (uint32_t)(int64_t)((double)(c >> 24) * a) << 24; }

static int vname(const char *n, char a, char b) { return (n[0] == 'v' || n[0] == 'V') && n[1] == a && n[2] == b; }
static int tname(const char *n, char a, char b, char c, char d)
{
    return (n[0] == 't' || n[0] == 'T') && n[1] == a && n[2] == b && n[3] == c && (n[4] == d || n[4] == d - 0x20);
}

/* the four vertices' x fitted to the 4:3 area */
static void fit4(rtlvert1 *q, float x0, float x1, int32_t mode)
{
    q[0].x = (float)rs_fit_x(x0, mode, 0);
    q[1].x = (float)rs_fit_x(x0, mode, 0);
    q[2].x = (float)rs_fit_x(x1, mode, 0);
    q[3].x = (float)rs_fit_x(x1, mode, 0);
}

/* a pillar-box side panel over the backbuffer's height, unscaled: the left one from 0 to the 4:3 area's
 * left edge (u 0..u), the right one from a pixel inside its right edge to the right edge's fit (u..1),
 * v 0..0.75; the cSprite texture `id`, the picture's first colour faded with it (black for kind 0) */
static void pillar(rchannel *c, int right, float u, uint32_t id, const rpicture *p, int32_t kind)
{
    rs_channel_reset(c);
    float h = (double)g_rd->pp.BackBufferHeight;
    if (!right) {
        float w = rs_fit_x(0.0, 2, 0);
        rs_channel_rect(c, 0.0f, 0.0f, w, h, RCH_UNSCALED, 0);
        rs_channel_uv(c, 0.0f, 0.0f, u, 0.75f);
    } else {
        double r = rs_fit_x(640.0, 3, 0);
        float w = (r - rs_fit_x(640.0, 2, 0)) + 1.5;
        float x = rs_fit_x(640.0, 2, 0) - 1.0;
        rs_channel_rect(c, x, 0.0f, w, h, RCH_UNSCALED, 0);
        rs_channel_uv(c, u, 0.0f, 1.0f, 0.75f);
    }
    rs_channel_mode(c, 0x24041u);
    rs_channel_tex_id(c, id);
    rs_channel_colors(c, faded(p->color[0], p->alpha), 0);
    if (kind <= 0) rs_channel_colors(c, (uint32_t)(int64_t)((double)(p->color[0] >> 24) * p->alpha) << 24, 0);
}

/* FUN_004a5f50 (a render task): with a texture (and its level 0's GetLevelDesc succeeding) — mode 0x24041, the
 * picture's quad (x − 0.5 .. x − 0.5 + w, y − 0.5 − h .. y − 0.5; the vertices' colours with their alpha
 * scaled by the picture's) as a strip from VB 5, mapped to the backbuffer. On a screen not 4:3 the quad's x
 * is fitted by the name: v010 stretched, t220b / t220c / t250c to the right edge, t230b both axes centred
 * over the backbuffer (cover; retail fits y with the x fit: quirk #23), any other "t" by its x (left of 0: to the
 * left edge, past 100: the right), the rest centred. Pillar-box panels follow for v000 v001 v005 v006
 * (Vis1), v002 v007 (Vis2), v110..v114 (Tab1..5), v003 v004 and "v2…" (the plain pillar, black) — the
 * 16:9 textures from an aspect factor of 1.21, the 16:10 ones above 1. */
void pic_draw(void *unused, const rpicture *p)
{
    (void)unused;
    if (!p->tex) return;
    uint8_t pillars = 0;
    int32_t kind = 0;
    rs_upload_camera();
    if (g_rs->mode != 0x24041u) rs_select(0x24041u);
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)p->tex) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)p->tex;
        IDirect3DDevice9_SetTexture(DEV, 0, (IDirect3DBaseTexture9 *)p->tex);
    }
    d3dvbuf *vb = rs_bind_vb_tl_d_t1();
    D3DSURFACE_DESC desc;
    if (IDirect3DTexture9_GetLevelDesc(p->tex, 0, &desc) < 0) return;
    float x0 = p->x - 0.5;
    float hh = (float)p->h;
    float y0 = (p->y - 0.5) - hh;
    float x1 = (double)p->w + x0;
    float y1 = hh + y0;
    rtlvert1 q[4] = {
        { x0, y0, 0.0f, 1.0f, 0, 0.0f, 0.0f },
        { x0, y1, 0.0f, 1.0f, 0, 0.0f, 1.0f },
        { x1, y0, 0.0f, 1.0f, 0, 1.0f, 0.0f },
        { x1, y1, 0.0f, 1.0f, 0, 1.0f, 1.0f },
    };
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (rs_aspect_x(0) != 1.0) {
        const char *n = p->name;
        int32_t mode = 2;
        if (vname(n, '0', '1') && n[3] == '0') mode = 0;
        else if (vname(n, '0', '0') && (n[3] == '0' || n[3] == '1' || n[3] == '5' || n[3] == '6')) pillars = 1, kind = 6;
        else if (vname(n, '0', '0') && (n[3] == '2' || n[3] == '7')) pillars = 1, kind = 7;
        else if (vname(n, '0', '0') && (n[3] == '3' || n[3] == '4')) pillars = 1;
        else if (vname(n, '1', '0')) {}   /* v10…, v12….v15…: centred, as the default */
        else if (vname(n, '1', '1') && n[3] >= '0' && n[3] <= '4') pillars = 1, kind = 1 + (n[3] - '0');
        else if (vname(n, '1', '2') || vname(n, '1', '3') || vname(n, '1', '4') || vname(n, '1', '5')) {}
        else if (tname(n, '2', '3', '0', 'b')) mode = -1;
        else if (tname(n, '2', '2', '0', 'b') || tname(n, '2', '2', '0', 'c') || tname(n, '2', '5', '0', 'c')) mode = 3;
        else if ((n[0] == 'v' || n[0] == 'V') && n[1] == '2') pillars = 1;
        else if (n[0] == 't' || n[0] == 'T') mode = x0 < 0.0 ? 1 : x0 > 100.0 ? 3 : 2;   /* NaN: 2 */
        if (mode >= 0) fit4(q, x0, x1, mode);
        else {
            q[0].x = (float)rs_fit_x(x0, 2, 1);
            q[0].y = (float)rs_fit_x(y0, 2, 1);
            q[1].x = (float)rs_fit_x(x0, 2, 1);
            q[1].y = (float)rs_fit_x(y1, 2, 1);
            q[2].x = (float)rs_fit_x(x1, 2, 1);
            q[2].y = (float)rs_fit_x(y0, 2, 1);
            q[3].x = (float)rs_fit_x(x1, 2, 1);
            q[3].y = (float)rs_fit_x(y1, 2, 1);
        }
    }
    for (int i = 0; i < 4; i++) q[i].diffuse = faded(p->color[i], p->alpha);
    uint32_t start = 0;   /* retail's slot is stale (only a failed lock that maps leaves it) */
    if (d3dvbuf_put(vb, q, 4, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
    if (!pillars) return;
    uint32_t id = kind >= 1 && kind <= 7 ? 38 + 2 * (uint32_t)kind : 30;   /* 16:9; 16:10 the next */
    rchannel l, r;
    if (rs_aspect_x(0) >= 1.21) {
        pillar(&l, 0, 0.16796875f, id, p, kind);
        pillar(&r, 1, 0.83203125f, id, p, kind);
    } else if (rs_aspect_x(0) > 1.0) {
        pillar(&l, 0, 0.1015625f, id + 1, p, kind);
        pillar(&r, 1, 0.8984375f, id + 1, p, kind);
    } else return;
    rs_channel_draw(&l);
    rs_channel_draw(&r);
}
