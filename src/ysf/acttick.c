/* ysf/acttick.c — see acttick.h. x87: each retail `fstp dword` forced (xf32). */
#include "ysf/acttick.h"
#include "ani.h"
#include "crandom.h"
#include "crt.h"
#include "gactdraw.h"
#include "gactnew.h"
#include "gai.h"
#include "gdata.h"
#include "geffect.h"
#include "gobj.h"
#include "gplstate.h"
#include "gsound.h"
#include "pstats.h"
#include "rani.h"
#include "rlocus.h"
#include <string.h>
#include "../retail_data.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
#define AF(T, a, off) (*(T *)(void *)((uint8_t *)(a) + (off)))
static inline gakind *kind_rec(int32_t k) { return (gakind *)(void *)(*g_gobj.actor_kinds + ((uint32_t)k << GAKIND_SHIFT)); }
yact_refs g_yact;

/* YSF_004b2720 (retn 4; Ys VI 0x48db50): GoEmotion's constructor */
gemotion *yemotion_ctor(void *o)
{
    const uint32_t n = ++*g_yact.emo_seq;
    gobase_init(o, 10, (n & 0xffffffu) | 0xa000000u);
    ((gobj *)o)->vt = g_yact.vt_emotion;
    memset((uint8_t *)o + 0x160, 0, 0x84);
    return o;
}

/* YSF_004312e0: pool_alloc over the balloons. YSF_004307c0 (retn 0Ch; Ys VI 0x449a00): every live balloon over the same owner sent into its fade-out, a new one over it */
gemotion *yemotion_new(gplayer *owner, int32_t kind, float height)
{
    const uint32_t n = g_gobj.pool[GP_EMOTION].n;
    void *const *live = g_gobj.pool[GP_EMOTION].live;
    for (uint32_t i = 0; i < n; i++) {
        if (AF(const gplayer *, live[i], 0x160) != owner) continue;
        const int32_t life = emotion_life[AF(int32_t, live[i], 0x164)];
        if ((int32_t)((uint32_t)AF(int32_t, live[i], 0x16c) - (uint32_t)life) < 0) AF(int32_t, live[i], 0x16c) = life;
    }
    void *o = pool_alloc(&g_gobj.pool[GP_EMOTION], 0);
    gemotion *e = o ? yemotion_ctor(o) : 0;
    if (e) {
        AF(float, e, 0x168) = xf32(height);
        AF(gplayer *, e, 0x160) = owner;
        AF(int32_t, e, 0x164) = kind;
    }
    return e;
}

/* YSF_004308f0 (ESI): the actor's first patrol point (none: NULL). With several it draws one other than the last (+0x5B4), then forgets it:
 * always the first (retail's) */
const float *yact_path_pick(gplayer *a)
{
    uint32_t n;
    memcpy(&n, a->wander.unk_4f4, 4);
    if (!n) return 0;
    if (n > 1)
        while (random_u15() % n == a->path_i) {}
    a->path_i = 0;
    return a->wander.box2;
}

/* YSF_00430b80 (ECX): held for a frame (a hit's stop) — its attack's count, its script's wait and the first weapon trail it owns, one more each */
void yact_hold(gplayer *a)
{
    if (a->hit_left) a->hit_left++;
    a->spr.wait++;
    const uint32_t n = g_gobj.pool[GP_LOCUS].n;
    void *const *live = g_gobj.pool[GP_LOCUS].live;
    for (uint32_t i = 0; i < n; i++)
        if (AF(const gplayer *, live[i], 0x160) == a) {
            AF(int32_t, live[i], 0x1c0)++;
            return;
        }
}

/* YSF_00430c50's switch: the sounds a kind needs loaded: retail's lists (.rdata 0x55baec..0x55bd9a), a kind's place in them */
YSF_TABLE(0x55baec, const uint16_t, s_lists, [343]) = {
    365, 364, 312, 303, 368, 366, 367, 303, 374, 301, 303, 0, 369, 377, 370, 303, 369, 370, 303, 0, 364, 375, 373, 372, 292, 303, 376, 0, 323, 378,
    379, 322, 303, 0, 382, 328, 381, 292, 303, 0, 383, 389, 291, 299, 303, 0, 383, 389, 384, 305, 303, 0, 387, 385, 386, 381, 305, 303, 388, 302,
    303, 0, 323, 321, 322, 303, 324, 302, 303, 0, 325, 307, 303, 0, 327, 326, 322, 303, 330, 328, 329, 292, 303, 0, 285, 331, 307, 303, 228, 229,
    230, 231, 232, 233, 228, 229, 230, 231, 232, 233, 234, 235, 236, 0, 281, 283, 396, 278, 285, 277, 395, 279, 284, 282, 280, 293, 303, 281, 113,
    114, 237, 238, 239, 240, 241, 242, 243, 244, 245, 0, 246, 247, 248, 0, 334, 366, 332, 333, 296, 0, 335, 336, 297, 0, 337, 291, 397, 299, 394,
    337, 299, 0, 338, 339, 307, 0, 341, 318, 336, 344, 309, 0, 345, 346, 306, 0, 288, 347, 333, 294, 348, 349, 293, 0, 350, 343, 298, 0, 334, 337,
    345, 296, 287, 316, 295, 0, 350, 317, 305, 0, 334, 319, 308, 0, 318, 307, 288, 320, 294, 0, 279, 291, 303, 0, 250, 251, 252, 253, 254, 255, 256,
    166, 391, 319, 306, 310, 303, 0, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 240, 139, 0, 268, 269, 285, 360, 355, 351, 402, 303, 271,
    297, 270, 337, 272, 273, 400, 305, 401, 303, 355, 306, 303, 0, 359, 306, 303, 0, 285, 310, 309, 303, 37, 42, 353, 354, 309, 303, 399, 307, 303,
    0, 358, 310, 303, 0, 342, 305, 303, 0, 352, 351, 360, 306, 303, 0, 402, 305, 303, 0, 352, 351, 306, 303, 378, 379, 305, 303, 268, 269, 314, 297,
    303, 0, 347, 295, 303, 0, 316, 306, 303, 0, 397, 398, 372, 307, 303, 0, 394, 337, 309, 303, 259, 277, 392, 390, 288, 391, 292, 303, 313, 310,
    303, 0, 348, 333, 119, 285, 373, 266, 316, 295, 303,
};
static const struct { uint8_t kind, n; uint16_t at; } s_preload[] = {
    { 14, 3, 182 }, { 15, 3, 186 }, { 16, 2, 194 }, { 17, 3, 190 }, { 18, 4, 62 }, { 19, 3, 66 }, { 20, 3, 70 }, { 21, 4, 74 }, { 22, 3, 196 },
    { 23, 5, 78 }, { 24, 4, 144 }, { 25, 3, 152 }, { 26, 3, 148 }, { 27, 3, 140 }, { 28, 5, 134 }, { 29, 3, 148 }, { 30, 4, 178 }, { 31, 4, 166 },
    { 32, 5, 156 }, { 33, 3, 170 }, { 34, 3, 250 }, { 35, 3, 254 }, { 36, 4, 258 }, { 37, 4, 264 }, { 38, 3, 268 }, { 39, 3, 272 }, { 40, 3, 276 },
    { 41, 5, 280 }, { 43, 5, 40 }, { 44, 6, 52 }, { 45, 5, 46 }, { 46, 4, 0 }, { 47, 4, 4 }, { 48, 5, 34 }, { 50, 5, 28 }, { 51, 3, 16 },
    { 52, 4, 4 }, { 53, 3, 58 }, { 54, 3, 286 }, { 55, 4, 246 }, { 56, 4, 290 }, { 57, 4, 294 }, { 58, 5, 298 }, { 59, 3, 304 }, { 60, 3, 308 },
    { 61, 3, 174 }, { 63, 5, 298 }, { 64, 1, 26 }, { 65, 3, 152 }, { 66, 3, 162 }, { 67, 4, 84 }, { 68, 3, 8 }, { 69, 3, 8 }, { 70, 3, 140 },
    { 71, 13, 204 }, { 72, 13, 204 }, { 73, 13, 204 }, { 74, 6, 88 }, { 75, 3, 130 }, { 78, 13, 218 }, { 79, 16, 104 }, { 80, 9, 120 },
    { 81, 14, 232 }, { 82, 9, 94 }, { 166, 4, 12 }, { 167, 6, 20 }, { 168, 5, 312 }, { 169, 3, 200 }, { 170, 4, 318 }, { 171, 8, 322 },
    { 172, 3, 330 }, { 174, 3, 16 }, { 175, 3, 330 }, { 176, 9, 334 },
};

static void load_ani(int32_t kind)
{
    const aso_file *f = aso_get(kind_rec(kind)->aso);
    ani_get(((const gmot_head *)(const void *)f->data)->ani);
}

/* YSF_00430c50 (EAX the kind; Ys VI 0x449050): the first of a kind loads its sounds (not loaded yet, effects on), kind 36 the archives of
 * 37 and 42 */
void yact_preload(int32_t kind)
{
    if ((int32_t)kind_rec(kind)->live > 1) return;
    for (uint32_t i = 0; i < sizeof s_preload / sizeof s_preload[0]; i++) {
        if (s_preload[i].kind != kind) continue;
        for (uint32_t j = 0; j < s_preload[i].n; j++) {
            const int32_t id = s_lists[s_preload[i].at + j];
            if (!((*g_gsound.effects)[id].flags & GS_FX_LOADED) && *g_gsound.play_effect) gs_effect_load(id);
        }
    }
    if (kind == 36) {
        load_ani(37);
        load_ani(42);
    }
}

/* YSF_00430bd0 (retn 4; Ys VI 0x449b20): a channel not yet made gets the actor's .aso and its quad; the kind's archive and its sounds */
void yact_anim_init(gplayer *a)
{
    const int32_t kind = a->kind;
    if (!a->spr.tab) {
        chan_init(&a->spr, a->aso);
        chan_quad(&a->spr, a->quad, 1.0f, 0xffffffffu, 0, 0, 1.0f);
    }
    load_ani(kind);
    yact_preload(a->kind);
}

/* the map's name is `s` (_stricmp on a copy of its record) */
static int map_is(const char *s)
{
    char rec[0xe8];
    memcpy(rec, *g_dl.maps + (uint32_t)*g_yact.map * 0xe8u, sizeof rec);
    return crt_stricmp(rec + 4, s) == 0;
}

/* YSF_0042d730 (stdcall 4, ECX aso, EDX kind; Ys VI 0x449d20): an actor of `kind`; one kind 0xA6 in 256 is a 0xAE. As Ys VI's but: companions noted
 * by kinds 0x57, 0x56, 0x81; the records 82 behind for kinds 0xA6..0xB0; every kind's own flags */
int32_t actor_init(gplayer *a, int32_t id, int32_t state, int32_t kind, int32_t aso, int32_t side)
{
    if (kind == 0xa6 && (random_u15() & 0xffu) == 0) {
        kind = 0xae;
        aso = 0xad;
    }
    a->kind = kind;
    AF(int32_t, a, 0x168) = id;
    a->state = state;
    a->aso = aso;
    kind_rec(kind)->live++;
    const gakind *k = kind_rec(kind);
    a->radius = xf32((long double)k->radius * 0x1.ccccccp-1);         /* .rdata 0x5639b8 (double)0.9f */
    a->unk_408 = xf32((long double)k->base + 0x1.333334p-4);           /* 0x5632c0 (double)0.075f */
    a->shadow_size = xf32(k->shadow);
    a->cull_r = xf32(k->cull_r);
    a->spr_scale = 1.0f;
    a->centre_h = xf32(k->centre_h);
    a->coll.r = xf32(k->coll_r);
    a->coll.h = xf32(k->coll_h);
    a->coll.cyl = k->coll_cyl;
    a->coll.id = AF(uint32_t, a, 0x14);
    a->alpha = 1.0f;
    a->alpha_to = 1.0f;
    a->coll.tag = 1;
    a->mode = 0x24541u;
    AF(uint8_t, a, 0x10d) = 0xff;                                      /* the stats' tint */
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
    a->contacts = (gcontact *)(void *)((uint8_t *)a + 0x60c);
    const float hp = xf32((long double)k->hp);
    a->stats.max_hp = hp;
    a->stats.hp = hp;
    a->stats.str = xf32((long double)k->hp * 0x1.2147aep+0);           /* 0x5639b0 (double)1.13f */
    a->stats.def = xf32((long double)k->hp * 0x1.3ae148p-1);           /* 0x5639a8 (double)0.615f */
    const int32_t lv = (int32_t)((uint32_t)k->hp - 15u) / 8 + 1;
    a->stats.level = lv;
    if ((uint32_t)lv > 60u) a->stats.level = 60;
    if (kind == 40) a->stats.hp = a->stats.max_hp = 1.0f;
    if (kind == 0x57) g_yact.players[1] = a;
    if (kind == 0x56) g_yact.players[2] = a;
    if (kind == 0x81) g_yact.players[3] = a;
    if (0.0f < k->hover) a->unk_46f = 1;
    a->speed = xf32(k->speed);
    const gai_rec *recs = *g_gai.recs;
    if ((kind >= 14 && kind <= 0x53) || (kind >= 0xa6 && kind <= 0xb0)) {
        uint32_t i = (uint32_t)kind - 14u;
        if (i > 0x53) i -= 0x52;
        a->speed = xf32((long double)recs[i].mv.walk * recs[i].mv.base);
        if (!(0.0f == recs[i].hv.off)) a->unk_46f = 1;                  /* test 44h jnp (NaN: set) */
    }
    a->unk_4d8 = xf32(k->hover);
    const float sp = xf32(k->speed);
    a->unk_4d0 = sp;
    a->speed = sp;
    a->knock_k = xf32(k->knock);
    a->jump_v = xf32(k->jump);
    a->d0 = 0xffffffffu;
    a->shadow_rgba = 0xffffffffu;
    a->atk_add = 0.0f;
    a->shadow_list = 3;
    a->unk_13c = 1.0f;
    a->turn_rate = 1.0f;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) a->world.m[i][j] = i == j ? 1.0f : 0.0f;
    a->unk_5bc = -1;
    a->unk_480 = 3;
    a->rebound = 0;
    a->on_ground = 1;
    a->unk_49c = 1.0f;
    a->print_foot = 2;
    const uint8_t wet = *g_map_z == 2;
    a->flags16c |= 0x10u;
    a->under = wet;
    a->wading = wet;
    const uint32_t n = ++*g_gai.atk_seq;
    a->atk_id = (n & 0xffffffu) | 0x1000000u;
    int jitter = (uint32_t)g_yact.busy[1] + (uint32_t)g_yact.busy[0] == 0 && side == 16;
    uint32_t f = a->flags16c | 0x100000u;
    switch (kind) {                                                    /* the bytes 0x42dfc8 by kind − 1 (≤ 0xAF), the targets 0x42df34 */
    case 1: f |= 0x80u; a->coll.flags &= ~0x80u; break;
    case 13: f |= 0x20000u; break;
    case 14: case 15: f = (f | 4u) ^ 0x100000u; break;
    case 16: case 20: f = (f | 0x400000u) ^ 0x100000u; break;
    case 17: case 44: f |= 4u; break;
    case 18: f |= 0x10200000u; break;
    case 19: case 53: f |= 0x2204040u; break;
    case 21: case 36: f |= 0x1200004u; break;
    case 22: f ^= 0x100000u; break;
    case 23: f |= 0x400040u; break;
    case 28: f |= 0xcu; break;
    case 34: f |= 0x100000cu; break;
    case 35: f |= 0x220004eu; break;
    case 37: case 42: f |= 0x10000004u; break;
    case 40: f |= 0x200040u; break;
    case 43: case 61: f |= 0x90000000u; break;
    case 46: if (map_is("s_02\\s_0200\\")) a->flags170 |= 1u; break;
    case 48: f |= 0x40u; a->flags170 |= 2u; break;
    case 49: f |= 0x500040u; break;
    case 56: f |= 0x1400000u; break;
    case 60: f |= 0x10000000u; break;
    case 62: case 71: case 72: case 73:
        f |= kind == 62 ? 0x4000000u : 0x80000u;
        if ((kind != 62 || g_ps->difficulty > 0) && g_ps->unk_1394) f |= 0x1000000u;   /* 0x42de52 jumps past the difficulty's test */
        break;
    case 64: a->coll.flags = 8; a->coll.mask = 0x2f; f |= 0x2a1c41u; break;
    case 69: case 166: case 174: f |= 0x20000000u; break;
    case 74: case 80: case 82: case 176: f = (f & ~0x10u) | 0x1080000u; break;
    case 75: case 76: case 77: f |= 0x308e040u; break;
    case 78: case 79:
        f |= kind == 78 ? 0x9080000u : 0x43080040u;
        if (kind == 79) a->coll.flags &= ~0x80u;
        a->spr_scale = 0x1.333334p+0f;                                 /* 0x563120 */
        a->shadow_size = xf32((long double)a->shadow_size * 0x1.333334p+0);   /* 0x563428 */
        break;
    case 81: f |= 0x1080000u; a->coll.flags &= ~0x80u; break;
    case 87:
        if (map_is("s_45\\s_4505\\")) {
            f |= 0x2000040u;
            for (int i = 0; i < 4; i++) AF(float, a, 0xf4 + 4 * i) = 1.0f;
            a->stats.hp = a->stats.max_hp = a->stats.str = a->stats.def = 999.0f;
        }
        a->unk_49c = 0x1.19999ap+0f;                                   /* 0x563438 */
        break;
    case 107: case 110: case 128: case 129: a->unk_49c = 0x1.19999ap-1f; break;   /* 0x5637d0 */
    case 123:
        a->flags170 |= 4u;
        a->state = 0x54;
        a->speed = xf32((long double)recs[80].mv.walk * recs[80].mv.base);
        if (!(0.0f == recs[80].hv.off)) a->unk_46f = 1;
        f |= 0x1090000u;
        a->coll.flags = 0x88;
        a->coll.mask = 0x2f;
        a->steps = 0;
        ++*g_gobj.counted;
        a->stats.hp = a->stats.max_hp = 10000.0f;
        a->stats.level = 60;
        a->stats.str = 285.0f;
        a->stats.def = 210.0f;
        break;
    case 126: a->steps = 1; break;
    case 146: case 147: case 148: case 149: case 150: case 151: case 152: case 153: f |= 0x10c01u; jitter = 1; break;
    case 171: f |= 0x80000u; break;
    default: break;
    }
    a->flags16c = f;
    if (!(f & 0x80u)) {
        yact_anim_init(a);
        if (jitter) a->spr.wait += (int32_t)(random_u15() & 7u);
    }
    return 0;
}

/* YSF_0042d620 (retn 4; Ys VI 0x448e20): GoActor's destructor */
void yactor_dtor(gplayer *a)
{
    ((gobj *)(void *)a)->vt = g_gactnew.vt_actor;
    chan_release(&a->spr);
    if (a == g_yact.players[0]) g_yact.players[0] = 0;
    if (a == *g_yact.subject) *g_yact.subject = 0;
    for (int i = 1; i < 4; i++)
        if (a == g_yact.players[i]) g_yact.players[i] = 0;
    chan_release(&a->spr);
    ((gobj *)(void *)a)->vt = g_fxnew.vt_base;
}

/* YSF_0042d600 (thiscall, retn 4; Ys VI 0x4498a0) */
gobj *yactor_delete(gobj *o, int32_t flags)
{
    yactor_dtor((gplayer *)(void *)o);
    if (flags & 1) pool_free(&g_gobj.pool[GP_ACTOR], o);
    return o;
}
