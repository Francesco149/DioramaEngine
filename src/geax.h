/* geax.h — the EAX listener (EAXListener : EAXInterface, retail 0x5dd718; gminit.h gm_eaxl): its init 0x4eee40 (ini
 * audio.Reverb = 1 and ForceSoftwareSoundBuffer = 0: DirectSound's init 0x4d6570 calls it), the probe 0x4eeb10 (a static
 * 3D buffer, its IDirectSound3DBuffer and IKsPropertySet, the EAX level 0x5e6c50: 0x200 EAX 2.0, 0x100 EAX 1.0, 0 none),
 * the property census 0x4eee00 / 0x4eed90 (the 16 ids of .rdata 0x539598 into +8's bits) and the environment 0x4eee90
 * (+0x44 / +0x48 kept; EAX 1.0 reverb's 1 and 2 = 0.2, else EAX 2.0 listener's 11 and 9 = 125).
 *
 * Every COM call is a vtable call on the interfaces retail holds (rhost: the silent DSound8 reports no IKsPropertySet, so
 * the probe ends at its first QueryInterface; real DirectSound gives the property set and refuses the EAX sets). Only the
 * level is a retail global (geax_refs). */
#pragma once
#include <stdint.h>
#include <windows.h>
#include <dsound.h>
#include "gminit.h"

typedef struct geax_refs {
    uint32_t *level;                      /* 0x5e6c50 the EAX level the probe found (0x200 / 0x100 / 0) */
} geax_refs;
extern geax_refs g_geax;

/* the listener's fields 0x4eee40 fills (gm_eaxl: +4 iface, +8 the supported ids, +0x44 / +0x48 the environment) */
#define GEAX_BUF(x) ((x)->unk_4c)        /* +0x4C the probe's static buffer (IDirectSoundBuffer *) */
#define GEAX_B3D(x) ((x)->unk_50)        /* +0x50 its IDirectSound3DBuffer */

int32_t eax_probe(uint32_t *level, IDirectSoundBuffer **buf, IDirectSound3DBuffer **b3d, IKsPropertySet **ps,
                  IDirectSound8 *ds, uint32_t rate, uint32_t bits);      /* FUN_004eeb10 (cdecl) */
int32_t eaxl_init(gm_eaxl *x, IDirectSound8 *ds, uint32_t rate, uint32_t bits);   /* FUN_004eee40 (thiscall, retn 0Ch) */
int32_t eaxl_census(gm_eaxl *x);         /* FUN_004eee00 (thiscall) */
int32_t eaxl_support(gm_eaxl *x, uint32_t id);   /* FUN_004eed90 (thiscall, retn 4) */
int32_t eaxl_env(gm_eaxl *x, const float *env);  /* FUN_004eee90 (thiscall, retn 4) */
