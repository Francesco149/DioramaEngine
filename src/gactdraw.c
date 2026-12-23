/* gactdraw.c — GoActor's draw step and its channel's helpers. See gactdraw.h. x87: each retail `fstp dword` forced (xf32),
 * values kept on the x87 stack long double; compares as retail orders them (each one's NaN case noted); __ftol2_sse is
 * crt_ftol; the qword constants are the doubles of floats (hex, .rdata VA beside). */
#include <string.h>
#include "retail_data.h"
#include <d3dx9math.h>
#include "gactdraw.h"
#include "ani.h"
#include "crt.h"
#include "gshadow.h"
#include "rcursor.h"
#include "rdevice.h"
#include "rfx.h"
#include "rstate.h"
#include "d3dbuf.h"
#include "rflush.h"
#include "rgoxx.h"
#include "rmesh.h"
#include "rscene.h"
#include "rsprite.h"
#include "rtext.h"
#include "rview.h"

#ifdef DE_GAME_YSF
#include "ysf/plstate.h"
gactdraw_refs g_gactdraw;
#define DRAW_SKEW (*g_gactdraw.skew)
#define SHADOW shadow_put
#else
#define DRAW_SKEW (g_view->unk_664)
#define SHADOW g_gactdraw_calls.shadow
/* .rdata 0x531258: the tints by the stats' byte +0x105 (0xFF: none), r, g, b, 0 */
RETAIL_STATIC_PART(0x531258, 0, 64, const float, s_tint, [255][4]) = {
    { 0.0f, 80.0f, 128.0f, 0.0f }, { 112.0f, 0.0f, 16.0f, 0.0f }, { 80.0f, 80.0f, 0.0f, 0.0f }, { 160.0f, 160.0f, 160.0f, 0.0f },
};
/* PORT-DEBT(actor-tint-range, simplified, 0x452f47): a tint past 3 makes retail read the .rdata after its 4-entry table (the
 * rhost builds read the table at its VA, so its neighbours too); the port's own build's table is 0 past 3 */
static void gauge_cb(drawrec *r, uint32_t arg) { actor_gauge_draw(r, (gplayer *)(uintptr_t)arg); }
static gplayer *s_subject, *s_players[3];
static int32_t s_gauge_on, s_gauge_kinds;
gactdraw_refs g_gactdraw = { &s_subject, s_players, rcursor_obj.scr, &s_gauge_on, &s_gauge_kinds, &s_tint[0][0], gauge_cb };
static int32_t shadow_v(int32_t list, uint32_t rgba, float *at, float size, float ground, int32_t fade, float *n, int32_t blob)
{
    return shadow_put(list, rgba, at, size, ground, fade, n, blob);   /* gshadow.c, for the pointer's non-const arguments */
}
gactdraw_calls g_gactdraw_calls = { shadow_v };
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline uint32_t fbits(float x) { uint32_t u; memcpy(&u, &x, 4); return u; }
/* the float-bits factor: the bits of 1 + a (a stored float) → a × 255 in the top byte (bits << 9 | −(bits >> 30)) */
static inline uint32_t fbits_alpha(float a1) { const uint32_t b = fbits(a1); return b << 9 | (0u - (b >> 30)); }
static inline uint32_t halve(uint32_t c) { return (c & 0xff000000u) | (c >> 1 & 0x7f7f7fu); }

/* a frame's float at `off` (ani.h types +0x0C / +0x10 as dwords: the frame's origin x, y) */
static inline float frame_f(const ani_frame *fr, uint32_t off) { float v; memcpy(&v, (const uint8_t *)fr + off, 4); return v; }

/* the entry and frame shown: the override's when set (ent_ovr ≠ −1) */
static void chan_pick(const gchan *s, int32_t *ent, uint32_t *k)
{
    *ent = s->ent;
    *k = s->frame;
    if (s->ent_ovr != -1) {
        *k = s->frame_ovr;
        *ent = s->ent_ovr;
    }
}

/* FUN_004023c0 / YSF_00402150: the shown frame's depth bias (its +0x08) + the channel's (+0xAC), a float */
float chan_bias(const gchan *s)
{
    int32_t ent;
    uint32_t k;
    chan_pick(s, &ent, &k);
    ani_file *f = ani_get(s->ani);                                     /* 0x401cd0 */
    const uint32_t i = ani_frame_index(f, ent, s->dir, k);             /* 0x401120 */
    return xf32((long double)f->frame[i].unk_08 + s->bias);
}

/* FUN_004024a0 / YSF_00402290: dirty, or what is shown changed (archive, entry, facing + dir_ofs, frame): remembered, dirty and paired
 * cleared, the frame decoded into tex[0] (0x401ef0) and — with a tex[1] and the frame's flags bit 0 — the next frame into
 * tex[1] (paired set). AL (no caller reads it): the archive's low byte when unchanged, else the last upload's status' low
 * byte, 1 with a tex[1] and no pair */
uint8_t chan_upload(gchan *s)
{
    const int32_t ani = s->ani;
    int32_t ent;
    uint32_t k;
    chan_pick(s, &ent, &k);
    if (!s->dirty && s->cur_ani == ani && s->cur_ent == ent && s->cur_dir == s->dir_ofs + s->dir && s->cur_frame == k)
        return (uint8_t)ani;
    s->dirty = 0;
    s->paired = 0;
    s->cur_ani = ani;
    s->cur_ent = ent;
    s->cur_dir = s->dir_ofs + s->dir;
    s->cur_frame = k;
    ani_file *f = ani_get(ani);
    const uint32_t i = ani_frame_index(f, ent, s->cur_dir, k);
    const ani_frame *fr = &f->frame[i];
    uint8_t r = (uint8_t)anitex_upload(&s->tex[0], f->pix + fr->data, f->pal + ((uint32_t)fr->pal << 8), fr);
    if (s->tex[1].tex) {
        r = 1;
        if (fr->unk_06 & 1) {
            s->paired = 1;
            const ani_frame *f2 = &f->frame[i + 1];
            r = (uint8_t)anitex_upload(&s->tex[1], f->pix + f2->data, f->pal + ((uint32_t)f2->pal << 8), f2);
        }
    }
    return r;
}

/* FUN_004025b0 / YSF_00402380: the quad of tex[which] at the shown frame (its facing without dir_ofs): scale sc = the archive's scale ×
 * scale / 32; x from the frame's origin x × sc, width tex.w × sc; y from its origin y × sc down tex.h × sc; z leaning by
 * `skew` (the top at (skew·h + o14)·sc, the bottom at (o14 − (h − oy)·skew)·sc); the colours d0 / d1; uv 0..1. Returns v */
rvert28 *chan_quad(const gchan *s, rvert28 *v, float skew, uint32_t d0, uint32_t d1, int32_t which, float scale)
{
    int32_t ent;
    uint32_t k;
    chan_pick(s, &ent, &k);
    ani_file *f = ani_get(s->ani);
    const uint32_t i = ani_frame_index(f, ent, s->dir, k);
    const float sc = xf32((long double)((const ani_hdr *)f->data)->scale * scale * 0x1p-5);   /* .rdata 0x52be70 */
    const ani_frame *fr = &f->frame[i];
    const anitex *t = &s->tex[which];
    const float ox = frame_f(fr, 0x0c), oy = frame_f(fr, 0x10);
    const float x0 = xf32((long double)ox * sc);
    v[0].x = x0;
    v[2].x = x0;
    const float x1 = xf32((long double)x0 + (long double)t->w * sc);  /* fild */
    v[1].x = x1;
    v[3].x = x1;
    const float y0 = xf32((long double)oy * sc);
    v[0].y = y0;
    v[1].y = y0;
    const float y1 = xf32((long double)y0 - (long double)t->h * sc);
    v[2].y = y1;
    v[3].y = y1;
    const float z2 = xf32(((long double)fr->unk_14 - ((long double)t->h - oy) * skew) * sc);
    v[2].z = z2;
    v[3].z = z2;
    v[0].d0 = d0;
    v[1].d0 = d0;
    v[2].d0 = d0;
    v[3].d0 = d0;
    const float z0 = xf32(((long double)skew * t->h + fr->unk_14) * sc);   /* fimul */
    v[0].d1 = d1;
    v[1].d1 = d1;
    v[0].z = z0;
    v[2].d1 = d1;
    v[1].z = z0;
    v[0].u = 0.0f;
    v[0].v = 0.0f;
    v[3].d1 = d1;
    v[1].u = 1.0f;
    v[2].v = 1.0f;
    v[3].u = 1.0f;
    v[3].v = 1.0f;
    v[1].v = 0.0f;
    v[2].u = 0.0f;
    return v;
}

/* FUN_00403a70 / YSF_004021b0: the facing from an angle: a = view yaw + 2π + angle (a float); with more than 8 directions in the shown
 * entry ftol((a + π/16) × 4096/2π) / 256 & 15, else ftol((a + π/8) × 4096/2π) / 512 & 7 (signed division) */
int32_t chan_face(gchan *s, float angle)
{
    int32_t ent = s->ent;
    if (s->ent_ovr != -1) ent = s->ent_ovr;
    const float a = xf32((long double)g_lens->yaw + 0x1.921fb6p+2 + angle);   /* .rdata 0x52c0a0 */
    ani_file *f = ani_get(s->ani);
    const ani_ent *e = ani_find(f, ent);                              /* 0x4010e0 */
    int32_t d;
    if (e->ndir > 8u)                                                  /* ja */
        d = (crt_ftol(((long double)a + 0x1.921fb6p-3) * 0x1.45f306p+9) / 256) & 0xf;   /* .rdata 0x52c088, 0x52c090 */
    else
        d = (crt_ftol(((long double)a + 0x1.921fb6p-2) * 0x1.45f306p+9) / 512) & 7;     /* .rdata 0x52c098 */
    s->dir = (uint32_t)d;
    return d;
}

/* FUN_004d9300: n points (stride bytes apart) from backbuffer to virtual 640×480 pixels (× isx, isy) while the backbuffer
 * isn't 640×480; n taken unsigned (retail unrolls by 4 from n ≥ 4 signed, the rest by an unsigned count: n in all) */
void rs_screen_unscale(int32_t n, float *xy, int32_t stride)
{
    if (!*g_rscreen_on) return;
    for (uint32_t i = 0; i < (uint32_t)n; i++, xy = (float *)((uint8_t *)xy + stride)) {
        xy[0] = xf32((long double)xy[0] * g_rscreen->isx);
        xy[1] = xf32((long double)g_rscreen->isy * xy[1]);
    }
}

/* one channel's tone (+0x57E): below 0 the diffuse 2v + 257 and nothing added, else 255 and 2v added */
static void tone(int8_t t, int32_t *mul, int32_t *add)
{
    const int32_t v = (int32_t)t * 2;
    if (v < 0) {
        *mul = v + 0x101;
        *add = 0;
    } else {
        *mul = 0xff;
        *add = v;
    }
}

/* the drawn sprite (0x452d48..0x453430): world = the view's yaw rotation at P; the facing from yaw when it changed
 * (fucompp: jnp, NaN: set); the upload; d1 the tone's added colour + the blend (on ≠ 0, NaN: on; by min(k, 1), NaN: k) +
 * the tint's pulse (½ + ½·sin), each only clamped above 255, or 0x6b3713 while +0x388 ≠ 0 (NaN: set); d0 the tone's
 * diffuse under the alpha; the quad; then by 10000 × the squared distance to the eye: opaque and not no_shade, its
 * half-colour copy on layer 6 (mode 0x24F51) and — with +0x46D / +0x46E and a paired frame — the copy's copy for tex[1]
 * (0x245C1, depth − 1; its key0 also the sprite's), the sprite on layer 11 (else 9; mode | 0x200), the paired frame's quad
 * (mode | 0x80, depth − 1); the copy's copy drawn, the paired quad and it are halved again (after their records) */
static void sprite_draw(gplayer *a, const float *P)
{
    const gactdraw_refs *g = &g_gactdraw;
    D3DXMATRIX M;
    a->culled = 0;
    D3DXMatrixTranslation(&M, P[0], P[1], P[2]);
    D3DXMatrixMultiply((D3DXMATRIX *)&a->world, (const D3DXMATRIX *)&g_view->yaw_rot, &M);
    if (!(a->yaw == a->face_yaw)) {
        a->face_yaw = xf32(a->yaw);
        chan_face(&a->spr, xf32(a->yaw));
    }
    chan_upload(&a->spr);
    int32_t rm, gm, bm, ra, ga, ba;
    tone(a->tone[0], &rm, &ra);
    a->d1 = 0;
    tone(a->tone[1], &gm, &ga);
    tone(a->tone[2], &bm, &ba);
    if (!(0.0f == a->add_rate)) {
        const float t = a->add_k;
        const float k = t >= 1.0f ? 1.0f : t;                          /* fcom 1, t: test ah 1 */
        ra += crt_ftol(xf32(((long double)a->add_to[0] - a->add_from[0]) * k + a->add_from[0]));
        ga += crt_ftol(xf32(((long double)a->add_to[1] - a->add_from[1]) * k + a->add_from[1]));
        ba += crt_ftol(xf32((long double)k * ((long double)a->add_to[2] - a->add_from[2]) + a->add_from[2]));
        if (ra > 255) ra = 255;
        if (ga > 255) ga = 255;
        if (ba > 255) ba = 255;
    }
#ifdef DE_GAME_YSF
    if (!(0.0f == a->col_rate)) {                                      /* the diffuse's own blend */
        const float t = a->col_k;
        const float k = t >= 1.0f ? 1.0f : t;
        rm = crt_ftol(xf32(((long double)a->col_to[0] - a->col_from[0]) * k + a->col_from[0]));
        gm = crt_ftol(xf32(((long double)a->col_to[1] - a->col_from[1]) * k + a->col_from[1]));
        bm = crt_ftol(xf32((long double)k * ((long double)a->col_to[2] - a->col_from[2]) + a->col_from[2]));
        if (rm > 255) rm = 255;
        if (gm > 255) gm = 255;
        if (bm > 255) bm = 255;
    }
#endif
    const uint8_t tint = ((const uint8_t *)&a->stats.unk_30)[1];     /* +0x105 */
    if (tint != 0xff) {
        const float *c = g->tint + 4u * tint;
        const float w = xf32((long double)g_cos256[(uint32_t)(a->pulse - 0x40) & 0xff] * 0.5 + 0.5);   /* .rdata 0x52dab8 */
        ra += crt_ftol((long double)w * c[0]);
        ga += crt_ftol((long double)c[1] * w);
        ba += crt_ftol((long double)w * c[2]);
        if (ra > 255) ra = 255;
        if (ga > 255) ga = 255;
        if (ba > 255) ba = 255;
    }
#ifdef DE_GAME_YSF
    if (*g_ypl.busy_a + *g_ypl.busy_b == 0 && a == g->players[0] && *g_ypl.charge_lv == 2) {   /* the magic charged */
        const float *c = g->tint_magic + 4 * ypl_magic_kind();
        const float w = xf32((long double)g_cos256[(uint32_t)(a->pulse2 - 0x40) & 0xff] * 0.5 + 0.5);
        ra += crt_ftol((long double)w * c[0]);
        ga += crt_ftol((long double)c[1] * w);
        ba += crt_ftol((long double)w * c[2]);
        if (ra > 255) ra = 255;
        if (ga > 255) ga = 255;
        if (ba > 255) ba = 255;
    }
#endif
    if (!(0.0f == a->unk_388)) {                                       /* fcomp (the fldz kept since the blend's test) */
        ra = 0x6b;
        ga = 0x37;
        ba = 0x13;
    }
    const uint32_t A = fbits_alpha(xf32((long double)a->alpha + 1.0)); /* .rdata 0x52c080 */
    const uint32_t d1 = ((uint32_t)ra << 8 | (uint32_t)ga) << 8 | (uint32_t)ba;
    const uint32_t d0 = (A & 0xff000000u) | ((uint32_t)rm << 8 | (uint32_t)gm) << 8 | (uint32_t)bm;
    a->d1 = d1;
    a->d0 = d0;
    chan_quad(&a->spr, a->quad, DRAW_SKEW, d0, d1, 0, a->spr_scale);
    const float dx = xf32((long double)g_view->eye[0] - a->pos[0]);
    const float dy = xf32((long double)g_view->eye[1] - a->pos[1]);
    const float dz = xf32((long double)g_view->eye[2] - a->pos[2]);
    const int32_t key = crt_ftol(((long double)dy * dy + (long double)dx * dx + (long double)dz * dz) * 10000.0);   /* .rdata 0x531250 */
    int32_t key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
    const uint32_t tex0 = (uint32_t)(uintptr_t)a->spr.tex[0].tex;
    uint8_t twice = 0;
    uint32_t layer = 11;
    if (a->no_shade || (a->d0 & 0xff000000u) != 0xff000000u) layer = 9;
    else {
        drawrec_quad *r = draw_alloc(6, 2, 28);
        if (r) {
            memcpy(a->shade, a->quad, sizeof a->shade);
            for (int i = 0; i < 4; i++) {
                a->shade[i].d0 = halve(a->shade[i].d0);
                a->shade[i].d1 = halve(a->shade[i].d1);
            }
            r->h.key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
            r->h.key1 = key;
            r->world = &a->world;
            r->mode = 0x24f51;
            r->tex = tex0;
            r->verts = a->shade;
        }
        if ((a->wading || a->under) && a->spr.paired) {
            memcpy(a->shade2, a->shade, sizeof a->shade2);             /* (stale when the first record failed) */
            const uint32_t tex1 = (uint32_t)(uintptr_t)a->spr.tex[1].tex;
            key0 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
            drawrec_quad *r2 = draw_alloc(6, 2, 28);
            if (r2) {
                r2->world = &a->world;
                r2->h.key0 = key0;
                r2->h.key1 = (int32_t)((uint32_t)key - 1u);
                r2->mode = 0x245c1;
                r2->tex = tex1;
                r2->verts = a->shade2;
            }
            twice = 1;
        }
    }
    drawrec_quad *r = draw_alloc(layer, 2, 28);
    if (r) {
        r->h.key1 = key;
        r->h.key0 = key0;
        r->world = &a->world;
        r->tex = tex0;
        r->mode = a->mode | 0x200;
        r->verts = a->quad;
    }
    if (a->spr.paired) {
        chan_quad(&a->spr, a->quad2, DRAW_SKEW, a->d0, a->d1, 1, a->spr_scale);
        const uint32_t tex1 = (uint32_t)(uintptr_t)a->spr.tex[1].tex;
        const int32_t k2 = (int32_t)(g_rspecial->seq++ & 0xffffffu);
        drawrec_quad *r2 = draw_alloc(layer, 2, 28);
        if (r2) {
            r2->h.key1 = (int32_t)((uint32_t)key - 1u);
            r2->world = &a->world;
            r2->h.key0 = k2;
            r2->mode = a->mode | 0x80;
            r2->tex = tex1;
            r2->verts = a->quad2;
        }
    }
    if (twice)
        for (int i = 0; i < 4; i++) {
            a->quad2[i].d1 = halve(a->quad2[i].d1);
            a->quad2[i].d0 = halve(a->quad2[i].d0);
            a->shade2[i].d0 = halve(a->shade2[i].d0);
            a->shade2[i].d1 = halve(a->shade2[i].d1);
        }
}

/* the shadow (0x453432..0x45358f), drawn or culled: none with flags16c bit 0; the blob alone with bit 1, never with bit 9,
 * else unless the base Q (y at the ground +0x400) is within 12 of the camera's subject (35 of the eye without one; fcompp
 * thr, d²: test ah 41h, NaN: the blob); its colour the shadow's under the shadow's alpha × the sprite's (d0, its last) */
static void shadow_cast(gplayer *a, float *Q)
{
    const gactdraw_refs *g = &g_gactdraw;
    const uint32_t fl = a->flags16c;
    if (fl & 1) return;
    const int32_t fade = (int32_t)(fl >> 2 & 1);
    int32_t blob = 1;
    if (fl & 0x200) blob = 0;
    else if (!(fl & 2)) {
        float D[3], thr;
        D[1] = xf32(a->ground_y);
        thr = 144.0f;                                                  /* .rdata 0x52d5f8 */
        const gplayer *sj = *g->subject;
        if (sj) {
            D[0] = xf32((long double)Q[0] - sj->pos[0]);
            D[1] = xf32((long double)D[1] - sj->pos[1]);
            D[2] = xf32((long double)Q[2] - sj->pos[2]);
        } else {
            D[0] = xf32((long double)Q[0] - g_view->eye[0]);
            D[1] = xf32((long double)D[1] - g_view->eye[1]);
            D[2] = xf32((long double)Q[2] - g_view->eye[2]);
            thr = 1225.0f;                                             /* .rdata 0x52f930 */
        }
        const float d2 = xf32((long double)D[0] * D[0] + (long double)D[1] * D[1] + (long double)D[2] * D[2]);
        if (thr > d2) blob = 0;
    }
    const uint32_t c = a->shadow_rgba;
    const float m = xf32((long double)g_u8f[c >> 24] * g_u8f[a->d0 >> 24]);
    const uint32_t A = fbits_alpha(xf32((long double)m + 1.0));        /* .rdata 0x52c080 */
    SHADOW(a->shadow_list, ((A ^ c) & 0xffffffu) ^ A, Q, a->shadow_size, a->ground_y, fade, a->ground_n, blob);
}

/* FUN_00452c10 / YSF_00439510: GoActor's draw step (Felghana: a gauge for the partners alone). The sprite's point P = its base (pos y − unk_408) + spr_y, pulled toward the eye by
 * the frame's depth bias (along pos − eye normalized); outside the frustum (radius cull_r) culled, else drawn
 * (sprite_draw); the shadow (shadow_cast, from the base Q); the player: its screen point (the cursor's scr: Q at the
 * ground's height clamped to the base when below it, or to 2.75 under it when above; 0x4d9300); a partner while 0x579c10
 * (Q lifted 2) or a kind 76..78 while 0x579bf4 (lifted 1): its screen point +0x39C and the gauge's record on layer 13
 * (key 0x0D000001, the draw 0x452b00). (Retail first copies world row 3 into P: dead loads.) */
void actor_draw_step(gplayer *a)
{
    const gactdraw_refs *g = &g_gactdraw;
    float P[3], D[3], Q[3];
    P[0] = xf32(a->pos[0]);
    P[1] = xf32((long double)a->pos[1] - a->unk_408 + a->spr_y);
    P[2] = xf32(a->pos[2]);
    D[0] = xf32((long double)a->pos[0] - g_view->eye[0]);
    D[1] = xf32((long double)a->pos[1] - g_view->eye[1]);
    D[2] = xf32((long double)a->pos[2] - g_view->eye[2]);
    vec3_normalize(D, D);
    const float s = xf32(chan_bias(&a->spr));
    D[0] = xf32((long double)s * D[0]);
    D[1] = xf32((long double)s * D[1]);
    D[2] = xf32((long double)s * D[2]);
    P[0] = xf32((long double)P[0] - D[0]);
    P[1] = xf32((long double)P[1] - D[1]);
    P[2] = xf32((long double)P[2] - D[2]);
    Q[0] = xf32(a->pos[0]);
    Q[1] = xf32((long double)a->pos[1] - a->unk_408);
    Q[2] = xf32(a->pos[2]);
    if (!rs_frustum_sphere(P, a->cull_r)) a->culled = 1;
    else sprite_draw(a, P);
    shadow_cast(a, Q);
    if (a == g->players[0]) {
        const float t = xf32((long double)a->pos[1] - a->unk_408);
        float S[3];
        S[0] = xf32(Q[0]);
        S[1] = xf32(a->ground_y);
        S[2] = xf32(Q[2]);
        const float gy = S[1];
        if (t < gy) S[1] = t;                                          /* fcom: test ah 5, jp (NaN: not below) */
        else {
            const long double u = (long double)t - 2.75;               /* .rdata 0x531248 */
            if (u > gy) S[1] = xf32(u);                                /* test ah 41h (NaN: the ground's) */
        }
        D3DXVec3TransformCoord((D3DXVECTOR3 *)g->cursor_scr, (const D3DXVECTOR3 *)S, (const D3DXMATRIX *)&g_view->m880);
        rs_screen_unscale(1, g->cursor_scr, 8);
    }
#ifdef DE_GAME_YSF
    if (!*g->gauge_on && !*g->gauge_kinds) return;
    if (a != g->players[2] && a != g->players[3]) return;
    const float lift = 2.0f;
#else
    float lift = 0.0f;
    uint8_t partner = 0;
    if (*g->gauge_on && (a == g->players[2] || a == g->players[1])) {
        lift = 2.0f;                                                   /* .rdata 0x52eb18 */
        partner = 1;
    }
    if (*g->gauge_kinds && (a->kind == 76 || a->kind == 77 || a->kind == 78)) lift = 1.0f;
    else if (!partner) return;
#endif
    Q[1] = xf32((long double)lift + Q[1]);
    D3DXVec3TransformCoord((D3DXVECTOR3 *)a->scr, (const D3DXVECTOR3 *)Q, (const D3DXMATRIX *)&g_view->m880);
    rs_screen_unscale(1, a->scr, 8);
    drawrec_cb *r = draw_alloc(13, 0, 36);
    if (!r) return;
    r->h.key0 = 0x0d000001;
    r->h.key1 = 0;
    r->fn = g->cb_gauge;
    r->arg = (uint32_t)(uintptr_t)a;
}

/* FUN_00452b00 / YSF_0043a220: the gauge record's callback — render mode 0x4041, image texture 52 (.data 0x578130), one quad (rs_quad:
 * colour −1) at the screen point: x − 0.5 − 20, y − 0.5, width 40 × hp / max_hp, height 4, uv (0, 0, 0.625 × hp / max_hp,
 * 0.25); a strip in VB 5 (when the ring takes it) */
void actor_gauge_draw(drawrec *r, gplayer *a)
{
    (void)r;
    if (g_rs->mode != 0x4041u) rs_select(0x4041u);
    #ifdef DE_GAME_YSF
    IDirect3DBaseTexture9 *tex = g_imgtex[48];
#else
    IDirect3DBaseTexture9 *tex = g_imgtex[52];
#endif
    if (g_rs->tex[0] != (uint32_t)(uintptr_t)tex) {
        g_rs->tex[0] = (uint32_t)(uintptr_t)tex;
        IDirect3DDevice9_SetTexture(g_rd->dev, 0, tex);
    }
    const float k = xf32((long double)a->stats.hp / a->stats.max_hp);
    float rect[4], uv[4];
    rect[0] = xf32((long double)a->scr[0] - 0.5 - 20.0);             /* qwords 0x52dab8, 0x52fbd8 */
    rect[1] = xf32((long double)a->scr[1] - 0.5);
    rect[2] = xf32(40.0 * (long double)k);                            /* qword 0x52ece8 */
    rect[3] = 4.0f;                                                   /* .rdata 0x52fbc8 */
    uv[0] = 0.0f;
    uv[1] = 0.0f;
    uv[2] = xf32((long double)k * 0.625);                             /* qword 0x52c0b0 */
    uv[3] = 0.25f;                                                    /* .rdata 0x52d66c */
    rtlvert1 v[4];
    rs_quad(v, rect, 0xffffffffu, uv, 0, 0);
    uint32_t start = fbits(k);                                        /* var_94: the ratio's slot (put writes it) */
    if (d3dvbuf_put(rs_bind_vb_tl_d_t1(), v, 4, &start)) IDirect3DDevice9_DrawPrimitive(g_rd->dev, D3DPT_TRIANGLESTRIP, start, 2);
}
