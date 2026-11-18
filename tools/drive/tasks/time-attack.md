---
name: time-attack
start: end:boss-1
ini: game.GameClearFlag=1
steps:
  - the title is up, Time Attack offered: map == 1 and tscreen == 0 and clearflag >= 1
  - a time-attack fight started: tscreen == 6 and map == 39 and ta_row == 1 and bosshp > 0 and hp > 0
  - back on the title's list, the time recorded: map == 1 and tscreen == 2 and ta_record_n1 > 0
forbid:
  - game over: hp < 1
---
**CRAFTED START** (probe ta1, 2026-11-18: the title offers Time Attack only after a game clear — `0x499cb0` asks `0x42e760`:
ini `GameClearFlag` (`0x578c0e`, written at the ending, 1..3) or a Steam / Galaxy achievement, both absent under rhost). This run
starts from boss-1's end profile with `GameClearFlag=1` in its ini (`rd new R --from end:boss-1 --ini game.GameClearFlag=1`); the
filed trace carries the `{"ini": …}` line. Which bosses the list unlocks then is part of the finding.

**Probe: the title's Time Attack menu and one time-attack fight** (FRONT "Human queue": the time-attack recording; it
unblocks GoWndZzz's update `0x4a0ad0` — the title's time-attack menu, a compile-only draft waits — and the time attack's
start `0x4a0a20`, never run by the corpus). Start from boss-1's end profile (the first boss beaten: `docs/game/
side-content.md` says a boss unlocks in Time Attack once beaten in the story — confirm or correct it).

At the title open **Time Attack** (`docs/game/mechanics.md` §title: the menu entries; the cursor sits on Load Game when a
save exists), move the cursor through a few stages (Up / Down), back out once (X = cancel), re-enter, start the first
unlocked boss, fight a few seconds (Z attacks), then win the fight to get back to the list (ta2: a boss fight blocks the pause menu — `boss_on` 0x579c5c — no quit).

There is no screen text and no headless picture: find the title's cursor / window state (`rd ram R mark` → move the cursor
→ `rd ram R diff`; retail .data is 0x557000..0x5e8978) and name it (`rd ram R define`), and `rd look` at the key moments
(the Time Attack list, the fight, the title again). The task's step predicates are coarse: tighten them with the state
you name and report the tightened version.

Report: run, frames, each screen with its frame, the named state (address, meaning, how validated), which bosses the list
offers and which are unlocked, guide corrections, tool gaps.
