/* test_gobj.c — src/gobj.c: the mempool's alloc / free and the two object sweeps on host-built pools. Retail
 * equality is the rhost shadow's / hybrid's job; here: slot hand-out, the free's compaction (an object not among
 * the first n − 1 taken to be the last), the sweeps' hold / kill rules and GoWndZzz's quirk (#27). */
#include "t.h"
#include "gobj.h"

#define CAP 4
typedef struct { gobj o; int pool; int deleted; } tobj;
static gpool pools[GP_N];
static void *live[GP_N][CAP + 2], *slots[GP_N][CAP];
static tobj objs[GP_N][CAP];
static uint8_t kinds[2 * 128];
static uint8_t *kinds_base = kinds;
static int32_t counted;
static uint32_t sites[64]; static int nsites;

static void tdestroy(gobj *o, uint32_t site)
{
    tobj *t = (tobj *)o;
    t->deleted++;
    sites[nsites++ & 63] = site;
    pool_free(&pools[t->pool], o);
}

static void setup(void)
{
    memset(pools, 0, sizeof pools); memset(live, 0, sizeof live); memset(objs, 0, sizeof objs);
    memset(kinds, 0, sizeof kinds);
    counted = 0; nsites = 0;
    for (int k = 0; k < GP_N; k++) {
        pools[k] = (gpool){ .slots = slots[k], .live = live[k] + 1, .cap = CAP, .align = 16 };
        for (int i = 0; i < CAP; i++) { slots[k][i] = &objs[k][i]; objs[k][i].pool = k; }
    }
    g_gobj = (gobj_refs){ pools, &kinds_base, &counted, tdestroy };
}

static tobj *spawn(int k) { return (tobj *)pool_alloc(&pools[k], sizeof(tobj)); }

TEST(gobj_pool_alloc_free)
{
    setup();
    gpool *p = &pools[GP_EFFECT];
    tobj *a = spawn(GP_EFFECT), *b = spawn(GP_EFFECT), *c = spawn(GP_EFFECT);
    CHECK(a == &objs[GP_EFFECT][0] && b == &objs[GP_EFFECT][1] && c == &objs[GP_EFFECT][2]);
    CHECK_EQ(p->n, 3);
    CHECK(p->live[0] == a && p->live[1] == b && p->live[2] == c && p->live[3] == NULL);
    p->low = 99;
    pool_free(p, a);                              /* found first: b, c shift down */
    CHECK_EQ(p->n, 2); CHECK_EQ(p->low, 3);
    CHECK(p->live[0] == b && p->live[1] == c && p->live[2] == NULL);
    CHECK(p->slots[2] == a);
    CHECK(spawn(GP_EFFECT) == a);                 /* the freed slot comes back next */
    pool_free(p, &objs[GP_MESH][0]);              /* not among the first n − 1: taken as the last */
    CHECK_EQ(p->n, 2);
    CHECK(p->live[0] == b && p->live[1] == c && p->live[2] == NULL);
    CHECK(p->slots[2] == &objs[GP_MESH][0]);
    pool_free(p, NULL);                           /* ignored */
    CHECK_EQ(p->n, 2);
    spawn(GP_EFFECT); spawn(GP_EFFECT);
    CHECK_EQ(p->n, 4);
    CHECK(spawn(GP_EFFECT) == NULL);              /* full, flags 0 */
    CHECK_EQ(p->n, 4);
}

TEST(gobj_sweep_hold_and_count)
{
    setup();
    tobj *a = spawn(GP_SCRIPT), *b = spawn(GP_SCRIPT), *c = spawn(GP_SCRIPT);
    a->o.state = b->o.state = 2;                  /* a, b dead; b held */
    b->o.hold = 1;
    tobj *z = spawn(GP_WNDZZZ); z->o.state = 2;
    objs_sweep();
    CHECK_EQ(a->deleted, 1); CHECK_EQ(b->deleted, 0); CHECK_EQ(c->deleted, 0); CHECK_EQ(z->deleted, 1);
    CHECK_EQ(pools[GP_SCRIPT].n, 2);
    CHECK(pools[GP_SCRIPT].live[0] == b && pools[GP_SCRIPT].live[1] == c);
    CHECK_EQ(nsites, 2); CHECK_EQ(sites[0], 0x43653a); CHECK_EQ(sites[1], 0x436560);
}

TEST(gobj_reset_kills_all)
{
    setup();
    tobj *a = spawn(GP_ACTOR), *b = spawn(GP_ACTOR);
    a->o.kind = 1; b->o.kind = 1; b->o.flags = 0x88;
    kinds[128 + 0x70] = 2; counted = 1;
    tobj *h = spawn(GP_POPUP); h->o.hold = 5; h->o.flags = 0x80;
    tobj *s = spawn(GP_BOSS8);
    void *r1 = pool_alloc(&pools[GP_RIPPLES], 32), *r2 = pool_alloc(&pools[GP_RIPPLES], 32);
    CHECK(r1 && r2);
    objs_reset();
    CHECK_EQ(a->deleted, 1); CHECK_EQ(b->deleted, 1); CHECK_EQ(h->deleted, 1); CHECK_EQ(s->deleted, 1);
    CHECK_EQ(kinds[128 + 0x70], 0); CHECK_EQ(counted, 0);
    CHECK(h->o.state & 2); CHECK_EQ(h->o.flags, 0);
    CHECK_EQ(pools[GP_ACTOR].n, 0); CHECK_EQ(pools[GP_POPUP].n, 0); CHECK_EQ(pools[GP_BOSS8].n, 0);
    CHECK_EQ(pools[GP_RIPPLES].n, 0);
    CHECK_EQ(sites[nsites - 1], 0x436fed);
}

TEST(gobj_reset_zzz_quirk)
{
    setup();
    tobj *z = spawn(GP_WNDZZZ), *d = spawn(GP_WNDDIALOG);
    d->o.state = 2;                               /* dead already: deleted at GoWndZzz's site */
    objs_reset();
    CHECK_EQ(z->deleted, 0); CHECK(z->o.state & 2); CHECK_EQ(pools[GP_WNDZZZ].n, 1);
    CHECK_EQ(d->deleted, 1); CHECK_EQ(sites[0], 0x4369a6);
    objs_sweep();                                 /* the next sweep takes it */
    CHECK_EQ(z->deleted, 1);
}

TEST(gobj_actor_kill)
{
    setup();
    tobj *a = spawn(GP_ACTOR);
    a->o.kind = 0; a->o.flags = 0x8c; kinds[0x70] = 3;
    actor_kill(&a->o);
    CHECK_EQ(kinds[0x70], 2); CHECK_EQ(counted, 0);   /* counted stays at 0 */
    CHECK(a->o.state & 2); CHECK_EQ(a->o.flags, 0x0c);
    actor_kill(&a->o);                            /* dead: nothing */
    CHECK_EQ(kinds[0x70], 2);
}
