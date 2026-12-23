#!/usr/bin/env python3
"""chanreset.py — run one of Felghana's page set-ups (constant stores into screen channels) in an emulator and print, per channel, what
it left: rectangle, uv, sprite index, mode, colours, fade, blink bytes. A 2-4 KB function of `fld / fst` becomes a page of lines to
write as rs_channel_* calls (src/ysf/menreset.c was written from it: 18 functions, no divergence).

  nix build --impure --expr '(import (builtins.getFlake "nixpkgs") {}).python3.withPackages(p: [p.unicorn])' -o /tmp/py
  /tmp/py/bin/python3 tools/port/chanreset.py VA BASE 'ch=5f62e0,5f638c,5f6438*3' [ecx=1 s0=1] [@5ec500=2] [d@596150=1.3333] [stub=4218c0:0]

VA the function, BASE the page's object (offsets are printed against it), ch= the channels (start[*count[*stride]]), REG=/sN= arguments,
@addr= a dword, d@addr= a double poked first, stub=VA:POPS a callee skipped (EAX = 1). .data is the file's, .bss zero but the sprite
table (0x7e000000 + index), the screen 640 x 480. `tex 82000000` = no texture. A lead, not a proof: shadow the port."""
import os,sys,struct
from unicorn import *
from unicorn.x86_const import *

DATA = open(os.path.join(os.environ.get('DIORAMA_EPHE', '/mnt/ephemeral/diorama-engine'), 'game/ysf/ysf_win_dx9.exe'), 'rb').read()
_pe = struct.unpack_from('<I', DATA, 0x3c)[0]
_o = _pe + 24 + struct.unpack_from('<H', DATA, _pe + 20)[0]
# the exe's sections: (virtual size, rva, raw size, raw offset)
SECT = [struct.unpack_from('<IIII', DATA, _o + 40 * i + 8) for i in range(struct.unpack_from('<H', DATA, _pe + 6)[0])]
TEX=0x5bdc98
R=dict(eax=UC_X86_REG_EAX,ecx=UC_X86_REG_ECX,edx=UC_X86_REG_EDX,ebx=UC_X86_REG_EBX,esi=UC_X86_REG_ESI,edi=UC_X86_REG_EDI)
def run(va,args=(),stubs={},pokes=()):
    mu=Uc(UC_ARCH_X86,UC_MODE_32)
    mu.mem_map(0x400000,0x700000)
    mu.mem_map(0x20000000,0x200000);mu.mem_map(0x30000000,0x1000)
    for vs,rva,rs,ro in SECT:
        b=DATA[ro:ro+rs]
        if rva+len(b)<0x700000: mu.mem_write(0x400000+rva,b)
    for i in range(64): mu.mem_write(TEX+4*i,struct.pack('<I',0x7e000000+i))
    mu.mem_write(0x596150,struct.pack('<d',1.0)); mu.mem_write(0x5962c0,struct.pack('<II',640,480))
    sp=0x20100000; st=[0]*24
    for a in args:
        k,v=a.split('=');
        if k.startswith('@'): mu.mem_write(int(k[1:],16),struct.pack('<I',int(v,0)&0xffffffff));continue
        if k.startswith('d@'): mu.mem_write(int(k[2:],16),struct.pack('<d',float(v)));continue
        v=int(v,0)&0xffffffff
        if k in R: mu.reg_write(R[k],v)
        else: st[int(k[1:])]=v
    mu.mem_write(sp,struct.pack('<I',0x30000000)+struct.pack('<24I',*st))
    mu.reg_write(UC_X86_REG_ESP,sp); mu.reg_write(UC_X86_REG_FPCW,0x7f)
    W={};calls=[]
    def hw(mu,acc,ad,sz,val,u):
        if ad<0x20000000: 
            for i in range(sz): W[ad+i]=1
    def hc(mu,ad,sz,u):
        if ad in stubs:
            e=mu.reg_read(UC_X86_REG_ESP);r=struct.unpack('<I',mu.mem_read(e,4))[0]
            calls.append((ad,r)); mu.reg_write(UC_X86_REG_ESP,e+4+stubs[ad]); mu.reg_write(UC_X86_REG_EIP,r); mu.reg_write(UC_X86_REG_EAX,1)
    mu.hook_add(UC_HOOK_MEM_WRITE,hw); mu.hook_add(UC_HOOK_CODE,hc)
    try: mu.emu_start(va,0x30000000,count=3000000)
    except UcError as e: print('EMU',e,hex(mu.reg_read(UC_X86_REG_EIP)))
    return mu,W,calls
def g(x): 
    r='%g'%x
    return r if struct.unpack('<f',struct.pack('<f',float(r)))[0]==x else repr(x)
def show(mu,W,base,first=None):
    ad=sorted(W)
    rd=lambda a:struct.unpack('<I',mu.mem_read(a,4))[0]
    fl=lambda a:struct.unpack('<f',mu.mem_read(a,4))[0]
    # channels: find by ay/ax/tex/mode/colour writes: use list given
    import bisect
    seen=set();out=[]
    chans=first
    for c in chans:
        w=lambda o:W.get(c+o)
        s=[]
        if w(0): s.append('R(%s)'%','.join(g(fl(c+o)) for o in(0,4,8,12))); 
        if w(0) and (not w(0x10) or any(rd(c+o)!=rd(c+16+o) for o in(0,4,8,12))): s.append('R0!(%s)'%','.join(g(fl(c+16+o)) if w(16+o) else '-' for o in(0,4,8,12)))
        if not w(0) and w(0x10): s.append('R0(%s)'%','.join(g(fl(c+16+o)) if w(16+o) else '-' for o in(0,4,8,12)))
        if w(0xa4): 
            a=(rd(c+0xa4),rd(c+0xa8)); 
            if a!=(2,0): s.append('anc%s'%(a,))
        if w(0x28): s.append('col %x,%x'%(rd(c+0x28),rd(c+0x2c)))
        if w(0x30): s.append('to %x,%x'%(rd(c+0x30),rd(c+0x34)))
        if w(0x38): s.append('fade %s'%g(fl(c+0x38)))
        if w(0x50): s.append('uv(%s)'%','.join(g(fl(c+o)) for o in(0x50,0x54,0x58,0x5c)))
        if w(0x60): s.append('tex %x'%(rd(c+0x60)-0x7e000000&0xffffffff))
        if w(0x64): s.append('mode %x'%rd(c+0x64))
        kn=set(range(0,0x20))|set(range(0x28,0x3c))|set(range(0x50,0x68))|set(range(0xa4,0xac))
        ex=[]
        for o in range(0xac):
            if w(o) and o not in kn: ex.append('%x:%x'%(o,mu.mem_read(c+o,1)[0]))
        if ex: s.append('['+' '.join(ex)+']')
        for o in range(0xac): W.pop(c+o,None)
        out.append(('%x +%x'%(c,c-base),' '.join(s)))
    for a,b in out: print(a,b)
    print('other:',end=' ')
    ks=sorted(W);i=0
    while i<len(ks):
        a=ks[i]
        if a%4==0 and i+3<len(ks) and ks[i+3]==a+3: print('%x=%x'%(a,rd(a)),end=' ');i+=4
        else: print('%x=b%x'%(a,mu.mem_read(a,1)[0]),end=' ');i+=1
    print()
if __name__=='__main__':
    va=int(sys.argv[1],16);base=int(sys.argv[2],16)
    chans=[];args=[];stubs={}
    for a in sys.argv[3:]:
        if a.startswith('ch='):
            for r in a[3:].split(','):
                p=r.split('*');s=int(p[0],16);n=int(p[1]) if len(p)>1 else 1;st=int(p[2],16) if len(p)>2 else 0xac
                chans+=[s+st*i for i in range(n)]
        elif a.startswith('stub='):
            for r in a[5:].split(','): p=r.split(':');stubs[int(p[0],16)]=int(p[1])
        else: args.append(a)
    mu,W,calls=run(va,args,stubs)
    for c,r in calls: print('call %x ret %x'%(c,r))
    show(mu,W,base,chans)
    print('eax=%x'%mu.reg_read(UC_X86_REG_EAX))
