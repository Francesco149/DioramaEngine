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
| No-Fall toggle | — | **F1** ("No-Fall (F1): ON/OFF") |
| Quick Save / delete in save list | — | **F12** / **F11** (labels only; behaviour unknown) |

Remap: `config_dx9.exe`; `config.ini` keys `Assign{KEY_*}`. Mouse/pad tables exist too.

## What a run needs
- Game copy (archives + exe); own profile dir: `common.ini` `UserProfileHere=1` puts saves beside the exe [D]. Saves
  `ysf_NN.nacci`, settings `ysf_win.ini` (`GameClearFlag`, `GameClearFlagEasy`, `GameClearFlagNightMare`), records `record.ta/.ta2` [D].
- Difficulty at New Game: Very Easy, Easy, Normal (default target here), Hard, Nightmare; Inferno after a clear.
- Keyboard only. Options worth setting early: dash auto (`AlwaysDashOK`) once Brocia Serum is used [A][G].
- Deep falls cost time: F1 No-Fall where a leg says so [A] (changes state; keep it off in traces meant to exercise falls).

## Handover (2026-12-22, evening): where the next leg starts
Filed (`tests/scenarios-ysf/`, each `corpus --check --target farm` PASS). Legs chain by `end:`; the side ones branch off a leg.
| scenario | from | what / ends with |
|---|---|---|
| leg-01 → leg-02 → leg-03 | New Game | quarry done, Ellefale beaten; save No.05 (map 36), Lv 8, gold 437 |
| leg-04 | leg-03 | town talks, Raval 7, Ruins Key, save No.06 at the Ruins Road (map 38), gate, into map 84 |
| leg-05 | leg-04 | Lv 9, Small Shield (tempered to Lv2) worn, ruins as far as S_3105; save **No.08** (map 36): gold 580, Raval 0, EXP 11250 |
| menus, shop, save-load, quit-menu | leg-03 | every camp page and option; Cynthia + Mirror / Amulet used; slots written, loaded, deleted; title and exit |
| game-over | leg-02 | die in map 57, Retry, die, Return to Title |

**Next: leg-06** = the rest of the ruins to the boss. `rd new R --ed ysf --from end:leg-05`, `ld R 7` (row 7 = No.08).
Open: S_3104 (Raval 12, locks until clear), S_3106 (Raval 6), S_3107 (Katol Elixir, Raval 8), S_3110 → S_3300 (**kill all**) → S_3303
(Ruby) → S_3399 (save, Chester 1). Level: 9 held, 14 recommended. Gold: Chain Mail 650 in reach (580 held), Long Sword 800. At Lv 9
STR 74 the ruins' flyers (M240) and lower-floor foes stall `rd fight`; S_3300 needs more level or gear first.
Farming that works: map 85 cleared (`rd fight R --radius 60 --min-hp 30`), out to 84 and back: ~500 EXP, ~15 gold, ~2000 frames a round,
less per level. Not exercised anywhere yet: F11 / F12 (not in `rd`'s 32-key table), Wing Talisman, V boost.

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
- `rd look` replays on a real device: ~90 s at 9 k frames, 3-7 min at 30 k on a loaded farm. Read state instead.
- Savestate pool: ~10 named checkpoints exhaust it (`rd ck R drop NAME`); `ysf.sh` lowers the automatic ones.
- Gap: `rd load-slot` / `save-slot` carry Ys VI's menu state numbers and summary layout (use `ld`, `sv`); Felghana's states: mechanics.md.
- Ruins: running past the foes costs 10-50 HP a room; `cross R MAP HP X Z` (ysf.sh) finds a damage-free way by search (~1-2 min).
- After a load, wait ~60 frames before `sp` (ignored earlier: the next arrows walk).
- `rd look` at 30-45 k frames took 7-10 min on a loaded farm: check state by `rd eval` there.
