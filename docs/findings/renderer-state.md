# Renderer: draw lists, buffers, the D3D state shadow (dx9)

> **Status:** layout from data xrefs + the functions cited (read in the exe, 2026-10-14);
> draw lists + buffers ported and verified (`src/drawlist.c`, `src/d3dbuf.c`); the state shadow
> not yet ported. Leads (ys6-decomp names) marked as such.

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

`0x4e1880` (4 KB) maps a packed state id (blend mode in bits 0–2, alpha/fog/filter bits, two
4-bit texture-op selectors in the top byte) to the sampler / TSS / RS writes, each through the
shadow. `0x4e1220` writes the defaults (from `0x4d8560` / `0x4d8800`, i.e. after CreateDevice /
Reset). Next to it: `0x5da318` software-vertex-processing flag, `0x5da31c` IDirect3D9,
`0x5da320` the device, `0x5da328` the window / config block, `0x5da518` the current pixel shader
(cache of `0x4e2ef0` / `0x4e3220`). `0x4e2cd0` (after CreateDevice / Reset) invalidates the
shadow: render states ← `0x7F7FFFFF`, TSS ← `0x7FFFFFFF`, VS / PS ← 0, streams ← `0x7FFFFFFF`,
textures ← 0 (with `SetTexture(i, NULL)`); `0x4e11f0` resets VS / PS / streams only.
