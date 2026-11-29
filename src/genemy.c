/* genemy.c — the per-enemy AI routines by retail VA. See genemy.h. */
#include "genemy.h"
#include <stddef.h>
#include "genemy_a.h"
#include "genemy_b.h"
#include "genemy_c.h"
#include "genemy_d.h"
#include "genemy_e.h"
#include "genemy_f.h"
#include "genemy_g.h"
#include "genemy_h.h"

const genemy_ent g_enemy_ais[GENEMY_N] = {
    { 0x455d20u, enemy_ai33 },
    { 0x455f70u, enemy_ai48 },
    { 0x4563c0u, enemy_ai71 },
    { 0x456720u, enemy_ai72 },
    { 0x457400u, enemy50_ai },
    { 0x4578f0u, enemy51_ai },
    { 0x457b00u, enemy52_ai },
    { 0x457e70u, enemy55_ai },
    { 0x458170u, enemy_ai59 },
    { 0x4587d0u, enemy60_ai },
    { 0x458ab0u, enemy_ai61 },
    { 0x45aca0u, enemy_ai62 },
    { 0x45b370u, enemy_ai63 },
    { 0x45b670u, enemy_ai64 },
    { 0x45beb0u, enemy_ai65 },
    { 0x45c560u, enemy_ai66 },
    { 0x45cc60u, enemy_ai67 },
    { 0x45d3d0u, enemy_ai68 },
    { 0x45dc50u, enemy_ai69 },
    { 0x45e310u, enemy_ai70 },
    { 0x45e990u, enemy_ai3 },
    { 0x45ee60u, enemy_ai4 },
    { 0x45f270u, enemy5_ai },
    { 0x45f660u, enemy_ai7 },
    { 0x45fa20u, enemy_ai8 },
    { 0x460260u, enemy_ai9 },
    { 0x4605f0u, enemy_ai10 },
    { 0x460a30u, enemy11_ai },
    { 0x460e80u, enemy_ai12 },
    { 0x461160u, enemy_ai13 },
    { 0x461520u, enemy_ai14 },
    { 0x461850u, enemy_ai15 },
    { 0x461b30u, enemy_ai16 },
    { 0x461d80u, enemy_ai17 },
    { 0x462250u, enemy_ai18 },
    { 0x462cd0u, enemy_ai19 },
    { 0x462f90u, enemy_ai20 },
    { 0x4632e0u, enemy_ai21 },
    { 0x463770u, enemy_ai22 },
    { 0x463c50u, enemy_ai23 },
    { 0x464360u, enemy_ai24 },
    { 0x464680u, enemy_ai25 },
    { 0x464c50u, enemy_ai26 },
    { 0x465160u, enemy_ai27 },
    { 0x4657f0u, enemy_ai28 },
    { 0x465eb0u, enemy_ai29 },
    { 0x4663c0u, enemy_ai30 },
    { 0x466890u, enemy_ai31 },
    { 0x466d70u, enemy_ai32 },
    { 0x467250u, enemy_ai35 },
    { 0x4675c0u, enemy_ai36 },
    { 0x4678b0u, enemy_ai37 },
    { 0x467d10u, enemy_ai38 },
    { 0x4680e0u, enemy_ai39 },
    { 0x468450u, enemy_ai40 },
    { 0x468910u, enemy_ai41 },
    { 0x469210u, enemy_ai42 },
    { 0x469480u, enemy_ai44 },
    { 0x4696d0u, enemy_ai45 },
    { 0x469bb0u, enemy_ai46 },
    { 0x46af10u, enemy_ai47 },
    { 0x46b910u, enemy_ai49 },
};

const genemy_ent *enemy_ai_find(uint32_t va)
{
    size_t lo = 0, hi = GENEMY_N;
    while (lo < hi) {
        const size_t m = (lo + hi) / 2;
        if (g_enemy_ais[m].va < va) lo = m + 1;
        else hi = m;
    }
    return lo < GENEMY_N && g_enemy_ais[lo].va == va ? &g_enemy_ais[lo] : NULL;
}

void enemy_ai_at(gplayer *a, uint32_t va)
{
    const genemy_ent *e = enemy_ai_find(va);
    if (e) e->fn(a);
}
