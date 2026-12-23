# Exercise checklist — every system / screen / branch a test campaign should reach

Checked 2026-12-23: the Emel sums it names exist in the chests / exe; open: it is a list of things to try, not of facts.

Tick per campaign. "Where" = earliest point reachable. Sources per item in `mechanics.md` / `walkthrough.md`.
(probe) = existence/behaviour UNVERIFIED on PC; confirm in rhost and update the doc. `corpus:` = already exercised by a
recorded scenario (`tests/scenarios/`, per `docs/FRONT.md`) — still worth re-hitting in new states.

## A. Boot / title / options
- [ ] Boot: Falcom logo movie → opening movie → title (corpus: newgame-intro). Skip a movie with a key (probe).
- [ ] Title idle long enough for any attract/demo behaviour (probe; title idles to f3000+ with none seen yet).
- [ ] Title: `New Game` · `Load Game` · `Options` · `Achievements` · Time Attack window · `Exit game?` prompt (Esc?) (probe for each key path).
- [ ] Cursor default = `Load Game` when a save exists; `New Game` when none.
- [ ] New Game: each difficulty (Normal / Hard / Nightmare; locked entries? Easy? probe) × `Standard Mode` / `Catastrophe Mode`; `Cancel` back out.
- [ ] Options from the title (corpus: field-combat "title options menus") — every page; change + revert; volume, gamma, FPS (`ShowFPS`) (probe for which are in-game).
- [ ] Load Game: empty list (`-- No Data --`), populated, `-- Broken Data --` (probe: corrupt a slot), `Version mismatch.` / `File is corrupted.` paths, `Delete this data?` (delete a slot).
- [ ] Achievements screen (empty and with entries).
- [ ] Resolutions / aspect (corpus: field-combat-720p / -5x4; menus-wide at 1280×720).

## B. Field & movement
- [ ] 8-way walk/run, hold L-Shift walk (corpus: field-menus shift-walk), diagonals.
- [ ] Jump; up-thrust (Z rising); down-thrust (Z falling); jumping stab (Z+X); dash attack; **dash jump** (Ruins pole chain).
- [ ] Area transitions every direction; doors; stairs; lifts (Kishgal crystal lift — Yes/No prompt).
- [ ] Fall off a ledge / into water (Ruins huge room; Limewater drop); swim in deep water with Grattheos Talisman (probe where).
- [ ] Sword-opened door (Mythos Path), Brillante red gate, Ericcil gate.
- [ ] Hidden paths (Quatera honey / herb), hidden platform shown by Rainbow Fragment.
- [ ] Dark cave lit by Rainbow Fragment (Limewater) vs unlit.
- [ ] Hazards: exploding stones (Grana-Vallis), spikes, lava (Ud-Meiyu arena), lasers knocking Adol down (Ruins).
- [ ] NPC talk with question menus (Olha, Raba), Yes/No answers (Kishgal lift, Terra departure, give tabulas).
- [ ] Chest open: item, gold, Emel (80,000 / 10,000), trap/ambush chest (Black Tabula: 3 enemies first).
- [ ] Monument: touch → heal + save prompt (probe exact flow); Wing of Alma warp to each monument type; warp map screen.
- [ ] Carry-item follower state (one Pikkard at a time).

## C. Combat
- [ ] Each sword's 3-hit combo; Livart extended combo (8+ hits); Brillante charge (hold Z) on each combo step; Ericcil rapid-tap lightning dash.
- [ ] Sword switch S / D / 1 / 2 / 3 and mouse wheel; switching mid-combo and mid-air (probe).
- [ ] Sword magic C: Maelstrom (move inside it), Explosion, Lightning (corpus: ericcil-lightning; at bosses: ta-lightning-*); each at Lv1 / Lv2 / Lv3; C with an empty gauge (no-op).
- [ ] Magic gauge: fill by hits, by taking damage; auto-regen (sword Lv8); Eldian Orb / Emelas Shield speed-up.
- [ ] 0-damage hits on an over-levelled enemy/boss.
- [ ] Shelled flier invulnerable without Bell of Silence / killable with it; black enemy invisible without Rainbow Fragment.
- [ ] Enemy drops: gold, Emel (small / big Kishgal Emel), healing items; drop-rate accessories (Thief's Glove, Emel Mallet, Starlight Medal).
- [ ] Level up (stat jump, banner?); Seeds of Vitality / Power / Defense used from Inventory.
- [ ] Status ailments on Adol: Poison (Canaan poison enemy, Galba Armor self-poison), Confusion (reversed controls), Heavy, Curse. Each cure item + each prevent accessory; Winged God Emblem.
- [ ] Use Item (V) with each heal type; V with nothing readied; Item slot locked during a boss (probe).
- [ ] Bloody Nail HP-on-kill; Emelas Guard regen standing still; Daylight Stone revive; Emelas Armor damage nullify.
- [ ] AI allies on the Romun Fleet (they fall; healing Adol heals them).

## D. Menus (camp menu: Esc / Space)
- [ ] Every tab (corpus: field-menus, menus-wide): Inventory (examine / use), Equip (sword, shield, armor, each accessory slot 1→5, Item slot), Status, Save, Load, Option, Quit-to-title.
- [ ] Equip stat preview (STR/DEF deltas) for each slot type; equip/unequip accessory with 1 slot and with 5 slots.
- [ ] Inventory with empty slots (corpus), full lists, event items page (map, tabulas, keys), Catastrophe inventory grid (`cMenuInventCtrlCata`).
- [ ] Save from the camp menu (corpus saved slots 1–7 [REPO]); overwrite an existing slot; Load mid-game.
- [ ] Map screen (Map of Canaan) (probe how to open).
- [ ] In-game Help pages "Basic Controls", "Equipment/Status Ailments" (probe where).

## E. Shops & upgrades
- [ ] Kevin (Rehdan): buy Hard Leather (corpus: town-shop-2), sell (corpus: menus-wide), Seed of Vitality later.
- [ ] Quantity box `(1-N)`: raise/lower before confirming (dead in retail: quirk #68 — every buy is one item).
- [ ] Croix / Rose (Rimorge): buy each category; `---Sold Out---`; `Priceless` key item on the sell list; can't-afford path.
- [ ] Rose buy-out → Rose's Influence → Croix sell price +50%.
- [ ] **Leav sword-upgrade window**: `Select sword to strengthen.` → `Strengthening...` → `Sword strengthened.` + result text; not-enough-Emel path; `Lv.Max` (NOT in corpus — `0x40e9b0` / `0x40d570` / `0x40cc20` never run). Earliest: Port Rimorge after Geis with ≥5 Emel.
- [ ] Every upgrade-result text kind: magic enabled (Lv2), element gained (Lv4), magic +1 (Lv6), gauge regen (Lv8), magic max (Lv10), regen max (Lv11).
- [ ] Leav forges Emelas Armor (100,000 Emel).
- [ ] Trades: Agu (Capla → Emel Mallet), Toksa, Carmine, Auguste (tabulas), Emilio (Pikkards).

## F. Story / bosses / cutscenes
- [ ] Each story boss (#1–#4, #8–#10, #14–#16) and miniboss (#5–#7), each optional boss (#11–#13, Majunun). corpus: boss-1 (Demi-Galba, incl. several game overs).
- [ ] Geis duel lost (no game over) and won.
- [ ] Boss egg/minion mechanics (Zonplas/Gaposdhala eggs knocked off; Piana bombers; Ernst's blue fairy orbs intercepted).
- [ ] Ark phase 1 colour-matched orb kills; electrified floor.
- [ ] In-engine cutscenes (Olha's mirror, Zemeth Sanctum, Rimorge after the fleet), FMV (`opening.avi`, `im01/02/03a/03b.dt` — which play when: probe), ending + credits.
- [ ] Ship travel (Sunrise Inlet → Rimorge with Ladoc).

## G. Death & continue
- [ ] Game over → `Retry` (where does it restart?) and → `Return to Title` (corpus: town-shop, boss-1 game overs).
- [ ] Die to a boss vs to a field enemy vs to a hazard (probe restart points).
- [ ] Daylight Stone revive instead of game over.

## H. Modes
- [ ] Time Attack: list navigation (arrows + mouse), locked vs unlocked entries, start a boss, quit back, record time, ranking display (`* RANKING *`), leaderboards window with Steam whited out (`Loading leaderboard...` → failure text) — rd probe `time-attack` (scenario, 2026-11-18): list, a fight, the record.
- [ ] Boss Rush (unlock probe).
- [ ] Catastrophe new game: healing pickups auto-consumed, no healing in shops, Capla Water = status + gauge only.
- [ ] Hard and Nightmare new games (corpus: newgame-nightmare; the extra enemies of every story map whose script asks for the difficulty: nightmare-*).
- [ ] Clear flags written to the ini after an ending (`GameClearFlag`, `CLEAR_NIGHTMARE`, `CLEAR_CATASTROPHE`); what the title changes afterward.

## I. Config / input edge cases
- [ ] Non-default ini bindings (corpus: ini-keys, all 34 `Assign{…}` rows) — the trace's DIK codes must match the profile's `Assign{…}`.
- [ ] The settings of a real installation, vertex shader options on (corpus: the base ini; off: noshader-*); a replaced graphics card (corpus: ini-device-changed).
- [ ] Keyboard repeat / held keys in menus (cursor auto-repeat rate) (probe).
- [ ] Numpad movement vs cursor keys (both default).
