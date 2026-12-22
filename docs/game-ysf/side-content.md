# Side content

## Quests (in play order)
| quest | window | steps (maps) | reward | src |
|---|---|---|---|---|
| Christof escort | after Lava Zone, **before finishing the Abandoned Mine** (missable) | talk Fran at castle `S_1004` → boy at `S_1002` (`TALK_BOY`) → **walk** him to `S_1004`/`S_5000`; his death = game over | Augite Brooch | [A][G] |
| Bob's Pendant | after Ventus | chest area `S_2007` → Aida `S_0130` | Nightfire Gem (route item) | [D][A][G] |
| Anya's game | after the mine [A] (after lava per [J]) | talk Anya in `S_0200`, accept; take 4 stashes: church `S_0150` 20, pikkard pen 10, Elena's yard 10, inn counter `S_0100` 10; talk Anya again | Raval 50 total | [D][A][J] |
| Elena escort | same window | from the castle dock stairs walk her to Redmont | none (achievement) | [A] |
| Hugo's pikkards | after the 4 Berm Leaves (`S_4001`, `S_4501`, `S_4503`, `S_4009`) | talk Hugo twice | Katol Elixir | [D][A][G][J] |
| Antonio | from leg 4 | give Raval 10 → 50 → 200 | 500 / 2500 / 10000 G + Jade Ring | [D][A][G] |
| Randolph's ring | with Jade Ring | give Randolph (inn) → **Talisman of War**; or sell to Cynthia → Illusion Mirror + Amulet (achievement) | | [D][A][G] |
| Raval Shield | Lotus Hammer (`S_6104`) + 1000 Raval | Adonis | DEF +36 | [D][A][G] |
| Raval in town | after the soldier attack | hidden pickups in `S_0200` (scripts `TREE/WELL/CAGERAVAL`: 10, 3, 10) | Raval | [D][G]; which map state each needs: unknown |

## Ability-gated chests
| needs | where | loot |
|---|---|---|
| glide | `S_2007` side | Bob's Pendant, 600 G |
| glide | quarry upper chasm `S_2010` (from `S_2013`) | Raval 8 |
| fire + glide | ruins `S_3101` torch → `S_3102` | Raval 20, 600 G |
| double jump | `S_2002` shaft top | 1200 G |
| double jump | lava Topside side cave `S_3512` | Katol |
| Terra | ruins hidden room (`S_3203`; Skull-Alnada: run) | Spirit Cape |
| Terra | lava dead end (`S_3516`) | Raval 200 |
| Terra | mine wall (`S_2510`; Skull-Alnada: run) | Raval 200 |
Map ids by matching loot to chest scripts [D]; where [A] names no id the pairing is a lead.

## All chest scripts [D: `*/S_BOX*.XSO` "Acquired"]
| map | item | map | item | map | item |
|---|---|---|---|---|---|
| S_2004 | Ignis Bracelet | S_2006 | Raval 5 | S_2010 | Raval 8 |
| S_2012 | Ruby | S_2504 | Raval 50 | S_2506 | Raval 25 |
| S_2507 | Emerald | S_2509 | Katol, Raval 40 | S_2510 | Raval 200, 65 |
| S_3102 | Raval 20 | S_3104 | Raval 12 | S_3105 | Small Shield |
| S_3106 | Raval 6 | S_3108 | Raval 8 | S_3109 | Katol |
| S_3203 | Spirit Cape | S_3303 | Ruby | S_3305 | Raval 12 |
| S_3504 | Broad Sword | S_3505 | Emerald | S_3508 | Firewyrm's Amulet |
| S_3509 | Raval 18 | S_3512 | Katol | S_3516 | Raval 200 |
| S_4001 | Raval 90 | S_4004 | Raval 40 | S_4009 | Katol |
| S_4502 | Raval 50 | S_4503 | Raval 70 | S_4505 | Topaz |
| S_4508 | Raval 140 | S_4510 | Stone Shoes | S_4511 | Raval 120 |
| S_4512 | Raval 140 | S_4513 | Katol | S_5003 | Raval 200 |
| S_5005 | Topaz | S_5009 | Raval 500 | S_5010 | Battle Armor |
| S_5102 | Raval 320 | S_5105 | Raval 250 | S_5109 | Raval 380 |
| S_5110 | Battle Shield | S_5300 | Battle Saber | S_5401 | Ruby |
| S_5402 | Raval 350 | S_6101 | Emerald, Raval 750 | S_6102 | Raval 640 |
| S_6103 | Silver Chimes | S_6104 | Raval Armor, Lotus Hammer | S_6105 | Topaz |
| S_6106 | Raval 960, 720 | | | | |
Urns (gold, herbs) have no script text; [A] lists them.

## Time Attack / Boss Rush (title menu `Time Attack`)
- Unlocked by a clear [A][G]; single bosses + `Boss Rush`; times `record.ta*`, Steam leaderboards (`View Steam
  Leaderboards`, Global / Friends) [D].
- List [D: exe]: Dularn 1, Ellefale, Chester 1, Guilen, Gyalva, Istersiva, Ligaty, Gildias, Death Faleon, Z.Z.Schultiger,
  Zirduros, Chester 2, Dularn 2, Garland, Galbalan, Boss Rush.
- Extra entries: Berhardt (after Boss Rush), Black Pikkard (after Inferno) [A]. Harder difficulties need a clear on that
  level [A]. [G]: `GameClearFlag` in `ysf_win.ini` gates it; debug F2-F5 (level/gold/Raval/HP) in that mode on the JP build,
  unverified on Steam and poisons traces.

## Achievements [A, 33]
Very Easy start; No-Fall on; all 32 character-log entries; all 64 enemies; clear ×6 difficulties; Boss Rush N/H/NM; Elena and
Christof escorts on every difficulty; kill 5+ at once; die >10 times to one boss; all jewels; Lv 60; no-damage final boss;
< 5 h clear; > 20 h play; max all gear; Anya's game; Hugo's pigs; sell the ring; kill 50 immortals before the Chimes; 2000
Mozgouz; 500 Selnade; Berhardt; Black Pikkard; "measure" Elena (escort, pin at the monument); all others.
