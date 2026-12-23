/* ysf/gstate.c — see ysf/gstate.h. */
#include "ysf/shpstep.h"
#include "ysf/gstate.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crt.h"
#include "gai.h"
#include "gscr_scene.h"
#include "gsound.h"
#include "nnk.h"
#include "pstats.h"

ygstate_refs g_ygstate;
ygstate_calls g_ygstate_calls;
#define S (&g_ygstate)
#define C (&g_ygstate_calls)

static inline float f32(long double x) { volatile float v = (float)x; return v; }
static void wnd_close(int pool)                                        /* the first live window of the pool: its +0x160 set */
{
    if (g_gobj.pool[pool].n) ((uint8_t *)g_gobj.pool[pool].live[0])[0x160] = 1;
}

/* YSF_0042afa0 (Ys VI 0x446380): the main menu closed (flag up: its window let go) or, with none and the player alive, opened: the shop's let
 * go, a new window (pool 19) */
void ypause_toggle(int32_t mode)
{
    if (*S->flags & 1 || g_gobj.pool[GP_WNDMAIN2].n) {
        wnd_close(GP_WNDMAIN2);
        *S->flags &= ~1u;
        return;
    }
    if (!(1.0f <= g_ps->stats.hp)) {
        *S->flags &= ~1u;
        return;
    }
    wnd_close(GP_WNDSHOP2);
    *S->flags &= ~2u;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDMAIN2], 0);
    if (o) o = C->main2_new(o);
    if (o) C->main2_open(o, mode);
    *S->flags |= 1u;
}

/* YSF_0042b0a0 (Ys VI 0x446490): the shop's window, likewise; a live one with the flag down: nothing */
void yshop_toggle(int32_t mode)
{
    if (*S->flags & 2) {
        wnd_close(GP_WNDSHOP2);
        *S->flags &= ~2u;
        return;
    }
    if (g_gobj.pool[GP_WNDSHOP2].n || !(1.0f <= g_ps->stats.hp)) return;
    wnd_close(GP_WNDMAIN2);
    *S->flags &= ~1u;
    void *o = pool_alloc(&g_gobj.pool[GP_WNDSHOP2], 0);
    if (o) o = ysh_new(o);
    if (o) ysh_open(o, mode);
    *S->flags |= 2u;
}

/* YSF_0042bbe0 (ESI): item id worn — accessories 18..23 among the first nacc slots, 24..63 in the slots from the second on (unk_288 of them),
 * swords 0..5, shields 6..11, armors 12..17 */
uint8_t yitem_worn(int32_t id)
{
    const pstate *ps = g_ps;
    if (id == -1) return 0;
    const uint32_t u = (uint32_t)id;
    const int32_t *acc = (const int32_t *)(const void *)((const uint8_t *)ps + __builtin_offsetof(pequip, acc));   /* unchecked counts */
    if (u - 18u <= 5u) {
        for (int32_t i = 0; i < ps->nacc; i++)
            if (acc[i] == id) return 1;
        return 0;
    }
    if (u - 24u <= 39u) {
        for (int32_t i = 0; i < ps->unk_288; i++)
            if (acc[1 + i] == id) return 1;
        return 0;
    }
    if (u <= 5u) return id == ps->sword;
    if (u - 6u <= 5u) return id == ps->shield;
    return u - 12u <= 5u && id == ps->armor;
}

/* YSF_0042bc70: the checkpoint, unless the mode (+0xD0) is "load": the player's place (the height less +0x510 + +0x43C) and yaw kept, the
 * block copied with its map as the next one, enciphered; the block's own next map 0 */
void ycheckpoint(void)
{
    uint8_t *b = S->block;
    if (!crt_stricmp("load", (const char *)b + 0xd0)) return;
    const uint8_t *p = (const uint8_t *)*g_ps_update.player;
    if (p) {
        float *at = (float *)(void *)(b + 0x1b98);
        memcpy(at, p + 0x50, 12);
        at[1] = f32((long double)at[1] - ((long double)*(const float *)(const void *)(p + 0x510) + *(const float *)(const void *)(p + 0x43c)));
        at[3] = *(const float *)(const void *)(p + 0x42c);
    }
    memcpy(b + 0x124, b + 0x120, 4);
    memcpy(S->ckpt, b, 0x1c28);
    nnk_encrypt(0xfd39af0au, S->ckpt, S->ckpt + 0x1c28);
    memset(b + 0x124, 0, 4);
}

/* YSF_0042be60 (ECX): an item's price; items 23, 60, 61, 63 doubled for each one bought (at most 999,999), not with `half` */
uint32_t yitem_price(int32_t id)
{
    uint32_t v = (uint32_t)g_ps_items[id].price;
    if (g_ps->half != 0) return v;
    uint32_t n;
    switch (id) {
    case 23: memcpy(&n, S->block + 0x15e0, 4); break;
    case 60: memcpy(&n, S->block + 0x1544, 4); break;
    case 61: memcpy(&n, S->block + 0x1540, 4); break;
    case 63: memcpy(&n, S->block + 0x15dc, 4); break;
    default: return v;
    }
    for (; n; n--) v += v;
    return v > 999999u ? 999999u : v;
}

/* YSF_0042bf20 (Ys VI 0x446d90): the player with HP below 1 reset where it spawned, motion 4; the flash's target 0, the exits on, the music's
 * fade off, every live dialog let go, every live GoXx of sub 14 its +0x164 zeroed */
void ypl_revive(void)
{
    gplayer *p = *g_ps_update.player;
    if (!p || !(1.0f > p->stats.hp)) return;
    C->pl_reset(p, 0);
    chan_motion(&p->spr, 4, 0);
    *S->flash_target = 0.0f;
    *S->no_exit = 0;
    *S->fade_bgm = 0;
    const gpool *d = &g_gobj.pool[GP_WNDDIALOG];
    for (uint32_t i = 0; i < d->n; i++)
        if (d->live[i]) ((uint8_t *)d->live[i])[0x18a5] = 1;
    const gpool *x = &g_gobj.pool[GP_XX];
    for (uint32_t i = 0; i < x->n; i++) {
        uint8_t *o = x->live[i];
        if (o && *(const uint16_t *)(const void *)(o + 0x12) == 14) memset(o + 0x164, 0, 4);
    }
}

/* an effect made in place (0x4107b0's first half, inlined): the pool full, none */
static uint8_t *fx_make(const float *pos, const float *rot, const float *scale, const void *stats, int32_t id, int32_t under)
{
    const gpool *pool = &g_gobj.pool[GP_PARTICLE];
    if (!(pool->cap > pool->n)) return NULL;
    uint8_t *fx = C->fx_alloc();
    if (fx) fx = C->fx_new(fx);
    if (!fx) return NULL;
    *(float *)(void *)(fx + 0x184) = 0.0f;
    *(float *)(void *)(fx + 0x188) = 1.0f;
    fx[0x19b] = 0;
    *(uint32_t *)(void *)(fx + 0x180) = 0;
    fx[0x196] = 0xff;
    C->fx_place(fx, pos, rot, scale);
    C->fx_start(fx, stats, id, 1, under == 0 ? 11 : 9);
    return fx;
}

/* YSF_0042b190 (ECX): an item used — its effect on the player (100; items 60, 61 their own, at the feet) and a popup over it: 24..39 HP by the
 * item's power (its number; "0" when the player had none to gain), 46 the dash (the ruins' script), 60 the byte 0x5c5d24, 61 every living
 * enemy that takes hits struck down on its spot, 63 max HP by the difficulty (10 in the rush); the rest "now making" */
void yitem_use(int32_t id)
{
    void *pop = pool_alloc(&g_gobj.pool[GP_POPUP], 0x2a0);
    if (pop) pop = C->popup_new(pop);
    gplayer *pl = *g_ps_update.player;
    int32_t fxid = 100;
    if (!(*S->made & 1)) {
        *S->made |= 1;
        S->col_100[0] = 0.0f;
        S->col_100[1] = -1.0f;
        S->col_100[2] = 0.0f;
    }
    float at[3] = { S->col_100[0], S->col_100[1], S->col_100[2] };
    if (id == 60 || id == 61) {
        fxid = id == 60 ? 0x165 : 0x164;
        at[0] = at[1] = at[2] = 0.0f;
    }
    const float zero[3] = { 0.0f, 0.0f, 0.0f }, one[3] = { 1.0f, 1.0f, 1.0f };
    void *fx = C->fx_spawn(fxid, at, zero, one, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    if (fx) C->fx_attach(fx, pl->rot, at, zero, one, 2);
    char text[36], path[260];
    float scale = 1.0f;
    if ((uint32_t)(id - 24) <= 15u) {
        float v = (float)g_ps_items[id].power;
        if (1.0f <= g_ps->stats.hp && (*g_ps_update.player)->spr.id != 5 && !C->hp_add(v)) v = 0.0f;
        _itoa(crt_ftol(v), text, 10);
        gs_play(102, 0x400);
    } else {
        int sound = 1;
        switch (id) {
        case 46: {
            memcpy(text, "dash enable", 12);
            scale = 0.0f;
            g_ps->unk_13f8 = 1;
            const uint8_t *m = map_find("s_00\\s_0000\\", 1);
            if (m) {
                sprintf(path, "data\\map\\%s%s", (const char *)m + 4, "s_broshia.xso");
                C->script(path, 0, 0, 0, 1);
            }
            break;
        }
        case 60:
            *S->shake = 3;
            text[0] = 0;
            scale = 0.0f;
            break;
        case 61: {
            gplayer **live = (gplayer **)g_gobj.pool[GP_ACTOR].live;
            const uint32_t n = g_gobj.pool[GP_ACTOR].n;
            for (uint32_t i = 0; i < n; i++) {
                gplayer *a = live[i];
                if (a->flags16c & 0x80000 || !(*(const uint8_t *)(const void *)&a->coll & 8) || !(1.0f <= a->stats.hp)) continue;
                const float rot[3] = { 0.0f, f32(-0x1.921fb6p+0 - (long double)a->yaw), 0.0f };
                if (!(*S->made & 2)) {
                    *S->made |= 2;
                    S->scale_8[0] = S->scale_8[1] = S->scale_8[2] = 0.8f;
                }
                fx_make(a->pos, rot, one, &a->stats, 0, a->under);
                if (!a->unk_6e0) {
                    uint8_t *f = fx_make(a->pos, rot, S->scale_8, &a->stats, 0x25, a->under);
                    if (f) {
                        *(void **)(void *)(f + 0x160) = a->rot;
                        f[0x195] = 1;
                        a->unk_7ec = 1;
                    }
                }
                a->unk_6ac = 3;
                a->unk_6d0 = 0x129;
                a->unk_6e0 = 1;
                chan_motion(&a->spr, 0x13b, 0);
                gs_play_at(110, a->pos);
            }
            text[0] = 0;
            scale = 0.0f;
            break;
        }
        case 63: {
            memcpy(text, "MAXHP UP", 9);
            static const uint32_t up[3] = { 3, 2, 1 };                 /* .rdata 0x55ba48 */
            if (g_ps->rush) g_ps->bonus[0] = f32((long double)g_ps->bonus[0] + 10.0);
            else g_ps->bonus[0] = f32((long double)up[g_ps->difficulty] + g_ps->bonus[0]);
            scale = 0x1.4cccccp-1f;                                    /* 0x563c48 */
            break;
        }
        default:
            memcpy(text, "now making", 11);
            scale = 0x1.4cccccp-1f;
            sound = 0;
        }
        if (sound) gs_play(104, 0x400);
    }
    C->hp_hud();
    g_ps->dirty |= 0x75;
    ps_update();
    if (pop && pl) {
        float *p = (float *)(void *)((uint8_t *)pop + 0x50);
        const float y = f32((long double)pl->pos[1] + 0.5);
        p[0] = pl->pos[0];
        p[1] = y;
        p[2] = pl->pos[2];
        C->popup_set(pop, text, 0xff00u, scale);
    }
}
