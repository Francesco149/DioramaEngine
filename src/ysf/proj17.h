/* ysf/proj17.h — the projectile's pieces and behaviours that are Ys VI's (gxx17.c), for Felghana's update (ysf/xx5.c); only those two files include it:
 * it gives gxx17.c's short names a prefix. */
#pragma once
#include <d3dx9math.h>
#include "gcast.h"
#include "gxx17.h"
#include "ysf/actai.h"
#include "ysf/cursor.h"
#include "ysf/sprite.h"
#include "ysf/xx2.h"

#define G17
#define G17_SIDE(p) (((const yxx_proj *)(const void *)(p))->side)
#define G17_DOWN03 4u                     /* the statics' guard bits: 2 is behaviour 7's ray, 16 and 32 behaviour 36's lights */
#define G17_GROW 8u
#define G17_DUST 458
#define G17_SKIM 22
#define G17_WATER 4.8f
#define G17_TINT 24
#define G17_HEAL 102
#define G17_LIGHT(p) (p)->kind == 133 ? (long double)0.85f :
#define G17_LATER 8
#define actor_spawn yactor_spawn
#define atan2_f yatan2
#define vec_xz_unit(out, in) yspr_dir_flat(in, out)
#define frame_at g17_frame_at
#define fall g17_fall
#define step_v g17_step_v
#define at_add g17_at_add
#define hit_dot g17_hit_dot
#define reflect g17_reflect
#define slow g17_slow
#define corkscrew g17_corkscrew
#define weave g17_weave
#define tumble g17_tumble
#define bomb_volume g17_bomb_volume
#define b_fall_bounce g17_b_fall_bounce
#define b_corkscrew g17_b_corkscrew
#define b_weave g17_b_weave
#define b_bomb g17_b_bomb
#define b_bomb8 g17_b_bomb8
#define b_skip g17_b_skip
#define b_weave_pull g17_b_weave_pull
#define b_spiral g17_b_spiral
#define b_chain g17_b_chain
#define b_crack g17_b_crack
#define b_face g17_b_face
#define b_heal g17_b_heal
#define b_burst g17_b_burst
#define b_splash g17_b_splash
#define b_pop g17_b_pop
#define b_seek g17_b_seek
#define b_skim g17_b_skim
#define b_grab g17_b_grab

void lands73(gxx_proj *p);                /* behaviour 1 with the trail 73 meets the ground */
void fire_spreads(gxx_proj *p, const float *v);   /* the player's fire (kinds 20, 21): its light, its flames where it went out */
void frame_at(gxx *o);
void fall(gxx_proj *p, float *v);
void step_v(const gxx_proj *p, float *v);
void at_add(gxx_proj *p, const float *v);
float hit_dot(const gray *r, const float *v);
void reflect(gxx_proj *p, const gray *r, float *v, float dot);
void slow(gxx_proj *p, float *v, long double factor);
void corkscrew(const gxx_proj *p, D3DXVECTOR4 *out);
void weave(gxx *o);
void tumble(gxx *o);
void bomb_volume(gxx_proj *p);
void b_fall_bounce(gxx *o, int homing);
void b_corkscrew(gxx *o);
void b_weave(gxx *o);
void b_bomb(gxx *o);
void b_bomb8(gxx *o);
void b_skip(gxx *o);
void b_weave_pull(gxx *o);
void b_spiral(gxx *o);
void b_chain(gxx *o);
void b_crack(gxx *o);
void b_face(gxx *o);
void b_heal(gxx *o);
void b_burst(gxx *o);
void b_splash(gxx *o);
void b_pop(gxx *o);
void b_seek(gxx *o);
void b_skim(gxx *o);
void b_grab(gxx *o);
