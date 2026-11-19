---
name: leg-03-rimorge
start: end:leg-02-mythos
steps:
  - Port Rimorge reached: map == rimorge_map
  - Leav's upgrade window ran and Livart is Lv2: livart_lv >= 2 and emel == 0
  - a consumable bought twice (two single-item purchases; the shop has no quantity box in this build): qty_bought >= 2
  - Raba's Map of Canaan received: has_map_canaan
  - saved at the Port Rimorge - Plains monument (slot No.09) after the upgrade: saved_after_upgrade
forbid: []
---
**Campaign leg 3** (rd plan R9; replaces the former human `shop-upgrade` recording). Route = `docs/game/walkthrough.md`
§4 (Coastal Road → **Port Rimorge** → E exit). Start = leg 2's end: load slot No.08 at the title.

Exercised [RD leg03]: Leav (map 116 Emelas Workshop) Talk / Temper sword / Stop talking → upgrade window (only Livart
listed) → "Strengthen this sword?" Yes → "Strengthening..." → "Sword strengthened." result (Lv 1→2, STR+ 20→27,
"Sharpened the sword. Enabled use of Maelstrom sword magic.") → Livart again at 0 Emel = NotEnough (window state 3).
Croix (stall, map 103): Herb at 200 G = no box (can't afford), Chito Nut ×1 twice (Yes), Honey ×1 after one No, sold
one Chito Nut (15 G). Rose (map 117): Round Shield = can't afford. Raba (map 122): all 8 questions, Map of Canaan.
Baslam (map 113 Mansion Hall): talked twice. Monument in map 95 at (3, −10): saved in No.09 (page 2: `R` in the list).

Names (run vars, proposed for vars.json): `rimorge_map` = 103; `qty_bought` = `s32(0x579b08) - 2` (Chito Nut count
delta from the leg start, 2); `has_map_canaan` = `s32(0x579bd4) >= 1` (item 67); `saved_after_upgrade` = `s32(0x572e48)
== 1 and u32(0x572e9b) == 0x69616c50 and s32(0x579a34) >= 2` (the shown save page's first summary valid, its place text
"Port Rimorge - Plains" ("Plai" at +0x53), Livart ≥ Lv2); `livart_lv` from leg 2.

Not reachable: the quantity box's count mode (window flag 5, "(1-N)") — no code sets 5 (the buy list 0x422190 always sets
6 = one item; sell = 8). Maelstrom needs the gauge full (f32 0x57a0c8 = 3000 for Livart Lv2).
