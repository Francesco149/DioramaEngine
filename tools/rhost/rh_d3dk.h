/* rh_d3dk.h — the Direct3D 9 interface kinds shared by the proxies (rh_d3dpx.c) and the headless fakes (rh_dev.c);
 * order = rh_d3dtab.h's (gen_d3dtab.py IFACES). */
#pragma once
enum { K_DEV, K_SWAP, K_TEX, K_CUBE, K_VOLTEX, K_SURF, K_VOL, K_VB, K_IB, K_SB, K_DECL, K_VS, K_PS, K_QUERY, K_D3D, K_N };
static const char *const KNAME[K_N] __attribute__((unused)) = { "device", "swapchain", "texture", "cubetex", "voltex", "surface", "volume",
                                                                "vb", "ib", "stateblock", "vdecl", "vs", "ps", "query", "d3d" };
static const int KSLOTS[K_N] __attribute__((unused)) = { 119, 10, 22, 22, 22, 17, 11, 14, 14, 6, 5, 5, 5, 8, 17 };
