# tools/drive — agents drive retail Ys VI (`rd`)

> Checked 2026-12-23: every subcommand, flag and file named here exists (`--help` of each); no session was driven; open: the measured table.

An agent authors verified traces on its own: it steps retail live, reads state by name, searches for inputs on
in-process savestates, looks at frames (real-device replays), and files the result as a scenario that retail and the
hybrid are then gated against. Human recordings (`rhost.py record`) cover what a player did; this covers what nobody
played. Policy for a campaign: `docs/plans/rd-agent-play.md`. Method = openrecet's (`/opt/src/openrecet/tools/drive/README.md`),
ported from OpenSummoners' `tools/drive/drive.py`. Agent card: **`DRIVER.md`**. Devices: `docs/findings/headless-devices.md`.

## What the target provides (measured 2026-11-18, binary 807908ebc565, before the farm; wine on maximus is no longer used)

| level | rhost | Windows (`win-wifi`, session 0) | wine (maximus) |
|---|---|---|---|
| session start | `rhost --headless --serve 0` (WMI-started / xvfb-run) | 3.1 s fresh; 4.6 s to f2000 of a scenario; 5.2–5.6 s replaying 2302–2602 frames | 4.3 s fresh |
| L1 step (`play`) | frames on demand, memory, predicates | field ~850–1000 frames/s; title boot ~1150; title idle ~6000 | title boot ~1180; idle ~4500 |
| L2 snapshot | `rh_snap.c` at the Present boundary | `ck load` 2–14 ms round trip (ssh forward) | ~10 ms |
| search | `explore` in the process | ~1300 ticks/s (title), ~730 (field, 190 cells / 20 s) | ~1100 (title); `-j 2` 2080 aggregate |
| verify | fresh session replay (= live hash) | +3.5–7 s | +4.5–7 s |
| pictures | real-device replay with `--shot-at` (queue runner) | ~10 s for 2.2k frames + queue wait | — (Windows only) |
| plain replay | `rhost.py` batch (verify `--real` / `--batch`) | 650–1950 fps + queue wait (minutes when the corpus runs) | ~270–1380 fps |

Headless renders nothing and there is no screen text: state is numbers, pictures are real-device replays. Input is
DirectInput key LEVELS, a 32-bit mask (`KEYS` here = `KEYMAP` in `tools/rhost/rh_serve.c`).

## Pieces

| file | what |
|---|---|
| `drive.py` (`./rd`) | the stateless CLI: runs, movies, sessions, expressions, search, pictures, check / verify, filing |
| `DRIVER.md` | the one-page card a driving agent reads |
| `../job.py` (`tools/job`) | detached commands under a call budget: every rd command runs through it; past `RD_CALL_BUDGET` (110 s) a call returns `PENDING` (exit 75) and `rd wait JOB` continues — no agent turn blocks past its prompt cache's ~5 min |
| `vars.json` | named Ys VI state shared by all runs (`unvalidated` = read from the port's headers, not yet confirmed) |
| `walkmap.py` | `rd map R` (floor): the room's collision geometry read from the game's archives → an ASCII walk map + PNG |
| `../rhost/rh_serve.c` `rh_snap.c` `rh_dev.c` | the command server, savestates, headless devices |
| `../../docs/game/` | how the game plays, the route, bosses, side content, the exercise checklist |

State on disk: `$DIORAMA_EPHE/drive/runs/<run>/` — `movie.jsonl` (an rhost trace), `meta.json` (start, host, pinned
binary, checkpoints, undo), `vars.json`, `session.json` (the live process: a cache), `view/*.png`. Binaries:
`$DIORAMA_EPHE/drive/bin/<sha12>/rhost.exe` (a run is pinned to the build it was created with — `RD_BIN=current` moves it;
another session rebuilding `build/rhost` never pulls the file from under a running process), staged on the box as
`C:\de-rhost\bin\<sha12>\de-rhost.exe`. Session dirs: `C:\de-rhost\runs\drive\<tag>-<pid>-<ms>` (Windows) or
`$DIORAMA_EPHE/drive/sessions/` (wine). A session ends after 30 idle minutes; the next command replays the movie.
End saves: `tests/scenarios/_saves/<digest>/` (gitignored).

## Hosts (`RD_HOST`, fixed per run at `rd new`)

- `farm` (default): wine on ampere, headless, the reference machine's glyphs: same state hashes as Windows (`tools/rhost/README.md` §Target farm).
- `win` (only when asked for: `RD_HOST=win` or `RHOST_TARGET=win`): `ssh $RHOST_WIN` (rd's default `win-wifi`). Sessions start in session 0 through WMI
  `Win32_Process.Create` (outside sshd's job; headless needs no desktop), admitted by `Global\de-rhost-admit` +
  `queue\procs.txt` (cap, default 12 de-rhost processes) + ≥ 1.5 GB free RAM + ≤ `RD_WIN_MAX_SESSIONS` (8) rd sessions;
  refused under 20 GB free on C: (`DISK LOW`, exit 5). The port is forwarded by `ssh -L`; the forward lives exactly as long
  as the process. `rd stop` kills by PID after checking the command line names the session dir. Plain replays
  (`verify --real/--batch`, `look`) go through rhost.py's queue runner (interactive session), pinned to the run's binary.
- `wine`: local, `WINEPREFIX=$DIORAMA_EPHE/prefix WINEDEBUG=-all`, `xvfb-run -n <free number>` (rhost still makes a
  window). Exploration only: wine's D3DX / glyph rasterizer differ, so the state hashes differ from Windows at the same
  frame (seen: f963 sem 1179f78f… wine vs 240785e2… Windows); `verify` replays on the run's own host.

## A run, end to end

```sh
./rd new t1 --from field-menus@2000             # replay a scenario's first 2000 frames into a live session
./rd play t1 "R*60" --watch "px,pz" --every 20
./rd ck t1 save here ; ./rd undo t1
./rd search t1 --goal "map != 22" --time-limit 30 --apply
./rd look t1                                    # a real-device replay → PNG; Read it
./rd verify t1 [--real]                         # fresh replay = the session (+ real device: frame / RNG index)
./rd file t1 my-probe                           # tests/scenarios/my-probe/trace.jsonl; then rhost.py corpus --only '^my-probe$' --bless
```

## Differences from the sibling (OpenSummoners)

- Keys: Ys VI's table (arrows, ZXCV, Space, LShift, S/D, 1-3, Esc, Enter, …); letters `UDLRZXCV` combine; no ESC-post ops.
- Start saves are FALCOM\ys6_win trees (ini + `ys6_NN.nacci`); a movie's start is a trace `savefile` ref (`@fresh`,
  `@scenario:NAME`, or a path) — filing writes it as is, so `end:` chains re-derive through `rhost.py ensure_profile`.
  Scenario ini overrides travel in the movie as an `{"ini": …}` header line.
- `verify` = a fresh SESSION replay (same serve path), not a plain rhost batch: see "Open" (boundary offset).
- **Walk map** (`rd map R [floor] [--radius U] [--step S] [--center X,Z] [--png [PATH]]`, `walkmap.py`): the room's model
  as retail picks it (`walkmap.room_files`): the map record's directory (+4, `s_46\s_4699\`) → the map load 0x43fac0 starts
  the script `<dir><last>.xso` → its funcid 40 (0x43ecd0) loads `<dir><name>.sob` → each record a GoMesh (0x48f1c0), record
  0 = the room's model (its name at GoMesh +0x20C: `rd map` prints it and checks it against the live GoMesh pool's first
  object) → the collision names in three 80-byte header slots (file offsets 124 / 204 / 284 = model +188 / +268 / +348 →
  GoMesh parts +0x438 / +0x424 / +0x410 via 0x48f1c0 → 0x4eb2c0 → 0x4eb110, relative to the model's directory) → the
  first slot's `__S.YCO` (28-byte header, 96-byte triangles: 3 vertices, the normal) + every other `.SOB` object's own
  `__S` set at its position / Y rotation / scale (platforms, the floating pillar). `python3 tools/drive/walkmap.py --check`
  runs the rule over all 236 records: the 218 game rooms (8..225) and the debug ones all load `<last>.sob` whose record 0
  is `<dir><last>.ymo`, except debug room 229 `s_battle1` (s_5599's model) [rdfix2, 2026-11-29: the leg-12 report "map
  137 drew the jail" was 137's own layout — stairs N up to a cage gate, as `rd look` f27798 shows; live GoMesh = s_4699]. Read straight from the
  archives on maximus (`$DIORAMA_GAME/release`, docs/formats/archive.md: cipher, overlay merge, `.Z` = 8-byte header +
  zlib); nothing is extracted. One char per cell: the floor nearest Adol's own floor level (the highest floor under him at
  or below his feet; feet = `py − 1.075` [RD wm1]) as its height difference (`.` ±0.5, `1-9 ^` up, `a-i v` down), `#` a
  steep triangle rising > 0.8 above that floor, ` ` no floor. Overlays from live state: `@` Adol, `=` exit boxes (the
  entries table, kill zones left out; each legend line names where it lands: the entry's record +0x48 = x y z, +0x54 yaw,
  +0x5C a label — the gvisit.spawn the next map places Adol at), `+` where an exit that stays in this map lands, `$` chests
  (`box_*` .SOB objects), `S` save objects, actors by what retail treats them as now: `A` = players[1..2] (0x578a84 /
  0x578a88, the companions: Olha kind 82 + kind 83 after Lanaluna), else by the collision volume's flags (+0xA0): `M` when
  they share a bit with 0x38 (the mask the player's hits test, ghit.c hit_start side 0 — gactnew.c spawns enemies 0x88,
  NPCs 0x84, Adol 0x81; scripts switch them, sa_solid), `N` bit 4, `?` the rest. NOT the kind record's side (+0x6C): the
  hostile Romun soldiers' kind says NPC (vol 0x88), Olha's says enemy (vol 0x84). Row labels are exact cell centres (the
  window snaps to the step; an unsnapped one printed "82 80 80 78"). The PNG colours absolute height.
  Limits: `__W` / `__C` sets are not drawn (meaning unconfirmed); .SOB objects at their file position (a moved / hidden
  GoMesh is not tracked live); chests show opened or not; water and damage floors are not distinguished; the walkable
  slope limit is a guess (|normal.y| ≥ 0.35).
- **`rd search --settle N`**: client-side over the server's unchanged `explore` — every action gets a `.*N` tail (cells and
  scores are settled states), the goal arrival goes through the hold tail (`hold=N hacts=0:1` = N idle frames, goal and
  avoid judged; an explicit `--hold` keeps its own), and with `--score` the best cell is re-run N more idle frames with
  `--avoid` (fires → WARNING, `--apply-best` refuses). Measured [RD wm1, map 64, NE pad]: `-px` with `--settle 0` → best
  cell mid-air over the pit (map 65 ~10 frames later); `--settle 90` → its best cell still falling past the tail (caught
  by the check, not applied); `--settle 30` + `py < -4.5` in `--avoid` → goal `px < 5` reached standing, 1274 frames.
  A server-side settle (score judged after N idle frames without lengthening the actions) would be cheaper: open below.
- No bunker, no standalone, no `zones`/`text`/`accept`/`port`, no API-billed agent; `look`/`strip` are real-device
  replays (headless has no pixels). `rd map R names|exits|actors|dialog` reads Ys VI's tables (the map records 0x578bfc,
  the entries 0x57980c with their landing records, the actor / dialog pools 0x559d38); `rd walk R X Z` steers through the
  arrows **in the camera's frame**: the game moves along the input's screen angle minus the view yaw (0x5da660; gplstate.c
  pl_state: vx = cos, vz = sin of `ang − g_view->yaw`), so the goal vector is turned by +yaw and `pad()` picks the arrows,
  re-read every frame (the fleet's S rooms: yaw π/4; walking to a waypoint there: stuck at the first wall before, 28
  frames after [rdfix2]). `--no-cam` = the old world-axis arrows. Stalls, `--sidestep`, map changes: below [rdfix3].
- **Steering expressions follow the camera** [rdfix3]: `pad(dx, dy)` / `toward(dx[, dead])` take a WORLD vector (dx = +x,
  dy = −z: `pad(X - px, pz - Z)` heads for (X, Z)) and turn it by the view yaw 0x5da660, re-read on every evaluation, as
  `rd walk` does (screen right = dx·cos + dy·sin, down = dy·cos − dx·sin); `toward` = `pad(dx·cos, −dx·sin)` outside
  ±dead. `cam=0` (`pad(dx, dy, cam=0)`, `toward(dx, dead, cam=0)`) = the old screen-axis forms. Measured [rdfix3, leg12
  f16422, map 133, yaw π/4, 16 frames from (−28.9, −36.2)]: toward +x: old pad (+1.94, −0.96), new (+2.34, 0.00); toward
  −x: old (−1.02, +1.39), new (−1.60, 0.00); `toward(−25 − px)`: (+2.34, 0.00). Map 35 (leg 13's report "pad walks
  backwards there"): yaw 0 at every leg-13 frame there (scan f40800–41800) and pad walks the right way from the entrance;
  leg 13's run-local `pk` = actor live[2] was not the Pikkard in 35 — the steering followed another actor.
- **`rd walk` stalls are reported** [rdfix3]: stepped 10 frames per round trip; no 0.1 of progress for `--stall N` (30)
  frames = STALLED with the end point and how far short (it used to run all `--n` frames pushing into the obstacle and
  end with a bare "not there"). `--sidestep`: from a savestate, nudge perpendicular both ways (12, 24, 36, 48 frames, each
  + 40 frames toward the goal), keep the side that ends nearer, up to 4 times. A map change ends the walk (`--keep-map`:
  on). Measured, map 103 from the E entry (26.6, −8.2): to Emilio (−1.6, −0.1) plain → STALLED at (7.59, −3.86) after 260
  frames, 9.9 short (the plaza's ledge); `--sidestep` → 3 sidesteps, (−1.23, −1.06): 1.0 short (Emilio himself stands
  there); to (−0.9, 0.9) and (−5, 5) both arrive without one. Not a path finder (two of four test targets behind ledges
  stayed 2–8 short): opt-in.
- **Text** [rdfix3]: `rd text R` = the open talk window (GoWndText pool 21, rwndtext.h: +0x2B6 the marked-up text,
  +0x28C reveal >> 16 = glyphs shown, +0x290 their total) as the speaker and the lines, how much is revealed, plus the open
  GoWndDialog's rows (pool 18), all decoded the way the text layout reads them (rtext.c rt_layout 0x4df9c0 / rt_tag
  0x4df7b0): SJIS (cp932, 0x8140 = a space), `\n` lines, `<tag>` up to the next `>` draws nothing (`color rot scale stpos
  ldpos x y font count`), `<code:N>` draws glyph N, `<<` a '<', `<nocount>` … `<count>` glyphs are not counted (the
  speaker line: `<nocount><scale:.8><y:-4><color:…>Emilio<count>\n…`), `<ruby:..>` … `<endruby>` (furigana) shown in ( ).
  `rd ram R str VA [N]` reads to the NUL (cap N, default 4096; it was 128 bytes); `--text` decodes. `rd map R dialog`
  rows are decoded too.
- **`rd ram R read | dwords | str … --at CK | --at-frame F`** [rdfix3]: the reads at an earlier frame, the address
  expression evaluated THERE (a window pointer moves), through the same nearest-savestate path as `eval --at` (f2900 from
  an automatic savestate 0.1 s; f100 before any savestate: a side session, 3.1 s); the run stays at its head.
- **String columns in `--watch`** (play / tap / walk) [rdfix3]: `text()` the talk window's line, `speaker()`, `shown()`
  the part revealed so far, `dialog()` the dialog rows (`>` the cursor), `str(VA[, N])` a marked-up string at VA (an
  expression) — the client reads them between `run` chunks of `--every` frames (default 10 with a string column;
  numeric columns and events still every frame) and folds rows that repeat. `scan` stays numeric.
- **`rd load-slot R N`** [rdfix3]: load save No.N from the title, every step checked in state: the title dialog's cursor
  onto the row that says `Load` (rows decoded), Z pulses only while no menu is up (main2_state −1), wait for `loadlist`
  (GoWndMain2 pool 19 +0x170 = 21 at the title / 19 in game, the save list RM_SAVES 0x5b1bf8 state 1, the title dialog
  gone: the list ignores input until then — title f504 Z, a D on the tick to f518 ignored, f519 moved the cursor), page /
  row by single R / D presses until `loadslot` = N, the summary checked (rm_saveinfo 0x572e48 + 168·row: +0x74 status 1, +4
  level, +0x78 place; an empty slot stops there), Z → `loadconfirm` (the menu's state 22 and the 3-row confirm RM_PANEL3A
  0x5b2820 open on row 0), Z pulses on row 0 until the map loads (the confirm ignores input ~10 frames: Z on the tick to
  f596 ignored, f597 loaded; no state word found that marks it). Leg 13's "the slot's Z loaded" was two Zs: the slot's
  alone leaves the title at state 22 (1,200 frames seen). Measured: No.30 from f504 → map 40 at f614; a fresh
  `--from save:cec2c5012684` session: title at f464, No.40 empty (stopped), No.29 → map 95 at f698. Shared names:
  `main2_state saves_state loadlist loadslot loadslot_ok loadconfirm loadconfirm_row`.
- **Path shortening** [rdfix3]: `--apply` / `--apply-best` shorten the found path before playing it (`--no-shorten`: as
  found; `--shorten-time S`, default 30). From a savestate of the start, each change is kept only when the re-checked
  path still does what the found one did: the target (the goal; for --apply-best `score >= the best score found and map
  == its map`) turns true with --avoid clear, then the found hold tail (--hold / --settle; a score: --settle idle frames)
  runs avoid-free and the goal still holds; the path is cut at the arrival. Passes: (1) loops — the path's cells (the
  search's --cell) at its segment boundaries; from each boundary the latest later boundary in the same cell is cut
  (the two longest tried; trying any frame mid-action instead kept 4 of 34 against 8 of 39, the path 1036 → 971 against
  → 868); (2) segments without arrows dropped (Z combos, jumps, waits), then long arrows halved. Each trial replays only
  the suffix from a savestate of the kept prefix. Measured [rdfix3]: map 35 goal search 309 → 234 frames (47 re-checks,
  3.3 s); map 103 `--apply-best` 1132 → 892 (67 re-checks, 57 s, the whole pass) / 1132 → 890 in the default 30 s; 1036 →
  868 in 45 s. The applied path is the shortened one; `rd verify` replays it like any other.
- **Savestates survive a search** [rdfix3, rh_snap.c]: a re-anchor (explore when D > 12000 pages) rebases every live
  savestate to the new base (each keeps the pages where it differs from memory now: its own slabs, a shared copy of the
  old base's page, zeros, gone — applied after the D pass on restore) instead of freeing them; ids and the epoch stay, so
  checkpoints, automatic and undo savestates and the mark survive. Only when the rebase cannot get slabs (the pool full)
  are they freed (epoch+1, as before). The base copy lives in 16 MB chunks, and the slab chunks are released whenever no
  savestate holds one. Cause of leg 13's f33752 "anchor failed" (and leg 9b's): the base was ONE block of tracked + 32
  MB, re-allocated when the tracked size outgrew it; with the slab pool's 60 chunks (960 MB, never released) in the 32-bit
  address space no 306 MB block was left — `rh_snap_anchor` returned −1 with every page unprotected and no base, so every
  later `snap` / search failed until `rd stop`. Reproduced [rdfix3, binary 8e6efc105d78]: a session from leg13@33752 with
  56 automatic savestates from f152 (base 121 MB) + 40 more snaps (pool full, 956 MB) → `anchor`: "cannot allocate the 274
  MB base copy", then `snap` → err anchor failed. Fixed binary c493984aad61, the same steps: 95 savestates could not be
  rebased (pool full) → freed, 60 chunks released, anchored 274 MB in chunks, `snap` ok. Rebase measured: 15 savestates
  kept by an `anchor` at D 15992 (slabs 34039 → 30088); `ck load B` / `ck load A` after it: full hashes equal to the ones
  at their saves; automatic savestates f23752 / f24752 restored after it: semantic hashes equal to fresh replays; 19
  savestates rebased at D 15514 in 115 ms (incl. the 288 MB base copy); after a search, `eval --at-frame 30000` restored an
  automatic savestate in 0.3 s (a 40 s restart before). rd, for binaries before it: an "anchor failed" reply to a snap or
  a search restarts the session once (a replay) and retries.
- **A search never fills the process's 32-bit address space** (2026-12-23, rh_snap.c `VA_RESERVE`): a savestate costs its new slabs + ~0.6 MB
  of C heap (page table, host blocks, stacks), and slab chunks were never given back; at the end `rh_snap_take` copied the host blocks into a
  NULL `malloc` (`exception c0000005 at eip 7ba7a414 (write 0)`, both games). Now a savestate that would leave less than 256 MB is refused
  (= pool full: cells are evicted), a search's empty chunks go back at its end, and any other failed host allocation ends in a `FATAL host: no
  memory …` with the numbers. `stats` (server): `va_free`, `va_largest`, `heap`, `refused`.
- **What a search found outlives it:** the server writes its best path to `search_best.txt` in the session's run dir as it goes (every goal
  path at once, a better score at most once a second); `rd` keeps a search's best path in the run's `search-best.txt`. A session that ends during
  a search prints the `rd play R "$(cat …/search-best.txt)"` that plays it.
- **`rd tap --until`** stops at `--max N` frames (default 3000 with `--until`; without `--until` only an explicit `--max`
  caps) and says so: `wscr` stays ≥ 1 on maps with an ambient script, and `--until "wscr == 0"` ran 10,400 frames twice
  in leg 12.
- **Automatic savestates** (`RD_AUTO_EVERY` 1000 frames, `RD_AUTO_KEEP` 12): at a command's end when the newest one is ≥ 1000
  frames back; a session replay re-takes them (with the checkpoints'). `rd eval --at` / `--at-frame` / `rd scan` restore the
  nearest held savestate at or before the frame — a checkpoint's, an automatic one, or the undo stack's (they were never
  used) — and replay from there; a restart of the run's own session only when none is near and the restart would give one.
  Measured [rdfix2, 137 at f30770, no checkpoint before]: `eval --at-frame 29900` 35.2 s → 0.9 s, `scan --from 30200
  --to 30260` 35.7 → 0.6 s; after `rd stop` the first look restarts (44.8 s, re-taking 12 automatic + the checkpoints'),
  the next ones 0.9 s (each was a 35 s boot replay before). A search's re-anchor no longer drops them (binaries since
  rdfix3: "Savestates survive a search").
- `rd ram R define NAME --note TEXT` (no `--addr` / `--expr`) adds a note to an existing name where it lives (shared names
  in `vars.json`); `--status` / `--event` the same; a redefinition without `--note` keeps the old one. `rd ram R list`
  prints a long expression's note on its own line.
- Expressions compile to plain double arithmetic: `vm_eval` runs under 0x027F (53 bits). Each run probes its binary once
  (`meta.json` `vm64`: `0x30002fa0 + 0` must come back exact); only a binary that fails it gets the old 16-bit-halves
  `+` / `-` (`Vars._exact_add`, 3× tokens per operand — the cause of the 598-token overflows drivers hit).
- `ram mark` is pinned on the server (`mark ID`): a search's re-anchor rebases it (rh_snap.c: pages where it differs
  from the new base are copied out), so `ram diff` still works after a search — diffable, no longer restorable. Measured
  (2026-11-19, rdfix): mark f2053 → 30 frames → 1 / 3 forced anchors → diff = the no-anchor diff (71,852 dwords, sorted
  identical). Binaries without `mark` fall back to the old behaviour (the mark is dropped at a re-anchor).

- **Fixes from legs 14–18 [rdfix4]** (sessions `rdfix1..4` from saves f8f4d65547bf No.36, c76d2ea74c15 No.34 / 35):
  - **`rd save-slot R N [--overwrite] [--no-save] [--keep-open]`**: at a monument (an `S` within `--reach` 3), turn to it
    (2 frames of `pad`), Z pulses until the list is up (`main2_state` 17, `saves_state` 1; a text / dialog window
    opening instead stops it), page / row by single R / D presses until `loadslot` = N, the summary read: empty → Z
    writes; occupied → **refused** unless `--overwrite`, which answers `Overwrite this save file?` (RM_PANEL3B
    0x5b2b90: +0 state 1, +4 row, opens on 1 = No; main2_state 18) with L pulses until row 0, then Z. Verified: the
    row's summary changed (its time string comes from the virtual clock: `12:00:14` → `12:00:15`), the page's other 7
    rows unchanged, the cursor still on N, `ys6_<N−1>.nacci` on disk in the session's profile; then X closes the list.
    Measured (rdfix2, 58 Ruins Entrance): No.40 empty → WROTE at f818–865; again → refused (`OCCUPIED`, nothing
    written); `--overwrite` → `Overwrite?` → Yes at f905, 12:00:14 → 12:00:15; No.39 → 2412-byte file; No.09 (another
    page) refused; 4.7 units from the monument → refused. Names `save_ow`, `save_ow_row`.
  - **`rd map R drops [--all]`** / **`rd collect R`**: the floor drops = GoXx pool 16 objects of sub 1 (+0x12) with
    bit 4 in +0x181 (xx_pickups 0x4a87a0: 690 frames to live), +0x178 the item id (names 0x57dc08 + 184·id: 68..72
    = 1 / 5 / 30 / 150 / 800 Emel), +0x50 the position; sub-1 objects without bit 4 are a death's blood / debris
    (xx_pickups_rgb 0x4a8850; ids 220..224 in Ruins 60) — `--all` lists them. `rd collect` walks (rd walk's checks) to
    the nearest pickup, re-reads, repeats (`--max 20`, `--radius 30`, `--ids 68,69,70,71,72`); a pickup still there
    after its walk is skipped. Measured: Ruins 60 f2102, a kind-24 kill → `5 Emel` at 1.8 → collected in 14 frames,
    Emel 10351 → 10356.
  - **Pool builtins in expressions**: `count(POOL, COND)`, `any(POOL, COND)`, `total(POOL, EXPR[, COND])`,
    `first(POOL, COND)`, `last(POOL, COND)`, `nearest(POOL, COND)` with `o` = each live object (POOL = a pool index:
    0 actors, 12 GoMesh, 16 GoXx, …; `n=16` slots — nearest 8 — `newest=1` the newest n). first / last / nearest
    min / max the SLOT ADDRESS (a sentinel 0xFFFFF000 / 0 reads 0) and read it once, so no object expression repeats;
    nearest packs floor(16·d)·2³² + the address into one double. `bombs_left` / `foes_hp` are now
    `count(0, s32(o+0x164) == 44 and f32(o+0xd8) > 0)` / `total(0, max(f32(o+0xd8), 0), s32(o+0x164) != 13)` (427 /
    443 tokens; equal values in a VM model over a pool with a stale slot past n). eval / --watch split count / total
    per slot over programs. **The real cost was `pad()`**: its 8-way pick used each argument 6 times (pad(X − px,
    pz − Z) = 211 tokens; `pad(f32(gsura+0x50) − px, pz − f32(gsura+0x58))` = 751): it is now one
    `atan2(dy, dx) − yaw` → octant → a packed table (68 / 130 tokens; 0 mismatches against the old pick over 6,000
    random vectors / yaws, cam 0 and 1; toward() and rd walk's mask likewise). `1 if C else 0` compiles to C. An
    over-long program now names its biggest names. The 598 limit itself and inline names are the server's: Open 7.
  - **Consistency**: `rd play --max N` (the spec cut, said); `--until` takes the string functions of `--watch`
    (`'Seed' in dialog()`, `speaker() == 'Olha'`, `lower()`, `len()`): a top-level `or`'s numeric operands stay on
    the server (every frame), the string part is checked every `--every` (10) frames; `rd eval` prints strings
    (`str(VA)`, `text()`, `dialog()`, also `--at`). `rd tap` says what stopped it: the `--n` taps ("STOPPED at the --n
    cap: 40 taps (the default)"), the `--max` frames, or the `--avoid` (it always stopped the server's run — old code
    printed only `(avoid)` in the status line: the old drive.py's tap stopped at f1460 / f1461 on two avoids; now a line);
    any play warns when `--avoid` already holds at its start (it stops after one frame).
  - **`rd search` diagnostics**: `--avoid ended P of I expansions`; with ≤ 2 cells each action is replayed once from
    the start and the avoid named (`--avoid fires inside EVERY first action from here (11 of 11)`, or on a goal frame);
    with more cells and pruning, a ≤ 5 s probe for `goal and avoid` (found → "the avoid holds ON the goal: loosen it
    there"). `--time-limit` is the whole call: the search gets it minus min(--shorten-time, a quarter), the shortening
    what is left (≥ that reserve), refine capped at a fifth of the search's share — but the server keeps refining while
    each better path comes within refine (Open 8): measured 20 s limit → 20.8 s (search 20.5 + shortening 0.3), was
    27.9 s. `--apply-best` with nothing above the start: "applied NOTHING".
  - **`rd look --at A,B`** prints each picture's full-size path (`f1005: …/look_f001005.png`) and the sheet's
    (`look-sheet-f1005-f2102-<ts>.png`, as many columns as pictures). Leg 17/18's sheets were written (leg17b
    `look-1795977057.png`); only the one printed line was the 3/8-size sheet.
  - **`rd map exits`** shows each box's y range (64's fall box `y −14.95…−7.95` was read from raw dwords in leg 18).
  - **`rd map`**: `--level Y` draws relative to floor Y; mid-air Adol is said ("in the air: … above the floor under
    him"). **Live GoMeshes**: pool 12's objects (+0x20C the model, +0x160 the world matrix, +0x2BC collides) place the
    .SOB records (each record takes the next live GoMesh of its model) — drawn by the live matrix, left out when its
    collision is off (53: the four `s_blue` switches after the crystals), moved ones listed (a table lowered: file y11
    → live y0, its floor 12 → 1 at (0, 22) in a model test), script-made ones added (`--file-pos`: the old file
    places). **Side-view shafts** by geometry, not the camera: `walkmap.stacked` = the share of floor cells with 3+
    ledges > 3 apart — 54 / 55: 0.77, 53 / Ruins 59 / 60 / 58 / 56: 0.00 (camera dir y: 54 −0.34, 196 −0.31, Ruins
    59 −0.28 — no threshold) → "SIDE VIEW / a SHAFT … take a picture, --level Y", with the room's floor heights.
  - **`rd walk`**: not under control = the busy counters 0x5a1d38 / 0x5a1d3c (player_live 0x452550 drops input while
    their sum is non-zero; name `pl_locked`) or a menu open (`main2_state` ≠ −1: the arrows would move its cursor) →
    "NOT UNDER CONTROL", nothing walked; a stall while locked → the same, not STALLED (196's Seed chest: 0x5a1d3c = 1 from the
    Z through the `Obtained` popup). A stall within 1 unit of the target = `near` (something solid there), no sidesteps
    (196 monument: 0.91 short → near). **Ledges**: the line to the target is sampled every 0.25 over the room's floors
    (live meshes included) from Adol's floor: where it drops away (> 0.6 down, or no floor) the walk ends 0.4 before it
    and says why (the target's floors; "a GAP — jump it" when the target is at his height beyond); rises > 1.2 are
    walls (left to the stall check), drops inside an exit box are ways out. Measured, Ruins 60 corridor gap (z 14.4):
    walk (0, 20) from (0.6, 4.5) → stops (0.44, 13.31); before, it "arrived" at (0.29, 19.54) falling (py −5.76).
    `--off-ledge` = the old walk.
  - **Wing map cursor**: retail's own. 0x5b1a94 = g_rm_menu + 0xFCE4 = the map panel's (RM_FLAGS + 0x1F24) cursor in
    .bss: zero at process start; the panel's reset 0x410cd0 saves and restores it (0x4112e9 / 0x4113b8), only the
    update 0x411910 moves it (0x4120aa / 0x4120bd / 0x41211b); nothing loads it from a save. So every launch opens the
    Wing map on 0 Rehdan and later openings keep the last place — a fresh rd session is a fresh launch.
- ~~rd tap --avoid ignored~~: not reproduced (the server always stopped on it); the missing message was the gap.

## Open (rhost changes requested; tools/rhost is another session's)

1. ~~rh_serve.c VM precision~~ — done: `vm_eval` saves the CW, runs under 0x027F, restores it; rd probes it per binary
   (see above) and drops `Vars._exact_add` where it holds.
2. **Boundary offset serve ↔ plain replay.** A serving session's frame F is the state AFTER `on_present`'s tail
   (`g_frame++`, `rh_thread_frame()`: the sound fiber's step); a plain `--frames F-1` run finishes (hash, dump, RESULT)
   at the TOP of `on_present`, before that step. Measured: the only differing dword at f963 is `0x5dd598` (the sound
   thread's clock, +17 ms); with sound playing more will differ. Fix (opt-in, so expected.json stays valid): an rhost flag
   `--finish-late` that skips the early `if (g_frame >= O.frames) finish("frames")` and instead checks
   `if (g_frame >= O.frames) finish("frames")` at the END of `on_present` (g_frame already incremented) (after `rh_thread_frame()`), so `--frames F
   --finish-late` = the session at frame F (RESULT frame = F). `rd verify --batch` would then gate the plain replay too.
3. **RESULT lacks the serve `rng` fold** (`rng32`: MT index ⊕ state word): `--real` compares `frame` + `mt` only. Add
   `rng=%08x` (rng32 moved to a shared place) to the RESULT line.
4. **Screen text**: `text` answers n=0 (the text layout `0x4dfcd0` is where strings would be captured).
5. **Settle in `explore`** (optional): `settle=N` — record a cell / score / goal arrival after N idle frames from a savestate
   of the action's end, without the action itself carrying the tail (rd's `--settle` lengthens every action instead, and
   the chained actions of one expansion each wait N frames).
6. ~~Savestates across a re-anchor~~ — done [rdfix3]: rh_snap.c rebases them (above, "Savestates survive a search").
7. **VM variables / longer programs** [rdfix4]: the VM has no dup / store, so a name expands inline at every use and
   a program is cut at 598 tokens (the command line's 600). Either `st K` / `ld K` (8 registers per evaluation: a
   pool loop's `o`, a name used twice) or `progx ID TOKENS…` (append to a program: no line limit) would let pool
   loops over 32+ slots and steering at pool objects fit one stop condition.
8. **`explore` time cap** [rdfix4]: `t=` bounds the search only until its first goal; after that each better path
   buys `refine` more milliseconds without limit. A hard `tmax=` (total) would make `--time-limit` exact.
