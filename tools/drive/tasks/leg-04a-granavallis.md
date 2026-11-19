---
name: leg-04a-granavallis
start: end:leg-03-rimorge
steps:
  - saved at the Limewater Cave monument (slot No.10) after touching it: saved_lime
  - a game over (Adol at 0 HP in Plains 1~Cavern, map 94): dead
  - Retry reloads the last save (No.10 at the Limewater monument, full HP): map == 162 and hp == maxhp and not dead
  - Livart tempered to Lv3 at Leav: livart_lv >= 3
  - Canaan Plains crossed to the mountain: map == granavallis_map
  - saved at the Grana-Vallis Midpoint monument (slot No.11) at Lv15+: saved_mid
forbid: []
---
**Campaign leg 4a** (rd plan R9; leg 4 split at the mountain's Midpoint monument). Route = `docs/game/walkthrough.md` §5–6:
load **slot No.09** (page 2: `R` in the list; `Z` opens `Load this save file?` with the cursor on Yes, `Z` again) →
Canaan Plains 1 (92, grind) → W to 94 "Plains 1~Cavern" (the shallows) → N into 162 = Limewater Cave entrance: touch its
monument (≈(5, 7.5)) and save No.10 → a deliberate game over among the 94 animals → **Retry** (cursor starts on
`Return to Title`: `U`, wait ~20 frames, `Z`) = reload of No.10 → back to Port Rimorge: Leav, Livart Lv2→3 (13 Emel) →
Plains 1 → Plains 2 (93) → 96 → **138 Grana In Entrance** (monument) → 139 (grind kind 37 "stones": up-thrusts, ~285 Exp,
Emel drops) → 141 (outside, gaps east) → 142 (grind kinds 37/38/40: 38/40 give 1,100–2,100 Exp) → 143 (climb NE) → 144 →
**145 Grana Inside Midway**: monument, save No.11 (`Grana-Vallis - Midpoint`).

End state [RD leg04]: Lv15, 145 HP, Livart Lv3, 50 Emel, ~906 G. Not done here (→ leg 4b): Livart Lv4 (34 Emel, owned),
Rose's armour / shield, poison, the Accessory Slot (skipped in 143), the Wing of Alma onward.

Names (run vars, proposed for vars.json): `granavallis_map` = 138; `saved_lime` / `saved_mid` = the shown save page's
rows 2 / 3 (No.10 / No.11) valid with their place text compared as u16s (a u32 compare goes through float and misses);
`dead` = `f32(0x579a6c) <= 0 and s32(0x579930) > 1`.
