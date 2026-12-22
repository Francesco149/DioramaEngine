/* gactnew.c — GoActor's creation and placement. See gactnew.h. x87: each retail `fstp dword` forced (xf32), the float copies
 * retail moves through fld / fstp too (xf32), its dword moves as memcpy; compares decoded as retail branches (NaN noted).
 * Retail's fsin / fcos wrappers FUN_00434bd0 / FUN_00434be0 (rcursor.c) are inlined as x87_fsin / x87_fcos (gmath.h). Every
 * `new` is the pool's alloc + the constructor; retail's catch (the pool's free) cannot run. */
#include "gactnew.h"
#include "gmovie.h"
#include "crandom.h"
#include "crt.h"
#include "gactdraw.h"
#include "gai.h"
#include "gdamage.h"
#include "gdispatch.h"
#include "geffect.h"
#include "genemy_c.h"
#include "gmath.h"
#include "gobj.h"
#include "gplstate.h"
#include "gsound.h"
#include "gxxnew.h"
#include "pstats.h"
#include "rani.h"
#include "rmesh.h"
#include "rterror.h"
#include "sysapi.h"
#include "system.h"
#include <stdio.h>
#include <string.h>
#include "retail_data.h"
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define AF(T, a, off) (*(T *)((uint8_t *)(a) + (off)))   /* a GoActor field by its retail offset (gplayer names the rest) */
static inline gakind *kind_rec(int32_t k) { return (gakind *)(void *)(*g_gobj.actor_kinds + ((uint32_t)k << GAKIND_SHIFT)); }
#ifndef DE_GAME_YSF   /* Felghana: only the channel's, the .aso files' and the lookups' functions so far (the rest with its own areas) */

RETAIL_GLOBAL(0x530cbc, const uint16_t, act_preload_ids, [ACT_PRELOAD_N]) = {     /* .rdata 0x530cbc: 0x449050's effect / kind lists */
    27, 31, 41, 55, 193, 182, 187, 189, 164, 0, 36, 0, 176, 225, 201, 162, 164, 0, 51, 64, 65, 67,
    68, 69, 205, 206, 207, 0, 177, 0, 219, 0, 181, 0, 161, 160, 168, 0, 220, 226, 160, 222, 128, 129,
    133, 106, 135, 134, 131, 132, 130, 0, 190, 170, 220, 0, 27, 31, 41, 55, 193, 182, 187, 189, 164, 220,
    217, 219, 218, 172, 220, 0, 160, 170, 220, 0, 214, 216, 173, 220, 214, 215, 173, 220, 163, 166, 220, 0,
    88, 211, 177, 165, 220, 0, 219, 173, 220, 0, 221, 173, 220, 0, 227, 228, 223, 119, 181, 182, 218, 160,
    167, 220, 49, 0, 212, 210, 211, 172, 220, 0, 191, 174, 220, 0, 174, 220, 51, 64, 65, 67, 68, 69,
    205, 206, 207, 220, 160, 170, 220, 0, 204, 171, 220, 0, 56, 0, 160, 172, 220, 0, 224, 160, 182, 171,
    220, 0, 188, 160, 173, 220, 160, 175, 173, 220, 160, 167, 220, 0, 176, 203, 160, 165, 220, 0, 163, 160,
    166, 220, 211, 163, 166, 220, 202, 174, 220, 0, 38, 0, 170, 175, 167, 220, 36, 0, 176, 225, 201, 162,
    164, 220, 176, 166, 220, 0, 162, 167, 171, 220, 162, 171, 220, 0, 170, 220, 43, 42, 28, 61, 161, 168,
    220, 0, 35, 0, 196, 198, 199, 197, 164, 220, 198, 182, 166, 171, 220, 0, 195, 174, 220, 0, 194, 193,
    168, 220, 167, 220, 163, 192, 166, 220, 191, 174, 220, 0, 190, 160, 171, 0, 189, 165, 220, 0, 188, 186,
    187, 173, 220, 0, 185, 163, 160, 184, 169, 220, 162, 183, 171, 220, 223, 173, 220, 0, 162, 181, 182, 173,
    220, 0, 161, 160, 168, 4, 220, 0, 177, 167, 220, 0, 164, 220, 180, 179, 173, 220, 160, 178, 167, 220,
};
/* by kind 14..81 (0x449050's jump table): the effects to preload (index into the lists, count), the kinds whose archives load */
static const struct { uint16_t fx; uint8_t nfx; uint16_t kd; uint8_t nkd; } s_preload[68] = {
    { 304, 4, 0, 0 }, { 300, 4, 0, 0 }, { 298, 2, 0, 0 }, { 0, 0, 0, 0 }, { 294, 3, 0, 0 }, { 288, 5, 0, 0 },
    { 282, 5, 0, 0 }, { 278, 3, 0, 0 }, { 274, 4, 0, 0 }, { 268, 6, 0, 0 }, { 262, 5, 0, 0 }, { 258, 3, 0, 0 },
    { 254, 3, 0, 0 }, { 250, 3, 0, 0 }, { 246, 4, 0, 0 }, { 244, 2, 0, 0 }, { 240, 4, 0, 0 }, { 236, 3, 0, 0 },
    { 230, 5, 0, 0 }, { 224, 6, 222, 1 }, { 218, 3, 214, 4 }, { 212, 2, 0, 0 }, { 208, 3, 0, 0 }, { 204, 4, 0, 0 },
    { 200, 3, 0, 0 }, { 194, 6, 192, 1 }, { 188, 4, 186, 1 }, { 182, 3, 0, 0 }, { 178, 4, 0, 0 }, { 174, 4, 0, 0 },
    { 168, 5, 0, 0 }, { 164, 3, 0, 0 }, { 160, 4, 0, 0 }, { 156, 4, 0, 0 }, { 150, 5, 0, 0 }, { 146, 3, 144, 1 },
    { 140, 3, 0, 0 }, { 136, 3, 0, 0 }, { 132, 4, 126, 6 }, { 124, 2, 0, 0 }, { 0, 0, 0, 0 }, { 120, 3, 0, 0 },
    { 114, 5, 112, 1 }, { 102, 10, 0, 0 }, { 98, 3, 0, 0 }, { 94, 3, 0, 0 }, { 88, 5, 0, 0 }, { 84, 3, 0, 0 },
    { 80, 4, 0, 0 }, { 76, 4, 0, 0 }, { 72, 3, 0, 0 }, { 72, 3, 0, 0 }, { 66, 5, 0, 0 }, { 72, 3, 0, 0 },
    { 72, 3, 0, 0 }, { 72, 3, 0, 0 }, { 60, 6, 56, 4 }, { 52, 3, 0, 0 }, { 42, 9, 0, 0 }, { 40, 2, 0, 0 },
    { 38, 2, 0, 0 }, { 34, 3, 0, 0 }, { 32, 1, 0, 0 }, { 30, 1, 0, 0 }, { 28, 1, 0, 0 }, { 24, 3, 18, 6 },
    { 12, 5, 10, 1 }, { 4, 5, 0, 4 },
};
const char act_cast_adol[] = "CAST_ADOL";
#else
RETAIL_GLOBAL_PTRS(0x5573c0, const char *const, aso_names, [ASO_N]) = { 0 };   /* 0x58e880: retail's own */
#endif
#ifndef DE_GAME_YSF
const char *const aso_names[ASO_N] = {                /* .data 0x5573c0 */
    "c_000", "c_010", "c_020", "c_030", "c_040", "c_050", "m_000", "m_010", "m_020", "m_030", "m_040", "m_050", "c_101",
    "m_100", "m_110", "m_120", "m_130", "m_140", "m_150", "m_160", "m_170", "m_180", "m_190", "m_200", "m_210", "m_220",
    "m_230", "m_240", "m_250", "m_260", "m_270", "m_280", "m_290", "m_300", "m_310", "m_320", "m_330", "m_340", "m_350",
    "m_360", "m_370", "m_380", "m_390", "m_400", "m_410", "m_420", "m_430", "m_440", "m_450", "m_460", "m_470", "m_480",
    "m_490", "m_500", "m_510", "m_520", "m_530", "m_540", "m_550", "m_560", "m_570", "m_580", "m_590", "m_600", "m_610",
    "m_620", "m_630", "m_640", "m_650", "m_660", "m_670", "m_680", "m_690", "m_700", "m_710", "m_720", "m_730", "m_740",
    "m_750", "m_760", "m_770", "m_780", "m_790", "c_120", "c_130", "c_200", "c_210", "c_220", "c_230", "c_240", "c_250",
    "c_260", "c_270", "c_280", "c_290", "c_300", "c_310", "c_320", "c_330", "c_340", "c_350", "c_360", "c_370", "c_380",
    "c_390", "c_400", "c_410", "c_420", "c_430", "c_440", "c_450", "c_460", "c_470", "c_480", "c_490", "c_500", "c_510",
    "c_520", "c_530", "c_540", "c_550", "c_560", "c_570", "c_580", "c_590", "c_600", "c_610", "c_620", "c_630", "c_640",
    "c_650", "c_660", "c_670", "c_680", "c_690", "c_700", "c_710", "c_720", "c_730", "c_740", "c_750", "c_760", "c_770",
    "c_780", "c_790", "c_800", "c_810", "c_820", "c_830", "c_840", "c_850", "c_860", "c_870", "c_880", "c_890", "c_900",
    "c_910", "c_920", "c_930", "c_940", "c_950", "c_960", "c_970", "c_980", "c_990",
};

/* the port's own GoActor vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x4498a0; the
 * update 0x448f20 (gdispatch.c) */
static uint8_t vt_get10(gobj *o) { return ((const uint8_t *)o)[0x10]; }
static void vt_update(gobj *o) { actor_update(o); }
static const gobj_vt s_vt_actor = { vt_get10, actor_delete, vt_update };

static gplayer *s_player, *s_subject, *s_kind82, *s_kind83;
static int32_t s_visit_944, s_in_idx;
static ginput s_in[2];
gactnew_refs g_gactnew = { &s_vt_actor, &s_player, &s_subject, &s_kind82, &s_kind83, &s_visit_944, &rcursor_obj, &s_in_idx, s_in };
#endif

gactnew_ld_calls g_gactnew_ld_calls = { unpack_load, unpack_load };
#ifndef DE_GAME_YSF

gactnew_calls g_gactnew_calls = {
    actor_anim_init,
    chan_init, aso_get, ani_get, actor_preload,
    aso_get, ani_get,
    aso_get, ani_get,
    actor_init, enemy_stats, actor_init, enemy_stats,
    actor_init, cursor_turn, ps_update,
    cursor_set_pos,
    scene_file_load, scene_file_free, player_place, actor_init, enemy_stats, scene_file_free,
};

#else
gactnew_refs g_gactnew;
#endif
#ifdef DE_GAME_YSF
#define ACTOR_CHAN 0x8b0
#else
#define ACTOR_CHAN 0x870
#endif
/* FUN_00449c80 / YSF_0042d560: GoActor's constructor — GoBase class 1, id (++0x56ec80 & 0xFFFFFF) | 0x01000000; its vtable; +0x870..+0x977
 * (the channel; Felghana +0x8B0) and +0x160 up to it zero */
gplayer *actor_new(void *o)
{
    const uint32_t n = ++*g_gai.atk_seq;
    gobase_init(o, 1, (n & 0xffffffu) | 0x1000000u);
    ((gobj *)o)->vt = g_gactnew.vt_actor;
    memset((uint8_t *)o + ACTOR_CHAN, 0, 0x108);
    memset((uint8_t *)o + 0x160, 0, ACTOR_CHAN - 0x160);
    return o;
}

#ifdef DE_GAME_YSF
#define ACTOR_ID_FREE 177
#else
#define ACTOR_ID_FREE 166
#endif
/* FUN_0043ec30 / YSF_004255d0: a script id (+0x168) — want when no live actor holds it (and it is not 0), else the first from 166
 * (Felghana: 177) none holds (the pool's live list and count read once) */
int32_t actor_id(int32_t want)
{
    const uint32_t n = g_gobj.pool[GP_ACTOR].n;
    void *const *live = g_gobj.pool[GP_ACTOR].live;
    uint32_t i;
    if (want) {
        for (i = 0; i < n && AF(int32_t, live[i], 0x168) != want; i++) {}
        if (i == n) return want;
    }
    for (int32_t id = ACTOR_ID_FREE;; id++) {
        for (i = 0; i < n && AF(int32_t, live[i], 0x168) != id; i++) {}
        if (i == n) return id;
    }
}

/* FUN_00440ac0 / YSF_00425c40: the kind record named `name` (strcmp; the count 0x577cec and the table read once), or NULL */
const gakind *kind_find(const char *name)
{
    const uint32_t n = *g_gmapload.nkinds;
    const gakind *t = (const gakind *)(const void *)*g_gobj.actor_kinds;
    for (uint32_t i = 0; i < n; i++)
        if (!strcmp(name, t[i].name)) return kind_rec((int32_t)i);
    return 0;
}

/* FUN_00402390 / YSF_00402120: the channel's two textures released (their slots NULL) */
void chan_release(gchan *c)
{
    for (int i = 0; i < 2; i++)
        if (c->tex[i].tex) {
            IDirect3DTexture9_Release(c->tex[i].tex);
            c->tex[i].tex = NULL;
        }
}

/* FUN_004042c0 / YSF_00401f10: the channel from .aso aso — its textures released, +0x5C the .aso, its motion table (0x4020a0: the slot), the
 * motion ids (+0x78, +0x7C, +0x80) 2, the entry override off; motion 2 started (0x403b10), or, the table without it, motion
 * 0 (ids 0; neither: RuntimeError, line 41); the archive the table plays from (+0x60, 0x401cd0) sizes the textures (32-bit
 * or A4R4G4B4; a second one for paired frames): a failed one returns its status; else what they hold unknown (−1), their
 * rectangles their whole size, an upload due; 0 */
int32_t chan_init(gchan *c, int32_t aso)
{
#ifdef DE_GAME_YSF
#define CHAN_ASO aso_get
#define CHAN_ANI ani_get
#define CHAN_LINE 42
#else
#define CHAN_ASO g_gactnew_calls.chan_aso
#define CHAN_ANI g_gactnew_calls.chan_ani
#define CHAN_LINE 41
#endif
    chan_release(c);
    memcpy(c->unk_5c, &aso, 4);
    const gmot_tab *t = (const gmot_tab *)(const void *)CHAN_ASO(aso);
    c->tab = t;
    c->unk_80 = 2;
    c->unk_7c = 2;
    c->id = 2;
    c->ent_ovr = -1;
    c->frame_ovr = 0;
    /* (retail also tests the found entry's address for NULL: it cannot be, its id was just read) */
    int32_t id = 2, n = t->head->n, i;
    for (i = 0; i < n; i++)
        if (t->ents[i].id == 2) goto found;
    c->unk_80 = 0;
    c->unk_7c = 0;
    c->id = 0;
    id = 0;
    n = t->head->n;
    for (i = 0; i < n; i++)
        if (t->ents[i].id == 0) goto found;
    char msg[300];
    rt_format(msg, sizeof msg, (int32_t)0x80004005u, aso_names[aso], 0);   /* 0x4c3f70 (the name .data 0x5573c0) */
    rt_throw(CHAN_LINE, ".\\gfx\\ani_script.cpp", msg);
found:
    chan_motion(c, id, 0);
    const int32_t ani = c->tab->head->ani;
    c->ani = ani;
    const ani_file *f = CHAN_ANI(ani);
    const ani_hdr *h = (const ani_hdr *)(const void *)f->data;
    const uint32_t fmt = *g_ani.tex32 ? 21u : 26u;                    /* D3DFMT_A8R8G8B8 / D3DFMT_A4R4G4B4 */
    const int32_t w = h->tex_w, hh = h->tex_h;
    const float scale = xf32(h->scale);                               /* var_544 */
    HRESULT r = anitex_create(&c->tex[0], w, hh, fmt, scale);
    if (r < 0) return r;
    if (((const ani_hdr *)(const void *)f->data)->flags & 1) {
        r = anitex_create(&c->tex[1], w, hh, fmt, scale);
        if (r < 0) return r;
    }
    c->cur_frame = 0xffffffffu;
    c->cur_dir = 0xffffffffu;
    c->cur_ent = -1;
    c->cur_ani = -1;
    c->tex[0].rect[2] = c->tex[0].w;
    c->tex[0].rect[0] = 0;
    c->tex[0].rect[1] = 0;
    c->tex[1].rect[0] = 0;
    c->tex[1].rect[1] = 0;
    c->tex[1].rect[2] = c->tex[1].w;
    c->tex[0].rect[3] = c->tex[0].h;
    c->tex[1].rect[3] = c->tex[1].h;
    c->dirty = 1;
    return 0;
}

#ifndef DE_GAME_YSF
/* FUN_00443270: effect id loaded now (0x4431a0, a tail jmp) unless it is (flags bit 7) or effects are off (ini PlayEffect) */
void fx_preload(int32_t id)
{
    if (((const uint8_t *)&(*g_gsound.effects)[id].flags)[0] & 0x80) return;
    if (!*g_gsound.play_effect) return;
    gs_effect_load(id);
}

/* FUN_00449050: the first of a kind (its live count at most 1, signed) preloads, by kind 14..81, its effects (0x443270) and
 * the archives of the kinds it brings (.aso 0x4020a0, then its table's archive 0x401cd0) */
void actor_preload(int32_t kind)
{
    if ((int32_t)kind_rec(kind)->live > 1) return;
    const uint32_t k = (uint32_t)kind - 14u;
    if (k > 0x43u) return;
    for (uint32_t i = 0; i < s_preload[k].nfx; i++) fx_preload(act_preload_ids[s_preload[k].fx + i]);
    for (uint32_t i = 0; i < s_preload[k].nkd; i++) {
        const aso_file *f = g_gactnew_calls.pre_aso(kind_rec(act_preload_ids[s_preload[k].kd + i])->aso);
        g_gactnew_calls.pre_ani(((const gmot_head *)(const void *)f->data)->ani);
    }
}

/* FUN_00449b20: a channel not yet made gets the actor's .aso (+0x3A8, 0x4042c0) and its quad (0x4025b0: skew 1, white, no
 * added colour, tex 0, scale 1); the kind's .aso (its record's +0x68) and its table's archive loaded; the kind's preloads */
void actor_anim_init(gplayer *a)
{
    const gactnew_calls *C = &g_gactnew_calls;
    const gakind *k = kind_rec(a->kind);
    if (!a->spr.tab) {
        C->chan_init(&a->spr, AF(int32_t, a, 0x3a8));
        chan_quad(&a->spr, a->quad, 1.0f, 0xffffffffu, 0, 0, 1.0f);
    }
    const aso_file *f = C->anim_aso(k->aso);
    C->anim_ani(((const gmot_head *)(const void *)f->data)->ani);
    C->preload(a->kind);
}

/* FUN_004a7610 (thiscall, retn 4): GoXx sub 21 (0x5b8ffc counts them) behind spec {owner, arg, rgb}: at the owner's position;
 * n = 1, 2 when arg is 0; n blocks of 0x1F94 (new[], n × the size, −1 on overflow), each zeroed, its 72 segments i: 1.0 at
 * +0x20 / +0x3C / +0x58 / +0x74 with the colour (rgb, alpha (int)(40 − 39 · (i / 72)) truncated) after each, 1.0 at +0x48 /
 * +0x60 / +0x80 / +0x7C */
void xx_ribbon_setup(gxx *x, const uint32_t *spec)
{
    gxx_ribbon *s = (gxx_ribbon *)(void *)x->u.raw;
    x->sub = 21;
    ++g_fxnew.xx_live[21];
    s->owner = (gplayer *)(uintptr_t)spec[0];
    s->arg = (int32_t)spec[1];
    memcpy(x->pos, s->owner->pos, 12);
    s->n = 1;
    if (!s->arg) s->n = 2;
    const uint64_t sz = (uint64_t)s->n * 0x1f94u;
    s->block = g_sys.new_arr(sz >> 32 ? 0xffffffffu : (uint32_t)sz);
    for (uint32_t b = 0; b < s->n; b++) {
        memset(s->block + b * 0x1f94u, 0, 0x1f94);
        for (int32_t i = 0; i < 72; i++) {
            const float t = xf32((long double)i / 72.0);              /* .rdata 0x534c18 */
            const float v = xf32(40.0 - (long double)t * 39.0);       /* 0x52ece8, 0x534c20 */
            const int32_t al = (int32_t)v;                            /* fistp, rounding chop */
            const uint32_t rgba = ((uint32_t)al << 24) | (spec[2] & 0xffffffu);
            uint8_t *g = s->block + b * 0x1f94u + 0x70u * (uint32_t)i;
            static const float one = 1.0f;
            memcpy(g + 0x20, &one, 4);
            memcpy(g + 0x24, &rgba, 4);
            memcpy(g + 0x3c, &one, 4);
            memcpy(g + 0x40, &rgba, 4);
            memcpy(g + 0x58, &one, 4);
            memcpy(g + 0x5c, &rgba, 4);
            memcpy(g + 0x74, &one, 4);
            memcpy(g + 0x78, &rgba, 4);
            memcpy(g + 0x48, &one, 4);
            memcpy(g + 0x60, &one, 4);
            memcpy(g + 0x80, &one, 4);
            memcpy(g + 0x7c, &one, 4);
        }
    }
}

/* FUN_00449d20 (thiscall, retn 14h): an actor of kind `kind` (+0x164; its record's live count up) — +0x168 id, +0x160 state,
 * +0x3A8 the .aso; from the record: the radius (× 0.9), unk_408 (+ 0.075), the shadow, cull radius, centre, the volume (r, h,
 * cyl; id the actor's, tag 1), hover, speed, knock-back, jump; alpha 1, the render mode 0x24541, no tint. Side 2: the volume
 * 0x81 / 0x3C, footsteps; 4: flags16c bit 6, 0x84 / 0x3F; 16: 0x88 / 0x2F, no footsteps, counted (0x579bfc), bit 16. 10
 * contacts at +0x5D0; HP / max HP the record's +0x74, STR × 1.13, DEF × 0.615, level (hp − 15) / 8 + 1 (≤ 60, unsigned).
 * Kinds 82 / 83 noted (0x578a84 / 0x578a88). Kinds 14..83 take the enemy record's walk × speed — overwritten by the kind's
 * speed right after (only its hover's test, non-zero or NaN: no gravity, stays). The world matrix identity; an attack id;
 * wading / under when 0x579944 is 2; flags16c bits 4, 20, then by kind (the jump table 0x44a4e4). No bit 7: the sprite (0x449b20)
 * and, side 16 when not busy (or kinds 146..153), its script's wait + random 0..7. Maps s_2016 / s_2017: floor_kind 1 (EAX 0);
 * s_2098 / s_2099: 2 (EAX 2); else EAX the last compare */
int32_t actor_init(gplayer *a, int32_t id, int32_t state, int32_t kind, int32_t aso, int32_t side)
{
    AF(int32_t, a, 0x168) = id;
    a->kind = kind;
    AF(int32_t, a, 0x160) = state;
    AF(int32_t, a, 0x3a8) = aso;
    kind_rec(kind)->live++;
    const gakind *k = kind_rec(kind);
    a->radius = xf32((long double)k->radius * 0x1.ccccccp-1);       /* .rdata 0x530f80 (double)0.9f */
    a->unk_408 = xf32((long double)k->base + 0x1.333334p-4);         /* 0x530f78 (double)0.075f */
    a->shadow_size = xf32(k->shadow);
    a->cull_r = xf32(k->cull_r);
    a->spr_scale = 1.0f;
    a->centre_h = xf32(k->centre_h);
    a->coll.r = xf32(k->coll_r);
    a->coll.h = xf32(k->coll_h);
    a->coll.cyl = k->coll_cyl;
    a->alpha = 1.0f;
    a->coll.id = (uint32_t)a->id;
    a->alpha_to = 1.0f;
    a->coll.tag = 1;
    a->mode = 0x24541u;
    AF(uint8_t, a, 0x105) = 0xff;                                     /* the stats' tint byte */
    if (side == 2) {
        a->coll.flags = 0x81;
        a->coll.mask = 0x3c;
        a->steps = 1;
    } else if (side == 4) {
        a->flags16c |= 0x40u;
        a->coll.flags = 0x84;
        a->coll.mask = 0x3f;
    } else if (side == 16) {
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        ++*g_gobj.counted;
        a->flags16c |= 0x10000u;
    }
    a->ncontact = 10;
    a->contacts = (gcontact *)(void *)((uint8_t *)a + 0x5d0);
    const float hp = xf32((long double)k->hp);                       /* fild; fstp arg_0 */
    a->stats.max_hp = hp;
    a->stats.hp = hp;
    a->stats.str = xf32((long double)k->hp * 0x1.2147aep+0);         /* 0x530f70 (double)1.13f */
    a->stats.def = xf32((long double)k->hp * 0x1.3ae148p-1);         /* 0x530f68 (double)0.615f */
    const int32_t lv = (int32_t)((uint32_t)k->hp - 15u) / 8 + 1;      /* cdq; and 7; add; sar 3 */
    a->stats.level = lv;
    if ((uint32_t)lv > 60u) a->stats.level = 60;
    if (a->kind == 82) *g_gactnew.kind82 = a;
    if (a->kind == 83) *g_gactnew.kind83 = a;
    if (0.0f < k->hover) a->unk_46f = 1;                              /* fldz; fcom: test 5 jp (NaN: not) */
    a->speed = xf32(k->speed);
    const uint32_t kk = (uint32_t)a->kind;
    if (kk >= 14u && kk <= 83u) {
        const gai_rec *r = &(*g_gai.recs)[kk - 14u];
        a->speed = xf32((long double)r->mv.walk * r->mv.base);
        if (!(0.0f == r->hv.off)) a->unk_46f = 1;                     /* the fldz still in st: test 44h jnp (NaN: set) */
    }
    a->unk_4d8 = xf32(k->hover);
    const float sp = xf32(k->speed);                                  /* fstp arg_0 */
    a->unk_4d0 = sp;
    a->speed = sp;
    a->knock_k = xf32(k->knock);
    a->shadow_list = 3;
    a->jump_v = xf32(k->jump);
    a->d0 = 0xffffffffu;
    a->shadow_rgba = 0xffffffffu;
    a->atk_add = 0.0f;
    a->unk_13c = 1.0f;
    a->turn_rate = 1.0f;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) a->world.m[i][j] = i == j ? 1.0f : 0.0f;
    a->unk_480 = 3;
    a->rebound = 0;
    a->on_ground = 1;
    a->unk_5bc = -1;
    const uint8_t wet = *g_gactnew.visit_944 == 2;
    a->under = wet;
    a->wading = wet;
    const uint32_t n = ++*g_gai.atk_seq;
    AF(float, a, 0x468) = 1.0f;
    a->flags16c |= 0x10u;
    a->atk_id = (n & 0xffffffu) | 0x1000000u;
    uint32_t f = a->flags16c;
    a->print_foot = 2;
    uint8_t jitter = 0;
    if ((uint32_t)*g_gmapload.busy_b + (uint32_t)*g_gmapload.busy_a == 0 && side == 16) jitter = 1;
    f |= 0x100000u;
    a->flags16c = f;
    const int32_t diff = g_ps->difficulty, boss = *g_genemy_c.boss_on;   /* 0x579c2c, 0x579c5c (retail reads them in the cases;
                                                                         * nothing between writes them) */
    switch (a->kind) {                                                /* the jump table .text 0x44a4e4 by kind − 1 (≤ 0xA2) */
    case 1: a->flags16c = f | 0x80u; a->coll.flags &= ~0x80u; break;
    case 13: a->flags16c = f | 0x20000u; break;
    case 16: a->flags16c = f | 0x1400040u; a->spr_scale = 0.5f; break;   /* .rdata 0x52c64c */
    case 18: a->flags16c = f | 0x1200800u; break;
    case 19: case 75: a->flags16c = f | 4u; break;
    case 20: case 46: case 59: a->flags16c = f | 0x2204040u; a->wander.stand = 1; break;
    case 21: case 48: a->flags16c = f | 0x200000u; break;
    case 22: case 25: a->flags16c = f | 0x100u; break;
    case 23: a->flags16c = f | 0xc00000u; break;
    case 24: a->flags16c = (f ^ 0x100000u) | 0x400000u; break;
    case 30: case 82: case 83: a->flags16c = f | 0x400000u; break;
    case 26: case 71: if (diff > 0 && boss) a->flags16c = f | 0x1000000u; break;
    case 27: case 55: a->flags16c = f | 0x6200040u; break;
    case 28: case 42: case 43: case 61: a->flags16c = f | 0x1c0000cu; break;
    case 29: a->flags16c = f | 0x200u; break;
    case 31: a->flags16c = f | 0x4000000u; break;
    case 34: a->flags16c = f | 0x100000du; break;
    case 35: a->flags16c = f | 0x200802u; break;
    case 36: case 37:
        f |= a->kind == 36 ? 0x5200004u : 0x4000004u;
        a->flags16c = f;
        if (diff > 0 && boss) a->flags16c = f | 0x1000000u;
        break;
    case 38: a->flags16c = f | 0x120004eu; break;
    case 39: case 80: a->flags16c = f | 0x1000044u; break;
    case 40: a->flags16c = f | 0x200040u; break;
    case 41: a->flags16c = f | 0x4000040u; break;
    case 49: {
        a->flags16c = f | 0x400040u;
        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);            /* 0x403680 */
        gxx *x = o ? xx_new(o) : 0;
        if (x) {
            const uint32_t spec[3] = { (uint32_t)(uintptr_t)a, 0, 0xff1a00u };
            xx_ribbon_setup(x, spec);
        }
        break;
    }
    case 51: case 64: case 65: case 67: case 68: case 69: a->flags16c = f | 0x4200802u; break;
    case 52: case 79: case 70: case 81:
        f |= (a->kind == 52 || a->kind == 79) ? 0x2000042u : 0x40u;
        a->flags16c = f;
        if (diff > 0) a->flags16c = f | 0x1000000u;
        break;
    case 53: a->flags16c = f | 0x200u; a->shadow_list = 9; a->shadow_rgba = 0xffff9040u; break;
    case 57: a->flags16c = f | 0x1400000u; break;
    case 58: a->flags16c = f | 0x2201040u; break;
    case 66: a->shadow_list = 9; a->shadow_rgba = 0xffc080ffu; break;
    case 86: case 88: case 121: case 122: case 125: case 126: case 127: case 129: case 130: case 133: case 135: case 136:
    case 137: case 138: case 139:
        AF(float, a, 0x468) = 1.0f;
        a->print_foot = 0;
        break;
    case 90: case 128: case 131: case 134:
        a->print_foot = 0;
        AF(float, a, 0x468) = 0x1.19999ap-1f;                         /* .rdata 0x530f64 0.55f */
        break;
    case 117: AF(float, a, 0x468) = 0x1.19999ap-1f; break;
    case 123: case 124: case 132: a->print_foot = 0; AF(float, a, 0x468) = 0.75f; break;   /* 0x52dd54 */
    case 91: a->print_foot = 0; AF(float, a, 0x468) = 0x1.4cccccp+0f; break;              /* 0x52f81c 1.3f */
    case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153:
        a->flags16c = f | 0x10c01u;
        jitter = 1;
        break;
    case 163: AF(int32_t, a, 0x160) = 0x49; break;
    default: break;
    }
    if (!(a->flags16c & 0x80u)) {
        g_gactnew_calls.anim(a);
        if (jitter) a->spr.wait += (int32_t)(random_u15() & 7u);
    }
    const char *dir = (const char *)(*g_gmapload.maps + 0xe8 * g_gload.visit->map + 4);
    int32_t r = crt_stricmp(dir, "s_20\\s_2016\\");                    /* .rdata 0x530f54 */
    if (!r || !(r = crt_stricmp(dir, "s_20\\s_2017\\"))) {             /* 0x530f44 */
        a->floor_kind = 1;
        return r;
    }
    if (!crt_stricmp(dir, "s_20\\s_2098\\") || !(r = crt_stricmp(dir, "s_20\\s_2099\\"))) {   /* 0x530f34, 0x530f24 */
        a->floor_kind = 2;
        return 2;
    }
    return r;
}

/* FUN_00453e80 (thiscall, retn 14h): a child of kind `kind` (the pool's slot constructed; full: NULL) — its id (0x43ec30: the
 * kind as the wish), the kind's init, placed at the parent's position + (dx, dy, dz) along its heading, the enemy stats (record
 * kind − 14, level); the parent's wander (stand, the box's x / z bounds); the AI state cleared: state 4 (riding), the parent */
gplayer *actor_spawn_child(gplayer *parent, int32_t kind, float dx, float dy, float dz, uint32_t level)
{
    const gactnew_calls *C = &g_gactnew_calls;
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);             /* 0x43d5f0 */
    gplayer *c = o ? actor_new(o) : 0;
    if (!c) return 0;
    const gakind *k = kind_rec(kind);
    const int32_t state = k->state, aso = k->aso;
    const int32_t id = actor_id(kind);
    C->child_init(c, id, state, k->kind, aso, k->side);
    float p[3];
    p[0] = xf32((long double)parent->pos[0] + dx);
    p[1] = xf32((long double)parent->pos[1] + dy);
    p[2] = xf32((long double)parent->pos[2] + dz);
    actor_place(c, p, xf32(parent->heading));
    C->child_stats(c, (uint32_t)(k->kind - 14), level);
    memcpy(&c->wander.stand, &parent->wander.stand, 4);
    c->wander.box[2] = xf32(parent->wander.box[2]);
    c->wander.box[0] = xf32(parent->wander.box[0]);
    c->wander.box[3] = xf32(parent->wander.box[3]);
    c->wander.box[5] = xf32(parent->wander.box[5]);
    memset(&c->ai, 0, sizeof c->ai);
    c->ai.parent = parent;
    c->ai.state = 4;
    return c;
}

/* FUN_00453bf0 (cdecl): an actor of kind `kind` (its id 0x43ec30 before the slot) placed at (x, y, z) (dwords) facing deg
 * (0x446eb0), the enemy stats; the wander box min x 3, min z −3, max x −3, max z 3 (as retail stores them), not standing; the
 * AI state cleared (no parent; +0x79C 1, state 0) */
gplayer *actor_spawn(int32_t kind, uint32_t x, uint32_t y, uint32_t z, int32_t deg, uint32_t level)
{
    const gactnew_calls *C = &g_gactnew_calls;
    const gakind *k = kind_rec(kind);
    const int32_t state = k->state, aso = k->aso;
    const int32_t id = actor_id(kind);
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);
    gplayer *a = o ? actor_new(o) : 0;
    if (!a) return 0;
    C->spawn_init(a, id, state, k->kind, aso, k->side);
    float p[3];
    memcpy(&p[0], &x, 4);
    memcpy(&p[1], &y, 4);
    memcpy(&p[2], &z, 4);
    actor_place(a, p, ang_from_deg(deg));
    C->spawn_stats(a, (uint32_t)(k->kind - 14), level);
    a->wander.box[2] = -3.0f;                                         /* .rdata 0x53129c */
    a->wander.box[0] = 3.0f;                                          /* 0x531298 */
    a->wander.box[5] = 3.0f;
    a->wander.stand = 0;
    a->wander.box[3] = -3.0f;
    a->ai.parent = 0;
    memset(&a->ai, 0, sizeof a->ai);
    a->ai.unk_79c = 1;
    a->ai.state = 0;
    return a;
}

/* FUN_00434c40 (thiscall, retn 4): the cursor's angles (+0x34, +0x38) the yaw, the mouse put 96 pixels from (320, 216) along
 * −yaw (truncated; 0x4d3c40: the input slots and SetCursorPos) and kept in m[] */
void cursor_turn(rcursor *o, float yaw)
{
    o->angle = xf32(yaw);
    o->angle_scr = xf32(yaw);
    const float na = xf32(-(long double)yaw);                         /* fchs; fstp arg_0 */
    const int32_t y = crt_ftol(x87_fsin(na) * 96.0 + 216.0);          /* .rdata 0x52fd88, 0x52fd80 */
    const int32_t x = crt_ftol(x87_fcos(na) * 96.0 + 320.0);          /* 0x52fd78 */
    g_gactnew_calls.cursor_set(x, y, 0, 0);
    o->m[0] = xf32((long double)x);
    o->m[1] = xf32((long double)y);
}

/* FUN_0043f4a0 (cdecl): the player (the pool's slot; full: nothing) — id 13 unless held (0x43ec30 inlined), the kind
 * "CAST_ADOL" (0x440ac0; retail reads a missing one's NULL), placed at pos facing yaw — or, with a visit mode, at the visit's
 * spawn and yaw; the cursor turned to the yaw (0x434c40); the stick's angle more than 4π/7 off it (|0x4e5b90| as a float; test
 * 41h jnz: NaN not): +0x5B9 set; pstate dirty |= 0x75; the player and the camera's subject; the stats update, the HUD's HP */
void player_place(const float *pos, float yaw)
{
    const gactnew_calls *C = &g_gactnew_calls;
    void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);
    gplayer *a = o ? actor_new(o) : 0;
    if (!a) return;
    float p[3];
    memcpy(p, pos, 12);
    const int32_t id = actor_id(13);
    const gakind *k = kind_find(act_cast_adol);
    C->pl_init(a, id, k->state, k->kind, k->aso, k->side);
    const gvisit *v = g_gload.visit;
    if (v->mode[0]) {
        yaw = xf32(v->spawn_yaw);
        memcpy(p, v->spawn, 12);
    }
    actor_place(a, p, xf32(yaw));
    C->pl_cursor(g_gactnew.cursor, xf32(yaw));
    const ginput *in = &g_gactnew.in_slots[*g_gactnew.in_idx];
    const float d = xf32(__builtin_fabsl(ang_delta(in->angle, yaw)));   /* var_1C */
    if (d > 0x1.cb91f4p+0) AF(uint8_t, a, 0x5b9) = 1;                    /* .rdata 0x5304a8 (double)(float)(4π/7) */
    g_ps->dirty |= 0x75u;
    *g_gactnew.player = a;
    *g_gactnew.subject = a;
    C->pl_stats();
    hp_hud();
}

#endif
/* FUN_00448fb0 / YSF_00430890 (thiscall, retn 0Ch): the patrol points (+0x51C, at most 8; their count +0x4F4), extra appended while fewer
 * than 7 */
#ifdef DE_GAME_YSF
#define PATH_N 0x52c
#else
#define PATH_N 0x4f4
#endif
void actor_path_set(gplayer *a, const float *pts, uint32_t n, const float *extra)
{
    const uint32_t k = n < 8u ? n : 8u;
    AF(uint32_t, a, PATH_N) = k;
    if (k) memcpy((uint8_t *)a + PATH_N + 0x28, pts, 12 * k);
    if (extra && AF(uint32_t, a, PATH_N) < 7u) {
        memcpy((uint8_t *)a + PATH_N + 0x28 + 12 * AF(uint32_t, a, PATH_N), extra, 12);
        AF(uint32_t, a, PATH_N)++;
    }
}
#ifndef DE_GAME_YSF

/* FUN_0044b650 (thiscall, retn 4): a patrol point — none: NULL; more than one: draws (the inlined generator's top 15 bits)
 * until one modulo the count differs from the last (+0x57C), but retail discards it: always the first point; with cull and
 * that point's cull sphere outside the view (0x427720): NULL; else +0x57C 0 and the first point */
const float *actor_path_pick(gplayer *a, uint8_t cull)
{
    if (!AF(uint32_t, a, 0x4f4)) return 0;
    if (AF(uint32_t, a, 0x4f4) > 1u) {
        uint32_t r;
        do r = crandom_next(g_crandom) >> 17;
        while (r % AF(uint32_t, a, 0x4f4) == AF(uint8_t, a, 0x57c));
    }
    const float *p = (const float *)(const void *)((uint8_t *)a + 0x51c);
    if (cull && rs_frustum_sphere(p, xf32(a->cull_r))) return 0;
    AF(uint8_t, a, 0x57c) = 0;
    return p;
}

/* FUN_0043d210 (ECX u, EDX hdr; cdecl, 5): a scene file unpacked (0x4c1f00 on u) — absent: NULL with missing_ok, else
 * RuntimeError (line 585, 0x80FF0009); its 16-byte header into hdr: magic (591, 0x80FF0001), version (594, 0x80FF0003),
 * record size (597, 0x80FF0002) checked; the records after it */
void *scene_file_load(unpack_buf *u, uint32_t *hdr, const char *name, uint32_t magic, uint32_t ver, uint32_t size,
                      int32_t missing_ok)
{
    const uint32_t *p = g_gactnew_ld_calls.sf_unpack(u, name);   /* 0x43d232 */
    int line = 0;
    uint32_t code = 0;
    if (!p) {
        if ((uint8_t)missing_ok) return 0;
        line = 585, code = 0x80ff0009u;
    } else {
        memcpy(hdr, p, 16);
        if (hdr[0] != magic) line = 591, code = 0x80ff0001u;
        else if (hdr[1] != ver) line = 594, code = 0x80ff0003u;
        else if (hdr[2] != size) line = 597, code = 0x80ff0002u;
        else return (void *)(uintptr_t)(p + 4);
    }
    char msg[300];
    rt_format(msg, sizeof msg, (int32_t)code, name, 0);              /* 0x4c3f70 */
    rt_throw(line, ".\\game\\g_scene.cpp", msg);
}

#endif
/* FUN_004c1de0 (thiscall): the handle's scratch block given back (0x4cf920) */
void scene_file_free(unpack_buf *u) { scratch_give(u->data); }

/* FUN_004017b0 / YSF_00401560 (thiscall, retn 4): an .aso file — the old data freed (delete[]); "<path>.z" unpacked (0x4c1f00; absent:
 * 0x80FF0009) and copied out (new[] of its size; the scratch block given back, 0x4c1de0); its version (+4, a word) not 0x10:
 * 0x80FF0003 (the copy kept); else the entries (+8: data + 16) and the scripts after them (+0xC: + 20 × the count at +8); the
 * handle released again; 0 */
int32_t aso_open(aso_file *f, const char *path)
{
    if (f->data) {
        g_sys.delete_arr(f->data);
        f->data = 0;
    }
    char name[260];
    path_z(name, path);
    unpack_buf u = { 0, 0 };
    const void *p = g_gactnew_ld_calls.ao_unpack(&u, name);   /* 0x40182e */
    if (!p) {
        scene_file_free(&u);
        return (int32_t)0x80ff0009u;
    }
    f->data = g_sys.new_arr(u.size);
    memcpy(f->data, p, u.size);
    scene_file_free(&u);
    uint16_t ver;
    memcpy(&ver, f->data + 4, 2);
    if (ver != 0x10) {
        scene_file_free(&u);
        return (int32_t)0x80ff0003u;
    }
    uint32_t n;
    memcpy(&n, f->data + 8, 4);
    f->unk_8[0] = (uint32_t)(uintptr_t)(f->data + 16);
    f->unk_8[1] = (uint32_t)(uintptr_t)(f->data + 16 + 20 * n);
    scene_file_free(&u);
    return 0;
}

/* FUN_00401e90 / YSF_00401500 (thiscall, retn 4): .aso k — its id, "data\ani\<name>.aso" (.rdata 0x52be54; the names .data 0x5573c0) opened */
int32_t aso_load(aso_file *f, int32_t k)
{
    char path[260];
    f->id = k;
    snprintf(path, sizeof path, "data\\ani\\%s.aso", aso_names[k]);
    return aso_open(f, path);
}
#ifndef DE_GAME_YSF

/* FUN_0043f670 (cdecl): the map's "data\map\<dir><name>.sct.z" placements (0x43d210: "SCT", version 0, 0x2B0-byte records;
 * absent: none) copied out (new[]; the scratch block given back) — each record of a known kind: its id (0: 0x43ec30), its
 * yaw (0x446eb0); kind 13: the player's placement (0x43f4a0); else only when its +0x184 truncates to the visit's spawn_arg:
 * an actor (the pool's slot; retail never checks it: a full pool faults in 0x448fb0) with the record's patrol points and its
 * position appended (0x448fb0), placed at the first point (0x44b650) after the kind's init, the enemy stats (level 0) when
 * its volume has bit 3, its wander from the record. The copy freed (delete[]), the handle released again; 0 */
int32_t map_place(const char *name)
{
    const gactnew_calls *C = &g_gactnew_calls;
    const gvisit *v = g_gload.visit;
    char path[260];
    snprintf(path, sizeof path, "data\\map\\%s%s%s.z", (const char *)(*g_gmapload.maps + 0xe8 * v->map + 4), name, ".sct");   /* .rdata
                                          * 0x530478, 0x5304bc */
    unpack_buf u = { 0, 0 };
    uint32_t hdr[4];
    const uint8_t *src = C->sct_load(&u, hdr, path, 0x544353u, 0, 0x2b0, 1);   /* "SCT" */
    if (src) {
        const uint32_t n = hdr[3];
        const uint64_t sz = (uint64_t)n * 0x2b0u;
        uint8_t *blk = g_sys.new_arr(sz >> 32 ? 0xffffffffu : (uint32_t)sz);
        memcpy(blk, src, n * 0x2b0u);
        C->sct_free(&u);
        for (uint32_t i = 0; i < n; i++) {
            const gact_sct *r = (const gact_sct *)(const void *)(blk + 0x2b0u * i);
            const gakind *k = kind_find(r->name);
            if (!k) continue;
            int32_t id = r->id;
            if (!id) id = actor_id(k->kind);
            const float yaw = xf32(ang_from_deg(r->angle));          /* var_13C */
            float p[3];
            memcpy(p, r->pos, 12);
            if (k->kind == 13) {
                C->map_player(p, yaw);
                continue;
            }
            if (v->spawn_arg != crt_ftol(r->when)) continue;
            void *o = pool_alloc(&g_gobj.pool[GP_ACTOR], 0x980);
            gplayer *a = o ? actor_new(o) : 0;
            actor_path_set(a, &r->pts[0][0], r->npts, p);
            const float *pp = actor_path_pick(a, 0);
            if (pp) memcpy(p, pp, 12);
            C->map_init(a, id, k->state, k->kind, k->aso, k->side);
            actor_place(a, p, yaw);
            if (a->coll.flags & 8u) C->map_stats(a, (uint32_t)(k->kind - 14), 0);
            a->wander.stand = r->stand != 0;
            a->wander.box[2] = xf32((long double)r->box[0]);
            a->wander.box[0] = xf32((long double)r->box[1]);
            a->wander.box[3] = xf32((long double)r->box[2]);
            a->wander.box[5] = xf32((long double)r->box[3]);
        }
        if (blk) g_sys.delete_arr(blk);
    }
    C->sct_free2(&u);
    return 0;
}

/* FUN_00448e20 (thiscall): GoActor's destructor — its vtable; the channel's textures released (0x402390); the player, the
 * camera's subject, the kind 82 / 83 slots let go of it; the channel's member destructor (0x402390 again); GoBase's vtable */
void actor_dtor(gplayer *a)
{
    ((gobj *)(void *)a)->vt = g_gactnew.vt_actor;
    chan_release(&a->spr);
    if (a == *g_gactnew.player) *g_gactnew.player = 0;
    if (a == *g_gactnew.subject) *g_gactnew.subject = 0;
    if (a == *g_gactnew.kind82) *g_gactnew.kind82 = 0;
    if (a == *g_gactnew.kind83) *g_gactnew.kind83 = 0;
    chan_release(&a->spr);
    ((gobj *)(void *)a)->vt = g_fxnew.vt_base;
}

/* FUN_004498a0 (thiscall, retn 4): the destructor; flags bit 0 frees the slot to the actor pool (0x43d6e0); EAX o */
gobj *actor_delete(gobj *o, int32_t flags)
{
    actor_dtor((gplayer *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_ACTOR], o);
    return o;
}
#endif
