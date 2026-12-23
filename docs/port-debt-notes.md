## Decisions (checked 2026-12-23: tags, scenarios, files, addresses exist; hand-maintained: `docs/port-debt-notes.md`, appended by the generator)

**The SEH rows (crt-seh-*) — does anything rely on SEH at run time? No.** Each `__try` / `__except` / `__finally` the
port leaves out fires only on a fault or a throw that never happens on the product's platform: NT 5's critical-section
raise (crt-seh-critsec), a DAZ fault on a non-SSE2 CPU (crt-seh-daz), a fault reading mapped PE headers (crt-seh-image), a
throwing element constructor (crt-seh-vec), an unhandled exception around `main` / the sound thread (crt-seh-start /
-thread: retail registers no `signal()` handler — no caller of the CRT's signal in functions_ida.tsv — so `_XcptFilter`
passes every exception on, i.e. the same crash as no frame). The game's own C++ `try` / `catch` (RuntimeError in
app_main 0x40aa50) is ported (2026-11-30, rterror.h RT_TRY: a real SEH frame, throws as retail's _CxxThrowException;
scenarios error-bgmdef / error-bgmdef-sstp / error-vorbisfile / error-cmdline). WinMain's catch (...) and the SE translator 0x4074a0
(se-translator rows) are what is left of the C++ EH.

**Steam / Galaxy (platform-glue, platform-galaxy-eh): not worth porting now.** The product hides steam_api.dll /
Galaxy.dll, so their glue (stats, achievements, cloud, leaderboards; ~4 KB) is unreachable in it; rhost whites the DLLs
out, so the hybrid could never check a port of it either (it needs a live Steam client). Revisit only if the product is
meant to keep achievements: then a Steam-present live check is the gate, not the corpus.

**`src/app.c`'s legacy shell vs the retail-exact boot chain (`src/gapp.c`): keep the plain build as a build check; do not
grow app.c.** Evidence (2026-11-29): gapp.c already IS the boot chain (WinMain 0x40abe0 → app_main 0x40aa50 → app_init
0x40a320 → the window / pump / shutdown, every piece hooked and hybrid-equal); the product runs it. Pointing app.c's
WinMain at `app_winmain` is a one-line change, but the plain build still could not run the game: every module defaults its
retail globals to private statics (0x579628 has five copies), the CRT / locale tables are scaffolds (crt-plain-defaults,
crt-locale-defaults), and the game-text / .data tables are deliberately not transcribed (menu-grids, shop-grids,
sword-table, upgrade-texts, ml-tables: they are the user's data). The shared storage those need is exactly what the
standalone gets from the user's exe at run time. Plan, if a non-rhost exe is ever wanted: (1) move `retail_map.h` + the
`*_bind()` tables out of tools/rhost into src/ (the binds become the port's only defaults), (2) the plain build maps the
user's exe data-only at start-up like `rh_sa.c`, (3) app.c is deleted and WinMain = `app_winmain`; then build/diorama.exe
= diorama-standalone.exe minus rhost's determinism layer, and the class-b rows disappear with the private defaults. Until
then the class-b rows are the plain build's placeholders and cost nothing in the product.
