# Felghana: the enemies' updates by state (.data 0x591350, 85 entries)

The table: [`ysf-enemy-states.tsv`](ysf-enemy-states.tsv), written by `tools/port/enemystates.py table` (its docstring: the inputs). To read one state's
difference as instructions: `tools/cap python3 tools/port/enemystates.py show STATE` (to the screen only).

- **60 of the 85 are state 3's update (0x43d4e0, 282 bytes) byte for byte but for the AI they call** (17, 33, 75: the AI takes the actor in ECX, not on the stack).
  The template and most of the 22 with extras are one C function, `yenemy_update` (`src/ysf/enemy.c`), a row per state. 0 / 1 are the player's and a townsperson's, 2 a bare `ret`.
- `extra` = what the update has beside the template, in the body's order; `?` = nobody has read it.
- `record`: the AI's first call copies the walk (`mv` = record + 0x90) and the hover (`hv` = record + 0xB0) of the enemies' record N (`*0x5945fc`, 0x108 bytes). N is
  kind - 14, **but not in states 45 (2), 56 (6), 84 (75)**: they walk by another kind's record. Many take `mv` alone and leave `hv` at 0.
- `kinds`: whose record (`*0x594750`, castinfo) names the state (kind = state + 11 for 3 .. 71). Two more ways: `actor_init` gives kind 0x7b state 84; 0x46e1f0 (state 70's AI) sets
  70 on what it spawns. `maps`: the `.sct` placements; none = a script or another AI spawns it (`yactor_child`).
- `ran` / `ran_ai`: the scenarios (01 = leg-01) whose run entered the update / the AI (`rhost.py coverage`, 2026-12-23; 17 and 18 from the playing agent's tree).
- `states`, `events`: the literals the AI writes to `ai.state`, `ai.unk_690`; `motions`, `sounds`: the literal ids it asks for (`?`: computed, or the compiler merged two calls);
  `effects`: its effect sites (`fx_spawn` inlined: the pool, the constructor, the place, the set-up); `unported`: its callees without a row; `constants`: the floats it reads.
- `ran` empty but ported (states 23 .. 38, 41, 45 .. 47, 49, 50, 52, 53): proven by probe plays (`tools/port/probe.py`: leg-02's and game-over's monsters given these updates, hybrid = pure, and altered calls), not by
  a play that meets them.
- An AI with 0x41fbb0 (`gentry_at`) three times starts with one block, `keep_out` in `src/ysf/enemy.c`: past its first call, a step into a map exit is taken back, x or z alone
  where that is enough; then `ai.floor` (+0x798, only here) = the place.
- Reading an AI: `tools/cap python3 tools/port/symdis.py VA` = its body as statements (registers, stack slots and the x87 stack followed), a fifth of the listing.
