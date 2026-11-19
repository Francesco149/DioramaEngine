---
name: leg-04-granavallis
start: end:leg-03-rimorge
steps:
  - Canaan Plains crossed to the mountain: map == granavallis_map
  - the Wing of Alma owned: wing_alma >= 1
  - Zonplas fought and beaten: zonplas_done
  - the Brillante Sword owned and a sword switch seen: brillante_lv >= 1 and switched
  - saved after the boss: saved_after_zonplas
forbid: []
---
**Campaign leg 4** (rd plan R9; owner policy: agents play the game, choices from the guides). Route =
`docs/game/walkthrough.md` §5–6 (Canaan Plains → Grana-Vallis Mountain → ⚔ #3 Zonplas → Brillante Sword → Wing of Alma
back to Port Rimorge). Start = leg 3's end: load **slot No.09** (page 2 of the save list: `R` flips pages) at the title —
Lv8, 95 G, 1 Emel, Livart Lv2.

Play as a sensible player (the guides' levels: Lv11–12 + 47 Emel before the mountain, Livart → Lv4 at Leav, Round Shield +
Ring Mail when affordable; Lv16–20 on the mountain). Exercise on the way (unverified port code):
- Leav again (Livart Lv3 / Lv4: the upgrade result texts for Lv4 "element"); Rose: buy + equip armor / shield (equip
  preview of a new slot type);
- Canaan Plains' poison enemy → **poison** on Adol and its cure (an item or a monument); the Limewater Cave monument touched;
- the mountain: exploding stones, down-thrust on ground foes (save Ur), the 💎 **Accessory Slot** (use it), **Banded Mail**,
  **Rehdan Shield**, **Blue Tabula**, **Sylphen Boots** (equip);
- **Wing of Alma**: warp once to a monument and back (the warp map screen);
- **⚔ Zonplas** (`bosses.md` #3): eggs knocked off; win. Let one **game over** happen somewhere convenient before the boss
  (a save first) and take **Retry** — record where it puts Adol;
- **Brillante**: switch swords with `s` / `d` / `1` `2` in the field and mid-combo; Brillante's charge (hold Z); its magic once
  the gauge fills (after an upgrade);
- save in a new slot (e.g. 10), `rd endsave`.

Names to define and validate (`rd ram R define`, report them): `granavallis_map`, `wing_alma` (item count: the player
block 0x5799d0 + 0xF8 + 4·id; names at the item table 0x57dc08, 184-byte records), `zonplas_done` (a story flag: diff the
384 flags around the fight as leg 2 did for Geis), `brillante_lv` (sword index 1? `sword[i].level` at 0x5799d0 + 0x58 +
16·i + 0xC — check), `switched` (the worn sword `wsword` changed at least once: a flag you set by predicate, e.g. a scan
over the movie, or name the frame), `saved_after_zonplas`. Reuse vars.json names from legs 2–3 (wsword, acc0, ready_item,
up_state, gauge, savepage, …).

Lessons from legs 2–3: menus ignore input ~40 frames after opening and need keys held ≥3 frames; the camp menu has no Save
tab (save at monuments with Z); `R`/`L` flip save pages, overwrite asks with the cursor on No; `rd tap --until` on `wdlg`
may never stop during scenes (cap with `--n`); searches wander — steer through waypoints (`rd scan`) instead; keep wasted
frames out with `rd rewind`. Helper scripts from earlier drivers (map exits, actors, waypoints, map names, dialogs) are in
`/tmp/claude-1000/-opt-src-DioramaEngine/a4a83662-8907-4d1d-a04f-e83335f34bb1/scratchpad/` (exits.py actors.py wp.sh
mapnames.py dlg.sh ask.sh txt3.sh).

Legs are kept ≤ ~60k frames where possible: past ~80k file what you have at a save point as `leg-04a` and continue from it
as `leg-04b`.

Report: run, frames, steps' frames, named state (address, meaning, validation), end level / HP / gold / Emel / items /
sword levels, game over + Retry outcome, looks, guide corrections ([RD leg04] in `docs/game/`), tool gaps.
