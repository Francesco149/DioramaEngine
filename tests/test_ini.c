/* test_ini.c — src/ini.c: retail's tokenizer rules, sections, getters and quirks. */
#include "t.h"
#include "ini.h"
#include "mbcs.h"

static ini F;
static void load(const char *text) { ini_free(&F); ini_init(&F, "mem"); ini_parse(&F, text); }

TEST(ini_sections_keys_values)
{
    mbcs_init(1252);
    load("IniVersion=0x103\r\n[renderer]\r\nWindowed=1\r\nBackBufferWidth=800\r\n[Kernel]\r\nWindowPosX=-5\r\n");
    int32_t v = 0;
    CHECK_EQ(ini_get_int(&F, "IniVersion", &v), 0);          /* unnamed section, current after load */
    CHECK_EQ(v, 259);
    ini_select(&F, "RENDERER");                              /* sections: case-insensitive */
    CHECK_EQ(ini_get_int(&F, "BackBufferWidth", &v), 0); CHECK_EQ(v, 800);
    uint8_t b = 0;
    CHECK_EQ(ini_get_byte(&F, "Windowed", &b), 0); CHECK_EQ(b, 1);
    CHECK_EQ(ini_get_int(&F, "windowed", &v), INI_E_NOKEY);   /* keys: exact */
    ini_select(&F, "kernel");
    CHECK_EQ(ini_get_int(&F, "WindowPosX", &v), 0); CHECK_EQ(v, -5);
    ini_select(&F, "audio");                                 /* new, empty */
    CHECK_EQ(ini_get_int(&F, "BgmVolume", &v), INI_E_NOKEY);
    CHECK_EQ(F.n, 4);
}

TEST(ini_bases_and_floats)
{
    load("a=0x1F\nb=0b101\nc=017\nd=12abc\ne=0.35\nf=-2.5e1\n");
    int32_t v; float x;
    ini_get_int(&F, "a", &v); CHECK_EQ(v, 31);
    ini_get_int(&F, "b", &v); CHECK_EQ(v, 5);
    ini_get_int(&F, "c", &v); CHECK_EQ(v, 17);              /* leading 0: still base 10 */
    ini_get_int(&F, "d", &v); CHECK_EQ(v, 12);
    CHECK_EQ(ini_get_float(&F, "e", &x), 0); CHECK(x == 0.35f);
    ini_get_float(&F, "f", &x); CHECK(x == -25.0f);
    CHECK_EQ(ini_get_float(&F, "zz", &x), INI_E_NOFLOAT);
}

TEST(ini_tokenizer_rules)
{
    /* tabs → spaces, runs collapse, trailing spaces trimmed, blanks after '=' skipped,
     * comments only at column 0, quotes verbatim */
    load("k1=\t  v  w   \n;  a comment\t\r\nk2=\"a  b\t\"\n  k3=x\nk4=y ;not a comment\n");
    ini_item *it = ini_find(&F, "k1");
    CHECK(it != NULL); CHECK_STR(it->value, "v w");
    CHECK_STR(F.secs[0].items[1].key, ""); CHECK_STR(F.secs[0].items[1].value, ";  a comment\t");
    it = ini_find(&F, "k2"); CHECK(it != NULL); CHECK_STR(it->value, "\"a  b\t\"");
    CHECK(ini_find(&F, " k3") != NULL);                        /* one leading space survives */
    it = ini_find(&F, "k4"); CHECK_STR(it->value, "y ;not a comment");
}

TEST(ini_quirk_spaced_key)
{
    load("Windowed = 1\n");                                     /* the key is "Windowed " */
    int32_t v = 0;
    CHECK_EQ(ini_get_int(&F, "Windowed", &v), INI_E_NOKEY);
    CHECK_EQ(ini_get_int(&F, "Windowed ", &v), 0); CHECK_EQ(v, 1);
}

TEST(ini_strings)
{
    load("PlayerName=\"Adol Christin\"\nBare=Adol\nEsc=\"a\\tb\\\\c\\qd\"\nShort=\"abcdef\"\n");
    char s[64];
    CHECK_EQ(ini_get_str(&F, "PlayerName", s, 50, 0), 0); CHECK_STR(s, "Adol Christin");
    ini_get_str(&F, "Bare", s, 50, 0); CHECK_STR(s, "dol");          /* the 1st char is taken for a quote */
    ini_get_str(&F, "Esc", s, 50, 1); CHECK_STR(s, "a\tb\\cd");       /* unknown escape: both chars dropped */
    ini_get_str(&F, "Esc", s, 50, 0); CHECK_STR(s, "a\\tb\\\\c\\qd");
    ini_get_str(&F, "Short", s, 4, 0); CHECK_STR(s, "abc");           /* n bytes incl. the NUL */
    CHECK_EQ(ini_get_str(&F, "Short", s, 0, 0), INI_E_FAIL);
}

TEST(ini_mb_copy_quirk)
{
    char d[16];
    ini_strncpy_mb(d, "ab\x82\x30" "cd", 16);                  /* lead byte + '0': copy stops */
    CHECK_STR(d, "ab");
    ini_strncpy_mb(d, "ab\x82\xa0" "cd", 4);                   /* a pair never split */
    CHECK_STR(d, "ab");
    ini_strncpy_mb(d, "abcdef", 4);
    CHECK_STR(d, "abc");
    ini_free(&F);
}

/* FUN_004c9060: a quoted GUID, parsed by position (little-endian Data1..3, then the bytes) */
TEST(ini_guid)
{
    load("a=\"{D7B71E3E-4340-11CF-8A6E-0123456789AB}\"\nb=\"{D7B71E3E}\"\n");
    uint8_t g[16];
    memset(g, 0xEE, sizeof g);
    CHECK_EQ(ini_get_guid(&F, "a", g), 0);
    static const uint8_t want[16] = { 0x3E, 0x1E, 0xB7, 0xD7, 0x40, 0x43, 0xCF, 0x11, 0x8A, 0x6E, 0x01, 0x23, 0x45, 0x67, 0x89, 0xAB };
    CHECK(!memcmp(g, want, 16));
    CHECK_EQ(ini_get_guid(&F, "b", g), (int32_t)0x80004005u);   /* shorter than 38: untouched */
    CHECK(!memcmp(g, want, 16));
    CHECK_EQ(ini_get_guid(&F, "c", g), INI_E_NOKEY);
}
