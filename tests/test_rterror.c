/* test_rterror.c — src/rterror.c: the RuntimeError message format (0x4c3f70) and the RuntimeError's text (0x4c42b0). Expected
 * values read off retail's asm (the named phrases overwritten by the table search's empty string, the 0x80FF00xx texts, the
 * "\r\n->" join); retail equality on live data is the rhost shadow's job (rt_format / rt_error_text rows). */
#include "t.h"
#include "rterror.h"

TEST(rterror_format_codes)
{
    char out[100];                                                    /* (retail passes 300: CHECK_STR's buffer is smaller) */
    rt_format(out, sizeof out, (int32_t)0x80004005u, "x.cpp", 0);
    CHECK_STR(out, "E_FAIL(80004005h)\r\n->x.cpp");
    rt_format(out, sizeof out, 0, 0, 0);
    CHECK_STR(out, "ok.(00000000h)");
    rt_format(out, sizeof out, (int32_t)0x80ff000fu, "s_99\\", 0);
    CHECK_STR(out, "Object not found.(80ff000fh)\r\n->s_99\\");
    rt_format(out, sizeof out, (int32_t)0x80ff0009u, 0, 0);
    CHECK_STR(out, "Couldn't open file.(80ff0009h)");
    rt_format(out, sizeof out, (int32_t)0x88760999u, 0, 0);          /* not in the table: the name empty */
    CHECK_STR(out, "(88760999h)");
    rt_format(out, sizeof out, (int32_t)0x80ff0000u, 0, 0);          /* low word 0: the table search (none) */
    CHECK_STR(out, "(80ff0000h)");
    rt_format(out, 12, (int32_t)0x80004005u, 0, 0);                  /* 0x4c34c0: at most n − 1 bytes */
    CHECK_STR(out, "E_FAIL(8000");
}

TEST(rterror_text)
{
    char obj[512];                                                    /* strcmp: past CHECK_STR's buffer */
    rt_error(obj, 663, ".\\game\\g_scene.cpp", "msg");
    CHECK(!strcmp(obj, "msg\ng_scene.cpp(663)\n"));
    rt_error_text(obj, "plain.cpp", 7, 0, "extra");
    CHECK(!strcmp(obj, "->extra\nplain.cpp(7)\n"));
    rt_error_text(obj, 0, 0, "only", 0);
    CHECK(!strcmp(obj, "only\n"));
}
