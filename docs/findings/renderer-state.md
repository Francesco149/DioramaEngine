# Renderer: draw lists, buffers, the D3D state shadow (dx9)

> **Status:** layout from data xrefs + the functions cited (read in the exe, 2026-10-14/15);
> **Checked 2026-12-23** against the disassembly: flush, sorts, buffers, shadow table, invalidate / defaults, shader loader, constants, camera,
> model trees, the mode id's bits, the mesh material; every `.vso` of the archives against the loader's table. Open: nothing named.
> Draw lists + buffers ported and verified (`src/drawlist.c`, `src/d3dbuf.c`); the state shadow,
> the render-mode select and the device defaults ported (`src/rstate.c`, `src/rdevice.h`; hybrid
> gate). Leads (ys6-decomp names) marked as such.

## The flush `0x4dd9b0` (`src/rflush.c`)

Per layer (0–13): the records are collected by their size bytes (at most 4,096 pointers, `.bss`
`0x5de780`), sorted (layer flag: depth-first `0x4dd4d0` or batch-first `0x4dd5c0`) and dispatched by
type: 0 callback `(rec, arg)`; 1 one submesh (`0x4e4aa0`: object-space lights, world constants, the
mesh material `0x4e3e80`, `DrawIndexedPrimitive`, `0x4e3e10`); 2 a run of quads with equal key0 (at
most 128, staged at `0x5e2930`, VB 2 + the quad index pattern); 3 a run of mesh triangles with
equal key0 (indices staged at `0x5dd780`, 682 slots — the triangle that fills the last slot is not
counted and starts the next batch — through the dynamic IB). After layer 5: the scene's 10
triangle lists (`0x5e6130`, VB 1, the second projection; list 9 with shader 17). After layer 12:
stage 1 unbound, MSAA off, anisotropic min / mag → linear, mip → point; if an overlay is pending the back buffer
and its depth surface (`0x5e279c` / `0x5e27a0`) become the target again and the overlay quad is drawn onto them (mode 1); the fade quad (mode 0x1041) and the radial blur fan (mode 0x5041, ≤ 8 rings scaled about
a centre; u, v by the power-of-two back buffer); the texture factor's alpha comes from the
mantissa bits of strength + 1. MSAA and the three filters restored after; the flush clears `0x5e62a4..0x5e62ab`.

## The mesh material `0x4e3e80` (`src/rmesh.c`)

Thiscall on the draw context (`+0x1b4` textured, `+0x1d4` morph pair, `+0x1d8` c2 set, `+0x1dc` /
`+0x1e0` water wave), with the model (`+0x50` skinned shader base, `+0x54` skinned, `+0x58` kind,
`+0x64` 32-byte vertex streams, `+0x68` index buffer), the material (`+0` flags, `+4` factor RGB,
`+8` render-mode bits, `+0xc` alpha, `+0x18` c2, `+0x88/8c/90` textures), the record's flag byte
and the alpha. Stream 0 + indices always; untextured contexts take the flat pass (mode 0x3d00,
pixel shader 0, shader 2 / 3 / 17 by the stream's FVF or the skinned base + 101 / 161). Otherwise the vertex shader comes from
tables of five (0–4 lights, `0x5e6298`) at `0x538e78..0x539044`; names = the `.vso` files:

| model | plain | flag 0x100: sphere map `0x5e2788` | cover (`c3.z`) | record 0x400 (texture `0x5e27a8`) |
|---|---|---|---|---|
| kind 26 | `b_ndst1_l*`; `_s*` when `0x5e62a0` | `_sphere_l*` | `_cover_l*` | – |
| kind 73 | `b_ndt1_l*`; `_s*` when `0x5e62a0` | `_sphere_l*` | `_cover_l*` | `_stealth_l*`, `_sphere_stealth_l*` |
| skinned / with morph pair (at most 2 lights) | `s_base_l*` / `st_base_l*` | `_sphere_l*` | – | `_stealth_l*`, `_sphere_stealth_l*` |
| any other kind | the kind is the shader's index | – | – | – |

`0x5e62a0` wins over the sphere map, that over the cover map; an additive material (flag 0x80, or record bit 1) takes no
lit shader (kind 73: shader 2). Skinned: shader + the model's base − 1; record 0x200 without 0x400 = the dot3 layouts 4 / 5
(shaders `sb_base` 154 / `stb_base` 214, with the sphere map 158 / 218), additive = 102 / 162. Kind 26 only: flag 0x20 + config `+0x3f` = water
(`_water_*`; c32..c35 from `0x56a0d0`: time × 0.05, the context's wave, its second value × 0.75), flag 0x40 + config `+0x40` =
wind (`_wind_*`; c32..c35 from `0x56a090`: time; stream 1). An alpha ≠ 1 becomes the texture factor's alpha (mode bit 0x1000)
and blends; so do an additive mode, flag 3, and flag 0 with sorted alpha (config `+0x3b`); everything else writes depth
(0x800) with alpha ref index 2. The combiner layout picks the stage textures.
Callers: the flush, `0x4e4aa0`, `0x4e4800`, `0x4e4b10`, `0x4f1330`.

## Model trees `0x4e4e70` / `0x4e4ee0` (`src/rmesh.c`)

A draw context (`+0x1b4` 388-byte materials, `+0x1bc` node tree, `+0x1d0` alpha) is drawn by
walking its nodes (`+0x40` world, `+0x130` child, `+0x134` next, `+0x13c` model) depth first:
`0x4e4e70` → `0x4e4e20` → `0x4e4b10` per model: lights + world constants, then per submesh (32-byte
entries: material index, triangles, index range, bone slots) — hidden materials and alpha 0
skipped — material flag 4 → a type-1 record on layer 11; flags 0/3 with sorted alpha (config
`+0x3b`) or flag 3 → one type-3 record per triangle on layer 11 (depth key = squared centroid–eye
distance × 10000, truncated; batch key from the sequence `0x5e27b4`); mode bit 0x40 → layer 10;
else drawn now, or deferred to layer 5 while an overlay is pending. `0x4e4ee0` (morph: c3 =
`{0, 0.01, t, 1 - t}` at `0x5697d8`) → `0x4e4e90` → `0x4e4800`: optional frustum test of the model's
bounding sphere (`0x427720`, planes at `0x5daaf0`), skinned models with a bone palette ((pair
product × view)ᵀ into c24 + 3·slot), everything drawn now.

## Per-frame flow (the pump `FUN_0040ae90`)

Game objects append records to 14 **draw layers** during the update; the frame end runs
`0x4dd9b0` (flush every layer: walk by size byte, sort, dispatch on type), `0x436500`,
`0x40bfc0`, `0x40bd20`, then `EndScene` + `Present(…, hwnd, …)`. Layer table `0x5e27b8`
(16 bytes per layer: base, cap, used, sort flag), records + sorts: `src/drawlist.h`; the texture-
pointer sort key is engine quirk #9.

## Dynamic buffers

Fixed instances in `.data`: vertex-buffer wrappers (`d3dvbuf`, 0x28 bytes) from `0x569e98`
(`0x569ee8` = the 28-byte-stride ring the flush streams quads into, `0x569f60` another), index
buffers (`d3dibuf`, 0x24 bytes) at `0x5e289c`, `0x5e28c0`, `0x5e28e4`, `0x5e2908`. `0x4da4b0`
creates them (8 dynamic write-only VBs: FVF/count/stride 0x42/512/16, 0x142/8192/24, 0x1c2/512/28,
0x1d2/512/40, 0xc4/32/24, 0x144/512/28, 0x1c4/128/32, 0x2c4/128/40; one dynamic IB of 2048, then
three managed IBs filled once — 0..2047, a 512-quad pattern, 24 indices from `0x53916c`) plus the
back buffer / depth / render targets; `0x4daa60` and the atexit thunks `0x52a8c0..` release them.
Semantics: `src/d3dbuf.h`.

## The D3D state shadow `0x5d9568..0x5da308`

Every D3D state set goes through a compare-then-set cache in `.data`:

| VA | field | users (examples) |
|---|---|---|
| `0x5d9568` | `IDirect3DVertexDeclaration9 *decl[15]` (element tables at `0x56a150`; `lowlv\d3d\d3d_shader.cpp`) | created by `0x4ef700`, released by `0x4ef650` |
| `0x5d95a4` | (no xrefs) | |
| `0x5d95a8` | stream-0..3 vertex buffer cache (`0x7FFFFFFF` = unknown) | `0x4d9600/680/700/780/860` (bind a fixed VB) |
| `0x5d95b8` | current vertex shader | `0x4d9e10` (bind a decl+VS pair), the FVF binders (→ NULL) |
| `0x5d95bc` | current FVF (0 after a shader bind) | FVF binders |
| `0x5d95c0` | current blend/state id (`0x4e1880`'s argument) | flush, `0x437d30`, … (62 refs) |
| `0x5d95c4` | `tex[4]` SetTexture cache | `0x424aa0` (cached SetTexture), 109 refs |
| `0x5d95d4` | `IDirect3DPixelShader9 *ps[3]` | `0x4e3220` (bind ps[i] through the PS cache) |
| `0x5d95e0` | `{decl, vs} shader[222]` (decl AddRef'd from `decl[]`; VS from a source buffer kept at `0x56a190`, 12-byte records) | `0x4d9e10`; created `0x4ef700`, released `0x4ef650` |
| `0x5d9cd0` | sampler states `[4][14]` (by `D3DSAMPLERSTATETYPE`) | `0x4e1880` |
| `0x5d9db0` | texture-stage states `[4][33]` (by `D3DTEXTURESTAGESTATETYPE`) | `0x4e1880`, `0x442750` |
| `0x5d9fc0` | render states `[210]` (by `D3DRENDERSTATETYPE`; e.g. `0x5da0b0` = RS 60) | `0x4e1220` (defaults after create/reset), flush |

`0x4e2cd0` (after CreateDevice / Reset) invalidates the shadow: render states ← `0x7F7FFFFF`, TSS ←
`0x7FFFFFFF`, VS / PS ← 0, streams ← `0x7FFFFFFF`, textures ← 0 (with `SetTexture(i, NULL)`);
then `0x4e1220` writes the defaults unconditionally (32 render states, multisample = config
`+0x6d`, dither = back buffer R5G6B5; stage 0 modulate texture × diffuse, stages 1–3 disabled;
samplers MIRROR-addressed, mip / min / mag / anisotropy from the TextureFilter row). Both run
from `0x4d8800` (create) and `0x4d8560` (reset), each followed by `mode = -1`. `0x4e11f0` resets
VS / PS / streams only. Cached setters: `0x424aa0` texture, `0x442750` TSS, `0x43dba0` sampler,
`0x442790` FVF (no direct caller).

## The render mode `0x4e1880`

One packed id (the current one at `0x5d95c0`; `0x424a80` skips an unchanged id) sets the whole
fixed-function pipeline through the shadow: bits 0–2 pick one of 8 combiner layouts (0 untextured;
1 one texture; 2 two textures; 3 texture colour, the factor's alpha; 4 / 5 dot3 on 3 / 4 stages; 6 the second argument's
colour; 7 the texture's alpha as colour), bits 24–27 / 28–31 two colour ops (table `0x539300`), bits 12 / 13 stage-0 second
arguments of alpha / colour (`0x539358`: diffuse or factor), bits 16–17 / 18–19 addressing of two samplers (wrap, 1 mirror,
2 clamp), bit 20 anisotropy, 21–23 unused, then cull (bit 8 CCW, 15 CW, else none),
multisample (off when blended and in layout 6, only with `D3DPRASTERCAPS_MULTISAMPLE_TOGGLE`), z test / write
(10 / 11), alpha blend / test (6 / 14), blend factors (bit 7 additive, bit 3 ZERO·INVSRCCOLOR,
else SRCALPHA·INVSRCALPHA), alpha ref (4–5, `0x539348`), fog (9) with the colour by blend (bit 7:
`0x5da314`, black). Full bit map: `src/rstate.c`. Tables `0x5392d0..0x539360` are one block
(engine quirks #12, #13).

## Vertex shaders `0x4ef700` / `0x4ef650` (`src/rshader.c`)

After the defaults, create / reset run the loader (`.\lowlv\d3d\d3d_shader.cpp`): 15 vertex
declarations from the element lists at `0x56a150` (`.rdata 0x53a438..`) into `decl[]`, then for
each of the 221 named records of `0x56a190` (`{bytecode block, name, declaration}`, 12 bytes;
record 0 empty) `"%sdata\vs_dx9\%s.vso"` with the prefix `0x5da520` — never written, so `""`;
the exe path the loader fetches first (`GetModuleFileNameA` + `_strlwr`) is never used — opened
through the VFS (the index stores `VS_DX9\NAME.VSO`), read into a `new[]` block of the size
rounded down to whole dwords (all 241 files of `VS_DX9` are whole dwords, `vs_1_1`; the 221 records name 220 of them, 21 are
never loaded: `EDGE_*`, `B__*`, `B_NDST1_WATER_COVER*`, `B_DST2`), `CreateVertexShader` into
`shader[k].vs`, paired with `decl[rec.decl]` (AddRef'd, stored even when creation failed), then
96 zeroed VS constants. Errors throw `RuntimeError` (lines 750 / 774 / 789). The release frees the
pairs and blocks, the declarations, the 3 pixel shaders.

## Vertex-shader constants per draw (`src/rxform.c`)

Registers (all matrices transposed): c4 projection, c24 world·view·projection, c28 world·view,
c36 world (cover-map path only), c19 / c22 light terms 4 / 2 of `0x5e63c8` in object space
(`0x4da020`: D3DX inverse + transform + normalize; c19.w = 1), c3 the cover constant, c2 a
material colour (`0x4e3e80`; `0x4e3e10` zeroes it after the mesh). `0x4d9e80` uploads for a world
matrix, `0x43bb30` / `0x4a2990` for none (identity on c36) through the main / second projection.
`0x4dae80` picks a material's vertex shader by light count (`0x5e6298`, 0–4) from five 5-entry
tables at `0x538e14` (`b_dst1_cover*`, `b_dst1` + `_lN`, `+ _sN`, `b_dt1` + `_lN`, `+ _sN`):
`0x5e62a0` selects the `_sN` family; `c3.z` (`0x5e633c`, tested as a dword) the cover-map path,
which also binds the cover map (`0x5e2784`) on stage 1 and makes the mode a two-texture one;
additive materials (bit 7) always take shader 3.

## The camera block `0x5da630..0x5daaf0` (`src/rview.h`)

Built by `0x4c5dd0` (and `0x4c5850`): view = LookAtLH(eye `0x5daa98`, at `0x5daaa4`, up
`0x5daa80`), proj = PerspectiveFovLH(fovy `0x5da66c`, aspect `0x5da670`, near `0x5da644`, far
`0x5da640`), viewproj, their transposes (`0x5da740` / `0x5da780` / `0x5da7c0`), view inverse,
`0x5da880` = viewproj·`0x5da840`, a billboard matrix (view inverse without translation) and the
unit quad's corners through it, a yaw rotation, and a second projection (near / far `0x5da634` /
`0x5da630`) with its viewproj and transposes (`0x5da980..0x5daa40`). Scene state the renderer
reads: `0x5e6298..0x5e6418` (`src/rscene.h`).

## The device block `0x5da308..0x5da51c` (`src/rdevice.h`)

`0x5da308` / `0x5da30c` fog end / start (300 / 5, set at create), `0x5da310` fog colour (from
`0x43b430`) and `0x5da314` the additive one (.bss, 0), `0x5da318` software vertex processing,
`0x5da319` it was requested, `0x5da31a` pixel shaders ≥ 1.0, `0x5da31b` / `0x5da31c` two
capability flags, `0x5da320` the device, `0x5da324` the IDirect3D9, `0x5da328` the 0x88-byte
renderer config (the ini reader `0x406960` builds it; `0x4d8710` copies it here: `+0x20`
MultiSampleType, `+0x28` TextureFilter, `+0x2c` Anisotropy, `+0x34..+0x45` the byte flags,
`+0x68..+0x77` device capabilities from `0x4d6ed0`, `+0x78` DeviceIdentifier), `0x5da3b0` the
`D3DCAPS9`, `0x5da4e0` the `D3DPRESENT_PARAMETERS`, `0x5da518` the current pixel shader.
