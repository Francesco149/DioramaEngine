/* test_crtfltin.c — atof's core (src/crt_fltin.c). The expected values are retail's: every string below is in the set
 * tools/crtdiff/run_atof_diff.sh ran against retail's own _fltin2 / _atof_l (2M strings, 0 differences); they pin VC9's
 * own answers where they are not the correctly rounded ones (an exact tie at 53 bits rounds DOWN; the 25-digit cap bumps
 * the 24th digit). The power tables + the double's format descriptor come from the user's exe (.data 0x56d4d4..). */
#include "t.h"
#include "crt_fltin.h"
#include <stdlib.h>

int32_t *crt_errno(void);
int32_t *crt_errno(void) { static int32_t e; return &e; }
void crt_invalid_parameter(void);
void crt_invalid_parameter(void) {}
char crt_fltin_decpt(const crt_localeinfo *loc) { return loc ? *(const char *)loc : '.'; }

static uint8_t g_data[0x1000];   /* .data 0x56d000..0x56dfff */
static int load_tables(void)
{
    const char *g = t_game_dir();
    if (!g) return 0;
    char p[1024];
    snprintf(p, sizeof p, "%s/ys6_win_dx9.exe", g);
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    uint8_t h[0x400];
    int ok = fread(h, 1, sizeof h, f) == sizeof h;
    const uint32_t pe = ok ? *(uint32_t *)(h + 0x3c) : 0;
    ok = ok && pe < 0x300;
    const uint16_t nsec = ok ? *(uint16_t *)(h + pe + 6) : 0, opt = ok ? *(uint16_t *)(h + pe + 20) : 0;
    for (int i = 0; ok && i < nsec; i++) {
        const uint8_t *s = h + pe + 24 + opt + 40 * i;
        const uint32_t va = *(uint32_t *)(s + 12), vs = *(uint32_t *)(s + 8), ra = *(uint32_t *)(s + 20);
        if (0x16d000u >= va && 0x16e000u <= va + vs) {
            ok = fseek(f, (long)(ra + 0x16d000u - va), SEEK_SET) == 0 && fread(g_data, 1, sizeof g_data, f) == sizeof g_data;
            fclose(f);
            if (!ok) return 0;
            g_crtfltin.pow10pos = g_data + 0x508;
            g_crtfltin.pow10neg = g_data + 0x668;
            g_crtfltin.dblfmt = (const int32_t *)(g_data + 0x4d4);
            return g_crtfltin.dblfmt[2] == 53;
        }
    }
    fclose(f);
    return 0;
}

static uint32_t u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static uint16_t u16(const uint8_t *p) { uint16_t v; memcpy(&v, p, 2); return v; }

TEST(crtfltin_mtold12)
{
    uint8_t ld[12];
    const char one[] = { 1 }, ten[] = { 1, 0 }, d10[] = { 9, 10 };   /* a rounded digit may be 10: 9·10 + 10 = 100 */
    crt_mtold12(one, 1, ld);
    CHECK_EQ(u16(ld + 10), 0x3fff);
    CHECK_EQ(u32(ld + 6), 0x80000000u);
    crt_mtold12(ten, 2, ld);
    CHECK_EQ(u16(ld + 10), 0x4002);
    CHECK_EQ(u32(ld + 6), 0xa0000000u);
    crt_mtold12(d10, 2, ld);
    CHECK_EQ(u16(ld + 10), 0x4005);
    CHECK_EQ(u32(ld + 6), 0xc8000000u);
}

TEST(crtfltin_vectors)
{
    if (!load_tables()) SKIP("no game data ($DIORAMA_GAME)");
    static const struct { const char *s; uint64_t bits; int32_t flags, nbytes; } v[] = {
        { "1.00000000", 0x3ff0000000000000ull, 0x0, 10 },          /* the shutdown's GammaValue ("%0.8f") */
        { "\t+09079442832619411", 0x434020da4265fbc9ull, 0x0, 19 }, /* a tie at 53 bits: down (glibc: …ca) */
        { "\t-44815.10902448E-317", 0x800000151e8bc857ull, 0x100, 21 },   /* a denormal (glibc: …58) */
        { "1e309", 0x7ff0000000000000ull, 0x80, 5 },
        { "2e5201", 0x7ff0000000000000ull, 0x80, 6 },              /* past the 5200 cap */
        { "1e-400", 0x0000000000000000ull, 0x100, 6 },
        { "  -1.5e+1junk", 0xc02e000000000000ull, 0x0, 9 },
        { "--1", 0x0000000000000000ull, 0x200, 0 },                 /* no digits: +0, nothing used */
        { "1e+x", 0x3ff0000000000000ull, 0x0, 1 },                  /* an invalid exponent: stops at the E */
        { "999999999999999999999995", 0x44ea784379d99db4ull, 0x0, 24 },
        { "9999999999999999999999995", 0x45208b2a2c280291ull, 0x0, 25 },   /* 25 digits: the 24th bumped to 10 */
        { "+.000123E-2", 0x3eb4a2cf4d5aa6c0ull, 0x0, 11 },
        { "4.9406564584124654e-324", 0x0000000000000001ull, 0x100, 23 },
        { "2.4703282292062327e-324", 0x0000000000000000ull, 0x100, 23 },
        { "1.7976931348623158e308", 0x7fefffffffffffffull, 0x0, 22 },
        { "0.1", 0x3fb999999999999aull, 0x0, 3 },
    };
    for (size_t i = 0; i < sizeof v / sizeof v[0]; i++) {
        crt_flt fl;
        memset(&fl, 0x5a, sizeof fl);
        crt_fltin2(&fl, v[i].s, (int32_t)strlen(v[i].s), 0, 0, (const crt_localeinfo *)".");
        uint64_t b;
        memcpy(&b, &fl.dval, 8);
        if (b != v[i].bits || fl.flags != v[i].flags || fl.nbytes != v[i].nbytes) {
            char d[200];
            snprintf(d, sizeof d, "\"%s\": %016llx %x %d, want %016llx %x %d", v[i].s, (unsigned long long)b, fl.flags, fl.nbytes,
                     (unsigned long long)v[i].bits, v[i].flags, v[i].nbytes);
            t_fail(__FILE__, __LINE__, "crt_fltin2", d);
            return;
        }
    }
    /* the decimal point is the locale's: ',' parses "1,5", '.' stops there */
    crt_flt fl;
    crt_fltin2(&fl, "1,5", 3, 0, 0, (const crt_localeinfo *)",");
    CHECK(fl.dval == 1.5 && fl.nbytes == 3);
    crt_fltin2(&fl, "1,5", 3, 0, 0, (const crt_localeinfo *)".");
    CHECK(fl.dval == 1.0 && fl.nbytes == 1);
}
