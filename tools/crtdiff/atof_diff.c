/* atof_diff.c — differential test of the port's atof core (src/crt_fltin.c) against retail's own code, run under wine
 * (or Windows): the user's ys6_win_dx9.exe is mapped at its image base (0x400000; this exe lives at 0x10000000) and retail's
 * functions are called by address beside the ports, on the same inputs, the same tables (the port's refs point into the
 * mapped .data). Nothing of retail's is in this source or the binary: the bytes come from the exe at run time.
 *
 *   tools/crtdiff/run_atof_diff.sh [N]   (build + generate the strings + run; see there)
 *   atof_diff.exe <ys6_win_dx9.exe> <strings.txt> [n_ld12]
 *
 * Compared, bit for bit: __mtold12 0x51fc33 (random digit strings, digit 10 included), _ld12tod 0x51f078 (random 80-bit
 * values over every exponent, the denormal / overflow edges, random extension words), __strgtold12_l 0x50fbbf (each
 * string: the _LDBL12, the flags, the end pointer; '.' and ',' locales), _fltin2 0x50f425 (flags, nbytes, dval) and
 * _atof_l 0x4fbb5d with an explicit locale (mb_cur_max 1, and 2 → its _isctype_l path) against the port's front
 * (crt_ctype.c's crt_atof_l loop, re-stated here: this harness does not link the locale module). */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "crt_fltin.h"
#include "crt_ld12.h"

/* the port's externs (crt_core.c / crt_ctype.c in the real builds) */
static int32_t g_errno;
int32_t *crt_errno(void) { return &g_errno; }
void crt_invalid_parameter(void) {}

/* a fake threadlocinfo with the retail layout (32-bit): mb_cur_max +0xAC, lconv +0xBC, pctype +0xC8 */
static uint8_t g_locinfo[0xd8];
static char *g_lconv[12];
static char g_dp[2] = ".";
static uint16_t g_ctab[257];
static struct { void *locinfo, *mbcinfo; } g_loc = { g_locinfo, NULL };
char crt_fltin_decpt(const crt_localeinfo *loc)
{
    const uint8_t *li = *(uint8_t *const *)loc;
    char **lc = *(char ***)(li + 0xbc);
    return lc[0][0];
}
static void loc_init(int mbmax, char dp)
{
    memset(g_locinfo, 0, sizeof g_locinfo);
    g_dp[0] = dp;
    g_lconv[0] = g_dp;
    for (int c = 0; c < 256; c++) {
        uint16_t m = 0;
        if (c == ' ' || (c >= 9 && c <= 13)) m |= 8;
        if (c >= '0' && c <= '9') m |= 4;
        g_ctab[c + 1] = m;
    }
    *(int32_t *)(g_locinfo + 0xac) = mbmax;
    *(char ***)(g_locinfo + 0xbc) = g_lconv;
    *(uint16_t **)(g_locinfo + 0xc8) = g_ctab + 1;
}

typedef void (__cdecl *mtold12_fn)(const char *, uint32_t, uint8_t *);
typedef int32_t (__cdecl *ld12tod_fn)(const uint8_t *, uint32_t *);
typedef int32_t (__cdecl *strgtold12_fn)(uint8_t *, const char **, const char *, int32_t, int32_t, int32_t, int32_t, const void *);
typedef crt_flt *(__cdecl *fltin2_fn)(crt_flt *, const char *, int32_t, int32_t, int32_t, const void *);
typedef double (__cdecl *atof_l_fn)(const char *, const void *);
#define R_MTOLD12 ((mtold12_fn)0x51fc33)
#define R_LD12TOD ((ld12tod_fn)0x51f078)
#define R_STRGTOLD12 ((strgtold12_fn)0x50fbbf)
#define R_FLTIN2 ((fltin2_fn)0x50f425)
#define R_ATOF_L ((atof_l_fn)0x4fbb5d)

static int map_exe(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *d = malloc((size_t)n);
    if (fread(d, 1, (size_t)n, f) != (size_t)n) return -1;
    fclose(f);
    const uint32_t pe = *(uint32_t *)(d + 0x3c);
    const uint16_t nsec = *(uint16_t *)(d + pe + 6), opt = *(uint16_t *)(d + pe + 20);
    const uint32_t base = *(uint32_t *)(d + pe + 24 + 28), size = *(uint32_t *)(d + pe + 24 + 56);
    if (base != 0x400000u) return -2;
    uint8_t *img = VirtualAlloc((void *)(uintptr_t)base, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (img != (uint8_t *)(uintptr_t)base)   /* Windows keeps 0x400000 reserved in some processes: commit it */
        img = VirtualAlloc((void *)(uintptr_t)base, size, MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (img != (uint8_t *)(uintptr_t)base) {
        MEMORY_BASIC_INFORMATION mi;
        VirtualQuery((void *)(uintptr_t)base, &mi, sizeof mi);
        fprintf(stderr, "0x%x taken: base %p alloc %p size %lx state %lx type %lx (err %lu)\n", base, mi.BaseAddress, mi.AllocationBase,
                (unsigned long)mi.RegionSize, mi.State, mi.Type, GetLastError());
        return -3;
    }
    memcpy(img, d, 0x1000);
    for (int i = 0; i < nsec; i++) {
        const uint8_t *s = d + pe + 24 + opt + 40 * i;
        const uint32_t vs = *(uint32_t *)(s + 8), va = *(uint32_t *)(s + 12), rs = *(uint32_t *)(s + 16), ra = *(uint32_t *)(s + 20);
        memcpy(img + va, d + ra, rs < vs ? rs : vs);
    }
    free(d);
    return 0;
}

static uint64_t g_rs = 0x243f6a8885a308d3u;
static uint64_t rnd(void) { g_rs ^= g_rs >> 12; g_rs ^= g_rs << 25; g_rs ^= g_rs >> 27; return g_rs * 0x2545f4914f6cdd1du; }

static long g_bad[6], g_n[6];
static const char *g_names[6] = { "__mtold12", "_ld12tod", "__strgtold12_l", "_fltin2", "_atof_l", "?" };
static void bad(int k, const char *what)
{
    if (g_bad[k]++ < 8) printf("MISMATCH %s: %s\n", g_names[k], what);
}
static void hex12(char *o, const uint8_t *x)
{
    for (int i = 11; i >= 0; i--) o += sprintf(o, "%02x", x[i]);
}

static void t_ld12(long n)
{
    for (long i = 0; i < n; i++) {
        uint8_t x[12];
        const uint64_t r = rnd(), r2 = rnd();
        memcpy(x, &r, 8);
        x[8] = (uint8_t)(r2 >> 32), x[9] = (uint8_t)(r2 >> 40);
        const uint32_t k = (uint32_t)(r2 >> 60);
        uint32_t e;
        if (k < 6) e = (uint32_t)(r2 & 0x7fff);                                       /* any */
        else if (k < 10) e = 0x3fff - 1023 + (uint32_t)((int32_t)(r2 >> 8 & 0x7f) - 64);   /* the denormal edge */
        else if (k < 12) e = 0x3fff - 1074 + (uint32_t)((int32_t)(r2 >> 8 & 0x3f) - 32);   /* the zero edge */
        else if (k < 14) e = 0x3fff + 1023 + (uint32_t)((int32_t)(r2 >> 8 & 7) - 3);       /* the overflow edge */
        else e = (uint32_t)(r2 >> 8 & 1) ? 0 : 0x7fff;
        if ((r2 >> 20) & 1) x[9] |= 0x80;                                              /* normalized most of the time */
        if (((r2 >> 21) & 7) == 0) memset(x, 0, 2);                                    /* extension word 0 */
        if (((r2 >> 24) & 7) == 0) { memset(x + 2, 0, 6); x[8] = (uint8_t)((r2 >> 30) & 0x08); }   /* ties / exact */
        if (((r2 >> 27) & 15) == 0) memset(x, 0, 10);
        e |= (uint32_t)(r2 >> 63) << 15;
        x[10] = (uint8_t)e, x[11] = (uint8_t)(e >> 8);
        uint32_t dp[2] = { 0xdeadbeef, 0xdeadbeef }, dr[2] = { 0xdeadbeef, 0xdeadbeef };
        const int32_t a = crt_ld12tod(x, dp), b = R_LD12TOD(x, dr);
        g_n[1]++;
        if (a != b || memcmp(dp, dr, 8)) {
            char h[32], m[160];
            hex12(h, x);
            snprintf(m, sizeof m, "x=%s port %d %08x%08x retail %d %08x%08x", h, a, dp[1], dp[0], b, dr[1], dr[0]);
            bad(1, m);
        }
    }
    for (long i = 0; i < n / 4; i++) {
        char man[30];
        const uint32_t len = 1 + (uint32_t)(rnd() % 24);
        for (uint32_t j = 0; j < len; j++) man[j] = (char)(rnd() % 10);
        if (rnd() % 8 == 0) man[len - 1] = 10;
        if (man[0] == 0) man[0] = 1 + (char)(rnd() % 9);
        uint8_t a[12], b[12];
        crt_mtold12(man, len, a);
        R_MTOLD12(man, len, b);
        g_n[0]++;
        if (memcmp(a, b, 12)) {
            char h1[32], h2[32], m[120];
            hex12(h1, a), hex12(h2, b);
            snprintf(m, sizeof m, "len %u port %s retail %s", len, h1, h2);
            bad(0, m);
        }
    }
}

static void t_str(const char *s)
{
    uint8_t a[12], b[12];
    const char *ea = 0, *eb = 0;
    const int32_t fa = crt_strgtold12_l(a, &ea, s, 0, 0, 0, 0, (const crt_localeinfo *)&g_loc);
    const int32_t fb = R_STRGTOLD12(b, &eb, s, 0, 0, 0, 0, &g_loc);
    g_n[2]++;
    char m[400];
    if (fa != fb || ea != eb || memcmp(a, b, 12)) {
        char h1[32], h2[32];
        hex12(h1, a), hex12(h2, b);
        snprintf(m, sizeof m, "\"%.200s\" port %d +%d %s retail %d +%d %s", s, fa, (int)(ea - s), h1, fb, (int)(eb - s), h2);
        bad(2, m);
    }
    /* the implicit E / scale / decpt arguments (no retail caller passes them; exercised for completeness) */
    const int32_t ie = (int32_t)(rnd() & 1), sc = (int32_t)(rnd() % 7) - 3, dc = (int32_t)(rnd() % 7) - 3, m12 = (int32_t)(rnd() & 1);
    const int32_t ga = crt_strgtold12_l(a, &ea, s, m12, sc, dc, ie, (const crt_localeinfo *)&g_loc);
    const int32_t gb = R_STRGTOLD12(b, &eb, s, m12, sc, dc, ie, &g_loc);
    g_n[2]++;
    if (ga != gb || ea != eb || memcmp(a, b, 12)) {
        char h1[32], h2[32];
        hex12(h1, a), hex12(h2, b);
        snprintf(m, sizeof m, "\"%.200s\" (m12 %d scale %d decpt %d ie %d) port %d +%d %s retail %d +%d %s", s, m12, sc, dc, ie, ga,
                 (int)(ea - s), h1, gb, (int)(eb - s), h2);
        bad(2, m);
    }
    crt_flt pa, pb;
    memset(&pa, 0x5a, sizeof pa), memset(&pb, 0x5a, sizeof pb);
    crt_fltin2(&pa, s, (int32_t)strlen(s), 0, 0, (const crt_localeinfo *)&g_loc);
    R_FLTIN2(&pb, s, (int32_t)strlen(s), 0, 0, &g_loc);
    g_n[3]++;
    if (memcmp(&pa, &pb, sizeof pa)) {
        snprintf(m, sizeof m, "\"%.200s\" port %x %d %.17g retail %x %d %.17g", s, pa.flags, pa.nbytes, pa.dval, pb.flags, pb.nbytes, pb.dval);
        bad(3, m);
    }
    /* _atof_l: retail's whole function vs the port's front (crt_atof_l's loop) + crt_fltin2 */
    const char *p = s;
    while (g_ctab[(uint8_t)*p + 1] & 8) p++;   /* mb_cur_max 2: retail's _isctype_l answers pctype for c in −1..255 too */
    crt_flt pc;
    const double da = crt_fltin2(&pc, p, (int32_t)strlen(p), 0, 0, (const crt_localeinfo *)&g_loc)->dval;
    const double db = R_ATOF_L(s, &g_loc);
    g_n[4]++;
    if (memcmp(&da, &db, 8)) {
        snprintf(m, sizeof m, "\"%.200s\" port %.17g retail %.17g", s, da, db);
        bad(4, m);
    }
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: atof_diff <ys6_win_dx9.exe> <strings.txt> [n_ld12]\n");
        return 2;
    }
    const int r = map_exe(argv[1]);
    if (r) {
        fprintf(stderr, "map_exe %s: %d\n", argv[1], r);
        return 2;
    }
    g_crtfltin.pow10pos = (const uint8_t *)0x56d508;
    g_crtfltin.pow10neg = (const uint8_t *)0x56d668;
    g_crtfltin.dblfmt = (const int32_t *)0x56d4d4;
    const long nld = argc > 3 ? atol(argv[3]) : 1000000;
    t_ld12(nld);
    FILE *f = fopen(argv[2], "rb");
    if (!f) return 2;
    static char line[4096];
    long k = 0;
    while (fgets(line, sizeof line, f)) {
        size_t n = strlen(line);
        if (n && line[n - 1] == '\n') line[--n] = 0;
        /* "\x01" escapes nothing: the file holds raw bytes; a line's locale = its index's: '.' / ',' and mb_cur_max 1 / 2 */
        const int v = (int)(k++ % 8);
        loc_init(v == 7 ? 2 : 1, v == 6 ? ',' : '.');
        t_str(line);
    }
    fclose(f);
    long tb = 0;
    for (int i = 0; i < 5; i++) {
        printf("%-16s %ld cases, %ld mismatches\n", g_names[i], g_n[i], g_bad[i]);
        tb += g_bad[i];
    }
    printf("atof_diff: %s\n", tb ? "FAIL" : "PASS");
    return tb ? 1 : 0;
}
