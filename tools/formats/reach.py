#!/usr/bin/env python3
"""reach.py — what the shipped data can ask of the engine (docs/findings/unreached.md's data side; reads the archives, writes nothing)

  python3 tools/formats/reach.py            the map graph and the facts below
  python3 tools/formats/reach.py --check    exit 1 when a fact unreached.md rests on does not hold

Facts: the maps no exit, script or exe string leads to; the script functions no shipped .XSO calls (and those only an
unreachable map's calls); the motion functions no shipped .ASO calls; the actor kinds nothing places (.SCT), scripts (funcid
110) or spawns (SPAWNED: every kind the exe's spawner calls pass, read from the call sites of 0x453e80 / 0x453bf0 / 0x449d20);
the exit kinds of every .SEN; the tags in dialog texts; the class ids release\\xvid.ax offers."""
import collections
import os
import re
import struct
import sys

import gamefs
import scene
import xso

# 0x453e80 (child) and 0x453bf0 (spawn): the constants pushed, the table 0x5312c0, the egg 0x458638 / 0x45e7d8 (27 31 41 55) and
# 0x4746ec (37) hatches (GoXx 17 b 7 / 8: 0x4b3867, 0x4b4178), 0x47eb51 (the fifth boss: 26 36 71)
SPAWNED = {72, 43, 51, 64, 65, 67, 68, 69, 36, 35, 42, 28, 61, 38, 56, 49, 34, 29, 27, 31, 41, 55, 37, 26, 71, 13}
MOTION_NONE = (22, 29, 174, 175, 176, 181, 206, 207, 208, 213)
SCRIPT_NONE = (46, 47, 53, 54, 67, 82, 88, 93, 94, 99, 100, 104, 109, 124, 127, 130, 143, 145, 147, 174, 175, 176, 181,
               206, 207, 208, 213, 234, 237, 255)
SCRIPT_HIDDEN = (64, 135, 225)            # only a script of an unreachable map
STATES = {6: 17, 34: 45, 43: 54, 53: None, 54: None, 56: None, 57: None, 58: None}


def graph(A, ms):
    """(reachable map indices, unreachable maps): the exe's map strings, then exits (.SEN), funcids 49 / 56 / 75 / 226, +0x84"""
    exe = open(os.path.join(gamefs.GAME, "ys6_win_dx9.exe"), "rb").read()
    by = collections.defaultdict(list)
    for n in A.names(".XSO") + A.names(".SEN"):
        by[n.rsplit("\\", 1)[0] + "\\"].append(n)

    def idx(s):
        m = scene.find(ms, s)
        return m["i"] if m else None
    edge = {}
    for m in ms:
        out = {idx(m["scene"])} if m["scene"] else set()
        for n in by["MAP\\" + m["dir"].upper()] if m["dir"] else ():
            b = A.get(n)
            if n.endswith(".SEN"):
                sz, ct = struct.unpack_from("<2I", b, 8)
                out |= {idx(gamefs.cstr(b[16 + sz * i + 0x128:16 + sz * i + 0x178], "latin1")) for i in range(ct)}
                continue
            x = xso.parse(b)
            for e in x["entries"]:
                ss = xso.strings(b, x["base"], e)
                for _, op, fn, q in xso.walk(b, x["base"], e):
                    k = {56: 0, 49: 0, 75: 2, 226: 0}.get(fn) if op == 2 else None
                    if k is not None and 0 <= q[k] < len(ss):
                        out.add(idx(ss[q[k]]))
        edge[m["i"]] = out - {None}
    todo = [i for i in (idx(r.decode()) for r in set(re.findall(rb"s_[0-9a-z_]+[\\/]s_[0-9a-z_]+[\\/]?", exe, re.I))) if i is not None]
    seen = set(todo)
    while todo:
        for t in edge.get(todo.pop(), ()):
            if t not in seen:
                seen.add(t)
                todo.append(t)
    return seen, [m for m in ms if m["dir"] and m["i"] not in seen]


def motion_calls(A):
    """funcid → the .ASO files whose motions call it (docs: src/gmotion.h; 2-calls, one-operand 3..11 / 14..19)"""
    out = collections.defaultdict(set)
    for n in A.names(".ASO"):
        b = A.get(n)
        cnt = struct.unpack_from("<I", b, 8)[0]
        for i in range(cnt):
            _, _, ofs, ln, _ = struct.unpack_from("<iIIIi", b, 16 + 20 * i)
            code = struct.unpack_from("<%dI" % ln, b, 16 + 20 * cnt + ofs)
            pc = 0
            while pc < ln:
                w = code[pc]
                op = w >> 24
                assert op <= 19, (n, i, pc, hex(w))
                pc += 1
                if op == 2:
                    out[w >> 12 & 0xFFF].add(n)
                    pc += w & 0xFFF
                elif 3 <= op <= 11 or op >= 14:
                    pc += 1
    return out


def main():
    A = gamefs.Archive(gamefs.GAME)
    ms = scene.maps(A)[2]
    _, un = graph(A, ms)
    und = {("MAP\\" + m["dir"]).upper() for m in un}
    print("unreachable maps:", " ".join(m["dir"].rstrip("\\") for m in un))
    calls, kinds, tags = collections.defaultdict(set), collections.defaultdict(set), collections.Counter()
    for n in A.names(".XSO"):
        b = A.get(n)
        tags.update(t.decode() for t in re.findall(rb"<(/?[a-z]+)[:>]", b))
        x = xso.parse(b)
        for e in x["entries"]:
            for _, op, fn, q in xso.walk(b, x["base"], e):
                if op == 2:
                    calls[fn].add(n)
                    if fn == 110:
                        kinds[q[1]].add(n)
    d = A.get("MISC\\CASTINFO.DAT")
    r, cnt = struct.unpack_from("<2I", d, 8)
    names = [gamefs.cstr(d[16 + r * i:16 + r * i + 0x30]) for i in range(cnt)]
    states = [struct.unpack_from("<i", d, 16 + r * i + 0x64)[0] for i in range(cnt)]
    for n in A.names(".SCT"):
        b = A.get(n)
        sz, ct = struct.unpack_from("<2I", b, 8)
        for i in range(ct):
            k = gamefs.cstr(b[16 + sz * i:16 + sz * i + 0x20])
            if k in names:
                kinds[names.index(k)].add(n)
    exits = collections.Counter()
    for n in A.names(".SEN"):
        b = A.get(n)
        sz, ct = struct.unpack_from("<2I", b, 8)
        exits.update(struct.unpack_from("<i", b, 16 + sz * i + 0x248)[0] for i in range(ct))
    mot = motion_calls(A)
    live = lambda fs: {n for n in fs if n.rsplit("\\", 1)[0].upper() + "\\" not in und}
    ax = open(os.path.join(gamefs.GAME, "release", "xvid.ax"), "rb").read()
    print("script functions called only by an unreachable map:", {f: sorted(v)[:3] for f, v in sorted(calls.items()) if not live(v)})
    nowhere = [i for i in range(cnt) if not live(kinds[i]) and i not in SPAWNED]
    print("kinds nothing places or spawns:", " ".join(f"{i}:{names[i][5:]}/{states[i]}" for i in nowhere))
    print("exit kinds:", dict(exits), " text tags:", dict(tags))
    bad = [f"script function {f} is called: {sorted(calls[f])[:3]}" for f in SCRIPT_NONE if calls[f]]
    bad += [f"script function {f} is called from {sorted(live(calls[f]))[:3]}" for f in SCRIPT_HIDDEN if live(calls[f])]
    bad += [f"motion function {f} is called: {sorted(mot[f])[:3]}" for f in MOTION_NONE if mot[f]]
    for st, k in STATES.items():
        have = [i for i in range(cnt) if states[i] == st]
        if have != ([] if k is None else [k]) or (k is not None and k not in nowhere):
            bad.append(f"actor state {st}: kinds {have}")
    bad += ["an exit of kind 1"] if exits[1] else []
    bad += [f"text tags {dict(tags)}"] if set(tags) - {"color", "/color", "scale", "/scale"} else []
    # the filter's factory template: the name, then the class id 'xvid' (the game asks for 'divx': .rdata 0x52f77c)
    guid = lambda c: c + bytes.fromhex("00001000800000aa00389b71")
    bad += ["xvid.ax lacks its GUIDs"] if guid(b"xvid") not in ax or guid(b"divx") not in ax else []
    print("\n".join("DOES NOT HOLD: " + b for b in bad) or "facts: all hold")
    return 1 if bad and "--check" in sys.argv else 0


if __name__ == "__main__":
    sys.exit(main())
