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
- Two constraints at once in altered calls (a kind in EDX *and* a global): a copy of `perturb.Dict.sites` that returns only `S` lines of those sites (`S VA 4 r 2 8 1 0 12 e47 e48` = register EDX at the entry, `e` = that very value).

## Speed

- **Speed** (`leg-29`, alone on 1 of the farm's threads, headless, 24,257 frames): pure 1,330 frames a second (0.75 ms), hybrid 623 (1.6 ms). 63 % of the hybrid's time is the bench: `zero_dead` (`rh_scrub_gate`: the dead stack
  zeroed at each of ~310 gate calls a frame); without it ~0.6 ms. No port function stands out: `vec3_normalize` 1.8 %, `particle_step` 1.5 %, `zi_fast` 1.3 %, `cbox_ends_in` 0.8 %. How: `nix shell nixpkgs#perf -c perf record -p PID` on the
  farm, `perf script -F ip`, the addresses against `nm` of `build/rhost-ysf/rhost.exe`.
