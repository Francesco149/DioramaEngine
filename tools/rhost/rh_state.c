/* rh_state.c — state hashing, dumps, shadow execution.
 *
 * "State" = retail .data (RT_DATA_LO..HI from the PE; dx9 0x557000..0x5e8978, the zero-init
 * tail included) + the committed heap arena. (openrecet / OpenSummoners origin.)
 * full hash     : every byte.
 * semantic hash : every dword except those at VOLATILE ADDRESSES: the game HWND +
 *                 <rundir>\volatile.txt (slots that hold system-DLL/COM pointers,
 *                 calibrated by `rhost.py calibrate` from a 2-run dump diff).
 *                 Masking is by ADDRESS only. Masking by VALUE ("points into a
 *                 DLL mapping") was tried and is inherently flaky: heap pixel/audio
 *                 data is effectively random bits, so ~10% of it lands in whatever
 *                 ranges DLLs occupy in THAT run (masked 580k dwords, differently
 *                 per run). The per-page value map is still written into dumps so
 *                 the offline differ can classify a diff as "external pointer".
 * Dump (.rhs)   : "RHS2" frame x87cw nranges {lo,hi}* bytes* extpage-bitmap(128K)
 *                 nvol vol* ["HWND" n hwnd*] — read by tools/rhost/rhs.py. */
#include "rhost.h"

#define MAXR 4096
static uint32_t g_vol[8192]; static int g_nvol, g_vol_sorted;
static uint8_t g_volpg[1u << 17];        /* pages holding any volatile address */
static uint8_t g_ext[1u << 17];          /* 1 bit per 4 KB page of the 4 GB space */

void rh_state_volatile_add(uint32_t va)
{
    if (g_nvol >= 8192) return;
    g_vol[g_nvol++] = va & ~3u; g_vol_sorted = 0;
    g_volpg[va >> 15] |= (uint8_t)(1u << ((va >> 12) & 7));
}
static int cmp_u32(const void *a, const void *b) { uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b; return x < y ? -1 : x > y; }
static int is_vol(uint32_t a)
{
    if (!(g_volpg[a >> 15] >> ((a >> 12) & 7) & 1)) return 0;
    if (!g_vol_sorted) { qsort(g_vol, g_nvol, 4, cmp_u32); g_vol_sorted = 1; }
    int lo = 0, hi = g_nvol - 1;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_vol[m] == a) return 1; if (g_vol[m] < a) lo = m + 1; else hi = m - 1; }
    return 0;
}

static void build_ext_map(void)
{
    memset(g_ext, 0, sizeof g_ext);
    uint32_t a = 0x10000;
    for (;;) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, sz = (uint32_t)mi.RegionSize, hi = lo + sz;
        /* classification only (dumps): any non-free mapping this process does not lay
         * out deterministically — committed or reserved (a slot can point into a DLL
         * heap segment's reserved tail or a just-decommitted buffer) */
        if (mi.State != MEM_FREE && !rh_is_det_addr(lo))
            for (uint32_t p = lo >> 12; p < (hi ? hi >> 12 : 0x100000u); p++) g_ext[p >> 3] |= (uint8_t)(1u << (p & 7));
        if (!hi || hi <= a) break;
        a = hi;
    }
}
/* --log-ext: where do masked values point? (largest external committed regions) */
void rh_state_ext_report(void)
{
    struct { uint32_t lo, sz, type, hits; } top[12] = {0};
    static uint32_t r[MAXR][2];
    build_ext_map();
    uint32_t a = 0x10000;
    for (;;) {
        MEMORY_BASIC_INFORMATION mi;
        if (!VirtualQuery((void *)(uintptr_t)a, &mi, sizeof mi)) break;
        uint32_t lo = (uint32_t)(uintptr_t)mi.BaseAddress, sz = (uint32_t)mi.RegionSize;
        if (mi.State == MEM_COMMIT && !rh_is_det_addr(lo)) {
            int k = 11; if (sz > top[k].sz) { top[k].lo = lo; top[k].sz = sz; top[k].type = mi.Type; top[k].hits = 0;
                while (k && top[k].sz > top[k - 1].sz) { __typeof__(top[0]) t = top[k]; top[k] = top[k - 1]; top[k - 1] = t; k--; } }
        }
        if (!(lo + sz) || lo + sz <= a) break;
        a = lo + sz;
    }
    int n = 1 + rh_heap_ranges(r + 1, MAXR - 1); r[0][0] = RT_DATA_LO; r[0][1] = RT_DATA_HI & ~3u;
    for (int i = 0; i < n; i++)
        for (const uint32_t *p = (const uint32_t *)(uintptr_t)r[i][0]; p < (const uint32_t *)(uintptr_t)r[i][1]; p++)
            for (int k = 0; k < 12; k++) if (*p >= top[k].lo && *p - top[k].lo < top[k].sz) { top[k].hits++; break; }
    for (int k = 0; k < 12 && top[k].sz; k++)
        rh_log("ext region %08x +%7uK type=%s masked-hits=%u\n", top[k].lo, top[k].sz >> 10,
               top[k].type == MEM_IMAGE ? "image" : top[k].type == MEM_MAPPED ? "mapped" : "private", top[k].hits);
}
static int is_ext(uint32_t v) { return v >= 0x10000u && (g_ext[v >> 15] >> ((v >> 12) & 7) & 1); }

static int state_ranges(uint32_t (*r)[2])
{
    r[0][0] = RT_DATA_LO; r[0][1] = RT_DATA_HI & ~3u;
    return 1 + rh_heap_ranges(r + 1, MAXR - 1);
}

void rh_state_hash(rh_hash_t *h)
{
    static uint32_t r[MAXR][2];
    int n = state_ranges(r);
    uint64_t f = 1469598103934665603ull, s = f;
    uint32_t masked = 0, bytes = 0;
    for (int i = 0; i < n; i++) {
        for (const uint32_t *p = (const uint32_t *)(uintptr_t)r[i][0]; p < (const uint32_t *)(uintptr_t)r[i][1]; p++) {
            uint32_t v = *p;
            f ^= v; f *= 1099511628211ull;
            if (g_nvol && is_vol((uint32_t)(uintptr_t)p)) { v = 0x9e3779b9u; masked++; }
            s ^= v; s *= 1099511628211ull;
        }
        bytes += r[i][1] - r[i][0];
    }
    h->full = f; h->semantic = s; h->masked = masked; h->ranges = (uint32_t)n; h->bytes = bytes;
}

/* the semantic hash per block, logged at the end (`STATE-BLOCKS`): a run whose state_sem differs from another's shows
 * WHERE without a dump (a rare flake can't be re-run with one): .data in 4 KB blocks, the arena in 64 KB blocks; one
 * line per range "STATE-BLOCKS lo hi step h0 h1 …" (32-bit FNV-1a of the masked dwords; volatile slots masked) */
void rh_state_blocks_log(void)
{
    static uint32_t r[MAXR][2];
    static char line[1 << 16];
    int n = state_ranges(r);
    for (int i = 0; i < n; i++) {
        const uint32_t step = i ? 0x10000u : 0x1000u;
        int k = snprintf(line, sizeof line, "STATE-BLOCKS %08x %08x %x", r[i][0], r[i][1], step);
        for (uint32_t b = r[i][0]; b < r[i][1] && k < (int)sizeof line - 16; ) {
            uint32_t e = (b & ~(step - 1)) + step; if (e > r[i][1]) e = r[i][1];
            uint32_t s = 2166136261u;
            for (const uint32_t *p = (const uint32_t *)(uintptr_t)b; p < (const uint32_t *)(uintptr_t)e; p++) {
                uint32_t v = *p;
                if (g_nvol && is_vol((uint32_t)(uintptr_t)p)) v = 0x9e3779b9u;
                s ^= v; s *= 16777619u;
            }
            k += snprintf(line + k, sizeof line - k, " %08x", s);
            b = e;
        }
        rh_log("%s\n", line);
    }
}

int rh_state_dump(const char *path)
{
    static uint32_t r[MAXR][2];
    int n = state_ranges(r);
    build_ext_map();
    FILE *f = fopen(path, "wb");
    if (!f) { rh_log("dump: cannot open %s\n", path); return -1; }
    uint16_t cw; __asm__ volatile("fnstcw %0" : "=m"(cw));
    uint32_t hdr[4] = { 0x32534852u /* "RHS2" */, g_frame, cw, (uint32_t)n };
    fwrite(hdr, 4, 4, f);
    fwrite(r, 8, n, f);
    for (int i = 0; i < n; i++) fwrite((void *)(uintptr_t)r[i][0], 1, r[i][1] - r[i][0], f);
    fwrite(g_ext, 1, sizeof g_ext, f);
    uint32_t nv = (uint32_t)g_nvol; fwrite(&nv, 4, 1, f); fwrite(g_vol, 4, g_nvol, f);
    /* trailer "HWND" n values: this run's window handles (rhs.py classifies copies of them) */
    uint32_t hw[3] = { 0x444e5748u /* "HWND" */, 2u, 0 };
    fwrite(hw, 4, 2, f);
    for (int i = 0; i < 2; i++) { uint32_t v = G32(g_ed->hwnd_slot[i]); fwrite(&v, 4, 1, f); }
    fclose(f);
    rh_log("dump frame=%u ranges=%d -> %s\n", g_frame, n, path);
    return 0;
}

static uint8_t *g_pre, *g_ret; static size_t g_cap;

/* ---- full-state shadow, split around retail's own run (rh_hooks.c trampoline) ----
 * begin: snapshot every state range + clock + heap metadata + x87 CW. Retail then runs natively.
 * end:   capture retail's outcome, restore the snapshot, run the port (on the hook stack), compare
 *        every dword (+ the clock), then put retail's outcome back. 1 = diverged, 0 = equal,
 *        -1 = not comparable (the arena's commit changed). One in flight at a time. */
static uint32_t g_shr[MAXR][2]; static int g_shn = -1;
static uint16_t g_shcw; static uint32_t g_shclk[4]; static void *g_shmeta;
#define COPY_OUT(buf, r, n) { size_t o = 0; for (int i = 0; i < (n); i++) { size_t l = (r)[i][1] - (r)[i][0]; memcpy((buf) + o, (void *)(uintptr_t)(r)[i][0], l); o += l; } }
#define COPY_IN(buf, r, n)  { size_t o = 0; for (int i = 0; i < (n); i++) { size_t l = (r)[i][1] - (r)[i][0]; memcpy((void *)(uintptr_t)(r)[i][0], (buf) + o, l); o += l; } }
int rh_shadow_begin(void)
{
    if (g_shn >= 0) return -1;
    int n = state_ranges(g_shr);
    size_t tot = 0;
    for (int i = 0; i < n; i++) tot += g_shr[i][1] - g_shr[i][0];
    if (tot > g_cap) { free(g_pre); free(g_ret); g_cap = tot + (16u << 20); g_pre = malloc(g_cap); g_ret = malloc(g_cap); }
    __asm__ volatile("fnstcw %0" : "=m"(g_shcw));
    rh_clock_save(g_shclk);
    g_shmeta = rh_heap_meta_save();
    COPY_OUT(g_pre, g_shr, n);
    g_shn = n;
    return 0;
}
int rh_shadow_end(const char *name, void (*port)(void *), void *ctx, char *why, size_t whyn)
{
    static uint32_t r2[MAXR][2];
    int n = g_shn;
    if (n < 0) { snprintf(why, whyn, "%s: no snapshot", name); return -1; }
    g_shn = -1;
    int n2 = state_ranges(r2);
    if (n2 != n || memcmp(g_shr, r2, n * 8)) {
        snprintf(why, whyn, "%s: arena commit changed during call (ranges %d->%d); not compared", name, n, n2);
        rh_heap_meta_free(g_shmeta);
        return -1;
    }
    uint16_t cw_ret; __asm__ volatile("fnstcw %0" : "=m"(cw_ret));
    COPY_OUT(g_ret, g_shr, n);
    void *meta_ret = rh_heap_meta_save();
    uint32_t clk1[4]; rh_clock_save(clk1);
    COPY_IN(g_pre, g_shr, n);
    rh_heap_meta_restore(g_shmeta);
    rh_clock_restore(g_shclk);
    __asm__ volatile("fldcw %0" : : "m"(g_shcw));
    port(ctx);
    long diff = 0; int k = 0;
    int w = snprintf(why, whyn, "%s:", name);
    size_t o = 0;
    for (int i = 0; i < n; i++) {
        size_t l = g_shr[i][1] - g_shr[i][0];
        const uint32_t *a = (const uint32_t *)(g_ret + o), *b = (const uint32_t *)(uintptr_t)g_shr[i][0];
        if (memcmp(a, b, l))
            for (size_t q = 0; q < l / 4; q++)
                if (a[q] != b[q]) {
                    if (k++ < 6 && w < (int)whyn - 48)
                        w += snprintf(why + w, whyn - w, " %08x r%08x/p%08x", g_shr[i][0] + (uint32_t)q * 4, a[q], b[q]);
                    diff++;
                }
        o += l;
    }
    uint32_t clk2[4]; rh_clock_save(clk2);
    if (clk2[1] != clk1[1] || clk2[2] != clk1[2]) {
        if (w < (int)whyn - 48) w += snprintf(why + w, whyn - w, " clock r%u/%u p%u/%u", clk1[1], clk1[2], clk2[1], clk2[2]);
        diff++;
    }
    if (diff) { COPY_IN(g_ret, g_shr, n); if (w < (int)whyn - 24) snprintf(why + w, whyn - w, " (%ld differ)", diff); }
    rh_heap_meta_restore(meta_ret);
    rh_clock_restore(clk1);
    __asm__ volatile("fldcw %0" : : "m"(cw_ret));
    rh_heap_meta_free(g_shmeta); rh_heap_meta_free(meta_ret);
    return diff ? 1 : 0;
}
#undef COPY_OUT
#undef COPY_IN
