/* rh_tramp.inc — the hook table's types, the stack-neutral trampoline and the plain retail call gate of Ys VI's glue
 * (rh_hooks.c, whose head explains all three; it defines the table `H[]`). Felghana's core is its own: tools/rhost/ysf/hooks.c. */
typedef struct hframe hframe;
typedef struct {
    const char *name; uint32_t va;
    uint8_t pops;                        /* bytes the retail function pops on return (thiscall/stdcall args) */
    void (*pre)(hframe *);               /* shadow: before retail runs (snapshots) */
    void (*post)(hframe *);              /* shadow: after — the port on the pre-state, compare */
    void (*rep)(hframe *);               /* replace: the port instead of retail (NULL: shadow only) */
    uint8_t fret;                        /* returns a double in st0 (rows: `.fret = 1`) */
    uint8_t entry;                       /* reached through pointers (a render task): replace also jmps from the entry */
    uint8_t tail;                        /* reached by tail calls (`jmp va`): those redirected too (shadow and replace) */
    int mode;                            /* 0 off, 1 shadow, 2 replace */
    uint32_t every;
    long calls, compared, diverge, skipped; char first[256];
    uint32_t body;                       /* perturb: where retail's body goes on (a copy of the patched entry bytes) */
} hook_t;
struct hframe {
    hook_t *h;
    uint32_t esp, ret;                   /* ESP at entry (→ the return address), the return address */
    uint32_t eax, ecx, edx;              /* registers at entry (thiscall: ecx = this) */
    uint32_t a[16];                      /* stack arguments at entry (callees may overwrite their own) */
    uint32_t r_eax, r_edx;               /* the results */
    double r_st0;                        /* … and st0 (fret hooks) */
    int cmp;                             /* this call is compared */
    void *buf; size_t n; uint32_t aux[8];   /* per-hook scratch (pre → post) */
};

static hook_t H[];

static void diverged(hook_t *h, const char *fmt, ...)
{
    h->diverge++;
    if (h->diverge == 1) {
        va_list ap; va_start(ap, fmt); vsnprintf(h->first, sizeof h->first, fmt, ap); va_end(ap);
        rh_log("DIVERGE %s frame %u: %s\n", h->name, g_frame, h->first);
    }
}

/* ---- the trampoline ---- */
#define HOOK_TOP 0x587f0000u             /* the hook stack grows down from here (>= 0x58710000 is free) */
#define HOOK_LO  0x58700000u             /* its floor (rh_scrub.c SYS_TOP) */
#define RETAIL_STACK_LO 0x58800000u      /* retail's own stack [0x58800000, 0x59000000) (rh_scrub.c) */
#define A(x) ((uint32_t)(uintptr_t)(x))
static hframe g_hf[64]; static int g_hd;
static volatile uint32_t g_hook_top = HOOK_TOP;   /* where a hook entered from retail's stack switches to: lowered
                                                   while a port function on the hook stack calls into retail */
static volatile uint32_t g_e_idx, g_e_eax, g_e_ecx, g_e_edx, g_e_esp, g_e_pops, g_p_eax, g_p_ecx, g_p_edx, g_p_esp, g_jmp, g_r_ret;
static volatile uint32_t g_post_sel;      /* the post stub retail returns to: g_post, or g_post_fp (fret) */
static volatile uint8_t g_e_fret, g_l_fret; /* the replaced / the returning hook loads st0 */
static volatile double g_p_st0;
static volatile uint32_t g_e_ebx, g_e_esi, g_e_edi, g_e_ebp;   /* perturb runs only */
#define TCODE_SZ 0x40000u
static uint8_t *g_tcode, *g_tcode_lo, *g_common, *g_post, *g_post_fp;

/* mode 3 (`perturb:`): retail's body runs, unhooked; first, at a few entries, the attempts of rh_perturb.c */
static void pt_port(void *ctx, uint32_t out[2], double *st0)
{
    hframe *f = ctx;
    f->r_eax = out[0]; f->r_edx = f->edx;
    memcpy(f->a, (const void *)(uintptr_t)(f->esp + 4), sizeof f->a);   /* (an attempt may have changed them) */
    f->h->rep(f);
    out[0] = f->r_eax; out[1] = f->r_edx; *st0 = f->r_st0;
}
static uint32_t __attribute__((noinline)) hook_perturb(hook_t *h)
{
    if (rh_pt_wants(h->va, g_e_esp) && g_hd < 63) {
        hframe *f = &g_hf[g_hd++];
        memset(f, 0, sizeof *f);
        f->h = h; f->esp = g_e_esp; f->ret = G32(g_e_esp); f->eax = g_e_eax; f->ecx = g_e_ecx; f->edx = g_e_edx;
        memcpy(f->a, (const void *)(uintptr_t)(g_e_esp + 4), sizeof f->a);
        rh_pt_call c = { h->name, h->va, h->body, { g_e_eax, g_e_ecx, g_e_edx, g_e_ebx, g_e_esi, g_e_edi, g_e_ebp }, g_e_esp, h->pops, h->fret,
                         0, 0, 0, 0, 0, NULL, pt_port, f, &g_hook_top };
        rh_pt_call_hook(&c);
        g_hd--;
    }
    g_post_sel = G32(g_e_esp);           /* the return slot keeps what it holds */
    g_jmp = h->body;
    return 0;
}
static uint32_t __cdecl __attribute__((used)) hook_enter(void)
{
    hook_t *h = &H[g_e_idx];
    if (h->mode == 3) return hook_perturb(h);
    if (g_hd >= 64) rh_fatal("hooks: nesting deeper than 64");
    hframe *f = &g_hf[g_hd++];
    memset(f, 0, sizeof *f);
    f->h = h; f->esp = g_e_esp; f->ret = G32(g_e_esp);
    f->eax = g_e_eax; f->ecx = g_e_ecx; f->edx = g_e_edx;
    memcpy(f->a, (const void *)(uintptr_t)(g_e_esp + 4), sizeof f->a);
    h->calls++;
    if (h->mode == 2) {
        /* ECX / EDX come back as the caller passed them unless the port returns EDX: retail's callers (LTCG)
         * keep values in them across leaves that never touch them (0x41172b: EDX across 0x4107e0) */
        f->r_edx = f->edx;
        h->rep(f);   /* may call retail code that enters other hooks (nested: they reuse the g_e_ / g_p_ slots) */
        g_p_eax = f->r_eax; g_p_edx = f->r_edx; g_e_pops = h->pops; g_e_esp = f->esp; g_e_ecx = f->ecx;
        g_p_st0 = f->r_st0; g_e_fret = h->fret;
        g_hd--;
        return 1;
    }
    f->cmp = h->every <= 1 || h->calls % h->every == 0;
    if (f->cmp && h->pre) h->pre(f);
    g_post_sel = A(h->fret ? g_post_fp : g_post);
    g_jmp = h->va;
    return 0;
}
static uint32_t __cdecl __attribute__((used)) hook_leave(void)
{
    hframe *f = &g_hf[--g_hd];
    uint32_t peax = g_p_eax, pecx = g_p_ecx, pedx = g_p_edx, pesp = g_p_esp;
    double pst0 = g_p_st0;
    f->r_eax = peax; f->r_edx = pedx; f->r_st0 = pst0;
    G32(f->esp) = f->ret;                /* the dead slot holds what a direct call leaves there */
    if (f->cmp) f->h->post(f);           /* a port run may enter other hooks: put this frame's slots back */
    free(f->buf); f->buf = NULL;
    g_p_eax = peax; g_p_ecx = pecx; g_p_edx = pedx; g_p_esp = pesp; g_p_st0 = pst0;
    g_l_fret = f->h->fret;
    return f->ret;
}
static uint8_t *e8(uint8_t *p, uint8_t b) { *p = b; return p + 1; }
static uint8_t *e32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return p + 4; }
#define REL(p, t) e32(p, A(t) - (A(p) + 4))
static void build_common(void)
{
    /* one 32-byte entry stub per hook (20 bytes, 16-aligned): 64 KB held 2,040 (2026-11-29: the 2,043rd ran past the page
     * into whatever the OS had mapped next, a crash or a silent overwrite by run) — room for 8 K now, and a check */
    uint8_t *p = g_tcode = g_tcode_lo = VirtualAlloc(NULL, TCODE_SZ, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    if (!p) rh_fatal("hooks: no code page");
    g_common = p;                                                           /* entry: eax, idx saved by the stub */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov [e_ecx],ecx */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_e_edx));                     /* mov [e_edx],edx */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_e_esp));                     /* mov [e_esp],esp */
    if (rh_pt_on) {                                                         /* mov [..],ebx / esi / edi / ebp */
        p = e32(e8(e8(p, 0x89), 0x1D), A(&g_e_ebx)); p = e32(e8(e8(p, 0x89), 0x35), A(&g_e_esi));
        p = e32(e8(e8(p, 0x89), 0x3D), A(&g_e_edi)); p = e32(e8(e8(p, 0x89), 0x2D), A(&g_e_ebp));
    }
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, RETAIL_STACK_LO);                 /* cmp esp,RETAIL_STACK_LO */
    p = e8(e8(p, 0x72), 0x06);                                              /* jb +6 (nested: stay) */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_hook_top));                  /* mov esp,[g_hook_top] */
    p = e8(p, 0xE8); p = REL(p, hook_enter);                                /* call hook_enter */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_e_esp));                     /* mov esp,[e_esp] */
    p = e8(e8(p, 0x85), 0xC0);                                              /* test eax,eax */
    p = e8(p, 0x75); uint8_t *jrep = p++;                                   /* jnz replaced */
    p = e8(p, 0xA1); p = e32(p, A(&g_post_sel));                            /* mov eax,[post_sel] */
    p = e8(e8(e8(p, 0x89), 0x04), 0x24);                                    /* mov [esp],eax */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_e_edx));                     /* mov edx,[e_edx] */
    p = e8(p, 0xA1); p = e32(p, A(&g_e_eax));                               /* mov eax,[e_eax] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    *jrep = (uint8_t)(p - (jrep + 1));                                      /* replaced: */
    p = e8(e8(e8(p, 0x8B), 0x0C), 0x24);                                    /* mov ecx,[esp] (the caller's ret) */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_r_ret));                     /* mov [r_ret],ecx */
    p = e8(e8(p, 0x03), 0x25); p = e32(p, A(&g_e_pops));                    /* add esp,[e_pops] */
    p = e8(e8(e8(p, 0x83), 0xC4), 0x04);                                    /* add esp,4 */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_e_ecx));                     /* mov ecx,[e_ecx] (the caller's) */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_e_fret)); p = e8(p, 0);      /* cmp byte [e_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_r_ret));                     /* jmp [r_ret] */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post_fp = p;                                                          /* post, fret: pop retail's st0 first */
    p = e8(e8(p, 0xDD), 0x1D); p = e32(p, A(&g_p_st0));                     /* fstp qword [p_st0] */
    p = e8(e8(p, 0xEB), 0x08);                                              /* jmp post (the next 16-byte slot) */
    p = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    g_post = p;                                                             /* post: retail returned */
    p = e8(p, 0xA3); p = e32(p, A(&g_p_eax));                               /* mov [p_eax],eax */
    p = e8(e8(p, 0x89), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov [p_ecx],ecx (retail's callers (LTCG) may */
    p = e8(e8(p, 0x89), 0x15); p = e32(p, A(&g_p_edx));                     /*  keep ECX across a leaf: 0x401120 / 0x4010e0) */
    p = e8(e8(p, 0x89), 0x25); p = e32(p, A(&g_p_esp));                     /* mov [p_esp],esp */
    p = e8(e8(p, 0x81), 0xFC); p = e32(p, RETAIL_STACK_LO);                 /* cmp esp,RETAIL_STACK_LO */
    p = e8(e8(p, 0x72), 0x06);                                              /* jb +6 (nested: stay) */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_hook_top));                  /* mov esp,[g_hook_top] */
    p = e8(p, 0xE8); p = REL(p, hook_leave);                                /* call hook_leave → eax = ret */
    p = e8(e8(p, 0x8B), 0x25); p = e32(p, A(&g_p_esp));                     /* mov esp,[p_esp] */
    p = e8(p, 0xA3); p = e32(p, A(&g_jmp));                                 /* mov [g_jmp],eax */
    p = e8(p, 0xA1); p = e32(p, A(&g_p_eax));                               /* mov eax,[p_eax] */
    p = e8(e8(p, 0x8B), 0x0D); p = e32(p, A(&g_p_ecx));                     /* mov ecx,[p_ecx] */
    p = e8(e8(p, 0x8B), 0x15); p = e32(p, A(&g_p_edx));                     /* mov edx,[p_edx] */
    p = e8(e8(p, 0x80), 0x3D); p = e32(p, A(&g_l_fret)); p = e8(p, 0);      /* cmp byte [l_fret],0 */
    p = e8(e8(p, 0x74), 0x06);                                              /* je +6 */
    p = e8(e8(p, 0xDD), 0x05); p = e32(p, A(&g_p_st0));                     /* fld qword [p_st0] */
    p = e8(e8(p, 0xFF), 0x25); p = e32(p, A(&g_jmp));                       /* jmp [g_jmp] */
    if (g_post - g_post_fp != 16) rh_fatal("hooks: post stub layout");
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
}
static void *entry_stub(int idx)
{
    uint8_t *s = g_tcode, *p = s;
    if (s + 32 > g_tcode_lo + TCODE_SZ) rh_fatal("hooks: the entry stubs' code page (%u KB) is full at hook %d", TCODE_SZ >> 10, idx);
    p = e8(p, 0xA3); p = e32(p, A(&g_e_eax));                               /* mov [e_eax],eax */
    p = e8(e8(p, 0xC7), 0x05); p = e32(p, A(&g_e_idx)); p = e32(p, (uint32_t)idx);   /* mov dword [e_idx],idx */
    p = e8(p, 0xE9); p = REL(p, g_common);                                  /* jmp common */
    g_tcode = (uint8_t *)(((uintptr_t)p + 15) & ~(uintptr_t)15);
    return s;
}

/* perturb: every way in (calls, tail calls, pointers) through a jmp at the entry; the bytes it covers run from a copy */
static int perturb_patch(hook_t *h, void *stub)
{
    static uint8_t *c; static uint32_t left;
    const int st = rh_pt_steal(h->va), n = st & 255;
    uint8_t *q = (uint8_t *)(uintptr_t)h->va, sum = 0;
    for (int i = 0; i < n; i++) sum = (uint8_t)(sum * 31 + q[i]);
    h->body = h->va;
    if (n < 5 || sum != st >> 8) return redirect_calls_chain(h->va, stub);   /* not coverable that way, or patched by another layer */
    if (left < 32) { c = VirtualAlloc(NULL, 0x10000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE); left = 0x10000; if (!c) rh_fatal("perturb: no code page"); }
    memcpy(c, q, (size_t)n); c[n] = 0xE9; *(int32_t *)(c + n + 1) = (int32_t)(h->va + (uint32_t)n - (A(c) + (uint32_t)n + 5));
    h->body = A(c); c += 32; left -= 32;
    q[0] = 0xE9; *(int32_t *)(q + 1) = (int32_t)(A(stub) - (h->va + 5));
    return 1;
}

static uint32_t __attribute__((noinline)) gate_call(uint32_t fn, uint32_t sp, uint32_t ecx, const uint32_t *a, int n)
{
    uint32_t here, old = g_hook_top, r;
    __asm__ volatile("mov %%esp, %0" : "=r"(here));
    RH_GATE_NOTE(fn);
    /* a context entered off retail's stack (the window procedure under user32, its reset's callees: GC_GD_RESET → 0x430270 →
     * a boss's re-hook): the emulated ESP is a hook-stack address among the port's live frames — run below them */
    if (sp < RETAIL_STACK_LO && sp >= HOOK_LO && here >= HOOK_LO && here < RETAIL_STACK_LO && sp > here - 0x1000u)
        sp = ((here - 0x1000u) & ~15u) + 4u * (uint32_t)n;
    rh_scrub_gate(sp);                          /* zero retail's dead stack below the call */
    uint32_t top = sp - 4u * (uint32_t)n;
    for (int i = 0; i < n; i++) G32(top + 4u * (uint32_t)i) = a[i];
    g_hook_top = (here - 512) & ~15u;
    __asm__ volatile(
        "mov %%esp, %%esi\n\t"
        "mov %[top], %%esp\n\t"
        "call *%[fn]\n\t"
        "mov %%esi, %%esp\n\t"
        : "=a"(r), "+c"(ecx) : [top] "r"(top), [fn] "r"(fn) : "esi", "edx", "memory", "cc");
    g_hook_top = old;
    return r;
}
