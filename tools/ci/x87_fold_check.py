#!/usr/bin/env python3
"""x87_fold_check.py — no floating-point operation of the port is folded at compile time where the CPU would round it differently.

Retail computes under the x87 control word 007f (24-bit precision); gcc folds constant operations in the type's own precision (53 / 64
bits). Every port file (tools/rhost/build.sh: its list, its PORT_FLAGS) is compiled to assembly twice: as built, and with
-frounding-math under tools/ci/x87fold/strict.c, which makes cc1 refuse every fold whose exact result does not fit 24 bits
(-frounding-math alone, which the build carries, still folds what is exact in 64: 180 * (double)(float)(pi/180)). A function whose code differs between the two
holds such a fold. docs/findings/constant-folding.md has the audit and how to resolve a hit.

  x87_fold_check.py [FILE..]      check (default: all port files); exit 1 = folds found
      -v                          print the differing code and gcc's folds in it
      --flags "..."               the second build's flags instead of the strict ones (e.g. "-frounding-math", without the preload)
      --self-test                 the check catches known folds (x87fold/selftest.c); always run first
"""
import argparse
import concurrent.futures as cf
import difflib
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HERE = os.path.join(ROOT, "tools", "ci", "x87fold")
CC = os.environ.get("RHOST_CC", "i686-w64-mingw32-gcc")


def port_build():
    s = open(os.path.join(ROOT, "tools/rhost/build.sh")).read()
    flags = re.search(r"^PORT_FLAGS=\((.*?)\)", s, re.M).group(1).split()
    files = re.search(r"^for f in ([^;]+); do\n\s*\$CC \"\$\{PORT_FLAGS", s, re.M).group(1).split()
    return flags, [os.path.join(ROOT, "src", f + ".c") for f in files]


def functions(asm):
    """{function: [normalized lines]}: constants by content, local labels by order of appearance"""
    data, lab, sec = {}, None, []
    for l in asm.splitlines():   # the literal pool: LCn → its directives
        m = re.match(r"(LC\d+):", l)
        if m:
            lab = m.group(1); data[lab] = []
        elif lab and re.match(r"\s+\.(long|ascii|byte|word|quad|value|space)", l):
            data[lab].append(l.strip())
        elif not re.match(r"\s+\.(align|p2align)", l):
            lab = None
    out, cur, name, seen = {}, None, None, {}
    for l in asm.splitlines():
        m = re.match(r"\s*\.def\s+(\S+);.*\.type\s+32;", l)
        if m:
            name = m.group(1)
        m = re.match(r"([^\s:]+):", l)
        if m and m.group(1) == name:
            cur, seen = out.setdefault(name, []), {}
            continue
        if m and re.match(r"LC\d+$", m.group(1)):
            continue
        if cur is None or re.match(r"\s*\.(align|p2align|section|text|def|globl|ident|file)", l):
            continue
        l = re.sub(r"\bLC\d+\b", lambda k: "<" + " ".join(data.get(k.group(0), ["?"])) + ">", l.strip())
        l = re.sub(r"\bL[A-Z]*\d+\b", lambda k: seen.setdefault(k.group(0), f"L_{len(seen)}"), l)
        if not re.match(r"\.(long|ascii|byte|word|quad|value|space)\b", l) or "L_" in l:   # pool bytes: compared where they are used
            cur.append(l)
    return out


def compile_(src, flags, extra, env=None, out="-", preload=None):
    wrap = ["-wrapper", f"env,LD_PRELOAD={preload}"] if preload else []
    p = subprocess.run([CC, *wrap, *flags, *extra, "-I" + os.path.join(ROOT, "src"), "-S", "-o", out, src], capture_output=True, text=True,
                       env=dict(os.environ, **(env or {})))
    if p.returncode:
        sys.exit(f"x87_fold_check: {src}: {p.stderr[-2000:]}")
    return p.stdout


def value(line):
    """a pool constant in a diff line, readable"""
    import struct

    def f(m):
        w = [int(x) & 0xffffffff for x in re.findall(r"\.long (-?\d+)", m.group(0))]
        if len(w) == 1: return "<f32 %s>" % struct.unpack("<f", struct.pack("<I", w[0]))[0].hex()
        if len(w) == 2: return "<%08x:%08x f64 %s>" % (w[1], w[0], struct.unpack("<d", struct.pack("<2I", *w))[0].hex())
        if len(w) >= 3: return "<f80 %04x:%08x%08x = %s>" % (w[2] & 0xffff, w[1], w[0],
                                                            ("-" if w[2] & 0x8000 else "") + float((w[1] << 32 | w[0]) * 2.0 ** ((w[2] & 0x7fff) - 16383 - 63)).hex())
        return m.group(0)
    return re.sub(r"<[^>]*>", f, line.replace("\t", " "))


def check(src, flags, second, preload, verbose):
    with tempfile.TemporaryDirectory(prefix="x87fold.") as d:
        log = os.path.join(d, "log")
        a = functions(compile_(src, flags, []))
        b = functions(compile_(src, flags, second, {"X87FOLD_LOG": log if verbose else ""}, preload=preload))
        ops = {}
        if verbose and os.path.exists(log):
            for l in open(log, errors="replace"):
                f = l.rstrip("\n").split("\t")
                if "frange_arithmetic" in f[7]:
                    continue
                ops.setdefault("_" + f[1], {})[(f[0].split("/")[-1], f[2], f[3], f[4], f[5], f[6])] = 1
    hits = []
    for n in sorted(set(a) | set(b)):
        if a.get(n) != b.get(n):
            t = []
            if verbose:
                t += ["    fold " + " ".join(k) for k in sorted(ops.get(n, {}))]
                t += ["    " + value(l) for l in difflib.unified_diff(a.get(n, []), b.get(n, []), "built", "strict", n=2, lineterm="")]
            hits.append((n, t))
    return src, hits, len(a)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*"); ap.add_argument("-v", action="store_true"); ap.add_argument("--flags"); ap.add_argument("--self-test", action="store_true")
    ap.add_argument("-j", type=int, default=os.cpu_count())
    a = ap.parse_args()
    flags, files = port_build()
    if a.files:
        files = [os.path.abspath(f) for f in a.files]
    with tempfile.TemporaryDirectory(prefix="x87fold.") as d:
        so = os.path.join(d, "strict.so")
        subprocess.run(["gcc", "-O2", "-Wall", "-shared", "-fPIC", "-o", so, os.path.join(HERE, "strict.c"), "-ldl"], check=True)
        # the known folds are found, the clean functions are not: a cc1 the preload no longer fits must not read as "clean"
        _, hits, n = check(os.path.join(HERE, "selftest.c"), [f for f in flags if f != "-frounding-math"], ["-frounding-math"], so, False)
        want = sorted("_" + x for x in re.findall(r"\b(bad_\w+)\(", open(os.path.join(HERE, "selftest.c")).read()))
        if sorted(h[0] for h in hits) != want:
            sys.exit(f"x87_fold_check: self-test FAILED: found {[h[0] for h in hits]}, expected {want}")
        print(f"x87_fold_check: self-test ok ({len(want)} folds found, {n - len(want)} clean functions)")
        if a.self_test:
            return
        second, pre = (a.flags.split(), None) if a.flags else (["-frounding-math"], so)
        bad = total = 0
        with cf.ThreadPoolExecutor(a.j) as ex:
            for src, hits, n in ex.map(lambda f: check(f, flags, second, pre, a.v), files):
                total += n
                for name, t in hits:
                    bad += 1
                    print(f"{os.path.relpath(src, ROOT)}: {name.lstrip('_')}")
                    if t:
                        print("\n".join(t))
    print(f"x87_fold_check: {'FAIL' if bad else 'ok'}: {bad} of {total} functions in {len(files)} files hold a fold the x87 would round differently")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
