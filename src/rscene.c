/* rscene.c — the renderer's scene state. See rscene.h. */
#include "rscene.h"

static rscene s_scene;
static rspecial s_rspecial;
rscene *g_scene = &s_scene;
rspecial *g_rspecial = &s_rspecial;
