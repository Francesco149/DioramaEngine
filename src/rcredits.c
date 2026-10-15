/* rcredits.c — the credits roll's draw. See rcredits.h. */
#include "rcredits.h"

static int32_t s_on;
static rchannel s_credits[CREDITS_N];
int32_t *g_credits_on = &s_on;
rchannel *g_credits = s_credits;

/* FUN_0040bd20: while the roll is on, its channels in order */
void credits_draw(void)
{
    if (!*g_credits_on) return;
    for (int i = 0; i < CREDITS_N; i++) rs_channel_draw(&g_credits[i]);
}
