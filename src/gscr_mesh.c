/* gscr_mesh.c — the event scripts' mesh handlers. See gscr_mesh.h. x87: each retail `fstp dword` forced (xf32); compares
 * decoded as retail branches (NaN noted). */
#include "gscr_mesh.h"
#include <string.h>
#include "gobj.h"
#include "gscr_xx.h"
#include "gupdate.h"
#include "gxx.h"

static inline float xf32(long double x) { volatile float v = (float)x; return v; }

/* FUN_00495b50 (stdcall): the mesh dead (state bit 1), its volume's live bit off */
void scr_mesh_kill(const char *name)
{
    gobj *m = (gobj *)(void *)mesh_find(name);
    if (!m) return;
    m->state |= 2;
    m->flags &= ~0x80u;
}

/* FUN_00495bb0 (stdcall): the alpha faded to `to` over frames (the rate 1 / frames, a float; 0: 1) */
void scr_mesh_fade(const char *name, float to, int32_t frames)
{
    gxx_mesh *m = mesh_find(name);
    if (!m) return;
    const float r = frames ? xf32(1.0L / (long double)frames) : 1.0f;
    GMESH_F(m, GMESH_ALPHA_TO) = to;
    GMESH_F(m, GMESH_ALPHA_RATE) = r;
}

/* FUN_00495c00 (stdcall): the alpha set */
void scr_mesh_alpha(const char *name, float a)
{
    gxx_mesh *m = mesh_find(name);
    if (m) GMESH_F(m, GMESH_ALPHA) = a;
}

/* FUN_00495cb0 (stdcall): homing toward `to` at speed — its reach the larger of reach and speed (fcom: speed taken only when
 * above, ordered) */
void scr_mesh_home(const char *name, const float *to, float reach, float speed)
{
    gmeshobj *m = (gmeshobj *)(void *)mesh_find(name);
    if (!m) return;
    float r = reach;
    if (speed > reach) r = speed;                                     /* test ah,41h jnz */
    memcpy(m->target, to, 12);
    m->reach = r;
    m->speed = speed;
}

/* FUN_00495d10 (stdcall): the mesh moved to pos */
void scr_mesh_move(const char *name, const float *pos)
{
    gxx_mesh *m = mesh_find(name);
    if (m) memcpy(m->pos, pos, 12);
}

/* FUN_00495d40 (stdcall): an item dropped at the mesh (0x4a88f0) */
void scr_mesh_drop(int32_t item, int32_t water, const char *name)
{
    gxx_mesh *m = mesh_find(name);
    if (m) xx_item_drop(item, water, m->pos);
}

/* FUN_00495d70 (stdcall): +0x2BD = on ≠ 0 */
void scr_mesh_coll(const char *name, int32_t on)
{
    gxx_mesh *m = mesh_find(name);
    if (m) GMESH_COLL_ON(m) = on != 0;
}

/* FUN_00495da0 (stdcall): the mesh not homing (its reach exactly 0; fcomp: NaN homing); none: 0 */
uint8_t scr_mesh_still(const char *name)
{
    const gmeshobj *m = (const gmeshobj *)(const void *)mesh_find(name);
    if (!m) return 0;
    return m->reach == 0.0f;
}
