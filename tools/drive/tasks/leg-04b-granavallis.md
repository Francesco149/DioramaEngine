---
name: leg-04b-granavallis
start: save:a5cedcf240f0
steps:
  - the Banded Mail chest opened (147, W ledge): banded
  - the Sylphen Boots (148 chest) equipped in the accessory slot: acc0 == 46
  - the Wing of Alma owned (149 chest among the stones): wing_alma >= 1
  - the Wing warps to the Port Rimorge - Coast monument: map == 100 and wing_alma >= 1
  - Livart tempered to Lv4 at Leav ("Gained Wind element."): livart_lv >= 4
  - Rose's Round Shield bought: round_sh
  - the Wing warps back to the Grana-Vallis Midpoint: map == 145 and livart_lv >= 4
  - the Rehdan Shield chest opened (151): rehdan_sh
  - Zonplas fought and beaten: zonplas_done
  - the Brillante Sword owned and a sword switch seen: brillante_lv >= 1 and switched
  - saved after the boss (slot No.13, Port Rimorge - Coast, Lv19+): saved_after_zonplas
forbid: []
---
**Campaign leg 4b** (rd plan R9; leg 4 split at the Midpoint monument; follows leg-04a). Start = leg 4a's end save:
load **slot No.11** (title `Load Game` → `R` (page 2) → `D D` → `Z` → `Load this save file?` Yes `Z`).

Route [RD leg04]: 145 Midpoint → S 146 (bridge: kind-38 stones, Lv15→16) → W 147 (Banded Mail chest W ledge; equip:
Equip tab, R R to Armor, Z, R R, Z; one kind-25 by down-thrust) → N 148 (kind-38s; E-ledge chest = Sylphen Boots; equip in
place of the Wooden Bracelet) → N 149 (stones around the Wing of Alma chest) → Wing: Inventory (`D` tab) → feather →
Yes → map cursor 4 = Port Rimorge → `Coast` → map 100 → Rimorge top → Leav: Livart 3→4 (34 Emel) → Rose: Round Shield
410 G, equip; ready the Chito Nut → Wing → cursor 5 Grana-Vallis → `Midpoint` (heal at the stone) → back 146 → 147 → 148
→ W 150 (Ur scene; 4 kind-25 down-thrust) → S 151 (Rehdan Shield chest on the E shelf; climb to y≈36) → 152 → 153 → 154
→ 155 Peak monument (save No.12 `Grana-Vallis - Peak`, equip the Rehdan Shield) → 158 Peak Altar (terraces NE, drop on
the round altar, fragment at its centre) → Jue's scene → 160 **Zonplas** (Normal 800 HP; it hovers at y=5; up-thrusts
under its head do 22–24 a hit, Lv18–19, Livart Lv4; 36 hits in ~7,200 frames) → 157 (Jue) → Brillante on the upper
ledge → switch `d`/`s`/`2`/`1` + mid-combo; hold Z 200 frames with Brillante → Wing → Port Rimorge Coast → Ur/Raba scene
(ends in 122) → Leav (Brillante listed: Lv1, next 5 Emel) → Coast monument: save **No.13** (`Port Rimorge - Coast`).

Not done (proved or deferred): Brillante 1→2 at Leav — confirming the upgrade crashes the rhost session deterministically
at f47373 (`FATAL rh_dev: DEV region exhausted (top f406e700, 177 MB live)`; tool gap, cancelled with X), so Explosion
is not unlocked and its magic not cast; the Accessory Slot (143) and the Blue Tabula were not taken; Croix's stall not
reached (Sa'ud answers); no poison seen (no kind on the route poisoned Adol).

Names (run vars, proposed for vars.json): `wing_alma` = s32 0x579bac (item 57); `zonplas_done` = flag 205 s32 0x579dfc
== 1 (set the kill frame); `brillante_lv` = s32 0x579a44 when item 1 owned; `switched` = wsword != 0; `saved_after_zonplas`
= save row 5 of page 2 (No.13) valid, Lv >= 19, flag 205; `banded` / `rehdan_sh` / `sylphen` / `round_sh` = item counts
12 / 6 / 46 / 5.
