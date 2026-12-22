/* gmotobj.c — the AniScript's object handlers. See gmotobj.h. x87: each retail `fstp dword` forced (xf32), the float
 * operands retail moves through fld / fstp too (fl), the dword moves as memcpy; register values long double; the qword
 * constants are the doubles of floats (hex, .rdata VA noted). Retail's fsin / fcos wrappers 0x402590 / 0x4025a0 (stdcall,
 * retn 4: fld the float, fsin / fcos) are gmath.h's x87_fsin / x87_fcos. An unsigned → x87 conversion is retail's fild +
 * 2^32 (.rdata 0x52dd58) when negative (u2ld). Every `new` is the pool's alloc + the constructor; retail's catch (the pool's
 * free: 0x403a60, 0x44ef80) cannot run, the constructors cannot throw. */
#include "gmotobj.h"
#include <d3dx9math.h>
#include <string.h>
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "genemy_d.h"
#include "genemy_e.h"
#include "ghit.h"
#include "glocus.h"
#include "gmath.h"
#include "gmotion.h"
#include "gxxnew.h"
#include "rfx.h"
#include "rgoxx.h"
#include "rlocus.h"
#include "rview.h"
#ifdef DE_GAME_YSF
#include "crandom.h"
#include "ysf/motion.h"
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline float df(const void *p) { float f; memcpy(&f, p, 4); return f; }   /* a dword read as a float */
static inline float fl(const void *p) { return xf32(df(p)); }                    /* … moved through fld / fstp */
static inline long double u2ld(uint32_t u)
{
    long double v = (long double)(int32_t)u;
    if ((int32_t)u < 0) v += 0x1p32L;
    return v;
}

#define DEG_F 0x1.1df46ap-6               /* qword 0x52c010: (double)(float)(π/180) */
#define HALF_PI 0x1.921fb6p+0             /* qword 0x52c0a8: (double)(float)(π/2) */

#ifdef DE_GAME_YSF                        /* the locus (area locus) is not in yet; its callees through g_ymo_calls */
gmotobj_refs g_gmotobj;
gmotobj_calls g_gmotobj_calls;
#define xx_new g_ymo_calls.xnew
#define fx_attach g_ymo_calls.attach
#define VIEW_YAW g_lens->yaw
#else
#define VIEW_YAW g_view->yaw
/* the port's own GoLocusSword vtable (rhost binds retail's): slot 0 0x426bf0 returns +0x10; the deleting destructor 0x48df00
 * — its body 0x48dc40 lets the owner go (its +0x18 count down), bit 0 frees the slot; the update 0x48dfd0 (glocus.c) */
static uint8_t vt_get10(gobj *o) { return ((const uint8_t *)o)[0x10]; }
static gobj *vt_del_locus(gobj *o, int32_t f)
{
    gobj *w = (gobj *)((glocus *)o)->owner;
    w->hold = (int32_t)((uint32_t)w->hold - 1u);
    if (f & 1) pool_free(&g_gobj.pool[GP_LOCUS], o);
    return o;
}
static void vt_up_locus(gobj *o) { locus_update((glocus *)o); }
static const gobj_vt s_vt_locus = { vt_get10, vt_del_locus, vt_up_locus };

static uint32_t s_shot_seq, s_locus_seq;
static const float s_shot_dir[3] = { 0.0f, 0.0f, -1.0f };   /* .data 0x569aac */
gmotobj_refs g_gmotobj = { &s_shot_seq, s_shot_dir, &s_locus_seq, &s_vt_locus };

static void p_tie(gxx *x, gplayer *const *o) { xx_wade_setup(x, o); }   /* gxxnew.c (EAX unread) */
gmotobj_calls g_gmotobj_calls = { xx_aim_setup, p_tie, fx_spawn, fx_spawn, xx_projectile };   /* glocus.c (EAX unread) */
#endif

/* a GoXx: the pool's slot (0x403680; NULL when full) constructed (0x4a12e0) */
static gxx *xx_alloc(void)
{
    void *o = pool_alloc(&g_gobj.pool[GP_XX], 0x260);
    return o ? xx_new(o) : 0;
}

/* FUN_004044c0 / YSF_00404740 (thiscall, retn 0Ch; funcid 10): an object by type d0 — 1: sub 10 (0x4ae9d0: at the actor, f3 d6, the
 * heading less the view's yaw (fsub dword, stored), f5..f7 d1..d3, the actor, a new attack id (0x56ec80 + 1, | 0x1000000),
 * d4 d5 d7); 2: sub 11 (0x4b0680: the actor's point 1.5 out along its heading when d4 is not 0 (else 0: fcos / fsin × it +
 * the coordinate, each stored), 0.45, the heading, d1 d2, the actor, a new attack id, d3, 0, d4 d5) — GoXx +0x160 then not 0
 * (unsigned): the actor's heading its aim (0x4ae7a0); 3: sub 12 (0x4ae810) of the actor (retail passes its own argument's
 * slot); else nothing. A full pool: nothing. Felghana: sub 11's spec has a 14th dword, 0 */
void mot_object(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{
    const gmotobj_calls *C = &g_gmotobj_calls;
    switch (d[0]) {
    case 1: {
        gxx *x = xx_alloc();
        if (!x) return;
        gee_xspec s;                                                  /* var_40 */
        memset(&s, 0, sizeof s);
        s.f5 = fl(d + 1);
        memcpy(&s.i10, d + 4, 4);
        s.f6 = fl(d + 2);
        s.f7 = fl(d + 3);
        s.f3 = fl(d + 6);
        memcpy(&s.pos[0], &a->pos[0], 4);
        const uint32_t seq = ++*g_gai.atk_seq;
        s.ang = xf32((long double)a->heading - VIEW_YAW);
        memcpy(&s.pos[2], &a->pos[2], 4);
        memcpy(&s.pos[1], &a->pos[1], 4);
        s.atk_id = (seq & 0xffffffu) | 0x1000000u;
        s.owner = a;
        memcpy(&s.i11, d + 5, 4);
        memcpy(&s.i12, d + 7, 4);
#ifdef DE_GAME_YSF
        g_ymo_calls.blow(x, &s);
#else
        xx_blow_setup(x, &s);
#endif
        return;
    }
    case 2: {
        gxx *x = xx_alloc();
        if (!x) return;
        gmo_aim_spec s;                                               /* var_40 */
        memset(&s, 0, sizeof s);
        s.d1 = fl(d + 1);
        s.d2 = fl(d + 2);
        s.f3 = 0x1.ccccccp-2f;                                        /* .rdata 0x52c0bc 0.45f */
        s.d3 = d[3];
        s.heading = fl(&a->heading);
        memcpy(&s.pos[0], &a->pos[0], 4);
        memcpy(&s.pos[1], &a->pos[1], 4);
        memcpy(&s.pos[2], &a->pos[2], 4);
        s.d4 = d[4];
        const float r = d[4] ? 1.5f : 0.0f;                           /* .rdata 0x52c0b8 / fldz, into its first argument's slot */
        s.pos[0] = xf32(x87_fcos(s.heading) * r + s.pos[0]);
        const uint32_t seq = ++*g_gai.atk_seq;
        s.pos[2] = xf32(x87_fsin(s.heading) * r + s.pos[2]);
        s.atk_id = (seq & 0xffffffu) | 0x1000000u;
        s.owner = a;
        s.zero = 0;
        s.d5 = d[5];
        C->aim_setup(x, &s);
        uint32_t aim;
        memcpy(&aim, x->u.raw, 4);
#ifdef DE_GAME_YSF
        if (aim) a->heading = g_ymo_calls.aim(x);
#else
        if (aim) a->heading = xx_aim(x);
#endif
        return;
    }
    case 3: {
        gxx *x = xx_alloc();
        if (!x) return;
        gplayer *owner = a;
        C->tie_setup(x, &owner);
        return;
    }
    default:
        return;
    }
}

/* FUN_0048df40 / YSF_004b2b70 (thiscall: GoLocusSword's constructor; EAX o): GoBase class 11, id (++0x5a1d28 & 0xFFFFFF) | 0xB000000; its
 * vtable; +0x160..+0x21B zero */
glocus *locus_new(void *o)
{
    const uint32_t n = ++*g_gmotobj.locus_seq;
    gobase_init(o, 11, (n & 0xffffffu) | 0xb000000u);
    ((gobj *)o)->vt = g_gmotobj.vt_locus;
    memset((uint8_t *)o + 0x160, 0, 0xbc);
    return o;
}
#ifndef DE_GAME_YSF

/* FUN_0048dca0 (thiscall, retn 34h; EAX junk): the trail of item `item`'s sequence `seq` (16-byte records: first frame,
 * frames, scale — the frames' last = count − 1, fsub qword 1.0) for owner (held: its +0x18 count up), alpha 1, image
 * texture `tex`, the item's scale as its pre-transform (D3DXMatrixScaling), the owner's stats and point; side = the owner's
 * flags bit 3; its hit volume armed (0x44c3c0: side, n (0: m; m 0: 15), m (0: 15), b, c, radius 0.45, id, 0, 0, elem) and
 * copied twice behind it as a chain; flag, d4, d5 kept, the point again at +0x190 */
void locus_setup(glocus *l, gplayer *owner, int32_t item, int32_t seq, int32_t tex, uint32_t id, float b, float c, int32_t flag,
                 int32_t d4, int32_t d5, int32_t n, int32_t m, int32_t elem)
{
    l->item = item;
    l->owner = owner;
    const uint32_t *sq = (const uint32_t *)((const uint8_t *)g_items52[item].seq + 16u * (uint32_t)seq);
    l->frame = xf32(u2ld(sq[0]));
    l->end = xf32(u2ld(sq[1]) - 1.0);                                 /* qword 0x52c080 */
    l->scale = fl(&sq[2]);
    l->alpha = 1.0f;
    l->tex = g_imgtex[tex];
    const float s = fl(&g_items52[item].scale);
    D3DXMatrixScaling((D3DXMATRIX *)&l->pre, s, s, s);
    gobj *w = (gobj *)owner;
    w->hold = (int32_t)((uint32_t)w->hold + 1u);
    memcpy(l->stats, &owner->stats, 0x34);
    memcpy(l->pos, owner->pos, 12);
    l->side = 0;
    if (w->flags & 8) l->side = 1;                                    /* test byte +0xA0, 8 */
    const int32_t mm = m ? m : 15;
    const int32_t nn = n ? n : mm;
    hit_start(l, l->side, nn, mm, b, c, 0x1.ccccccp-2f, (int32_t)id, 0, 0, elem);   /* .rdata 0x52c0bc 0.45f */
    memcpy(&l->chain[1], &l->hit, sizeof(gcoll));
    memcpy(&l->chain[0], &l->hit, sizeof(gcoll));
    l->chain[0].next = &l->chain[1];
    l->flag = flag;
    l->d4 = d4;
    l->d5 = d5;
    memcpy(l->at, l->pos, 12);
    l->hit.next = &l->chain[0];
}

/* FUN_0044fb50 (thiscall on the channel, retn 8; funcid 26): a GoLocusSword (pool 0x559ec4: 0x44ede0; NULL when full:
 * nothing) set up (0x48dca0) by the actor's kind and the motion d0: the player (13) — item 0 (seq d0 − 0x100), 1 from 0x108
 * (− 0x108), 2 from 0x10F (− 0x10F; flag below 0x112), the texture 17 + item, sword 3's 20, motion 0x103's 17 + sword (the
 * comparisons unsigned); kind 0x48 — item 6 below 0x131 (− 0x12F), 7 at 0x131 (seq 0), texture 21; kind 0x49 — item 5
 * (− 0x12C), texture 22; kind 0x31 — texture 21; else item 0, texture 17. b = d6, c = d7, except the player's channel in
 * motions 0x108..0x10A: b its +0xFC (unsigned, stored), c 1 up to 2, 0.1·b + 1 up to 6, else (NaN too) 0.5·b + 1 (stored);
 * the actor's attack id, d4, d5, d8, d9, the element: the player's sword, else −1. Then d1, d2 and d3 (unsigned, stored) at
 * +0x19C.. */
void mot_locus(gchan *c, gplayer *a, const int32_t *d)
{
    void *o = pool_alloc(&g_gobj.pool[GP_LOCUS], 0x220);
    glocus *l = o ? locus_new(o) : 0;
    if (!l) return;
    const int32_t kind = a->kind;
    const uint32_t id = (uint32_t)d[0];
    int32_t item = 0, tex = 17, flag = 0;
    uint32_t seq = id - 0x100u;
    if (kind == 13) {
        if (id >= 0x10fu) {
            seq = id - 0x10fu;
            item = 2;
            if (seq < 3) flag = 1;
        } else if (id >= 0x108u) {
            item = 1;
            seq = id - 0x108u;
        }
        const int32_t sw = *g_gmotion.sword;
        tex = item + 17;
        if (sw == 3) tex = sw + 17;
        if (id == 0x103u) tex = sw + 17;
    } else if (kind == 0x48) {
        if (id < 0x131u) {
            seq = id - 0x12fu;
            item = 6;
            tex = 21;
        } else if (id == 0x131u) {
            seq = 0;
            item = 7;
            tex = 21;
        }
    } else if (kind == 0x49) {
        seq = id - 0x12cu;
        item = 5;
        tex = 22;
    } else if (kind == 0x31) {
        tex = 21;
    }
    float b = fl(d + 6), t = fl(d + 7);                               /* var_18, the second argument's slot */
    int32_t elem = -1;
    if (kind == 13) {
        elem = *g_gmotion.sword;
        if (c->id == 0x108 || c->id == 0x109 || c->id == 0x10a) {
            uint32_t k;
            memcpy(&k, c->unk_fc, 4);
            b = xf32(u2ld(k));
            if (b <= 2.0f) t = 1.0f;                                  /* .rdata 0x52eb18; fcom test 41h jp */
            else if (b <= 6.0f) t = xf32(0x1.99999ap-4 * (long double)b + 1.0);   /* 0x53116c fcomp test 1 jne; qword
                                                                                 * 0x52fde0 (double)0.1f, 0x52c080 */
            else t = xf32(0.5 * (long double)b + 1.0);                /* qword 0x52dab8 */
        }
    }
    locus_setup(l, a, item, (int32_t)seq, tex, a->atk_id, b, t, flag, d[4], d[5], d[8], d[9], elem);
    l->d1 = (uint32_t)d[1];
    l->d2 = xf32(u2ld((uint32_t)d[2]));
    l->d3 = xf32(u2ld((uint32_t)d[3]));
}

#endif

/* FUN_00403ca0 / YSF_00404b60 (thiscall, retn 8; funcid 27): effect d0 (0x429a20: under, side 1 for kinds other than 13 up to 0x54
 * (unsigned), else 0; the actor's stats; d8, d9, d6, d7; the element: the player's sword, else −1) scaled by d4 — d5 0: on
 * the orbit d1 out, d3 up, d2 degrees (fmul qword) from the actor's yaw (that angle stored into the second argument's slot),
 * turned by the angle less the yaw + π/2; else at the origin unturned, then held on the actor's matrix (0x4283c0: at (0, d3,
 * −d1), turned (0, d2 degrees, 0), the same scale, attach d5) and for effects 0xAC / 0x50 +0x1CC set. Two .rdata zero
 * vectors (0x537390) are its origin and turn. Felghana: side 1 for kinds other than 13 below 0x54 and above 0xA5, the element by the
 * player's motion (0x438630), no +0x1CC */
void mot_effect(gchan *c, gplayer *a, const int32_t *d)
{
    const gmotobj_calls *C = &g_gmotobj_calls;
    const uint32_t kind = (uint32_t)a->kind;
    int32_t elem = -1, side;
    if (kind == 13) {
#ifdef DE_GAME_YSF
        elem = g_ymo_calls.sword();
#else
        elem = *g_gmotion.sword;
#endif
        side = 0;
    }
#ifdef DE_GAME_YSF
    else side = kind < 0x54u || kind > 0xa5u;
#else
    else side = kind <= 0x54u;
#endif
    float scale[3];                                                   /* var_30 (d5 0) / var_3C */
    if (!d[5]) {
        const float th = xf32((long double)df(d + 2) * DEG_F + a->yaw);   /* the second argument's slot */
        float at[3];                                                  /* var_3C */
        memcpy(&at[0], &a->pos[0], 4);
        memcpy(&at[2], &a->pos[2], 4);
        at[1] = xf32((long double)df(d + 3) + a->pos[1]);
        at[0] = xf32(x87_fcos(th) * df(d + 1) + at[0]);
        at[2] = xf32(x87_fsin(th) * df(d + 1) + at[2]);
        float rot[3];                                                 /* var_24 */
        rot[0] = 0.0f;
        rot[1] = xf32((long double)df(d + 2) * DEG_F - ((long double)a->yaw + HALF_PI));
        rot[2] = 0.0f;
        scale[0] = fl(d + 4);
        scale[1] = fl(d + 4);
        scale[2] = fl(d + 4);
        C->fx_orbit(d[0], at, rot, scale, a->under, side, &a->stats, fl(d + 8), fl(d + 9), d[6], d[7], elem);
        return;
    }
    const float th = xf32((long double)df(d + 2) * DEG_F);
    scale[0] = fl(d + 4);
    scale[1] = fl(d + 4);
    scale[2] = fl(d + 4);
    const float zero[3] = { 0.0f, 0.0f, 0.0f };                       /* .rdata 0x537390 */
    float org[3], turn[3];                                            /* var_30, var_24 */
    memcpy(turn, zero, 12);
    memcpy(org, zero, 12);
    geffect *fx = C->fx_held(d[0], org, turn, scale, a->under, side, &a->stats, fl(d + 8), fl(d + 9), d[6], d[7], elem);
    if (!fx) return;
    const float at[3] = { 0.0f, fl(d + 3), xf32(-(long double)df(d + 1)) };   /* var_C */
    const float rot[3] = { 0.0f, th, 0.0f };                          /* var_18 */
    fx_attach(fx, a->rot, at, rot, scale, (uint8_t)d[5]);
#ifndef DE_GAME_YSF
    if (d[0] == 0xac || d[0] == 0x50) ((uint8_t *)fx)[0x1cc] = 1;
#endif
}

#ifdef DE_GAME_YSF
/* YSF_00404f30 (d ESI, a EDI; funcid 37; Ys VI's 0x403f30 has other operands): projectile d1 of d0 (0x4f5ee0) from the actor's point, d2 out
 * along th = yaw + d4 degrees and d3 up, along (cos th, 0, sin th), or (d5, d6, d7) when that is no zero vector (a NaN: that), or for d0 0x1B
 * along the yaw; normalized; its speed d9, for kind 0xB with 0x5c5648 above 0 (signed) + a random 0..0.03 */
void mot_shot(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{
    float p[3], dir[3], v[3];                                         /* var_18, var_24, var_C */
    memcpy(p, a->pos, 12);
    const float th = xf32((long double)df(d + 4) * DEG_F + a->yaw);   /* var_2C */
    dir[0] = xf32(x87_fcos(th));
    dir[1] = 0.0f;
    dir[2] = xf32(x87_fsin(th));
    v[0] = fl(d + 5);
    v[1] = fl(d + 6);
    v[2] = fl(d + 7);
    const float sq = xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]);   /* var_28 */
    if (!(sq == 0.0f)) memcpy(dir, v, 12);                            /* fcomp 0; test ah, 44h; jnp */
    const float out = fl(d + 2);
    p[1] = xf32((long double)df(d + 3) + p[1]);
    p[0] = xf32(x87_fcos(th) * out + p[0]);
    p[2] = xf32(x87_fsin(th) * out + p[2]);
    float spd = fl(d + 9);
    if (d[0] == 0x1b) {
        const float y = xf32(x87_rt(0.0) * DEG_F + a->yaw);
        dir[0] = xf32(x87_fcos(y));
        dir[1] = 0.0f;
        dir[2] = xf32(x87_fsin(y));
    }
    if (d[1] == 0xb && *g_ymo.shot_fast > 0) spd = xf32((long double)random_range(0.0f, 0x1.eb851ep-6f) + spd);
    vec3_normalize(dir, dir);                                         /* inlined */
    g_gmotobj_calls.shot(a, d[0], d[1], p[0], p[1], p[2], dir[0], dir[1], dir[2], fl(d + 8), spd, fl(d + 10), fl(d + 11),
                         fl(d + 12), d[13], d[14], d[15], xf32((long double)df(d + 16) * DEG_F), fl(d + 17), fl(d + 18), fl(d + 19), fl(d + 20));
}
#else
/* FUN_00403f30 (thiscall, retn 0Ch; funcid 37): projectile kind d1 of d0 (0x4b1fd0 owned by the actor: f10..f14 d8..d12,
 * i15..i17 d13..d15, f18..f22 d16..d20) from the actor's point along (cos yaw, 0, sin yaw) normalized (0x4039a0, each
 * stored) — kind 0x22: from 0.625 out at yaw + π/2 (each stored; 0x56ec84 counted); kind 0xBB: from (x, 1, z) along
 * .data 0x569aac */
void mot_shot(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{
    float x, y, z;                                                    /* var_18, ebp, var_10 */
    memcpy(&z, &a->pos[2], 4);
    memcpy(&x, &a->pos[0], 4);
    memcpy(&y, &a->pos[1], 4);
    float dir[3];                                                     /* var_C */
    dir[0] = xf32(x87_fcos(a->yaw));
    dir[1] = 0.0f;
    dir[2] = xf32(x87_fsin(a->yaw));
    vec3_normalize(dir, dir);
    if (d[1] == 0x22) {
        ++*g_gmotobj.shot_seq;
        const float th = xf32((long double)a->yaw + HALF_PI);        /* the second argument's slot */
        x = xf32(x87_fcos(th) * 0x1.4p-1 + x);                        /* qword 0x52c0b0 0.625 */
        z = xf32(x87_fsin(th) * 0x1.4p-1 + z);
    }
    if (d[1] == 0xbb) {
        x = fl(&a->pos[0]);
        y = 1.0f;
        z = fl(&a->pos[2]);
        memcpy(dir, g_gmotobj.shot_dir, 12);
    }
    g_gmotobj_calls.shot(a, d[0], d[1], x, y, z, dir[0], dir[1], dir[2], fl(d + 8), fl(d + 9), fl(d + 10), fl(d + 11),
                         fl(d + 12), d[13], d[14], d[15], fl(d + 16), fl(d + 17), fl(d + 18), fl(d + 19), fl(d + 20));
}
#endif
