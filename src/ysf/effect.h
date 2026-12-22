/* ysf/effect.h — the effects (gfx/eft_new.cpp) where Felghana differs from geffect.c: the spawner, its table's loader, the attachments. */
#pragma once
#include "geffect.h"

/* GoEffect as in rfx.h (0x1D8 bytes, the stats 0x3C): +0x197 the side, +0x198 the id (int16), +0x19A the mode, +0x19B the 10th argument */
typedef struct yfx_refs {
    uint32_t *lights;                     /* 0x594ef0 the live GoXx of sub 20 */
    const int32_t *map;                   /* 0x5c4238 the map's index */
    const uint8_t *const *maps;           /* 0x59475c the map records (0xE8 bytes, +4 the directory) */
    const int32_t *rush;                  /* 0x5c5644 (hud.h g_yhud.rush) */
    uint32_t *guard;                      /* 0x6068b4 three light records made on first use (MSVC local statics) ... */
    uint8_t *light_a, *light_b, *light_c; /* 0x591118 (id 4), 0x591168 (id 23), 0x5911b8 (id 18): 0x4C bytes each */
} yfx_refs;
extern yfx_refs g_yfx;
typedef struct yfx_calls {                /* the unported callees */
    void (*hit)(void *o, int32_t side, int32_t n, int32_t a, float b, float c, float r, int32_t id, int32_t d, int32_t e, int32_t l);
                                          /* 0x41073a -> 0x432140 (ghit.c hit_start) */
    void (*del)(void *p);                 /* operator delete: retail's CRT */
    void *(*xx_a)(void *o);               /* 0x4109dd -> 0x4e25a0 (xx_new) */
    void *(*xx_b)(void *o);               /* 0x410ab1 */
    void *(*xx_c)(void *o);               /* 0x410bbe */
} yfx_calls;
extern yfx_calls g_yfx_calls;

void yfx_table_free(void);                /* YSF_004115e0 */
void yfx_move(void *fx, const float *ab, float rate);   /* YSF_00411660 */
void yfx_place0(void *fx, const float *scale);          /* YSF_00411970 */
void yfx_setup(void *fx, const void *stats, int32_t id, int32_t side, int32_t mode);   /* YSF_004117d0 */
void yxx_light_init(void *x, const void *rec);          /* YSF_004edf40 */
gobj *ygobase_dtor(gobj *o);              /* YSF_0040ce10 */
gobj *ygobase_del(gobj *o, int32_t f);    /* YSF_0040ce20 */
void yeffect_dtor(void *fx);              /* YSF_00411760 */
void *yeffect_del(void *fx, int32_t f);   /* YSF_00411740 */
uint8_t yfx_attach(void *fx, const void *parent, const float *at, const float *rot, const float *scale, uint8_t attach);   /* YSF_004119f0 */
int32_t yparticle_hit(gpsys *s, void *p, int32_t a);     /* YSF_0040fab0 */
void yfx_end_owned(const void *m);        /* YSF_00411d00 */
/* for the makers inlined elsewhere (gstate.c, gstats.c, motion.c), with their pointers' types */
void *yfx_alloc(void);
void *yfx_new(void *o);
void yfx_place(void *fx, const float *pos, const float *rot, const float *scale);
void yfx_attach_v(void *fx, const void *m, const float *pos, const float *rot, const float *scale, int32_t d);
uint8_t yfx_attach_m(struct geffect *fx, const void *parent, const float *at, const float *rot, const float *scale, uint8_t attach);
