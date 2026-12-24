# Exercise checklist — what a complete corpus touches

Earliest leg in `walkthrough.md`. Sources: [D] labels/strings + the other files.

## Title and system
- [ ] New Game on each difficulty (Very Easy, Easy, Normal, Hard, Nightmare; Inferno after clear)
- [ ] Load Game (slot list, empty `No Data`, broken/`Version mismatch` file) · Time Attack · Options · exit (`Exit game?`)
- [ ] Opening movie / logos; skip and watch; `DisableMovies`
- [ ] Game over: `Retry` and `Return to Title` (field death, boss death)
- [ ] Quick Save F12 + resume (`continue`); delete save (`Delete this data?`)
- [ ] No-Fall F1 on/off (fall with and without)
- [x] Clear: credits, clear flags, Time Attack unlocked (leg-45: `GameClearFlag=1`, `record.ta2`)

## Camp menu (leg 1+)
- [ ] Sword / Shield / Armor / Accessory / Bracelet equip, each item at least once (sprite sets change with gear [J])
- [ ] Items: examine; use Map of Felghana, Wing Talisman, Katol Elixir, Brocia Serum, Illusion Mirror, Amulet; refused use
  (`s_NotUseItem`); key-item description
- [ ] Save · Load · Topic logs (monster, character, manual) · Options (every entry: dash auto, attack-button magic, audio,
  gamepad) · language of text/voice

## Shop and smith (leg 2+)
- [ ] Buy each shop item; not enough gold; `Sold Out`; consumable at cap 3; price doubling of Mirror/Amulet
- [ ] Sell (sell price shown; `Priceless`)
- [ ] Temper sword/shield/armor Lv1→2→3; `-MAX LEVEL-`; not enough Raval; quantity prompt
- [ ] Raval Shield forging (hammer + 1000)

## Actions
- [ ] Walk/run toggle, 8 directions · jump · double jump · dash · combo · jump attack · down-thrust · Boost (full, empty)
- [ ] Each bracelet: tap, charge, in air; glide; Terra block/break; switch by S/D and 1/2/3
- [ ] Level up · EXP multiplier chain ≥ 100 hits · timed buffs (STR, DEF, MP) · herb/Raval/gold drops
- [ ] Status of terrain: shallow lava with/without amulet, deep lava, ice with/without Stone Shoes, slime, dark map
  with/without Nightfire Gem, spikes, spear traps, swinging balls, collapsing floors, falls

## World and event kinds
- [ ] Monument: save, warp from/to (all 21)
- [ ] Door with key (Storehouse, Ruins, Clock Tower) incl. refusal text and "No"
- [ ] Organ puzzle (3 keys; partial insert) · torch puzzles · weight platforms · cogs · moving platforms
- [ ] Chest (incl. locked-room chests) · urns · hidden rooms · one-way drops
- [ ] Choice prompts (Yes/No, Ricardo, Antonio, ring, escorts, boat to Genos)
- [ ] NPC talk repeats and state changes across story points · voiced / narrated lines · message skip
- [ ] Escorts (Christof, Elena): success and escort death
- [ ] Unwinnable battle · cutscene twins `S_xx98` · night maps (`S_0201`, `S_1010`, `S_1110`-`S_1113`)

## Bosses / modes
- [ ] All 15 story bosses on Normal; every phase; damage with a wrong element (no damage)
- [ ] Time Attack each boss; Boss Rush; Berhardt; Black Pikkard; record save; leaderboard screens (offline error)
- [ ] All quests in `side-content.md`

## Coverage by map
All `S_0x/1x/2x/3x/4x/5x/6x` entries of `SCENELIST.SL` except dev maps (`S_70*`, `S_90*`, `S_TEST2..6`), `S_2000`,
`S_5012`, `S_5112`, `S_6107..S_6109` ("(Unused)").
