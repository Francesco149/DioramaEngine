/* rh_snap.c — in-process savestates (needs --headless: rh_dev.c). openrecet's tracker (OpenSummoners' port of it),
 * on Ys VI's memory map.
 *
 * At a frame boundary (the Present coroutine, rhost.c) everything a frame can change is in this process's deterministic
 * regions: retail's .data/.bss, the heap arena (+ VREG), the DirectSound pool, the fixed host-object page, the D3D proxy
 * region, the DEV region (fake D3D9 + movie), the writable sections of rh_dll.c's DLLs (wuvorbis), the game stacks (retail's,
 * the hook stack, the system stack) and the sound fiber's stack + context, and host variables (clock, frame, handle / GDI
 * numbering, DirectInput's queue, the trace cursor, the proxies' allocator, hook frames in flight, …). A savestate is a
 * copy of that; restoring it and running on reaches the state a straight replay reaches (gate: --snap-test A:B[:K]).
 *
 * Cost model (openrecet):
 *   anchor   full copy of the tracked regions (the BASE) + every tracked page write-protected; the first write to a
 *            page faults once (mark dirty, unprotect, continue); it stays writable until re-anchored.
 *   D        pages written since the anchor (append-only).
 *   take     per page of D: the parent savestate's slab if equal, "= base" if equal to the base, else a new 4 KB slab.
 *   restore  per page of D: copy the slab / the base.  Both O(|D|).
 * Pages committed after the anchor are dirty from birth (base = zeros); decommitted ones are "gone".
 * Re-anchor (a search, when D grew past its limit): the live savestates SURVIVE — each is rebased to the new base as a
 * sorted list of "extra" pages (where it differs from memory now = the new base: its slab, a copy of the old base's page,
 * zeros, or gone), applied after the D pass on restore (the pages join D then); ids and the epoch stay. Only when the
 * rebase cannot get slabs are they freed (the old behaviour: epoch+1). The base copy lives in 16 MB chunks (a 300 MB
 * contiguous block failed once the slab pool had fragmented the address space: leg 13 f33752 "anchor failed"), and slab
 * chunks are released whenever no savestate holds any.
 * Stacks are not write-tracked (a fault's exception frame lands on the faulting stack): each is copied from its top down
 * to the first run of 8 all-zero pages (rhost scrubs dead stack to zero, so the live + dirty part is contiguous). */
#include "rhost.h"

#define PGSZ 4096u
#define NPG (1u << 20)
enum { PG_NONE = 0, PG_CLEAN = 1, PG_DIRTY = 2 };

static uint8_t *g_pst, *g_gone;
#define H_GONE 0xffffffffu
static uint8_t **g_base;
#define BCHUNK (16u << 20)                 /* the base copy: chunks of 16 MB, a page's copy never across two */
#define MAX_BCHUNK 128u
static uint8_t *g_bchunk[MAX_BCHUNK]; static uint32_t g_nbchunk; static size_t g_basesz;
static uint32_t *g_D; static uint32_t g_nD, g_capD;
static int g_anchored;
static uint64_t g_faults, g_touches, g_takes, g_restores, g_anchors, g_decommits, g_recommits, g_rebased, g_kept, g_chunk_frees;
static uint8_t g_zero[PGSZ];

/* ---- the address space ----
 * 32 bits: retail's arena, the proxies, wine and the DLLs leave ~2 GB, and a search fills them: slabs, and per savestate a page table, the host
 * blocks and the stacks from the C heap. Filled to the end, the next allocation of anybody returns NULL (rh_snap_take's copy of the host
 * blocks into it was the crash of `rd search`). So the savestates stop VA_RESERVE MB before the end: rh_snap_take returns 0 = "pool
 * exhausted", the search evicts cells, and what is left serves the base copy, the DLLs, the server. */
#define VA_RESERVE 256u
#define META_STEP (4u << 20)
/* the process's free address space: the sum of the free blocks of 1 MB and more, the largest one (MB) */
static void va_free(uint32_t *sum, uint32_t *largest)
{
    MEMORY_BASIC_INFORMATION mi; uint64_t t = 0; uint32_t big = 0;
    for (uint32_t a = 0x10000u; VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi); ) {
        const uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, sz = (uint32_t)mi.RegionSize;
        if (mi.State == MEM_FREE && sz >= 1u << 20) { t += sz; if (sz > big) big = sz; }
        if (lo + sz <= a) break;
        a = lo + sz;
    }
    *sum = (uint32_t)(t >> 20); *largest = big >> 20;
}
static size_t g_meta, g_meta_max, g_meta_ok;            /* the savestates' heap bytes: now, the most, up to where the room was measured */
static uint64_t g_refused;
static int va_room(size_t more)
{
    uint32_t sum, largest; va_free(&sum, &largest);
    return sum >= VA_RESERVE + (uint32_t)(more >> 20);
}
/* a block the host cannot go on without: a plain message, never a NULL written through */
void *rh_xmalloc(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) { uint32_t f, l; va_free(&f, &l); rh_fatal("host: no memory for %u bytes (free address space %u MB, largest block %u MB, savestates' heap %u MB)", (unsigned)n, f, l, (unsigned)(g_meta >> 20)); }
    return p;
}
void *rh_xcalloc(size_t n, size_t sz) { void *p = rh_xmalloc(n * sz); memset(p, 0, n * sz); return p; }
void *rh_xrealloc(void *o, size_t n)
{
    void *p = realloc(o, n ? n : 1);
    if (!p) { free(rh_xmalloc(n)); rh_fatal("host: no memory to grow a block to %u bytes", (unsigned)n); }
    return p;
}

/* ---- slab pool ---- */
#define CHUNK_SLABS 4096u
#define MAX_CHUNKS 96u
static uint8_t *g_chunk[MAX_CHUNKS]; static uint16_t *g_ref[MAX_CHUNKS]; static uint32_t g_nchunk;
static uint32_t *g_free; static uint32_t g_nfree, g_capfree, g_live_slabs, g_slab_cap = 60 * CHUNK_SLABS;
static uint64_t g_crw[MAX_CHUNKS]; static uint32_t g_bro;     /* rh_snap_seal: a chunk's writable granules (64 slabs a bit); base chunks sealed */
static uint8_t *slab_ptr(uint32_t i) { return g_chunk[i / CHUNK_SLABS] + (size_t)(i % CHUNK_SLABS) * PGSZ; }
static uint32_t slab_new(void)
{
    if (!g_nfree) {
        uint32_t at = 0; while (at < g_nchunk && g_chunk[at]) at++;       /* (a slot slab_trim emptied, or a new one) */
        if (at >= MAX_CHUNKS || at * CHUNK_SLABS >= (O.perturb ? 8 * CHUNK_SLABS : g_slab_cap)) return 0;
        if (!O.perturb && !va_room(CHUNK_SLABS * PGSZ + 2 * META_STEP)) { g_refused++; return 0; }
        uint8_t *c = VirtualAlloc(NULL, CHUNK_SLABS * PGSZ, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
        if (!c) return 0;
        uint16_t *rf = calloc(CHUNK_SLABS, sizeof(uint16_t));
        if (!rf) { VirtualFree(c, 0, MEM_RELEASE); return 0; }
        g_chunk[at] = c; g_ref[at] = rf; g_crw[at] = ~0ull; g_meta_ok = g_meta;
        if (g_capfree < (g_nchunk + 1) * CHUNK_SLABS) { g_capfree = (g_nchunk + 1) * CHUNK_SLABS; g_free = rh_xrealloc(g_free, g_capfree * 4); }
        for (uint32_t k = CHUNK_SLABS; k-- > 0; ) g_free[g_nfree++] = at * CHUNK_SLABS + k;
        if (at == g_nchunk) g_nchunk++;
    }
    uint32_t i = g_free[--g_nfree];
    g_ref[i / CHUNK_SLABS][i % CHUNK_SLABS] = 1; g_live_slabs++;
    const uint32_t gr = i % CHUNK_SLABS / 64;
    if (!(g_crw[i / CHUNK_SLABS] >> gr & 1)) { DWORD o; VirtualProtect(slab_ptr(i & ~63u), 64 * PGSZ, PAGE_READWRITE, &o); g_crw[i / CHUNK_SLABS] |= 1ull << gr; }
    return i + 1;
}
static void slab_ref(uint32_t h) { g_ref[(h - 1) / CHUNK_SLABS][(h - 1) % CHUNK_SLABS]++; }
/* per page number: the slab the last savestate stored it in. A new savestate shares it when the content still matches, also
 * with its parent freed (else it copies every page written since the anchor, ~100 MB: eight of those filled the pool) */
static uint32_t *g_last;
static int slab_used(uint32_t h) { return h && (h - 1) / CHUNK_SLABS < g_nchunk && g_ref[(h - 1) / CHUNK_SLABS] && g_ref[(h - 1) / CHUNK_SLABS][(h - 1) % CHUNK_SLABS]; }
/* no slab in use: give every chunk's address space back (the base copy and the next chunks get unfragmented room) */
static void slab_release_all(void)
{
    if (g_live_slabs || !g_nchunk) return;
    for (uint32_t c = 0; c < g_nchunk; c++) { if (g_chunk[c]) VirtualFree(g_chunk[c], 0, MEM_RELEASE); free(g_ref[c]); g_chunk[c] = NULL; g_ref[c] = NULL; }
    g_chunk_frees += g_nchunk;
    g_nchunk = 0; g_nfree = 0;
}
/* the chunks without a slab in use go back to the system (after a search: 40-50 of them; the kept savestates hold a few) */
void rh_snap_trim(void)
{
    uint8_t gone[MAX_CHUNKS] = { 0 }; uint32_t any = 0, m = 0;
    for (uint32_t c = 0; c < g_nchunk; c++) {
        uint32_t k = 0; if (!g_chunk[c]) continue;
        while (k < CHUNK_SLABS && !g_ref[c][k]) k++;
        if (k == CHUNK_SLABS) { gone[c] = 1; any++; }
    }
    if (!any) return;
    for (uint32_t i = 0; i < g_nfree; i++) if (!gone[g_free[i] / CHUNK_SLABS]) g_free[m++] = g_free[i];
    g_nfree = m;
    for (uint32_t c = 0; c < g_nchunk; c++) if (gone[c]) { VirtualFree(g_chunk[c], 0, MEM_RELEASE); free(g_ref[c]); g_chunk[c] = NULL; g_ref[c] = NULL; g_crw[c] = 0; }
    while (g_nchunk && !g_chunk[g_nchunk - 1]) g_nchunk--;
    g_chunk_frees += any;
}
static void slab_unref(uint32_t h)
{
    uint32_t i = h - 1;
    if (--g_ref[i / CHUNK_SLABS][i % CHUNK_SLABS] == 0) { g_free[g_nfree++] = i; g_live_slabs--; }
}

/* ---- host state: plain blocks + module functions ---- */
#define MAX_BLK 96
static struct { const char *name; void *p; size_t n; } g_blk[MAX_BLK]; static int g_nblk; static size_t g_blk_total;
void rh_snap_register(const char *name, void *p, size_t n)
{
    for (int i = 0; i < g_nblk; i++) if (g_blk[i].p == p) return;
    if (g_nblk >= MAX_BLK) rh_fatal("rh_snap: too many host state blocks");
    g_blk[g_nblk].name = name; g_blk[g_nblk].p = p; g_blk[g_nblk].n = n; g_nblk++; g_blk_total += n;
}
#define MAX_MOD 16
static struct { const char *name; void *(*save)(void); void (*restore)(const void *); void (*release)(void *); } g_mod[MAX_MOD]; static int g_nmod;
void rh_snap_module(const char *name, void *(*save)(void), void (*restore)(const void *), void (*release)(void *))
{
    if (g_nmod >= MAX_MOD) rh_fatal("rh_snap: too many modules");
    g_mod[g_nmod].name = name; g_mod[g_nmod].save = save; g_mod[g_nmod].restore = restore; g_mod[g_nmod].release = release; g_nmod++;
}

/* ---- stacks: copied from the top down to 8 consecutive all-zero pages ---- */
typedef struct { uint32_t lo, hi; uint8_t *bytes; } stk_t;   /* [lo, hi): bytes = hi - lo (zero pages kept as zeros) */
#define MAX_STK 8
static int stack_spans(uint32_t (*s)[2], int max);   /* below */
static uint32_t scan_lo(uint32_t floor, uint32_t top)
{
    uint32_t lo = top; int clean = 0;
    for (uint32_t pg = top; pg > floor && clean < 8; pg -= PGSZ) {
        if (memcmp((void *)(uintptr_t)(pg - PGSZ), g_zero, PGSZ)) { lo = pg - PGSZ; clean = 0; }
        else clean++;
    }
    return lo;
}

typedef struct { uint32_t pg, h; } xpg_t;   /* a rebased savestate's page: a slab, H_GONE, or H_ZERO */
#define H_ZERO 0xfffffffeu
typedef struct snap {
    int id; uint32_t count; uint32_t *pp;
    xpg_t *x; uint32_t nx;                 /* pages it differs from the base in, outside its pp (after a re-anchor), by pg */
    uint8_t *host; void *mod[MAX_MOD];
    stk_t stk[MAX_STK]; int nstk;
    uint16_t cw; uint32_t mxcsr; uint32_t frame; size_t meta;
} snap_t;
#define MAX_SNAP 65536
static snap_t **g_snap; static int g_next_id = 1, g_live_snaps; static snap_t *g_cur;
static int g_mark_id, g_mark_rebased;   /* the pinned mark (below) */
static int g_last_kept;                 /* savestates the last anchor kept (rebased) */

/* ---- shadowed runs (tools/rhost/ysf/hooks.c): the regions' own write watch instead of protected pages. A write fault while retail runs puts
 * an exception frame on ITS stack, below ESP, where it reads stale words later (0x20127f60, newgame-boot: two of six runs). What
 * cannot be watched (.data in the host's image, a DLL's sections: ~2 MB) counts as written from the anchor on. */
unsigned long rh_ww(void)
{
#ifdef DE_GAME_YSF
    static int on = -1;
    if (on < 0) on = O.headless && (O.perturb || (O.hooks && strstr(O.hooks, "shadow:")));
    return on ? MEM_WRITE_WATCH : 0;
#else
    return O.perturb ? MEM_WRITE_WATCH : 0;
#endif
}
static uint32_t g_wr[4096][2]; static int g_nwr;       /* the watched ranges of this anchor */
static void ww_collect(void);
static void page_dirty(uint32_t pg, int unprotect)
{
    if (rh_ww()) unprotect = 0;
    if (g_nD == g_capD) { g_capD = g_capD ? g_capD * 2 : 8192; g_D = rh_xrealloc(g_D, g_capD * 4); }
    g_D[g_nD++] = pg; g_pst[pg] = PG_DIRTY;
    if (unprotect) { DWORD old; VirtualProtect((void *)(uintptr_t)(pg << 12), PGSZ, PAGE_READWRITE, &old); }
}
static LONG CALLBACK snap_veh(EXCEPTION_POINTERS *e)
{
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    if (!g_anchored || r->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || r->NumberParameters < 2 || r->ExceptionInformation[0] != 1)
        return EXCEPTION_CONTINUE_SEARCH;
    uint32_t pg = (uint32_t)r->ExceptionInformation[1] >> 12;
    if (g_pst[pg] != PG_CLEAN) return EXCEPTION_CONTINUE_SEARCH;
    g_faults++;
    page_dirty(pg, 1);
    return EXCEPTION_CONTINUE_EXECUTION;
}
static void ww_collect(void)
{
    static void *at[4096];
    if (!rh_ww() || !g_anchored) return;
    for (int i = 0; i < g_nwr; i++)
        for (uint32_t lo = g_wr[i][0]; lo < g_wr[i][1]; ) {
            ULONG_PTR n = 4096; DWORD gran;
            if (GetWriteWatch(0, (void *)(uintptr_t)lo, g_wr[i][1] - lo, at, &n, &gran)) rh_fatal("rh_snap: GetWriteWatch %08x (err %lu)", lo, GetLastError());
            for (ULONG_PTR k = 0; k < n; k++) { uint32_t pg = (uint32_t)(uintptr_t)at[k] >> 12; if (g_pst[pg] == PG_CLEAN) { g_faults++; page_dirty(pg, 0); } }
            if (n < 4096) break;
            lo = (uint32_t)(uintptr_t)at[n - 1] + PGSZ;
        }
}
void rh_snap_touch(const void *p, size_t n)
{
    if (!g_anchored || !p || !n) return;
    uint32_t a = (uint32_t)(uintptr_t)p, lo = a >> 12, hi = (a + (uint32_t)n - 1) >> 12;
    if (hi < lo) hi = NPG - 1;
    for (uint32_t pg = lo; pg <= hi; pg++)
        if (g_pst[pg] == PG_CLEAN) { g_touches++; page_dirty(pg, 1); }
}
void rh_snap_committed(uint32_t lo, uint32_t hi)
{
    if (!g_anchored) return;
    for (uint32_t pg = lo >> 12; pg < (hi + PGSZ - 1) >> 12; pg++) {
        g_gone[pg] = 0;
        if (g_pst[pg] == PG_NONE) { g_base[pg] = NULL; page_dirty(pg, 0); }
        else if (g_pst[pg] == PG_CLEAN) page_dirty(pg, 1);
    }
}
void rh_dev_committed_hook(uint32_t lo, uint32_t hi) { rh_snap_committed(lo, hi); }
void rh_snap_decommitted(uint32_t lo, uint32_t hi)
{
    if (!g_anchored) return;
    for (uint32_t a = lo & ~(PGSZ - 1); a < hi; ) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t e = (uint32_t)(uintptr_t)mi.BaseAddress + (uint32_t)mi.RegionSize;
        if (e > hi || e <= a) e = (hi + PGSZ - 1) & ~(PGSZ - 1);
        if (mi.State != MEM_COMMIT)
            for (uint32_t pg = a >> 12; pg < e >> 12; pg++) {
                if (g_pst[pg] == PG_NONE || g_gone[pg]) continue;
                if (g_pst[pg] == PG_CLEAN) page_dirty(pg, 0);
                g_gone[pg] = 1; g_decommits++;
            }
        a = e;
    }
}
static void page_commit_state(uint32_t pg, int gone)
{
    void *p = (void *)(uintptr_t)(pg << 12);
    if (gone == g_gone[pg]) return;
    if (gone) { if (!VirtualFree(p, PGSZ, MEM_DECOMMIT)) rh_fatal("rh_snap: decommit %08x failed (err %lu)", pg << 12, GetLastError()); }
    else if (!VirtualAlloc(p, PGSZ, MEM_COMMIT, PAGE_READWRITE)) rh_fatal("rh_snap: re-commit %08x failed (err %lu)", pg << 12, GetLastError());
    g_gone[pg] = (uint8_t)gone;
}

/* ---- what is tracked ---- */
#define MAXR 4096
int rh_sound_range(uint32_t *lo, uint32_t *hi);
int rh_fixed_range(uint32_t *lo, uint32_t *hi);
int rh_d3dpx_range(uint32_t *lo, uint32_t *hi);
int rh_dll_ranges(uint32_t (*r)[2], int max);
static int tracked_ranges(uint32_t (*r)[2])
{
    int n = 0;
    r[n][0] = RT_DATA_LO & ~(PGSZ - 1); r[n][1] = (RT_DATA_HI + PGSZ - 1) & ~(PGSZ - 1); n++;
    n += rh_heap_ranges(r + n, MAXR - 16);
    if (rh_sound_range(&r[n][0], &r[n][1])) n++;
    if (rh_fixed_range(&r[n][0], &r[n][1])) n++;
    if (rh_d3dpx_range(&r[n][0], &r[n][1])) n++;
    if (rh_dev_range(&r[n][0], &r[n][1])) n++;
    n += rh_dll_ranges(r + n, MAXR - n);
    return n;
}

/* the savestates' copies read-only (rh_perturb.c: before an altered call, whose wild writes would hit them); slab_new and the next anchor open
 * what they write. (All of it closed and opened around every call took 4/5 of the time.) */
void rh_snap_seal(void)
{
    DWORD o;
    for (uint32_t c = 0; c < g_nchunk; c++)
        for (uint32_t k = 0; g_crw[c]; k++)
            if (g_crw[c] >> k & 1) {
                uint32_t e = k; while (e < 64 && g_crw[c] >> e & 1) g_crw[c] &= ~(1ull << e++);
                VirtualProtect(g_chunk[c] + k * 64 * PGSZ, (e - k) * 64 * PGSZ, PAGE_READONLY, &o);
            }
    for (; g_bro < g_nbchunk; g_bro++) VirtualProtect(g_bchunk[g_bro], BCHUNK, PAGE_READONLY, &o);
}
/* pages taken for unwritten since the anchor that differ from its copy (a hole in the write watch): how many, the first one */
uint32_t rh_snap_audit(uint32_t *first)
{
    uint32_t n = 0;
    ww_collect();
    for (uint32_t pg = 0; g_anchored && pg < NPG; pg++)
        if (g_pst[pg] == PG_CLEAN && memcmp((void *)(uintptr_t)(pg << 12), g_base[pg], PGSZ) && !n++) *first = pg << 12;
    return n;
}
int rh_snap_tracked(uint32_t (*r)[2], int max) { return max < MAXR ? 0 : tracked_ranges(r); }   /* rh_perturb.c */
static int slab_h(uint32_t h) { return h && h != H_GONE && h != H_ZERO; }
static void snap_free_one(snap_t *s)
{
    for (uint32_t i = 0; i < s->count; i++) if (s->pp[i] && s->pp[i] != H_GONE) slab_unref(s->pp[i]);
    for (uint32_t k = 0; k < s->nx; k++) if (slab_h(s->x[k].h)) slab_unref(s->x[k].h);
    free(s->x);
    for (int m = 0; m < g_nmod; m++) if (s->mod[m]) g_mod[m].release(s->mod[m]);
    for (int k = 0; k < s->nstk; k++) free(s->stk[k].bytes);
    free(s->pp); free(s->host);
    g_snap[s->id] = NULL; g_live_snaps--; g_meta -= s->meta;
    if (s->id == g_mark_id && !g_mark_rebased) g_mark_id = 0;   /* (the pinned mark: freed by its owner) */
    if (g_cur == s) g_cur = NULL;
    free(s);
}
void rh_snap_free(int id) { if (id > 0 && id < MAX_SNAP && g_snap && g_snap[id]) snap_free_one(g_snap[id]); }

/* ---- a rebased savestate's extra pages ---- */
static const xpg_t *x_find(const snap_t *s, uint32_t pg)
{
    uint32_t lo = 0, hi = s->nx;
    while (lo < hi) { uint32_t m = (lo + hi) / 2; if (s->x[m].pg < pg) lo = m + 1; else hi = m; }
    return lo < s->nx && s->x[lo].pg == pg ? &s->x[lo] : NULL;
}
static int xpg_cmp(const void *a, const void *b) { uint32_t x = ((const xpg_t *)a)->pg, y = ((const xpg_t *)b)->pg; return x < y ? -1 : x > y; }
/* the savestate's content of page PG (I: its index in D, or ~0u) under the CURRENT anchor: a slab handle, H_GONE,
 * H_ZERO, or 0 = the base's page (g_base[pg]; a page outside D equals it and memory) */
static uint32_t snap_page(const snap_t *s, uint32_t pg, uint32_t i)
{
    const xpg_t *x = s->nx ? x_find(s, pg) : NULL;
    if (x) return x->h;
    if (i == ~0u) return 0;
    uint32_t h = i < s->count ? s->pp[i] : g_base[pg] ? 0 : H_GONE;
    return h == 0 && !g_base[pg] ? H_ZERO : h;
}

/* ---- the pinned mark (rd's `ram mark`): a savestate diffed against later, kept across re-anchors ----
 * A re-anchor frees every savestate (its pages are deltas from the old base). The pinned one is rebased first: each page
 * where it differs from the new base (= memory now) is copied out; `diff mark` then compares those pages (and the base) with
 * memory. It can no longer be restored — only diffed. Pages to look at: D (written since the old anchor) and the old mark
 * pages; any other page equals the old base, the mark and memory alike. Decommitted pages read as zeros. */
static uint8_t **g_mpg; static uint32_t *g_mlist; static uint32_t g_nm, g_capm;
static int page_committed(uint32_t pg);
static const uint8_t *page_or_zero(uint32_t pg)
{
    if (g_pst[pg] == PG_NONE) return page_committed(pg) ? (const uint8_t *)(uintptr_t)(pg << 12) : g_zero;   /* (untracked) */
    return g_gone[pg] ? g_zero : (const uint8_t *)(uintptr_t)(pg << 12);
}
static const uint8_t *mark_old_page(uint32_t pg, uint32_t i)   /* i: pg's index in D, or ~0u */
{
    if (g_mark_rebased) return g_mpg[pg] ? g_mpg[pg] : g_base[pg] ? g_base[pg] : g_zero;
    uint32_t h = snap_page(g_snap[g_mark_id], pg, i);
    return h == H_GONE || h == H_ZERO ? g_zero : h ? slab_ptr(h - 1) : g_base[pg] ? g_base[pg] : g_zero;
}
static void mark_drop_pages(void)
{
    for (uint32_t k = 0; k < g_nm; k++) { free(g_mpg[g_mlist[k]]); g_mpg[g_mlist[k]] = NULL; }
    g_nm = 0;
}
static void mark_rebase(void)
{
    if (!(g_mark_rebased || (g_mark_id && g_snap[g_mark_id]))) { g_mark_id = 0; return; }
    if (!g_mpg) g_mpg = rh_xcalloc(NPG, sizeof *g_mpg);
    uint32_t n = 0, cap = g_nD + g_nm + 1, *pl = rh_xmalloc(cap * 4);
    uint8_t **pc = rh_xmalloc(cap * sizeof *pc);
    for (uint32_t i = 0; i < g_nD; i++) {
        uint32_t pg = g_D[i];
        const uint8_t *was = mark_old_page(pg, i), *now = page_or_zero(pg);
        if (memcmp(was, now, PGSZ)) { pc[n] = rh_xmalloc(PGSZ); memcpy(pc[n], was, PGSZ); pl[n++] = pg; }
    }
    const snap_t *ms = g_mark_rebased ? NULL : g_snap[g_mark_id];   /* a rebased savestate as the mark: its extra pages */
    for (uint32_t k = 0; ms && k < ms->nx; k++) {
        uint32_t pg = ms->x[k].pg;
        if (g_pst[pg] == PG_DIRTY) continue;
        if (n == cap) { cap = cap * 2 + 16; pl = rh_xrealloc(pl, cap * 4); pc = rh_xrealloc(pc, cap * sizeof *pc); }
        const uint8_t *was = mark_old_page(pg, ~0u), *now = page_or_zero(pg);
        if (memcmp(was, now, PGSZ)) { pc[n] = rh_xmalloc(PGSZ); memcpy(pc[n], was, PGSZ); pl[n++] = pg; }
    }
    for (uint32_t k = 0; k < g_nm; k++) {
        uint32_t pg = g_mlist[k];
        if (g_pst[pg] == PG_DIRTY) continue;                       /* (done above) */
        const uint8_t *now = page_or_zero(pg);
        if (memcmp(g_mpg[pg], now, PGSZ)) { pc[n] = rh_xmalloc(PGSZ); memcpy(pc[n], g_mpg[pg], PGSZ); pl[n++] = pg; }
    }
    mark_drop_pages();
    if (g_capm < n) { g_capm = n + 64; g_mlist = rh_xrealloc(g_mlist, g_capm * 4); }
    for (uint32_t k = 0; k < n; k++) { g_mpg[pl[k]] = pc[k]; g_mlist[k] = pl[k]; }
    g_nm = n; free(pl); free(pc);
    g_mark_id = 0; g_mark_rebased = 1;
    rh_log("snap: the pinned mark rebased: %u pages differ from the new base\n", n);
}
int rh_snap_mark(int id)
{
    mark_drop_pages(); g_mark_rebased = 0; g_mark_id = 0;
    if (!id) return 0;
    if (!g_anchored || id <= 0 || id >= MAX_SNAP || !g_snap[id]) return -1;
    g_mark_id = id;
    return 0;
}
long rh_snap_diff_mark(uint32_t lo, uint32_t hi, void (*cb)(uint32_t va, uint32_t was, uint32_t now, void *u), void *u)
{
    if (!g_mark_rebased) return g_mark_id ? rh_snap_diff(g_mark_id, lo, hi, cb, u) : -1;
    long n = 0;
    for (uint32_t pass = 0; pass < 2; pass++)
        for (uint32_t k = 0; k < (pass ? g_nm : g_nD); k++) {
            uint32_t pg = pass ? g_mlist[k] : g_D[k], base = pg << 12;
            if (pass && g_pst[pg] == PG_DIRTY) continue;
            if (base + PGSZ <= lo || base >= hi) continue;
            const uint32_t *was = (const uint32_t *)mark_old_page(pg, ~0u), *now = (const uint32_t *)page_or_zero(pg);
            if (!memcmp(was, now, PGSZ)) continue;
            for (uint32_t w = 0; w < PGSZ / 4; w++)
                if (was[w] != now[w] && base + w * 4 >= lo && base + w * 4 < hi) { n++; if (cb) cb(base + w * 4, was[w], now[w], u); }
        }
    return n;
}

/* ---- re-anchor: rebase the live savestates (above) ---- */
static int page_committed(uint32_t pg)
{
    MEMORY_BASIC_INFORMATION mi;
    return VirtualQuery((void *)(uintptr_t)(pg << 12), &mi, sizeof mi) && mi.State == MEM_COMMIT;
}
/* every live savestate → its pages that differ from memory now (= the next base): 1 done, 0 not possible (no slab for an
 * old-base copy, an untracked committed page) — nothing changed then */
static int snaps_rebase(void)
{
    int n = 0;
    for (int i = 1; i < MAX_SNAP; i++) if (g_snap[i]) n++;
    if (!n) return 1;
    snap_t **sv = rh_xmalloc(n * sizeof *sv); xpg_t **nx = rh_xcalloc(n, sizeof *nx); uint32_t *nn = rh_xcalloc(n, 4), *bc = rh_xcalloc(g_nD ? g_nD : 1, 4);
    int k = 0, ok = 1;
    for (int i = 1; i < MAX_SNAP; i++) if (g_snap[i]) sv[k++] = g_snap[i];
    for (k = 0; k < n && ok; k++) {
        snap_t *s = sv[k];
        uint32_t cap = g_nD + s->nx + 1, m = 0;
        xpg_t *out = rh_xmalloc(cap * sizeof *out);
        for (uint32_t pass = 0; pass < 2 && ok; pass++)
            for (uint32_t j = 0; j < (pass ? s->nx : g_nD) && ok; j++) {
                uint32_t pg = pass ? s->x[j].pg : g_D[j];
                if (pass && g_pst[pg] == PG_DIRTY) continue;          /* (in D: done in pass 0) */
                int gone_now = g_pst[pg] == PG_NONE ? !page_committed(pg) : g_gone[pg];
                if (g_pst[pg] == PG_NONE && !gone_now) { ok = 0; break; }   /* committed, never tracked: cannot say */
                uint32_t h = snap_page(s, pg, pass ? ~0u : j);
                const uint8_t *was = h == H_GONE ? NULL : h == H_ZERO ? g_zero : h ? slab_ptr(h - 1) : g_base[pg];
                if (!was && h != H_GONE) { ok = 0; break; }
                if (h == H_GONE ? gone_now : !gone_now && !memcmp(was, (const void *)(uintptr_t)(pg << 12), PGSZ)) continue;
                if (h == 0) {                                          /* the old base's page: one shared copy per page */
                    if (!bc[j]) {
                        uint32_t c = slab_new();
                        if (!c) { ok = 0; break; }
                        memcpy(slab_ptr(c - 1), g_base[pg], PGSZ); bc[j] = c;
                    }
                    h = bc[j];
                }
                if (slab_h(h)) slab_ref(h);
                out[m].pg = pg; out[m].h = h; m++;
            }
        qsort(out, m, sizeof *out, xpg_cmp);
        nx[k] = out; nn[k] = m;
    }
    for (uint32_t j = 0; j < g_nD; j++) if (bc[j]) slab_unref(bc[j]);   /* (the cache's own reference) */
    if (!ok) {
        for (k = 0; k < n; k++) if (nx[k]) { for (uint32_t j = 0; j < nn[k]; j++) if (slab_h(nx[k][j].h)) slab_unref(nx[k][j].h); free(nx[k]); }
    } else {
        uint64_t pages = 0;
        for (k = 0; k < n; k++) {
            snap_t *s = sv[k];
            for (uint32_t i = 0; i < s->count; i++) if (s->pp[i] && s->pp[i] != H_GONE) slab_unref(s->pp[i]);
            for (uint32_t j = 0; j < s->nx; j++) if (slab_h(s->x[j].h)) slab_unref(s->x[j].h);
            free(s->x); free(s->pp);
            s->pp = rh_xmalloc(4); s->count = 0; s->x = nx[k]; s->nx = nn[k]; pages += nn[k];
            g_meta -= s->meta; s->meta = sizeof *s + (size_t)s->nx * sizeof(xpg_t) + g_blk_total; g_meta += s->meta;
        }
        g_rebased++; g_kept += (uint64_t)n;
        rh_log("snap: %d savestates rebased to the new base: %llu pages kept (%u slabs live)\n", n, (unsigned long long)pages, g_live_slabs);
    }
    free(sv); free(nx); free(nn); free(bc);
    return ok;
}
/* room for a base copy of NPAGES pages (chunks allocated as needed, kept for the next anchors) */
static int base_room(size_t npages)
{
    uint32_t need = (uint32_t)((npages + BCHUNK / PGSZ - 1) / (BCHUNK / PGSZ));
    if (need > MAX_BCHUNK) return 0;
    while (g_nbchunk < need) {
        uint8_t *c = VirtualAlloc(NULL, BCHUNK, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
        if (!c) return 0;
        g_bchunk[g_nbchunk++] = c; g_basesz += BCHUNK;
    }
    return 1;
}
static void snaps_free_all(void)
{
    mark_rebase();
    for (int i = 1; i < MAX_SNAP; i++) if (g_snap[i]) snap_free_one(g_snap[i]);
}

int rh_snap_anchor(void)
{
    static uint32_t r[MAXR][2];
    if (!O.headless) { rh_log("snap: savestates need --headless (device state must live in the DEV region)\n"); return -1; }
    if (!g_pst) {
        g_pst = VirtualAlloc(NULL, NPG, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
        g_gone = VirtualAlloc(NULL, NPG, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
        g_base = VirtualAlloc(NULL, NPG * sizeof *g_base, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
        g_snap = rh_xcalloc(MAX_SNAP, sizeof *g_snap);
        g_last = VirtualAlloc(NULL, NPG * sizeof *g_last, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
        if (!g_pst || !g_gone || !g_base || !g_snap || !g_last) rh_fatal("rh_snap: tables");
        AddVectoredExceptionHandler(1, snap_veh);
    }
    while (g_bro) { DWORD o; VirtualProtect(g_bchunk[--g_bro], BCHUNK, PAGE_READWRITE, &o); }
    int n = tracked_ranges(r);
    size_t tot = 0;
    for (int i = 0; i < n; i++) tot += r[i][1] - r[i][0];
    /* the savestates are rebased (they survive) — or, failing that, freed (epoch+1 for the client: rh_snap_kept() = 0) */
    g_last_kept = 0;
    if (g_anchored) {
        int live = g_live_snaps;
        if (live && snaps_rebase()) {
            g_last_kept = live;
            if (g_mark_rebased) mark_rebase();          /* (an older, already rebased mark: its pages to the new base) */
        } else {
            if (live) rh_log("snap: %d savestates could not be rebased (%u slabs live): freed\n", live, g_live_slabs);
            snaps_free_all();
        }
    }
    if (!g_live_snaps) slab_release_all();
    if (!base_room(tot >> 12)) {
        if (g_live_snaps) { rh_log("snap: no room for the %u MB base copy: the %d savestates freed\n", (unsigned)(tot >> 20), g_live_snaps); snaps_free_all(); g_last_kept = 0; }
        slab_release_all();
        if (!base_room(tot >> 12)) {
            for (uint32_t i = 0; i < g_nD; i++) { g_pst[g_D[i]] = PG_NONE; g_gone[g_D[i]] = 0; }
            for (uint32_t pg = 0; pg < NPG; pg++)
                if (g_pst[pg] == PG_CLEAN && rh_ww()) g_pst[pg] = PG_NONE; else if (g_pst[pg] == PG_CLEAN) { DWORD old; VirtualProtect((void *)(uintptr_t)(pg << 12), PGSZ, PAGE_READWRITE, &old); g_pst[pg] = PG_NONE; }
            g_nD = 0; g_anchored = 0;
            rh_log("snap: cannot allocate the %u MB base copy (%u of %u chunks)\n", (unsigned)(tot >> 20), g_nbchunk, (unsigned)((tot + BCHUNK - 1) / BCHUNK));
            return -1;
        }
    }
    for (uint32_t i = 0; i < g_nD; i++) { g_pst[g_D[i]] = PG_NONE; g_gone[g_D[i]] = 0; }
    for (uint32_t pg = 0; pg < NPG; pg++)
        if (g_pst[pg] == PG_CLEAN && rh_ww()) g_pst[pg] = PG_NONE; else if (g_pst[pg] == PG_CLEAN) { DWORD old; VirtualProtect((void *)(uintptr_t)(pg << 12), PGSZ, PAGE_READWRITE, &old); g_pst[pg] = PG_NONE; }
    g_nD = 0; g_anchored = 0;
    memset(g_base, 0, NPG * sizeof *g_base);
    g_nwr = 0;
    size_t o = 0;                                       /* pages into the base chunks */
    for (int i = 0; i < n; i++) {
        size_t l = r[i][1] - r[i][0];
        for (uint32_t pg = r[i][0] >> 12; pg < r[i][1] >> 12; pg++, o++) {
            uint8_t *dst = g_bchunk[o / (BCHUNK / PGSZ)] + (o % (BCHUNK / PGSZ)) * PGSZ;
            memcpy(dst, (void *)(uintptr_t)(pg << 12), PGSZ);
            g_base[pg] = dst; g_pst[pg] = PG_CLEAN;
        }
        if (rh_ww()) {
            if (!ResetWriteWatch((void *)(uintptr_t)r[i][0], l)) { g_wr[g_nwr][0] = r[i][0]; g_wr[g_nwr++][1] = r[i][1]; }
            else for (uint32_t pg = r[i][0] >> 12; pg < r[i][1] >> 12; pg++) page_dirty(pg, 0);
            continue;
        }
        DWORD old;
        if (!VirtualProtect((void *)(uintptr_t)r[i][0], l, PAGE_READONLY, &old))
            rh_fatal("rh_snap: VirtualProtect %08x+%x failed (err %lu)", r[i][0], (unsigned)l, GetLastError());
    }
    g_anchored = 1; g_anchors++; g_cur = NULL;
    rh_log("snap: anchored f%u: %d ranges, %u MB tracked, %d savestates kept\n", g_frame, n, (unsigned)(tot >> 20), g_last_kept);
    return 0;
}
int rh_snap_kept(void) { return g_last_kept; }

/* the shadow's savestates (tools/rhost/ysf/hooks.c), taken and put back in the middle of a call: no stack, no fiber context, no
 * hook frames — the caller is running on them */
static int g_mem_only;
static int blk_skipped(int i) { return g_mem_only && !strncmp(g_blk[i].name, "hook_", 5); }
static int mod_skipped(int m) { return g_mem_only && !strcmp(g_mod[m].name, "fibers"); }
int rh_snap_live(void) { return g_live_snaps; }
static uint32_t g_full;
static void take_undo(snap_t *s, int ns) { for (int k = 0; k < ns; k++) free(s->stk[k].bytes); free(s->pp); free(s->host); free(s); }
int rh_snap_take(void)
{
    if (!g_anchored) return 0;
    ww_collect();
    int id = 0;
    for (int k = 0; k < MAX_SNAP - 1; k++) { int c = g_next_id; g_next_id = g_next_id + 1 < MAX_SNAP ? g_next_id + 1 : 1; if (!g_snap[c]) { id = c; break; } }
    if (!id) return 0;
    uint32_t sp[MAX_STK][2], slo[MAX_STK]; const int ns = g_mem_only ? 0 : stack_spans(sp, MAX_STK);
    size_t meta = sizeof(snap_t) + (size_t)g_nD * 4 + g_blk_total;
    for (int k = 0; k < ns; k++) { slo[k] = scan_lo(sp[k][0], sp[k][1]); meta += sp[k][1] - slo[k]; }
    static uint32_t tries;
    if (!g_mem_only && (g_meta + meta > g_meta_ok || !(++tries & 255))) {      /* (measured again every META_STEP of growth) */
        /* refused: below what is held now it goes on without a measure — freed savestates leave their heap to the next ones, not to the system */
        if (!va_room(META_STEP)) { g_meta_ok = g_meta; g_refused++; return 0; }
        g_meta_ok = g_meta + meta + META_STEP;
    }
    snap_t *s = calloc(1, sizeof *s), *par = g_cur;
    if (!s) return 0;
    s->pp = malloc((g_nD ? g_nD : 1) * 4); s->host = malloc(g_blk_total ? g_blk_total : 1);
    int have = s->pp && s->host;
    for (int k = 0; k < ns; k++) if (!(s->stk[k].bytes = malloc(sp[k][1] - slo[k] ? sp[k][1] - slo[k] : 1))) have = 0;
    if (!have) { take_undo(s, ns); g_refused++; return 0; }
    s->id = id; s->count = g_nD; s->frame = g_frame;
    for (uint32_t i = 0; i < g_nD; i++) {
        uint32_t pg = g_D[i];
        const uint8_t *cur = (const uint8_t *)(uintptr_t)(pg << 12);
        uint32_t ph = par && i < par->count ? par->pp[i] : 0;
        if (g_gone[pg]) { s->pp[i] = H_GONE; continue; }
        if (ph == H_GONE) ph = 0;
        if (ph && !memcmp(cur, slab_ptr(ph - 1), PGSZ)) { slab_ref(ph); s->pp[i] = g_last[pg] = ph; continue; }
        if (!ph && !memcmp(cur, g_base[pg] ? g_base[pg] : g_zero, PGSZ)) { s->pp[i] = 0; continue; }
        uint32_t lh = g_last[pg];
        if (lh != ph && slab_used(lh) && !memcmp(cur, slab_ptr(lh - 1), PGSZ)) { slab_ref(lh); s->pp[i] = lh; continue; }
        uint32_t h = slab_new();
        if (!h) {
            for (uint32_t k = 0; k < i; k++) if (s->pp[k] && s->pp[k] != H_GONE) slab_unref(s->pp[k]);
            take_undo(s, ns);
            if (!(g_full++ & 63)) rh_log("snap: slab pool exhausted (%u live slabs, %d savestates; time %u)\n", g_live_slabs, g_live_snaps, g_full);
            return 0;
        }
        memcpy(slab_ptr(h - 1), cur, PGSZ);
        s->pp[i] = g_last[pg] = h;
    }
    size_t o = 0;
    for (int i = 0; i < g_nblk; i++) { memcpy(s->host + o, g_blk[i].p, g_blk[i].n); o += g_blk[i].n; }
    for (int m = 0; m < g_nmod; m++) if (!mod_skipped(m)) s->mod[m] = g_mod[m].save();
    for (int k = 0; k < ns; k++) {
        const uint32_t lo = slo[k];
        s->stk[k].lo = lo; s->stk[k].hi = sp[k][1];
        memcpy(s->stk[k].bytes, (void *)(uintptr_t)lo, sp[k][1] - lo);
    }
    s->nstk = ns;
    __asm__ volatile("fnstcw %0" : "=m"(s->cw));
    __asm__ volatile("stmxcsr %0" : "=m"(s->mxcsr));
    s->meta = meta; g_meta += meta; if (g_meta > g_meta_max) g_meta_max = g_meta;
    g_snap[id] = s; g_live_snaps++; g_cur = s; g_takes++;
    return id;
}

int rh_snap_restore(int id)
{
    if (!g_anchored || id <= 0 || id >= MAX_SNAP || !g_snap[id]) return -1;
    snap_t *s = g_snap[id];
    ww_collect();
    for (uint32_t i = 0; i < g_nD; i++) {
        uint32_t pg = g_D[i], h = i < s->count ? s->pp[i] : g_base[pg] ? 0 : H_GONE;
        if (h == H_GONE || g_gone[pg]) { if (g_gone[pg] && h != H_GONE) g_recommits++; page_commit_state(pg, h == H_GONE); }
        if (h == H_GONE) continue;
        memcpy((void *)(uintptr_t)(pg << 12), h ? slab_ptr(h - 1) : g_base[pg] ? g_base[pg] : g_zero, PGSZ);
    }
    for (uint32_t k = 0; k < s->nx; k++) {          /* a rebased savestate: its pages that differ from the base (into D) */
        uint32_t pg = s->x[k].pg, h = s->x[k].h;
        if (g_pst[pg] == PG_CLEAN) page_dirty(pg, 1);
        else if (g_pst[pg] == PG_NONE) { g_base[pg] = NULL; g_gone[pg] = (uint8_t)!page_committed(pg); page_dirty(pg, 0); }
        if (h == H_GONE || g_gone[pg]) { if (g_gone[pg] && h != H_GONE) g_recommits++; page_commit_state(pg, h == H_GONE); }
        if (h == H_GONE) continue;
        memcpy((void *)(uintptr_t)(pg << 12), h == H_ZERO ? g_zero : slab_ptr(h - 1), PGSZ);
    }
    size_t o = 0;
    for (int i = 0; i < g_nblk; i++) { if (!blk_skipped(i)) memcpy(g_blk[i].p, s->host + o, g_blk[i].n); o += g_blk[i].n; }
    for (int m = 0; m < g_nmod; m++) if (!mod_skipped(m)) g_mod[m].restore(s->mod[m]);
    uint32_t sp[MAX_STK][2]; int ns = g_mem_only ? 0 : stack_spans(sp, MAX_STK);
    if (ns != s->nstk) rh_fatal("rh_snap: %d stack spans now, %d in the savestate", ns, s->nstk);
    for (int k = 0; k < ns; k++) {   /* the savestate's live part, and zeros down to wherever the current dirt ends */
        uint32_t now = scan_lo(sp[k][0], sp[k][1]);
        if (now < s->stk[k].lo) memset((void *)(uintptr_t)now, 0, s->stk[k].lo - now);
        memcpy((void *)(uintptr_t)s->stk[k].lo, s->stk[k].bytes, s->stk[k].hi - s->stk[k].lo);
    }
    __asm__ volatile("fldcw %0" : : "m"(s->cw));
    __asm__ volatile("ldmxcsr %0" : : "m"(s->mxcsr));
    g_cur = s; g_restores++;
    return 0;
}
long rh_snap_diff(int id, uint32_t lo, uint32_t hi, void (*cb)(uint32_t va, uint32_t was, uint32_t now, void *u), void *u)
{
    if (!g_anchored || id <= 0 || id >= MAX_SNAP || !g_snap[id]) return -1;
    const snap_t *s = g_snap[id];
    long n = 0;
    ww_collect();
    for (uint32_t pass = 0; pass < 2; pass++)          /* D, then a rebased savestate's extra pages outside D */
        for (uint32_t i = 0; i < (pass ? s->nx : g_nD); i++) {
            uint32_t pg = pass ? s->x[i].pg : g_D[i], base = pg << 12;
            if (pass && g_pst[pg] == PG_DIRTY) continue;
            if (base + PGSZ <= lo || base >= hi) continue;
            uint32_t h = snap_page(s, pg, pass ? ~0u : i);
            int gone_now = g_pst[pg] == PG_NONE ? !page_committed(pg) : g_gone[pg];
            if (h == H_GONE || gone_now) {
                if ((h == H_GONE) != gone_now) { n++; if (cb) cb(base, h == H_GONE ? 0xdeadc0deu : 0, gone_now ? 0xdeadc0deu : 0, u); }
                continue;
            }
            const uint32_t *was = (const uint32_t *)(h == H_ZERO ? g_zero : h ? slab_ptr(h - 1) : g_base[pg] ? g_base[pg] : g_zero),
                           *now = (const uint32_t *)(uintptr_t)base;
            if (!memcmp(was, now, PGSZ)) continue;
            for (uint32_t k = 0; k < PGSZ / 4; k++)
                if (was[k] != now[k] && base + k * 4 >= lo && base + k * 4 < hi) { n++; if (cb) cb(base + k * 4, was[k], now[k], u); }
        }
    return n;
}
int rh_snap_take_mem(void) { g_mem_only = 1; int r = rh_snap_take(); g_mem_only = 0; return r; }
int rh_snap_restore_mem(int id) { g_mem_only = 1; int r = rh_snap_restore(id); g_mem_only = 0; return r; }
/* the registered host variables that differ from savestate ID */
void rh_snap_host_diff(int id, void (*cb)(const char *name, void *u), void *u)
{
    const snap_t *s = g_snap[id];
    size_t o = 0;
    for (int i = 0; i < g_nblk; i++) { if (strncmp(g_blk[i].name, "hook_", 5) && memcmp(g_blk[i].p, s->host + o, g_blk[i].n)) cb(g_blk[i].name, u); o += g_blk[i].n; }
}
int rh_snap_frame(int id) { return id > 0 && id < MAX_SNAP && g_snap && g_snap[id] ? (int)g_snap[id]->frame : -1; }
int rh_snap_anchored(void) { return g_anchored; }
uint32_t rh_snap_dirty(void) { ww_collect(); return g_nD; }
void rh_snap_stats(char *b, size_t n)
{
    uint32_t vf, vl; va_free(&vf, &vl);
    snprintf(b, n, "snap: va_free=%u MB va_largest=%u MB anchors=%llu dirty=%u pages takes=%llu restores=%llu live=%d slabs=%u (%u MB) faults=%llu touches=%llu decommits=%llu recommits=%llu base=%u MB "
             "chunks=%u rebased=%llu kept=%llu chunk_frees=%llu heap=%u MB heap_max=%u MB refused=%llu", vf, vl,
             (unsigned long long)g_anchors, g_nD, (unsigned long long)g_takes, (unsigned long long)g_restores, g_live_snaps, g_live_slabs,
             g_live_slabs >> 8, (unsigned long long)g_faults, (unsigned long long)g_touches,
             (unsigned long long)g_decommits, (unsigned long long)g_recommits, (unsigned)(g_basesz >> 20), g_nchunk,
             (unsigned long long)g_rebased, (unsigned long long)g_kept, (unsigned long long)g_chunk_frees, (unsigned)(g_meta >> 20), (unsigned)(g_meta_max >> 20), (unsigned long long)g_refused);
}

/* ---- the game stacks at a boundary (the coroutine has switched to the host stack): retail's [.., 0x59000000), the
 * hook stack [.., 0x587f0000), the system stack [.., 0x58700000), each from its top; the sound fiber's ---- */
int rh_thread_stack_spans(uint32_t (*s)[2], int max);
static int stack_spans(uint32_t (*s)[2], int max)
{
    int n = 0;
    s[n][0] = 0x58800000u; s[n][1] = 0x59000000u; n++;   /* retail */
    s[n][0] = 0x58710000u; s[n][1] = 0x587f0000u; n++;   /* hook stack (rh_hooks.c HOOK_TOP) */
    s[n][0] = 0x58010000u; s[n][1] = 0x58700000u; n++;   /* system stack (rh_scrub.c SYS_TOP) */
    n += rh_thread_stack_spans(s + n, max - n);
    return n;
}

/* ---- --snap-test A:B[:K]: savestate at A; at B hash, restore to A (must hash as at A), replay to B; K passes alike ---- */
static int g_st_on, g_st_id, g_st_pass, g_st_k, g_st_fail; static uint32_t g_st_a, g_st_b; static uint64_t g_st_sem, g_st_asem;
static char g_st_status[160];
void rh_snap_selftest(void)
{
    if (!O.snap_test) return;
    if (!g_st_on) {
        unsigned a = 0, b = 0; int k = 2;
        if (sscanf(O.snap_test, "%u:%u:%d", &a, &b, &k) < 2 || b <= a) rh_fatal("--snap-test A:B[:K]");
        g_st_a = a; g_st_b = b; g_st_k = k; g_st_on = 1;
    }
    if (g_frame == g_st_a && !g_st_id) {
        if (rh_snap_anchor() || !(g_st_id = rh_snap_take())) rh_fatal("snap-test: no savestate at f%u", g_frame);
        rh_hash_t ha; rh_state_hash(&ha); g_st_asem = ha.semantic;
        rh_log("snap-test: savestate %d at f%u sem %016llx\n", g_st_id, g_frame, (unsigned long long)g_st_asem);
        if (getenv("RH_SNAP_DUMP")) { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\state_snap_take.rhs", O.rundir); rh_state_dump(p); }
    } else if (g_frame == g_st_b && g_st_id && g_st_pass <= g_st_k) {
        rh_hash_t h; rh_state_hash(&h);
        uint64_t d3d = rh_d3dpx_stream_hash();
        if (getenv("RH_SNAP_DUMP")) { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\state_snap_b%d.rhs", O.rundir, g_st_pass); rh_state_dump(p); }
        if (!g_st_pass) { g_st_sem = h.semantic ^ d3d; rh_log("snap-test: pass 0 at f%u sem %016llx d3d %016llx\n", g_frame, (unsigned long long)h.semantic, (unsigned long long)d3d); }
        else if ((h.semantic ^ d3d) != g_st_sem) {
            g_st_fail++;
            rh_log("snap-test: pass %d DIFFERS at f%u: sem %016llx d3d %016llx\n", g_st_pass, g_frame, (unsigned long long)h.semantic, (unsigned long long)d3d);
        } else rh_log("snap-test: pass %d equal at f%u\n", g_st_pass, g_frame);
        if (g_st_pass < g_st_k) {
            g_st_pass++;
            if (rh_snap_restore(g_st_id)) rh_fatal("snap-test: restore failed");
            rh_hash_t hr; rh_state_hash(&hr);
            if (hr.semantic != g_st_asem) {
                if (getenv("RH_SNAP_DUMP")) { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\state_snap_restored%d.rhs", O.rundir, g_st_pass); rh_state_dump(p); }
                g_st_fail++;
                rh_log("snap-test: pass %d: restored state differs from f%u: sem %016llx/%016llx\n", g_st_pass, g_st_a,
                       (unsigned long long)hr.semantic, (unsigned long long)g_st_asem);
            }
        } else g_st_pass++;
    }
}
const char *rh_snap_test_status(void)
{
    if (!O.snap_test) return "";
    snprintf(g_st_status, sizeof g_st_status, " snap_test=%s passes=%d", g_st_fail ? "FAIL" : g_st_pass <= g_st_k ? "INCOMPLETE" : "PASS",
             g_st_pass > g_st_k ? g_st_k : g_st_pass);
    return g_st_status;
}

/* ---- imports through which the SYSTEM writes into retail memory: touch the destination first (census: rhost --dev-census) ---- */
#define PREV(name) static __typeof__(name) *p_##name
PREV(ReadFile); PREV(ReadFileEx); PREV(PeekMessageA); PREV(GetLocaleInfoA); PREV(GetLocaleInfoW); PREV(WideCharToMultiByte);
PREV(MultiByteToWideChar); PREV(LCMapStringW); PREV(GetStringTypeW); PREV(GetCPInfo); PREV(GetVersionExA); PREV(GetTextMetricsA);
PREV(GetGlyphOutlineA); PREV(GetModuleFileNameA); PREV(GetCurrentDirectoryA); PREV(GetUserNameA);
#define T(p, n) rh_snap_touch((p), (n))
static BOOL WINAPI w_ReadFile(HANDLE h, LPVOID b, DWORD n, LPDWORD got, LPOVERLAPPED ov) { T(b, n); T(got, 4); return p_ReadFile(h, b, n, got, ov); }
static BOOL WINAPI w_ReadFileEx(HANDLE h, LPVOID b, DWORD n, LPOVERLAPPED ov, LPOVERLAPPED_COMPLETION_ROUTINE cr) { T(b, n); T(ov, sizeof *ov); return p_ReadFileEx(h, b, n, ov, cr); }
static BOOL WINAPI w_PeekMessageA(LPMSG m, HWND h, UINT a, UINT b, UINT f) { T(m, sizeof *m); return p_PeekMessageA(m, h, a, b, f); }
static int WINAPI w_GetLocaleInfoA(LCID l, LCTYPE t, LPSTR b, int n) { if (n > 0) T(b, (size_t)n); return p_GetLocaleInfoA(l, t, b, n); }
static int WINAPI w_GetLocaleInfoW(LCID l, LCTYPE t, LPWSTR b, int n) { if (n > 0) T(b, (size_t)n * 2); return p_GetLocaleInfoW(l, t, b, n); }
static int WINAPI w_WideCharToMultiByte(UINT cp, DWORD f, LPCWCH s, int ns, LPSTR d, int nd, LPCCH dc, LPBOOL used)
{ if (nd > 0) T(d, (size_t)nd); T(used, 4); return p_WideCharToMultiByte(cp, f, s, ns, d, nd, dc, used); }
static int WINAPI w_MultiByteToWideChar(UINT cp, DWORD f, LPCCH s, int ns, LPWSTR d, int nd) { if (nd > 0) T(d, (size_t)nd * 2); return p_MultiByteToWideChar(cp, f, s, ns, d, nd); }
static int WINAPI w_LCMapStringW(LCID l, DWORD f, LPCWSTR s, int ns, LPWSTR d, int nd) { if (nd > 0) T(d, (size_t)nd * 2); return p_LCMapStringW(l, f, s, ns, d, nd); }
static BOOL WINAPI w_GetStringTypeW(DWORD t, LPCWCH s, int n, LPWORD o) { if (n > 0) T(o, (size_t)n * 2); else if (s) T(o, (wcslen(s) + 1) * 2); return p_GetStringTypeW(t, s, n, o); }
static BOOL WINAPI w_GetCPInfo(UINT cp, LPCPINFO i) { T(i, sizeof *i); return p_GetCPInfo(cp, i); }
static BOOL WINAPI w_GetVersionExA(LPOSVERSIONINFOA v) { if (v) T(v, v->dwOSVersionInfoSize); return p_GetVersionExA(v); }
static BOOL WINAPI w_GetTextMetricsA(HDC h, LPTEXTMETRICA tm) { T(tm, sizeof *tm); return p_GetTextMetricsA(h, tm); }
static DWORD WINAPI w_GetGlyphOutlineA(HDC h, UINT c, UINT f, LPGLYPHMETRICS gm, DWORD n, LPVOID b, const MAT2 *m)
{ T(gm, sizeof *gm); if (b && n) T(b, n); return p_GetGlyphOutlineA(h, c, f, gm, n, b, m); }
static DWORD WINAPI w_GetModuleFileNameA(HMODULE h, LPSTR b, DWORD n) { T(b, n); return p_GetModuleFileNameA(h, b, n); }
static DWORD WINAPI w_GetCurrentDirectoryA(DWORD n, LPSTR b) { T(b, n); return p_GetCurrentDirectoryA(n, b); }
static BOOL WINAPI w_GetUserNameA(LPSTR b, LPDWORD n) { if (n) { T(n, 4); T(b, *n); } return p_GetUserNameA(b, n); }
#undef T
void rh_snap_install(void)
{
    #define WRAP(name) do { p_##name = iat_lookup(#name); if (p_##name) iat_override(#name, w_##name); } while (0)
    WRAP(ReadFile); WRAP(ReadFileEx); WRAP(PeekMessageA); WRAP(GetLocaleInfoA); WRAP(GetLocaleInfoW); WRAP(WideCharToMultiByte);
    WRAP(MultiByteToWideChar); WRAP(LCMapStringW); WRAP(GetStringTypeW); WRAP(GetCPInfo); WRAP(GetVersionExA); WRAP(GetTextMetricsA);
    WRAP(GetGlyphOutlineA); WRAP(GetModuleFileNameA); WRAP(GetCurrentDirectoryA); WRAP(GetUserNameA);
    #undef WRAP
}
