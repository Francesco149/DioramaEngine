/* rsprite.c — the 2D screen channels. See rsprite.h. x87: retail runs these under the in-game
 * 24-bit precision control (quirk #5); every operation below keeps retail's operand order (from
 * the asm: the decompiler reassociates some sums). */
#include <string.h>
static inline float f32(long double x) { volatile float v = (float)x; return v; }
#include "rsprite.h"
#include "rstate.h"
#include "rdevice.h"
#include "d3dbuf.h"
#include "gmath.h"
#include "rgoxx.h"
#include "crt.h"
#include "retail_data.h"
#ifdef DE_GAME_YSF
#include "ysf/sprite.h"
#endif

static rscreen s_rscreen = { 1.0f, 1.0f, 1.0f, 1.0f };
static uint8_t s_rscreen_on;
rscreen *g_rscreen = &s_rscreen;
uint8_t *g_rscreen_on = &s_rscreen_on;

#define DEV (g_rd->dev)

/* __ftol2_sse: truncation toward zero (0x80000000 out of range, as the x87 store) */
static int32_t ftol(double d) { return (int32_t)d; }
static int32_t add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }

/* FUN_004d9460 / YSF_0051c810: virtual 640×480 positions → backbuffer pixels, the x, y of n vertices `stride`
 * bytes apart (only when the backbuffer is not 640×480). n is unsigned to retail. */
void rs_screen_scale(int32_t n, float *xy, int32_t stride)
{
    if (!*g_rscreen_on) return;
    for (uint32_t i = 0; i < (uint32_t)n; i++, xy = (float *)((uint8_t *)xy + stride)) {
        xy[0] = xy[0] * g_rscreen->sx;
        xy[1] = g_rscreen->sy * xy[1];
    }
}

/* FUN_004d7110 / FUN_004d7130 */
double rs_aspect_x(uint8_t wide) { return wide ? g_rd->cfg.aspect[2] : g_rd->cfg.aspect[0]; }
double rs_aspect_y(uint8_t wide) { return wide ? g_rd->cfg.aspect[3] : g_rd->cfg.aspect[1]; }

/* FUN_004d71e0 / YSF_005131d0 (Felghana: never `cover`): a virtual coordinate on `axis` → backbuffer pixels, fitted to the 4:3 content area
 * (`cover`: the area covering the backbuffer). Unchanged with StretchAspect, or when the axis's
 * aspect factor is 1 (and not `cover`). A fitted result is truncated to whole pixels. */
double rs_fit(double v, int32_t axis, int32_t mode, uint8_t cover)
{
    if (g_rd->cfg.stretch_aspect) return v;
    int32_t W = (int32_t)g_rd->pp.BackBufferWidth, H = (int32_t)g_rd->pp.BackBufferHeight;
    double w = W, h = H;
    double cw = (double)((int32_t)((uint32_t)H * 4u) / 3), ch = h;     /* the content area */
    if (!cover) {
        if ((axis == 1 ? g_rd->cfg.aspect[1] : g_rd->cfg.aspect[0]) == 1.0) return v;
        if (w < cw) { ch = h * (w / cw); cw = w; }                       /* narrower than 4:3: letterbox */
    } else if (w > cw) {
        ch = (double)((int32_t)((uint32_t)W * 3u) / 4); cw = w;           /* wider: fill the width */
    }
#ifdef DE_GAME_YSF
    int vert = axis == 3 ? H < W : axis != 0;                          /* 0x51326f: no test for 2 (the callers have 0 and 1) */
#else
    int vert = axis == 2 ? H > W : axis == 3 ? H < W : axis != 0;
#endif
    int fitted = (mode >= 1 && mode <= 3) || cover;
    double ref = vert ? 480.0 : 640.0;
    double dst = vert ? (fitted ? ch : h) : (fitted ? cw : w);
    if (dst == ref) {
        if (!vert) {
            if (mode == 3) return (double)add32(ftol(v), W) - cw;
            if (mode == 2) return (w - cw) * 0.5 + (double)ftol(v);
            return v;
        }
        if (mode == 3) return (double)add32(ftol(v), H) - ch;
        if (mode == 2) return (h - ch) * 0.5 + (double)ftol(v);
        return v;
    }
    double s = v / ref * dst;
    if (!vert) {
        if (mode == 3) return ftol((w - cw) + s);
        if (mode == 2) return ftol(s + (w - cw) * 0.5);
        return ftol(s);
    }
    if (mode == 3) return ftol(s + (h - ch));
    if (mode == 2) return ftol(s + (h - ch) * 0.5);
    return ftol(s);
}

/* FUN_004d74d0 / YSF_00513440 (never `cover`) / FUN_004d74f0 */
double rs_fit_x(double v, int32_t mode, uint8_t cover) { return rs_fit(v, 0, mode, cover); }
double rs_fit_y(double v, int32_t mode, uint8_t cover) { return rs_fit(v, 1, mode, cover); }

/* FUN_004d7570: rs_fit for the 2:1 content area — 2H × H (with `cover`, a wider backbuffer: W × W / 2), the
 * wide aspect factors [2] / [3], vertical reference 320; no StretchAspect early-out */
double rs_fit_wide(double v, int32_t axis, int32_t mode, uint8_t cover)
{
    int32_t W = (int32_t)g_rd->pp.BackBufferWidth, H = (int32_t)g_rd->pp.BackBufferHeight;
    double w = W, h = H;
    double cw = (double)add32(H, H), ch = h;
    if (!cover) {
        if ((axis == 1 ? g_rd->cfg.aspect[3] : g_rd->cfg.aspect[2]) == 1.0) return v;
        if (w < cw) { ch = h * (w / cw); cw = w; }
    } else if (w > cw) {
        ch = (double)(W / 2); cw = w;
    }
    int vert = axis == 2 ? H > W : axis == 3 ? H < W : axis != 0;
    int fitted = (mode >= 1 && mode <= 3) || cover;
    double ref = vert ? 320.0 : 640.0;
    double dst = vert ? (fitted ? ch : h) : (fitted ? cw : w);
    if (dst == ref) {
        if (!vert) {
            if (mode == 3) return (double)add32(ftol(v), W) - cw;
            if (mode == 2) return (w - cw) * 0.5 + (double)ftol(v);
            return v;
        }
        if (mode == 3) return (double)add32(ftol(v), H) - ch;
        if (mode == 2) return (h - ch) * 0.5 + (double)ftol(v);
        return v;
    }
    double s = v / ref * dst;
    if (!vert) {
        if (mode == 3) return ftol((w - cw) + s);
        if (mode == 2) return ftol(s + (w - cw) * 0.5);
        return ftol(s);
    }
    if (mode == 3) return ftol(s + (h - ch));
    if (mode == 2) return ftol(s + (h - ch) * 0.5);
    return ftol(s);
}

/* FUN_004d7850 */
double rs_fit_wide_y(double v, int32_t mode, uint8_t cover) { return rs_fit_wide(v, 1, mode, cover); }

/* FUN_00425500 / YSF_0040baf0 (thiscall): draw the channel now — a 4-vertex strip from VB 6 under its render mode
 * and texture, or its text line (white on a black shadow, scale 1). Returns retail's EAX
 * (DrawPrimitive's result; 0 when the lock fails). Retail fits an anchored channel's y into vertices 0, 1, 2, 3 as y0, y0, y1, y1 — vertices
 * 1 and 2 swapped (quirk #16); x and the unanchored layout are x0/y0, x0/y1, x1/y0, x1/y1. */
uint32_t rs_channel_draw(rchannel *c)
{
    float x0 = c->x - 0.5, y0 = c->y - 0.5;
    float x1 = c->w + c->x - 0.5, y1 = c->h + c->y - 0.5;
    rtlvert q[4] = {
        { x0, y0, 0.0f, 1.0f, c->diffuse, c->specular, c->u0, c->v0 },
        { x0, y1, 0.0f, 1.0f, c->diffuse, c->specular, c->u0, c->v1 },
        { x1, y0, 0.0f, 1.0f, c->diffuse, c->specular, c->u1, c->v0 },
        { x1, y1, 0.0f, 1.0f, c->diffuse, c->specular, c->u1, c->v1 },
    };
    rs_screen_scale(4, &q[0].x, sizeof *q);
    if (c->anchor_x == RCH_UNSCALED || c->anchor_y == RCH_UNSCALED) {
        q[0].x = x0; q[0].y = y0; q[1].x = x0; q[1].y = y1;
        q[2].x = x1; q[2].y = y0; q[3].x = x1; q[3].y = y1;
    } else {
        if (c->anchor_x && rs_aspect_x(0) != 1.0) {
            q[0].x = (float)rs_fit_x(x0, c->anchor_x, 0);
            q[1].x = (float)rs_fit_x(x0, c->anchor_x, 0);
            q[2].x = (float)rs_fit_x(x1, c->anchor_x, 0);
            q[3].x = (float)rs_fit_x(x1, c->anchor_x, 0);
        }
        if (c->anchor_y && rs_aspect_y(0) != 1.0) {
            q[0].y = (float)rs_fit_y(y0, c->anchor_y, 0);
            q[1].y = (float)rs_fit_y(y0, c->anchor_y, 0);
            q[2].y = (float)rs_fit_y(y1, c->anchor_y, 0);
            q[3].y = (float)rs_fit_y(y1, c->anchor_y, 0);
        }
    }
    if (c->text) {
        rt_layout(g_rtext_channel, &c->line);
        const float pos[2] = { c->x - 0.5, c->y - 0.5 }, scale[2] = { 1.0f, 1.0f };
        return rt_draw(g_rtext_channel, pos, &c->line, scale, 0xFFFFFFFFu, 0xFF000000u, c->anchor_x, c->anchor_y);
    }
    if (g_rs->mode != c->mode) rs_select(c->mode);
    rs_set_texture(0, c->tex);
    d3dvbuf *b = rs_bind_vb_tl_ds_t1();
    uint32_t start;
#ifdef DE_GAME_YSF
    if (!yspr_put4(b, q, &start)) return 0;
#else
    memcpy(&start, &c->u1, 4);           /* retail's start slot still holds u1 (only a failed lock that maps leaves it) */
    void *p = d3dvbuf_lock_ring(b, 4, &start, b->pos * sizeof *q, sizeof q);
    if (!p) return 0;
    memcpy(p, q, sizeof q);
    d3dvbuf_unlock(b);
#endif
    return (uint32_t)IDirect3DDevice9_DrawPrimitive(DEV, D3DPT_TRIANGLESTRIP, start, 2);
}

/* FUN_004247c0: both colours now (and as the fade targets); returns retail's EAX */
uint32_t rs_channel_colors(rchannel *c, uint32_t diffuse, uint32_t specular)
{
    c->diffuse_to = c->diffuse = diffuse;
    c->specular_to = c->specular = specular;
    return specular;
}

/* FUN_004247e0: fade toward the colours at `speed`; returns retail's EAX */
uint32_t rs_channel_fade(rchannel *c, uint32_t diffuse, uint32_t specular, float speed)
{
    c->fade = speed;
    c->diffuse_to = diffuse;
    c->specular_to = specular;
    return diffuse;
}

/* DAT_005373d0: a byte as a unit float — a literal table (8 entries differ from i / 255 rounded) */
RETAIL_GLOBAL(0x5373d0, const float, g_u8f, [256]) = {
    0.000000f, 0.003922f, 0.007843f, 0.011765f, 0.015686f, 0.019608f, 0.023529f, 0.027451f,
    0.031373f, 0.035294f, 0.039216f, 0.043137f, 0.047059f, 0.050980f, 0.054902f, 0.058824f,
    0.062745f, 0.066667f, 0.070588f, 0.074510f, 0.078431f, 0.082353f, 0.086275f, 0.090196f,
    0.094118f, 0.098039f, 0.101961f, 0.105882f, 0.109804f, 0.113725f, 0.117647f, 0.121569f,
    0.125490f, 0.129412f, 0.133333f, 0.137255f, 0.141176f, 0.145098f, 0.149020f, 0.152941f,
    0.156863f, 0.160784f, 0.164706f, 0.168627f, 0.172549f, 0.176471f, 0.180392f, 0.184314f,
    0.188235f, 0.192157f, 0.196078f, 0.200000f, 0.203922f, 0.207843f, 0.211765f, 0.215686f,
    0.219608f, 0.223529f, 0.227451f, 0.231373f, 0.235294f, 0.239216f, 0.243137f, 0.247059f,
    0.250980f, 0.254902f, 0.258824f, 0.262745f, 0.266667f, 0.270588f, 0.274510f, 0.278431f,
    0.282353f, 0.286275f, 0.290196f, 0.294118f, 0.298039f, 0.301961f, 0.305882f, 0.309804f,
    0.313726f, 0.317647f, 0.321569f, 0.325490f, 0.329412f, 0.333333f, 0.337255f, 0.341176f,
    0.345098f, 0.349020f, 0.352941f, 0.356863f, 0.360784f, 0.364706f, 0.368627f, 0.372549f,
    0.376471f, 0.380392f, 0.384314f, 0.388235f, 0.392157f, 0.396078f, 0.400000f, 0.403922f,
    0.407843f, 0.411765f, 0.415686f, 0.419608f, 0.423529f, 0.427451f, 0.431373f, 0.435294f,
    0.439216f, 0.443137f, 0.447059f, 0.450980f, 0.454902f, 0.458824f, 0.462745f, 0.466667f,
    0.470588f, 0.474510f, 0.478431f, 0.482353f, 0.486275f, 0.490196f, 0.494118f, 0.498039f,
    0.501961f, 0.505882f, 0.509804f, 0.513726f, 0.517647f, 0.521569f, 0.525490f, 0.529412f,
    0.533333f, 0.537255f, 0.541177f, 0.545098f, 0.549020f, 0.552941f, 0.556863f, 0.560784f,
    0.564706f, 0.568627f, 0.572549f, 0.576471f, 0.580392f, 0.584314f, 0.588235f, 0.592157f,
    0.596078f, 0.600000f, 0.603922f, 0.607843f, 0.611765f, 0.615686f, 0.619608f, 0.623529f,
    0.627451f, 0.631373f, 0.635294f, 0.639216f, 0.643137f, 0.647059f, 0.650980f, 0.654902f,
    0.658824f, 0.662745f, 0.666667f, 0.670588f, 0.674510f, 0.678431f, 0.682353f, 0.686275f,
    0.690196f, 0.694118f, 0.698039f, 0.701961f, 0.705882f, 0.709804f, 0.713726f, 0.717647f,
    0.721569f, 0.725490f, 0.729412f, 0.733333f, 0.737255f, 0.741177f, 0.745098f, 0.749020f,
    0.752941f, 0.756863f, 0.760784f, 0.764706f, 0.768627f, 0.772549f, 0.776471f, 0.780392f,
    0.784314f, 0.788235f, 0.792157f, 0.796078f, 0.800000f, 0.803922f, 0.807843f, 0.811765f,
    0.815686f, 0.819608f, 0.823529f, 0.827451f, 0.831373f, 0.835294f, 0.839216f, 0.843137f,
    0.847059f, 0.850980f, 0.854902f, 0.858824f, 0.862745f, 0.866667f, 0.870588f, 0.874510f,
    0.878431f, 0.882353f, 0.886275f, 0.890196f, 0.894118f, 0.898039f, 0.901961f, 0.905882f,
    0.909804f, 0.913726f, 0.917647f, 0.921569f, 0.925490f, 0.929412f, 0.933333f, 0.937255f,
    0.941177f, 0.945098f, 0.949020f, 0.952941f, 0.956863f, 0.960784f, 0.964706f, 0.968628f,
    0.972549f, 0.976471f, 0.980392f, 0.984314f, 0.988235f, 0.992157f, 0.996078f, 1.000000f,
};

/* x + 1.0's bits as a byte: 255 from 2.0 up, 0 up to 1.0, else bits >> 15 — unmasked: 0x7F00 | the top
 * mantissa byte (quirk #22) */
static uint32_t unit_byte(float x)
{
    float t = x + 1.0;
    int32_t b;
    memcpy(&b, &t, 4);
    if (b >= 0x40000000) return 0xff;
    if (b <= 0x3f800000) return 0;
    return (uint32_t)b >> 15;
}

/* FUN_00416da0 / YSF_004d7ee0 (b 0xFFD0D000): two ARGB colours multiplied channel by channel; a channel strictly between 0 and 255
 * ORs 0x7F into the next one up (quirk #22) */
uint32_t rs_color_mul(uint32_t a, uint32_t b)
{
    float r = g_u8f[a >> 16 & 0xff] * g_u8f[b >> 16 & 0xff];
    float g = g_u8f[a >> 8 & 0xff] * g_u8f[b >> 8 & 0xff];
    float bl = g_u8f[a & 0xff] * g_u8f[b & 0xff];
    float al = g_u8f[a >> 24] * g_u8f[b >> 24];
    uint32_t ca = unit_byte(al), cr = unit_byte(r), cg = unit_byte(g), cb = unit_byte(bl);
    return ((ca << 8 | cr) << 8 | cg) << 8 | cb;
}

/* FUN_00424630 / YSF_0040b480 (thiscall; Felghana: EAX the channel): place the channel — the rectangle (and the "as set" copy) and the fit
 * modes; returns anchor_x (retail's EAX) */
int32_t rs_channel_rect(rchannel *c, float x, float y, float w, float h, int32_t anchor_x, int32_t anchor_y)
{
    c->x = c->x0 = x;
    c->anchor_x = anchor_x;
    c->anchor_y = anchor_y;
    c->y = c->y0 = y;
    c->w = c->w0 = w;
    c->h = c->h0 = h;
    return anchor_x;
}

/* FUN_00424670 (thiscall, pops 0x20): the "as set" corner (x0, y0) and +0x20; with w and h both non-zero (fucom against 0:
 * equal leaves — NaN goes on) also w0, h0, +0x24 and each fit mode that is not negative */
void rs_channel_target(rchannel *c, float x, float y, float f20, float w, float h, float f24, int32_t anchor_x, int32_t anchor_y)
{
    c->x0 = x;
    c->y0 = y;
    memcpy(c->unk_20, &f20, 4);
    if (w == 0.0f || h == 0.0f) return;
    c->w0 = w;
    c->h0 = h;
    memcpy(c->unk_20 + 4, &f24, 4);
    if (anchor_x >= 0) c->anchor_x = anchor_x;
    if (anchor_y >= 0) c->anchor_y = anchor_y;
}

/* FUN_004246e0 (thiscall, pops 0x10): the rectangle moved and grown by (dx, dy, dw, dh): each sum a float, both the drawn
 * rectangle and the "as set" copy */
void rs_channel_offset(rchannel *c, float dx, float dy, float dw, float dh)
{
    const float x = f32((long double)c->x + dx), y = f32((long double)c->y + dy);
    const float w = f32((long double)c->w + dw), h = f32((long double)c->h + dh);
    c->x = c->x0 = x;
    c->y = c->y0 = y;
    c->w = c->w0 = w;
    c->h = c->h0 = h;
}

/* FUN_00424740 (thiscall, pops 0x18): 0x424670 with the drawn rectangle moved and grown by (dx, dy, dw, dh) (each sum a
 * float), f20, f24 as given and the channel's own fit modes */
void rs_channel_retarget(rchannel *c, float dx, float dy, float f20, float dw, float dh, float f24)
{
    const float h = f32((long double)c->h + dh), w = f32((long double)c->w + dw);
    const float y = f32((long double)c->y + dy), x = f32((long double)c->x + dx);
    rs_channel_target(c, x, y, f20, w, h, f24, c->anchor_x, c->anchor_y);
}

/* FUN_00424830 (thiscall, pops 8): the diffuse flash (+0x48) set to `on` when it changes — +0x4A the diffuse's low byte,
 * +0x4B `rate`; on: +0x4C keeps the diffuse, off: the diffuse back from +0x4C (0x424800's twin) */
void rs_channel_flash(rchannel *c, uint8_t on, uint8_t rate)
{
    uint8_t *b = (uint8_t *)c;
    if (b[0x48] == on) return;
    b[0x4a] = b[0x28];
    b[0x48] = on;
    b[0x4b] = rate;
    if (on) memcpy(b + 0x4c, b + 0x28, 4);
    else memcpy(b + 0x28, b + 0x4c, 4);
}

/* one colour's fade toward `to` at the channel's speed (+0x38): the four byte differences (each exact, a float), their
 * squares summed ((R + A) + G) + B and stored; past the speed a step of speed / root along them — truncated bytes, and
 * the low byte takes the red's (retail: A R G R, quirk #72). The diffuse measures the root by the table root (so it steps
 * by speed / s^¼ and compares s^½ against speed²: quirk #72); the specular by the plain sum. */
static uint32_t fade_toward(uint32_t cur, uint32_t to, float speed, int table)
{
    const float cA = (float)(cur >> 24), cR = (float)(cur >> 16 & 0xff), cG = (float)(cur >> 8 & 0xff);
    const float dA = f32((long double)(to >> 24) - cA), dR = f32((long double)(to >> 16 & 0xff) - cR);
    const float dG = f32((long double)(to >> 8 & 0xff) - cG);
    const float dB = (float)((int32_t)(to & 0xff) - (int32_t)(cur & 0xff));
    float s = f32((((long double)dR * dR + (long double)dA * dA) + (long double)dG * dG) + (long double)dB * dB);
    if (table) s = sqrt_tab(s);
    if (!(s > (long double)speed * speed)) return to;          /* fcom; test ah,41h; jp: NaN steps */
    const float k = f32((long double)inv_sqrt(s) * speed);
    const float r = f32((long double)k * dR + cR);
    const uint32_t ri = (uint8_t)(int32_t)r;
    const uint32_t ai = (uint8_t)(int32_t)((long double)k * dA + cA);
    const uint32_t gi = (uint8_t)(int32_t)((long double)k * dG + cG);
    return ai << 24 | ri << 16 | gi << 8 | ri;
}

/* FUN_00424ee0 / YSF_0040b4c0 (thiscall): the channel's step — the corner toward (x0, y0) at +0x20 a step and the size toward (w0, h0) at
 * +0x24 (a NaN difference moves; past the speed: speed / root along it, else there); the diffuse's flash (+0x48: the alpha
 * between 32 and 255 by +0x4B, the colour white) or its fade toward +0x30; the specular's blink (+0x3D: a grey between 0
 * and 160 by +0x40) or its fade toward +0x34. Returns (AL) 1 when the rectangle or a fade moved (a flash or blink alone: 0) */
int rs_channel_step(rchannel *c)
{
    uint8_t *b = (uint8_t *)c;
    int moved = 0;
    float sp;
    const float dx = f32((long double)c->x0 - c->x), dy = f32((long double)c->y0 - c->y);
    if (dx != 0.0f || dy != 0.0f) {
        moved = 1;
        const float s = f32((long double)dx * dx + (long double)dy * dy);
        memcpy(&sp, b + 0x20, 4);
        if (s > (long double)sp * sp) {
            const float k = f32((long double)inv_sqrt(s) * sp);
            c->x = f32((long double)k * dx + c->x);
            c->y = f32((long double)k * dy + c->y);
        } else {
            c->x = c->x0;
            c->y = c->y0;
        }
    }
    const float dw = f32((long double)c->w0 - c->w), dh = f32((long double)c->h0 - c->h);
    if (dw != 0.0f || dh != 0.0f) {
        moved = 1;
        const float s = f32((long double)dh * dh + (long double)dw * dw);
        memcpy(&sp, b + 0x24, 4);
        if (s > (long double)sp * sp) {
            const float k = f32((long double)inv_sqrt(s) * sp);
            c->w = f32((long double)k * dw + c->w);
            c->h = f32((long double)k * dh + c->h);
        } else {
            c->w = c->w0;
            c->h = c->h0;
        }
    }
    if (b[0x48]) {
        const int32_t v = b[0x4a], step = b[0x4b];
        if (b[0x49]) {
            if (255 - v < step) { b[0x4a] = 0xff; b[0x49] ^= 1; }
            else b[0x4a] = (uint8_t)(v + step);
        } else {
            if (v - 32 < step) { b[0x4a] = 32; b[0x49] = 1; }
            else b[0x4a] = (uint8_t)(v - step);
        }
        c->diffuse = (uint32_t)b[0x4a] << 24 | 0xffffffu;
    } else if (c->diffuse_to != c->diffuse) {
        moved = 1;
        c->diffuse = fade_toward(c->diffuse, c->diffuse_to, c->fade, 1);
    }
    if (b[0x3d]) {
        const uint8_t v = b[0x3f], step = b[0x40];
        if (b[0x3e]) {
            if (160 - (int32_t)v < (int32_t)step) { b[0x3f] = 0xa0; b[0x3e] ^= 1; }
            else b[0x3f] = (uint8_t)(v + step);
        } else {
            if (v < step) { b[0x3f] = 0; b[0x3e] = 1; }
            else b[0x3f] = (uint8_t)(v - step);
        }
        const uint32_t g = b[0x3f];
        c->specular = (g << 8 | g) << 8 | g;
        return moved;
    }
    if (c->specular_to != c->specular) {
        moved = 1;
        c->specular = fade_toward(c->specular, c->specular_to, c->fade, 0);
    }
    return moved;
}

/* FUN_00424940 / YSF_0040be40 (thiscall, pops 8): the point (px, py) in the channel's rectangle (x ≤ px < x + w, y ≤ py < y + h: the
 * ints as floats, the far edges unrounded sums); fit mode 2 maps px from the screen into the 4:3 area first (truncated:
 * _ftol), fit mode 2 on y takes the corner's y through the y fit */
int rs_channel_hit(const rchannel *c, int32_t px, int32_t py)
{
    const float x = c->x, w = c->w, h = c->h;
    float y = c->y;
    if (c->anchor_x == 2) {
        const long double a = rs_aspect_x(0) * 640.0L;                    /* .rdata 0x52dd48 640.0 */
        const long double m = (a - 640.0L) * 0.5L / a * 640.0L;           /* 0x52dab8 0.5 */
        px = crt_ftol(((long double)px - m) / ((640.0L - m) - m) * 640.0L);
    }
    if (c->anchor_y == 2) y = f32(rs_fit_y(c->y, c->anchor_x, 0));
    const float fx = (float)px;
    if (fx < x) return 0;
    const float fy = (float)py;
    if (fy < y) return 0;
    return fx < (long double)x + w && fy < (long double)y + h;
}

/* FUN_00424800 (thiscall, pops 8): the channel's blink (+0x3D) set to `on` when it changes — +0x3F the specular's low byte,
 * +0x40 `rate`; on: +0x44 keeps the specular, off: the specular back from +0x44 */
void rs_channel_blink(rchannel *c, uint8_t on, uint8_t rate)
{
    uint8_t *b = (uint8_t *)c;
    if (b[0x3d] == on) return;
    b[0x3f] = b[0x2c];
    b[0x3d] = on;
    b[0x40] = rate;
    if (on) memcpy(b + 0x44, b + 0x2c, 4);
    else memcpy(b + 0x2c, b + 0x44, 4);
}

/* FUN_00424860 (thiscall): the texture rectangle */
void rs_channel_uv(rchannel *c, float u0, float v0, float u1, float v1)
{
    c->u0 = u0;
    c->v0 = v0;
    c->u1 = u1;
    c->v1 = v1;
}

/* FUN_004245d0 / YSF_0040b420 (thiscall): a channel's defaults — off-screen at (1280, 960) 1 × 1, white, the full
 * texture, no texture, render mode 1, no text; the rest (fade speed, the text line, the fit modes) is
 * left as it was */
rchannel *rs_channel_reset(rchannel *c)
{
    c->x = c->x0 = 1280.0f;
    c->y = c->y0 = 960.0f;
    c->w = c->h = c->w0 = c->h0 = 1.0f;
    c->text = 0;
    c->unk_3d[0] = 0;
    c->unk_3d[0x48 - 0x3d] = 0;
    c->diffuse = c->diffuse_to = 0xffffffffu;
    c->specular = c->specular_to = 0;
    c->tex = NULL;
    c->mode = 1;
    c->u0 = c->v0 = 0.0f;
    c->u1 = c->v1 = 1.0f;
    return c;
}
static IDirect3DBaseTexture9 *s_sprite_tex[RS_NSPRITE_TEX];
IDirect3DBaseTexture9 **g_rs_sprite_tex = s_sprite_tex;
/* FUN_00424880 (thiscall): the cSprite texture `id`, none past the table; returns retail's EAX (the
 * texture, or `id` when out of range) */
uint32_t rs_channel_tex_id(rchannel *c, uint32_t id)
{
    if (id > RS_NSPRITE_TEX - 1) {
        c->tex = NULL;
        return id;
    }
    c->tex = g_rs_sprite_tex[id];
    return (uint32_t)(uintptr_t)c->tex;
}
/* FUN_004248a0 (thiscall) */
IDirect3DBaseTexture9 *rs_channel_tex(rchannel *c, IDirect3DBaseTexture9 *t) { return c->tex = t; }
/* FUN_004248b0 (thiscall) */
uint32_t rs_channel_mode(rchannel *c, uint32_t mode) { return c->mode = mode; }

static HFONT s_channel_fonts[2];
HFONT *g_rs_channel_fonts = s_channel_fonts;
/* FUN_004248c0 / YSF_0040ba80 (thiscall): show `str` as the channel's text line in `color` — the line cleared, then
 * 4 pixels between lines, the channels' two fonts, all of it revealed, the texture cleared first; the
 * layout cache only when the colour is the line's previous one. Returns the line (memset's EAX). */
rtextline *rs_channel_text(rchannel *c, const char *str, uint32_t color)
{
    int same = c->line.color == color;
    c->text = 1;
    memset(&c->line, 0, sizeof c->line);
    c->line.color = color;
    c->line.str = str;
    c->line.reveal = 0x7fff0000u;
    c->line.clear = 1;
    c->line.gap = 4;
    c->line.fonts = g_rs_channel_fonts;
    c->line.nfonts = 2;
    c->line.cache = (uint32_t)same;
    return &c->line;
}

/* FUN_004e5480 / YSF_005235f0 (Felghana: no unscaled mode, anchor_y 0): a screen quad's four vertices (strip order x0y0, x1y0, x0y1, x1y1) from the rectangle
 * {x, y, w, h} and the texture rectangle {u, v, du, dv} — mapped to the backbuffer, then either put back
 * unscaled (a fit mode of 573 on either axis) or fitted on each anchored axis from the unscaled values */
rtlvert1 *rs_quad(rtlvert1 *out, const float *rect, uint32_t color, const float *uv, int32_t anchor_x, int32_t anchor_y)
{
    float q[4] = { rect[0], rect[1], rect[0] + rect[2], rect[3] + rect[1] };
    rs_screen_scale(2, q, 8);
#ifndef DE_GAME_YSF
    if (anchor_x == RCH_UNSCALED || anchor_y == RCH_UNSCALED) {
        q[0] = rect[0];
        q[1] = rect[1];
        q[2] = rect[0] + rect[2];
        q[3] = rect[3] + rect[1];
    } else
#endif
    {
        if (anchor_x && rs_aspect_x(0) != 1.0) {
            q[0] = (float)rs_fit_x(rect[0], anchor_x, 0);
            q[2] = (float)rs_fit_x(rect[0] + rect[2], anchor_x, 0);
        }
        if (anchor_y && rs_aspect_y(0) != 1.0) {
            q[1] = (float)rs_fit_y(rect[1], anchor_y, 0);
            q[3] = (float)rs_fit_y(rect[3] + rect[1], anchor_y, 0);
        }
    }
    const float u1 = uv[0] + uv[2], v1 = uv[1] + uv[3];
    out[0] = (rtlvert1){ q[0], q[1], 0.0f, 1.0f, color, uv[0], uv[1] };
    out[1] = (rtlvert1){ q[2], q[1], 0.0f, 1.0f, color, u1, uv[1] };
    out[2] = (rtlvert1){ q[0], q[3], 0.0f, 1.0f, color, uv[0], v1 };
    out[3] = (rtlvert1){ q[2], q[3], 0.0f, 1.0f, color, u1, v1 };
    return out;
}
