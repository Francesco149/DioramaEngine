/* rh_hooks_ysf.c — Felghana's hook glue: a stand-in. The table is empty until the generated glue comes (docs/plans/felghana.md F1:
 * tools/rhost/ysf/ports); the trampoline, the call gate and the savestate registration are the shared ones (rh_tramp.inc), ready
 * for rows: { name, va, pops, pre, post, rep, .fret, .entry, .tail } as in rh_hooks.c. */
#include "rhost.h"
#include "rh_tramp.inc"

#define H_N ((int)(sizeof H / sizeof *H) - 1)
static hook_t H[] = {
    { 0 }   /* end */
};

void rh_hooks_install(void)
{
    if (!O.hooks) { if (O.standalone || O.survey) rh_fatal("Felghana has no port yet: --standalone / --standalone-survey need a hook spec"); return; }
    build_common();
    char *b = strdup(O.hooks);
    for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
        char *c = strchr(t, ':'); if (!c) rh_fatal("bad hook spec %s", t);
        *c = 0; const char *mode = t; char *name = c + 1;
        uint32_t every = 1; char *at = strchr(name, '@'); if (at) { *at = 0; every = strtoul(at + 1, 0, 0); }
        int found = 0;
        for (int i = 0; i < H_N; i++) {
            hook_t *h = &H[i];
            if (strcmp(h->name, name)) continue;
            found++;
            h->mode = !strcmp(mode, "shadow") ? 1 : !strcmp(mode, "replace") ? 2 : 0;
            if (!h->mode) rh_fatal("hook %s: mode %s? (shadow | replace)", name, mode);
            if (h->mode == 2 && !h->rep) rh_fatal("hook %s: differential only (no replace mode)", name);
            if (h->mode == 1 && !h->post) rh_fatal("hook %s: replace only", name);
            h->every = every;
            void *stub = entry_stub(i);
            if (O.standalone) { if (h->mode != 2) rh_fatal("hook %s: --standalone runs no retail code to shadow", name); rh_sa_thunk(h->va, stub, h->name); continue; }
            int n = redirect_calls_chain(h->va, stub);
            if (h->tail) n += redirect_jumps(h->va, stub);
            if (h->entry && h->mode == 2) {
                uint8_t *q = (uint8_t *)(uintptr_t)h->va;
                q[0] = 0xE9;
                *(int32_t *)(q + 1) = (int32_t)((uint32_t)(uintptr_t)stub - (h->va + 5));
            }
            if (O.survey && h->mode == 2) rh_sa_thunk(h->va, stub, h->name);
            rh_log("hook %s:%s @%08x every=%u: %d call sites%s\n", mode, name, h->va, every, n, h->entry && h->mode == 2 ? " + the entry" : "");
            if (!n && !(h->entry && h->mode == 2)) rh_fatal("hook %s: no direct call sites", name);
        }
        if (!found) rh_fatal("unknown hook %s (Felghana's table: %d rows)", name, H_N);
    }
    free(b);
    if (O.standalone || O.survey) rh_sa_thunks_done();
}
void rh_hooks_report(void)
{
    for (int i = 0; i < H_N; i++) {
        const hook_t *h = &H[i];
        if (h->mode == 1)
            rh_log("hook-result shadow %s calls=%ld diverge=%ld skipped=%ld compared=%ld%s%s\n", h->name, h->calls, h->diverge,
                   h->skipped, h->compared, h->diverge ? " first: " : "", h->diverge ? h->first : "");
        else if (h->mode) rh_log("hook-result replace %s calls=%ld\n", h->name, h->calls);
    }
}
void rh_hooks_snapreg(void)
{
    rh_snap_register("hook_frames", g_hf, sizeof g_hf); rh_snap_register("hook_depth", &g_hd, sizeof g_hd);
    rh_snap_register("hook_top", (void *)&g_hook_top, sizeof g_hook_top);
}
