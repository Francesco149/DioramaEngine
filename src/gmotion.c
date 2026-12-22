/* gmotion.c — the motion channel's AniScript. See gmotion.h. x87: each retail `fstp dword` forced (xf32), register values
 * kept long double; the qword constant is the double of a float (hex float, .rdata VA noted). Integer arithmetic as
 * retail's: 32-bit wrapping (uint32_t), `div` unsigned, `idiv` signed (a zero or INT_MIN / −1 divisor the operands let
 * through traps as retail's does). Throws: RuntimeError (rterror.h). 0x402590 / 0x4025a0 (fld, fsin / fcos, retn 4) are
 * gmath.h's x87_fsin / x87_fcos. */
#include "gmotion.h"
#include "gacttick.h"
#include <stdio.h>
#include <string.h>
#include "gai.h"
#include "ghit.h"
#include "gmath.h"
#include "gmotobj.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rterror.h"
#include "rview.h"

static int32_t s_flags[GMOT_NFLAG];
static gplayer *s_players[3];
static int32_t s_sword = -1, s_armor = -1, s_shield = -1, s_acc[5], s_nacc, s_list_b[12], s_nlist_b;
static const gai_rec *s_recs;
static const uint8_t *s_se_tab;                       /* built by 0x443630 (new[] of 0x577ce0 records): not ported */
gmotion_refs g_gmotion = { s_flags, s_players, &s_sword, &s_armor, &s_shield, s_acc, &s_nacc, s_list_b, &s_nlist_b,
                           &s_recs, &s_se_tab };

#ifdef DE_GAME_YSF
gmotion_calls g_gmotion_calls;
#else
static void xx_pickups_rgb_i(const int32_t *p, int32_t n, int32_t a, const float *at, int32_t b, int32_t c, int32_t d,
                             uint32_t rgb)   /* xx_pickups_rgb for the pointer's int counts */
{ xx_pickups_rgb(p, (uint32_t)n, (uint32_t)a, at, b, c, d, rgb); }
static void xx_pickups_i(const int32_t *p, int32_t n, int32_t a, const float *at, int32_t b, int32_t c,
                         int32_t d)   /* … and xx_pickups's */
{ xx_pickups(p, (uint32_t)n, (uint32_t)a, at, b, c, d); }
gmotion_calls g_gmotion_calls = { mot_object, mot_locus, mot_effect, act_step_se, mot_shot, xx_pickups_rgb_i, xx_pickups_i,
                                  gs_play, gs_play_at, mot_fx_a, mot_fx_b, mot_se, mot_step };
#endif

static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static inline float df(const int32_t *p) { float f; memcpy(&f, p, 4); return f; }   /* an operand read as a float */
#define DEG_F 0x1.1df46ap-6                           /* qword 0x52c010: (double)(float)(π/180) */
#ifdef DE_GAME_YSF                                    /* the throws' lines; the item test's gates; the operands past 37 */
#include "ysf/motion.h"
#define LF 19
#define LS 41
#define EQ_FRAMES g_ymot_calls.eq_frames
#define EQ_STEP g_ymot_calls.eq_step
#else
#define LF 0
#define LS 0
#define EQ_FRAMES ps_equipped
#define EQ_STEP ps_equipped
#endif
#define SRC ".\\gfx\\ani_script.cpp"                  /* .rdata 0x52bfd4 */

/* RuntimeError(line, ani_script.cpp, 0x4c3f70's message from E_FAIL and `what`) */
static _Noreturn void script_error(int line, const char *what)
{
    char msg[300];
    rt_format(msg, sizeof msg, (int32_t)0x80004005u, what, 0);        /* 0x4c3f70 */
    rt_throw(line, SRC, msg);
}

/* the default case of both interpreters: sprintf (0x4f6444) "Undefined instruction [%d]" (.rdata 0x52bf58) the opcode */
static _Noreturn void bad_op(int line, uint32_t op)
{
    char buf[108];
    snprintf(buf, sizeof buf, "Undefined instruction [%d]", (int)op);
    script_error(line, buf);
}

/* a local, by an unchecked index (retail: [chan + i·4 + 0xC0]) */
static inline int32_t *lvar(gchan *c, int32_t i) { return (int32_t *)((uintptr_t)c + 0xc0u + (uint32_t)i * 4u); }
#define FLAG(i) mot_flag(c, g_gmotion.flags, (uint32_t)(i))

/* FUN_00402160 / YSF_00401dc0 (thiscall on the table, retn 4): the entry of motion id (signed count), or NULL */
const gmot_ent *mot_entry(const gmot_tab *t, int32_t id)
{
    const int32_t n = t->head->n;
    for (int32_t i = 0; i < n; i++)
        if (t->ents[i].id == id) return &t->ents[i];
    return NULL;
}

/* FUN_004021b0 (cdecl): v shifted left by n, or (n < 0) right by −n, logical (the count masked to 5 bits, as `shl/shr cl`) */
uint32_t mot_shift(uint32_t v, int32_t n)
{
    if (n >= 0) return v << ((uint32_t)n & 31);
    return v >> ((0u - (uint32_t)n) & 31);
}

/* FUN_00402220 / YSF_00401df0 (thiscall, retn 8): the script variable i — below 0x180 (Felghana: 0x200) (unsigned) a global flag, else the channel's local
 * i − 0x180 (unchecked: [chan + i·4 − 0x540], wrapping) */
int32_t *mot_flag(gchan *c, int32_t *flags, uint32_t i)
{
    if (i < GMOT_NFLAG) return (int32_t *)((uintptr_t)flags + i * 4u);
    return (int32_t *)((uintptr_t)c + i * 4u - (GMOT_NFLAG * 4u - 0xc0u));
}

/* FUN_00402240 / YSF_00401e10 (thiscall): the script state +0xA0..+0xDF cleared, no stop mark */
void chan_clear(gchan *c)
{
    memset(&c->mark, 0, 0x40);
    c->stop = -1;
}

/* FUN_00402320 / YSF_00401e50 (thiscall on the actor, retn 10h): the added colour's blend from → to restarted (k 0) at rate, held hold
 * sub-steps at its end; the vectors' dwords moved as they are, in retail's order */
void act_blend(gplayer *a, const float *from, const float *to, float rate, uint32_t hold)
{
    memcpy(a->add_from, from, 12);
    memcpy(a->add_to, to, 8);
    a->add_k = 0.0f;
    a->add_rate = rate;
    memcpy(&a->add_to[2], &to[2], 4);
    a->add_hold = hold;
}

/* FUN_004033e0 / YSF_00404a30 (thiscall on the channel, retn 8; funcid 8): on the ground, the take-off — vy (and vy_prev) the operand, or
 * jump_v for 0; pos y raised by it, off the ground, the channel's airborne flag. Retail spills the float into its own first
 * argument's slot (entry ESP + 4) */
void mot_take_off(gchan *c, gplayer *a, const int32_t *d)
{
    if (!a->on_ground) return;
    float v = df(d);
    if (v == 0.0f) v = a->jump_v;                                     /* fucom 0: test 44h jp (NaN: kept) */
    a->vy = v;
    a->vy_prev = v;
    a->pos[1] = xf32((long double)v + a->pos[1]);
    a->on_ground = 0;
    c->unk_ba = 1;
}

/* FUN_00403440 (retn 8; funcid 22): on the ground, the dust request (unk_494 bit 0) */
void mot_dust(gchan *c, gplayer *a, const int32_t *d)
{
    if (a->on_ground) a->unk_494 |= 1u;
}

/* FUN_00403460 / YSF_00404a90 (retn 8; funcid 25): the actor's attack — 0x44c3c0 (hit_start: side 1 for kinds other than 13 up to 0x54
 * (unsigned), else 0; d6 tests, tag d7, d11, d12, radius d1, its atk_id, d9, d10, the player's sword or −1), then the
 * orbit (h d4, r d2, angle d3 degrees: fmul qword 0x52c010), the volume's h d5 and cyl d0, and +0x154 bit 2 with d8.
 * Retail spills d11 into its frame and d12 into its second argument's slot (entry ESP + 8) */
void mot_attack(gchan *c, gplayer *a, const int32_t *d)
{
    ghit_src *s = (ghit_src *)a;
    const uint32_t k = (uint32_t)a->kind;
#ifdef DE_GAME_YSF
    const int32_t side = k != 13 && (k < 0x54u || k > 0xa5u);
    const int32_t elem = k == 13 ? g_ymot_calls.sword() : -1;
    g_ymot_calls.hit(a,
#else
    const int32_t side = k != 13 && k <= 0x54u;
    const int32_t elem = k == 13 ? *g_gmotion.sword : -1;
    hit_start(a,
#endif
              side, d[6], d[7], df(d + 11), df(d + 12), df(d + 1), (int32_t)a->atk_id, d[9], d[10], elem);
    s->orbit_h = df(d + 4);
    s->orbit_r = df(d + 2);
    s->orbit_ang = xf32((long double)df(d + 3) * DEG_F);
    s->hit.cyl = d[0];
    s->hit.h = df(d + 5);
    if (d[8]) s->unk_154 |= 4;
}

/* FUN_00403530 / YSF_00404de0 (retn 0Ch; funcid 28): 0x4a8850 (the points d + 7, n − 7 of them, d0, the actor's position, d1..d3 as
 * flags, the colour: 0xFF550A00; enemy kinds 14..0x53 (unsigned) their record's +0xE0 | 0xFF000000, 0 for none). Retail
 * first takes cos and sin of d5 degrees + yaw (into its second argument's slot) and drops both: dead, not mirrored */
void mot_fx_a(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{
    uint32_t rgb = 0xff550a00u;
    const uint32_t k = (uint32_t)a->kind;
#ifdef DE_GAME_YSF
    if ((k >= 14 && k <= 0x53u) || (k >= 0xa6u && k <= 0xb0u)) {
        uint32_t v, i = k - 14;
        if (i > 0x53u) i -= 0x52u;
        memcpy(&v, (const uint8_t *)*g_gmotion.recs + i * 0x108u + 0xe0, 4);
        rgb = v ? v | 0xff000000u : 0;
    }
    if ((k == 0x36 || k == 0x37) && !(*g_ymot.equip & 0x8000u)) return;
#else
    if (k >= 14 && k <= 0x53u) {
        uint32_t v;
        memcpy(&v, (const uint8_t *)(*g_gmotion.recs + (k - 14)) + 0xe0, 4);   /* gai_rec +0xE0 */
        rgb = v ? v | 0xff000000u : 0;
    }
#endif
    g_gmotion_calls.fx_a(d + 7, (int32_t)(n - 7), d[0], a->pos, d[1] != 0, d[2] != 0, d[3] != 0, rgb);
}

/* FUN_004035e0 / YSF_00404ec0 (retn 0Ch; funcid 29): 0x4a87a0 (the points d + 7, n − 7, d0, the actor's position, d1..d3 as flags); the
 * same dropped cos / sin of d5 degrees + yaw first */
void mot_fx_b(gchan *c, gplayer *a, const int32_t *d, uint32_t n)
{
    g_gmotion_calls.fx_b(d + 7, (int32_t)(n - 7), d[0], a->pos, d[1] != 0, d[2] != 0, d[3] != 0);
}

/* FUN_00403c40 / YSF_004049d0 (retn 8; funcid 9): move_v x, z = speed d0 along the heading (the first player's less the view's yaw:
 * fsub dword, stored). Retail keeps the heading in its second argument's slot (entry ESP + 8) */
void mot_push(gchan *c, gplayer *a, const int32_t *d)
{
    const float spd = df(d);
    float h = a->heading;
    if (a == g_gmotion.players[0]) h = xf32((long double)h - g_lens->yaw);
    a->move_v[0] = xf32(x87_fcos(h) * spd);
    a->move_v[2] = xf32(x87_fsin(h) * spd);
}

#ifndef DE_GAME_YSF
/* FUN_00449020 (thiscall on the actor, retn 8): its sound effect id at its position (0x4432f0) — with `seen`, not while
 * its sprite is culled */
void act_se(gplayer *a, int32_t id, uint8_t seen)
{
    if (!seen || !a->culled) g_gmotion_calls.se_at(id, a->pos);
}
#endif

/* FUN_00403ec0 / YSF_00404d50 (retn 8; funcid 35): sound effect d0 — one played at a point (its record's byte 0 bit 4) through 0x449020
 * (a tail jump: seen 1), else 0x4432a0(d0, 0x400). Retail first takes cos and sin of d2 degrees + yaw (into its second
 * argument's slot) and drops both: dead, not mirrored */
void mot_se(gchan *c, gplayer *a, const int32_t *d)
{
    const int32_t id = d[0];
    if ((*g_gmotion.se_tab)[(uint32_t)id * 0x6cu] & 0x10) {
#ifdef DE_GAME_YSF
        g_ymot_calls.act_se(id, a);
        return;
    }
    const uint8_t *r = *g_gmotion.se_tab + (uint32_t)id * 0x6cu;      /* gs_play inlined */
    if (!(r[8] & 0x80)) {
        if (!*g_ymot.play_effect) return;
        if (g_ymot_calls.se_load(id) < 0) return;
    }
    g_ymot_calls.se_play(id, r[8] & 1, 0x400);
#else
        act_se(a, id, 1);
        return;
    }
    g_gmotion_calls.se(id, 0x400);
#endif
}

/* FUN_00490f40 / YSF_004ba940 (cdecl): a compare by op (unsigned; signed operands): 0 false, 1 <, 2 ==, 3 <=, 4 >, 5 !=, 6 >=, else true */
int32_t mot_cmp(int32_t a, uint32_t op, int32_t b)
{
    switch (op) {
    case 0: return 0;
    case 1: return a < b;
    case 2: return a == b;
    case 3: return a <= b;
    case 4: return a > b;
    case 5: return a != b;
    case 6: return a >= b;
    default: return 1;
    }
}

#ifndef DE_GAME_YSF
/* FUN_00445750 (cdecl; AL): item id worn — −1 none; 28..47 among the accessories, 16..27 among list_b (signed counts);
 * 0..3 the sword, 4..9 the shield, 10..15 the armour (the ranges unsigned) */
uint8_t ps_equipped(uint32_t id)
{
    const gmotion_refs *r = &g_gmotion;
    if (id == 0xffffffffu) return 0;
    if (id - 0x1cu <= 0x13u) {
        const int32_t n = *r->nacc;
        for (int32_t i = 0; i < n; i++)
            if ((uint32_t)r->acc[i] == id) return 1;
        return 0;
    }
    if (id - 0x10u <= 0xbu) {
        const int32_t n = *r->nlist_b;
        for (int32_t i = 0; i < n; i++)
            if ((uint32_t)r->list_b[i] == id) return 1;
        return 0;
    }
    if (id <= 3) return id == (uint32_t)*r->sword;
    if (id - 4u <= 5u) return id == (uint32_t)*r->shield;
    if (id - 10u <= 5u) return id == (uint32_t)*r->armor;
    return 0;
}
#endif

/* FUN_00402980 / YSF_004027a0 (thiscall, retn 0Ch): motion id's script dry-run from its start (register and mark 0, no state touched):
 * the waits (funcid 2) passed while the mark is within lo..hi (unsigned) summed — to its end or opcode 1; marks (5), the
 * register's tests (30, 31, 150..154, 183..217 but the writes) as the step's; every other funcid skipped. Quirk: the
 * divide-by-flag funcids 197 / 199 test the flag's index, not its value, for 0. Unknown motion: 0 */
int32_t mot_frames(gchan *c, int32_t id, uint32_t lo, uint32_t hi)
{
    const gmot_tab *t = c->tab;
    const gmot_ent *e = mot_entry(t, id);                             /* inlined: the same search */
    if (!e) return 0;
    const int32_t *code = (const int32_t *)(t->code + e->ofs);
    int32_t reg = 0, sum = 0;
    uint32_t mark = 0, pc = 0;
    while (pc < e->len) {
        const uint32_t ins = (uint32_t)code[pc++];
        const uint32_t op = ins >> 24;
        switch (op) {
        case 0: break;
        case 1: return sum;
        case 2: {
            const int32_t *d = code + pc;
            pc += ins & 0xfff;
            int32_t *p, *q;
            uint32_t v;
            switch ((ins >> 12) & 0xfff) {
            case 2: if (mark >= lo && mark <= hi) sum = (int32_t)((uint32_t)sum + (uint32_t)d[0]); break;
            case 5: mark = (uint32_t)d[0]; break;
            case 30: reg = d[0] == c->prev_id; break;
            case 31: reg = d[1] == *lvar(c, d[0]); break;
            case 150: reg = d[1] == *FLAG(d[0]); break;
            case 151: q = FLAG(d[1]); p = FLAG(d[0]); reg = *p == *q; break;
            case 152: reg = mot_cmp(*FLAG(d[0]), (uint32_t)d[1], d[2]); break;
            case 153: v = (uint32_t)*FLAG(d[2]); reg = mot_cmp(*FLAG(d[0]), (uint32_t)d[1], (int32_t)v); break;
            case 154: reg = mot_cmp(*FLAG(d[0]), (uint32_t)d[1], reg); break;
            case 183: reg = EQ_FRAMES((uint32_t)d[0]); break;
            case 184: case 185: reg = reg == *FLAG(d[0]); break;
            case 186: reg = mot_cmp(reg, (uint32_t)d[0], d[1]); break;
            case 187: reg = mot_cmp(reg, (uint32_t)d[0], *FLAG(d[1])); break;
            case 188: reg = d[0]; break;
            case 189: reg = *FLAG(d[0]); break;
            case 190: reg = (int32_t)((uint32_t)reg + (uint32_t)d[0]); break;
            case 191: reg = (int32_t)((uint32_t)reg + (uint32_t)*FLAG(d[0])); break;
            case 192: reg = (int32_t)((uint32_t)reg - (uint32_t)d[0]); break;
            case 193: reg = (int32_t)((uint32_t)reg - (uint32_t)*FLAG(d[0])); break;
            case 194: reg = (int32_t)((uint32_t)reg * (uint32_t)d[0]); break;
            case 195: reg = (int32_t)((uint32_t)reg * (uint32_t)*FLAG(d[0])); break;
            case 196:
                if (!(v = (uint32_t)d[0])) script_error(480 + LF, "FUNCID_REG_DIVINT: divide by 0");
                reg = (int32_t)((uint32_t)reg / v);
                break;
            case 197:                                                 /* the index tested (quirk) */
                if (!d[0]) script_error(489 + LF, "FUNCID_REG_DIVFLAG: divide by 0");
                reg = reg / *FLAG(d[0]);
                break;
            case 198:
                if (!(v = (uint32_t)d[0])) script_error(498 + LF, "FUNCID_REG_MODINT: divide by 0");
                reg = (int32_t)((uint32_t)reg % v);
                break;
            case 199:                                                 /* the index tested (quirk) */
                if (!d[0]) script_error(507 + LF, "FUNCID_REG_MODFLAG: divide by 0");
                reg = reg % *FLAG(d[0]);
                break;
            case 200: reg &= d[0]; break;
            case 201: reg &= *FLAG(d[0]); break;
            case 202: reg |= d[0]; break;
            case 203: reg |= *FLAG(d[0]); break;
            case 204: reg ^= d[0]; break;
            case 205: reg ^= *FLAG(d[0]); break;
            case 206: reg &= (int32_t)mot_shift((uint32_t)*FLAG(d[0]), d[1]); break;
            case 207: reg |= (int32_t)mot_shift((uint32_t)*FLAG(d[0]), d[1]); break;
            case 208: reg ^= (int32_t)mot_shift((uint32_t)*FLAG(d[0]), d[1]); break;
            case 209: reg = 0; break;
            case 210: reg = ~reg; break;
            case 211: reg = (int32_t)(0u - (uint32_t)reg); break;
            case 212: reg = (int32_t)((uint32_t)reg * (uint32_t)reg); break;
            case 213: reg = (int32_t)mot_shift((uint32_t)reg, d[0]); break;
            case 214: q = FLAG(d[1]); p = FLAG(d[0]); reg = *q & *p; break;
            case 215: q = FLAG(d[1]); p = FLAG(d[0]); reg = *q | *p; break;
            case 216: v = d[3] == *FLAG(d[2]); reg = (int32_t)(v & (uint32_t)(d[1] == *FLAG(d[0]))); break;
            case 217: v = d[3] == *FLAG(d[2]); reg = (int32_t)(v | (uint32_t)(d[1] == *FLAG(d[0]))); break;
            default: break;
            }
            break;
        }
        case 3: case 11: pc = (uint32_t)code[pc]; break;
        case 4: pc++; break;
        case 5: case 6: case 7: case 8: case 9: case 10: {
            const uint32_t to = (uint32_t)code[pc++];
            int take;
            switch (op) {
            case 5: take = reg < 0; break;
            case 6: take = reg == 0; break;
            case 7: take = reg <= 0; break;
            case 8: take = reg > 0; break;
            case 9: take = reg != 0; break;
            default: take = reg >= 0; break;
            }
            if (take) pc = to;
            break;
        }
        case 12: case 13: reg = 0; break;
        case 14: reg = code[pc++]; break;
        case 15: reg = (int32_t)((uint32_t)reg + (uint32_t)code[pc++]); break;
        case 16: reg = (int32_t)((uint32_t)reg - (uint32_t)code[pc++]); break;
        case 17: reg &= code[pc++]; break;
        case 18: reg |= code[pc++]; break;
        case 19: reg ^= code[pc++]; break;
        default: bad_op(700 + LF, op);
        }
    }
    return sum;
}

/* FUN_00404790 / YSF_00403180 (thiscall, retn 4): the channel's script step — a running wait counted down (still waiting: EAX the frames
 * left); else, unless an entry is forced (ent_ovr), from pc (0: the state cleared first) until a wait (funcid 2: EAX it),
 * an end (opcode 1: EAX the new pc) or the stop mark (funcid 5: pc back onto it, EAX that pc). Past the script's end the
 * motion chains to unk_7c (unk_80 when the id is 3) as 0x402930 + 0x402240 would (no next motion: EAX 0, or the count
 * when absent). The funcids are listed in the switch */
int32_t mot_step(gchan *c, gplayer *a)
{
    int32_t w = c->wait;
    if (w) {
        c->wait = --w;
        if (w) return w;
    }
    if (c->ent_ovr != -1) return 0;
    if (c->pc == 0) chan_clear(c);                                    /* inlined: memset, stop −1 */
    const gmot_ent *e = mot_entry(c->tab, c->id);
    if (!e) return 0;
    const int32_t *code = (const int32_t *)(c->tab->code + e->ofs);
    for (;;) {
        if (c->pc >= e->len) {                                        /* the next motion (inlined search, signed count) */
            const int32_t next = c->id == 3 ? c->unk_80 : c->unk_7c;
            const gmot_tab *t = c->tab;
            const int32_t n = t->head->n;
            if (n <= 0) return 0;
            int32_t i = 0;
            while (t->ents[i].id != next)
                if (++i >= n) return i;
            /* (retail tests the found entry's address for NULL: dead, the search read through it) */
            const int32_t old = c->id;
            c->pc = 0;
            c->wait = 0;
            c->reg = 0;
            c->prev_id = old;
            c->id = next;
            c->frame_ovr = 0;
            c->ani = t->head->ani;
            c->ent_ovr = -1;
            memset(&c->mark, 0, 0x40);
            c->stop = -1;
            e = mot_entry(c->tab, c->id);                             /* unchecked */
            code = (const int32_t *)(c->tab->code + e->ofs);
        }
        uint32_t pc = c->pc;
        const uint32_t ins = (uint32_t)code[pc];
        const uint32_t len = ins & 0xfff;
        const uint32_t op = ins >> 24;
        c->pc = ++pc;
        switch (op) {
        case 0: break;
        case 1: return (int32_t)pc;
        case 2: {
            const int32_t *d = code + pc;
            const uint32_t npc = pc + len;
            c->pc = npc;
            int32_t *p, *q;
            uint32_t v;
            switch ((ins >> 12) & 0xfff) {
#ifdef DE_GAME_YSF
            case 1: act_blend_col(a, (const float *)d, (const float *)(d + 3), df(d + 6), (uint32_t)d[7]); break;
            case 24:                                                  /* a gauge up by 0.8 d0 (at most 30000) while bit 5 */
                if (*g_ymot.gauge_on & 0x20) {
                    const float up = xf32((long double)df(d) * 0x1.99999ap-1);   /* qword 0x5632e0 (double)0.8f */
                    const float v = xf32((long double)up + *g_ymot.gauge);
                    *g_ymot.gauge = v;
                    if (!(v < 30000.0f) && v == v) *g_ymot.gauge = 30000.0f;     /* fcomp: test 1 jnz (NaN: kept) */
                }
                break;
            case 50: c->reg = a->unk_6e0; break;
#endif
            case 2: c->wait = d[0]; return d[0];                      /* wait */
            case 3: c->ani = d[0]; break;
            case 4: c->ent = d[0]; c->frame = (uint32_t)d[1]; break;
            case 5:                                                   /* mark */
                c->mark = d[0];
                if (c->stop != d[0]) break;
                c->pc = npc - len - 1;
                return (int32_t)c->pc;
            case 6: {                                                 /* go to motion d0 (if the table has it) */
                const int32_t id = d[0];
                const gmot_ent *e2 = mot_entry(c->tab, id);
                if (!e2) break;
                chan_set(c, id);
                chan_clear(c);                                        /* ECX still the channel (0x402930 keeps it) */
                e = mot_entry(c->tab, c->id);
                code = (const int32_t *)(c->tab->code + e2->ofs);
                break;
            }
            case 7: act_blend(a, (const float *)d, (const float *)(d + 3), df(d + 6), (uint32_t)d[7]); break;
            case 8: mot_take_off(c, a, d); break;
            case 9: mot_push(c, a, d); break;
            case 10: g_gmotion_calls.create(c, a, d, len); break;
            case 11: c->unk_b9 = d[0] != 0; break;
            case 12: c->unk_b8 = d[0] != 0; break;
            case 13: c->unk_b4 = d[0] != 0; c->can_jump = d[0] != 0; break;
            case 14: c->unk_b6 = d[0] != 0; break;
            case 15: c->unk_bc = d[0] != 0; break;
            case 16: c->can_jump = d[0] != 0; break;
            case 17: c->speed = df(d); break;
            case 18: c->unk_b7 = d[0] != 0; break;
            case 19: c->nohit = d[0] != 0; break;
            case 20: c->bias = df(d); break;
            case 21: c->dir_ofs = (uint32_t)d[0]; break;
            case 22: mot_dust(c, a, d); break;
            case 23: c->reg = a->on_ground; break;
            case 25: mot_attack(c, a, d); break;
            case 26: g_gmotion_calls.locus(c, a, d); break;
            case 27: g_gmotion_calls.effect(c, a, d); break;
            case 28: g_gmotion_calls.fx_a_p(c, a, d, len); break;
            case 29: g_gmotion_calls.fx_b_p(c, a, d, len); break;
            case 30: c->reg = d[0] == c->prev_id; break;
            case 31: c->reg = d[1] == *lvar(c, d[0]); break;
            case 32: *lvar(c, d[0]) = d[1]; break;
            case 33: p = lvar(c, d[0]); *p = (int32_t)((uint32_t)*p + (uint32_t)d[1]); break;
            case 34: p = lvar(c, d[0]); *p = (int32_t)((uint32_t)d[1] * (uint32_t)*p); break;
            case 35: g_gmotion_calls.se_p(c, a, d); break;
            case 36: g_gmotion_calls.footstep(a, (uint32_t)d[0]); break;
            case 37: g_gmotion_calls.spawn(c, a, d, len); break;
            case 150: c->reg = d[1] == *FLAG(d[0]); break;
            case 151: q = FLAG(d[1]); p = FLAG(d[0]); c->reg = *p == *q; break;
            case 152: c->reg = mot_cmp(*FLAG(d[0]), (uint32_t)d[1], d[2]); break;
            case 153: v = (uint32_t)*FLAG(d[2]); c->reg = mot_cmp(*FLAG(d[0]), (uint32_t)d[1], (int32_t)v); break;
            case 154: c->reg = mot_cmp(*FLAG(d[0]), (uint32_t)d[1], c->reg); break;
            case 155: *FLAG(d[0]) = d[1]; break;
            case 156: q = FLAG(d[1]); p = FLAG(d[0]); *p = *q; break;
            case 157: *FLAG(d[0]) = c->reg; break;
            case 158: p = FLAG(d[0]); *p = (int32_t)((uint32_t)*p + (uint32_t)d[1]); break;
            case 159: p = FLAG(d[0]); q = FLAG(d[1]); *p = (int32_t)((uint32_t)*p + (uint32_t)*q); break;
            case 160: p = FLAG(d[0]); *p = (int32_t)((uint32_t)*p - (uint32_t)d[1]); break;
            case 161: p = FLAG(d[0]); q = FLAG(d[1]); *p = (int32_t)((uint32_t)*p - (uint32_t)*q); break;
            case 162: p = FLAG(d[0]); *p = (int32_t)((uint32_t)d[1] * (uint32_t)*p); break;
            case 163: p = FLAG(d[0]); q = FLAG(d[1]); *p = (int32_t)((uint32_t)*q * (uint32_t)*p); break;
            case 164:
                if (!(v = (uint32_t)d[1])) script_error(978 + LS, "FUNCID_FLAG_DIVINT: divide by 0");
                p = FLAG(d[0]);
                *p = (int32_t)((uint32_t)*p / v);
                break;
            case 165: {
                const int32_t s = *FLAG(d[1]);
                if (!s) script_error(987 + LS, "FUNCID_FLAG_DIVFLAG: divide by 0");
                p = FLAG(d[0]);
                *p = *p / s;
                break;
            }
            case 166:
                if (!(v = (uint32_t)d[1])) script_error(996 + LS, "FUNCID_FLAG_MODINT: divide by 0");
                p = FLAG(d[0]);
                *p = (int32_t)((uint32_t)*p % v);
                break;
            case 167: {
                const int32_t s = *FLAG(d[1]);
                if (!s) script_error(1005 + LS, "FUNCID_FLAG_MODFLAG: divide by 0");
                p = FLAG(d[0]);
                *p = *p % s;
                break;
            }
            case 168: *FLAG(d[0]) &= d[1]; break;
            case 169: p = FLAG(d[0]); q = FLAG(d[1]); *p &= *q; break;
            case 170: *FLAG(d[0]) |= d[1]; break;
            case 171: p = FLAG(d[0]); q = FLAG(d[1]); *p |= *q; break;
            case 172: *FLAG(d[0]) ^= d[1]; break;
            case 173: p = FLAG(d[0]); q = FLAG(d[1]); *p ^= *q; break;
            case 174: p = FLAG(d[0]); *p &= (int32_t)mot_shift((uint32_t)*FLAG(d[1]), d[2]); break;
            case 175: p = FLAG(d[0]); *p |= (int32_t)mot_shift((uint32_t)*FLAG(d[1]), d[2]); break;
            case 176: p = FLAG(d[0]); *p ^= (int32_t)mot_shift((uint32_t)*FLAG(d[1]), d[2]); break;
            case 177: *FLAG(d[0]) = 0; break;
            case 178: p = FLAG(d[0]); *p = ~*p; break;
            case 179: p = FLAG(d[0]); *p = (int32_t)(0u - (uint32_t)*p); break;
            case 180: p = FLAG(d[0]); *p = (int32_t)((uint32_t)*p * (uint32_t)*p); break;
            case 181: p = FLAG(d[0]); *p = (int32_t)mot_shift((uint32_t)*p, d[1]); break;
            case 183: c->reg = EQ_STEP((uint32_t)d[0]); break;
            case 184: case 185: c->reg = c->reg == *FLAG(d[0]); break;
            case 186: c->reg = mot_cmp(c->reg, (uint32_t)d[0], d[1]); break;
            case 187: c->reg = mot_cmp(c->reg, (uint32_t)d[0], *FLAG(d[1])); break;
            case 188: c->reg = d[0]; break;
            case 189: c->reg = *FLAG(d[0]); break;
            case 190: c->reg = (int32_t)((uint32_t)c->reg + (uint32_t)d[0]); break;
            case 191: c->reg = (int32_t)((uint32_t)c->reg + (uint32_t)*FLAG(d[0])); break;
            case 192: c->reg = (int32_t)((uint32_t)c->reg - (uint32_t)d[0]); break;
            case 193: c->reg = (int32_t)((uint32_t)c->reg - (uint32_t)*FLAG(d[0])); break;
            case 194: c->reg = (int32_t)((uint32_t)d[0] * (uint32_t)c->reg); break;
            case 195: c->reg = (int32_t)((uint32_t)*FLAG(d[0]) * (uint32_t)c->reg); break;
            case 196:
                if (!(v = (uint32_t)d[0])) script_error(1130 + LS, "FUNCID_REG_DIVINT: divide by 0");
                c->reg = (int32_t)((uint32_t)c->reg / v);
                break;
            case 197: {
                const int32_t s = *FLAG(d[0]);
                if (!s) script_error(1139 + LS, "FUNCID_REG_DIVFLAG: divide by 0");
                c->reg = c->reg / s;
                break;
            }
            case 198:
                if (!(v = (uint32_t)d[0])) script_error(1148 + LS, "FUNCID_REG_MODINT: divide by 0");
                c->reg = (int32_t)((uint32_t)c->reg % v);
                break;
            case 199: {
                const int32_t s = *FLAG(d[0]);
                if (!s) script_error(1157 + LS, "FUNCID_REG_MODFLAG: divide by 0");
                c->reg = c->reg % s;
                break;
            }
            case 200: c->reg &= d[0]; break;
            case 201: c->reg &= *FLAG(d[0]); break;
            case 202: c->reg |= d[0]; break;
            case 203: c->reg |= *FLAG(d[0]); break;
            case 204: c->reg ^= d[0]; break;
            case 205: c->reg ^= *FLAG(d[0]); break;
            case 206: c->reg &= (int32_t)mot_shift((uint32_t)*FLAG(d[0]), d[1]); break;
            case 207: c->reg |= (int32_t)mot_shift((uint32_t)*FLAG(d[0]), d[1]); break;
            case 208: c->reg ^= (int32_t)mot_shift((uint32_t)*FLAG(d[0]), d[1]); break;
            case 209: c->reg = 0; break;
            case 210: c->reg = ~c->reg; break;
            case 211: c->reg = (int32_t)(0u - (uint32_t)c->reg); break;
            case 212: c->reg = (int32_t)((uint32_t)c->reg * (uint32_t)c->reg); break;
            case 213: c->reg = (int32_t)mot_shift((uint32_t)c->reg, d[0]); break;
            case 214: q = FLAG(d[1]); p = FLAG(d[0]); c->reg = *q & *p; break;
            case 215: q = FLAG(d[1]); p = FLAG(d[0]); c->reg = *q | *p; break;
            case 216: v = d[3] == *FLAG(d[2]); c->reg = (int32_t)(v & (uint32_t)(d[1] == *FLAG(d[0]))); break;
            case 217: v = d[3] == *FLAG(d[2]); c->reg = (int32_t)(v | (uint32_t)(d[1] == *FLAG(d[0]))); break;
            default: break;                                           /* 0, 1, 24, 38..149, 182, 218..: nothing */
            }
            break;
        }
        case 3: case 11: c->pc = (uint32_t)code[pc]; break;
        case 4: c->pc = pc + 1; break;
        case 5: case 6: case 7: case 8: case 9: case 10: {
            const uint32_t to = (uint32_t)code[pc];
            c->pc = pc + 1;
            const int32_t r = c->reg;
            int take;
            switch (op) {
            case 5: take = r < 0; break;
            case 6: take = r == 0; break;
            case 7: take = r <= 0; break;
            case 8: take = r > 0; break;
            case 9: take = r != 0; break;
            default: take = r >= 0; break;
            }
            if (take) c->pc = to;
            break;
        }
        case 12: case 13: c->reg = 0; break;
        case 14: c->reg = code[pc]; c->pc = pc + 1; break;
        case 15: c->reg = (int32_t)((uint32_t)c->reg + (uint32_t)code[pc]); c->pc = pc + 1; break;
        case 16: c->reg = (int32_t)((uint32_t)c->reg - (uint32_t)code[pc]); c->pc = pc + 1; break;
        case 17: c->reg &= code[pc]; c->pc = pc + 1; break;
        case 18: c->reg |= code[pc]; c->pc = pc + 1; break;
        case 19: c->reg ^= code[pc]; c->pc = pc + 1; break;
        default: bad_op(1354 + LS, op);
        }
    }
}

/* FUN_00405d30 / YSF_00402620 (thiscall, retn 8): the script run up to mark k — nothing (EAX 0) with an entry forced, at k already, or
 * the motion unknown; else no stop mark, and while pc is within the script, the mark not k and the motion the same, the
 * pending wait taken (summed: EAX) and a step run (0x404790); more than 101 steps throw ("AniScript infinite loop?", line
 * 335: the actor's kind, the stop mark, the mark, k) */
int32_t mot_start(gchan *c, gplayer *a, int32_t k)
{
    if (c->ent_ovr != -1) return 0;
    if (c->mark == k) return 0;
    const int32_t id = c->id;
    const gmot_ent *e = mot_entry(c->tab, id);
    if (!e) return 0;
    c->stop = -1;
    uint32_t sum = 0, n = 0;
    while (c->pc < e->len) {
        if (c->mark == k || id != c->id) break;
        sum += (uint32_t)c->wait;
        c->wait = 0;
        g_gmotion_calls.step_p(c, a);
        if (n++ > 100) {
            char buf[308];
#ifdef DE_GAME_YSF
            snprintf(buf, sizeof buf, "AniScript infinite loop? Cast:%d StopMark:%d, CurMark%d, Mark:%d ActionID%d\r\n",   /* 0x554d30 */
                     (int)a->kind, (int)c->stop, (int)c->mark, (int)k, (int)c->id);
            rt_throw(354, SRC, buf);
#else
            snprintf(buf, sizeof buf, "AniScript infinite loop? Cast:%d StopMark:%d, CurMark%d, Mark:%d\r\n",   /* .rdata
                                                                                                               * 0x52c148 */
                     (int)a->kind, (int)c->stop, (int)c->mark, (int)k);
            rt_throw(335, SRC, buf);
#endif
        }
    }
    return (int32_t)sum;
}
