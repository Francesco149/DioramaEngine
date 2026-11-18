---
name: leg-03-rimorge
start: end:leg-02-mythos
steps:
  - Port Rimorge reached: map == rimorge_map
  - Leav's upgrade window ran and Livart is Lv2: livart_lv >= 2
  - a consumable bought in a quantity above 1: qty_bought >= 2
  - saved in Rimorge after the upgrade: saved_after_upgrade
forbid: []
---
**Campaign leg 3** (rd plan R9; replaces the former human `shop-upgrade` recording). Route = `docs/game/walkthrough.md`
§4 (Coastal Road → **Port Rimorge**). Start = leg 2's end: load its save at the title.

Exercise (all ported, never run — FRONT "shop window": the quantity box's inner panel, price × quantity, "(1-N)"; the
sword-upgrade window `0x40e9b0` / `0x40d570` / `0x40cc20` and its result screen):
- **Leav** (SW lumber building, down the stairs from the entrance): open the upgrade window, pick a sword you can't
  afford first if one is offered (the not-enough-Emel path), then **Livart → Lv2** (5 Emel); watch the result text
  (`rd look`: "Sword strengthened." + Maelstrom enabled). Try `C` (Maelstrom) in the field afterwards.
- **Croix** (items) / **Rose** (gear): buy a consumable **in a quantity above 1** — move the count up and down before
  confirming; try buying something you can't afford; sell something; look at a `---Sold Out---` / Priceless row if any.
  Equip an accessory if one is bought or owned.
- **Raba** (SE-most hut, lower town) → **Map of Canaan**; **Baslam** (green-roof house E of the inn; talk twice). Open the
  map screen if the camp menu offers it now.
- save in a new slot (e.g. 9), `rd endsave`.

Names to define: `rimorge_map`, `qty_bought` (the bought item's count delta in one purchase: item counts at
0x5799d0 + 0xF8 + 4·id; or the shop window's quantity field, statics from 0x5b5310 — `src/rshop.c`), and
`saved_after_upgrade`. Reuse `livart_lv` from leg 2 (vars.json).

Report: as leg 2 (run, frames, steps' frames, named state, gold / Emel / level, looks, guide corrections, tool gaps).
