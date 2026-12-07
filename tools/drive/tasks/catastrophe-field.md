---
name: catastrophe-field
start: end:menus-wide   # + --save-patch ys6_05.nacci:catastrophe=1 (No.06, Lv3 Rehdan Village = map 22 by the monument)
steps:
  - loaded in Catastrophe mode: catastrophe == 1 and map == 22
  - camp menu, Catastrophe Inventory grid crossed to its last ITEMS slot: menu == 1 and cata_inv_state == 1 and cata_inv_cur == 23
  - camp menu, Catastrophe Equip slot list focused: menu == 1 and cata_equip_state == 3
  - Kevin's buy list open in Catastrophe: shopwin == 2 and shop_buylist == 1
  - Kevin's Catastrophe sell grid crossed to slot 3 (Capla Water): shopwin == 2 and cata_sell_state == 1 and cata_sell_cur == 3
  - hurt in the Quatera woods: map == 23 and hp < 30
  - a Honey drop picked up heals (Catastrophe uses it on pickup): map == 23 and hp == maxhp
forbid: []
---
**Probe: Catastrophe mode in play** (PC-only mode; `docs/game/mechanics.md` §7). The corpus only saw Catastrophe on the
title (`long-game-title-cata`, `ta-records-cata`); never run: the camp menu's Catastrophe counted grid 0x419b20 / 0x41a7d0
(24 slots, counts on 20..23), the 8-slot overview 0x4156d0, the shop's Catastrophe sell side 0x423560 and 4-slot grid
0x423b70.

Start: menus-wide's end saves (`rd new R --from end:menus-wide --save-patch ys6_NN.nacci:catastrophe=1` — pick the latest
slot; `python3 tools/formats/nacci.py show FILE` lists fields; see how `lanaluna-nightmare` / `galba-roa-hard` used
`--save-patch`). Load it; confirm 0x57a014 == 1.

Do, in order, cheaply: open the camp menu → every tab, cursor over the item grids (Items, Equip incl. accessory and item
slots), use / equip something; walk to Kevin's shop (Rehdan) → buy something → sell something (both sides of the grid,
scroll across slots) → leave; go to the field, kill enemies until a heal item drops and is picked up (Catastrophe auto-
consumes heals: note HP before / after); take a hit to below full first. Save to a free slot at a monument if one is on
the way (the save list shows ` (Catastrophe)`).

Report: run name, frames, each step's frame, observed Catastrophe differences (state + `rd text`), named state, tool gaps.
