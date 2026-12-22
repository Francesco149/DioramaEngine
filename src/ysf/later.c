/* ysf/later.c — pointers to retail blocks whose own files are not in Felghana's build yet (the registry binds them). Whoever brings
 * the file named in a line into a module takes that line out. */
#include "rflush.h"
#include "rmesh.h"
#include "rsprite.h"
#include "rview.h"

rbatch *g_rbatch;                 /* rflush.c */
rquads *g_rquads;                 /* rflush.c */
rmatfx *g_rmatfx;                 /* rmesh.c */
rscreen *g_rscreen;               /* rsprite.c */
uint8_t *g_rscreen_on;            /* rsprite.c */
rview *g_view;                    /* rview.c */
rview_lens *g_lens;               /* rview.c */
