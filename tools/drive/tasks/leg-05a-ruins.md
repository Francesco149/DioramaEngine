---
name: leg-05a-ruins
start: end:leg-04b
steps:
  - Brillante tempered at Leav (Explosion enabled): brillante_lv >= 2
  - the Seed of Defense from Olha (Rehdan, Altar Room): s32(0x579ac8 + 4*24) >= 1
  - the Ruins of Lost Time entered through the red gate: map == ruins_map
  - the Wooden Bracelet worn in the accessory slot: acc0 == 28
  - the Herb chest opened in 62 Odd Room: s32(0x579ac8 + 4*18) >= 1 and map == 62
  - the Heavy Belt owned (61's high ledge): heavy_belt >= 1
  - the Galba Hand owned and worn (65, via the 4-pillar fall box): galba_hand >= 1 and acc0 == 41
  - Brillante's magic cast in the field: explosion_cast
  - Brillante tempered to Lv4 at Leav ("Gained Flame element."): brillante_lv >= 4
  - Croix's shop: Herbs bought (3 held): s32(0x579ac8 + 4*18) >= 3
  - saved at the Ruins - Depths monument before Ud-Meiyu (No.16): saved_depths and map == 75
forbid: []
---
**Campaign leg 5a** (rd plan R9; leg 5 split at the Ruins Depths monument). Start = leg 4's end: load **slot No.13**
(Port Rimorge Coast, Lv19). Route: Leav (Brillante 1→3) → Wing to Rehdan → Olha (Seed of Defense, used) → Wing to the
Fountain → Mythos Path red gate → Ruins Entrance (save No.14) → 60 (Wild Fowl Meat) → 61 → 62 (Herb) → 60 → 61 ledge
(Heavy Belt) → Wing to the Entrance → 60 → 63 → 64 → 65 (Galba Hand; 3 Geidoirs; Explosion) → Wing to Rimorge (Leav:
Brillante 4; Croix: 2 Herbs + Honey) → Wing to the Entrance (save No.15) → 60 → 63 → 64 → 71 → 67 → 72 → 73 → 74 → 75
Boss Font monument (save **No.16**, `Ruins - Depths`). Ends at Lv19, STR 136 (Brillante Lv4 + Galba Hand), 12 G,
34 Emel.

**Not done (for leg 5b):** Ud-Meiyu has DEF 175 (state: udmeiyu +0xE0): at STR 136 Adol does ~0 — grind first (the
guide's Lv24–25 + Lv6 swords; Brillante Lv6 = 318 Emel from here). Bloody Nail (67, GoMesh (6, y5.5, 28.25)), Accessory
Slot (64, (63.5, y−4, 27.75), via 69), Capla Water (64) not taken; Majunun / Eldian Orb skipped.
