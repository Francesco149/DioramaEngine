# docs/game-ysf — play guide, Ys: The Oath in Felghana (XSEED Steam, `ysf_win_dx9.exe`)

For driver agents that see only numbers (map id, position, HP, flags). NOT engine RE. Guide facts are **leads until seen in
state** (tag `[RD]` when verified, `[RD-no]` when refuted). Nothing here has been verified in a running game.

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
