/* gscrini.c — the ini writes a script reaches. See gscrini.h. */
#include "gscrini.h"
#include <string.h>
#include "gapp.h"
#include "ginifile.h"
#include "gpath.h"
#include "gsave.h"

static void no_enter(int k, uint32_t d) { (void)k; (void)d; }
static void no_leave(void) {}
gscrini_calls g_gscrini_calls = { no_enter, no_leave, GetUserNameA };
#define C g_gscrini_calls
#define GS_EV(k, d, x) do { C.enter((k), (d)); x; C.leave(); } while (0)

/* FUN_00406890: the save directory (0x4c72b0 with common.ini UserProfileHere, movzx) + "ys6_win.ini" (.rdata 0x52c518: three
 * dwords, the NUL included); EAX where the name went */
char *ini_user_path(char *out)
{
    GS_EV(GSI_K_USP, 0xc, user_save_path(out, *g_gapp_init.profile_here));   /* 0x40689e (push esi + 2 arguments) */
    char *e = out + strlen(out);
    memcpy(e, "ys6_win.ini", 12);
    return e;
}

/* FUN_0042e600: ys6_win.ini (0x406890) loaded, [game] SukuMizu = (CRC-32 0x4e5030 of GetUserNameA's name — the count it
 * leaves, the NUL included — + 0x5A0000A5) ^ 0x1834527D in radix 10, saved, freed. The frame: SEH (3 pushes), sub esp 248h,
 * the cookie's push — body ESP = entry − 0x258; the ini at +8, the name at +0x44, the path at +0x144 */
void ini_sukumizu(void)
{
    char path[260];
    cini f;
    char name[256];
    DWORD n;
    GS_EV(GSI_K_PATH, 0x25c, ini_user_path(path));                     /* 0x42e63f */
    GS_EV(GSI_K_GI_INIT, 0x25c, gini_init(&f, path));                  /* 0x42e653 */
    GS_EV(GSI_K_GI_LOAD, 0x258, gini_load(&f));                        /* 0x42e667 (its result unread) */
    GS_EV(GSI_K_GI_SELECT, 0x25c, gini_select(&f, "game"));            /* 0x42e675 (.rdata 0x52cb64) */
    memset(name, 0, sizeof name);                                       /* name[0] = 0, memset 0x4f6a50 (+1, 0, 255) */
    n = 256;
    C.user(name, &n);                                                  /* 0x42e6a5 */
    const uint32_t crc = crc32_of(name, n);                            /* 0x42e6b5 → 0x4e5030 (no gates) */
    const int32_t v = (int32_t)((crc + 0x5A0000A5u) ^ 0x1834527Du);
    GS_EV(GSI_K_GI_SINT, 0x264, gini_set_int(&f, "SukuMizu", v, 10)); /* 0x42e6d3 (.rdata 0x52fbcc) */
    GS_EV(GSI_K_GI_SAVE, 0x258, gini_save(&f));                        /* 0x42e6dc */
    GS_EV(GSI_K_GI_FREE, 0x258, gini_free(&f));                        /* 0x42e6f0 */
}
