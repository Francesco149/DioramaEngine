# Findings index

Durable RE writeups (evidence + conclusions). Retail-ground-truth oddities also get a
short entry in [`engine-quirks.md`](engine-quirks.md).

| finding | subsystem | status |
|---|---|---|
| [`engine-quirks.md`](engine-quirks.md) | all | living list |
| [`../formats/archive.md`](../formats/archive.md) | VFS: `.ni`/`.na`/`.Z`, mount order, lookup | verified 2026-10-14 |
| [`../formats/aia.md`](../formats/aia.md) | sprite-animation archives: table, load, lookups, RLE frames | verified 2026-10-15 |
| [`in-process-retail-host.md`](in-process-retail-host.md) | boot path, pacing, threads, config, x87 CW | verified 2026-10-14 |
| [`msvc-crt.md`](msvc-crt.md) | the MSVC 2008 CRT: system heap, start-up order, setlocale("jpn"), stdio for Vorbis | ported 2026-11-29 |
| [`renderer-state.md`](renderer-state.md) | draw lists, dynamic VB/IB, the D3D state shadow 0x5d9568.. | layout from xrefs 2026-10-14; partly ported |
