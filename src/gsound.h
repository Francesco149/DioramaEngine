/* gsound.h — sound effect playback (retail: the effect table at *0x578a90, the sound manager's bank array at *0x5dd5a8
 * and its command slots 0x5db590 for the sound thread 0x4d59b0).
 *
 * gs_play (0x4432a0) / gs_play_at (0x4432f0): an effect by id, loaded on first use (ini [audio] PlayEffect): its name
 * becomes the path "data\wave\effect\<name>.wav" in place, the wave is read through the VFS (nnk.h), its bank entry gets
 * the record's copy, n voices (one DirectSound buffer + n − 1 duplicates; 3D and EAX facets queried) and the samples.
 * Each play first restores lost buffers (re-uploading the wave), then queues a slot (cmd 4: volume; cmd 5: a point)
 * under the queue lock for the sound thread. DirectSound = vtable calls on retail's own interface pointers (rhost:
 * rh_sound.c's fake). Retail globals behind pointers; tools/rhost binds them. */
#pragma once
#include <stdint.h>
#include "win32.h"
#include <mmreg.h>
#include <dsound.h>

enum {                                    /* gs_effect.flags */
    GS_FX_LOOP = 0x1,                     /* the play slots' loop argument */
    GS_FX_REVERB = 0x2,                   /* set at load when ini [audio] Reverb: the voices query EAX (IKsPropertySet) */
    GS_FX_ONE = 0x4,                      /* one voice whatever nvoice says */
    GS_FX_PRELOAD = 0x10,                 /* loaded up front (0x443db0) */
    GS_FX_HARD = 0x20,                    /* first try a LOCHARDWARE buffer (cleared when it fails) */
    GS_FX_SOFT = 0x40,                    /* LOCSOFTWARE (forced by the manager's soft_only; clears REVERB and HARD) */
    GS_FX_LOADED = 0x80,
    GS_FX_FAILED = 0x8000,                /* the load failed: never tried again, never played */
};

typedef struct gs_effect {                /* 0x6C: a record of the effect table */
    uint32_t ds_flags;                    /* +0x00 DSBUFFERDESC.dwFlags (DSBCAPS_*) */
    uint32_t nvoice;                      /* +0x04 voices (simultaneous copies; 0 → 1) */
    uint32_t flags;                       /* +0x08 GS_FX_* */
    int32_t bank;                         /* +0x0C its entry in the bank array */
    uint32_t unk_10;
    char name[0x50];                      /* +0x14 the name; replaced by the wave's path at load (retail sprintf, unbounded) */
    float min_dist, max_dist;             /* +0x64 the 3D voices' distances (the play 0x4d6090) */
} gs_effect;

typedef struct gs_eax {                   /* 0x40 at voice +0x60: the voice's EAX source object */
    const void *vtbl;                     /* +0x00 .rdata 0x538c84 (the ctor 0x4d68d0; base 0x538c6c) */
    IKsPropertySet *props;                /* +0x04 queried by gs_eax_query */
    uint32_t unk_08;
    uint8_t unk_0c[0x34];                 /* zeroed by the ctor */
} gs_eax;

typedef struct gs_voice {                 /* 0xA0: one DirectSound buffer of a bank entry */
    IDirectSoundBuffer *buf;              /* +0x00 voice 0: created; the others: duplicates of voice 0 */
    IDirectSound3DBuffer *buf3d;          /* +0x04 with DSBCAPS_CTRL3D */
    DS3DBUFFER p3d;                       /* +0x08 SetAllParameters' block: cones 360°, orientation (0, 1, 0), distances
                                           * 1 … 1e9 (the play: position, the record's distances) */
    uint32_t vol[3];                      /* +0x48 0x400 each at init (the play 0x4d6090: +0x48, +0x4C its volume,
                                           * +0x50 their difference) */
    uint32_t t0;                          /* +0x54 the play's start time */
    uint32_t playing;                     /* +0x58 */
    uint8_t loop;                         /* +0x5C */
    uint8_t unk_5d;
    uint8_t unk_5e[2];
    gs_eax eax;                           /* +0x60 */
} gs_voice;

typedef struct gs_bank {                  /* 0x74: the sound manager's entry for an effect */
    gs_voice *voice;                      /* +0x00 [fx.nvoice]: a new[] block + 4 (retail's array cookie = the count) */
    gs_effect fx;                         /* +0x04 the record's copy (its flags adjusted at creation) */
    uint8_t pending;                      /* +0x70 a play is queued (the sound thread clears it) */
    uint8_t unk_71[3];
} gs_bank;

typedef struct gs_slot {                  /* 0x80: a command for the sound thread (64 at 0x5db590; cmd 0 = free) */
    uint32_t cmd;                         /* +0x00 4 play an effect, 5 play an effect at a point, … */
    uint32_t time;                        /* +0x04 timeGetTime when queued */
    uint32_t delay;                       /* +0x08 ms after `time` before it runs (0: at once) */
    int32_t id;                           /* +0x0C the bank entry */
    uint32_t loop;                        /* +0x10 (cmds 4, 5) */
    union {
        uint32_t vol;                     /* +0x14 cmd 4: the volume (0x400 = full) */
        float at[3];                      /* +0x14 cmd 5: the point */
    };
    uint8_t unk_20[0x60];
} gs_slot;

typedef struct gs_wave {                  /* 0x2C: a .wav read whole (stack object of the loaders) */
    uint8_t unk_00[8];                    /* +0x00 zeroed by the load */
    uint32_t size;                        /* +0x08 the data chunk's bytes */
    uint8_t unk_0c[4];
    const uint8_t *fmt;                   /* +0x10 the fmt chunk (a WAVEFORMATEX inside buf) */
    uint8_t unk_14[0x10];
    uint8_t *buf;                         /* +0x24 the file (new[]) */
    const uint8_t *data;                  /* +0x28 the data chunk (inside buf) */
} gs_wave;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(gs_effect) == 0x6c && __builtin_offsetof(gs_effect, bank) == 0x0c &&
               __builtin_offsetof(gs_effect, name) == 0x14 && __builtin_offsetof(gs_effect, min_dist) == 0x64, "gs_effect");
_Static_assert(sizeof(gs_eax) == 0x40, "gs_eax");
_Static_assert(sizeof(DS3DBUFFER) == 0x40 && sizeof(DSBUFFERDESC) == 0x24, "dsound.h");
_Static_assert(sizeof(gs_voice) == 0xa0 && __builtin_offsetof(gs_voice, p3d) == 0x08 &&
               __builtin_offsetof(gs_voice, vol) == 0x48 && __builtin_offsetof(gs_voice, loop) == 0x5c &&
               __builtin_offsetof(gs_voice, eax) == 0x60, "gs_voice");
_Static_assert(sizeof(gs_bank) == 0x74 && __builtin_offsetof(gs_bank, fx) == 0x04 &&
               __builtin_offsetof(gs_bank, pending) == 0x70, "gs_bank");
_Static_assert(sizeof(gs_slot) == 0x80 && __builtin_offsetof(gs_slot, loop) == 0x10 &&
               __builtin_offsetof(gs_slot, at) == 0x14, "gs_slot");
_Static_assert(sizeof(gs_wave) == 0x2c && __builtin_offsetof(gs_wave, fmt) == 0x10 &&
               __builtin_offsetof(gs_wave, buf) == 0x24, "gs_wave");
#endif

#define GS_NSLOT 64

typedef struct gsound_refs {              /* its inputs (retail addresses in the comments) */
    gs_effect *const *effects;            /* 0x578a90 the effect table */
    const uint8_t *play_effect;           /* 0x5676ab ini [audio] PlayEffect (cleared without a device: 0x443db0) */
    const uint8_t *reverb;                /* 0x5676ac ini [audio] Reverb */
    gs_bank *const *banks;                /* 0x5dd5a8 the bank array (NULL: no sound manager) */
    IDirectSound8 *const *ds;             /* 0x5dd710 the device */
    CRITICAL_SECTION *lock;               /* 0x5dd6ec the slot queue's lock */
    int32_t *locked;                      /* 0x5dd704 1 while a queuer holds it */
    uint32_t *slots_free;                 /* 0x569dc8 */
    gs_slot *slots;                       /* 0x5db590 [64] */
    const uint8_t *soft_only;             /* 0x5dd5d3 every effect LOCSOFTWARE */
    const uint8_t *hw_static_only;        /* 0x5dd709 GetCaps: hardware 3D static buffers, no streaming ones (0x4d6570) */
    const uint32_t *eax_version;          /* 0x5e6c50 (0: no EAX; 0x100: query the buffer, not its 3D facet) */
    const void *eax_vtbl;                 /* .rdata 0x538c84 the voice EAX object's vtable (stored, not called here) */
    const GUID *iid_3dbuf;                /* .rdata 0x5483c8 IID_IDirectSound3DBuffer */
    const GUID *iid_props;                /* .rdata 0x548418 IID_IKsPropertySet */
    const GUID *alg3d;                    /* .rdata 0x53b41c DS3DALG_DEFAULT (GUID_NULL) */
} gsound_refs;
extern gsound_refs g_gsound;

typedef struct gs_listener_refs {         /* the 3D listener (retail addresses in the comments) */
    DS3DLISTENER *params;                 /* 0x569dd0 SetAllParameters' block (dwSize 0x40, front (0, 0, 1), top (0, 1, 0),
                                           * the three factors 1) */
    IDirectSound3DListener *const *listener;   /* 0x5dd70c the primary buffer's (queried by 0x4d6570) */
    uint8_t *commit;                      /* 0x5dd708 deferred settings to commit (the sound thread's 0x4d5db0) */
} gs_listener_refs;
extern gs_listener_refs g_gs_listener;

void gs_play(int32_t id, int32_t vol);                                   /* FUN_004432a0 (cdecl) */
void gs_play_at(int32_t id, const float *at);                            /* FUN_004432f0 (cdecl) */
int32_t gs_effect_load(int32_t id);                                      /* FUN_004431a0 (cdecl) */
void gs_queue_play(int32_t id, int32_t loop, int32_t vol);               /* FUN_004d5370 (cdecl) */
void gs_queue_play_at(int32_t id, int32_t loop, const float *at);        /* FUN_004d53f0 (cdecl) */
gs_slot *gs_slot_alloc(uint32_t cmd, uint32_t delay, int32_t id);        /* FUN_004d4ce0 (cdecl) */
int32_t gs_bank_restore(gs_bank *b);                                     /* FUN_004d5eb0 (thiscall) */
int32_t gs_bank_load(const gs_effect *fx);                               /* FUN_004d5610 (cdecl) */
int32_t gs_bank_create(gs_bank *b, IDirectSound8 *ds, const gs_effect *fx);   /* FUN_004d69b0 (thiscall; retn 8) */
void gs_voice_ctor(gs_voice *v);                                         /* FUN_004d68d0 (thiscall) */
void gs_voice_init(gs_voice *v);                                         /* FUN_004d6840 (thiscall) */
HRESULT gs_eax_query(gs_eax *x, IDirectSoundBuffer *buf, IDirectSound3DBuffer *buf3d);   /* FUN_004eef40 (thiscall;
                                                                                          * retn 8) */
int32_t gs_wave_load(gs_wave *w, const char *path);                      /* FUN_004ef110 (thiscall; retn 4) */
uint8_t gs_riff_find(const uint8_t *p, const uint8_t **fmt, const uint8_t **data, uint32_t *size);   /* FUN_004ef040
                                                                          * (usercall: eax p, ebx fmt, edi data, [esp+4]
                                                                          * size; AL) */
void gs_wave_free(gs_wave *w);                                           /* FUN_004ef230 (thiscall) */
HRESULT gs_wave_upload(const gs_wave *w, IDirectSoundBuffer *b, uint32_t n);   /* FUN_004ef250 (thiscall; retn 8) */
HRESULT snd_listener(const float *pos, float yaw);                       /* FUN_004d67c0 (cdecl) */
