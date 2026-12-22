/* ysf/audio.c — see ysf/audio.h. x87: 24-bit in game; the float stores forced (f32). */
#include "ysf/audio.h"
#include "crt.h"
#include "sysapi.h"

yaudio_refs g_yaudio;

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* the CRT's intrinsics take and give the x87 stack: st1 ^ st0; log10 st0 */
static long double ci_pow(long double x, long double y)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(g_yaudio.ci_pow), "0"(y), "u"(x) : "st(1)", "eax", "ecx", "edx", "cc", "memory");
    return r;
}
static long double ci_log10(long double x)
{
    long double r;
    __asm__ volatile("call *%1" : "=t"(r) : "r"(g_yaudio.ci_log10), "0"(x) : "eax", "ecx", "edx", "cc", "memory");
    return r;
}

/* YSF_00514410 (cdecl): a volume 0..0x400 under a master volume in hundredths of a dB: 10 ^ ((v · 6000 / 1024 − 2000, at least 0) / 2000) ·
 * master / 1024 = r; under 1e-6: −10000, else 2000 · log10(r) − 4000 */
int32_t vol_db(int32_t v, int32_t master)
{
    float a = f32((long double)v * 6000.0 * 0x1p-10 - 2000.0);
    if (0.0f > a) a = 0.0f;
    a = f32((long double)a / 2000.0);
    float r = f32(ci_pow(10.0L, a));                                             /* 0x51445d */
    const float m = f32((long double)master * 0x1p-10);
    r = f32((long double)r * m);
    if (r < 0x1.0c6f7ap-20f) return -10000;
    r = f32(ci_log10(r));                                                        /* 0x51449f */
    return -4000 - crt_ftol((long double)r * -20.0 * 100.0);
}

/* YSF_00515630 (EAX c, EDI v): a change of the volume set on the buffer: under the music's master, for an effect then under the effects' */
void ychan_set(yo_chan *c, int32_t v)
{
    if (c->cur == v) return;
    c->cur = v;
    IDirectSoundBuffer_SetVolume(c->buf, vol_db(v, *g_yaudio.vol_bgm));
    if (c->se) IDirectSoundBuffer_SetVolume(c->buf, vol_db(v, *g_yaudio.vol_se));
}

/* YSF_005155d0 (ESI; Ys VI 0x4d5870): a running fade's volume now: from + (to − from) · t / dur, t = |now − t0|; at its end the target */
void ychan_fade(yo_chan *c)
{
    if (!c->dur) return;
    int32_t v = c->to;
    const int32_t d = (int32_t)(g_sys.timeGetTime() - c->t0), dur = c->dur;
    const int32_t t = d < 0 ? (int32_t)(0u - (uint32_t)d) : d;
    if (t < dur) v = (int32_t)((uint32_t)(v - c->from) * (uint32_t)t) / dur + c->from;
    else c->dur = 0;
    ychan_set(c, v);
}

/* YSF_00515680 (ESI): the volume it has, set again (a master volume changed) */
void ychan_apply(yo_chan *c)
{
    if (!c->buf) return;
    IDirectSoundBuffer_SetVolume(c->buf, vol_db(c->cur, *g_yaudio.vol_bgm));
    if (c->se) IDirectSoundBuffer_SetVolume(c->buf, vol_db(c->cur, *g_yaudio.vol_se));
}
