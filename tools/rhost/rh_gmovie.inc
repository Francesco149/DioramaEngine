/* rh_gmovie.inc — included by rh_hooks.c after rh_gengine.inc: src/gmovie.c — the movie object (IDA Object_425A10:
 * 0x425940 init, 0x425980 release, 0x425a10 play, 0x425a60 done, 0x425ab0 step, 0x425d50 pow2, 0x425e00 the frame's upload,
 * 0x426000 surface / sample / texture, 0x426380 / 0x426450 / 0x426520 / 0x4265b0 the _com_ptr_t helpers, 0x426640 the DLL's
 * class object, 0x426770 the open), the image views' helpers (0x40c490 0x40c4f0 0x401340 0x4013f0 0x4014f0 0x4c2270
 * 0x4c2520 0x4c4660 0x4c47b0), the CreateTexture wrapper 0x401230, the info bar's layout 0x416ab0, the cursor warp
 * 0x4d3c40 / 0x434c00 — entry hooks (the demo window's / the menus' gates and retail's own callers land here).
 * COM through the objects (rhost's movie layer: rh_movie.c patches OpenFile on the real stream, rh_dev_movie.c fakes it
 * --headless; xvid.ax's class factory and filter direct), imports through retail's IAT, D3D through the proxies (the
 * movie's texture locks flagged through rh_movie_lock: rh_d3dpx.c leaves its uploads unhashed). One gate: _mbsrchr in the
 * open. _com_issue_error (a C++ throw): fatal. The credits roll's update 0x40bfc0 (the pump's gate and the roll's 20 ms
 * timer callback 0x40c070 land on its entry) and the release thunk 0x425d70 (a 5-byte jmp into 0x425980) hooked too; the
 * roll's end 0x40bda0 (unported) is 0x40bfc0's tail jmp at 0x40c063: gated at 0x40bfc0's own entry ESP (GC_MVCRED) — the
 * gate's return address in the caller's return slot meanwhile, put back after (entered off retail's stack: a plain call). */
#include "gmovie.h"
extern volatile int rh_movie_lock;
static long g_mvg[2];
#define U(x) ((uint32_t)(uintptr_t)(x))
static uint32_t mv_ctx(int kind, const char *what)
{
    if (!g_gc_n || (int)g_gc_kind[g_gc_n - 1] != kind)
        rh_fatal("gates: %s outside its function (context %d)", what, g_gc_n ? (int)g_gc_kind[g_gc_n - 1] : -1);
    return g_gc_esp[g_gc_n - 1];
}
static unsigned char *b_mv_cut(const unsigned char *s, unsigned c)   /* 0x426910 → 0x4f71f6 (cdecl, 2; depth 0x350) */
{
    const uint32_t a[2] = { U(s), c };
    g_mvg[0]++;
    return (unsigned char *)(uintptr_t)gate_call(0x4f71f6u, mv_ctx(GC_MV_OPEN, "0x426910 → 0x4f71f6") - 0x350u + 8u, 0, a, 2);
}
static void b_mv_raise(HRESULT hr) { rh_fatal("gmovie: _com_issue_error(%08lx) (0x522350: a C++ throw)", (unsigned long)hr); }
static void b_mv_cred_end(void)                                       /* 0x40c063 jmp 0x40bda0 (its callee's entry = 0x40bfc0's) */
{
    const uint32_t e = mv_ctx(GC_MVCRED, "0x40c063 → 0x40bda0"), ret = G32(e);
    g_mvg[1]++;
    if (e < RETAIL_STACK_LO) { ((void (*)(void))(uintptr_t)0x40bda0u)(); return; }   /* entered off retail's stack (the roll's
                                       * timer fired under a port frame): our own frames lie below e — a plain call */
    gate_call(0x40bda0u, e + 4u, 0, NULL, 0);
    G32(e) = ret;
}
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gmovie_bind(void)
{
    gmovie_calls *c = &g_gmovie_calls;
    c->cf_raise = c->flt_raise = b_mv_raise;
    c->dll_load = IAT(__typeof__(*c->dll_load), 0x52b204u);
    c->dll_error = IAT(__typeof__(*c->dll_error), 0x52b234u);
    c->dll_proc = IAT(__typeof__(*c->dll_proc), 0x52b208u);
    c->op_cci_mms = c->op_cci_graph = IAT(__typeof__(*c->op_cci_mms), 0x52b46cu);
    c->op_exe = IAT(__typeof__(*c->op_exe), 0x52b270u);
    c->op_cut = b_mv_cut;
    c->op_wide = IAT(__typeof__(*c->op_wide), 0x52b200u);
    c->cred_end = b_mv_cred_end;
    c->cur_set = IAT(__typeof__(*c->cur_set), 0x52b390u);
    gmovie_refs *r = &g_gmovie;
    r->play_bgm = (const uint8_t *)(uintptr_t)0x5676aau;
    r->vt_handler = (const void *)(uintptr_t)0x52bde8u;
    r->vt_img32 = (const void *)(uintptr_t)0x52bdf8u;
    r->vt_img16 = (const void *)(uintptr_t)0x52be08u;
    r->clsid_mms = (const GUID *)(uintptr_t)0x54a8dcu;
    r->iid_mms = (const GUID *)(uintptr_t)0x54a95cu;
    r->clsid_graph = (const GUID *)(uintptr_t)0x54b8bcu;
    r->iid_graph = (const GUID *)(uintptr_t)0x54a33cu;
    r->clsid_xvid = (const GUID *)(uintptr_t)0x52f77cu;
    r->pid_video = (const GUID *)(uintptr_t)0x54bf2cu;
    r->pid_audio = (const GUID *)(uintptr_t)0x54bf1cu;
    r->iid_dds = (const GUID *)(uintptr_t)0x54a88cu;
    r->iid_filter = (const GUID *)(uintptr_t)0x54a49cu;
    r->iid_cf = (const GUID *)(uintptr_t)0x52f79cu;
    r->iid_unk = (const GUID *)(uintptr_t)0x53b3ecu;
    r->cred = (const gcred_rec *)(uintptr_t)0x5579a8u;
}
#undef IAT
static long g_mvh[H_MV_LAST - H_MV_FIRST + 1];
#define P(i) ((void *)(uintptr_t)a[i])
#define I(i) ((int32_t)a[i])
static void rep_mv(hframe *f)
{
    void *o = (void *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    g_mvh[f->h - &H[H_MV_FIRST]]++;
    switch (f->h - H) {
    case H_MV_INIT: f->r_eax = U(mv_init(o)); break;
    case H_MV_RELEASE: f->r_eax = mv_release(o); break;
    case H_MV_PLAY: f->r_eax = (uint32_t)mv_play(o); break;
    case H_MV_DONE: f->r_eax = mv_done(o); break;
    case H_MV_STEP: mv_step(o); break;
    case H_MV_POW2: f->r_eax = next_pow2(a[0]); break;
    case H_MV_UPLOAD: rh_movie_lock++; mv_upload(o); rh_movie_lock--; break;
    case H_MV_TEXTURE: rh_movie_lock++; f->r_eax = (uint32_t)mv_texture(o); rh_movie_lock--; break;
    case H_MV_CF_TAKE: f->r_eax = (uint32_t)mv_cf_take(o, P(0)); break;
    case H_MV_FLT_TAKE: f->r_eax = (uint32_t)mv_flt_take(o, P(0)); break;
    case H_MV_CF_FROM: f->r_eax = U(mv_cf_from(o, P(0))); break;
    case H_MV_FLT_FROM: f->r_eax = U(mv_flt_from(o, P(0))); break;
    case H_MV_DLL: f->r_eax = (uint32_t)mv_dll_object(P(0), P(1), P(2)); break;
    case H_MV_OPEN:
        gc_push(GC_MV_OPEN, f->esp);
        rh_movie_lock++;
        f->r_eax = (uint32_t)mv_open(o, P(0), I(1));
        rh_movie_lock--;
        gc_pop();
        break;
    case H_MV_IMG32: f->r_eax = U(img32_init(o)); break;
    case H_MV_IMG16: f->r_eax = U(img16_init(o)); break;
    case H_MV_IMG32V: f->r_eax = U(img32_init_view(o, P(0), I(1), I(2), I(3))); break;
    case H_MV_IMG32F: img32_fini(o); break;
    case H_MV_IMG16F: img16_fini(o); break;
    case H_MV_IMGRESET: img_reset(o); break;
    case H_MV_BLIT32: f->r_eax = (uint32_t)img32_blit(o, P(0), I(1), I(2), P(3), P(4)); break;
    case H_MV_BLIT16: f->r_eax = U(img16_blit(o, P(0), I(1), I(2), P(3), P(4))); break;
    case H_MV_TO565: img16_from32(o, P(0)); break;
    case H_MV_TEXCREATE: f->r_eax = (uint32_t)tex_create(I(0), I(1), I(2), I(3), I(4), I(5), P(6)); break;
    case H_MV_INFOBAR: f->r_eax = infobar_reset(o); break;
    case H_MV_CURSET: f->r_eax = (uint32_t)cursor_set_pos(I(0), I(1), I(2), I(3)); break;
    case H_MV_CURWARP: f->r_eax = (uint32_t)cursor_warp(o, I(0), I(1), I(2), I(3)); break;
    case H_MV_FREE: f->r_eax = mv_free(o); break;
    case H_MV_CRED: gc_push(GC_MVCRED, f->esp); credits_update(); gc_pop(); break;
    default: break;
    }
}
#undef P
#undef I
#undef U
static void gmovie_note(void)
{
    if (H[H_MV_FIRST].mode != 2) return;
    rh_log("hook-note gmovie: retail-entered:");
    for (int i = 0; i <= H_MV_LAST - H_MV_FIRST; i++) if (g_mvh[i]) rh_log(" %s %ld;", H[H_MV_FIRST + i].name, g_mvh[i]);
    rh_log("\nhook-note gmovie gated: 0x426910 → 0x4f71f6 %ld, 0x40c063 → 0x40bda0 %ld\n", g_mvg[0], g_mvg[1]);
}
