/* gactpush.c — GoActor's push-apart. See gactpush.h. x87: each retail `fstp dword` forced (xf32); the strengths' factors
 * and their floor are doubles of floats (fmul / fcom qword: .rdata 0x530fe8 (double)0.7f, 0x530f98 (double)1.05f,
 * 0x52fd50 (double)0.025f); the table angle's ftol is __ftol2_sse (crt_ftol). fsin / fcos are retail's stdcall wrappers
 * FUN_0044c3a0 / FUN_0044c3b0 (0x44c4b0's) and FUN_0046c3d0 (0x46c450's fcos): fld the float, fsin / fcos, st0 back —
 * x87_fsin / x87_fcos (gmath.h) inline. */
#include "gactpush.h"
#include "crt.h"
#include "gmath.h"
#include "rtext.h"

#ifdef DE_GAME_YSF
static int32_t s_party[3];
static gplayer *s_players[4];
#else
static int32_t s_party;
static gplayer *s_players[3];
#endif
gactpush_refs g_gactpush = {
#ifdef DE_GAME_YSF
    s_party,
#else
    &s_party,
#endif
    s_players, g_cos256 };

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

#define K07 0x1.666666p-1                 /* .rdata 0x530fe8: (double)0.7f */
#define K105 0x1.0cccccp+0                /* .rdata 0x530f98: (double)1.05f */
#define KMIN 0x1.99999ap-6                /* .rdata 0x52fd50: (double)0.025f */
#define KTURN 0x1.45f306p+5               /* .rdata 0x52f8c0: (double)(float)(128/π), table steps a radian */

/* one node pair, q − p = (dx, dy, dz): 1 when they overlap (*depth: two spheres' squared distance, else 0). Spheres: within
 * the radii's sum (3D). Else within it in xz first (fcompp rr, d2: `test ah, 1; jnz` next); two cylinders: dy within the
 * half-heights' sum; a sphere and a cylinder: dy within the cylinder's half-height, or past its cap by t ≤ the sphere's
 * radius with (the cylinder's radius + |cos atan2(t, the sphere's radius)|)² ≥ the xz distance² (a bare cosine added to a
 * radius: retail's). Every compare ordered (NaN: no hit; a NaN dy takes the below-centre branch: fcom dy, 0 sets C0) */
static int pair_hit(const gcoll *p, const gcoll *q, float dx, float dy, float dz, float *depth)
{
    float d2 = xf32((long double)dx * dx + (long double)dz * dz);
    float rr = xf32((long double)q->r + p->r);
    rr = xf32((long double)rr * rr);
    *depth = 0.0f;
    if (!q->cyl && !p->cyl) {
        d2 = xf32((long double)dy * dy + d2);
        if (!(rr >= d2)) return 0;                                     /* fcomp rr, d2: `test ah, 1; je` hit */
        *depth = d2;
        return 1;
    }
    if (!(rr >= d2)) return 0;
    if (q->cyl && p->cyl) {
        const long double hs = (long double)q->h + p->h;               /* (unstored: fld, fadd) */
        if (dy >= 0.0f) return xf32((long double)dy - hs) <= 0.0f;     /* `test ah, 41h; jnp` hit */
        return xf32((long double)dy + hs) >= 0.0f;                     /* `test ah, 1; je` hit */
    }
    const gcoll *cy = q->cyl ? q : p, *sp = q->cyl ? p : q;
    float t;
    if (dy >= 0.0f) {
        t = xf32((long double)dy - cy->h);
        if (t <= 0.0f) return 1;                                       /* `test ah, 41h; jp` past the cap */
    } else {
        t = xf32((long double)dy + cy->h);
        if (t >= 0.0f) return 1;                                       /* `test ah, 1; je` hit */
        t = xf32(-(long double)t);                                     /* fchs */
    }
    if (!(sp->r >= t)) return 0;                                       /* fcomp r, t: `test ah, 1; jnz` next */
    const float ang = xf32(crt_atan2(t, sp->r));                       /* _CIatan2 0x4fb33a: st1 t, st0 r */
    const float c = xf32(__builtin_fabsl(x87_fcos(ang)));              /* 0x46c3d0, fabs */
    const float e = xf32((long double)cy->r + c);
    const float e2 = xf32((long double)e * e);
    return e2 >= d2;                                                   /* fcompp e², d2: `test ah, 1; je` hit */
}

/* FUN_0046c450 / YSF_00479ed0: the first overlapping node pair of chains a × b (a's nodes outer, b's inner; pair_hit): its depth, the
 * angle atan2(dz, dx) from a's node to b's, 1; none: depth FLT_MAX, 0 (a and b stored either way) */
int32_t coll_test(gcoll_hit *out, const gcoll *a, const gcoll *b)
{
    out->depth = 0x1.fffffep+127f;                                     /* .rdata 0x52f8d8 FLT_MAX */
    out->a = a;
    out->b = b;
    if (!a) return 0;
    for (const gcoll *p = a; p; p = p->next)
        for (const gcoll *q = b; q; q = q->next) {
            const float dx = xf32((long double)q->at[0] - p->at[0]);
            const float dz = xf32((long double)q->at[2] - p->at[2]);
            const float dy = xf32((long double)q->at[1] - p->at[1]);
            float depth;
            if (!pair_hit(p, q, dx, dy, dz, &depth)) continue;
            out->depth = depth;
            out->ang = xf32(crt_atan2(dz, dx));                        /* st1 dz, st0 dx */
            out->b = b;
            out->a = a;
            return 1;
        }
    return 0;
}

/* FUN_0046ca80 / YSF_0047ac70: the actor's contact list holds c's id in a tagged slot: 1; else c's id and tag go into the first untagged
 * slot (none: dropped), 0. `other` is unread (0x44c4b0 passes the actor's own volume as c) */
uint8_t contact_seen(gplayer *a, const void *other, const gcoll *c)
{
    const uint32_t n = a->ncontact;
    if (!n) return 0;
    uint32_t i;
    for (i = 0; i < n; i++)
        if (a->contacts[i].tag && a->contacts[i].id == c->id) break;
    if (i != n) return 1;
    for (i = 0; i < n; i++)
        if (!a->contacts[i].tag) {
            a->contacts[i].id = c->id;
            a->contacts[i].tag = c->tag;
            return 0;
        }
    return 0;
}

/* every GoBase's volume at +0xA0 */
static inline gcoll *coll_of(void *o) { return (gcoll *)((uint8_t *)o + 0xa0); }

/* volume c (object o's) against the actor's: live (bit 7) and sharing a bit with the actor's mask, overlapping (0x46c450;
 * *ang the hit's angle), and the contact list (0x46ca80) not yet holding the actor's OWN volume's id */
static int touches(gplayer *a, const void *o, const gcoll *c, float *ang)
{
    const uint32_t f = c->flags;
    if (!(f & 0x80) || !(a->coll.mask & f)) return 0;
    gcoll_hit h;
    if (!coll_test(&h, &a->coll, c)) return 0;
    if (contact_seen(a, o, &a->coll)) return 0;
    *ang = h.ang;
    return 1;
}

/* the push's strength: push_k × k (a float), at least 0.025 (fcom(p) (double)0.025f, `test ah, 5; jp`: NaN kept) */
static float push_w(const gplayer *a, double k)
{
    const float w = xf32((long double)a->push_k * k);
    return w < KMIN ? 0.025f : w;                                      /* .rdata 0x52fee8 */
}

/* pushed back off a non-actor volume: the table's cosine and sine of the angle (×256/2π, truncated), the velocity's x, z
 * zeroed, push_v −= (cos, sin) × w */
static void push_back_tab(gplayer *a, float ang)
{
    const float w = push_w(a, K105);
    const uint32_t i = (uint32_t)crt_ftol((long double)ang * KTURN);
    const float c = g_gactpush.cos256[i & 0xff];
    const float s = g_gactpush.cos256[(i - 64u) & 0xff];
    a->move_v[0] = 0.0f;
    a->move_v[2] = 0.0f;
    a->push_v[0] = xf32((long double)a->push_v[0] - xf32((long double)c * w));
    a->push_v[2] = xf32((long double)a->push_v[2] - xf32((long double)w * s));
}

/* the same through the x87 fcos / fsin of the angle (the fifth boss's) */
static void push_back_trig(gplayer *a, float ang)
{
    const float w = push_w(a, K105);
    const float dx = xf32(x87_fcos(ang) * w);                          /* 0x44c3b0 */
    const float dz = xf32(x87_fsin(ang) * w);                          /* 0x44c3a0 */
    a->move_v[0] = 0.0f;
    a->move_v[2] = 0.0f;
    a->push_v[0] = xf32((long double)a->push_v[0] - dx);
    a->push_v[2] = xf32((long double)a->push_v[2] - dz);
}

/* a pool's first object (a boss), its volume at +0xA0 */
static void push_off_first(gplayer *a, int pool)
{
    void *o = g_gobj.pool[pool].live[0];
    float ang;
    if (o && touches(a, o, coll_of(o), &ang)) push_back_tab(a, ang);
}

#ifdef DE_GAME_YSF
/* o a companion (players 1..3) while its flag (0x5c58e0 [3]) is on */
static int companion(const gplayer *o)
{
    const gactpush_refs *g = &g_gactpush;
    for (int k = 0; k < 3; k++)
        if (g->party[k] && o == g->players[k + 1]) return 1;
    return 0;
}

/* YSF_00431600 (ESI the actor; Ys VI 0x44c4b0): a companion counts for the player's side, and an actor of the player's side moves only
 * them; one with flags16c bit 25 stays put off kinds 0x56, 0x6B, 0x90 (its push of them stands). The bosses: 1..4 and 7 (three volumes at
 * +0x744) by the table, the fifth (once per set dword of four at +0x360) and the eighth (while +0x2D0) by the x87 */
void act_push(gplayer *a)
{
    if (!(a->coll.flags & 0x80)) return;
    float ang;
    const uint32_t na = g_gobj.pool[GP_ACTOR].n;
    void **actors = g_gobj.pool[GP_ACTOR].live;
    for (uint32_t i = 0; i < na; i++) {
        gplayer *o = actors[i];
        if (o == a || !touches(a, o, &o->coll, &ang)) continue;
        const float w = push_w(a, K07);
        const float cx = xf32(x87_fcos(ang) * w);
        const float sz = xf32(x87_fsin(ang) * w);
        a->touch |= 8;
        o->touch |= 8;
        const int side = (a->coll.flags & 1) || companion(a);
        if ((!side || companion(o)) && o->spr.id != 9) {
            o->push_v[0] = xf32((long double)o->push_v[0] + cx);
            o->push_v[2] = xf32((long double)o->push_v[2] + sz);
        }
        if (!side) {
            if ((o->coll.flags & 1) || companion(o)) continue;
            if ((a->flags16c & 0x2000000u) && (o->kind == 0x56 || o->kind == 0x6b || o->kind == 0x90)) continue;
        }
        if (a->spr.id != 9) {
            a->push_v[0] = xf32((long double)a->push_v[0] - cx);
            a->push_v[2] = xf32((long double)a->push_v[2] - sz);
        }
    }
    const uint32_t nm = g_gobj.pool[GP_MESH].n;
    void **meshes = g_gobj.pool[GP_MESH].live;
    for (uint32_t i = 0; i < nm; i++)
        if (touches(a, meshes[i], coll_of(meshes[i]), &ang)) push_back_tab(a, ang);
    push_off_first(a, GP_BOSS1);
    push_off_first(a, GP_BOSS2);
    push_off_first(a, GP_BOSS3);
    push_off_first(a, GP_BOSS4);
    uint8_t *b = g_gobj.pool[GP_BOSS5].live[0];
    if (b)
        for (int k = 0; k < 4; k++)
            if (((const int32_t *)(const void *)(b + 0x360))[k] && touches(a, b, coll_of(b), &ang)) push_back_trig(a, ang);
    b = g_gobj.pool[GP_BOSS7].live[0];
    if (b)
        for (int k = 0; k < 3; k++)
            if (touches(a, b, (const gcoll *)(const void *)(b + 0x744) + k, &ang)) push_back_tab(a, ang);
    b = g_gobj.pool[GP_BOSS8].live[0];
    if (b && *(const int32_t *)(const void *)(b + 0x2d0) && touches(a, b, coll_of(b), &ang)) push_back_trig(a, ang);
}
#else
/* FUN_0044c4b0: a live actor (volume bit 7) against, in order: the other actors, the meshes, the first three bosses, the
 * fourth's two parts (unless off), the fifth boss once per set slot of nine, the seventh boss, the eighth's 34 parts
 * (present and on) — each volume it touches (touches) pushes it. Off an actor o, w = push_k × 0.7 (≥ 0.025) along the x87
 * cos / sin of the angle, both get touch bit 3; o += the push, the actor −= it, but: an actor on the player's side (volume
 * bit 0) moves o only when o is a companion (players 2 or 1) and party is on; an actor not on it stays put when o is; one
 * at +0x8E8 9 never moves. Off the rest: push_back_tab (push_back_trig: the fifth boss) with push_k × 1.05. */
void act_push(gplayer *a)
{
    if (!(a->coll.flags & 0x80)) return;
    const gactpush_refs *g = &g_gactpush;
    float ang;
    const uint32_t na = g_gobj.pool[GP_ACTOR].n;
    void **actors = g_gobj.pool[GP_ACTOR].live;
    for (uint32_t i = 0; i < na; i++) {
        gplayer *o = actors[i];
        if (o == a || !touches(a, o, &o->coll, &ang)) continue;
        const float w = push_w(a, K07);
        const float cx = xf32(x87_fcos(ang) * w);                      /* 0x44c3b0 */
        const float sz = xf32(x87_fsin(ang) * w);                      /* 0x44c3a0 */
        a->touch |= 8;
        o->touch |= 8;
        if (a->coll.flags & 1) {
            if (*g->party && (o == g->players[2] || o == g->players[1]) && o->spr.id != 9) {
                o->push_v[0] = xf32((long double)o->push_v[0] + cx);
                o->push_v[2] = xf32((long double)sz + o->push_v[2]);
            }
        } else {
            if (o->spr.id != 9) {
                o->push_v[0] = xf32((long double)o->push_v[0] + cx);
                o->push_v[2] = xf32((long double)o->push_v[2] + sz);
            }
            if (o->coll.flags & 1) continue;
        }
        if (a->spr.id != 9) {
            a->push_v[0] = xf32((long double)a->push_v[0] - cx);       /* fsubrp: push_v − cx */
            a->push_v[2] = xf32((long double)a->push_v[2] - sz);
        }
    }
    const uint32_t nm = g_gobj.pool[GP_MESH].n;
    void **meshes = g_gobj.pool[GP_MESH].live;
    for (uint32_t i = 0; i < nm; i++)
        if (touches(a, meshes[i], coll_of(meshes[i]), &ang)) push_back_tab(a, ang);
    push_off_first(a, GP_BOSS1);
    push_off_first(a, GP_BOSS2);
    push_off_first(a, GP_BOSS3);
    gpush_boss4 *b4 = g_gobj.pool[GP_BOSS4].live[0];
    if (b4)
        for (int k = 0; k < 2; k++)
            if (b4->off[k] != 1 && touches(a, b4, &b4->part[k], &ang)) push_back_tab(a, ang);
    gpush_boss5 *b5 = g_gobj.pool[GP_BOSS5].live[0];
    if (b5)
        for (int k = 0; k < 9; k++)
            if (b5->on[k] && touches(a, b5, &b5->coll, &ang)) push_back_trig(a, ang);
    push_off_first(a, GP_BOSS7);
    gpush_boss8 *b8 = g_gobj.pool[GP_BOSS8].live[0];
    if (b8)
        for (int k = 0; k < 34; k++) {
            void *p = b8->part[k];
            if (p && b8->part_on[k] && touches(a, p, coll_of(p), &ang)) push_back_tab(a, ang);
        }
}
#endif
