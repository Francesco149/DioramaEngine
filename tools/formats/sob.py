r"""sob — the placed-object file (.SOB) parser and checker (docs/formats/sob.md).

The engine's reader: src/gscr_scene.c map_objs_load FUN_0043ecd0 (script funcid 40) through scene_file_load FUN_0043d210
("SOB\0", version 0, 0x2A8-byte records); each record a GoMesh (src/gwnddemo.c mesh_setup FUN_0048f1c0) or, type 2, a
GoSkyBox (src/gmisc2.c skybox_setup FUN_00497bd0).

  python3 tools/formats/sob.py --check     every .SOB: header, records, the models and their collision files
"""
import collections
import struct
import sys

import gamefs

REC = 0x2A8
MAGIC = 0x424F53                                   # "SOB\0"
YMO_COL = ((0x7C, "__S", "col_c"), (0xCC, "__W", "col_b"), (0x11C, "__C", "col_a"))   # mesh_setup: ctx +0xBC / +0x10C / +0x15C


def records(b):
    magic, ver, size, n = struct.unpack_from("<4I", b, 0)
    if (magic, ver, size) != (MAGIC, 0, REC):
        raise ValueError(f"header {magic:#x} {ver} {size:#x}")
    if len(b) != 16 + REC * n:
        raise ValueError(f"size {len(b)} for {n} records")
    out = []
    for i in range(n):
        r = b[16 + REC * i:16 + REC * (i + 1)]
        f = lambda o, k=3: struct.unpack_from(f"<{k}f", r, o)   # noqa: E731
        out.append({
            "model": gamefs.cstr(r[0:0x104], "latin1"), "pos": f(0x104), "rot": f(0x110), "scale": f(0x11C),
            "name": gamefs.cstr(r[0x128:0x148], "latin1"), "type": struct.unpack_from("<i", r, 0x148)[0],
            "flags": struct.unpack_from("<I", r, 0x14C)[0], "u150": struct.unpack_from("<I", r, 0x150)[0],
            "hp_str_def": struct.unpack_from("<3i", r, 0x154), "u160": r[0x160:0x168],
            "radius": f(0x168, 1)[0], "ofs": f(0x16C), "half_h": f(0x178, 1)[0], "cyl": struct.unpack_from("<i", r, 0x17C)[0],
            "talk": struct.unpack_from("<i", r, 0x180)[0], "u184": r[0x184:0x188],
            "script": gamefs.cstr(r[0x188:0x1A8], "latin1"), "str_d": gamefs.cstr(r[0x1A8:0x2A8], "latin1"),
            "raw": r})
    return out


def model_cols(A, model):
    """→ [(set, the .yco path the engine builds ("<dir of model><name>.z" minus the .z), exists)] for the model's slots"""
    b = A.get(model)
    if b is None:
        return None
    d = A.norm(model).rsplit("\\", 1)[0] + "\\"
    out = []
    for off, set_, _part in YMO_COL:
        nm = gamefs.cstr(b[off:off + 80], "latin1")
        if nm:
            out.append((set_, d + nm.upper(), A.get(d + nm) is not None))
    return out


def check(game=gamefs.GAME):
    A = gamefs.Archive(game)
    names = A.names(".SOB")
    st = collections.Counter()
    types, flags, talk, scripts = collections.Counter(), collections.Counter(), collections.Counter(), collections.Counter()
    out = []
    models = {}
    nrec = 0
    for nm in names:
        b = A.get(nm)
        try:
            rs = records(b)
        except (ValueError, struct.error) as e:
            out.append(f"{nm}: {e}")
            st["bad"] += 1
            continue
        st["files"] += 1
        d = nm.rsplit("\\", 1)[0] + "\\"
        for i, r in enumerate(rs):
            nrec += 1
            types[r["type"]] += 1
            flags[r["flags"]] += 1
            talk[r["talk"]] += 1
            if r["script"]:
                scripts[r["script"].upper().split(".")[0][:6]] += 1
                p = d + r["script"].upper() + ("" if "." in r["script"] else ".XSO")
                if A.get(p) is None:
                    st["talk script missing"] += 1
                    out.append(f"{nm} #{i}: its script {r['script']} is not in the map's directory")
            if r["str_d"]:
                st["string +0x1A8 non-empty"] += 1
            if r["u184"] != b"\0\0\0\0":
                st["+0x184 non-zero"] += 1
            if any(r["u160"]):
                st["+0x160..+0x167 non-zero"] += 1
            if any(r["raw"][0x1A8:]):
                st["+0x1A8..+0x2A7 non-zero"] += 1
            if r["rot"][0] or r["rot"][2]:
                st["x / z rotation non-zero"] += 1
            if i == 0 and r["pos"] != (0.0, 0.0, 0.0):
                st["record 0 off the origin"] += 1
            if r["flags"] & ~0x1A6:
                st["flags outside 0x1A6"] += 1
            if r["type"] == 2:
                continue                                   # GoSkyBox: the record is unread (skybox_setup)
            if r["model"] not in models:
                models[r["model"]] = model_cols(A, r["model"])
            mc = models[r["model"]]
            if mc is None:
                st["model missing (RuntimeError go_mesh.cpp 36)"] += 1
                out.append(f"{nm} #{i}: model {r['model']} missing")
                continue
            for set_, p, ok in mc:
                st[f"model names {set_}"] += 1
                if not ok:
                    st[f"{set_} file missing" + (" (RuntimeError go_mesh.cpp 137)" if set_ == "__S" else "")] += 1
                    if set_ != "__W":                          # (an absent __W: no water set, silently — the usual case)
                        out.append(f"{nm} #{i}: {r['model']} names {p}, absent")
    print(f"{st['files']} .SOB files, {nrec} records; structural failures {st['bad']}")
    print(f"  types (+0x148): {dict(types)}; flags (+0x14C): { {hex(k): v for k, v in flags.items()} }; talk (+0x180): {dict(talk)}")
    print(f"  talk scripts (+0x188, by prefix): {dict(scripts.most_common(12))}")
    for k in sorted(st):
        if k not in ("files", "bad"):
            print(f"  {k}: {st[k]}")
    for line in out[:40]:
        print("  outlier:", line)
    return 0 if not st["bad"] else 1


if __name__ == "__main__":
    if sys.argv[1:] == ["--check"]:
        sys.exit(check())
    print(__doc__)
