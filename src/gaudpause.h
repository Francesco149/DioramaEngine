/* gaudpause.h — the sound's pause / resume when the game window loses / regains activation (retail: the window procedure's
 * WM_ACTIVATEAPP → 0x4cfb70 (src/gwndproc.c) → 0x4d4a60) and SoundStream_OggVorbis's resume (vt + 0x14, 0x4ee2f0).
 * Reached on a real desktop only: rhost's window filter never deactivates the game (found by the product exe, 2026-11-29:
 * an alt-tab trapped at 0x4d4a60). */
#pragma once
#include "gaudio.h"

typedef struct gaudpause_refs {           /* retail addresses in the comments */
    IDirectSound8 *const *ds;             /* 0x5dd710 the device (none: nothing to do) */
    const void *env_on;                   /* 0x5dd5a0 the environment restored on resume (8 bytes: 0x4d5d90's argument) */
    CRITICAL_SECTION *lock;               /* 0x5dd6ec the sound lock */
    int32_t *locked;                      /* 0x5dd704 1 while held */
    ga_stream **streams;                  /* 0x5dd590 [2] the music streams (walked [1] then [0]) */
    HANDLE *thread;                       /* 0x5dd6d8 the sound thread's ThreadObj: +0 its handle */
    uint32_t *thread_flags;               /* 0x5dd6e0 its request flags (+8): 2 = suspend yourself (0x4edcc0) */
} gaudpause_refs;
extern gaudpause_refs g_gaudpause;

typedef struct gaudpause_calls {
    void (*env)(const void *p);                          /* 0x4d4a9b → 0x4d5d90 (snd_env_set, ported) */
    void (WINAPI *enter)(CRITICAL_SECTION *cs);          /* 0x4d4ab2 → EnterCriticalSection [0x52b0f8] */
    void (WINAPI *leave)(CRITICAL_SECTION *cs);          /* 0x4d4aed → LeaveCriticalSection [0x52b0fc] */
    DWORD (WINAPI *resume)(HANDLE h);                    /* 0x4edcfc → ResumeThread [0x52b118] (0x4edcf0, the tail jmp) */
    void (*stream_vcall)(ga_stream *s, uint32_t slot);   /* 0x4d4adb → [vt + 0x10] stop / [vt + 0x14] resume (thiscall) */
} gaudpause_calls;
extern gaudpause_calls g_gaudpause_calls;

void ga_snd_pause(uint8_t on);       /* FUN_004d4a60 (cdecl): on = 0 pause, else resume */
void ga_ogg_resume(ga_stream *s);    /* FUN_004ee2f0 (thiscall; vt + 0x14): Play(0, 0, looping), playing */
