/* rh_gfile.inc — included by rh_hooks.c after rh_gxx21.inc: src/gfile.c, retail's File class (0x401170 / 0x401190,
 * 0x4c1840..0x4c1da0, 0x4c7740). Every Win32 call through retail's IAT slot (rhost's overrides: the hermetic files); the
 * ported helpers direct; the completion routine bound to retail's 0x4c1a80 (the APC address retail queues: its entry hook
 * runs the port). One gate: the vector deleting destructor's operator delete (0x4011a0 → 0x4f5f4d, depth 8 below 0x401190's
 * entry; context GC_GF_VDTOR). Replace rows, all with entry hooks: the gates into retail's File class elsewhere
 * (rh_gsave.inc, rh_gdata.inc, rh_ginifile.inc, rh_gaudio.inc, rh_gcache.inc, rh_gwnddemo.inc, rh_gtables.inc) call the
 * VAs at their emulated frames and land on these (no context needed below them). */
#include "gfile.h"
static long g_gf[20];
/* 0x4011a0 → 0x4f5f4d operator delete (cdecl, 1): 0x401190's entry − 8 (push esi; the argument) */
static void b_gf_delete(void *p)
{
    if (!g_gc_n || g_gc_kind[g_gc_n - 1] != GC_GF_VDTOR) rh_fatal("gates: File's operator delete outside 0x401190");
    g_gf[18]++;
    const uint32_t a[1] = { A(p) };
    gate_call(0x4f5f4du, g_gc_esp[g_gc_n - 1] - 8u + 4u, 0, a, 1);
}
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
static void gfile_bind(void)
{
    gfile_calls *c = &g_gfile_calls;
    g_gfile = (gfile_refs){ (const void *)(uintptr_t)0x52bdc0u, (const uint32_t *)(uintptr_t)0x5dac1cu, (uint32_t *)(uintptr_t)0x5b9560u,
                            (LPOVERLAPPED_COMPLETION_ROUTINE)(uintptr_t)0x4c1a80u };
    c->yd_sleep = c->rd_wait = c->wr_wait = IAT(__typeof__(*c->yd_sleep), 0x52b20cu);
    c->cr_open = c->cr_open2 = c->or_open = c->ow_open = c->ex_open = IAT(__typeof__(*c->cr_open), 0x52b224u);
    c->or_size = c->sk_size = c->gs_size = IAT(__typeof__(*c->or_size), 0x52b07cu);
    c->cl_close = c->ex_close = c->dt_close = IAT(__typeof__(*c->cl_close), 0x52b240u);
    c->gp_seek = c->sk_seek = IAT(__typeof__(*c->gp_seek), 0x52b080u);
    c->rd_readex = IAT(__typeof__(*c->rd_readex), 0x52b088u);
    c->rd_read = IAT(__typeof__(*c->rd_read), 0x52b084u);
    c->wr_writeex = IAT(__typeof__(*c->wr_writeex), 0x52b090u);
    c->wr_write = IAT(__typeof__(*c->wr_write), 0x52b08cu);
    c->fl_flush = IAT(__typeof__(*c->fl_flush), 0x52b094u);
    c->wt_time = IAT(__typeof__(*c->wt_time), 0x52b0a0u);
    c->wt_local = IAT(__typeof__(*c->wt_local), 0x52b09cu);
    c->wt_sys = IAT(__typeof__(*c->wt_sys), 0x52b098u);
    c->md_attr = IAT(__typeof__(*c->md_attr), 0x52b0acu);
    c->md_mkdir = IAT(__typeof__(*c->md_mkdir), 0x52b0b0u);
    c->vd_delete = b_gf_delete;
}
#undef IAT
/* ---- the hook rows: rh_hooks.c's H_GF_* (pops = retn bytes; replace, entry hooks; File's methods thiscall, ECX the
 * object; 0x4c1a80 stdcall, the kernel's APC; 0x4c1840 / 0x4c1cf0 / 0x4c7740 cdecl) ---- */
static void rep_gfile(hframe *f)
{
    gfile *o = (gfile *)(uintptr_t)f->ecx;
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x401190u: g_gf[0]++; gc_push(GC_GF_VDTOR, f->esp); f->r_eax = A(file_vdtor(o, a[0])); gc_pop(); break;
    case 0x401170u: g_gf[1]++; f->r_eax = A(file_ctor(o)); break;
    case 0x4c1840u: g_gf[2]++; f->r_eax = io_yield(a[0]); break;
    case 0x4c1870u: g_gf[3]++; f->r_eax = (uint32_t)file_create(o, (const char *)(uintptr_t)a[0], a[1]); break;
    case 0x4c18f0u: g_gf[4]++; f->r_eax = (uint32_t)file_open_read(o, (const char *)(uintptr_t)a[0], a[1]); break;
    case 0x4c1960u: g_gf[5]++; f->r_eax = (uint32_t)file_open_write(o, (const char *)(uintptr_t)a[0], a[1]); break;
    case 0x4c19b0u: g_gf[6]++; f->r_eax = file_close(o); break;
    case 0x4c19e0u: g_gf[7]++; f->r_eax = file_tell(o); break;
    case 0x4c1a00u: g_gf[8]++; f->r_eax = (uint32_t)file_seek(o, (int32_t)a[0], a[1]); break;
    case 0x4c1a80u: g_gf[9]++; file_done(a[0], a[1], (LPOVERLAPPED)(uintptr_t)a[2]); break;
    case 0x4c1aa0u: g_gf[10]++; f->r_eax = (uint32_t)file_read(o, (void *)(uintptr_t)a[0], a[1], (uint32_t *)(uintptr_t)a[2]); break;
    case 0x4c1ba0u: g_gf[11]++; f->r_eax = (uint32_t)file_write(o, (const void *)(uintptr_t)a[0], a[1], (uint32_t *)(uintptr_t)a[2]); break;
    case 0x4c1c90u: g_gf[12]++; f->r_eax = (uint32_t)file_flush(o); break;
    case 0x4c1cc0u: g_gf[13]++; f->r_eax = file_size(o); break;
    case 0x4c1cf0u: g_gf[14]++; f->r_eax = (f->r_eax & ~0xffu) | gfile_exists((const char *)(uintptr_t)a[0], a[1]); break;
    case 0x4c1d30u: g_gf[15]++; f->r_eax = (f->r_eax & ~0xffu) | file_mtime(o, (SYSTEMTIME *)(uintptr_t)a[0]); break;
    case 0x4c1da0u: g_gf[16]++; f->r_eax = file_dtor(o); break;
    case 0x4c7740u: g_gf[17]++; f->r_eax = path_mkdirs((const char *)(uintptr_t)a[0], (uint8_t)a[1]); break;
    default: rh_fatal("rep_gfile: no port for %08x", f->h->va);
    }
}
static void gfile_note(void)
{
    long any = 0;
    for (int i = 0; i < 20; i++) any |= g_gf[i];
    if (any)
        rh_log("hook-note gfile: vdtor %ld ctor %ld yield %ld create %ld open %ld open-w %ld close %ld tell %ld seek %ld done %ld read %ld "
               "write %ld flush %ld size %ld exists %ld mtime %ld dtor %ld mkdirs %ld; gates delete %ld\n", g_gf[0], g_gf[1], g_gf[2],
               g_gf[3], g_gf[4], g_gf[5], g_gf[6], g_gf[7], g_gf[8], g_gf[9], g_gf[10], g_gf[11], g_gf[12], g_gf[13], g_gf[14], g_gf[15],
               g_gf[16], g_gf[17], g_gf[18]);
}
