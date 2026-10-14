/* test_crandom.c — src/crandom.c: the MT11213B generator from the static seed. The golden words
 * come from an independent Python model of the same recurrence (regression guard); retail
 * equality is the rhost shadow's job (crandom_* hooks). */
#include "t.h"
#include "crandom.h"

static crandom r;

TEST(crandom_init_recurrence)
{
    uint32_t seed = CRANDOM_SEED;
    crandom_init(&r, &seed);
    CHECK_EQ(r.idx, CRANDOM_N);                /* the first draw reloads */
    CHECK_EQ(r.mt[0], 0x1571);
    CHECK_EQ(r.mt[1], 0x4d98ee96);
    CHECK_EQ(r.mt[350], 0x82816fb2);
}

TEST(crandom_draws)
{
    uint32_t seed = CRANDOM_SEED;
    crandom_init(&r, &seed);
    CHECK_EQ(crandom_next(&r), 0xef3f3f3f);
    CHECK_EQ(r.idx, 1);
    CHECK_EQ(crandom_next(&r), 0x70082175);
    CHECK_EQ(crandom_next(&r), 0xdaf6eaf5);
    CHECK_EQ(crandom_next(&r), 0x2a16a63e);
    while (r.idx < CRANDOM_N - 1) crandom_next(&r);
    CHECK_EQ(crandom_next(&r), 0xeed79326);     /* word 350 */
    CHECK_EQ(r.idx, CRANDOM_N);
    CHECK_EQ(crandom_next(&r), 0xd1237799);     /* second reload, word 0 */
}

TEST(crandom_globals_and_discard)
{
    crandom *saved = g_crandom;
    g_crandom = &r;
    uint32_t seed = CRANDOM_SEED;
    crandom_init(&r, &seed);
    random_discard(0x10000 + 3);               /* & 0x3FF → 3 */
    CHECK_EQ(r.idx, 3);
    CHECK_EQ(random_u32(), 0x2a16a63e);
    crandom_init(&r, &seed);
    CHECK_EQ(random_u15(), 0xef3f3f3f >> 17);
    crandom_init(&r, &seed);
    random_discard(0x3FF);                     /* 1023 = 2 reloads + 321 */
    CHECK_EQ(r.idx, 1023 - 2 * CRANDOM_N);
    g_crandom = saved;
}
