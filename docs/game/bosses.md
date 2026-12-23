# Bosses

Checked 2026-12-23: every boss's HP N / H / NM recomputed from `eex.dat` / `enemyinfo.dat` and the exe's factors
(`tools/formats/game_data.py bosses`): all hold (±1); level / HP / STR / DEF of the enemy kinds named here (`.. enemies`); open: patterns, damage, levels, rewards (guide / `[RD]` tags).

Order = [ABF]'s numbering (story order). HP = [ABF] N / H / NM (Normal / Hard / Nightmare); rec. level = [ABF]
(Normal). Names = XSEED [ABF] + the [EXE] Time Attack list. [CS] (JP PC) gives attack damage at his stats; [F815]
(PS2) gives Time Attack setups. "Mini" = [CS] calls it a miniboss.

General: ready healing items in the Item slot BEFORE entering (can't change during the fight) [ABF]; a monument
precedes almost every boss; if Adol does 0 damage, level / upgrade / switch sword [SNK][F815]. Up-thrust
(jump + Z while rising) and down-thrust (Z while falling) are the workhorses. Sword magic (C) when the gauge fills.
Steam achievements: "Legendary Red-Haired Swordsman" = any boss with no damage taken (easiest on Demi-Galba);
"Legendary Red-Haired Stepchild" = win with exactly 1 HP left [ABF].

| # | boss | where | HP N/H/NM | rec. Lv / sword | attacks | how to win | after / reward |
|---|---|---|---|---|---|---|---|
| 1 | **Demi-Galba**, The Wandering Calamity | Woods of Quatera, N of the Fountain of Prayer monument | 200 / 340 / 480 | 4 / Longsword | slow raised-hand slam (run away or jump it); **flame breath** sweeping L↔R or straight down, telegraphed by a head lean back | run to the body's middle, up-thrust when it's idle, short bursts then out; during breath stay at the far bottom (south) of the arena | "Calamity Slain"; scenes → Livart. Corpus `boss-1` [REPO] |
| 2 | **Geis** (duel) | Mythos Path, E of the sealed north door | 141 / 240 / 324 | 8 / Livart | axe spinning swipe; leaping swipe | jump each swing, land a 3-hit combo; or run so he leaps, jump just before, combo. **Can't lose the game here** — losing continues the story | "Duels are Cool". In the PC Time Attack list, row 2 [RD ta2] (the [EXE] string list missed it) |
| 3 | **Zonplas**, The Wings of Avarice | Grana-Vallis, Altar of Brillante (take Mirror Fragment 1) | 800 / 1360 / 1920 | 20 / Livart Lv5 | ground slam (close range); flies to a screen edge and sprays spores; lays **eggs** that hatch fliers | hit right after a slam with up-thrusts; spores → go to the opposite side; **knock eggs off the ledge** fast | "Nonplased"; Brillante Sword |
| 4 | **Ud-Meiyu**, The Guardian of the Cradle | Ruins of Lost Time, past 2 lava rooms (take Mirror Fragment 2) | 800 / 1360 / 1920 | 25 / strongest sword (Lv6) | leaps + slams → energy wave (jump it); spin (don't engage); H/NM: laser adds | after the slam's wave, up-thrust ×several; run during spin; lava is barely harmful — use it; H/NM kill adds while it spins | "Forgetting Sera's Marshal"; → Zemeth Sanctum, Ericcil |
| 5 | **Gaposdhala** (mini) | NW Woods of Quatera, room NW of the last fork before Windseeker Heights | 1816 / 3087 / 4177 | 28 / Brillante charged | bite (~55 dmg, launches you); spits eggs that hatch forest plants (more as HP drops) | fight in the clearing; knock eggs into the water; charged Brillante from short range (~3 hits), jump away from bites; save magic for clustered adds; down-thrust lands full bursts [CS] | no item [CS]; likely optional (UNVERIFIED) |
| 6 | **Piana-Pius** (mini) | Canaan Plains, W path at the bridge | 723 / 1064 / 1526 | 34 / Livart | stinger charge (jump); homing flying stinger (jump it; lure it into the N stone wall); rises and drops suicide-bomber minions | only hittable when level with you: down-thrusts / combos; spend magic; jump repeatedly vs bombers | **Bell of Silence** (chest N) — needed for Limewater's shelled fliers |
| 7 | **Noodollon** (mini) | Limewater Cave, S alcove past the foggy grass room | 1610 / 2737 / 3703 | 38 | flings coloured slimes ("drons"); homing bubbles (~24) | jumping attacks then retreat to the right ledge; keep moving; Maelstrom + Lightning [CS] | no item; optional [CS] |
| 8 | **Orjugan**, The Roar from the Abyss | Limewater Cave → Cave Lake (take Mirror Fragment 3) | 1200 / 1500 / 1650 | 38–39 / **Brillante Lv8+** | laser down the middle; arm swipes (jump); launches birds | up-thrust the **arms** to fill the gauge (Brillante equipped); avoid the centre; bat birds back; full gauge → face it from the centre, **Explosion**; repeat 3–5× | "It's Never Just a Statue"; exit via its arm → Sunrise Inlet |
| 9 | **Lanaluna**, The Giant Toad From Deep Afroca | Romun Fleet, ship 2, behind the Admiral's Key door | 2000 / 2500 / 3000 | 38 / Ericcil | swells → rolls (pinball) or spews poison; tongue lash; goes invisible | **don't jump**, stay close and slash; get behind it when it swells; hit it to reveal when invisible; magic on full gauge | Romun Key (from the Admiral) |
| 10 | **Kishcarin** | Ruined City of Kishgal, first door SE of the entrance monument (a 2nd one later) | 2508 / 4263 / 5768 | 43 | floor punch → falling stones | stay close, jump as it hits the floor, **down-thrust** spam | — |
| 11 | **Gaposasura** (opt.) | NW Woods of Quatera (Gaposdhala's room, after Kishgal 1st run) | 2462 / 3640 / 4680 | 48 | as Gaposdhala, stronger | as Gaposdhala | **Emelas Crown** (Max HP +50%) |
| 12 | **Piana-Pullus** (opt.) | Canaan Plains, W of the bridge (Piana-Pius's spot) | 952 / 1400 / 2008 | 48 / Livart | as Piana-Pius | as Piana-Pius | **Emelas Glove** (+5 STR/DEF) |
| 13 | **Deadollon** (opt.) | Limewater Midpoint → N, E, N, NE, N, W, S (don't drop the ledge) | 1773 / 3180 / 4303 | 48 | as Noodollon | as Noodollon | **Emelas Guard** (DEF+5, regen standing still) |
| ★ | **Majunun** (opt. superboss) | Ruins of Lost Time: drop between the 4 pillars, dash jump N (or Rainbow Fragment platform) | 7610 / 8371 / 9132 | **57–60**, all swords **Lv11**, max STR | slow white beams (walk between); red homing beams ×8 (run/jump; run toward him if far); earthquake / winged-figure shockwaves (run far); [CS]: 16-way bolts — hide behind the chest | stay out of melee; spam **Ericcil Lightning** (Eldian Orb for gauge), Maelstrom when safe; Blue Potions/Capla Water | "Because It's There"; drops 3 Capla Water; Eldian Orb chest here |
| 14 | **Galba-Roa**, The Original Galbalan | Ark of Napishtim, first room N of the monument | 2000+1000 / 4000+2000 / 6000+3000 | 50 / Livart or Brillante | fireballs until you close in; phase 2: arm swings, tail-pound shockwave | rush in and attack until it falls over (phase 2); then all-out; jump arms + shockwave | — |
| 15 | **Ernst**, The Successor of Almarion | Ark, after the lift | 2738 / 3504 / 4504 | 50 / Brillante | fast charges + slashes; energy bolts; fairies — the **blue fairy sends healing orbs** to him | constant pressure; jump/run his attacks; **intercept blue orbs** (you +10 HP, he loses +100); magic when full; expect to use items | "The Successor Fails" |
| 16 | **The Ark of Napishtim** (central shaft; TA name `Napishtim`) | Ark summit, up the stairs | 3000+5000 / 4500+6250 / 6000+7500 | 50 / all three | phase 1: rotating floor, 3 colours of beams, elemental orbs; phase 2: beams, electrified lower floor, floating crystal-throwers, eye moves up/down out of reach | P1: stay in the starting gap rotating with the floor; hit each orb with the **same-colour sword**. P2: Brillante + Ericcil magic at the eye (Ericcil also for the crystal pests); out of MP → walk down to slash when the floor is safe, never touch it electrified | "The Ark Lost" → ending |

## Time Attack notes (PS2 [F815]; PC UNVERIFIED)
- [RD boss-rush] PC Boss Rush loadouts confirmed in state (levels per stage, items): `side-content.md` §6. Stage times (frames,
  Normal, searched play): Demi-Galba 2527, Geis 477 (retry), Zonplas 4368, Ud-Meiyu 3046, Gaposdhala 2371, Piana-Pius 3535,
  Noodollon 1135, Orjugan 7891, Lanaluna 19355, Gaposasura 3566, Kishcarin 1586, Deadollon 3314, Piana-Pullus 3833, Galba-Roa 5733, Ernst 2693,
  Napishtim 23869, Majunun 2707. **Majunun at the TA's Lv60 is beatable**: 7610 HP in ~2,700 frames (Ericcil worn, combos /
  thrusts / Lightning: hits of 100–460), his hit 106–212 at Lv60, 2 Capla Waters. The Ark phase 1 in TA: orbs ride the ring at
  ~0.005–0.01 rad/frame; waiting at r ≈ 17–19 for the next orb and switching to its sword (1/2/3) gave 40–175 a pass.
- Same fights; Adol gets a fixed level/equipment/heal stock per boss (e.g. Demi-Galba Lv6, Zonplas Lv21 + 3 Herbs, Majunun
  Lv60 + max swords); identical across difficulties. PC TA list (16 + Boss Rush) per [EXE]; unlock rules `side-content.md` §6.
- [RD leg02] Geis (Mythos Path map 85, triggers walking E at x≈−10): Normal 141 HP confirmed (boss bar). Won at Lv7 /
  Livart Lv1 / STR 66 with ground combos + jump-attacks, ~8–9 dmg a hit, 19 hits, ~800 frames; Adol took ~40 dmg.
  The duel stops at Geis 1 HP (win) or Adol 1 HP (loss); no game over, HP refilled; flag 179 either way, 180 = won.
- [RD ta2] CORRECTION: the PC list has 17 bosses incl. **Geis** (row 2) + Boss Rush (row 0); Demi-Galba TA = Lv6, 88 HP,
  boss 200 HP on Normal (matches [F815]'s Lv6).
- [RD leg04] Zonplas (Grana Boss, map 160; starts after `Obtained Mirror Fragment.` + Jue's scene in 158): Normal 800 HP
  confirmed (bar). It hovers at y = 5 over the round floor; Livart Lv4 at Lv18–19 (STR ~120) does **1** a hit to most of
  it and **22–24** with an up-thrust that reaches its head (Adol's jump apex ≈ y 3.7, ~2 units in front of its origin):
  36 such hits killed it in ~7,200 frames. Maelstrom (full gauge) did nothing (out of reach). Its hits cost 40; the
  hatched fliers swarm when eggs are left (one lost line: 42 → 0 HP in ~100 frames). Flag 205 (0x579dfc) = 1 at the kill
  frame; Lv18→19 on the kill; then 157 "Grana Inside Fell": Jue's scene, Brillante on the upper ledge (`Obtained
  Brillante.`).
- [RD leg05] Ud-Meiyu (map 80 "Ruins Boss", N of the 75 Boss Font monument): walk N up the hex path (the lava beside it
  burns ~4 a tick — 88 HP lost walking into it); `Obtained Mirror Fragment.` (item 50) ≈(0.7, y1.8, 16.7) → scene
  (~1,250 frames of Z) → boss_on 1, bosshp 800 (Normal confirmed). Its object = pool 4's first live one: **STR 165, DEF
  175**, resistances 0. At Lv19 / STR 136 (Brillante Lv4 + Galba Hand) damage = pow(STR,.66)·(STR − 171.5 + 10 + atk_add)
  /22.92 ≤ 0 even for up-thrusts: not fought (rewound to the save). Needs ≈ STR 160+ (Lv22+ and Brillante Lv6, or the
  guide's Lv25 + Lv6 swords) for ~20 a hit.
- [RD leg05] (5b) **Ud-Meiyu won at Lv22 / STR 154** (Brillante Lv5 + Galba Hand, DEF 127, 182 HP; f36996–46172 in
  leg05b, ~9,200 frames). Only the **down-thrust** (`X*4 .*13 Z*2`: jump, Z on the way down, player motion 278) hurt it:
  12–13 a hit (atk_add ≈ 17 in `0x46ce00`: 154 − 171.5 + 10 + 17), criticals / multi-hits 18–52; ground combos and
  up-thrusts did 0, **Explosion (Brillante magic, full gauge) did 0**. Its object (udmeiyu, pool 4) stays at (0, y0.75,
  17.25) while idle; it hovers, marks a glowing hex under Adol and slams it (~f37052 after the bar fills), sinks and
  charges along the floor: every hit taken = **64** (DEF 127). Weak-spot slots (+0x470, 25) were all empty. A search
  loop (goal bosshp −10, avoid = no HP loss, `--hold 40`, 150 s each; one hit allowed only when a step found none) took
  ~45 steps; 1 Herb (+100) used right after the last blow (the dying boss still hit for 64; 30 HP left would have died). Kill: flag 212
  (`udmeiyu_done`, 0x579e18) and boss_on → 0 on the same frame, Exp ≈ +10,750 (Lv22 → 23), no gold.
- [RD leg07] **Gaposdhala** (map 29 "Flower Room", W exit of 27): a plain actor (kind 70), not a GoBoss pool object;
  **Normal 1816 HP confirmed, STR 192, DEF 179**; boss_on is already 1 on entering the room. Won at **Lv26 / STR 182**
  (Brillante Lv7, Galba Hand) in ~2,800 frames (leg07b f48341 enter → f51133 kill) with searches (goal bosshp −40..−80,
  avoid = small HP loss, `--hold 40`; combos / thrusts / dash jumps / Z-hold): ~70–200 a step, Adol lost only ~20 HP
  (plants hatched from its eggs hit for 1–2). Finished with **Explosion** (full Brillante gauge): 141 → 0 in ~45 frames.
  Kill: flag **257** (0x579ecc, `gaposdhala_done`) + boss_on → 0 on the same frame, flag 258 next frame; Exp → Lv27
  (~+11,000). No item (as [CS] says).
- [RE gboss3] Ud-Meiyu's logic (`src/gboss3.c`, from the exe; hybrid-verified on leg-05b): a hex floor of 17 × 14 breakable
  tiles (3 HP; tile x = 3·col − 22.5, + 1.5 on odd rows; z = 33.75 − 2.25·row). Idle: its idle motion `left` times; combo 1
  above half HP, else 2–4 (random). Within 5 of the player (a mis-squared distance: dz·dx + dx²) a coin picks the sweep or the
  leap; farther always the leap. **Leap** (acts 1–5): flies to the player's tile (nudged to stay on the floor), slams at key 52
  (shake, an attack object at its feet), the 19 neighbouring tiles lose 1–3 HP (0 breaks). **Sweep** (acts 6–9): sinks at key
  85, a ring of 12 bursts at key 97, the pool at 100, drifts toward the player at 0.11 / frame, rises at 153; the four arm spots
  attack meanwhile. Its weak spot (volume 1, radius + 0.5) takes the damage; it hurts only in acts 3–4. Kill: flag 212
  (0x579e18), Exp / gold, the player untouchable 120 frames; the death: bursts per volume 1 in 64 per sub-step from 201.
- [RD leg09] **Noodollon** (map 183 "Cavern Big Slide Room", the S end of 182's S segment): a **plain actor (kind 52)**,
  not a GoBoss pool object (pools 1–8 empty); **Normal 1610 HP confirmed**; boss_on 1 on entry. Won at **Lv35 / STR 206**
  (Brillante Lv7, Rainbow Fragment, Galba Armor + Shield, DEF 207) in ~4,250 frames (f29460 enter → f33712 kill, leg09b):
  searches (goal bosshp −150, avoid > 30 HP lost, `--hold 40`, combos / thrusts / dash jumps) took ~150–220 a step for
  ~25 HP; one Herb (V works mid-fight). **Explosion** (full Brillante gauge) did **178** (433 → 255). Kill: flag **263**
  (0x579ee4, `noodollon_done`) + boss_on → 0 the same frame, flag 264 the next; Exp +699 at Lv35; no item, no chest
  (the room's box_01 (0, y−0.75, 9) = Emelas Guards, Deadollon's — not openable now).
- [RD leg14] **Kishcarin** ×2 (maps **42 "Big Enemy 1"** = the SE door of 41, and **48 "Big Enemy 2"** = 47's W exit): a
  **plain actor, kind 58 CAST_M540** (actor pool live[1] after Adol; `kc` / `kc_hp` / `kc_mot` in vars.json), not a GoBoss pool
  object; **Normal 2508 HP confirmed** (+0xD8; = `bosshp`), **STR 233, DEF 233**, +0xE4 275, **Exp 2573** (+4,446 at Lv39:
  ×1.728); it stays at (0, y1.6, 7) against the N wall (wall-stuck, as the guide says); boss_on is 1 on entry. Motions (+0x8e8)
  seen: 2 idle, 4, 6, 7 (the punch), 301, 5 = the death. 48 adds 2 kind-48 (156 HP). Won at **Lv39 / STR 237** (Brillante Lv8)
  in **~2,530 frames** (f3036 enter → f5568 HP 0; Adol lost ~20 HP) and at **Lv43 / STR 250** in ~1,390 frames (f48166 →
  f49557; ~150 HP lost, mostly to the adds): searches with goal `kc_hp` −150…−300, avoid 35–45 HP lost, `--hold 30`, cell
  `(px//1, pz//1, kc_hp//40, kc_mot)`, actions = 8-way steps + `X*4 .*13 Z*2 .*10` / `UX*4 …` down-thrusts + `Z .*5 Z .*5 Z .*10`
  combos: **combos and down-thrusts both hurt it** (~30–60 a hit; no from-behind rule like Lanaluna's). Kill: flag **266**
  (0x579ef0) + boss_on 0 the frame after HP 0, then flag **267** (0x579ef4, `kishcarin1_dead`) one frame later for the 1st;
  the 2nd sets 266 again (cleared between the two: a "this room's Kishcarin" flag) + **268** (0x579ef8, `kishcarin2_dead`).
- [RD leg12] **Lanaluna** (map 137 "Romun Ship Boss", ship 2 behind the Admiral's Key door): a **GoBoss5 pool object**
  (pool 6 = GP_BOSS5, vtable 0x532604, update 0x480af0; `lana` in vars.json). **Normal 2000 HP confirmed** (+0xD4 max, **+0xD8
  HP** = `lana_hp`, the HUD bar), **STR 260, DEF 240**, +0xE4 50, Exp +0xE8 9616; position +0x50/+0x58 (y 5.5), facing
  +0x254 (`lana_yaw`), its motion +0x260: 0 idle, 1 / 3 (~300 frames), 2, 4/5 (turn), 6, 7 (~130), 10, 12 the death.
  **The rule that matters** (`src/ghit.c`, from 0x46d370): a player hit on its weak spot counts only while the **player's yaw
  (+0x3FC) is within π/3 of the boss's +0x254** — i.e. attack from BEHIND facing the way it faces; any other hit does 0
  (its capped parts 1). So "get behind it" is the whole fight. DEF 240 vs STR 227 (Lv36, Brillante Lv8) leaves ~2 a slash:
  only **down-thrusts from behind** (~7–8, criticals ~24, the Lucky Silver Coin helps) and **Explosion** (~50–70 a cast, any
  angle) did real damage — **jumping is required**, CORRECTION to "don't jump". Won at **Lv36 → 38** (STR 227) in ~36,100
  frames (leg12 f28966 boss_on → f65104 HP 0 → f65109 flag **245** `lanaluna_dead`, boss_on 0): ~18 searches (goal
  `lana_hp` −100, avoid 40–50 HP lost, `--hold 30`, cell incl. `lana_behind`, actions = walk to 2.8 behind it
  `{pad(lana_x − 2.8·cos(lana_yaw) − px, −(lana_z − 2.8·sin(lana_yaw) − pz))}*8`, face `{pad(cos(lana_yaw), −sin(lana_yaw))}*2`
  + `X*4 .*13 Z*2 .*10`, `C*3 .*60` toward it), ~90–110 damage per 1,000–2,500 frames; 2 Wild Fowl Meat. Its hits: ~40–55.
  Adol often stood ON it (py 5.5) doing down-thrusts. Not seen: invisibility / poison by state (no picture taken mid-fight).
- [RD lana-nm] **Lanaluna on Nightmare** (leg-12's No.27 patched to difficulty 2): HP **3000** confirmed; its slam (phase +0x354
  == 7, t +0x358) summons at t 409: 3 kind 26 (CAST_M220, 443.9 HP) / 5 kind 36 (bees) — the "item 1 held" counts; slams at
  ~1,500-frame intervals once the fight runs. Its hits ~143–146 (Adol 266 max); Adol also lost ~1 HP / 100–120 frames unhit.
- [RD lana-h] **Lanaluna on Hard** (No.27 patched to difficulty 1; scenario `lanaluna-hard`): HP **2500**. Above half HP a
  slam only drops (~f9440: no actors, +0x39c stays −1); under half (1238 / 2500 at f26972) the slam's summons at t 409
  (f27234) took kind **71** — 7 of them (item 1 held), +0x39c −1 → 2. Damage on Hard is slow: Explosion ~48 per full
  Brillante gauge and thrusts from behind; ~23k frames from 2500 to under half. Ready a big heal (Wild Fowl Meat) or cure
  the poison before the door: `boss_on` blocks the menu and the item switch, only the readied item works (V).
- [RD leg10] **Orjugan** (map 189 "Cavern Boss", N of the Lake monument): a **GoBoss4 pool object** (pool 5, `orj` in
  vars.json; `src/gboss4.c` is its logic — its header calls it Gaposdhala, wrongly). **Normal 1200 HP confirmed, STR 240, DEF 235**;
  the fight waits until Adol passes z 68 (the fragment pickup), then Adol is kept in x ±12.85, z 74..83.4. The body's weak spot
  (r 3 at (x, y+2.5, **z 96**)) is out of sword reach: only **Explosion** hurts it — cast **facing `U` from x≈0, z ≥ 81**
  (from z 74 / 78.4 it missed): 137–199 a cast (fire hits land ~60 frames after `C`, several ticks). The arms' spots (400 HP,
  DEF 235: `orj_rarm` / `orj_larm`) took only a few points from combos / thrusts at STR 223 (breaking one = gauge boost 9999,
  never reached). So the fight = survive ~2,700 frames per cast while Brillante **Lv8's regeneration** (+1 / frame, 0 → 3000)
  refills the gauge (+50 a hit on an arm). Small 4–12 HP drops of the boss between casts (birds batted back?). Hits taken:
  42 (sweep), 92–112 (slams / fist); idling died in ~900 frames at DEF 197. Won at **Lv35 / STR 223** (Brillante Lv8, Galba
  Hand + Bell of Silence, Galba Armor + Shield) in ~20,000 frames (leg10 f9604 boss_on → f29587 HP 0 → f30127 flag 225
  `orjugan_done`, boss_on 0): 8 casts (the last for 12 HP), 3 Herbs. Method: searches with goal `bgfull == 1 or frame >= F + 300`, avoid
  `hp < H − 15` (fallbacks 40 / 100) `or abs(px) > 10.5` (the side walls corner Adol), cell `(px//2, pz//2, frame//60,
  arm HP//25)`; then goal `bgfull and abs(px) < 1.2 and pz > 81.3 and pmot in (0,1,2)`, `U*2 C*3`, a 70-frame survival search.
  600-frame spans got stuck ("1 cells": an unavoidable hit right ahead); 300 worked. Kill: Exp +16,225 (Lv35 → 36, HP refilled).
- [RD leg08] **Piana-Pius** (map 98 "Beehive", W exit of 97): a **plain actor (kind 39)**, not a GoBoss pool object;
  Normal **723 HP confirmed, STR 218, DEF 203, Lv35, Exp 8,032** (×1.728 at Lv27: +13,879 → Lv27 → 29). It idles at y 1.25
  for ~300 frames, then hovers at y 5 for ~1,000 (out of reach) while its **bomber bees (kind 36: 62 HP, STR 205, Lv34)**
  swarm and explode for **~90** each at DEF 172 (Lv27, Galba Armor + Shield, Galba Hand) — standing still died in ~600
  frames. Only hits while it is low land: down-thrusts (player motion 278) 19–33 a hit, criticals / multi-hits up to 82;
  Explosion (Brillante magic) did ~3. Won at **Lv27 / STR 190** (Brillante Lv7) in ~24,700 frames (f39560 enter → f64299
  kill) by alternating searches: boss high (y > 2) → survive until y < 1.6 (avoid any HP loss); boss low → goal bosshp
  −25, avoid ≤ 60–100 HP loss, `--hold 40`, cell with the boss height and offset; 4 Herbs used (V between steps).
  Kill: flag **260** (0x579ed8, `piana_done`) + boss_on → 0 on the same frame, flag 261 the next. The minions give 298
  Exp each when they die to Adol (half the formula's 596: unexplained) — not a usable grind.
- [RD leg16] **Piana-Pullus** (98 "Beehive", the same arena; route Wing → Limewater `Entrance` 162 → S → 94 → 92 → N 93 →
  W 97 → 98, ~5,500 frames): a **plain actor, kind 80 CAST_M760** (live[1]; run-local `pullus`), **952 HP, STR 288, DEF 269,
  Lv49, Exp 11,200** (boss_on 1 on entry). Bees as Pius's (~80–108 a blast; idling 300 frames cost 300 HP). It hovers at
  y5 out of reach, comes down to y ≈ 1.2–1.6 every few hundred frames. Won at **Lv47 / STR 260** (Brillante Lv10, gauge full
  on entry) in **~1,300 frames** (f6051 → f7349, leg16b): the first search's **Explosion** (`C*3`) took 952 → 609 in 107
  frames, a second hit → 426, combos / thrusts while low → 286 → 252 → 42 (a ~210 hit) → 0; survival searches (`goal y <
  1.7 or +300 frames`, avoid HP loss) while it hovered; one Blue Potion. Kill = **+24,192 Exp at Lv47** (×1.44 ×1.5) → Lv49.
  Then BOX2 (2.8, y0, 11) next to the Bell's chest = **`Obtained Emelas Gloves.`** (item 38; Z facing `U` from (2.6, 8.4)).
- [RD leg17] **Galba-Roa** (map **199 "Dragon Knight Boss"**: 197's scene — Geis takes the lift first — then 199): a **GoBoss7 pool
  object** (pool 7 = GP_BOSS7, vtable 0x532950, update 0x4831c0; `galba` / `galba_hp` / `galba_phase` in vars.json). **Normal
  2000 + 1000 HP confirmed** (+0xD8; +0x398 = the phase: when HP first hits 0 it is set to 1 and HP refills to 1000), **STR 290,
  DEF 280**. Phase 1 it hovers (y up to ~30) and drops onto Adol (one landing = 115 at DEF 266); its HP stalls at a few points
  until it comes down. Won at **Lv50 / STR 288** (Brillante Lv10) in **~4,700 frames** (leg17 f4623 boss_on → f9307 kill), Adol
  lost ~72 HP in all: an opening **Explosion** (`U*20 C*3`, gauge full on entry) took 2000 → 1435, then 11 searches (goal −200…250,
  avoid 25 HP lost, `--hold 40`, cell `(px//2, pz//2, hp//40, boss y//3)`, 8-way steps + combos + up / down-thrusts + dash jumps):
  ~100–250 a step, everything hurts it. Phase 2 began f7133. Kill: flag **253** (0x579ebc, `galbaroa_dead`) + boss_on 0 on
  the kill frame, HP refilled the next; **Exp +5,600** at Lv50. No item.
- [RD galba-hard] **Galba-Roa on Hard** (No.36 patched to difficulty 1): HP **4000** (phase 1). Act +0x2A0 / sub +0x370: the leap
  20 → 21 → 22 (~166 frames), the landing shot (act 22 sub 1, Hard and up) = an expanding fire ring around the knight: 196 HP at
  DEF 266.
- [RD ghk1] **Galba-Roa dies on Hard** (scenario `galba-roa-hard-death`, from galba-roa-hard's f3000): phase 0 → 1 at f5518
  (`stats_by_kind(9)` on Hard: max HP ×2.0 (0x530c58) = 2000, STR +76 (0x530c50) = 376), act 14's roll on `s_stomp[1]` (50)
  at f7705, the kill f8169 (act 11, +0x790 = 1, death clock +0x7ac), fade +0x464 = 1 f8409, melt f8529–f8729, the death code
  done f8890, map 198 "After" f9090. The death code reads no difficulty. The knight's breath (act 8) on Hard: 194 a fireball;
  dodged only by searching from the fight's start. `difficulty > 0` = Hard and up (0 Normal, 1 Hard, 2 Nightmare).
- [code, 2026-11-29: `src/gboss7.c` / `gboss7s.c`] **Galba-Roa's logic.** Phase 0 (the knight, act table 0x5328ec): walks to a
  point 6 from Adol toward the origin; the leap targets 16 out from Adol turned by a random multiple of π/16 (`aim_throw`,
  speed 1.0667, g 0.018); attacks claw (3), stomp (5), swipe (2), breath (4), picked by the HP share (0.9 / 0.6), facing
  (cos 30°), distance² (196) and difficulty; sword ribbons in acts 9 / 17 / 18, spinning sub-15 blades in act 7; Hard and up
  the fire (projectile 144) leads Adol by half his position 10 steps ahead. Phase 1 (the dragon, +0x398 = 1): moves 6–9 by
  distance (12) and facing; the head (f_0010) tracks Adol, clamped to 45°, 0.5° a sub-step; the core (f_0022) spins on a random
  axis (effect 206). Death: a 440+ sub-step clock, sounds 102 / 103, pad cues, volume bursts (effect 64 + dust), then the melt
  (f_0001's subtree lowered, effects 64 / 147 / 149). Six GoXx sub-16 parts (boss 6; volumes 1, 9, 9, 8, 8, 8): 0, 4, 5 take hits,
  1–3 quiet (DEF 999). Models boss7 / s\boss7_s (a second alpha +0x464) / boss7_l (the mirror, +0x800).
- [RD leg17] **Ernst** (map **204 "Throne Fight"**, N exit of 201 "Throne Exterior"; ~4,000 frames of scene first): a **plain actor,
  kind 72 CAST_M680** (live[1]; `ernst` / `ernst_hp` / `ernst_mot`), **Normal 2738 HP confirmed, STR 293, DEF 279, Exp 11,426**;
  three fairies (kind 76: 407 HP; 77: 342 HP; 78: 484 HP; each takes nothing from one sword: 76 Ericcil, 77 Brillante, 78 Livart; DEF 255 in the table, 999 seen on 77 with Brillante). Won at **Lv50 / STR 288** in **~3,050 frames** (f19548 →
  f22600) with no HP lost: Explosion opener 2738 → 2191, then 8 searches (goal −200…300, avoid 30 HP lost, cell incl. `ernst_mot`,
  + `C*3 .*40`): combos, thrusts and dash jumps all hurt (~100 a hit). The **healing orb is real**: 16 → 116 at f22542. His HP
  stops at **1** on the kill (motion 5): flag **255** (0x579ec4, `ernst_dead`) that frame, Exp +11,426 (Lv50 → 51), boss_on 0
  ~180 frames later. (Flag 254 = the 201 lift / Geis scene, f13320.)
- [RD leg17] **The Ark of Napishtim** (map **206 "Sacred Fight"**: 203 → the E spiral ramp → 205 ([RD ark-beam] CORRECTION: not automatic — Adol climbs the spiral stairs himself, clockwise at
  r ≈ 20.3, ~2,300 frames; then a scripted scene)
  up the shaft, then 206): a **GoBoss8 pool object** (pool 8, vtable 0x53308c, update 0x48ce10; `ark` / `ark_hp` / `ark_state` /
  `core`), STR 300 / DEF 300, `ark_state` (+0x28f8) 0 intro → 1 → 2–3 transition → 4 → 5 dying. **Phase 1 = 3 orbs × 1000**
  (HP = their sum; +0x2238 / +0x226c / +0x22a0, parts at +0x217c..+0x2184, DEF 265) riding the rotating ring at r ≈ 16; **each orb
  takes damage only from its own sword** (0x48ce10: orb 1 Livart (`1`), orb 2 Brillante (`2`), orb 3 Ericcil (`3`); the others
  set its DEF to 999) — the guide's same-colour rule, confirmed in code. Adol is held outside r 17 while state < 4. Orbs turn
  faster than Adol walks: wait for one to come round (a search cell with `frame//30` + an action `.*30` found it; chasing
  `{pad(orb − p)}` lost 100 HP to beams). Phase 1: f12703 boss_on → f18488 (state 2), no HP lost beyond ~50. **Phase 2 = 5000
  HP** (+0x28b8), from f19544; standing still costs ~275 HP / 400 frames (beams + the electrified floor, 0x48a570: 5 a tick).
  The damage that counted came from a **core part** (+0x21fc) circling the shaft at r ≈ 6, y −2.75…2: **Explosion / Lightning
  cast toward it** (133 a tick for ~6 ticks; the last Explosion took 552 → 0 in 75 frames) and Ericcil slashes when it passed
  Adol on the lower floor (~95). Searches scored `-ark_hp*3 - cored` with `{pad(core − p)}` steps / casts: 300–650 a call;
  a Lightning cast with the core on the far side did 0. Gauges: Brillante refills itself (Lv10), Ericcil only by hits; a
  survival search (goal any gauge full) bridged the gaps. Won at **Lv51 / STR 292** (f12703 → HP 0 f28997, ~16,300 frames;
  3 Blue Potions). Kill: flag **256** (0x579ec8) at f29097 — **CAUTION: flag 256 is also 1 during the phase 1 → 2 transition
  (f18489–19549)**: `ark_dead` guards it with `ark_state >= 5 or map != 206`. **No Exp.**
- [code, 2026-11-29: `src/gboss8.c` / `gboss8a.c` / `gboss8m.c` / `gboss8s.c`] **The Ark's logic** — 34 parts (+0x2178): 0 the body
  (boss8.ymo), 1–3 the orbs (boss8p_b / _r / _g; 16 out, 1.2 up on the ring; DEF − 35 = 265), 4–6 the rings (boss8r_*; beams from
  the angle runs at .rdata 0x532bf0, 10 / 7 / 4 rays of radius 20), 7–10 turrets (boss8_opt00; hidden until state 4, fire within
  10 after 400 / 280 / 160 frames by difficulty: effect 202, then a shot, kind 0x12), 11–32 shooters (boss8_opt01; 200 / 125 / 50:
  effect 203, then kind 0x13), 33 the core (boss8.ymo again; 6.2 out at body height − 2, 5000 HP, stats kind 12). An orb's first
  drop to ≤ 700 reverses the ring's turn (+0x2900); its death flips it again (sound 138, effect 89, a coloured light). Third orb
  down → state 2 (flag 256 on). State 4: the core moves through levels 0/−4 → 3 → 4 → 5 → 2 → −4 (120 / 200 / 120 / 120 / 300
  frames; effect 94 at 3 / 5, effects 102 / 181 + a light at 4 / 2). The floor: timer +0x2C90 in (0, 80) and the player's y near
  core y − 3.82 → 5 HP; the core beam: timer +0x2C94 in (80, 280). Core death: state 5, the player untouchable 480, music out,
  the Time Attack clock stopped, flag 256 100 frames later. [RD ark-beam] The core beam (`o` = the Ark: +0x2C94 timer from
  300, +0x2C7C level, +0x2908 yaw) fires at levels 4 (beam y 1.7) and 2 (−0.3); Adol's volume centre on the upper floor is
  y 0.875, hit radius 0.95: only level 4 reaches him there (within ~0.47 sideways of the ray) — 130 a hit (one blocked by armor). [RD core-beam-l2] Level 2 (scenario `ark-core-beam-l2`): the level cycles −4 → 3 → 4 → 5 → 2 → −4 (0.05 a frame), the beam
  starts on arriving at 4 or 2 (timer 300, the hit test while 80 < timer < 280), the yaw turning ±0.005 or 0 a frame; Adol on
  the lower ring (y −0.675, 0.375 under the level-2 beam) is hit within ~0.87 sideways: f13061 and f13081, 130 each. While state < 4 a player inside r 17 is pushed out to r 17.
- [RD leg18] **Gaposasura** (map **29 "Flower Room"**, Gaposdhala's room: Wing → Rehdan `Entrance` 22 → W exit → 25 → N exit (a
  spear gate at (−24, 34): `L*12 UX*16 U*8` jumps it) → 26 (W path x≈−20 N) → 27 → 29, the leg-7 waypoints from (−21, 2) W; ~14,000
  frames from the load): a **plain actor, kind 81 CAST_M770** (live[1]; `gsura` / `gsura_hp` / `gsura_mot`), **Normal 2462 HP
  confirmed, STR 263, DEF 245**, +0xE4 182, **Exp 10,069** (Lv44: **+157 at Lv50**, no Medal). boss_on 1 on entry. Won at **Lv50 /
  STR 287** (Brillante Lv10, gauge full) in **~840 frames, no HP lost** (f15080 → HP 0 f15920): Explosion opener (`C` within ~2 of
  it, facing it) 2462 → 2002, then 5 searches (goal −300…−400, avoid 40 HP lost, `--hold 40`, cell incl. its motion) — down-thrusts
  and combos ~100 a hit. Kill: flags **257 + 259** (0x579ecc / 0x579ed4) and boss_on 0 the next frame. **Flag 257 was 0 in the
  loaded save although leg 7 killed Gaposdhala** (it set 257 then): 257 is this room's "boss dead" flag, reused — `gaposdhala_done`
  is true after either. Reward = the room's chest BOX1 (−4, y0, 14) at the N end: Z facing `U` from (−4, 12.5) → `Obtained Emelas
  Crown.` (item 40; `emelas_crown`). Worn (accessory grid index **12**): Max HP 403.7 → **587.2**.
- [RD leg18] **Deadollon** (map **183**, Noodollon's room; Midpoint 175 → N 176 → E 178 → N 180 (internal door (33, 37) → (33, 76),
  then N) → 181 (W along z≈11, internal door x −48 → −67) → 182's E entry (40, y4.5, 20.5) → its internal exit (43.9, −9.2) → S →
  (43.1, −88) → 183; ~6,500 frames): enters on the N ledge (0, y8.6, 21.5); walking straight at the boss drops into the pit
  (harmless). A **plain actor, kind 79 CAST_M750** (`deado` / `deado_hp`), **Normal 1773 HP confirmed, STR 246, DEF 233**, +0xE4 186,
  **Exp 10,295** (Lv45: **+321 at Lv50**). Won at **Lv50 / STR 287** in **~820 frames** (f24302 → HP 0 f25120), Adol lost 10 HP:
  Explosion 1773 → 1399, then 5 searches (−300 each). Kill: flags **263 + 265** (0x579ee4 / 0x579eec; 263 = `noodollon_done`, the
  room's flag reused as for 257) + boss_on 0. BOX1 (0, y−0.8, 9) under where it stood: Z facing `L` from (1.5, 10) → `Obtained Emelas
  Guard.` (item 39, named `Emelas Guards` in the item table; `emelas_guard`). Worn (grid index **11**): DEF 266 → 271.
- [RD leg18] **Majunun** (map **66 "Manju Room"**, 65's high exit: see `walkthrough.md` §8 [RD leg18] for the way in): a **plain actor,
  kind 57 CAST_M530** (`majunun` / `majunun_hp`; not a GoBoss pool object — pools 1–11 empty), **Normal 7610 HP confirmed, STR 338,
  DEF 321**, +0xE4 306, Exp 605 (Lv60), resistances (+0xEC..) 0; boss_on 1 from the entry frame (`majunun_seen`). It stands at (0,
  y1, 5.9) in front of the Eldian Orb chest and drifts toward Adol (seen at (3.9, 3.9) / (4.8, 2.3)); motions cycle 0 → 1 → 2 → 3 →
  4 → **5 (the hit)** → 7 → 0 in ~70 frames when Adol is near: **one hit = 178** at DEF 266 (552 → 374 → 196); far from it, 300-frame
  survival searches lost nothing (~1,500 frames). **Damage at Lv50 / STR 282–287 is criticals only**: STR − 0.98·321 + 10 ≈ −18, so
  every normal hit, thrust and magic tick shows `0`; a critical (STR + 10, ×2) lands **10–14**. Measured: **Explosion 0** (full
  Brillante gauge, ~45 frames in contact), **Lightning 20** (Ericcil gauge full: two crit ticks of 10, the rest `0`s — picture
  f33273), Ericcil slashes / lightning-dash hits 13–14. 7610 HP ≈ 550+ crits with a 178-HP hit every ~70 frames near it: **not
  beaten** (f31177 enter → f33505 left by the S exit with 18 HP, 7563 HP left). Needed: ≈ STR 330+ for ~50 a normal hit (the
  guide's Lv57–60 + Lv11 swords). The leg's two bosses paid 478 Exp at Lv50 (Next 14,542): an Exp farm here is not a way there.
- [RD majunun-ta] **Majunun Time Attack (Normal) beaten**: the TA stage = map 66 (s_20/s_2009) too, ta_stage 17. Loadout: **Lv60, HP
  645/648, DEF 302, all three swords Lv11; STR 322 Livart / 325 Brillante / 320 Ericcil**; Lucky Silver Coin, Emelas Glove /
  Guards / Crown; 3 Capla Water readied (V = full heal to 648). Majunun 7610 HP, STR 338, DEF 321 as in the story. Brillante
  normal hits **40–41** (0 at STR 285 in leg 18); a Majunun hit **106** at DEF 302. Won with `rd search` chunks (score =
  damage + HP, avoid hp < 200; Z combos / jumps / C Explosion / 8-way steps), 2 Capla Waters: control f716, **kill f3593**
  (ta_time frozen at 2880 = **48.000 s**), HP 224 left.
- [RD leg19] **Why the story Majunun is out of reach from leg 18's save (No.36, Lv50)**: damage (0x46ce00) = pow(S, 0.66) ·
  (S − 0.98·DEF + 10 + atk_add) / 22.92, floored (fraction rounds up by chance), 0 if negative (Normal has no 1-damage
  floor: only difficulty > 0 has it); a critical = S + 10 then ×2, chance `rand % 100 <= floor(luck 0x579a78) + 1` (luck 4 in
  this save without the Lucky Silver Coin = 5 %). Vs DEF 321 (0.98·321 = 314.6) a hit needs S + atk_add > ~305. In state:
  STR 282 / DEF 271, all swords Lv10, worn Emelas Guards / Galba Hand / Emelas Crown / Winged God Emblem / Emelas Glove,
  10,351 Emel, Exp 366,686 (Next 14,543). Enemy levels (enemyinfo `u32(0x578a9c) + 0x108·(kind − 14) + 0xE8`, all kinds
  scanned): nothing above Lv47 outside the bosses (44 bombs 46, 62 / 63 Lv47, 80 Pullus 49, 57 Majunun 60; 72 / 76–78 Lv50 =
  Ernst + fairies, past the point of no return). At Lv50 a kill pays ÷ 8 (kind 63: 42 Exp, 63 with the Starlight Medal) or
  ÷ 16 (bomb 29 / 44), halving again each level: Lv51 alone ≈ 230–330 kills (~130k frames at leg 16's ~2.5 kills / 1000
  frames); Lv58–60 (+24–30 STR) is not reachable by farming. Emel: ~1,000–1,200 / 1000 frames (leg 16) → one Lv11 sword
  (+5 STR, 90k Emel) ≈ 2 legs, all three ≈ 5–6 legs; best case STR 287: normal hits and down-thrusts still 0, crits only.
- [RD leg19] **Story Majunun beaten (Normal) from a crafted start** (leg 18's No.36 patched Lv60 / Exp 530850 / swords Lv11): in
  state STR **325 Brillante** (320 Ericcil), DEF 302, HP 680 (Emelas Glove / Guards / Crown + Galba Hand + Lucky Silver Coin
  for the Winged God Emblem: luck 10). Entered 66 f4763, **kill f7504** (~2,740 frames) with `rd search` chunks (goal hp −300..600
  with no HP lost, score damage + HP, avoid hp < 250 / leaving the room, actions Z combos / down-thrust `X*4 .*13 Z*2` / `C .*20`
  Explosion / 8-way steps); full-gauge **Explosion (Brillante Lv11) did ~300–500 per cast** (7610 → 7101 in 62 frames from the
  entry). 2 Capla Waters used. After the kill: `CheckKillManju` → one `CONGRATULATIONS!` popup (picture f7600), boss_on 0, flag
  0x152 1, Exp +607, **3 Capla Water dropped** (fade ~690 frames: collect at once); then nothing — no warp, no scene (see
  side-content.md [RD leg19] for why the Moon Beach reward is Boss-Rush-only).
