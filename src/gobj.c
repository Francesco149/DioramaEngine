/* gobj.c — the game objects' pools and their sweeps. See gobj.h. */
#include "gobj.h"
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <malloc.h>
#endif
#include "rterror.h"

#ifndef DE_GAME_YSF
/* 0x4347d0's statics (cap, flags 0, align); until pools_build runs their live lists are one NULL, so the sweeps and the
 * update see them empty */
static void *s_none[1];
static gpool s_pools[GP_N] = {
    [GP_ACTOR] = { .live = s_none, .cap = 80, .align = 16 },     [GP_SKYBOX] = { .live = s_none, .cap = 2, .align = 16 },
    [GP_BOSS1] = { .live = s_none, .cap = 1, .align = 16 },      [GP_BOSS2] = { .live = s_none, .cap = 1, .align = 16 },
    [GP_BOSS3] = { .live = s_none, .cap = 1, .align = 16 },      [GP_BOSS4] = { .live = s_none, .cap = 1, .align = 16 },
    [GP_BOSS5] = { .live = s_none, .cap = 1, .align = 16 },      [GP_BOSS7] = { .live = s_none, .cap = 1, .align = 16 },
    [GP_BOSS8] = { .live = s_none, .cap = 1, .align = 16 },      [GP_EFFECT] = { .live = s_none, .cap = 256, .align = 16 },
    [GP_EMOTION] = { .live = s_none, .cap = 32, .align = 16 },   [GP_LOCUS] = { .live = s_none, .cap = 8, .align = 16 },
    [GP_MESH] = { .live = s_none, .cap = 512, .align = 16 },     [GP_PARTICLE] = { .live = s_none, .cap = 2048, .align = 16 },
    [GP_POPUP] = { .live = s_none, .cap = 32, .align = 16 },     [GP_SCRIPT] = { .live = s_none, .cap = 256, .align = 16 },
    [GP_XX] = { .live = s_none, .cap = 512, .align = 16 },       [GP_WNDDEMO] = { .live = s_none, .cap = 1, .align = 16 },
    [GP_WNDDIALOG] = { .live = s_none, .cap = 2, .align = 16 },  [GP_WNDMAIN2] = { .live = s_none, .cap = 1, .align = 16 },
    [GP_WNDSHOP2] = { .live = s_none, .cap = 1, .align = 16 },   [GP_WNDTEXT] = { .live = s_none, .cap = 1, .align = 16 },
    [GP_WNDZZZ] = { .live = s_none, .cap = 1, .align = 16 },     [GP_RIPPLES] = { .live = s_none, .cap = 256, .align = 8 },
};
gpool g_gobj_hits[2] = { { .live = s_none, .cap = 32, .align = 8 }, { .live = s_none, .cap = 256, .align = 8 } };
static uint8_t s_built;
gpools_refs g_gpools = { g_gobj_hits, &s_built };
static int32_t c_rand(uint32_t va) { (void)va; return rand(); }
static void *c_malloc(uint32_t va, int which, uint32_t n) { (void)va; (void)which; return malloc(n); }
static void *c_aligned(uint32_t va, uint32_t n, uint32_t align)
{
    (void)va;
#ifdef _WIN32
    return _aligned_malloc(n, align);
#else
    void *p = NULL;                       /* host tests */
    return posix_memalign(&p, align < sizeof(void *) ? sizeof(void *) : align, n) ? NULL : p;
#endif
}
gpool_calls g_gpool_calls = { c_rand, c_malloc, c_aligned };
#else   /* Felghana: the build, the free, the alloc / free of one object */
#include "ysf/pools.h"
gpool g_gobj_hits[2];
gpools_refs g_gpools;
static int32_t c_rand(uint32_t va) { (void)va; return g_ypool_crt.rand(); }
static void *c_malloc(uint32_t va, int which, uint32_t n) { (void)va; (void)which; return g_ypool_crt.malloc(n); }
static void *c_aligned(uint32_t va, uint32_t n, uint32_t align) { (void)va; return g_ypool_crt.aligned_malloc(n, align); }
gpool_calls g_gpool_calls = { c_rand, c_malloc, c_aligned };
gobj_refs g_gobj;
#endif
#ifndef DE_GAME_YSF
static void call_destroy(gobj *o, uint32_t site) { o->vt->destroy(o, 1); }
static uint8_t *s_no_kinds;
static int32_t s_counted;
gobj_refs g_gobj = { s_pools, &s_no_kinds, &s_counted, call_destroy };
#endif

/* YSF_004053c0 YSF_00439390;
 * FUN_00403680 FUN_00426f80 FUN_004270e0 FUN_0042eb20 FUN_00435d20 FUN_0043ab50 FUN_0043b9e0 FUN_0043d5f0 FUN_0043d750
 * FUN_0043d8b0 FUN_0043da10 FUN_00445a40 FUN_00445ba0 FUN_004495e0 FUN_0044ede0 FUN_0048fb60 FUN_00495df0 FUN_00495ee0
 * FUN_00495fd0 FUN_004960c0 FUN_004961b0 FUN_004962a0 FUN_00496390 FUN_00497010 FUN_004984f0 YSF_00415190 YSF_00425640
 * YSF_0042c060 / YSF_004c17f0 YSF_0041fc40 YSF_00420bb0 YSF_004257c0 YSF_00425940 YSF_00425ac0 (mempool.h's alloc, one
 * per pool type): the slot at n goes live; full, 0 — or with flags bit 0, RuntimeError("capa:<cap>") at line 137 */
void *pool_alloc(gpool *p, uint32_t size)
{
    if (p->n < p->cap) {
        p->live[p->n] = p->slots[p->n];
        return p->slots[p->n++];
    }
    if (p->flags & 1) {
        char capa[24], msg[100];
        snprintf(capa, sizeof capa, "capa:%d", (int)p->cap);
        rt_format(msg, sizeof msg, (int32_t)0x8007000eu, capa, 0);   /* 0x4c3f70 (a 100-byte message, E_OUTOFMEMORY) */
#ifdef DE_GAME_YSF
        rt_throw(137, "d:\\ysfelghana\\gamedata\\ys_felghana\\windows7\\ysf_win\\src\\src\\yeti\\../yeti/core/mempool.h", msg);
#else
        rt_throw(137, "z:\\ys_napishtim\\source\\ys6_win\\sara\\src\\builds\\20180412-gogfixes\\yeti\\../yeti/core/mempool.h", msg);
#endif
    }
    return 0;
}

/* YSF_004054c0 YSF_00401e40 (a jump to it, for the unwinder);
 * FUN_00403770 FUN_00427070 FUN_004271d0 FUN_00427240 FUN_0042ec10 FUN_00435c70 FUN_00435e10 FUN_0043ac40 FUN_0043d6e0
 * FUN_0043d840 FUN_0043d9a0 FUN_0043db00 FUN_00445b30 FUN_00445c90 FUN_004496d0 FUN_0044eed0 FUN_0046f870 FUN_00472be0
 * FUN_004758b0 FUN_004789f0 FUN_0047dd00 FUN_00482290 FUN_00487df0 FUN_00497100 FUN_004985e0 YSF_00415290 YSF_00425740
 * YSF_0042c160 / YSF_004c18f0 YSF_0041fd40 YSF_004258c0 YSF_00425a40 YSF_00425bc0 YSF_004313e0 YSF_00439490 (mempool.h's free): o
 * found among the first n − 1 live closes its gap (not found: taken to be the last); the last live slot cleared, o the
 * free slot at the new n. 0 is ignored. */
void pool_free(gpool *p, void *o)
{
    if (!o) return;
    if (p->low > p->n) p->low = p->n;
    const int32_t last = (int32_t)p->n - 1;
    int32_t i = 0;
    if (last > 0) {
        while (p->live[i] != o)
            if (++i >= last) goto done;
        for (; i < last; i++) p->live[i] = p->live[i + 1];
    }
done:
    p->n--;
    p->live[p->n] = 0;
    p->slots[p->n] = o;
}

/* FUN_00448ed0 / YSF_0042d6e0: a live actor killed — its kind's live count down, a counted one (flags bit 3) off 0x579bfc while
 * positive; dead, flags bit 7 cleared */
#ifdef DE_GAME_YSF
#define KIND_SHIFT 9                      /* gakind: 0x200 bytes (gactnew.h GAKIND_SHIFT; not for the host tests: its Direct3D headers) */
#else
#define KIND_SHIFT 7
#endif
void actor_kill(gobj *a)
{
    if (a->state & 2) return;
    uint32_t *live = (uint32_t *)(*g_gobj.actor_kinds + ((uint32_t)a->kind << KIND_SHIFT) + 0x70);
    --*live;
    if ((a->flags & 8) && *g_gobj.counted > 0) --*g_gobj.counted;
    a->state |= 2;
    a->flags &= ~0x80u;
}

/* both sweeps visit the pools in this order; the retail call sites of their virtual deletes (0x436900's last seven
 * after its pop ebp) */
static const struct { uint8_t pool, list; uint32_t sweep_site, reset_site; } ORDER[23] = {
    { GP_SCRIPT, 1, 0x43653au, 0x436964u },   { GP_WNDZZZ, 0, 0x436560u, 0x4369a6u },
    { GP_WNDDIALOG, 1, 0x43658eu, 0x436a04u }, { GP_WNDTEXT, 0, 0x4365b5u, 0x436a47u },
    { GP_WNDMAIN2, 0, 0x4365d5u, 0x436a82u }, { GP_WNDSHOP2, 0, 0x4365f5u, 0x436abeu },
    { GP_WNDDEMO, 0, 0x436615u, 0x436af9u },  { GP_ACTOR, 1, 0x43664au, 0x436b49u },
    { GP_LOCUS, 1, 0x43667fu, 0x436bb4u },    { GP_POPUP, 1, 0x4366bau, 0x436c14u },
    { GP_EMOTION, 1, 0x4366efu, 0x436c74u },  { GP_EFFECT, 1, 0x43672au, 0x436cd4u },
    { GP_PARTICLE, 1, 0x43675fu, 0x436d34u }, { GP_XX, 1, 0x43679au, 0x436d94u },
    { GP_MESH, 1, 0x4367cfu, 0x436df4u },     { GP_SKYBOX, 1, 0x43680au, 0x436e54u },
    { GP_BOSS1, 0, 0x436831u, 0x436ea0u },    { GP_BOSS2, 0, 0x436851u, 0x436ed7u },
    { GP_BOSS3, 0, 0x436871u, 0x436f0fu },    { GP_BOSS4, 0, 0x436891u, 0x436f46u },
    { GP_BOSS5, 0, 0x4368b1u, 0x436f7eu },    { GP_BOSS7, 0, 0x4368d1u, 0x436fb5u },
    { GP_BOSS8, 0, 0x4368f1u, 0x436fedu },
};

/* FUN_00436500 / YSF_0041bb70: every dead object nothing holds (+0x18 = 0) deleted. A list's base and count are read once, the count
 * and index stepped back per delete (the delete frees it from this pool); a one-slot pool's object is live[0]. */
void objs_sweep(void)
{
    for (int k = 0; k < 23; k++) {
        gpool *p = &g_gobj.pool[ORDER[k].pool];
        if (ORDER[k].list) {
            gobj **live = (gobj **)p->live;
            for (uint32_t i = 0, n = p->n; i < n; i++) {
                gobj *o = live[i];
                if ((o->state & 2) && !o->hold) {
                    g_gobj.destroy(o, ORDER[k].sweep_site);
                    n--; i--;
                }
            }
        } else {
            gobj *o = (gobj *)p->live[0];
            if (o && (o->state & 2) && !o->hold) g_gobj.destroy(o, ORDER[k].sweep_site);
        }
    }
}

static void kill(gobj *o)
{
    o->state |= 2;
    o->flags &= ~0x80u;
}

/* FUN_00436900 / YSF_0041bf70: every object killed and deleted, held or not. A list: all killed (actors by actor_kill), then the
 * dead deleted as the sweep does (base and count re-read). A one-slot pool: live[0] killed, then deleted — except
 * GoWndZzz's: retail's delete test there reads GoWndDialog's live[0] (deleted if dead; GoWndZzz's own is left, dead,
 * to the next sweep: quirk #27). Then the ripples all freed. */
void objs_reset(void)
{
    for (int k = 0; k < 23; k++) {
        gpool *p = &g_gobj.pool[ORDER[k].pool];
        if (ORDER[k].list) {
            gobj **live = (gobj **)p->live;
            for (uint32_t i = 0, n = p->n; i < n; i++)
                if (!(live[i]->state & 2)) {
                    if (ORDER[k].pool == GP_ACTOR) actor_kill(live[i]);
                    else kill(live[i]);
                }
            live = (gobj **)p->live;
            for (uint32_t i = 0, n = p->n; i < n; i++) {
                gobj *o = live[i];
                if (o->state & 2) {
                    g_gobj.destroy(o, ORDER[k].reset_site);
                    n--; i--;
                }
            }
        } else {
            gobj *o = (gobj *)p->live[0];
            if (o && !(o->state & 2)) kill(o);
            if (ORDER[k].pool == GP_WNDZZZ) o = (gobj *)g_gobj.pool[GP_WNDDIALOG].live[0];
            else o = (gobj *)p->live[0];
            if (o && (o->state & 2)) g_gobj.destroy(o, ORDER[k].reset_site);
        }
    }
    gpool *r = &g_gobj.pool[GP_RIPPLES];
    while (r->live[0]) pool_free(r, r->live[0]);
}

/* FUN_00431c10 FUN_00431d30 FUN_00431e50 FUN_00431f70 FUN_00432090 FUN_004321b0 FUN_004322d0 FUN_004323f0 FUN_00432510
 * FUN_00432630 FUN_00432750 FUN_00432870 FUN_00432990 FUN_00432ab0 FUN_00432bd0 FUN_00432cf0 FUN_00432e10 FUN_00432f30
 * FUN_00433050 FUN_00433170 FUN_00433290 FUN_004333b0 FUN_004334d0 FUN_004335f0 FUN_00433710
 * YSF_004174f0 YSF_00417630 YSF_00417770 YSF_004178b0 YSF_004179f0 YSF_00417b30 YSF_00417c70 YSF_00417db0 YSF_00417ef0 YSF_00418030
 * YSF_00418170 YSF_004182b0 YSF_004183f0 YSF_00418530 YSF_00418670 YSF_004188c0 YSF_00418a00 YSF_00418b40 YSF_00418c80 YSF_00418dc0
 * YSF_00418f00 YSF_00419040 YSF_00419180 YSF_004192c0 YSF_00418810
 * (mempool.h's build, one per
 * class: the same body but the class's size, an immediate — 0x20 0x1d0 0x980 0x4f0 0x3f0 0x400 0xb20 0x3f0 0x850 0x30c0 0x1f0
 * 0x260 0x220 0x450 0x270 8 0x2a0 0x210 0x2e0 0x3d0 0x2560 0x180 0x390 0x540 0x180): the slots' stride = size rounded up to
 * the alignment (unsigned (align + size − 1) / align · align); a random start (rand() >> 12 & 7: `sar` of a 15-bit value)
 * × the size — not the stride — into one aligned block of stride · cap + that; the slot pointers, the live list with its
 * sentinels [−1] and [cap] (malloc(4 cap + 8), +4); the slots handed out in address order. E_OUTOFMEMORY when the slots'
 * malloc failed (checked last: retail writes through a failed live list first). `low` (+0x10) and `flags` untouched. */
int32_t pool_build(gpool *p, uint32_t size, uint32_t va)
{
    const gpool_calls *c = &g_gpool_calls;
    const uint32_t off = (uint32_t)((c->rand(va) >> 12) & 7) * size;
    const uint32_t stride = (p->align + size - 1u) / p->align * p->align;
    p->slots = c->malloc(va, 0, p->cap << 2);
    p->live = (void **)((uint8_t *)c->malloc(va, 1, (p->cap << 2) + 8u) + 4);
    p->block = c->aligned_malloc(va, p->cap * stride + off, p->align);
    p->base = (uint8_t *)p->block + off;
    if (!p->slots) return (int32_t)0x8007000Eu;
    for (uint32_t i = 0, o = 0; i < p->cap; i++, o += stride) p->slots[i] = p->base + o;
    p->live[-1] = NULL;
    p->live[0] = NULL;
    p->live[p->cap] = NULL;
    p->n = 0;
    return 0;
}

/* FUN_004347d0 / YSF_00417130 (cdecl; app_init 0x40a320 after the command line): the 24 pools at 0x559d38 (gobj.h's order) and the two
 * 8-byte hit-record pools 0x573548 / 0x57356c (both 0x432cf0's), each cap / flags 0 / align then its class's build (their
 * results unread); the built flag 0x56ed8f; 0 */
int32_t pools_build(void)
{
    static const struct { uint32_t cap, align, size, va; } P[GP_N + 2] = {
#ifdef DE_GAME_YSF
        { 80, 16, 0x9c0, 0 }, { 2, 16, 0x330, 0 }, { 1, 16, 0x3d0, 0 }, { 1, 16, 0x4510, 0 },
        { 1, 16, 0x1100, 0 }, { 1, 16, 0x13690, 0 }, { 1, 16, 0x480, 0 }, { 1, 16, 0xaa0, 0 },
        { 1, 16, 0x3b0, 0 }, { 256, 16, 0x1e0, 0 }, { 32, 16, 0x1f0, 0 }, { 8, 16, 0x220, 0 },
        { 512, 16, 0x460, 0 }, { 2048, 16, 0x270, 0 }, { 32, 16, 0x2a0, 0 }, { 256, 16, 0x210, 0 },
        { 512, 16, 0x260, 0 }, { 1, 16, 0x3d0, 0 }, { 2, 16, 0x2560, 0 }, { 1, 16, 0x180, 0 },
        { 1, 16, 0x390, 0 }, { 1, 16, 0x540, 0 }, { 1, 16, 0x180, 0 }, { 256, 8, 0x20, 0 },
        { 32, 8, 0x8, 0 }, { 256, 8, 0x8, 0 },
#else
        { 80, 16, 0x980, 0x431e50 }, { 2, 16, 0x2e0, 0x433050 }, { 1, 16, 0x4f0, 0x431f70 }, { 1, 16, 0x3f0, 0x432090 },
        { 1, 16, 0x400, 0x4321b0 }, { 1, 16, 0xb20, 0x4322d0 }, { 1, 16, 0x3f0, 0x4323f0 }, { 1, 16, 0x850, 0x432510 },
        { 1, 16, 0x30c0, 0x432630 }, { 256, 16, 0x1d0, 0x431d30 }, { 32, 16, 0x1f0, 0x432750 }, { 8, 16, 0x220, 0x432990 },
        { 512, 16, 0x450, 0x432ab0 }, { 2048, 16, 0x270, 0x432bd0 }, { 32, 16, 0x2a0, 0x432e10 }, { 256, 16, 0x210, 0x432f30 },
        { 512, 16, 0x260, 0x432870 }, { 1, 16, 0x3d0, 0x433170 }, { 2, 16, 0x2560, 0x433290 }, { 1, 16, 0x180, 0x4333b0 },
        { 1, 16, 0x390, 0x4334d0 }, { 1, 16, 0x540, 0x4335f0 }, { 1, 16, 0x180, 0x433710 }, { 256, 8, 0x20, 0x431c10 },
        { 32, 8, 8, 0x432cf0 }, { 256, 8, 8, 0x432cf0 },
#endif
    };
    _Static_assert(GP_N == 24, "pools");
    for (int k = 0; k < GP_N + 2; k++) {
        gpool *p = k < GP_N ? &g_gobj.pool[k] : &g_gpools.hits[k - GP_N];
        p->cap = P[k].cap;
        p->flags = 0;
        p->align = P[k].align;
        pool_build(p, P[k].size, P[k].va);
    }
    *g_gpools.built = 1;
    return 0;
}
