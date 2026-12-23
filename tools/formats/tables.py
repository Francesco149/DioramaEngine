r"""tables — the boot-time data tables, parsed and checked (docs/formats/tables.md).

Readers (the port, src/gdata.c): scn_data_load FUN_00440c00 (castinfo / enemyinfo / invinfo / gameinfo / eex .dat),
the effect lists 0x427ed0 / 0x42a070 (efttex / eftmesh / eftlist .dat), the .ef2 effects 0x429dc0.

  python3 tools/formats/tables.py --check
"""
import collections
import struct
import sys

import gamefs

SCN = (("MISC\\CASTINFO.DAT", 0x80), ("MISC\\ENEMYINFO.DAT", 0x108), ("MISC\\INVINFO.DAT", 0xB8),
       ("MISC\\GAMEINFO.DAT", 0x150), ("MISC\\EEX.DAT", 0x40))
EFT = (("EFFECT\\EFT\\EFTTEX.DAT", 200, False), ("EFFECT\\EFT\\EFTMESH.DAT", 200, True), ("EFFECT\\EFT\\EFTLIST.DAT", 256, True))


def check(game=gamefs.GAME):
    A = gamefs.Archive(game)
    rc = 0
    for nm, size in SCN:
        b = A.get(nm)
        if b is None:
            print(f"{nm}: missing (RuntimeError g_scn_data.cpp:100)")
            rc = 1
            continue
        m0, m1, sz, n = struct.unpack_from("<4I", b, 0)
        if nm == "MISC\\CASTINFO.DAT" and sz == 0x200:
            size = 0x200                                   # Felghana's actor kinds
        ok = sz == size and len(b) == 16 + sz * n
        print(f"{nm}: +0 {m0:#010x} +4 {m1:#010x}, record {sz:#x} (engine {size:#x}), {n} records, {len(b)} bytes"
              f"{'' if ok else '  MISMATCH'}")
        rc |= not ok
    b = A.get("MISC\\CASTINFO.DAT")
    size, n = struct.unpack_from("<II", b, 8)
    st = collections.Counter()
    for i in range(n):
        r = b[16 + size * i:16 + size * (i + 1)]
        name = gamefs.cstr(r[0:0x30], "latin1")
        kind, state, aso, side = struct.unpack_from("<4i", r, 0x60)
        st["kind == index"] += kind == i
        st[f"side {side}"] += 1
        st["live (+0x70) zero"] += struct.unpack_from("<I", r, 0x70)[0] == 0
        st["+0x78..+0x7F zero"] += not any(r[0x78:0x80])
        st["cyl (+0x5C) in {0, 1}"] += struct.unpack_from("<i", r, 0x5C)[0] in (0, 1)
        if i == 0:
            first = name
        if name == "CAST_ADOL":
            st["CAST_ADOL at index"] = i
    print(f"  castinfo: first {first!r}; " + ", ".join(f"{k} {v}" for k, v in sorted(st.items())))
    for nm, cap, le in EFT:
        b = A.get(nm)
        z, n = struct.unpack_from("<II", b, 0)
        ok = z == 0 and (n <= cap if le else n < cap) and len(b) == 8 + 84 * n
        recs = [(struct.unpack_from("<I", b, 8 + 84 * i)[0], gamefs.cstr(b[12 + 84 * i:8 + 84 * (i + 1)], "latin1"))
                for i in range(n)]
        ids = [r[0] for r in recs]
        print(f"{nm}: header {z}, {n} records (cap {cap}), {len(b)} bytes{'' if ok else '  MISMATCH'}; ids "
              f"{min(ids)}..{max(ids)}, {len(set(ids))} distinct; empty names {sum(1 for r in recs if not r[1])}")
        rc |= not ok
        if nm.endswith("EFTLIST.DAT"):
            miss = 0
            for _id, name in recs:
                if not name:
                    continue
                p = "EFFECT\\EFT\\" + name.upper().rsplit(".", 1)[0] + ".EF2"
                miss += A.get(p) is None
            print(f"  eftlist names without their .ef2: {miss}")
    for nm, _size in SCN[1:]:
        b = A.get(nm)
        size, n = struct.unpack_from("<II", b, 8)
        zero = [o for o in range(0, size, 4) if not any(b[16 + size * i + o:16 + size * i + o + 4].strip(b"\0") for i in range(n))]
        runs = []
        for o in zero:
            if runs and o == runs[-1][1]:
                runs[-1][1] = o + 4
            else:
                runs.append([o, o + 4])
        print(f"{nm}: dwords zero in every record: {' '.join(f'{a:#x}..{e - 1:#x}' for a, e in runs) or 'none'}")
    ef = collections.Counter()
    for nm in A.names(".EF2"):
        b = A.get(nm)
        h = struct.unpack_from("<4s7I", b, 0)
        ok = h[0] == b"EF2\0" and h[1:4] == (5, 0x10, 1) and len(b) == 0x20 + h[4]
        per = (h[4] - 2 * h[5]) / h[6] if h[6] else 0       # template 0xF0 + definition 0x91C (Felghana 0x924)
        ok = ok and (per in (0xA0C, 0xA14) or (not h[6] and h[4] == 2 * h[5]))
        ef[f"ok, {int(per):#x} an effect" if ok else "mismatch"] += 1
        ef[f"+0x1C {h[7]}"] += 1
    print(f".EF2: {dict(ef)}")
    return rc


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        sys.exit(check())
    print(__doc__)
