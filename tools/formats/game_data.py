r"""game_data — what docs/game states that the data decides (Ys VI): sword STR and Emel costs, item / equipment values,
shop lists, stock cap, level curve, boss HP per difficulty, chest contents by map,
enemy level / HP / STR / DEF by kind, map exits.

  python3 tools/formats/game_data.py [swords|items|shops|bosses|chests|enemies|exits]...    (no argument: all)

DE_ED=ysf = Felghana's data: only `chests` (by map, with positions) and `exits`; the other sections read Ys VI's tables.

Reads the game's tables and scripts (gamefs) and the constant tables of ys6_win_dx9.exe (VAs below); writes nothing.
"""
import collections
import math
import os
import re
import struct
import sys

import gamefs
import scene
import sob
import xso

A = gamefs.Archive()
YSF = gamefs.ED == "ysf"
YSF_SECTIONS = ["chests", "exits"]


def exe(va, fmt):
    d = open(os.path.join(gamefs.GAME, "ys6_win_dx9.exe"), "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    n, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 52)[0]
    for i in range(n):
        _nm, _vs, v, rs, ro = struct.unpack_from("<8sIIII", d, pe + 24 + opt + 40 * i)
        if base + v <= va < base + v + rs:
            return struct.unpack_from("<" + fmt, d, ro + va - base - v)
    raise ValueError(hex(va))


def recs(name, hdr=16):
    b = A.get(name)
    size, n = struct.unpack_from("<II", b, 8)
    return [b[hdr + size * i:hdr + size * (i + 1)] for i in range(n)]


ITEMS = [] if YSF else [(gamefs.cstr(r[:32]), *struct.unpack_from("<iif", r, 0x20)) for r in recs("MISC\\INVINFO.DAT")]
CURVE = b"" if YSF else recs("MISC\\GAMEINFO.DAT")[0]
EXIT_BOX = 0x104                                # .SEN: origin, corners a and b (docs/formats/map.md §3)


def swords():
    f = lambda o, n: struct.unpack_from(f"<{n}f", CURVE, o)   # noqa: E731
    for s, name in enumerate(("Livart", "Brillante", "Ericcil")):
        print(f"{name} STR, Lv1..11: {[int(x) for x in f(0x8C + 48 * s, 12)[1:]]}")
    print(f"Emel, Lv1→2 .. 10→11: {list(exe(0x52DA38, '10i'))}; Lv11 on Hard / Nightmare: {list(exe(0x52DA60, '2i'))}")
    hp0, hp1, s0, s1, d0, d1 = f(0x50, 6)
    print(f"base HP / STR / DEF at Lv1 → 60: {hp0:g}→{hp1:g} / {s0:g}→{s1:g} / {d0:g}→{d1:g}; a level's Exp "
          f"{f(0x70, 2)[0]:g}→{f(0x70, 2)[1]:g}")


def items():
    for i, (name, price, power, param) in enumerate(ITEMS):
        if price or power:
            print(f"  {i:2} {name}: price {price}, value {power}" + (f", {param:g}" if param else ""))
    print(f"held at most (ids 16..27), Normal / Hard / Nightmare: {list(exe(0x530B44, '3i'))}")


def shops():
    who = {1: "Kevin", 2: "Kevin, later", 3: "Croix", 4: "Rose"}   # funcid 87's operand (SELSHOP.XSO); 0: Leav
    for label, counts, lists in (("", 0x5685E4, 0x5685F8), ("Catastrophe ", 0x568624, 0x568638)):
        n, p = exe(counts, "5i"), exe(lists, "5I")
        for m in range(1, 5):
            print(f"{label}{who[m]}: " + " · ".join(f"{ITEMS[i][0]} {ITEMS[i][1]}" for i in exe(p[m], f"{n[m]}i")))


def bosses():
    """eex.dat rows (FUN_00446af0) x the Hard / Nightmare factors; the minibosses: enemyinfo (FUN_0042f5e0)"""
    fac = {0: 0x530C84, 3: 0x530C7C, 4: 0x530C74, 6: 0x530C64, 8: 0x530C44, 9: 0x530C54, 12: 0x530C3C}
    who = {0: "Demi-Galba", 1: "Zonplas", 2: "Ud-Meiyu", 3: "Orjugan", 4: "Lanaluna", 6: "Galba-Roa 1",
           9: "Galba-Roa 2", 8: "the Ark 1 (each of 3)", 12: "the Ark 2"}
    for i, name in who.items():
        r = recs("MISC\\EEX.DAT")[i]
        hp = struct.unpack_from("<f", r)[0]
        m = exe(fac.get(i, 0x530C34), "3f")
        print(f"  {name}: Lv{struct.unpack_from('<I', r, 0x18)[0]}, HP {hp:g} / {hp * m[1]:.0f} / {hp * m[2]:.0f}")
    hpc = struct.unpack_from("<2f", CURVE, 0x50)
    # enemyinfo index: (name, level override on Hard and up, the exe's factor table)
    mini = {59: ("Geis", 0, 0x52FC1C), 56: ("Gaposdhala", 0, 0x52FC1C), 25: ("Piana-Pius", 0, 0x52FC54),
            38: ("Noodollon", 0, 0x52FC64), 44: ("Kishcarin", 0, 0x52FC1C), 67: ("Gaposasura", 47, 0x52FC24),
            66: ("Piana-Pullus", 0, 0x52FC54), 65: ("Deadollon", 48, 0x52FC1C), 43: ("Majunun", 0, 0x52FC5C),
            58: ("Ernst", 0, 0x52FC3C)}
    en = recs("MISC\\ENEMYINFO.DAT")
    for i, (name, lv2, t) in mini.items():
        h, lv = struct.unpack_from("<f", en[i], 0xC8)[0], struct.unpack_from("<i", en[i], 0xE8)[0]
        hp = lambda v: math.floor(2 ** ((h - 50) / 20) * ((hpc[1] - hpc[0]) * ((v - 1) / 59) + hpc[0]))  # noqa: E731
        m = exe(t, "3f")
        print(f"  {name}: Lv{lv}, HP {hp(lv)} / {hp(lv2 or lv) * m[1]:.0f} / {hp(lv2 or lv) * m[2]:.0f}")


def chests():
    """every .SOB object whose talk script is an S_BOX*: what its script says was obtained, by map"""
    b = A.get("MAP\\SCENELIST.SL")
    place = {}
    for i in range(struct.unpack_from("<I", b, 4)[0]):
        r = b[8 + 232 * i:8 + 232 * (i + 1)]
        place[gamefs.cstr(r[4:84]).upper()] = (i, gamefs.cstr(r[0x54:0x84]))
    for nm in A.names(".SOB"):
        d = nm.rsplit("\\", 1)[0] + "\\"
        for r in sob.records(A.get(nm)):
            s = r["script"].upper()
            if not s.startswith("S_BOX"):
                continue
            code = A.get(d + s + ".XSO")
            got = []
            if code:                                  # the script's own "Obtained ..." lines say it (every branch)
                x = xso.parse(code)
                for t in xso.strings(code, x["base"], x["entries"][0]):
                    for m in re.finditer(r"Obtained\s+(?:an?\s+)?(.+?)[.!]", re.sub(r"<[^>]*>", "", t).replace("\\n", " ")):
                        g = " ".join(m.group(1).split())
                        if g not in got:
                            got.append(g)
            mi, mn = place.get(d[4:], (None, "?"))
            at = ", ".join(f"{v:g}" for v in r["pos"])     # (x, y, z)
            print(f"  map {mi} {d[4:-1].split(chr(92))[-1].lower()} {mn} {s} ({at}): {', '.join(got) or '-'}")


def enemies():
    """an actor kind's stats on Normal at its record's level (FUN_0042f5e0): enemyinfo row = kind - 14; +0x3C.. (actor +0xEC..) =
    the part of a hit taken away, by element (FUN_0046ce00; Livart, Brillante, Ericcil, -)"""
    c = struct.unpack_from("<6f", CURVE, 0x20)     # 0x578ac0: the enemies' own curve (the player's: +0x50)
    for i, r in enumerate(recs("MISC\\ENEMYINFO.DAT")):
        f, lv = (lambda o: struct.unpack_from("<f", r, o)[0]), struct.unpack_from("<i", r, 0xE8)[0]
        st = [math.floor(2 ** ((f(o) - 50) / 20) * ((c[k + 1] - c[k]) * (lv - 1) / 59 + c[k]))  # noqa: B023
              for o, k in ((0xC8, 0), (0xCC, 2), (0xD0, 4))]
        print(f"  kind {i + 14}: Lv{lv}, HP {st[0]}, STR {st[1]}, DEF {st[2]}, less per sword {[round(x, 3) for x in struct.unpack_from('<4f', r, 0x3C)]}")


def exits():
    """every .SEN exit: map, its number, the target map, the box (corners, turn, origin: world = origin + corner when the turn is 0)"""
    ms = scene.maps(A)[2]
    for m in ms:
        nm = [n for n in A.names(".SEN") if m["dir"] and n.rsplit("\\", 1)[0] == "MAP\\" + m["dir"].upper().rstrip("\\")]
        for b in map(A.get, nm):
            sz, ct = struct.unpack_from("<2I", b, 8)
            for i in range(ct):
                r = b[16 + sz * i:16 + sz * (i + 1)]
                t = scene.find(ms, gamefs.cstr(r[0x128:0x178], "latin1"))
                v = [round(x, 2) for x in struct.unpack_from("<9f", r, EXIT_BOX)]
                print(f"  map {m['i']} exit {i} -> {t['i'] if t else None}: {v}, turn {struct.unpack_from('<i', r, 0x23C)[0]}")


if __name__ == "__main__":
    want = sys.argv[1:] or (YSF_SECTIONS if YSF else ["swords", "items", "shops", "bosses", "chests", "enemies", "exits"])
    if YSF and set(want) - set(YSF_SECTIONS):
        raise SystemExit(f"DE_ED=ysf: only {' '.join(YSF_SECTIONS)} (the other sections read Ys VI's tables)")
    for w in want:
        print(f"== {w}")
        {"swords": swords, "items": items, "shops": shops, "bosses": bosses, "chests": chests, "enemies": enemies, "exits": exits}[w]()
