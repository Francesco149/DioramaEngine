/* ghit.c — the attack hit test. See ghit.h. x87: each retail `fstp dword` forced (xf32); compares as retail orders them
 * (each one's NaN case noted where it decides). The class reads are retail's virtual `call [vt]` (slot 0): every class's
 * slot 0 is 0x426bf0 (`mov al, [ecx+10h]`), so the byte is read directly. */
#include "ghit.h"
#include "crandom.h"
#include "crt.h"
#include "gmath.h"
#include "gactpush.h"
#include "rgoxx.h"
#include "rtext.h"
#include <math.h>
#include <string.h>

static gplayer *s_players[3];
static void *s_recs_none[1];
static gpool s_recs = { .live = s_recs_none };
static float s_crit_rate;
static int32_t s_sword = -1;
static uint8_t s_blood;
static uint32_t s_crit_once;
static float s_crit_rgb[3];
ghit_refs g_ghit = { s_players, &s_recs, &s_crit_rate, &s_sword, &s_blood, &s_crit_once, s_crit_rgb, "CRITICAL" };

/* PORT-DEBT(ghit-calls, stub, 0x46ce00): the damage and what follows a hit (0x46e930, 0x46db80, 0x46ce00, 0x44fea0,
 * 0x4aaa60, 0x4d3dc0, 0x429a20, 0x4432f0, 0x46cc50, 0x46cd10, 0x48fb20) are not ported, nor in this draft the
 * port's own build hits nothing */
static void no_boost(float v, int32_t scaled) {}
static int32_t no_hurt(ghit_src *a, gplayer *t, gcoll_hit *h) { return 0; }
static int32_t no_damage(ghit_src *a, ghit_tgt *t, float atk_add, float dmg_min, int32_t element, int32_t crit) { return 0; }
static uint8_t no_blood(uint32_t kind, uint32_t rgb, int32_t a3, int32_t a4, float a5, float a6, const float *at, float a8,
                        int32_t a9, int32_t a10) { return 0; }
static int32_t no_cue(int32_t k) { return 0; }
static void *no_fx(int32_t id, const float *at, const float *a3, const float *a4, int32_t a5, int32_t a6, const void *a7,
                   float a8, float a9, int32_t a10, int32_t a11, int32_t a12) { return 0; }
static void no_se(int32_t id, const float *at) {}
static void no_text(ghit_tgt *t, const char *s, int32_t rgb) {}
static void no_number(int32_t v, const float *at, int32_t a3) {}
static int32_t no_particle(ghit_tgt *t, int32_t a, int32_t b, const float *at) { return 0; }
ghit_calls g_ghit_calls = { no_boost, no_hurt, no_hurt, no_damage, no_boost, no_blood, no_cue, no_fx, no_se, no_text, no_fx, no_se,
                            no_number, no_particle, hit_player, hit_actor, hit_object };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* the shared head of 0x46ee90 / 0x46efb0 past their own tests: the attacker's hit volume against the actor's — exact: the
 * angle atan2(dz, dx) and squared distance ((dz² + dx²) + dy²) between their centres, no test; else 0x46c450 — and the
 * actor's contact list not yet holding it (0x46ca80) */
static int actor_contact(ghit_src *a, gplayer *t, int32_t exact, gcoll_hit *h)
{
    if (exact) {
        const float dx = xf32((long double)t->coll.at[0] - a->hit.at[0]);
        h->a = &a->hit;
        h->b = &t->coll;
        const float dy = xf32((long double)t->coll.at[1] - a->hit.at[1]);
        const float dz = xf32((long double)t->coll.at[2] - a->hit.at[2]);
        h->ang = xf32(crt_atan2(dz, dx));                              /* st1 dz, st0 dx */
        h->depth = xf32(((long double)dz * dz + (long double)dx * dx) + (long double)dy * dy);
    } else if (!coll_test(h, &a->hit, &t->coll)) return 0;
    return !contact_seen(t, a, &a->hit);
}

/* FUN_0046ee90: a player hit — live (volume bit 7), at least 1 HP (1 > hp: no; NaN: on), not in a no-hit motion, the
 * player himself (kind 13) not still in his no-hit count; touching and new (exact: no test); the player's hit fills the
 * worn sword's boost gauge (0x44fea0: 50); the damage (0x46e930) is the result */
int32_t hit_player(ghit_src *a, gplayer *t, int32_t exact)
{
    if (!(t->coll.flags & 0x80)) return 0;
    if (1.0f > t->stats.hp) return 0;                                   /* fld1; fcomp hp; test ah, 41h: jz */
    if (t->spr.nohit) return 0;
    if (t->kind == 13 && t->no_hit) return 0;
    gcoll_hit h;
    if (!actor_contact(a, t, exact, &h)) return 0;
    if (t->kind == 13) g_ghit_calls.pl_boost(50.0f, 1);                 /* .rdata 0x531508 */
    return g_ghit_calls.pl_hurt(a, t, &h);
}

/* FUN_0046efb0: an actor hit — live, at least 1 HP (NaN: on), touching and new; the damage (0x46db80) is the result */
int32_t hit_actor(ghit_src *a, gplayer *t, int32_t exact)
{
    if (!(t->coll.flags & 0x80)) return 0;
    if (1.0f > t->stats.hp) return 0;                                   /* jz (NaN: on) */
    gcoll_hit h;
    if (!actor_contact(a, t, exact, &h)) return 0;
    return g_ghit_calls.act_hurt(a, t, &h);
}

static inline uint8_t *boss_of(int k) { return (uint8_t *)g_gobj.pool[k].live[0]; }
static inline void boss_flash(uint8_t *b, uint32_t off) { *(float *)(b + off) = 1.65f; }   /* .rdata 0x530ff0 */

/* FUN_0046d370: a volume's owner hit — live, at least 1 HP (NaN: on); touching (exact: no test, the angle alone) and new.
 * Whose hit: an actor's own, a sword trail's (GoLocusSword) owner's (both: knock-back), else the player's (none: no hit).
 * Critical when rand % 100 ≤ floor(0x579a78) + 1 (signed); the damage 0x46ce00. A GoXx of sub 16 (a boss's weak spot):
 * an actor's hit (motion class not 0 / 5) fills the boost gauge; knock-back 0.14 (a boss's 0.11), sound 100 (boss 8: none);
 * its boss, hurt, flashes (1.65: bosses 1, 2, 3, 4, 7, 8) and bosses 1, 2, 7 bleed (BloodyEffectLevel > 1: 0x4aaa60 half a
 * unit toward the hitter); the fifth boss's capped parts take 1, its others none from an actor's or a sword trail's hit
 * while the boss's +0x254 and the PLAYER's yaw (0x4e5b90) are π/3 or more apart; the damage summed. No damage: sound 65
 * (a mesh: no number). Positive damage:
 * a critical's cue, effect (by sword: 248 / 247 / 249, else 250), sound 80 and "CRITICAL"; the HP down by it (below 1: 0).
 * The hitter knocked back along the hit's angle; a spark (151) on the target's surface toward the attacker's volume, the
 * sound, the damage number, a particle's own hit (0x48fb20). 1. */
int32_t hit_object(ghit_src *a, ghit_tgt *t, int32_t exact)
{
    if (!(t->coll.flags & 0x80)) return 0;
    if (1.0f > t->hp) return 0;                                         /* jz (NaN: on) */
    gcoll_hit h;                                                        /* exact: depth left as it was (unread) */
    if (exact) {
        const float dx = xf32((long double)t->coll.at[0] - a->hit.at[0]);
        h.a = &a->hit;
        h.b = &t->coll;
        const float dz = xf32((long double)t->coll.at[2] - a->hit.at[2]);
        h.ang = xf32(crt_atan2(dz, dx));
    } else if (!coll_test(&h, &a->hit, &t->coll)) return 0;
    if (contact_seen((gplayer *)t, a, &a->hit)) return 0;
    uint8_t own = 0;
    gplayer *who;
    if (a->cls == 1) {
        who = (gplayer *)a;
        own = 1;
    } else if (a->cls == 11) {
        who = a->owner;
        own = 1;
    } else
        who = g_ghit.players[0];
    if (!who) return 0;
    const int32_t fl = crt_ftol(xf32(floor(*g_ghit.crit_rate)));   /* fstp qword; fstp dword; ftol */
    const int32_t roll = (int32_t)random_u15() % 100;
    const int32_t crit = roll <= (int32_t)((uint32_t)fl + 1u);
    int32_t dmg = g_ghit_calls.damage(a, t, a->atk_add, a->dmg_min, a->element, crit);
    float knock = 0.0f;
    int32_t se = -1;
    uint8_t quiet = 0, sound = 1;
    if (t->cls == 19) {
        if (t->sub == 16) {
            if (own) {
                const int32_t m = who->mot_class;
                if (m != 5 && m != 0) g_ghit_calls.spot_boost(50.0f, 1);
            }
            if (t->quiet) quiet = 1;
            knock = 0.14f;                                              /* .rdata 0x53144c */
            uint32_t rgb = 0;
            se = 100;
            float by = 0.0f;
            uint8_t *b;
            switch ((uint32_t)t->boss) {
            case 0:
                if ((b = boss_of(GP_BOSS1)) && dmg > 0) {
                    rgb = 0xff300038u;
                    boss_flash(b, 0x2c8);
                    by = 2.5f;
                }
                knock = 0.11f;                                          /* .rdata 0x5312ac */
                break;
            case 1:
                if ((b = boss_of(GP_BOSS2)) && dmg > 0) {
                    rgb = 0xff481c28u;
                    boss_flash(b, 0x218);
                    by = 0.5f;
                }
                knock = 0.11f;
                break;
            case 2:
                if ((b = boss_of(GP_BOSS3)) && dmg > 0) boss_flash(b, 0x21c);
                knock = 0.11f;
                break;
            case 3:
                if ((b = boss_of(GP_BOSS4)) && dmg > 0) boss_flash(b, 0x358);
                knock = 0.11f;
                break;
            case 4:
                if ((b = boss_of(GP_BOSS5))) {
                    if (t->one) {
                        if (dmg > 0) dmg = 1;
                    } else if (own) {
                        const gplayer *p0 = g_ghit.players[0];
                        /* the boss's +0x254 vs the player's yaw; fcomp qword .rdata 0x531678 (double)(float)(π/3): test ah, 1;
                         * jnz (below or NaN: kept) */
                        if (ang_delta(*(const float *)(b + 0x254), p0->yaw) >= 0x1.0c1524p+0) {
                            knock = 0.11f;
                            dmg = 0;
                            break;
                        }
                    }
                }
                knock = 0.11f;
                break;
            case 6:
                if ((b = boss_of(GP_BOSS7)) && dmg > 0) {
                    rgb = 0xff2c0038u;
                    boss_flash(b, 0x298);
                    by = 0.6f;                                          /* .rdata 0x5313f4 */
                }
                knock = 0.11f;
                break;
            case 7:
                if ((b = boss_of(GP_BOSS8)) && dmg > 0) boss_flash(b, 0x1fb8);
                knock = 0.11f;
                break;
            case 8: sound = 0; break;
            default: break;                                             /* 5, above 8 (unsigned) */
            }
            t->dealt = xf32((long double)dmg + t->dealt);               /* fild */
            if (rgb && *g_ghit.blood > 1) {
                float v[3];
                const float dx = xf32((long double)who->pos[0] - t->pos[0]);
                const float dy = xf32((long double)who->pos[1] - t->pos[1]);
                const float dz = xf32((long double)who->pos[2] - t->pos[2]);
                v[0] = dx, v[1] = dy, v[2] = dz;
                const float len = vec3_length(v);
                if (len != 0.0f) {                                      /* fucom: test ah, 44h; jnp (NaN: scaled) */
                    const float k = xf32(0.5L / len);                   /* fdivr qword .rdata 0x52dab8 */
                    v[0] = xf32((long double)dx * k);
                    v[2] = xf32((long double)k * dz);
                }
                float p[3];
                p[0] = xf32((long double)t->pos[0] + v[0]);
                p[2] = xf32((long double)t->pos[2] + v[2]);
                p[1] = by;
                g_ghit_calls.blood(5, rgb, 2, 24, 0.85f, 2.8f, p, 2.8f, 0, 0);   /* .rdata 0x53166c, 0x531670 */
            }
        }
    } else if (t->cls == 13 && !dmg)
        quiet = 1;
    if (!dmg)
        se = 65;
    else if (dmg > 0) {                                                 /* jle: below 0 left */
        if (crit) {
            g_ghit_calls.crit_cue(1);
            const int32_t sw = *g_ghit.sword;
            const int32_t id = sw == 0 ? 248 : sw == 1 ? 247 : sw == 2 ? 249 : 250;
            if (!(*g_ghit.crit_once & 1)) {
                *g_ghit.crit_once |= 1;
                g_ghit.crit_rgb[0] = 0.5f;                              /* .rdata 0x52c64c */
                g_ghit.crit_rgb[1] = 0.5f;
                g_ghit.crit_rgb[2] = 0.5f;
            }
            const float zero[3] = { 0.0f, 0.0f, 0.0f };                /* .rdata 0x537390 */
            g_ghit_calls.crit_fx(id, t->pos, zero, g_ghit.crit_rgb, 0, 1, &t->max_hp, 0.0f, 1.0f, 0, 0, -1);
            g_ghit_calls.crit_se(80, who->pos);
            g_ghit_calls.crit_text(t, g_ghit.critical, 0xffaa);
        }
        t->hp = xf32((long double)t->hp - dmg);                         /* fisub */
    }
    if (1.0f > t->hp) t->hp = 0.0f;                                     /* test ah, 41h; jnz (NaN: kept) */
    if (own) {
        const float kx = xf32(x87_fcos(h.ang) * knock);                 /* 0x46c3d0 */
        const float kz = xf32(x87_fsin(h.ang) * knock);                 /* 0x46c3c0 */
        who->move_v[0] = xf32((long double)who->move_v[0] - kx);
        who->move_v[2] = xf32((long double)who->move_v[2] - kz);
    }
    float p[3], n[3];
    memcpy(p, t->pos, 12);
    const gcoll *ca = h.a, *cb = h.b;
    n[0] = xf32((long double)ca->at[0] - cb->at[0]);
    n[1] = xf32((long double)ca->at[1] - cb->at[1]);
    n[2] = xf32((long double)ca->at[2] - cb->at[2]);
    vec3_normalize(n, n);
    const float r = cb->r;
    const float ox = xf32((long double)n[0] * r);
    const float oy = xf32((long double)n[1] * r);
    const float oz = xf32((long double)r * n[2]);
    p[0] = xf32((long double)ox + p[0]);
    p[1] = xf32((long double)p[1] + oy);
    p[2] = xf32((long double)p[2] + oz);
    const float one[3] = { 1.0f, 1.0f, 1.0f };                          /* .rdata 0x537380 */
    const float zero[3] = { 0.0f, 0.0f, 0.0f };                         /* .rdata 0x537390 */
    g_ghit_calls.spark(151, p, zero, one, 0, 0, NULL, 0.0f, 1.0f, 0, 0, -1);
    if (se != -1 && sound) g_ghit_calls.hit_se(se, p);
    if (!quiet) g_ghit_calls.number(dmg, t->pos, -1);
    if (t->cls == 14) g_ghit_calls.particle_hit(t, 0, 0, p);
    return 1;
}

/* the bosses' weak-spot slots 0x46f0a0 walks (each boss pool's live[0]; non-zero slots hit-tested in order) */
static const struct { uint8_t pool; uint16_t off; uint8_t n; } k_spots[7] = {
    { GP_BOSS1, 0x3ac, 13 }, { GP_BOSS2, 0x2d4, 1 }, { GP_BOSS3, 0x300, 5 }, { GP_BOSS4, 0x470, 25 },
    { GP_BOSS5, 0x314, 9 },  { GP_BOSS7, 0x358, 6 }, { GP_BOSS8, 0x2178, 34 },
};

/* FUN_0044c3c0: arms the attacker's hit volume — live with side's flags and mask (0: 0x82 / 0x38, else 0x90 / 0x07), radius
 * r, at its position, a sphere (h, cyl 0), contact key id / tag a; atk_add b, +0x13C c, +0x140 d, element f, +0x143 e; the
 * orbit (0, 0.75, 0: .rdata 0x52dd54); n tests left, +0x154 0. The floats through x87 (fld / fstp dword) */
void hit_start(void *o, int32_t side, int32_t n, int32_t a, float b, float c, float r, int32_t id, int32_t d, int32_t e, int32_t f)
{
    ghit_src *s = o;
    s->hit.r = xf32(r);
    s->hit.at[0] = s->pos[0];
    s->hit.h = 0.0f;
    s->hit.at[1] = s->pos[1];
    s->orbit_ang = 0.0f;
    s->orbit_r = 0.75f;
    s->hit.at[2] = s->pos[2];
    s->hit.id = (uint32_t)id;
    s->orbit_h = 0.0f;
    s->hit.tag = (uint32_t)a;
    s->atk_add = xf32(b);
    s->unk_140 = (uint8_t)d;
    s->unk_13c = xf32(c);
    s->element = (uint8_t)f;
    s->left = n;
    s->hit.cyl = 0;
    s->unk_154 = 0;
    s->unk_143 = (uint8_t)e;
    if (side == 0) {
        s->hit.flags = 0x82u;
        s->hit.mask = 0x38u;
    } else {
        s->hit.flags = 0x90u;
        s->hit.mask = 0x07u;
    }
}

/* FUN_0046f0a0: the attacker's hit test while its count lasts (0: none; else down by 1 unless −1). Given a point, its hit
 * volume first goes to the point raised by orbit_h, orbit_r out at the angle orbit_ang + r (the cosine table by
 * ftol(angle × 256/2π), sine 64 back). `players`: the players present (0x578a80 [3], compacted) through 0x46ee90; else the
 * live actors sharing a bit with its mask but itself (0x46efb0), the records of 0x57356c, the bosses' weak spots, the live
 * meshes sharing a bit (0x46d370) — each list's count, live array and the mask read once before it. Any hit: 1. */
int32_t hit_test(int32_t players, void *src, const float *at, float r)
{
    ghit_src *s = src;
    const int32_t left = s->left;
    if (!left) return 0;
    if (left != -1) s->left = left - 1;
    if (at) {
        const float ang = xf32((long double)s->orbit_ang + r);
        const int32_t i = crt_ftol((long double)ang * 0x1.45f306p+5);  /* .rdata 0x52f8c0 (double)(float)(256 / 2π) */
        s->hit.at[0] = xf32((long double)g_cos256[(uint32_t)i & 0xff] * s->orbit_r + at[0]);
        s->hit.at[2] = xf32((long double)g_cos256[((uint32_t)i - 64u) & 0xff] * s->orbit_r + at[2]);
        s->hit.at[1] = xf32((long double)s->orbit_h + at[1]);
    }
    int32_t res = 0;
    if (players) {
        gplayer *pl[3] = { NULL, NULL, NULL }, *q;
        uint32_t n = 0;
        if ((q = g_ghit.players[0])) pl[0] = q, n = 1;
        if ((q = g_ghit.players[1])) pl[n++] = q;
        if ((q = g_ghit.players[2])) pl[n++] = q;
        for (uint32_t k = 0; k < n; k++)
            if (g_ghit_calls.test_player(s, pl[k], 0)) res = 1;
        return res;
    }
    const gpool *P = &g_gobj.pool[GP_ACTOR];
    uint32_t n = P->n;
    const uint32_t mask = s->hit.mask;
    void *const *live = P->live;
    for (uint32_t k = 0; k < n; k++) {
        gplayer *t = live[k];
        if ((t->coll.flags & mask) && (void *)t != src && g_ghit_calls.test_actor(s, t, 0)) res = 1;
    }
    n = g_ghit.recs->n;
    live = g_ghit.recs->live;
    for (uint32_t k = 0; k < n; k++)
        if (g_ghit_calls.test_object(s, *(ghit_tgt *const *)live[k], 0)) res = 1;
    for (int j = 0; j < 7; j++) {
        uint8_t *b = boss_of(k_spots[j].pool);
        if (!b) continue;
        ghit_tgt *const *slot = (ghit_tgt *const *)(b + k_spots[j].off);
        for (uint32_t k = 0; k < k_spots[j].n; k++) {
            ghit_tgt *t = slot[k];
            if (t && g_ghit_calls.test_object(s, t, 0)) res = 1;
        }
    }
    P = &g_gobj.pool[GP_MESH];
    n = P->n;
    live = P->live;
    for (uint32_t k = 0; k < n; k++) {
        ghit_tgt *t = live[k];
        const uint32_t f = t->coll.flags;
        if ((f & 0x80) && (f & mask) && g_ghit_calls.test_object(s, t, 0)) res = 1;
    }
    return res;
}
