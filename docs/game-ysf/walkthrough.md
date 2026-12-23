# Walkthrough — ordered legs, New Game → ending

Spine [A], order cross-checked with [G] and [J] (all three agree on the order of dungeons, bosses and key items).
Chains are **map ids from `SCENELIST.SL`**, links from each map's `.SEN` exit targets [D]; which physical exit is which
direction comes from [A] and is a lead.
Exit records are sometimes one-way (e.g. only the way back is listed: `S_3111`→`S_3202`, `S_4501`→`S_4500`, clock
tower floors, `S_2506..S_2510`): the forward move is then a door script, climb or drop. Confirm in state. Levels = [A]'s "Adol: Level N" at each boss, Normal `[1src]`; [G] gives one
(44 at Chester 2 vs [A] 42, CONFLICT). 💾 monument · ⚔ boss (`bosses.md`) · chest ids in `()`.
Event names in `code` = script names [D]; flag ids unknown — find them by watching state across the event.

## Map families [D]
`S_00xx` init · `S_01xx` interiors (0100 Inn, 0101/0102 rooms, 0110 Armory, 0120 Mayor's Study, 0121 Bedroom, 0122 Mayor's
House, 0130 Aida, 0140 Elena, 0150 Church, 0160 Miner, 0170 Trader, 0180 Mountain Lodge) · `S_0200` Redmont (`S_0201` night) ·
`S_10xx/11xx` overworld roads · `S_20xx`, `S_25xx` quarry, mine · `S_3xxx` ruins, lava · `S_4xxx` Elderm · `S_5xxx` castle,
clock tower · `S_6xxx` Genos · `S_xx98` cutscene twin of boss arena, `S_xx99` arena. Dev maps (`S_70xx`, `S_90xx`,
`S_TEST2..6`) never appear in play.

## Overworld [D exits]
```
S_0200 Redmont ─ S_1000 Town Road (💾 bridge) ─ S_1100 Branch 1 ─ S_1104 Before Quarry ─ S_1001 Quarry Road 💾 ─ S_2001
                                                   └ S_1101 Branch 2 ─ S_1002 Ruins Road 💾 ─ S_3000
                                                       └ S_1102 Branch 3 ─ S_1003 Mountain Road 💾 ─ S_4000
                                                           └ S_1103 Branch 4 ─ S_1004 Castle Road 💾 ─ S_5000
S_1103/S_1004 area ─ S_1005 Island Road (dock) ─ S_6002 (sail) ─ S_6000
```

## Leg 1 — prologue → Redmont (start → `S_0200`)
- New Game: scenes on the road (`S_1110`-family event maps), tutorial fight: 3 Guffs, then 6 [A][G]. Attack Z, jump X, Boost V.
- Wake in the Inn `S_0100/S_0101`. Talk: Elena (`S_0140`), then the crowd: **Ricardo** in `S_0200`; take the top choice →
  **Map of Felghana**, 50 G, Raval 1 (`SEL_YES`) [D][A][G].
- Armory `S_0110`: give Adonis Gardner's message; temper Short Sword (10 G, 1 Raval) [A].
- Lv 1, Short Sword / Wooden Shield / Leather. Enemies: Guff, Riez.
- 💾 `S_1000`.

## Leg 2 — Tigray Quarry, boss 1 (`S_0200` → `S_2004`)
`S_0200`→`S_1000`→`S_1100`→`S_1104`→`S_1001` 💾 (talk **Paul**) →`S_2001`→`S_2002`
1. `S_2002`→`S_2006` (Raval 5) →`S_2007` (Bob's Pendant spot; needs wind-glide, later) →`S_2008`→`S_2009`: talk **Dewey** →
   **Storehouse Key** (`DEWEYEVENT_1`). Without it nothing else opens [D][A][G].
2. Back to `S_2002`→`S_2003` 💾 Storehouse: `USEKEY` on the locked door (choice "Use the Storehouse Key?" → Yes).
3. ⚔ **Dularn 1** `S_2199` (cutscene `S_2198`). After: chest `S_2004` → **Ignis Bracelet**; equip (S/D).
- Rec Lv **6**; temper the starting set to Lv.3 if Raval allows [A]. Enemies: Picmole, Gulms, Kayron, Radel.

## Leg 3 — Quarry depths, boss 2 (`S_2004` → `S_2099` → `S_0200`)
`S_2003`→`S_2002`→`S_2006`→…→`S_2009`→`S_2010` (chest Raval 8 needs glide: later) →`S_2011`→`S_2012`: light the torch with fire → chest **Ruby**
(charge shot; take it, boss 2 is fire-only) →`S_2013` 💾, talk **Edgar**, go north.
- ⚔ **Ellefale** `S_2099` (`S_2098`) → **Moonstar Statue** (`BATTLEEND`). Scene with Edgar + Chester; Edgar takes you to town.
- Rec Lv **8**. Enemies added: Mozuk (use fire).

## Leg 4 — Redmont → Illburns Ruins, boss 3 (`S_0200` → `S_3399`)
Town [A][G]: Lochus `S_0160` (Raval 7) · Elena `S_0140` · Church `S_0150`: **Bishop Nikolas** → **Ruins Key** (`SEL_YES`) ·
Edgar's house · buy **Long Sword** 800 + **Chain Mail** 650, equip.
`S_0200`→`S_1000`→`S_1100`→`S_1101`→`S_1002` 💾 (use Ruins Key on the gate) →`S_3000`→`S_3100`→`S_3200`→`S_3101`
(light torch) →`S_3201`→`S_3103`
[RD leg-04/05] Town: Lochus gives Raval 7; Nikolas is the actor `CAST_C640` in the church, his question is the Ruins Key. Gate (map 38):
Z facing it at (57, 39) → "Use the Ruins Key?"; `rd go` still sees it shut afterwards, so `rd walk` (61, 40) (66, 45) (77, 56) (78, 62).
Maps: S_3000 84, S_3100 85, S_3200 97, S_3101 86, S_3201 98, S_3103 88, S_3104 89, S_3105 90, S_3106 91. No monument in the ruins (the next
is S_3399): going back to map 38 to save is the only way.
[RD leg-06/07] Rest of the way: S_3107 92, S_3108 93, S_3109 94, S_3110 95, S_3202 99, S_3203 100, S_3111 96, S_3300 101, S_3301 102,
S_3302 103, S_3303 104, S_3399 108. **S_3301 is the last hub** (→ S_3303 Ruby chest, → S_3399), not S_3300. Best farm to Lv 13: S_3104
(M220, out to 88 and back, ~900 EXP and 35-55 gold a round); the gate at map 38 opens on Z every visit.
- S_3106: torches on the back wall at x 16 / 28 / 40 (y 3), each lit by **jump + Ignis**, raise the floor over the pit at x 49; then from
  block A (x 49, reached from (49.5, -2) by `U*2 X*14 U*14`) jump + C lights the 4th at (50, 8): the block at x 65 rises. Up A → B → C → D
  → ledge (the direction held through each jump) to the exit; the Raval chest (75, 0) needs none of it.
- S_3108: torch (22, 3, 14) jump + Ignis moves the wall at x -10; Raval 8 chest at (-38, 10).
- S_3109: Katol Elixir `box001` (0, -22) (max HP +3). `TAKARA_xx` here and in S_3300 / S_3303 are urns: Z does nothing, the sword breaks them.
- S_3203 (Spirit Cape): a cracked wall in S_3202 at (22, 33): **needs Terra**. The exits to 86 / 98 / 88 opened without the torch. S_3105's chest is on the lower
floor at (6, -4, -10.7).

| from `S_3103` fork | map | loot |
|---|---|---|
| south | `S_3105` | **Small Shield** (equip) |
| north | `S_3104` | Raval 12 (room locks until cleared) |
| east | `S_3106` | light 3 torches + 1 → platforms; Raval 6 |
`S_3106`→`S_3107` fork: `S_3109` Katol Elixir · `S_3108` Raval 8 (torch moves a wall) · `S_3110` (on) →`S_3202`→`S_3111`
→`S_3300` (kill all; chests/urns) →`S_3303` (**Ruby** #2) / `S_3301` → `S_3399` 💾 "Ritual Area".
- Save in a separate slot here: after the boss there is no way back until the Lava Zone is cleared [A].
- ⚔ **Chester 1** `S_3399` (`S_3398`) → McGuire scene → thrown into the lava.
- Rec Lv **14**. Enemies: Fazle, Sigled, Eager (explodes), Seean, Gulg (down-thrust / from behind), Diegled, Barl, Sizarian.

## Leg 5 — Zone of Lava to the Ventus Bracelet, boss 4 (`S_3517` → `S_3599`)
Drop in at `S_3517` → `S_3500` 💾 → `S_3501` (hub).
1. Loot: `S_3502`→`S_3508` **Firewyrm's Amulet** (equip: needed for lava) →`S_3509` (Raval 18; Mozgouz swarm: skip or farm)
   →`S_3510`→`S_3501`.
2. `S_3502`→`S_3503` (damage zone): `S_3504` **Broad Sword** (equip) → `S_3503`→`S_3505` → `S_3506` 💾 "Depths".
3. `S_3506` west → `S_3599` → `S_3507`: pedestal → **Ventus Bracelet** (`GETMAGIC_2`; Dularn appears). Equip.
4. Back into `S_3599`: flames chase; run → ⚔ **Guilen**.
[RD leg-08/10] Maps: S_3304 105, S_3517 126, S_3500..S_3506 109..115, S_3507 116, S_3508 117, S_3509 118, S_3510 119, S_3599 128.
After Chester the fall is scripted to S_3304; walking on drops to S_3517 → S_3500.
- S_3501 → S_3502 (map 111): the west exit is reached round the **north** rim (the middle is a pit into S_3508).
- S_3508: entered by falling; platforms over the void (jumps) to chest (-52, -44) = Amulet; the only way out is another fall, to
  S_3509 (chest (-10, -19.5) = Raval 18), then S_3510 → S_3501.
- S_3504 (north of S_3503): chest (-51, 13) = Broad Sword. S_3505 is a slope of one-way drops: **take the sword before going down**.
- S_3599, first crossing: keep to the edges ((-23, -4) (-23, -34) (-52, -36) (-156, -36)): no HP lost; straight across cost ~100.
- S_3507: talk to the actor at (-42, 36) → Dularn's scene, Ventus Bracelet (item 73; `d` switches). Then west exit of 116, run east
  (~10 HP to the flames), boss starts at x -52. No save between.
- Rec Lv **17**. Enemies: Zown, Zual, Almenger, Gewme, Mozgouz, Kelzarl.
- [RD] Guilen actors: head kind 75 (215 HP), 8 segments kind 76 (98), tail kind 77 (98); the bar (1100) is their sum. The burning head
  takes 1 a hit.

## Leg 6 — Zone of Lava exit, boss 5 (`S_3599` → `S_0200`)
[RD leg-12] Guilen fell at Lv 16 with the Broad Sword (the kill: Lv 17).
[RD leg-13] Back to S_3500 = up the same way; S_3505's +3 ledges need the whirl in mid-jump (README handover). No
script opens another way. S_3502 → S_3501: keep north of the pit. After Guilen S_3501 is an M570 swarm.
1. Optional now: `S_3505` chest via charged wind-glide → **Emerald** [RD leg-13].
2. 💾 `S_3500` → `S_3501` hub, east across two glide gaps → `S_3511` → `S_3514` 💾 "Topside": examine the pedestal →
   **Brocia Serum**; use it from Items (learn dash).
3. ⚔ **Gyalva** `S_3699` (`S_3698`) → **Sunset Statue**.
4. `S_3515` → `S_3305` (glide: Raval 12) → `S_3302` → `S_3301` (scene: Chester, Elena, Dogi) → Redmont.
- [RD leg-14, leg-15] the pedestal gives the Serum (Items → use → Dash); Gyalva 1200 HP on Normal;
  exit east → S_3515 → S_3305 (glide to the chest: Raval 12; then drop into the gap) → S_3302 → scenes → Mayor's
  study. Elena waits at the bridge monument [RD: Wing Talisman]; the figure standing by the road start is Gardner.
- Rec Lv **19** (farm Mozgouz in `S_3509`, 19-20) [A]. Gyalva: charged Ventus [A][J]; [G] uses Ignis.

## Leg 7 — town, sidequests, Abandoned Mine, boss 6 (`S_0200` → `S_2599`)
1. Edgar (`S_0122`/`S_0120`): Raval 20. Sister Nell scene at church. Buy Large Shield 2800 + Plate Mail 3500 [A].
2. Leave town → at the bridge monument **Elena** → **Wing Talisman** (`MEET_ELENA`, `S_1000`): warp unlocked.
3. **Missable** before the mine is finished: Christof escort (`side-content.md`) → Augite Brooch.
4. Warp `S_2003`; go to `S_2007` side, glide the chasm → **Bob's Pendant** → show **Aida** (`S_0130`) → **Nightfire Gem**.
   Needed to see in the mine / castle [A][G][J].
5. Warp `S_2003` → `S_2005` (door now open) → `S_2500` → `S_2501` → `S_2502` → `S_2503`: examine the mural → **Mission
   Tablet** + **double jump** (`ADOLAWAKEN`). Required from here on.
6. Down: `S_2502`→`S_2504` (Raval 50) · `S_2502`→`S_2505`→`S_2506` (Raval 25) →`S_2507` (**Emerald**; double jump + glide)
   →`S_2508`→`S_2509` (Katol, Raval 40) →`S_2510` (Raval 65) →`S_2511` 💾 → north ⚔ **Istersiva** `S_2599` → **Darkness Statue**.
   [RD leg-17] Every map from `S_2500` to `S_2599` has an exit record into the next (`S_2507` also a fall exit); the way is
   jumps, drops and glides. Chests seen: 2504 Raval 50 + 1000 G, 2505 500 G, 2506 Raval 25, 2507 Emerald, 2509 700 G +
   Katol + Raval 40, 2508 one (opening it gave nothing seen), 2510 not opened.
7. Warp home; tell Edgar. [RD leg-19] Edgar + Father Pierre: Dogi left for the Elderm Mountains.
- Rec Lv **23**; gear tempered to Lv.3 [A]. Enemies: Fozen, Robal, Geld, Barlen, Duradel, Gel-Grad.
- [RD leg-16, leg-17] kinds in the mine: M140, M150, M160, M170 (flies), M190, M500 (2510), M630. Edgar is in the Mayor's Study.

## Leg 8 — Elderm Mountains to the Harpies, boss 7 (`S_1003` → `S_4099`)
Before leaving (optional, `side-content.md`): Anya's game, Elena escort, Hugo / Antonio talk.
`…S_1102`→`S_1003` 💾 → double jump up → `S_4000`→`S_4001` (Berm Leaf 1, Raval 90) →`S_4002` (ice cave) →`S_4500`→`S_4501`
(Berm 2) →`S_4502` (ice floor, Raval 50) · `S_4501`→`S_4503` (Berm 3 behind ice: fire; Raval 70) →`S_4003`→`S_4004`
(Raval 40) →`S_4005` 💾 "Midpoint" → ⚔ **Ligaty** `S_4099` (`S_4098`).
- [RD leg-21, leg-22] Route as above by `S_4001`→`S_4002`→`S_4500`→`S_4501`→`S_4503`→`S_4003`→`S_4004`→`S_4005`
  (`S_4501`→`S_4503` is the top exit, y 54). Chest of `S_4002`: 1000 G. No monument between `S_1003` and `S_4005`. Ligaty
  fell at Lv 25. Kinds seen: M300 M310 M330 M350 M520 M870.
- Rec Lv **27**. Enemies: Kradel, Jigel, Halick, Zolmie, Pashhow, Ilba shell/core (fire on the shell), Salada (down-thrust).

## Leg 9 — Berhardt, Dogi, Terra Bracelet (`S_4099` → `S_4514`)
1. `S_4006`→`S_4007` → cabin `S_0180`: **Berhardt** (talk; scene).
2. `S_4007`→`S_4008`→`S_4009` (Berm 4; glide down-left to a Katol Elixir) →`S_4504`→`S_4505` 💾: meet **Dogi**; charged glide
   across, he throws the **Terra Bracelet** (`GET_BRACELET`). Required for walls, rocks, boss 8.
3. Break the cracked wall in `S_4505` → **Topaz**.
4. **Stone Shoes**: `S_4505` → `S_4508` → `S_4509` → `S_4510` (cracked wall, ice slides; chest; equip at once).
   `S_4504` ↔ `S_4507` ↔ `S_4506` ↔ `S_4505` is a side loop.
5. Climb: `S_4508` (Raval 140) →`S_4511` (Raval 120) →`S_4512` (Raval 140) →`S_4513` (Katol) →`S_4514` 💾 "Ice Caves".
- Enemies: Vi-Jigel, Almetron, Galgado, Mon-Jigel (spawns), Jigradel.

## Leg 10 — Icebound Cave, boss 8 (`S_4514` → `S_4599` → `S_0200`)
- Prep (warp): Hugo (4 Berm → Katol), Antonio (Raval 10/50/200 → gold + Jade Ring), Randolph (Jade Ring → Talisman of War),
  buy Banded Slayer 24000 / Shield 16000 / Mail 18000 [A][G] (leg 9's earth-charge extras: `side-content.md`).
- `S_4514` → ⚔ **Gildias** `S_4599` (`S_4598`) → **Light Statue** (`AFTER_BOSS`).
- Way back is caved in: Terra on the rocks (scene) → Chester wounds Dogi → Berhardt's cabin → warp to Redmont.
- Rec Lv **32**.

## Leg 11 — attack on Redmont, Valestein Castle east wing, boss 9 (`S_0200` → `S_5099`)
1. Warp `S_1000`: talk Gardner; fight the soldiers in town (`BATTLE_ADOL` → `AFTER_BATTLE`; Terra helps [G]) → Mayor's Study.
2. `…S_1103`→`S_1004` 💾 → Fran / Andre → `S_5000` → `S_5001` (spears) → `S_5002` (glide off the stairs: Raval 200)
   → `S_5003` (ice + swinging balls; Stone Shoes) → `S_5004` (East Tower Base, hub).
3. Up: `S_5005` (**Topaz** [1src; none seen, leg-32]) → `S_5006` (Ventus glide over the hole) → `S_5007`: Elizabetha, Christof, **Alice → Ivory Key** [RD leg-32].
4. Down: `S_5010` basement → **Battle Armor**. West of hub: `S_5009` (Raval 500) → `S_5011` 💾 → ⚔ **Death Faleon** `S_5099`
   (`S_5098`) → **Organ Pipe** (`STATUE`); doors unlock.
- Rec Lv **34**. Enemies: Ishguest, Selnade, Falan, Halvaiger, Kratica, Ishknight, Farighva, Xenovaiger.
  Chest ids ↔ [A]'s places for `S_5002`/`S_5003` (the Raval 200 chest's script is in `S_5003`) — confirm.

## Leg 12 — west wing, boss 10 (`S_5004` → `S_5199`)
- From the hub east: `S_5008` → `S_5500` (outside) → `S_5200` church: **Silver Pendant** (`GET_ELENA_PENDANT`).
- `S_5500` → `S_5108` → `S_5104` (West Tower Base, hub). South: `S_5103` → `S_5102` (icy; cracked wall → Raval 320) →`S_5101`.
  Down: `S_5110` (Firewyrm's Amulet on; **Battle Shield**). Up: `S_5105` (Raval 250) → `S_5106` → `S_5107` (Bishop Nikolas).
- East of hub: `S_5109` (Nightfire Gem: dark room, fake floors; Raval 380) → `S_5111` 💾 → ⚔ **Schultiger** `S_5199`
  (`S_5198`) → **Holy Cross** (`STATUE`).
- Rec Lv **35**.

## Leg 13 — organ, dungeon, boss 11 (`S_5199` → `S_5304`)
1. `S_5200` church: put **Ivory Key** (`UseKey00`), **Organ Pipe** (`01`), **Holy Cross** (`02`) → yes → hidden stairs.
2. `S_5300` (**Battle Saber**; hard glide climb) → `S_5301` (sinking platforms) → `S_5302` → `S_5303` 💾 "Dungeon".
   [RD] the Saber's chest is reached LAST: from `S_5302`'s y 12 exit into `S_5301`'s upper way, west across it, into `S_5300`'s
   upper exit (`README.md` Handover).
3. ⚔ **Zirduros** `S_5399` (`S_5398`) → bridge extends → `S_5304`: Elena (give the Silver Pendant), Bob, **Andre → Clock
   Tower Key** (`TALKANDRE`).
4. Warp Redmont: talk **Aida** at the church (event) [A].
- Rec Lv **35**+. Enemies: Pique, Erid, Radli, Torieze.

## Leg 14 — Clock Tower, boss 12 (`S_5303` → `S_5599` → `S_0200`)
`S_5303` → `S_5400` (Stone Shoes; use Clock Tower Key) → `S_5401` → `S_5402` → `S_5403` → `S_5404` → `S_5501` → `S_5502` 💾 "Keep".
| map | get | puzzle [A] |
|---|---|---|
| `S_5401` | **Moonstar Statue** (again; opens the door), **Ruby** #3, Raval 350 | weight platforms: lower 1, then 3, back to 1, ground, 2, 4, statue |
| `S_5402` | **Sunset Statue** | cogs and rising platforms |
| `S_5403` | **Darkness Statue** | torches (fire) move platforms; ride the cog-driven line |
| `S_5404` | **Light Statue** | rising platforms; drop down the hole |
| `S_5501` | Estarions (XP farm), urn 3000 G | — |
- ⚔ **Chester 2** `S_5599` (`S_5598` McGuire scene) → **unwinnable Garland** fight (`S_5699`): HP stays at 1 [G][A] → town.
- Rec Lv **42** [A] / 44 [G].

## Leg 15 — Genos Island, boss 13 (`S_0200` → `S_6100`)
1. Chester (`S_0121`) → **Brave Sword** (`TALKCHESTER`); Adonis scene; temper; buy **Spirit Necklace** 60000 if affordable.
2. Warp `S_1004` → south to the dock `S_1005`: talk Dogi → yes (`SAID_YES` "Let's go save Elena!") → `S_6002` → `S_6000` 💾.
3. North ⚔ **Dularn 2** `S_6099` (`S_6098`) → `S_6100` Temple Hall.
- Rec Lv **44**.

## Leg 16 — Dark Shrine → Garland → Galbalan (`S_6100` → `S_6299` → ending)
`S_6100` is the hub of `S_6101..S_6106` (each exits only to `S_6100` [D]; order below is [A]'s walk).
| map | loot |
|---|---|
| `S_6101` | Raval 750; **Emerald** #3 (cubby below) |
| `S_6102` | Raval 640 |
| `S_6104` | **Raval Armor** (drop onto the high platform), **Lotus Hammer** |
| `S_6103` | **Silver Chimes** (equip: skeletons stay dead) |
| `S_6105` | **Topaz** #3 |
| `S_6106` | Raval 720, 960 |
1. Warp home with Lotus Hammer + 1000 Raval → Adonis → **Raval Shield**. Warp back to `S_6000`.
2. Farm: Skull-Alnada rooms (Gold, Raval), Levynade (Exp) [A]. Target Lv **50**+.
3. `S_6100` → `S_6110` Spiral Staircase 💾 "Dark Shrine" → ⚔ **Garland** `S_6199` (`S_6198`). Brave Sword breaks his shield.
4. Save; step on the platform: `S_6200` → ⚔ **Galbalan** `S_6299` (`S_6298` cutscene). **No way back.**
5. Ending: credits; clear flags written. Victory = `S_6298` `BATTLE_END` / return to title (confirm in state).
- Rec Lv **51**. Enemies: Keratros, Balzarl, Doonos, Skull-Alnada, Skull-Magiste, Machvariese, Levynade.

## Route gates (what must have happened) [D scripts + A, G]
| gate | needs |
|---|---|
| `S_2003` door | Storehouse Key (Dewey, `S_2009`) |
| `S_1002` gate | Ruins Key (Nikolas, `S_0150`) |
| lava walking | Firewyrm's Amulet |
| long gaps | Ventus (charged glide) |
| `S_2500` mine | Edgar's post-lava talk + door open; Nightfire Gem for sight |
| high ledges | double jump (Mission Tablet) |
| cracked walls, `S_4599` | Terra |
| organ → `S_5300` | Ivory Key + Organ Pipe + Holy Cross |
| `S_5400` door | Clock Tower Key |
| `S_6199` shield | Brave Sword |
