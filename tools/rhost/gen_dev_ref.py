#!/usr/bin/env python3
"""gen_dev_ref.py — rh_dev_ref.h (the headless D3D9's answers) from --d3d-probe logs of the reference machine.

  python3 tools/rhost/gen_dev_ref.py RUN_DIR/*/d3d_probe.txt > tools/rhost/rh_dev_ref.h
  python3 tools/rhost/gen_dev_ref.py --base tools/rhost/rh_dev_ref.h NEW/*/d3d_probe.txt > new.h   (add to a table whose
      probe logs are gone: its rows, pitch alignment and ref count carry over; where a new log answers a base row
      differently the base row stays, with a warning)

Inputs: d3d_probe.txt files (rh_d3dprobe.c): `name args.. -> hr [out-bytes hex]`, one line per distinct
(method, arguments, answer). The union over the corpus is the table; a (method, arguments) with two answers is an error
(the reference machine answered inconsistently). `res.LockRect` lines fix the pitch rule (DEV_PITCH_ALIGN: the one
alignment every non-block pitch obeys); `ref.*` lines are reference-count measurements, checked against the fake's
model here (bindings do not change the public count; level surfaces count through their texture)."""
import sys

METHODS = ["d3d.GetAdapterCount", "d3d.GetAdapterIdentifier", "d3d.GetAdapterModeCount", "d3d.EnumAdapterModes",
           "d3d.GetAdapterDisplayMode", "d3d.CheckDeviceType", "d3d.CheckDeviceFormat", "d3d.CheckDeviceMultiSampleType",
           "d3d.CheckDepthStencilMatch", "d3d.CheckDeviceFormatConversion", "d3d.GetDeviceCaps", "d3d.GetAdapterMonitor",
           "dev.GetAvailableTextureMem", "dev.GetDeviceCaps", "dev.GetDisplayMode", "dev.CreateQuery", "dev.TestCooperativeLevel",
           "dev.GetCreationParameters"]
ENUM = {m: "DR_" + ("Dev" if m.startswith("dev.") and m[4:] in ("GetDeviceCaps", "GetDisplayMode") else "") + m.split(".", 1)[1] for m in METHODS}
BPP = {21: 4, 22: 4, 32: 4, 33: 4, 31: 4, 35: 4, 34: 4, 114: 4, 112: 4, 75: 4, 77: 4, 71: 4, 20: 3, 23: 2, 24: 2, 25: 2, 26: 2,
       30: 2, 51: 2, 81: 2, 111: 2, 29: 2, 80: 2, 28: 1, 50: 1, 41: 1, 52: 1, 27: 1, 36: 8, 113: 8, 115: 8, 116: 16}
BLOCK = {0x31545844: 8, 0x32545844: 16, 0x33545844: 16, 0x34545844: 16, 0x35545844: 16}


VP_KEYED = ("dev.GetDeviceCaps", "dev.GetCreationParameters")
LEGACY_VP = 0x40   # tables before 2026-11-30 keyed these by nothing: every probed device was 0x50 (HARDWARE_VP | PUREDEVICE)


def read_base(path):
    """rows of a generated rh_dev_ref.h → {(name, args): (hr, out-hex)}, its pitch alignment, its ref count"""
    import re
    src = open(path).read()
    names = {v: k for k, v in ENUM.items()}
    blob = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})\b", src.split("DEVREF_BYTES", 1)[1]))
    table = {}
    for e, na, a, hr, n, off in re.findall(r"\{ (DR_\w+), (\d+), \{ ([^}]*) \}, \(int32_t\)0x([0-9a-f]+)u, (\d+), (\d+) \}", src):
        name, na = names[e], int(na)
        args = tuple(int(x, 16) for x in a.split(", ")[:na]) if na else ()
        if name in VP_KEYED and not args:
            args = (LEGACY_VP,)
        hr = int(hr, 16); hr = hr - (1 << 32) if hr >= 1 << 31 else hr
        table[(name, args)] = (hr, blob[int(off):int(off) + int(n)].hex())
    align = int(re.search(r"#define DEV_PITCH_ALIGN (\d+)u", src).group(1))
    nrefs = int(re.search(r"#define DEV_REF_REFS (\d+)", src).group(1))
    nlocks = int(re.search(r"(\d+) measured locks", src).group(1))
    return table, (align, nlocks), nrefs


def main():
    table, pitches, refs = {}, set(), set()
    argv, base_align, base_locks, base_refs = sys.argv[1:], None, 0, 0
    if argv[:1] == ["--base"]:
        table, (base_align, base_locks), base_refs = read_base(argv[1])
        argv = argv[2:]
    base_keys = set(table)
    for path in argv:
        for line in open(path, errors="replace"):
            line = line.strip()
            if " -> " not in line:
                continue
            lhs, rhs = line.split(" -> ", 1)
            name, *args = lhs.split()
            r = rhs.split()
            hr, out = int(r[0], 16), (r[1] if len(r) > 1 else "")
            hr = hr - (1 << 32) if hr >= 1 << 31 else hr
            if name == "res.LockRect":
                pitches.add((tuple(int(x, 16) for x in args), int.from_bytes(bytes.fromhex(out), "little", signed=True)))
                continue
            if name.startswith("ref."):
                refs.add((name, tuple(int(x, 16) for x in args)))
                continue
            if name not in ENUM:
                sys.exit(f"unknown probe method {name} in {path}")
            key = (name, tuple(int(x, 16) for x in args))
            if name in VP_KEYED and not key[1]:
                key = (name, (LEGACY_VP,))
            if key in table and table[key] != (hr, out):
                if name == "d3d.GetAdapterMonitor":
                    continue
                if key in base_keys:   # the frozen reference wins (host state such as the desktop's refresh moves)
                    print(f"/* WARNING: {key} kept from --base: {table[key]}; {path} answered {(hr, out)} */", file=sys.stderr)
                    continue
                sys.exit(f"inconsistent reference answer for {key}: {table[key]} vs {(hr, out)}")
            table[key] = (hr, out)
    # the mode list obeys the table's own counts (a base count that won over a new log's leaves the log's modes unreachable)
    for (name, args) in [k for k in table if k[0] == "d3d.EnumAdapterModes"]:
        cnt = table.get(("d3d.GetAdapterModeCount", args[:2]))
        if cnt is not None and args[2] >= cnt[0]:
            del table[(name, args)]
    # the pitch rule
    align = None
    for a in ((base_align,) if base_align else (1, 2, 4, 8, 16, 32, 64, 128, 256)):
        ok = True
        for (kind, fmt, w, h, lv, pool), p in pitches:
            if fmt in BLOCK:
                ok &= p == (w + 3) // 4 * BLOCK[fmt]
            elif fmt in BPP:
                ok &= p == (w * BPP[fmt] + a - 1) // a * a
        if ok:
            align = a
            break
    if align is None:
        bad = sorted(pitches)[:20]
        sys.exit(f"no alignment explains the measured pitches: {bad}")
    # the reference-count model
    for name, a in sorted(refs):
        if name == "ref.GetSurfaceLevel":
            tc0, tc1, sa, sr = a
            if not (tc1 == tc0 + 1 and sa == tc1 + 1 and sr == tc1):
                print(f"/* WARNING: level surface counts {a}: not the container's count */", file=sys.stderr)
        elif a[0] and a[1] != a[2]:
            print(f"/* WARNING: {name} changed the public count {a[1]} -> {a[2]} */", file=sys.stderr)
    blob, rows = bytearray(), []
    for (name, args), (hr, out) in sorted(table.items(), key=lambda kv: (METHODS.index(kv[0][0]), kv[0][1])):
        b = bytes.fromhex(out) if out else b""
        rows.append((ENUM[name], args, hr, len(b), len(blob)))
        blob += b
    print("/* rh_dev_ref.h — GENERATED by tools/rhost/gen_dev_ref.py from --d3d-probe logs of the reference machine (the Windows\n"
          " * box's GPU): what its Direct3D 9 answered retail and D3DX over the corpus. Do not edit; re-probe and regenerate. */")
    print("#pragma once")
    print("enum { " + ", ".join(ENUM[m] for m in METHODS) + " };")
    print("typedef struct { uint16_t m, na; uint32_t a[6]; int32_t hr; uint32_t on, off; } devref_t;")
    print(f"#define DEV_PITCH_ALIGN {align}u   /* {len(pitches) + base_locks} measured locks */")
    print(f"#define DEV_REF_REFS {len(refs) + base_refs}   /* reference-count measurements checked by the generator */")
    print("static const devref_t DEVREF[] = {")
    for e, args, hr, n, off in rows:
        a = ", ".join(f"0x{x:x}" for x in args) or "0"
        print(f"    {{ {e}, {len(args)}, {{ {a} }}, (int32_t)0x{hr & 0xffffffff:x}u, {n}, {off} }},")
    print("};")
    print(f"static const uint8_t DEVREF_BYTES[{max(len(blob), 1)}] = {{")
    for i in range(0, len(blob), 32):
        print("    " + ", ".join(f"0x{x:02x}" for x in blob[i:i + 32]) + ",")
    if not blob:
        print("    0")
    print("};")


if __name__ == "__main__":
    main()
