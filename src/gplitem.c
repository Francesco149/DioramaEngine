/* gplitem.c — the player's statuses, items and end. See gplitem.h. x87: each retail `fstp dword` forced (xf32), the float
 * copies retail moves through fld / fstp too; compares decoded as retail branches (NaN noted); float → int through
 * __ftol2_sse (crt_ftol). Every `new` is the pool's alloc + the constructor; retail's catches (the pools' frees 0x42ec90 /
 * 0x403a60 / 0x436470) cannot run: the constructors cannot throw here (as gxxnew.c's). */
#include "gplitem.h"
#include <string.h>
#include "crt.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_d.h"
#include "gload.h"
#include "gmotion.h"
#include "gobj.h"
#include "gpopup.h"
#include "gsound.h"
#include "gwnddialognew.h"
#include "gxxnew.h"
#include "pstats.h"
#include "rhud.h"

static gplayer *s_players[3];
static uint32_t s_status, s_rv_guard, s_it_guard, s_ta_now, s_ta_split, s_banners;
static int32_t s_status_t[4], s_spring, s_ta_on, s_map, s_title_map;
static float s_rv_at[3], s_it_at[3];
static uint8_t s_no_exit, s_fade_bgm;
static rflash s_flash;
gplitem_refs g_gplitem = { s_players, &s_status, s_status_t, &s_spring, s_rv_at, &s_rv_guard, s_it_at, &s_it_guard, &s_no_exit,
                           &s_flash, &s_ta_on, &s_map, &s_title_map, &s_ta_now, &s_ta_split, &s_fade_bgm, &s_banners, game_retry,
                           game_title };

/* PORT-DEBT(plitem-calls, stub, 0x4de640): the banner's image texture (0x4de640: the loader 0x4dccd0, its D3D texture) is not
 * loaded — the port's own build draws the game over's banner without one */
static uint32_t no_tex(const char *path, int32_t fmt, int32_t a, int32_t b, void *info, int32_t c) { return 0; }
gplitem_calls g_gplitem_calls = { fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, fx_spawn, boost_add, dmg_number, dmg_number,
                                  ps_update, banner_setup, dialog_layout, bgm_play, no_tex };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

static const float s_zero3[3] = { 0.0f, 0.0f, 0.0f }, s_one3[3] = { 1.0f, 1.0f, 1.0f };   /* .rdata 0x537390 / 0x537380 */

enum { ACC_REVIVE = 45 };                 /* the accessory the revival uses up (its count 0x579b7c, its flag 0x1000) */

/* the equipment's effect flags: the equip block's dword +0x3C (0x579a0c; pstats.h pequip_fx.flags) */
static inline uint32_t *eq_flags(void) { return &((pequip_fx *)&g_ps->equip)->flags; }

/* FUN_0044f620 (cdecl): statuses inflicted on the player — none while it stands in a spring (0x579ce8) or without one. The
 * equipment's flags (0x579a0c's low byte) ward: 0x44 poison (1), 0x60 status 8, 0x50 0x10, 0x48 0x20. Each bit left (1, 8,
 * 0x10, 0x20 in turn): its timer (2400, 300, 600, 9999 frames); unless the statuses share any bit with the mask (quirk: the
 * whole mask tested, not the bit) or its aura is up — its aura (effects 137, 140, 138, 139 at the origin, still, unit scale,
 * the player's `under`, attached to its matrix: mode 2) and its sound at the player (82..85). Then the statuses |= the mask */
void status_add(int32_t bits)
{
    static const struct { uint32_t bit; int32_t t, fx, se; } k[4] = {
        { 1, 2400, 0x89, 0x52 }, { 8, 300, 0x8c, 0x53 }, { 0x10, 600, 0x8a, 0x54 }, { 0x20, 9999, 0x8b, 0x55 } };
    const gplitem_refs *R = &g_gplitem;
    pli_fx_fn *const fx_at[4] = { g_gplitem_calls.st_fx1, g_gplitem_calls.st_fx8, g_gplitem_calls.st_fx10, g_gplitem_calls.st_fx20 };
    if (*R->spring) return;
    gplayer *p = R->players[0];
    if (!p) return;
    uint32_t m = (uint32_t)bits;
    const uint8_t f = (uint8_t)*eq_flags();
    if ((f & 0x44) && (m & 1)) m ^= 1;
    if ((f & 0x60) && (m & 8)) m ^= 8;
    if ((f & 0x50) && (m & 0x10)) m ^= 0x10;
    if ((f & 0x48) && (m & 0x20)) m ^= 0x20;
    for (int i = 0; i < 4; i++) {
        if (!(m & k[i].bit)) continue;
        R->status_t[i] = k[i].t;
        if ((*R->status & m) || p->aura[i]) continue;
        float at[3], v[3], sc[3];
        memcpy(at, s_zero3, 12); memcpy(v, s_zero3, 12); memcpy(sc, s_one3, 12);
        void *fx = fx_at[i](k[i].fx, at, v, sc, p->under, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        p->aura[i] = fx;
        if (fx) {
            float a[3], r[3], s[3];
            memcpy(a, s_zero3, 12); memcpy(r, s_zero3, 12); memcpy(s, s_one3, 12);
            fx_attach(fx, p->rot, a, r, s, 2);
        }
        gs_play_at(k[i].se, p->pos);
    }
    *R->status |= m;
}

/* FUN_0044e990 (cdecl): statuses' timers zeroed — 0: poison's; 1: 8's, 0x10's, 0x20's; else all four */
void status_cure(int32_t k)
{
    int32_t *t = g_gplitem.status_t;
    if (k != 0) {
        t[1] = 0;
        t[2] = 0;
        t[3] = 0;
        if (k == 1) return;
    }
    t[0] = 0;
}

/* FUN_0044ef90 (cdecl): the dying player revived — only with the equipment's flag 0x1000 (accessory 45 worn): the white
 * flash (0x402320: 255 → 0, 0.05 a step, held 10), the flag off, accessory 45's count − 1, effect 251 at the static point
 * (0, −1, 0) (still, unit scale, `under` 0) attached to the player's matrix (mode 2), no hit for 16, every worn slot holding 45
 * emptied (−1; the slots 0..nacc − 1, signed), HP + max HP (0x46c7a0), the HUD's HP, pstate dirty |= 4; AL 1. Else AL 0 */
uint8_t pl_revive(void)
{
    const gplitem_refs *R = &g_gplitem;
    gplayer *p = R->players[0];
    if (!p || !(*eq_flags() & 0x1000u)) return 0;
    static const float white[3] = { 255.0f, 255.0f, 255.0f };         /* .rdata 0x531168 */
    float from[3], to[3];
    memcpy(from, white, 12); memcpy(to, s_zero3, 12);
    act_blend(p, from, to, 0x1.99999ap-5f, 10);                        /* .rdata 0x5307f4 0.05f */
    *eq_flags() ^= 0x1000u;
    g_ps->count[ACC_REVIVE]--;
    if (!(*R->rv_guard & 1u)) {
        *R->rv_guard |= 1u;
        R->rv_at[0] = 0.0f;
        R->rv_at[1] = -1.0f;                                          /* .rdata 0x52f828 */
        R->rv_at[2] = 0.0f;
    }
    float v[3], sc[3];
    memcpy(v, s_zero3, 12); memcpy(sc, s_one3, 12);
    void *fx = g_gplitem_calls.rv_fx(0xfb, R->rv_at, v, sc, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    if (fx) {
        float r[3], s[3];
        memcpy(r, s_zero3, 12); memcpy(s, s_one3, 12);
        fx_attach(fx, p->rot, R->rv_at, r, s, 2);
    }
    p->no_hit = 16;
    int32_t *acc = g_ps->equip.acc;
    for (int32_t i = 0; i < g_ps->nacc; i++)
        if (acc[i] == ACC_REVIVE) acc[i] = -1;
    hp_add(p->stats.max_hp);
    hp_hud();
    g_ps->dirty |= 4u;
    return 1;
}

/* FUN_004fb86c / YSF_00531b39 (_itoa): v in radix (10: signed, a '-' first; otherwise unsigned), digits past 9 lower-case letters; buf */
char *crt_itoa(int32_t v, char *buf, int32_t radix)
{
    char *p = buf;
    uint32_t u = (uint32_t)v;
    if (radix == 10 && v < 0) {
        *p++ = '-';
        u = 0u - u;
    }
    char *first = p;
    do {
        const uint32_t d = u % (uint32_t)radix;
        u /= (uint32_t)radix;
        *p++ = (char)(d > 9 ? d + 0x57 : d + 0x30);
    } while (u);
    *p-- = 0;
    do {                                                              /* the digits reversed in place */
        const char c = *p;
        *p-- = *first;
        *first++ = c;
    } while (first < p);
    return buf;
}

/* a companion healed by an item: alive (HP ≥ 1; fcomp: below or NaN skips) — at full HP (max == HP, fucompp: NaN not equal)
 * the number shows 0; else HP + amt (a float), capped at max (max < HP, ordered) — and the number (the amount, truncated)
 * over it in 0xff00ff00 */
static void heal_companion(gplayer *c, float amt, pli_num_fn *num)
{
    if (!(c->stats.hp >= 1.0f)) return;
    float shown = amt;
    if (c->stats.max_hp == c->stats.hp) shown = 0.0f;
    else {
        const float h = xf32((long double)amt + c->stats.hp);
        c->stats.hp = h;
        if (c->stats.max_hp < h) c->stats.hp = xf32(c->stats.max_hp);
    }
    num(crt_ftol(shown), c->pos, (int32_t)0xff00ff00u);
}

/* FUN_00446590 (cdecl): item `id` used. Not quiet: a popup (the pool 0x559f30's slot, 0x490520) and effect 100 at the
 * static point (0, −1, 0) (0x5a0880, still, unit scale) attached to the player's matrix (mode 2). Then by id — 16..21 (heals):
 * the item's power (a float; 21: the max HP outside Catastrophe mode, statuses cured (0x44e990(2)) and every sword's boost
 * gauge + 9999 — the worn sword switched through 0..3 for 0x44fea0, then put back); each companion healed and numbered
 * (heal_companion); the player healed unless below 1 HP (or NaN) or in motion 5 (0x46c7a0; failing: the amount 0); the text
 * the amount (truncated, _itoa), sound 88. 25..27: statuses cured (0x44e990(id − 25)), "Cure Status", sound 89. 22..24:
 * bonus max HP + 5 / STR + 1 / DEF + 1 (qwords; each a float), "MAXHP +5" / "STR +1" / "DEF +1", scale 0.65, sound 90.
 * Else "now making", scale 0.65. Always: the HUD's HP, pstate dirty |= 0x75, the stats update; with the popup and the player:
 * the popup at the player + 0.5 up (qword 0x52dab8; each a float) set up (0x4901f0: 0, the text, 0xff00, the scale) */
void item_use(int32_t id, int32_t quiet)
{
    const gplitem_refs *R = &g_gplitem;
    const gplitem_calls *C = &g_gplitem_calls;
    gplayer *pl = NULL;
    rpopup *pop = NULL;
    if (!quiet) {
        void *o = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);          /* 0x42eb20 */
        pop = o ? popup_new(o) : NULL;
        pl = R->players[0];
        if (!(*R->it_guard & 1u)) {
            *R->it_guard |= 1u;
            R->it_at[0] = 0.0f;
            R->it_at[1] = -1.0f;                                      /* .rdata 0x52f828 */
            R->it_at[2] = 0.0f;
        }
        float v[3], sc[3];
        memcpy(v, s_zero3, 12); memcpy(sc, s_one3, 12);
        void *fx = C->it_fx(100, R->it_at, v, sc, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
        if (fx) {
            float r[3], s[3];
            memcpy(r, s_zero3, 12); memcpy(s, s_one3, 12);
            fx_attach(fx, (const void *)((uintptr_t)pl + 0x20), R->it_at, r, s, 2);   /* the player's matrix (+0x20) */
        }
    }
    float scale = 1.0f;
    char buf[32];                                                     /* retail's: uninitialized past the text */
    if ((uint32_t)(id - 16) <= 5u) {
        float amt = xf32((long double)g_ps_items[id].power);          /* fild; fstp dword */
        if (id == 21) {
            if (*g_ps_catastrophe <= 0) amt = xf32(g_ps->stats.max_hp);
            status_cure(2);
            const int32_t sw = g_ps->sword;
            for (int32_t i = 0; i < 4; i++) {
                g_ps->sword = i;
                C->it_boost(9999.0f, 0);                              /* .rdata 0x52fbf8 */
            }
            g_ps->sword = sw;
        }
        if (R->players[1]) heal_companion(R->players[1], amt, C->it_num1);
        if (R->players[2]) heal_companion(R->players[2], amt, C->it_num2);
        if (g_ps->stats.hp >= 1.0f && R->players[0]->spr.id != 5)    /* fcomp: test ah,41h jp */
            if (!hp_add(amt)) amt = 0.0f;
        crt_itoa(crt_ftol(amt), buf, 10);
        gs_play(0x58, 0x400);
    } else if ((uint32_t)(id - 25) <= 2u) {
        status_cure(id - 25);
        memcpy(buf, "Cure Status", 12);                               /* .rdata 0x530c2c */
        gs_play(0x59, 0x400);
    } else if ((uint32_t)(id - 22) <= 2u) {
        float *bonus = g_ps->bonus;                                   /* 0x579aac: max HP, STR, DEF */
        if (id == 22) {
            bonus[0] = xf32((long double)bonus[0] + 5.0L);            /* qword 0x52ebe8 */
            memcpy(buf, "MAXHP +5", 9);                               /* 0x530c10 */
        } else if (id == 23) {
            bonus[1] = xf32((long double)bonus[1] + 1.0L);            /* qword 0x52c080 */
            memcpy(buf, "STR +1", 7);                                 /* 0x530c1c */
        } else {
            bonus[2] = xf32((long double)bonus[2] + 1.0L);
            memcpy(buf, "DEF +1", 7);                                 /* 0x530c24 */
        }
        scale = 0x1.4cccccp-1f;                                       /* .rdata 0x52f824 0.65f */
        gs_play(0x5a, 0x400);
    } else {
        memcpy(buf, "now making", 11);                                /* 0x530c04 */
        scale = 0x1.4cccccp-1f;
    }
    hp_hud();
    g_ps->dirty |= 0x75u;
    C->it_stats();
    if (pop && pl) {
        const float x = xf32(pl->pos[0]);
        const float y = xf32((long double)pl->pos[1] + 0.5L);
        const float z = xf32(pl->pos[2]);
        pop->pos[0] = x;
        pop->pos[1] = y;
        pop->pos[2] = z;
        popup_set(pop, 0, buf, 0xff00u, scale);
    }
}

/* FUN_004426e0 (thiscall): the flash's value 0, its target 1 (a fade out) */
void flash_out(rflash *f)
{
    f->alpha = 0.0f;
    f->target = 1.0f;
}

#ifndef DE_GAME_YSF   /* Felghana's has no second render mode: ysf/xx5.c yxx_image_setup */
/* FUN_004b7180 (thiscall): GoXx sub 14, the banner — the set-up count + 1 (0x5b8fe0), 150 frames, hold and alt from the spec;
 * blend2 1 for the map names map_name00..21 (_stricmp, .rdata 0x535024 down by 0x1C), else 0; its texture (0x4de640(the
 * path, 26, 1, 2, NULL, 1)) */
void banner_setup(gxx *x, const gxx_banner_spec *s)
{
    rbanner *b = (rbanner *)x;
    x->sub = 14;
    ++*g_gplitem.banners;
    b->count = 150;
    x->u.banner.hold = s->hold;
    b->alt = s->alt;
    b->blend2 = 0;
    for (int i = 0; i < 22; i++) {
        char name[32] = "data\\image\\map_nameNN.dds";
        name[19] = (char)('0' + i / 10);
        name[20] = (char)('0' + i % 10);
        if (!crt_stricmp(s->path, name)) {
            b->blend2 = 1;
            break;
        }
    }
    b->tex = (IDirect3DBaseTexture9 *)(uintptr_t)g_gplitem_calls.banner_tex(s->path, 0x1a, 1, 2, NULL, 1);
}
#endif

/* FUN_00437790 (cdecl): the game over, once (0x577d05: set, and the exits off) — the flash toward 1/3 (.rdata 0x52fe4c
 * 0.333333) at 0.01 a step (0x52fe50), black; outside time attack the banner (a GoXx from the pool 0x559f78, 0x4a12e0;
 * "data\image\gameover.dds", hold 1, alt 1: 0x4b7180); the dialog (the pool 0x559fc0's slot, 0x49a7e0) at (320, 286)
 * (.rdata 0x52fe30 / 0x52fe28) with the message " " (no tick), the lines "Retry" (0x437710) and "Return to Title" (0x436480),
 * laid out (0x49a500), taking input (0x49a7b0); outside time attack, music 23 (0x43df10(23, 1)) */
void game_over(void)
{
    const gplitem_refs *R = &g_gplitem;
    const gplitem_calls *C = &g_gplitem_calls;
    if (*R->no_exit) return;
    R->flash->speed = 0x1.47ae14p-7f;                                 /* 0.01f */
    *R->no_exit = 1;
    R->flash->rgb = 0;
    R->flash->target = 0x1.55553ep-2f;                                /* 0x3eaaaa9f */
    R->flash->rgb2 = 0;
    if (!*R->ta_on) {
        void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);             /* 0x403680 */
        gxx *x = o ? xx_new(o) : NULL;
        if (x) {
            gxx_banner_spec s;
            memset(&s, 0, sizeof s);
            memcpy(s.path, "data\\image\\gameover.dds", 24);           /* .rdata 0x52fe34 (six dwords) */
            s.hold = 1;
            s.alt = 1;
            C->go_banner(x, &s);
        }
    }
    void *o = pool_alloc(&g_gobj.pool[GP_WNDDIALOG], 0x2560);         /* 0x435d20 */
    rdialog *w = o ? dialog_new(o) : NULL;
    if (!w) return;
    const float at[2] = { 320.0f, 286.0f };
    dialog_setup(w, at, " ", 0);                                      /* .rdata 0x52fe2c */
    dialog_add(w, "Retry", (uint32_t)(uintptr_t)R->cb_retry);         /* 0x52fe20 */
    dialog_add(w, "Return to Title", (uint32_t)(uintptr_t)R->cb_title);   /* 0x52fe10 */
    C->go_layout(w);
    dialog_input(w, 1);
    if (!*R->ta_on) C->go_bgm(23, 1);
}

/* the map change's entrance record (gentry.spawn, 0x64 bytes) the game over's picks hand the fade */
typedef struct { uint8_t b[0x64]; } spawn_rec;

/* FUN_00437710 (cdecl): "Retry" — a fade out (0x4426e0) to the current map (0x579930) with the entrance record zero but its
 * mode "continue" (+0x14, .rdata 0x52fe04: the checkpoint's), the music fading out (0x577d04) */
void game_retry(void)
{
    const gplitem_refs *R = &g_gplitem;
    spawn_rec r;
    memset(&r, 0, sizeof r);
    memcpy(r.b + 0x14, "continue", 9);
    flash_out(R->flash);
    R->flash->pending_map = *R->map;
    memcpy(R->flash->spawn, &r, sizeof r);
    *R->fade_bgm = 1;
}

/* FUN_00436480 (cdecl): "Return to Title" — the flash's target 1, black (its value kept), to the title's map (0x577cdc) with
 * a zero entrance record; the time attack's times 0; the music fading out */
void game_title(void)
{
    const gplitem_refs *R = &g_gplitem;
    R->flash->target = 1.0f;
    R->flash->rgb = 0;
    R->flash->rgb2 = 0;
    spawn_rec r;
    memset(&r, 0, sizeof r);
    R->flash->pending_map = *R->title_map;
    memcpy(R->flash->spawn, &r, sizeof r);
    *R->ta_split = 0;
    *R->ta_now = 0;
    *R->fade_bgm = 1;
}
