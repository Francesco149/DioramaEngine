---
name: leg-05-ruins
start: end:leg-04b
steps:
  - Brillante upgraded at Leav (Explosion enabled): brillante_lv >= 2
  - Brillante's magic cast in the field: explosion_cast
  - the Ruins of Lost Time entered through the red gate: map == ruins_map
  - Ud-Meiyu beaten: udmeiyu_done
  - the Ericcil Sword owned: ericcil_lv >= 1
  - saved after Zemeth: saved_after_zemeth
forbid: []
---
**Campaign leg 5** (rd plan R9; owner policy: agents play the game, choices from the guides). Route =
`docs/game/walkthrough.md` §7–8 (Port Rimorge interlude → Rehdan → Mythos Path's red gate → Ruins of Lost Time → ⚔ #4
Ud-Meiyu → Zemeth Sanctum → Ericcil Sword), plus §9's Rimorge stop if the leg is still short. Start = leg 4's end: load
**slot No.13** (Port Rimorge Coast, Lv19, 824 G, 26 Emel, Livart Lv4, Brillante Lv1).

**First: Brillante → Lv2 at Leav** (leg 4's driver could not: headless rhost ran out of its DEV region at the confirm —
fixed on master 9e006fe; if it recurs, stop and report the exact rhost FATAL). Then Explosion (`C` with Brillante worn, full
gauge) in the field; Brillante's charge (hold Z) — confirm it in a strip.

Exercise on the way (unverified port code; `docs/game/exercise-checklist.md`): the interlude's side quest (Xaxon →
Thief's Glove) if cheap; Olha's Seed of Defense (use); **Magic Talisman** (buy if affordable) and every equipment slot change
with its preview; in the Ruins: **dash jump** (`mechanics.md` §1b: search for the timing), laser enemies knocking Adol
down, the **Heavy Belt**, **Galba Hand**, **Accessory Slot** + **Bloody Nail** (equip both: the 2nd accessory slot),
**poison** if anything inflicts it (cure with an item); Majunun's room is optional (a scripted death + Retry: take it only
if you have a fresh save there — it exercises the boss and a game over); **⚔ Ud-Meiyu** (`bosses.md` #4: lava arena);
Zemeth's statue scene, Ericcil, Geis; the **Rainbow Fragment** if reached. Grind sensibly (the guide: Lv24–25 in the laser
corridor), keep the movie lean.

Names: reuse vars.json (`brillante_lv`, `wsword`, `gauge` / `gfull`, `warp_cur`, `wing_alma`, save rows …); define
`explosion_cast` (the magic's GoXx / effect, or the gauge emptying with Brillante worn — validate in a strip), `ruins_map`,
`udmeiyu_done` (flag diff around the kill), `ericcil_lv` (sword index 2: `s32(0x579a54)` when owned? check), and
`saved_after_zemeth`. New rd commands since leg 4 (DRIVER.md): `rd map R names|exits|actors|dialog`, `rd walk R X Z`,
`tap --watch`, expressions with px/pz in pad() are fine now; `u32(..) == big` compares as float — use two u16 compares or
`& mask`. Searches are deterministic: change the cell or seed actions to escape a repeating failure; never put `V` in a
boss search's actions (it spent all heals in leg 4).

Split past ~60–80k frames at a save point (`leg-05a`, `leg-05b`, …).

Report: runs, frames, steps' frames, named state (address, meaning, validation), end stats / items / sword levels, looks,
guide corrections ([RD leg05] in `docs/game/`), tool gaps.
