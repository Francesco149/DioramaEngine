"""Save files (ys6_NN.nacci): decode / encode / patch — docs/formats/save.md, src/gsave.c (FUN_0043c3d0 save,
FUN_0043ca80 load). The encoder keeps the file's own seeds, so decode → encode of an untouched file gives the same bytes.

  python3 tools/formats/nacci.py show FILE            the summary + the patchable fields
  python3 tools/formats/nacci.py patch FILE difficulty=2 [...]   in place (CRCs redone)

Patchable fields (block offsets = the game block 0x579818 + off; each one's summary copy kept in step):
  difficulty  pstate 0x579c2c (block +0x414; 0 Normal, 1 Hard, 2 Nightmare — gmisc2.c 0x4993b0..) — summary +0x48 = d + 1
  catastrophe 0x57a014 (block +0x7fc) — summary +0x50
  level       the player's level (pstate stats +0x2C) — summary +0x34; with exp ≥ the level's total (gameinfo's curve:
              Lv60 = 530850) the load (dirty 0x75) keeps it
  exp         the player's Exp (a float, pstate stats +0x14) — summary +0x40
  sword1..3   the three swords' levels (pstate equip sword[k] +0xC) and their last-applied copy 0x579cc4 [k] (1..11)
The load (gload.c 0x42f... diff_mul) derives the difficulty's damage factor 0x57a144 from +0x414 itself."""
import struct
import sys
import zlib

SIZE, SIZE3, MAGIC = 0x96C, 0x954, 0x00367359
HDR_LO, HDR_HI, BODY = 0x30, 0xB4, 0xB4
# name: (block off, summary off or None, summary bias, block type "i" / "f", extra block offsets set to the same value)
# the player block pstate 0x5799d0 = block +0x1B8 (src/pstats.h): stats +0x98 (Exp +0x14 float, level +0x2C), the swords
# +0x58 + 16·k (level +0xC); 0x579cc4 [3] (block +0x4AC) the swords' levels as last applied (pstats.c sword_lv)
FIELDS = {"difficulty": (0x414, 0x48, 1, "i", ()), "catastrophe": (0x7FC, 0x50, 0, "i", ()),
          "level": (0x1B8 + 0x98 + 0x2C, 0x34, 0, "i", ()), "exp": (0x1B8 + 0x98 + 0x14, 0x40, 0, "f", ()),
          "sword1": (0x1B8 + 0x58 + 0x0C, None, 0, "i", (0x4AC,)), "sword2": (0x1B8 + 0x68 + 0x0C, None, 0, "i", (0x4B0,)),
          "sword3": (0x1B8 + 0x78 + 0x0C, None, 0, "i", (0x4B4,))}


def _cipher(seed, data, sign):
    out, s = bytearray(data), seed
    if not s:
        return out
    for i in range(len(out)):
        s = (s * 15625) & 0xFFFFFFFF
        out[i] = (out[i] + sign * ((s >> 16) & 0xFF)) & 0xFF
    return out


def decode(raw):
    """→ (plain file bytes: header 0x30..0xB4 and body deciphered, the rest as is)"""
    b = bytearray(raw)
    magic, ver, size, hseed, hcrc = struct.unpack_from("<5I", b, 0)
    if magic != MAGIC or size not in (SIZE, SIZE3) or len(b) != size:
        raise ValueError(f"not a save (magic {magic:#x}, size {size:#x}, len {len(b):#x})")
    if zlib.crc32(bytes(b[HDR_LO:0x60])) != hcrc:
        raise ValueError("header CRC")
    b[HDR_LO:HDR_HI] = _cipher(hseed, b[HDR_LO:HDR_HI], -1)
    bseed, bcrc = struct.unpack_from("<2I", b, 0xA4)
    if zlib.crc32(bytes(b[BODY:size])) != bcrc:
        raise ValueError("body CRC")
    b[BODY:size] = _cipher(bseed, b[BODY:size], -1)
    return b


def encode(plain):
    """the inverse of decode, with the seeds the plain bytes hold (the save's order: body, its CRC, then the header)"""
    b = bytearray(plain)
    size = struct.unpack_from("<I", b, 8)[0]
    hseed = struct.unpack_from("<I", b, 0xC)[0]
    bseed = struct.unpack_from("<I", b, 0xA4)[0]
    b[BODY:size] = _cipher(bseed, b[BODY:size], +1)
    struct.pack_into("<I", b, 0xA8, zlib.crc32(bytes(b[BODY:size])))
    b[HDR_LO:HDR_HI] = _cipher(hseed, b[HDR_LO:HDR_HI], +1)
    struct.pack_into("<I", b, 0x10, zlib.crc32(bytes(b[HDR_LO:0x60])))
    return bytes(b)


def patch_bytes(raw, fields):
    """{name: int} → the patched file's bytes"""
    p = decode(raw)
    for k, v in fields.items():
        if k not in FIELDS:
            raise ValueError(f"save_patch: unknown field {k!r} (known: {', '.join(FIELDS)})")
        off, soff, bias, t, more = FIELDS[k]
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
    lv, hp, mhp, ex, gold, d1 = struct.unpack_from("<6i", p, 0x34)
    place = bytes(p[0x74:0xA4]).split(b"\0")[0].decode("cp1252", "replace")
    print(f"{path}: Lv{lv} HP {hp}/{mhp} Exp {ex} gold {gold} '{place}' {bytes(p[0x60:0x74]).split(b'\0')[0].decode()}")
    for k, (off, soff, bias, t, more) in FIELDS.items():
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
