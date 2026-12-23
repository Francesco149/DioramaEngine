"""firstdiff.py SCENARIO LAST HOOKS — the first frame whose end state differs with HOOKS replaced (farm, Felghana; 6 probes a round)"""
import subprocess, sys, re, os, concurrent.futures as cf
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sc, hi, hook = sys.argv[1], int(sys.argv[2]), ",".join("replace:" + i for i in sys.argv[3].split(","))
def run(n, h):
    ex = ["--extra=--hook " + h] if h else []
    for _ in range(3):
        o = subprocess.run(["python3", "tools/farm/farm.py", "scen", "--ed", "ysf", sc, "--frames", str(n), "-j", "1"] + ex, capture_output=True, text=True).stdout
        m = re.search(r"f=\S+ mt=\S+ sem=(\S+) d3d=(\S+)", o)
        if m and m.group(1) != "None": return m.group(0)
    return "NO RESULT " + o[-200:]
lo = 0
with cf.ThreadPoolExecutor(8) as ex:
    while hi - lo > 1:
        pts = sorted({lo + (hi - lo) * k // 5 for k in range(1, 5)} - {lo, hi}) or [lo + 1]
        res = {n: (ex.submit(run, n, ""), ex.submit(run, n, hook)) for n in pts}
        bad = [n for n in pts if res[n][0].result() != res[n][1].result()]
        print(lo, hi, "differs at", bad, flush=True)
        if bad: hi = bad[0]; lo = max([lo] + [p for p in pts if p < hi])
        else: lo = pts[-1]
print("FIRST", hi)
