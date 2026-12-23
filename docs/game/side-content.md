# Side content & completionism

Checked 2026-12-23: prices, Rose's Influence (exe: the sale pays 3/4, else 1/2), the 4 accessory-slot chests, which
accessories lie in chests (`game_data.py chests`): hold; open: quests, Time Attack, achievements, grinding (their tags).

Sources [ABF] (PC) unless tagged; availability windows from [CS] (JP PC). Nothing here is required for the ending,
but several rewards make the main route far easier (Emel Mallet, Bell of Silence is NOT optional — see walkthrough §11).

## 1. Sidequests (in availability order)
| # | quest | window | steps | reward |
|---|---|---|---|---|
| 1 | Letter to Baslam | after reaching Port Rimorge, **before beating Zonplas** [CS] | Coastal Road S end: man at the broken bridge's N side → back through Mythos Path to the bridge's S side (where you met the chief): yellow-haired **Quval** → **Letter to Baslam** → Baslam (Rimorge, E of inn) → back to Quval | 30 G + **Seed of Power** |
| 2 | Clean up by the bridge | after Zonplas, before Ud-Meiyu [CS] | Xaxon NW of Rimorge → kill the 5 new fliers W ("Krimfes" [CS]; down-thrust / charged Brillante) → Xaxon → Lloyd in Baslam's house | **Thief's Glove** (+gold) |
| 3 | Agu's trade | after you own a Capla Water, before Orjugan [CS] | inn, blue-haired **Agu** | Capla Water → **Emel Mallet** (+Emel) |
| 4 | Buy out Rose | any time | buy every item Rose sells (incl. Silver Armlet 20,000 G) → **Rose's Influence** → show Croix | Croix pays +50% when you sell |
| 5 | Wine dealer | after Orjugan; trade the Firewater **before the Romuns invade** [CS] | Pirates' Firewater (Sunrise Inlet ship) → **Toksa** (Rehdan) → **Gold Locket** → **Carmine** (man in blue outside Rimorge inn; any time later) | **Lucky Silver Coin** (crit). (Selling the Firewater to Carmine instead = 2,500 G — a waste [CS]) |
| 6 | Emilio's Pikkards | after the Romun Fleet | carry ONE Pikkard at a time back to Emilio (Rimorge centre): (a) Grana-Vallis Peak monument → SE next area; (b) Ruins Depths, by the monument; (c) Sunrise Inlet (Limewater Lake → far N), NE; (d) Windseeker Heights entrance | **Daylight Stone** (revive once) |
| 7 | Five tabulas | collect Blue (Grana-Vallis), Red (Ruins, Ericcil gate), Gold (Limewater), Black (Ruins, Ericcil pillar dash), White (Kishgal) → Auguste at the inn reads them → give all 5 | after the Romun Fleet | **Winged God Emblem** (blocks all ailments); "Tabula Amassa" |
| 8 | Emelas Armor | after the Romun Fleet | 100,000 Emel to Leav | **Emelas Armor**; with every shield/armor → "For the Hoard" |
| 9 | Seeds of Vitality | after the Romun Fleet | Kevin (Rehdan) sells them, 20,000 G each (PS2: pricier on H/NM [F815]) | Max HP +5 each |
- [RD leg13] #6 done in state — **where each Pikkard was** (kind-161 actor, wanders slowly; walk into it facing it and Z →
  `Caught a Pikkard.` popup, item 62 0 → 1): (a) **159 "Grana Peak Broken"** (Wing → Grana-Vallis `Peak` = 155, then its SE
  exit (the right lane, x≈14.5, walk S to z≈−28) → 159), at ≈(32, y8.3, 1) E across the room (~1,000-frame search);
  (b) **76 "Ruins Boss Collapse"** (Wing → Ruins `Depths` arrives here), beside the arrival, ≈(−0.7, 5.8); (c) **191 "Lake
  Basic"** (Sunrise Inlet): Wing → Limewater `Lake` = 187 → climb the right arm to the statue mouth (0, y4.8, 103.6) → 188 →
  N exit (0, 45.6) → 191, NE at ≈(24, 18); (d) **35 "Grave Revived"** (Windseeker Heights), by the entrance ≈(−2.8, −3.4).
  Returned one at a time to **Emilio** (Rimorge 103, kind 107, (−1.6, −0.1)): `Emilio took the Pikkard from Adol.`; the count
  = flag 116 (`pikkards_back`, 0x579c98; cleared on the next map load after the 4th); the 4th → **Daylight Stone** (item 45).
  The Wing works in 159, 76 and 191. #9: Kevin is in Rehdan (`walkthrough.md` §14 [RD leg13]).
- [RD leg14] #7: **White Tabula** = item 56, Kishgal 47's alcove chest (`walkthrough.md` §15 [RD leg14]). Tabulas held now:
  Red 53, Gold 54, Black 55, White 56 = 1; **Blue 52 = −1 (never picked up)** — Grana-Vallis' Blue Tabula is still missing, so
  "all 5" / Auguste's Winged God Emblem is not possible yet. With Steam hidden the White Tabula pickup changed only the item
  count and the transient flag 131 (0x579cd4 1 → 0; ram diff 0x579ac8..0x57a200): no achievement state seen.
- [RD leg15] #7 done: Blue Tabula = Grana 149 BOX2 (`walkthrough.md` §6 [RD leg15]). **Auguste** = kind 113 in the inn's bar
  (109 Hotel Bar, at (15.7, y2.1, −7.7); 103 → the upper level (ramp at x −12…−1, z 14…17, then W/N) → exit 2 (0.2, y7.5,
  22)): Z facing `R` from ≈(14.8, −8.1). First talk with a tabula held: ~430 frames (`Oh, my, is that an emelas tabula?`)
  → `Talk` / `Read tabula` / `Stop talking` → `Select a tabula` (the 5 + `Nothing`): each read = a full-screen text page
  (no talk / dialog window: `rd text` shows nothing; Z closes it). After the White one (all 5 read): `You appear to have
  gathered all of the tabulae.` … `Give the tabulae?` `Sure.` → **`Obtained Winged God Emblem.`** (item 47, f18536); the five
  tabula counts → 0. The tabula list still opens afterwards. Equipping the Emblem (accessory grid index 19) **cured an
  active poison** the frame the menu closed (`poisoned` 1 → 0, f19715). With Steam whited out no achievement state seen
  (only item counts in the diff).
- [RD leg11] #5 done in state: Toksa = kind 129 outdoors in Rehdan 8 (by House 2's door), `Give him the ale?` → `All right.`
  → Gold Locket (item 66); Carmine = kind 112 on 103's upper level W of the inn door, `Return the locket?` → `All right.` →
  Lucky Silver Coin (item 31) + 120 G. Rehdan was already map 9 "Village Attacked" when Adol came back after the Zemeth scene
  (§12.9) + Carmine (which one triggers it: not isolated), so Toksa must come before §12.9. Black Tabula (#7): `walkthrough.md` §12 [RD leg11].

- [RD leg16] #8 done: Emelas Armor (item 15) for 100,000 Emel (`mechanics.md` §2a [RD leg16]). **"For the Hoard" does NOT
  hold** with what Adol owns: never held Kite Shield (7), Ring Mail (11), Breast Plate (13) (Rose: 4,600 + 670 + 6,200 G);
  owned Buckler, Round, Rehdan, Galba, Emelas Shield, Hard Leather, Banded Mail, Galba / Emelas Armor. Not bought (the gold
  went to Seeds); also the Emelas Crown / Guards (Gaposasura / Deadollon) are not owned. #9: 2 Seeds bought (40,000 G) + 1
  from Kishgal 44 → MaxHP +15. §2: **Piana-Pullus done** (Emelas Gloves); Gaposasura, Deadollon, Majunun skipped (at Lv49+
  they pay 472 / 965 / ~200 Exp — `mechanics.md` §3 [RD leg16]).

## 2. Optional bosses (after the first Kishgal run, before Wyvern Corridor's point of no return)
Gaposasura → **Emelas Crown** · Piana-Pullus → **Emelas Glove** · Deadollon → **Emelas Guard** · **Majunun** (needs
Lv57–60 + all Lv11 swords; Ruins 4-pillar room) → 3 Capla Water + the Eldian Orb chest is in its room. Details `bosses.md`.
Early minibosses Gaposdhala / Noodollon give nothing [CS].
- [RD leg18] Branch from leg 16's slot No.34 (Lv50, before Olha's question): **Gaposasura → `Obtained Emelas Crown.`** (item 40,
  29's BOX1) and **Deadollon → `Obtained Emelas Guard.`** (item 39, 183's BOX1), both won at Lv50 in ~850 frames each; they paid
  **+157 / +321 Exp** at Lv50 (= leg 16's formula: its 472 / 965 were for Lv49 with the ×1.5 Medal; no Medal worn here).
  **Majunun fought, not beaten**: only criticals hurt it at STR 282–287 (10–14 a hit, Explosion 0, Lightning 20), its hits 178 —
  `bosses.md` [RD leg18]. The **Eldian Orb** was taken during the fight (no death needed: the chest opens with the boss alive).
  The five Emelas pieces are now all owned (Shield, Armor, Glove, Guards, Crown); "For the Hoard" still lacks the Kite Shield /
  Ring Mail / Breast Plate — **5,306 G at the leg's end vs 11,470**, not bought. Saved **No.36 `Ruins - Entrance`** (end tree
  `f8f4d65547bf`). The Wing's map showed a **red triangle** on Limewater before Deadollon's kill (gone after) and one by the Ruins
  of Lost Time after it — likely the open optional bosses (one picture each, f17192 / f25945; not confirmed in state).

## 3. Accessories (where) [ABF]
Wooden Bracelet (Isha, after Demi-Galba; +2/+2) · Thief's Glove (§1-2) · Emel Mallet (§1-3) · Magic Talisman (Rose 1,300;
anti-curse) · Sylphen Boots (Grana-Vallis; anti-heavy) · Runed Earring (NW Quatera; anti-confuse) · Silver Armlet (Rose
20,000; anti-poison) · Heavy Belt (Ruins; DEF+6, causes heavy) · Galba Hand (Ruins 4 pillars; STR+10 DEF−10) · **Eldian Orb**
(Majunun's room; faster gauge) · Bloody Nail (Ruins blind dash jump; HP on kill) · **Rainbow Fragment** (Ruins Ericcil gate;
lights dark caves, reveals black enemies + hidden platforms) · Bell of Silence (Piana-Pius) · Lucky Silver Coin (§1-5) ·
Starlight Medal (Romun Fleet; +EXP) · Daylight Stone (§1-6) · Winged God Emblem (§1-7) · Emelas Crown / Glove / Guard (§2).
4 extra **Accessory Slots**: Grana-Vallis, Ruins of Lost Time, Limewater Cave, Kishgal.

## 4. Hidden / skill-gated chests (dash jump, Rainbow Fragment, Ericcil)
- Ruins: Capla Water (dash-jump chain via grey pole), Galba Hand (drop between 4 pillars), Eldian Orb (dash jump N from there →
  Majunun's room; you die, Retry returns you to the room [ABF]), Accessory Slot (2 jumps N), Bloody Nail (blind dash jump behind
  the big stairs), Black Tabula (Rainbow platform + Ericcil rapid-tap lightning dash under the floating pillar).
- Cave Lake: Blue Potion (rock → dash jump → pillar). Limewater: Capla Water (dash jump in the E door room), Seed of Defense,
  Gold Tabula platform. [CS]: only 2 dash jumps are strictly required for loot; others can be max-distance normal jumps.
- Counts [CS]: 3 Seeds of Power, 3 Seeds of Defense, 6 Capla Water in the whole game.

## 5. Grinding spots [ABF]
Canaan Plains animals (early) · Grana-Vallis exploding stones (big EXP, dangerous) + ground-types · Ruins laser corridor
(Lv24–25) · Limewater slimes S of the Galba Shield, shelled bats N/W of Midpoint (with Bell) · **Kishgal bomb enemies** (~5
screens before Midpoint; one-hit kills, frequent Emel; Emel Mallet + Starlight Medal; 30–60 min to 300,000 Emel).

## 6. Time Attack / Boss Rush (title-screen mode, PC)
- Title-screen window (`0x4a0ad0`) listing the 16 bosses of `bosses.md` (+ Geis: [RD ta2]) + `Boss Rush`; `View Leaderboards` (Steam
  leaderboards, per boss, difficulty and Catastrophe flag: `%s - %s - %s - %s`, ` - CATASTROPHE`) [EXE][STEAM].
- Unlock: **per boss once beaten in the story** ([SNK] PSP "beat them in the main game to unlock them"; owner/FRONT plans a
  time-attack recording from the boss-1 save — "start the first unlocked boss" [REPO]). PS2 needed a full clear (or a cheat)
  [F815 cheat #16]. Boss Rush unlock: unknown — confirm in state. Ini remembers `TitleTimeAttackIndex` [EXE].
- [RD ta1] CORRECTION: the title's `Time Attack` entry exists only once the game is cleared: `0x42e760` adds it when ini
  `GameClearFlag` (0x578c0e, set at the ending `dword_579C2C`-graded 1..3) != 0, or the achievement BOSS_NAPISHTIM /
  CLEAR_NIGHTMARE / CLEAR_CATASTROPHE is held (Steam / Galaxy; off under rhost). A boss-1 save does NOT unlock it: the
  end:boss-1 title lists only `New Game` `Load Game` `Options` `Exit` (state, f504).
- [RD ta-go] **A game over in a time attack** (Demi-Galba): the usual Retry / Return to Title box 100 frames after HP 0, over
  the frozen fight, no "Game Over" banner; the cursor on Retry. **Retry restarts the fight** (HP, the clock 0), not a save;
  **Return to Title → the time attack's list** (map 1, the ranking), `ta_on` still 1; no record written.
- [RD ta2] With GameClearFlag=1: title → `Time Attack` → difficulty → Standard/Catastrophe → list. List rows (picture):
  `Boss Rush` `Demi-Galba` **`Geis`** `Zonplas` `Ud-Meiyu` `Gaposdhala` `Piana-Pius` `Noodollon` `Orjugan` `Lanaluna`
  `Gaposasura` `Kishcarin` `Deadollon` `Piana-Pullus` `Galba-Roa` `Ernst` `Napishtim` `Majunun` `Cancel` — Geis IS in
  the PC list; 17 stages. No per-row lock: the list's OK (0x4a0ad0) starts any row; none greyed. Boss Rush = row 0
  (chains stages via 0x4a0a20 until 17); a single boss returns to the list on the title after the kill. Pause / camp
  menu is blocked in boss fights (`0x579c5c`), so the only way out is the kill (or a game over). Demi-Galba TA: Lv6,
  HP 88, boss 200 HP (Normal); the timer starts after the intro (~f871 from the OK at f806) and freezes at the kill.
- [RD ta-catastrophe] **Catastrophe time attack**: title → Time Attack → Normal → `Catastrophe Mode` (D, Z) → the list
  (`cata` 0x57a014 = 1 from that pick, f579). Demi-Galba: same Lv6 / HP 88 / boss 200 HP as Standard; the kill (f2742,
  `ta_time` 2072) → back on the list (f3073) → record in the Catastrophe table 0x5777c8 (`ta_record_c1` 0x5777d4 = 34533 ms;
  the Standard table 0x577a50 untouched) and `recordc.ta` (688 B) written to the profile (0x4a0980 → 0x441e10; no
  `record.ta`). The list's header reads `* RANKING - CATASTROPHE *`, row Demi-Galba `00:34:533` (picture). A later game
  over → Return to Title wrote nothing (record and file unchanged).
- [RD majunun-ta] **What a Majunun TA kill runs** (Normal, row 17): two GoScripts live from the stage start (pool 15, name at
  +0x164): `TimeAttack` (`s_2009\TIMEATTACK.XSO`; clears flag 0x152) and `CheckKillManju` (its funcid 55). Kill = HP 0 at
  f3593 → f3594 flag **0x152 `manju_beaten` = 1, boss_on 0** → f3595 flag 0x8b 0 (TimeAttack past its wait). `CHECKKILLMANJU`
  ends f3743 (wscr 2 → 1); **one `CONGRATULATIONS!` popup** over Adol (picture f3700); TimeAttack holds ~360 frames
  (pl_locked f4043, flames around Adol f4060 picture), ends f4102 (ta_on 2 that frame), record **48000 ms** → 0x577b1c
  (`ta_record_majunun_n1`) f4103, **map 66 → 1, tscreen 2 (the list) f4105**, cursor still 17. **No Moon Beach**: no
  `MANJU_WARPCOMMON` / `BIKINI.XSO` in a TA (66 → title only; flag 0x59 stays 0; TimeAttack's 0x95 branch not taken). No
  talk window (`rd text` empty throughout).
- [RD leg19] **Olha's Moon Beach reward (`BIKINI.XSO`) is a Boss Rush reward, not the story's** (from the scripts + exe):
  Moon Beach's `S_0550.XSO` starts `Bikini` only when var 0x95 != 0; only `MANJU_WARPCOMMON.XSO` writes it (−1, then
  `map_goto s_05\s_0550\`); it is started only by `WARP0..3` / `MANJU_WARP0..3` (a 0.2-unit box per room corner of 66:
  ±6.38, z 10.12 / −2.07); nothing starts `MANJU_WARPn`; `WARPn` = funcid 277 `scr_warp` (FUN_0042e4f0, `"warp%d"`, k = x < 0 +
  2·(y ≥ 4)), called only from `TIMEATTACK.XSO` after the kill, and it returns unless the TA stage byte 0x578c12 == 0 (**Boss
  Rush**) and the hit counter 0x579d10 >= 20. TimeAttack then waits 360 frames and checks var 0x95. The story kill (leg19p)
  ran only the `CONGRATULATIONS!` popup.
- Fixed Adol loadout per boss, same in every difficulty (PS2 [F815]). PS2 finished-run reward scenes (Olha on the beach) —
  PC UNVERIFIED.
- Achievement "Boss Rush'n Attack" = finish Boss Rush on any difficulty.
- [RD boss-rush] **Boss Rush finished** (Normal / Standard, run `boss-rush`, 100,814 frames): 17 stages in the list's order
  (Demi-Galba, Geis, Zonplas, Ud-Meiyu, Gaposdhala, Piana-Pius, Noodollon, Orjugan, Lanaluna, **Gaposasura, Kishcarin** (map 48
  with 2 kind-48 adds), Deadollon, Piana-Pullus, Galba-Roa, Ernst, Napishtim, Majunun). Between stages `0x4a0a20` (f3558 after
  stage 1's kill f3228, ~330 frames) zeroes the three gauge floats and sets level 1, then the stage script loads the fixed
  loadout: Lv 6 / 9 / 20 / 26 / 29 / 34 / 39 / 40 / 41 / 43 / 43 / 44 / 48 / 48 / 49 / 50 / **60** (Majunun: STR 320–322, 648 HP);
  readied item ×3 refilled each stage: Herb (st 3–5), Wild Fowl Meat (6–8), Blue Potion (9–16), Capla Water (17). The worn sword
  carries over (0x577cf5). **Quirk:** the gauges' full flags (0x57a0d8 [3]) are NOT cleared — a gauge full at a kill gives a cast
  at the next stage's start (Orjugan f22153: Explosion at bgauge 122, 1200 → 996). `ta_total` (0x577cfc) runs the whole rush,
  `ta_time` the stage; both freeze at a kill. Each stage kill writes its stage record (`0x49eef0`); the last kill (Majunun f100243)
  writes the rush record **0x577a50 = 1,559,433 ms** (ta_total 93,566 frames = 25:59.43) and Majunun's 0x577a50+12·17 = 45,116
  (f100244, from 0x42e4f0); f100754 back on the list (tscreen 2, ta_on 1). record.ta on disk: not inspectable with rd (0x4a0980 →
  0x441b40 writes it by the code). Picture f100814: the ranking shows Boss Rush 25:59.433 and every stage's Normal time
  (each stage kill inside the rush records the stage too).
- [RD boss-rush] **Retry inside the rush** (Geis, f5262 box, Retry Z f5282): restarts the **current stage** (stage 2 again, HP
  refilled, stage clock 0) — not the rush; `ta_total` keeps the failed attempt's time (4087 before and after).
- [RD boss-rush] **Geis 1-HP soft lock in TA:** a hit leaving Geis at 1 HP during his hit reaction (motion 4, f4281) did NOT end
  the duel — boss_on stayed 1, bar 1, he kept attacking and killed Adol (f5182). The retry's last hit (motion 1 → 5, f5904) ended it.
- [RD boss-rush] **Moon Beach NOT shown** after this rush: 0x42e4f0's test held (0x578c12 = 0, 0x579d10 = 103 ≥ 20; records
  written f100244), but Adol stayed free in map 66 for ~450 frames, then the fade to the title (f100754): no map 32, no text.
  Walking to (0, 5.9) / (0, 0) in that window changed nothing. Why the `warp%d` script didn't lead there: open.

## 7. Difficulty-gated / NG+
- Nightmare: "Wake Me Up" = clear on Nightmare. Unlock rule on PC unknown (mechanics §10). Ini flags `GameClearFlag`,
  `CLEAR_NIGHTMARE`, `CLEAR_CATASTROPHE`, `GameFirstPlay` [EXE] → clears are remembered across saves (what they unlock:
  unknown — confirm in state).
- Catastrophe Mode (mechanics §7): "Bag of No Tricks" = clear in Catastrophe. Title shows a Catastrophe variant of the
  inventory/save labels (`%s (Catastrophe)`) [EXE].
- NG+ / carry-over: no source mentions one for PC — assume none (UNVERIFIED).
- Ini `OldAlmaWing=1`: the Wing goes to the map record's own return place, no map (`docs/findings/hidden-content.md`). `BloodyEffectLevel` (0..2: blood), `PlayerName`, `AlternateNameSeparator` exist [EXE] — meaning unknown.

## 8. Steam achievements (16) [ABF]
Calamity Slain (Demi-Galba) · Duels are Cool (Geis) · "Nonplased" (Zonplas) · Forgetting Sera's Marshal (Ud-Meiyu) · It's Never
Just a Statue (Orjugan) · The Successor Fails (Ernst) · The Ark Lost (Ark) · Because It's There (Majunun) · Tabula Amassa (5 tabulas)
· Legendary Red-Haired Swordsman (boss, no hit taken) · Legendary Red-Haired Stepchild (boss won at 1 HP) · Wake Me Up (Nightmare
clear) · Bag of No Tricks (Catastrophe clear) · Boss Rush'n Attack · For the Hoard (all equipment) · The Wind of Zemeth (all others).
Title has an `Achievements` screen [EXE]; exe flags `BeatDemiGalba` `BeatGeis` `BeatZonplas` `BeatUdMeiyu` `BeatOrjugan`
`BeatErnst` `BeatNapishtim` `BeatMajuunun` `BeatBoss` `ResetBossHurt` [EXE] (the no-hit / 1-HP tracking). Under rhost Steam is
whited out — whether the in-game screen still records them: unknown.

## 9. Not on PC (ignore in console guides)
Alma's Trials, Crevia picture, password cheats, red cheat saves (PS2) [F815]; Sealed Cavern minigames, Rehdan Feather (PSP) [SNK].
- [RD leg17] **What the Normal clear unlocked** (leg17b, end tree `ede2ca2f0644`): the title now lists `New Game` `Load Game`
  **`Time Attack`** `Options` `Exit` (before: no Time Attack). `New Game`'s list is `Normal` `Hard` `Nightmare` `Cancel` both
  before (probe run from the pre-clear tree `c7683ee702b3`) and after — **Nightmare is not a clear unlock on PC**. No NG+ / clear
  save was offered. Steam is whited out under rhost: no achievement ("The Ark Lost") or leaderboard could be observed; what
  persisted is only the ini flags and `record.ta2`.
