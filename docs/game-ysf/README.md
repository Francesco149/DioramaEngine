# docs/game-ysf — play guide, Ys: The Oath in Felghana (XSEED Steam, `ysf_win_dx9.exe`)

For driver agents that see only numbers (map id, position, HP, flags). NOT engine RE. Guide facts are **leads until seen in
state** (tag `[RD]` when verified, `[RD-no]` when refuted). Verified so far: legs 1-3, 4 in part (walkthrough.md); the rest of the guide files are unverified.

| file | what |
|---|---|
| `walkthrough.md` | legs 1-16, New Game → ending: map chain, key items, events, level/gear, enemies, save |
| `bosses.md` | 15 story bosses + 2 optional: map, HP, tells, strategy, level |
| `mechanics.md` | keys, stats, gauges, bracelets, saving/warp, shops/upgrades, difficulty, carry-over |
| `side-content.md` | missable quests, collectibles, chests, Time Attack / Boss Rush, achievements |
| `exercise-checklist.md` | what a complete test corpus must touch |

## Source tags
| tag | source | good for |
|---|---|---|
| **[D]** | the game's data: `release/data*.ni/.na` (`MAP\SCENELIST.SL` 241 map records; `*.SEN` exit targets; `*.XSO` text + script names; `MISC\INVINFO.DAT`), `ysf_win_dx9.exe` strings + key tables. Outranks guides. XSO: strings and script names only (tools/formats/xso.py is written for Ys VI opcodes; control flow NOT read) | ids, names, exits, items, prices, keys |
| **[A]** | A_Backdated_Future, GameFAQs [#61642](https://gamefaqs.gamespot.com/pc/926944-ys-the-oath-in-felghana/faqs/61642) v1.06 (2012; written on PSP, has Steam notes) | route, chests, levels, boss HP all difficulties, upgrade costs, bestiary |
| **[G]** | Grawl, GameFAQs [#37717](https://gamefaqs.gamespot.com/pc/926944-ys-the-oath-in-felghana/faqs/37717) v1.3 (2005, JP PC original) | route, boss HP Normal, attacks. Names differ (Galvaran, Death Falcon) |
| **[J]** | らんの眼 (JP PC) [chart](https://rcktrncn.github.io/mysite/game/falcom/ysf/ysf-chart1.html) / [boss](https://rcktrncn.github.io/mysite/game/falcom/ysf/ysf-boss1.html) | third route order, boss tells |
| **[W]** | [Cosmos Gaming review](https://www.cosmosgaming.com/gaming/gaming-reviews/ys-the-oath-in-felghana-psp/) via search snippet (PSP) | EXP multiplier only |

Marks: `[1src]` one source; `CONFLICT`; `unknown` = confirm in state.
PSP-only features in [A] (bonus points, weapon level 4-9, double boost, Gallery, PSP cheat code) do NOT exist on PC.

## Controls [D: exe action table `0x556DB0`, default DIK table `0x57C7E0`, labels]
| action (in-game label) | ini name | default key |
|---|---|---|
| Attack / OK (also talk, examine) | `KEY_ACTION` | **Z** |
| Jump / Cancel | `KEY_JUMP` | **X** |
| Use Magic (bracelet) | `KEY_SHOT` | **C** |
| Use Boost | `KEY_USE` | **V** |
| Camp Menu | `KEY_MENU` | **Space** |
| Walk/Run | `KEY_WALK` | **L-Shift** |
| Prev / Next Bracelet | `KEY_SWORD_REVD` / `REVU` | **S** / **D** (agrees [G]) |
| Bracelet 1 / 2 / 3 (Ignis / Ventus / Terra order) | `KEY_SWORD0..2` | **1** / **2** / **3** |
| Move (8-way) | `KEY_UP`.. `KEY_DOWNRIGHT` | table holds **numpad 8/2/4/6/7/9/1/3**; guides play on **arrows** [G] — arrows-always-work is unknown, confirm |
| No-Fall toggle (Easy, Very Easy) | — | **F1** ("No-Fall (F1): ON/OFF"): one fall into a pit exit starts the same map again, then it is off |
| Quick Save (Very Easy, 18 maps) | — | **F12** the position saved / gone back to, **F11** forgotten (play `very-easy-keys`; `0x408c70`) |

Remap: `config_dx9.exe`; `config.ini` keys `Assign{KEY_*}`. Mouse/pad tables exist too.

## What a run needs
- Game copy (archives + exe); own profile dir: `common.ini` `UserProfileHere=1` puts saves beside the exe [D]. Saves
  `ysf_NN.nacci`, settings `ysf_win.ini` (`GameClearFlag`, `GameClearFlagEasy`, `GameClearFlagNightMare`), records `record.ta/.ta2` [D].
- Difficulty at New Game: Very Easy, Easy, Normal (default target here), Hard, Nightmare; Inferno after a clear.
- Keyboard only. Options worth setting early: dash auto (`AlwaysDashOK`) once Brocia Serum is used [A][G].
- Deep falls cost time: F1 No-Fall where a leg says so [A] (changes state; keep it off in traces meant to exercise falls).

## Handover (2026-12-24, after leg-46): the story is done
Filed (`tests/scenarios-ysf/`, each `corpus --check --target farm` PASS). Legs chain by `end:`; the side ones branch off a leg.
| scenario | from | what / ends with |
|---|---|---|
| leg-01 → leg-02 → leg-03 | New Game | quarry done, Ellefale beaten; save No.05 (map 36), Lv 8, gold 437 |
| leg-04 | leg-03 | town talks, Raval 7, Ruins Key, save No.06 at the Ruins Road (map 38), gate, into map 84 |
| leg-05 | leg-04 | Lv 9, Small Shield (Lv2) worn, ruins as far as S_3105; save No.08 (map 36) |
| leg-06 | leg-05 | ruins farm, Long Sword (Lv2) + Chain Mail bought and worn, Lv 13; save No.09 (map 36, list page 2) |
| leg-07 | leg-06 | rest of the ruins to the Ritual Area; save No.10 at the S_3399 monument (map 108), Lv 14 |
| leg-08 | leg-07 | Chester 1 (`rd fight --boss`), fall into the lava; save No.11 (S_3500, map 109) |
| leg-09 | leg-08 | Firewyrm's Amulet (worn), Raval 18, Lv 15; save No.12 (S_3500) |
| leg-10 | leg-09 | side branch (Long Sword): Damage Zone, the long slope; save No.13 (S_3506, map 115) |
| **leg-11** | leg-09 | farm to Lv 16 (S_3501 ↔ S_3500), Broad Sword (worn), slope; save **No.14** (S_3506 "Depths") |
| **leg-12** | leg-11 | Ventus Bracelet (worn), **Guilen beaten**; save **No.15** (S_3506): Lv 17, HP 155, gold 2407, Raval 37 |
| **leg-13** | leg-12 | up out of the Depths (Ventus), save No.16 (S_3500) |
| **leg-14** | leg-13 | S_3501 swarm to Lv 19, S_3511 glides, Brocia Serum used (Dash); save No.17 (S_3514 "Topside") |
| **leg-15** | leg-14 | **Gyalva beaten**, ruins exit, town, Broad Sword + Chain Mail tempered, Large Shield (worn), Wing Talisman; save **No.18** (town road, map 36): Lv 19, HP 166, gold 372, Raval 12 |
| leg-16 | leg-15 | Edgar, Sister Nell, temper, **Wing Talisman** warp, mine 2500-2503 (**double jump**); save No.19 (map 55) |
| leg-17 | leg-16 | mine 2502-2510: 8 chests, **Emerald**, Lv 22; save **No.20** (map 81 "Abandoned Mine") |
| leg-18 | leg-17 | warp home, Plate Mail bought, shield + mail to Max, equipped, warp back; save **No.29** |
| **leg-19** | leg-18 | **Istersiva beaten** (Lv 23), warp, Edgar told; save **No.30** (town road, map 36): HP 189, gold 380, Raval 1 |
| leg-20 | leg-19 | branch roads (M540, M890), Elderm `S_4000` / `S_4001` (M300, M330, M520), Lv 24; save **No.31** (Mountain Road, map 39): HP 195, gold 1045, Raval 1 |
| leg-21 | leg-20 | climb S_4000..S_4004, ice cave S_4500 / S_4501 / S_4503, M310 + M350 killed, Katol Elixir, warp map; save **No.32** (S_4005 "Midpoint", map 136), Lv 25 |
| **leg-22** | leg-21 | **Ligaty beaten** (Lv 26); save **No.33** (S_4005): HP 210, gold 4249, Raval 1 |
| leg-23 | leg-22 | `S_4006`..`S_4009`, `S_4504`, **Terra Bracelet** (`S_4505`), cracked wall, save room's chest; save **No.34** (`S_4505` "Within", map 148), Lv 27 |
| leg-24 | leg-22 | the same movie, then `S_4508` → `S_4509` → **Stone Shoes** (`S_4510`, worn), warp back; save **No.35** ("Within"), Lv 28 |
| leg-25 | leg-24 | `S_4511`, `S_4512`, into `S_4513`, warp back; save **No.36** ("Within"): HP 221, gold 6995, Raval 13 |
| leg-26 | leg-25 | `S_4513` (snipe farm on the way) → `S_4514` monument, Lv 29; save **No.37** ("Icebound Cave"): HP 227 |
| **leg-27** | leg-26 | camp pages (accessory, monster book, manual), **Gildias beaten** (Lv 30), cave-in, cabin, warp home; save **No.38** (town road, map 36): HP 233, gold 9501, Raval 13 |
| leg-28 | leg-27 | Gardner, **the town fight** (five M420), Mayor's Study, road to Valestein; save **No.39** ("Castle - Entrance", S_1004), Lv 31 |
| **leg-29** | leg-28 | Castle Hall, East Corridors, S_5010 (**Battle Armor**, worn; 1500 G), S_5009's trap floor; save **No.40** ("Castle - East Wing", S_5011): Lv 31, HP 238, gold 12706, Raval 13 |
| leg-30 | leg-29 | Wing home, Katol Elixir, Mirror x3 + Amulet x3, East Corridors farm to Lv 32; save **No.41** ("Castle - Entrance"): HP 247, gold 6606, Raval 13 |
| **leg-31** | leg-30 | **Death Faleon beaten** (Lv 33, HP 253), Organ Pipe; save **No.42** ("Castle - East Wing") |
| leg-32 | leg-31 | East Tower Stairs / Top, **Alice's Ivory Key**; save **No.43** ("Castle - East Wing", S_5011): Lv 33, HP 253, exp 165257 (Lv 34 at 166034), gold 6606, Raval 13 |
| leg-33 | leg-32 | warp Entrance, `S_5008`, church `S_5200` (Ivory Key placed), `S_5108`, `S_5110` (**Battle Shield**, STR item), `S_5109` (Raval 380), Lv 34; save **No.44** ("Castle - West Wing", S_5111, map 185) |
| **leg-34** | leg-33 | warp to town, Battle Armor tempered, Battle Shield worn, warp back, **Schultiger beaten**, Holy Cross; save **No.45** ("Castle - West Wing"): Lv 36, HP 270, gold 3531, Raval 93 |
| **leg-35** | leg-34 | warp Entrance, East Corridors, `S_5004` / `S_5008` / `S_5500`, organ (cross + pipe), `S_5300`..`S_5302`, Lv 37; save **No.46** ("Castle - Dungeon", `S_5303`, map 193): HP 276, gold 4499, Raval 93 |
| **leg-36** | leg-35 | `S_5302` platforms → `S_5301` from above → `S_5300`: **Battle Saber** (worn), Lv 38; save **No.47** (`S_5303`): STR 220, gold 7752 |
| **leg-37** | leg-36 | **Zirduros beaten** (Lv 40), `S_5304` (Elena, Bob, Andre: **Clock Tower Key**); save **No.48** (`S_5303`): HP 293, STR 226, gold 7752, Raval 93 |
| **leg-38** | leg-37 | the Clock Tower `S_5400`..`S_5404`, `S_5501` (four statues), Lv 41; save **No.49** (`S_5502` "Castle - Keep", map 204): HP 299, gold 11252 |
| **leg-39** | leg-38 | **Chester 2 beaten** (Lv 43), the lost Garland fight, **Brave Sword** (worn), warp; save **No.50** ("Castle - Entrance", map 40): HP 311, STR 250, DEF 229, gold 11252, Raval 128 |
| leg-40 | leg-39 | dock `S_1005` (map 41), Dogi, sail; save **No.51** ("Genos Island", `S_6000`, map 209) |
| **leg-41** | leg-40 | **Dularn 2 beaten** (Lv 44), back one room; save **No.52** ("Genos Island"): HP 316 |
| **leg-42** | leg-41 | the Dark Shrine (`S_6101`, `S_6102`, `S_6104`..`S_6106`), **Raval Armor** (worn), Lv 46, both Mirrors used; save **No.53** (`S_6110` "Dark Shrine", map 224): HP 328, gold 16318, Raval 138 |
| **leg-43** | leg-42 | **Garland beaten** (Lv 48); save **No.54**: HP 339, gold 16318, Raval 138 |
| **leg-44** | leg-43 | map 214's two Levynades (M850) over and over, Lv 51; save **No.55** (map 224): HP 357, gold 42918, Raval 1378 |
| **leg-45** | leg-44 | **Galbalan beaten** (`beam.py`), Chester's end, the goodbyes in Redmont, the harbour, the credits, the title, Exit |
| leg-46 | leg-45 | the next start with the cleared files: New Game on Inferno, the fights at the bridge, the first evening; save **No.56** (town road, map 36), Lv 1 |
| ta-ligaty | fresh + clear flags | Time Attack Ligaty (Lv 26), beaten |
| ta-bosses | fresh + clear flags | Time Attack Death Faleon, Gildias, Schultiger, Zirduros, Chester 2, Dularn 2, Garland, Galbalan (Nightmare too) |
| title-difficulty | fresh + clear flags | New Game Cancel, Inferno, Return to Title, Easy |
| wide-* (10) | their 4:3 namesake | 1920x1080 / 1280x800 / 1280x720; sharp text (`HighResoText=1`, shipped) in menus, menus-1280, ta-ligaty, menus-720, off in the others; leg-03 and leg-08 play out differently |
| menus, shop, save-load, quit-menu | leg-03 | every camp page and option; Cynthia + Mirror / Amulet used; slots written, loaded, deleted; title and exit |
| game-over | leg-02 | die in map 57, Retry, die, Return to Title |
| focus-lost | leg-03 (shop's inputs) | three focus losses (title, field, shop): ysnd_pause 0x5144d0 |
| quit-title-fps1 | quit-title's inputs | ShowFPS=1: 0x41d1b0 |

**The story is played to its end** (leg-45). A boss that eats an evening by hand: `tools/drive/beam.py RUN -j 6` (`bosses.md` §15; another
boss = another profile class: what to read, which inputs, what is worth what); one detached job, one line a round.
Levels: `beam.py RUN --boss foes --addr 0x30003aa0,0x30004460 --farm --level N -j 6 --horizon 130 --width 3 --tries 3 --loss 1 --redo 1`
from map 214 (the two M850, Lv 48, by the stair to 224): up to 1800 EXP a pair at Lv 48, 907 at 49, 454 at 50, halved per level; ~800 frames and ~40 s a round.
From level n to n + 1: 150 + 305.08 · (n − 1) EXP (Lv 51 at 381,229 in all). It also brought gold 42918 and Raval 1378: enough for one Brave Sword temper (15000 G, 700 Raval,
STR +2) or the Raval Shield (1000 Raval + the Lotus Hammer in 218); neither was needed.
**The ending [RD leg-45].** `ending R` (ysf.sh): Chester and Elena in 228, down the stair (z 23 → 10), the island, Redmont (34) under control again with Dogi:
everybody has a goodbye; the houses 30, 31, 32, 20, 24 (28 empty; 29 does not open); not visited in leg-45: the mayor's (27), its study (25) with
Edgar, McGuire, Elizabetha and Fran (`wide-goodbyes`). The town road (exit to 36) is the point of no return: Elena at the
harbour (41), the credits, the title. No monument in between: a save after Galbalan does not exist; the title's Exit writes `GameClearFlag=1` (`ysf_win.ini`); `record.ta2` (the story's best time, 5:35 here) is written too.

**Dark Shrine [RD leg-42].** 213 → hub 214 → 215 (`S_6101`) → 214 → 216 (`S_6102`) → the square hole at (-44, -12) → 218
(`S_6104`) → 214 → 219 (`S_6105`) → 214 → 220 (`S_6106`) → 214 → exit 0 → 224. The hole skips 217 (`S_6103`, Silver Chimes).
- 215: lower room y -4 → blue y0 (x 14..22) → `gs` (x z y) 26 39 4, 34 44 8, 28 46 12, 40 52 16, 42 60 20 → walk to (36, 60),
  `gl R 18 60` → `wps` down the west ramp → exit 0.
- 216: the first chasm: walk to (-13, 0), `L*3 {X|L}*12 L*4 {X|L}*12 L*6 {C|L}*3 L*60`. Walk off into the hole (not the outer
  floor: exits 3..6 are the abyss).
- 218: high platforms north to box001 (-60, y20, 9) = **Raval Armor** (camp Equip: armour row, column 6), drop, exit 0 (east of
  the bottom). Lotus Hammer (box002, among skeletons) left: the Raval Shield also wants 1000 Raval.
- 219: skeletons M500 (590) / M510 give no EXP and come back; plants M830 (703) die to `snipe` (Ignis) or `kl1` at no cost. Up:
  `gs` 42 43.5 -6, 22 52 2, 33 52 6, 49 50 6 (Levynade at (60, 52), `snipe`), 75.5 52 10, 75.5 56 14, then `up` past the
  moving spikes to (70, 56, 19), (56, 56, 19) and (43, 56, 23) (glide: walk-off macro `L*3 {X|L}*12 L*10 {X|L}*12 L*20` after
  90 idle frames), west over the top, exit 0.
- 220: north through the hall, `gs` 7 49 8, 8 58 12, -1 58 16, -11 63 20; walk to (-23, 63) (drops to y16); `leap R -34 54 16
  "px < -30.5 and abs(py - 17.075) < 0.5"`; walk into the hole (-36, 52); `way` south and east past the Levynades (55 a hit).
- `way` (ysf.sh: one search, one far goal) crosses these rooms without damage; `rd go` / `rd fight` die in them. Fire (`1`) must
  be selected before `snipe` / `kl1`. A level up refills HP: 45 → 46 in 219 by the plants was what made the leg possible.
- Left: Emerald, Topaz, Raval ×750 / ×640 / ×720 / ×960, Silver Chimes, Lotus Hammer, M840 / M820 never seen die at close range.

**Bosses of leg-39 / 41 [RD]** (stretches of `bosshp`, `SETTLE=20 CHUNK=200..250`, loss 15..40 a stretch):
- Chester 2 (`S_5599` = map 206, from 204 exit 1; actor kind 80, 3500 HP): sword only, ~240 a stretch, beaten at Lv 41 with
  the Battle Saber in ~3300 frames. Then 208: walk off its south exit's side by `rd go R 0 -2` (holding U walks back out).
  Garland there cannot be hurt; idle until HP 1.
- After it: town, room 25 → 27 → 26 (the door to 26: `rd walk` stalls, `R*40` / `U*40`), Chester gives the Brave Sword;
  camp Equip: column 6 of the weapon row. Dialog at the dock: `.*40 D*4 .*20 U*4 .*30 Z*6`.
- Dularn 2 (map 213, walk to (0, 80); actor kind 82, 4000 HP): `1` (Ignis), shots from range, ~270 a stretch, ~6000 frames.
  Actor state "off 08" = gone for a moment (wait); a search with "1 cells" = a hit that cannot be avoided: `dodge R 90 60`.

**Climbing a shaft [RD leg-38].** `rd map R --side` draws every ledge and moving platform: look at it first. `gom R` =
the live platforms (object addresses; x y z at +0x190; a platform's y = its floor, Adol stands at `py` = y + 1.075).
`gs` for fixed ledges; on moving ones `up R GOAL SCORE CELL` (ysf.sh) with the platforms' positions in CELL and
`abs(px - X) < 1.7 and abs(py - f32(OBJ+0x194) - 1.075) < 0.2` as GOAL, one platform per call. A "found" that is mid-air
(look at `py` against the platform) is redone with a longer SETTLE. **After a torch, press `2` again**: with Ignis
selected `C` shoots instead of whirling and every long gap fails.
- Torches: a jump shot; the fireball leaves ~11 frames after the press, about 1 above Adol (`.*30 X*6 .*2 C*3` lit
  `S_5404`'s second one from 3.5 away). A lit torch shows in `rd look`; in play, the platforms move.
- `S_5401`: east over the cogs to the y 12 ledge, torch at (22, y17), rising platform → y20 → y28 → y36 → the locked
  door (y48). Weights (x 6 / 10 / 14 / 18, pairs 1-2 and 3-4): stand on 1 to y 43, then 3 to 42, back over 1 to the
  ledge, 2, double jump onto 4 and again at once to the statue (26, y56); back through the door at (-6, 48).
- `S_5402`: `gs` alone: y16, y32, y50, the statue (23, y57), the door (-10, y64).
- `S_5403`: torch (-24, y4.5) from (-19, 10); platforms to the y8 ledge; the torch at x 0; buckets to y44, ledges to
  y60, the cog at (3, y76), y80 right, a charged Ventus glide with a double jump to y80 left, the statue (-32, y84);
  the same way back over a y76 foothold to the door (6, y84).
- `S_5404`: torch (36, y4.5, z 2.25) from the floor's east end, torch (8, y13) from the y8 ledge; footholds → y20 →
  bucket (20) → y32 → bucket (36) → bucket (28) → y56; the statue is at (0, y41) below the west end. Back up the same
  way (nothing leads up from y40). Weights: onto the moving bucket (x 24), 3rd (x 16), 1st (x 8), 2nd (x 12) until its
  y ≤ 72.3, back to the 1st, the door ledge (y80).

**Battle Saber [RD leg-36]** = `S_5300` box001 (x 37, y -56, z 4), reached only through `S_5301`'s upper way. From the
`S_5303` monument: exit 0 → `S_5302`; `2`, then `gs R x z y` (ysf.sh) along (31,4,-8) (41,4,-4) (41,8,-2) (37.5,8,2)
(45,8,4) (53,4,6) (57,8,10) (50,8,12), `gl R 33 8`, (21,7.5,14) (17,4,16); then from (16.5, z 3): `C*175 {DL|C|X}*14
{L|C}*10 {L}*40 {L|C}*3 {L}*90` enters exit 1 → `S_5301` (78, y 12, 20). West along z 20.5: glide the gap x 65..56
(`gl R 50 20.6`; kill the M410s first: they knock him off), one search `px < 13 and py ~ 9.1` across the sinking platforms,
walk to exit 1 → `S_5300` (54, -52, 6); walk to the chest. The `fight` helper with the Saber kills the M490s in seconds.

**Zirduros [RD leg-37, beaten at Lv 38].** `S_5399` = map 196: from 193 walk north to z 5 (intro, 34 HP). Actor kind 79 (M750),
HP 3300 = `f32(ADDR+0xd8)`, STR 218, DEF 210; a hit from within ±114° of its facing (`f32(ADDR+0x42c)`) does nothing. Sword
from behind: `zir R 0xADDR 8 150 25` (ysf.sh) over and over, `zir R 0xADDR 32 80 30` when nothing is found: ~25 stretches,
~3200 frames, 175 HP lost; the boost helps. Ventus / Terra / charged do nothing, Ignis -2.

**Organ [RD leg-35].** `S_5200` = map 189, three examine points on the upper floor (y 4), each one Z and Yes: cross at
(-2.4, 38.7), pipe at (3.4, 39); the organ seat itself (0, 39) says nothing. The stairs are behind the panel under the
platform: exit 0 is taken by walking from (3, 29) on the ground floor to (3, 33), then `R*60`. Up: waypoints (-10, 20),
(-13.5, 24), (-11, 33), (-8, 38); down: `rd search --goal "py < 1.2"` (`rd walk` refuses the ledges).

**Way there from a save [RD leg-35].** Wing → Valestein Entrance (map 40) → `rd walk` (-1, 70) → 160 → 161 → 162 → 163
(`cross`, no damage) → 164 (`wps` over `rd go R exit 1 --plan`, 16 HP) → 168 (`S_5008`) → 202 (`S_5500`) → 189. From
`S_5111`, `S_5109` eastward to west is a poor way (the floors drop under a search).

**Dungeon [RD leg-35].** 190 `S_5300`: a stair shaft, out by exit 1 (bottom) to 191; M490 (493 HP) ~1000 EXP (leg-36: no way from its stairs to the chest), M410
~355, M390 0; `kl` kills them without damage. 191 `S_5301`: exit 2 of 191 (80..84, y 0, 20) → 192 (0, 0, 0); exit 3
(y -12) → 192's floor -12. 192 `S_5302`: from its (0, 0, 0) the floor steps down east to exit 3 → 193; from the east
floor the way back up is over the platforms at z 3..10 (leg-36, above); walking, only west along y -12 (exit 2) into 191. M400 372 HP, M410, M490.
`rd go` walks into them until dead: use `wps` over `--plan`'s points (they are x,z,y) with a small LOSS.

**West wing [RD leg-33, 34].**
- `S_5109` (183, dark, without the Nightfire Gem): fake floors are `fallyuka_*` GoMesh that drop when stepped on; `rd map`
  draws them until they have fallen, so `rd go` / `wps` walk into holes. One `rd search` over the room works (from the west end
  to 185 in one call of ~60 s): `--goal "map == 185" --avoid "py < 0.6 or hp < 40" --cell "(map, px // 1.5, pz // 1.5)"
  --score "-hypot(px - 126, pz)"`, walk and jump macros. box001 (10, 15) = Raval 380.
- `S_5110` (184): the ramp up from the door runs through the exit box; go by the floor (`rd go 17 5`). East end chest
  (83.8, 3) = STR item. Battle Shield: `wps` (x, z, y) (74,3,4.1) (72,8,4.1) (70,14,4.1) (66,16,4.1) (58,11,4.1) (50,10,4.1)
  (43,10,4.1) (42,13,8.5) (43,16,12.1) (58,15,12.1), Terra C at the cracked wall (north), Z. Back: walk off south.
- `rd go` finds no path through the doors 40 → 160 and 202 → 182: `rd walk` (-1, 70) resp. (-32, 9) → (-32, 16).
- `rd fight --radius` not needed: kills in 182 gave the two levels' worth at Lv 33; `rd go` past foes cost 100+ HP a room.

**Schultiger [RD leg-34].** `S_5199` = map 188 (walk to (0, -10): intro), a side-view bridge. Actor kind 81 (M770), HP 2925 =
`f32(ADDR+0xd8)`. `fight R 0xADDR 0 14` (ysf.sh), a few times over: **no damage taken**, ~95 a turn, ~18 k frames at Lv 34.
`rd fight --boss --magic` is poor (63 HP for 87). Kill: Lv 36, Holy Cross.

**Warp map [RD leg-33].** R / L cycle Redmont, Ruins, Quarry only; the other areas are reached by U / D too: from Redmont
`U R` = Valestein Castle (rows Entrance, East Wing, West Wing; D moves). The Wing does not work indoors (leave the armory
first). The camp remembers its tab (`sp` may open on Load: X, `sp`, L / R to Inventory).
**Temper [RD leg-34].** Battle Armor / Battle Shield: 3750 G 300 Raval for **DEF +1**. Adonis's grid and camp Equip: column 3
is empty, the Battle pieces are column 4 (`R` x4).

**Death Faleon [RD leg-31, beaten at Lv 32].** Actor kind 78 (M740), HP 2712 = `f32(ADDR+0xd8)`. `ex R 1` from map 171,
`U*60` + `adv`, then `fight R ADDR 30 40` (ysf.sh): ~18 k frames, HP never under 112. What makes it: one short search per
turn judged 20 frames on (`--settle 20`), a dodge when nothing is found, Ventus charged shots in its green phase (sword,
Ignis and Terra did nothing there), time for MP to come back. Its spear ring = colour change. The camp menu does not open
in the fight; an Illusion Mirror used in `S_5011` was not there any more in `S_5099` (two full hits); the boost gauge
`f32(0x5c5d18)` (full 30000) is emptied by the intro.

**East Corridors [RD leg-30, 32].** `cross R M HP X Z` takes 161 ↔ 162 ↔ 163 without damage (walking = spears, 24 a hit).
`S_5003` (163) → 164: `wps R 40 ..` over `rd go R exit 1 --plan`'s points (x,z,y), swinging balls ~80 HP; `rd go` alone
dies. Farm (`corr R LV`): ~1200 EXP a room at Lv 31, ~500 a round of 3 min at Lv 32: not worth it past a level.
**East Tower [RD leg-32].** `S_5005` (165): 29-point spiral by `wps` (first two thirds lose ~120 HP; with an Illusion
Mirror used in the room, none); at (-0.2, -17.2, y 48) a gap: `rd search` with double-jump macros, `--settle 30`.
`S_5006` (166): the exit (y 8) is on the east stairs over a hole in the middle: up the west stairs from (-18, 0) to
(-9, 0), Ventus, `gl R 9 0 30`, walk east. Its ring floor hides a fall (exit 2): go round the rim. `S_5007` (167):
Alice (C630, talk from (11.6, 2.2)) gives the Ivory Key; Elizabetha, Christof talk. No Topaz seen on the way.
Cynthia: Katol Elixir 10000 G = +3 max HP.

**Tool faults [leg-31..38].** `rd search` ending the session (`c0000005 at eip 7ba7a414`) is fixed (`92d36d9`); a run
keeps its old binary: `rd new NEW --from OLD` after a build. `gs` / `up` with a time limit over ~150 s outlive the rd
call and print PENDING (`rd wait ID`).
`rd look` replays the whole movie: ~180 s at 40 k frames. `tools/job stop` of a helper leaves the `rd search` it started
running; it applies its path (`rd wait ID` from the busy message).

**Castle [RD leg-28, 29].** Town fight: M420 can be searched to death without damage; keep off the exit to the town
road (rotated box: stay at `px - pz < 7.6`), its message costs a hit each time. `kl R 0xADDR..` (ysf.sh) kills M420 /
M430 / M470 / M480 at no HP cost. S_5009: the floor is platforms over a fall into S_5010 (the way to Battle Armor:
walk `rd go exit 1` and fall); to cross to the monument use `leg R X Z` on each `rd go R exit 1 --plan` waypoint. S_5010:
spear traps (instant death if walked blindly; search with `hp` in `--avoid`), box001 (y 12) = Battle Armor.
Camp Equip: armour row is `D D`; Battle Armor is two `R` past Plate Mail (an empty cell between).
`nearest()` scans 8 pool slots only (`first()` 16); `pad()` toward a `first()` / `nearest()` is over the VM's token limit:
put the actor's address in.
**`S_4513` (156) [RD leg-26]** is a side-view shaft at z -16, floors stacked from y 0 to -74; exit 1 (map 157) at x 34,
y -33. In from 155: kill the M530 / M370 with Ignis, climb by the eastern floor (y -70 → -64 → -57 → -48 → -40), end with one
search `map == 157`. From 157 you arrive next to the exit. ~470 EXP a kill, ~18 foes, monument next door: the best farm so far.
**Sniping** (`rd search` per foe: goal its hp `f32(ADDR+0xd8) <= 0`, avoid any hp loss, `C` shots in the actions) kills
M530 / M370 at no cost with 33 HP left. ADDR = the first column of `rd map R actors`. Ignis MP refills in < 600 frames.
**Gildias (`S_4599`, map 159) [RD leg-27]**: beaten at Lv 29, HP 227, gear Max, Terra. HP 3000 = `f32(0x300950f0+0xd8)`
(pool 5). Repeated searches "boss −300, lose ≤ 40" with `pad` toward its (+0x50, +0x58), `C`, `C*30`, sword strings and
moves: ~25 calls, ~22 k frames. Its grab throws Adol to py 500 (not a bug; idling after it can be fatal: rewind). Do not
idle in the fight. Kill: Lv 30, +16 k EXP. After it: walk down to (0, -3), Terra C at the cave-in (-5, 1) → scenes → cabin
(map 33) → Wing (cursor starts on Redmont; monument "Bridge").
The way up to `S_4514` (legs 25-26): `S_4505` exit 3, jump north through the broken wall at (101.9, 32), `S_4508` →
`S_4511` → `S_4512` → `S_4513`; `rd go exit N --plan` + `wps` work everywhere but broken walls and `S_4513`.
Left behind: M870 (maps 134 / 135), chests of `S_4503`, `S_4004`, `S_4508` / `S_4511` / `S_4512` / `S_4513` (TAKARA_00 at
(-52.6, -6), box001 at (4.8, -60)), `S_4502`, loop `S_4506` / `S_4507`, Anya's game, Hugo / Antonio talk. The smith's page (0x4dc550: shop mode 4, state
4 / 5) is not listed in `unrun.md`: measure before chasing it.

**Climbing [RD leg-21].** `rd go` takes double jumps itself (rise 5.8, plain 2.95). Where foes kill on the way: `rd go R exit N
--plan` prints the way as waypoints, `wps R LOSS x,z,y ..` (ysf.sh) searches each without damage (S_4004: 20 legs, 0 HP).
Spike pits (floor below the start) can sit on a planned way (S_4503): search to the far side first. A level up heals fully.
Katol Elixir (Inventory, Z, Z) raised max HP by 3. M350 stands still until Adol is near; M310 is a closed rock (class npc)
until an **Ignis** shot opens it.

(leg-18's commit message says No.21: wrong, it is No.29 — the save list was left on page 4; `sv` writes row ROW of the page
SHOWN. No.28 holds a stray leg-18 save.)

**Ice caves [RD leg-23..25].** Closed M310 rocks are solid: Ignis opens them, or jump over. A cracked ice wall: Terra (`3`),
C facing it. A `wps` / search goal can pass while Adol hovers in the air: idle 40 frames and read `py` before building on
it. One `rd search` with all eight walk + double-jump macros and a 60-90 s limit beats many short `wps` legs; losing
states go back with `rd rewind`. A warp inside a map (`rd map R exits`, "here (+ N)") is taken by `rd go exit N` (fixed).

**What no scenario has entered:** `docs/game-ysf/unrun.md` (measured; `tools/xgame/unrun.py`). M500 (map 80, x -155) is still
not fought; M630 died without its attack observed.

**Time attack** (ini `[game] GameClearFlag=3` ..): a death's dialog → Return to Title lands back in the ranking, cursor kept;
rows Boss Rush, then the 15 bosses, Cancel. `rd fight --boss` works where the boss is an actor (Gildias, Garland and Galbalan are
not: fixed input patterns,
or `bosshp` in ysf.sh, which beat Gildias).

**Ventus climbs [RD leg-13].** A plain jump rises 2.95; C (whirl, no charge) ~6 frames into the jump rises 3.85 and
takes the +3 ledges of S_3505 (`vj`, ~900 of 3000 MP each). Stand back from the edge: a ledge overhead or a wall
face stops a jump started under it. `gl` = charged glide (~20 units level); `2` selects Ventus first (rollouts leave
Ignis on). Emerald (S_3505 box001, -47): from the -43 floor kill the M290 by the -48 ledge, then glide from that ledge.

Wish list, not measured by coverage since: 0x514c70 0x515570 0x515320 (sound fades), 0x427510 transition_draw, 0x401eb0
act_blend_col, 0x404ec0 mot_fx_b, 0x404740, 0x4051d0, 0x41ced0, 0x41d570. F11 / F12 (not in `rd`'s 32-key table): no
scenario. Warp, V boost, double jump, Ventus glide: in leg-16..19. Dash in the field: not used on purpose.

## Driving [RD]
`. tools/drive/ysf.sh` (adv, tk, ex, to, pk, sv, ld, armory, temper, here; comments there). `tools/drive/ysf_items.py R` = inventory.
- Farm runs need the reference's glyphs (`$DIORAMA_EPHE/glyphs/ysf.glyphs`; `rd` passes them; `rd gate` refuses `glyph_miss` ≠ 0). Close a
  filed leg with `DE_ED=ysf python3 tools/rhost/rhost.py corpus --check --target farm --only NAME`.
- Maps (`rd map R names`): 20 inn, 24 armory, 34 Redmont, 36 town road (bridge monument (34, -22)), 43 branch 1, 47 before quarry,
  37 quarry road, 53-56 quarry 1-2..storehouse, 58-64 quarry 1-7..1-13, 65 save + Edgar, 67 Ellefale.
- Town → quarry: `to R 36 43 47 37 53 54 58 59 60 61 62 63 64 65` (`FIGHT=8; GX=(--magic --tries 5)`); from 24, `34` first.
- Town → armory: `armory R` (`rd go exit 0` finds no path). `rd go` reaches every other exit on this route, drops included.
- Adonis: talk, `pk R 2`, then `Z Z` per upgrade (`temper R Z Z D Z Z …`); leave: X, X, dialog row 3, Z. Cynthia's rows: Talk / Buy
  Equipment / Buy Items / Leave.
- Ricardo's event: Elena, Gardner (map 36), Paul (37), Father Pierre + Sister Nell (church), then walk to (-8, 28) in town.
- Map 64: at (-9, 16) face +z, C, jump, C (candles); Ruby chest at (-3, y10, 12), Z. The Ruby is not among the item counts.
- Magic (Ignis + Ruby): a C press shoots at once (300 of 3000 MP); C held ≥ ~150 frames adds a charged shot on release (~25 boss HP, no
  further MP). Jumping works while charging.
- `rd fight R --volley 0 14 --max 1900 --tries 30` beat Ellefale (arena 0, 14; boss at (0, 22), 400 HP in object pool 2; attacks about
  every 96 frames for 11 HP at that build, dodged by timed jumps). Won within 3000 frames at Lv 7, HP 94.
- `rd look` draws only the last 120 frames (`--draw-near`): ~4 s at 1 k frames, 10 s at 9 k, 18 s at 30 k (2026-12-23).
- Savestate pool: ~10 named checkpoints exhaust it (`rd ck R drop NAME`); `ysf.sh` lowers the automatic ones.
- After Guilen S_3501 holds a swarm of ~30 M570 (117 hp; ~950 EXP a round at Lv 18): `rd fight --radius 40 --magic`
  from S_3500 and back; 4-9 rounds = a level there. Before him:
- Farming: S_3501 (map 110) 8 × M280, ~300 EXP a clear at Lv 15, ~240 at Lv 16; out to S_3500 and back respawns
  (`farm2`, ~2000 frames a round). Opening a monument heals without saving (X out). S_3502's `clr` walks into the pit to
  S_3508 (check `py` / rewind).
- S_3504 (map 113): the corridor's lava pits (3.5 wide, platforms 2.5) cost 3 HP / 10 frames; walking straight across
  costs ~45 HP each way, less than the fights. Kill the M620 on the chest's platform first (`rd fight R --radius 12
  --magic`: heals drop). `rd fight` there can walk out of the room or into lava.
- S_3505 down: `hop R 114 5 X Z` along (2,-15) (12,-20) (8,-26) (-2,-26) (-8,-25) (-16,-28) (-11,-34) (-2,-33)
  (-10,-40) (-18,-43) (-40,-43) (-43,-53) (-55,-55) (-68,-57): 5 HP lost in all.
- Variants: `{"inputs": "@scenario:NAME"}` + `{"ini": {section: {key: value}}}` in a hand-written `trace.jsonl`, then `rd gate`.
- Gyalva (map 130, 1200 HP, object pool 3; Lv 19 enough): walk the bridge to x 60. Rollout policies lose too much HP.
  He dives across the bridge, then hovers ~200 frames by it: jump attacks there (`bs R 3 180 20`, ysf.sh, five
  stretches, 140 HP lost). Guide's charged-Ventus tactic did ~40 a release: weaker than the sword.
- Guilen: Lv 16 + Broad Sword is enough; `rd fight --boss --hover --radius 80`, or `bossloop R SEED` (ysf.sh) when
  rollouts die at low HP. The kill gives Lv 17.
- `rd look` with `RHOST_TARGET=farm` set works since 2026-12-22 (it drew nothing before).
- Gap: `rd load-slot` / `save-slot` carry Ys VI's menu state numbers and summary layout (use `ld`, `sv`); Felghana's states: mechanics.md.
- Ruins: running past the foes costs 10-50 HP a room; `cross R MAP HP X Z` (ysf.sh) finds a damage-free way by search (~1-2 min).
- Past foes without fighting: `hop R M COST X Z` (ysf.sh), one short leg by search, chained along the room: the whole S_3505 slope at 0 HP
  lost. Up a ledge or over a gap: `jmp R X Z` (world point; raw arrows turn with the camera). A leg that stops short usually means a
  ledge (`jmp`) or a wall to go round (`rd map --png`). A walk that ends mid-air (py far below the floor) is a fall: load an earlier one.
- [RD, once] `Retry` after a field death in S_3504 came back at the loaded save point (map 109, inventory as saved), not the room's entrance.
- "savestate pool exhausted" can persist with no checkpoints listed: `rd stop R` (the next command replays). Keep few
  checkpoints; a `ck load` that failed leaves the bad stretch in the movie (check, `rd rewind`).
- `rd ram dwords 0x5c5484` (f32) = EXP of the next level: 19: 49378.
- A farm session that dies leaves the rd command waiting at 0 % CPU: `tools/job stop ID`, `rd stop R`; the next command replays the movie.
- `clr R` (ysf.sh) = kill the room's foes (`rd fight --radius 90 --min-hp 20`): flyers and lower floors included, 5-60 s a room.
- `rd go` says "no path" past a moved wall / opened gate GoMesh (S_3108, S_3109): `rd walk` waypoint by waypoint.
- Cynthia's equipment list: Z = confirm question, Z = buy; rows Long Sword, Banded Slayer, Large / Banded Shield, Chain / Plate / Banded
  Mail (`D` moves). Buying does not equip (camp Equip tab: Z, R, Z sword; D D Z armour). Adonis: a grid, columns = pieces, rows = weapon /
  shield / armour, `R Z Z` tempers the second sword. Item use: camp `sp R Z`, `D` to the item, Z, question (`main2_state` 3), Z = Yes.
- `ram dwords 0x5c5484 1` (f32) = EXP of the next level: Lv10 12333, 11 15229, 12 18430, 13 21936, 14 25747. Over-levelled foes give ~0.
- After a load, wait ~60 frames before `sp` (ignored earlier: the next arrows walk).
- **Warp** (Wing Talisman): wait ~60 frames after a load, then `sp R Z` (Inventory grid), `R` (the feather), `Z`, `Z`
  (Yes): the map. `main2_state` 2 = grid, 3 = question. The camp remembers its tab and item cursor (later: `sp Z Z Z`;
  `s32(0x5ecdcc)` = grid cursor, feather = 1). Cursor starts on the current area; R/L = area, Z, D = monument, Z, Z.
  Quarry list: Entrance, Storehouse, Depths, Aban. Mine.
- **Stacked rooms** (mine 2502, 2505-2510): `rd map R --side` first. `rd go` finds no way down / across: `rd search` with
  jump macros, `vs` (ysf.sh) for gaps; walking off a ledge is how one goes down. Glide: `gl`.
- **Istersiva** (map 83, walk to (24, 0)): HP holder = pool 4 (2000, fixed at (24, -5, 16)). Phase 1: Ignis, `rd fight
  --boss --magic --target 62 --radius 60` (kills the spat crystals, M580, too); ~1000 HP in 12 chunks of 1000 frames, no
  HP lost. Phase 2 (below ~1000): Ventus, `--boss --hover`, 600 HP in 3000 frames; the last ~230 HP by `rd search` with
  jump attacks toward (24, 9). Lv 22, DEF 140.
- A run keeps the binary it was made with: one older than `--draw-near` cannot `rd look` (rhost prints its usage).
