/* ysf/geom.h — Felghana: what the buffers' stretch of the exe has beyond the shared files (rstate.c, d3dbuf.c, gmath.c).
 * Not ported, as in Ys VI (0x4e2db0..0x4e2e80): the SSE root pair 0x51f610 / 0x51f630 and its two dispatchers 0x51f6a0 /
 * 0x51f6d0 — nothing calls them, their pointers 0x57c708 / 0x57c70c are read by nobody else. */
#pragma once
#include <stdint.h>
#include "rflush.h"

void drawrec_mesh_put(drawrec_mesh *r, rmesh_ctx *ctx, rmodel *model, rmaterial *mat, const rsubmesh *sub, const D3DMATRIX *world,
                      uint32_t flags);                      /* YSF_00521810 */
