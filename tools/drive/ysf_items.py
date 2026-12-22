#!/usr/bin/env python3
"""ysf_items.py R: Felghana's inventory in a live rd run — item id, name, count (counts: s32[128] at 0x5c5490; names: 40 bytes
at 0x5c8a08 + 184 * id; ids >= 76 are not items). Read only."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.environ["DE_ED"] = "ysf"
name = sys.argv[1]
sys.argv = ["x", "map", name]
import drive as D   # noqa: E402  (drive picks its edition from argv / DE_ED at import)

r = D.Run(name, lock=False)
lv = r.attach()
count = struct.unpack("<128i", D.ram_bytes(lv, 0x5C5490, 512))
print("; ".join(f"{i} {D.cstr(D.ram_bytes(lv, 0x5C8A08 + 184 * i, 40))} x{v}" for i, v in enumerate(count) if v > 0 and i < 76))
r.close()
