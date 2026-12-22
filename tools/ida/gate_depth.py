"""gate_depth.py (from the repo root, ~1 min): every rhost gate whose text names its call site ("0xSITE → 0xCALLEE") — the depth written on
its line against spdelta's. A line with `written []` has its depth in a helper macro: read it by eye."""
import os,re,glob,subprocess,sys,bisect,collections
D=os.path.join(os.environ.get('DIORAMA_EPHE','/mnt/ephemeral/diorama-engine'),'decompiled-ida/dx9/functions_ida.tsv')
F=sorted((int(l.split('\t')[0],16),int(l.split('\t')[1])) for l in open(D).readlines()[1:]); V=[a for a,_ in F]
sites=[]
for p in sorted(glob.glob('tools/rhost/*.inc')+['tools/rhost/rh_hooks.c']):
    for ln,l in enumerate(open(p),1):
        pos=0
        for m in re.finditer(r'"0x([0-9a-f]{6}) → 0x([0-9a-f]{6})',l):
            seg=l[pos:m.start()]; pos=m.end()
            nums=[int(x,16) for x in re.findall(r'\b0x([0-9a-f]+)u?\b',seg) if int(x,16)<0x8000]
            if not nums: nums=[int(x,16) for x in re.findall(r'\b0x([0-9a-f]+)u?\b',l[pos:]) if int(x,16)<0x8000]
            sites.append((int(m[1],16),int(m[2],16),p.split('/')[-1],ln,nums,'e(' in seg or '_sp' in seg))
by=collections.defaultdict(list)
for s in sites:
    i=bisect.bisect(V,s[0])-1
    if i>=0 and s[0]<F[i][0]+F[i][1]: by[F[i][0]].append(s)
bad=0
for f,ss in sorted(by.items()):
    o=subprocess.run([sys.executable,'tools/ida/spdelta.py',hex(f)],capture_output=True,text=True).stdout
    dep={int(x[1],16):[int(y,16) for y in re.findall(r'0x[0-9a-f]+',x[2])] for x in re.finditer(r'^([0-9a-f]{8})  depth\s+(\S+)',o,re.M)}
    al='and esp' in o
    for s in ss:
        d=dep.get(s[0])
        if d is None: print('nosite',hex(s[0]),s[2],s[3]); continue
        if d and not any(x in s[4] or any(x-y in (0,4,8,0xc,0x10,0x14) for y in s[4]) for x in d):
            bad+=1; print(f'{s[2]}:{s[3]} {s[0]:x}→{s[1]:x} in {f:x} written {[hex(n) for n in s[4]]} true {[hex(x) for x in d]}',"aligned" if al else '')
print(len(sites),'sites',bad,'to look at')
