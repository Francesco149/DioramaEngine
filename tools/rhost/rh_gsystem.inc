/* rh_gsystem.inc — included by rh_hooks.c after rh_gvfs.inc: src/system.c — the system start-up 0x4cfcf0, the OS
 * identification 0x4cf300, the timer period 0x4cf1e0, the CRT handlers 0x4cfc00 (+ the scratch block 0x4cf8f0 / 0x4cf920:
 * rh_gvfs.inc's rows) — entry hooks, on retail's globals. Win32 through retail's IAT (GetVersionExA: rhost's fixed answer);
 * the CRT's _srand / _set_new_handler / 0x4fccfe called directly (no stack of theirs to emulate); the handler handed over
 * is retail's 0x4cfbb0 (a code address the CRT keeps). The CPU detection and the RNG step: the ports, direct. No gates. */
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gsystem_bind(void)
{
    g_system = (system_refs){ (uint32_t *)(uintptr_t)0x5dac1cu, (void **)(uintptr_t)0x5dab8cu, (uint32_t *)(uintptr_t)0x5dab9cu,
                              (void **)(uintptr_t)0x5dab94u, (uint32_t *)(uintptr_t)0x5dab98u, (char *)(uintptr_t)0x5dabb8u,
                              (int32_t *)(uintptr_t)0x5e6b28u, (uint32_t *)(uintptr_t)0x5e6b20u, (uint32_t *)(uintptr_t)0x5dab80u,
                              (uint32_t *)(uintptr_t)0x5dab88u,
                              (uint32_t *)(uintptr_t)0x5dab84u, (const uint8_t *)(uintptr_t)0x5dac20u };
    system_calls *c = &g_system_calls;
    c->ver = IAT(__typeof__(*c->ver), 0x52b2a0u);
    c->tm_caps = IAT(__typeof__(*c->tm_caps), 0x52b3b0u);
    c->tm_begin = IAT(__typeof__(*c->tm_begin), 0x52b3acu);
    c->srand = (void (*)(uint32_t))(uintptr_t)0x4fb12bu;
    c->nh_set = (void *(*)(void *))(uintptr_t)0x4fcd52u;
    c->nh_fn = (void *)(uintptr_t)0x4cfbb0u;
    c->nh_mode = (int32_t (*)(int32_t))(uintptr_t)0x4fccfeu;
    c->disk_cwd = c->disk_exe = IAT(__typeof__(*c->disk_cwd), 0x52b0dcu);
    c->module = IAT(__typeof__(*c->module), 0x52b270u);
    c->drive = IAT(__typeof__(*c->drive), 0x52b0d8u);
    c->valloc = IAT(__typeof__(*c->valloc), 0x52b0d4u);
}
#undef IAT
static long g_gsyh[4];
static void rep_gsystem(hframe *f)
{
    switch (f->h->va) {
    case 0x4cfcf0u: g_gsyh[0]++; system_startup(f->a[0]); f->r_eax = A(*g_system.scratch); break;   /* EAX: junk, unread */
    case 0x4cf300u: g_gsyh[1]++; os_identify(); f->r_eax = (uint32_t)strlen(g_system.os_name); break;
    case 0x4cf1e0u: g_gsyh[2]++; time_init_period(); break;
    case 0x4cfc00u: g_gsyh[3]++; sys_handlers(); break;
    default: rh_fatal("rep_gsystem: no port for %08x", f->h->va);
    }
}
static void gsystem_note(void)
{
    if (g_gsyh[0] | g_gsyh[1] | g_gsyh[2] | g_gsyh[3])
        rh_log("hook-note gsystem: startup %ld os %ld period %ld handlers %ld (os index %u)\n", g_gsyh[0], g_gsyh[1], g_gsyh[2], g_gsyh[3],
               *g_system.os_index);
}
