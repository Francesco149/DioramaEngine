/* gaim.h — the vector turn (0x41f8a0) and the throw's aim (0x41fdc0): the enemies' spinners and thrown actors, GoBoss2 /
 * GoBoss7 and GoXx sub 17 turn vectors with the first; the throws (0x462250, 0x465eb0, 0x482c80) aim with the second. */
#pragma once
#include <stdint.h>

/* FUN_0041f8a0 (cdecl): out = v turned toward to − from by at most max (radians), unit — the axis (to − from) × v, the
 * angle acos(v · unit(to − from)) capped at max, the axis-angle matrix through D3DXVec3Transform, normalized */
void aim_turn(float *out, const float *from, const float *v, const float *to, float max);
/* FUN_0041fdc0 (cdecl; AL 1: reachable): the launch direction from → to at speed under gravity g (the high arc or not) */
uint8_t aim_throw(float *out, float speed, float g, const float *from, const float *to, uint8_t high);
float atan2_f(float y, float x);          /* FUN_00434ba0 (cdecl; st0): GoXx sub 17's angles */
