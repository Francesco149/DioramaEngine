r"""ymo — the models (.YMO) parsed by docs/formats/ymo.md to the last byte, and checked.

  python3 tools/formats/ymo.py --check
"""
import collections
import struct
import sys

import gamefs


def parse(b, val):
    """→ bytes consumed; val collects the values met"""
    if b[:4] != b"YMO\0" or struct.unpack_from("<I", b, 4)[0] != 9:
        raise ValueError(f"header {b[:8]!r}")
    u = lambda o: struct.unpack_from("<I", b, o)[0]   # noqa: E731
    nmat, nseq, nmod, nnode, ntrk, npt, flags = u(0x14), u(0x18), u(0x1C), u(0x20), u(0x24), u(0x2C), u(0x38)
    val["flags"][flags] += 1
    for o in (0x08, 0x0C, 0x10, 0x28, 0x30, 0x34):
        val[f"header +{o:#04x}"][u(o)] += 1
    p = 0x170 + 64 * nseq + 0x184 * nmat
    val["counts"]["motions"] += nseq
    val["counts"]["materials"] += nmat
    for i in range(nnode):
        val["node +0xE4..+0xEF non-zero"][any(b[p + 0xE4:p + 0xF0])] += 1
        p += 240
    for _ in range(nmod):
        nsub, nvb, nib, nbones, _vs, nnames = struct.unpack_from("<6I", b, p + 0x40)
        p += 96 + 8 * nnames
        val["model"]["skinned" if nnames else "rigid"] += 1
        val["nvb < nib"][nvb < nib] += 1
        p += nsub * (32 + 4 * nbones)
        for kind, n in (("vb", nvb), ("ib", nib)):
            desc = [struct.unpack_from("<8I", b, p + 32 * i) for i in range(n)]
            p += 32 * n
            for d in desc:
                count, fmt, stride = d[1], d[2], d[3]
                if kind == "vb":
                    val["FVF" + (" (skinned)" if nnames else "")][hex(fmt)] += 1
                    val["vertex stride"][stride] += 1
                else:
                    val["index format / stride"][(fmt, stride)] += 1
                p += count * stride
    for _ in range(ntrk):
        nkey, nscale, nrot, npos, nmatk = struct.unpack_from("<5I", b, p + 8)
        p += 28
        k = "matrix" if nmatk else "combined" if nkey else "scale/rot/pos"
        val["track keys"][k] += 1
        p += 80 * nmatk if nmatk else 44 * nkey if nkey else 16 * nscale + 20 * nrot + 16 * npos
    p += 52 * npt
    val["counts"]["points"] += npt
    if flags & 1:
        p += 8
    return p


def check(game=gamefs.GAME):
    A = gamefs.Archive(game)
    st = collections.Counter()
    val = collections.defaultdict(collections.Counter)
    col = collections.Counter()
    for nm in A.names(".YMO"):
        b = A.get(nm)
        st["files"] += 1
        try:
            end = parse(b, val)
        except (ValueError, struct.error) as e:
            st["failed"] += 1
            print(f"  {nm}: {e}")
            continue
        st["consumed exactly" if end == len(b) else "bytes left over" if end < len(b) else "read past the end"] += 1
        if end != len(b) and st["shown"] < 5:
            st["shown"] += 1
            print(f"  {nm}: consumed {end} of {len(b)}")
        three = [gamefs.cstr(b[o:o + 80], "latin1").upper() for o in (0x7C, 0xCC, 0x11C)]
        key = "".join(s for s, n in zip("SWC", three) if n.removesuffix(".YCO").endswith("__" + s))
        col[(key or "-") + (" + other names" if sum(map(bool, three)) != len(key) else "")] += 1
    del st["shown"]
    print(dict(st))
    print(f"  collision names set (+0x7C/+0xCC/+0x11C): {dict(col)}")
    for k, v in val.items():
        print(f"  {k}: {len(v)} values, " + ", ".join(f"{a}×{n}" for a, n in v.most_common(8)))


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        check()
    else:
        print(__doc__)
