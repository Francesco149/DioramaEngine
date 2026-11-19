# Walkthrough — ordered main route (XSEED PC)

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

## 7. Port Rimorge / Rehdan Village (interlude)
1. Scene with Ur + Raba. Leav: **both swords Lv5**; buy **Magic Talisman** 1,300 G.
2. 💎 NW out of town: Xaxon → kill the new monsters W → report → Lloyd (Baslam's house) → **Thief's Glove**. Window: after Zonplas, before Ud-Meiyu [CS].
3. Warp to Rehdan. Moonset Shore: talk to Isha. Village: Ord's house (N), then Olha (talk twice, show the fragment) → **Seed of Defense**.
4. 🔑 Mythos Path: Brillante opens the **big red gate** (north wall of Geis's arena). Go W → Ruins of Lost Time.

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

## 9. Port Rimorge (upgrade stop)
1. Buy Breast Plate (if not), **Kite Shield** 4,600 G; all three swords **Lv6** (one to 7).
2. 🔑 Baslam → **Grattheos Talisman** (deep-water movement). Inn: Auguste reads tabulas; 💎 Agu trades Capla Water → **Emel Mallet** (take it).
3. 🔑 Raba's hut: bridge repaired; talk to Isha + Raba. Warp to Rehdan Village.

## 10. Woods of Quatera (NW) / Windseeker Heights
1. Moonset Shore: wade W → 💎 Capla Water. Fork N, then the NW path (jump the spears).
2. W; where the path turns N, keep W → 💎 Limurian Shroom. N, NE fork → 💎 **Runed Earring**. W (⚠ red enemies), NW, N; fork E → 💎 Wild Fowl Meat; W to an open fork.
3. NW room: ⚔ **#5 Gaposdhala** (miniboss; [CS] = no reward, likely optional). Back one screen, exit NE → **Windseeker Heights**.
4. Olha at the altar (talk twice) → **Seed of Power**. Grind: **Lv30**, all swords **Lv7** (600 Emel each). Back to Rimorge, upgrade.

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

## 13. The Romun Fleet (AI allies with you; they die easily — healing yourself heals them [ABF])
1. Ship 1: NE door, W past doors, downstairs, NE past the locked chest → prison: kill the guard, talk to prisoners → Ur gives 🔑 **Admiral's Key**.
2. Deck → SE onto ship 2 → NE door → W, downstairs → 💾 Silver Monument. Ready heals. NE metal door (Admiral's Key) → ⚔ **#9 Lanaluna**.
3. Geis acts; search the Admiral (Agares) → 🔑 **Romun Key**. Upstairs ×2 (Terra's spot) → 💎 **Starlight Medal**. Back to the two-stair room, E, 3rd room → 💎 10,000 G.
4. Next ship, inside, far W: upstairs → 💎 10,000 G; downstairs → 💎 10,000 G. Return to Rimorge → long scene.

## 14. Backtracking (2) → Kishgal
1. Leav mentions special armor for 100,000 Emel. 💎 **Emilio** (town centre): find 4 Pikkards (`side-content.md` §1). Kevin now sells **Seed of Vitality** 20,000 G.
2. 🔑 Rehdan: room where the chief lay → Ord / Olha / Ur → **Wyvern Medaille**. NW through Quatera → Windseeker Heights (4th Pikkard here).
3. 🔑 Touch the altar (Medaille) → stairs → **Ruined City of Kishgal**: touch its 💾 first; return the last Pikkard → **Daylight Stone**.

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

## 16. The Ark of Napishtim (final)
1. Walk straight → 💎 **Seed of Power** (right). 💾 left. N → ⚔ **#14 Galba-Roa** (2 phases).
2. Lift → 💎 Capla Water (right), 💾 (left) → ⚔ **#15 Ernst**.
3. Save at the last monument if needed; up the stairs → ⚔ **#16 The Ark of Napishtim** (central shaft). → ending (achievement "The Ark Lost").
4. Post-clear: what unlocks (Nightmare? Time Attack? NG+?) — `side-content.md` §6–7; save-after-clear prompt: unknown — confirm in state.
