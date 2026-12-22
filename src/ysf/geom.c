/* ysf/geom.c — see ysf/geom.h */
#include "ysf/geom.h"

/* YSF_00521810 (EAX the record, ECX the context, the rest on the stack): a submesh's draw record behind its keys */
void drawrec_mesh_put(drawrec_mesh *r, rmesh_ctx *ctx, rmodel *model, rmaterial *mat, const rsubmesh *sub, const D3DMATRIX *world,
                      uint32_t flags)
{
    r->ctx = ctx;
    r->model = model;
    r->mat = mat;
    r->sub = sub;
    r->world = world;
    r->h.flags = (uint8_t)flags;
}
