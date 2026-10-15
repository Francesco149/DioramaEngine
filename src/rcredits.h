/* rcredits.h — the credits roll's screen channels: 94 at 0x56ef20, shown while 0x56ef18 is set (the roll's
 * 20 ms timer callback 0x40c070 and the pump's 0x40bfc0 move them; 0x40bda0 ends the roll). Retail layout;
 * tools/rhost binds the port to retail's globals. */
#pragma once
#include <stdint.h>
#include "rsprite.h"

#define CREDITS_N 94
extern int32_t *g_credits_on;             /* retail 0x56ef18 */
extern rchannel *g_credits;               /* retail 0x56ef20 */

void credits_draw(void);                  /* FUN_0040bd20 */
