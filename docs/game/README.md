# docs/game — player knowledge base (for driver agents)

Checked 2026-12-23: what the game's data decides, by `tools/formats/game_data.py` (`[DATA]`); source URLs not re-fetched.

Human-level game knowledge for agents driving RETAIL `ys6_win_dx9.exe` (Ys VI: The Ark of Napishtim, XSEED Steam
2015 release, 2018 "gogfixes" build) under rhost, keyboard only. Goal: new game → full playthrough + exercise every
system. NOT engine RE (that = `docs/findings/`). Facts here = community guides + strings read off the exe; **every
fact is a lead until confirmed in state** — check it in rhost before a trace depends on it, then tag it `[RD]`.

## Files
| file | what |
|---|---|
| `mechanics.md` | keys (config-tool defaults), moves, the three swords + sword magic/skills, Emel + upgrades, stats, status ailments, items/equipment slots, shops, saving + warping, game over, difficulty + Catastrophe, title + camp menus |
| `walkthrough.md` | ordered main route Rehdan Village → the Ark; one line per step: where, items/flags, bosses, monuments, upgrades to buy, blockers |
| `bosses.md` | every boss in order (16 + Geis duel): where, HP per difficulty, rec. level/sword, patterns, how to win |
| `side-content.md` | sidequests, optional bosses, Majunun, hidden chests, tabulas, Pikkards, Time Attack / Boss Rush, Catastrophe, Nightmare, achievements |
| `exercise-checklist.md` | every system / screen / branch a test campaign should hit, earliest point + how |

## Source tags (used in every file)
| tag | source | good for | URL |
|---|---|---|---|
| **[ABF]** | A_Backdated_Future, *Guide and Walkthrough* XS2.2 (GameFAQs #71412, 2015-05-04, ~90 KB). Explicitly re-revised for the **XSEED PC/Steam** release (names = XSEED's). Built on snkupo's PSP guide. | THE route spine: per-area checklists, shops + prices, boss HP N/H/NM + rec. level, sword table (STR + Emel per level), all equipment/items, Steam achievements, Catastrophe rules. **Best source.** | https://gamefaqs.gamespot.com/pc/918567-ys-vi-the-ark-of-napishtim/faqs/71412 (load with `tools/web/fetch` from the work repo; `?single=1` = whole guide) |
| **[CS]** | CrossSlasher, *Walkthrough and Partial Dialogue Translation* v1.2 (GameFAQs #30442, 2004) — **JP original PC** | miniboss status (which are optional), boss attack lists + damage, sidequest availability windows, level→HP/STR/DEF chart. Fan-translated names (Blirante, Ruins of Amnesia, Kapra's Elixir…) ≠ XSEED's | …/faqs/30442 |
| **[F815]** | falcon815, *Guide and Walkthrough* v1.02 (GameFAQs #36802, 2005) — **Konami PS2** | move list (dash slash, dash jump, sword skills: how to trigger), status effects, Hard/Nightmare differences (PS2), Time Attack notes. PS2 has Alma's Trials + Crevia + cheat codes the PC lacks | …/faqs/36802 |
| **[SNK]** | snkupo, *Guide and Walkthrough* v1.0 (GameFAQs #44682, 2013) — **Konami PSP** | attack list, FAQ (time-trial unlock per boss, Nightmare unlock). PSP has "Sealed Cavern" minigames the PC lacks | …/faqs/44682 |
| **[GAL]** | GaIcian, PS2 demo guide (GameFAQs #33148, 2004) | per-sword combo/skill descriptions (Livart 8-hit, Blirante charge, Ericcil rapid-tap) | …/faqs/33148 |
| **[PCGW]** | PCGamingWiki *Ys VI: The Ark of Napishtim* + its screenshot `Ys_VI_Control_Settings.png` (config tool, Input Assignments tab) | **default PC key bindings** (Preset Type 1), save/config path, remap via config tool | https://www.pcgamingwiki.com/wiki/Ys_VI:_The_Ark_of_Napishtim (read via `w/api.php?action=parse&prop=wikitext`) |
| **[STEAM]** | Steam store page, app 312540 | PC-release feature list: Catastrophe Mode, warp between checkpoints, achievements + leaderboards | https://store.steampowered.com/app/312540 |
| **[DE]** | Digital Emelas, Ys VI PC page | PC vs PS2/PSP differences; Catastrophe + warp are Steam-only | https://www.digitalemelas.com/games_6_pc.php |
| **[4G]** | 4Gamer review of the JP standard edition (via search snippet only) | difficulty choice at game start = NORMAL / HARD / NIGHTMARE | https://www.4gamer.net/review/y6n/y6n.html |
| **[EXE]** | strings in `ys6_win_dx9.exe` (IDA export `$DIORAMA_EPHE/decompiled-ida/dx9/strings_ida.tsv`, + one function `0x4d2b50`) | verbatim EN UI labels: title menu, camp-menu help lines, shop/upgrade prompts, upgrade result texts, game-over choices, key-action names, Time Attack boss list, ini keys | local |
| **[REPO]** | this repo: `docs/FRONT.md` (corpus scenarios), `tools/rhost/README.md` (save files), `docs/findings/in-process-retail-host.md` | what the recorded corpus already reaches; save-slot file names | local |

Places looked, nothing usable: StrategyWiki (403 to fetch; has a Ys VI page), TCRF Windows page (returned no game
content), Almar's Guides (PS2 cheat codes only), CheatCC (aggregator), XSEED/Marvelous blog (404), web.archive.org
(fetch blocked for WebFetch). GameFAQs PC cheats page = empty. Laptop/browser NOT used.

## Conventions
- **Names = XSEED PC spelling** ([ABF] + [EXE]). Swords: **Livart** (wind, blue), **Brillante** (fire, red),
  **Ericcil** (lightning, gold). The task brief's "Ercalate / Blirante" are Konami/fan names: Blirante = Brillante
  ([CS][F815][SNK] use Blirante); "Ercalate" appears in no source read — treat as Ericcil.
- Area names per [ABF] section titles; it uses both `Woods of Quatera` and `Quatera Woods` (repo's FRONT uses the
  latter) — the in-game label is UNVERIFIED (read it on the map screen / area banner in rhost).
- Save points: [ABF] says **Spirit Monument** (outdoor/early) and **Silver Monument** (dungeons); [CS] says
  "Monolith". Same function: heal + save + warp anchor (see mechanics §8). Exact in-game label UNVERIFIED.
- "N / H / NM" = Normal / Hard / Nightmare (boss HP columns in [ABF]).
- `UNVERIFIED` = single weak source / inferred; `CONFLICT` = sources disagree (both given); `unknown — confirm in
  state` = matters for harness play, no source has it.
- `[DATA]` = read from the game's tables, scripts or exe (`tools/formats/game_data.py`).
- `[RD]` = verified in-game by a driver. When you verify or refute a fact, edit it in place and tag it.

## PC-version differences (vs Konami PS2 / PSP — don't import console facts blindly)
- PC = Falcom's original design (2003 JP PC) + XSEED retranslation + additions: **Catastrophe Mode**, **warp
  between monuments** (map warp), widescreen/hi-res, achievements, **Steam leaderboards** for Time Attack
  [STEAM][DE][EXE "View Leaderboards", "Boss Rush"].
- PS2 only: voice acting, Alma's Trials, Crevia, password cheats, 3D-model sprites [F815][GameFAQs trivia].
  PSP only: Sealed Cavern minigames [SNK]. Neither exists on PC → ignore those sections of [F815]/[SNK].
- [ABF] was first written against PSP, then fully revised for PC (version history XS2.0–2.2) — trust its PC names.
- The 2018 "gogfixes" build (our target) vs the 2015 launch build: gameplay differences unknown.
