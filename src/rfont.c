/* rfont.c — the bitmap fonts. See rfont.h. x87: retail runs these under the in-game 24-bit
 * precision control (quirk #5); every operation below keeps retail's operand order. */
#include <string.h>
#include "rfont.h"
#include "rtext.h"
#include "rsprite.h"
#include "rstate.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "strutil.h"
#include "sysapi.h"

#define DEV (g_rd->dev)
#define RF_MODE 0x41u                     /* the font's render mode (rs_select) */

/* FUN_0042d990 (usercall: eax x, edi c, esi s): after a '#', an inline code — 1 when one was
 * consumed (the caller reads on). Otherwise 0 with *c the character to handle: the one after the
 * '#' (the '#' is dropped), or the one that broke a code. */
static int markup(float *x, uint32_t *c, const uint8_t **s, uint32_t *color, const uint32_t *def)
{
    if (*c != '#') return 0;
    *c = *(*s)++;
    if (!*c || *c == '\n') return 0;
    if (*c == '>' || *c == '<') {
        int right = *c == '>';
        *c = *(*s)++;
        int d = str_hexdigit(*c);
        if (d == -1) return 0;
        if (right) *x = d + *x;
        else *x = *x - d;
        return 1;
    }
    if (*c != '$') return 0;
    *c = *(*s)++;
    if (!*c || *c == '\n') return 0;
    if (*c == '-') { *color = *def; return 1; }
    int d = str_hexdigit(*c);
    if (d == -1) return 0;
    *color = (uint32_t)d;
    for (int k = 0; k < 7; k++) {
        *c = *(*s)++;
        d = str_hexdigit(*c);
        if (d == -1) return 0;
        *color = (*color << 4) + (uint32_t)d;
    }
    return 1;
}

static const rbmglyph *glyph(const rbmfont *f, uint32_t c) { return &f->g[(int32_t)c >= 0x84 ? 9 : c - 33]; }

/* FUN_0042dae0: `str` as two triangles per glyph into `out` from the top-left (x, y) − 0.5; returns
 * the triangle count, *size = the widest line's glyph advances (spaces and inline moves excluded)
 * and the lines' total height. FVF 0x144 writes screen vertices (28 bytes), anything else the
 * 24-byte layout. `screen`: map the cells to the backbuffer (0x4d9460), or fit an anchored axis
 * (0x4d71e0) from the unscaled position. */
uint32_t rf_build(uint32_t fvf, void *out, const char *str, float x, float y, uint32_t color, const rbmfont *f,
                  float *size, int32_t screen, float scale, int32_t anchor_x, int32_t anchor_y)
{
    const uint32_t def = color;
    float half = f->space * 0.5;
    float line_h = f->line_h;
    float max_w = 0.0f, total_h = line_h, line_w = 0.0f;
    float pen_x = x - 0.5, pen_y = y - 0.5;
    float x_start = pen_x;
    uint32_t tris = 0;
    uint8_t *o = out;
    const uint8_t *s = (const uint8_t *)str;
    for (;;) {
        uint32_t c;
        do c = *s++; while (markup(&pen_x, &c, &s, &color, &def) == 1);
        if ((int32_t)c > 0x20) {
            const rbmglyph *g = glyph(f, c);
            float q[4];                   /* x0, y0, x1, y1 */
            q[0] = pen_x;
            q[1] = pen_y;
            q[2] = pen_x + g->adv * scale;
            double y1 = scale * (line_h - 1.0) + pen_y;   /* retail keeps it as a double for the fit */
            q[3] = (float)y1;
            if (screen) {
                rs_screen_scale(2, q, 8);
                if (anchor_x && rs_aspect_x(0) != 1.0) {
                    q[0] = (float)rs_fit_x(pen_x, anchor_x, 0);
                    q[2] = (float)rs_fit_x(g->adv * scale + pen_x, anchor_x, 0);
                }
                if (anchor_y && rs_aspect_y(0) != 1.0) {
                    q[1] = (float)rs_fit_y(pen_y, anchor_y, 0);
                    q[3] = (float)rs_fit_y(y1, anchor_y, 0);
                }
            }
            /* corners and texture coordinates of the two triangles: 0 1 2, 3 4 5 */
            const float vx[6] = { q[0], q[2], q[0], q[2], q[2], q[0] }, vy[6] = { q[1], q[1], q[3], q[1], q[3], q[3] };
            const float vu[6] = { g->u0, g->u1, g->u0, g->u1, g->u1, g->u0 }, vv[6] = { g->v0, g->v0, g->v1, g->v0, g->v1, g->v1 };
            for (int k = 0; k < 6; k++) {
                if (fvf == 0x144) {
                    rtlvert1 v = { vx[k], vy[k], 0.0f, 1.0f, color, vu[k], vv[k] };
                    memcpy(o, &v, sizeof v);
                    o += sizeof v;
                } else {
                    rbmvert v = { vx[k], vy[k], 0.0f, color, vu[k], vv[k] };
                    memcpy(o, &v, sizeof v);
                    o += sizeof v;
                }
            }
            tris += 2;
            float adv = (g->adv - 2.0) * scale;
            pen_x = adv + pen_x;
            line_w = adv + line_w;
        } else if (!c) {
            break;
        } else if (c == '\n') {
            if (line_w > max_w) max_w = line_w;
            line_w = 0.0f;
            pen_x = x_start;
            float t = line_h * scale;
            pen_y = pen_y + t;
            total_h = t + total_h;
        } else if (c == ' ' || c == '\t') {
            pen_x = half * scale + pen_x;
        }
    }
    if (line_w > max_w) max_w = line_w;
    if (size) { size[0] = max_w; size[1] = total_h; }
    return tris;
}

/* FUN_0042e200: `str`'s size in font pixels, unscaled — like rf_build's, except that spaces and inline
 * moves count toward a line's width here */
void rf_measure(const char *str, const rbmfont *f, float *size)
{
    if (!*str) {
        if (size) size[0] = size[1] = 0.0f;
        return;
    }
    uint32_t color = 0, def = 0;
    float half = f->space * 0.5;
    float line_h = f->line_h;
    float max_w = 0.0f, total_h = line_h, line_w = 0.0f;
    const uint8_t *s = (const uint8_t *)str;
    for (;;) {
        uint32_t c;
        do c = *s++; while (markup(&line_w, &c, &s, &color, &def) == 1);
        if ((int32_t)c > 0x20) {
            float adv = glyph(f, c)->adv - 2.0;
            line_w = adv + line_w;
        } else if (!c) {
            break;
        } else if (c == '\n') {
            if (line_w > max_w) max_w = line_w;
            line_w = 0.0f;
            total_h = total_h + line_h;
        } else if (c == ' ' || c == '\t') {
            line_w = line_w + half;
        }
    }
    if (line_w > max_w) max_w = line_w;
    if (size) { size[0] = max_w; size[1] = total_h; }
}

/* FUN_0042e360: build `str` as screen vertices in a new[] block (6 per byte + 300 spare) and draw it
 * now; an empty string only zeroes *size */
void rf_draw(const char *str, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, const rbmfont *f,
             float *size, int32_t screen, float scale)
{
    if (!*str) {
        if (size) size[0] = size[1] = 0.0f;
        return;
    }
    uint64_t bytes = ((uint64_t)strlen(str) * 3 + 300) * 2 * 28;
    void *buf = g_sys.new_arr(bytes > 0xffffffffu ? 0xffffffffu : (uint32_t)bytes);
    uint32_t n = rf_build(0x144, buf, str, x, y, color, f, size, screen, scale, anchor_x, anchor_y);
    if (n) {
        if (g_rs->mode != RF_MODE) rs_select(RF_MODE);
        rs_set_texture(0, f->tex);
        d3dvbuf *b = rs_bind_vb_tl_d_t1();
        uint32_t start = 0;
        if (d3dvbuf_put(b, buf, 3 * n, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLELIST, start, n);
    }
    if (buf) g_sys.delete_arr(buf);
}
