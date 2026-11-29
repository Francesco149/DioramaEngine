r"""yco — the collision file (.YCO) parser and checker (docs/formats/yco.md).

Layout as the engine reads it (src/gres.c col_parse FUN_004eb110, coct_load FUN_004eaef0; the triangle as gcast.h gtri):
  28-byte header: "YCO\0", u32 version 1, u32 n triangles, u32 h3, u32 h4, f32 h5, u32 h6 (h3..h6 copied to the tree, unread)
  n × 96-byte triangles, then the octree: pre-order nodes, each 0x48 bytes + ntri u32 triangle indices.

`python3 tools/formats/yco.py --check` walks every .YCO in the archives and reports counts and outliers.
"""
import collections
import math
import struct
import sys

import gamefs

TRI = 96
NODE = 0x48


def parse(b):
    """→ dict(version, n, hdr, tris [dict], nodes [dict]); raises ValueError on a structural fault"""
    magic, ver, n, h3, h4, h5, h6 = struct.unpack_from("<4sIIIIfI", b, 0)
    if magic != b"YCO\0":
        raise ValueError("magic")
    if ver != 1:
        raise ValueError(f"version {ver}")
    tris = []
    for i in range(n):
        o = 28 + TRI * i
        f = struct.unpack_from("<14f", b, o)
        tris.append({"v0": f[0:3], "v1": f[3:6], "v2": f[6:9], "n": f[9:12], "d": f[12], "len": f[13],
                     "center": struct.unpack_from("<3f", b, o + 0x38), "f44": struct.unpack_from("<f", b, o + 0x44)[0],
                     "pad48": b[o + 0x48:o + 0x54], "mark": b[o + 0x54], "kind": b[o + 0x55],
                     "rgb565": struct.unpack_from("<3H", b, o + 0x56), "pad5c": b[o + 0x5C:o + 0x60], "i": i})
    pos = 28 + TRI * n
    nodes = []

    def node(depth, slot, parent):
        nonlocal pos
        if pos + NODE > len(b):
            raise ValueError("tree runs past the file")
        box = struct.unpack_from("<6f", b, pos)
        nt, ptr = struct.unpack_from("<II", b, pos + 0x18)
        pad20 = b[pos + 0x20:pos + 0x26]
        nchild, b27 = b[pos + 0x26], b[pos + 0x27]
        kids = struct.unpack_from("<8I", b, pos + 0x28)
        pos += NODE
        idx = struct.unpack_from(f"<{nt}I", b, pos)
        pos += 4 * nt
        rec = {"box": box, "ntri": nt, "ptr": ptr, "pad20": pad20, "nchild": nchild, "b27": b27, "kids": kids, "idx": idx,
               "depth": depth, "slot": slot, "num": len(nodes) + 1,
               "parent": parent}
        nodes.append(rec)
        for j, k in enumerate(kids):
            if k:
                node(depth + 1, j, rec)
        return rec

    node(0, 0, None)
    return {"version": ver, "n": n, "hdr": (h3, h4, h5, h6), "tris": tris, "nodes": nodes, "tail": len(b) - pos}


def _file_stats(nm, b):
    """the per-file checks (a worker): → (set, Counter of findings, kinds Counter, colour Counter, hdr, n, outliers)"""
    st = collections.Counter()
    out = []
    try:
        y = parse(b)
    except (ValueError, struct.error) as e:
        return None, collections.Counter(bad=1), None, None, None, 0, [f"{nm}: {e}"]
    tail = nm[-7:-4]
    set_ = tail[2] if tail[:2] == "__" and tail[2] in "SWC" else "?"
    if y["tail"]:
        out.append(f"{nm}: {y['tail']} bytes after the tree")
    st["header 0x0C != the node count"] += y["hdr"][0] != len(y["nodes"])
    refs = bytearray(y["n"])
    for nd in y["nodes"]:
        k = [x for x in nd["kids"] if x]
        if nd["nchild"] != len(k):
            st["nchild (+0x26) != non-zero kid slots"] += 1
        if any(nd["kids"][i] == 0 for i in range(len(k))):
            st["kid slots not a prefix"] += 1
        if nd["ntri"] and k:
            st["node with both triangles and children"] += 1
        if nd["ptr"]:
            st["node +0x1C non-zero"] += 1
        num, dep, octant = struct.unpack("<IBB", nd["pad20"])
        st["node +0x20 != its 1-based pre-order number"] += num != nd["num"]
        st["node +0x24 != its depth"] += dep != nd["depth"]
        if nd["parent"] is not None:
            pb, q = nd["parent"]["box"], nd["box"]
            bits = sum(1 << a for a in range(3) if (q[a] + q[a + 3]) / 2 > (pb[a] + pb[a + 3]) / 2)
            st["node +0x25 != its octant (x 1, y 2, z 4 above the parent's centre)"] += octant != bits
        st["node +0x27 non-zero"] += nd["b27"] != 0
        st["max depth"] = max(st["max depth"], nd["depth"])
        st["max leaf triangles"] = max(st["max leaf triangles"], nd["ntri"])
        bx = nd["box"]
        for i in nd["idx"]:
            if i >= y["n"]:
                st["index out of range"] += 1
                continue
            refs[i] = 1
            t = y["tris"][i]
            for a in range(3):
                lo = min(t["v0"][a], t["v1"][a], t["v2"][a])
                hi = max(t["v0"][a], t["v1"][a], t["v2"][a])
                if lo > bx[3 + a] + 1e-3 or hi < bx[a] - 1e-3:
                    st["leaf triangle outside its node box"] += 1
                    break
    st["triangles in no leaf"] += y["n"] - sum(refs)
    kinds, rgb = collections.Counter(), collections.Counter()
    v5c = []
    for t in y["tris"]:
        v0, v1, v2, n = t["v0"], t["v1"], t["v2"], t["n"]
        c = _cross(_sub(v0, v1), _sub(v1, v2))
        L = math.sqrt(_dot(c, c))
        if L > 0:
            if max(abs(c[a] / L - n[a]) for a in range(3)) > 1e-3:
                st["normal != unit((v0-v1)x(v1-v2))"] += 1
        else:
            st["degenerate triangle"] += 1
        if abs(L - t["len"]) > 1e-3 * max(1.0, L):
            st["len (+0x34) != |cross|"] += 1
        if abs(t["d"] + _dot(n, v2)) > 1e-3 * max(1.0, abs(t["d"])):
            st["d (+0x30) != -n.v2"] += 1
        if max(abs((v0[a] + v1[a] + v2[a]) / 3 - t["center"][a]) for a in range(3)) > 1e-3:
            st["center (+0x38) != mean"] += 1
        if abs(t["f44"] - max(v0[1], v1[1], v2[1])) > 1e-4:
            st["+0x44 != max corner y"] += 1
        if any(t["pad48"]):
            st["+0x48..+0x53 non-zero"] += 1
        if t["mark"]:
            st["mark (+0x54) non-zero"] += 1
        v5c.append(struct.unpack("<I", t["pad5c"])[0])
        kinds[t["kind"]] += 1
        rgb["neutral 0x8410" if t["rgb565"] == (0x8410,) * 3 else "coloured"] += 1
    if all(x == i for i, x in enumerate(v5c)):
        st["files: +0x5C = the index"] += 1
    elif len({x - i for i, x in enumerate(v5c)}) == 1:
        st["files: +0x5C = the index + a constant"] += 1
    elif v5c == sorted(v5c):
        st["files: +0x5C ascending, with gaps"] += 1
    else:
        st["files: +0x5C other"] += 1
    return set_, st, kinds, rgb, y["hdr"][1:], y["n"], out


def _work(args):
    game, names = args
    A = gamefs.Archive(game)
    res = []
    for nm in names:
        b = A.get(nm)
        if b is None:
            res.append((nm, None))
            continue
        res.append((nm, _file_stats(nm, b)))
    return res


def _sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def check(game=gamefs.GAME, jobs=16):
    import multiprocessing
    names = gamefs.Archive(game).names(".YCO")
    chunks = [(game, names[i::jobs]) for i in range(jobs)]
    with multiprocessing.Pool(jobs) as pool:
        results = [r for part in pool.map(_work, chunks) for r in part]
    st = collections.Counter()
    sets = collections.Counter()
    kinds = collections.defaultdict(collections.Counter)
    rgb = collections.defaultdict(collections.Counter)
    files = collections.defaultdict(collections.Counter)
    hdr = collections.Counter()
    out = []
    ntris = 0
    for nm, r in results:
        if r is None:
            out.append(f"{nm}: the archive entry does not unpack (all zeros)")
            st["unreadable"] += 1
            continue
        set_, s, k, c, h, n, o = r
        out += o
        if set_ is None:
            st["bad"] += 1
            continue
        sets[set_] += 1
        ntris += n
        hdr[h] += 1
        for key, v in s.items():
            if key.startswith("max "):
                st[key] = max(st[key], v)
            else:
                st[key] += v
                if v:
                    files[key][set_] += 1
        kinds[set_].update(k)
        rgb[set_].update(c)
    print(f"{len(names)} .YCO files, {ntris} triangles; sets: __S {sets['S']}, __W {sets['W']}, __C {sets['C']}, other "
          f"{sets['?']}; unreadable {st['unreadable']}, structural failures {st['bad']}")
    print(f"tree header (h4, h5, h6) values: {dict(hdr)}")
    for k in sorted(st):
        if k not in ("bad", "unreadable"):
            print(f"  {k}: {st[k]}" + (f"  (files by set: {dict(files[k])})" if files.get(k) else ""))
    for s in "SWC?":
        if kinds[s]:
            print(f"  __{s} triangle kinds (+0x55): {dict(sorted(kinds[s].items()))}; colours (+0x56): {dict(rgb[s])}")
    for line in out[:40]:
        print("  outlier:", line)
    return 0 if not st["bad"] else 1


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        sys.exit(check())
    print(__doc__)
