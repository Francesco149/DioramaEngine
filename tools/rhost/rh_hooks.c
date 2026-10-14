/* rh_hooks.c — port functions vs retail on IDENTICAL state, inside the running game.
 *
 *   --hook shadow:NAME[@N]   retail runs (authoritative); the port re-runs on the same inputs
 *                            and every Nth call (default 1) is compared; divergences logged
 *   --hook replace:NAME      the port runs INSTEAD of retail (hybrid mode)
 * Hooks are call-site rewrites (all direct E8 calls to the VA). A port function never calls its
 * own retail VA. Add a function = one wrapper + one table row (+ rhost.py VERIFY_HOOKS).
 * Report lines (parsed by rhost.py verify):
 *   hook-result shadow NAME calls=C diverge=D skipped=S compared=K [first: ...]
 * (OpenSummoners / openrecet origin.) */
#include "rhost.h"
#include "nnk.h"
#include "mbcs.h"
#include "pacer.h"
#include "sysapi.h"
#include "ini.h"

typedef struct {
    const char *name; uint32_t va; void *wrapper;
    int mode;              /* 0 off, 1 shadow, 2 replace */
    uint32_t every;
    long calls, compared, diverge, skipped; char first[256];
} hook_t;

static hook_t H[];
enum { H_NNK_HASH, H_NNK_DECRYPT, H_NNK_FIND, H_PACER_MEASURE, H_PACER_SUBSTEP, H_PACER_INIT, H_INI_INT, H_INI_FLOAT, H_INI_STR, H_N };

static void diverged(hook_t *h, const char *fmt, ...)
{
    h->diverge++;
    if (h->diverge == 1) {
        va_list ap; va_start(ap, fmt); vsnprintf(h->first, sizeof h->first, fmt, ap); va_end(ap);
        rh_log("DIVERGE %s frame %u: %s\n", h->name, g_frame, h->first);
    }
}
static int sample(hook_t *h) { h->calls++; return h->every <= 1 || h->calls % h->every == 0; }

/* ---- FUN_004d2d30 name hash (cdecl, pure) vs src/nnk.c nnk_hash ---- */
typedef uint32_t (__cdecl *hash_t)(const char *);
static uint32_t __cdecl w_nnk_hash(const char *s)
{
    hook_t *h = &H[H_NNK_HASH];
    if (h->mode == 2) { h->calls++; return nnk_hash(s); }
    uint32_t r = ((hash_t)(uintptr_t)h->va)(s);
    if (sample(h)) {
        uint32_t p = nnk_hash(s);
        h->compared++;
        if (p != r) diverged(h, "'%s' retail %x port %x", s, r, p);
    }
    return r;
}

/* ---- FUN_004e5b00 index cipher (cdecl, in place) vs nnk_decrypt: the port decrypts a copy of
 * the same input; the bytes must match ---- */
typedef void (__cdecl *dec_t)(uint32_t, uint8_t *, uint8_t *);
static void __cdecl w_nnk_decrypt(uint32_t seed, uint8_t *b, uint8_t *e)
{
    hook_t *h = &H[H_NNK_DECRYPT];
    if (h->mode == 2) { h->calls++; nnk_decrypt(seed, b, e); return; }
    int cmp = sample(h) && e > b && e - b < (64 << 20);
    uint8_t *copy = cmp ? malloc((size_t)(e - b)) : NULL;
    if (copy) memcpy(copy, b, (size_t)(e - b));
    ((dec_t)(uintptr_t)h->va)(seed, b, e);
    if (copy) {
        nnk_decrypt(seed, copy, copy + (e - b));
        h->compared++;
        if (memcmp(copy, b, (size_t)(e - b))) {
            size_t i = 0; while (copy[i] == b[i]) i++;
            diverged(h, "seed %x len %u: first byte %u retail %02x port %02x", seed, (unsigned)(e - b), (unsigned)i, b[i], copy[i]);
        }
        free(copy);
    } else if (!cmp) h->skipped++;
}

/* ---- FUN_004d36e0 lookup (thiscall on the VFS object 0x5dac28 — nnk_vfs is retail's layout)
 * vs nnk_find; pure (stack only) ---- */
typedef nnk_rec *(__attribute__((thiscall)) *find_t)(void *, const char *);
static nnk_rec *__attribute__((thiscall)) w_nnk_find(void *self, const char *name)
{
    hook_t *h = &H[H_NNK_FIND];
    if (h->mode == 2) { h->calls++; return nnk_find((nnk_vfs *)self, name); }
    nnk_rec *r = ((find_t)(uintptr_t)h->va)(self, name);
    if (sample(h)) {
        nnk_rec *p = nnk_find((nnk_vfs *)self, name);
        h->compared++;
        if (p != r) diverged(h, "'%s' retail %p port %p", name, (void *)r, (void *)p);
    }
    return r;
}

/* ---- the frame pacer (src/pacer.c bound to retail's globals 0x56a030 / 0x5e64d0 and to rhost's
 * virtual clock): closure shadows — retail, then the port on the identical pre-state, every state
 * dword compared (rh_shadow_ex) ---- */
static DWORD (WINAPI *r_tgt)(void);
static BOOL (WINAPI *r_qpc)(LARGE_INTEGER *);
static BOOL (WINAPI *r_qpf)(LARGE_INTEGER *);
static uint32_t b_tgt(void) { return r_tgt(); }
static int b_qpc(int64_t *o) { LARGE_INTEGER v; int r = r_qpc(&v); *o = v.QuadPart; return r; }
static int b_qpf(int64_t *o) { LARGE_INTEGER v; int r = r_qpf(&v); *o = v.QuadPart; return r; }
static void bind_port(void)
{
    r_tgt = iat_lookup("timeGetTime"); r_qpc = iat_lookup("QueryPerformanceCounter"); r_qpf = iat_lookup("QueryPerformanceFrequency");
    g_sys.timeGetTime = b_tgt; g_sys.QueryPerformanceCounter = b_qpc; g_sys.QueryPerformanceFrequency = b_qpf;
    g_pacer_cfg = (pacer_cfg *)(uintptr_t)0x56a030u;
    g_pacer = (pacer_state *)(uintptr_t)0x5e64d0u;
    g_pacer_on_lag = (void (*)(void))(uintptr_t)0x4d3bf0u;
}
typedef struct { uint32_t a, b; uint8_t ret; } pctx_t;
static void r_measure(void *c) { ((pctx_t *)c)->ret = ((uint8_t (__cdecl *)(void))(uintptr_t)H[H_PACER_MEASURE].va)(); }
static void p_measure(void *c) { ((pctx_t *)c)->ret = (uint8_t)pacer_measure(); }
static void r_substep(void *c) { ((pctx_t *)c)->ret = ((uint8_t (__cdecl *)(void))(uintptr_t)H[H_PACER_SUBSTEP].va)(); }
static void p_substep(void *c) { ((pctx_t *)c)->ret = (uint8_t)pacer_substep(); }
static void r_init(void *c) { pctx_t *x = c; x->ret = ((uint8_t (__cdecl *)(uint32_t, uint32_t))(uintptr_t)H[H_PACER_INIT].va)(x->a, x->b); }
static void p_init(void *c) { pctx_t *x = c; x->ret = (uint8_t)pacer_init(x->a, x->b); }
static uint8_t shadow_closure(hook_t *h, void (*rf)(void *), void (*pf)(void *), pctx_t *c)
{
    if (h->mode == 2) { h->calls++; pf(c); return c->ret; }
    if (!sample(h)) { rf(c); return c->ret; }
    char why[256];
    pctx_t pc = *c;
    int r = rh_shadow_ex(h->name, rf, pf, c, why, sizeof why);
    if (r < 0) { h->skipped++; return c->ret; }
    h->compared++;
    (void)pc;
    if (r) diverged(h, "%s", why);
    return c->ret;
}
static uint8_t __cdecl w_pacer_measure(void) { pctx_t c = { 0, 0, 0 }; return shadow_closure(&H[H_PACER_MEASURE], r_measure, p_measure, &c); }
static uint8_t __cdecl w_pacer_substep(void) { pctx_t c = { 0, 0, 0 }; return shadow_closure(&H[H_PACER_SUBSTEP], r_substep, p_substep, &c); }
static uint8_t __cdecl w_pacer_init(uint32_t a, uint32_t b) { pctx_t c = { a, b, 0 }; return shadow_closure(&H[H_PACER_INIT], r_init, p_init, &c); }

/* ---- the ini getters (FUN_004c8f10 int, FUN_004c8f80 float, FUN_004c8ca0 string; thiscall on an
 * STL-based object): differential — the port parses the same file (path = the object's std::string
 * at +0), selects the section retail has selected (index +52 into the 52-byte section vector at
 * +40, each starting with its name std::string) and must return the same status and value ---- */
static const char *stdstr(uint32_t s) { return G32(s + 24) >= 16 ? (const char *)(uintptr_t)G32(s + 4) : (const char *)(uintptr_t)(s + 4); }
static ini g_pini; static char g_pini_path[MAX_PATH]; static FILETIME g_pini_t;
static ini *port_ini_for(void *self)
{
    const char *path = stdstr((uint32_t)(uintptr_t)self);
    char rp[MAX_PATH];
    const char *q = rh_files_resolve(path, 0, rp, sizeof rp);
    WIN32_FILE_ATTRIBUTE_DATA fa; memset(&fa, 0, sizeof fa);
    GetFileAttributesExA(q, GetFileExInfoStandard, &fa);
    if (strcmp(g_pini_path, q) || memcmp(&fa.ftLastWriteTime, &g_pini_t, sizeof g_pini_t)) {
        if (g_pini.secs) ini_free(&g_pini);
        ini_init(&g_pini, q);
        ini_load(&g_pini);
        snprintf(g_pini_path, sizeof g_pini_path, "%s", q);
        g_pini_t = fa.ftLastWriteTime;
    }
    uint32_t idx = G32((uint32_t)(uintptr_t)self + 52), sec = G32((uint32_t)(uintptr_t)self + 40) + 52 * idx;
    ini_select(&g_pini, stdstr(sec));
    return &g_pini;
}
typedef int32_t (__attribute__((thiscall)) *gint_t)(void *, const char *, int32_t *);
typedef int32_t (__attribute__((thiscall)) *gflt_t)(void *, const char *, float *);
typedef int32_t (__attribute__((thiscall)) *gstr_t)(void *, const char *, char *, int, int);
static int32_t __attribute__((thiscall)) w_ini_int(void *self, const char *key, int32_t *out)
{
    hook_t *h = &H[H_INI_INT];
    int32_t r = ((gint_t)(uintptr_t)h->va)(self, key, out);
    if (sample(h)) {
        int32_t pv = 0, pr = ini_get_int(port_ini_for(self), key, &pv);
        h->compared++;
        if (pr != r || (r >= 0 && pv != *out)) diverged(h, "[%s] %s: retail %08x/%d port %08x/%d", g_pini.secs[g_pini.cur].name, key, r, r >= 0 ? *out : 0, pr, pv);
    }
    return r;
}
static int32_t __attribute__((thiscall)) w_ini_float(void *self, const char *key, float *out)
{
    hook_t *h = &H[H_INI_FLOAT];
    int32_t r = ((gflt_t)(uintptr_t)h->va)(self, key, out);
    if (sample(h)) {
        float pv = 0; int32_t pr = ini_get_float(port_ini_for(self), key, &pv);
        h->compared++;
        if (pr != r || (r >= 0 && memcmp(&pv, out, 4))) diverged(h, "%s: retail %08x port %08x", key, r, pr);
    }
    return r;
}
static int32_t __attribute__((thiscall)) w_ini_str(void *self, const char *key, char *out, int n, int esc)
{
    hook_t *h = &H[H_INI_STR];
    int32_t r = ((gstr_t)(uintptr_t)h->va)(self, key, out, n, esc);
    if (sample(h)) {
        char pv[1100] = { 0 }; int32_t pr = ini_get_str(port_ini_for(self), key, pv, n < (int)sizeof pv ? n : (int)sizeof pv, esc);
        h->compared++;
        if (pr != r || (r >= 0 && strcmp(pv, out))) diverged(h, "%s: retail %08x '%s' port %08x '%s'", key, r, r >= 0 ? out : "", pr, pv);
    }
    return r;
}

static hook_t H[H_N] = {
    [H_NNK_HASH]    = { "nnk_hash",    0x4d2d30u, (void *)w_nnk_hash },
    [H_NNK_DECRYPT] = { "nnk_decrypt", 0x4e5b00u, (void *)w_nnk_decrypt },
    [H_NNK_FIND]    = { "nnk_find",    0x4d36e0u, (void *)w_nnk_find },
    [H_PACER_MEASURE] = { "pacer_measure", 0x4dd060u, (void *)w_pacer_measure },
    [H_PACER_SUBSTEP] = { "pacer_substep", 0x4dcf10u, (void *)w_pacer_substep },
    [H_PACER_INIT]    = { "pacer_init",    0x4dd2a0u, (void *)w_pacer_init },
    [H_INI_INT]       = { "ini_int",       0x4c8f10u, (void *)w_ini_int },
    [H_INI_FLOAT]     = { "ini_float",     0x4c8f80u, (void *)w_ini_float },
    [H_INI_STR]       = { "ini_str",       0x4c8ca0u, (void *)w_ini_str },
};

void rh_hooks_install(void)
{
    if (strcmp(g_ed->tag, "dx9")) for (int i = 0; i < H_N; i++) H[i].va = 0;   /* dx9 VAs only */
    if (!O.hooks) return;
    mbcs_init(0);   /* the port's _mbsupr tables from this system's ANSI code page, as retail's CRT */
    bind_port();
    char b[512]; snprintf(b, sizeof b, "%s", O.hooks);
    for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); if (!c) rh_fatal("bad hook spec %s", t);
        *c = 0; const char *mode = t; char *name = c + 1;
        uint32_t every = 1; char *at = strchr(name, '@'); if (at) { *at = 0; every = strtoul(at + 1, 0, 0); }
        hook_t *h = NULL;
        for (int i = 0; i < H_N; i++) if (!strcmp(H[i].name, name)) h = &H[i];
        if (!h) rh_fatal("unknown hook %s", name);
        if (!h->va) { rh_log("hook %s: no VA for edition %s — skipped\n", name, g_ed->tag); continue; }
        h->mode = !strcmp(mode, "shadow") ? 1 : !strcmp(mode, "replace") ? 2 : 0;
        h->every = every;
        if (!h->mode) continue;
        int n = redirect_calls_chain(h->va, h->wrapper);
        rh_log("hook %s:%s @%08x every=%u: %d call sites\n", mode, name, h->va, every, n);
        if (!n) rh_fatal("hook %s: no direct call sites", name);
    }
}

void rh_hooks_report(void)
{
    for (int i = 0; i < H_N; i++) {
        hook_t *h = &H[i];
        if (!h->mode) continue;
        if (h->mode == 1)
            rh_log("hook-result shadow %s calls=%ld diverge=%ld skipped=%ld compared=%ld%s%s\n", h->name, h->calls, h->diverge,
                   h->skipped, h->compared, h->diverge ? " first: " : "", h->diverge ? h->first : "");
        else rh_log("hook-result replace %s calls=%ld\n", h->name, h->calls);
    }
}
