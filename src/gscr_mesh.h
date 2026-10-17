/* gscr_mesh.h — the event scripts' mesh handlers (the interpreter 0x491660's), each on the first live GoMesh of a name
 * (0x43eba0): killed (0x495b50), its alpha faded (0x495bb0) or set (0x495c00), homing toward a point (0x495cb0) and done with
 * it (0x495da0), moved (0x495d10), an item dropped at it (0x495d40 → 0x4a88f0, gscr_xx.c), its collision on by default
 * (0x495d70). No retail globals, no retail call gates. */
#pragma once
#include <stdint.h>

/* GoMesh's fields these handlers touch that gupdate.h's gmeshobj leaves unnamed (retail offsets) */
#define GMESH_F(m, o) (*(float *)(void *)((uint8_t *)(m) + (o)))
#define GMESH_ALPHA 0x384                 /* the alpha (0x495c00 sets it) */
#define GMESH_ALPHA_TO 0x388              /* its fade's target … */
#define GMESH_ALPHA_RATE 0x38c            /* … by this a frame (1 / frames; 1: at once) */
#define GMESH_COLL_ON(m) (((uint8_t *)(m))[0x2bd])   /* +0x2BD (the constructor sets it; 0x495d70) */

void scr_mesh_kill(const char *name);                                  /* FUN_00495b50 (stdcall, retn 4) */
void scr_mesh_fade(const char *name, float to, int32_t frames);        /* FUN_00495bb0 (stdcall, retn 0Ch) */
void scr_mesh_alpha(const char *name, float a);                        /* FUN_00495c00 (stdcall, retn 8) */
void scr_mesh_home(const char *name, const float *to, float reach, float speed);   /* FUN_00495cb0 (stdcall, retn 10h) */
void scr_mesh_move(const char *name, const float *pos);                /* FUN_00495d10 (stdcall, retn 8) */
void scr_mesh_drop(int32_t item, int32_t water, const char *name);     /* FUN_00495d40 (stdcall, retn 0Ch) */
void scr_mesh_coll(const char *name, int32_t on);                      /* FUN_00495d70 (stdcall, retn 8) */
uint8_t scr_mesh_still(const char *name);                              /* FUN_00495da0 (stdcall, retn 4; AL) */
