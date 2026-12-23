# Engine quirks — the Napishtim engine as shipped in Ys VI

Weird, charming or surprising retail behaviour found while reverse-engineering
`ys6_win_dx9.exe`. **Retail ground truth only** — offsets, formats, control flow, timing
facts read off the exe or measured on retail. Not for port status, tool limitations or
deferred work (those go to FRONT / port-debt / plans).

Each entry: what, where (`FUN_00xxxxxx` / VA), evidence, and why it matters for parity.

---

## 1. Archive lookups depend on the Windows code page

The archive lookup (`FUN_004d36e0`) upper-cases the requested path with the CRT's
`_mbsupr` (`FUN_004fcf08`). MSVC 2008's static CRT takes its multibyte code page from the
system ANSI code page at startup, and WinMain's `setlocale(LC_ALL, "jpn")` does **not**
change it. The stored names were normalized on a Japanese (cp932) machine; 12 test textures
in `MAP\S_HIDDEN2\{H,L}\` have SJIS names. On cp932 `_mbsupr` skips SJIS trail bytes and all
12 resolve. On an English (cp1252) system it upper-cases single bytes instead: `TEST地面`
(`…92 6E 96 CA…`, a lowercase `n` trail) and `TEST壁奥` (`…89 9C`, cp1252 `œ`) change hash and
are **not found** (8 files); `TEST壁左` (`95 C7 8D B6`) has no byte with case and still
resolves. The path normalizer next to it uses the game's own fixed SJIS lead-byte table
(`DAT_00569930`), so only the upper-casing varies.

Evidence: a VC9 `libcmt` probe built with the original toolchain and run on the Windows box
(en-US, ACP 1252): `_getmbcp()` = 0 before and after `setlocale(LC_ALL,"jpn")`
(→ `Japanese_Japan.932`), `_mbsupr` maps `6E`→`4E`, `9C`→`8C`, and `_mbsrchr` treats an SJIS
trail `5C` as a separator. Port: `src/mbcs.c`; full-archive check:
`DIORAMA_SLOW=1 make -C tests run T=archive_data` (8 unfindable on cp1252).

Checked 2026-12-23: read, data; the 12 names are in S_HIDDEN2, no other script names that map, no map file names the textures. Felghana: the same lookup; its one such name (`S_35\COMMON\{H,L}\35TAIRＺ3`, trail `79`) is named by no map file.

## 2. One archive entry is all zeros

`data.na` entry `MAP\S_90\S_9021\S_9021__W.YCO.Z` (92,562 bytes at `0x85e38bc`) is
zero-filled: its `.Z` header says `usize = 0` and the zlib header is invalid, so retail's
unpacker (`FUN_004c1f00`) would throw "Archive is corrupt" if the game ever loaded it.
Every other one of the 13,951 `.Z` entries inflates cleanly.

Checked 2026-12-23: data; only the map's own script names S_9021. Felghana has no such file.

## 3. The archive reader throttles itself

`FUN_004d3240` counts bytes read into `DAT_005db110`; past 2 MiB it calls
`SleepEx(1, TRUE)` and resets the counter — a deliberate yield during big loads. Under a
virtual clock (rhost) this is a source of `Sleep` calls tied to load volume.

Checked 2026-12-23: read; the memory-mapped path counts too, `0x4d31b0` is the same counter for other readers. Felghana: twin `0x5172a0`.

## 4. "Windowed=1" alone does not give a window

`ys6_win.ini` `[renderer] Windowed=1` makes `CreateWindowExA` build a windowed frame, but the D3D
setup (`FUN_004d8100`) treats an unset `Device` (−1, the default) as "not configured" and resets
the whole renderer config struct to its defaults (`FUN_004d7df0`) — fullscreen — so the device is
still created fullscreen in a windowed-style window. Only with `Device`/`Adapter` set (as the
config tool writes them) does the windowed flag (byte `0x5da35d`) survive. Measured with rhost write watches on
`0x5da35c` (its dword; 2026-10-14); `docs/findings/in-process-retail-host.md`.
The full rule (read from the asm, ported in `src/rdevice.c`, 2026-10-15): the configuration is kept when `Device` ≠ −1
(Adapter / Device then clamped to what exists), `DeviceIdentifier` is unset or the adapter's, and the device lists
`BackBufferWidth` × `BackBufferHeight` — windowed, any mode at least that large also keeps it (with the configured
size); a `RefreshRate` the mode does not list becomes 0. Anything else resets.

Checked 2026-12-23: read.

## 5. The engine's x87 runs at 24-bit precision

The D3D9 device is created without `D3DCREATE_FPU_PRESERVE` (flags 0x50), so the runtime drops
the main thread's x87 control word from 0x027F to 0x007F (single precision) at `CreateDevice`.
Observed in rhost: `cw=037f` at the first Present (something in between — the DirectShow/xvid
initialisation of the logo movie is the suspect — reset it to 64-bit), `cw=007f` at every later
status line (f300…f3000). Which precision each piece of game logic actually runs under must be
measured per function (log the CW at hooks) before porting float code; a faithful port has to
reproduce it.

What sets it back (2026-10-16, measured): the map change `0x4405c0` calls `0x406760` twice per change —
`_control87` to denormals kept, every exception masked, round to nearest, projective infinity, **24-bit
precision** (`_PC_24`). In all 9 corpus scenarios it changes the word exactly once: `037f → 007f` at the
first map change (MXCSR 0x1fa1 untouched); every later call finds 007f already. So boot → logo movie →
title runs at 64-bit until the first map change, the game at 24-bit after it. The port calls the same
`_control87` sequence (`src/gload.c fpu_setup`; rhost: retail's CRT). The CRT's math intrinsics run
under their own word: `_CIatan2` (`__trandisp2`, table 0x56d040) at 0x133F — 64-bit precision —
for its π − r adjustment (`src/crt.c crt_atan2`), `_CIsqrt` keeps the caller's precision bits.

Checked 2026-12-23: read (`0x406760`, two call sites); the measured control words not repeated. Felghana: the same `_control87` sequence at `0x422614`.

## 6. "Key = value" defines the key "Key "

The ini reader (`FUN_004c7a00` tokenizer → `FUN_004cc180`) collapses runs of blanks but keeps one
before `=`, and the key is everything before `=`. `Windowed = 1` therefore defines the key
`"Windowed "`, which an exact, case-sensitive lookup (`FUN_004c8b90`) for `"Windowed"` never
finds — the setting is silently ignored. Only `Key=value` works (blanks after `=` are skipped).
Section names, by contrast, match case-insensitively.

Checked 2026-12-23: read; a tab becomes a blank but runs of tabs are kept. Felghana: twin `0x50abc0`.

## 7. Unquoted ini strings lose their first character

The string getter (`FUN_004c8ca0`) assumes a quoted value: it starts copying at the 2nd character
and cuts at the last `"`. `PlayerName=Adol` reads back as `dol`. The config tool always writes
quotes, so only hand-edited files hit this.

Checked 2026-12-23: read. Felghana: twin `0x50bde0`.

## 8. A lead byte followed by '0' ends a copy

The bounded MBCS copy `FUN_004c34c0` (used for ini keys) stops when an SJIS lead byte is followed
by the *character* `'0'` (it compares the trail byte with 48 instead of 0). No valid SJIS trail byte is `0x30`, so real
text never stops there; what the check was for — a lead byte as the last byte of the string — is missed: the terminating 0 is
copied as the trail and the copy reads on past the end. 14 call sites: ini keys, the text layout, the command line.

Evidence for #6–#8: the port (`src/ini.c`) implements them, its host tests assert them, and the
rhost differential hooks (`ini_int`/`ini_float`/`ini_str`) agree with retail on an ini containing
each case (2026-10-14).

Checked 2026-12-23: read; corrected (it said harmless and missed the overrun). Felghana: twin `0x508410`.

## 9. Draw order depends on Direct3D texture addresses

The per-layer draw lists (14 layers, records from `FUN_004dd6b0`, flushed by `FUN_004dd9b0`) of
sorted layers go through an unstable quicksort, `FUN_004dd4d0` (insertion sort `FUN_004dd3d0`
below 9 records): key = `rec[1]` descending, then `rec[0]` descending. For the 36-byte object
records of `FUN_0042a760` (callback `0x429a00`), `rec[1]` = 10000 × a squared camera distance
quantized to 3-unit cells, and `rec[0]` = the object's `IDirect3DTexture9*` (texture table
`0x578620`, or the model's via `0x577d34`) — state batching by texture **address**. Ties on
distance are therefore ordered by where d3d9.dll happened to allocate the textures: run-to-run
different on a real machine; and because the partitioning depends on every key, a changed
pointer order also permutes records that share a texture. The
dynamic vertex buffer's running offset (`0x569f08`, `FUN_004e0ee0` `this+0x20`) follows the
order. Measured: the `newgame-intro` replay ended with the same records in a different order and
`0x569f08` = 0x68 vs 0x70 (2026-10-14). Consequence for the port: within a distance bucket retail
draw order is implementation-defined; parity of the D3D call stream needs the same pointer
order, so rhost hands retail fixed-address COM proxies (`tools/rhost/rh_d3dpx.c`, creation order).

Checked 2026-12-23: read. Felghana: twin sort `0x5179f0`; its records not read.

## 10. A vertex upload reads uninitialized stack

`FUN_00437d30` (a per-frame overlay pass) zeroes an 84-byte local — three 28-byte vertices — and
then hands `Obj428720__CopyData_428720` a count of **4**: 112 bytes go into the dynamic vertex
buffer, the last 28 from whatever the stack holds beyond the local (the start of the adjacent
5,600-byte buffer, not yet written). The following `DrawPrimitive(TRIANGLESTRIP, …, 1)` uses three
vertices, so the picture never shows it; but the uploaded bytes are stack garbage. On a real
machine that garbage comes from system DLLs (d3d9.dll, DirectShow) and differs per run; in rhost
it is retail's own, deterministic (`tools/rhost/README.md`, stack garbage). A port that zeroes or
omits the 4th vertex renders identically; its D3D stream differs from retail's only in those
28 bytes. Found by the D3D call-stream capture (`newgame-intro` frame 1, `vb.Unlock` called from
`0x4e0e07`, draw at `0x437dba`; 2026-10-14). The function is a draw-list callback: once the port's
flush calls it, the garbage depends on who called — rhost's uninit-fix (`tools/rhost/rh_uninit.c`)
widens its `memset` to all four vertices in every run (`0x437d61`: `push 54h` → `push 70h`).

Checked 2026-12-23: read. Felghana: the same at `0x41d2c9`.

## 11. A movie lasts as many game frames as the machine can show

The movie class (`Object_425A10`: `release\logo.avi` at boot, `release\opening.avi`) opens an
`AMMultiMediaStream` with `OpenFile(path, 0)` — on the stream's reference clock — and pulls one
frame per game frame with a synchronous `IStreamSample::Update` (`0x425ab0`), stopping on
`MS_S_ENDOFSTREAM`. When the main loop runs faster than the movie, `Update` blocks until the next
frame is due (one movie frame per game frame); when it runs slower or stalls, late frames are
dropped and the movie ends after fewer game frames. Everything after a movie therefore starts on
a game frame that depends on the machine's speed (measured under rhost, `newgame-intro` at 24 fps
instead of ~220: frames 14–104 show other logo frames, and the run ends on another state). rhost
removes the clock (`AMMSF_NOCLOCK`, `tools/rhost/rh_movie.c`): every frame is shown, as on a fast
machine. The port's movie player should do the same.

Checked 2026-12-23: read; the timing not measured again. Felghana: twin `0x40c530`.

## 12. Render mode 5 writes texture stage 4 through a 4-stage cache

The state shadow keeps texture-stage states for stages 0–3 (`0x5d9db0`, 33 per stage), but the
render-mode select `FUN_004e1880`, combiner 5 (four textured stages), disables stage 4 through
it: it compares and sets `0x5d9fc4` = `0x5d9db0 + (4·33 + 1)·4` — the render-state cache's slot 1,
which is no `D3DRENDERSTATETYPE` and nothing else writes. After a create / reset (`0x4e2cd0` fills
it with `0x7F7FFFFF`) the first mode-5 select therefore issues `SetTextureStageState(4, COLOROP,
DISABLE)` and later ones skip it, whatever stage 4 holds by then. The defaults (`0x4e1220`) cover
stages 0–3 only. Harmless as long as nothing else touches stage 4; a port reproduces retail's call
pattern by indexing the cache flat (`src/rstate.c` `tss_slot`).

Checked 2026-12-23: read; two references to `0x5d9fc4` in the exe. Felghana: the same at `0x520ad4` (`0x595da4`).

## 13. TextureFilter is an unchecked table row

`[renderer] TextureFilter` (config `+0x28`, `0x5da350`) indexes the 16-byte `{min, mag, mip}`
filter rows at `0x5392d0` (0 point, 1 bilinear, 2 trilinear) in `FUN_004e1220` and
`FUN_004e1880` with no range check — the config validation (`0x4d8100`) never reads it, and only
the defaults path (`0x4d7df0`, an unset `Device`) writes 1 or 2. A hand-edited 3..8 reads the
colour-op / cull / alpha-ref tables that follow as filter types (3 → min 4, mag LINEAR, mip 3:
not valid `D3DTEXTUREFILTERTYPE`s); 9+ reads unrelated `.rdata`. The config tool only writes 0–2.

Checked 2026-12-23: read, data; what the config tool writes not checked. Felghana: the same unchecked index (`0x51fb6e`, `0x51fe4d`).

## 14. The archive inflater stores half-initialized Huffman entries

The `.Z` unpacker (`FUN_004c1df0`) uses zlib 1.1's inflate; its table builder `huft_build`
(`FUN_004f4720`) fills a local 8-byte `inflate_huft r` — `Exop` and `Bits` bytes and the `base`
dword — and stores it whole, but never writes the upper half of `r.word` (the `pad`), so every
table entry carries two bytes of whatever the stack held (on rhost: halves of stack addresses,
`0x58ff` from retail's stack, `0x587e` when the load happened under port code on the hook stack).
Harmless — the decoder reads only `Exop` / `Bits` / `base` — but the tables live in the heap
(the inflate state), so the bytes are state. rhost zeroes them (`[esp+0x36]` after the prologue,
`0x4f473a`). Found with the hybrid census (2026-10-15: `--watch-write` on a differing heap dword).

Checked 2026-12-23: read. Felghana: twin `0x52e130`.

## 15. The resource cache copies a record's padding

`FUN_004dccd0` (load a resource by name into one of the caches at `0x5e64c8`) builds a 136-byte
record on the stack — `+8` type byte, `+9` flag byte, then two padding bytes it never writes —
and `push_back` (`0x4dcb70`) copies all 136 bytes into the cache's heap vector. The padding is
stack garbage in state (seen as `0x00500200` vs `0x00000200`). rhost zeroes it where the two
bytes are stored (`[esp+0x32]` at `0x4dce02`).

The record's tail is garbage too: the name is zeroed `+0x10..+0x5F` (`memset` 0x50), the texture
loader `0x4de6e0` zeroes its image info `+0x60..+0x7B`, the model loader `0x4e7ff0` writes only
`+4` — so `+0x7C..+0x87` (textures) and `+0x60..+0x87` (models) keep whatever the stack held. Usually
retail's own (deterministic) values; in `town-shop-2` a texture record (`data\menu\Back00.dds`) kept
a pointer a system DLL had left there — a different address every run (2 state hashes over
`det -n 2`). rhost widens the `memset` to `0x78` (`push 50h` → `push 78h` at `0x4dcdf0`).

Checked 2026-12-23: read. Felghana: twin `0x519370`, its padding not read.

## 16. A y-anchored screen channel swaps two vertices on tall screens

`FUN_00425500` (draw a 2D screen channel) builds its strip as x0/y0, x0/y1, x1/y0, x1/y1. When
the channel is anchored on y (`+0xA8` ≠ 0, ≠ 573) and the backbuffer is taller than 4:3 (the
aspect factor `0x5da378` ≠ 1, e.g. 1280×1024), it re-fits the four y values through `0x4d74f0`
and stores them as y0, y0, y1, y1 (`0x425767` / `0x425786` / `0x4257a5` / `0x4257c1` → `Src[1]`,
`Src[9]`, `Src[17]`, `Src[25]`): vertices 1 and 2 get each other's y, so the quad draws as a
sheared triangle pair. The x path stores x0, x0, x1, x1 into the right slots. Read in the exe;
not yet seen at runtime (no y-anchored channel in the corpus, `field-combat-5x4` included).
`src/rsprite.c` reproduces it. The screen banner's draw `FUN_004b7780` (an area name, 512 × 128; its update
`0x4b7d00` — no function in IDA's export) does the same: with the y aspect factor ≠ 1 it re-fits y0, y0, y1, y1
(`0x4b7a7b` / `0x4b7a95` / `0x4b7aaf` / `0x4b7ac9`) after re-fitting x correctly; `src/rhud.c` reproduces it.

Checked 2026-12-23: read (both sites); not seen at run time. Felghana's channel draw (`0x40baf0`) not decided.

## 17. The text quads' shadow and anchors are offset inconsistently

`FUN_004e0720` (the text quads) draws a drop shadow at (−scale.x, +scale.y) from the text, with three
inconsistencies (read in the exe; `src/rtext.c` reproduces them):
- the shadow's bottom edge gets `+ scale.x`, not `+ scale.y` (`0x4e0893` / `0x4e0911`: `fadd dword
  ptr [esi]`, esi = the scale pair; the fitted y path too) — a non-square scale stretches it;
- a `scaled` text object (`+0x22`: snapped to backbuffer pixels) with an anchor fits the SHADOW's
  position (x − scale.x, y + 2·scale.y) but uses the result as the text's corner, then offsets the
  shadow once more: anchored text sits one scale step left / down of where it sits unanchored;
- an unscaled object's anchored far edges are fitted from `pos − 0.5 + scale·size`; unanchored ones
  carry no −0.5.
The screen channels pass scale (1, 1). The corpus runs only `scaled` text objects, x-anchored at 720p
(`field-combat-720p`: 15,582 draws, = pure in hybrid).

Checked 2026-12-23: read (the shadow's edge, the anchored x and y); the pixels not looked at.

## 18. The markup value parser zero-fills every other slot

`FUN_004c37a0` (parse up to n integers from a tag's argument list) clears the slots it did not store
with a stride of 2 (`0x4c3bc7: add ecx, 2`): after `<ruby>` with no values, slot 1 keeps the previous
tag's second value — and before the first tag of a text pass (`FUN_004dfcd0`), whatever its stack held
(rhost zeroes it at the channel's call site; the port starts both slots at 0). `<<` draws a '<' without
consuming the second one. `src/strutil.c` / `src/rtext.c` reproduce both.

Checked 2026-12-23: read (the stride). Felghana: the same stride (`0x508941`).

## 19. Glyph-cache compaction makes two records share a bitmap slot

The glyph cache (`0x5e6b2c`: sorted 52-byte records, each owning one fixed slot of a bitmap pool) frees a
record whose rasterization failed by compacting (`FUN_004ecc10`): live records move down whole
(`rep movsd`, the slot pointer `+0x30` included), so the vacated tail record keeps the slot pointer of the
record that moved out of it — two records then point at one slot, and the freed record's own slot is
lost. A later miss filling that tail record overwrites the moved glyph's bitmap. Needs a full cache (else `FUN_004ecbb0` hands
out the tail record and nothing moves) and a GetGlyphOutlineA failure that passed the size query (GDI_ERROR is −1, below the
slot size); never seen in the corpus. `src/rtext.c` reproduces it.

Checked 2026-12-23: read; corrected (needs a full cache). Felghana: twin `0x527eb0`.

## 20. Actors only animate (and step) inside the view frustum — play depends on the aspect ratio

An actor's per-frame draw preparation (`GoActor` virtual 8 → `FUN_00452c10`) tests its bounding
sphere against the view frustum (`FUN_00427720`). Inside, it advances the actor's animation
(`0x4024a0`; e.g. the frame counter `+0x8e0`) and clears the hidden flag `+0x3ac`; outside, it only sets
`+0x3ac = 1` — the animation pauses. Footstep sounds (`FUN_0044b710`, from the character update
`0x44b810`) need `+0x3ac == 0` and draw a random addition to the frames until the next step (`+0x582`; `0x40cfa0`, an RNG
draw; the sound's variant is a plain alternation, `+0x583`). The frustum's
width follows the backbuffer's aspect ratio, so a 16:9 window sees, animates and hears actors a 4:3 one
does not: in `field-combat` an enemy (`0x30003920`) enters the 1280×720 frustum at f6356 and walks — four
footsteps by f6593 — while at 640×480 it stays frozen until f6588. The RNG position then drifts (+3 at
720p, −1 at 1280×1024 by f6600) and the plays part ways. Measured with rhost (`--watch-write` on the RNG
index 0x5e6a9c and the actor, `--trap 0x44b7ea`, state dumps at f6545). A faithful port must reproduce
the frustum (projection from the backbuffer size) exactly; resolution variants are separate plays
(`tests/scenarios/field-combat-720p`, `-5x4`).

Checked 2026-12-23: read; corrected (what the random number is for); the plays not run again. Felghana: the same tests (`0x430970`, `+0x3bc`).

## 21. The system font measures a line break as width, and leaks a block without glyphs

The system font (8×12 cells; `FUN_0042c860` measure, `FUN_0042c9d0` draw — the menus' item counts,
the shop's price mark) keeps two accumulators, a line's advance and the "widest" one, plus a fixed
height of 12. A `\n` resets the line but adds 12 to the widest value instead of to the height (which
stays 12), and the line is compared with the widest only at the end: `"ab\ncd"` measures
max(12, cd) × 12. The two disagree on a cell's advance: the measure adds the table's value, the draw
the table's value + 1 (its pen moves by the value). The draw takes a `new[]` vertex block (56 ×
(3·len + 300) bytes) and frees it only when at least one cell was emitted — a string of spaces or
control bytes leaks the block (`0x42cee1` jumps past the `delete[]`; the bitmap font's `0x42e360`
always frees). The port mirrors all three (`src/rfont.c`).

Checked 2026-12-23: read (the measure); the draw's leak not read again. Felghana: twin `0x412800`.

## 22. The colour multiply leaks 0x7F into the next channel

`FUN_00416da0` multiplies two ARGB colours channel by channel through the unit table `0x5373d0`
(`i / 255` as 6-decimal literals) and packs each product back with the float trick `bits(p + 1.0)`:
from 2.0 up → 255, up to 1.0 → 0, else `bits >> 15` — without the `& 0xFF`, so a product strictly
between 0 and 1 yields `0x7F00 | m` (m = its top mantissa byte), and the shift-or packing ORs the
`0x7F` into the next channel up (red's into alpha, green's into red, blue's into green): any partial
channel makes its neighbour ≥ 0x7F. Callers: the item description's price tint (`0x417200`, by
`0xFFD0D000`) and the shop (`0x421ef0`). The port mirrors it (`src/rsprite.c rs_color_mul`).

Checked 2026-12-23: read. Felghana: `0x4d7ee0`, with the tint built in (208 / 255).

## 23. One event picture covers the wide screen and hangs from its top

The event-script picture's draw `FUN_004a5f50` (script opcode 90 → `0x4979e0`; textures `data\image\<name>.dds`) refits x
when the backbuffer is wider than 4:3 and leaves y alone (mode by name; "t…" by its x: left of 0 → the left edge, past 100 →
the right). "t230b" alone calls the **x** fit `0x4d74d0` (align 2, `cover` 1) for all eight coordinates, the y values included
(`0x4a677f..0x4a6852`). With `cover` the scale is width / 640 on both axes, so the picture is enlarged evenly over the whole
width (× 2 instead of × 1.5 at 1280×720); but the x fit has no vertical centring (the y fit `0x4d74f0` would subtract
(960 − 720) / 2), so the enlarged 4:3 area starts at the screen's top and all of the overflow is cut at the bottom.
Used by the shipped scripts `S_90\S_9000\TALKERUNSUTO` and `S_70\S_7499\BATTLEBOSSEVENT`. The port mirrors it (`src/rpicture.c`).

Checked 2026-12-23: read, data; corrected (title and effect: an even enlargement, not a 4:3 fit). Felghana has no such picture.

## 24. The square root is a lookup table

`FUN_00403940` (a vector's length) and 45 inlined copies (each table is referenced 46 times; e.g. `0x4a5710`, `0x4a5a98`) take square roots without
`fsqrt`: on the float's bits b, `t[b >> 23] | (base[i] + ((b & 0x7fff) × slope[i] >> 17))` with `i = b >> 15 & 0x1ff`
(tables .rdata 0x535f68: exponents [256], bases [512], slopes [512]). A piecewise-linear fit, within about
3.5 ulp either way (sqrt 1 = 1.0000002, sqrt 4 = 2.0000005: 2 ulp high) and never 0: sqrt 0 is the denormal 0x003504f6, so `0x4039a0`'s zero-length
branch is unreachable through it. The exponent table is `((e − 127) >> 1) + 127 << 23` except e = 0 (→ 0) and 255
(→ 0x7f800000); the bases and slopes have no known generator. `src/rgoxx.c` embeds all 1280 dwords (owner decision
2026-10-15), checked = retail at rhost startup.

Checked 2026-12-23: read, the table computed (200,000 values in 1..4); corrected (count, error). Felghana: the same 5,120 bytes.

## 25. LowResoTexture never reaches the low-res animation archives

The animation loader `FUN_00401540` (`docs/formats/aia.md`) tries `data\ani\l\NAME.aia.z` first when
`renderer.LowResoTexture` is set — but it tests the name with `0x4c1cf0`, a `CreateFileA` on the OS file system,
not with the archive lookup. The Steam install has no loose `data\` directory, so the test always fails and the
loader falls back to `data\ani\NAME.aia.z`; the `ANI\L\` entries shipped inside the archives (C_200, M_200, …) are
never loaded. Read from the asm (2026-10-15; the corpus runs with the option off). The port mirrors it
(`src/ani.c`, `file_exists` in `src/unpack.c`).

Checked 2026-12-23: read, data (153 `ANI\L\` entries). Felghana: twin `0x4011a0`, 161 entries.

## 26. The Direct3D enumeration never picks a device

The DirectX-SDK-style enumeration `FUN_004f0500` (`src/d3denum.c`) ends by choosing the first adapter / device whose
"windowed-capable" flag (+0x55A4 of a device record) is set — but nothing ever sets it: every boot it returns
0x82000004 (its caller `0x4d8100` ignores the result), the current adapter / device stay 0 / 0, and every reader of
the flag takes its fullscreen branch (the fullscreen multisample table, no GammaEnable veto). It also reads one flag
from stale stack: "A8R8G8B8 textures" is set when a check succeeds and never cleared, so on a device without them it
carries whatever the stack held (the port starts it at 0). The whole 443,188-byte object matches retail byte for byte
under rhost (verify, 2026-10-15).

Checked 2026-12-23: read; the exe's only store to +0x55A4 (`0x4f07ff`) writes 0. Felghana: the same (`0x5287df`).

## 27. The scene reset leaves the GoWndZzz window to the next sweep

The pools' reset `FUN_00436900` (`src/gobj.c` `objs_reset`; a new scene, frame-pre bit 1, or the shutdown 0x446080)
kills every object of every class and deletes it — each one-slot pool's live[0] is killed and then deleted if dead.
At GoWndZzz's (pool 0x55a050) the delete test reads GoWndDialog's live[0] instead (`mov ecx, dword_559FC8` at
0x43698e, where the other singles reload their own pool): the dialog's first window is deleted there if already
dead, GoWndZzz's own window stays in its pool, dead, until the next dead-object sweep `0x436500` (after that
frame's render) deletes it — unless something holds it (+0x18). Read from the asm (2026-10-16); the port mirrors it.

Checked 2026-12-23: read. Felghana: the same slip (`0x41bf70`).

## 28. The input poll's edges: mouse bit 0, the double tap, the direction bindings, a lost pad

`FUN_004d3fe0` (`src/rinput.c` `input_poll`, read from the asm 2026-10-16):
- Bit 0 from a mouse binding (unless the config's 0x5db139) also holds 0x10000, but its press edge is 0x8000
  (`(edge & 1) << 15`); bit 0 from a key or a pad button adds 0x2000 / edge 0x2000; bit 1 from anything but a fixed
  mouse adds 0x4000.
- The double tap 0x800 tests the slot being rewritten — its held bits from two polls back — against the previous
  slot's: button 0x1000 released twice within 0x5db120 polls, counted release to release.
- Button 0x1000's binding: mouse codes 0x103..0x106 are not clamped (0x103 is the fourth mouse button, 0x104.. read past the
  mouse's block into the pad's x; the other buttons' loop ignores all four). The eight direction bindings test a byte for non-zero (not bit 7) at the raw offset — 0x100 reads the mouse
  x's low byte, −1 the byte before the block.
- A pad whose Poll returns DIERR_INPUTLOST and whose Acquire fails reads a zeroed block: POV[0] = 0 is the hat held
  up — direction 8, angle π/2, magnitude 1 (GetDeviceState refused with not-acquired / input-lost: the block is zeroed there
  too). "Centred" is the whole dword −1 (DirectInput documents LOWORD 0xFFFF).
- The cursor: x stretched 368/320 about half the screen's width, y by 288/240; GetCursorPos's failure unchecked.
- The stick's angle (`FUN_004d3f00`) is from the raw (x, y), its magnitude from |(x·x′, y·y′)| / 1024 with x′ the
  dead-zoned, scaled value (so a diagonal reads short of 1).
- The key repeat beats on the 1st and 28th poll held, then every 5th (33 → 28); Escape always adds bit 0x10.

Checked 2026-12-23: read (the poll, the pad read, the stick); the key repeat not read again. Felghana: twins `0x50dae0`, `0x50da00`.

## 29. The cursor: a summed busy flag, a discarded stick, a transposed upright quad

The cursor object 0x578c18 (`src/rcursor.c`; its update `FUN_004352c0`, its draw `FUN_00435040`, read from the asm
2026-10-16):
- Busy is `0x5a1d38 + 0x5a1d3c` non-zero (a sum: 1 and −1 cancel) or a GoWndText live. A mouse move is `|Δ| > 1` per
  axis through cdq / xor / sub (INT_MIN: not moved). The idle count runs to 62 and hides the cursor; it starts on a
  direction, a non-zero magnitude (NaN too) or any held button but 0x10000. GoWndDemo's +0x2C0 = 1 hides it.
- While button 0x1000 holds, `0x4d3f00`'s angle and magnitude are thrown away: the input slot gets the cursor's angle,
  magnitude 1, and the direction from (x·3.2, y·4.3537) about the screen centre (320, 216) — not about the player. The
  hold ends once the player's projection is within 0.5 pixel (squared 0.25).
- The record is queued when either colour (+0x24 / +0x28) is set, but the draw only draws +0x28; nothing here draws
  +0x24.
- The upright quad (a menu up, or no player) has corners 1 and 2 swapped against the turned quad's at angle 0 (v1 steps
  along y instead of x: the texture transposed relative to it); the wide-screen squaring (aspect ≠ 1, unordered too)
  takes the width from v2 − v0 and the height from v1 − v0 — the upright layout's — and is applied to the turned quad
  as well.
- `FUN_004c63e0` (add, clamp to [0, 1]) returns 1 only when it clamps: landing on 0 or 1 exactly, or NaN, returns 0.

Checked 2026-12-23: read. Felghana: twins `0x4194c0`, `0x419ee0`.

## 30. The text window's hide toggle swallows its sub-step; the emotion balloon's kind is unchecked

From the asm (2026-10-17):
- GoWndText's update `FUN_0049e700` (`src/gwndtext.c`): while 0x579d04 (script flag 143 of 0x579ac8; every map load clears it) is set, button 0x4000 pressed (the window ending
  hidden), or any sub-step while hidden, tail-jumps to the input clear `0x4d3bc0`: that sub-step stores no HUD dim
  (0x57a10c) and queues no record — including the 0x12000 press that un-hides it. The fade-in takes no input until the
  fade reaches 1; the reveal ticks sound 12 on every 5th sub-step (`++tick > 4`, signed).
- GoEmotion's update `FUN_0048d800` (`src/gemotion.c`): the kind (+0x164) indexes three .rdata tables unchecked (a kind
  past 3 reads the neighbouring .rdata: PORT-DEBT emotion-kind-range); death returns before the draw; frozen or not on a
  whole sub-step it still draws with the last alpha and uv; only x, the top y, the colour and the uv of its four
  vertices are written (the rest stays the constructor's zeros).

Checked 2026-12-23: read; corrected (what the switch is).

## 31. The dialog clears the input on every sub-step it runs, and fades at a fixed rate

GoWndDialog's update `FUN_0049b390` (`src/gwnddialog.c`, from the asm 2026-10-17): unless a pausable dialog is frozen,
the input is cleared on every sub-step, whole or not (not in the sub-step it dies); its fade moves by 0.075 per whole
sub-step, not scaled by the pacer's step (GoWndText's is); a picked line's label is copied to 0x5a1d50 only when non-empty
(the old label stays); a dismissed dialog can still be picked in the sub-step its reveal completes; the fast reveal is
held bit 0, not the confirm keys; a no-select dialog forces its hover on, so 0x10000 confirms anywhere; the mouse's line
tests differ at the left edge between the first sub-step taking input (cur_x < ftol(edge)) and a moved mouse
(edge ≤ (double)(cur_x + 16)).

Checked 2026-12-23: read. Felghana: twin `0x4c2240` (partly the same code).

## 32. GoXx's puff ages a clock its draw never reads

GoXx sub 19's update `FUN_004a7250` (`src/gxx.c`, from the asm 2026-10-17) is sub 0's (`FUN_004a7bf0`) at other offsets — a
delay +0x16C, its age +0x170, drag +0x174, death at +0x184 (sub 0: +0x170, +0x178, +0x17C, +0x18C) — yet both queue the
same draw, `FUN_004a47c0` (rfx.c), which phases its alpha and size by +0x178 and +0x18C (sub 0's): the puff's update never
moves the clock its draw reads. Sub 19's depth key is the plain one (each axis ftol'd), sub 0's the halved one (ftol(2·d) / 2).
Sub 4 (the floor pattern) clamps its triangle count to the scene list's room, so its "no room" branch (a memcpy to NULL)
never runs; at none left it dies.

Checked 2026-12-23: read (clock, draw, depth key); sub 4 not read again. Felghana: twin `0x4e2b80`, not compared.

## 33. The push-apart's contact list is keyed on the pushing actor's own volume

GoActor's push-apart `FUN_0044c4b0` (`src/gactpush.c`, from the asm 2026-10-17) asks the contact list 0x46ca80 about the
actor's OWN volume (this + 0xA0), not the other object's (the hit test 0x46ee90 passes the attacker's): with a non-zero tag
(+0xC4) the first push stores it and every later push by that actor is blocked while the entry stays; with tag 0 each push
writes the id into the first free slot, which stays free. Off another actor both move along the x87 cos / sin of the angle
(strength push_k × 0.7, at least 0.025); off a mesh or a boss only the actor, by the 256-entry cosine table at
ftol(angle × (float)(128/π)) (× 1.05), its velocity's x and z zeroed — except the fifth boss (x87 cos / sin), whose single
volume is tested once per set slot of nine.

Checked 2026-12-23: read; the fifth boss's branch not read again.

## 34. The volumes' overlap test adds a bare cosine to a radius

`FUN_0046c450` (the overlap of two chains of spheres and vertical cylinders, `src/gactpush.c`): a sphere past a cylinder's
cap by t (≤ the sphere's radius r) overlaps when (the cylinder's radius + |cos atan2(t, r)|)² ≥ the xz distance² — a unit
cosine added to a length, not r·cos. Two spheres report their squared distance as the depth, every other hit 0.

Checked 2026-12-23: read (`fabs`, `fadd` radius, square). Felghana: twin `0x479ed0`, not compared.

## 35. The actor's sprite: quarter-colour copies, a shared key, an unclamped negative tint

GoActor's draw step `FUN_00452c10` (`src/gactdraw.c`): the half-colour copy on layer 6 is made only when its record allocates,
but the paired frame's copy is then copied from it whether or not (stale when the first allocation failed), queued, and
halved again together with the paired quad after both are queued (a quarter-colour copy the next frame sees); that copy's
key0 is also the main sprite's (its own sequence number is drawn first). The added colour (the floor's tone, the blend,
the tint's pulse) is clamped only above 255: a negative channel ORs its sign bits over the others. The shadow is cast when
the sprite is culled too, with the previous frame's alpha.

Checked 2026-12-23: read (the copies, the clamps); the culled shadow not read again.

## 36. 0x579984 / 0x579988 are the footprints', and a splash is silent in one map

The actors' upkeep `FUN_0044b810` (`src/gacttick.c`, from the asm 2026-10-17): while 0x579984 counts (a white GoXx floor sets
it to 55) every actor's ground kind is 10 and it leaves 2 × 0x579984 footprints in 0x40ff00 — overwriting the floor's own
0xffffff in 0x579988, the footprints' colour (also 0x101820 when an actor walks out of water, a coloured floor's rgb). The
water (0x579944 == 1): a probe 50 up from the feet less 0.25 sets wading (0.35..2 deep) and under (over 1.1); a splash's
sound is skipped in the map named "s_05\s_0550\" (looked up by name on every splash, 0x440b30) unless 0x579d1c or 0x579cd0
(script flags 149 / 130); mode 2 (everything under water) has no writer in this build (0x579944 is only ever set to 0 and 1). A push along the heading (+0x4C4 calls) is in view space only
for the player. GoXx sub 18 (the spring, `FUN_004a19d0`) heals the partners to full whenever the player stands in it.

Checked 2026-12-23: read (the footprints, the writers); the spring and the wading depths not read again.

## 37. Every object hit draws the critical roll; the fifth boss's guard reads the player's yaw

The hit test's object branch `FUN_0046d370` (`src/ghit.c`, from the asm 2026-10-17) draws `rand() % 100` (`0x40cfa0`)
for the critical on every new contact before the damage is known — zero-damage hits, mesh hits and hits whose owner can't
crit all advance the generator. The critical threshold is floor(0x579a78) + 1 compared signed (≤), so a rate of 0 still
crits 2 %. The fifth boss's parts ignore an actor's or a sword trail's hit while the boss's +0x254 and players[0]'s yaw are
π/3 or more apart (`FUN_004e5b90`), whoever the hitter is. GoXx sub 3 (`FUN_004a9a20`, a bouncing trail) casts its bounce
ray on every whole sub-step with up to 12 live sub-3 objects, every second above 12, every third above 20 — the bounce
depends on the object count; sub 5 (`FUN_004aaf70`, the lens flare) raises its peak twice per whole sub-step over its first 20 frames (+ 0.05,
then + 0.05 × the step, capped at 1).

Checked 2026-12-23: read (critical, guard, bounce); the lens flare only in part.

## 38. The turn snaps from a rate of π; the floating AI never takes its bob out

The turn `FUN_004e5c00` (`src/gmath.c`, from the asm 2026-10-17) returns the target outright (normalized by `FUN_0046f570`)
when the rate is π or more, or the heading already equals it; else it compares from ± rate against the target with its own
inlined wraps and takes the nearer (from − rate on a tie or a NaN), or the target once the rate reaches the remaining
distance. The normalizer maps π itself to −π (fmod(x + π, 2π) − π). The AI's hover `FUN_004537e0` takes last frame's bob
out of the height before stepping it toward ground + offset and puts the new bob back; the float over water `FUN_00453920`
skips the taking out, so each frame's step starts from a bobbed height. `FUN_00455c10` (the idle) relies on its callee
`0x4537e0` keeping ECX and EDX (LTCG): it stores EDX = 0 after the call. The wander `FUN_004554b0` defaults its box to
±3 only when all four x / z bounds are exactly 0; its pause / walk timer is 90 + (rand / 256) % 240 frames.

Checked 2026-12-23: read (turn, hover, float); `0x455c10` and the wander not read again. Felghana: the hover's twin `0x43ab80`.

## 39. The octree's segment test mirrors its crossing point and inverts one face

The ray casts' broad phase `FUN_004e9090` (`src/gcast.c`, from the asm 2026-10-17) tests per axis only the face the segment
p → q points at, and only when p and q straddle its plane; its parameter is (p − plane) / d — negated — so the point it
checks against the face's rectangle lies mirrored behind p, and the z max face's check is inverted (a hit when the point is
outside both the x and the y ranges). The octree can thus skip a node the segment crosses or accept one it misses; the end
point test `FUN_004e8d10` runs first. The triangle cast `FUN_004cd0e0` resets t to FLT_MAX on every mesh but keeps the
earlier record and hit point when the mesh has no hit; after a cast the ray's ends and direction stay in the last mesh's
local space. A degenerate triangle's normal is (0, 1, 0); each triangle is tested once per cast (its mark byte).

Checked 2026-12-23: read (`0x4e9090`); the triangle cast not read again. Felghana: twin `0x526c30`, not compared.

## 40. The yaw's turn wraps upward twice; a hover's sine is thrown away

The yaw's turn `FUN_004e5f10` (`src/gactidle.c`) steps by rate (the long or short way round by the 16384-step angles of
current and target) and then compares the sum with +π twice: above π it subtracts 2π, below π it adds 2π — a turned yaw
lands in (π − rate, 3π); the cosine table and the next call's normalization hide it. The motion select `FUN_0044d380`
stores unk_478 = −1 under water and overwrites it with 3 straight away; the hover `FUN_0044cfd0` calls its fsin wrapper
once and discards the result.

Checked 2026-12-23: read (the double wrap, unk_478). Felghana: twin `0x523af0`.

## 41. AniScript: the dry run tests a flag's index for zero; script locals are unchecked

The motion channel's AniScript (`src/gmotion.c`, from the asm 2026-10-17): in the dry run `FUN_00402980` the divide /
modulo by a flag (funcids 197 / 199) tests the flag's index, not its value — index 0 throws, a zero value faults on idiv;
the step `FUN_00404790` tests the value. Funcids 31..34 address the locals at chan + 0xC0 + 4i unchecked, and `FUN_00402220`
maps flags above 0x17F to chan + 4i − 0x540. The point effects `FUN_00403530` / `FUN_004035e0` and the sound
`FUN_00403ec0` compute the cos / sin of (operand degrees + yaw) and discard both. The start `FUN_00405d30` throws "AniScript
infinite loop? … CurMark%d" (no colon) on its 102nd step.

Checked 2026-12-23: read (dry run, step, flag map, message). Felghana: the dry run is the same code (`0x4027a0`).

## 42. The sweep: one mesh's push feeds the next; a long move can skip a leaf

The collision sweep `FUN_00437020` (`src/gcast.c`) sweeps every live mesh from the original world start along the previous
mesh's push (each mesh overwrites the result; live[0] is never distance-culled); AL is 1 only when the final push is exactly
(0, 0, 0). Its octree walk `FUN_004e9620` only asks whether either end lies in the leaf's box grown by r (no crossing test
as the ray's has), so a long move can pass through a leaf unseen. In the slide `FUN_004ce4d0` the crease case uses the
componentwise product |B × A| ⊙ move, not a projection onto the crease (a degenerate crease slides straight up by |move|);
`FUN_004cca70` scales a triangle's len (twice its area) by s, not s²; `FUN_004ccdb0` returns (edge start, the corner off
the edge), so the edge contact builds on the other side at that start vertex; `FUN_004cc6f0` clamps to b when the
segment's length is below d² (a length against a squared projection).

Checked 2026-12-23: read (the leaf test, `0x4cc6f0`); the slide and `0x4cca70` / `0x4ccdb0` not read again.

## 43. The chase keeps a pending breadcrumb on the target

The AI's chase `FUN_00454310` (`src/gai.c`, from the asm 2026-10-17) keeps up to four breadcrumbs (gai +0x6D4, count +0x704).
While the target is visible from the last crumb (or the actor) the slot after the last crumb follows the target's position;
the moment the ray to the target is blocked the count goes up, committing that slot as a crumb; a fifth crumb drops them all
and reports the target lost. A clear ray straight from the actor drops every crumb. The first crumb is consumed once the
actor's position less its hover offset is within 1.25 of it (1.5625 squared). Its last three arguments are unread.

Checked 2026-12-23: read in part (count, slot, the drop at the fifth, the clearing).

## 44. The enemies' hover jitter always adds 0 but draws a number

Per-enemy AI routines (`src/genemy_a.c`, `src/genemy_b.c`, from the asm 2026-10-17): the hovering kinds (0x457e70, 0x460a30,
0x4680e0 and others: 14 such lines) add (rand % 50) / 100 to their hover offset — an integer division before the fild, so 0 every time; it still costs
a generator draw and turns a −0 offset into +0. 0x461520's "within 0.9, no roll" lunge is dead code (the 2.25 test before
it always returns). 0x457400's riding state toggles flags16c bit 24 when it drops off (its twin 0x461d80 clears it on
entry); the boss 0x45f270 hops on two hard-coded arena points ((0.234, −9.825), (1.474, −10.206)) or when the player stands
0.75 above it. Several kinds come in byte-identical pairs differing only in constants (0x461b30 / 0x469480,
0x466890 / 0x466d70); every routine's enemy record index is its template state − 3.

Checked 2026-12-23: read (the jitter, `0x461520`, `0x457400`, `0x45f270`); the pairs and the record index not.

## 45. Enemy AIs: dead rolls, a dead turn, a NULL target, a self-kill that keeps running

From the per-enemy AI routines `src/genemy_c.c` / `src/genemy_d.c` (from the asm 2026-10-17): the "random" script angle
`FUN_00446eb0` is 45 × ((u15 >> 16) % 7) — always 0 — yet draws a number; 0x464360's phase 1 sets the turn's wait to 1
right before `FUN_00453770`, so it only counts down and never turns; 0x464360 / 0x468450 start a new attack (a new id from
0x56ec80) every frame; 0x464680 kills itself on touch bit 5 and keeps running on the dead actor; twin 72 (kind 0x53) gets a
NULL target from `FUN_004540b0` and dereferences it when player slot 1 is empty; 0x4663c0 / 0x467250 aim with y = own y −
own y (every shot horizontal) and 0x4663c0's defence is 999.9 except while attacking; 0x4632e0 normalizes the constant
(0, −1, 0). The enemy stats `FUN_0042f5e0` index the difficulty tables from 1 (entry [0] belongs to the previous group) and
compare the tint against −1 dead.

Checked 2026-12-23: read (`0x446eb0`, `0x464680`, the 999.9, the constant normal); the rest not.

## 46. Enemy deaths: endings that rerun every frame, a stalled fade, drop odds

The AI pre-step / hit reaction / death (`src/gaistep.c`, from the asm 2026-10-17): with BloodyEffectLevel above 1 an idle
enemy runs its sight checks even when its target is dead. Kinds 52 / 79, 16 / 70 / 81, 39 / 80 and 58 rerun their boss
ending every frame they lie dead (hud_set, the script flags; 58 the all-fall `FUN_0042e590`), kinds 57 and 72..74 only on
the first; the death counter of kinds 73 and 74 is reset to 2 every frame after the first, so their fade stalls at alpha 237/255; kinds
82 / 83 and 76..78 set alpha to 255.0 (its range is 0..1) and 76..78 flip collision bit 7 rather than set it. The death's
1200-frame counter (+0x798) counts down but nothing reads it. A drop happens when (min(0.05 × juggle hits, 0.5) + 1) ×
(the target's stats +0x10 × 0.1 + 1) × the record's rate > rand % 100. A state change whose ray back to the spawn point is
blocked moves the spawn point to the actor for good.

Checked 2026-12-23: read (the endings of 72..78 and 82 / 83, the counter); corrected (kind 73 too); the drop formula not read again.

## 47. Each of the three heads is invulnerable to one sword; thieves carry their loot

From batch C1 (`src/genemy_e.c`, from the asm 2026-10-17): the three heads (0x45beb0 / 0x45c560 / 0x45cc60) set their DEF
to 999 on every call while one certain sword is worn (65: sword 2, 66: sword 1, 67: sword 0) and to their own value under any other; 67's turn attack tests a double
π/4 where 65 / 66 test a float π/12, and its heal shot is owned by the healed ally. The two thieves (0x45b670 / 0x45fa20,
byte-alike) take a quarter of the gold and Emel when touched and keep it in gai +0x790 / +0x794, which their death pays
back. The bomb's fuse is 200 / 175 / 150 frames by difficulty.

Checked 2026-12-23: read; corrected: the first text had it the wrong way round. The thieves and the bomb not read again.

## 48. The last enemies: a hard-coded homing point, a boolean timer; sounds load once and leak

Batch C2 (`src/genemy_f.c`, from the asm 2026-10-17): the homing bomb 0x462250 homes on the fixed map point (0, 6.5, 96.5)
and takes its blast effect's 0.0 argument from a leftover x87 zero; the summoner 0x45d3d0 writes a boolean (d ≥ 8 or NaN)
into its second ring's timer, so that ring fires only after the motion-3 path, and its AI state 1 calls the state-2 reset
0x453730; the wardens (0x45dc50 / 0x4657f0) keep their initial DEF in gai +0x728 (others' turn0) and are DEF 999.9 while
any kind 36 lives; the spinner bosses compare their kind count unsigned, the summoner signed; the healer 0x46b910 indexes
.rdata 0x531634 / 0x531628 by difficulty unchecked and its heal shot is owned by the healed ally.

The sound effects (`src/gsound.c`): an effect loads once — its record's name is overwritten by the wave's path and flags
0x80 / 0x8000 stop a second attempt; both loaders `memset` their wave object with size 0, so a missing file makes the
cleanup `delete[]` stack garbage; 0x4d5370 marks the bank pending even when no slot was free (0x4d53f0 doesn't); the
restore loop retries forever on any non-zero Restore result and re-uploads only voice 0; 0x4d69b0 never frees an earlier
voice array; with hardware 3D for static buffers only every effect buffer turns static and loses CTRLFX.

Checked 2026-12-23: read (the homing point, the boolean timer); the sound half not decided.

## 49. The effect spawner: a scale that reads 1, the wrong pool's limit, a √2 ring

The effect spawner `FUN_00429a20` and its setup (`src/geffect.c`, from the asm 2026-10-17): the placement `FUN_004281f0`
copies the scale to +0x16C and the setup `FUN_0042a680` then overwrites it with (1, 1, 1) — the matrix keeps the real
scale, anything reading +0x16C (a GoXx's k, a GoParticle's hit radius) sees 1. The spawner refuses when GoParticle's pool
is full, not GoEffect's. `FUN_0042a680` compares ids 0x5E / 0x3B on the low byte but indexes the table with the whole int.
The particle ring `FUN_00427c80` places x = r(cos − sin), z = r(cos + sin): a circle scaled by √2 and turned 45°.
`FUN_0042a370` keeps trying allocations on a full pool and counts only the particles made. `FUN_00429440` turns a negative
scale into its reciprocal. The id 12 / 60 GoXx spec writes pos.y and overwrites it with 0.25.

Checked 2026-12-23: read (scale, ring, reciprocal, pool limit); the rest not. Felghana: the ring's twin `0x40d390`.

## 50. Damage: the HP copy gets the max, the gauge cap reads one row on, a doubled rumble

The combat damage chain (`src/gdamage.c`, from the asm 2026-10-17): `FUN_0046c7a0` writes the player's max HP, not the new
HP, into players[0]'s stats copy whenever HP changes (the stats update hides it later); the boost gauge `FUN_0044fea0` caps
at the level table's [n] + 1 — one entry past the sword's row, 3000 — while the HUD shows [n − 1] + 1, 3001; the rumble
`FUN_004d3dc0` starts the new effect twice when one was already playing; the player's damage roll `FUN_0046cfd0` never
reads its minimum and, with a tint byte (stats +0x31) other than 0xFF, forces the roll to 0.5 (a 50 % 0 or 1); a player
hit's knock-back angle is measured from a point 65535 × the distance behind him along his heading — effectively his
heading. The damage itself: pow(STR, 0.66) × (STR − DEF × 0.98 + 10 + atk) / 22.92 (crit +10 STR, status bit 5 −5), the
resistance, the minimum, a floor with a chance of +1, at least 1 on Hard / Nightmare while DEF < 999, × 2 on a crit.

Checked 2026-12-23: read (HP copy, gauge cap, rumble, formula, forced 0.5). Felghana: the HP routine is the same (`0x47a390`).

## 51. Dropped items: a fixed ground cast, a stats call every sub-step at the Emel cap

GoXx subs 1 / 23 / 26 (`src/gxx.c`, from the asm 2026-10-17): an item that lands after skipping its ground ray always casts
the late ground ray at col_a whatever its bit 1 says; in Catastrophe mode the instant-use items set count[slot] = 0 even
for slot −1 (pstate +0xF4); with Emel at its cap the item isn't taken but the Steam / Galaxy stats call 0x4c03c0 still runs
every whole sub-step while the player is in reach; the player's reach is an ellipsoid (Δy × 0.66667) and the sword check
stops at the player's first GoLocusSword; kind 2 builds its move ray every whole sub-step and never casts it. The river's
wakes (sub 23) sit at a hard-wired height −1.25 on a map-specific 82-point table, the second wake's z lerped from the
already shifted z and shifted again. The mirror (sub 26) writes material +8 = 0 and at once 0x5076.

Checked 2026-12-23: not decided: only the constant 0.66667 was found again.

## 52. The view cone takes the root of a length

The enemies' view-cone test `FUN_00456210` (`src/rview.c`, from the asm 2026-10-17; the template's `FUN_00456380` with the
camera's eye, direction, distance and fovy · 0.7778): it takes d = p − eye's length through the table root (`FUN_00403940`,
already |d|), compares that length with r² (inside when not above, NaN too), then takes the table root again and divides
dir · d by √|d| × the camera's distance before the acos — the "cosine" is not one, and the cone's width grows with the
distance (past a cosine of 1 the acos is NaN: outside); its r / √|d| feeds the atan. The player's live step `FUN_00452550` compares the input slot's angle with the heading
to drop a reversing walk but passes the cursor's angle on when the mouse steers.

Checked 2026-12-23: read (`0x456210`).

## 53. GoXx creation: a shuffle that isn't, a blow's light frozen at the first, decals counted before they exist

The GoXx makers (`src/gxxnew.c`, from the asm 2026-10-17): the item drops' reshuffle `FUN_004a8460` swaps [r mod n] with
[((r mod n) >> 16) mod n] — the second index is 0 below 65536 ids, so every swap is with the first. Sub 10's blow
`FUN_004ae9d0` sets its light's keys behind a function-static guard: every later blow keeps the first blow's sword-level
brightness and duration. The puffs `FUN_004ab970` toggle 0x5b9050 in mode 1 and never read it. The splash `FUN_004aa710`
still splashes when the col_b and col_c hits are at equal heights (or NaN). The decal set-up `FUN_004aa2c0` counts the
decal live (+1 in sub 4's count) before its ground ray; without a hit the decal dies but stays counted.

Checked 2026-12-23: read (shuffle, first-blow guard, toggle, decal count); the equal-height splash not. Felghana: `0x4e52e0`, not compared.

## 54. The C runtime's math: SSE2 under every control word, atan's float π/2, EDOM on NaN

MSVC 2008's `__CIacos` / `__CIasin` / `__CIatan` / `__CIpow` / `__CIlog` (`src/crtm.c`, from the asm 2026-10-17; checked
with `rhost.py crtcheck`, 238.6M inputs): the stubs take Intel's SSE2 bodies whenever `__use_sse2_mathfcns` is set, MXCSR
masks every exception and the x87 control word's low 7 bits are 0x7F — the precision bits are not checked, so the in-game
24-bit word 0x007F still runs them, and acos / asin / pow / log return the same doubles under any precision. atan's tails
finish on the x87 at the caller's word: at 0x007F, |x| ≥ 1.633e16 (and ±∞) gives ±(float)π/2, and 0 < |x| < 2^-27 gives x
rounded to 24 bits. Any NaN operand sets errno EDOM in all five; pow(NaN, ±0) and pow(1, NaN) return NaN with EDOM (C99:
1), pow(±1, ±∞) 1 with EDOM, pow(±0, ±0) 1 without the error handler; underflow leaves errno; log(−0) is −∞ with ERANGE.
errno lives in the CRT's per-thread block on the heap — no game code reads it.

Checked 2026-12-23: not read again; rests on `rhost.py crtcheck` of 2026-10-17.

## 55. The shadows: a dead blob fallback, a squared alpha, a skewed tilt

The ground shadows (`src/gshadow.c`, from the asm 2026-10-17): `FUN_00431990`'s decal fails only when its triangle list is
full, and the blob `FUN_004307e0` then needs two more triangles — so the fallback never draws. The blob squares the
colour's alpha (alpha² × fade) unless the list's mode bit 3 is set, and advances the list's count by 2 before testing the
vertex pointer (a NULL buffer leaves the count moved). The tilted blob is a skewed quad: x from A.x only, z from B.z only, y
from A.y ± B.y. The decal's height window undoes only the mesh's y translation, not its rotation or scale; its u / v come
from local-space corners, its alpha from world y (mirrored above 1, its byte from the float bits of a + 1). Every gathered
triangle is marked, the ones the window rejects too.

Checked 2026-12-23: read in part (the room test, the mode bit); the blob's corners not. Felghana: twins `0x416d60`, `0x415bd0`, not compared.

## 56. The player controller: fixed turn rates, a per-call walk clock, an alloca'd talk sort

The player state `FUN_00450ad0` and its subtree (`src/gplstate.c`, from the asm 2026-10-17): turning uses fixed rates 0.35 /
0.18, not × turn_rate as the actors' motion select does; walk_t grows by 1.0 a call, not by the step; in dash phase 1 a
timeout resets to 0 but a released stick on the same call bumps it back to 1; the sword switch's effect yaw snaps to 45°
sectors; item 21 checks the status timers only at full HP; an airborne run is × 0.6 unless attacking, locked or in one of 14
listed motions; 0x450ad0 and 0x4501a0 store into their own argument slots. The talk `FUN_0044dea0` sorts candidates by
ftol(d²a − d²b) (squared distances within 1 compare equal: qsort's instability decides) and, once a script start fails,
starts the rest anyway and returns 0. The statuses `FUN_004506b0` test the floor with % 30 then % 10 (the second always
passes) and never count status 0x20's timer down. The skin `FUN_0044eb00` reads 0x531150 for sword −1: 13, the swordless
archive.

Checked 2026-12-23: read in part (the skin's table, the swordless 13); the turn rates and the talk sort not.

## 57. Projectiles and particles: an orphaned effect, a helper's stats, life that counts away from 0

GoXx's projectile set-up `FUN_004b1a10` (`src/gxxnew.c`, from the asm 2026-10-17): with kind b 14 its first effect is
spawned, then never attached or stored; with b 7 / 8 +0x160 (the owner) is replaced by the sub-16 helper, so the effect takes
the helper's stats (GoBase defaults, DEF 999), not the shooter's. Sub 16's set-up `FUN_004b75f0` with more than one volume
starts its chain loop at its own volume, overwriting the spec's radius with 0.5. The floor decal's clip `FUN_004a2dd0` reads
+0x1AD, which no code writes (its 0.4824 weight is dead).
GoParticle's step `FUN_0042a760` (`src/gparticle.c`): on the flag-bit-1 path most curves use their first two keys inline,
whatever their key count; homing mode 2 moves by f64 × speed × (1 + def+0x8C4) without the step; a particle whose life went
negative (the signed random draw in `FUN_004294c0`) counts away from 0 and never dies of age; the jitter clamp is symmetric
only for a positive limit; a homing period of 0 faults retail's idiv.

Checked 2026-12-23: read (the kind 14 effect; no store to +0x1AD by displacement); the rest not.

## 58. Items and statuses: a mask tested whole, a capped heal shown uncapped, a game over shown once

The player's statuses and items (`src/gplitem.c`, from the asm 2026-10-17): `FUN_0044f620` tests the whole inflicted mask
against the active statuses, not each bit — inflicting two at once while one is on skips the other's aura and sound. An
item's use `FUN_00446590` shows the item's full power as the heal number even when the heal is capped (a companion at full HP
gets 0; the player 0 only when `hp_add` fails); item 21 fills every sword's boost gauge by switching `pstate.sword` 0..3
around `boost_add`, and outside Catastrophe mode heals max HP and cures every status. The game over `FUN_00437790` dims toward
0x3eaaaa9f (not 1/3) at 0.01 a step and shows once: it reuses the exits-off flag 0x577d05. GoWndDialog's layout counts only
lines 1.. (each + 4) plus 8, leaving the message line's height out. GoPopup's vertices keep new[]'s garbage y and colour until
the draw writes them. The revival's effect 251 is attached at (0, −1, 0) in the player's frame.

Checked 2026-12-23: read (the whole-mask test, the game over's flag); the heal number not.

## 59. Actor creation: a speed computed then overwritten, a patrol pick that always returns 0

GoActor's creation and placement (`src/gactnew.c`, from the asm 2026-10-17): the init `FUN_00449d20` computes the enemy
record's walk × base into the speed and overwrites it at once with the kind's (only the record's hover test survives); the
patrol pick `FUN_0044b650` draws random numbers until one differs from the last pick, then discards it and returns point 0
(the draws only advance the generator); the spawn `FUN_00453bf0` stores its wander box inverted on x (min 3, max −3); the map's
placement `FUN_0043f670` never checks its pool slot (a full actor pool faults in `FUN_00448fb0`) and the player's placement
never checks that "CAST_ADOL" was found; both spawns pass the kind number to the id allocator as the wished script id.

Checked 2026-12-23: read (the patrol pick, the wander box). Felghana: the patrol pick has it too (#100).

## 60. Skeletal animation: a chained motion blends at the old rate, a one-key "loop" that sticks

GoMesh's animation step `FUN_004e8850` (`src/ranimstep.c`, from the asm 2026-10-17) takes the motion's record once at its
start: chaining to the next motion in the same call still uses the old motion's blend rate. Its backward branch runs whenever
last ≤ first, one-key motions included — there the loop case (−2) sets the time to last instead of looping. The AniScript's
projectile handler `FUN_00403f30` gives kind 0xBB an absolute y of 1.0 (not the actor's height); kind 0x22 bumps 0x56ec84
and computes its parity, then never uses it.

Checked 2026-12-23: read (both loop branches, the rate taken once). Felghana: the same code (`0x525fa0`).

## 61. Sub 11's aim: cos twice, a boss table read through the wrong slots; the sword trail stops on a full pool

GoXx sub 11's set-up `FUN_004b0680` (`src/glocus.c`, from the asm 2026-10-17): its targeting point is pos + 2·(cos h, 0,
cos h) — `fcos` twice, so z uses the cosine; boss 4's parts are tested through .rdata 0x534d3c {0, 1, 13} but measured and
recorded as slots 0, 1, 2 (slot 13 live with slot 2 empty reads a NULL object); that point only
decides who is on the list (actors with +0x3AC set: 100·d² < 0x3840, 12 units; the bosses' parts whatever their distance); the
chain itself measures from where it stands. Each chain pass stops at the first record it already stands on (100·d² = 0 as an
integer), rules it out (INT_MAX) and leaves the later ones' distances from the previous step. A candidate so far that 100·d² ≥
2³¹ becomes INT_MIN: on the list, and taken for one it stands on. GoLocusSword's update `FUN_0048dfd0` returns at once when the GoXx pool fills during its drifting
sparks: the trail isn't drawn that frame and its point isn't updated.

Checked 2026-12-23: read; corrected: what the shifted point and "within reach" mean. Felghana has the aim (`0x4f4ee0`, `fcos` twice through `0x4a73b0`; one candidate, the player) and the sword's early return (`0x4b2e40`).

## 62. The interpreter's helpers (half B): missing NULL checks, a level-0 loop of 2³²−1, a leaked record

The script interpreter's callees (`src/gscr_*.c`, from the asm 2026-10-17): 0x494b90, 0x496f60 and 0x496f90 dereference an
actor / window without a NULL check; boss 3's motion-done test reuses boss 2's code and reads +0x200; GoMesh's constructor
wipes its own animation controller's identity matrix; the exits' load 0x4402c0 leaks its record copy when the entry table is
full; setting level 0 (0x42f310) loops 2³²−1 times; 0x495cb0 sets reach to max(reach, speed); the HP achievement 0x4c01c0
reuses 0x57a020 (the stats update's level-up HP) as a flag.

Checked 2026-12-23: read (each function named). Felghana has the leak (`0x424050`, the same code).

## 63. The interpreter's helpers (half A): a negative face, one fog zone's flag for all, a table read past its end

The script interpreter's callees (`src/gscr_*.c`, `src/rterror.c`, from the asm 2026-10-17): the text window 0x497190 gives
speaker kinds below 86 outside its special list a face of kind − 86 (negative; the player −73); every positioned fog zone of
the .sfo loader 0x43f2e0 takes its keep flag from the first record; the RuntimeError text 0x4c3f70 reads codes
0x80FF0011..0x80FF0020 past its 16-entry name table (the floats after it as pointers) and always overwrites its named phrases
("Failed." …); the escapes 0x49d960 turn \t into a space and \x0 into the first name's first character + NUL; with all 64
camera regions taken 0x439200 writes the new one at index −1; 0x443e10 computes an angle's cosine / sine and drops both;
0x446d90 passes the integer 1 as a float argument (read as a byte flag); 0x494c50 compares the script id, not the kind,
against 13; the .sbe loader 0x43f980 loads its file and discards it unread.

Checked 2026-12-23: read; data: none of the 26 `.sfo` files with several zones mixes the flag, so that slip shows nowhere.

## 64. GoXx subs (part 1): a wrapping wait, a blame for everyone, matrices over GoBase's fields

GoXx's sub updates (`src/gxx2.c`, from the asm 2026-10-17): sub 2 (homing) counts its wait byte
+0x190 — never set — down every whole step it doesn't home (wrapping), walks back over its trail ring n times discarding
the result, and on reaching the player attributes the hit to every kind-72 / 57 actor (one effect each); sub 10 stores the
drop as vy, then −0.75, then 0 (the clamp dead); subs 9 and 7 write their D3D matrix over GoBase fields (9 at +0x20: its
translation lands on pos and +0x5C becomes 1.0; 7 at +0x60: onto vel); sub 27 casts its ray along twice the step's
displacement; sub 28's mist spawns between the camera and its look-at point, and +0x180 is written but never read; sub 9
takes the draw sequence number only when its record allocates, sub 7 before allocating.

Checked 2026-12-23: read; the wait byte +0x190 is not written by sub 2's set-up `0x4a89f0` either.

## 65. A map start's entrance record is mostly stack garbage

`FUN_00498940` (thiscall on a title / demo window, its end; callers: the title's step `0x499cb0`, a movie's set-up `0x498da0` and
step `0x499a80`, the two time-attack modes `0x499200` / `0x499250`, and `0x4989e0`, called by the time attack's overlay `0x4a0ad0` alone; a
save's load is #73) writes only `+0xC` (yaw 0.0), `+0x10`
(0) and the byte `+0x14` (mode "" ) of its 100-byte local, then copies all 100 bytes to the entrance record `0x5796a0`.
The map change copies the record into the visit block `0x5798cc` (spawn xyz, yaw, arg, mode[0x50]) and the checkpoint
`0x578cb8` enciphers that: stack garbage (pointers, `0x400`, stack addresses — `0x58ff…` from retail's stack, `0x587e…` when
port code ran at that depth) sits in spawn z and the mode string's tail. Measured (time-attack, 2026-11-18): zeroed vs raw,
frame and RNG equal; at f830 the visit's tail differs, at the end only ten dwords of the checkpoint's cipher text
(`0x578d70..`). rhost zeroes
the local after `push esi` (`0x49894f`; uninit-fix).

Checked 2026-12-23: read (the function, the callers: corrected); the measured values not measured again.

## 66. The time attack's leaderboard pages past its end; the stage advance's records

GoWndZzz's update `0x4a0ad0` (`src/gwndzzz.c`, read from the asm 2026-11-18; Steam only: never under rhost): a leaderboard's
"next" moves the page on and resets it to 0 only when `entries − 15 × page` is negative (tested `< 15`, then `< 0`), so with a
multiple of 15 entries "next" from the last page shows an empty page first; "prev" from page 0 goes to `ceil(n / 15.0) − 1`
through doubles. The stage advance `0x4a0a20` notes the worn sword's low byte at `0x577cf5` before anything else, and a
single boss's run (`0x578c12` non-zero) records its stage (`0x49eef0`) then ends like "Return to Title" (`0x4a0980`: the
music out over 3000 ms, the title's map, a zeroed entrance record) without the time resets `0x436480` does, then writes the
records' file; `0x49eef0` is entered with the caller's ECX as its scratch slot (`push ecx`).

Checked 2026-12-23: read.

## 67. The time attack's overlay: Cancel drawn twice, two difficulty sources, a 64-bit divide for milliseconds

The title's time-attack overlay `0x49f300` (`src/rtitle.c` title_extra, from the asm 2026-11-19): with Steam, a leaderboard
whose find / download failed draws its error line, then "Cancel" at (212, 92) twice — once through `0x40c330`, once through the
shared tail — in the same colour (the "Loading leaderboard..." state draws it once). The overlay greys the difficulties by the
title's pick `0x578c0f`, while the records it writes (`0x49eef0` / `0x49efa0`) index by the player block's difficulty
`0x579c2c` — the same value on the title path. Record times are `1000 × frames / 60` through a 64-bit multiply and
`_aulldiv` (`0x4fa530`), truncated to 32 bits. The records' time format `0x49ee00` drops the hours field under an hour
(`mm:ss:mmm`), unlike `fmt_time` `0x4459a0` (`h:mm:ss:mmm` always). The overlay's gradient quad is its own function-static
copy (`0x5b8e90`, guard `0x5b8f00`) of the ranking's (`0x5b8f08`). The mode picker `0x499bb0` returns `0x49a7b0`'s AL (its
upper bits whatever EAX held), read by neither of its two callers that go on (`0x4995d8`, `0x499e95`; four more are tail
jumps from the difficulty picks).

Checked 2026-12-23: read; corrected: six callers. The "Unknown error." state draws Cancel twice too. Felghana's overlay (`0x4e0b80`) not compared.

## 68. The shop's quantity box is never asked for

The buy/sell box `0x420520` (updated from the shop step `0x49d0a0`, drawn by `0x420da0`, `src/rshop.c sh_qty`) has a
quantity mode (5: the count with "(1-N)" and price × count) beside its Yes/No mode (6), but nothing writes 5 into its mode
(`shop + 0x170`): picking a row in the buy list (`0x422190`) sets 6 directly — one item a purchase. Checked over the shop's
functions (`0x49d0a0` `0x422190` `0x420520` `0x422ad0` `0x423560` `0x4212c0`; decompile and raw asm) and in play (rd
leg-03, 2026-11-19: Croix's stall, every buy a Yes/No). The count path and the box's `+0x160` channel are dead in this
build; the port keeps them (retail parity) unverifiable by any scenario.

Checked 2026-12-23: read: no instruction from `0x420000` to `0x424500` or in `0x49d0a0` .. `0x49e000` loads a 5 to store; `0x4226e9` is the only 6.

## 69. col_c's sweep keeps the last mesh's space; a rider's state hides its shadow before dying

The sphere sweep at the meshes' col_c (`FUN_00437220`, `src/gcast.c sweep_meshes_c`; only GoParticle's `0x48fe50` calls it)
is the col_a sweep `0x437020`'s twin but for two things: it never puts the sweep's start back between meshes, so the distance
test that skips far meshes (past the list's first) measures from the start as the previous mesh's transform left it — in that
mesh's local space —; and it has no identity shortcut: every mesh multiplies pre × xform and inverts it (D3DX) even when its
world is the identity. GoActor state 27 (`0x4656f0`, the rider thrown off its parent: AI `0x465160`) is the template's update
but for one instruction: a dying actor first sets flags16c bit 0 (no shadow) — the port's form `AS_DIE1`. Its AI steps back
0.1 along the heading through doubles stored and reloaded (`fstp qword`), and bounces off col_c three times at most (the
counter `+0x718` past 2), × 0.3 per bounce.

Checked 2026-12-23: read (both sweeps side by side; state 27 against state 0x460160's update, one instruction apart).

## 70. The projectile: a pull toward the player's own height, a burst's axes drawn out of order

GoXx sub 17's update `0x4b2150` (`src/gxx17.c`, read from the asm 2026-11-19): b 10's pull
toward an attacking player measures its offset as (x − player x, its own y, z − player z) — the y never subtracts the
player's, so the pull's strength depends on the projectile's height; b 2 computes the player's offset and discards it; b 21
reads the player's y into its offset and overwrites it with 0 − its own; b 18's distance adds a constant 0 × 0; b 16's
burst draws its sixteen directions x, z, then y; b 6's stop stores the dispatcher's leftover `fldz` (0) into f10 / f11; the
bombs (b 7 / 8) hatch their actor facing the player by atan2(dx, dz) in degrees (the actors' heading), the rest of the update
turning by atan2(z, x) in radians; b 15 / 22 test the class by the vtable's slot 0 (`0x426bf0`, +0x10) before b 22 tints
its owner.

Checked 2026-12-23: read (b 2, 6, 7, 8, 10, 16, 18, 21; b 15 / 22 the virtual call only).

## 71. A NaN world's lights come from stack garbage

`FUN_004da020` (`rs_upload_lights`: light terms 4 and 2 into a draw's object space → c19 / c22) inverts the world
matrix into its 64-byte local with `D3DXMatrixInverse` and never checks the result. On a singular or NaN matrix the
native d3dx9_43 returns NULL and **writes neither the output nor the determinant** (measured 2026-11-20 on the desktop:
all-`ffc00000` input → NULL, output untouched; an all-zero input the same); the two `D3DXVec4Transform`s then read
whatever the stack holds. Seen in leg-04b's Zonplas fight (f33816 on, 39 frames in groups 45 apart): one mesh drawn with an
all-NaN world — identical in retail and port, so the state hash agrees — whose c19 / c22 came out `ffc00000` in retail and
`ffffffff` from the port's hook stack. The draw is invisible (NaN positions); only the D3D stream sees it. rhost's
uninit-fix zeroes the local after the prologue in every run (`0x4da029`); the port zeroes its `inv`.

Checked 2026-12-23: read; Felghana the same (`0x51a970`). What D3DX leaves unwritten was measured 2026-11-20, not again.

## 72. The screen channels' colour fade writes A R G R and measures by a fourth root

`FUN_00424ee0` (the channel step, every menu / HUD / shop channel each frame) fades the diffuse toward +0x30 and the
specular toward +0x34 at the speed +0x38. Each fade sums the four byte differences' squares, takes a step of
`speed / root` along them when the distance is past the speed, and packs the new bytes as **A R G R**: the low (blue)
byte gets the red's value (the packing ORs `ecx` = red twice; the blue difference is computed and only feeds the
distance). The diffuse's distance goes through the table root (`0x535f68`): it compares `√s` against `speed²` and steps
by `speed / s^¼` (the inverse root of the root); the specular's uses `s` itself (`s > speed²`, `speed / √s`). A fade's
last step lands exactly on the target (target written whole), so a fade that ends shows the right blue; mid-fade frames
carry red in the blue byte. Port: `src/rsprite.c` `rs_channel_step` / `fade_toward`.

Checked 2026-12-23: read; Felghana the same (`0x40b4c0`).

## 73. A save's load builds its entrance record from stack garbage

`FUN_0043ca80` (the save file's load: the title's Load, the pause menu's) fills a 100-byte stack record at `[esp+0x30]` —
the continue point (x, y, z), the yaw, `0x579c6c`, `"load"` — writing only bytes +0x00..+0x18, and copies all of it
(`rep movsd`, 25 dwords) into the transition's entrance record `0x5796a0`; the rest is whatever lay on the stack. The
same pattern as #65 (`0x498940`). The bytes reach gvisit at the map change and from there the next save file. rhost's
uninit-fix zeroes +0x19..+0x63 just before the copy (`0x43ce42`) in every run; the port's `sv_load` zeroes its record.

rhost note (2026-11-24): the uninit-fix stubs live on the fixed stub page, allocated in order with the hooks' stubs after
them — and retail keeps some of those addresses (the CRT caches EncodePointer's thunk per thread), so a new stub on the
shared cursor moved every pure state hash. Sites added after a corpus is blessed take the page's own area (`.own`).

Checked 2026-12-23: read; Felghana the same (`0x4213e0`, 0x5c3fa0).

## 74. The CPU detection reads the wrong leaves and keeps nothing it reads

`FUN_004ed790` (system start-up's first call) fills the block `0x5e6b50..0x5e6c2b` from CPUID and never asks leaf
0x80000001: the "extended features" dword `0x5e6c10` is leaf **0x80000000**'s EDX (on AMD the vendor's "enti",
`0x69746e65`), so 3DNow!ext (`0x5e6be6`, bit 30) reads 1 on any AMD and the AMD-MMX test (bit 22) passes by accident.
`FUN_004ecea0` (non-Intel) gates leaf 0x80000005 / 0x80000006 on that leaf's **own** EAX (the TLB words) being above the
leaf number, not on the max extended leaf; on the reference Ryzen 0x80000006's EAX `0x48002200` fails, so L2 stays 0
(when it passes, the L1 words are then overwritten by 0x80000006's top bytes). Intel: leaf-2 descriptors only, bytes 15..1
(AL and the validity bits ignored), and the brand string from the brand-index table (modern Intel: ""). Only `0x5e6bf6`
(SSE) is read anywhere — by the dispatch thunks `0x4e2e50` / `0x4e2e80`, whose pointers `0x56a088` / `0x56a08c` nothing
calls through; D3DX and the CRT detect for themselves. Port: `src/gcpu.c` (hybrid 2026-11-28: 20/20 = pure under rhost's
pinned CPUID).

Checked 2026-12-23: read; Felghana the same in the leaf 0x80000000 part (`0x5270e0`).

## 75. The resolve pass draws the frame's layers 0..11 twice, and the toad's draw is what stops it

When the scene's resolve flag `0x5e634c` is set (`rs_scene_reset` 0x4d9110 copies it from `0x5e62a8` each scene), the flush
`FUN_004dd9b0` first runs `FUN_004f17f0`: the resolve target / depth (`0x5e2790` / `0x5e2798`), a **depth-only** clear
(flags 2, the colour argument 0xFF000000 unused), the config's MultiSampleType (`0x5da348`) forced to 1 for the pass, then
`FUN_004f1330` walks layers 0..11 again exactly as the flush does — every record's callback, mesh, quad and triangle batch,
and the layer-5 triangle lists — re-checking the flag after each layer's gather (clear: the pass ends, no layer-5 lists)
and before each record (clear: the layer ends). Nothing in the pass clears it but a draw callback: the only one that does
is GoBoss5's (Lanaluna) `FUN_0047e2e0`, which on a set flag clears it and draws nothing. So in the toad's fight everything
sorted before its record is drawn into the resolve target first, then the whole frame normally; every type-0 callback before
it (the actors' HP gauges `0x452b00`, …) runs twice a frame. Without the toad's record a set flag would re-draw all twelve
layers. The pass keeps the quads' vertex upload through `0x428720` (byte-identical to `0x42c970`), unlike the flush's
lock-and-copy. Port: `src/rflush.c` (`rs_resolve`, `rs_resolve_flush`); leg-12a hybrid = pure on the D3D stream.

Checked 2026-12-23: read; `0x47e2e0` is the only code besides the scene reset and the flush that touches the flag. No other map was looked for that sets it.

## 76. Lanaluna's drop "shuffle" only swaps with the first slot; its dying shadow slides along z

GoBoss5's summons `FUN_0047e960` scatters 10 drops from a copy of the 25 kinds at `.rdata 0x5326a8` "shuffled" by 25 swaps
of `[w % 25]` with `[((w % 25) >> 16) % 25]` (the `HIWORD` of the already-reduced draw): the second index is always 0, so the
order is 25 random swaps with slot 0, not a permutation draw (each swap still consumes one generator word). In its update
`FUN_00480af0` the dying toad's shadow blob (`0x4307e0`, at 0x481ca3) is moved by 2.75 × (1 − blend) on **z** (the blob's
third coordinate), not lifted on y. Port: `src/gboss5.c` (both kept).

Checked 2026-12-23: read (the table, the swap, the shadow's third coordinate).

## 77. Quitting writes WindowPosX / WindowPosY = −1, and Print Screen hands the picture to another program
The window origin `FUN_004cf230` (WM_MOVE) clamps the client origin to `[0, back-buffer w − 1]` × `[0, h − 1]` (0x5da4e0 /
0x5da4e4); the window's first moves come before the device sets that size (0), so the clamp is `0 > −1` → −1, and the shutdown
`FUN_0040a820` (`0x4086c0`) writes `[kernel] WindowPosX=-1` / `WindowPosY=-1` back (seen live in the product's ini, 2026-11-29;
under rhost the parked window gives 0). The screenshot `FUN_00430410` only runs while the app is active (0x557817), copies the
client rect out of a screen-sized front-buffer copy (`D3DPOOL_SCRATCH`, the screen size from GetDeviceCaps HORZRES / VERTRES)
and writes no file itself: it names one (`screenshot\img%02u.png`, the first free of 100; none free: nothing happens), and wakes an open
configuration window (`ClassYs6Config`, message 0x402) or starts `config.exe -s` (Falcom's configuration tool) with the pixels in the mapping
`ys6_win_share` and sleeps until the tool sets the mapping's first dword — without config.exe in the game dir the game hangs
there. Ports: `src/gquit.c`, `src/gshot.c`.

Checked 2026-12-23: read; the ini's −1 was seen live 2026-11-29, not again. Felghana the same picture hand-over (`0x415780`: `config_dx9.exe -s`, `ysf_win_share`).

## 78. The save point's effect takes the object's radian rotation as degrees; the first fog record's keep flag rules every zone
`map_objs_load` (the `.sob` reader; [`docs/formats/sob.md`](../formats/sob.md)) spawns effect 198 for every `…save_00.ymo`
object at its position (y + 0.02) and passes the record's rotation (+0x110, radians: `mesh_setup` `FUN_0048f1c0` feeds the
same floats to `D3DXMatrixRotationYawPitchRoll`) multiplied by π/180, as if it were in degrees, so a rotated save point's
glow is turned by 1/57 of the model's angle. Of the 24 save points in the shipped `.sob` files one is rotated (`S_0500`, −0.26 rad): 15° there. `map_sfo` `FUN_0043f2e0` (`src/gscr_sys.c`) reads each `.sfo` record's keep
flag (+0x30) but uses record 0's for every zone (#63; no shipped file mixes them) ([`docs/formats/map.md`](../formats/map.md) §6). Both kept in the port.

Checked 2026-12-23: read; data (every `.sob` and `.sfo`). Felghana builds that effect another way (`0x423550`).

## 79. Kishcarin is drawn with an 8-way yaw that maps 0..90° to 270°, and its lower bound depends on the FPU precision
GoActor state 47 `FUN_0046b650` (Kishcarin, AI `FUN_0046af10`) saves the yaw in `ai.turn0` (+0x728) after its update and,
frozen or not, snaps the yaw before the environment and the draw, then puts it back. The snap is an unrolled `if` chain over
[lo, hi) intervals in radians: [0, 90°) → 270°, [90°, 180°) → 0, [−180°, −155°) → 0, then six steps of 25° from −155° to −5° (→ 45°,
90°, 135°, 180°, 225°, 270°). [−5°, 0), ≥ 180° and < −180° keep the real yaw. The −180° bound is not a constant: the code computes
`(25.0 × 0.0 − 180.0) × (float)(π/180)` at run time (a loop's `25 × i − 180` with i = 0, left unfolded). At the in-game 24-bit
precision control that is −3.14159274 (the float −π), so a yaw of exactly (float)−π snaps to 0. At 53 bits it would be
−3.1415926293 and that yaw would be kept. The port does the same arithmetic under the thread's control word (`src/gactor.c`
`snap8`). Its falling rocks (AI frame 70) grow with the damage taken: 4 above 80 % HP, one more for each 10 % lost, 12 above 0, and 3
at 0 or NaN. Each rock starts at a random point whose downward ray hits the map's meshes; a miss draws again.

Checked 2026-12-23: read; corrected (the steps are 25° wide). The 53-bit value not measured again.

## 80. The map transition's grey tint puts stage 1's ALPHAARG1 back from stage 0's COLOROP
The transition's draw `FUN_00442af0` (script funcid 225 on: gvisit unk_981; used once, `MAP\S_90\S_9000\TALKKAMARA.XSO`) saves
stages 0 / 1's texture-stage states 1..6 (`FUN_004e2890`), sets its own (stage 0 BLENDDIFFUSEALPHA of the layer-12 overlay copy,
stage 1 DOTPRODUCT3 of it with TEXTUREFACTOR 0xA6CA8D, stage 2 off), draws, and puts them back (`FUN_004e29a0`). The restore reads
stage 1's ALPHAARG1 from the block's dword 0 — stage 0's saved COLOROP — not dword 10 (0x4e2b87 `mov eax, [esi]`; Felghana 0x521567 the same). After every
tinted frame stage 1's ALPHAARG1 holds stage 0's old COLOROP value until a render mode sets it again. The port keeps the slip
(`src/rstate.c` `rs_tss_restore`).

Checked 2026-12-23: read, both games; data (all 1182 scripts: funcid 225 stands in that one alone, on and off).

## 81. Retail keeps live values in EAX across its float thunks
The 9-byte `fld [esp+4]; fsin; retn 4` thunks (GoBoss8's 0x487aa0 / 0x487ab0, GoBoss7's 0x481db0 / 0x481dc0) never touch EAX,
and whole-program optimization lets callers rely on it: the Ark's pose step `FUN_00488b30` holds a part pointer in EAX across
the call at 0x489c2d and dereferences it at 0x489c3d. A replace hook for such a leaf must hand back the caller's EAX (as
replace already does for ECX / EDX), else retail crashes there (seen: leg-17b frame 12703). Ports: `tools/rhost/rh_gb8a.inc`,
`rh_gb7u.inc`.

Checked 2026-12-23: read (the four thunks, `0x489c17` .. `0x489c3d`); the crash not run again.

## 82. The Ark (GoBoss8) leaks its volume block, reads past a table, and aims four turrets from the wrong array
The set-up `FUN_00487e70` (`src/gboss8s.c`) `new[]`s the extra collision volumes (+0x2120 count, +0x2124 block); the destructor
`FUN_00487cf0` never frees it (GoBoss4 / GoBoss5 free theirs) and leaves the orbs' effects (0x5a1330) alone. Part 33's four
GoXx floats (+0xEC..) come from past the end of the parts table 0x532e78 — the RTTI locator 0x54c614 and the vtable's slots —
and land as denormal bit patterns. In the AI `FUN_0048b190` (`src/gboss8a.c`) turrets 7..10 normalise their direction from
`+0x2CC8 + 12i` — for i = 7..10 the state floats of shooters 21..32 — not the home vector it has just copied to `+0x2FDC + 12i`.
Per ring light it calls fsin, fcos, fsin, fcos and discards all four. Its draw `FUN_0048af40` stores its flash flag into the
low byte of its own second argument's stack slot. All kept (the call-free ones as no-ops).

Checked 2026-12-23: read; corrected (21..32: the four vectors are 12 floats).

## 83. The Ark's hits: pool 8's first object strikes, with the emitting part's STR, inside an unrounded window
The beams / floor / core beam (`FUN_0048a1d0` / `FUN_0048a570` / `FUN_0048a720`, `src/gboss8.c`) hurt the player as pool 8's
`live[0]` (`*0x559e60`), not `this`, after overwriting its STR with the emitting part's. The floor's y window (core y − 3.82,
−1 … +0.5) is compared at x87 precision, never rounded to a float. The orb-by-sword rule is the update's (`FUN_0048ce10`):
each whole sub-step orb k's DEF = +0x28E8 + 4k only while the sword in hand (0x579c48) is k, else 999 — the part's own DEF and
its row of the boss's per-part stats. Flag 256 (0x579ec8) is set by the AI's state 2 (the phase change) and again 100 frames
after the core dies (only if the player still has HP ≥ 1): rd's `ark_dead` must guard it with the state.

Checked 2026-12-23: read (the floor's window, the orbs' DEF, the three stores to `0x579ec8`).

## 84. Galba-Roa (GoBoss7): the fight camera renormalises with the target's y; dead stores
In the update `FUN_004831c0` (`src/gboss7.c`) the camera's turned eye direction (after `aim_turn`) is renormalised with the
target vector's y (var_244), not its own. `FUN_00482ab0` computes a point's y and stores 0. In the pick `FUN_00482e50` (phase 0,
HP above 90 %) the move-5 write for d² < 16 is always overwritten. The breath's i17 argument is a truncating `fistp` of a float
holding 1 or 0; spot 0's damage is summed as dmg + 0.0; the dying shake's amp[2] = 0 × alpha. A path at 0x484a03 (garbage
ribbon nodes) cannot be reached. All kept. Its set-up `FUN_00482310` (`src/gboss7s.c`) flags the materials of all three models
(boss7 / s\boss7_s / boss7_l), where bosses 1–5 flag only the first; the mirror 0x481dd0 / 0x482090 is GoBoss7's (+0x800, IDA's
"GoBoss8" name is wrong; `src/gdevice.c` renamed).

Checked 2026-12-23: read (the camera's y, the pick, `0x484a03`: its two outer tests already exclude the third case, the flags); the dying shake and spot 0's sum not read again.

## 85. atof rounds an exact tie down, and with 25 digits bumps the 24th
VC9's atof (`_fltin2` → `__strgtold12_l` / `_ld12tod`, `src/crt_fltin.c`) is not correctly rounded: the 80-bit intermediate's
round to 53 bits (`_RoundMan`, inlined twice into 0x51f078) adds one only when a bit below the round bit is set — an exact
tie goes DOWN (`"9079442832619411"` → …c9, glibc …ca); a string with more than 24 significant digits keeps 24, and the bump
test reads the 24th digit itself (`if (man[23] >= 5) man[23]++`, the 25th never consulted; the 24th may become 10). The
digits past 25 are dropped from the fraction. Overflow / underflow / no digits are flagged by `_fltin2` and ignored by atof
(INF / 0 / +0, no errno). 3.9 % of a 2M-string sample differ from a correctly rounded strtod.

Checked 2026-12-23: read (the round bit, the 24-digit bump); the 3.9 % and the match with retail are the run of 2026-11-29 (`run_atof_diff.sh`), not repeated.

## 86. atan2 truncates an underflowed result, refuses inf/inf; fmod refuses an infinite divisor; _strnicmp answers ±1
VC9's x87 `_CIatan2` / `_CIfmod` (`FUN_004fb33a` / `FUN_004fbd4a` → `__cintrindisp2` 0x50e5c0, `src/crt.c`) classify both
operands with `fxam` (table 0x56cfcc: an 80-bit denormal is a zero) and jump through a 4 × 4 handler table. Not IEEE /
C99: `atan2(±inf, ±inf)` and `fmod(x, ±inf)` (and `fmod(±inf, y)`, `fmod(x, ±0)`) return the indefinite −QNaN c000… with
EDOM; `fmod(−0, y)` is +0. A NaN operand → the x87's NaN sum rounded to DOUBLE (the 80-bit payload's low 11 bits lost),
EDOM, the invalid flag only for a signalling one. A finite atan2 below the double range is handed to `_handle_exc`
(0x50eec5) as the result × 2^1536 stored as a double, then shifted back right — the shift TRUNCATES:
`atan2(1.5·2^−1074, 1) = 2^−1074` (correct rounding: 2^−1073), `atan2(0.75·2^−1074, 1) = +0`; no errno. A normal
result stays 80-bit (64-bit precision whatever the caller's word). `_strnicmp` in the "C" locale ends in the hand-written
`__ascii_strnicmp` 0x5130f0, which returns −1 / 0 / +1, while under "jpn" (`_strnicmp_l` 0x4fde24's `_tolower_l` loop) it
returns the byte difference; `_strnicmp_l` returns 0 for n = 0 before validating anything, `_strnicmp`'s "C" path
rejects NULL even then. Proven against retail by `tools/crtdiff/run_crt_special_diff.sh` (docs/findings/msvc-crt.md).

Checked 2026-12-23: read in part (`__ascii_strnicmp`, the shift in `0x50eec5`); the handler table's results rest on the run against retail of 2026-11-30 (`run_crt_special_diff.sh`), not repeated.

## 87. The profile path is the ANSI code page's: a user name it cannot hold leaves no settings and no saves

Retail asks the shell for the roaming AppData folder in UTF-16 (`SHGetKnownFolderPath`, `FUN_004f1050`) and converts it
with `WideCharToMultiByte(CP_ACP, 0, …, 256, NULL, NULL)` — every later use is an A function (`CreateFileA`,
`GetFileAttributesA` / `CreateDirectoryA` in the directory walk `FUN_004c7740`). On a Japanese Windows (ANSI 932) the
name becomes SJIS and works: the walk splits with `_mbschr` / `_mbsrchr`, whose mbctype the CRT start-up builds from
`GetACP()` (#1), so the 0x5C trail byte of ソ (83 5C) or 表 (95 5C) is not taken for a separator, and `CreateFileA`
reads the bytes in 932. A Western Windows (1252) keeps Latin-1 names (`Jörg Ñúñez`: single bytes ≥ 0x80, no lead
bytes). A name the code page cannot hold (a Japanese name on 1252) converts to '?' per character, and Windows rejects
'?' in a path (ERROR_INVALID_NAME, 123): no directory is made, `ys6_win.ini` is never read (no `IniVersion` → the
engine's defaults: fullscreen), the shutdown's write-back and every save fail — nothing is reported to the player.
`UserProfileHere=1` should not help: `user\<GetUserNameA>\` is the same conversion (not run). The port does the same through
the same imports. Evidence: scenarios `profile-sjis` (932: field-menus' play, saves byte-identical to field-menus'),
`profile-latin1`, `profile-sjis-1252` (the directory walk's `CreateDirectoryA` calls all fail 123, the ini read fails 123),
rhost `--acp` / `--user-hex` (tools/rhost/README.md "A user name / code page").

Checked 2026-12-23: read (`0x4f1050`; Felghana's `0x5281f0` is the same code); the scenarios not run again.

## 88. SSTP's report loses its "\h\s0" prefix; a 1 KiB script or a 200-byte reply lands on the /GS cookie
`0x4ba4f0` (SSTP's send of app_main's failure text) copies `"\h\s0"` (.rdata 0x535430: SakuraScript "main character,
surface 0") into its 1 KiB script buffer, then escapes the text into the same buffer from index **0**, so the prefix is
always overwritten: the mascot gets the bare text (`\r` `\n` `\t` `\\` escaped) + `\e`. The loop stops at index 0x3ff and
writes the terminator there — an escape at 0x3fe ends at 0x400, the stack cookie's first byte. `0x4ba240` NUL-terminates
each `recv` piece at `buf[n]` with a 200-byte buffer: a 200-byte piece writes past it onto its cookie. Both cookies would
fail the check (`__security_check_cookie` → the CRT's report): a text near 1 KiB with escapes, or a host replying 200+
bytes in one piece. Evidence: scenario `error-bgmdef-sstp` (outbox `sstp.txt`: `Script: Couldn't open file.(80ff0009h)\r\n
->release\\music\\bgmdef.txt\ng_sound.cpp(34)\n\e`); the port keeps a 0x401-byte buffer and skips the 200th byte's NUL.

Checked 2026-12-23: read (both functions). It needs the hidden SSTP setting and a mascot program. Felghana the same (`0x507190`, `0x506ef0`).

## 89. Felghana: the radial blur's centre vertex has diffuse 0x0fffffff

`rs_flush` (0x518818) writes seven F's where Ys VI (0x4dd9b0) has 0xffffffff: the fan's centre goes out with alpha 15, its rings with the quad's own. Seen in leg-03,
frames 33742-33771 (the D3D stream). Port: `src/rflush.c` `draw_blur`.

Checked 2026-12-23: read, both games.

## 90. Felghana: the rumble cue is started twice; a failed `data_us` mount does not stop the start-up

`0x50e4c0`: when a cue was played before, the new cue's effect is started twice (once in the branch that stopped the old one, once
  after it). `0x50f880`: a failed `data_us` mount writes its error text and goes on (every other failure returns).

Checked 2026-12-23: read (both functions). Ys VI starts its rumble twice in another place (#50).

## 91. Felghana: the Ogg refill, a failed Lock

`0x52a450`: when the buffer's second Lock fails too, the stream is silenced and stopped, but `busy` (+0x2e) stays 1 and the half is not marked refilled.

Checked 2026-12-23: read. It needs a sound buffer that cannot be locked twice in a row.

## 92. Felghana: a decal of size 0 is scaled by stack garbage

`0x416d60` (shadow_decal) computes the context's 0.5 / size only when size ≠ 0 (Ys VI's `0x431990` always divides: inf); at 0 the field keeps what lay on the
stack, `0x415fa0` multiplies u, v by it and drops triangles by their sign. Seen in leg-06, frames 12906–19666: colour 0x0000001e, alpha 0, so the player sees nothing; the
D3D stream and the triangle list's bytes differ. Every run zeroes the dead stack at the entry (`dead_stack`, `base.json`): the port writes 0 there.

Checked 2026-12-23: read (the division, the stack fields); the frames of leg-06 not looked at again.

## 93. Felghana: the first live mesh's sweep result stays in its local space

`0x41cc00` / `0x41ced0`: the mesh at index 0 of the live list is swept, but its result is neither taken back to world space nor made the next end (`test ebx, ebx; jbe` past both);
a later mesh's counts only when its push is shorter than the one before it, index 0's local one included. Right only while mesh 0 has the identity matrix.

Checked 2026-12-23: read (`0x41cc00`; `0x41ced0` only its loop's shape).

## 94. Felghana: the 32-bit back buffer's icon prefix is written over

`0x42a870`: with the back buffer's 32-bit flag (`0x59613c`) `sprintf(dir, "%sz_", "data\menu\icon\")`, then (`0x42a904`) the plain name's 16 bytes, NUL included, over it:
the `z_` icons are never named (Ys VI has the plain copy in the other branch). Felghana's archives hold no `z_` icon, so nothing is lost.

Checked 2026-12-23: read; data (names in the archives).

## 95. (withdrawn) Felghana: the SSTP address is no address

Wrong: `0x593270` is no sockaddr but {port 9801, host text}, as in Ys VI (`0x56ec88`); only its first text byte is read again (`0x408670`: is there a mascot?). The send `0x506ef0` builds its own address from
the constants "127.0.0.1" (`0x5551b4`) and `htons(0x2649)`, and can connect.

Checked 2026-12-23: read, both games: withdrawn.

## 96. Felghana: the effect table goes by place in the list, not by id

`0x411220`: `eftlist2`'s records are read as `place - 256` whatever `eftlist`'s length: a first list shorter than 256 would read before the block.

Checked 2026-12-23: read; the length of the shipped `eftlist` not looked up.

## 97. Felghana: an element's bonus is only in the number shown (damage)

`0x47bc80` (hurt_actor) takes the damage off the HP at 0x47c725, then multiplies it by the bracelet's level (x (0.1 level + 1), floored) for the number and the sweat alone;
a weak spot or a mesh (`0x47aed0`) multiplies first. `0x47a740`: element 255 (none) still reads "the resistance" 255 floats on (+0x4F0 of the target) for the least damage of 1.
The guard's blend there is (255, 255, 0): the third store takes the 0 left under the 255 on the x87 stack; the player's ward (`0x47d350`) is white.

Checked 2026-12-23: read: the last store to the HP is at `0x47c79b`, the three bracelets' levels (`0x5c56e0` / e4 / e8) are read only after it; the weak spot's product, both blends.

## 98. Felghana: without GamePadID the pad asked for is a stack address

`0x406ae0`: the variable `GamePadID` is read into last held the loop's pointer over the 34 actions; with the key absent, `0x5b6760` gets that address (its entry's ESP - 0x240).

Checked 2026-12-23: read. The configuration program normally writes the key.

## 99. Felghana: "is the actor still walking" of an actor that is not there

`0x4bb420` alone of the interpreter's actor commands does not test what its search found: with no such script id it reads +0x47C / +0x498 of
NULL and faults. The game over on map 142 (`0x41a510`) says two lines at once when kind 72 is the last one alive (`vo_35014`, then `vo_35214`).

Checked 2026-12-23: read. Ys VI's twin `0x494b90` lacks the same test (#62).

## 100. Felghana: an actor with several patrol points always starts at the first

`0x4308f0`: draws a random point other than the last (+0x5B4), then sets +0x5B4 to 0 and returns the first point: only the draws from the random stream remain.

Checked 2026-12-23: read. Ys VI does the same (#59).

## 101. Felghana: the magic at full charge is held to the next table's first number

`0x437fb0`: the two thresholds of a level lie at `0x55a278` (300, 3000; held 1, 3000) and are read by the level without a bound: at level 2 the charge is set to the entry
past the pair + 1, 2 (or 271: the first motion of `0x55a280`). Nothing shows: the level stays 2.

Checked 2026-12-23: read; data (the table: 300, 3000, 1, 3000, 270).

## 102. Felghana: the text window's tags

`0x4df090`: a line without a speaker's name has its leading `<scale:..>` tags twice (moved over one by one, then the whole text appended to them); with a name the rest alone
follows. A `<narration:N>` tag's number is copied 4 bytes too long (`'>' - tag - 7` from tag + 11): with a name its 8-byte buffer overflows by one for 5 digits, into a dead local.

Checked 2026-12-23: read.

## 103. Felghana: the story's leaderboard list without Very Easy

`0x4e0fae`: "Cancel" is placed by the count of the lines drawn, not by their numbers: over Nightmare's line, and it never lights (the row is 10, compared with 2 x 4).

Checked 2026-12-23: read (the row and the comparison).

## 104. Felghana: a climbing runner's third probe goes sideways, and walls it never cast at

State 48 (`0x454380`, kind 0x3b). Before a hop it looks for a ceiling with the ray (0, 0, h + 0.4): along z, not up (`0x4545e9`, `0x454c21`). At a wall it reads the normals of three rays
in turn, of which only those up to the first hit were cast (`0x4548c5` .. `0x4549f9`): the others' normals are what an earlier ray of the call, or an earlier call, left in the slot.

Checked 2026-12-23: read (both ceiling rays, the three normals).

## 105. Felghana: the first boss asks for the player's maximum HP, not his HP

`0x47ea90`: with the player dead a boss is meant to fall back to motion 2; the test (`0x47ebd7`) reads the maximum (0x5c437c; the one 0x47edc3 at its death reads the HP,
0x5c4380), never under 1: it goes on drawing its attacks. Its head (`0x47f0a0`) turns by D3DX's (yaw, pitch, roll) = (0, y, y), one angle twice.

Checked 2026-12-23: read (both tests, the head's rotation).

## 106. Felghana: the three of states 60 .. 62: who may do what
0x45fdd0 (the third) makes the great attack's ring (effect 188) and starts the rain at its 65th call whether or not the others stand; the first (`0x45c0b0`) has nobody before it, the second
(`0x45dec0`) does it only when the first no longer stands. Hurt, each
says one line, and when the die shows 0 a second one at once (0x45d90b, then 0x45d92e).

Checked 2026-12-23: read (the ring's conditions in all three, the two lines); the rain's own start not read again.

## 107. Felghana: the ice test reads the ground kind of a ray that hit nothing

`0x42e792` (the motion step, `actor_move`): an actor on its feet with no floor under it within the ray is tested for ice (kind 10) by `[esp+261h]`, which only a hit writes: what an earlier call
left there; its normal, by which it would slide, likewise. In 48 plays retail never found a 10. The port sets the kind to 0 before the cast: no ice. (Found by a build whose stack happened to hold a 10: newgame-boot,
frame 3347, an enemy of state 52.)

Checked 2026-12-23: read (the test); that only a hit writes the byte, and the 48 plays, not checked again.

## 108. Felghana: the hidden fight's waits, a partner's walk, a caster's dice
`0x477570` (state 83, kind 0xb0): the calls after each strike are reckoned as rnd % 40 + 110 less one while it rages, and the sum used only as non-zero or not (`neg; sbb; and 0x32`): always 50
(60 after motion 8, 30 after 300); the dice are drawn for nothing. `0x4706e0` (state 72, the partners): two of them get their walk slowed (0.8, 0.9) before the kind's record is copied over it: all walk
alike. `0x473730` (state 76): the time to the first rock is a macro's min(120, rnd % 240): below 120 the dice are thrown again, so it can be up to 239.

Checked 2026-12-23: read (the three places).

## 109. Felghana: the shop's two command rows are set up with their size in the wrong places

`0x4d9170`: buy / leave get the rectangle (172, 3, 0, 318 + 32 i) and the *anchors* 80 and 32: x, y and the size moved by two arguments. The command box is state 0 of the window, which no shop opens on (a
merchant 1, the smith 4) and no code sets, so nobody sees it. Ported as it is.

Checked 2026-12-23: read (the rows, the set-up's 1 and 4); that the shop's step never sets 0 not followed through its pointer.

## 110. Felghana: the mist before the eye keeps writing to its particle

`0x4f0010` (GoXx sub 29) makes one particle on its first sub-step, sets its "made" byte before it knows whether the pool had room, and from then on writes the particle's place each sub-step without asking
whether it lives: a full pool would be a write through NULL, a particle deleted first a write into a free (or another object's) slot. Both end at the same count, so play does not show it. Ported as it is.
The quick-save marker (`0x4eb0e0`) adds the sprite's lift to x as well as to y: the sprite stands a little to the right of where the actor stood.

Checked 2026-12-23: read (both).

## 111. Felghana: three slips in the effect objects

- The boosts' pickup (`0x4e3810`, items 34 .. 39): the large STR and DEF ones add 2, the small ones 1; for the MP pair (38, 39) retail asks for id 36 again, so both add 2.
- The third boss's homing shots (`0x4e61f0`) test their trail against the player as segments; the point nearest to him comes from (p . a + p . b) / |ab|^2, a sum where the projection needs a difference
  and an offset: away from the origin it is nearly always beyond 1 or below 0, and only the segment's end counts.
- The game cleared (`0x4f21c0`, command 6): a time under the mode's least (75, 80, 90 or 120 minutes, `0x4f2738`) marks the save as cheated instead of writing a record. Ported as they are.
- Felghana's projectile (`0x4f7fd0`): behaviour 36 (the seventh boss's ball) without its boss ends the effect and then clears the boss's two fields at the addresses 0x9b8 / 0x9d0: a fault (`0x4ffdb0`; the port leaves the two
  stores out); 35 and 36 homing without him aim at a place never written.

Checked 2026-12-23: read (the pickups, the sum, the minutes, the two stores); behaviours 35 / 36 homing without him not read again.

## 112. Felghana: outside the rush the seventh boss's parts lose their resistances as they get them

`GoBoss7`'s set-up (`0x4a7940`), sword not 5 and no time attack: each of the 35 parts gets +0xF4 .. +0x100 = 1.0 (`0x4a8039`), then the boss's 15 dwords of stats are copied to +0xD4 .. +0x10F (`0x4a8064`), over them:
what stays is the boss's own +0xF4 .. +0x100, 0. In the time attack the copy comes first and the table `0x559b70` stands. No time-attack play shows it: altered calls did (`0x5c570c` 1 > 0).

Checked 2026-12-23: read. The parts' DEF is set to 999 right after, so nothing of it was seen by a player outside altered calls.

## 113. A crash never writes its own minidump: the file's name goes to `printf`

The translator of structured exceptions (Ys VI `0x4074a0`, Felghana `0x408800`; without Steam) prints `_%8d_crash_%d_%d_%d_%02d%02d%02d.mdmp` where it means to put it over the module path's `.exe`: the call at
`0x40757d` / `0x4088dd` goes to `printf` (`0x4f8675` / `0x5303f8`), with the destination as its format. `CreateFileA` then gets the running exe's own path (write, no sharing, `CREATE_ALWAYS`), Windows refuses, "CreateFile
failed" goes to a stdout a windowed program does not have. Read only. The game ends silently, `WinMain` returns -1.

Checked 2026-12-23: read, both games; no crash was provoked.
