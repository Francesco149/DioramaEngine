/* t.h — minimal host unit-test framework. Tests self-register; tests/t_main.c runs them.
 *   TEST(name) { CHECK(cond); CHECK_EQ(a, b); if (!have_data) SKIP("why"); }
 * The runner prints one line per failure/skip and a final "N passed, M failed, K skipped". */
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef void (*t_fn)(void);
void t_register(const char *name, t_fn fn);
void t_fail(const char *file, int line, const char *expr, const char *detail);
void t_skip(const char *why);
const char *t_game_dir(void);   /* $DIORAMA_GAME or the default maximus copy; NULL if absent */

#define TEST(name) \
    static void name(void); \
    __attribute__((constructor)) static void t_reg_##name(void) { t_register(#name, name); } \
    static void name(void)

#define CHECK(c) do { if (!(c)) { t_fail(__FILE__, __LINE__, #c, NULL); return; } } while (0)
#define CHECK_EQ(a, b) do { \
        long long t_a = (long long)(a), t_b = (long long)(b); \
        if (t_a != t_b) { char t_d[96]; snprintf(t_d, sizeof t_d, "%lld (0x%llx) != %lld (0x%llx)", \
                                                 t_a, (unsigned long long)t_a, t_b, (unsigned long long)t_b); \
                          t_fail(__FILE__, __LINE__, #a " == " #b, t_d); return; } } while (0)
#define CHECK_STR(a, b) do { const char *t_a = (a), *t_b = (b); \
        if (!t_a || !t_b || strcmp(t_a, t_b)) { char t_d[256]; snprintf(t_d, sizeof t_d, "\"%s\" != \"%s\"", \
                                                 t_a ? t_a : "(null)", t_b ? t_b : "(null)"); \
                          t_fail(__FILE__, __LINE__, #a " == " #b, t_d); return; } } while (0)
#define SKIP(why) do { t_skip(why); return; } while (0)
