# Driver card: a verified Ys VI trace with `rd`

For a coding agent with a shell (a Claude Code session or subagent). You turn a task — ordered state predicates, or
"reach / exercise X" — into an input movie that a fresh game process replays to the same state. Your turns are the cost:
work in big strides, one `play`, `tap` or `search` per sub-goal, not one per key.

`rd` = `/opt/src/DioramaEngine/rd` (run it from the repo root). Retail runs headless (no window, no pixels): state is
numbers. **Pictures cost a real-device replay** on the Windows queue (`rd look` / `rd strip`: ~10 s + queue wait) — look
at the moments that matter, not every step. Text is read from memory: `rd text R` = the open talk window (speaker,
lines, how much is revealed) and the dialog's rows, decoded from the game's markup; `--watch "text(),dialog()"` follows it.

## The loop

1. **Read the task and what it points to** (`docs/game/` for how the game plays and the route; findings, IDA names via
   `python3 tools/ida/show.py`). Say in state terms what each step means before touching the controls.
2. **Create your run:** `rd new <run> --from <start>` (the task's `start:`). Never write into another run.
3. **Know the room first:** `rd map <run>` = a top-down walk map of this room from its collision file (heights relative to
   Adol's floor, walls, pits, exits with their next map, chests, enemies, NPCs; `--png` for a picture to Read). Plan the
   route on it, then walk / search waypoint by waypoint.
4. **Per sub-goal: act, then read state.** `rd play` / `rd tap` with `--until EXPR` stop on the frame the predicate turns
   true. For walking / jumping / timing, **search instead of steering**: `rd search <run> --goal EXPR --avoid EXPR --apply`.
5. **When something does not happen, find out why before repeating it:** `rd status`, `rd eval`, `rd ram mark` → act →
   `rd ram diff`, `rd look`. Never run the same failing thing twice.
6. **Checkpoint before anything you might redo:** `rd ck <run> save NAME`; `load NAME` returns in ~2–14 ms. A load is a
   step back in time: the movie is cut there (`rd rewind --to F --yes` too: it lists what it would drop and refuses
   without `--yes`). **To only look at an earlier state, never cut:** `rd eval R EXPR --at CK | --at-frame F`,
   `rd scan R --from F --to T --watch ..` read it and leave the run where it is. `rd undo` reverts the last state-changing command (8 deep). Checkpoints
   outlive the session: a replayed session re-takes the savestates of the last 16 (`RD_CK_RETAKE`) on its way to the
   head, plus an automatic one every 1000 frames (the last 12; also taken as you play). `rd eval --at` / `--at-frame` /
   `rd scan` restore the nearest one at or before the frame (~1 s); they survive searches; only after the session ended
   does the first look restart it (~40 s for 30k frames).
7. **Finish:** `rd check <run> TASK.md` PASS (if there is a task file), `rd verify <run>` MATCH, and you have LOOKED at the
   moment the trace is about (`rd look`). Then report: run name, frames, each step's frame, state you named, game facts
   you learned, what the tool lacked.

One command at a time per run (a run is locked while a command works).

**No call blocks longer than 4 minutes** (your prompt cache lives ~5: a longer wait makes your next turn re-read
everything uncached). Every rd command runs detached; past `RD_CALL_BUDGET` (110 s) it prints
`⏳ PENDING: job ID … rd wait ID` and exits 75 while the command keeps going. Then call `rd wait ID` (same cap) — never
`sleep`, never re-run the command, never put a shell timeout under 300 s on an rd call. Never run rd with Bash's
`run_in_background` and never end your turn to wait for something: a subagent that stops is idle until woken, cache gone. A run that is busy says which job
holds it. For any other long command (rhost.py, make): `tools/job run -- CMD…` / `tools/job wait ID`. Prefer several
short searches (`--time-limit 60–180`, `--apply-best`) over one long one.

## Commands

`rd fight R [--radius U] [--magic] [--boss] [--dy H]`: rollouts of small policies; a foe above gets jump attacks, a segment without
damage walks a planned way to a foe (drops, jumps; exits avoided), leaving the room is refused. `--dy`: height a foe still counts within (4).
`tools/drive/beam.py R -j 6` (Felghana): a boss as a beam search on several sessions, for fights the rollouts lose (Galbalan); see its docstring.
`--target 77,76`: those actor kinds first (a boss's weak part). `--hover` (Felghana, Ventus worn): charge C, jump onto the foe, let go above it.

```
rd new R --from fresh | SCENARIO[@F] | RUN[:CK|@F] | end:SCENARIO | save:DIGEST   [--force]
rd play R "SPEC" [--until EXPR] [--avoid EXPR] [--watch EXPR,EXPR] [--every N] [--rows N] [--max N]
rd tap R "ent" [--n 40] [--gap 8] [--until EXPR] [--avoid EXPR] [--max N] [--watch EXPR,..]   # (KEY .*gap) x n:
                                                 # advance dialogue, step a menu; it says what stopped it: --until,
                                                 # --avoid, the --n taps, or the --max frames (default 3000 with --until)
rd walk R X Z [--n 600] [--tol 0.5] [--until EXPR]        # steer the player to (px, pz) = (X, Z) with the arrows, turned
                                                 # into the camera's frame (rotated rooms work); --no-cam: world axes;
              [--stall 30] [--sidestep] [--keep-map] [--off-ledge]  # STALLED (+ where, how far short) after 30 frames
                                                 # without progress; --sidestep: perpendicular nudges (both sides tried,
                                                 # the nearer kept); within 1 unit = "near" (something solid there);
                                                 # a map change ends the walk; a scene / menu = NOT UNDER CONTROL (nothing
                                                 # walked); a drop on the way (ledge, pit, gap) = it stops before it
rd load-slot R N [--no-load]                     # from the title: load save No.N (cursor, list, slot, confirm checked)
rd save-slot R N [--overwrite] [--no-save]       # at a monument: save to No.N — an OCCUPIED slot is refused unless
                                                 # --overwrite (answers "Overwrite?" Yes, checked); verified (summary, file)
rd collect R [--max N] [--radius U] [--ids I,J]  # walk over the floor drops (Emel crystals, items), nearest first
rd text R [--raw]                                # the talk window: speaker + line (decoded), revealed glyphs; dialog rows
rd status R [--hash]   rd eval R EXPR [EXPR..] [--at CHECKPOINT | --at-frame F]
rd scan R --from F [--to T] --watch "EXPR,EXPR.." [--every N] [--changes] [--where EXPR]
rd ram R list | read VA [NBYTES] | dwords VA [N] | str VA [N] [--text] | define NAME --addr HEX --type s32 | --expr "..." [--status] [--event] [--shared] [--note TEXT]
rd ram R read | dwords | str VA .. --at CK | --at-frame F   # the same reads at an earlier frame (VA evaluated there)
                                                 # str: to the NUL (≤ 4096 B); --text: speaker / lines, tags dropped
rd ram R define NAME --note TEXT                 # a note on an existing name (kept where it lives; shown by `ram list`)
                                                 # VA: hex or any expression: `rd ram R str "u32(0x578bfc) + 232*22 + 0x54"`
rd ram R mark ; (act, search) ; rd ram R diff [--lo VA --hi VA] [--save NAME] [--minus NAME] [--show N] [--max N]
rd map R [--radius U] [--step S] [--center X,Z] [--level Y] [--png [PATH]]   # the WALK MAP: top-down ASCII of this
                                                 # room (+ a PNG); platforms / switches where the live GoMeshes are now;
                                                 # --level Y: heights relative to floor Y (Adol in the air, a shaft's ledge)
rd map R names [--lo I --hi J] | exits [--all] | actors | dialog | drops [--all]   # map records' names, this map's exits
                                                 # (next map, x / y / z boxes, where each lands: `*` = in this map), the
                                                 # live actors (kind, pos, hp, class: ally / hostile / npc as retail
                                                 # treats them now), the open dialog's rows, the floor drops (id, name, pos)
rd ck R save NAME | load NAME | list | drop NAME          rd undo R        rd rewind R --to F --yes
rd search R --goal EXPR [--avoid EXPR] [--cell "(a, b)"] [--actions SPEC ..] [--time-limit S] [--apply] [-j N]
            [--score EXPR [--apply-best [--min-score X]] [--greed G]] [--hold N [--hold-actions SPEC ..]] [--settle N]
            [--no-shorten] [--shorten-time 30]   # --apply / --apply-best first SHORTEN the path (loops, stray Z / X /
                                                 # waits cut, each cut re-checked: goal / score, avoid, hold still hold)
rd go R exit N --plan                                                       # the planned way as waypoints x,z,floor; walks nothing
rd look R [--at F,F]        rd strip R --from F --to F [--every N]      # PNGs (real device) → Read them (each frame's
                                                 # full-size path printed, + a sheet of several)
rd wait JOB                                                                # the rest of a PENDING command
rd check R TASK.md        rd verify R [--real] [--batch]        rd lint TASK.md --on RUN
rd endsave R        rd file R NAME        rd stop R        rd ls
```

**Input spec:** tokens separated by spaces. One-letter keys combine: `U D L R` arrows, `Z` (Attack/OK), `X`
(Jump/Cancel), `C` (sword special), `V` (use item) — `RZ` = Right+Z, `UR` = up-right. Named keys (join with `+`): `sp`
(Space: camp menu), `sh` (LShift: walk), `s` / `d` (previous / next sword), `1 2 3` (sword direct), `esc` (menu), `ent`,
`bk`, `q w e a`, `f1`..`f4`, `tab`, `grv`, `alt`, `rctl`, `nent`, `lctl`. `.` = nothing. Repeat `*N`, group `( … )xN`:
`ent .*8 (D .*5)x3 Z*2 .*30`. A press is an edge: release (`.`) between two presses of the same key. Lowercase `d`
is the sword key, uppercase `D` is Down.

**Inputs that read state:** `{EXPR}*N` holds the mask EXPR evaluates to, re-read before every frame. In EXPR, key letters
are masks (`Z`, `RZ`), `key("ent", "sh")` any key, `pad(dx, dy)` = the 8-way arrows that move the player along the WORLD
vector (dx = +px, dy = −pz) and `toward(dx[, dead])` = the arrows along +px (nothing within ±dead) — both turned into
the camera's frame (view yaw 0x5da660, read every frame, as `rd walk`): head for (X, Z) with `{pad(X - px, pz - Z)}*40`,
walk toward px = 10 with `{toward(10 - px, 0.2)}*120`. `cam=0` (`pad(dx, dy, cam=0)`) = the old screen axes (R = +dx,
D = +dy whatever the camera does).

**Strings in `--until` and `rd eval`** [rdfix4]: the same functions (+ `lower(s)`, `len(s)`, `'literals'`, `in`, `==`):
`rd tap R Z --gap 30 --until "'Seed' not in dialog()"`, `rd eval R "dialog()" "str(0x57dc08+184*72)"`. A string
--until is checked every `--every` (10) frames; the numeric operands of a top-level `or` stay exact (every frame).

**String columns in `--watch`** (play / tap / walk): `text()` the talk window's line, `speaker()`, `shown()` (revealed so
far), `dialog()` the dialog rows (`>` = cursor), `str(VA[, N])` any marked-up string — read every `--every` frames
(default 10), repeated rows folded: `rd tap R Z --gap 20 --watch "speaker(),text()"` reads a whole conversation.

**Expressions** (goals, `--until`, `--watch`, `eval`, task steps): Python syntax over named state (`rd ram R list`),
`frame`, `rng` (the server's RNG fold), raw reads `u8(va) s8 u16 s16 u32 s32 f32 f64` (nestable:
`f32(u32(0x578a80) + 0x50)`), arithmetic, comparisons, `and or not`, `x in (1, 2)`, `a if c else b`,
`min max abs int sqrt sin cos atan2 hypot pow`, `sum(..)`, and **pool loops** [rdfix4]: `count(POOL, COND)`,
`any(POOL, COND)`, `total(POOL, EXPR[, COND])`, `first(POOL, COND)` / `last(..)` / `nearest(POOL, COND)` (→ the object's
address, 0 = none) with `o` = each live object — POOL 0 actors, 12 GoMesh, 16 GoXx; `n=16` slots (nearest: 8),
`newest=1`: `count(0, s32(o+0x164) == 44 and f32(o+0xd8) > 0)` = live bombs, `first(0, s32(o+0x164) == 81)` = Gaposasura. The state read is the one AFTER the frame ran; a session at
frame F has seen F Presents since boot. **Precision:** the server computes, parses and prints in doubles (53 bits: integers exact to 2^53, `eval` / `--watch` /
`scan` print them as exact integers;
memory reads of f32 are single-precision values — compare floats with tolerances). Constant subexpressions fold
(`0x559d38 + 21*0x24 + 8` is one number). A program holds at most 598 postfix tokens, and the VM has no variables: **a
name expands inline at every use** (`px` ≈ 9 tokens, a 16-slot pool loop ≈ 430). `pad(X - px, pz - Z)` ≈ 68, a pad at
a named object (`pad(f32(gsura+0x50) - px, pz - f32(gsura+0x58))`) ≈ 130 [rdfix4: they were 211 / 751]; an over-long
program names its biggest names. Keep a stop condition to one pool loop; eval / --watch split sums over programs.

`rd ram R define` writes the name into the run only; add `--shared` to put it in `tools/drive/vars.json` for every later run
(names a task file's steps use must be shared).

## Search: how to think

`rd search` keeps one savestate per **cell**, expands rarely-visited cells with random macro-actions until the **goal**
holds, then spends `--refine` seconds shortening the path.
- **Goal:** the step's predicate, or a stepping stone ("another map": `map != 22`).
- **Cell:** what counts as a different situation. Default `(map, px // 1, pz // 1, menu)` (~8 walking frames per cell).
  Put the mechanic's state in it — a menu cursor, an enemy's HP, a timer `frame // 20` when nothing moves.
- **Avoid:** every constraint that must survive (`hp < 30`, `map != 22`).
- **Actions:** short macro-actions. Default: 8-way walks `U*8 D*8 L*8 R*8 UL*8 UR*8 DL*8 DR*8`, attack `Z .*7`, jump
  `X*12`, wait `.*8`. Give what the sub-goal needs (dash jumps, combos: see `docs/game/mechanics.md` §1b).
- **Score (`--score EXPR`, higher = closer)** gives direction; `--apply-best` keeps the best cell's path when the goal is not
  reached in time — however poor: add `--min-score X` to keep it only when the best score reaches X. A best cell on another
  map than the start is flagged (WARNING): px / pz scores mean something else there. **Fights: `--hold N`** (an arrival counts only if it survives N more frames).
- **`--settle N`: judge states after the dust settles.** Every action gets a `.*N` tail (each cell and its score = the state N
  idle frames after that action's inputs end: landings, knockback slides, falls done), and a goal arrival counts only if
  the goal still holds N idle frames later with `--avoid` clear (the path includes those frames). With `--score`, the
  best cell is checked N more idle frames: `--avoid` firing there = a WARNING and `--apply-best` refuses. Use it for jumps
  over gaps, ledges, fights near edges. N must outlast the fall: a fall into a pit can take 90+ frames before the map
  changes — put the fall itself in `--avoid` (`py < LEVEL`) and keep N ~20–40. Costs ~(action + N) / action in search speed.
  [RD wm1, map 64] without it the best `-px` cell was mid-air over the pit (map 65 a few frames later); `--settle 30
  --avoid "... or py < -4.5"` crossed the whole Rainbow platform row standing.
- `-j N` = N independent searches (N sessions), the shortest path applied.
- **`--time-limit` is the whole call** [rdfix4]: with `--apply` / `--apply-best` the search gets it minus a reserve for the
  shortening (min(--shorten-time, a quarter)); once a goal is found each better path buys the (capped) refine, so a
  call can run a few seconds over. **"found: false" says why**: `--avoid ended P of I expansions`; with ≤ 2 cells each
  action is tried once and the avoid named ("fires inside EVERY first action", or "on the goal's frame"); with more,
  a short `goal and avoid` probe says when the avoid holds ON the goal (the avoid wins there: loosen it). `--apply-best`
  with nothing above the start says "applied NOTHING".

## Ys VI facts (this workbench) — from `docs/game/` (guides) unless tagged [RD]; confirm in state before relying on one

- Controls (default "Arrows/ZXCV" preset, the rhost profile's ini decides what is live): arrows move (8-way, diagonals =
  two arrows), `Z` attack / talk / examine / OK, `X` jump / cancel, `C` sword magic (full gauge), `V` use the readied item,
  `sp` camp menu, `sh` walk, `s`/`d` or `1 2 3` swords, `esc` menu. Enter / Backspace roles unknown.
- Moves: `Z Z Z` combo; `X` then `Z` while rising = up-thrust, while falling = down-thrust (needed vs shelled / ground
  foes); dash = tap toward facing, release, pause, then `Z` (dash attack) or `Z+X` same frame (dash jump: longest jump;
  search for the timing). [OWNER] Dash jumps are also the fast way to travel and to dodge while attacking: tap a
  direction, wait ~12–30 frames (200–500 ms), Z+X → a boosted jump that way (`mechanics.md` §1b); put dash-jump macros
  in `--actions` for long walks and fights.
- Boot [RD]: map 0 at boot, the title at ~frame 444 (`map == 1`); `Z` repeatedly at the title went to `map == 33`
  (new-game path) within ~70 frames. Logo / opening movies come first (they are frames, not skippable as far as known).
- Walk map glyphs [rdfix2]: `M` hostile, `A` ally (Olha / kind 83 after Lanaluna: an ally at 0 HP = game over), `N` NPC,
  `+` where an exit within this map lands (its legend line gives the point). The room drawn is the one retail loads
  (`rd map` prints the model and checks it against the live GoMesh).
- Named state (`tools/drive/vars.json`) [RD t1/t2]: `map` (record index: 22 = field-menus' area at frame 2000), `px pz`
  (R raises px ~0.123/frame walking, U raises pz), `py` (height, ~1.1 on flat ground), `hp maxhp` (60 at Lv1), `menu`
  (1 while the camp/main menu is open: `esc` toggles), `mt` (RNG index), `player` (the player's actor; 0 before a map).
  `gold exp level emel sceneflags` are read from the port's headers, consistent with the screen at 0 / Lv1 but not yet
  proven moving: confirm, report.
- Loading [rdfix3]: **`rd load-slot R N`** from the title (a `--from save:` run starts there): never hand-tap Z into
  the Load list — it ignores input until the title dialog is gone (~15 frames), then a Z picks the cursor's slot, and a
  good slot asks a confirm that ignores input ~10 frames (two Zs in all). State: `loadlist` (the list takes input),
  `loadslot` (No. under the cursor), `loadslot_ok`, `loadconfirm`, `main2_state` (21 title list, 22 its confirm, 19 the
  in-game Load).
- **Saving: `rd save-slot R N`** next to a monument (an `S` on the walk map within 3 units) [rdfix4]: never Z down the
  save list by hand — it opens on the last-used slot and Z writes at once on an empty one; an occupied one asks
  `Overwrite this save file?` (on No). save-slot reads the slot first, refuses an occupied one without `--overwrite`,
  checks the write (the summary's time / place / level, the file) and closes the list. `saved_legNN` names read the
  same summaries (0x572e48 + 168·row of the SHOWN page).
- Saving: the camp menu has `Save` / `Load`; monuments heal + save. Saves are `ys6_NN.nacci` (slot NN+1) in the run's
  `appdata\FALCOM\ys6_win`. `rd endsave R` files the run's tree (only once the game wrote a save of its own) →
  `rd new NEXT --from save:DIGEST`. `--from end:SCENARIO` starts from the tree a corpus scenario ends with.
- Menus may drop input right after opening: wait ~30 frames after anything opens (unverified for Ys VI; measure).
- **Wing of Alma map cursor** (`warp_cur` 0x5b1a94) [rdfix4, from the code]: retail starts it on 0 Rehdan at every
  launch (.bss; the panel's open 0x410cd0 keeps the last value, only its update moves it, no save holds it) — a fresh
  `--from save:` session is a fresh launch, so the first Wing opens on Rehdan; later ones keep the last place. Read
  `warp_cur` before pressing a direction.
- **Floor drops** (Emel crystals 68..72 = 1 / 5 / 30 / 150 / 800, items): `rd map R drops`, then `rd collect R`; they fade
  ~690 frames after the kill. **Not under control** (`pl_locked`: a scene's busy counters; or a menu): `rd walk` /
  `rd collect` say so and walk nothing — `rd play R ".*30" --until "not pl_locked"` / `rd tap`.
- **Side-view shafts** (Kishgal 46 / 54 / 55): `rd map` says "SIDE VIEW / a SHAFT" (ledges stacked) and lists the floor
  heights — take a picture; `rd map R --level Y` for one ledge. L / R move across the screen, U / D in depth there.
- `--from fresh` = a new install (no saves, the template ini).

## What not to do

- Do not read other runs' movies or `tests/scenarios/*/trace.jsonl` for the inputs of your task: the trace must be your
  own. Reading `docs/game/`, findings and the decompile is the point.
- Do not kill processes by name; `rd stop R` ends your session. Never touch `C:\orc-*` / `C:\oss-*` or other projects'
  runners and tasks.
- Do not commit; report instead. A run that was poked (`w`) is flagged POKED and cannot be filed.
- **`DISK LOW` (exit 5) = STOP**: report `BLOCKED: DISK LOW on the Windows box` first line, plus your run's state.
- Never put a timeout on, or kill, an ssh / scp / rd process talking to the Windows box (a dropped client orphans a
  spinning sshd there); let it finish.
- `RD_HOST=wine` runs are for exploration only (wine's D3DX / glyphs differ: different state hashes than Windows);
  file and verify Windows runs.
