#!/usr/bin/env python3
"""prove_no_retail_code.py — the standalone runs no retail code, and our binaries ship none of retail's bytes.

The standalone (rhost.exe --standalone, the product build/rhost/diorama-standalone.exe) maps only the DATA sections of the
user's own ys6_win_dx9.exe; the code range holds INT3 plus a 5-byte `jmp` into port code at every hooked entry
(docs/plans/standalone.md, tools/standalone/README.md). This tool re-derives the claims from the files, independently of
the C side (OpenSummoners' tools/standalone/prove_no_retail_code.py, adapted):

  1. product  — (no game needed) the product exe is ours: a GUI PE at 0x100000, fixed base; every executable section lies
                below retail's image (0x400000..); the range retail is mapped into is the .bss hole (no file bytes:
                nothing of ours can be pre-filled there); the built-in hook spec is the gate's (rhost.py standalone-spec);
                the build compiles every host object -DRH_PRODUCT and retail_map.h's full-image copy is compiled out
                under it (the product has no path that maps retail code)
  2. image    — (needs the game exe) the copy rule (headers + every section without CNT_CODE / MEM_EXECUTE) takes no
                code: the copied sections are non-executable, no IDA function lies in one (needs the IDA export), and
                their prologue density is nil
  3. bytes    — (needs the game exe) our binaries hold no 16-byte window of retail's .text / .data / .rdata, windows
                with no information of their own (boring(): <= 3 distinct bytes, <= 2 distinct steps, a slice of a 16- /
                32-bit integer progression, one <= 64-bit scalar among zeros) and text (texty(): names and format strings
                the code has to spell — ASCII only) aside. Code: every span shared with retail .text (seeded by a 16-byte
                window, extended both ways; retail .text in an IDA function, or matched by our executable bytes) must be
                < 128 B and cover no whole retail function — what remains is the same C compiled to the same encoding
                (runs of x87 field stores), listed. Data: NO window — every span is listed with the symbol of ours it sits
                in and the retail object it equals (library = only FLIRT-library code reads it there: MSVC CRT / zlib
                tables; game = the game's own tables); --spans F writes them all. The port's transcribed tables are read
                at their retail VAs in these builds (src/retail_data.h; check_retail_tables.py checks the transcriptions)
  4. audit    — (--audit RUN/standalone_audit.txt, repeatable) a run's audit, written after the seal before the first port
                instruction: verdict OK, only data copied, every non-thunk code byte INT3, no retail .text window in
                memory, nothing executable outside the code range; the thunks = the gate's hook set

  nix develop --command python3 tools/standalone/prove_no_retail_code.py [--ed ysf] [--game-exe F] [--audit A ..] [--no-game]
--ed ysf (or DE_ED=ysf): the second game — ysf_win_dx9.exe and build/rhost-ysf/diorama-standalone-felghana.exe (names above: Ys VI's). Its
hook spec is `replace:*` = every row of tools/rhost/ysf/ports/*.json: check 1 looks for each row's name in the product.
--no-game (CI, tools/ci/build_all.sh): only the checks that need no game file (1, and 4 with --audit); the others are
skipped with a note. Without --no-game a missing game exe is a skip too (noted), unless --require-game.
Exit 0 = every check that ran PASSES. One line per check (+ details on FAIL)."""
import argparse
import bisect
import collections
import csv
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
_eds = [b for a, b in zip(sys.argv, sys.argv[1:]) if a == "--ed"] + [a[5:] for a in sys.argv if a.startswith("--ed=")]
ED = (_eds or [os.environ.get("DE_ED") or "dx9"])[-1]
if ED not in ("dx9", "ysf"):
    sys.exit(f"edition {ED}? (dx9 | ysf)")
os.environ["DE_ED"] = ED   # rhost.py's standalone_hooks()
IDA = os.path.join(os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida")), ED)
RETAIL_LO = 0x400000
if ED == "ysf":
    GAME, EXE = os.path.join(EPHE, "game", "ysf"), "ysf_win_dx9.exe"
    PRODUCT = os.path.join(ROOT, "build", "rhost-ysf", "diorama-standalone-felghana.exe")
    RETAIL_SHA256 = "94e33171740a94896fffde4c20a9c6c3ea43de69aa7fdf0b69a69e2002f7d393"   # docs/reference/vendor-exe.md
    RETAIL_HI = 0x62b000
else:
    GAME, EXE = os.environ.get("DIORAMA_GAME", "/mnt/ephemeral/ys6-decomp/game"), "ys6_win_dx9.exe"
    PRODUCT = os.path.join(ROOT, "build", "rhost", "diorama-standalone.exe")
    RETAIL_SHA256 = "8f759b0238796d5eb978c2dd347b711ea9ac4087bde9e67732a01445e116b7ef"   # docs/reference/vendor-exe.md
    RETAIL_HI = 0x5ed000
SCN_CODE, SCN_EXEC, SCN_UNINIT = 0x20, 0x20000000, 0x80
WIN = 16
MAXRUN = 128

results = []


def check(name, ok, detail=""):
    results.append((name, ok))
    print(f"{'PASS' if ok else 'FAIL'}  {name}" + (f"\n      {detail}" if detail and not ok else ""), flush=True)


def info(msg):
    print(f"info  {msg}", flush=True)


def skip(msg):
    print(f"skip  {msg}", flush=True)


def pe(path):
    b = open(path, "rb").read()
    o = struct.unpack_from("<I", b, 0x3c)[0]
    nsec = struct.unpack_from("<H", b, o + 6)[0]
    optsz = struct.unpack_from("<H", b, o + 20)[0]
    ib, = struct.unpack_from("<I", b, o + 52)
    size_img, = struct.unpack_from("<I", b, o + 80)
    subsys, dllch = struct.unpack_from("<HH", b, o + 92)
    secs = []
    for i in range(nsec):
        s = o + 24 + optsz + 40 * i
        name = b[s:s + 8].rstrip(b"\0").decode("latin1")
        vs, va, rs, rp = struct.unpack_from("<IIII", b, s + 8)
        ch, = struct.unpack_from("<I", b, s + 36)
        secs.append(dict(name=name, va=ib + va, vs=vs or rs, rs=rs, rp=rp, raw=b[rp:rp + min(rs, vs or rs)], ch=ch))
    return dict(path=path, data=b, ib=ib, size=size_img, subsys=subsys, dllch=dllch, secs=secs)


def is_code(s):
    return bool(s["ch"] & (SCN_CODE | SCN_EXEC))


def ida_functions():
    p = os.path.join(IDA, "functions_ida.tsv")
    if not os.path.exists(p):
        return None
    out = []
    for r in csv.reader(open(p), delimiter="\t"):
        if re.match(r"^[0-9a-f]{8}$", r[0]):
            out.append((int(r[0], 16), int(r[1]), r[2], r[3] == "1"))
    return sorted(out)


def ida_data_users():
    """retail data object VA → the functions that reference it (data_xrefs.tsv)"""
    p = os.path.join(IDA, "data_xrefs.tsv")
    if not os.path.exists(p):
        return None
    users = collections.defaultdict(set)
    for r in csv.reader(open(p), delimiter="\t"):
        if len(r) > 2 and re.match(r"^[0-9a-f]{8}$", r[0]) and re.match(r"^[0-9a-f]{8}$", r[2]):
            users[int(r[0], 16)].add(int(r[2], 16))
    return users


def symbols(path):
    try:
        out = subprocess.run(["i686-w64-mingw32-nm", "-n", path], capture_output=True, text=True).stdout
    except OSError:
        return [], []
    syms = []
    for line in out.splitlines():
        f = line.split()
        if len(f) == 3:
            syms.append((int(f[0], 16), f[2]))
    return syms, [s[0] for s in syms]


def sym_at(syms, keys, va):
    i = bisect.bisect_right(keys, va) - 1
    return syms[i][1].lstrip("_") if i >= 0 else "?"


def standalone_spec():
    sys.path.insert(0, os.path.join(ROOT, "tools", "rhost"))
    import rhost   # noqa: E402
    return rhost.standalone_hooks()


def spec_names():
    """the names the spec stands for: Felghana's `*` = every row of its registry"""
    if ED == "ysf":
        standalone_spec()
        import rhost   # noqa: E402
        return sorted(rhost.ysf_rows())
    return standalone_spec()


# ------------------------------------------------------------------ 1. the product exe
def check_product(path):
    if not os.path.exists(path):
        check(f"product: {os.path.relpath(path, ROOT)} is built", False, "run tools/rhost/build.sh")
        return None
    img = pe(path)
    check(f"product: {os.path.relpath(path, ROOT)} is a GUI PE at 0x{img['ib']:x}, fixed base (no ASLR)",
          img["subsys"] == 2 and img["ib"] == 0x100000 and not (img["dllch"] & 0x40),
          f"subsystem {img['subsys']} base {img['ib']:x} dllcharacteristics {img['dllch']:04x}")
    ex = [s for s in img["secs"] if s["ch"] & SCN_EXEC]
    bad = [s for s in ex if s["va"] + s["vs"] > RETAIL_LO]
    check("product: every executable section is ours, below retail's image (" +
          ", ".join(f"{s['name']} {s['va']:08x}..{s['va'] + s['vs']:08x}" for s in ex) + ")", ex and not bad,
          "; ".join(f"{s['name']} reaches {s['va'] + s['vs']:08x}" for s in bad))
    over = [s for s in img["secs"] if s["va"] < RETAIL_HI and s["va"] + s["vs"] > RETAIL_LO]
    ok = over and all(s["rs"] == 0 and not (s["ch"] & SCN_EXEC) and (s["ch"] & SCN_UNINIT) for s in over) and \
        over[0]["va"] <= RETAIL_LO and over[-1]["va"] + over[-1]["vs"] >= RETAIL_HI
    check(f"product: retail's range {RETAIL_LO:08x}..{RETAIL_HI:08x} is our uninitialized .bss hole (no file bytes, not "
          "executable): the exe brings nothing there; the user's data sections are copied in at run time", ok,
          "; ".join(f"{s['name']} {s['va']:08x}+{s['vs']:x} raw {s['rs']} ch {s['ch']:08x}" for s in over))
    m = re.search(rb'(replace:[A-Za-z0-9_@*]+(?:,replace:[A-Za-z0-9_@*]+)*)\0', img["data"])
    spec = m.group(1).decode().split(",") if m else []
    want = ["replace:" + h for h in standalone_spec()]
    check(f"product: the built-in hook spec is the gate's ({len(spec)} hooks = rhost.py standalone_hooks() {len(want)})",
          spec == want, "rebuild (tools/rhost/build.sh) after a hook-set change" if spec != want else "")
    if ED == "ysf":
        names = spec_names()
        no = [n for n in names if b"\0" + n.encode() + b"\0" not in img["data"]]
        check(f"product: `*` = the registry: each of its {len(names)} rows is in the product", names and not no, f"absent: {no[:12]}")
    bsh = open(os.path.join(ROOT, "tools", "rhost", "build.sh")).read()
    rmap = open(os.path.join(ROOT, "tools", "rhost", "retail_map.h")).read()
    full_copy = re.search(r"#ifndef RH_PRODUCT\s*\n\s*else \{\s*/\* pure / hybrid: the whole image", rmap)
    forced = re.search(r"#ifdef RH_PRODUCT\s*\n\s*data_only = 1;", rmap)
    check("product: no path that maps retail code — build.sh compiles every host object -DRH_PRODUCT; under it retail_map.h "
          "forces data_only and compiles the full-image copy out", bool(full_copy and forced and (re.search(r'\$CC "\$\{HFLAGS\[@\]\}" -DRH_PRODUCT\n', bsh) if ED == "ysf"
                                                                                else "-DRH_PRODUCT -c" in bsh)))
    return img


# ------------------------------------------------------------------ 2. the image rule
def check_image(exe, funcs):
    text = [s for s in exe["secs"] if is_code(s)]
    copied = [s for s in exe["secs"] if not is_code(s)]
    info(f"{EXE}: copied {', '.join(s['name'] for s in copied)} (+ headers); never copied: "
         f"{', '.join(s['name'] for s in text)}")
    check(f"image: every copied section of {EXE} is non-executable data", all(not is_code(s) for s in copied))
    if funcs is None:
        skip(f"image: IDA functions not found ({IDA}): the function-in-a-copied-section test (python3 tools/ida/ida.py fetch)")
    else:
        hits = [(va, n, s["name"]) for va, sz, n, _ in funcs for s in copied if va < s["va"] + s["vs"] and va + sz > s["va"]]
        check(f"image: no IDA function (of {len(funcs)}) lies in a copied section", not hits,
              "; ".join(f"{n}@{va:08x} in {sec}" for va, n, sec in hits[:10]))

    def dens(raw):
        return raw.count(b"\x55\x8b\xec") / max(1, len(raw)) * (1 << 20)
    info("prologue 55 8B EC per MB: " + ", ".join(f"{s['name']} {dens(s['raw']):.1f}" for s in text + copied))
    return text


# ------------------------------------------------------------------ 3. retail bytes in our binaries
def lane_ap(w, k):
    """w is a slice of an arithmetic progression of k-byte little-endian integers (any phase: the lanes cut at the window's
    edges continue it)"""
    m = (1 << (8 * k)) - 1
    for p in range(k):
        full = [int.from_bytes(w[o:o + k], "little") for o in range(p, len(w) - k + 1, k)]
        if len(full) < 2:
            continue
        d = (full[1] - full[0]) & m
        if any((full[i + 1] - full[i]) & m != d for i in range(len(full) - 1)):
            continue
        first = (full[0] - d) & m          # the lane the window's head cuts into, then the run past its tail
        exp = first.to_bytes(k, "little")[k - p:] if p else b""
        for i in range(len(full) + 1):
            exp += ((full[0] + i * d) & m).to_bytes(k, "little")
        if exp[:len(w)] == w:
            return True
    return False


def boring(w):
    """a window with (next to) no information of its own — a 2-parameter pattern a compiler or a table of counters makes
    anywhere: <= 3 distinct bytes (fill, runs of 0 / 0xff); <= 2 distinct steps between neighbours (a run, a byte-wise
    progression with one plateau: MSVC's switch index bytes 00 00 01 02 ..); a slice of a progression of 16- / 32-bit
    integers (an identity order { 0, 1, 2 .. } as int32); or one <= 64-bit scalar among zeros (every non-zero byte inside one
    8-byte run: compiler-pooled literals next to alignment fill, 0.02f, the double 44.1)"""
    if len(set(w)) <= 3:
        return True
    if len({(w[i + 1] - w[i]) & 0xff for i in range(len(w) - 1)}) <= 2:
        return True
    if lane_ap(w, 2) or lane_ap(w, 4):
        return True
    nz = [i for i, c in enumerate(w) if c]
    return nz[-1] - nz[0] < 8


def texty(w):
    """a window of text — the names and format strings the code has to spell: (a) printable ASCII (+ NUL / tab /
    newlines) but <= 3 bytes, with >= 4 letters (an import's hint + name, API / file names), or (b) printable ASCII /
    NUL / tab / newlines only, at least half of it non-NUL, letters or not ("%02d:%02d:%03d", "* %s - %s *": strings are
    dense, a table of small floats / ints — 3 NULs in 4 — is not). Shift-JIS text is not text here: retail's messages
    are read from the user's exe like any other data."""
    p = sum(1 for c in w if 0x20 <= c < 0x7f or c in (0, 9, 10, 13))
    if p >= WIN - 3 and sum(1 for c in w if 0x41 <= c <= 0x5a or 0x61 <= c <= 0x7a) >= 4:
        return True
    return p == len(w) and sum(1 for c in w if c) >= WIN // 2


def fivesbits():
    """gdtoa's fivesbits[] (mingw's strtod, libmingwex): the bit lengths of 5^n, n = 0..: [0, 3, 5, 7, 10, ..] as int32"""
    return b"".join(struct.pack("<i", (5 ** n).bit_length() if n else 0) for n in range(23))


def check_bytes(exe, funcs, paths, spans_out=None):
    secs = {s["name"]: s for s in exe["secs"]}
    idx = {}
    for name in (".text", ".rdata", ".data"):
        s = secs[name]
        r = s["raw"]
        for o in range(len(r) - WIN + 1):
            w = r[o:o + WIN]
            if w not in idx and not boring(w) and not texty(w):
                idx[w] = (name, o)
    info(f"retail windows indexed: {len(idx)} distinct {WIN}-byte windows of .text / .rdata / .data (low-entropy and text aside)")
    starts = [f[0] for f in funcs] if funcs else []
    users = ida_data_users()
    objs = sorted(users) if users else []
    lib = {f[0] for f in funcs if f[3]} if funcs else set()
    fname = {f[0]: f[2] for f in funcs} if funcs else {}

    def in_func(va):
        i = bisect.bisect_right(starts, va) - 1
        return i >= 0 and va < funcs[i][0] + funcs[i][1]

    def code_bytes(va, n):
        return sum(1 for v in range(va, va + n) if in_func(v)) if funcs else n

    def whole_fn(va, n):
        if not funcs:
            return None
        i = bisect.bisect_left(starts, va)
        while i < len(funcs) and funcs[i][0] < va + n:
            if funcs[i][1] >= 16 and funcs[i][0] + funcs[i][1] <= va + n:
                return funcs[i]
            i += 1
        return None

    def provenance(va):
        if not users:
            return "?", ""
        i = bisect.bisect_right(objs, va) - 1
        if i < 0:
            return "?", ""
        u = users[objs[i]]
        kind = "library" if u and all(x in lib for x in u) else "game"
        return kind, f"obj {objs[i]:08x} read by {','.join(sorted(fname.get(x, f'{x:x}') for x in u)[:2])}"

    for path in paths:
        if not os.path.exists(path):
            skip(f"bytes: {path} not built")
            continue
        img = pe(path)
        syms, keys = symbols(path)
        code, data = [], []
        for s in img["secs"]:
            raw = s["raw"]
            o = 0
            while o < len(raw) - WIN + 1:
                t = idx.get(raw[o:o + WIN])
                if t is None:
                    o += 1
                    continue
                rs = secs[t[0]]["raw"]
                n = WIN
                while o + n < len(raw) and t[1] + n < len(rs) and raw[o + n] == rs[t[1] + n]:
                    n += 1
                k = 0
                while o - k > 0 and t[1] - k > 0 and raw[o - k - 1] == rs[t[1] - k - 1]:
                    k += 1
                sp = (s["va"] + o - k, t[0], secs[t[0]]["va"] + t[1] - k, n + k)
                at = raw.find(fivesbits())   # a table of the toolchain's own library, computed here: Felghana's achievement ids 35, 38, 40, 42 lie beside each other too
                if at >= 0 and s["va"] + at <= sp[0] and sp[0] + sp[3] <= s["va"] + at + 92:
                    info(f"  {sp[3]} B at ours {sp[0]:08x} = retail {sp[2]:08x}: inside gdtoa's fivesbits[] (the bit lengths of 5^n, computed here): not retail's")
                    o += n
                    continue
                # code: retail's side is .text and either IDA has a function there or ours is executable too (code
                # against code: IDA's function list has gaps, e.g. 0x4c20c5); else data (a switch table in .text)
                (code if t[0] == ".text" and (is_code(s) or code_bytes(sp[2], sp[3])) else data).append(sp)
                o += n
        rel = os.path.relpath(path, ROOT)
        long_ = [sp for sp in code if sp[3] >= MAXRUN]
        whole = [(sp, whole_fn(sp[2], sp[3])) for sp in code if whole_fn(sp[2], sp[3])]
        check(f"bytes: {rel} ({len(img['data']) >> 10} KB): no span shared with retail code is >= {MAXRUN} B or a whole "
              f"retail function ({len(code)} short spans, {sum(sp[3] for sp in code)} B, longest "
              f"{max((sp[3] for sp in code), default=0)} B)", not long_ and not whole,
              "; ".join(f"ours {sp[0]:08x} = retail {sp[2]:08x} +{sp[3]}" for sp in long_[:6]) +
              "; ".join(f" whole {f[2]}@{f[0]:08x}" for _, f in whole[:6]))
        by = collections.defaultdict(list)
        for sp in code:
            by[sym_at(syms, keys, sp[0])].append(sp)
        if code:
            info("  code spans by our function (the same C, the same encoding): " +
                 "; ".join(f"{fn} {len(v)}x <={max(x[3] for x in v)} B" for fn, v in sorted(by.items(), key=lambda kv: -len(kv[1]))[:12]))
        if spans_out:
            with open(spans_out, "w") as f:
                f.write("# ours\tsymbol\tretail_sec\tretail_va\tbytes\tkind\tobject\n")
                for sp in sorted(data):
                    kind, why = provenance(sp[2])
                    f.write(f"{sp[0]:08x}\t{sym_at(syms, keys, sp[0])}\t{sp[1]}\t{sp[2]:08x}\t{sp[3]}\t{kind}\t{why}\n")
            info(f"  data spans written to {spans_out}")
        tot = collections.Counter()
        rows = collections.defaultdict(lambda: [0, 0, None])
        for sp in data:
            kind, why = provenance(sp[2])
            tot[kind] += sp[3]
            r = rows[(sym_at(syms, keys, sp[0]), kind)]
            r[0] += 1; r[1] += sp[3]; r[2] = r[2] or (sp, why)
        check(f"bytes: {rel}: no 16-byte window of retail data (.rdata / .data) — {len(data)} spans, "
              f"{sum(sp[3] for sp in data)} B (" + ", ".join(f"{k} {v} B" for k, v in tot.most_common()) + ")",
              not data, "transcribed tables: " + "; ".join(
                  f"{sym} [{kind}] {n}x {b} B (ours {ex[0]:08x} = retail {ex[1]} {ex[2]:08x}, {why})"
                  for (sym, kind), (n, b, (ex, why)) in sorted(rows.items(), key=lambda kv: -kv[1][1])[:25])
              + ("; …" if len(rows) > 25 else ""))


# ------------------------------------------------------------------ 4. a run's audit
def check_audit(path, funcs):
    lines = open(path, errors="replace").read().splitlines()
    kv, ranges, thunks = {}, [], []
    for l in lines:
        f = l.split()
        if not f or l.startswith("#"):
            continue
        if f[0] == "range":
            a, b = f[2].split("..")
            ranges.append((f[1], int(a, 16), int(b, 16), int(f[4], 16), f[5]))
        elif f[0] == "thunk":
            thunks.append((int(f[1], 16), f[4] if len(f) > 4 else "?"))
        else:
            kv.setdefault(f[0], f[1:])
    tag = os.path.relpath(path, ROOT) if path.startswith(ROOT) else path
    check(f"audit {tag}: verdict OK", kv.get("verdict") == ["OK"], " ".join(kv.get("verdict", ["missing"])))
    badr = [r for r in ranges if (r[3] & (SCN_CODE | SCN_EXEC)) and r[4] == "copied"]
    check(f"audit: {len(ranges)} ranges taken from the file, every copied one data (code sections: CODE-not-copied)",
          ranges and not badr, "; ".join(f"{r[0]} {r[1]:08x}" for r in badr))
    cr = kv.get("code_range", [])
    other = int(cr[cr.index("other") + 1]) if "other" in cr else -1
    check(f"audit: the code range is INT3 but for {len(thunks)} entry thunks (other bytes: {other})", other == 0)
    rw = kv.get("retail_text_windows_compared", [])
    same = int(rw[rw.index("identical") + 1]) if "identical" in rw else -1
    cmp_ = rw[0] if rw else "?"
    check(f"audit: no 16-byte window of retail .text in memory ({cmp_} compared, identical {same})", same == 0)
    check("audit: nothing executable outside the code range", kv.get("exec_outside_code_range") == ["0"])
    info("audit: dep " + " ".join(kv.get("dep", [])) + "; exe " + " ".join(kv.get("exe", [])[:1]))
    names = {n for _, n in thunks}
    want = set(spec_names())
    missing = sorted(want - names)
    # a template's copies share one name (one row each): names are compared, not counts
    check(f"audit: the thunks are the gate's hook set ({len(names)} names / {len(thunks)} thunks; spec {len(want)})",
          not missing, f"not thunked: {missing[:12]}")
    if funcs:
        fvas = {f[0] for f in funcs}
        noent = [(va, n) for va, n in thunks if va not in fvas]
        info(f"audit: {len(noent)} thunks at entries IDA did not define as functions: " +
             " ".join(f"{n}@{va:x}" for va, n in noent[:8]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--game-exe", default=os.path.join(GAME, EXE), help="the user's exe")
    ap.add_argument("--ed", choices=("dx9", "ysf"), default=ED, help="the game (default $DE_ED, else dx9: Ys VI)")
    ap.add_argument("--product", default=PRODUCT)
    ap.add_argument("--binaries", nargs="*", help="exes for the bytes check (default: the product)")
    ap.add_argument("--audit", action="append", default=[], help="a run's standalone_audit.txt (repeatable)")
    ap.add_argument("--spans", help="write every retail-data span of the bytes check here (TSV: ours, symbol, retail VA, ..)")
    ap.add_argument("--no-game", action="store_true", help="only the checks that need no game file (CI)")
    ap.add_argument("--require-game", action="store_true", help="a missing game exe is a FAIL, not a skip")
    a = ap.parse_args()
    check_product(a.product)
    funcs = ida_functions()
    if a.no_game:
        skip(f"image / bytes: --no-game (they need the user's {EXE}; run without --no-game where the game is)")
    elif not os.path.exists(a.game_exe):
        (check if a.require_game else lambda n, ok, d="": skip(n))(
            f"image / bytes: the game exe {a.game_exe} is absent: checks skipped", False)
    else:
        import hashlib
        h = hashlib.sha256(open(a.game_exe, "rb").read()).hexdigest()
        check(f"image: {a.game_exe} is the supported build (sha256 {h[:16]}…)", h == RETAIL_SHA256)
        exe = pe(a.game_exe)
        check_image(exe, funcs)
        check_bytes(exe, funcs, a.binaries if a.binaries is not None else [a.product], a.spans)
    for p in a.audit:
        check_audit(p, funcs) if os.path.exists(p) else check(f"audit {p} exists", False)
    nfail = sum(1 for _, ok in results if not ok)
    print(f"\n{'PROVEN' if not nfail else 'NOT PROVEN'}: {len(results) - nfail}/{len(results)} checks pass", flush=True)
    return 1 if nfail else 0


if __name__ == "__main__":
    sys.exit(main())
