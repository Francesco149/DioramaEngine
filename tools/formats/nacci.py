"""Save files (Ys VI ys6_NN.nacci, Felghana ysf_NN.nacci; the edition from magic + size): decode / encode / patch —
docs/formats/save.md, src/gsave.c (FUN_0043c3d0 save, FUN_0043ca80 load; Felghana 0x420d20, 0x4213e0). The encoder keeps the file's own seeds, so decode → encode of an untouched file gives the same bytes.

  python3 tools/formats/nacci.py show FILE            the summary + the patchable fields
  python3 tools/formats/nacci.py patch FILE difficulty=2 [...]   in place (CRCs redone)

Ys VI's patchable fields (block offsets = the game block 0x579818 + off; each one's summary copy kept in step):
  difficulty  pstate 0x579c2c (block +0x414; 0 Normal, 1 Hard, 2 Nightmare — gmisc2.c 0x4993b0..) — summary +0x48 = d + 1
  catastrophe 0x57a014 (block +0x7fc) — summary +0x50
  level       the player's level (pstate stats +0x2C) — summary +0x34; with exp ≥ the level's total (gameinfo's curve:
              Lv60 = 530850) the load (dirty 0x75) keeps it
  exp         the player's Exp (a float, pstate stats +0x14) — summary +0x40
  gold        0x579a90 (block +0x278) — summary +0x44; past 999,999 the load cuts it
  item0..72   how many of each item are held (0x579ac8 + 4 n, -1: never had)
  sword1..3   the three swords' levels (pstate equip sword[k] +0xC) and their last-applied copy 0x579cc4 [k] (1..11)
The load (gload.c 0x42f... diff_mul) derives the difficulty's damage factor 0x57a144 from +0x414 itself.

Felghana's (block 0x5c4118): level, exp, gold, raval, difficulty (0 Normal, 1 Hard, 2 Nightmare), easy, veryeasy, inferno
(the mode flags the save list names: 0x5c5644, 0x5c5738, 0x5c5730), playframes (the play time, 1/60 s)."""
import struct
import sys
import zlib

# name: (block off, summary off or None, summary bias, block type "i" / "f", extra block offsets set to the same value)
# the player block pstate 0x5799d0 = block +0x1B8 (src/pstats.h): stats +0x98 (Exp +0x14 float, level +0x2C), the swords
# +0x58 + 16·k (level +0xC); 0x579cc4 [3] (block +0x4AC) the swords' levels as last applied (pstats.c sword_lv)
F_YS6 = {"difficulty": (0x414, 0x48, 1, "i", ()), "catastrophe": (0x7FC, 0x50, 0, "i", ()),
          "level": (0x1B8 + 0x98 + 0x2C, 0x34, 0, "i", ()), "exp": (0x1B8 + 0x98 + 0x14, 0x40, 0, "f", ()),
          "sword1": (0x1B8 + 0x58 + 0x0C, None, 0, "i", (0x4AC,)), "sword2": (0x1B8 + 0x68 + 0x0C, None, 0, "i", (0x4B0,)),
          "sword3": (0x1B8 + 0x78 + 0x0C, None, 0, "i", (0x4B4,))}
F_YS6["gold"] = (0x278, 0x44, 0, "i", ())
F_YS6.update({f"item{n}": (0x2B0 + 4 * n, None, 0, "i", ()) for n in range(73)})


F_YSF = {"level": (0x298, 0x34, 0, "i", ()), "exp": (0x280, 0x48, 0, "f", ()), "gold": (0x294, 0x4C, 0, "i", ()),
         "raval": (0x1578, None, 0, "i", ()), "difficulty": (0x1530, 0x50, 1, "i", ()), "easy": (0x152C, 0x58, 0, "i", ()),
         "veryeasy": (0x1620, 0x5C, 0, "i", ()), "inferno": (0x1618, 0x60, 0, "i", ()), "playframes": (0x1610, 0x64, 0, "i", ())}
# per edition: sizes = the file sizes by version; hseed / hcrc, bseed / bcrc = the header's and the body's seed and CRC (the
# CRCs over the enciphered bytes: 0x30..0x60, body..size); body = where the header ends; summary = names from 0x34 on
ED = {"ys6": {"magic": 0x00367359, "sizes": {4: 0x96C, 3: 0x954}, "hseed": 0x0C, "hcrc": 0x10, "bseed": 0xA4, "bcrc": 0xA8,
              "body": 0xB4, "date": 0x60, "place": (0x74, 0xA4), "summary": ("Lv", "HP", "maxHP", "Exp", "gold"),
              "fields": F_YS6},
      "ysf": {"magic": 0x00337359, "sizes": {1: 0x1C28}, "hseed": 0x10, "hcrc": 0x0C, "bseed": 0xAC, "bcrc": 0xB0,
              "body": 0xBC, "date": 0x68, "place": (0x7C, 0xAC), "summary": ("Lv", "HP", "MP", "maxHP", "maxMP", "Exp", "gold"),
              "fields": F_YSF}}
HDR = 0x30


def edition(b):
    """"ys6" / "ysf" of a save's bytes (raw or plain)"""
    magic, ver, size = struct.unpack_from("<3I", b, 0)
    for ed, e in ED.items():
        if magic == e["magic"] and size == e["sizes"].get(ver) and len(b) == size:
            return ed
    raise ValueError(f"not a save (magic {magic:#x}, version {ver}, size {size:#x}, len {len(b):#x})")


def _cipher(seed, data, sign):
    out, s = bytearray(data), seed
    if not s:
        return out
    for i in range(len(out)):
        s = (s * 15625) & 0xFFFFFFFF
        out[i] = (out[i] + sign * ((s >> 16) & 0xFF)) & 0xFF
    return out


def _u32(b, off):
    return struct.unpack_from("<I", b, off)[0]


def decode(raw):
    """→ (plain file bytes: header 0x30..body and body deciphered, the rest as is)"""
    b = bytearray(raw)
    e = ED[edition(b)]
    body = e["body"]
    if zlib.crc32(bytes(b[HDR:0x60])) != _u32(b, e["hcrc"]):
        raise ValueError("header CRC")
    b[HDR:body] = _cipher(_u32(b, e["hseed"]), b[HDR:body], -1)
    if zlib.crc32(bytes(b[body:])) != _u32(b, e["bcrc"]):
        raise ValueError("body CRC")
    b[body:] = _cipher(_u32(b, e["bseed"]), b[body:], -1)
    return b


def encode(plain):
    """the inverse of decode, with the seeds the plain bytes hold (the save's order: body, its CRC, then the header)"""
    b = bytearray(plain)
    e = ED[edition(b)]
    body = e["body"]
    b[body:] = _cipher(_u32(b, e["bseed"]), b[body:], +1)
    struct.pack_into("<I", b, e["bcrc"], zlib.crc32(bytes(b[body:])))
    b[HDR:body] = _cipher(_u32(b, e["hseed"]), b[HDR:body], +1)
    struct.pack_into("<I", b, e["hcrc"], zlib.crc32(bytes(b[HDR:0x60])))
    return bytes(b)


def patch_bytes(raw, fields):
    """{name: int} → the patched file's bytes"""
    p = decode(raw)
    known = ED[edition(p)]["fields"]
    for k, v in fields.items():
        if k.startswith("@"):               # "@118" / "@f0b4": the dword / float at that file offset (a map no play leads to: hidden-content.md)
            struct.pack_into("<f" if k[1] == "f" else "<i", p, int(k[2:] if k[1] == "f" else k[1:], 16), v)
            continue
        if k not in known:
            raise ValueError(f"save_patch: unknown field {k!r} (known: {', '.join(known)})")
        off, soff, bias, t, more = known[k]
        for o in (off,) + tuple(more):
            struct.pack_into("<" + t, p, o, float(v) if t == "f" else int(v))
        if soff is not None:
            struct.pack_into("<i", p, soff, int(v) + bias)
    return encode(p)


def patch_file(path, fields):
    raw = open(path, "rb").read()
    out = patch_bytes(raw, fields)
    open(path, "wb").write(out)
    return raw != out


def show(path):
    p = decode(open(path, "rb").read())
    e = ED[edition(p)]
    head = " ".join(f"{n} {v}" for n, v in zip(e["summary"], struct.unpack_from(f"<{len(e['summary'])}i", p, 0x34)))
    lo, hi = e["place"]
    place = bytes(p[lo:hi]).split(b"\0")[0].decode("cp1252", "replace")
    date, time = (bytes(p[o:lo]).split(b"\0")[0].decode() for o in (e["date"], e["date"] + 11))
    print(f"{path}: {head} '{place}' {date} {time}")
    for k, (off, soff, bias, t, more) in e["fields"].items():
        v = struct.unpack_from("<" + t, p, off)[0]
        extra = f" (summary {struct.unpack_from('<i', p, soff)[0] - bias})" if soff is not None else ""
        extra += "".join(f" (+{o:#x}: {struct.unpack_from('<i', p, o)[0]})" for o in more)
        print(f"  {k} = {v}{extra}")


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "show":
        for f in sys.argv[2:]:
            show(f)
    elif len(sys.argv) >= 4 and sys.argv[1] == "patch":
        kv = dict(x.split("=", 1) for x in sys.argv[3:])
        print("patched" if patch_file(sys.argv[2], {k: int(v, 0) for k, v in kv.items()}) else "unchanged")
    else:
        raise SystemExit(__doc__)
