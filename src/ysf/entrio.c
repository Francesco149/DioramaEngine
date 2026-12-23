/* ysf/entrio.c — the states 60, 61, 62 (kinds 0x47 .. 0x49): three who fight as one, see ysf/enemy.h. What they do together is one number of the
 * script's, 0x5c5684, read by its decimal digits: the last two (`p`) the attack, the next three (`c`) its calls or turns, then `d5` (1: a rain of sparks
 * runs beside it, one in 60 calls; 2, 3: that rain comes next) and `d6`, the attacks since the last great one. The first of them alive steers. Each AI
 * block keeps the three actors in timer2, timer3, cnt3. */
#include "ysf/enemy.h"
#include "crandom.h"
#include "crt.h"
#include "fild.h"
#include "gactmove.h"
#include "gai.h"
#include "gdamage.h"
#include "geffect.h"
#include "gmath.h"
#include "gmotion.h"
#include "gobj.h"
#include "gsound.h"
#include "gxxnew.h"
#include "rgoxx.h"
#include "rhud.h"
#include "rinput.h"
#include "ysf/aistep.h"
#include "ysf/damage.h"
#include "ysf/effect.h"
#include "ysf/scene.h"
#include <string.h>

#define QUARTER 0x1.921fb6p-1f                                       /* 45 degrees */
#define DEG 0x1.1df46ap-6f
#define HIGH 0x2000040u                                              /* flags16c: out of reach */
#define RING(x) (*(uint8_t **)(void *)(x)->unk_81c)                  /* the effect of the attack 10 on its body */
static inline float xf32(long double x) { volatile float v = (float)x; return v; }
static float u32f(int32_t v) { return xf32(fild_u32((uint32_t)v)); }
static const float s_zero[3], s_one[3] = { 1.0f, 1.0f, 1.0f }, s_mid[3] = { 38.663f, 18.0f, -1.755f };

/* ---- the number ---- */
static int32_t trio_p(void) { return *g_yen.trio % 100; }
static int32_t trio_c(void) { return *g_yen.trio / 100 % 1000; }
static int32_t trio_d5(void) { return *g_yen.trio / 100000 % 10; }
static int32_t trio_d6(void) { return *g_yen.trio / 1000000 % 10; }
static int32_t no_p(void) { return *g_yen.trio / 100 * 100; }
static int32_t no_d5(int32_t v) { return v / 1000000 * 1000000 + v % 100000; }
static int32_t no_d6(int32_t v) { return v / 10000000 * 10000000 + v % 1000000; }
static int32_t with_c(int32_t v, int32_t c) { return v / 100000 * 100000 + v % 100 + c * 100; }
static void trio_over(void) { *g_yen.trio = no_p(); }

static gplayer **trio_of(gai *x) { return (gplayer **)(void *)&x->timer2; }
static uint8_t alive(const gplayer *a) { return a->stats.hp >= 1.0f; }
static uint8_t one_of_them(const gplayer *a) { return a->kind == 71 || a->kind == 72 || a->kind == 73; }

/* none before it among the three */
static uint8_t trio_first(gplayer *const *t, int32_t who)
{
    if (who == 0) return 1;
    if (who == 1) return !t[0];
    return who == 2 && !t[0] && !t[1];
}

static void pause_2(gai *x, int32_t t)
{
    x->unk_690 = 2;
    x->unk_694 = t;
}
static void say(const char *v) { yvoice_say(v, 0x400); }
static void say_of3(const char *const *v)
{
    if (!(*g_yen.hp > 0.0f)) return;
    const int32_t r = yen_rnd(3);
    say(v[r > 0 ? r == 1 ? 1 : 2 : 0]);
}
static void say_of2(const char *a, const char *b) { say(yen_rnd(2) > 0 ? b : a); }

/* 0 .. 1 .. as a square, slowing down past 1 */
static float eased(int32_t t, float n)
{
    const float k = xf32((long double)u32f(t) / n);
    return k < 1.0f ? xf32((long double)k * k) : xf32(2.0 - (2.0 - (long double)k) * (2.0 - (long double)k));
}
static void rise_to(gplayer *a, int32_t t, float n, float h)
{
    const float half = xf32((h - (long double)a->ai.def0) * 0.5), k = eased(t, n);
    a->ai.hv.off = xf32((long double)k * half + a->ai.def0);
}

/* ---- the sparks (253) and the eight homing ones (171) ---- */
static void spark(gplayer *a, const float *at, const float *d, float v, float fall)
{
    const float r = xf32((long double)random_range(-0.3f, 0.3f) + 0.6f), t = xf32((long double)random_range(-1.0f, 1.0f) + 7.0);
    xx_projectile(a, 5, 253, at[0], at[1], at[2], d[0], 0.0f, d[2], v, fall, 0.0f, -2.0f, 1.0f, 0, 0, 0, 0.0f, t, r, 0.0f, 0.0f);
}
static void spark_from(const float *p, int32_t deg, float jitter, float back, float down, float *at, float *d)
{
    const float an = xf32((long double)deg * DEG + random_range(-jitter, jitter));
    d[0] = xf32(input_fcos(an));
    d[2] = xf32(input_fsin(an));
    const float r = random_range(back, 0.1f), x = xf32((long double)d[0] * r), z = xf32((long double)r * d[2]);
    const float y = xf32((long double)random_range(0.0f, 0.75f) - down);
    at[0] = xf32((long double)x + p[0]);
    at[1] = xf32((long double)y + p[1]);
    at[2] = xf32((long double)z + p[2]);
}
static void homing_8(gplayer *a, int32_t deg, float f11, float f21)
{
    float an = a->yaw;
    for (int i = 0; i < 8; i++) {
        an = xf32((long double)an + QUARTER);
        const float c = xf32(input_fcos(an)), s = xf32(input_fsin(an));
        float d[3] = { xf32((long double)g_yen.up[0] + c), xf32((long double)g_yen.up[1] + 0.0), xf32((long double)g_yen.up[2] + s) };
        vec3_normalize(d, d);
        const float t = xf32((long double)(yen_rnd(10) + deg) * DEG);
        xx_projectile(a, 2, 171, a->pos[0], a->pos[1], a->pos[2], d[0], d[1], d[2], 0.025f, f11, 0.0f, 0.0f, 1.0f, 40, 6, 4, t, 0.0f, 30.0f, f21, 0.0f);
    }
}

/* ---- what they choose: once a call of the first alive, from the update ---- */
static void all_wait(gai **xs, gplayer **ts, int32_t rest)                        /* their phases: 120 .. 209 calls */
{
    *g_yen.trio = no_p() + rest;
    for (int k = 0; k < 3; k++)
        if (ts[k]) xs[k]->phase = yen_rnd(90) + 120;
}

/* the attack: 1 .. 3 (one after the other), 4 the great one, 5 the strike together, 6 a rest, 7 each for itself, 8 sparks, 9 falls, 10 the last one's fall */
static void choose(gai **xs, gplayer **ts, gai *x, int32_t fallen, int32_t n)
{
    enum { EACH, GREAT, STRIKE, REST, FREE, SPARKS, FALLS, LAST, FREE1 };
    static const uint8_t by3[8] = { EACH, GREAT, STRIKE, REST, FREE, EACH, FREE, STRIKE }, by2[6] = { SPARKS, FALLS, FREE, REST, SPARKS, FREE },
                         by1[6] = { LAST, SPARKS, FREE1, REST, SPARKS, FREE1 };
    const int32_t d5 = trio_d5(), d6 = trio_d6();
    int32_t r;
    uint8_t what;
    if (n == 3) {
        do r = yen_rnd(8);
        while (((r == 1 || r == 2 || r == 7) && d5) || (r == 1 && d6 < 4));
        if (!d5 && d6 > 5) r = 1;
        what = by3[r];
    } else if (n == 2) {
        do r = yen_rnd(6);
        while (r == 1 && d6 < 4);
        if (!d5 && d6 > 6) r = 1;
        what = by2[r];
    } else if (n == 1) {
        do r = yen_rnd(6);
        while (!r && d6 < 5);
        if (!d5 && d6 > 6) r = 0;
        what = by1[r];
    } else return;
    switch (what) {
    case EACH: {
        const int32_t q = yen_rnd(3);
        *g_yen.trio = no_p() + q + 1;
        const int32_t way = yen_rnd(2);
        for (int k = 0; k < 3; k++)
            if (ts[k]) xs[k]->phase_was = way;
        break;
    }
    case GREAT: *g_yen.trio = no_d6(no_p() + 4); break;
    case STRIKE: *g_yen.trio = with_c(no_d5(no_p() + 5) + 200000, 2); break;
    case REST:
        *g_yen.trio = no_p() + 6;
        for (int k = 0; k < 3; k++)
            if (ts[k]) xs[k]->phase = yen_rnd(45) + 30 - fallen * 15;
        break;
    case FREE: all_wait(xs, ts, 7); break;
    case SPARKS: *g_yen.trio = no_p() + 8; break;
    case FALLS: *g_yen.trio = no_d6(with_c(no_d5(no_p() + 9) + 300000, 4)); break;
    case LAST: *g_yen.trio = no_d6(no_p() + 10); break;
    default:
        *g_yen.trio = no_p() + 7;
        x->phase = yen_rnd(90) + 120;
        break;
    }
}

static void fresh(gai *x)
{
    x->phase = 0;
    x->phase_was = 0;
    x->unk_680 = 0;
}

/* YSF_0045b0e0: the three of this call (xs their AIs, ts); the first alive finds the others, chooses the next attack once all three stand, and lets it rain */
void yen_trio_turn(gai **xs, gplayer **ts, gai *x, gplayer *a, int32_t who)
{
    for (int k = 0; k < 3; k++) {
        ts[k] = trio_of(x)[k];
        xs[k] = ts[k] ? &ts[k]->ai : NULL;
    }
    if (!trio_first(trio_of(x), who) || !alive(a)) return;
    if (!trio_p()) {
        const gpool *q = &g_gobj.pool[GP_ACTOR];
        int32_t fallen = 3;
        for (uint32_t i = 0; i < (uint32_t)q->n; i++) {
            gplayer *o = (gplayer *)q->live[i];
            if (!one_of_them(o)) continue;
            const int k = o->kind - 71;
            ts[k] = alive(o) ? o : NULL;
            if (ts[k]) fallen--;
            xs[k] = ts[k] ? &o->ai : NULL;
        }
        for (int k = 0; k < 3; k++) {
            if (!ts[k]) continue;
            for (int i = 0; i < 3; i++) trio_of(xs[k])[i] = ts[i];
            xs[k]->phase = 0;
            xs[k]->phase_was = 0;
        }
        uint8_t stand = 1;
        for (int k = 0; k < 3 && stand; k++)
            if (ts[k] && (xs[k]->clock < 30 || !(ts[k]->walk3_r2 == 0.0f) || !(ts[k]->unk_448 == 0.0f))) stand = 0;
        if (stand) {
            int32_t n = 0;
            for (int k = 0; k < 3; k++) {
                if (!ts[k]) continue;
                fresh(xs[k]);
                n++;
            }
            const int32_t v = *g_yen.trio, d6 = trio_d6() + 1;
            *g_yen.trio = ((d6 < 9 ? d6 : 9) + v / 10000000 * 10) * 1000000 + v % 1000000;
            choose(xs, ts, x, fallen, n);
        }
    }
    if (trio_d5() != 1) return;
    *g_yen.trio -= 100;
    if (!trio_c()) *g_yen.trio = no_d5(*g_yen.trio);
    if (trio_c() % 60) return;
    static const float from[3] = { 38.663f, 18.5f, -1.755f };
    for (int32_t deg = 0; deg < 360; deg += 8) {
        float at[3], d[3];
        spark_from(from, deg, 0.07f, -0.6f, 0.0f, at, d);
        spark(a, at, d, 0.185f, -0.001f);
    }
}

/* the update's part below 1 HP: the attack they were at ends, the last one left has its fall; they forget it */
void yen_trio_dies(yen_trio *w, gplayer *a, int32_t who)
{
    if (!a->death_t) {
        if (trio_d5() != 1) {
            const int32_t p = trio_p();
            uint8_t busy = 0;
            if (p >= 1 && p <= 3)
                for (int k = 0; k < 3; k++)
                    if (w->t[k] && w->x[k]->unk_694) busy = 1;
            if (!busy && p != 7 && p != 8) *g_yen.trio = no_d5(no_p());
        }
        int32_t n = 0, last = 0;
        for (int k = 0; k < 3; k++) {
            if (k == who || !w->t[k]) continue;
            n++;
            last = k;
        }
        if (n == 1) {
            fresh(w->x[last]);
            *g_yen.trio = no_d6(no_p() + 10);
        }
    }
    for (int k = 0; k < 3; k++)
        if (w->x[k]) trio_of(w->x[k])[who] = NULL;
    if (RING(&a->ai)) {
        RING(&a->ai)[0x194] = 1;
        RING(&a->ai) = NULL;
    }
}

/* YSF_00459a60: 5, the strike together: once all face him; phase_was its calls. The last of its turns lets it rain */
void yen_trio_strike(gai *x, gai *const *xs, gplayer *a, gplayer *const *t, int32_t who)
{
    static const char *const cry[3][2] = { { "vo_35003", "vo_35004" }, { "vo_35103", "vo_35104" }, { "vo_35203", "vo_35204" } };
    if (x->phase == 0) {
        x->aim = 0;
        pause_2(x, 1);
        for (int k = 0; k < 3; k++) {
            if (!t[k]) continue;
            const float an = xf32(crt_atan2(xs[k]->vec[2], xs[k]->vec[0]));
            if (!(xf32(__builtin_fabsl(ang_delta(t[k]->heading, an))) < 0x1.921fb6p-2f)) return;
        }
        x->phase = 1;
        if (trio_first(t, who) && alive(a)) *g_yen.trio -= 100;
    } else if (x->phase == 1) {
        chan_motion(&a->spr, 7, 0);
        x->unk_694 = 2;
        x->phase = 2;
        x->unk_690 = 1;
        if (*g_yen.hp > 0.0f) {
            const gpool *q = &g_gobj.pool[GP_ACTOR];
            void *const *live = q->live;
            const uint32_t n = (uint32_t)q->n;
            for (uint32_t i = 0; i < n; i++) {
                const gplayer *o = (const gplayer *)live[i];
                if (one_of_them(o)) say_of2(cry[o->kind - 71][0], cry[o->kind - 71][1]);
            }
        }
        x->phase_was = trio_c() ? 45 : 120;
    } else if (x->phase == 2) {
        x->unk_694 = 2;
        x->phase_was--;
        x->unk_690 = a->spr.id != 7 ? 2 : 1;
        if (x->phase_was) return;
        if (trio_c()) {
            x->phase = 0;
            return;
        }
        x->phase = 3;
        if (trio_first(t, who) && alive(a)) *g_yen.trio = no_d5(no_p());
    }
}

/* the landing: the view shaken, the shock (effect id), thrown back */
static void lands(gplayer *a, float shake, int32_t id, const float *size)
{
    *g_yen.shake_t = 20;
    g_yen.shake[0] = shake;
    g_yen.shake[1] = shake;
    g_yen.shake[2] = 0.0f;
    const float at[3] = { a->pos[0], xf32((long double)a->ground_y + 0.05f), a->pos[2] };
    fx_spawn(id, at, s_zero, size, 0, 1, &a->stats, 0.0f, 1.0f, 2, 0, -1);
    const float x = xf32(input_fcos(a->heading) * -0.4f), z = xf32(input_fsin(a->heading) * -0.4f);
    if (a->spr.id == 303 && (uint32_t)a->spr.mark < 3) mot_start(&a->spr, a, 3);
    for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)a->move_v[i] * -0.3f);
    a->move_v[0] = xf32((long double)x + a->move_v[0]);
    a->move_v[1] = xf32((long double)a->move_v[1] + 0.0);
    a->move_v[2] = xf32((long double)z + a->move_v[2]);
}
static uint8_t in_the_air(const gplayer *a) { return !((long double)a->pos[1] - a->ground_y < 0.3f) && a->spr.id == 303; }

static void jumps(gplayer *a)                                          /* into motion 301 */
{
    if (a->spr.id == 301) return;
    chan_motion(&a->spr, 301, 0);
    a->spr.mark = 0;
}

/* YSF_00459ec0: 9, the falls, in turns by c (the first on its even counts): up to 7, down on him */
void yen_trio_fall(gplayer *a, int32_t who, gai *x, gplayer *const *t)
{
    static const float half[3] = { 0.5f, 0.5f, 0.5f };
    if (x->phase == 0) {
        x->aim = 0;
        const uint8_t odd = (trio_c() & 1) != 0, second = who == 2 || (who == 1 && t[0]);
        if (odd != second || !trio_c()) return;
        pause_2(x, 1);
        jumps(a);
        if (a->spr.mark == 1) {
            a->spr.mark = 2;
            x->phase_was = (int32_t)x->clock;
        } else if (a->spr.mark == 2) rise_to(a, (int32_t)x->clock - x->phase_was, 31.0f, 7.0f);
        else if (a->spr.mark == 3) {
            x->hv.off = 7.0f;
            x->phase = 1;
            chan_set(&a->spr, 303);
            *g_yen.trio -= 100;
            x->phase_was = 180;
        }
    } else if (x->phase == 1) {
        if (!a->spr.mark) {
            x->aim = 0;
            x->hv.off = 7.0f;
            pause_2(x, 1);
            return;
        }
        x->aim = 1;
        x->hv.fall = xf32((long double)x->unk_730 * 17.5);
        x->hv.off = 0.0f;
        if (in_the_air(a)) return;
        lands(a, 0.2f, 391, half);
        x->phase = 2;
    } else if (x->phase == 2) {
        x->aim = 0;
        x->hv.off = 3.5f;
        if (a->spr.id != 303) x->phase = 0;
    }
}

static void last_ring(gplayer *a)
{
    static const float v[3] = { 0.1375f, 0.175f, 0.1f };
    float p[3];
    memcpy(p, a->pos, 12);
    for (int32_t deg = 0; deg < 360; deg += 12) {
        float at[3], d[3];
        spark_from(p, deg, 0.1f, -0.3f, 1.0f, at, d);
        for (int i = 0; i < 3; i++) spark(a, at, d, v[i], -0.0005f);
    }
}
static void last_set(gplayer *a)                                       /* motion 304 */
{
    chan_set(&a->spr, 304);
    a->spr.mark = 0;
}

/* YSF_0045a380: 10, the last one's: up over the middle and down on it, three rings of sparks at once, then its own shots; then it stands, open, 150 calls.
 * Always 0 */
uint8_t yen_trio_last(gai *x, gplayer *a, int32_t who)
{
    static const float size[3] = { 0.75f, 0.75f, 0.75f };
    const uint32_t ph = (uint32_t)x->phase;
    if (ph > 8) return 0;
    a->spr.unk_bc = ph != 8;
    if (ph == 0) {
        if (RING(x)) RING(x)[0x194] = 1;
        RING(x) = fx_spawn(267, s_zero, s_zero, s_one, 0, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
        if (RING(x)) yfx_attach(RING(x), a->rot, s_zero, s_zero, s_one, 1);
        x->phase = 1;
        chan_set(&a->spr, 301);
        a->spr.mark = 0;
        return 0;
    }
    if (ph == 1) {
        x->aim = 1;
        pause_2(x, 1);
        jumps(a);
        if (a->spr.mark == 1) {
            a->spr.mark = 2;
            x->phase_was = (int32_t)x->clock;
        } else if (a->spr.mark == 2) rise_to(a, (int32_t)x->clock - x->phase_was, 31.0f, 15.0f);
        else if (a->spr.mark == 3) {
            x->hv.off = 15.0f;
            x->phase = 2;
            chan_set(&a->spr, 303);
            a->pos[0] = s_mid[0];
            a->pos[2] = s_mid[2];
            x->aim = 0;
            x->unk_690 = 2;
            chan_set(&a->spr, 303);
        }
        return 0;
    }
    x->aim = 0;
    if (ph == 2) {
        a->on_ground = 0;
        for (int i = 0; i < 3; i++) a->move_v[i] = xf32((long double)a->move_v[i] * 0.0);
        x->unk_690 = 0x800;
        x->unk_694 = 1;
        if (!a->spr.mark) {
            x->hv.off = 7.0f;
            x->unk_690 = 2;
        } else {
            x->hv.fall = xf32((long double)x->unk_730 * 25.0);
            x->hv.off = 0.0f;
            if (!in_the_air(a)) {
                lands(a, 0.4f, 83, size);
                x->phase = 3;
                x->phase_was = 0;
            }
        }
        if (a->spr.id != 303 && x->phase != 3) chan_set(&a->spr, 303);
        return 0;
    }
    pause_2(x, 2);
    if (ph == 3) {
        if ((uint32_t)x->phase_was >= 4) {
            x->phase = 4;
            x->phase_was = 20;
        } else if (a->spr.id != 302) {
            if ((uint32_t)++x->phase_was < 4) chan_motion(&a->spr, 302, 0);
        } else if (a->spr.mark == 1) {
            a->spr.mark = 2;
            last_ring(a);
        }
        return 0;
    }
    if (ph == 4) {
        if (x->phase_was) x->phase_was--;
        else {
            x->phase = who + 5;
            last_set(a);
            x->phase_was = 0;
        }
        return 0;
    }
    if (ph == 8) {
        if (x->phase_was) x->phase_was--;
        else *g_yen.trio = no_d5(no_p());
        return 0;
    }
    if (a->spr.id != 304) {
        if (ph != 7 && (uint32_t)x->phase_was < (ph == 6 ? 4u : 2u)) {
            x->phase_was++;
            last_set(a);
            return 0;
        }
        x->phase = 8;
        x->phase_was = 150;
        if (RING(x)) {
            RING(x)[0x194] = 1;
            RING(x) = NULL;
        }
        return 0;
    }
    if (ph == 7 && a->spr.mark) x->unk_690 = 1;
    if (a->spr.mark != 10) return 0;
    a->spr.mark = 11;
    if (ph == 5) {
        float an = xf32((long double)a->heading - 0.6981317f);
        for (int i = 0; i < 3; i++) {
            an = xf32((long double)an + 0x1.657184p-2f);
            const float c = xf32(input_fcos(an)), s = xf32(input_fsin(an));
            xx_projectile(a, 2, 189, a->pos[0], a->pos[1], a->pos[2], c, 0.0f, s, 0.225f, 0.02f, 0.0f, 8.0f, 1.0f, 0, 0, 0, 0.0f, 0.0f, 30.0f, 75.0f, 0.0f);
        }
    } else if (ph == 6) homing_8(a, 15, 0.003f, 65.0f);
    else {
        const float to = xf32(crt_atan2(x->vec[2], x->vec[0]));
        a->heading = ang_turn(xf32((long double)x->mv.turn * 30.0), a->heading, to);
    }
    return 0;
}

/* ---- each one's AI ---- */
typedef struct trio_row {                 /* what differs */
    int32_t own, stop, own_t, own_n, after;   /* its attack: the motion, the step, own_t − own_n × fallen calls; the second to use it so much sooner ready */
    float within, x, z;                    /* 7: used within that; its place under the great attack */
    float v, v2;                          /* the speed of the sparks of 8, the more below a third of their HP */
    const char *great[3], *up[3], *hurt[3];
} trio_row;
static const trio_row s_trio[3] = {
    { 300, 2, 210, 30, -130, 10.0f, 38.892f, 5.319f, 0.1375f, 0.175f,
      { "vo_35007", "vo_35009", "vo_35006" }, { "vo_35005", "vo_35008", "vo_35006" }, { "vo_35010", "vo_35011", "vo_35012" } },
    { 308, 1, 180, 25, -120, 14.0f, 32.123f, -5.208f, 0.175f, 0.1f,
      { "vo_35107", "vo_35109", "vo_35106" }, { "vo_35105", "vo_35108", "vo_35106" }, { "vo_35110", "vo_35111", "vo_35112" } },
    { 8, 2, 150, 20, -100, 5.0f, 45.183f, -5.208f, 0.1f, 0.1375f,
      { "vo_35007", "vo_35009", "vo_35006" }, { "vo_35205", "vo_35208", "vo_35206" }, { "vo_35210", "vo_35211", "vo_35212" } },
};

static void steps(gai *x, int32_t ev, int32_t n, int32_t m)
{
    x->unk_690 = ev;
    x->unk_694 = yen_rnd(n) + m;
}

/* the next step */
static void trio_step(gai *x, int32_t who)
{
    const float d = x->unk_6bc;
    if (who == 0) {
        x->aim = 0;
        steps(x, 0x400, 20, 20);
        if (!(d < 7.0f)) return;
        if (yen_rnd(1000) < 240) {
            x->aim = 0;
            pause_2(x, 90);
        } else x->aim = 3;
    } else if (who == 1) {
        if (x->timer == 0x800) {
            x->aim = 3;
            x->unk_690 = 2;
            x->timer = 0;
        } else if (5.0f > d) {
            x->aim = 3;
            x->timer = 0x800;
            steps(x, 0x800, 60, 30);
        } else if (yen_rnd(1000) < 70 && 5.0f <= d) {
            x->aim = 0;
            steps(x, 2, 75, 30);
        } else {
            x->aim = 0;
            steps(x, 0x800, 10, 10);
        }
    } else {
        steps(x, 0x400, 10, 10);
        if (3.0f > d) {
            x->aim = 3;
            steps(x, 0x800, 10, 10);
        } else if (5.0f > d) steps(x, 2, 20, 10);
    }
}

/* 1 .. 3: is it its turn? phase 0 first, then by the way round (phase_was) */
static uint8_t trio_mine(const gai *x, int32_t who, int32_t p)
{
    const int32_t way = x->phase_was, ph = x->phase;
    if (p == who + 1) return ph == 0;
    if (who == 0) return way == 0 ? ph == 1 : ph == 2;
    if (who == 1) {
        if (p == 1) return (way == 0 && ph == 1) || (way == 1 && ph == 2);
        return p == 3 && ((way == 1 && ph == 1) || (way == 0 && ph == 2));
    }
    return way == 1 ? ph == 1 : ph == 2;
}

/* its own motion begun; the calls it takes */
static int32_t trio_own(gplayer *a, const trio_row *r, int32_t fallen)
{
    chan_motion(&a->spr, r->own, 0);
    a->ai.unk_690 = r->stop;
    a->ai.unk_694 = r->own_t - r->own_n * fallen;
    return a->ai.unk_694;
}

static void to_mid(gai *x)
{
    x->aim = 4;
    x->unk_690 = 2;
    memcpy(x->at2, s_mid, 12);
    x->unk_694 = yen_rnd(30) + 30;
}

/* 4, the great one: up, together over their places, over the middle, 480 calls there; a ring (188) at the 65th, and the rain begins */
static void trio_great(gplayer *a, int32_t who, const trio_row *r, yen_trio *w)
{
    gai *x = &a->ai;
    if (x->phase == 0) {
        x->aim = 4;
        x->at2[0] = r->x;
        x->at2[1] = 0.0f;
        x->at2[2] = r->z;
        pause_2(x, 1);
        jumps(a);
        if (a->spr.mark == 1) {
            a->spr.mark = 2;
            x->phase_was = (int32_t)x->clock;
        } else if (a->spr.mark == 2) rise_to(a, (int32_t)x->clock - x->phase_was, 31.0f, 8.0f);
        else if (a->spr.mark == 3) {
            x->phase = 1;
            x->hv.off = 8.0f;
        }
    } else if (x->phase == 1 || x->phase == 2) {
        x->hv.off = 8.0f;
        x->at2[0] = r->x;
        x->at2[1] = 0.0f;
        x->at2[2] = r->z;
        x->aim = 4;
        const float dx = xf32((long double)x->at2[0] - a->pos[0]), dy = xf32((long double)x->at2[1] - 0.0f), dz = xf32((long double)x->at2[2] - a->pos[2]);
        if (xf32(((long double)dx * dx + (long double)dy * dy) + (long double)dz * dz) > 0x1.47ae16p-1f) {
            x->unk_690 = 0x400;
            x->unk_694 = 1;
            x->phase = 1;
            return;
        }
        memcpy(x->at2, s_mid, 12);
        pause_2(x, 2);
        x->phase = 2;
        for (int k = 0; k < 3; k++)
            if (!w->x[k]) return;
        for (int k = 0; k < 3; k++)
            if (w->x[k]->phase != 2) return;
        say_of3(r->great);
        for (int k = 0; k < 3; k++) w->x[k]->phase = 3;
    } else if (x->phase == 3) {
        x->hv.fall = xf32((long double)x->unk_730 * 5.0);
        to_mid(x);
        if ((long double)x->hv.off + 0.1f > (long double)a->pos[1] - a->ground_y) x->phase = 4;
        a->flags16c |= HIGH;
    } else if (x->phase == 4) {
        to_mid(x);
        const float dz = xf32((long double)x->at2[2] - a->pos[2]), dx = xf32((long double)x->at2[0] - a->pos[0]);
        a->heading = a->yaw = xf32(crt_atan2(dz, dx));
        chan_motion(&a->spr, 305, 0);
        pause_2(x, 480);
        x->unk_680 = yen_rnd(25) + x->unk_694;
        x->phase = 5;
        if (who == 0) x->phase_was = 0;
        say_of3(r->up);
        a->flags16c |= HIGH;
    } else if (x->phase == 5) {
        if (++x->phase_was == 65 && (who != 1 || !w->t[0]) && alive(a)) {
            fx_spawn(188, s_mid, s_zero, s_one, a->under, 1, &a->stats, 0.0f, 1.0f, 0, 0, -1);
            *g_yen.trio = with_c(no_d5(*g_yen.trio) + 100000, 300);
        }
        if ((!x->unk_680 || !x->unk_694) && trio_first(w->t, who) && alive(a)) trio_over();
        a->flags16c |= HIGH;
    }
}

/* 7: each for itself, until the first's time (phase) is over and the others are ready */
static void trio_free(gplayer *a, int32_t who, const trio_row *r, yen_trio *w, int32_t fallen)
{
    gai *x = &a->ai;
    if (x->phase) {
        if (12.0f > x->unk_6bc && a->spr.id != 7 && !x->unk_680 && yen_rnd(1000) < 200 && yen_faces(a, QUARTER)) {
            if (who == 0 && *g_yen.hp > 0.0f) say_of2("vo_35003", "vo_35004");
            if (who == 2) trio_own(a, r, fallen);
            else {
                chan_motion(&a->spr, 7, 0);
                x->unk_690 = 1;
                x->unk_694 = 90 - 20 * fallen;
            }
            x->unk_680 = yen_rnd(25) + x->unk_694;
        }
        if (r->within > x->unk_6bc && a->spr.id != r->own && !x->unk_680 && yen_rnd(1000) < 80 * fallen + 60 && yen_faces(a, QUARTER)) {
            if (who == 0 && *g_yen.hp > 0.0f) say_of2("vo_35001", "vo_35002");
            trio_own(a, r, fallen);
            x->unk_680 = yen_rnd(25) + x->unk_694;
        }
    }
    if (x->phase) {
        x->phase--;
        return;
    }
    if (!trio_first(w->t, who) || !alive(a)) return;
    for (int k = 0; k < 3; k++)
        if (w->t[k] && w->x[k]->unk_680) return;
    trio_over();
}

/* 8: a ring of sparks each */
static void trio_sparks(gplayer *a, int32_t who, const trio_row *r, yen_trio *w, int32_t fallen)
{
    gai *x = &a->ai;
    if (who == 1) x->aim = 0;
    pause_2(x, 2);
    if (x->phase == 0) {
        if (a->spr.id != 302) {
            chan_motion(&a->spr, 302, 0);
            x->phase_was = yen_rnd(30) - fallen * 25 + 90;
        } else if (a->spr.mark == 1) {
            a->spr.mark = 2;
            x->phase = 1;
            float p[3];
            memcpy(p, a->pos, 12);
            for (int32_t deg = 0; deg < 360; deg += 12) {
                float at[3], d[3];
                spark_from(p, deg, 0.09f, -0.3f, 1.0f, at, d);
                spark(a, at, d, r->v, -0.0005f);
                if ((long double)x->unk_734 / 3.0 > g_yen.bar->hp) spark(a, at, d, r->v2, -0.0005f);
            }
        }
    } else if (x->phase == 1) {
        if (x->phase_was) {
            x->phase_was--;
            return;
        }
        if (!trio_first(w->t, who) || !alive(a)) {
            if (who == 0) return;
            const gplayer *o = w->t[0] && alive(w->t[0]) ? w->t[0] : w->t[1] && alive(w->t[1]) ? w->t[1] : w->t[2];      /* the first that still stands */
            if (o->ai.phase == 1) return;
        }
        trio_over();
    }
}

static void trio_acts(gplayer *a, int32_t who, const trio_row *r, yen_trio *w, int32_t fallen)
{
    gai *x = &a->ai;
    const int32_t p = trio_p();
    if (p >= 1 && p <= 3) {
        if (!x->unk_680 && trio_mine(x, who, p)) {
            x->aim = 0;
            x->unk_680 = trio_own(a, r, fallen) + (x->phase == 2 ? 0 : r->after);
            x->phase += 3;
        } else if (!x->unk_680 && (uint32_t)x->phase > 2) {
            x->phase -= 3;
            if (w->t[0] && w->t[1] && w->t[2])
                for (int k = 0; k < 3; k++)
                    if (w->x[k]) w->x[k]->phase++;
            if (x->phase == 3) trio_over();
        }
        if (x->unk_694 == 1 && !(w->t[0] && w->t[1] && w->t[2])) trio_over();
    } else if (p == 4) trio_great(a, who, r, w);
    else if (p == 5) yen_trio_strike(x, w->x, a, w->t, who);
    else if (p == 6) {
        x->aim = 0;
        steps(x, 2, 30, 30);
        if (x->phase) x->phase--;
        else if (trio_first(w->t, who) && alive(a)) trio_over();
    } else if (p == 7) trio_free(a, who, r, w, fallen);
    else if (p == 8) trio_sparks(a, who, r, w, fallen);
    else if (p == 9 || p == 10) {
        if (p == 9) {
            yen_trio_fall(a, who, x, w->t);
            if (trio_c()) return;
            x->unk_690 = 2;
        } else if (!yen_trio_last(x, a, who)) return;
        if (x->phase_was) x->phase_was--;
        else *g_yen.trio = no_d5(no_p());
    }
}

/* the first's own motion: it hangs at 7 and comes down */
static void first_hangs(gplayer *a, int32_t fallen)
{
    gai *x = &a->ai;
    x->aim = 0;
    if (x->unk_694 == (3 - fallen) * 30) x->unk_690 = 1;
    const int32_t t = (int32_t)x->clock - x->timer;
    if (a->spr.mark == 1) {
        a->spr.mark = 2;
        x->timer = (int32_t)x->clock;
    } else if (a->spr.mark == 2) rise_to(a, t, 20.0f, 7.0f);
    else if (a->spr.mark == 3) {
        x->timer = (int32_t)x->clock;
        x->hv.off = 7.0f;
    } else if (a->spr.mark == 4) {
        x->hv.fall = xf32((long double)x->unk_730 * 1000.0);
        if ((uint32_t)t >= 30) return;
        const float k = xf32(1.0L - (long double)u32f(t) / 30.0), k2 = xf32((long double)k * k);
        x->hv.off = xf32((long double)k2 * (7.0 - (long double)x->def0) + x->def0);
    }
}

/* hit: 30 more on `hits` each time; past 150 it is thrown aside and can be struck for good */
static void trio_hurt(gplayer *a, const trio_row *r)
{
    gai *x = &a->ai;
    if (a->touch & 2u) {
        if (*g_yen.hp > 0.0f) {
            const int32_t n = yen_rnd(3);
            if (n <= 0) say(r->hurt[0]);
            say(r->hurt[n == 1 ? 1 : 2]);
        }
        x->hits += 30;
        if ((uint32_t)x->hits > 150) {
            float *v = a->move_v;
            if (xf32(((long double)v[1] * v[1] + (long double)v[0] * v[0]) + (long double)v[2] * v[2]) < 1e-05) {
                const float c = xf32(input_fcos(a->heading) * -1.0), s = xf32(input_fsin(a->heading) * -1.0);
                v[0] = c;
                v[1] = 0.0f;
                v[2] = s;
            } else vec3_normalize(v, v);
            const float vx = v[0], vz = v[2], n = u32f(x->hits);
            const float hi = xf32((long double)n / 90.0), lo = xf32((long double)n * -1.0 / 150.0), an = random_range(lo, hi);
            const long double s = input_fsin(an), c = input_fcos(an);
            v[0] = xf32(c * vx + s * vz);
            v[2] = xf32(c * vz - s * vx);
            for (int i = 0; i < 3; i++) v[i] = xf32((long double)v[i] * 1.5);
            a->heading = xf32(crt_atan2(-(long double)v[2], -(long double)v[0]));
        }
    }
    if (a->spr.id != 4 && x->hits) x->hits--;
    if ((uint32_t)x->hits > 150) {
        a->flags16c &= ~HIGH;
        if (a->spr.id == 4) a->heading = xf32(crt_atan2(-(long double)a->move_v[2], -(long double)a->move_v[0]));
    }
    if (a->touch & 2u) {
        yai_hit(a, 1.5f, 2.0f);
        gs_play_at(72, a->pos);
    }
    a->touch &= ~2u;
}

static void trio_ai(gplayer *a, int32_t who)
{
    const trio_row *r = &s_trio[who];
    const gpool *q = &g_gobj.pool[GP_ACTOR];
    gai *x = &a->ai;
    if (a->unk_590) return;
    if (who == 0) x->mv.turn = a->spr.id == 300 ? xf32((long double)x->turn0 * 0.2f) : x->turn0;
    yen_trio w = { { NULL }, { NULL } };
    int32_t fallen = 3;
    if (x->state) {
        for (int k = 0; k < 3; k++) {
            w.t[k] = trio_of(x)[k];
            if (!w.t[k]) continue;
            w.x[k] = &w.t[k]->ai;
            fallen--;
        }
        if (1.0f >= x->unk_734)                                       /* their HP */
            for (uint32_t i = 0; i < q->n; i++) {
                const gplayer *o = (const gplayer *)q->live[i];
                if (one_of_them(o)) x->unk_734 = xf32((long double)o->stats.max_hp + x->unk_734);
            }
    }
    if (x->state == 2) {
        x->hv.off = x->def0;
        x->hv.fall = xf32((long double)x->unk_730 + x->unk_730);
    }
    a->flags16c &= ~HIGH;
    if (x->state == 0) {
        yen_start(a, 57 + who, 1);
        if (who == 0) {
            x->turn0 = x->mv.turn;
            *g_yen.trio = 0;
        }
        x->def0 = x->hv.off;
        x->unk_730 = x->hv.fall;
        x->unk_734 = 0.0f;
        RING(x) = NULL;
        for (int k = 0; k < 3; k++) trio_of(x)[k] = NULL;
        a->flags16c |= 0x1000000u;
        x->hv.rise = 0.3f;
        if (who == 1) x->mv.base = 0.06f;
        if (*g_yen.rush) {
            a->stats.def = xf32((long double)a->stats.def - 7.5);
            a->stats.str = xf32((long double)a->stats.str - 4.5);
        }
    } else if (x->state == 1) x->state = 2;
    else if (x->state == 2) {
        if (x->clock < 30 || !(a->walk3_r2 == 0.0f) || !(a->unk_448 == 0.0f)) {
            steps(x, 0x800, 20, 20);
            return;
        }
        if (!*g_yen.trio) {
            x->aim = 0;
            x->unk_690 = 2;
            return;
        }
        if (!x->unk_690) trio_step(x, who);
        trio_acts(a, who, r, &w, fallen);
    }
    if (who == 0 && a->spr.id == 300) first_hangs(a, fallen);
    if (who == 1 && a->spr.id == 308 && x->unk_694 == 170 - 25 * fallen) homing_8(a, 10, 0.0025f, 75.0f);
    if (a->stats.hp != x->bar_hp && 1.0f < x->unk_734) {
        float sum = 0.0f;
        x->bar_hp = a->stats.hp;
        for (uint32_t i = 0; i < q->n; i++) {
            const gplayer *o = (const gplayer *)q->live[i];
            if (one_of_them(o) && alive(o)) sum = xf32((long double)o->stats.hp + sum);
        }
        hud_set(g_yen.bar, *(const int32_t *)(const void *)(a->unk_000 + 0x14), 6, sum, x->unk_734);
    }
    trio_hurt(a, r);
}
void yen_ai60(gplayer *a) { trio_ai(a, 0); }
void yen_ai61(gplayer *a) { trio_ai(a, 1); }
void yen_ai62(gplayer *a) { trio_ai(a, 2); }
