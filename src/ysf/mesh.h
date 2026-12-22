/* ysf/mesh.h — GoMesh, GoParticle, GoPopup and GoScript's constructor (object/go_mesh.cpp ..) where Felghana has code of its own.
 * Shared with Ys VI: gupdate.c (the updates, the transform, the sweep), gscr_scene.c (GoMesh's constructor, its volume), gdtor.c, gpopup.c, rfx.c
 * (the popup), gdamage.c (a particle's own hit), gshadow.c, geffect.c (particle_find), gscr_env.c, gscr_flow.c. GoMesh: from +0x404 on Felghana
 * has +0x414 the effect / shadow flags, +0x418 what its culling sphere is larger by; the collision holders lie at +0x420 / +0x434 / +0x448. */
#pragma once
#include "gupdate.h"
#include "gobj.h"

typedef struct ymesh_refs {
    uint32_t *script_seq;                 /* 0x606654 GoScript's id sequence */
    const gobj_vt *vt_script;             /* .rdata 0x55d304 */
    uint8_t *wind_on;                     /* 0x5c4296 a loaded model's material sways */
} ymesh_refs;
extern ymesh_refs g_ymesh;

void ymesh_part_dtor(uint8_t *part);      /* YSF_004b3d10 */
void *ymesh_part_ctor(uint8_t *part);     /* YSF_004b3ca0 */
void ymesh_dtor(gobj *m);                 /* YSF_004b3d60 */
gobj *ymesh_delete(gobj *m, int32_t f);   /* YSF_004b3c80 */
void ymesh_setup(uint8_t *m, const float *rot, const char *model, const float *pos, const float *scale, uint32_t flags, uint32_t type,
                 int32_t a, const char *b, const char *c, const char *d);   /* YSF_004b3e40 */
void ymesh_effects(gmeshobj *m);          /* 0x4b4730, its middle */
void ymesh_shadows(gmeshobj *m);          /* 0x4b4730, its end */
void ycams_back(float rate, int32_t linear);   /* YSF_004b5fd0 */
void *yscript_new(void *o);               /* YSF_004b60a0 */
void mesh_queue0(gmeshobj *m);            /* gupdate.c */
void mesh_queue1(gmeshobj *m);
/* for the makers in other files, with their pointers' types */
void ypopup_set(void *o, const char *s, uint32_t rgb, float scale);
void yparticle_hit0(void *o, int32_t a);
