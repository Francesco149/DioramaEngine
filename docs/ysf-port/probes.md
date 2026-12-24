# Probe plays, altered calls, single-function shadows, coverage, speed

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- Code behind an ini key no scenario sets: a scenario of your own (`tests/scenarios-ysf/tmp-NAME`, never committed) = another's `trace.jsonl` + a line
  `{"ini": {"game": {"KEY": "value"}}}`, its `expected.json` copied. A text file of the game serves as `TextFilter_Dictionary` (`xrelease/music/bgmdef.txt`: forward slashes; the
  value goes in quotes: `gini_get_str` 0x50bde0 drops the first character unseen, as in Ys VI; without quotes a letter is lost).
- **A state no scenario has is proven by a probe play** (`tools/port/probe.py`): a filed play + one `poke` a pair at frame 2, retail's table 0x591350 at the state its monsters run = the
  VA of the new state's update. `make leg-02 4=23 5=24`, `pb hybrid --only '^tmp-probe'`, `probe.py expect`, `pb perturb enemy --only '^tmp-probe'`, `probe.py rm`. Pure, hybrid and altered calls
  as for any play: 14 states in a build and 8 minutes, no wait for the campaign. The monsters keep their own sprite: a motion it lacks is refused as in retail, its marks come from the altered
  calls; what stays unreached there (`blocks not reached`) is read twice. Works for bosses' and any other function reached through a .data table; a hook at the entry sees the call.
- **A kind no map has, with its own sprite and motions** (`probe.py cast NAME BASE END OLD=NEW@FRAME .. FRAME:VA=V ..`): the record of a kind the map places is rewritten to the new kind's
  before the map loads, so its real `.ani` is there and the marks come in play; heap addresses are the same in every run, so an actor's HP, phase, place, the player's can be poked too (a dump:
  `farm.py scen NAME --ed ysf "--extra=--dump-at F,F" --fetch 'state_*.rhs'`, `rhs.py`). `game-over` (kinds 15, 16 from frame 720, their map loaded at 797, actors at 0x30003aa0 + 0x9c0 i) is short:
  the three of states 60 .. 62 met each of their ten attacks, their deaths and the last one's in 14 plays of 25 seconds together: `cast t game-over 5000 15=71@720 16=72@720 801:300045c0=62 801:300045c4=73 801:30004b0c=0`.
- **A probe's player dies at the first blow and the play stands still from there** (the camera, no AI's target): his HP is the actor's, 0x300030e0 + 0xd8 (game-over's map); 0x5c4380 alone does nothing. Poke
  it and his DEF (+ 0xe8) every 10 frames. A step no dice reach: poke `phase`, `phase_was`, `spr.id`, `spr.mark` (+0x6e4, +0x6e8, +0x928, +0x950) together, the place too. A poke's value is
  a signed decimal: a negative float as an unsigned one saturates to 0x7fffffff, a NaN place that runs on without a word.
- **Probe casts that end early in retail itself**: a motion the sprite lacks, poked into `spr.id` (E_FAIL, the game quits at the next frame); state 69 below half HP on game-over's map (it looks for ground near the player for
  ever: no Present); two of state 67 there (its spouts' effect 120 is NULL, 0x4f2a45): one is enough. A poke before the map load (797) into 0x5c5610 / 0x5c567c / 0x5c5648 is undone by it: poke at 801.
- **Shadow two functions, not a module**: `farm.py scen NAMES --ed ysf "--extra=--hook shadow:NAME@3,shadow:NAME2@3 --stall-wall 900000"`, then `DIVERGE` / `hook-result shadow` in each `rhost.log`: 100 s for eight plays; `pb shadow boss --every 1`
  compares boss 4's rocks too (0.8 M calls) and does not end. `tools/job stop` leaves the farm's processes running: end your own there by PID (`farm.py sh`).
- What the plays and probes together never enter: `farm.py scen .. --coverage FILE` takes any instruction's address, not only functions': every jump target of a big function in a file, `sort -u` over the runs.
- **A few functions at every call**: `farm.py scen PLAY --ed ysf "--extra=--hook shadow:F@1,shadow:G@1 --stall-wall 900000" --fetch rhost.log`, then `grep 'DIVERGE\|hook-result'` (20,000 calls of the seventh boss: 8
  minutes); `pb shadow boss --every 7` compares every boss of the play and takes an hour.
- **Three cheap nets before reading** (each needs `blocks.py map`): `tools/port/consts.py [RE]` = floats, immediates, strings, callees of never-entered blocks the compiled port has nowhere (`--off`: field offsets): 145
  lines for the whole game, most of them divisions and masks; `tools/port/twindiff.py [RE]` = where a shared C function differs from its Ys VI twin there. Every image index is another in Felghana: `g_imgtex[371]` was 427.
- **Pointers nobody sets**: `tools/port/ownnull.py` (`--args`, `--views`; 5 s, after `pb build`): a `g_x` member left `"own"` whose default is NULL and that ported code follows. 11 lines left, all explained
  (the platform's DLL table, a text file read as UTF-8, `mot_value`'s deliberate 0). It named the homing shot's crash (0x4e61f0: an enemy's shot that hits the player) at once; run it after every new row.
- **Who calls whom** (both games): `tools/port/callgraph.py [--ed dx9]` (`--build` first: every call of the C kept, on the farm, 2 min; then 25 s here): the exe's call graph against the port's own, from
  its objects and the host's binds. A ported function nobody calls; a caller that calls the other game's twin; a callee missing under the C, or too many. It names 0x408c70 twice on the tree before 3463399 (F1 .. F12 dead:
  shadow and hybrid equal). Rules explain most lines, `callgraph_verdicts.tsv` the rest: a line it prints is new, look at both sides (`--of VA`). Not covered: how often or in which order a callee is called, a right callee
  on the wrong path, a call only a table or a gate's list can explain (class `table`).
- **Altered calls**: straight from the shell `RHOST_TARGET=farm DE_ED=ysf python3 tools/rhost/perturb.py --run PLAY --only VA,VA ..`: functions by coverage (which play calls the most that never had any; -j 1 each, three plays at once,
  2 .. 6 minutes a play). An entry with a relative jump or call in its first five bytes is hooked too since 2026-12-23 (~100 functions never were: `xx_pool_free`, `yen_ai64` ..); a `no_shadow` row with `--force NAME` (`yscript_run`, `dialog_update`).
- **A script command no play runs**: a script's code lies at the same heap address in every run: `--dump-at`, look for an instruction with as many operands (`0x02000000 | funcid << 12 | dwords`), poke the funcid:
  `probe.py cast s9 newgame-boot 7000 1500:20d9b9f4=34652164` turns `ysa_place` (130) into sub 9 (268) at frame 2961; + 4 is its first operand.
- **After new plays**: coverage of all plays with `blocks-ysf.in` (3 minutes, `-j 5`), `blocks.py map`, then per play `perturb.py --only` the functions it calls that still have bytes left: `--k 120 --states 7`, 2 .. 20 minutes
  a play; `--k 2500` on a boss's update adds next to nothing. `--force NAME` needs the VA in `--only` too. A play that dies long after the function in its last `B` line: an earlier altered call spoilt a host table
  (`rs_resolve_flush` with 0x7f lights): leave that one out, not the one named.
- Two constraints at once in altered calls (a kind in EDX *and* a global): a copy of `perturb.Dict.sites` that returns only `S` lines of those sites (`S VA 4 r 2 8 1 0 12 e47 e48` = register EDX at the entry, `e` = that very value).

## The developers' event menu, every row (2026-12-23 night)

`tools/drive/evmenu.py list|gen|run|rm` (the menu: `docs/findings/hidden-content.md`): a new game with flag 108 held, the cursor to the row, Z every 30 frames with a walk now and then, 9,000 frames after the pick
(the endings 45,000). **All 118 rows: hybrid = pure = standalone** (frame, mt, state, D3D stream; `evmenu.py run`, farm, 25 minutes with `-j 3`). Text and scenes only: a fight is not won by presses, so
what stands behind a boss is met through its own row, or by `--poke` (Galbalan: `20017f88=0`, the boss object's HP, pool 7). `--pause F-L --hold F:DIK:N --post F:close` for the walk a scene waits for.
Filed from it: `epilogue` (harbour, credits `im03a.dt`, the "Thank you for playing!" picture that waits for Z, title, close: `GameClearFlag=1`), `epilogue-cleared` (its files: Time Attack, **Inferno** offered
only now), `last-boss` (Galbalan's end, the island, Redmont; the eighth boss module 0x4b13a0 .. 0x4b2520 is this seal: no play had run it), `tower-gears`, `escort`, `boss-test-ligaty`.
The two rows that end in a game exit: the scene kills level-1 Adol (or ends), and the presses that follow pick Exit on the title.

| page | frames | rows (number name) |
|---|---|---|
| (top menu) | 10,000 .. 10,182 | 00 Play from the beginning; 12 *Event Skip; 13 *Return to title screen |
| 01 Prologue | 10,150 .. 10,192 | 00 Prologue; 01 Conversation On Road; 02 Elena Rescue (Before Fight); 03 Elena Rescue (After Fight) |
| 02 Main 1 - Tigray Quarry | 10,164 .. 10,468 | 00 Redmont - Entrance; 01 Redmont - Front of Inn; 02 Inn - Margo; 03 Castle - McGuire Intro; 04 Inn - Dogi Leaving; 05 Elena's Conversation; 06 Conversations in Church; 07 Town Square - Ricardo; 08 Quarry Entrance - Paul; 09-00 Quarry - Dewey > Before receipt of Storehouse Key; 09-01 Quarry - Dewey > Speaking with Edgar first; 09-02 Quarry - Dewey > After receiving bracelet; 09-03 Quarry - Dewey > After receiving bracelet (2); 10-00 Midboss - Dularn > Before Dularn battle; 10-01 Midboss - Dularn > After Dularn battle; 11 Quarry - Edgar; 12 Main Boss - Ellefale; 13 Quarry - Chester |
| 03 Main 2 - Illburns Ruins | 10,178 .. 10,346 | 00 At Mayor's House; 01 Consoling Elena; 02 Church - Nikolas; 03 Opening Ruins Gate; 04 Midboss - Chester; 05 After Chester Fight; 06 Illburns - Cliff; 07 Illburns - Below Cliff; 08 Acquiring Ventus Bracelet; 09 Midboss - Guilen; 10 Acquiring Brocia; 11 Main Boss - Gyalva; 12 Sibling Confrontation - Farewell |
| 04 Main 3 - Abandoned Mine | 10,192 .. 10,248 | 00 Assembly at mayor's house; 01 Receiving wing charm; 02 Opening abandoned mine; 03 Abandoned mine - Mission Tablet; 04 Main Boss - Istersiva |
| 05 Main 4 - Elderm Mountains | 2,175 .. 10,346 | 00 Mayor's house - Hear legend; 01 Midboss - Ligaty; 02 Speaking with Berhardt; 03 Dogi at the crevasse **(the game quits, pure too)**; 04 Main Boss - Gildias; 05 After Gildias battle; 06 Dogi the Wall-Crusher; 07 Afterward - Dogi's stabbing; 08 Truth of Genos Island incident; 09 Redmont - Under attack; 10 Elena's gone to the castle! |
| 06 Main 5 - Valestein Castle | 10,220 .. 10,524 | 00 Valestein Castle - Entrance; 01 Meeting with Nikolas; 02 Meeting with count's family; 03 Midboss - Death Faleon; 04 Midboss - Z. Z. Schultiger; 05 Hidden door in chapel; 06 Midboss - Zirduros; 07 Saving Elena from prison; 08 Clock tower entrance; 09-00 Midboss - Chester > Pre-battle event; 09-01 Midboss - Chester > Battle; 10-00 Garland's revelation > Pre-battle event; 10-01 Garland's revelation > Garland's entrance; 10-02 Garland's revelation > Battle |
| 07 Main 6 - Genos Island | 10,234 .. 46,388 | 00 Discussing final battle; 01 Chester's repentance; 02 Wharf - To Genos Island; 03 Arrival and Dogi's fainting; 04 Midboss - Dularn; 05-00 Main Boss - Garland > Pre-battle event; 05-01 Main Boss - Garland > Garland battle; 06 Seat of the Seal - Plate; 07 Seat of the Seal - Galbalan; 08 Last Boss - Galbalan; 09 After Galbalan fight; 10 Genos Island's destruction 1; 11 Genos Island's destruction 2 |
| 08 Epilogue | 46,248 .. 46,454 | 00 Parting with Elena; 01 Parting with a dear friend; 02 Elena's decision; 03 Elena and Dogi; 04-00 The true parting > Parting as-is; 04-01 The true parting > Elena's confession |
| 09 General Messaging | 10,262 .. 10,444 | 00 1: After start event; 01 2: Learning of events in quarry; 02 3: Going to the ruins; 03 a: Elena's discussion; 04 4: Going to abandoned mine; 05 b: Receiving wing charm; 06 5: After Istersiva battle; 07 c: Returning from mountains; 08 6: Going to castle; 09 7: Found Elena in dungeon; 10 8: Going to Genos Island; 11 d: Arrival; 12 e: Defeated Dularn; 13 9: Epilogue |
| 10 Escort Event | 10,276 .. 10,290 | 00 Christof escort mission; 01 Elena escort mission |
| 11 Boss Test | 10,290 .. 46,486 | 00 * Dularn 1; 01 * Ellefale; 02 * Chester 1; 03 * Guilen; 04 * Gyalva; 05 * Istersiva; 06 * Ligaty; 07 * Gildias; 08 * Death Faleon; 09 * Z. Z. Schultiger; 10 * Zirduros; 11 * Chester 2; 12 * Dularn 2; 13 * Garland 2; 14 * Galbalan |

## Long fights: every boss and monster room, every difficulty (2026-12-24)

`tools/drive/longfight.py probe|gen|run|rm` (docstring): a boss row of the developers' menu (Ys VI: Boss Balance, Enemy Balance), then a seeded random player
for 12,000 frames. Poked: the difficulty's dwords, Adol's HP every 30 frames (`*players0+d8`: the trace's pointer poke, `SCENARIOS.md`), a boss's HP to a lower
stage at a third and two thirds and 1 near the end. `--spots` (from `probe`'s dumps): Adol put beside each fighter in turn, near to far, in the air; seeds 3, 4
also leave one of Ligaty's harpies down. Monster rooms: the row's pending map change (`0x5c423c`, Ys VI `0x579934`) overwritten in the pick's frame.
Probe first: boss objects and `players[0]` sit elsewhere from row to row. **736 fights, all hybrid = pure (standalone every third): state hash, D3D stream. No port error.**

| game, round | fights | what | never entered after (Felghana, bytes) |
|---|---|---|---|
| Felghana, before | | filed plays | 322,869 |
| 1 | 228 | 15 bosses × Very Easy .. Inferno × 2 seeds; maps 233..240 × 6 | 230,389 |
| 2 | 134 | `--spots`: bosses × Normal, Nightmare, Inferno × 2; maps 233..240 and the test maps 10, 12, 13 with a weak and a strong Adol | 216,834 |
| 3 | 64 | rows 0, 3..7, 13, 14 × Hard, Inferno × 4 more seeds | 216,161 |
| Ys VI, 1 | 196 | 15 bosses × Normal, Hard, Nightmare, Catastrophe × 2; 11 Enemy Balance regions, maps 210..217 × 4 | (107 blocks new) |
| Ys VI, 2 | 114 | `--spots`: bosses × Hard, Nightmare × 2; regions and maps again | (134 in all) |

Without a boss HP stage (no one fighter to hold): Ys VI rows 0, 2, 5, 7. **Filed** (`long-*`): Felghana 5 bosses and 3 monster rooms (80 kB of the 107 kB),
Ys VI 2 bosses and 3 rooms (98 of the 134 blocks).

**Still waiting (Felghana), with what is known:**

| where | bytes | waits for |
|---|---|---|
| `yxx_proj_update` | ~18 kB | behaviours 4, 6, 10..23, 36, 37 (ranges of its jump table `0x500aa8`): no fight spawned them. The C's constant spawns pass 0..3, 5, 8, 9, 26, 29..39, the motions' data (`.ASO` 37) 0, 2, 7, 8, 25..27; a spawner of 10..21 was not found |
| `yscript_run` | 7.5 kB | commands no script of a fight has |
| `yboss7_update` | 4.1 kB | not attributed |
| `yen_ai81` | 3.9 kB | state 81 is on no map (`ysf-enemy-states.tsv`) |
| `ypl_status_add` | 1.7 kB | a hit with status bits: none of these hits had them, or the armour of that Adol blocked them |
| title, menus, shop, effects of later maps, motion VM | the rest | not fights |

## Speed

- **Speed** (`leg-29`, alone on 1 of the farm's threads, headless, 24,257 frames): pure 1,330 frames a second (0.75 ms), hybrid 623 (1.6 ms). 63 % of the hybrid's time is the bench: `zero_dead` (`rh_scrub_gate`: the dead stack
  zeroed at each of ~310 gate calls a frame); without it ~0.6 ms. No port function stands out: `vec3_normalize` 1.8 %, `particle_step` 1.5 %, `zi_fast` 1.3 %, `cbox_ends_in` 0.8 %. How: `nix shell nixpkgs#perf -c perf record -p PID` on the
  farm, `perf script -F ip`, the addresses against `nm` of `build/rhost-ysf/rhost.exe`.
