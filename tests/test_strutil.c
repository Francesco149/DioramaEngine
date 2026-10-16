/* test_strutil.c — src/strutil.c, src/image.c, src/crt.c: the text markup's value parser, the
 * prefix test, the rect clip, the MSVC qsort. Expected values are read off retail's asm (the
 * stride-2 zero fill, the wrapped clip tests); retail equality on live data is the rhost shadow's
 * job (str_parse_ints, str_prefix_nocase, rect_clip, crt_qsort hooks). */
#include <stdlib.h>
#include "t.h"
#include "strutil.h"
#include "image.h"
#include "crt.h"

TEST(strutil_parse_ints_forms)
{
    int32_t v[2] = { 7, 7 };
    CHECK_EQ(str_parse_ints("12, -3", v, 2, 0, 0, ','), 2);
    CHECK_EQ(v[0], 12); CHECK_EQ(v[1], -3);
    CHECK_EQ(str_parse_ints("0x1F", v, 2, 0, 0, ','), 1);
    CHECK_EQ(v[0], 31); CHECK_EQ(v[1], 0);
    CHECK_EQ(str_parse_ints("0b101", v, 2, 0, 0, ','), 1);
    CHECK_EQ(v[0], 5);
    CHECK_EQ(str_parse_ints("1.5", v, 2, 0, 0, ','), 1);
    CHECK_EQ(v[0], 0x18000);                    /* 16.16 */
    CHECK_EQ(str_parse_ints("0xffff8080", v, 2, 0, 0, ','), 1);
    CHECK_EQ((uint32_t)v[0], 0xffff8080u);
    CHECK_EQ(str_parse_ints(" +4 ,\t5 ", v, 2, 0, 0, ','), 2);
    CHECK_EQ(v[0], 4); CHECK_EQ(v[1], 5);
}

TEST(strutil_parse_ints_errors_and_fill)
{
    int32_t v[4] = { 7, 7, 7, 7 };
    CHECK_EQ(str_parse_ints("", v, 4, 0, 0, ','), 0);
    CHECK_EQ(v[0], 0); CHECK_EQ(v[1], 7); CHECK_EQ(v[2], 0); CHECK_EQ(v[3], 7);   /* retail: stride 2 */
    CHECK_EQ(str_parse_ints("1;2", v, 2, 0, 0, ','), -1);                          /* unexpected character */
    CHECK_EQ(str_parse_ints("(3)", v, 2, '(', ')', ','), 1);
    CHECK_EQ(v[0], 3);
    CHECK_EQ(str_parse_ints("[3)", v, 2, '(', ')', ','), -1);                      /* wrong prefix */
    CHECK_EQ(str_parse_ints(",4", v, 2, 0, 0, ','), 1);                            /* an empty token stores nothing */
    CHECK_EQ(v[0], 4);
}

TEST(strutil_prefix_and_blanks)
{
    CHECK_EQ(str_prefix_nocase("COLOR:ff", "color"), 0);
    CHECK_EQ(str_prefix_nocase("col", "color"), -1);
    CHECK_EQ(str_prefix_nocase("count", "color"), 1);
    CHECK_EQ(str_prefix_nocase("x", ""), 0);
    const char *s = " \t ab";
    CHECK_EQ(str_skip_blanks(&s), 3);
    CHECK_STR(s, "ab");
}

TEST(image_rect_clip)
{
    const int32_t clip[4] = { 0, 0, 64, 32 };
    int32_t r[4] = { -3, 30, 10, 40 }, a[4] = { 0, 0, 13, 10 }, w = -1, h = -1;
    CHECK_EQ(rect_clip(clip, &w, &h, r, a), 1);
    CHECK_EQ(w, 10); CHECK_EQ(h, 2);
    CHECK_EQ(r[0], 0); CHECK_EQ(r[3], 32); CHECK_EQ(a[0], 3); CHECK_EQ(a[3], 2);
    int32_t r2[4] = { 70, 0, 80, 5 };
    h = -1;
    CHECK_EQ(rect_clip(clip, &w, &h, r2, NULL), 0);
    CHECK(w <= 0); CHECK_EQ(h, -1);                                               /* height not written */
    int32_t r3[4] = { 1, 2, 4, 9 };
    CHECK_EQ(rect_clip(NULL, &w, &h, r3, NULL), 1);
    CHECK_EQ(w, 3); CHECK_EQ(h, 7);
}

typedef struct { uint32_t key, tag; } kv;
static int cmp_kv(const void *a, const void *b) { return (int32_t)(((const kv *)a)->key - ((const kv *)b)->key); }

TEST(crt_qsort_sorts)
{
    srand(1);
    for (int n = 0; n < 200; n += 7) {
        kv v[200];
        for (int i = 0; i < n; i++) { v[i].key = (uint32_t)(rand() % 13); v[i].tag = (uint32_t)i; }
        crt_qsort(v, (uint32_t)n, sizeof *v, cmp_kv);
        uint32_t seen = 0;
        for (int i = 0; i < n; i++) {
            if (i) CHECK(v[i - 1].key <= v[i].key);
            seen += v[i].tag;
        }
        CHECK_EQ(seen, (uint32_t)(n * (n - 1) / 2));
    }
}

TEST(crt_qsort_unstable_order)
{
    /* equal keys: the order the VC 2005+ algorithm leaves (regression pin from the port; retail
     * equality is the shadow's) */
    kv v[12];
    const uint32_t keys[12] = { 3, 1, 3, 2, 1, 3, 0, 2, 1, 3, 0, 2 };
    for (int i = 0; i < 12; i++) { v[i].key = keys[i]; v[i].tag = (uint32_t)i; }
    crt_qsort(v, 12, sizeof *v, cmp_kv);
    char d[64];
    snprintf(d, sizeof d, "%u %u %u %u %u %u %u %u %u %u %u %u", v[0].tag, v[1].tag, v[2].tag, v[3].tag, v[4].tag, v[5].tag,
             v[6].tag, v[7].tag, v[8].tag, v[9].tag, v[10].tag, v[11].tag);
    CHECK_STR(d, "10 6 8 4 1 3 11 7 9 2 0 5");
}

TEST(crt_stricmp_ascii)
{
    CHECK_EQ(crt_stricmp("continue", "continue"), 0);
    CHECK_EQ(crt_stricmp("LOAD", "load"), 0);
    CHECK(crt_stricmp("load", "") > 0);
    CHECK(crt_stricmp("", "load") < 0);
    CHECK(crt_stricmp("timeattack_init", "timeattack_") > 0);
    CHECK_EQ(crt_stricmp("_", "_"), 0);
    CHECK(crt_stricmp("[", "A") < 0);            /* lowered, not raised: "A" → 0x61 > "[" 0x5b */
    CHECK_EQ(crt_stricmp("\x83A", "\x83a"), 0); /* a lead byte's trail is lowered too (byte-wise) */
}
