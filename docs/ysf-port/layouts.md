# Layouts and engine facts (structures, offsets, globals)

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- Structures split or shift by single bytes: `mipmap` is +0x45 of the config (Ys VI +0x44), `rview`'s lens half is a block of its own (`g_lens`), the pixel-shader
  cache and the fog's end left the device block (`RD_PS`, `RD_FOG_END`). `twin same` compares code with mapped addresses: it does not see this.
- A structure's offsets are proven as far as something has read them: `rview.planes` lay 4 bytes further on, the wind / water constants (`rvsc`) are swapped, `rscene.fade` was
  where Ys VI has it and the "lead" was a new layer-12 effect (the 3 x 5 grid, `grid_on` / `grid_fade`). Walk every global of a new function through its C member's address.
- **GoActor is `src/ysf/gplayer.h`** (Ys VI's names, only the fields a ported function has read; add yours, with a `YA(…)` assert). +8 from the hit volume on (`ghit_src`: hit
  +0x110, orbit +0x14c), +0x10 from `world` to the colour blend, the channel at +0x8b0 (Ys VI +0x870). A shared struct *beside* `gplayer` (`ghit_src`, `gobj`) has to move too: `mot_attack` wrote its orbit
  8 bytes low through the old one: every handler was clean, `mot_step` diverged.
- **The player's state is `src/ysf/pstate.h`** (Ys VI's names; `g_ps` = 0x5c42e4, the equipment; the base stats and what follows lie 0x1098 bytes further on, all in the game
  block 0x5c4118): `pstats` has max MP / MP at +8, so everything from STR on is 8 bytes later, an actor's too. An actor kind's record is 0x200 bytes (`gakind`), only the name checked.
- Sound: 64 slots at 0x5b6870 (as Ys VI), three streams. Pools: `gobj.c`'s table (24 pools at 0x58eb40, Ys VI's order).
- The pools lie as in Ys VI, 0x24 apart: Felghana's block = Ys VI's + 0x34e08 (GP_MESH 0x559ee8 → 0x58ecf0, the particles 0x58ed14, GP_XX 0x58ed80). `gcast.c` keeps
  the meshes' own pointer (`g_gcast_meshes`).
- Areas are address ranges, not files: `cast` holds the HUD's task, the frame rate and the lantern (`src/ysf/cast.c`, `gupdate.c`). A record's callback (*by pointer*) is hooked at its entry
  like any other function.
- The cursor object (0x5c2260), the channels, the fonts, the triangle lists lie as in Ys VI; the constants beside equal code do not: `pair.py` prints 0x416d60 without a word on
  its query's depth (-6, Ys VI -4) or the decal's rates (`P tables`: *BYTES DIFFER*). Peek at every constant a shared function reads.
- The twins' names of the three region managers are shifted: 0x41f4b0 makes the entries (0x5c410c), 0x41fdf0 the fog (0x5c40b8), 0x41df00 the cameras (0x5c4008).
- The attacker of a hit (`ghit_src`) is 8 bytes later from the volume on in Felghana, its STR at +0xE4 (`gplayer.stats`), not at `ghit_src.str`.
- The second projection's far plane is not in the lens block: 0x596104 (`g_zfar2`).
- **GoMesh is `ysf/mesh.h`**: the collision holders +0x10 (+0x420 / +0x434 / +0x448), +0x414 a flag byte Ys VI does not have (effects 0x79 / 0x7D / 0x7E at the model's nodes
  `f_00xx`, ground shadows), +0x418 added to the culling radius. A particle's hit fields (+0x110 .. +0x150) lie 8 bytes later, as everybody's.
- The scripts' arguments start at variable 0x200 (Ys VI 0x180). The matcher's `emotion_ctor` (0x4b2b70) is GoLocusSword's constructor: read the class number `gobase_init` gets.
- A particle definition below +0x20: Ys VI's +4 .. +0x11 lie 4 bytes further on, +0x12 / +0x13 6, from +0x14 on 8 (`gparticle.c` `DO`). `IMGTEX_ACTOR` is 424.
- `near` / `far` as names are macros of `windef.h`; `src/ysf/ini.h` hides `src/ini.h` from the files beside it (`"../ini.h"`).
- **An enemy's AI state is `gai` at +0x6AC of the actor** (0x18C bytes; Ys VI +0x670, 0x160): the same to `phase`, + 4 from `vec` on, + 0x24 from `mv`, + 0x28 from `at2`; the actor +0x30 .. +0x3C
  (`ysf/gplayer.h`; the wander +0x520). `twin none` in actai was `ai_aim`, `ai_sees`, `ai_chase`, `ai_step_ahead`, `ai_probe`, `ai_walk`, `ai_wander`: `gai.c`'s, nearly unchanged.
- An actor kind's record is 0x200 bytes: `kind << 9`, its live count +0x70, `actor_init`'s arguments +0x60 .. +0x6C.
- The interpreter's commands (`ysf/scrcmd.c`) find their actor by +0x168 (`who`); most of what is left of that area does the same with meshes (+0x25C, `ymesh_find`).
- GoMesh's turns a frame are +0x408 / +0x40C / +0x410 (x, y, z, degrees); the ray's t is +0x54, its ground kind +0xB1. `__CIcos` / `__CIsin`: retail's by address (`gactmove.c` `ci1`).
- **The actor's water height is +0x438**; +0x434 is the height it was placed at (Ys VI has none; a hovering enemy in states 0, 1 keeps to it). A field named after a single reader is a guess: correct the header, then every user of the name (`gai.c`): shadow of the new module alone was clean, the hybrid was not.
- The interpreter (`ysf/script.c`, 0x4b63c0): funcids 40 .. 279 are Ys VI's numbers, many bodies are not; 280 .. 301 are new. Two script areas, two files: `scrcmd` (actors), `scrcmd2`
  (locks, meshes, bosses, windows, pictures). `P rows` prints its frame depth right (`8:0x413c`) though it says `NOT BALANCED`; one site (0x4b7c19) is 4 short: the callee pops.
- **GoWndDialog (`rdialog`) and GoWndDemo (`gwnddemo`) have Ys VI's layout to the byte.** What differs is the code: the mouse row is always fitted with mode 2, a changed selection plays
  sound 3, the title's picks are six difficulties (`ysf/skybox.c`). `dialog_pick_label` (0x4c1970) is Ys VI's 0x49a0a0; `g_gload.label` = 0x5948a8.
- `random_f()` is `random_scaled(1.0f)` here; `g_view->yaw` is 0x5b6324, a block of its own (`g_ypl.view_yaw`), the quads' skew 0x5b6328.
- The game block (0x5c4118, 0x1c28 bytes) through one bound pointer: offsets, not addresses (`ysf/ysave.c` `GI(off)`): `P check` takes 0x5c.... in code for an address of Ys VI.
- The map change and load are `ysf/ysave.c` `ygload` / `ymap_load`, shadowed whole (405 calls). An inlined `4 * bb_h / 3` block with 640.0 is `rs_fit_x` (mode 2 centred,
  3 stretched right), its `1.0 !=` test `rs_aspect_x(0)`.
- `g_imgtex` lies one image further on for the flare (38, Ys VI 37): `IMGTEX_FLARE` in `rgoxx.h`; the fan's puffs 29.
