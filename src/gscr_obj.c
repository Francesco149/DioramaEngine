/* gscr_obj.c — the event script's object handlers other than the actors'. See gscr_obj.h. x87: each retail `fstp dword`
 * forced (xf32), the float copies retail moves through fld / fstp too (xf32), its dword moves as plain copies; compares
 * decoded as retail branches (NaN noted). Every `new` is the pool's alloc + the constructor; retail's catch (the pool's free
 * 0x403a60 / the bosses' 0x46f8e0 …) cannot run: the ported constructors cannot throw here (the bosses' are retail's: their
 * gates). Blocks retail also sees from g_sys.new_arr (rhost: retail's CRT new[]). */
#include "gscr_obj.h"
#include <stdio.h>
#include <string.h>
#include "crt.h"
#include "geffect.h"
#include "gload.h"
#include "gobj.h"
#include "gscr_scene.h"
#include "gxxnew.h"
#include "rdevice.h"
#include "rfx.h"
#include "rstate.h"
#include "sysapi.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define AF(T, a, off) (*(T *)((uint8_t *)(a) + (off)))   /* a field by its retail offset */
#ifndef DE_GAME_YSF   /* Felghana: only anim_seek so far (the rest with scrcmd) */

const struct scr_img scr_img[SCR_IMG_N] = {   /* .rdata 0x534590: (name, the texture's format kind) */
    { "t200a", 25 }, { "t210a", 25 }, { "t220a", 25 }, { "t220b", 25 }, { "t220c", 25 }, { "t220d", 25 }, { "t230a", 25 },
    { "t230b", 25 }, { "t240a", 25 }, { "t240b", 25 }, { "t240c", 25 }, { "t240d", 25 }, { "t240e", 25 }, { "t250a", 25 },
    { "t250b", 25 }, { "t260a", 25 }, { "t270a", 25 }, { "t280a", 25 }, { "t290a", 25 }, { "t300a", 25 }, { "t310a", 25 },
    { "t320a", 25 }, { "t320b", 25 }, { "t330a", 25 }, { "t330b", 25 }, { "t340a", 25 }, { "t350a", 25 }, { "t390a", 25 },
    { "t400a", 25 }, { "t420a", 25 }, { "v000", 23 }, { "v001", 23 }, { "v002", 23 }, { "v003", 23 }, { "v004", 23 },
    { "v010", 26 }, { "v100", 26 }, { "v101", 26 }, { "v102", 26 }, { "v103", 26 }, { "v104", 26 }, { "v105", 26 },
    { "v106", 26 }, { "v107", 26 }, { "v108", 26 }, { "v110", 26 }, { "v111", 26 }, { "v112", 26 }, { "v113", 26 },
    { "v114", 26 }, { "v120", 26 }, { "v121", 26 }, { "v122", 26 }, { "v123", 26 }, { "v130", 26 }, { "v131", 26 },
    { "v132", 26 }, { "v133", 26 }, { "v140", 26 }, { "v141", 26 }, { "v150", 26 }, { "v151", 26 }, { "v152", 26 },
    { "v153", 26 }, { "v154", 26 }, { "v155", 26 }, { "v156", 26 }, { "v157", 26 }, { "v200", 23 }, { "v201", 23 },
    { "v202", 23 }, { "v203", 23 }, { "v204", 23 }, { "v205", 23 }, { "v206", 23 }, { "v207", 23 },
};
const char *const scr_img_v2[8] = {       /* .rdata 0x5340e0 → 0x5340cc, 0x5340b8 … 0x534040 */
    "data\\image\\v200.dds", "data\\image\\v201.dds", "data\\image\\v202.dds", "data\\image\\v203.dds",
    "data\\image\\v204.dds", "data\\image\\v205.dds", "data\\image\\v206.dds", "data\\image\\v207.dds",
};
static const char s_img_fmt[] = "data\\image\\%s.dds";   /* .rdata 0x533648 */

static IDirect3DBaseTexture9 *s_pic_tex[8];
gscr_obj_refs g_gscr_obj = { s_pic_tex };

/* PORT-DEBT(scr-obj-calls, stub, 0x4de640): an image's texture (0x4de640: the loader 0x4dccd0) is not loaded — the port's
 * own build shows the event pictures and the bound images without one */
static IDirect3DBaseTexture9 *no_tex(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c) { return 0; }
/* PORT-DEBT(scr-obj-calls, stub, 0x46fb10): the bosses' constructors / set-ups (0x46fb10 0x473180 0x476700 0x478fe0 0x47e8a0
 * 0x482bd0 0x48b0f0 / 0x472170 0x472c60 0x475930 0x478a70 0x47dd80 0x482310 0x487e70), the third boss's command 8 (0x475dc0)
 * and their command queue (0x48d520, through 0x495a50 …) are not ported — the port's own build makes no boss */
static void *no_boss(void *o) { return 0; }
static void no_boss3_8(void) {}
static void no_boss_cmd(void *o, const int32_t *d, uint32_t n, void *boss) {}
static void no_boss_cmd2(void *boss, const int32_t *d, uint32_t n) {}
gscr_obj_calls g_gscr_obj_calls = {
    fx_spawn, no_tex, no_tex, no_tex,
    { no_boss, no_boss, no_boss, no_boss, no_boss, no_boss, no_boss },
    { no_boss, no_boss, no_boss, no_boss, no_boss, no_boss, no_boss },
    no_boss3_8, no_boss_cmd, no_boss_cmd, { no_boss_cmd2, no_boss_cmd2, no_boss_cmd2, no_boss_cmd2, no_boss_cmd2 },
};

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f }, s_one3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537390 / 0x537380 */

/* the GoMesh's animation controller (+0x2E0) and its motion's index (+0x380) */
static inline ranim_ctl *mesh_anim(gxx_mesh *m) { return (ranim_ctl *)(void *)((uint8_t *)m + 0x2e0); }

/* FUN_00495b80 (stdcall, retn 8): the GoMesh named `name` (0x43eba0) collides while on */
void sm_collides(const char *name, int32_t on)
{
    gxx_mesh *m = mesh_find(name);
    if (m) m->collides = on != 0;
}

/* FUN_00495c20 (stdcall, retn 10h): the GoMesh's motion k — below its model's count (unsigned; none: nothing): +0x380 k, set
 * (0x4e8650: blend, offsets 0 / −1); at_end below 0: its key time to the motion's last key (count − 1, an int to a float;
 * 0x4e8610 clamps it) */
void sm_anim(const char *name, uint32_t k, int32_t at_end, int32_t blend)
{
    gxx_mesh *m = mesh_find(name);
    if (!m) return;
    const rmesh_ctx *c = (const rmesh_ctx *)(const void *)m->model;
    if (!c->nseqs || k >= c->nseqs) return;
    ranim_ctl *a = mesh_anim(m);
    AF(uint32_t, m, 0x380) = k;
    anim_set(a, (int32_t)k, blend, 0, 0xffffffffu);
    if (at_end >= 0) return;
    c = (const rmesh_ctx *)(const void *)m->model;
    if (!c || !c->nseqs) return;
    anim_seek(a, xf32((long double)(int32_t)(c->seqs[k].count - 1)));
}

/* FUN_00496590 (stdcall, retn 0Ch): effect id on the GoMesh's node `node` (0x48eda0; none: nothing) — at the origin
 * unrotated, unit scale (0x429a20: no side, no stats), its matrix (+0x160) the node's world, attach 1. EAX it (or 0) */
geffect *sm_node_fx(const char *name, const char *node, int32_t id)
{
    gxx_mesh *m = mesh_find(name);
    if (!m) return 0;
    const D3DMATRIX *w = mesh_node(m, node);                        /* gscr_xx.c (0x48eda0) */
    if (!w) return 0;
    float sc[3], rot[3], pos[3];
    memcpy(sc, s_one3, 12);
    memcpy(rot, s_zero3, 12);
    memcpy(pos, s_zero3, 12);
    geffect *fx = g_gscr_obj_calls.node_fx(id, pos, rot, sc, 0, 0, 0, 0.0f, 1.0f, 0, 0, -1);
    if (fx) {
        AF(const D3DMATRIX *, fx, 0x160) = w;
        fx->attach = 1;
    }
    return fx;
}

#endif
/* FUN_004e8610 / YSF_00525e80 (thiscall, retn 4): the key time t clamped into the motion's range (below first → first, above last → last;
 * fcomp each way: a NaN t stays) */
void anim_seek(ranim_ctl *c, float t)
{
    float v = t;
    if (c->first > v) v = xf32(c->first);
    if (c->last < v) v = xf32(c->last);
    c->t = xf32(v);
}

#ifndef DE_GAME_YSF
/* FUN_004978c0 (stdcall, retn 4): the picture fades out (+0x1C0 1) */
void sx_fade_out(const char *name)
{
    gxx *x = pic_find(name);
    if (x) AF(int32_t, x, 0x1c0) = 1;
}

/* FUN_00497960 (stdcall, retn 8): its four vertex colours (dwords) */
void sx_colors(const char *name, const uint32_t *rgba)
{
    rpicture *p = (rpicture *)(void *)pic_find(name);
    if (p) memcpy(p->color, rgba, 16);
}

/* FUN_004979c0 (stdcall, retn 8): its fade's speed (through fld / fstp) */
void sx_fade_speed(const char *name, float v)
{
    rpicture *p = (rpicture *)(void *)pic_find(name);
    if (p) p->fade_speed = xf32(v);
}

/* FUN_004979e0 (stdcall, retn 8): a picture `name` unless one shows — a GoXx from its pool (0x4a12e0) set up (0x4a3bf0) from
 * the 0x58-byte spec {at's two dwords, the name (strcpy), zeros} */
void sx_picture(const char *name, const float *at)
{
    if (pic_find(name)) return;
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = o ? xx_new(o) : 0;
    if (!x) return;
    struct { uint32_t at[2]; char name[0x50]; } spec;
    memset(&spec, 0, sizeof spec);
    memcpy(spec.at, at, 8);
    strcpy(spec.name, name);
    pic_setup((rpicture *)(void *)x, &spec);
}

/* FUN_004a3bf0 (thiscall, retn 4): sub 8 (the live count 0x5b8fc8 up); a heap copy of the spec's name (new[] 0x50, +0x204);
 * the spec's 0x58 bytes to +0x160 (the corner, the name); the fade's speed 1, the colours white; its texture
 * "data\image\<name>.dds" (0x4de640: the format kind by 0x4a17e0; a v20x picture (0x4a1870) format 0, else 2) — the names
 * v000 / v001 / v002 (v or V) load v005 / v006 / v007 instead (the kind still v00x's) — and with one the image's size (the
 * info's words +0x18 / +0x1A). EAX: the width, or 0 without a texture */
int32_t pic_setup(rpicture *p, const void *spec)
{
    gxx *x = (gxx *)(void *)p;
    x->sub = 8;
    g_fxnew.xx_live[8]++;
    char *nm = g_sys.new_arr(0x50);
    p->name = nm;
    strcpy(nm, (const char *)spec + 8);
    memcpy(&p->x, spec, 0x58);
    p->fade_speed = 1.0f;
    p->color[3] = p->color[2] = p->color[1] = p->color[0] = 0xffffffffu;
    char path[260];
    snprintf(path, sizeof path, s_img_fmt, p->file);
    const int32_t fmt = img_kind(path);
    const char *v = p->name;
    if ((v[0] == 'v' || v[0] == 'V') && v[1] == '0' && v[2] == '0') {
        if (v[3] == '0') snprintf(path, sizeof path, s_img_fmt, "v005");   /* .rdata 0x534ac0 */
        else if (v[3] == '1') snprintf(path, sizeof path, s_img_fmt, "v006");   /* 0x534ab8 */
        else if (v[3] == '2') snprintf(path, sizeof path, s_img_fmt, "v007");   /* 0x534ab0 */
    }
    uint8_t info[0x1c];
    memset(info, 0, sizeof info);
    const int32_t b = img_v2(path) != -1 ? 0 : 2;
    IDirect3DBaseTexture9 *t = g_gscr_obj_calls.pic_tex(path, fmt, 1, b, info, 1);
    p->tex = (IDirect3DTexture9 *)(void *)t;
    if (!t) return 0;
    uint16_t w, h;
    memcpy(&w, info + 0x18, 2);
    memcpy(&h, info + 0x1a, 2);
    p->w = w;
    p->h = h;
    return w;
}

/* FUN_004a17e0 (cdecl): the format kind of the image table's entry whose "data\image\<name>.dds" is path (crt_stricmp), else
 * 25 */
int32_t img_kind(const char *path)
{
    char buf[260];
    for (uint32_t i = 0; i < SCR_IMG_N; i++) {
        snprintf(buf, sizeof buf, s_img_fmt, scr_img[i].name);
        if (!crt_stricmp(buf, path)) return scr_img[i].fmt;
    }
    return 25;
}

/* FUN_004a1870 (cdecl): path's index among the v200..v207 pictures (crt_stricmp), else −1 */
int32_t img_v2(const char *path)
{
    for (int32_t i = 0; i < 8; i++)
        if (!crt_stricmp(scr_img_v2[i], path)) return i;
    return -1;
}

/* FUN_00495650 (stdcall, retn 4): "data\image\<name>.dds" bound to texture stage 0 — loaded (0x4de640: its format kind, 0x4a17e0;
 * a v20x picture once, kept in 0x5b8f80 — already loaded: nothing at all; else format 2 each time, nothing kept); SetTexture
 * unless the stage's cache holds it */
void img_bind(const char *name)
{
    char path[260];
    snprintf(path, sizeof path, s_img_fmt, name);
    const int32_t fmt = img_kind(path);
    const int32_t k = img_v2(path);
    IDirect3DBaseTexture9 *t;
    if (k == -1) {
        t = g_gscr_obj_calls.img_tex(path, fmt, 1, 2, 0, 1);
    } else {
        if (g_gscr_obj.pic_tex[k]) return;
        t = g_gscr_obj_calls.img_tex_v2(path, fmt, 1, 0, 0, 1);
        g_gscr_obj.pic_tex[k] = t;
    }
    if (g_rs->tex[0] == (uint32_t)(uintptr_t)t) return;
    g_rs->tex[0] = (uint32_t)(uintptr_t)t;
    IDirect3DDevice9_SetTexture(g_rd->dev, 0, t);
}

/* FUN_004958c0 (cdecl): a GoXx of sub 9 at `at` (three dwords) — from its pool (0x4a12e0), set up (0x4a18b0) with the flag
 * id == 200 */
void sx_sub9(int32_t id, const float *at)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    gxx *x = o ? xx_new(o) : 0;
    if (!x) return;
    uint32_t spec[4];
    memcpy(spec, at, 12);
    spec[3] = id == 200;
    xx_sub9_setup(x, spec);
}

#endif
/* FUN_004a18b0 / YSF_004ed060 (thiscall, retn 4): sub 9 (the live count 0x5b8fcc up); the spec's four dwords to +0x160; flag 0: +0x17C
 * 1.25, +0x180 0.125, +0x174 90, +0x188 1, +0x18C image texture 371, the four −1; flag 1: 0.85, 0.09, 112, 0.75, texture 482,
 * −96 (another flag: the spec's address — unreached); then +0x1C4 +0x1DC +0x1F8 +0x1FC 1 with the dwords +0x1F0 +0x1D4 +0x1B8
 * +0x19C; +0x170 the sub's live count & 3. EAX 9 */
#ifdef DE_GAME_YSF
#define S9_TEX0 427                       /* .data 0x594144 */
#define S9_TEX1 538                       /* .data 0x594300 */
#else
#define S9_TEX0 371                       /* .data 0x57862c */
#define S9_TEX1 482                       /* .data 0x5787e8 */
#endif
uint32_t xx_sub9_setup(gxx *x, const uint32_t *spec)
{
    x->sub = 9;
    g_fxnew.xx_live[9]++;
    memcpy((uint8_t *)x + 0x160, spec, 16);
    int32_t v;
    if (spec[3] == 0) {
        AF(float, x, 0x17c) = 1.25f;                                  /* .rdata 0x531084 */
        v = -1;
        AF(uint32_t, x, 0x18c) = (uint32_t)(uintptr_t)g_imgtex[S9_TEX0];
        AF(float, x, 0x180) = 0.125f;                                 /* .rdata 0x52d670 */
        AF(int32_t, x, 0x174) = 90;
        AF(float, x, 0x188) = 1.0f;
    } else if (spec[3] == 1) {
        AF(float, x, 0x17c) = 0x1.b33334p-1f;                         /* .rdata 0x53166c 0.85f */
        v = -96;
        AF(uint32_t, x, 0x18c) = (uint32_t)(uintptr_t)g_imgtex[S9_TEX1];
        AF(float, x, 0x180) = 0x1.70a3d8p-4f;                         /* .rdata 0x5313dc 0.09f */
        AF(int32_t, x, 0x174) = 112;
        AF(float, x, 0x188) = 0.75f;                                  /* .rdata 0x52dd54 */
    } else {
        v = (int32_t)(uintptr_t)spec;
    }
    AF(float, x, 0x1c4) = 1.0f;
    AF(int32_t, x, 0x1f0) = v;
    AF(float, x, 0x1dc) = 1.0f;
    AF(int32_t, x, 0x1d4) = v;
    AF(float, x, 0x1f8) = 1.0f;
    AF(int32_t, x, 0x1b8) = v;
    AF(float, x, 0x1fc) = 1.0f;
    AF(int32_t, x, 0x19c) = v;
    AF(uint32_t, x, 0x170) = g_fxnew.xx_live[x->sub] & 3u;
    return x->sub;
}

/* FUN_004a1f30 / YSF_004eede0 (thiscall): sub 23 (the live count 0x5b9004 up); the 82 wakes' cool-downs cleared; the ripples' alpha 160, 96
 * on the map "s_05\s_0551\" (0x440b30 — its record dereferenced unchecked, as retail). EAX the record */
const uint8_t *xx_wakes_setup(gxx *x)
{
    x->sub = 23;
    g_fxnew.xx_live[23]++;
    for (uint32_t i = 0; i < 82; i++) g_gxx.wakes[i].cool = 0;
    x->u.wakes.alpha = 160;
    const uint8_t *r = map_find("s_05\\s_0551\\", 1);   /* .rdata 0x530548; gscr_scene.c (0x440b30) */
    uint16_t m;
    memcpy(&m, r, 2);
    if ((int32_t)m == g_gload.visit->map) x->u.wakes.alpha = 96;
    return r;
}
#ifndef DE_GAME_YSF

/* the bosses by pool (GP_BOSS1 .. GP_BOSS8, no sixth) and the arena maps each answers to (.rdata 0x5337d0; 0x5337c0,
 * 0x5337b0; 0x530f24; 0x5337a0; 0x533790, 0x533780; 0x533770, 0x533760; 0x533750, 0x533740) */
static const struct { int pool; uint32_t size; const char *map[2]; } s_boss[7] = {
    { GP_BOSS1, 0x4f0, { "s_06\\s_0699\\", 0 } },
    { GP_BOSS2, 0x3f0, { "s_50\\s_5350\\", "s_50\\s_5399\\" } },
    { GP_BOSS3, 0x400, { "s_20\\s_2099\\", 0 } },
    { GP_BOSS4, 0xb20, { "s_55\\s_5599\\", 0 } },
    { GP_BOSS5, 0x3f0, { "s_46\\s_4699\\", "s_46\\s_4611\\" } },
    { GP_BOSS7, 0x850, { "s_70\\s_7199\\", "s_70\\s_7100\\" } },
    { GP_BOSS8, 0x30c0, { "s_75\\s_7599\\", "s_75\\s_7500\\" } },
};

/* FUN_004967a0 (stdcall, retn 8): a boss command (n the operands' dwords; d[0] the command, d[1..3] a point) for the boss of
 * the current map's arena (its directory by crt_stricmp, in the order above; another map: nothing). The third's command 8:
 * 0x475dc0 alone. Command 0: the boss — its pool's first live object, else a new one (the pool's alloc, its constructor,
 * then its set-up on the constructor's result) — placed at the point (dwords to +0x50). Another: the live boss (none:
 * nothing) takes it (the first's and second's queues 0x48d520 at +0x2D8 / +0x228, the rest through their wrappers) */
void sb_cmd(uint32_t n, const int32_t *d)
{
    const gscr_obj_calls *C = &g_gscr_obj_calls;
    const char *dir = (const char *)(*g_gmapload.maps + 0xe8 * g_gload.visit->map + 4);
    int k;
    for (k = 0; k < 7; k++)
        if (!crt_stricmp(dir, s_boss[k].map[0]) || (s_boss[k].map[1] && !crt_stricmp(dir, s_boss[k].map[1]))) break;
    if (k == 7) return;
    gpool *p = &g_gobj.pool[s_boss[k].pool];
    void *b = p->live[0];
    if (k == 2 && d[0] == 8) {
        C->boss3_8();
        return;
    }
    if (d[0] == 0) {
        if (!b) {
            void *o = pool_alloc(p, s_boss[k].size);
            b = o ? C->boss_new[k](o) : 0;
            C->boss_setup[k](b);
        }
        memcpy((uint8_t *)b + 0x50, &d[1], 12);
        return;
    }
    if (!b) return;
    if (k == 0) C->boss1_cmd((uint8_t *)b + 0x2d8, d, n, b);
    else if (k == 1) C->boss2_cmd((uint8_t *)b + 0x228, d, n, b);
    else C->boss_cmd[k - 2](b, d, n);
}

/* FUN_00496700 (cdecl; AL): the first live boss among the first, second, third, fifth and seventh (that order; the fourth
 * and eighth are not asked) is idle — its float (+0x30C / +0x25C / +0x270 / +0x29C; the seventh's 0x495b10) 0 (fldz; fcomp;
 * test ah, 44h: NaN not); none: 1 */
uint8_t sb_idle(void)
{
    static const struct { int pool; uint32_t off; } k[4] = {
        { GP_BOSS1, 0x30c }, { GP_BOSS2, 0x25c }, { GP_BOSS3, 0x270 }, { GP_BOSS5, 0x29c } };
    for (int i = 0; i < 4; i++) {
        const void *b = g_gobj.pool[k[i].pool].live[0];
        if (b) return AF(const float, b, k[i].off) == 0.0f;
    }
    const void *b7 = g_gobj.pool[GP_BOSS7].live[0];
    if (b7) return !boss7_moving(b7);
    return 1;
}

/* FUN_00495b10 (thiscall; AL): the seventh boss's +0x2DC not 0 (a NaN: 1) */
uint8_t boss7_moving(const void *b)
{
    return !(AF(const float, b, 0x2dc) == 0.0f);
}
#endif
