---
name: leg-NN-place
start: save:DIGEST
steps:
  - the first goal in state terms: name_defined_shared >= 1
  - saved at the leg's end: saved_legNN
forbid: []
---
**Campaign leg NN** (rd plan R9; owner policy: agents play the game, choices from the guides). Start = leg NN−1's end save
`DIGEST` (`rd new legNN --from save:DIGEST`): load **slot No.XX** with `rd load-slot legNN XX` (place, level, HP, swords, gold, Emel, gear, heals,
key items). Route = `docs/game/walkthrough.md` §… (read every `[RD …]` note in walkthrough.md, mechanics.md and
bosses.md first).

1. **§…:** the route step, what it gives, the state it sets.
2. …

Exercise on the way when cheap (`docs/game/exercise-checklist.md`): …

Rooms: **`rd map legNN`** before each new room (the walk map: heights relative to Adol's floor, walls, pits, exits with
their next map and where they land (`+` = inside this map), chests, hostiles `M` / allies `A` / NPCs `N`; `--radius 15`
to zoom, `--png` for a picture to Read; platforms where the live GoMeshes are; `--level Y` when Adol is airborne or for
one ledge of a side-view shaft, which `rd map` names — take a picture there) — plan waypoints on it instead of writing
your own .YCO parser; `rd walk` follows the camera's yaw, says STALLED (where, how far short) when blocked (`--sidestep`
tries nudging round), `near` when something solid stands at the target, NOT UNDER CONTROL in a scene / menu, stops
before a drop on the way (`--off-ledge` walks off), and stops at a map change; `pad(X - px, pz - Z)` / `toward(X - px)`
in `{…}` masks are camera-relative too. Drops: `rd map legNN drops`, `rd collect legNN` (nearest first). **Saves:
`rd save-slot legNN N`** at the monument (refuses an occupied slot without `--overwrite`; verifies the write). Text: `rd text legNN` (speaker,
line, dialog rows), `--watch "speaker(),text()"`, `rd ram legNN str VA --text [--at-frame F]`. Searches with `--apply` /
`--apply-best` shorten their path (re-checked; `--no-shorten` to skip, `--shorten-time S`). Names: `rd ram define … --shared --note "meaning, address, how validated [RD legNN]"` for every name
the steps use (a note on an existing name: `rd ram legNN define NAME --note TEXT`). `rd tap --until` stops at 3000
frames (`--max N`) or the `--n` taps (40; it says which): `wscr` stays ≥ 1 on maps with an ambient script; `--until` takes
the string functions too (`"'Received' in dialog()"`). Pool loops in expressions: `count / any / total / first / last /
nearest(POOL, COND)` with `o` = each object (`count(0, s32(o+0x164) == 44 and f32(o+0xd8) > 0)`); a name expands at every
use (598 tokens per program). Searches: `-j 1`;
`--hold 40` for fights and map changes when the avoid tests HP; `--time-limit` includes the path shortening; "found: false"
names a firing avoid; **`--settle 20–40` for jumps, ledges and fights near
edges** (cells / scores / goals judged after the landing or knockback; put the fall itself in `--avoid`, e.g.
`py < LEVEL`, since a pit fall outlasts any short settle); `--min-score` with `--apply-best`; keep a time-rising score
quantised (a raw rising score freezes the search at "1 cells"); add `map not in (…)` to an avoid when the score is in one
map's coordinates. **No call blocks past ~2.5 min** (`RD_CALL_BUDGET` 150 s: `rd wait JOB` on `PENDING`; never end your
turn to wait; single searches ≲120 s). Split (`legNNb`, `rd new legNNb --from save:<digest>`) at a save point past ~50k
frames.

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels / save
slot and end-save digest, looks, guide corrections (`[RD legNN]` in `docs/game/`), tool gaps.
