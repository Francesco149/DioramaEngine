/* rh_gshot.inc — the Print Screen screenshot 0x430410 (src/gshot.c): retail's device / back-buffer size and imports (the IAT
 * slots, so rhost's overrides apply: GetDeviceCaps' reference screen, ClientToScreen inside the handler, the mapping's
 * fake handles + per-run name, `config.exe -s` emulated); _sprintf = the CRT port; 0x4c7740 / 0x4c1cf0 / the Image32
 * views: the ports (hooked). */
#include "gshot.h"
#include "crt_stdio.h"
static void gshot_bind(void)
{
#define IAT(T, va) (*(T *const *)(uintptr_t)(va))
    gshot_calls *c = &g_gshot_calls;
    c->sprintf_ = crt_sprintf;
    c->active = IAT(__typeof__(*c->active), 0x52b388u);
    c->get_dc = IAT(__typeof__(*c->get_dc), 0x52b384u);
    c->caps = IAT(__typeof__(*c->caps), 0x52b064u);
    c->release_dc = IAT(__typeof__(*c->release_dc), 0x52b380u);
    c->client_rect = IAT(__typeof__(*c->client_rect), 0x52b354u);
    c->client_to_screen = IAT(__typeof__(*c->client_to_screen), 0x52b35cu);
    c->mapping = IAT(__typeof__(*c->mapping), 0x52b1f4u);
    c->map_view = IAT(__typeof__(*c->map_view), 0x52b1f8u);
    c->unmap = IAT(__typeof__(*c->unmap), 0x52b1fcu);
    c->close = IAT(__typeof__(*c->close), 0x52b240u);
    c->find_window = IAT(__typeof__(*c->find_window), 0x52b304u);
    c->send = IAT(__typeof__(*c->send), 0x52b300u);
    c->create_process = IAT(__typeof__(*c->create_process), 0x52b23cu);
    c->sleep_ex = IAT(__typeof__(*c->sleep_ex), 0x52b20cu);
#undef IAT
    gshot_refs *r = &g_gshot;
    r->device = (IDirect3DDevice9 *const *)(uintptr_t)0x5da320u;
    r->bb_w = (const int32_t *)(uintptr_t)0x5da4e0u; r->bb_h = (const int32_t *)(uintptr_t)0x5da4e4u;
}
static void rep_gshot(hframe *f)
{
    const uint32_t *a = f->a;
    switch (f->h->va) {
    case 0x430410u: f->r_eax = (uint32_t)gshot_capture((HWND)(uintptr_t)a[0]); break;
    case 0x4c2210u: f->r_eax = (uint32_t)img_alloc((rimage *)(uintptr_t)f->ecx, (int32_t)a[0], (int32_t)a[1], (int32_t)a[2]); break;
    default: rh_fatal("rep_gshot: no row %08x", f->h->va);
    }
}
