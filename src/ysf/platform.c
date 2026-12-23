/* platform.c — the achievements and Galaxy's listeners with neither steam_api.dll nor Galaxy.dll present (the two flags the start-up
 * 0x407770 sets). Every function here begins with the same test, both flags zero: return; no state is touched before it. That
 * path is exact. The other one (statistics through the DLLs' interfaces, ~5 KB) does nothing here: PORT-DEBT(platform-glue,
 * simplified, 0x502900), Ys VI's answer too: the port runs with both DLLs hidden (docs/plans/standalone.md, Felghana).
 * The leaderboards (0x506340 .. 0x506710) have no port: their callers ask for the board object 0x595340 first, which only Steam makes
 * (written at 0x4078bc alone): the guards are 0x421ed7 (0x506340), 0x4df884 (0x506400, 0x506340), 0x4dfa53 (0x506340), 0x4e0bbb (0x506710),
 * 0x4e2357 (0x506520), 0x4e23d9 (0x5065f0), 0x4f27e6 (0x506520). */
#include "ysf/platform.h"
static uint8_t s_no;
yplat_refs g_yplat = { &s_no, &s_no, &s_no };
#define ABSENT (!*g_yplat.steam && !*g_yplat.galaxy)

/* YSF_00502900: achievement k (the names 0x57cb28 [k]) unlocked, then the "all of them" one checked (0x502800, the same two flags) */
void yach_unlock(int32_t k)
{
    (void)k;
    if (ABSENT) return;
}
/* YSF_00502980: after a boss or a kill: the counts of the enemies killed */
void yach_kills(void)
{
    if (ABSENT) return;
}
/* YSF_00502d40: the hours played, kept as a statistic */
void yach_play_time(uint32_t ms)
{
    (void)ms;
    if (ABSENT) return;
}
/* YSF_00502e30: the game finished in under 5 hours */
void yach_clear_time(uint32_t ms)
{
    (void)ms;
    if (ABSENT) return;
}
/* YSF_00502ea0: Chris */
void yach_chris(void)
{
    if (ABSENT) return;
}
/* YSF_00503050: Elena */
void yach_elena(void)
{
    if (ABSENT) return;
}
/* YSF_00503200: the statistic of state 36 */
void yach_36(void)
{
    if (ABSENT) return;
}
/* YSF_005032c0: five kills in one second */
void yach_kill(void)
{
    if (ABSENT) return;
}
/* YSF_005033c0: the statistic of state 3d */
void yach_3d(void)
{
    if (ABSENT) return;
}
/* YSF_005034e0: the statistic of state 34 */
void yach_34(void)
{
    if (ABSENT) return;
}
/* YSF_00503600: the level reached */
void yach_level(int32_t level)
{
    (void)level;
    if (ABSENT) return;
}
/* YSF_005036c0: the deaths */
void yach_death(void)
{
    if (ABSENT) return;
}
/* YSF_005037a0: every jewel */
void yach_jewels(void)
{
    if (ABSENT) return;
}
/* YSF_005038b0: every weapon forged */
void yach_forged(void)
{
    if (ABSENT) return;
}
/* YSF_005039e0: the game finished, by difficulty */
void yach_clear(void)
{
    if (ABSENT) return;
}
/* YSF_00503ad0: the spot */
void yach_spot(void)
{
    if (ABSENT) return;
}
/* YSF_00503af0: the boss rush finished, by difficulty */
void yach_rush(void)
{
    if (ABSENT) return;
}
/* YSF_00504870: Galaxy's listeners dropped, while signed in */
void ygalaxy_clear(void)
{
    if (!*g_yplat.galaxy_on) return;
}
