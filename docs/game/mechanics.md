# Mechanics — controls, moves, swords, progression, menus

Checked 2026-12-23: sword STR, Emel costs, item / equipment prices and values, shop lists, stock cap, level curve against the
game's tables and exe (`[DATA]`, `tools/formats/game_data.py`); open: keys, moves, patterns, flows (their own tags).

Tags: see `README.md`. EN labels in `quotes` are verbatim [EXE] strings. Hero = **Adol** (only playable character;
party members on the Romun Fleet are AI allies [ABF]).

## 1. Controls (keyboard)

### 1a. Default keys — config tool "Preset Type 1 [Arrows/ZXCV]" [PCGW screenshot][EXE]
Key actions are rebindable in the launcher/config tool (`config.exe`; Input Assignments tab), not in-game
(in-game Options content: unknown — confirm in state). Bindings are saved per action as `Assign{KEY_ACTION}` in the
ini (`0x406960` reads them [EXE]); **the rhost profile's ini decides what is live — check it before a trace.**
| action (`label`) | keyboard | gamepad | mouse | notes |
|---|---|---|---|---|
| `Attack/OK` | **Z** | Button 1 | (L-Button = OK when "always use L/R mouse buttons for confirm/cancel" is ticked — default ticked) | attack, talk, examine, open chest, menu confirm |
| `Jump/Cancel` | **X** | Button 2 | R-Button | jump; menu cancel / back |
| `Use Special` | **C** | Button 3 | — | sword magic (needs full magic gauge) |
| `Use Item` | **V** | Button 4 | M-Button | uses the item readied in the Item slot |
| `Camp Menu` | **Space** | Button 8 | — | opens the camp (pause) menu |
| `Walk/Run` | **L-Shift** | Button 9 | — | hold = walk (PROGRESS 2026-12-22, old FRONT: field-menus "shift-walk") |
| `Prev. Sword` / `Next Sword` | **S** / **D** | Button 5 / 6 | mouse wheel (fixed) | cycle swords |
| `Sword 1` / `2` / `3` | **1** / **2** / **3** | — | — | direct sword select |
| `Move Up/Down/Left/Right` | Numpad 8/2/4/6 | stick/pad | L-Button = `Mouse Movement` | |
| `Move Up-Left/Up-Right/Dn-Left/Dn-Right` | Numpad 7/9/1/3 | | | |
| fixed (not rebindable) | **Esc = Menu**, **cursor keys = movement**, mouse wheel = sword switch | | | |
- "Preset Type 2 [WASD/Mouse]" exists [EXE] — its bindings: unknown — confirm in state.
- Enter / Backspace roles: unknown — confirm in state (not listed in the tool).
- Tool warns some keyboards can't register 3+ simultaneous keys — irrelevant under rhost (scripted DInput8).
- Under rhost the mouse never moves [REPO rhost README]: drive everything from the keyboard.
- Movement is 8-way on a mostly top-down/isometric field (pre-rendered-looking maps, no compass; [ABF] uses
  N/S/E/W = screen up/down/right/left). Diagonals = two arrow keys held.
- ini knobs that change input feel: `DoubleClickFrame`, `RunWalkThreshold`, `DeadZone`, `PadAnalog`,
  `MouseButtonAlwaysOkCancel` [EXE ini keys] — effects UNVERIFIED.

### 1b. Moves (all swords) [F815][SNK][GAL][ABF]; keys = Preset Type 1
| move | input | use |
|---|---|---|
| Slash combo | Z, Z, Z (3 hits; Livart gets a 4th as it levels) | basic |
| Jump | X | dodge most boss attacks; Geis duel is all jump-then-combo |
| Rising spin / "up-thrust" | X, then Z **while rising** | spins, multi-hit; best vs fliers and most bosses ([ABF] "up-thrust") |
| Down-thrust / swordplant | X, then Z **while falling** | up to 4 hits, more dmg; **required** vs ground-type enemies on Grana-Vallis, shelled foes, bugs, Kishcarin |
| Jumping stab | Z+X together | small forward hop-stab; little use |
| Dash attack ("lunge") | tap toward facing, release, brief pause, Z | dashes forward, up to 5 hits |
| **Dash jump** | tap toward facing, release, brief pause, **Z+X same frame** | longest jump; **needed** for several chests and the Eldian Orb / Majunun room, Cave Lake chest, Limewater Capla Water [ABF][CS] — practise early; search for the frame timing in rhost |
| Sword switch | S / D or 1 / 2 / 3 | swap element mid-fight; locked out until you own 2 swords |
| Sword magic | C when gauge full | §2 |
| Use item | V | heals with the readied item (not in Catastrophe) |
- [RD leg05] **Dash jump** in state: `R*2 .*3 ZX*2` (tap 2 frames, release 3, Z+X together 2 frames) from standing
  → player motion `s32(player+0x8e8)` 2 → **269** (Brillante worn) → 3 (airborne); ~8 units along x in ~44 frames vs ~6.4
  for a running jump. The plunge (down-thrust) needs the airborne motion 3 at the Z edge (`gplstate.c` pl_attack):
  Z pressed while `pmot == 3` and falling. vy = f32(player+0x94), on_ground = u8(player+0x46c).
- [OWNER 2026-11-28] **Dash jump as travel / combat movement** (tricky timing): tap a direction, wait a moment, then
  Z+X → a boosted jump in the tapped direction; chained, it moves fast while attacking and dodging. The owner's window
  for the Z+X after the tap: ~200–500 ms (≈ 12–30 frames at 60 fps) — wider than leg-05's measured `.*3`: measure
  which waits work in state (`pmot` 269 then 3). Search macro: `R*2 .*12 RZX*2 .*30` (and the other 7 directions;
  whether the arrow must be held with Z+X: measure) — give it to `rd search --actions` for long walks and boss fights.
- Enemies/bosses taking **0 damage** = Adol too weak → level / upgrade sword / switch sword [SNK][F815].
- Some enemies are "black" (invisible/invulnerable) until you wear the **Rainbow Fragment**; shelled fliers in
  Limewater Cave are invulnerable without the **Bell of Silence** [SNK][ABF].

## 2. The three swords
Start: `Longsword` (temporary). Livart from Chief Ord after Demi-Galba; Brillante after Zonplas (Grana-Vallis);
Ericcil in Zemeth Sanctum after Ud-Meiyu [ABF].
| sword | element / colour | base STR | magic (`Use Special`) | sword skill (combo extension) |
|---|---|---|---|---|
| **Livart** | wind, blue, single-edged | 20 | `Maelstrom`: cyclone around Adol; Adol can move inside it; bigger per level [F815][GAL] | extended combo: 4 hits, slight pause, then rapid taps → 8+ hits (rhythm-timed, mashing fails) [F815][GAL] |
| **Brillante** | fire, red, double-edged | 23 | `Explosion`: leap + ground slam → fire wave straight ahead; strongest but hard to aim [F815][GAL][ABF] | **hold Z** ~3 s, release → charged swing + fire trail, multi-hit; any of the 3 combo steps chargeable [F815][GAL] |
| **Ericcil** | lightning, gold, pointed (rapier) | 18 | `Lightning`: bolt that bounces between all enemies, all hits on a lone target → best boss killer late [F815][ABF] | **tap Z rapidly** → after 3–5 hits Adol rears back and charges with lightning aura, up to 3 hits ~3× dmg [F815]; also used to cross under a floating pillar (Black Tabula) [ABF] |
- Sword-skill unlock: game prints "<element> Sword Skill can now be used" (PS2 wording [F815]); the sword level
  that unlocks it on PC: unknown — confirm in state (not in [ABF]'s upgrade table).
- Magic gauge ("MP"; ring/bar at the HUD's left [SNK][GAL]) fills from hitting enemies (and taking damage [GAL]);
  sword lv8 = auto-regeneration, lv11 = max regen speed [ABF][EXE]; Eldian Orb and Emelas Shield speed it.
- Element matching: Ark of Napishtim phase 1 orbs must be hit with the same-colour sword [ABF]. PS2 Hard/NM add
  colour-coded enemies only that sword can hurt [F815]; not on PC: of all 70 kinds only Ernst's three fairies resist a sword [DATA].

### 2a. Upgrades — Emel at Leav's shack, Port Rimorge (SW, lumber building) [ABF][EXE]
Emel = blue stones dropped by enemies; total shown under the gold counter [ABF]. Kishgal drops bigger Emel.
Upgrades open after reaching Port Rimorge (after boss 2 Geis) [ABF][REPO owner note in FRONT].
| lv | Emel cost (Normal) | STR Livart/Brillante/Ericcil | unlock (`Sharpened the sword.` + …) |
|---|---|---|---|
| 1 | — | 20 / 23 / 18 | |
| 2 | 5 | 27 / 30 / 25 | `Enabled use of <Maelstrom/Explosion/Lightning> sword magic.` (magic Lv.1) |
| 3 | 13 | 34 / 37 / 32 | |
| 4 | 34 | 41 / 44 / 39 | `Gained <Wind/Flame/Thunder> element.` |
| 5 | 88 | 49 / 52 / 47 | |
| 6 | 230 | 56 / 59 / 54 | `Increased <magic>'s power by 1 level.` (Lv.2) |
| 7 | 600 | 63 / 66 / 61 | |
| 8 | 1,540 | 70 / 73 / 68 | `Enabled regeneration of the magic gauge.` |
| 9 | 4,010 | 78 / 81 / 76 | |
| 10 | 10,900 | 85 / 88 / 83 | `Increased <magic>'s power to maximum.` (Lv.3) |
| 11 | 100,000 | 90 / 93 / 88 | `Increased regeneration speed to maximum.` |
- Costs are per sword per level; lv11 costs 250,000 on Hard, 500,000 on Nightmare [DATA: exe `0x52da34`, `0x52da5c`].
- Upgrade window labels [EXE]: `Select sword to strengthen.` → `Strengthening...` → `Sword strengthened.`;
  per-sword `Lv.%2d` / `Lv.Max`, `STR+%3d`; preview lines like `Maelstrom Lv.2 / Wind Element / Automatic Magic
  Regeneration`. Not enough Emel → `NotEnough` image. Window code `0x40e9b0` / `0x40d570` / `0x40cc20` — never run in
  the corpus yet [REPO FRONT human queue].
- [RD leg03] Seen flow (Livart 1→2, 5 Emel): `Select sword to strengthen.` list (Lv/STR+/Next) → Z → `Strengthen this
  sword?` Yes/No (cursor on Yes; Z pays the Emel at once) → `Strengthening...` (~115 frames) → `Sword strengthened.` with
  `Lv. 1→2`, `STR+ 20→27`, `Sharpened the sword. Enabled use of Maelstrom sword magic.` → Z back to the list. Z on a sword
  you can't afford (Livart Lv3, 13 Emel, at 0) = red `Insufficient emel.` popup (window state 3, 80 frames or any key);
  the panel then reads `Maelstrom Lv.1`. X closes.
- [RD leg04] Livart 2→3 (13 Emel): result panel `Lv. 2→3`, `STR+ 27→34`, text only `Sharpened the sword.` (no unlock
  line at Lv3). Leav's menu: choosing `Stop talking` closes everything; a further Z re-opens the talk.
- [RD leg04] Livart 3→4 (34 Emel): `Lv. 3→4`, `STR+ 34→41`, `Sharpened the sword. Gained Wind element.`
- [RD leg03] Maelstrom: the Livart gauge (f32 0x57a0c8) must reach 3000 (Livart Lv2); ~4000 frames of fighting at Lv8
  in Canaan Plains 1 filled it; C fires it and zeroes the gauge.
- Leav also forges **Emelas Armor** for 100,000 Emel after the Romun Fleet [ABF].
- [RD leg14] Upgrades bought (Leav, 116, after a Wing from Kishgal Midpoint → Port Rimorge `Plains`): **Brillante 8→9
  (4,010)**: STR 250 → 258 (Brillante STR+ 73 → 81); **Livart 6→7 (600), 7→8 (1,540)**; **Ericcil 6→7 (600), 7→8 (1,540),
  8→9 (4,010)**: 15,641 → 3,341 Emel — the table's costs confirmed. Leav's `Select a choice` menu (Talk / Temper sword /
  Stop talking) ignored `D` + Z sent 20 frames after it opened (a second `D` ~120 frames later worked); after `Temper sword`
  `up_state` 2 = the list, 5 = Yes/No (Z Yes pays at once), Z ~240 frames later returns to the list. Leav's first talk this
  time = a new scene about the Emelas book (~270 frames of Z) before the menu.
- [RD leg15] **Lv10 ×3** (Leav, 116; Wing → Port Rimorge `Plains`): Livart 8→9 (4,010), 9→10 (**10,900**); Brillante 9→10
  (10,900: `STR+ 81→88`, `Increased Explosion's power to maximum.`, STR 253 → 260); Ericcil 9→10 (10,900): 83,341 → 46,631
  Emel. Chosen over the Emelas Armor (100,000 Emel, not affordable at 83k; Lv10 ×3 = 36,710 maxes all three magics).
  Leav stood at (1.4, 1.6) this time (talk facing `UL` from (2.5, −0.4)).
- [RD leg15] **Herb** (V) heals 100 HP. Croix: Blue Potion 8,500 G (bought 3 → 5 held with the Kishgal chest), Herb 400 (×8 →
  9). Croix answers from ≈(2.4, 7.4) facing `R` (kind 106 at (3.8, 8.6)).
- [RD leg15] **Accessory grid** (Equip, 5 wide) seen at Lv43: 0 Wooden Bracelet, 3 Lucky Silver Coin, 4 **Daylight Stone**, 5
  Rainbow Fragment, 6 Bell of Silence, 9 Bloody Nail, 13 Heavy Belt, 14 Galba Hand, 15 Runed Earring, 16 Magic Talisman,
  17 Sylphen Boots, **19 Winged God Emblem**. Slot row: from the shield (1) `D` → 5 (accessory 3); `R` wraps 7 → 3. A worn
  **Daylight Stone revives once**: dying (HP 29 → 312 at **f47784**, in one frame: HP never reads 0) refilled HP 312 and removed it (slot −1, count 0).
- [RD leg15] **Wing**: control returns ~215 frames after the arrival frame (walks before that do nothing). Cursor moves
  seen: 0 Rehdan `U` → 3 → `U` 2 (Kishgal) → `U` 5 (Grana) → `U` 1; 5 `D` → 6 (Limewater) → `D` 4 (Rimorge); 4 `D` 3 `L` 2.
- [RD leg15] **Chests**: a Z sent while still walking into the box did nothing several times (52, 149, 143, 53); a second
  `<dir>*4–6 . Z*5` push-and-Z opened it every time.

## 3. Stats & levels
- Status screen fields [EXE]: `HP`, `STR`, `DEF`, `Exp`, `Next` (`Next Enough` = ?), level.
  Base HP / STR / DEF run linearly from 60 / 25 / 30 at Lv1 to 400 / 215 / 210 at Lv60, floored; a level's Exp = 150 +
  18,000 · l / 59 (l = level − 1) [DATA: `gameinfo.dat`]. Effective STR/DEF = base + sword/shield/armor/accessories.
- [RD leg09] A level-up refills HP (Lv32 / 33 / 34: 122 → 239, → 248 / 249, → 252 / 255). Lv30 → 35 ≈ +5–6 max HP a
  level (232 → 260). Seed of Defense used from the Inventory (items index 28): DEF 206 → 207.
- Seeds (permanent): Seed of Vitality Max HP +5, Seed of Power STR +1, Seed of Defense DEF +1 [ABF]. Use at once.
- Luck stat: raises crit rate (maybe drops) [F815][CS] — Lucky Silver Coin.
- Guide levels: ~4 for boss 1, 8 Geis, 20 Zonplas, 25 Ud-Meiyu, 38 mid-game, 50 final, 57–60 Majunun [ABF].
  "You WILL have to grind" [ABF].

- [RD leg16] **A kill's Exp, in full** (0x46c980 / 0x46c8d0; enemy stats 0x42f5e0): enemy level = its enemyinfo record
  (0x578a9c + 0x108·(kind − 14)) **+0xE8**, fixed per kind (not per map); its Exp = 2^((rec +0xDC − 50) / 20) × (10·(lv − 1) +
  15) (the curve 0x578ae0 / 0x578ae4 = 15 / 605); the kill pays that × **1.2^min(3, enemy lv − Adol lv)** above, **÷ 2^(Adol lv −
  enemy lv)** below (pcurve 0x578aa0 +0x1C 1.2, +0x18 2.0), × the equipment's Exp multiplier **0x5799e4** (1.5 with the
  Starlight Medal, else 1), floored. Bosses have rec +0xDC = 140 (×22.6): kind 39 Piana-Pius Lv35 (8,032), **kind 79
  Deadollon Lv45 (10,296)**, **kind 80 Piana-Pullus Lv49 (11,200)**, **kind 81 Gaposasura Lv44 (10,071)**, kind 72 Lv50 (only
  in debug map 219), kind 58 Kishcarin Lv45 (+0xDC 100: 2,573); kind 57 = Majunun's Lv60 (+0xDC 50: 605). Highest regular
  foes before the Ark: Lv47 (kinds 62 / 63 in 51 and 53). Kinds 76–78 are Lv50 but placed by no .SCT (spawned in the Ark?).
  The boss HP formula checks: 2^((+0xC8 − 50)/20) × (60 + 340·(lv − 1)/59) = 952 Pullus, 1,774 Deadollon, 2,462 Gaposasura.
- [RD leg16] **Drops** (0x454a00): each id of the record's +0x50 list (8, −1 none) with rate +0x70 (float, %) × (1 + 0.1 ×
  the player's pstats +0x10 (6 at Lv43–50 with the Lucky Silver Coin: ×1.6)) × (1 + min(0.05 × juggle, 0.5)) > rand % 100.
  Emel items 68–72 = 1 / 5 / 30 / 150 / 800 Emel, picked up by walking over them (× 0x5799e8, 1.0). Bombs: 800 Emel 36 %,
  Honey 50 %; kind 63: 800 Emel 50 %; kind 47: 800 Emel 30 %; kind 48: 150 Emel 100 % + 80 %, Herb 2 %.
- [RD leg16] **Lv11 = 100,000 Emel per sword** (Leav's list at Lv10: `Next 100000` on all three; Normal). Not bought.
- [RD leg16] **Emelas Armor**: Leav's first talk with ≥ 100,000 Emel goes straight to `…you seem to have quite a lot of
  emel with you.` → `Give her the emel?` (`All right.` / `Sorry...`) → ~300 frames → `Obtained Emelas Armor.` (item 15;
  Emel −100,000) → her menu. Worn (armour list `R` ×1 from Galba): DEF 253 → 261, MaxHP 352 → 387.2 (+10 %).
- [RD leg16] **Emelas Gloves** (item 38, Pullus's chest): accessory grid index **10**; STR +5 / DEF +5 (282 → 287, 261 → 266).
  The Starlight Medal = grid index **8**. Seeds of Vitality (Kevin, 20,000 G, buy-list row 5): 3 used (one from 44's chest)
  → MaxHP 387.2 → 403.7 (bonus 0x579aac 10 → 25).
- [RD leg16] **Sell** at Croix: `Buy/Sell` → panel `D` (tx_cur 1) → Z → the held-item grid (Chito first) → Z → Z = sold
  (Chito Nut 15 G). Croix answered facing `UR` from (2.75, 6.94) this time (no greeting).

## 4. Status ailments [F815][ABF items]
| ailment | visual / effect | prevent (accessory) | cure item |
|---|---|---|---|
| Poison | green bubbles, HP drains | Silver Armlet | Kamio Flower, Limurian Shroom, Capla Water |
| Confusion | stars over head, **controls reversed**, wears off | Runed Earring | Orio Fruit, Limurian Shroom |
| Heavy (PS2 "Slow") | purple rings, move speed way down | Sylphen Boots | Orio Fruit, Limurian Shroom |
| Curse | purple skull, attack down | Magic Talisman | Orio Fruit, Limurian Shroom |
- Winged God Emblem prevents all [ABF]. Galba Armor poisons its wearer (Silver Armlet cancels it); Heavy Belt
  inflicts Heavy [ABF]. Sources: poison = new enemy past Canaan Plains bridge, mandragora fumes [ABF][GAL]; Yuleafas
  (confuse+poison), Borgilums (confuse+heavy) in NW Quatera [CS names].

## 5. Items & equipment
- Equip slots [EXE help lines]: Sword (`Ready a sword.`), Shield (`Ready a shield.`), Armor (`Equip a suit of
  armor.`), Accessory (`Select an accessory.`; 1 slot at start + 4 `Accessory Slot` pickups [ABF]), **Item**
  (`Ready an item.` — the one consumable `Use Item` fires; **can't change it once a boss fight starts** — ready
  heals before every boss [ABF]).
- Consumables [ABF]: Chito Nut 20 HP (30G) · Honey 50 HP (100G) · Herb 100 HP (400G) · Wild Fowl Meat 180 HP
  (1,500G) · Blue Potion 300 HP (8,500G) · Capla Water = full HP + all status + full magic gauge (chests only; 6 in the
  game [CS]) · Kamio Flower poison (40G) · Orio Fruit heavy/confuse/curse (200G) · Limurian Shroom all status (300G).
  Max held per consumable: 9 Normal, 5 Hard, 3 Nightmare [DATA: exe `0x530b44`, `0x445990`].
- Shields: Buckler 6 (start) · Round Shield 12 (410G) · Rehdan Shield 18 · Kite Shield 25 (4,600G) · Galba Shield
  30 +5 STR · Emelas Shield 40 + faster gauge. Armor: Hard Leather 8 (100G) · Ring Mail 16 (670G) · Banded Mail 24 +10%
  gold · Breast Plate 32 (6,200G) · Galba Armor 42 (poisons) · Emelas Armor 50 +10% HP, sometimes nullifies damage.
  Accessories: list in `side-content.md` §3.
- Event items (Map of Canaan, Wing of Alma, tabulas, keys, mirror fragments …) in `walkthrough.md`.

## 6. Shops [ABF][EXE]
| shop | where | sells |
|---|---|---|
| Kevin's Wares | Rehdan Village, far SW across the west bridge | Chito Nut 30 · Honey 100 · Herb 400 · Kamio Flower 40 · Hard Leather 100; later (after Romun Fleet) also Wild Fowl Meat 1,500 · Seed of Vitality 20,000 · Limurian Shroom 300 [DATA] |
| Croix's Wares | Port Rimorge, near the stairs below the entrance | Chito Nut · Honey · Herb · Wild Fowl Meat 1,500 · Blue Potion 8,500 · Kamio Flower · Orio Fruit 200 · Limurian Shroom 300 |
| Rose's Wares | Port Rimorge, castle-like building next to Croix | Round Shield 410 · Kite Shield 4,600 · Ring Mail 670 · Breast Plate 6,200 · Magic Talisman 1,300 · Silver Armlet 20,000 |
| Leav (sword upgrades) | Port Rimorge, SW lumber shack | §2a |
- Catastrophe lists [DATA: exe `0x568624`]: Kevin Hard Leather (later also Seed of Vitality); Croix Seeds of Vitality
  20,000 · Power 25,000 · Defense 25,000; Rose unchanged.
- Flow [EXE]: `Select transaction type.` (buy / sell) → `Select item to buy.` / `Select item to sell.` → quantity
  `(1-%d)` → confirm (`w_AskBuy` / `w_AskSell`). Bought-out rows show `---Sold Out---`; key items show `Priceless`;
  sell list shows `Sell Price`. Buying Rose out → Rose's Influence → Croix pays +50% on sales [ABF].
- Corpus already ran a buy (Hard Leather, Rehdan) and sells; the quantity box (`(1-N)`) never ran [REPO FRONT].
- [RD leg04] Rose's buy list (Lv17): Round Shield 410, Kite Shield 4,600, Ring Mail 670, Breast Plate 6,200, Magic
  Talisman 1,300, Silver Armlet 20,000; the header previews DEF for the row (`108↑114` for the Round Shield). Croix's stall:
  from the stall's front Sa'ud (`Oh, are you new around here?`) answers instead — not reached this leg.
- [RD leg03] **No quantity on PC**: Z on a buy-list row opens a Yes/No box for ONE item (window flag 6, 0x422190); the
  count mode (flag 5, `(1-N)`; 0x420520 steps the count ±1 per press) is set by no code in this build — buy twice for 2. Box cursor 0 Yes / 1
  No (L/R). A row you can't afford (Herb at 200 G, Rose's Round Shield) = `Insufficient Gold` over the row, no box. Box title
  `Buy this item?` / `Sell this item?` (`Sell Price` column). Croix's list = Chito 30,
  Honey 100, Herb, Wild Fowl Meat, Blue Potion, Kamio, Orio, Limurian; stock shown = 9 − held (max 9). Sell = the held
  grid → Yes/No → half price (Chito 15 G). Inputs in a fresh talk/shop menu are dropped for ~40 frames after it opens;
  list/menu cursors need the key held ≥3 frames there.
- Gold "G"; enemies drop gold + Emel; Thief's Glove / Banded Mail +gold, Emel Mallet +Emel, Starlight Medal +EXP.

## 7. Catastrophe Mode (PC only) [ABF][STEAM][DE][EXE]
New-game toggle (`Standard Mode` / `Catastrophe Mode` [EXE]), combinable with each difficulty. Item slot can't be
used; healing drops are consumed on pickup; no healing items for sale; only Seeds + Capla Water exist; healing-item
chests hold Capla Water; Capla Water no longer heals HP (status + gauge only). Save names get ` (Catastrophe)`;
inventory uses a separate Catastrophe grid (`cMenuInventCtrlCata` [EXE]). Achievement "Bag of No Tricks" = clear it.
- [RD catastrophe-field] A standard save patched `catastrophe=1` (`rd new --save-patch`) loads in Catastrophe (`catastrophe`
  0x57a014 = 1); the camp menu's footer reads `Normal (Catastrophe)`, the save list tags both rows `Catastrophe` (red,
  above the place). **Equip**: Weapon / Shield / Armor / Accessories only (no Item slot; the HUD has no item box);
  `cata_equip_*`. **Inventory**: EVENT ITEMS 5×4 (0..19) + ITEMS 20 21 22 / 23 = Seed of Vitality / Power / Defense /
  Capla Water (`cata_inv_*`, table 0x559548); a carried Chito Nut (count 1) / Honey (0) from the Standard save are not
  shown. **Kevin** (map 8, Lv3): the buy list = Hard Leather alone (`---Sold Out---`, already owned) — the heal items are
  gone; the sell side is a 4-slot grid (22 23 24 / 21 under 22, `cata_sell_*`, ids 22..24 refused by 0x423560): empty
  here, nothing sellable. **Drops** (map 23 Woods of Quatera: kind 14 Chito 1 %; kind 27 Honey 5 % / Emel 1 10 % /
  Kamio 12 %): picked up = used at once (0x4ad530: ids 16..20, 25..27; count[id] = 0, a `Cure Status` / heal popup) —
  Kamio at f7175, Honey at f7504: **HP 26 → 71/71** (Honey count stays 0). A drop is not takeable until it settles
  (taken 50 / 81 frames after the kill). The kill's drop roll repeats with the kill frame's RNG index: varying only
  the last blows (k = 0..8 frames) gave 3 outcomes; waiting 263 frames first gave the Honey.

## 8. Saving, loading, warping
- **Monuments** (Spirit Monument / Silver Monument [ABF]; "Monolith" [CS]) = touch to heal + save; usually one at
  each area entrance and before each boss [ABF]. The map object is `save_00.ymo` [EXE].
- **Wing of Alma** (event item, Grana-Vallis Mountain chest) → fly to any monument already touched [ABF]; the PC's
  "warp between checkpoints" [STEAM]. Touch every monument you pass.
- Camp menu has `Save` ("Save your gameplay session.") and `Load` [EXE]. Saving anywhere vs only at monuments:
  UNVERIFIED — corpus scenario field-menus "saved slot 2" from the pause menu [REPO] suggests save-anywhere (PSP:
  quicksave from menu then quit [SNK]). Confirm in state.
- [RD leg02] Walking into a monument heals to full (Coastal Road monument: map 100 "Coast Town Entrance" at about
  (0.3, 4.6), up the slope N of the path, not in map 99); `Z` facing it opens the `Save` screen (8 slots per page,
  `Save your gameplay session.`, cursor on the last-used slot); Z on a slot writes at once (no confirm seen for an empty
  slot), the menu closes itself. Place name for that monument: `Port Rimorge - Coast`. The camp menu itself has no Save
  tab in the field (only Equip / Inventory / Load / Options).
- [RD leg04] CORRECTION to leg 2's "closes itself": after writing a slot (Limewater Cave monument, No.10) the save
  list stayed open showing the new row; `X` closed it. Monument save opens only facing the stone (in map 162 from
  (4.97, 7.55) `L` or `D` + Z worked, `U`/`R` did not).
- [RD leg03] Same 4 tabs in Port Rimorge (no Save, no Map tab even with the Map of Canaan;
  Inventory shows an `EVENT ITEMS` grid beside `ITEMS`). Save list: 8 slots per page,
  `R`/`L` flips the page (No.09 = page 2 slot 1); the page is remembered. An occupied slot asks a confirm whose cursor
  starts on No (`Overwrite this save file?`): `L` then Z overwrites. The save screen closes itself right after writing.
- Files: `ys6_NN.nacci` = slot NN+1; title probes 64 names; slot rows `No.%02d`, empty `-- No Data --`,
  `-- Broken Data --`; `Delete this data?` [EXE][REPO]. Location: retail = `%APPDATA%\FALCOM\ys6_win\` (exe code,
  [REPO]) — CONFLICT [PCGW] says `%USERPROFILE%\Saved Games\FALCOM\ys6_win\`; under rhost the profile dir is hermetic.
  Steam/GOG cloud strings exist (`Failed to write save to the Steam Cloud.`) — whited out under rhost.
- Load errors [EXE]: `Version mismatch.`, `File is corrupted.`, `File doesn't exist.`.
- Corpus saves: slots 1–7 written by field-combat … boss-1 (slot 7 = after boss 1) [REPO FRONT].

## 9. Game over
- Choices [EXE]: `Retry` / `Return to Title`. Retry seems to restart in the room / at the boss where you died
  ([ABF] Majunun: "you'll just reload and be in the same room") — exact restart point UNVERIFIED. Corpus town-shop
  + boss-1 contain game overs [REPO FRONT].
- Geis duel (boss 2) can be lost with no game over [ABF][CS].
- Daylight Stone revives once from death [ABF].
- [RD leg04] CORRECTION: **Retry = reload the last save** (not the room where you died). Twice tested: died in Canaan
  Plains 1 (map 92) after loading No.09 → Retry put Adol at the Plains monument (map 95, (2.04, −10.40)) with No.09's
  Lv8 / 95 G / 1 Emel (all progress since lost); died in map 94 after saving No.10 at the Limewater Cave monument →
  back at (4.72, 7.55) in map 162, full HP, No.10's stats. The menu is a GoWndDialog (header row + `Retry` +
  `Return to Title`), cursor starts on `Return to Title` (2): `U` then `Z` (wait ~20 frames after the box appears or
  the Z is dropped); the reload takes ~100 frames. [RD gor2, 2026-11-30] the cursor started on `Retry` (row 1): a plain Z
  at 21 frames after the box (not dropped) retried; `D` + `Z` → the title. Which row it starts on is unexplained (the
  dialog's input 0x49a7b0 keeps a cursor; leg 04's box may have followed an earlier dialog) — read `dialog()` first.
  Scenarios: `game-over-retry` / `game-over-title` (Canaan Plains 1, No.09); town-shop (1 Retry, 1 Return to Title) and
  boss-1 (12 Retries) die too (hybrid hook counts).

## 10. Difficulty
- Chosen at New Game: **Normal / Hard / Nightmare** [4G][ABF HP columns]. CONFLICT: some reviews mention Easy;
  difficulty labels are images, not strings [EXE] → read the picker in rhost. Last choice persists in ini
  `TitleGameDifficulty` [EXE].
- Nightmare unlock: PSP = clear Normal [SNK]; PC: ini has `GameClearFlag`, `CLEAR_NIGHTMARE`, `CLEAR_CATASTROPHE`
  [EXE]; [4G] says all three selectable at start in the JP standard edition — unknown — confirm in state.
- Harder = more boss HP (table in `bosses.md`), more boss attacks; PS2 adds colour-coded enemies, black unkillable
  enemies, pricier lv11 and Seeds, enemy crits on NM [F815] — PC UNVERIFIED but for lv11 (§2a).

## 11. Title screen [EXE][REPO]
- Boot: Falcom logo (`logo.avi`) → opening movie (`opening.avi`) → title (`title_000.dds`); title idles; f~450 to
  title under rhost [REPO findings]. Movies skippable? unknown — confirm in state.
- Menu items [EXE `0x499cb0`]: `New Game` · `Load Game` · `Options` · `Achievements` (+ the Time Attack window
  `0x4a0ad0`, label unknown — an image). [RD ta1] Entries in state (GoWndDialog at pool 0x559fc0): `New Game` `Load Game`
  [`Time Attack` only after a game clear, `0x42e760`] [`Achievements` only with Steam on] `Options` `Exit`; Time Attack →
  a `Normal`/`Hard`/`Nightmare` dialog (`0x4984b0` sets 0x577cf7 = 1) → the list window (0x577cf7 = 2). Cursor starts on `Load Game` when a save exists [REPO rhost README]; ini
  `TitleCursorIndex` persists it. Exit prompt `Exit game?` [EXE].
- [RD save-delete] **Deleting a save**: no delete key — Z on a good slot opens `Load this save file?` with 3 rows: 0 Yes
  (load), 1 No, 2 the small `Delete` button top right (`loadconfirm_row`; U / D move; title opens on row 0, the in-game Load
  on row 1). Z on row 2 → `Delete this save file?` (help line `Delete this data?`; main2_state 23, `delpanel` 0x5b2f00,
  0x40f090): Yes / No, opens on **No** (`delpanel_row` 1), L / R move. No → back to the list (21 title / 19 in game); Yes →
  DeleteFileA (0x43c2c0), the row reads `-- No Data --` at once, back on the list. Same from the camp menu's Load tab
  (tab 2 in Rehdan) and (code: row 2 of the save list's overwrite question 0x4101b0). Title No.06 deleted f697, in game
  No.05 f964; files `ys6_05` / `ys6_04.nacci` gone. Inputs right after a panel opens: the first Z ~1 frame after the
  question opened was dropped, the next (20 frames later) taken.
- New Game → mode choice `Standard Mode` / `Catastrophe Mode` (+ `Cancel`) and difficulty [EXE]; order of the two
  pickers unknown — confirm in state. Then opening scene → Adol wakes in Rehdan Village [ABF].
- Time Attack: list = `Demi-Galba` `Zonplas` `Ud-Meiyu` `Gaposdhala` `Piana-Pius` `Noodollon` `Orjugan` `Lanaluna`
  `Gaposasura` `Kishcarin` `Deadollon` `Piana-Pullus` `Galba-Roa` `Ernst` `Napishtim` `Majunun` + `Boss Rush`;
  `View Leaderboards`, `* RANKING *` [EXE]. Unlock: `side-content.md` §6.
  [RD ta2] In-game order: Boss Rush (row 0), Demi-Galba, Geis, Zonplas, … Majunun, Cancel (19 rows; `side-content.md` §6).

## 12. Camp menu (Esc / Space) [EXE][REPO]
- Tabs (menu images + help lines): `Inventory` ("Examine or use an item.") · `Equip` ("View or change Adol's
  equipment." → sub-slots of §5) · Status (stats) · `Save` · `Load` · `Option` ("Alter the game's settings.") ·
  `Quit` (to title). Tab-bar art has 5 tab pillars (`Tab1..Tab5Pillar` [EXE]) — exact tab count/order and the default
  cursor: unknown — confirm in state. Corpus field-menus / menus-wide visit every tab [REPO].
- [RD leg02] In the field (Mythos Path, Rehdan) the menu shows 4 tabs: `Equip` · `Inventory` · `Load` · `Options` (no Save
  tab away from a monument); the header = Lv / HP / STR / DEF / Exp / Next / gold / Emel. Tab cursor = s32 0x5a1db8
  (0 Equip, 1 Inventory), remembered between openings. Equip: Z on a slot shows the list as a preview; a second Z
  focuses it. Readied item id = s32 0x579a24 (pequip +0x54). Item counts = flags 0..88 (0x579ac8 + 4·id; −1 never
  held); item names at 0x57dc08 + 184·id (0 Livart … 18 Herb, 22 Seed of Vitality, 28 Wooden Bracelet).
- [RD leg04] Menu tabs switch with `U`/`D` (not `L`/`R`); `esc` right after a map change may be dropped. Chest
  `Obtained X.` popups (GoWndDialog) close only on a `Z` held ≥ 4 frames, and not in the first ~150 frames; the item count
  rises when it closes. Equip: Z on a slot focuses its list (cursor on the worn one), L/R/U/D in the grid, Z equips
  (Banded Mail DEF 91→107; Rehdan Shield 117→123; Sylphen Boots replaced the Wooden Bracelet: STR/DEF −2).
- Map: `Map.dds` / `MAP_POINT.dds` — a map screen exists (Map of Canaan from Raba; Wing of Alma warp target pick) —
  how it is opened: unknown — confirm in state.
- In-game Help pages "Basic Controls" and "Equipment/Status Ailments" exist [ABF] — where in the menu: unknown.
- [RD leg06] The Help pages are rows of the camp menu's **Options** tab (mtab 3): `BGM Volume` · `SFX Volume` · `Screen
  Brightness` · `Restore Default` · `Help ① - Basic Controls` · `Help ② - Equipment/Status Ailments` · `Return to Title
  Screen` · `Quit Game`. Help ① = one picture page (Basic / Special Actions, the three Sword Skills, Sword Magic); X closes.
- [RD leg06] Equip → Accessories: the first Z focuses the slot, a second Z on the slot **unequips** the worn accessory
  (Galba Hand off: STR 168 → 158, DEF 133 → 143); a third Z opens the 5×4 grid with the cursor on row 1 col 1. Grid seen:
  r1c1 Wooden Bracelet, r2c1 Rainbow Fragment, r2c5 Bloody Nail(?), r3c4 Heavy Belt, r3c5 Galba Hand, r4c1 Runed
  Earring(?), r4c2 Magic Talisman, r4c3 Sylphen Boots. The header previews the row (`158↑168 / 143↓133` for the Galba Hand).
- [RD leg08] Wing of Alma from the Inventory: Z on the feather opens `Use this item?` (Yes / No, cursor on Yes; not a
  GoWndDialog — `wdlg` stays 0) → Z → the map (~150 frames before it takes input; the cursor remembers the last place,
  6 Limewater) → Z (area) → Z (place) → ~270 frames → arrival. Equip tab: the slot cursor is remembered (it reopened on
  Accessories, inside the grid); `X` backs out to the slot row; shields / armour rows: Z on the slot, `R` to the item, Z.
- [RD leg09] **Equip tab cursors**: slot cursor s32 0x5a25d4 (0 sword, 1 shield, 2 armour, 3–7 accessory slots 1–5, 8
  item; slots ≥ nacc hidden), its state 0x5a25d0 (1 = moving in the slot row: `R` = next accessory slot, 3 = the slot's
  grid active); the accessory grid cursor 0x5a6a94 (0–19 row-major, 5 wide: 0 Wooden Bracelet, 5 Rainbow Fragment, 6
  Bell of Silence, 14 Galba Hand, 16 Magic Talisman; remembered). From state 1: Z → state 3 (grid active; on a slot with
  something worn the next Z **unequips** instead), move, Z = equip the grid cursor's item into the slot and back to
  state 1. Two slots filled this way: Bell (slot 1) + Galba Hand (slot 2) → STR 216 / DEF 197 at Lv35. The Item slot
  behaves the same (a Z on an empty Item slot readies the remembered grid item). `esc` reopens the last tab (`U` / `D`
  wrap: 0 → `U` → 3 Options).
- [RD leg09] **Inventory use**: grid cursor s32 0x5aa684 (event items 0–19 in 5 columns, items 20+ in 3: 20 Chito, 21
  Honey, 22 Herb, 23 Wild Fowl Meat, 24 Blue Potion, 25 Capla, 26–28 Seeds; `R` from event 9 → 23). Z → `Use this item?`
  → Z: **Blue Potion** used this way: HP 142 → 260 (max), count 2 → 1; Wild Fowl Meat 89 → 260. **Map screen**: Z on the
  `Map of Canaan` (event index 9) opens the island map (places + Adol's marker); X closes it.
- [RD leg09] Brillante Lv7 **hold Z** (220 frames, then release): player motion 293 (44 frames) → 264 (28) → 2 (idle)
  while Z is still held; nothing on release — no charged swing at Lv7 (unlock level: unknown). Ericcil Lv3 on shelled
  bats: ~4 damage a hit, its gauge (f32 0x57a0d0) only 0 → 50 in ~800 frames — Lightning not reached this leg.
- [RD leg10] Brillante **Lv8 regeneration**: the gauge (`bgauge`) rises +1 per frame (0 → 3000 in ~3,000 frames, i.e. one
  Explosion per ~50 s even without hits); **Explosion** = `C` with the full gauge: motion 268 for ~45 frames (a leap, Adol
  slides ~0.3 back), the fire wave runs straight ahead along the facing (it reached z 96 from z ≥ 81, not from 78 or 74).
  Ericcil's Lightning still not cast (its gauge 0: Lv6 has no regeneration; legs 8–10 never filled it).
- [RD leg11] **Ericcil sword skill** (Lv6, worn with `3`): rapid Z taps (`Z .` repeated) run motions 271 → 272 → **274** =
  the lightning charge: Adol rears back, then dashes ~8.6 units along the ground in ~30 frames (12.6 → 4.0 in map 64) — the
  move that passes under the Black Tabula's floating pillar. It needs no gauge (Ericcil's gauge f32 0x57a0d0 stayed 0); the
  sword **magic** Lightning (`C` with a full 3000 gauge, filled only by hits with Ericcil worn at Lv6) was still not cast.
  Motion 274 seen mid-air too (a fall right after the first swing off a narrow platform).
- [RD leg11] Seeds of Power land in pstate bonus[1] (0x579ab0, `str_seeds`): 1 → 2 with the second seed (MaxHP bonus
  0x579aac = 5, DEF 0x579ab4 = 2 at Lv36).
- [RD leg13] **Title `Load Game`** (fresh session of a `save:` start): the title menu cursor sits on `Load Game`
  (`dlg_cursor` 2) at f504; one Z opens the list ~100 frames later (`shopwin` stays 0 there); `R` ×3 = page 4, `D` ×4 =
  No.29; one Z then loaded (~65 frames). Extra Zs sent while the list was still opening loaded **No.01** (Lv1 Rehdan) and the
  next ones opened its in-game save screen — send Z one at a time and check `loadcur` / `savepage`. Text windows longer
  than `rd ram str`'s 128 bytes: `rd ram R read "u32(u32(0x559d38+21*0x24+8))+0x2B6" 640` and strip the `<…>` tags.
- [RD leg10] Text windows: the open one's text = `rd ram R str "u32(u32(0x559d38+21*0x24+8))+0x2B6"` (speaker name + line,
  e.g. `Captain Ladoc` … `All right, we're setting`) — tells NPCs apart without a picture.
- [RD leg09] Chest `Obtained …` popups: Z pressed ~150–200 frames after the popup did not close it several times; a
  fresh Z edge ~230–270 frames after did (count rises with or just before the close).
- [RD leg06] Wing of Alma: the warp map ignores direction keys for a while after it opens (an R sent ~20 frames after
  `Yes` did nothing; ~100+ frames later it worked). The Inventory cursor is remembered between openings (it was still on
  the feather the next time).
- [RD leg14] **Wing from the Inventory, keys**: esc reopens the last tab (Inventory, mtab 1) on the tab row — one Z enters the
  grid (cursor remembered; from item 20 Chito `L` → event 4 = the feather, top row right end), Z → `Use this item?`, Z → the
  map. Wing map cursor (`warp_cur`) in leg14: 0 → `R` 3 → `R` 4 (Port Rimorge); 4 → `D` 3 → `U` / `L` 2 (Kishgal). Items held at
  the end: Honey **9** (the Inventory picture shows 9: never counted before), Herb 1, Blue Potion 1, Capla Water 3.
- [RD leg12] **Equip → Item slot**: from the slot row (state 1) `D` goes 0 → 1 → 2 → 3 (accessory 1) → 8 (Item); presses
  8 frames apart dropped one (check `s32(0x5a25d4)` before Z: a Z on slot 3 opens the accessory grid, the next Z unequips).
  The item grid cursor = s32 **0x5a944c**, 3 columns over every consumable ever held (0 Chito, 1 Honey, 2 Herb, 3 Wild Fowl
  Meat, …): Z readies the cursor's item even at count 0 (Honey got readied by mistake). `V` with the readied item heals the
  AI allies too (Romun Fleet). Title `Load Game`: the first Z on a slot did nothing for 300+ frames, a second Z loaded at once
  (twice: leg12, leg12b).
