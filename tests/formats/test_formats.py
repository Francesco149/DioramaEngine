"""Host tests for the format parsers in tools/formats/ (stdlib unittest; no game data — synthetic bytes only).

    python3 -m unittest discover -s tests/formats -v
"""
import os
import struct
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "formats"))

import sob  # noqa: E402
import xso  # noqa: E402
import xso_ops  # noqa: E402
import yco  # noqa: E402


def tri(v0, v1, v2, kind=0, idx=0):
    def sub(a, b):
        return [a[i] - b[i] for i in range(3)]
    a, b = sub(v0, v1), sub(v1, v2)
    c = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
    L = sum(x * x for x in c) ** 0.5
    n = [x / L for x in c]
    d = -sum(n[i] * v2[i] for i in range(3))
    ctr = [(v0[i] + v1[i] + v2[i]) / 3 for i in range(3)]
    top = max(v0[1], v1[1], v2[1])
    return (struct.pack("<14f", *v0, *v1, *v2, *n, d, L) + struct.pack("<3f", *ctr) + struct.pack("<f", top) + bytes(12)
            + bytes([0, kind]) + struct.pack("<3HI", 0x8410, 0x8410, 0x8410, idx))


def node(box, tris_idx, kids_present, num, depth, octant):
    nk = len(kids_present)
    kids = list(kids_present) + [0] * (8 - nk)
    return (struct.pack("<6fII", *box, len(tris_idx), 0) + struct.pack("<IBBBB", num, depth, octant, nk, 0)
            + struct.pack("<8I", *kids) + struct.pack(f"<{len(tris_idx)}I", *tris_idx))


class YcoTest(unittest.TestCase):
    def make(self):
        t0 = tri((0, 0, 0), (0, 0, 1), (1, 0, 0), kind=2, idx=0)
        t1 = tri((0, 1, 0), (0, 1, 1), (1, 1, 1), kind=9, idx=1)
        root = node((-1, -1, -1, 2, 2, 2), [], [1, 1], 1, 0, 0)
        leaf_a = node((-1, -1, -1, 0.5, 0.5, 2), [0], [], 2, 1, 0)
        leaf_b = node((-1, 0.5, -1, 2, 2, 2), [1], [], 3, 1, 2)
        return struct.pack("<4sIIIIfI", b"YCO\0", 1, 2, 3, 10, 1.0, 8) + t0 + t1 + root + leaf_a + leaf_b

    def test_parse(self):
        y = yco.parse(self.make())
        self.assertEqual(y["n"], 2)
        self.assertEqual(len(y["nodes"]), 3)
        self.assertEqual(y["tail"], 0)
        self.assertEqual([t["kind"] for t in y["tris"]], [2, 9])
        self.assertEqual(y["nodes"][2]["depth"], 1)
        self.assertEqual(y["nodes"][1]["idx"], (0,))

    def test_checks_clean(self):
        _set, st, kinds, _rgb, hdr, n, out = yco._file_stats("X__C.YCO", self.make())
        self.assertEqual(n, 2)
        self.assertEqual(hdr, (10, 1.0, 8))
        self.assertEqual(out, [])
        for k in ("header 0x0C != the node count", "node +0x20 != its 1-based pre-order number", "node +0x24 != its depth",
                  "normal != unit((v0-v1)x(v1-v2))", "d (+0x30) != -n.v2", "center (+0x38) != mean",
                  "+0x44 != max corner y", "triangles in no leaf"):
            self.assertEqual(st[k], 0, k)
        self.assertEqual(kinds, {2: 1, 9: 1})

    def test_bad_magic(self):
        with self.assertRaises(ValueError):
            yco.parse(b"YCX\0" + self.make()[4:])


class XsoTest(unittest.TestCase):
    def make(self):
        # code: call 40 ["room"], jeq 7 (the end), call 155 [var 0x10e, 1], end
        code = [(2 << 24) | (40 << 12) | 1, 0, (6 << 24), 7, (2 << 24) | (155 << 12) | 2, 0x10E, 1, (1 << 24)]
        strs = [b"room\0", b"x\0"]
        tab = []
        off = 0
        for s in strs:
            tab.append(off)
            off += len(s)
        body = struct.pack(f"<{len(code)}I", *code) + struct.pack(f"<{len(tab)}I", *tab) + b"".join(strs)
        hdr = b"XSR\0" + struct.pack("<HHII", 0x10, 0x7C91, 1, 0)
        ent = struct.pack("<iIIII", 0, 2, 0, len(code), len(strs))
        return hdr + ent + body

    def test_parse_walk_strings(self):
        b = self.make()
        x = xso.parse(b)
        self.assertEqual(x["n"], 1)
        e = x["entries"][0]
        self.assertEqual(xso.strings(b, x["base"], e), ["room", "x"])
        w = xso.walk(b, x["base"], e)
        self.assertEqual([(op, fn) for _pc, op, fn, _d in w], [(2, 40), (6, None), (2, 155), (1, None)])
        self.assertEqual(w[2][3], [0x10E, 1])
        self.assertEqual(w[1][3], [7])

    def test_version(self):
        b = bytearray(self.make())
        b[4] = 0x11
        with self.assertRaises(ValueError):
            xso.parse(bytes(b))


class XsoOpsTest(unittest.TestCase):
    def test_doc_in_sync(self):
        self.assertEqual(xso_ops.main(["--check"]), 0)

    def test_table_has_the_map_loaders(self):
        rows = {i: (ops, h) for ids, ops, h, _c, _n in xso_ops.table() for i in ids}
        self.assertIn("map_objs_load", rows[40][1])
        self.assertIn("FUN_0043ecd0", rows[40][1])
        self.assertEqual(rows[40][0], "s0")
        self.assertIn("map_exits_load", rows[44][1])
        self.assertNotIn(78, rows)


class SobTest(unittest.TestCase):
    def test_records(self):
        r = bytearray(sob.REC)
        r[0:len(b"data\\map\\x\\x.ymo")] = b"data\\map\\x\\x.ymo"
        struct.pack_into("<3f", r, 0x104, 1, 2, 3)
        struct.pack_into("<3f", r, 0x11C, 1, 1, 1)
        r[0x128:0x12C] = b"BOX1"
        struct.pack_into("<iI", r, 0x148, 1, 4)
        r[0x188:0x18E] = b"S_BOX1"
        b = struct.pack("<4I", sob.MAGIC, 0, sob.REC, 1) + bytes(r)
        rs = sob.records(b)
        self.assertEqual(rs[0]["name"], "BOX1")
        self.assertEqual(rs[0]["script"], "S_BOX1")
        self.assertEqual(rs[0]["pos"], (1.0, 2.0, 3.0))
        self.assertEqual((rs[0]["type"], rs[0]["flags"]), (1, 4))
        with self.assertRaises(ValueError):
            sob.records(b[:-1])


if __name__ == "__main__":
    unittest.main()
