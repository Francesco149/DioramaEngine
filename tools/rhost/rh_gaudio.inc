/* rh_gaudio.inc — included by rh_hooks.c after rh_gmisc2.inc: src/gaudio.c, the sound layer's banks, channels, slot commands,
 * fades, volumes and the music stream class's small methods — entry hooks (the sound thread's body 0x4d59b0 runs on rhost's
 * sound fiber and calls them through retail). Still retail (drafted in gaudio.c, not hooked): the music start 0x4d50a0, the
 * Ogg stream's open / close / decode / refill (their stack depths around the COM calls are not settled), the thread body,
 * the vorbisfile callbacks. Gates: the streams' virtual calls at retail's ESP, operator new; critical sections through
 * retail's imports. */
#include "gaudio.h"
static long g_gag[8];
static uint32_t ga_e(int k, int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind) rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    g_gag[k]++;
    return g_gc_esp[g_gc_n - 1];
}
#define U(x) ((uint32_t)(uintptr_t)(x))
static uint32_t ga_vt(uint32_t sp, const void *o, uint32_t off, const uint32_t *a, int n) { return gate_call(G32(G32(U(o)) + off), sp, U(o), a, n); }
static void b_ga_vol_apply(ga_stream *s) { ga_vt(ga_e(0, GC_GA_VOLM, "0x4d5710 → [vt+0x1c]") - 0x4u, s, 0x1cu, NULL, 0); }
static void *b_ga_init_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, ga_e(1, GC_GA_INIT, "0x4d4b55 → 0x4f87fa") - 0x20u + 4u, 0, a, 1); }
static void gaudio_bind(void)
{
    gaudio_refs *r = &g_gaudio;
    r->streams = (ga_stream **)(uintptr_t)0x5dd590u; r->snd_now = (uint32_t *)(uintptr_t)0x5dd598u; r->music_cur = (int32_t *)(uintptr_t)0x5dd59cu;
    r->nbanks = (const uint32_t *)(uintptr_t)0x5dd5ccu; r->vol_music = (int32_t *)(uintptr_t)0x569dccu; r->vol_se = (int32_t *)(uintptr_t)0x569e10u;
    r->bgm_dir = (const char *)(uintptr_t)0x5dd5d4u; r->use_wu = (const uint8_t *)(uintptr_t)0x5e6c4cu; r->thread = (void *)(uintptr_t)0x5dd6d8u;
    r->vt_ogg = (const void *)(uintptr_t)0x539558u; r->vt_base = (const void *)(uintptr_t)0x539530u;
    r->ext_ogg = (const char *)(uintptr_t)0x53957cu; r->mode_rb = (const char *)(uintptr_t)0x539590u; r->file_vt = (const void *)(uintptr_t)0x52bdc0u;
    gaudio_calls *c = &g_gaudio_calls;
    void (WINAPI *enter)(CRITICAL_SECTION *) = *(void (WINAPI *const *)(CRITICAL_SECTION *))(uintptr_t)0x52b0f8u;
    void (WINAPI *leave)(CRITICAL_SECTION *) = *(void (WINAPI *const *)(CRITICAL_SECTION *))(uintptr_t)0x52b0fcu;
    c->fade_enter = enter; c->fade_leave = leave;
    c->vol_apply = b_ga_vol_apply; c->init_new = b_ga_init_new;
    /* pc_apply / pc_play: the port's defaults (ga_ogg_volume / ga_ogg_play, both hooked): 0x4d5910 runs on the sound fiber,
     * where a hook stays on the fiber's stack — a gate at retail's ESP would land on the port's own live frames */
}
#undef U
static long g_gah[H_GA_LAST - H_GA_FIRST + 1];
static void rep_gau(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_gah[f->h - &H[H_GA_FIRST]]++;
    switch (f->h - H) {
    case H_GA_VOL_MB: f->r_eax = (uint32_t)ga_vol_mb((int32_t)a[0]); break;
    case H_GA_FADE_ALL: ga_fade_all((int32_t)a[0], (int32_t)a[1]); break;
    case H_GA_VOL_MUSIC: gc_push(GC_GA_VOLM, f->esp); ga_vol_music((int32_t)a[0]); gc_pop(); break;
    case H_GA_VOL_SE: ga_vol_se((int32_t)a[0]); break;
    case H_GA_INIT_STREAMS: gc_push(GC_GA_INIT, f->esp); f->r_eax = (uint32_t)ga_init_streams(); gc_pop(); break;
    case H_GA_CHAN_SET: ga_chan_set(o, (int32_t)a[0]); break;
    case H_GA_CHAN_FADE: ga_chan_fade(o); break;
    case H_GA_CMD_PLAY: ga_cmd_play((const gs_slot *)(uintptr_t)a[0]); break;
    case H_GA_CMD_VOLUME: ga_cmd_volume((const gs_slot *)(uintptr_t)a[0]); break;
    case H_GA_COMMIT: ga_commit(); break;
    case H_GA_BANK_CTOR: ga_bank_ctor(o); f->r_eax = f->ecx; break;
    case H_GA_VOICE_PICK: f->r_eax = (uint32_t)ga_voice_pick(o, a[0]); break;
    case H_GA_BANK_PLAY: ga_bank_play(o, a[0], (int32_t)a[1], (int32_t)a[2], (const float *)(uintptr_t)a[3]); break;
    case H_GA_BANK_FADE: ga_bank_fade(o, a[0], (int32_t)a[1], (int32_t)a[2], (int32_t)a[3]); break;
    case H_GA_BANK_VOLUME: ga_bank_volume(o); break;
    case H_GA_BANK_TICK: ga_bank_tick(o); break;
    case H_GA_OGG_TAG: ga_ogg_tag(o, (const char *)(uintptr_t)a[0]); break;
    case H_GA_OGG_VOLUME: ga_ogg_volume(o); break;
    case H_GA_OGG_PLAY: ga_ogg_play(o, (uint8_t)a[0]); break;
    case H_GA_OGG_STOP: ga_ogg_stop(o); break;
    case H_GA_STREAM_CTOR: f->r_eax = (uint32_t)(uintptr_t)ga_stream_ctor(o); break;
    case H_GA_OGG_CTOR: f->r_eax = (uint32_t)(uintptr_t)ga_ogg_ctor(o); break;
    default: f->r_eax = (uint32_t)(uintptr_t)ga_ogg_ext(o); break;
    }
}
static void gaudio_note(void)
{
    if (H[H_GA_FIRST].mode != 2) return;
    rh_log("hook-note gaudio: retail-entered:");
    for (int i = 0; i <= H_GA_LAST - H_GA_FIRST; i++) if (g_gah[i]) rh_log(" %s %ld;", H[H_GA_FIRST + i].name, g_gah[i]);
    rh_log("\nhook-note gaudio gated:");
    for (int i = 0; i < 8; i++) if (g_gag[i]) rh_log(" [%d] %ld;", i, g_gag[i]);
    rh_log("\n");
}
