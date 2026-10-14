/* t_main.c — runner for tests registered through t.h. Optional argv filters run only tests
 * whose name contains one of the arguments. */
#include "t.h"
#include <stdlib.h>
#include <sys/stat.h>

#define MAXT 1024
static struct { const char *name; t_fn fn; } g_t[MAXT];
static int g_n, g_failed_cur, g_skipped_cur;

void t_register(const char *name, t_fn fn)
{
    if (g_n < MAXT) { g_t[g_n].name = name; g_t[g_n].fn = fn; g_n++; }
}
static const char *g_cur;
void t_fail(const char *file, int line, const char *expr, const char *detail)
{
    printf("FAIL %s  %s:%d  %s%s%s\n", g_cur, file, line, expr, detail ? "  — " : "", detail ? detail : "");
    g_failed_cur = 1;
}
void t_skip(const char *why) { printf("SKIP %s  %s\n", g_cur, why); g_skipped_cur = 1; }

const char *t_game_dir(void)
{
    static char buf[1024];
    const char *g = getenv("DIORAMA_GAME");
    if (!g || !*g) g = "/mnt/ephemeral/ys6-decomp/game";
    snprintf(buf, sizeof buf, "%s/release/data.ni", g);
    struct stat st;
    return stat(buf, &st) == 0 ? g : NULL;
}

int main(int argc, char **argv)
{
    int pass = 0, fail = 0, skip = 0;
    setvbuf(stdout, NULL, _IONBF, 0);   /* LeakSanitizer exits without flushing stdio */
    for (int i = 0; i < g_n; i++) {
        int want = argc < 2;
        for (int a = 1; a < argc; a++) if (strstr(g_t[i].name, argv[a])) want = 1;
        if (!want) continue;
        g_cur = g_t[i].name; g_failed_cur = g_skipped_cur = 0;
        g_t[i].fn();
        if (g_failed_cur) fail++; else if (g_skipped_cur) skip++; else pass++;
    }
    printf("%d passed, %d failed, %d skipped\n", pass, fail, skip);
    return fail ? 1 : 0;
}
