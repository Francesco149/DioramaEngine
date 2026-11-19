---
name: leg-02-mythos
start: end:boss-1
steps:
  - in the field after the boss, the Livart Sword owned and worn: player != 0 and livart_lv >= 1 and s32(0x579c48) == 0
  - the Seed of Vitality used and the Wooden Bracelet worn: maxhp >= 93 and s32(0x579a10) == 28
  - Mythos Path entered: map == mythos_map
  - the Geis duel fought (won or lost, the story moves on): geis_done and boss_on == 0
  - the leg saved with ≥5 Emel, past Mythos Path: emel >= 5 and saved_after_geis and map in (99, 100)
forbid: []
---
**Campaign leg 2** (rd plan R9, owner policy 2026-11-18: agents play the game; choices from the guides). Route =
`docs/game/walkthrough.md` §3 (Rehdan Village → Mythos Path → ⚔ #2 Geis → out to the Coastal Road). Start = boss-1's end
profile: load **slot 7** at the title (boss-1's save, right after Demi-Galba).

Play it as a sensible player would, and exercise on the way (each one is unverified port code — `docs/FRONT.md`
"never run" / `docs/game/exercise-checklist.md`):
- the scenes after the boss; the Chief's house → **Livart Sword**; **Seed of Vitality** (use it from the Inventory tab);
  Isha's **Wooden Bracelet** → equip it (accessory slot: the stat preview with an accessory — not in the corpus);
- **sword switch** (`s` / `d` / `1` `2`) in the field and mid-combo once both swords are held; Livart's combo;
- grind toward **Lv7** in Mythos Path (down-thrust on the bugs, up-thrust on fliers: `mechanics.md` §1b); pick up drops;
- ready a heal item (Item slot) and **use one with V** in a fight;
- **⚔ Geis** (`bosses.md` #2): fight it for real; losing is allowed by the story. If a game over happens anywhere,
  take **Retry** once (where it restarts is a finding);
- collect **≥5 Emel** before leaving (Leav's first upgrade, next leg); save at a monument / the camp menu (a new slot,
  e.g. 8), then `rd endsave`.

Names to define (`rd ram R define`, from `src/pstats.h`: the player block 0x5799d0; `sword[i].level` at
+0x58 + 16·i + 0xC, the worn sword id +0x278, item counts +0xF8 + 4·id): `livart_lv` (which sword index is Livart: find
it), `mythos_map` (the map record index; `map` = `s32(0x579930)`), `geis_done` (a story flag or the boss's state: find
it with `ram mark/diff` around the duel), `saved_after_geis` (a save write: the slot's summary 0x572e48 or the file).
Validate `gold exp level emel` (marked unvalidated in vars.json) against what the game shows (`rd look` a status screen).
Tighten the predicates above with what you found and report them.

Legs are kept ≤ ~60k frames where possible: if the leg grows past ~80k frames, file what you have at a save point as
`leg-02a` and continue from it.

Report: run, frames, each step's frame, named state (address, meaning, validation), levels / Emel / gold at the end,
what each `rd look` showed, guide corrections (tag `[RD]` in `docs/game/` — say which lines), tool gaps.
