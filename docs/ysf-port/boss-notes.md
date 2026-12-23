# Bosses: layout, what to poke, what is only read

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- **A boss, end to end** (`ysf/boss.h`): the head to +0x274 is one for bosses 1, 2, 4, 8 (3 and 7: another 0x10 of models before the controller; 5: + 4); the set-up, the end and
  most of the update are its pieces (`yboss_models`, `_volumes`, `_part`, `_mirror`, `_free`, `_script`, `_ease`, `_glow`, `_points`, `_debris` (its chance: 1 in 32, the second boss 1 in 50), `_face`, `_light`, `_seen`, `_queue`, `_reflect`): retail has
  them inlined in each. Own: the parts' tables, the AI, what a motion does at a frame, the draw. Which play: boss 1 `leg-03`, 2 `leg-15`, 3 `leg-19`, 4 / 5 / 7 `ta-bosses`; GoBoss8
  (s_62\s_6298, 0x5c5838 set) none.
- What the second boss's first build had wrong, all in the reading: `D3DXMatrixRotationZ` for `Y` (the import thunks 0x544ec2 / 0x544ece lie side by side: `objdump -p` names the slot),
  a slot rewritten between two inlined `fx_spawn`s (`&L3c` printed without its values = look at the stores before it), `0.020000001f` typed as 0.02f (copy `symdis`'s literals as they are),
  `% 50` for `% 32`. `phi st0: A | B` is in the order the paths arrive, not `? :`: read the jump (the second boss's 0.9 / 0). The draws skip a body at alpha <= 0.12 (boss 2), < 0.01 (boss 3).
- **GoBoss3** (`yboss3`): two bodies: two controllers (+0x180, +0x220), alphas, motions (+0x2E0), script queues (+0x2EC, +0x334), chains (+0x49C); the second's place +0x410, its yaw matrix
  +0x450, angle +0x2D4. Its helpers have rows (`_seq`, `_paced`, `_touch`, `_ahead`); its update is `boss3u.c`.
- **The third boss's AI (`ysf/boss3a.c`, 35 KB) is a function an act**: `act` (+0x384, 13 .. 26, its time `t`, `step`) for the first body, `act2` (+0x3D4, 0 .. 12, `t2`) for the second; then each
  motion's end, `act2_next`, `act_next` (dice of 200 by distance and HP). `n` (+0x390) serves both. It took one build and one fix.
- **What a fight's play does not do, its probe does** (the third boss's update: 100 blocks behind the difficulty, two acts, the scene): an object's address is the same in every run (`FIRST: call 1 … ecx 200118b0`
  in a shadow's log; `--dump-at F,F` + `rhs.py` for its fields), so `probe.py cast NAME leg-19 9000 F:VA=V ..` puts `act`, `t`, `step`, HP there mid-fight (floats as dwords), the player's HP and 0x5c5648 / 0x5c5644
  (difficulty, rush) again every 20 frames: a death loads the save and puts them back. Hybrid of two such plays (Hard, Nightmare): under two minutes. Look at a counter in a dump that the act did run.
- **GoBoss4** (`yboss4`, 0x13684+ bytes; large heap, 0x300950f0 in `ta-bosses`): 512 rocks (GoMesh; +0x390, states +0xC50, matrices +0x2060, first turns +0xA060), 64 to come (+0x13060, +0x13470 by the clock +0x13574), the shaft
  (+0x1366C, 1 .. 4: the fall between the hands). `ta-bosses` fights it only above 75 % HP: poke HP (+0xD8), `wish` (+0xBD4), `close` (+0xBD0), `turns` (+0x135A0) for the rest. Its update (`boss4u.c`): motion 8's
  second sound comes from the node an earlier block of the same call left on the stack (`f_0037`, not its own `f_0017`; 0x499bf8 writes that slot in every call that gets there: no dead stack, no `dead_stack` line); in motion 16 the stones' effects run past their 64 matrices when the cue does, into `late_at`.
- **Every motion of a boss in one play** (the fourth's update: 15 motions x 3 difficulties, 3 laps, 6,000 frames, 4 minutes): the update takes the motion from `state` and the frame from the controller, so poke both: `state` = S,
  `ctl.t` = F - 3 (floats), `ctl.last` = `ctl.stop` = 2000.0, `ctl.flags` = 0, `cue` = 0, for each frame F at which the motion does something; between them leave 2 calls a frame. The script's commands are pokes of `q.on`.
  Pokes are dwords, aligned: two flag bytes go together. What was reached: a temporary `rh_log` in the port where `cue` changes, then `rhost.log` of the hybrid; the altered calls alone do not say what a play itself ran.
  `gxx_mirror` is 8 bytes longer than what a boss has: +0xC40 is its own field.
- **GoBoss5** (`yboss5`, `boss5.c` / `boss5u.c`; 0x200148c0 in `ta-bosses`, frames 49869 .. 53444): the 4 bytes more are a float at +0x220, its way's pace: the motion +0x224, the script's queue +0x22C, all
  behind `hud_hp` later; `boss.c`'s pieces up to there take it (`HEAD(o)`). An act (+0x29C, clock `t` +0x284, count `cue` +0x278) beside each motion; what comes next +0x2A4 (motion) / +0x2A8 (act), 255: drawn. The play wins in
  the first half: `half` 2 (HP < 50 %), the dark (act 19), the end only by probes. Poke `next_state`, `next_act`, `again` 0, `hold` 0 and the controller's flag (+0x200 = 1): it starts any act at that frame; HP to 0.5 only in half 2
  (in half 1 its second half starts over it). GoBoss7's constructor and mirrors lie in its range (`yboss7_new`, `yboss7_mirrors`, `_free`).
- `symdis.py`: a label **between** an addition and its store (`fstp` at 0x4a52a6) is entered from elsewhere with another value on the x87 stack: `pace = 0.3`, printed as `pace + 0.008`. A `goto` into the middle of a statement: read
  what lies on the stack there. A `goto` into the tail of a call (0x4a4236) brings its own arguments along: the shot's kind was another. Both seen by a probe or the altered calls, not by the filed play.
- **GoBoss7** (`yboss7`; `boss7.c`, its AI `boss7a.c`, its update `boss7u.c`): three bodies (itself, two hands): 6 models +0x160, controllers +0x180, motions +0x370, script queues +0x380, `act` / `step`
  +0x468, two ways to a place (`yboss7_way` +0x4C4, the hands' +0x590), six orbs on its nodes (+0x5C4 .. +0x741), volumes +0x744 / +0x7C8 / +0x7D4, 35 parts +0x830 (outside the rush, 0x5c5664 != 5 and 0x5c570c <= 0, DEF
  999 and no +0x13C: not `yboss_part`), 16 flame images +0x8EC, two mirrors +0xA00 / +0xA50. Every `goto` out of the AI's acts ends in one call of 0x4b0b60 (`yboss7_next`: a motion over, the next one).
- **A set-up whose shadow differs in heap pointers only** (N x 3 of them: a part's block at +0xC8, +0x138, +0x178) allocated another *size* before: part 11 has 4 volumes, the manual said 2. It is no host effect: every
  other function was clean at every call (`@1`) and the hybrid was not; `hookbisect.py` with the new functions' names found it in 9 minutes.
- **The seventh boss's acts in one play** (`probe.py cast`, `ta-bosses`, boss 0x200183b0, set up at frame 54009; drop the trace's keys after 54250, they restart the fight): max HP 10,000; `hurt` (+0x464) = 2 every 10 frames opens it
  (act 0 step 1) and ends step 4; HP 6,000 = act 1; `taken` (+0x9AC) = 700 ends the hands' step 2; HP 900 = act 2; the hole by itself on Easy / Normal, `unk_9d4` = 1 on the difficulty 0; HP 0. The set-up outside the rush: 0x5c570c = 0 at 54000 .. 54030.
