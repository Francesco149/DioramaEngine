/* ysf/u32sort.h — MSVC 2008's std::sort<uint32_t *> (the refresh rates: at most 20, so only the insertion sort runs in game) */
#pragma once
#include <stdint.h>

typedef struct dc_pair { uint32_t *first, *last; } dc_pair;
void dc_sort(uint32_t *first, uint32_t *last, int32_t ideal);                   /* YSF_00529090 */
dc_pair *dc_partition(dc_pair *out, uint32_t *first, uint32_t *last);           /* YSF_00529150 */
void dc_make_heap(uint32_t *first, uint32_t *last);                             /* YSF_005292c0 */
void dc_median(uint32_t *first, uint32_t *mid, uint32_t *last);                 /* YSF_00529300 */
void dc_sort_heap(uint32_t *first, uint32_t *last);                             /* YSF_00529450 */
void dc_insertion(uint32_t *first, uint32_t *last);                             /* YSF_00529490 */
void dc_adjust_heap(uint32_t *first, int32_t hole, int32_t bottom, uint32_t v);   /* YSF_00529500 */
