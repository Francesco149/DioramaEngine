/* rh_gaudio.inc — included by rh_hooks.c after rh_gmisc2.inc: src/gaudio.c, the sound layer's banks, channels, slot commands,
 * fades, volumes, the music start and the Ogg stream class — entry hooks. The sound thread's body 0x4d59b0 too (rhost's
 * sound fiber enters it once: its hook frame never closes — one g_hf slot below every later frame, and the fiber's passes
 * push no gate contexts, so the main thread's never interleave with one; its thread-object check 0x4edcc0 calls the CRT's
 * _endthreadex directly). The vorbisfile
 * callbacks' VAs stay what the DLL is handed (their entries hooked: 0x4ee070 / 0x4ee0a0 / 0x4ee0b0 tail-jmp into the CRT,
 * 0x4ee080 calls _fseek). Gates: the streams' virtual calls at retail's ESP, operator new; the callbacks' CRT calls direct (the
 * FILE * is retail's CRT's: _fread 0x4fd783 / _fseek 0x4fd82a / _fclose 0x4f8eb6 / _ftell 0x4fda4c);
 * critical sections through retail's imports. */
#include "gaudio.h"
#include "gaudpause.h"
static long g_gag[8];
/* the port's InitSoundSystem 0x4d5b90 (gaudmgr.c) calls 0x4d4b20 / 0x4d56f0 directly: their entry ESP from its context */
static const struct { int kind, parent; uint32_t depth; } GAU_PARENT[] = {
    { GC_GA_INIT, GC_AM_INIT, 0xc },          /* 0x4d5bbe */
    { GC_GA_VOLM, GC_AM_INIT, 0x10 },         /* 0x4d5bcb */
};
static uint32_t ga_e(int k, int kind, const char *what)
{
    const int top = g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1;
    g_gag[k]++;
    if (top == kind) return g_gc_esp[g_gc_n - 1];
    for (size_t i = 0; i < sizeof GAU_PARENT / sizeof GAU_PARENT[0]; i++)
        if (GAU_PARENT[i].kind == kind && GAU_PARENT[i].parent == top) return g_gc_esp[g_gc_n - 1] - GAU_PARENT[i].depth - 4u;
    rh_fatal("gates: %s outside its function (context %d)", what, top);
    return 0;
}
#define U(x) ((uint32_t)(uintptr_t)(x))
static uint32_t ga_vt(uint32_t sp, const void *o, uint32_t off, const uint32_t *a, int n) { return gate_call(G32(G32(U(o)) + off), sp, U(o), a, n); }
static void b_ga_vol_apply(ga_stream *s) { ga_vt(ga_e(0, GC_GA_VOLM, "0x4d5710 → [vt+0x1c]") - 0x4u, s, 0x1cu, NULL, 0); }
static void *b_ga_init_new(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4f87fau, ga_e(1, GC_GA_INIT, "0x4d4b55 → 0x4f87fa") - 0x20u + 4u, 0, a, 1); }
/* the vorbisfile entry points (wuvorbis / vorbisfile, .data pointers filled at init): called directly, cdecl — the refill and
 * the decode run on the sound fiber (no gates there), the open / close on the main thread */
#define GA_OV(T, va) (*(T *volatile *)(uintptr_t)(va))
static int32_t b_ov_clear_wu(void *vf) { return GA_OV(ga_ov_clear_fn, 0x5e6c54u)(vf); }
static int32_t b_ov_clear(void *vf) { return GA_OV(ga_ov_clear_fn, 0x5e6c44u)(vf); }
static int32_t b_ov_read_wu(void *vf, void *b, int32_t n, int32_t be, int32_t w, int32_t sg, int32_t *bs) { return GA_OV(ga_ov_read_fn, 0x5e6cc4u)(vf, b, n, be, w, sg, bs); }
static int32_t b_ov_read(void *vf, void *b, int32_t n, int32_t be, int32_t w, int32_t sg, int32_t *bs) { return GA_OV(ga_ov_read_fn, 0x5e6c2cu)(vf, b, n, be, w, sg, bs); }
static int32_t b_ov_seek_wu(void *vf, int64_t p) { return GA_OV(ga_ov_seek_fn, 0x5e6c88u)(vf, p); }
static int32_t b_ov_seek(void *vf, int64_t p) { return GA_OV(ga_ov_seek_fn, 0x5e6c38u)(vf, p); }
static int32_t b_ov_open_wu(void *src, void *vf, const char *i, int32_t n, ga_ov_callbacks cb) { return GA_OV(ga_ov_open_fn, 0x5e6c58u)(src, vf, i, n, cb); }
static int32_t b_ov_open(void *src, void *vf, const char *i, int32_t n, ga_ov_callbacks cb) { return GA_OV(ga_ov_open_fn, 0x5e6c40u)(src, vf, i, n, cb); }
static ga_vinfo *b_ov_info_wu(void *vf, int32_t l) { return GA_OV(ga_ov_info_fn, 0x5e6cb8u)(vf, l); }
static ga_vinfo *b_ov_info(void *vf, int32_t l) { return GA_OV(ga_ov_info_fn, 0x5e6c34u)(vf, l); }
static int64_t b_ov_total_wu(void *vf, int32_t l) { return GA_OV(ga_ov_total_fn, 0x5e6c7cu)(vf, l); }
static int64_t b_ov_total(void *vf, int32_t l) { return GA_OV(ga_ov_total_fn, 0x5e6c3cu)(vf, l); }
static ga_vcomment *b_ov_comment_wu(void *vf, int32_t l) { return GA_OV(ga_ov_comment_fn, 0x5e6cbcu)(vf, l); }
static ga_vcomment *b_ov_comment(void *vf, int32_t l) { return GA_OV(ga_ov_comment_fn, 0x5e6c30u)(vf, l); }
#undef GA_OV
/* the music start 0x4d50a0 (main thread; depths from spdelta) */
static uint32_t ga_pl(int k, uint32_t depth, uint32_t n, const char *w) { return ga_e(k, GC_GA_PLAY, w) - depth + 4u * n; }
static void b_ga_play_stop(ga_stream *s) { ga_vt(ga_pl(4, 0x13c, 0, "0x4d5158 → [vt+0x10]"), s, 0x10u, NULL, 0); }
static void b_ga_play_close(ga_stream *s) { ga_vt(ga_pl(4, 0x13c, 0, "0x4d5195 → [vt+8]"), s, 0x8u, NULL, 0); }
static const char *b_ga_play_ext(ga_stream *s) { return (const char *)(uintptr_t)ga_vt(ga_pl(4, 0x13c, 0, "0x4d519e → [vt+0x20]"), s, 0x20u, NULL, 0); }
static int32_t b_ga_play_fopen(sv_file *f, const char *p, uint32_t at) { const uint32_t a[2] = { U(p), at }; return (int32_t)gate_call(0x4c18f0u, ga_pl(5, 0x144, 2, "0x4d51ee → 0x4c18f0"), U(f), a, 2); }
static uint32_t b_ga_play_fsize(sv_file *f) { return gate_call(0x4c1cc0u, ga_pl(5, 0x13c, 0, "0x4d51fb → 0x4c1cc0"), U(f), NULL, 0); }
static void *b_ga_play_take(uint32_t n) { const uint32_t a[1] = { n }; return (void *)(uintptr_t)gate_call(0x4cf8f0u, ga_pl(5, 0x140, 1, "0x4d5210 → 0x4cf8f0"), 0, a, 1); }
static int32_t b_ga_play_fread(sv_file *f, void *b, uint32_t n, uint32_t *got) { const uint32_t a[3] = { U(b), n, U(got) }; return (int32_t)gate_call(0x4c1aa0u, ga_pl(5, 0x148, 3, "0x4d5226 → 0x4c1aa0"), U(f), a, 3); }
static void *b_ga_play_give(void *p) { const uint32_t a[1] = { U(p) }; return (void *)(uintptr_t)gate_call(0x4cf920u, ga_pl(5, 0x140, 1, "0x4d522c → 0x4cf920"), 0, a, 1); }
static void b_ga_play_fdtor(sv_file *f) { gate_call(0x4c1da0u, ga_pl(5, 0x13c, 0, "0x4d5245 → 0x4c1da0"), U(f), NULL, 0); }
static uint8_t b_ga_play_open(ga_stream *s, const char *p, uint32_t fl) { const uint32_t a[2] = { U(p), fl }; return (uint8_t)ga_vt(ga_pl(4, 0x144, 2, "0x4d526d → [vt+4]"), s, 0x4u, a, 2); }
/* the stream's open 0x4ee780 (main thread) */
static void b_ga_op_close(ga_stream *s) { ga_vt(ga_e(6, GC_GA_OPEN, "0x4ee7a7 → [vt+8]") - 0x5cu, s, 0x8u, NULL, 0); }
static void *b_ga_op_fopen(const char *p, const char *m) { const uint32_t a[2] = { U(p), U(m) }; return (void *)(uintptr_t)gate_call(0x4f8ff6u, ga_e(6, GC_GA_OPEN, "0x4ee7af → 0x4f8ff6") - 0x64u + 8u, 0, a, 2); }
static void b_ga_op_close2(ga_stream *s) { ga_vt(ga_e(6, GC_GA_OPEN, "0x4ee92a → [vt+8]") - 0x5cu, s, 0x8u, NULL, 0); }
/* the callbacks' CRT calls: direct (the DLL calls them on the sound fiber's stack, or under a port frame on the hook stack —
 * a gate at the callback's ESP would land on the port's own live frames; the CRT's stdio reads no stale stack) */
static long g_gacb[4];
static uint32_t b_ga_cb_fread(void *b, uint32_t s, uint32_t n, void *f)
{ g_gacb[0]++; return ((uint32_t (__cdecl *)(void *, uint32_t, uint32_t, void *))(uintptr_t)0x4fd783u)(b, s, n, f); }
static int32_t b_ga_cb_fseek(void *f, int32_t off, int32_t wh)
{ g_gacb[1]++; return ((int32_t (__cdecl *)(void *, int32_t, int32_t))(uintptr_t)0x4fd82au)(f, off, wh); }
static int32_t b_ga_cb_fclose(void *f) { g_gacb[2]++; return ((int32_t (__cdecl *)(void *))(uintptr_t)0x4f8eb6u)(f); }
static int32_t b_ga_cb_ftell(void *f) { g_gacb[3]++; return ((int32_t (__cdecl *)(void *))(uintptr_t)0x4fda4cu)(f); }
static void gaudio_bind(void)
{
    gaudio_refs *r = &g_gaudio;
    r->streams = (ga_stream **)(uintptr_t)0x5dd590u; r->snd_now = (uint32_t *)(uintptr_t)0x5dd598u; r->music_cur = (int32_t *)(uintptr_t)0x5dd59cu;
    r->nbanks = (const uint32_t *)(uintptr_t)0x5dd5ccu; r->vol_music = (int32_t *)(uintptr_t)0x569dccu; r->vol_se = (int32_t *)(uintptr_t)0x569e10u;
    r->bgm_dir = (const char *)(uintptr_t)0x5dd5d4u; r->use_wu = (const uint8_t *)(uintptr_t)0x5e6c4cu; r->thread = (void *)(uintptr_t)0x5dd6d8u;
    r->vt_ogg = (const void *)(uintptr_t)0x539558u; r->vt_base = (const void *)(uintptr_t)0x539530u;
    r->ext_ogg = (const char *)(uintptr_t)0x53957cu; r->mode_rb = (const char *)(uintptr_t)0x539590u; r->file_vt = (const void *)(uintptr_t)0x52bdc0u;
    r->cbs = (ga_ov_callbacks){ (__typeof__(r->cbs.read))(uintptr_t)0x4ee070u, (__typeof__(r->cbs.seek))(uintptr_t)0x4ee080u,
                                (__typeof__(r->cbs.close))(uintptr_t)0x4ee0a0u, (__typeof__(r->cbs.tell))(uintptr_t)0x4ee0b0u };   /* retail's
                                * thunks: the FILE * is retail's CRT's */
    gaudio_calls *c = &g_gaudio_calls;
    g_ga_thread_calls.exit = (void (*)(uint32_t))(uintptr_t)0x4fd28au;   /* the CRT's _endthreadex (direct: the fiber has no gates) */
    g_ga_thread_calls.suspend = *(DWORD (WINAPI *const *)(HANDLE))(uintptr_t)0x52b114u;
    c->cb_fread = b_ga_cb_fread; c->cb_fseek = b_ga_cb_fseek; c->cb_fclose = b_ga_cb_fclose; c->cb_ftell = b_ga_cb_ftell;
    void (WINAPI *enter)(CRITICAL_SECTION *) = *(void (WINAPI *const *)(CRITICAL_SECTION *))(uintptr_t)0x52b0f8u;
    void (WINAPI *leave)(CRITICAL_SECTION *) = *(void (WINAPI *const *)(CRITICAL_SECTION *))(uintptr_t)0x52b0fcu;
    c->fade_enter = enter; c->fade_leave = leave;
    c->vol_apply = b_ga_vol_apply; c->init_new = b_ga_init_new;
    c->play_enter = c->play_enter2 = c->th_enter = enter; c->play_leave = c->play_leave2 = c->play_leave3 = c->th_leave = leave;
    c->play_sleep = c->th_sleep = *(uint32_t (WINAPI *const *)(uint32_t, int32_t))(uintptr_t)0x52b20cu;
    c->play_stop = b_ga_play_stop; c->play_close = b_ga_play_close; c->play_ext = b_ga_play_ext; c->play_fopen = b_ga_play_fopen;
    c->play_fsize = b_ga_play_fsize; c->play_take = b_ga_play_take; c->play_fread = b_ga_play_fread; c->play_give = b_ga_play_give;
    c->play_fdtor = b_ga_play_fdtor; c->play_open = b_ga_play_open;
    c->cl_clear_wu = b_ov_clear_wu; c->cl_clear = b_ov_clear; c->rd_read_wu = b_ov_read_wu; c->rd_read = b_ov_read;
    c->up_seek_wu = c->up_seek2_wu = b_ov_seek_wu; c->up_seek = c->up_seek2 = b_ov_seek;
    c->op_close = b_ga_op_close; c->op_fopen = b_ga_op_fopen; c->op_open_wu = b_ov_open_wu; c->op_open = b_ov_open;
    c->op_info_wu = b_ov_info_wu; c->op_info = b_ov_info; c->op_close2 = b_ga_op_close2; c->op_total_wu = b_ov_total_wu;
    c->op_total = b_ov_total; c->op_comment_wu = b_ov_comment_wu; c->op_comment = b_ov_comment;
    /* the focus-loss pause 0x4d4a60 / the stream's resume 0x4ee2f0 (src/gaudpause.c): retail's globals and imports; the walk's
     * vt + 0x10 / + 0x14 calls and 0x4d5d90: the port's defaults (all hooked; the window procedure's activation path) */
    gaudpause_refs *pr = &g_gaudpause;
    pr->ds = (IDirectSound8 *const *)(uintptr_t)0x5dd710u; pr->env_on = (const void *)(uintptr_t)0x5dd5a0u;
    pr->lock = (CRITICAL_SECTION *)(uintptr_t)0x5dd6ecu; pr->locked = (int32_t *)(uintptr_t)0x5dd704u;
    pr->streams = (ga_stream **)(uintptr_t)0x5dd590u; pr->thread = (HANDLE *)(uintptr_t)0x5dd6d8u;
    pr->thread_flags = (uint32_t *)(uintptr_t)0x5dd6e0u;
    g_gaudpause_calls.enter = enter; g_gaudpause_calls.leave = leave;
    g_gaudpause_calls.resume = *(DWORD (WINAPI *const *)(HANDLE))(uintptr_t)0x52b118u;
    /* the refill's / decode's stream calls (up_stop, up_stop2): the port's defaults (fiber: no gates) */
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
    case H_GA_MUSIC_PLAY: gc_push(GC_GA_PLAY, f->esp); ga_music_play((const char *)(uintptr_t)a[0], (int32_t)a[1], (int32_t)a[2]); gc_pop(); break;
    case H_GA_OGG_CLOSE: ga_ogg_close(o); break;
    case H_GA_OGG_DECODE: f->r_eax = (uint32_t)ga_ogg_decode(o, (uint8_t *)(uintptr_t)a[0], a[1], (uint32_t *)(uintptr_t)a[2], (int32_t *)(uintptr_t)a[3]); break;
    case H_GA_OGG_REFILL: ga_ogg_refill(o); break;
    case H_GA_OGG_OPEN: gc_push(GC_GA_OPEN, f->esp); f->r_eax = (f->r_eax & ~0xffu) | ga_ogg_open(o, (const char *)(uintptr_t)a[0], a[1]); gc_pop(); break;
    case H_GA_OGG_TAG: ga_ogg_tag(o, (const char *)(uintptr_t)a[0]); break;
    case H_GA_OGG_VOLUME: ga_ogg_volume(o); break;
    case H_GA_OGG_PLAY: ga_ogg_play(o, (uint8_t)a[0]); break;
    case H_GA_OGG_STOP: ga_ogg_stop(o); break;
    case H_GA_STREAM_CTOR: f->r_eax = (uint32_t)(uintptr_t)ga_stream_ctor(o); break;
    case H_GA_OGG_CTOR: f->r_eax = (uint32_t)(uintptr_t)ga_ogg_ctor(o); break;
    case H_GA_CB_READ: f->r_eax = ga_cb_read((void *)(uintptr_t)a[0], a[1], a[2], (void *)(uintptr_t)a[3]); break;
    case H_GA_CB_SEEK: { int64_t off; memcpy(&off, &a[1], 8); f->r_eax = (uint32_t)ga_cb_seek((void *)(uintptr_t)a[0], off, (int32_t)a[3]); break; }
    case H_GA_CB_CLOSE: f->r_eax = (uint32_t)ga_cb_close((void *)(uintptr_t)a[0]); break;
    case H_GA_CB_TELL: f->r_eax = (uint32_t)ga_cb_tell((void *)(uintptr_t)a[0]); break;
    case H_GA_OGG_EXT: f->r_eax = (uint32_t)(uintptr_t)ga_ogg_ext(o); break;
    case H_GA_THREAD: ga_thread((void *)(uintptr_t)a[0]); break;   /* never returns: its hook frame stays open on the fiber */
    case H_GA_THCHECK: f->r_eax = ga_thread_check(o); break;
    case H_GA_PAUSE: ga_snd_pause((uint8_t)a[0]); break;
    case H_GA_OGG_RESUME: ga_ogg_resume(o); break;
    default: rh_fatal("rep_gau: no port for %s", f->h->name);
    }
}
static void gaudio_note(void)
{
    if (H[H_GA_FIRST].mode != 2) return;
    rh_log("hook-note gaudio: retail-entered:");
    for (int i = 0; i <= H_GA_LAST - H_GA_FIRST; i++) if (g_gah[i]) rh_log(" %s %ld;", H[H_GA_FIRST + i].name, g_gah[i]);
    rh_log("\nhook-note gaudio gated:");
    for (int i = 0; i < 8; i++) if (g_gag[i]) rh_log(" [%d] %ld;", i, g_gag[i]);
    rh_log("; callbacks' CRT read %ld seek %ld close %ld tell %ld\n", g_gacb[0], g_gacb[1], g_gacb[2], g_gacb[3]);
}
