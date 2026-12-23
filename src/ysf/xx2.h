/* ysf/xx2.h — GoXx's second half in Felghana (0x4f2c70 .. 0x500d60); so far the projectile's maker (gxxnew.h xx_projectile), its set-up (sub 17) is retail's. */
#pragma once
#include "gxxnew.h"

typedef struct yxx_calls { void (*proj_setup)(gxx *x, const void *spec); } yxx_calls;     /* 0x4f604a -> 0x4f6090 (31 dwords) */
extern yxx_calls g_yxx_calls;
