/* rshop.h — the shop window's draw (GoWndShop2: its update 0x49d620 queues 0x49d520 as a render task each
 * frame). Two layouts by the window's +0x164: the item shop (buy / sell: the counted grid of what the
 * player holds, the item list with prices, a panel, the description bar, the quantity box) and the sword
 * upgrade (three swords with level, STR and the next level's cost; the upgrade result). Both share the
 * pause menu's description bar, status panel and top channel (rmenu.h); the window's own objects follow
 * the menu's in .bss (0x5b5310..0x5b8e7c). Retail layout; tools/rhost binds the port to retail's objects
 * and tables. The window's logic (0x49d0a0 …) is not ported. */
#pragma once
#include <stdint.h>
#include "rsprite.h"

typedef struct sh_sword {                 /* 72 bytes: a sword's upgrade record (retail 0x558280, 3 of them) */
    int32_t avail;                        /* +0x00 > 0: the upgrade window lists it */
    int32_t level;                        /* +0x04 1..11 (11: "Lv.Max") */
    float str;                            /* +0x08 */
    float unk_c;
    float next;                           /* +0x10 the next level's cost */
    const char *desc[11];                 /* +0x14 by level − 1: the window reads the dword at +0x10 + 4 × level */
    uint32_t unk_40, unk_44;
} sh_sword;

typedef struct sh_entry {                 /* 40 bytes: an item list entry (the list +0xE28) */
    int32_t id;                           /* +0x00 the item */
    int32_t stock;                        /* +0x04 0: "---Sold Out---" */
    char name[0x20];                      /* +0x08 the entry's text */
} sh_entry;

#if UINTPTR_MAX == 0xffffffffu
_Static_assert(sizeof(sh_sword) == 72 && __builtin_offsetof(sh_sword, desc) == 0x14, "sh_sword");
_Static_assert(sizeof(sh_entry) == 40, "sh_entry");
#endif

/* the shop's objects (retail .bss from 0x5b5310), by offset from g_sh */
enum {
    SH_BACK = 0x0,                        /* a channel drawn first */
    SH_UPGRADE = 0xb0, SH_UPANEL = 0x978, SH_URESULT = 0xc38,    /* the upgrade layout */
    SH_PANEL = 0xf18, SH_CGRID12 = 0x13d8, SH_CGRID4 = 0x1d48, SH_PANEL2 = 0x2158,
    SH_LIST = 0x2418,                     /* the item list: +4 the selected row, +0xE28 the entries (sh_entry),
                                           * +0x1328 the first shown, +0x132C the entries, +0x1330 the rows shown */
    SH_QTY = 0x3750,                      /* the quantity box: +0x410 the item, +0x414 the quantity, +0x418 the most */
    SH_SIZE = 0x3b6c
};
extern uint8_t *g_sh;                     /* retail 0x5b5310 */
extern sh_sword *g_sh_swords;             /* retail 0x558280 */
extern const int32_t *g_sh_held12;        /* retail 0x559960: the counted grid's counts (36-byte stride; −1 empty) */
extern const int32_t *g_sh_held4;         /* retail 0x559b10: … the Catastrophe-mode grid's */
extern const char *const *g_sh_results;   /* retail 0x52d568: the upgrade result texts, [10 × sword + level] */

void sh_cgrid12(void *p);                 /* FUN_004230e0 (thiscall) */
void sh_cgrid4(void *p);                  /* FUN_00423b70 (thiscall) */
void sh_list(void *p);                    /* FUN_00421ef0 (thiscall) */
void sh_panel(void *p);                   /* FUN_004243f0 (thiscall) */
void sh_panel2(void *p);                  /* FUN_004210b0 (thiscall) */
void sh_qty(void *p);                     /* FUN_00420da0 (thiscall) */
void sh_upgrade(void *p);                 /* FUN_0040e9b0 (thiscall) */
void sh_upanel(void *p);                  /* FUN_0040d570 (thiscall) */
void sh_uresult(void *p);                 /* FUN_0040cc20 (thiscall) */
void sh_draw(void *unused, const void *wnd);   /* FUN_0049d520 (the render task GoWndShop2 0x49d620 queues) */
void sh_ures_reset(void *p);              /* FUN_0040d600 (thiscall): the upgrade result panel's channels */
void sh_icon_reset(void *p);              /* FUN_00416c70 (thiscall): the item window's icon channels */
