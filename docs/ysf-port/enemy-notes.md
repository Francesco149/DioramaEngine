# Enemies: the template, the AI, a whole enemy

Felghana. Index: `docs/plans/ysf-porting.md` §7.

- **Enemies: 85 updates by state in .data 0x591350** ([0] the player, [1] a townsperson, [3] on the enemies and bosses). The ones looked at (states 3, 4, 7, 17, 49) are Ys VI's template
  `actor_shell` (`src/gactor.c`, its forms `AS_*`): dying `yai_die` + `mot_step`; else out of view (`culled`, no flags16c bit 24, not `view_sees(pos, …)`) or 0x5c5614 → `act_idle`; else the
  state's own AI, `ai_prestep`, `act_ai_move`; then `actor_move`, `act_push`, `hit_test(1, …)`, `act_tick`; the cameras; the draw. Port the template once, by a table; read each for its extras.
- That template is frozen by **0x59373a**; the player, the townspeople and the cameras in every update by 0x59373b (`g_yai.paused`). One byte apart, equal in most frames.
- A state's own AI (`yai_hop`, state 3, is the example): `ai.state` 0 `ai_init` + `ai.mv` / `ai.hv` (32 bytes each) from record + 0x90 / + 0xB0 of `*g_ydmg.kinds` (0x108 bytes a kind, from kind 14);
  1 `ai_idle`; 2 picks `ai.unk_690`, the event (1 / 2 stop, 0x10 / 0x20 / 0x400 / 0x800 walk), for `ai.unk_694` calls; `ai_prestep` runs it. `ai.unk_6bc` is the distance to the target.
- A stun is state 3 of the AI with motion 0x13b (Ys VI 0x133), ended by `chan_set(4)`; `ai.fx_on` = an effect rides `a->rot`, freed at its end and at the death. Four AIs call `yai_hit` themselves
  (from 0x44d660, 0x45c0b0, 0x45dec0, 0x45fdd0): not only the pre-step.
- Draw order and count decide everything after it: `random_u15() % n` is signed there (`cdq; idiv`), a `div` or `and 0x80000001` elsewhere. A wrong count shows as `rng` / `mt=` in the hybrid, not in shadow.
- **An enemy, end to end** (enemy1's 14 took one build and three fixes): its line in `docs/findings/ysf-enemy-states.tsv`; `tools/cap python3 tools/port/symdis.py VA` (the AI as statements;
  check its `phi` lines and out-parameters in the listing); the pieces of `ysf/enemy.h` (`yen_start`, `yen_keep_out`, `yen_pick`, `yen_wants` + `yen_strike`, `yen_turn_away`, `yen_hop_up`,
  `yen_fx` + `yen_rides`): most AIs are these with other numbers; its line in `s_rows` (`ysf/enemy.c`), a form of its own for what the update has beside the template; two rows in
  `enemy.json`. `symdis.py` prints a float's own literal for a double of the same value: write `0.15f`; hex where no float has it.
- Two errors the first build had, both of reading: `d > 10.56` taken for `<` in the second of two equal-looking tests, and `fsin` / `fcos` rounded to a float before the product (they give 64 bits
  whatever the control word; retail multiplies st0 as it is: keep them `long double`).
- **Enemies: all 84 states done** (`enemy1.c` .. `enemy7.c`, `entrio.c`). Shadowed whole on 2026-12-23: the filed plays, and `probe.py make leg-03 ..` (its states 3, 4, 5) for the 27 states
  none of them has: no divergence. `enemy5.c`'s `ring`, `stones`, `two_shots`, `waves` (ai + 0xCC .. + 0xEB, spare fields used as a block of the state's own) are the
  pattern. State 64 owns nine parts (0x59487c, kinds 0x4c x 8, 0x4d the tail): only the last but one can be hurt; `[7]` dies, the tail moves up, `[6]` is next. A poke that kills one further up crashes
  retail itself (0x46445b reads the slot it has just cleared).
- `yfx_setup`'s mode 11 is `fx_spawn`'s `under` **0**, 9 is 1 (`((b)a.under e 0) * 2 + 9` in `symdis.py`): the one fault in states 64 and 70.
- `yen_wants` / `yen_strike` cover most strikes: near (0.75) without the dice, far with; `rnd % n + m + t` is what every `((1 - q) * 15) * 2 + rnd` form comes to.
