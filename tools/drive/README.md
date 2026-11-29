# tools/drive — agents drive retail Ys VI (`rd`)

An agent authors verified traces on its own: it steps retail live, reads state by name, searches for inputs on
in-process savestates, looks at frames (real-device replays), and files the result as a scenario that retail and the
hybrid are then gated against. Human recordings (`rhost.py record`) cover what a player did; this covers what nobody
played. Plan: `docs/plans/rd-agent-play.md` (R6). Method = openrecet's (`/opt/src/openrecet/tools/drive/README.md`),
ported from OpenSummoners' `tools/drive/drive.py`. Agent card: **`DRIVER.md`**. Devices: `docs/findings/headless-devices.md`.

## What the target provides (measured 2026-11-18, binary 807908ebc565)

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
| `../job.py` (`tools/job`) | detached commands under a call budget: every rd command runs through it; past `RD_CALL_BUDGET` (240 s) a call returns `PENDING` (exit 75) and `rd wait JOB` continues — no agent turn blocks past its prompt cache's ~5 min |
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

- `win` (default): `ssh $RHOST_WIN` (rd's default `win-wifi`). Sessions start in session 0 through WMI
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
  frames after [rdfix2]). `--no-cam` = the old world-axis arrows.
- **`rd tap --until`** stops at `--max N` frames (default 3000 with `--until`; without `--until` only an explicit `--max`
  caps) and says so: `wscr` stays ≥ 1 on maps with an ambient script, and `--until "wscr == 0"` ran 10,400 frames twice
  in leg 12.
- **Automatic savestates** (`RD_AUTO_EVERY` 1000 frames, `RD_AUTO_KEEP` 12): at a command's end when the newest one is ≥ 1000
  frames back; a session replay re-takes them (with the checkpoints'). `rd eval --at` / `--at-frame` / `rd scan` restore the
  nearest held savestate at or before the frame — a checkpoint's, an automatic one, or the undo stack's (they were never
  used) — and replay from there; a restart of the run's own session only when none is near and the restart would give one.
  Measured [rdfix2, 137 at f30770, no checkpoint before]: `eval --at-frame 29900` 35.2 s → 0.9 s, `scan --from 30200
  --to 30260` 35.7 → 0.6 s; after `rd stop` the first look restarts (44.8 s, re-taking 12 automatic + the checkpoints'),
  the next ones 0.9 s (each was a 35 s boot replay before). Left: a search that re-anchors (`explore`: dirty > 12000 pages)
  drops every savestate (rh_snap_anchor frees them all) — the next look still restarts; see "Open" 6.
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
6. **Savestates across a re-anchor** (rd 2026-11-29): `rh_snap_anchor` frees every savestate (epoch+1), so after a search
   whose session dirtied > 12000 pages every checkpoint / automatic / undo savestate is gone and the next `eval --at` /
   `scan` restarts the session (~40 s for 30k frames). Fix in rh_snap.c: at a re-anchor, rebase the live savestates the
   way `mark_rebase` keeps the mark (pages whose slab equals the new base become "= base", the rest stay slabs; the
   snapshots' D lists merged into the new D), and keep the epoch — rd's ids would then survive a search.
