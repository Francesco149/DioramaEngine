/* hooks.c — Felghana's hook core: port functions against retail on identical state, inside the running game.
 *
 *   --hook shadow:NAME[@N]    retail runs (authoritative); the port runs again from the same state and every effect is compared
 *   --hook replace:NAME       the port runs instead of retail
 *   NAME = a function, MODULE.* = a module's functions, * = all (later specs win: shadow:*,replace:x)
 *
 * Nothing here names a function: the rows, call gates and binds come from tools/rhost/ysf/ports/<module>.json (portreg.py →
 * port_*.inc). docs/plans/ysf-porting.md = the page for a porting agent.
 *
 * ENTRY PATCH. A hooked function's first 5 bytes are a jmp to its stub, so direct calls, tail jumps, vtables, callbacks and
 * gates all arrive: a row does not say how it is reached. Shadow: retail's bytes are put back while retail runs (a recursive
 * call is part of the outer one).
 *
 * ALL REGISTERS. Felghana is link-time compiled: arguments in any register, callers that keep values in registers the callee
 * happens to leave alone. The stubs save every general register and the whole x87 state (fnsave), and leave with all of them as
 * the caller had them, except what the row declares as the result (eax by the C type; `ret`), the stack bytes popped and st0.
 *
 * SHADOW (needs --headless). Before: a savestate of every region and host counter (rh_snap.c: .data / .bss, the arena, the
 * sound pool, the D3D proxies with the call-stream hash, the fake device, handles) + the caller's stack. Retail runs. Then:
 * retail's outcome saved, the state put back, the port run, both outcomes compared — memory, the caller's frames above the
 * arguments, results, D3D stream, host counters — and retail's put back. Checked on the way: retail pops what the row says and
 * leaves the x87 depth the row implies. Each function's first 32 calls are compared, then every 2nd for 32 more, every 4th, …
 * (@N: every Nth, always); `pure` rows compare the result of every call as well.
 *
 * GATES. A port function calls unported retail code through a pointer bound to a generated thunk: the target runs on retail's
 * stack at the ESP retail has at that call site when the gate row gives it (`off`) and the running function is the site's owner
 * (exact), else below everything live there (loose; counted). Dead stack below is zeroed first.
 *
 * DEAD STACK. A retail function that reads its own uninitialized frame sees what earlier calls left there — a replaced one left
 * nothing. The registry names such a function ("dead_stack"): in EVERY run, pure ones too, retail's dead stack is zeroed as it
 * is entered, so its frame starts as zeros whoever ran before. (Ys VI does the same per call site of its gates.) */
#include "rhost.h"
#include "sysapi.h"

/* ---- registers in and out ---- */
typedef struct { uint32_t eax, ecx, edx, ebx, esi, edi, ebp, esp; uint8_t fpu[108]; uint32_t idx, jmp; } yregs;
_Static_assert(offsetof(yregs, fpu) == 32 && offsetof(yregs, idx) == 140 && offsetof(yregs, jmp) == 144, "the asm below knows these");
yregs ysf_t __asm__("_ysf_t");

typedef struct hframe hframe;
typedef struct {
    const char *name, *module; uint32_t va;
    uint16_t pops;                  /* bytes retail pops */
    uint8_t nstk;                   /* stack argument dwords (retail's own: it may overwrite them) */
    uint8_t st_in, fret;            /* x87 values taken / one returned */
    uint8_t out;                    /* the register the C result goes to (0 eax, 1 ecx, …) */
    uint32_t mask, edx_mask;        /* … its bits that count; edx: a 64-bit result */
    void (*run)(hframe *);          /* the port */
    const char *no_shadow;          /* why it cannot run twice */
    uint8_t pure;                   /* no memory effect: the result of every call is compared */
    int mode; uint32_t every; void *stub; uint8_t orig[5];
    uint32_t body;                  /* perturb: retail's body past the entry patch (a copy of the covered bytes) */
    long calls, compared, diverge, skipped, results; const char *skipwhy;
} hook_t;
static char *first_of(const hook_t *h);   /* its first divergence; in .bss: 768 bytes a row in .data pushed the host past 0x400000 (build.sh) */
enum { FIRST_N = 768 };
struct hframe {
    hook_t *h; yregs in; uint32_t ret, a[24];        /* portreg.py NARG */
    uint32_t r_eax, r_edx; long double r_st;         /* the port's result */
    int cmp, pre; uint32_t frame;
    uint8_t *stk; uint32_t stk_n;                    /* the caller's stack [in.esp, +stk_n) before retail */
};
#define ST(i) ysf_st(f, i)                           /* x87 argument i */

static hook_t H[];
typedef struct { const char *name; uint32_t va; } yname;
static const yname NAMES[];
static const int H_N, NAMES_N;

#define A(x) ((uint32_t)(uintptr_t)(x))
#define HOOK_TOP 0x587f0000u             /* the hook stack grows down from here (>= 0x58710000 is free) */
#define HOOK_LO 0x58710000u
#define RETAIL_STACK_LO 0x58800000u      /* retail's own stack (rh_scrub.c) */
#define RETAIL_STACK_HI 0x59000000u
uint32_t ysf_hook_top __asm__("_ysf_hook_top") = HOOK_TOP;
static hframe g_hf[2][64]; static int g_hd[2];       /* the main thread's / the retail fiber's calls in flight */
static int g_busy;                                   /* a port re-run is in progress: nothing nested is compared */
static long g_exact, g_loose;
static int fib(void) { return rh_in_retail_fiber() ? 1 : 0; }

__asm__(".text\n"
    ".macro YSAVE\n"
    "  movl %eax,_ysf_t\n movl %ecx,_ysf_t+4\n movl %edx,_ysf_t+8\n movl %ebx,_ysf_t+12\n movl %esi,_ysf_t+16\n movl %edi,_ysf_t+20\n"
    "  movl %ebp,_ysf_t+24\n movl %esp,_ysf_t+28\n fnsave _ysf_t+32\n fldcw _ysf_t+32\n cld\n"
    "  cmpl $0x58800000,%esp\n jb 1f\n cmpl $0x59000000,%esp\n jae 1f\n movl _ysf_hook_top,%esp\n"
    "1: subl $64,%esp\n andl $-16,%esp\n"
    ".endm\n"
    ".macro YLEAVE\n"
    "  frstor _ysf_t+32\n movl _ysf_t,%eax\n movl _ysf_t+4,%ecx\n movl _ysf_t+8,%edx\n movl _ysf_t+12,%ebx\n movl _ysf_t+16,%esi\n"
    "  movl _ysf_t+20,%edi\n movl _ysf_t+24,%ebp\n movl _ysf_t+28,%esp\n jmp *_ysf_t+144\n"
    ".endm\n"
    ".globl _ysf_enter\n_ysf_enter:\n YSAVE\n call _ysf_on_enter\n YLEAVE\n"      /* a hooked entry (idx set by the stub) */
    ".globl _ysf_post\n_ysf_post:\n YSAVE\n call _ysf_on_leave\n YLEAVE\n"        /* retail returned */
    ".globl _ysf_dead\n_ysf_dead:\n YSAVE\n call _ysf_on_dead\n YLEAVE\n");       /* a "dead_stack" function's entry (idx = its VA) */
extern char ysf_enter[], ysf_post[], ysf_dead[];

/* fnsave's image: control, status (TOP: bits 11-13), tag (2 bits per physical register, 3 = empty), …, ST(0) .. ST(7) at +28 */
static int fpu_depth(const uint8_t *p) { uint16_t t; memcpy(&t, p + 8, 2); int n = 0; for (int i = 0; i < 8; i++) n += (t >> (2 * i) & 3) != 3; return n; }
static void fpu_move(uint8_t *p, int by)             /* +1: pop, −1: make room */
{
    uint16_t sw, tag; memcpy(&sw, p + 4, 2); memcpy(&tag, p + 8, 2);
    int top = sw >> 11 & 7;
    if (by > 0) { tag |= (uint16_t)(3u << (2 * top)); top = (top + 1) & 7; memmove(p + 28, p + 38, 70); }
    else { top = (top - 1) & 7; tag &= (uint16_t)~(3u << (2 * top)); memmove(p + 38, p + 28, 70); }
    sw = (uint16_t)((sw & ~(7u << 11)) | (unsigned)top << 11);
    memcpy(p + 4, &sw, 2); memcpy(p + 8, &tag, 2);
}
static long double fpu_st(const uint8_t *p, int i) { long double v = 0; memcpy(&v, p + 28 + 10 * i, 10); return v; }
static long double ysf_st(const hframe *f, int i) { return fpu_st(f->in.fpu, i); }

/* ---- messages ---- */
static const char *region(uint32_t va, char *b, size_t n)
{
    int best = -1;
    for (int i = 0; i < NAMES_N; i++) if (NAMES[i].va <= va && va - NAMES[i].va < 0x1000u && (best < 0 || NAMES[i].va > NAMES[best].va)) best = i;
    if (best >= 0) snprintf(b, n, "%s+0x%x", NAMES[best].name, va - NAMES[best].va);
    else if (va >= RT_DATA_LO && va < RT_DATA_HI) snprintf(b, n, ".data");
    else snprintf(b, n, "%s", va >= RH_DEV_LO && va < RH_DEV_HI ? "device" : "heap/host");
    return b;
}
static void diverged(hframe *f, const char *fmt, ...)
{
    hook_t *h = f->h;
    if (h->diverge++) return;
    char *w = first_of(h);
    int k = snprintf(w, FIRST_N, "call %ld from %08x (args", h->calls, f->ret);
    for (int i = 0; i < h->nstk && i < 6; i++) k += snprintf(w + k, FIRST_N - (size_t)k, " %x", f->a[i]);
    k += snprintf(w + k, FIRST_N - (size_t)k, "; ecx %x edx %x eax %x esi %x edi %x): ", f->in.ecx, f->in.edx, f->in.eax, f->in.esi, f->in.edi);
    va_list ap; va_start(ap, fmt); vsnprintf(w + k, FIRST_N - (size_t)k, fmt, ap); va_end(ap);
    rh_log("DIVERGE %s @%08x frame %u: %s\n", h->name, h->va, g_frame, w);
}
static void skip(hook_t *h, const char *why) { h->skipped++; h->skipwhy = why; }

/* ---- the entry patch ---- */
static void patch(hook_t *h, int on)
{
    uint8_t *q = (uint8_t *)(uintptr_t)h->va;
    if (!on) { memcpy(q, h->orig, 5); return; }
    q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)(A(h->stub) - (h->va + 5));
}

/* ---- the caller's stack: what the port must write like retail and the re-run must not disturb ---- */
static uint32_t stack_hi(uint32_t esp)
{
    if (esp >= RETAIL_STACK_LO && esp < RETAIL_STACK_HI) return RETAIL_STACK_HI;
    if (esp >= HOOK_LO && esp < HOOK_TOP) return esp;           /* called by port code directly: the host's own frames */
    const uint32_t hi = A(((NT_TIB *)NtCurrentTeb())->StackBase);
    return esp < hi && hi - esp < 0x100000u ? hi : esp;
}
typedef struct { uint32_t lo, hi; uint8_t *b; } deadstk;        /* retail's dead stack below esp, as retail left it */
static void dead_save(deadstk *d, uint32_t esp)
{
    d->lo = d->hi = 0; d->b = NULL;
    if (esp < RETAIL_STACK_LO || esp >= RETAIL_STACK_HI) return;
    static const uint8_t z[4096];
    uint32_t pg = esp & ~0xfffu, lo = pg; int clean = 0;
    while (pg - 4096 >= RETAIL_STACK_LO && clean < 4) { pg -= 4096; if (memcmp((void *)(uintptr_t)pg, z, 4096)) { lo = pg; clean = 0; } else clean++; }
    d->lo = lo; d->hi = esp; d->b = malloc(esp - lo + 1); memcpy(d->b, (void *)(uintptr_t)lo, esp - lo);
}
static void dead_restore(deadstk *d)
{
    if (!d->b) return;
    uint32_t pg = d->lo; int clean = 0;
    static const uint8_t z[4096];
    while (pg - 4096 >= RETAIL_STACK_LO && clean < 4) { pg -= 4096; if (memcmp((void *)(uintptr_t)pg, z, 4096)) { memset((void *)(uintptr_t)pg, 0, 4096); clean = 0; } else clean++; }
    memcpy((void *)(uintptr_t)d->lo, d->b, d->hi - d->lo); free(d->b); d->b = NULL;
}

/* ---- enter / leave ---- */
static void run_port(hframe *f) { f->r_eax = 0; f->r_edx = 0; f->r_st = 0; f->h->run(f); }
static uint32_t *reg_slot(yregs *r, int i) { return &r->eax + i; }

/* mode 3 (`perturb:`): retail's body runs, the hook stays; first, at a few entries, the altered calls of rh_perturb.c. `perturb:NAME@2`: a
 * no_shadow row too (perturb.py --force: what reaches the host ends an attempt all the same) */
static void pt_port(void *ctx, uint32_t out[2], double *st0)
{
    hframe *f = ctx;
    memcpy(f->a, (const void *)(uintptr_t)(f->in.esp + 4), sizeof f->a);
    run_port(f);
    out[0] = f->r_eax; out[1] = f->r_edx; *st0 = (double)f->r_st;
}
static void perturb_enter(hook_t *h, int t)
{
    const yregs in = ysf_t;
    if (!t && (!h->no_shadow || h->every == 2) && h->run && g_hd[0] < 63 && rh_pt_wants(h->va, in.esp)) {
        hframe *f = &g_hf[0][g_hd[0]++];
        memset(f, 0, sizeof *f);
        f->h = h; f->in = in; f->ret = G32(in.esp); f->frame = g_frame;
        rh_pt_call c = { h->name, h->va, h->body, { in.eax, in.ecx, in.edx, in.ebx, in.esi, in.edi, in.ebp }, in.esp, h->pops, h->fret,
                         1, h->out, h->nstk, h->mask, h->edx_mask, in.fpu, pt_port, f, &ysf_hook_top,
                         { &f->in.eax, &f->in.ecx, &f->in.edx, &f->in.ebx, &f->in.esi, &f->in.edi, &f->in.ebp } };
        rh_pt_call_hook(&c);
        g_hd[0]--;
    }
    ysf_t = in; ysf_t.jmp = h->body;
}
static int perturb_patch(hook_t *h)
{
    static uint8_t *c;
    const int st = rh_pt_steal(h->va), n = st & 255, rel = st >> 16;   /* rel: at which offsets a relative call / jump begins */
    uint8_t *q = (uint8_t *)(uintptr_t)h->va, sum = 0;
    for (int i = 0; i < n; i++) sum = (uint8_t)(sum * 31 + q[i]);
    if (n < 5 || sum != (st >> 8 & 255)) return 0;           /* its first bytes cannot run from a copy, or another layer patched them */
    if (!c && !(c = VirtualAlloc(NULL, 64u * (uint32_t)(H_N + 1), MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE))) rh_fatal("perturb: no code page");
    uint8_t *o = c;
    for (int i = 0; i < n;) {
        if (!(rel >> i & 1)) { *o++ = q[i++]; continue; }
        const int near_ = q[i] == 0x0F, shortj = q[i] == 0xEB || (q[i] & 0xF0) == 0x70, len = near_ ? 6 : shortj ? 2 : 5;
        const uint32_t to = h->va + (uint32_t)(i + len) + (shortj ? (uint32_t)(int8_t)q[i + 1] : *(const uint32_t *)(const void *)(q + i + len - 4));
        if (near_ || (q[i] & 0xF0) == 0x70) { *o++ = 0x0F; *o++ = near_ ? q[i + 1] : (uint8_t)(0x80 | (q[i] & 15)); }
        else {
            if (q[i] == 0xE8) { *o++ = 0x68; *(uint32_t *)(void *)o = h->va + (uint32_t)(i + len); o += 4; }   /* it returns to retail's code: that address stays on the stack */
            *o++ = 0xE9;
        }
        *(uint32_t *)(void *)o = to - (A(o) + 4); o += 4;
        i += len;
    }
    *o = 0xE9; *(uint32_t *)(void *)(o + 1) = h->va + (uint32_t)n - (A(o) + 5);
    h->body = A(c); c += 64;
    return 1;
}
void __cdecl ysf_on_enter(void) __asm__("_ysf_on_enter");
void __cdecl ysf_on_enter(void)
{
    hook_t *h = &H[ysf_t.idx];
    const int t = fib();
    if (h->mode == 3) { perturb_enter(h, t); return; }
    if (g_hd[t] >= 64) rh_fatal("hooks: calls nested deeper than 64 at %s", h->name);
    hframe *f = &g_hf[t][g_hd[t]++];
    memset(f, 0, sizeof *f);
    f->h = h; f->in = ysf_t; f->ret = G32(f->in.esp); f->frame = g_frame;
    memcpy(f->a, (const void *)(uintptr_t)(f->in.esp + 4), sizeof f->a);
    h->calls++;
    if (h->mode == 2) {
        run_port(f);
        yregs o = f->in;                            /* every register as the caller had it, but the declared result */
        uint32_t *r = reg_slot(&o, h->out);
        *r = (*r & ~h->mask) | (f->r_eax & h->mask);
        if (h->edx_mask) o.edx = f->r_edx;
        for (int i = 0; i < h->st_in; i++) fpu_move(o.fpu, 1);
        if (h->fret) { fpu_move(o.fpu, -1); memcpy(o.fpu + 28, &f->r_st, 10); }
        G32(f->in.esp) = f->ret;
        o.esp = f->in.esp + 4 + h->pops; o.jmp = f->ret;
        ysf_t = o;
        g_hd[t]--;
        return;
    }
    const uint32_t every = h->every ? h->every : 1u << (h->compared / 32 < 24 ? h->compared / 32 : 24);
    f->cmp = !g_busy && h->run && !h->no_shadow && h->calls % every == 0;
    if (f->cmp) {
        if (!rh_snap_anchored() || (rh_snap_dirty() > 1536 && !rh_snap_live())) { if (rh_snap_anchor()) rh_fatal("shadow: no savestate (--headless?)"); }
        f->pre = rh_snap_take_mem();
        if (!f->pre) { f->cmp = 0; skip(h, "no savestate room"); }
        else {
            f->stk_n = stack_hi(f->in.esp) - f->in.esp;
            f->stk = malloc(f->stk_n + 1); memcpy(f->stk, (const void *)(uintptr_t)f->in.esp, f->stk_n);
        }
    }
    patch(h, 0);
    G32(f->in.esp) = A(ysf_post);
    ysf_t = f->in; ysf_t.jmp = h->va;
}

typedef struct { hframe *f; int k, w; long n; char s[640]; } diffctx;
static void on_diff(uint32_t va, uint32_t was, uint32_t now, void *u)
{
    diffctx *d = u; char b[96];
    d->n++;
    if (d->k++ < 6 && d->w < (int)sizeof d->s - 140) d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " [%08x %s] retail %08x port %08x;", va, region(va, b, sizeof b), was, now);
}
static void on_host_diff(const char *name, void *u)
{
    diffctx *d = u;
    d->n++;
    if (d->k++ < 8 && d->w < (int)sizeof d->s - 100) d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, " host state '%s'%s;", name, !strcmp(name, "px_fh") ? " (the D3D call stream)" : "");
}
static void result_diff(hframe *f, const yregs *o, diffctx *d)
{
    const hook_t *h = f->h;
    static const char *const RN[] = { "eax", "ecx", "edx", "ebx", "esi", "edi", "ebp" };
    const uint32_t r = *reg_slot((yregs *)o, h->out);
#define SAY(...) do { d->n++; if (d->w < (int)sizeof d->s - 100) d->w += snprintf(d->s + d->w, sizeof d->s - (size_t)d->w, __VA_ARGS__); } while (0)
    if ((r ^ f->r_eax) & h->mask) SAY(" %s retail %08x port %08x (mask %x);", RN[h->out], r, f->r_eax, h->mask);
    if (h->edx_mask && o->edx != f->r_edx) SAY(" edx retail %08x port %08x;", o->edx, f->r_edx);
    if (h->fret && memcmp(o->fpu + 28, &f->r_st, 10)) SAY(" st0 retail %.20Lg port %.20Lg;", fpu_st(o->fpu, 0), f->r_st);
}
static void compare(hframe *f, const yregs *o)
{
    hook_t *h = f->h;
    const int t = fib();
    if (f->frame != g_frame) { skip(h, "the call spans frames"); return; }
    const int post = rh_snap_take_mem();
    if (!post) { skip(h, "no savestate room"); return; }
    diffctx d = { .f = f };
    const uint32_t s0 = f->in.esp;
    uint8_t *rs = malloc(f->stk_n + 1); memcpy(rs, (void *)(uintptr_t)s0, f->stk_n);
    deadstk ds; dead_save(&ds, s0);
    if (rh_snap_restore_mem(f->pre)) rh_fatal("shadow: restore");
    memcpy((void *)(uintptr_t)s0, f->stk, f->stk_n);
    const uint32_t top = ysf_hook_top;
    g_busy++;
    run_port(f);
    g_busy--;
    if (&g_hf[t][g_hd[t] - 1] != f) rh_fatal("hooks: %s: the port run left calls in flight", h->name);
    ysf_hook_top = top;
    result_diff(f, o, &d);
    rh_snap_diff(post, 0, 0xfffff000u, on_diff, &d);
    rh_snap_host_diff(post, on_host_diff, &d);
    for (uint32_t i = 4 + 4u * h->nstk; i + 4 <= f->stk_n; i += 4)   /* the caller's frames (the arguments are retail's to scribble on) */
        if (memcmp(rs + i, (void *)(uintptr_t)(s0 + i), 4)) {
            uint32_t w; memcpy(&w, rs + i, 4); d.n++;
            if (d.k++ < 6 && d.w < (int)sizeof d.s - 140) d.w += snprintf(d.s + d.w, sizeof d.s - (size_t)d.w, " [caller's stack, entry esp+0x%x] retail %08x port %08x;", i, w, G32(s0 + i));
        }
    h->compared++;
    if (d.n) diverged(f, "%ld differ:%s", d.n, d.s);
    if (rh_snap_restore_mem(post)) rh_fatal("shadow: restore of retail's outcome");
    memcpy((void *)(uintptr_t)s0, rs, f->stk_n); free(rs);
    dead_restore(&ds);
    rh_snap_free(post);
}
void __cdecl ysf_on_leave(void) __asm__("_ysf_on_leave");
void __cdecl ysf_on_leave(void)
{
    yregs o = ysf_t;
    const int t = fib();
    if (!g_hd[t]) rh_fatal("hooks: a return with no call in flight");
    hframe *f = &g_hf[t][g_hd[t] - 1];
    hook_t *h = f->h;
    patch(h, 1);
    if (o.esp != f->in.esp + 4 + h->pops)
        rh_fatal("%s @%08x: retail popped %d argument bytes, the row says %u (ports/%s.json)", h->name, h->va, (int)(o.esp - f->in.esp - 4), h->pops, h->module);
    const int dd = fpu_depth(o.fpu) - fpu_depth(f->in.fpu), want = (int)h->fret - (int)h->st_in;
    if (dd != want) rh_fatal("%s @%08x: retail changes the x87 depth by %+d, the row implies %+d (ports/%s.json: ret st0? an st0 argument?)", h->name, h->va, dd, want, h->module);
    G32(f->in.esp) = f->ret;                        /* the dead slot holds what a direct call leaves there */
    if (f->cmp) { compare(f, &o); rh_snap_free(f->pre); free(f->stk); }
    else if (h->pure && !g_busy && h->run && !h->no_shadow) {
        diffctx d = { .f = f };
        g_busy++; run_port(f); g_busy--;
        h->results++;
        result_diff(f, &o, &d);
        if (d.n) diverged(f, "%s", d.s);
    }
    g_hd[t]--;
    o.jmp = f->ret;
    ysf_t = o;
}

/* ---- gates ---- */
enum { L_NONE = 0xff, L_REG = 0x40, L_ST = 0x60 };              /* a dword's place: 0.. = stack slot, L_REG + n, L_ST: pushed on x87 */
typedef struct {
    const char *name; uint32_t site, owner; int32_t off; uint8_t align, below;   /* ESP before the arguments = base − off; base = the entry ESP, or (it − below) & −align */
    uint32_t to; int8_t to_arg; int16_t to_vt;                   /* the target: a VA, or parameter to_arg (to_vt ≥ 0: its vtable's slot at +to_vt) */
    uint8_t n, nstk, fret; uint8_t loc[32];                      /* the C call's dwords */
    uint8_t nset; struct { uint8_t loc; uint32_t v; } set[4];    /* constants retail passes that the C prototype leaves out */
    uint8_t out;                                                 /* the register its result comes back in */
} ygate;
static const ygate G[];
static long g_gate_n[];
struct { uint32_t r[7], esp, to; uint32_t oeax, oecx, oedx; uint32_t ob[4]; } ysf_go __asm__("_ysf_go");
uint32_t ysf_host[64] __asm__("_ysf_host"); uint32_t ysf_hostn __asm__("_ysf_hostn");
/* every register loaded, retail's ESP, the call; the host's ESP comes back from a side stack (gates nest) */
__asm__(".text\n.globl _ysf_gate_go\n_ysf_gate_go:\n pushal\n movl _ysf_hostn,%eax\n movl %esp,_ysf_host(,%eax,4)\n incl _ysf_hostn\n"
    " movl _ysf_go+28,%esp\n movl _ysf_go,%eax\n movl _ysf_go+4,%ecx\n movl _ysf_go+8,%edx\n movl _ysf_go+12,%ebx\n movl _ysf_go+16,%esi\n"
    " movl _ysf_go+20,%edi\n movl _ysf_go+24,%ebp\n call *_ysf_go+32\n"
    " movl %eax,_ysf_go+36\n movl %ecx,_ysf_go+40\n movl %edx,_ysf_go+44\n movl %ebx,_ysf_go+48\n movl %esi,_ysf_go+52\n movl %edi,_ysf_go+56\n movl %ebp,_ysf_go+60\n"
    " decl _ysf_hostn\n movl _ysf_hostn,%eax\n movl _ysf_host(,%eax,4),%esp\n popal\n ret\n");
void ysf_gate_go(void) __asm__("_ysf_gate_go");
_Static_assert(offsetof(__typeof__(ysf_go), oeax) == 36 && offsetof(__typeof__(ysf_go), ob) == 48, "the asm knows these");

uint64_t __cdecl ysf_gate(uint32_t idx, uint32_t ret, const uint32_t *a) __asm__("_ysf_gate");
long double ysf_gate_st __asm__("_ysf_gate_st");
uint64_t __cdecl ysf_gate(uint32_t idx, uint32_t ret, const uint32_t *a)
{
    const ygate *g = &G[idx];
    const int t = fib();
    if (!g_hd[t]) rh_fatal("gate %s (site %08x): no port function is running", g->name, g->site);
    const hframe *f = &g_hf[t][g_hd[t] - 1];
    uint32_t to = g->to;
    if (g->to_arg >= 0) { to = a[g->to_arg]; if (g->to_vt >= 0) to = G32(G32(to) + (uint32_t)g->to_vt); }
    if (to < 0x400000u || to >= RT_IMG_HI) rh_fatal("gate %s (site %08x): target %08x is not in retail's image", g->name, g->site, to);
    uint32_t here; __asm__ volatile("movl %%esp, %0" : "=r"(here));
    const int on_retail = f->in.esp >= RETAIL_STACK_LO && f->in.esp < RETAIL_STACK_HI;
    uint32_t sp;
    if (on_retail && g->owner == f->h->va && g->site) {
        sp = (g->align ? (f->in.esp - g->below) & ~(uint32_t)(g->align - 1) : f->in.esp) - (uint32_t)g->off; g_exact++;
    } else if (on_retail) { sp = (f->in.esp & ~15u) - 0x40u; g_loose++; }
    else { sp = (here - 0x100u) & ~15u; g_loose++; }             /* a fiber, or port code calling retail's address: right here */
    g_gate_n[idx]++;
    if (on_retail) rh_scrub_gate(sp);
    const uint32_t esp = sp - 4u * g->nstk;
    __typeof__(ysf_go) c; memset(&c, 0, sizeof c);
    int nst = 0; float st[4];
#define PUT(l, v) do { if ((l) == L_NONE) ; else if ((l) >= L_ST) { if (nst < 4) memcpy(&st[nst++], &(v), 4); } else if ((l) >= L_REG) c.r[(l) - L_REG] = (v); else G32(esp + 4u * (l)) = (v); } while (0)
    for (int i = 0; i < g->n; i++) { const uint32_t v = a[i]; PUT(g->loc[i], v); }
    for (int i = 0; i < g->nset; i++) { const uint32_t v = g->set[i].v; PUT(g->set[i].loc, v); }
    c.esp = esp; c.to = to;
    ysf_go = c;
    const uint32_t old = ysf_hook_top;
    if (here >= HOOK_LO && here < HOOK_TOP) ysf_hook_top = (here - 512) & ~15u;
    if (ysf_hostn >= 64) rh_fatal("gates nested deeper than 64");
    RH_GATE_NOTE(to);
    for (int i = nst; i-- > 0; ) __asm__ volatile("flds %0" : : "m"(st[i]));
    ysf_gate_go();
    if (g->fret) { __asm__ volatile("fstpt %0" : "=m"(ysf_gate_st)); }
    ysf_hook_top = old;
    const uint32_t out[] = { ysf_go.oeax, ysf_go.oecx, ysf_go.oedx, ysf_go.ob[0], ysf_go.ob[1], ysf_go.ob[2], ysf_go.ob[3] };
    return (uint64_t)out[2] << 32 | out[g->out];
}
/* a gate's own stub: the port's call lands here. pops: the member's own convention (WINAPI members pop) */
#define YSF_GATE_STUB(i, pops) \
    __asm__(".text\n.globl _ysf_g" #i "\n_ysf_g" #i ":\n leal 4(%esp),%eax\n pushl %eax\n pushl 4(%esp)\n pushl $" #i "\n call _ysf_gate\n addl $12,%esp\n ret $" #pops "\n"); \
    extern char ysf_g##i[] __asm__("_ysf_g" #i)
#define YSF_GATE_STUB_ST(i, pops) \
    __asm__(".text\n.globl _ysf_g" #i "\n_ysf_g" #i ":\n leal 4(%esp),%eax\n pushl %eax\n pushl 4(%esp)\n pushl $" #i "\n call _ysf_gate\n addl $12,%esp\n fldt _ysf_gate_st\n ret $" #pops "\n"); \
    extern char ysf_g##i[] __asm__("_ysf_g" #i)

/* ---- the generated part ---- */
#define Y_ARG(T, at) ({ union { T v; uint32_t u; } x_; memset(&x_, 0, sizeof x_); memcpy(&x_, (at), sizeof(T) > 4 ? sizeof(T) : 4); x_.v; })
#define Y_RET(T, e) do { union { T v; uint32_t u[2]; } x_ = { .u = { 0, 0 } }; x_.v = (e); f->r_eax = x_.u[0]; f->r_edx = x_.u[1]; } while (0)
#define Y_MASK(T) (sizeof(T) == 1 ? 0xffu : sizeof(T) == 2 ? 0xffffu : 0xffffffffu)
#define Y_EDX(T) (sizeof(T) == 8 ? 0xffffffffu : 0u)
#define Y_VA(lv, va) do { _Static_assert(sizeof(lv) == 4, "a bind is one pointer"); const uint32_t v_ = (va); memcpy((void *)&(lv), &v_, 4); } while (0)
#define Y_IAT(lv, name) do { void *p_ = iat_lookup(name); if (!p_) rh_fatal("bind: retail does not import %s", name); Y_VA(lv, A(p_)); } while (0)
#include "port_headers.inc"
/* the C runtime's rows and binds, shared with Ys VI (rh_msvccrt.inc): WinMain and the initializer tables are called at retail's ESP */
static uint32_t gate_call(uint32_t to, uint32_t sp, uint32_t ecx, const uint32_t *a, int n)
{
    uint32_t here; __asm__ volatile("movl %%esp, %0" : "=r"(here));
    rh_scrub_gate(sp);
    const uint32_t esp = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(esp + 4u * (uint32_t)i) = a[i];
    memset(&ysf_go, 0, sizeof ysf_go);
    ysf_go.r[1] = ecx; ysf_go.esp = esp; ysf_go.to = to;
    const uint32_t old = ysf_hook_top;
    if (here >= HOOK_LO && here < HOOK_TOP) ysf_hook_top = (here - 512) & ~15u;
    if (ysf_hostn >= 64) rh_fatal("gates nested deeper than 64");
    RH_GATE_NOTE(to);
    ysf_gate_go();
    ysf_hook_top = old;
    return ysf_go.oeax;
}
#include "rh_msvccrt.inc"
#include "port_gates.inc"     /* the stubs, G[], g_gate_n[] */
#include "port_run.inc"       /* one run function per row */
static hook_t H[] = {
#include "port_rows.inc"
    { 0 }
};
static const int H_N = (int)(sizeof H / sizeof *H) - 1;
static char s_first[sizeof H / sizeof *H][FIRST_N];
static char *first_of(const hook_t *h) { return s_first[h - H]; }
static const yname NAMES[] = {
#include "port_names.inc"
    { 0, 0 }
};
static const int NAMES_N = (int)(sizeof NAMES / sizeof *NAMES) - 1;
#include "port_iat.inc"       /* WINAPI imports behind cdecl members */
/* app_main's catch (rterror.h RT_TRY): its registration where retail's own lies, [ebp - 0xc] of 0x4086c0, and what a throw from below leaves
 * behind (calls in flight, the hook stack's top, the gates' side stack) put back */
static void **rt_slot(void)
{
    if (g_yamain_esp < RETAIL_STACK_LO || g_yamain_esp >= RETAIL_STACK_HI) rh_fatal("rt catch: app_main entered at esp %08x, not on retail's stack", g_yamain_esp);
    return (void **)(uintptr_t)(g_yamain_esp - 0x10u);
}
static void rt_save(uint32_t *s) { s[0] = (uint32_t)g_hd[0]; s[1] = ysf_hook_top; s[2] = ysf_hostn; }
static void rt_restore(const uint32_t *s) { g_hd[0] = (int)s[0]; ysf_hook_top = s[1]; ysf_hostn = s[2]; }
static void rt_caught(int k, const char *text)
{
    rh_log("rt catch: app_main caught a %s (frame %u)\n", k == 1 ? "RuntimeError" : "std::bad_alloc", g_frame);
    if (text) rh_log("rt catch: its text: %.511s\n", text);
}
static void bind_all(void)
{
    g_rt_catch_host = (rt_catch_host){ rt_slot, rt_save, rt_restore, (uint32_t *)(uintptr_t)0x57a474u, rt_caught };   /* __NLG_Destination + 4 */
#include "port_binds.inc"
}

/* ---- installation ---- */
static const struct { uint32_t va; const char *why; } DEAD[] = {
#include "port_dead.inc"
    { 0, 0 }
};
void __cdecl ysf_on_dead(void) __asm__("_ysf_on_dead");
void __cdecl ysf_on_dead(void)
{
    if (ysf_t.esp >= RETAIL_STACK_LO && ysf_t.esp < RETAIL_STACK_HI) rh_scrub_gate(ysf_t.esp);
    ysf_t.jmp = ysf_t.idx;
}
/* mov dword [ysf_t.idx], idx; jmp to */
static void stub16(uint8_t *s, uint32_t idx, const char *to)
{
    s[0] = 0xC7; s[1] = 0x05; *(uint32_t *)(s + 2) = A(&ysf_t.idx); *(uint32_t *)(s + 6) = idx;
    s[10] = 0xE9; *(int32_t *)(s + 11) = (int32_t)(A(to) - A(s + 15));
}
void rh_scrub_before_install(void)
{
    if (!O.scrub_kb) return;
    uint8_t *p = VirtualAlloc(NULL, 16u * (uint32_t)(sizeof DEAD / sizeof *DEAD), MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!p) rh_fatal("dead stack: no code page");
    for (int i = 0; DEAD[i].va; i++, p += 16) {
        stub16(p, DEAD[i].va, ysf_dead);
        const int n = redirect_calls_chain(DEAD[i].va, p);
        if (!n) rh_fatal("dead_stack %08x: no direct call reaches it", DEAD[i].va);
        rh_log("scrub: %08x entered with a zeroed dead stack (%d call sites)\n", DEAD[i].va, n);
    }
}
static int spec_match(const hook_t *h, const char *s)
{
    if (!strcmp(s, "*") || !strcmp(s, h->name)) return 1;
    const size_t n = strlen(s), m = strlen(h->module);
    return n == m + 2 && !strncmp(s, h->module, m) && !strcmp(s + m, ".*");
}
static int g_any;
void rh_hooks_late(void) { if (g_any) bind_all(); }
void rh_hooks_install(void)
{
    if (!O.hooks) { if (O.standalone || O.survey) rh_fatal("Felghana: --standalone / --standalone-survey need a hook spec"); return; }
    char *b = strdup(O.hooks);
    int any = 0;
    for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); if (!c) rh_fatal("bad hook spec %s", t);
        *c = 0; const char *mode = t; char *name = c + 1;
        uint32_t every = 0; char *at = strchr(name, '@'); if (at) { *at = 0; every = strtoul(at + 1, 0, 0); }
        const int m = !strcmp(mode, "shadow") ? 1 : !strcmp(mode, "replace") ? 2 : !strcmp(mode, "off") ? 0 : !strcmp(mode, "perturb") ? 3 : -1;
        if (m < 0) rh_fatal("hook %s: mode %s? (shadow | replace | perturb | off)", name, mode);
        int found = 0;
        for (int i = 0; i < H_N; i++)
            if (spec_match(&H[i], name)) { H[i].mode = m; H[i].every = every; found++; }
        if (!found) rh_fatal("unknown hook %s (%d rows: tools/rhost/ysf/ports)", name, H_N);
        any |= m;
        if (m == 1 && !O.headless) rh_fatal("shadow needs --headless (the savestates hold the fake device)");
    }
    free(b);
    if (!any) return;
    g_any = 1;
    uint8_t *p = VirtualAlloc(NULL, 16u * (uint32_t)(H_N + 1), MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!p) rh_fatal("hooks: no code page");
    int n[4] = { 0 };
#ifndef RH_PRODUCT
    if (O.perturb) rh_pt_install(O.perturb);
#endif
    for (int i = 0; i < H_N; i++) {
        hook_t *h = &H[i];
        if (h->mode == 3 && !(rh_pt_knows(h->va) && perturb_patch(h))) h->mode = 0;
        n[h->mode]++;
        if (!h->mode) continue;
        if (O.standalone && h->mode != 2) rh_fatal("hook %s: --standalone runs no retail code to shadow", h->name);
        uint8_t *s = p; p += 16;
        stub16(s, (uint32_t)i, ysf_enter);
        h->stub = s;
        if (O.standalone) { rh_sa_thunk(h->va, s, h->name); continue; }
        memcpy(h->orig, (void *)(uintptr_t)h->va, 5);
        const uint32_t jt = h->va + 5 + *(const uint32_t *)(uintptr_t)(h->va + 1);   /* retail's own jmp thunk (0x529d60) stays inside its code */
        if ((h->orig[0] == 0xE9 && jt - RT_TEXT_LO >= RT_TEXT_SZ) || h->orig[0] == 0xCC) rh_fatal("hook %s @%08x: another patch sits on the entry (%02x)", h->name, h->va, h->orig[0]);
        patch(h, 1);
        if (O.survey && h->mode == 2) rh_sa_thunk(h->va, s, h->name);
    }
    rh_log("hooks: %d rows, %d shadowed, %d replaced\n", H_N, n[1], n[2]);
    if (O.standalone || O.survey) rh_sa_thunks_done();
}
void rh_hooks_report(void)
{
    for (int i = 0; i < H_N; i++) {
        const hook_t *h = &H[i];
        if (h->mode == 1)
            rh_log("hook-result shadow %s calls=%ld diverge=%ld skipped=%ld compared=%ld results=%ld%s%s%s%s\n", h->name, h->calls, h->diverge, h->skipped, h->compared,
                   h->results, h->no_shadow ? " no-shadow: " : h->skipwhy ? " skip: " : "", h->no_shadow ? h->no_shadow : h->skipwhy ? h->skipwhy : "", h->diverge ? " first: " : "", h->diverge ? first_of(h) : "");
        else if (h->mode == 2) rh_log("hook-result replace %s calls=%ld\n", h->name, h->calls);
    }
    if (g_exact + g_loose) rh_log("hook-note gates: %ld at retail's ESP, %ld loose\n", g_exact, g_loose);
    for (int i = 0; i < G_N; i++) if (g_gate_n[i]) rh_log("hook-gate %s %ld\n", G[i].name, g_gate_n[i]);
    static char l[8000]; int w = 0;
    for (int i = 0; i < 512; i++) if (g_yscript_ran[i] && w < 7900) w += snprintf(l + w, sizeof l - (size_t)w, " %d:%u", i, g_yscript_ran[i]);
    if (w) rh_log("script-ran%s\n", l);                                   /* tools/formats/ysf_script_funcs.py */
}
void rh_hooks_snapreg(void)   /* "hook_…": left alone by the shadow's own savestates (rh_snap_take_mem) */
{
    rh_snap_register("hook_frames", g_hf, sizeof g_hf); rh_snap_register("hook_depth", g_hd, sizeof g_hd);
    rh_snap_register("hook_top", &ysf_hook_top, sizeof ysf_hook_top);
}
