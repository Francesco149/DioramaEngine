/* test_ginifile.c — src/ginifile.c (retail's CIniFile on retail's MSVC containers): the same results as src/ini.c on
 * ys6_win.ini-style text, retail's own common.ini rebuilt byte for byte by the writers + save (the setter sequence of
 * 0x40a320 with UserProfileHere missing), the heap's sizes / order (no leaks), the writers' quirks. */
#include <stdlib.h>
#include "t.h"
#include "ginifile.h"
#include "ini.h"
#include "mbcs.h"

static gini_calls s_saved;
static int s_hooked;
/* ---------- the heap trace ---------- */
#define MAXLIVE 4096
static void *live[MAXLIVE];
static int nlive, trace_on;
static char trace[8192];
static void tr(const char *fmt, unsigned v) { if (trace_on) { size_t l = strlen(trace); snprintf(trace + l, sizeof trace - l, fmt, v); } }
static void *t_new(uint32_t n) { void *p = malloc(n ? n : 1); live[nlive++] = p; tr("+%u ", n); return p; }
static void t_del(void *p)
{
    if (!p) { tr("-0 ", 0); return; }
    for (int i = 0; i < nlive; i++) if (live[i] == p) { live[i] = live[--nlive]; free(p); tr("- ", 0); return; }
    t_fail(__FILE__, __LINE__, "heap", "free of an unknown block");
}

/* ---------- the File class over memory ---------- */
static char wbuf[65536];
static uint32_t wlen;
static char *rbuf;
static uint32_t rlen;
static int32_t m_open(gi_file *f, const char *path, uint32_t a)
{
    FILE *fp = fopen(path, "rb");
    if (!fp) return GINI_E_OPEN;
    fseek(fp, 0, SEEK_END); rlen = (uint32_t)ftell(fp); fseek(fp, 0, SEEK_SET);
    rbuf = malloc(rlen + 1);
    if (fread(rbuf, 1, rlen, fp) != rlen) { fclose(fp); return GINI_E_OPEN; }
    fclose(fp);
    f->handle = 1;
    return 0;
}
static uint32_t m_size(gi_file *f) { return rlen; }
static int32_t m_read(gi_file *f, void *b, uint32_t n, uint32_t *got) { memcpy(b, rbuf, n); return 0; }
static void m_close(gi_file *f) { if (f->handle == 1) { free(rbuf); rbuf = NULL; } f->handle = -1; }
static int32_t m_create(gi_file *f, const char *p, uint32_t a) { wlen = 0; f->handle = 2; return 0; }
static uint32_t m_pos(gi_file *f) { return wlen; }
static int32_t m_write(gi_file *f, const void *b, uint32_t n, uint32_t *d) { memcpy(wbuf + wlen, b, n); wlen += n; return 0; }

static void hooks(void)
{
    if (!s_hooked) { s_saved = g_gini_calls; s_hooked = 1; }
    gini_calls *c = &g_gini_calls;
    c->str_new = c->a56_new = c->a52_new = c->its_aux_new = c->secs_aux_new = c->itc_aux_new = c->ld_new = t_new;
    void (**d[])(void *) = { &c->cp_delete, &c->tidy_delete, &c->sc_delete, &c->cs_delete, &c->it_del_value,
        &c->it_del_key, &c->its_tidy_delete, &c->its_aux_delete, &c->sec_del_name, &c->secs_tidy_delete,
        &c->secs_aux_delete, &c->ini_del_path, &c->in56_delete, &c->in52_delete, &c->va_delete, &c->init_del_name,
        &c->sel_del_name, &c->get_del_value, &c->get_del_key, &c->ld_del_bad, &c->ld_delete, &c->sv_del_hdr_b,
        &c->sv_del_hdr_a, &c->sv_del_hdr, &c->sv_del_hdr_fail, &c->sv_del_key_b, &c->sv_del_key_a, &c->sv_del_key,
        &c->sv_del_key_fail, &c->sv_del_cmt, &c->sv_del_cmt_fail };
    for (size_t i = 0; i < sizeof d / sizeof *d; i++) *d[i] = t_del;
    c->ld_open = m_open; c->ld_size = m_size; c->ld_read = m_read;
    c->ld_close = c->ld_dtor = c->ld_dtor_open = c->ld_dtor_bad = c->sv_dtor = m_close;
    c->sv_create = m_create; c->sv_pos = m_pos; c->sv_write_sec = c->sv_write_key = c->sv_write_cmt = m_write;
}

/* ---------- compare with src/ini.c ---------- */
static void same(cini *g, ini *o, const char *what)
{
    CHECK((int)(g->secs.last - g->secs.first) == o->n);
    for (int i = 0; i < o->n && i < (int)(g->secs.last - g->secs.first); i++) {
        gi_section *s = &g->secs.first[i];
        CHECK_STR(ms_cstr(&s->name), o->secs[i].name);
        CHECK((int)(s->items.last - s->items.first) == o->secs[i].n);
        for (int k = 0; k < o->secs[i].n && k < (int)(s->items.last - s->items.first); k++) {
            gi_item *it = &s->items.first[k];
            CHECK_STR(ms_cstr(&it->key), o->secs[i].items[k].key);
            CHECK_STR(ms_cstr(&it->value), o->secs[i].items[k].value);
            CHECK(it->key.size == strlen(ms_cstr(&it->key)) && it->value.size == strlen(ms_cstr(&it->value)));
            CHECK(it->key.res >= it->key.size && it->value.res >= it->value.size);
        }
    }
    static const char *const keys[] = { "IniVersion", "Windowed", "Windowed ", "BackBufferWidth", "Gamma", "Name", "Esc",
                                        "Long", "Guid", "Bin", "Missing", "k20", "" };
    static const char *const secs[] = { NULL, "", "renderer", "RENDERER", "game", "Input", "audio", "nosuch" };
    for (size_t si = 0; si < sizeof secs / sizeof *secs; si++) {
        gini_select(g, secs[si]);
        ini_select(o, secs[si]);
        CHECK((int)g->cur == o->cur);
        for (size_t ki = 0; ki < sizeof keys / sizeof *keys; ki++) {
            int32_t a = 7, b = 7; uint8_t x = 9, y = 9; float fa = 1, fb = 1;
            char sa[64], sb[64]; uint8_t ga[16] = { 0 }, gb[16] = { 0 };
            CHECK(gini_get_int(g, keys[ki], &a) == ini_get_int(o, keys[ki], &b) && a == b);
            CHECK(gini_get_byte(g, keys[ki], &x) == ini_get_byte(o, keys[ki], &y) && x == y);
            CHECK(gini_get_float(g, keys[ki], &fa) == ini_get_float(o, keys[ki], &fb) && fa == fb);
            for (int e = 0; e < 2; e++) {
                memset(sa, 0x55, sizeof sa); memset(sb, 0x55, sizeof sb);
                const int32_t ra = gini_get_str(g, keys[ki], sa, sizeof sa, e), rb = ini_get_str(o, keys[ki], sb, sizeof sb, e);
                CHECK(ra == rb);
                if (ra >= 0) CHECK_STR(sa, sb);
            }
            CHECK(gini_get_guid(g, keys[ki], ga) == ini_get_guid(o, keys[ki], gb) && !memcmp(ga, gb, 16));
        }
    }
}

static const char s_text[] =
    "IniVersion=0x103\r\n"
    "; a comment\tline\r\n"
    "\r\n"
    "[renderer]\r\n"
    "Windowed = 1\r\n"
    "BackBufferWidth=1280\r\n"
    "Gamma=\t 1.25\r\n"
    "Guid=\"{6F1D2B61-D5A0-11CF-BFC7-444553540000}\"\r\n"
    "Long=\"a value well past fifteen characters\"\r\n"
    "[game]\r\n"
    "Name=\"\x83\x41\x83\x68\x83\x8b Christin\"\r\n"
    "Esc=\"tab\\there \\\"q\\\" back\\\\slash\\n\"\r\n"
    "Bin=0b1011\r\n"
    "  spaced   out   key = x\r\n"
    "nokeyline\r\n"
    "[Input]\r\n"
    "k0=0\r\nk1=1\r\nk2=2\r\nk3=3\r\nk4=4\r\nk5=5\r\nk6=6\r\nk7=7\r\nk8=8\r\nk9=9\r\nk10=10\r\nk11=11\r\nk12=12\r\n"
    "k13=13\r\nk14=14\r\nk15=15\r\nk16=16\r\nk17=17\r\nk18=18\r\nk19=19\r\nk20=-20\r\n"
    "[RENDERER]\r\n"
    "Windowed=0\r\n"
    "[audio]\r\n"
    "[s1]\r\n[s2]\r\n[s3]\r\n[s4]\r\n[s5]\r\n[s6]\r\n[s7]\r\n[s8]\r\n[s9]\r\n[s10]\r\n"
    "[a section name longer than 15]  \r\n"
    "x=[bracket = verbatim]\r\n"
    "Missing=";

static void unhook(void) { g_gini_calls = s_saved; }

TEST(gini_heap_trace)
{
    mbcs_init(932);
    hooks();
    cini g;
    trace[0] = 0; trace_on = 1;
    gini_init(&g, "ys6_win.ini");
    gini_parse(&g, "a=1\nb=2\nc=3\nd=4\ne=5\n");
    trace_on = 0;
    /* 32-bit: +4 +4 +52 +4 - (init), +56 +112 - +168 - +224 - +336 - (caps 1, 2, 3, 4, 6) */
    if (sizeof(void *) == 4) CHECK_STR(trace, "+4 +4 +52 +4 - +56 +112 - +168 - +224 - +336 - ");
    CHECK(g.secs.first[0].items.end - g.secs.first[0].items.first == 6);
    gini_free(&g);
    CHECK_EQ(nlive, 0);
    unhook();
}

TEST(gini_same_as_ini)
{
    mbcs_init(932);
    hooks();
    cini g; ini o;
    gini_init(&g, "a path that is longer than fifteen.ini");
    ini_init(&o, "mem");
    gini_parse(&g, s_text);
    ini_parse(&o, s_text);
    same(&g, &o, "text");
    gini_free(&g);
    ini_free(&o);
    CHECK_EQ(nlive, 0);
    unhook();
}

TEST(gini_common_ini_roundtrip)
{
    const char *dir = t_game_dir();
    if (!dir) SKIP("no game copy");
    char path[512];
    snprintf(path, sizeof path, "%s/common.ini", dir);
    FILE *fp = fopen(path, "rb");
    if (!fp) SKIP("no common.ini");
    static char want[4096];
    const size_t wn = fread(want, 1, sizeof want - 1, fp);
    fclose(fp);
    want[wn] = 0;
    mbcs_init(932);
    hooks();
    cini g; ini o;
    gini_init(&g, path);
    CHECK_EQ(gini_load(&g), 0);
    ini_init(&o, path);
    ini_parse(&o, want);
    same(&g, &o, "common.ini");
    ini_free(&o);
    char base[260] = "?";
    gini_select(&g, NULL);
    CHECK_EQ(gini_get_str(&g, "BaseDir", base, sizeof base, 0), 0);
    CHECK(base[0] == 0);
    gini_free(&g);
    gini_init(&g, path);
    gini_set_str(&g, "BaseDir", "", 0);
    gini_set_str(&g, NULL, "", 0);
    gini_set_str(&g, NULL, " Location of save data: 0=\"%userprofile%\\Application Data\" 1=EXE folder", 0);
    gini_set_int(&g, "UserProfileHere", 0, 10);
    gini_set_str(&g, NULL, "", 0);
    gini_set_str(&g, NULL, "To delete data, find the folder under the user\\(username)\\ folder.", 0);
    CHECK_EQ(gini_save(&g), 0);
    CHECK_EQ(wlen, wn);
    CHECK(!memcmp(wbuf, want, wn));
    wlen = 12345;
    CHECK_EQ(gini_save(&g), 0);                 /* not dirty: nothing written */
    CHECK_EQ(wlen, 12345);
    gini_free(&g);
    CHECK_EQ(nlive, 0);
    unhook();
}

TEST(gini_writers)
{
    mbcs_init(932);
    hooks();
    cini g;
    gini_init(&g, "w.ini");
    gini_select(&g, "game");
    gini_set_str(&g, "Name", "tab\there \"q\" back\\slash\n\x01", 1);
    gini_set_int(&g, "Hex", 255, 16);
    gini_set_int(&g, "Bin", 5, 2);
    gini_set_int(&g, "Bad", 5, 7);
    gini_set_int(&g, "Hex", -1, 16);
    gini_select(&g, "GAME");
    char s[64];
    int32_t v;
    /* the writer escapes '"' as \", the reader drops an unknown escape whole: the quotes are lost on the round trip */
    CHECK_EQ(gini_get_str(&g, "Name", s, sizeof s, 1), 0);
    CHECK_STR(s, "tab\there q back\\slash\n");
    CHECK_EQ(gini_get_int(&g, "Bin", &v), 0);
    CHECK_EQ(v, 5);
    CHECK_EQ(gini_save(&g), 0);
    static const char want[] = "[game]\r\nName=\"tab\\there \\\"q\\\" back\\\\slash\\n\"\r\nHex=0xffffffff\r\nBin=0b101\r\n"
                               "Bad=(error)\r\n";
    CHECK_EQ(wlen, strlen(want));
    CHECK(!memcmp(wbuf, want, wlen));
    gini_clear(&g);
    CHECK(g.secs.first == g.secs.last && g.dirty == 1);
    gini_free(&g);
    CHECK_EQ(nlive, 0);
    unhook();
}
