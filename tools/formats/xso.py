r"""xso — the event-script container (.XSO) parser, disassembler and checker (docs/formats/xso.md).

Container (src/gactnew.c aso_open FUN_004017b0, shared with the .ASO motion scripts): +0 "XSR\0" (unchecked), +4 u16
version 0x10, +8 u32 entries, +0x10 the 20-byte entries {i32 id; u32 prio; u32 code offset; u32 code dwords; u32 string
offsets}, the code image after them. A GoScript runs entry id 0 (gscript_vm.c script_run FUN_00491660 → mot_entry
FUN_00402160). Its string operands: the entry's string table at code + 4 len (u32 offsets), the strings after it
(xso_ptr FUN_00490a80: table + table[i] + 4 nstr).

  python3 tools/formats/xso.py --check          every .XSO: structure, opcodes, jumps, strings, funcid operand counts
  python3 tools/formats/xso.py --dis NAME       one script disassembled (NAME as stored, e.g. MAP\S_02\S_0203\S_BOX1.XSO)
"""
import collections
import struct
import sys

import gamefs

ONE = {3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 15, 16, 17, 18, 19}     # opcodes with one operand dword (script_run)
JUMPS = {3, 5, 6, 7, 8, 9, 10, 11}
NAMES = {0: "nop", 1: "end", 2: "call", 3: "jmp", 4: "skip", 5: "jlt", 6: "jeq", 7: "jle", 8: "jgt", 9: "jne", 10: "jge",
         11: "jmp'", 12: "clr", 14: "mov", 15: "add", 16: "sub", 17: "and", 18: "or", 19: "xor"}


def parse(b):
    if len(b) < 16:
        raise ValueError("short")
    ver = struct.unpack_from("<H", b, 4)[0]
    if ver != 0x10:
        raise ValueError(f"version {ver:#x}")
    n = struct.unpack_from("<I", b, 8)[0]
    ents = [struct.unpack_from("<iIIII", b, 16 + 20 * k) for k in range(n)]
    return {"magic": b[:4], "n": n, "entries": ents, "base": 16 + 20 * n}


def strings(b, base, ent):
    """the entry's string table → [str] (the bytes up to each NUL, cp932)"""
    _id, _prio, ofs, ln, ns = ent
    tab = base + ofs + 4 * ln
    out = []
    for i in range(ns):
        p = tab + struct.unpack_from("<I", b, tab + 4 * i)[0] + 4 * ns
        e = b.index(b"\0", p)
        out.append(b[p:e].decode("cp932", "replace"))
    return out


def walk(b, base, ent):
    """→ [(pc, opcode, funcid or None, operands [ints])] over the entry's code, as script_run steps it"""
    _id, _prio, ofs, ln, _ns = ent
    code = base + ofs
    pc, out = 0, []
    while pc < ln:
        ins = struct.unpack_from("<I", b, code + 4 * pc)[0]
        op = ins >> 24
        at = pc
        pc += 1
        if op == 2:
            k = ins & 0xFFF
            d = list(struct.unpack_from(f"<{k}i", b, code + 4 * pc)) if pc + k <= ln else None
            out.append((at, 2, (ins >> 12) & 0xFFF, d))
            pc += k
        elif op in ONE:
            out.append((at, op, None, [struct.unpack_from("<i", b, code + 4 * pc)[0]] if pc < ln else None))
            pc += 1
        else:
            out.append((at, op, None, []))
    return out


def funcid_table():
    """funcid → its case's operand signature, from the port (xso_ops.py)"""
    import xso_ops
    out = {}
    for ids, ops, _h, _c, _n in xso_ops.table():
        for i in ids:
            if i != "default":
                out[i] = ops
    return out


def check(game=gamefs.GAME):
    A = gamefs.Archive(game)
    sig = funcid_table()
    names = A.names(".XSO")
    st = collections.Counter()
    ops = collections.Counter()
    fcount = collections.Counter()
    flen = collections.defaultdict(collections.Counter)
    out = []
    for nm in names:
        b = A.get(nm)
        if b is None:
            out.append(f"{nm}: does not unpack")
            continue
        try:
            x = parse(b)
        except (ValueError, struct.error) as e:
            out.append(f"{nm}: {e}")
            st["bad"] += 1
            continue
        st["files"] += 1
        if x["magic"] != b"XSR\0":
            st["magic not XSR"] += 1
        st[f"entries={x['n']}"] += 1
        for ent in x["entries"]:
            if ent[0] != 0:
                st["entry id != 0 (never run by a GoScript)"] += 1
            try:
                ss = strings(b, x["base"], ent)
            except (ValueError, struct.error):
                out.append(f"{nm}: string table")
                st["bad strings"] += 1
                ss = []
            st["strings"] += len(ss)
            end = x["base"] + ent[2] + 4 * ent[3] + 4 * ent[4]
            for i in range(ent[4]):
                p = x["base"] + ent[2] + 4 * ent[3] + struct.unpack_from("<I", b, x["base"] + ent[2] + 4 * ent[3] + 4 * i)[0] + 4 * ent[4]
                end = max(end, b.index(b"\0", p) + 1)
            if len(b) - end > 3:
                st["bytes past the last string (> 3)"] += 1
            for pc, op, fn, d in walk(b, x["base"], ent):
                ops[op] += 1
                if d is None:
                    st["operands run past the code"] += 1
                    continue
                if op in JUMPS and not 0 <= d[0] <= ent[3]:
                    st["jump target outside the code"] += 1
                    out.append(f"{nm}: pc {pc} jumps to {d[0]} (len {ent[3]})")
                if op == 13 or op >= 20:
                    st["undefined opcode"] += 1
                    out.append(f"{nm}: pc {pc} opcode {op}")
                if op != 2:
                    continue
                fcount[fn] += 1
                flen[fn][len(d)] += 1
                if fn not in sig:
                    st["funcid without a case (RuntimeError)"] += 1
                    out.append(f"{nm}: pc {pc} funcid {fn}")
                    continue
                for tok in sig[fn].split():
                    if tok[0] == "s" and tok[1:].isdigit():
                        i = int(tok[1:])
                        if i < len(d) and not (d[i] == -1 or 0 <= d[i] < len(ss)):
                            st["string operand out of the table"] += 1
                            out.append(f"{nm}: pc {pc} funcid {fn} string {d[i]} of {len(ss)}")
                    elif tok[0] in "dfvsp" and tok[1:].isdigit() and int(tok[1:]) >= len(d) and not (tok[0] == "p" and "len" in sig[fn]):
                        st["fewer operands than the handler reads"] += 1
                        out.append(f"{nm}: pc {pc} funcid {fn} has {len(d)} operands, the handler reads {tok}")
    print(f"{st['files']} .XSO files parsed ({len(names)} names), structural failures {st['bad']}; {st['strings']} strings")
    print("opcodes executed by a linear walk:", {NAMES.get(k, k): v for k, v in sorted(ops.items())})
    for k in sorted(st):
        if k not in ("files", "bad", "strings"):
            print(f"  {k}: {st[k]}")
    print(f"funcids used: {len(fcount)} of {len(sig)} with a case; unused cases: "
          f"{sorted(set(sig) - set(fcount))}")
    var = {k: dict(v) for k, v in flen.items() if len(v) > 1}
    print(f"funcids called with more than one operand count: {var}")
    print("most used:", fcount.most_common(12))
    for line in out[:40]:
        print("  outlier:", line)
    return 0 if not st["bad"] else 1


def dis(name, game=gamefs.GAME):
    """one script, each call's operands typed by the port's handler (xso_ops: d int, s string, f float, v variable)"""
    A = gamefs.Archive(game)
    b = A.get(name)
    if b is None:
        raise SystemExit(f"no {name}")
    sig = funcid_table()
    x = parse(b)
    for ent in x["entries"]:
        ss = strings(b, x["base"], ent)
        print(f"entry id {ent[0]} prio {ent[1]}: {ent[3]} code dwords, {ent[4]} strings")
        for pc, op, fn, d in walk(b, x["base"], ent):
            if op != 2:
                print(f"  {pc:5d} {NAMES.get(op, op)} {d[0] if d else ''}")
                continue
            kinds = {int(t[1:]): t[0] for t in sig.get(fn, "").split() if t[1:].isdigit()}
            args = []
            for i, v in enumerate(d or []):
                k = kinds.get(i, "")
                if k == "s":
                    args.append(repr(ss[v]) if 0 <= v < len(ss) else ("NULL" if v == -1 else f"s?{v}"))
                elif k == "f":
                    args.append(f"{struct.unpack('<f', struct.pack('<i', v))[0]:g}f")
                elif k == "v":
                    args.append(f"var[{v:#x}]")
                else:
                    args.append(str(v))
            print(f"  {pc:5d} call {fn:3d} ({sig.get(fn, '?')}) " + ", ".join(args))

if __name__ == "__main__":
    a = sys.argv[1:]
    if a == ["--check"]:
        sys.exit(check())
    if len(a) == 2 and a[0] == "--dis":
        dis(a[1])
        sys.exit(0)
    print(__doc__)
