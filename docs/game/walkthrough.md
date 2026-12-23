# Walkthrough — ordered main route (XSEED PC)

Checked 2026-12-23: chest contents (`game_data.py chests`), map index ↔ directory / name pairs (scene list), shop prices:
those tested hold; the exits given as number (place) → map and the enemy stats named (`game_data.py exits`, `enemies`): all hold; open: the route, positions, flags and everything else (guide / `[RD]` tags).

Spine = **[ABF]** (complete, PC names), cross-checked with **[CS]** (JP PC) for what is optional. Paraphrased.
🔑 = progress-required · 💎 = optional loot worth taking · ⚔ = boss (details `bosses.md`) · 💾 = monument (heal +
save + warp anchor) · ⚠ = danger. Directions = screen directions (up = "north"). Levels/Emel = [ABF]'s Normal-mode
targets; grind to them — under-levelled Adol does 0 damage to bosses.

World: Rehdan Village (Rehda tribe, Quatera island) ↔ Woods of Quatera (Moonset Shore SW, Fountain of Prayer SE,
Windseeker Heights NW) → Mythos Path (cave under the Fountain) → Coastal Road → **Port Rimorge** (hub: shops, Leav,
inn) → E: Canaan Plains → N: Grana-Vallis Mountain; W: Limewater Cave → Cave Lake → Sunrise Inlet. Mythos Path red
gate → Ruins of Lost Time → Zemeth Sanctum. Endgame: Romun Fleet (from Rimorge docks) → Windseeker Heights altar →
Ruined City of Kishgal → the Ark of Napishtim.

---
## 1. Rehdan Village (start)
1. Opening scene + movie → wake in bed (Lv1, Longsword, Buckler, 0 G, 0 Emel [CS]). Exit room down (south).
2. Room north: talk to **Olha**; ask every question (new ones unlock in order). Exit south.
3. Optional: villagers; **Kevin's Wares** far SW across the west bridge (can't afford yet). 🔑 Exit village south → Woods of Quatera.

## 2. Woods of Quatera (first visit)
1. 💾 Spirit Monument near the entrance. Talk to **Largo** (chief NE; warns about NW — ⚠ stay out of NW, one-hit kills).
2. East: squirrels; flowers (mandragora — down-thrust). At the fork go S: hidden path W → 💎 chest Honey.
3. Back N/NE: fliers (up-thrust to ground them) + shelled beetles (down-thrust). Grind to **Lv3**. Exit NE → **Chief Ord** shows the downed bridge.
4. Back S/SW, then S+E → **Fountain of Prayer**: 💾, go N → talk to Olha. Return to village; buy **Hard Leather** (100 G) from Kevin, equip.
5. W from village entrance, S at fork → **Moonset Shore** (where Adol washed up): talk to **Isha** (sends her home). Back N, N at fork, E → 3 flowers, hidden path E → 💎 Herb.
6. Back at the village monument: buy Chito Nuts, **ready one in the Item slot**; be **Lv4+**. Go to the Fountain of Prayer 💾.
7. ⚔ **#1 Demi-Galba** (N of the Fountain monument). Corpus scenario `boss-1` ends here (slot 7) [REPO].

## 3. Rehdan Village → Mythos Path
1. Scenes → Chief's house: follow Ord into his room, say you want to cross to Canaan → 🔑 **Livart Sword**.
2. Olha's prayer room (N) → **Seed of Vitality** (use). Leave, 💾, head E to the Fountain; on the way Isha gives **Wooden Bracelet** (equip).
3. At the Fountain walk N past two people into the cave → **Mythos Path**. Target **Lv7**.
4. Drop into the first hole → bugs (down-thrust) + 💎 Honey. N, N; examine the north door (sword opens it).
5. Ready a heal item. Through the doorway, E → ⚔ **#2 Geis** (duel; losing is allowed).
6. E, then S; single path out. Have **≥5 Emel** before leaving.
- [RD leg02] boss-1's slot 7 = Village Entrance monument (map 22) AFTER the post-boss scenes: Livart already owned +
  worn (Longsword gone from the list), Lv6, 88 HP, 125 G, 5 Emel, Herb 1, Chito 3 → step 1 is already done; Ord (Chief's
  Room, map 15) only chats. Map records (0x578bfc, 232 B, name at +0x54): Rehdan Village 8, Hallway 16 (Chief's house),
  Chief's Room 15, Altar Room 17 (Olha), Village Entrance 22, Woods East 23, Fountain Entrance 28, Fountain Boss 39 (the
  Fountain after Demi-Galba), **Mythos Path = s_25 "Undersea" 81..91**: 81 entrance (hole → 82, N → 83), 82 fall room
  (Honey chest only, no bugs), 83 Stairs 1 (9 shelled bugs, ~113 Exp each at Lv6; ground slash does 3 dmg), 84 Blue
  Door, 85 Red Door room (Geis; N exit 90 = Yellow Door), 86 Hall 1 (10 bugs, 94 Exp at Lv7), 87 Hall 2, 88 Stairs 2,
  89 Exit. No Emel dropped from the bugs (Lv6–7).
- [RD leg02] Olha in the Altar Room (house N) gives the Seed of Vitality on talk (`Received Seed of Vitality.`); use it
  from Inventory (`Use this item?` Yes) → Max HP +5.
- [RD leg02] Isha's Wooden Bracelet scene triggers in the Village Entrance (map 22) walking E at x≈17 (on the path to
  Woods East), not at the Fountain. Bracelet = STR+2 / DEF+2 (equip preview 61→63 / 59→61).
- [RD leg02] Blue door (84): `Z` at it → "Suddenly, Adol's sword…" scene (~300 frames), then walk N into 85. Geis
  triggers walking E in 85 at x≈−10; Normal 141 HP. The duel ends at **Geis 1 HP** (won) or **Adol 1 HP** (lost) — no
  game over either way; HP refilled after; Adol stays in 85. Flags: 179 (0x579d94) = 1 either way, 180 (0x579d98) = 1
  only when won.
- [RD leg02] Only one sword in this leg: sword switch (`s d 1 2 3`) can't be exercised until Brillante.
- [RD nightmare-extras] **89 "Undersea Exit" difficulty spawns**: from the Coast (100) W exit → 99 → its exit 2 (x 2.4–7.4,
  z −5…0, reached from the lower area S of it) → 89 at (0, −7.5). Walking to (0, −3.4) fires S_2508's trigger: 9 kind-71 bugs
  (CAST_M670, 80.5 HP) drop in over ~110 frames, then on Nightmare 2 kind-26 Simi insects (CAST_M220, **331.2 HP** each:
  `simi_hp`) from y 15 at (0, −4) / (−1, −3). Lv8 (leg-03's No.08 `Port Rimorge - Coast`, Livart): ground combos 0 damage,
  down-thrusts 1, a Simi hit ~73 → dead in ~150 frames. Lv24 (leg-06's No.18, Rainbow Fragment worn instead of the Galba
  Hand, STR 158): 26 a hit, both dead + all bugs in ~720 frames (HP 195 → 105); `simi1_kill` (var 0x5a) 0 → 1 the frame
  after 175 dies, `simi2_kill` (0x5b) on 176's. Whether the Rainbow is needed here was not isolated.

## 4. Coastal Road → Port Rimorge
1. Coastal Road: scene with Xaxon + Lloyd; W/N, 💾, on to **Port Rimorge**.
2. 🔑 Leav's shack (down the stairs from the entrance, SW lumber building): upgrade **Livart → Lv2** (5 Emel) — sword magic `Maelstrom` unlocks (C).
3. Shops: Croix (items, by the stairs), Rose (gear, castle-like building). Too poor for now.
4. 🔑 SE-most hut in the lower town: **Raba** → ask everything → **Map of Canaan**.
5. 🔑 E past the inn, green-roof house: **Baslam** (talk twice; wants Zemeth found).
6. 💎 Side: Letter to Baslam chain → 30 G + Seed of Power (`side-content.md` §1). Must be done before beating Zonplas [CS].
7. Exit E, 💾. Target **Lv9**.
- [RD leg03] Maps: Port Rimorge = 103 (arrive at the top, (−16, 30)); Leav = 116 "Emelas Workshop" (door (−19, −2) sits on a
  raised step: jump onto it), Rose = 117 "Armor Shop" (door (10, 9)), Raba = 122 "House 3 South", Baslam = 113 "Mansion
  Hall" via 112 "Mansion Entrance" (door (9, 14), upper level E of the inn; Lloyd is in 112), 109 Hotel Bar, E exit →
  95 "Plains 1~Rimorge" → 92 Canaan Plains 1. **Croix is not a building**: the blue-awning stall at the foot of the stairs
  (≈(3, 8), next to Rose's door); Sa'ud stands beside it and answers first from most spots.
- [RD leg03] Leav/Rose/Croix: the first talk is a greeting (Leav: intro; Rose: "I haven't seen you here before"); talk
  again → `Talk` / `Temper sword` (Leav) or `Buy/Sell` (shops) / `Stop talking`. Leav lists only owned swords (Livart).
- [RD leg03] Raba talks on entering (long scene), then `Talk` / `Ask a question` / `Stop talking`; 7 topics (+ `About Ur`
  after the first); `Stop talking` → "Obtained Map of Canaan." (item 67). Baslam: two talks, no item.
- [RD leg03] The E monument is in map 95 at (3, −10): place name `Port Rimorge - Plains`. Canaan Plains 1 (92): 16
  kind-23 animals (55 HP) + 4 kind-30; at Lv8 a ~2000-frame fight from 46 to 105 HP lost ~60 HP, Exp +1500, 1 Emel.

## 5. Canaan Plains
1. Grind (animals hit hard): **Lv11–12**, **47 Emel** → back to Leav: Livart → Lv4 (13 then 34 Emel). Buy **Round Shield** 410 G + **Ring Mail** 670 G (strongly advised before the mountain).
2. N, exit W, far W across the shallows, S then E → 💎 Wild Fowl Meat. Path N here → Limewater Cave entrance: **touch its 💾 now** (warp target later).
3. Back E, N → ⚠ poison enemy + shelled foes. At the bridge: ⚠ path W = Piana-Pius (not yet). Cross N, keep N → mountain.

- [RD leg04] Maps: Canaan Plains 1 = 92 (N exit → 93 Canaan Plains 2; W exits → 94 "Plains 1~Cavern", the shallows);
  94's N exit (≈(−16, 35)) → 162 "Cavern Entrance" = Limewater Cave: its monument at ≈(5, 7.5) (place `Limewater C. -
  Entrance`), Gazel (an NPC, actor kind 114) stands at (0, 18.5) and talks about Agu / the dark. 93's N exit (0.9, 59.8)
  → 96 "Plains 2~Grana-Va" → 138 "Grana In Entrance" (mountain maps 138..160: 158 Peak Altar, 160 Grana Boss); 93's W
  exit → 97 "Plains 2~Queen Bee" (→ 98 Beehive). Drops: gold is credited at the kill (+4 per animal); **Emel (item ids
  0x44..0x48) and Chito Nuts are pickups** — walk over them (GoXx sub 1, pool 16; they vanish ~690 frames after the
  drop). ≈0.5 Emel per kill in Plains 1. Exp per animal falls with level (151 at Lv8, 105 at Lv10, 52 at Lv11): the
  Plains stop paying at Lv11. Level-ups refill HP to full.

## 6. Grana-Vallis Mountain
1. 💾 at the entrance. Target **Lv16** + **88 Emel** → Livart Lv5.
2. ⚠ exploding stones (big EXP, hit hard); hide in black wall holes. Up NE; W branch → N → 💎 Herb. Back, exit SE.
3. Jump gaps E; over bridge; take the upper far-E exit (lower N exit = dead end).
4. Climb NE through the stones; on the way S/E fork → 💎 **Accessory Slot**. Top → E room → N → exit W → 💾. Grind to **Lv19**.
5. S outside, W over bridge → room with ground-type enemies (down-thrust only). Higher W ledge → 💎 **Banded Mail** (equip). Exit N.
6. Fork room: N → stones guarding a chest → 🔑 **Wing of Alma** (warp to touched monuments; now usable). Back, exit W → scene: boy **Ur** — down-thrust the ground foes to save him. Exit S, go E.
7. First drop-down → E → 💎 **Rehdan Shield**. Back up, E across, N past holes → NW exit. Drop right → 💎 **Blue Tabula**. Exit S, SW without dropping → 💎 **Sylphen Boots**.
8. Back up, N, outdoors, E over bridge → 💾. On to the **Altar of Brillante**. Be **~Lv20**, heal readied. Take 🔑 **Mirror Fragment (1)** → ⚔ **#3 Zonplas**.
9. 🔑 Take the **Brillante Sword** (sword switching now works). Wing of Alma → Port Rimorge.

- [RD leg04] Maps (record: name): 138 Grana In Entrance (monument on a raised stone, (0.2, 0.2); walk round it to the N
  exit) → 139 Inside 1 (kind-37 "stones", 73 HP, ~285 Exp at Lv11–13, up-thrusts work; E ledge → SE exit) → 141 Outside 1
  (long gap path E, upper exit (97.5, y16) → 142; lower N exit → 156) → 142 Inside 3 (kinds 37/38/40; 38 = 36 HP, 40 = 73 HP
  give 1,100–2,100 Exp at Lv13–14 — the best grind) → 143 Outside 2 (climb NE to y≈35 → 144) → 144 Inside 4 → 145 **Inside
  Midway** (monument, place `Grana-Vallis - Midpoint`) → S 146 Outside Bridge 1 (6 kind-38 on the bridge next to the
  monument: ~660–790 Exp each at Lv15) → W 147 Inside 5 (kind-25 ground foes, 81 HP; **Banded Mail** chest on the W ledge
  (−7.5, 4.5, 1.5)) → N 148 Inside 6 (fork; chest on the E ledge (6.75, 4.5, 0.75) = **Sylphen Boots**, not the Wing) → N 149
  Inside 7 (14 kind-38 around the **Wing of Alma** chest (−2.9, 0, 3.85)) / W 150 Inside Ur (Ur scene: 4 kind-25; down-
  thrust = jump, Z on the 18th frame after X: 24 dmg) → S 151 Outside 3 (**Rehdan Shield** chest (73, 6.5, 9.2) down on
  the E shelf; climb to y≈36 → 152 Inside Hole (holes drop to 149) → N 153 Inside 8 → 154 Outside Bridge 2 → 155 **Inside
  Save** (monument on a raised platform NE, place `Grana-Vallis - Peak`) → 158 Peak Altar: climb the terraces NE to a
  pillar (≈(28.5, y17, 58)), drop S onto the round altar; the Mirror Fragment glows at its centre ≈(28.6, y12.7, 50.2):
  Z → `Obtained Mirror Fragment.` → Jue's voice / scene → 160 Grana Boss (Zonplas). Chests are GP_MESH objects (pool 12),
  not actors. The Accessory Slot (143) and the Blue Tabula (156?) were not taken.
- [RD leg04] **Wing of Alma** (item 57): Inventory (`D` from the Equip tab) → the feather in EVENT ITEMS → `Use this
  item?` Yes → "The Canaan Islands" map: the cursor (s32 0x5b1a94) walks the touched places by direction (0 Rehdan,
  2 / 3 unlabeled boxes, 4 Port Rimorge, 5 Grana-Vallis, 6 Limewater Cave; `Z` on an unlabeled one does nothing) → Z → the
  place's monuments (`Plains` / `Coast`; `Entrance` / `Midpoint`) → Z → ~260 frames → arrive beside that monument
  (control locks ~100 more frames). Coast (map 100) arrives at (0, 0); Rimorge is reached through its exit (11, −29)
  into the town's top.

- [RD leg04] After Zonplas: Wing → Port Rimorge `Coast` → walking into town from map 100 starts the Ur + Raba scene
  (Adol is moved; ends inside Raba's house, map 122). Leav's list then shows Brillante (Lv1, next 5 Emel).
- [RD leg15] **CORRECTION §6.7 (Blue Tabula)**: it is **149 "Inside 7" BOX2 (9, y4.5, 1.5)** on the upper ledge, not in 156 (156
  / 157 have no chest; Grana chests by .SOB: 140 BOX1, 143 BOX1, 147, 148, 149 BOX1 + BOX2, 151). Reached through **148's
  exit 2** (19.4, y6.4, 35.3) → 149's ledge (16.5, y4.5, −8): in 148 climb onto the E ledge (y4.5) with dash jumps from ≈(6, 6)
  (`DRX` / `URX` + `R*3 .*15 RZX*12`), then N along it (x 18–19). 149's ledge has kind-38 stones. Chest: Z facing `L` from
  ≈(10.3, 1.2). From the Grana `Midpoint` (Wing, 145): S 146 → W bridge → 147 (N up x≈0) → 148. ~3,300 frames.
- [RD leg15] **143's Accessory Slot** (§6.4, never taken before) = 143 BOX1 (45, y15.2, −15): from the Midpoint 145 → exit 1 →
  144 → its S exit (0, −20) → 143 arrives high at (45, y33, 11.5); a scored search (`py // 3` in the cell) descended to the
  chest in ~930 frames; Z facing `R` from ≈(43.4, −14.4). Adol now has **5 accessory slots**.

## 7. Port Rimorge / Rehdan Village (interlude)
1. Scene with Ur + Raba. Leav: **both swords Lv5**; buy **Magic Talisman** 1,300 G.
2. 💎 NW out of town: Xaxon → kill the new monsters W → report → Lloyd (Baslam's house) → **Thief's Glove**. Window: after Zonplas, before Ud-Meiyu [CS].
3. Warp to Rehdan. Moonset Shore: talk to Isha. Village: Ord's house (N), then Olha (talk twice, show the fragment) → **Seed of Defense**.
4. 🔑 Mythos Path: Brillante opens the **big red gate** (north wall of Geis's arena). Go W → Ruins of Lost Time.

- [RD leg05] Leav (map 116, talk from ≈(2.3, 0.5) facing L): `Temper sword` → list (cursor s32 0x5b53c0: 0 Livart, 1
  Brillante) → Brillante 1→2 (5 Emel), 2→3 (13 Emel): 26 → 8 Emel. Magic Talisman (1,300 G) not affordable at 824 G;
  Xaxon side quest skipped. Wing of Alma used from inside Leav's shop works.
- [RD leg05] Wing → Rehdan (warp_cur 0) → arrive map 22 (−8.7, −1.6). Olha = Altar Room (map 17, Olha at (0, y8, 127)):
  1st talk = greeting, 2nd talk → `Adol gave a Mirror Fragment…` → Seed of Defense (item 24) ~950 frames of text later
  (count −1 → 1); used from Inventory → 0. Isha / Ord not visited (not needed for the gate).
- [RD leg05] Wing → Rehdan's 2nd place (Fountain of Prayer) → map 39 (5.1, −21.7); N exit → Mythos 81 → 83 → 84 → 85 (Geis's
  arena). Red gate: walk to (0, 4), `U` + `Z` → `Suddenly, Adol's sword…` scene (~500 frames, Z through) → N exit → 90
  "Undersea Yellow Door" → its W exit (−11, 0.5) → **58 Ruins Entrance** (arrive (10.5, 7)). Monument ≈(1.5, 13): walk in =
  heal; `UL` + `Z` = save (place `Ruins - Entrance`). Maps 58..75 = the Ruins (59 Stairwell, 60 Collapsed Hall 1, 61 Fall 1,
  62 Odd Room, 63 Statue Hall, … 66 Manju Room, 70 Treasure Room, 72–74 Damage Side/Room/Hallway, 75 Boss Font).
- [RD leg05] 60 Collapsed Hall 1 (arrive (15.5, y6.6, −9.5) from 59): walkways over a void; falling = map 61. Kind-24 =
  the **laser enemies** (93 HP, a horizontal purple beam, ~44 damage a hit at Lv19 / DEF ~110): ground combos do **0**
  (no damage), only down-thrusts land (8–18, criticals). Getting hit and landing hits both add 50 to the worn sword's
  gauge (code: `ghit.c` hit_player, `gdamage.c`), full = 3000 for every sword.
- [RD leg05] CORRECTION (the "0 damage" cause, in state): kind-24 DEF = 151 (STR 151, 93 HP), kind-15 (90 HP, Odd Room)
  DEF 137. Damage = pow(STR, .66) × (STR − 0.98·DEF + 10 + atk_add) / 22.92 (0x46ce00): Adol Lv19 STR 119 (Brillante
  Lv3) / 123 (Livart Lv4) does **0** with ground combos; only criticals (+10 STR, ×2) and up/down-thrusts (atk_add)
  land (8–18). A kill: 406 Exp, 22 G at Lv19 (~2,900 frames, ~130 HP lost). Arriving at the leg-4 end state (Lv19, swords
  Lv4/3, 8 Emel) is far below the guide's "both swords Lv5" — the Galba Hand (STR +10, DEF −10) first.
  A landed hit adds gauge only with damage > 0 (`gdamage.c`); a hit TAKEN adds 100 (2 × 50).
- [RD leg05] Room objects: chests are GoMesh (pool 12, `u32(0x559d38+12*0x24+8)` live[]; position at obj+0x50/54/58).
  60: chest (−22.5, y−5, 16.5) = **Wild Fowl Meat** (drop off the N walkway at x≈−1, z≈15 to the y−3.9 path, W, jump
  the gap at x≈−18). Falling off anywhere → 61 Fall 1 (17 kind-24). 61's W exit (−36, −15.7) → 62 Odd Room (kind-15 ×13,
  kind-24 ×2): chest (−10.25, y2.75, −8.25) = **Herb** (open facing U); climb to its upper exit (17.5, y23, 0.9) → 60.
- [RD leg05] **Heavy Belt**: on 60's N walkway walk E to (32, 51) (just W of the door to 63), `D` off the edge where
  the spike is missing → lands in 61's high ledge (23, y5.8, −11.3); chest (20, y4, −11) (open facing L). The ledge's
  only way out on foot is 61 → 62 → climb; the Wing of Alma (map cursor: 1 Fountain, `U` → 0 Rehdan, `U` → 3 Ruins
  of Lost Time → `Entrance`) back to 58 is quicker and heals at the monument.
- [RD leg05] 60's N walkway E end → 63 Statue Hall (= the guide's spiked laser corridor: kind-20 ×5 DEF 154, kind-24 ×3)
  → E exit (76, 22.8) → 64 Collapsed Hall 2 (arrive (−25, y−2.9, 2.3); exits 71 E (73.9, 2.1), 69 NE (61.5, 33.7), 70 NW
  (4.5, 33.7)). The **4 pillars** = a 2×2 fall box at (35.1, y−11.5, −9.9) (the exit list's 65 kill-box #6): a dash-jump
  search into it → 65 Fall 2, landing on a high ledge (21.9, y18.3, 3.3) beside the **Galba Hand** chest (23.15, 17.25,
  3.25; open facing R). Equipped: STR 121 → 129, DEF 129 → 117 (preview `121↑129 / 129↓117`). 65's floor (y≈0) has
  4 kind-32 (48 HP, **DEF 99**): ~2 combos each with STR 129, **423 Exp** each — the first enemies here Lv19 can kill.
  65's other exits: 66 (22, y19.6, 19.4) = Manju Room (Majunun, skipped: no fresh save there), 64 (−11.1, y16.6, 42.6).
- [RD leg05] Brillante's magic (C, full gauge) = motion 268: Adol bursts in flames around himself (strip f31972–32036);
  the gauge (f32 0x57a0cc) 3000 → 0 the frame it fires. Short range: kind-21 ~4 units away took nothing.
- [RD leg05] Kind-32 kills drop **Emel** (8 → 68 after 3 kills, picked up walking) and ~22 G each. Wing → Port Rimorge
  `Coast` → town; Leav: Brillante 3→4 for 34 Emel (`Lv. 3→4`, `STR+ 37→44`, `Sharpened the sword. Gained Flame
  element.`; STR 129 → 136). **Croix** answers from (1.59, 8.26) — where walking at the stall's left front stops — facing
  `U` + Z (`Croix` `*sigh*...`), then `Buy/Sell` (2nd row); bought 2 Herb + 1 Honey (912 → 12 G).
- [RD leg05] Route through 64 per [CS] (clearer than [ABF] here): from the W door jump the gap E, then a U — S, E past
  the 4 pillars' S side (≈(40, y−2.2, −19)), N — to the E exit 71 (73.9, 2.1) "Connecting Room" (a ring) → 67 Collapsed
  Hall 3 (huge stairs, **Bloody Nail** behind them) → 69 Passage → ends on 64's N edge at the **Accessory Slot** chest
  (GoMesh at (63.5, y−4, 27.75)); 64's other odd mesh (32.75, y−4, 15.75) = likely the Capla Water chest. Then N of the
  stairs → passage → 72–74 lava rooms (floor 4 dmg × 5/s; hug a wall) → monument → 75/80 boss.
- [RD leg05] 71 Connecting Room: arrive (−14, y−0.2, 4); a kind-32 (Exp 423) + a kind-46 Zecros (99 HP, DEF 167); E exit
  (18.8, 4.3) → 67 Collapsed Hall 3 (arrive (−22.5, y1.6, 0)): exits 72 N (0, y19.9, 116) = lava rooms / boss, 69 W upper
  (−28.2, y7.8, 26.7), falls → 68. Bloody Nail chest = GoMesh (6, y5.5, 28.25), right of the big stairs; the top of the
  stairs is at y≈12 (z 18–26).
- [RD leg05] 67: walk E along the z≈0 walkway to (−1, 0), then straight N up the central stairs (x≈−1) → top y 12 at
  z≈30; a Zecros (kind 46, DEF 167) on the bridge at (0, y11.3, 31.8) hit for **62** in one go (71 → 9) — jump past it;
  bridge N → 72 (arrive (0, −41)): 3 Zecros + a kind-32, W exit (−28.5, −0.3) → 73 lava room (arrive (14.5, 4.25);
  2 kind-21, 2 Zecros; W exit (−18.8, 4.3)) → 74 (arrive (10.5, −32); 8 Zecros + 3 kind-21 down a corridor; N exit
  (0, 19.9)) → **75 Boss Font**: monument (GoMesh (0, 0, 11); walk in from the S = heal; facing `U` + Z = save, place
  `Ruins - Depths`), N exit (0.1, 19.6) (walk round the monument's E side) → 80 "Ruins Boss": a hex path N over lava.
  Searches got through 72–74 at Lv19 with 168 HP, arriving with 30–51 HP each time.
- [RD leg05] Grinding for Ud-Meiyu (not done in leg 5a): kind-32 Geidoirs (48 HP, DEF 99, 423 Exp at Lv19, sometimes
  ~20 Emel) are the only Ruins enemies Lv19 kills: 4 in 65, 1 in 71, 1 at the W end of 72. **68 Fall 3 Mark** (fall off
  67's lower walkways; NOT from the spiked bridge) = a hex hill with 7 kind-32 and an exit back up to 67 at (0.2, y20, 33)
  — a respawn loop, but there a white one took `0` and hit for 38 ([CS]: they drop their guard only after ~6 hits in a
  row); untested further. 65's floor → back up to 64 was not found by searches (hex pillars; py ≤ 8.5 of 16.6): leave by
  the Wing. Wing targets: Ruins `Entrance` (seen) and presumably `Depths` (75 touched; not yet seen in the Wing list).
- [RD leg05] Equip: Accessory slot's list = 5×4 grid (Wooden Bracelet row 1 col 1, Sylphen Boots row 4 col 3); Bracelet
  worn → STR 119 → 121.
- [RD leg05] (5b) **Wing → Ruins of Lost Time lists `Entrance` and `Depths`**: `D` + Z on the place list = **Depths**
  (map 75, arrive (0, 5.9) beside the Boss Font monument; control locks ~200 frames). Port Rimorge's first place =
  `Plains` (map 95, arrive (−4, −12)); its W exit (−36.6, −33.4) → town 103 → Leav's door (−18.9, −1.6) (a walk search
  from the town's E edge: ~1,000 frames; `rd walk` straight W stalls at (3.8, −1.3)). Wing map cursor moves are by
  geometry, not symmetric: from Ruins (3) `R` → 4 Port Rimorge, `U` → 2; from 4 `D` → 3; Grana (5) `D` → 6 → 4.
- [RD leg05] (5b) **Exp curve** (0x42ecf0, constants 0x578b10 = 150, 0x578b14 = 18150): Exp for level L+1 =
  Σ_{v<L} (150 + v/59 · 18000): Lv20 55,019 · Lv21 60,966 · **Lv22 67,218** · Lv23 73,775 · Lv24 80,636 · Lv25 87,803.
  A kill's Exp (0x46c980 → 0x46c8d0) = base (actor +0xE8) × 1.2^min(3, enemy Lv − Adol Lv) above, ÷ 2^(Adol Lv − enemy Lv)
  below. Geidoirs (kind 32) = Lv 24 (+0x100), base 245, 20 G → 423 Exp up to Adol Lv21, 352 at Lv22, 294 at Lv23. A
  **level-up refills HP**.
- [RD leg05] (5b) **Geidoir guard** (gdamage.c `hurt_actor`, kind 32): a hit does damage only while the Geidoir's motion
  cue (actor +0x950 = spr +0xE0) is ≥ 14. Each hit on it while guarding (its motion 300 / 4) adds 5 to the cue, which
  decays ~1 per 5–6 frames: 3–4 hits inside ~30 frames, then the next hit kills (48 HP, STR 136–154 vs DEF 99). Their
  rolling charge hits for 38 (Adol DEF 117). Searches with `(Z*2 .*6)x6` combos and avoid = no damage: ~600–1,400 frames
  a kill.
- [RD leg05] (5b) **68 Fall 3 Mark grind loop**: from 67's stairs top (0, y12, 62) a short walk S/E falls into 68 at the
  hill top (0, y16.6, 3.8). Walking `D*200` from the top entry (0, y18.8, 26.2) to the floor (0.5, y0.8, 2) takes no
  damage; the 4–5 Geidoirs on the lower tiers come to you (the 2–3 on the y10.3 tier stay guarded). 68's exit (0.2, y20, 33)
  is reached by a jump-climb search (~820 frames from the floor) and lands in 67 at (24, y1.6, −13) **inside 67's own
  68-exit box** — `D` re-enters 68 at the top with **all 7 respawned**. A pass (descend, 4 kills, climb) ≈ 3,000–3,500
  frames, ~1,700 Exp; Emel came +30 per pass (picked up walking): 34 → 184 over ~26 kills. Lv19 → 22 in ~24,000
  frames. Bloody Nail chest (67, GoMesh (6, y5.5, 28.25)): a search from the stairs top reached it in ~1,150
  frames (dash jumps); its popup closed only ~250 frames after opening (Z*12).
- [RD leg05] (5b) Leav's choice menu right after `Temper sword` closes (X) ignores `D` for ~60 frames: a `D` + Z sent at
  once picked `Temper sword` again (red `Insufficient emel.`). Wait ~60 frames, then `D` → `Stop talking`. Brillante 4→5
  (88 Emel): STR+ 44→52 (STR 146 → 154 at Lv22); Livart 4→5 (88 Emel) too. Shop prices (item +0x20): Herb 400 (heals 100),
  Honey 100 (50), Chito Nut (20), Wild Fowl Meat (180); Blue Potion 300 HP.
- [RD leg05] (5b) The Accessory Slot route: 67's 69 exit (−28.2, y7.8, 26.7) was not reached from 67 by a 100 s search
  (best ≈17 units short, upper level); 69 is presumably entered from 64's side. Not taken.
- [RD leg05] (5b) After Ud-Meiyu: 80 freezes ~400 frames (Z taps end it) → 79 "Ruins Boss Defeated" (arrive (0, 17); a
  ~480-frame script, then N exit (0, 92.3)) → 77 "Ruins Galba Tank" (straight corridor N, z −108 → 33.9, no enemies) →
  78 "Ruins Zemes Front" (N up to (0, y17.9, 58.6)) → **193 Zemeth Sanctum** ("Zemes Outside": stairs and ledges N; a
  search found the way up in ~1,500 frames; going back S the ledge at (0.3, y7, −13.5) needs a jump-down search) → its N
  exit (0, y14.5, 44.5) → 194 "Zemes Inside": the statue scene walks Adol to (0, −2) by the statue and plays voiced
  subtitles (`...You have come far, brave warrior...`) for ~3,000 frames — Z does not skip them — then a GoWndText
  (f56038 in leg05b: wtext 1) closes with Z; control returns. 194's statue sits in a pool: from the N half go round its
  W side (waypoints (0, 21.6) (−3.3, 19.2) (−10.7, 17) (−13.9, 6.5) (−7.3, 2.9) (−3.8, −0.7)) → N exit (−0.1, 46.9) →
  **195 "Gold Sword Shrine"**: the **Ericcil** on the right stand (kind-160 actor (4, y2.3, 18)); a search reached Z
  range at (2.6, 16.5) → `Obtained Ericcil.` (popup; item 2 count −1 → 1 when it closes; sword[2] Lv1, STR+ 18:
  STR 123 worn). Geis: walking back S through 193, stepping on (−2.6, y10, 18.5) opens a text window
  (`Young Man's Voice`, ~1,150 frames of Z) — no Geis actor was seen.
- [RD leg05] (5b) **The Wing of Alma says `Nothing happened.` in 193 / 194 (Zemeth)**; it works again from 78 "Zemes
  Front" (→ Ruins `Depths` monument: heal + save). Saved No.17 (page 3 row 1) there: `Ruins - Depths`, Lv23.

## 8. Ruins of Lost Time
1. 💾 entrance. W, down long stairs → huge room (⚠ edges). N, drop → 💎 Wild Fowl Meat (left). Drop off the edge; W room top-left → 💎 Herb. Climb, go E.
2. Before the door E, drop S where a spike is missing → 💎 **Heavy Belt**. Back up, enter the room E: long spiked corridor with laser enemies = **grind spot**: **Lv24–25**, **6,200 G**, **460 Emel** (jump while running; down-thrust).
3. Warp to Rimorge: **both swords Lv6**, buy **Breast Plate**. Warp back, continue E.
4. Next room: jump, kill, **dash jump** E; normal jump onto the grey pole; dash jump E; dash jump N → 💎 Capla Water (hard; falling = long walk back).
5. Return; first fork right, jump, E to 4 pillars on the right: dash jump into their middle → drop → 💎 **Galba Hand**.
6. 💎 (optional, risky) from there dash jump N + jump again → Majunun's room: grab **Eldian Orb** at the top and flee (you will die; Retry puts you back in the room) [ABF].
7. Back to the 4-pillar room; far SE: jump N, dash jump N → 💎 **Accessory Slot**. N, then N/E → zoomed-out hall: dash jump blind into the gap behind the big stairs → 💎 **Bloody Nail** (equip).
8. Up the huge stairs, N past 2 lava rooms → 💾 Silver Monument. N: take 🔑 **Mirror Fragment (2)** → ⚔ **#4 Ud-Meiyu**.
9. N several screens → **Zemeth Sanctum**: statue scene; N one screen → 🔑 **Ericcil Sword** (right stand). Meet Geis again, follow N, talk.
10. Warp to the Ruins entrance, exit E: Ericcil opens the N gate → 💎 **Rainbow Fragment** (reveals hidden things/lights dark) + **Red Tabula**.
- [RD leg06] The "N gate" is in **90 "Undersea Yellow Door"** (58's E exit (15.1, 7.2) → 90 at (−5.5, 0.5)): 4 kind-1
  door actors at z 12.3; walk to (0, 10.5), `U` + Z. It opens only with the **Ericcil worn** (`3`): with Brillante worn
  the same Z gives a short text and nothing else. Worn: `Suddenly, Adol's sword resonated with the door...` (~450 frames
  of Z) → the door actors vanish → N exit (0.1, 14.9) → **91** (a small room, two chests = GoMesh (−3, 4) **Rainbow
  Fragment** (item 34) and (3, 4) **Red Tabula** (item 53); open each from z≈2.3 facing `U`). The Rainbow Fragment is an
  **accessory** (Equip → Accessories grid row 2 col 1: `Illuminates the dark and reveals what the naked eye can't see`).
- [RD leg06] **Grind for Emel at Lv23–24 / STR 157** (Brillante Lv5 + Galba Hand): **62 Odd Room**'s floor kind-15s
  (90 HP, DEF 137) die in ~100 frames each and each drops **5 Emel** (a pickup; walk over it) + 22 G; 61 Fall 1's floor
  kind-24s (93 HP, DEF 151) now die too (~300–400 frames, 5 Emel, 22 G, 235 Exp at Lv23). Loop: clear 62's floor
  (~7 kills), step out its W-side exit to 61 (arrive (−31, −15.75), right beside 61's exit back) and straight back in:
  both rooms respawn. 8 → 268 Emel and 694 → 2,080 G in ~15,000 frames (f4.8k–f20k). The 62 enemies on the upper
  tiers (y 11–21) and 61's on the y 4 ledges were never reached. Adol died once mid-loop (HP 74 → 0 to two lasers,
  rewound): keep a heal readied and the avoid at hp < 90.
- [RD leg18] **§8.5–6 in state (the 4 pillars → Majunun's room)**: Wing → Ruins `Entrance` 58 → 59 → 60 (the x≈0 corridor has a
  gap at z≈16: `UX*16` over it; falling = 61) → 63 (the spiked corridor z≈22.8, lasers: short searches E) → 64. The pillars' fall box
  is 64's exit 6 `饅頭部屋` = x 34.05–36.05, **y −14.95…−7.95**, z −10.85…−8.85 (`rd ram R dwords "u32(0x57980c) + 252*6" 20`: box
  +0x08, origin +0x20); the catch-all fall (exit 5, y below −15.25) goes to 65's floor instead. From the W walkway's E edge (25.9,
  −9.9; walkway ends x≈27) a dash jump `R*2 .*3 ZX*2` only reached x 30.5 before dropping (4.6 units), and every jump / dash search
  fell short. What worked: **Ericcil (`3`) rapid taps `Z . (Z .)x12` facing +x** = the lightning dash (motion 274) carries Adol 10.8
  units off the edge onto the **E pillar's top** (36.6, y−5.7, −9.9) — the pillar tops are walkable (`b`/`c` on the walk map) —
  then `L*8` steps into the middle → 65 at (22, y25, 3.3), the Galba Hand ledge. Ledge → 66: `U*2 .*3 ZX*2 .*45 U*2 .*3 ZX*2`
  (two dash jumps N, ~140 frames; a lightning dash N fell short to the floor). In 66 the **Eldian Orb** BOX1 (0, y0.8, 9) sits on a
  y+1 block behind Majunun: reached from the side block (0.9, 7.9) facing it (a search, ~150 frames; `Obtained Eldian Orb.`, item
  35, `eldian_orb`; accessory grid index 7). Leaving: 66's S exit (0, −7) → 65 high ledge; the Wing works from 65.

## 9. Port Rimorge (upgrade stop)
1. Buy Breast Plate (if not), **Kite Shield** 4,600 G; all three swords **Lv6** (one to 7).
2. 🔑 Baslam → **Grattheos Talisman** (deep-water movement). Inn: Auguste reads tabulas; 💎 Agu trades Capla Water → **Emel Mallet** (take it).
3. 🔑 Raba's hut: bridge repaired; talk to Isha + Raba. Warp to Rehdan Village.
- [RD leg06] Leav: Brillante 5→6 (**230 Emel**): `Lv. 5→6`, `STR+ 52→59`, `Sharpened the sword. Increased Explosion's
  power by 1 level.` (STR 157 → 168 at Lv24); Ericcil 1→2 (5) → 2→3 (13). Leav answers from ≈(2.1, 0.2) facing `D`
  (the kind-94 actor at (2.3, −1.0)), not from (2.3, 0.5) facing `L`. 2,080 G was short of both the Kite Shield and the
  Breast Plate: bought the **Magic Talisman** (1,300 G); Rose's list shows the Round Shield as `---Sold Out---` (bought
  in an earlier leg); Z on an unaffordable row (Breast Plate) opens no box. Rose answers from ≈(0.7, 4.1) facing `U`.
  The sell list holds only consumables (Honey sold: 50 G); accessories / armour are not sellable there.
- [RD leg06] **Baslam** (113 Mansion Hall: 103 → door (9, 14.1) on the upper level → 112 → its NE exit (5.5, 5.5) → 113
  arrive (12.5, 12.5); Baslam = kind-93 actor (15.9, 14.2)): talk from ≈(14.4, 13.6) facing `UR` → ~700 frames of text
  → `Received Grattheos Talisman.` (item 59). Inn 109 Hotel Bar: Agu (kind 137, (16.8, −10.8)) and Carmine (kind 112,
  (19.6, −14.5)) answer; Auguste was not found (kinds 109 / 113 behind the bar tables, not reached); skipped.
- [RD leg06] **Raba's hut** (122, door (16.5, −18.2) on a step: jump in): entering plays Isha + Raba's scene (~1,400 frames
  of Z) — the bridge talk; nothing else needed.

## 10. Woods of Quatera (NW) / Windseeker Heights
1. Moonset Shore: wade W → 💎 Capla Water. Fork N, then the NW path (jump the spears).
2. W; where the path turns N, keep W → 💎 Limurian Shroom. N, NE fork → 💎 **Runed Earring**. W (⚠ red enemies), NW, N; fork E → 💎 Wild Fowl Meat; W to an open fork.
3. NW room: ⚔ **#5 Gaposdhala** (miniboss; [CS] = no reward, likely optional). Back one screen, exit NE → **Windseeker Heights**.
4. Olha at the altar (talk twice) → **Seed of Power**. Grind: **Lv30**, all swords **Lv7** (600 Emel each). Back to Rimorge, upgrade.
- [RD leg06] Maps: Village Entrance 22's **W exit** (−77.4, −6.6) → **25 "Woods Beach"** (arrive (31.9, −10.1); kinds
  14 / 22 / 27): its S exit (−13, −45.9) → **32 "Moon Beach"** = Moonset Shore (S exit only; kinds 146–149 = fish);
  its N exit (−23.8, 46) → **26 "Grave Road 1"** = the NW Woods (arrive (18.1, −52.1); kinds 55 (152 HP), 18 (plants),
  28, 34 (high), 75; N exit (−21.9, 64.3) → 27 "Grave Road 2"). 33–37 "Moon Beach Night" / "Alma's Grave …" and 40–56
  "Grave …" are presumably Windseeker Heights / later.
- [RD leg06] Moon Beach's **Capla Water** chest = GoMesh (−33, y−1.1, 3), W past a cliff; from the beach the water
  W of x≈−22.5 (z −3 .. −10) stopped every search even with the Grattheos Talisman owned (unworn: it is an event item);
  not taken.
- [RD leg06] 26: the path from the S entry runs W to a dead-end alcove (the "keep W" of step 2): chest GoMesh (−23.5, −7)
  = **Limurian Shroom** (item 27); a plant (kind 18) blocks the alcove's mouth (kill it). The way N is E of the alcove
  (a search reached (15, 20) in ~1,200 frames) → NE chest GoMesh (22.1, 37.4) = **Runed Earring** (item 42), opened
  from ≈(22, 35.2). The kind-55s hit hard at Lv24 / DEF 133: 197 → 64 HP over the leg's two chests.

- [RD leg07] **27 "Grave Road 2"** (26's N exit → arrive (−4, −50)): a maze of walkways between deep-water pools
  (kind-55 ×8 (492 Exp each at Lv24), kind-28, kind-34 fliers). Exits: N (−6.2, 64.6) → **34 "Alma's Grave" = Windseeker
  Heights**; W (−43.8, −0.9) → **29 "Flower Room" = Gaposdhala's room**; S → 26. The W exit is NOT reachable from the S
  half (the SW walkway dead-ends at (−26.5, −19.5)); route that worked: S entry → N up the E side to (7, 32) → (16, 24) →
  (8, 8) → (−11, 10) → (−12, 20) → (−20, 21) → (−22, 10) → (−21, 2) → W along z≈0. The E pocket (23, y0, 4) chest =
  **Wild Fowl Meat** (opened from ≈(21.9, 2.9) facing U). Top-down walk map: render `S_0505__S.YCO` (ys-rendering
  extracted data; floor y≈0, water y<0, steps/hills higher) — the drive's searches could not find the route by themselves.
- [RD leg07] **34 Windseeker Heights**: dead end (only the exit back to 27). Olha = kind-88 actor at the altar top
  (3.6, y7.1, 37.3); the kind-1 actor (0, 34.7) is the altar's depression (examine text). Talk to Olha from ≈(4.1, 36.5)
  (first facing DL, then U): the second talk is long → `Received Seed of Power.` (item 23). Gaposdhala need not be beaten
  first. Seed used from Inventory (items grid index 27 = row 3 col 2): STR +1 (base 102 → 103), count 1 → 0.
- [RD leg07] Grind used instead of the guide's Lv30 / 3× Lv7: Ruins **61 / 62** loop at Lv24–25 (STR 168): 15 → 600 Emel,
  ~+7,000 Exp, 934 → 4,102 G in ~41,000 frames; then Brillante 6 → 7 at Leav (600 Emel, STR 178) and 8 Herbs at Croix.
  **Croix** = the stall left of Rose's door in 103: talk from ≈(2.47, 7.29) facing UR (`Talk` / `Buy/Sell` / `Stop talking`;
  the cursor ignores `D` for ~40 frames after the menu opens); list = Chito, Honey, Herb, Wild Fowl Meat, Blue Potion,
  Kamio, Orio, Limurian.
- [RD leg07] After a fresh title Load the camp menu's tab and the Inventory cursor are reset (tab 0 Equip, cursor 20):
  `D` to Inventory, `L` to the feather (cursor s32 0x5aa684: event grid 0–19, items 20+; the feather = 4). The Wing's
  map cursor also starts on 0 Rehdan then. Arriving by the Wing locks control ~220 frames — input sent during the warp's
  fade (or right after) is eaten or cancels the warp.

## 11. Limewater Cave / Canaan Plains
1. Warp to the Limewater 💾 (or Plains → W → N). Dark: equip **Rainbow Fragment**. N, N, E branch → E through rooms → 💎 Wild Fowl Meat.
2. Back to the first fork (W end), N, W through rooms, N. Rock → ledge 💎 Herb. N, E, N → 💎 Herb. Back; NE, E ×3 → fork S, W → 💎 **Galba Armor**; back, E, N → 💎 **Galba Shield**.
3. Grind (slimes S of the shield room): **Lv34**, **20,000 G**, **4,620 Emel**. Warp to Rimorge: swords **Lv8**, buy **Silver Armlet** (cancels Galba Armor's poison; buying Rose out → **Rose's Influence** → show Croix).
4. 🔑 Canaan Plains: N, at the bridge go W → ⚔ **#6 Piana-Pius** → chest N → **Bell of Silence** (needed: shelled fliers ahead are otherwise invulnerable).
5. Limewater 💾 → N, N, N, N, E, N, E, N → platform room: W, then N/E → 💎 Wild Fowl Meat. Exit NW, then W → drop into the water → N → 💾 **Midpoint** Silver Monument.
6. From Midpoint back to the drop: S, S, E, E, N, NW, W. Dash jump the gap (or jump via the middle pillar), exit W. Equip **Bell of Silence**, NW; drop, N: kill the shelled bats; platforms N (dash jump to the door ledge) → 💎 **Gold Tabula**. Grind bats to **Lv38**.
7. Midpoint → N, E ×2, 3rd area S → 💎 Herb (SW corner). N ×3; 4th room E, up two coloured platforms → 💎 **Accessory Slot** (black enemies: Rainbow Fragment).
8. Midpoint → N, W (bats), N: waterfall room → behind the falls 💎 Wild Fowl Meat; NE → jump + dash jump E → 💎 **Seed of Defense**.
9. Midpoint → N, E, N, NE, W → 💎 Blue Potion; room N → 💎 Blue Potion. W through the long foggy grass room; at the ledge go S (don't drop); E door: dash jump → 💎 Capla Water.
10. Optional: S from the room before the Capla Water → ⚔ **#7 Noodollon** (miniboss, no reward [CS]).
11. 🔑 Back N to the left ledge, drop, N, N at the fork, long path → **Cave Lake**.

- [RD leg08] **Limewater maps** (record = 162 + the s_55xx number − 5500): 162 Cavern Entrance (monument E of (4.5, 7.3):
  walk in = heal, facing **`R`** + Z = save — not L / D as leg 4 wrote) → N 163 Corridor 1 (one record, several segments
  joined by internal exits: start → (−1.6, 51) → the e2 room; its N exit (−0.1, 154) → 165 South Lake, its NE exit
  (34.6, 154) → the E segments → (154.4, 105.6) → 164) · 164 "Treasure Room" = six separate chest alcoves, each entered
  from a different map (from 163, 168, 170, 174, 179, 180) · 165 South Lake (W half via the internal exit (−35.8, −25.5);
  W exit (−121, −28) → 166 West Lake; NE → 167) · 166 (Herb on a rock (0.25, y4.4, 66.5): a jump-climb search reached its
  top; N exit (20.8, 118) → 168) · 168 North Lake (alcove exit (94.4, 36) → 164; E exit (119.9, 56.7) → 167; its N corridor
  is a 4.7-high ledge at z≈48 — 173 / 174 are reached from above, not from 166's side) · 167 East Lake (internal exits;
  NE (34, 94) → 169) · 169 (E part → (160.4, 26.5) → 170 → its alcove exit (25.4, 36.7) → 164). Kinds 51 / 64 / 65 / 67
  (58–59 HP) and 33 (84 HP) swarm the corridors: walking 163 without fighting at Lv27 / DEF 152 went 214 → 0 HP.
- [RD leg08] **Chest contents** (the map's `S_BOXn.XSO`, item id after opcode `03 50 0e 02`; position in the `.SOB`):
  164 BOX1 Wild Fowl Meat (0, −28.75; from 163), BOX2 Herb (28, −30; from 168), BOX3 **Galba Shield** (56, y1.5, −28; from
  170), BOX4 Gold Tabula (84, y3, −28; from 174), BOX6 Blue Potion (127.75, −28.75; from 179), BOX5 Accessory Slot(?)
  (192.75, −31.5; from 180); 166 BOX1 Herb; **167 BOX1 Galba Armor (15, y0, 1.25)** (open from ≈(14.6, 3) facing D);
  171 Wild Fowl Meat; 179 Herb; 180 Capla Water; 181 Blue Potion; 182 Seed of Defense; 183 Emelas Guards; 186 Blue Potion.
  Opened-chest flags 0x127.. (295 Wild Fowl Meat, 296 Herb, 297 Galba Shield, 298 Gold Tabula, …).
- [RD leg08] **Red chests (box_01) on slopes open only from the right height** (0x44dea0: the chest's y − the player's y
  must be −1.25..−0.75): 164's Galba Shield chest (y1.5) did nothing from its front on the floor (py 1.29); jumping onto
  the chest's lid (py 2.67) and Z facing DR toward it opened it. The box script waits ~20 frames before `Obtained …`.
- [RD leg08] The guide's "N, N, E branch → E … Wild Fowl Meat / first fork, N, W, N, rock → Herb / N, E, N → Herb / NE, E ×3,
  fork S, W → Galba Armor / back, E, N → Galba Shield" maps to 163 → 164(BOX1) / 165 → 166 (rock Herb) → 168 → 164(BOX2) /
  168 → 167 → 169 → 170 → 164(BOX3 Galba Shield); the **Galba Armor is in 167** (East Lake), not in an alcove.
- [RD leg08] Galba Armor worn: STR +5 (175 → 180), DEF 152 → 182 with the Galba Shield; poisons at once (status 0x57a0f8
  bit 0, timer 2,400 frames, max HP / 150 = 1 HP every 120 frames) and re-poisons the frame a cure ends it: the Limurian
  Shroom (item 27, Inventory index 31) cured it at f32752, re-poisoned f32753. Harmless in practice (≈1 HP / 2 s).
- [RD leg08] One accessory slot only (the Ruins / Grana Accessory Slots not taken): the Rainbow Fragment replaces the
  Galba Hand (STR −10). Limewater rooms 162–170 were playable without it; swapped back to the Galba Hand for the boss.
- [RD leg08] **Piana-Pius** route: Limewater 162 S exit → 94 → 92 → N 93 → W exit (−59.9, −2.5) → 97 "Plains 2~Queen
  Bee" (weak bees kind 36 Lv12 / kind 31 Lv22: no Exp at Lv27) → its exit (−19.9, 35.7) → **98 "Beehive"** = the boss
  room (boss_on 1 on entry; the Bell of Silence chest BOX1 (1.3, y0, 11) N of the arena, opened from ≈(1.0, 8.8) facing U).
- [RD leg09] **11.5 in maps**: 162 → 163 → 165 → NE exit (31.4, 75.7) → 167 → NE (34, 94) → 169 → its exit (24.6, 44.6) →
  **171** "Corridor 3" = the platform room: Wild Fowl Meat box_00 (7.5, y3, 19) on the y≈3 plateau — climb it from the W
  slope (x≈−18, z 20–40), not from the entry channel (a 3.4 step) → W along z≈42 → internal exit (−30, 43) → W exit
  (−119, 49) → **172** "Waterway" upper ledge → drop into the water → N exit (0, 51.8) → **175** "Cavern Center" = Midpoint
  (monument save_00 (5.25, 0, 12.75); walk in from ≈(4.8, 11.5) = heal, `U` + Z = save; place `Limewater C. - Midpoint`).
  Kinds 51 / 67 / 65 / 33 / 35 (56–84 HP) swarm 163–171: ~25 Exp each at Lv29, a fight at every turn (HP 226 → ~100 per map
  without heals). Top-down height maps of `S_55xx__S.YCO` + `S_55xx.SOB` box / save positions found every route here.
- [RD leg09] **11.6**: 172's upper ledge W (from 171) → two dash jumps `L*2 .*3 ZX*2 .*40` cross the gap → W exit (−11.8,
  y6.7, 17) → **173** "Behind Waterfall" → W exit → **168** upper ledge (y≈9) → NW exit (1.3, y6.3, 99.7) → **174** "Clam
  Bat Room": 15 shelled bats (kind 50, 66 HP; 648 Exp each at Lv30–34, ~150 Emel a room) → N over the platforms (dash
  jumps) → door (0, y6.1, 24.1) → **164** alcove BOX4 = **Gold Tabula** (84, y3, −28). Respawn the bats: S exit to 168 and
  straight back `U` (~180 frames). A clear took ~4,000 frames at Lv30–34 with searches allowing ≤ 30 HP loss per 3 kills.
  Without the Bell a 60 s search did 0 damage to any bat (Bell confirmed needed); with it they die in 2–3 hits.
- [RD leg09] CORRECTION to leg 8's chest table: the 164 alcove at **(127.75, −28.75), entered from 179, holds the Accessory
  Slot** (BOX5, `Obtained an additional accessory slot.`, chest flag 299) and the one at **(192.75, −31.5), entered from 180,
  holds a Blue Potion** (BOX6, flag 300). §11.7 "N ×3; 4th room E, up two coloured platforms" = **179** "Cliff" walked N to
  its N end, exit (67, y6.5, 209.6) on top of the 3-high then 6-high coloured platforms; §11.9 "N, E, N, NE, W → Blue
  Potion" = 176 → 178 → **180** → its NE coloured grid → exit (0.4, 98.5) → 164 (192.75).
- [RD leg09] **Midpoint hub**: 175 → N **176** (W exit → 177, E exit (36, 9.4) → **178**) · 178 → E (61.3, 11.2) → **179**
  (Herb box (−14.25, 0, −79.25) at the S end; N end → 164 Accessory Slot alcove and N exit (49, 233) → 181's E strip) ·
  178 → N (30.7, 55.2) → **180** (W ledge exit (−18.5, y7.2, 10.5) ↔ 182; N exit (31.6, 132) → 181's W half; Capla Water
  red box_01 (−2.25, y5, 16.5): only from the W ledge — dash jump E onto its pedestal, open from py ≈ 6). **181** is two
  halves split by deep water: the E strip (179 ↔ 184, kind 49 plants 273 HP) and the W half (180's N exit; Blue Potion
  box_00 (−13.5, y6, 37.5) on a y≈6 shelf climbed from the W corridor's slope at x≈−21; the long W corridor → **182**).
  182 = hub: W → 177 "Waterfall" (Wild Fowl Meat box (−27, y3, 23.75), behind the falls), Seed of Defense box_00 (5.25,
  y4.5, 5.5) on an octagonal pillar among shelled bats (jump from the y3 pillar at (1, −1.5)), internal exit (43.9, −9.2)
  → S segment → 180's W ledge (55.2, −66.7) and **183** (S end) = Noodollon; N exit (33, 55) → **184** "Lake Front".
- [RD leg09] The kind 49 (273 HP) / kind 26 (193 HP) plants of 180 / 181 are the guide's "black enemies": a 100 s search
  did 12 damage without the Rainbow Fragment, ~680 in 120 s with it (kind 26 = 665 Exp at Lv34).
- [RD leg09] **11.11**: 182 → 184 → N (−1.5, 66.6) → **185** "Lake Entrance" (first entry: a Geis scene, script pool 2,
  ~1,000 frames of Z) → swim N (Grattheos Talisman held) → **186** "Lake Inside" → N → **189** "Cavern Boss" = the Cave
  Lake monument room (save_00 (3.75, 0, 15.75), place `Limewater C. - Lake`, boss_on 0 on entry; Orjugan waits for the
  Mirror Fragment). 186's Blue Potion (6, y6.25, 40.75) was not reached in one 150 s search (leg 10's §12.1).
- [RD leg09] Monuments: flag 136 (0x579ce8) is **transient** (1 while Adol stands at a monument, 0 once he walks off);
  the persistent record is the Wing of Alma destination bytes 0x57a16c + i (Limewater Midpoint = +13 `midpoint_on`, Lake =
  +14), set the frame Adol **enters** the monument's map. Wing map cursor (`warp_cur`): 4 Port Rimorge → `U` → 6 Limewater
  → Z → place list (Entrance, `D` Midpoint) → Z.

## 12. Cave Lake / Backtracking (1)
1. **Brillante must be Lv8+** (its magic is the Orjugan win condition). Into the water N; right-side chest: stand on the rock, dash jump to the pillar, jump → 💎 Blue Potion.
2. N → 💾. N: take 🔑 **Mirror Fragment (3)** → ⚔ **#8 Orjugan**. Back S to save.
3. Grind to **12,030 Emel** (shelled fliers N/W of Midpoint) for Lv9 swords.
4. 🔑 Boss room: climb out N via a boss arm, examine the wall, try to leave → wake aboard the pirate ship (**Sunrise Inlet**).
5. Ship: room E, downstairs, E door → 💎 **Pirates' Firewater**. Off the ship, talk to **Captain Ladoc** → ride to Rimorge.
6. Rimorge: docks SW → **Terra** → **Seed of Power**. Swords **Lv9**; stock heals.
7. Rehdan: 💎 Toksa (house on the right, up a level) trades Firewater → **Gold Locket** (do it BEFORE the Romuns invade [CS]). 🔑 Olha's room scene; give the last fragment → Capla Water; mirror restored → vision of Zemeth Sanctum.
8. 💎 Warp to the Ruins **entrance** (not Depths): 4-pillar room NE, chest; with Rainbow Fragment a platform appears; climb to the floating pillar, switch to **Ericcil**, stand at the right edge, rapid-tap combo → lightning dash carries you under the pillar. N room: open chest → 3 enemies → open again → **Black Tabula**.
9. 🔑 Warp to the Ruins Depths → N to Zemeth Sanctum, climb → long scene sequence. Back out, warp to Rimorge.
10. 💎 Carmine (man in blue outside the inn) takes the Gold Locket → **Lucky Silver Coin**. 🔑 Rehdan: talk to the chief; back to Rimorge: Baslam (scene; "ready?") → when 100% ready, talk to **Terra** → Romun Fleet.

- [RD leg10] **11.3 / 12.1 upgrade stop**: leg 9's 2,413 Emel already covered Brillante 7 → 8 (**1,540**; `Sharpened the sword.
  Enabled regeneration of the magic gauge.`, STR+ 66 → 73) — no grind needed. Leftover 873 bought Ericcil 3 → 4 → 5 → 6 (34 / 88 / 230)
  and Livart 5 → 6 (230). Leav's list cursor = s32 0x5b53c0 (0 Livart, 1 Brillante, 2 Ericcil). 19,247 G < the Silver Armlet's
  20,000: spent on 9 Herbs (400) + 6 Wild Fowl Meat (1,500) at Croix instead; Honey sold for 50. Wing map from a fresh load:
  cursor 0 Rehdan; `U` → 3 → 2, `U` → 5, `R` → 6 Limewater, `D` → 4 Port Rimorge (Plains / Coast); Limewater's list =
  Entrance / Midpoint / Lake. The Inventory grid's first Z only focuses the feather (camp menu just opened); the 2nd Z asks.
- [RD leg10] **12.2**: the Wing's Lake arrival puts Adol at (0.2, 68.1) in 189 — already N of the monument, on the path to the
  arena. Walking N to z≈74 picks up **Mirror Fragment (3)** (item 51) at once → popup (Z after ~240 frames) → ~900 frames of
  scene (Z) → boss_on 1; Adol has control ~240 frames later. ⚔ Orjugan: `bosses.md` [RD leg10]. Kill → flag 225, a flash,
  map **187 "Cavern Boss Beaten"** (several text windows with long gaps; Adol locked ~1,500 frames).
- [RD leg10] **12.4**: 187's N exit (−0.1, y4.8, 103.6) = the statue's mouth, reached by climbing a fallen arm (a scored search:
  `--score "py*2 + pz/5 - abs(px)/3"`, ~590 frames) → **188 "Cavern Dogi Reunion"**: three kind-1 examine spots at the N wall
  (z≈35); Z from (−0.2, 33.5) facing U, then walk S → scene (Dogi) → **190 "Lake Pirate"** (Sunrise Inlet: the ship + shore)
  → scene → **128 "Pirate Banquet Hall"** (wake aboard; ~2,000 frames of text with gaps, control ≈ f40350).
- [RD leg10] **12.5**: 128's only exit → 190's deck (−2.5, y4, 25); the deck door (5.3, y4.4, 21.4) → **129 "Pirate Inside"**
  (upper level (2.5, y5.6, 15.5)); down to y≈1 and E through the internal door (34.4, 5.9) → the E room: the Firewater chest
  near (38–40, 7.5) (a kind-142 pirate at (41.6, 7.4) talks if Z hits him). Back on 190's shore: **Dogi** = kind 92 (−20.3, 21),
  **Terra** = kind 99 (−21.7, 24.6), **Captain Ladoc** = kind 87 (−19.5, 24.1; talk from ≈(−20.1, 22.9) facing UR) →
  `I'm ready.` / `Not yet.` → Z → **106 "Port 2 - Port"** (Rimorge docks) → scene in 113 Mansion Hall (Baslam) → control in
  **112** Mansion Entrance (≈ f46100). Saved at the **95 Plains** monument (Wing → Port Rimorge → Plains; walk in, `R` + Z):
  No.25 `Port Rimorge - Plains`. 186's Blue Potion (§12.1) not attempted.
- [RD leg11] **12.6**: 103's SW exit (−17.4, −16.3, −25.5) (record 105) lands in **106 "Port 2 - Port"** (the docks);
  **Terra** = kind 99 at (26.1, −19) (talk facing DR from ≈(24.7, −17.3)) → `Seed of Power` (item 23 count 0 → 1, flag 228
  the same talk). Used from the Inventory (index 27): STR 226 → 227, the STR seed bonus 0x579ab0 1 → 2. **The Wing of Alma
  says `Nothing happened.` on the docks (106)**: walk back into 103 first. No grind this leg (291 Emel; Lv9 = 4,010 each).
- [RD leg11] **12.7**: Toksa is **outdoors** in Rehdan (map 8), kind 129, wandering at ≈(7.3, y4.1, −3) on the ledge in
  front of House 2's door (5.6, y6.6, 0.9); Nahrya (kind 130) stands beside him. Houses 18 / 19 / 20 / 21 = Attli + Wenuca,
  empty, empty, Mannan. His talk ends in `Give him the ale?` → `All right.` (cursor already on it) → Gold Locket (item 66; the
  Firewater 65 → 0). Then the **Chief's house hallway (16)** plays Olha's scene on entry (~3,000 frames of Z) →
  `Received Capla Water.` (item 21) and the Mirror Fragment 51 → 0 (flag 152); Z on Olha again moves Adol into the Altar
  Room (17) → ~3,300 frames → the vision in **194** (Zemes Inside, ~2,300 frames) → back in 17 (~1,300 frames); flags 231,
  106, 130. Item 48 `Mirror of Zeme` is not given yet.
- [RD leg11] **12.8**: the "4-pillar room" = **64**; Rainbow Fragment worn (replaces the Bell). Route that held: 58 → 59 →
  60 (S start → W to x≈0 → N up the x≈0 corridor to the N walkway z≈48 → E, dash jumps over the gap at x 18–21) → 63
  (dash jumps E) → 64. In 64: the ring's S loop E to (53.4, −11.9), N up the band x≈57–60 to (58.9, 11) (dash jumps), dash
  jumps N to the **NE pad** (61, 27.7): its chest (63.5, y−4, 27.75) = **Accessory Slot** (`Obtained an additional
  accessory slot.`, nacc 2 → 3). Kind-21 / kind-20 hits knock Adol off ledges (motion 9 = a knockback slide that ends in a
  fall to 65): after a chest popup closes, stop tapping Z (the taps attacked, a kind 21 knocked him off). The Rainbow
  platforms = 10 GoMeshes at z 26.25, y −4.75, x 7.5 … 52.5 (3–6 apart: dash jumps W along them); the **floating pillar** =
  6 stacked meshes at (7.5, y −1.75 … 2, 26.25) above the last one: walking W from (10.7, 27.9) is blocked. **Ericcil**
  (`3`) from (11.1, 27.9) facing R: `Z . (Z .)x10` = motions 271 → 272 → **274** (Adol rears back, then a lightning dash that
  ran 12.6 → 4.0 under the pillar, the direction came from the L taps in the mash) → the NW pad → exit (4.5, 33.7) → **70
  "Treasure Room"**: chest (0, y0.75, 9), Z from ≈(−0.5, 7.7) facing U → 3 kind-66 (198 HP each, ~700 frames with Brillante
  Lv8) → Z again → **Black Tabula** (item 55; S_2013 BOX1).
- [RD leg11] **12.9**: Wing → Ruins `Depths` (75) → N → 79 (~1,000 frames incl. its script) → 77 → 78 → 193 (a scored climb,
  ~1,400 frames) → **194**: walking N stops at (0, −30.9) and the scene starts (flag 232 at once): Xisa / the Keys speak, the
  in-game movie **im01.dt** (map record 3 while it plays, ~1,860 frames; f38711..40573 in leg11b), more text; control at
  f42959 (~5,900 frames of Z). No scene on the way out (194 → 193 → 78; the Wing works again in 78).
- [RD leg11] **12.10**: **Carmine** = kind 112 at (−1.8, y6.1, 14.7) on 103's upper level left of the inn door (talk from
  ≈(−3.2, 16.1)) → `Return the locket?` → `All right.` → **Lucky Silver Coin** (item 31) + 120 G. Equipped in the new 3rd slot
  (grid index 3, row 1 col 4): STR / DEF unchanged. Wing → Rehdan: the village is now **9 "Village Attacked"** (empty but
  for **Chief Ord**, kind 91 at (−3.9, y8.1, 25.5) by his house) → his talk moves to **14 "Chief's Sleep"** (~2,200 frames,
  flag 233). Rimorge: 112 Mansion Entrance = Lloyd's line; **Baslam** in 113 (talk facing UR) → ~2,400 frames, flag 238; no
  `ready?` question came. Saved **No.26** at the 95 Plains monument (heal on touch; the save screen opened facing `R` from
  ≈(4.8, −10.8)). Terra not talked to (the Romun Fleet = leg 12).

## 13. The Romun Fleet (AI allies with you; they die easily — healing yourself heals them [ABF])
1. Ship 1: NE door, W past doors, downstairs, NE past the locked chest → prison: kill the guard, talk to prisoners → Ur gives 🔑 **Admiral's Key**.
2. Deck → SE onto ship 2 → NE door → W, downstairs → 💾 Silver Monument. Ready heals. NE metal door (Admiral's Key) → ⚔ **#9 Lanaluna**.
3. Geis acts; search the Admiral (Agares) → 🔑 **Romun Key**. Upstairs ×2 (Terra's spot) → 💎 **Starlight Medal**. Back to the two-stair room, E, 3rd room → 💎 10,000 G.
4. Next ship, inside, far W: upstairs → 💎 10,000 G; downstairs → 💎 10,000 G. Return to Rimorge → long scene.

- [RD leg12] **§12.10 CORRECTION — Terra is NOT on the docks any more**: after leg 11's Baslam scene 103's SW exit (record
  105) lands in **107 "Port 3 - Warship"** (not 106); a Romun soldier on 132's gangway turns Adol back. **Terra** = kind 99
  in **113 Mansion Hall** (talk facing U from ≈(12.4, 14.0)) → `Ready?` `All ready!` / `Not yet.` (cursor on `All ready!`) →
  scene in 135 (flag **239** set on entering 135, `fleet_entered`), back in 107 (~4,600 frames of scripted walk; control
  ≈ f12040 in leg12), then Terra on 132's gangway → control on 132's ship 1 deck.
- [RD leg12] **Fleet maps**: 132 "Romun Ship Port" (the deck of both ships; exit 0 N gangway → 107, exit 1 (26.7, y−0.7, 47.1)
  → **133** ship 1, exit 2 (26.7, y−0.5, 0) → **135** ship 2), 134 jail, 135 "Romun Ship Flagship", 136 "Frog Game", 137 boss.
  133 and 135 share one model: a corridor (x −42…20, z −4…5) + intra-map warps: N doors at x 10.1 / 3.8 / −9.6 / −16.2 /
  −22.5 lead to 1-room cabins (x 18 / ? / −16 / −33 / −50, z ≈35 — door −22.5 → cabin −50, −16.2 → −33, −9.6 → −16);
  W end: exit 6 (z −2, up the stairs) → the middle room (x −80…−55; its W stairs up to y≈5.9 → far-W room x≈−105;
  exit 8 back), exit 7 (z +3.5, down) → the S room (x −45…−8, z −24…−39; exit 16 back up; exit 17 at x≈−3.7, z −32.4 →
  134 jail on ship 1 / 137 boss on ship 2). Camera is rotated 45° in the S rooms (U = +x+z, R = +x−z): `rd walk` fails there.
  Exits fire ~10–30 frames after Adol stands in the box.
- [RD leg12] **13.1**: no soldiers on the way the first time. 134 jail: the guard (kind 74, **145 HP**, hits **~46** at DEF
  200 — tapping Z through his line killed Adol: game over → Retry reloaded No.26) — killed by a search in ~130 frames; then
  examine the cell lock (kind 1 at (27.1, −40.9), Z facing U from ≈(27.5, −41.7)) → `The cell is locked.` → ~3,200 frames of
  scene → **Ur** (`Oh, yeah. Let me give you this.`) → **Admiral's Key** (item 61). The prisoners leave; Olha (kind 82) +
  another (kind 83) join as AI allies only after the boss.
- [RD leg12] **13.2**: ship 2's S room = the **Silver Monument** (−28.8, −37) (place `Romun Flagship - Hold`; heal on touch,
  save facing it); its 137 door: Z → `Adol used the Admiral's Key.` (the key stays, count 1). 137: stairs N, a gate; Z at the
  gate → scene (`Girl's Voice` …, ~900 frames) → boss_on 1. Kill → 136 "Frog Game" → Olha's scene (~5,400 frames).
- [RD leg12] **13.3**: the Admiral = kind 101 at (24.6, −28.9) in 136: Z → `Adol searched the unconscious Admiral. Agares'
  belongings` → **Romun Key** (item 60, kept). No Geis scene seen. Starlight Medal (item 36) = 135's far-W room BOX1
  (−100.3, y0.3, 4.6) (`The chest is locked.` → the Romun Key opens it; Z facing U from ≈(−100.4, 3.1)); Terra not there.
  10,000 G = BOX2 (−15.3, 37.7) in the cabin behind door −9.6.
- [RD leg12] **After the boss the fleet is hostile**: every corridor / deck holds Romun soldiers (kind 74, 145 HP, ~37 a hit;
  `rd map actors` still labels them npc), and they **respawn at every intra-map warp**. **An AI ally at 0 HP = GAME OVER**
  (Adol at 153 HP; the ally kind 83 fell to 0 on 132's deck) — avoid on their HP (actor +0xD8). Adol's healing item (V)
  heals them too (WFM: allies 168 → 284, 103 → 278) [ABF holds]. Allies can fall off 132's plank (x≈11, z 9–11) into the
  hold (y −5.2) and get stuck there; an exit then does not fire until they catch up (seen twice; not proven).
- [RD leg12] **13.4**: "the next ship" = ship 1 (133): far-W middle room BOX1 (−74, y4.7, 5) on the upper level (10,000 G),
  S room BOX2 (−25.5, −37) (10,000 G; was "locked" in leg 12's first visit). Returning via 132's N gangway → 107: flag **246**
  on arrival, then the long scene: 107 → 193 → 194 (Zemeth) → record 4 (movie, ~3,600 frames) → **113 Mansion Hall** (control
  ~12,300 frames later). Saved **No.29** at the 95 Plains monument (save opens facing U from ≈(2.6, −11.2), stone at (3, −10)).

## 14. Backtracking (2) → Kishgal
1. Leav mentions special armor for 100,000 Emel. 💎 **Emilio** (town centre): find 4 Pikkards (`side-content.md` §1). Kevin now sells **Seed of Vitality** 20,000 G.
2. 🔑 Rehdan: room where the chief lay → Ord / Olha / Ur → **Wyvern Medaille**. NW through Quatera → Windseeker Heights (4th Pikkard here).
3. 🔑 Touch the altar (Medaille) → stairs → **Ruined City of Kishgal**: touch its 💾 first; return the last Pikkard → **Daylight Stone**.

- [RD leg13] **CORRECTION §14.3 order**: Emilio (Rimorge **103**, kind 107 at (−1.6, −0.1), the town centre; talk from
  ≈(−0.9, 0.9) facing `DL`; reach it from the E entry via (27, −8) → (3.8, 2.2) → (−1.0, 2.2) → (−1.0, 0.6): a straight
  `rd walk` W stalls on the pillar at (2, −1)) is the only place a Pikkard is turned in — the Daylight Stone comes at the 4th
  return there (`Obtained Daylight Stone.`), not in Kishgal. Order that worked: Emilio's first talk (just a sad line: the
  quest needs no start) → Pikkards 1–3 one per Wing round trip → Rehdan (Medaille, Kevin) → Quatera → Windseeker (Pikkard 4)
  → altar → Kishgal monument touched (registers the Wing place) → Wing → Rimorge → Emilio → Daylight Stone → Wing →
  `Ruined City of Kishgal` → save. A caught Pikkard = item 62 count 1 (`Caught a Pikkard.` popup); carrying one does not
  block the others (not tested with two).
- [RD leg13] **§14.2 in maps**: Rehdan is still **9 "Village Attacked"**; the chief's house = exit 5 (−2, y10.5, 34.6) →
  **16 Hallway**; its NW door (exit 1, a 45° box around (−8.4, 18.6): `rd walk` stalls at (−4.7, 16.3), a fine-cell search
  (`--cell "(map, px//0.4, pz//0.4)"`, 4-frame moves) got in) lands in **14 "Chief's Sleep"** = the room where the chief lay
  (not 15): a scene starts at once (Ord kind 91, Olha 88, Ur 86; ~2,700 frames of Z) → `Obtained Wyvern Medaille.` (item 63)
  → more text; back in 16 Ur's line (~1,000 frames) plays before control.
  **Kevin's Wares** = kind 108 at (−20.5, y1.2, −13.8) in 9 (far SW; Sola kind 133 stands near: a Z-search there talks
  to her instead); `Talk` / `Buy/Sell` / `Stop talking`; the Seed of Vitality is row 5 (`D` ×5) at 20,000 G; used from the
  Inventory (index 26): **MaxHP 283 → 288** (bonus 0x579aac 5 → 10). After `Stop talking`, stop pressing Z: the next Z
  re-opens his menu.
- [RD leg13] **Quatera → Windseeker**: 22 W exit → 25 (waypoints (−16, 7) then the channel at x≈−24 N) → 26 ((5, −38),
  (6, 2), (−2, 8), (−12, 14), (−20, 22), (−24, 40), N exit) → 27 (the W loop: (−20, −35), (−15, −15), (−5, −2), (5, 10),
  then the E arc (15, 15), (22, 22), (12, 30), (−4, 35), N up x≈−6 to z≈56) → **35 "Grave Revived"** (= Windseeker Heights now;
  34 "Alma's Grave" is the pre-Kishgal one). 27's middle (z 26–36) is NOT reachable across the pools from the W area at
  (−18, 25): go round by the E arc. `rd map`'s new `__C` PNG drew 27's walkways exactly (the old `__S` one did not).
- [RD leg13] **35**: Pikkard 4 wanders by the entrance (≈(−2.8, −3.4)); the camera faces the other way here (`U` lowers pz:
  `pad()`-steered actions walk backwards; `rd walk` copes). The altar = kind-1 actor (0, y6.9, 34.7): Z from ≈(0, 33.3) →
  `Adol inserted the Wyvern Medaille into the depression…` (~900 frames; the Medaille count 1 → 0, Adol ends at y≈7) → the
  exit box (0, 28) → **40 "Grave Entrance"** (Kishgal; arrive (0, 4)). Monument save_00 (5.5, 0, 0): walking in heals (HP
  164 → 288); the Wing byte 0x57a16e (g_rm_flags +2) is set on entering 40. Save: from ≈(4.0, 0.7) facing `R` + Z; place
  `Kishgal - Entrance`. Wing map: Kishgal = `warp_cur` 2 (from 4: `D` → 3, `L` → 2), one place (arrive (0, 0) in 40).

## 15. Ruined City of Kishgal
1. 💾. S; fire-beam enemies (down-thrust); Emel drops are big here. SE past razor enemies, door → ⚔ **#10 Kishcarin** (wall-stuck; down-thrust).
2. N door: blades + an enemy that heals. W stairs, straight path, down stairs to the open wall → drop. Kill **bomb enemies** (best EXP/Emel farm; re-enter the NE door to respawn) → **Lv47**, **42,700 Emel**.
3. NE door room: run, drop repeatedly → 💎 Blue Potion (right); bottom, exit S → 💎 **White Tabula** (all 5 → achievement).
4. Back up to the bombs; E, climb via the fallen wall, E up stairs → 💎 Seed of Vitality (NW). E down stairs past 2 fire circlers, W into a doorway → 2nd Kishcarin (down-thrust). N opening: activate the crystal, stand mid-platform, answer **Yes** → lift down. W → 💎 Capla Water. 💾 Silver Monument (**Midpoint**).
5. S, E up stairs, N doorway → 💎 **80,000 Emel**, **Accessory Slot**, **Emelas Shield**. Warp to Rimorge: swords **Lv11** (or Lv10) and/or **Emelas Armor** (100,000 Emel to Leav). Inn: Auguste — give all 5 tabulas → **Winged God Emblem**. Stock heals.
6. Back to Midpoint: S, E, past the riches room, down stairs, W. Fork N: drop down → 💎 Blue Potion; bottom: hit the crystal (bridge piece). Back up.
7. Jump W over the new platform, door: drop to the bottom, hit crystal 2, 💎 Blue Potion on the way up. Outside, drop where the wall is missing → 💎 10,000 Emel. Far S, E stairs up; drop S of the first drop room → crystal 3. Up, new platforms S → crystal 4.
8. All four → bridge N → **Wyvern Corridor** 💾 Silver Monument. ⚠ Point of no return ahead: do side content now (`side-content.md`), reach **Lv50** + **Lv11 swords** (bomb farm, 30–60 min).
9. 🔑 Save (consider a spare slot), N: tell Olha you're ready → **Mirror of Zeme**.

- [RD leg14] **Maps** (`rd map R names --lo 40 --hi 56`): 40 Grave Entrance (monument) → S exit → **41 Down Stairs 1** (three
  rooms stepping down: (0, y22, 35) → SW stairs → (−17, y11, 17) → SE stairs → the bottom (0, y0, 0) → E corridor z≈0 →
  the razor room x 20–40 → N door (32, 10.8)) → **42 Big Enemy 1** (⚔ Kishcarin 1; N door) → **43 Open Space** (4 blades
  kind 47 + the healer kind 60 in the first room; W corridor at z 60, then a zigzag of rooms down to the W door (−15, 0)) →
  **44 Hidden Door 1** (the bomb room; arrive on a ledge (−13.5, y13, 6)) → … **48 Big Enemy 2** (⚔ Kishcarin 2) → **49
  Elevator Up** → **50 Elevator Down** (Midpoint). Fire-beam enemies (kind 59 CAST_M550, 156 HP, STR 250 / DEF 259) sit
  buried (state 0) and shoot ~95 a hit: walking past them in 41 killed Adol twice (`rd walk` stalls when hit and keeps
  stalling) — cross their rooms with a search that avoids HP loss (dash jumps), don't fight them (20 a hit at STR 237).
- [RD leg14] **44 = the bomb farm**: the drop from the arrival ledge = W along it to (−33, 4), S down the stairs at x≈−31
  (z −5…−9) to the y5 level, then the opening at x≈−22 in its S wall (z −15.5) → the W bottom room (y1). The bottom floor
  (y≈1) = that W room + a diagonal corridor NE → the centre room (−10, −12) → N corridor x −9…−5 → the E room (2…12, −3…11).
  **Bombs = kind 44 CAST_M400**: 79 HP, STR 255, DEF 168, Exp 465 (+803 at Lv39–43: the gain did not drop with level), 6 of
  them; one combo / one down-thrust kills; some blow themselves up (no Exp) — leg14 got 3–5 kills a cycle, ~1,500–1,900
  frames a cycle. Emel drops are random (+800 some kills, nothing others): 1,241 → 15,641 Emel over ~22,000 frames
  (f8498 → f31547), Lv39 → 43. **Respawn = the bomb floor's N door** (exit 1, box (−6…−2, 8.4…13.4) at y2.5, reached from
  (−3.5, 7.3) walking `U`) → 46's arrival (−12, y44, −3.5) → `D` straight back → all 6 bombs again. This is the guide's
  "NE door" — NOT exit 2 (42, y5.9, 12.2) → 45, which is §15.4's way on.
- [RD leg14] **CORRECTION §15.3**: the "NE door room" = **46 Hidden Corridor**, a vertical shaft seen side-on (camera
  sideways: `L`/`R` = x, `U`/`D` = depth): ledges at y 44 / 32 / 24 / 16 / 4 / 0, a fire beam on each; the Blue Potion
  chest = 46 BOX1 (−2, y16, −1) behind a 2-step stone block (not taken: jumping over the block landed on a higher ledge).
  The bottom's exit 1 (−12, y2.5, −7) (walk (−2, −0.5) → (−12, −0.5) → (−12, −7)) → **47 H. Passage**'s sealed alcove
  (0, y−4, 19.5): **White Tabula** = 47 BOX1 (0, y−4, 15) (Z facing `D` from ≈(0, 16.5)). The alcove's only exit is back
  into 46's bottom: **the shaft can be climbed back up** (a scored search, `py` up, dash jumps + `LX`/`RX`/`UX` jumps:
  ~5,100 frames to 46's top exit → 44 (−4, 7)). Down: ~2,500 frames + ~1,700 from y16.
- [RD leg14] **§15.4 in maps**: from the bomb floor's E room dash jumps `R` climb onto the ramp column (x 13–19, y5–8; the
  "fallen wall"); a search then reached the y5 landing (29…41, −1…5) (its picture: a big fallen pillar rising NE over the
  pit) and from there **exit 2 (42, 12) → 45 Down Stairs 2** (arrive (−1, y18, 31.5) at the top; the "2 fire circlers" = its 2
  fire beams + a healer (kind 60) at (16…19, y11, 16…19) on the way down) → its bottom W exit (−11, 0) → **47** (arrive (32.5,
  y4, 19)) → S → the corridor z≈2 (4 blades kind 47: they took Adol 192 → 48 walking it) → W end x≈−24 → N → exit 2
  (−24, 19) → **48 Big Enemy 2**. Seed of Vitality NOT taken: the only chest left in 44 = BOX1 (15, y8, 17) on the y12 plateau
  (x 11…37); no search found the way up onto it from the ramp or the landing (~6 min tried) — open for the next driver.
- [RD leg14] **49 Elevator Up**: the crystal = a small purple object N at ≈(0, 8): hit it (`U*6 Z . Z . Z`) from ≈(0, 6.9) →
  flags 111, 112 and 247 set (no text). Then stand mid-platform ≈(0, 0.5): `Operate the device?` → `Yes` (cursor on it) →
  the lift sinks (~330 frames) → **50 Elevator Down** at (0, y10.5, 0), lands y2.3. 50: BOX1 = **Capla Water** (Capla 2 → 3;
  the chest box is solid: a fine-cell search opened it from ≈(−5.7, −4.7)); **Silver Monument** save_00 (7, y0, −5): walk in =
  heal; save facing `R` from ≈(6.1, −4.4) → the save list opens on page 4 at No.30: `D`, Z → **No.31 `Kishgal - Midpoint`**.
  The Wing byte for it = **0x57a16f** (g_rm_flags + 3), set the frame Adol enters 50 (f50544). Wing map: Kishgal then lists
  `Entrance` / `Midpoint` (`D` = Midpoint, arrive (0, −7.9) in 50's lower corridor: walk (1, −7) → (6, −6.7) → (6.1, −4.4)).
- [RD leg15] **§15.5 in maps**: 50's S exit → **51 Hidden Door 2** (arrive (−15.5, y16, 43.5) at the top of the W stairs).
  51 = four octagon rooms round a void: W room y5, middle room y9 (8 kind-63 CAST_M590, 229 HP, they hit hard: walking
  the W room cost 312 → 64 HP), E room y5, bottom room y0 (S). The middle room links W and E (ramps); the bottom room only
  by the SE ramp from the E room. **The riches room = 52 "Safe Room"** = 51 exit 2 (15.5, y6.5, 28.5) at the E room's N:
  3 chests, BOX1 (0, 4) **Accessory Slot** (4th slot), BOX2 (−4, 2) **80,000 Emel**, BOX3 (4, 2) **Emelas Shield** (item 9;
  DEF+40, "hastens magic gauge recovery" vs the Galba Shield's DEF+30 / STR+5: DEF 222 → 232, STR 258 → 253; equipped).
  §15.6's way on = 51's W exit 1 (−26.6, y5, 0.2): reached ONLY from the bottom room's W corridor (z −2…2, y0): W room →
  middle → E room → SE ramp down → bottom → W.
- [RD leg15] **CORRECTION §15.6–7**: all four crystals are in **53 "Gimmick Room"** (s_blue → s_red switch objects; each hit =
  `Z Z Z` from ~1 unit, a ~500-frame scene, its flag 248–251 ~150 frames after the hit: `kishgal_crystals`). Layout: a
  central N–S column (x ≈ 0) of four round **Table** platforms (10_yuka02, (0, z 14 / 22 / 30 / 38), y0 → 11 when raised)
  over a y0 pit, the centre room (y12, z −7…7) S of them, the W / E rooms (y12, z 16…34) beside them, a W node (−25, y12,
  0) and an E one joined to the centre by z≈0 walkways; the two shafts **54 Corridor Left** / **55 Corridor Right** (side
  view, like 46) = the "fork N" doors: top exits (∓14, y14.5, 36.7), bottom exits (∓34, y−9.5, 36.8) into sealed pockets.
  Crystals: **1** (34, y−12, 30) in the E pocket = 55's bottom exit (drop the shaft; f27575 hit); **2** (9, y8, 25) on the
  E room's balcony (drop S from (13.5, 27)); **3** (−34, y−12, 30) in the W pocket = 54's bottom; **4** (−15.5, y4, −21.5):
  W node → S stairs (x −26…−23) to the y8 shelf → SE ramp to the y4 platform. The pockets are dead ends: climb the shaft
  back up (54 ≈ 7,000 frames of scored search, the last gap = a dash jump `R*2 .*3 ZX*2` from the middle ledge (2.7, y44)
  to the E ledge; 55's last gap = a plain `LX*16 L*30` from (−3.6, y44)). Crossing: from a connector edge (x ±7.4, z 29.8;
  NOT ±5.4: Adol slides off) `LX*16` / `RX*16` lands on a raised table; table to table / to the centre room = `UX*16 U*14`
  / `DX*16 D*14` along x 0. All four tables were up after crystal 3. Chests: 55 BOX1 (−6, y12, 1) **Blue Potion** (taken
  on the climb back); 54 BOX1 (−6, y8, 1) not reached; **53 BOX1 (−18, y4, 22) = 10,000 Emel** ("drop where the wall is
  missing": from the W room's E side down to the y8 shelf (x −16…−9, z 22…27), then W to the y4 nook; out again by `UX`
  jumps). Fire beams (kind 59) on the W node / SW stairs: 4 hits (≈54 each) at 191 HP killed Adol at f47780 — the
  **Daylight Stone** (worn) revived him at full HP and was used up (item 45 → 0, its accessory slot emptied).
- [RD leg15] **§15.8**: crystal 4 done → the tables N: centre room (0, 6.5) → 4 × `UX*16 U*14` → the N end (y12) → 53 exit 5
  (0, y14.5, 52.9) → **56 "Grave Depths"** = the Wyvern Corridor: monument save_00 (4, y0, 6) (touch = heal), save facing
  `R` from ≈(2.4, 5.0): list opens on No.31, `D`, Z → **No.32 `Kishgal - Wyv. Corridor`**. 56 lists no other exit (the way
  N is the point of no return).

- [RD leg16] **CORRECTION §15.8 "Lv50 on the bombs"**: not reachable that way. A kill's Exp ÷ **2** per level Adol is above
  the enemy (pcurve 0x578aa0 +0x18 `exp_dn` = 2.0, +0x1C `exp_up` = 1.2, ≤ 3 levels; `mechanics.md` §3 [RD leg16]); bombs
  are **Lv46** (465 Exp): with the Starlight Medal (×1.5) a bomb pays 1,004 at Lv44, 837 at Lv45, 697 at Lv46, **348 at Lv47,
  174 at Lv48, 87 at Lv49**. Kishgal's other foes are Lv44–47 (51's kind 63 / 62: Lv47, 335). What got Adol to Lv50: bombs
  to just under Lv48 (336,406 / 336,846), then **Piana-Pullus** (Lv49, 11,200 Exp: +24,192 at Lv47 → Lv49 in one kill;
  `bosses.md` [RD leg16]), then 5,400 Exp of Lv49 bombs / kind 63 (~60 kills). Wear the **Starlight Medal** (item 36, owned
  since the Romun Fleet; accessory grid index 8) for the whole farm: Exp × 1.5 (0x5799e4).
- [RD leg16] **The bomb farm's Emel = pickups**: a kill drops 800-Emel crystals (item 72) with the record's rate × (1 + 0.1 ×
  the player's stat +0x10: 6 → ×1.6): bombs 36 % → 58 %, kind 47 blades 30 %, kind 63 50 %, kind 48 150-Emel ×2 near-certain;
  they lie on the floor (GoXx pool 16, sub 1, +0x178 the item id) and fade (~690 frames): walk over them. A cycle that
  only killed got ~800 Emel; killing + walking to each crystal (nearest first) ~1,200–3,200 per 6-bomb cycle (~1,000–1,900
  frames). 57,431 → 109,431 Emel and Lv43 → 50 over ~50,000 frames of farming (legs 16 + 16b). Bombs that blow themselves
  up pay nothing. `bombs_left` (vars.json) = live bombs; respawn as leg 14 (N door → 46 → `D`).
- [RD leg16] **44's Seed of Vitality** (leg 14's open chest, BOX1 (15, y8, 17) on the y9 plateau): reached from 45's top exit
  (arrival (35.5, y8, 12)) by a scored search (`-py*3 - |px-8|`, settle 20) that walked W onto the plateau (13, y9, 16.4) —
  the plateau joins the E terrace (x 21–30) at its N end. A blade (kind 47) stands on the chest: kill it first. Taken (Z
  facing `D` from (14.7, 18.5)); the `Obtained` popup holds the count until a later Z closes it.
- [RD leg16] **45's top → 44's bomb floor by plain walks** (~650 frames): from the arrival (35.5, y8, 12) `rd walk` (25, −2)
  → (34, −2) (the E ramp down, `abc` on the walk map) → (34, −7) → (18, −7.5) → (17, 6) (the y5 strip N) → (8, 6) (the
  `gf` ramp down to y1). Midpoint → 44 = 50's lift (`Operate the device?` from (0, −0.7) → 49) → 48 → 47 (a search
  through the blades' corridor, ~1,900 frames) → 45 (a scored climb, ~1,000–1,450) → 44.
- [RD leg16] **51 (the kind-63 room by the Midpoint) as a farm**: kind 63 (229 HP, Lv47) hits ~64 and knocks Adol back;
  at Lv43 a frontal combo did 0; at Lv49 (STR 279) a search got a kill per ~100–500 frames for ~100 HP each — worse than the
  bombs per Exp, but the Midpoint monument (walk in = full heal) is one exit away and Explosion (`C`) hits several.
- [RD leg16] **§15.9 in maps**: 56's corridor N (x ≈ 0; the stairs at z 39–44 are narrow, steer to x 0) to the platform
  (0, y6, 64.5) → `U` + Z: `A vast empty space…` → Olha (~1,400 frames of Z) → `Are you certain that you're ready?`
  (`I'm ready.` / `Not yet.`; cursor on ready) → the Wyvern Guide scene → **`Received Mirror of Zeme.`** (item 48,
  `mirror_zeme`; flags 252 + 110 set) → Geis joins → the ride = map **57 "Dragon Corridor Loop"** (~1,900 frames of text),
  back to 56 (Olha: `Alma... Mother...`) → **196 "Napi Ark Base"** (~4,500 frames from the answer). Olha warns: no way
  back, no sword tempering in the Ark. No save is offered between the question and the Ark.

## 16. The Ark of Napishtim (final)
1. Walk straight → 💎 **Seed of Power** (right). 💾 left. N → ⚔ **#14 Galba-Roa** (2 phases).
2. Lift → 💎 Capla Water (right), 💾 (left) → ⚔ **#15 Ernst**.
3. Save at the last monument if needed; up the stairs → ⚔ **#16 The Ark of Napishtim** (central shaft). → ending (achievement "The Ark Lost").
4. Post-clear: what unlocks (Nightmare? Time Attack? NG+?) — `side-content.md` §6–7; save-after-clear prompt: unknown — confirm in state.
- [RD leg16] **196 "Napi Ark Base"** (arrival (0, y1, 0); a camera scene, then Adol at (−1, −23.5) with Geis (`This looks
  like the entrance...`, ~3,000 frames before control). Monument save_00 (−9, y4, 3) on the left ledge: a search reached
  (−6.9, y5, 2.9); save facing `L` (+Z) → the list opens on page 5 → **No.35 `Ark of Napishtim - Base`** (`saved_leg16`).
  The **Seed of Power** chest BOX1 (9, y4, 3) on the right ledge was NOT opened (leg 17's). Exit N → 197 "Before Dragon
  Knight" (z 31–38). Ark maps: 196–206 (`rd map R names --lo 196 --hi 206`: 199 Dragon Knight Boss, 204 Throne Fight,
  206 Sacred Fight).
- [RD leg17] **§16 in maps**: 196 Seed of Power = BOX1 (9, y4, 3) on the right ledge (walk `R` along z 2.9; `R*6 . Z*3`; the
  popup closes on a later Z; Inventory item row 27 → STR 287 → 288, `seed_power3`). Monument (−9, y4, 3): save facing `L` from
  (−6.6, 2.9) → list on No.35 → `D` → **No.36** `Ark of Napishtim - Base`. N exit (z 31–38) → **197** "Before Dragon Knight": walk
  N to z ≈ −22 → Geis's scene (he takes the lift) → **199** = Galba-Roa (`bosses.md` [RD leg17]). After it → **198** "After
  Dragon Knight": a scripted walk N + `Operate the device?` (Yes) → **200** "Super Long Hallway" = a ~1,000-frame lift ride (y 23 →
  210, nothing attacks) → **201 "Throne Exterior"**: the lift rises to the y81 terrace, Geis (fainted) scene ~2,300 frames.
  The y77 lower terrace: chest BOX1 (10, y76, 22) = **Capla Water** (3 → 4; drop off the terrace edge, `D` + Z from (9.8, 23.9)),
  monument (−10, y76, 22): save facing `L` from (−9, 22.4) → **No.37 `The Ark - Throne`**; back up by the middle stairs
  (0, 23) → (0, 33); N exit (z 44–49) → **204 "Throne Fight"** = Ernst. After Ernst (~9,700 frames of scenes) → **203 "Throne
  After Boss"**: its S exit leads to **202 "Throne Exterior After"** (201's twin) — its monument heals and saves (**No.38 `The
  Ark - Throne`**, Lv51); back N → 203. 203's way on: N corridor → the y2 room → the **E spiral ramp** (waypoints (6, 15.5) (11,
  14) (15, 11) (18, 8) (21, 4) (22, 0) (22, −8) (21, −14) (18, −21) (12, −26) (6, −27): `rd walk`) up to y27 → W into the exit
  above the entrance → **205 "Sacred Boss"**: Adol walks the spiral down by script (~7,600 frames) → **206 "Sacred Fight"** = the Ark.
  No monument between 202 and the Ark.
- [RD leg17] **§16.3 the ending**: the Ark's kill → ~10,600 frames of scenes (maps 5, 126, 6, 37, 32: the ship, Rehdan, the
  beach) → **map 10 "Village ED"**: at **f39738 (leg17b)** the script sets ini `GameClearFlag` = 1 (0x578c0e, Normal; 2 Hard /
  3 Nightmare by 0x579c2c) and `GameFirstPlay` = 1 (0x40c2b0) — `game_clear` — then the credits (~17,000 frames: maps 10, 108,
  22, 127, 108, 126, 32, 10) → **the title** (map 1, f57088). **No save-after-clear prompt** (no dialog / save list opened from
  the Ark's kill to the title; the save slots were unchanged). Written to the profile: `ys6_win.ini` `GameClearFlag=1` /
  `GameFirstPlay=1` and a new **`record.ta2`** (0x40bda0's clear-time record). Z taps through the whole ending are safe.
