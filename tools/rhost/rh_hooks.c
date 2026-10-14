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

typedef struct {
    const char *name; uint32_t va; void *wrapper;
    int mode;              /* 0 off, 1 shadow, 2 replace */
    uint32_t every;
    long calls, compared, diverge, skipped; char first[256];
} hook_t;

static hook_t H[];
enum { H_NNK_HASH, H_NNK_DECRYPT, H_NNK_FIND, H_N };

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

static hook_t H[H_N] = {
    [H_NNK_HASH]    = { "nnk_hash",    0x4d2d30u, (void *)w_nnk_hash },
    [H_NNK_DECRYPT] = { "nnk_decrypt", 0x4e5b00u, (void *)w_nnk_decrypt },
    [H_NNK_FIND]    = { "nnk_find",    0x4d36e0u, (void *)w_nnk_find },
};

void rh_hooks_install(void)
{
    if (strcmp(g_ed->tag, "dx9")) for (int i = 0; i < H_N; i++) H[i].va = 0;   /* dx9 VAs only */
    if (!O.hooks) return;
    mbcs_init(0);   /* the port's _mbsupr tables from this system's ANSI code page, as retail's CRT */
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
