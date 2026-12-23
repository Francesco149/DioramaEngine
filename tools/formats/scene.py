r"""scene — the map table (scenelist.sl) and the per-map scene files, parsed and checked (docs/formats/map.md).

Readers (the port): scenelist.sl src/gdata.c scene_list_load FUN_004418f0; map_find src/gscr_scene.c FUN_00440b30; the map
load src/gload.c map_load FUN_0043fac0 → script_start src/gscript.c FUN_0043e070 ("<dir><last>.xso"); the map script's
funcids 40..46 (gscript_vm.c) → .SOB / .SEF / .SFO / .SCM / .SEN / .SCT / .SBE (scene_file_load FUN_0043d210: magic,
version 0, record size).

  python3 tools/formats/scene.py --check     the map table, every map's room by the engine's rule, every scene file
  python3 tools/formats/scene.py --rooms     one line per map record: its script, the files its script loads, its model
"""
import collections
import struct
import sys

import gamefs
import sob as sobfmt
import xso

MAPREC = 232
# funcid → (extension, magic, record size, missing_ok) — the map script's file loaders (gscript_vm.c 40..46)
FILES = {40: (".SOB", 0x424F53, 0x2A8, False), 41: (".SEF", 0x464553, 0x5C, True), 42: (".SFO", 0x4F4653, 0x40, True),
         43: (".SCM", 0x4D4353, 0x410, False), 44: (".SEN", 0x4E4553, 0x25C, True), 45: (".SCT", 0x544353, 0x2B0, True),
         46: (".SBE", 0x5A4253, 0x1B0, True)}


def maps(A):
    b = A.get("MAP\\SCENELIST.SL")
    z, n = struct.unpack_from("<II", b, 0)
    out = []
    for i in range(n):
        r = b[8 + MAPREC * i:8 + MAPREC * (i + 1)]
        out.append({"i": i, "id": struct.unpack_from("<H", r, 0)[0], "light": r[2], "music": r[3],
                    "dir": gamefs.cstr(r[4:0x54], "latin1"), "name": gamefs.cstr(r[0x54:0x84]),
                    "scene": gamefs.cstr(r[0x84:0xD4], "latin1"), "fD4": struct.unpack_from("<3f", r, 0xD4),
                    "wE0": struct.unpack_from("<h", r, 0xE0)[0], "pos": struct.unpack_from("<2h", r, 0xE2),
                    "wE6": struct.unpack_from("<h", r, 0xE6)[0], "raw": r})
    return z, len(b), out


def find(ms, d):
    """map_find (slash 1): the record whose directory equals d made a directory (case-insensitive)"""
    d = d.replace("/", "\\")
    if d and not d.endswith("\\"):
        d += "\\"
    for m in ms:
        if m["dir"].lower() == d.lower():
            return m
    return None


def calls(A, path, fns):
    """→ [(funcid, the first string operand)] of the script's calls with those funcids"""
    b = A.get(path)
    if b is None:
        return None
    x = xso.parse(b)
    out = []
    for ent in x["entries"]:
        if ent[0] != 0:
            continue
        ss = xso.strings(b, x["base"], ent)
        for _pc, op, fn, d in xso.walk(b, x["base"], ent):
            if op == 2 and fn in fns and d:
                out.append((fn, ss[d[0]] if 0 <= d[0] < len(ss) else None))
    return out


def room(A, m):
    """the engine's room for map record m: its script, the files funcids 40..46 name (one level of funcid 55), record 0's
    model of the first .SOB and that model's collision files"""
    d = "MAP\\" + m["dir"].upper()
    last = m["dir"].rstrip("\\").split("\\")[-1].upper()
    script = d + last + ".XSO"
    c = calls(A, script, set(FILES) | {55})
    if c is None:
        return {"script": script, "missing": True}
    files = [(fn, s) for fn, s in c if fn in FILES and s]
    sub = []
    if not any(fn == 40 for fn, _ in files):
        for fn, s in c:
            if fn == 55 and s:
                p = d + s.upper() + ("" if "." in s else ".XSO")
                cc = calls(A, p, set(FILES)) or []
                files += [(f2, s2) for f2, s2 in cc if s2]
                sub.append(p)
    sobs = [s for fn, s in files if fn == 40]
    model, cols = "", []
    if sobs:
        b = A.get(d + sobs[0].upper() + ".SOB")
        if b:
            r0 = sobfmt.records(b)[0]
            if r0["type"] != 2:
                model = A.norm(r0["model"])
                cols = sobfmt.model_cols(A, r0["model"]) or []
    return {"script": script, "missing": False, "files": files, "sub": sub, "sobs": sobs, "model": model, "cols": cols}


def check_family(A, ms):
    """every scene file of the seven kinds: header and size; .SEN records' target maps; .SCT kinds"""
    st = collections.Counter()
    out = []
    kinds = set()
    ck = A.get("MISC\\CASTINFO.DAT")
    if ck:
        size, n = struct.unpack_from("<II", ck, 8)                 # (Ys VI 0x80, Felghana 0x200)
        kinds = {gamefs.cstr(ck[16 + size * i:16 + size * i + 0x30], "latin1") for i in range(n)}   # kind_find: strcmp
    sen = collections.Counter()
    for fn, (ext, magic, size, _ok) in sorted(FILES.items()):
        for nm in A.names(ext):
            b = A.get(nm)
            if b is None:
                st[f"{ext} unreadable"] += 1
                continue
            h = struct.unpack_from("<4I", b, 0)
            st[f"{ext} files"] += 1
            if h[:3] != (magic, 0, size):
                st[f"{ext} header mismatch"] += 1
                out.append(f"{nm}: header {h[0]:#x} {h[1]} {h[2]:#x}")
                continue
            if len(b) != 16 + size * h[3]:
                st[f"{ext} size != 16 + n x record"] += 1
                out.append(f"{nm}: {len(b)} bytes for {h[3]} records")
            st[f"{ext} records"] += h[3]
            for i in range(h[3]):
                r = b[16 + size * i:16 + size * (i + 1)]
                if ext == ".SEN":
                    tgt = gamefs.cstr(r[0x128:0x178], "latin1")
                    if not tgt:
                        sen["no target map (record skipped)"] += 1
                        continue
                    if not find(ms, tgt):
                        sen["target not in the map table (RuntimeError g_scene.cpp 893)"] += 1
                        out.append(f"{nm} #{i}: target {tgt} not a map")
                    sen[f"kind {struct.unpack_from('<i', r, 0x248)[0]}"] += 1
                    sen[f"kill {struct.unpack_from('<i', r, 0x244)[0]}"] += 1
                    sen["label set" if r[0] else "label empty (the spawn ignored)"] += 1
                    if any(r[0x50:0x104]) or any(r[0x178:0x22C]) or any(r[0x24C:0x25C]):
                        sen["unread bytes non-zero"] += 1
                elif ext == ".SCT" and kinds:
                    k = gamefs.cstr(r[0:0x20], "latin1")
                    st[".SCT kind known" if k in kinds else ".SCT kind not in castinfo (record skipped)"] += 1
                    if k in kinds and k == "CAST_ADOL":
                        st[".SCT player placements"] += 1
                elif ext == ".SFO" and i >= 16:
                    st[".SFO records past 16 (ignored)"] += 1
    return st, sen, out


def check(game=gamefs.GAME):
    A = gamefs.Archive(game)
    z, size, ms = maps(A)
    print(f"scenelist.sl: header {z}, {len(ms)} records, {size} bytes (8 + 232 n: {size == 8 + MAPREC * len(ms)})")
    st = collections.Counter()
    out = []
    st["id == index"] = sum(m["id"] == m["i"] for m in ms)
    dirs = collections.Counter(m["dir"].lower() for m in ms)
    st["duplicate directories"] = sum(1 for v in dirs.values() if v > 1)
    print(f"  ids == index: {st['id == index']}/{len(ms)}; light sets {sorted(set(m['light'] for m in ms))}; "
          f"music {sorted(set(m['music'] for m in ms))}")
    sc = [m for m in ms if m["scene"]]
    bad = [m["scene"] for m in sc if not find(ms, m["scene"])]
    print(f"  +0x84 scene set: {len(sc)} records, {len(set(m['scene'] for m in sc))} distinct, unresolved {bad}")
    print(f"  +0xE2/+0xE4 marker: 999/999 {sum(m['pos'] == (999, 999) for m in ms)}, (0, 0) {sum(m['pos'] == (0, 0) for m in ms)},"
          f" x {min(m['pos'][0] for m in ms)}..{max(m['pos'][0] for m in ms if m['pos'][0] != 999)},"
          f" y {min(m['pos'][1] for m in ms)}..{max(m['pos'][1] for m in ms if m['pos'][1] != 999)}")
    print(f"  unread: +0xD4 (3 f32) non-zero {sum(any(m['fD4']) for m in ms)}; +0xE0 values {sorted(set(m['wE0'] for m in ms))};"
          f" +0xE6 values {sorted(set(m['wE6'] for m in ms))}; +0x84 set ⇔ +0xD4 set: "
          f"{all(bool(m['scene']) == any(m['fD4']) for m in ms)}")
    rooms = collections.Counter()
    for m in ms:
        d = m["dir"]
        if not d.lower().startswith("s_"):
            rooms["no room (record 0 / title / demo)"] += 1
            continue
        r = room(A, m)
        if r["missing"]:
            rooms["map script missing"] += 1
            out.append(f"map {m['i']} {d}: no {r['script']}")
            continue
        if not r["sobs"]:
            rooms["script loads no .SOB"] += 1
            out.append(f"map {m['i']} {d}: its script loads no .SOB")
            continue
        rooms["rooms"] += 1
        last = d.rstrip("\\").split("\\")[-1].upper()
        if r["sub"]:
            rooms[".SOB named by a started script (funcid 55)"] += 1
        if r["model"] != "MAP\\" + d.upper() + last + ".YMO":
            rooms["record 0 is another model"] += 1
            out.append(f"map {m['i']} {d}: record 0 = {r['model']}")
        sets = {s for s, _p, ok in r["cols"] if ok}
        rooms["rooms with " + "+".join(sorted(sets) or ["no collision"])] += 1
        for fn, s in r["files"]:
            ext, _mg, _sz, ok = FILES[fn]
            if A.get("MAP\\" + d.upper() + s.upper() + ext) is None:
                rooms[f"named {ext} absent" + ("" if ok else " (RuntimeError)")] += 1
                if not ok:
                    out.append(f"map {m['i']} {d}: {s}{ext} absent")
    for k in sorted(rooms):
        print(f"  {k}: {rooms[k]}")
    fst, sen, fout = check_family(A, ms)
    print("scene files:", ", ".join(f"{k} {v}" for k, v in sorted(fst.items())))
    print(".SEN records:", dict(sen))
    for line in (out + fout)[:40]:
        print("  outlier:", line)
    return 0


def list_rooms(game=gamefs.GAME):
    A = gamefs.Archive(game)
    _z, _s, ms = maps(A)
    for m in ms:
        if not m["dir"].lower().startswith("s_"):
            print(f"{m['i']:4d} {m['dir'] or '(empty)'}")
            continue
        r = room(A, m)
        if r["missing"]:
            print(f"{m['i']:4d} {m['dir']:18s} no script")
            continue
        fs = " ".join(f"{s}{FILES[fn][0].lower()}" for fn, s in r["files"])
        print(f"{m['i']:4d} {m['dir']:18s} {fs}  model {r['model'] or '-'}  {' '.join(s for s, _p, ok in r['cols'] if ok)}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--check"]:
        sys.exit(check())
    if a == ["--rooms"]:
        list_rooms()
        sys.exit(0)
    print(__doc__)
