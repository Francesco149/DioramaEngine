/* ed.h — the game this rhost is built for: everything in the core that names a retail address, file or folder (docs/plans/
 * felghana.md, locked decision 4). DE_GAME_YSF (build.sh ED=ysf): Ys: The Oath in Felghana; undefined: Ys VI. Both headers define
 * the same ED_* names; how each address was found: docs/findings/ysf-boot.md. Ys VI's port glue (rh_hooks.c, rh_product.c, the
 * per-gate scrub sites of rh_scrub.c) names its own addresses and is not in Felghana's build. */
#pragma once
#ifdef DE_GAME_YSF
#include "ed_ysf.h"
#else
#include "ed_ys6.h"
#endif
#define ED_WIDE_(s) L##s
#define ED_WIDE(s) ED_WIDE_(s)
