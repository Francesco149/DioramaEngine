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
#include "retail_data.h"

#define DEV (g_rd->dev)
#define RF_MODE 0x41u                     /* the font's render mode (rs_select) */

#ifdef DE_GAME_YSF
#define RF_LOCAL                          /* the registry has a row for it */
#else
#define RF_LOCAL static
#endif

/* FUN_0042d990 / YSF_00413340 (usercall: eax x, edi c, esi s): after a '#', an inline code — 1 when one was
 * consumed (the caller reads on). Otherwise 0 with *c the character to handle: the one after the
 * '#' (the '#' is dropped), or the one that broke a code. */
RF_LOCAL int markup(float *x, uint32_t *c, const uint8_t **s, uint32_t *color, const uint32_t *def)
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

/* FUN_0042dae0 / YSF_00413460 (Felghana: anchor_y always 0): `str` as two triangles per glyph into `out` from the top-left (x, y) − 0.5; returns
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

/* FUN_0042e200 / YSF_00413c90 (Felghana: the menu font alone, 0x58f688): `str`'s size in font pixels, unscaled — like rf_build's, except that spaces and inline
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

/* FUN_0042e360 / YSF_00413b40 (Felghana: on screen, no size, anchor_y 0): build `str` as screen vertices in a new[] block (6 per byte + 300 spare) and draw it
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

/* ---- the system font ---- */

static IDirect3DBaseTexture9 *s_rf_sys_tex;
IDirect3DBaseTexture9 **g_rf_sys_tex = &s_rf_sys_tex;

/* DAT_0052f968: a cell's advance − 1, signed bytes */
RETAIL_GLOBAL(0x52f968, const int8_t, rf_sys_widths, [320]) = {
    5, 5, 5, 7, 7, 7, 6, 3, 4, 4, 7, 7, 4, 6, 3, 7, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 5, 5, 5, 6, 5, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 5, 6, 6, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 4,
    7, 4, 5, 5, 1, 6, 6, 5, 6, 6, 6, 6, 6, 3, 5, 5, 3, 7, 6, 6,
    6, 6, 5, 6, 6, 6, 7, 7, 6, 6, 6, 5, 5, 5, 8, 5, 7, 7, 7, 7,
    7, 5, 5, 5, 5, 5, 6, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 7, 7, 7, 6, 5, 5, 6, 5, 5, 5, 5, 6, 6, 6, 5, 5, 6,
    6, 6, 5, 6, 6, 7, 7, 6, 6, 7, 7, 6, 5, 7, 6, 6, 6, 7, 7, 7,
    7, 6, 7, 6, 6, 7, 6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 6, 6, 6, 7, 7, 7, 7, 7, 5, 5, 8, 8, 8, 7, 8, 8, 7, 6,
    8, 8, 8, 8, 7, 8, 8, 7, 8, 8, 8, 7, 8, 8, 8, 8, 8, 8, 5, 7,
    5, 5, 7, 7, 5, 5, 5, 5, 5, 5, 6, 5, 5, 5, 5, 6, 6, 5, 4, 7,
    6, 6, 6, 6, 6, 8, 5, 6, 6, 7, 6, 7, 6, 6, 7, 6, 6, 6, 7, 6,
    6, 6, 7, 6, 6, 5, 7, 6, 6, 7, 7, 7, 5, 7, 6, 6, 7, 6, 6, 6,
    6, 7, 6, 6, 6, 6, 5, 5, 8, 6, 7, 7, 8, 7, 8, 7, 8, 8, 7, 8,
    8, 8, 8, 7, 8, 6, 7, 7, 8, 8, 7, 8, 8, 8, 5, 5, 5, 5, 5, 5,
};

/* the next byte of `*s`: its cell (≥ 0), −1 for a byte that draws nothing (a control byte, a space, a
 * bank switch — *alt follows 0x9F / 0x9E), or −2 at the end */
static int sys_cell(const uint8_t **s, int *alt, uint32_t *c)
{
    *c = *(*s)++;
    if (*c <= 0x20) return *c ? -1 : -2;
    if (*c <= 0x7f) return (int)*c - 32;
    if (*c == 0x9f) { *alt = 1; return -1; }
    if (*c == 0x9e) { *alt = 0; return -1; }
    return *alt ? (int)*c - 32 : (int)*c + 64;
}

/* FUN_0042c860 / YSF_00412800: `str`'s size in the system font — the widest line's advances (a cell its width, a
 * space or tab 5); a line break adds 12 to the width instead of ending a line, the height is always
 * 12 (quirk #21) */
void rf_sys_measure(const char *str, float *size)
{
    if (!*str) {
        if (size) size[0] = size[1] = 0.0f;
        return;
    }
    const uint8_t *s = (const uint8_t *)str;
    int alt = 0, k;
    uint32_t c;
    float w = 0.0f, line = 0.0f;
    while ((k = sys_cell(&s, &alt, &c)) != -2) {
        if (k >= 0) line = ((float)(rf_sys_widths[k] + 1) - 1.0) + line;
        else if (c == '\n') { line = 0.0f; w = w + 12.0; }
        else if (c == ' ' || c == '\t') line = line + 5.0;
    }
    if (line > w) w = line;
    if (size) { size[0] = w; size[1] = 12.0f; }
}

/* FUN_0042c9d0 / YSF_004122c0 (Felghana: anchor_y, *size always 0; the x axis fitted unanchored too): draw `str` in the system font now — two triangles per cell from the top-left (x, y) −
 * 0.5 in VB 5 under render mode 0x41, mapped to the backbuffer (0x4d9460) or fitted on an anchored
 * axis (0x4d71e0) from the unscaled position; *size as rf_sys_measure's, except that a cell adds
 * its advance + 1 to the line. A string without a cell leaks its vertex block (quirk #21). */
void rf_sys_draw(const char *str, int32_t anchor_x, int32_t anchor_y, float x, float y, uint32_t color, float *size)
{
    if (!*str) {
        if (size) size[0] = size[1] = 0.0f;
        return;
    }
    float w = 0.0f, line = 0.0f;
    uint64_t bytes = ((uint64_t)strlen(str) * 3 + 300) * 2 * 28;
    uint8_t *buf = g_sys.new_arr(bytes > 0xffffffffu ? 0xffffffffu : (uint32_t)bytes), *o = buf;
    uint32_t tris = 0, c;
    int alt = 0, k;
    float pen_x = x - 0.5;
    const float x_start = pen_x;
    float pen_y = y - 0.5;
    const uint8_t *s = (const uint8_t *)str;
    while ((k = sys_cell(&s, &alt, &c)) != -2) {
        if (k >= 0) {
            float adv = (float)(rf_sys_widths[k] + 1);
            float q[4] = { pen_x, pen_y, pen_x + adv, pen_y + 12.0 };     /* x0, y0, x1, y1 */
            const float x1 = q[2], y1 = q[3];
            rs_screen_scale(2, q, 8);
#ifdef DE_GAME_YSF
            if (rs_aspect_x(0) != 1.0) {
#else
            if (anchor_x && rs_aspect_x(0) != 1.0) {
#endif
                q[0] = (float)rs_fit_x(pen_x, anchor_x, 0);
                q[2] = (float)rs_fit_x(x1, anchor_x, 0);
            }
            if (anchor_y && rs_aspect_y(0) != 1.0) {
                q[1] = (float)rs_fit_y(pen_y, anchor_y, 0);
                q[3] = (float)rs_fit_y(y1, anchor_y, 0);
            }
            /* the cell: 16 to a row of the 128 × 256 texture, 8 × 12 texels */
            float cu = (float)(k & 15) * 8.0, cv = (float)(k / 16) * 12.0;
            float u0 = cu * 0.0078125, v0 = cv * 0.00390625;
            float u1 = (cu + adv) * 0.0078125, v1 = (cv + 12.0) * 0.00390625;
            if (u0 <= 0.0f) u0 = 0.0f;
            const float vx[6] = { q[0], q[2], q[0], q[2], q[2], q[0] }, vy[6] = { q[1], q[1], q[3], q[1], q[3], q[3] };
            const float vu[6] = { u0, u1, u0, u1, u1, u0 }, vv[6] = { v0, v0, v1, v0, v1, v1 };
            for (int i = 0; i < 6; i++) {
                rtlvert1 v = { vx[i], vy[i], 0.0f, 1.0f, color, vu[i], vv[i] };
                memcpy(o, &v, sizeof v);
                o += sizeof v;
            }
            pen_x = (adv - 1.0) + pen_x;
            line = adv + line;
            tris += 2;
        } else if (c == '\n') {
            pen_x = x_start;
            pen_y = pen_y + 12.0;
            line = 0.0f;
            w = w + 12.0;
        } else if (c == ' ' || c == '\t') {
            pen_x = pen_x + 5.0;
            line = line + 5.0;
        }
    }
    if (line > w) w = line;
    if (size) { size[0] = w; size[1] = 12.0f; }
    if (!tris) return;
    if (g_rs->mode != RF_MODE) rs_select(RF_MODE);
    rs_set_texture(0, *g_rf_sys_tex);
    d3dvbuf *b = rs_bind_vb_tl_d_t1();
    uint32_t start = 0;
    if (d3dvbuf_put(b, buf, 3 * tris, &start)) IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLELIST, start, tris);
    if (buf) g_sys.delete_arr(buf);
}
