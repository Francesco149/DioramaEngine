"""hookbisect.py SCENARIO FRAMES [A,B,.. = function names alone, or MODULE.*] - which module's (or function's) replacement changes the end state; farm, Felghana"""
import subprocess, sys, json, glob, os, re, concurrent.futures as cf
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sc, frames = sys.argv[1], sys.argv[2]
def run(items):
    hook = ",".join("replace:" + i for i in items)
    ex = ["--extra=--hook " + hook] if items else []
    o = subprocess.run(["python3", "tools/farm/farm.py", "scen", "--ed", "ysf", sc, "--frames", frames, "-j", "1"] + ex, capture_output=True, text=True).stdout
    m = re.search(r"f=\S+ mt=\S+ sem=\S+ d3d=\S+", o)
    return m.group(0) if m else "NO RESULT " + o[-300:]
if len(sys.argv) > 3: items = sys.argv[3].split(",")
else: items = [os.path.basename(p)[:-5] + ".*" for p in sorted(glob.glob("tools/rhost/ysf/ports/*.json")) if json.load(open(p)).get("functions")]
ref = run([]); print("pure", ref, flush=True)
def bis(items):
    r = run(items)
    print(len(items), "same" if r == ref else "DIFF " + r, ",".join(items)[:200], flush=True)
    if r == ref: return []
    if len(items) == 1: return items
    h = len(items) // 2
    with cf.ThreadPoolExecutor(2) as ex: a, b = ex.map(bis, (items[:h], items[h:]))
    return a + b
print("RESULT", bis(items))
