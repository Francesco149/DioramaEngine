/* gaudpause.c — see gaudpause.h. */
#include "gaudpause.h"
#include "gplstate.h"

static IDirectSound8 *s_ds;
static uint8_t s_env_on[8];
static CRITICAL_SECTION s_lock;
static int32_t s_locked;
static ga_stream *s_streams[2];
static HANDLE s_thread[3];
gaudpause_refs g_gaudpause = { &s_ds, s_env_on, &s_lock, &s_locked, s_streams, s_thread, (uint32_t *)&s_thread[2] };

/* the two slots this walk calls, on the one class retail puts there (SoundStream_OggVorbis, vtable 0x539558) */
static void vcall_port(ga_stream *s, uint32_t slot)
{
    if (slot == 0x14) ga_ogg_resume(s);    /* 0x4ee2f0 */
    else ga_ogg_stop(s);                   /* 0x4ee2d0 */
}
gaudpause_calls g_gaudpause_calls = { snd_env_set, EnterCriticalSection, LeaveCriticalSection, ResumeThread, vcall_port };

/* FUN_004d4a60 (cdecl, the byte argument): no device → nothing. Resume: the device's Compact (vt + 0x1c), the saved
 * environment 0x5dd5a0 back (0x4d5d90); pause: the environment { 0.0f, 1.0f }. Then, with a sound thread: under the lock
 * (+ the locked flag) each music stream from [1] down to [0] gets vt + 0x14 (resume) / vt + 0x10 (stop); unlocked; resume
 * clears the thread's suspend request (flags & ~2) and ResumeThread()s it (0x4edcf0: only with a handle), pause sets the
 * request (flags | 2: the thread suspends itself at its next check, 0x4edcc0). */
void ga_snd_pause(uint8_t on)
{
    const gaudpause_refs *R = &g_gaudpause;
    const gaudpause_calls *K = &g_gaudpause_calls;
    IDirectSound8 *ds = *R->ds;
    if (!ds) return;
    if (on) {
        IDirectSound8_Compact(ds);
        K->env(R->env_on);
    } else {
        const float v[2] = { 0.0f, 1.0f };
        K->env(v);
    }
    if (!R->thread[0]) return;
    K->enter(R->lock);
    *R->locked = 1;
    for (int i = 1; i >= 0; i--)
        if (R->streams[i]) K->stream_vcall(R->streams[i], on ? 0x14u : 0x10u);
    K->leave(R->lock);
    *R->locked = 0;
    if (on) {
        if (R->thread[0]) {
            *R->thread_flags &= ~2u;
            K->resume(R->thread[0]);
        }
    } else *R->thread_flags |= 2u;
}

/* FUN_004ee2f0 (thiscall; vt + 0x14): with a buffer, Play(0, 0, the loop flag (+0x11) != 0), playing (+0x10) = 1 */
void ga_ogg_resume(ga_stream *s)
{
    if (!s->buf) return;
    IDirectSoundBuffer_Play(s->buf, 0, 0, s->loop != 0);
    s->playing = 1;
}
