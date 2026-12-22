#!/usr/bin/env python3
"""ida.py — drive headless IDA 9.x on the Windows box (`ssh win`) for the Napishtim-engine editions.

  python3 tools/ida/ida.py export [EDITION ...] [--kb] [--noasm] [--fresh]   # analyse/re-export, fetch
  python3 tools/ida/ida.py fetch  [EDITION ...]                              # re-fetch outputs only
  python3 tools/ida/ida.py status

EDITIONs (default: dx9): dx9 = ys6_win_dx9.exe (the port target, Direct3D 9, MSVC 2008),
dx8 = ys6_win.exe (Direct3D 8 sibling build shipped in the same Steam package);
ysf = ysf_win_dx9.exe (Ys: The Oath in Felghana), yso = yso_win.exe (Ys Origin). Several editions export one after
another (-j N: N at once; each idat peaks at ~0.5-1.5 GB and the box is shared).
Windows layout: C:\\de-ida\\<ed>\\<exe> (+ the cached .i64 next to it), outputs
C:\\de-ida\\out\\<ed>\\ → fetched to $DIORAMA_EPHE/decompiled-ida/<ed>/ (derived from the
user's binary: never commit). Separate from openrecet's C:\\orc-ida and OpenSummoners'
C:\\oss-ida (own dirs, own DBs), so all can run at once.
--kb builds tools/ida/gen_knowledge.py's pack and applies it (names/comments) before export.
"""
import argparse, os, subprocess, sys, concurrent.futures as cf

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
EPHE = os.environ.get("DIORAMA_EPHE", "/mnt/ephemeral/diorama-engine")
LOCAL = os.environ.get("DIORAMA_IDA_LOCAL", os.path.join(EPHE, "decompiled-ida"))
WIN = r"C:\de-ida"
STEAM = r"C:\Program Files (x86)\Steam\steamapps\common"
EDITIONS = {
    # tag: (exe file name, expected sha256 — docs/reference/vendor-exe.md, Steam game dir)
    "dx9": ("ys6_win_dx9.exe", "8f759b0238796d5eb978c2dd347b711ea9ac4087bde9e67732a01445e116b7ef", "Ys VI"),
    "dx8": ("ys6_win.exe", "44e0e3fa888d8549af34021d915e06da3147cfc1713ab0eed360bb645f2ee8e0", "Ys VI"),
    "ysf": ("ysf_win_dx9.exe", "94e33171740a94896fffde4c20a9c6c3ea43de69aa7fdf0b69a69e2002f7d393", "Ys The Oath in Felghana"),
    "yso": ("yso_win.exe", "092c735fe21d9e09420071b48ebc1879458f4ef295095b7124d019bff725e7da", "Ys Origin"),
}
FILES = ["all_ida.c", "all_ida.asm", "functions_ida.tsv", "data_xrefs.tsv", "strings_ida.tsv",
         "vtables_ida.tsv", "rtti_ida.tsv", "imports_ida.tsv", "fingerprints.jsonl",
         "export_summary.txt", "export_log.txt", "ida.log"]


def ssh(cmd, check=True):
    r = subprocess.run(["ssh", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", "win", cmd],
                       capture_output=True, text=True, start_new_session=True)   # own session: `tools/job stop` never kills it
    if check and r.returncode:
        sys.exit("ssh failed (%d): %s\n%s" % (r.returncode, cmd[:200], (r.stderr or "")[-2000:]))
    return r.stdout


def scp_to(local, remote):
    subprocess.run(["scp", "-q", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", local,
                    "win:" + remote.replace("\\", "/")], check=True, start_new_session=True)


def stage(eds):
    ssh(r"New-Item -ItemType Directory -Force C:\de-ida\out | Out-Null")
    for f in ("de_ida_export.py", "run_ida.ps1"):
        scp_to(os.path.join(ROOT, "tools/ida", f), WIN + "\\" + f)
    for ed in eds:
        exe, sha, game = EDITIONS[ed]
        dst = "%s\\%s\\%s" % (WIN, ed, exe)
        ps = ("New-Item -ItemType Directory -Force '%s\\%s' | Out-Null; "
              "if (-not (Test-Path '%s')) { Copy-Item '%s\\%s\\%s' '%s' }; "
              "(Get-FileHash '%s').Hash.ToLower()") % (WIN, ed, dst, STEAM, game, exe, dst, dst)
        got = ssh(ps).strip()
        if got != sha:
            sys.exit("[%s] %s sha256 %s != expected %s (docs/reference/vendor-exe.md)" % (ed, dst, got, sha))


def export_one(ed, kb_win, noasm):
    exe = "%s\\%s\\%s" % (WIN, ed, EDITIONS[ed][0])
    i64 = exe + ".i64"
    inp = i64 if "True" in ssh("Test-Path '%s'" % i64) else exe
    opts = []
    if kb_win:
        opts.append("kb=" + kb_win)
    if noasm:
        opts.append("noasm")
    cmd = "powershell -NoProfile -ExecutionPolicy Bypass -File %s\\run_ida.ps1 -Exe '%s' -Out '%s\\out\\%s'" % (WIN, inp, WIN, ed)
    if opts:
        cmd += " -Opts '%s'" % ";".join(opts)
    return ed, ssh(cmd).strip()


def fetch(ed):
    dst = os.path.join(LOCAL, ed)
    os.makedirs(dst, exist_ok=True)
    src = "win:C:/de-ida/out/%s/" % ed
    for f in FILES:
        subprocess.run(["scp", "-q", "-o", "BatchMode=yes", "-o", "LogLevel=ERROR", src + f, dst + "/"], check=False, start_new_session=True)
    s = os.path.join(dst, "export_summary.txt")
    return open(s).read().strip() if os.path.exists(s) else "(no summary)"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["export", "fetch", "status"])
    ap.add_argument("editions", nargs="*")
    ap.add_argument("--kb", action="store_true", help="apply tools/ida/gen_knowledge.py's pack first")
    ap.add_argument("--noasm", action="store_true")
    ap.add_argument("-j", type=int, default=1, help="editions exported at once (default 1)")
    ap.add_argument("--fresh", action="store_true", help="re-analyse from the exe (drop the cached .i64)")
    a = ap.parse_args()
    eds = a.editions or ["dx9"]
    for e in eds:
        if e not in EDITIONS:
            sys.exit("unknown edition %s (have: %s)" % (e, ", ".join(EDITIONS)))
    if a.cmd == "status":
        print(ssh(r"Get-ChildItem C:\de-ida -Recurse -Include *.i64,export_summary.txt | "
                  r"Select FullName,Length,LastWriteTime | ft -AutoSize | Out-String -Width 200"))
        return
    if a.cmd == "export":
        stage(eds)
        kb_win = {}
        if a.kb:
            os.makedirs(LOCAL, exist_ok=True)
            for e in eds:
                kbl = os.path.join(LOCAL, "knowledge.%s.json" % e)
                subprocess.run([sys.executable, os.path.join(ROOT, "tools/ida/gen_knowledge.py"),
                                "-o", kbl, "--edition", e], check=True)
                kb_win[e] = WIN + "\\knowledge.%s.json" % e
                scp_to(kbl, kb_win[e])
        if a.fresh:
            for e in eds:
                ssh("Remove-Item -ErrorAction SilentlyContinue '%s\\%s\\%s.i64'; exit 0" % (WIN, e, EDITIONS[e][0]))
        with cf.ThreadPoolExecutor(max(1, a.j)) as ex:
            for ed, out in ex.map(lambda e: export_one(e, kb_win.get(e), a.noasm), eds):
                print("[%s] %s" % (ed, out))
    for ed in eds:
        print("[%s] %s" % (ed, fetch(ed)))


if __name__ == "__main__":
    main()
