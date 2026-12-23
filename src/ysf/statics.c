/* ysf/statics.c — see statics.h. The registry (statics.json) puts the pieces together per initializer and names the callbacks' addresses. */
#include "statics.h"
#include <string.h>
#include "../crandom.h"
#include "../crt_core.h"
#include "../gminit.h"
#include "../rinput.h"
#include "cache.h"
#include "gtabs.h"
#include "platform.h"
#include "pools.h"
#include "stl.h"

ystat_refs g_ystat;
ystat_calls g_ystat_calls;
#define G g_ystat
#define K g_ystat_calls

static inline float f32(long double x) { volatile float v = (float)x; return v; }

/* YSF_0054eae0 YSF_0054eaf0 .. YSF_0054ec60, YSF_0054ecb0 YSF_0054ecc0 YSF_0054ecd0 YSF_0054ed70 YSF_0054ed80 YSF_0054ed90 YSF_0054ff60 YSF_00550190
 * YSF_005501e0 YSF_00550230: nothing but this */
int32_t yst_atexit(uint32_t va) { return crt_atexit(va); }

/* ---- the arrays */
#define MEM static void __attribute__((thiscall))
MEM m_ani(void *p) { ani_file_ctor(p); }
MEM m_ani_f(void *p) { yani_free(p); }
MEM m_aso(void *p) { yaso_ctor(p); }
MEM m_aso_f(void *p) { yaso_free(p); }
MEM m_sword(void *p) { ysword_ctor(p); }
MEM m_sword_f(void *p) { ysword_free(p); }
MEM m_hit(void *p) { ypool_init(p); }
MEM m_hit_f(void *p) { ypool_quit(p); }
MEM m_tri(void *p) { rc_tl_ctor(p); }
MEM m_tri_f(void *p) { rc_tl_free(p); }
void yst_ani_vec(void *p) { crt_vec_ctor(p, 0x20, 0xfc, m_ani, m_ani_f); }
void yst_aso_vec(void *p) { crt_vec_ctor(p, 0x10, 0xb0, m_aso, m_aso_f); }
void yst_sword_vec(void *p) { crt_vec_ctor(p, 0x34, 6, m_sword, m_sword_f); }
void yst_hit_vec(void *p) { crt_vec_ctor(p, 0x24, 2, m_hit, m_hit_f); }
void yst_tri_vec(void *p) { crt_vec_ctor(p, 0x14, 0xb, m_tri, m_tri_f); }
void yst_ani_end(void *p) { crt_vec_dtor(p, 0x20, 0xfc, m_ani_f); }
void yst_aso_end(void *p) { crt_vec_dtor(p, 0x10, 0xb0, m_aso_f); }
void yst_sword_end(void *p) { crt_vec_dtor(p, 0x34, 6, m_sword_f); }
void yst_hit_end(void *p) { crt_vec_dtor(p, 0x24, 2, m_hit_f); }
void yst_tri_end(void *p) { crt_vec_dtor(p, 0x14, 0xb, m_tri_f); }

/* ---- the menu picture's two rings: 24 points every 15 degrees about (60, 6.25, 0), radius 30; the second the other way round. Retail's own
 * literals (multiples of pi / 12 in single precision, .rdata) */
static const uint32_t s_ang[24] = {
    0x00000000, 0x3e860a92, 0x3f060a92, 0x3f490fdb, 0x3f860a92, 0x3fa78d36, 0x3fc90fdb, 0x3fea927f, 0x40060a92, 0x4016cbe4, 0x40278d36, 0x40384e88,
    0x40490fdb, 0x4059d12d, 0x406a927f, 0x407b53d1, 0x40860a92, 0x408e6b3b, 0x4096cbe4, 0x409f2c8d, 0x40a78d36, 0x40afeddf, 0x40b84e88, 0x40c0af31 };
static void ring(float *p, uint32_t sign)
{
    for (int i = 0; i < 24; i++, p += 3) {
        const uint32_t u = i ? s_ang[i] | sign : 0;                      /* the first is fldz in both */
        float a;
        memcpy(&a, &u, 4);
        p[0] = f32(input_fcos(a) * 30.0 + 60.0);
        p[1] = 6.25f;
        p[2] = f32(input_fsin(a) * 30.0);
    }
}
/* YSF_0054eda0 */
void yst_ring_a(void) { ring(G.ring_a, 0); }
/* YSF_0054f5e0 */
void yst_ring_b(void) { ring(G.ring_b, 0x80000000u); }

/* YSF_0054ffc0 (FUN_00529c50): six dwords at stride 0x74 */
void yst_zero6(uint32_t *p) { for (int k = 0; k < 6; k++) p[k * (0x74 / 4)] = 0; }
/* YSF_00550010's: the sound thread object's last three dwords (the first two are not touched) */
void yst_thread_new(uint32_t *t) { t[2] = t[3] = t[4] = 0; }
/* YSF_0050a4d0 (YSF_0054ff70 jumps here): the generator, seed 0x1571 */
void yst_rng_seed(void) { const uint32_t seed = 0x1571; crandom_init(g_crandom, &seed); }
/* YSF_00550030's */
void yst_lock_new(void) { K.init_cs(G.lock); }
/* YSF_00550630 (FUN_0052a840): the sound's lock, left when held */
void yst_lock_end(void)
{
    if (*G.locked) {
        K.leave_cs(G.lock);
        *G.locked = 0;
    }
    K.delete_cs(G.lock);
}
/* YSF_005504d0 YSF_005504f0 YSF_005505d0, YSF_005504a0's end */
void yst_arr_end(void **p)
{
    if (!*p) return;
    crt_delete_arr(*p);
    *p = 0;
}
/* YSF_00504560 (FUN_004bff70; an SEH frame; YSF_005502b0 jumps here): Galaxy's listeners dropped, their vector freed */
void yst_listeners_end(void)
{
    ygalaxy_clear();                                                     /* tests the flag itself, as the inlined copy at 0x504587 */
    stl_vec_free(g_stl.vec);
}
/* YSF_00550570 YSF_00550580: `ret` */
void yst_empty(void) {}

/* ---- the initializers in the table's order: the constructor each runs before its atexit (yst_atexit: nothing but that; the arguments: statics.json)
 * YSF_0054eda0 yst_ring_a, YSF_0054f5e0 yst_ring_b, YSF_0054ea90 items_init, YSF_0054eae0 yst_atexit, YSF_0054eaf0 yst_atexit, YSF_0054eb00
 * yst_atexit, YSF_0054eb10 yst_atexit, YSF_0054eb20 yst_atexit, YSF_0054eb30 yst_atexit, YSF_0054eb40 yst_atexit, YSF_0054eb50 yst_atexit,
 * YSF_0054eb60 yst_atexit, YSF_0054eb70 yst_atexit, YSF_0054eb80 yst_atexit, YSF_0054eb90 yst_atexit, YSF_0054eba0 yst_atexit, YSF_0054ebb0
 * yst_atexit, YSF_0054ebc0 yst_atexit, YSF_0054ebd0 yst_atexit, YSF_0054ebe0 yst_atexit, YSF_0054ebf0 yst_atexit, YSF_0054ec00 yst_atexit,
 * YSF_0054ec10 yst_atexit, YSF_0054ec20 yst_atexit, YSF_0054ec30 yst_atexit, YSF_0054ec40 yst_atexit, YSF_0054ec50 yst_atexit, YSF_0054ec60
 * yst_atexit, YSF_0054ec70 yst_hit_vec, YSF_0054eca0 ycursor_ctor, YSF_0054ecb0 yst_atexit, YSF_0054ecc0 yst_atexit, YSF_0054ecd0 yst_atexit,
 * YSF_0054ece0 yst_ani_vec, YSF_0054ed10 yst_aso_vec, YSF_0054ed40 yst_sword_vec, YSF_0054ed70 yst_atexit, YSF_0054ed80 yst_atexit, YSF_0054ed90
 * yst_atexit, YSF_0054fe20 ymenu_sprites_init, YSF_0054fe30 ym_equip_new, YSF_0054fe40 ym_items_new, YSF_0054fe50 ym_flags_new, YSF_0054fe60
 * ym_info_new, YSF_0054fe70 ym_saves_new, YSF_0054fe80 ym_ask_a_new, YSF_0054fe90 ym_ask_b_new, YSF_0054fea0 ym_ask_c_new, YSF_0054feb0
 * ym_config_new, YSF_0054fec0 ym_extra_new, YSF_0054fed0 ym_extra2_new, YSF_0054fee0 ym_pics_new, YSF_0054fef0 ym_book_new, YSF_0054ff00 ym_help_new,
 * YSF_0054ff10 ysh_cmd_new, YSF_0054ff20 ysh_list_new, YSF_0054ff30 ysh_qty_new, YSF_0054ff40 ysh_ask_new, YSF_0054ff50 ysh_up_new, YSF_0054ff60
 * yst_atexit, YSF_0054ff80 items_init, YSF_0054ffa0 items_init, YSF_0054ffc0 yst_zero6, YSF_0054fff0 nnk_vfs_init, YSF_00550010 yst_thread_new,
 * YSF_00550030 yst_lock_new, YSF_00550050 eaxl_new, YSF_00550070 rtx_vbuf_ctor, YSF_00550090 rtx_vbuf_ctor, YSF_005500b0 rtx_vbuf_ctor, YSF_005500d0
 * rtx_vbuf_ctor, YSF_005500f0 rtx_vbuf_ctor, YSF_00550110 rtx_vbuf_ctor, YSF_00550130 rtx_vbuf_ctor, YSF_00550150 rtx_vbuf_ctor, YSF_00550170
 * rtx_ibuf_ctor, YSF_00550190 yst_atexit, YSF_005501e0 yst_atexit, YSF_00550230 yst_atexit, YSF_00550280 yst_tri_vec
 * and the teardowns:
 * YSF_005502c0 rt_release, YSF_00550300 ypool_quit, YSF_00550310 ypool_quit, YSF_00550320 ypool_quit, YSF_00550330 ypool_quit, YSF_00550340
 * ypool_quit, YSF_00550350 ypool_quit, YSF_00550360 ypool_quit, YSF_00550370 ypool_quit, YSF_00550380 ypool_quit, YSF_00550390 ypool_quit,
 * YSF_005503a0 ypool_quit, YSF_005503b0 ypool_quit, YSF_005503c0 ypool_quit, YSF_005503d0 ypool_quit, YSF_005503e0 ypool_quit, YSF_005503f0
 * ypool_quit, YSF_00550400 ypool_quit, YSF_00550410 ypool_quit, YSF_00550420 ypool_quit, YSF_00550430 ypool_quit, YSF_00550440 ypool_quit,
 * YSF_00550450 ypool_quit, YSF_00550460 ypool_quit, YSF_00550470 ypool_quit, YSF_00550480 yst_hit_end, YSF_005504a0 gcams_reset, YSF_005504d0
 * yst_arr_end, YSF_005504f0 yst_arr_end, YSF_00550510 yst_ani_end, YSF_00550530 yst_aso_end, YSF_00550550 yst_sword_end, YSF_00550570 yst_empty,
 * YSF_00550580 yst_empty, YSF_00550590 rt_release, YSF_005505d0 yst_arr_end, YSF_005505f0 stl_vec_free, YSF_00550600 stl_vec_free, YSF_00550610
 * nnk_release, YSF_00550620 gqd_thread_stop, YSF_00550630 yst_lock_end, YSF_00550660 yeaxl_free, YSF_00550670 d3dvbuf_release, YSF_00550680
 * d3dvbuf_release, YSF_00550690 d3dvbuf_release, YSF_005506a0 d3dvbuf_release, YSF_005506b0 d3dvbuf_release, YSF_005506c0 d3dvbuf_release,
 * YSF_005506d0 d3dvbuf_release, YSF_005506e0 d3dvbuf_release, YSF_005506f0 d3dibuf_release, YSF_00550700 d3dibuf_release, YSF_00550710
 * d3dibuf_release, YSF_00550720 d3dibuf_release, YSF_00550730 yst_tri_end */
