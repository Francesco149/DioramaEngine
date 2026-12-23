# Mechanics

## Stats and growth
- Shown: Lv, HP, STR, DEF, Exp, `Next` (to next level), Gold, Raval ore, play time [D: menu strings].
- Max level **60** [A]. **EXP curve: unknown** (no source; no plain table found in the exe) — read `Next` in state.
- **EXP multiplier**: every hit adds 0.01, up to 2.00; decays when not hitting [W][G]. HUD `exp rate x %1.2f`, `HIT %d` [D].
- Over-levelled kills give less Exp; under-levelled bosses give more [A].
- Damage formula: **undocumented**. Guides only: a few levels change a boss a lot [A][G][J]. Zero damage = level/gear too low.
- Very Easy: much higher enemy Exp/Gold, lower boss HP [A].
- Katol Elixir: permanent max HP up (use from the item menu) [D][A].
- Timed drops from enemies [D: `INVINFO` + HUD `str add` / `def add` / `mp speed x`]: herbs `Recovery Drop 1..6` (10/25/50/100/200/999;
  taken on touch, not carried), `Raval Drop 0..3` (1/5/10/25), STR / DEF / MP bottles, `Gold Drop 1..12` (1..50000).

## Moves
| move | how | source |
|---|---|---|
| sword combo | tap Z | [A][G] |
| down-thrust | jump, Z while falling; needed on Gulg, Salada | [A] |
| jump attack | jump, Z | [G] |
| double jump | X in the air; after **Mission Tablet** (S_2503) | [D][A][G] |
| dash | after **Brocia Serum** used from items (S_3514, script `s_broshia`); double-tap direction or auto-dash option | [D][A][G] |
| Boost | gauge blinks → V: more damage, faster; Talisman of War lengthens it; regenerates from hits | [G][A] |
| magic | C, drains the magic gauge (refills over time); HOLD C to charge once the bracelet has a gem | [A][G] |

## Bracelets
| bracelet | from (map) | effect | gems (each = stronger / charge) |
|---|---|---|---|
| **Ignis** (fire) | chest S_2004, after boss 1 | fireball; lights torches; melts ice; charged = big shot | Ruby: S_2012, S_3303, S_5401 |
| **Ventus** (wind) | S_3507 | whirl; charged + jump = glide over long gaps (works in mid-air, after double jump). [RD] no Emerald needed: hold C ~170 frames, jump holding it, let go in the air = ~60 frames of hover, 900 of 3000 MP | Emerald: S_3505, S_2507, S_6101 |
| **Terra** (earth) | Dogi, S_4505 | tackle dash; breaks cracked walls / rock enemies; blocks damage while active; climbs icy slopes | Topaz: S_4505, S_5005, S_6105 |
Maps [D: chest scripts]; effects [A][G].

## Saving, warp, game over
- **Travel monument** ("Save your gameplay session"): save; heals [G, implied] `[1src]`. 21 of them [A]; all have `SAVE.XSO` [D]:
  S_1000 (Redmont bridge), S_1001, S_2003, S_2013, S_2511, S_1002, S_3399, S_3500, S_3506, S_3514, S_1003, S_4005, S_4505,
  S_4514, S_1004, S_5011, S_5111, S_5303, S_5502, S_6000, S_6110. Extra night copy of the bridge: S_1010 [D].
- **Warp**: Wing Talisman (Elena, S_1000, after the Lava Zone) → any monument already saved at [A][G][J]. Not during escorts [A].
  Zone of Lava has no exit until Gyalva [A].
- Game over: `Retry` / `Return to Title` [D][RD]. A field death's Retry puts Adol at the room's entrance with the HP he entered it with [RD game-over]; boss deaths can be retried on the spot [G].

## Town, shop, smith (S_0110 Armory: Cynthia sells, Adonis tempers)
[RD shop] Armory actors: Adonis = npc 84 `CAST_C350` (by the forge), Cynthia = `CAST_C360`; Cynthia's first talk is the bracelet event.
Her rows: Talk / Buy Equipment / Buy Items / Leave. Items (Mirror, Amulet 50 G, x2 each purchase of that item): guides say not indoors; a Mirror was taken in `S_5011` and `S_5005` [RD-no], its shield did not carry into `S_5099`; the camp menu does not open in a boss fight [RD].
Adonis works only after Gardner's message (leg 2) [A]. Cynthia first asks to see the bracelet (`TALK_BANGLE`) [D][A].

| item | stat | price G | from | 
|---|---|---|---|
| Short Sword / Long Sword / Broad Sword | STR +20 / +34 / +48 | — / 800 / — | start / shop / S_3504 |
| Banded Slayer / Battle Saber / Brave Sword | STR +62 / +76 / +90 | 24000 / — / — | shop / S_5300 / Chester S_0121 |
| Wooden / Small / Large Shield | DEF +6 / +12 / +18 | — / — / 2800 | start / S_3105 / shop |
| Banded / Battle / Raval Shield | DEF +24 / +30 / +36 | 16000 / — / — | shop / S_5110 / Adonis: Lotus Hammer + 1000 Raval |
| Leather / Chain / Plate | DEF +8 / +16 / +24 | — / 650 / 3500 | start / shop / shop |
| Banded / Battle / Raval Armor | DEF +32 / +40 / +48 | 18000 / — / — | shop / S_5010 / S_6104 |
| Illusion Mirror / Amulet | 3-hit shield / stun nearby; max 3 each | 50, **doubles** each buy | shop |
| Katol Elixir | max HP up | 10000 | shop (after the free ones) |
| Spirit Necklace | full revive once | 60000 | shop, late |
Stats and base prices [D: `INVINFO.DAT`]; price doubling, carry limit, places [A].

**Tempering** (each level: weapon STR +2, armour/shield DEF +1 [D: smith strings `STR +2`, `DEF +1`]; PC max **Lv.3** = two upgrades
[A]; `-MAX LEVEL-` [D]). Cost per upgrade (same for level 2 and 3) `[1src A]`:
| tier | pieces | Gold | Raval |
|---|---|---|---|
| 1 | Short Sword, Wooden Shield, Leather Armor | 10 | 1 |
| 2 | Long Sword, Small Shield, Chain Mail | 30 | 7 |
| 3 | Broad Sword, Large Shield, Plate Mail | 150 | 30 |
| 4 | Banded Slayer / Shield / Mail | 750 | 100 |
| 5 | Battle Saber / Shield / Armor | 3750 | 300 |
| 6 | Brave Sword, Raval Shield / Armor | 15000 | 700 |

## Accessories (one slot)
| item | from | effect |
|---|---|---|
| Firewyrm's Amulet | S_3508 | wade shallow lava unharmed (deep lava still hurts) |
| Nightfire Gem | Aida S_0130 for Bob's Pendant | light in dark maps; shows fake floors in the castle |
| Stone Shoes | S_4510 | no slipping on ice / slime |
| Spirit Cape | S_3203 | regen while standing still |
| Silver Chimes | S_6103 | Skull enemies stay dead |
| Augite Brooch | Christof quest, S_5000 | more drops |
| Talisman of War | Randolph, S_0100 | longer Boost |
| Spirit Necklace | shop | revive once |
[D: descriptions] + [A][G].

## Camp menu [D: help strings]
[RD menus] Space / Esc. Tabs: Equip, Inventory, Load, Option, Topic (Character / Monster / Manual). `main2_state`: 0 tabs, 1 equip, 2 inventory,
3 item use question, 4 save list (monument), 5 overwrite question, 6 camp load list, 7 load confirm (rows Yes / No / Delete above), 8 / 9 the
title's load list / confirm, 10 delete question, 11 options, 15 / 16 Return to Title / Exit Game questions, 18 topic, 19 / 20 the books,
22 manual. Option rows: BGM / SFX / Voice volume, Analog as Digital, Double-Tap to Dash, Hold Attack to Use Magic, Always Dash, Default, BGM
Type (Oath / PC-88 / X68K), Return to Title, Exit Game. Load confirm's Delete: U, Z, then L Z (Yes).
Equipment (sword, shield, armour, accessory, bracelet) · Items (examine / use) · Save (at monuments) · Load · Topic
(monster / character / manual logs) · Options · map (Map of Felghana, used from items [G]).

## Difficulties and carry-over
- `Very Easy, Easy, Normal, Hard, Nightmare, Inferno` [D][A]. Initially five; Inferno after clearing once [A]. CONFLICT:
  [G] (2005 JP) Hard after Normal, Nightmare after Hard, Inferno after Nightmare — old unlock chain, not the Steam build per [A].
- Hard+: enemies hit harder, bosses get more attacks [G]; boss HP per difficulty in `bosses.md`.
- **New Game+ on PC: no carry-over found.** [A]'s bonus-point shop is PSP-only. A clear sets `GameClearFlag*` in
  `ysf_win.ini` [D], unlocking Time Attack, Inferno, Elena costumes [A][G].
