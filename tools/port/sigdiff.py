#!/usr/bin/env python3
"""sigdiff.py FVA:VIVA .. — what only one of a Felghana / Ys VI pair has: float constants (by value), field offsets, globals and callees (as Ys VI addresses;
? = no counterpart known), immediates. Order, registers and stack slots are ignored: a lead for "the same C", not a proof."""
import sys,os,struct,difflib,collections
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','xgame'))
import pair
from capstone import x86
P=pair.Pair()
def val(exe,v,sz,m):
    try: b=exe.bytes(v,sz)
    except Exception:
        try: b=exe.read(v,sz)
        except Exception: return None
    return struct.unpack('<f' if sz==4 else '<d',b)[0]
def toks(exe,va,conv):
    out=[]
    for i in exe.dis(va):
        m=i.mnemonic
        if m[0]=='j' or m in('push','pop','nop','ret'): 
            if m!='push' or i.operands[0].type!=x86.X86_OP_IMM: continue
        for o in i.operands:
            if o.type==x86.X86_OP_MEM:
                d=o.mem.disp&0xffffffff; r=i.reg_name(o.mem.base) if o.mem.base else ''
                if r in('esp','ebp') : continue
                if exe.is_data(d):
                    if m[0]=='f':
                        c=val(exe,d,o.size,m) if (exe is P.A and d<0x57b000) or (exe is P.B and d<0x55f000) else None
                        if c is not None: out.append(f'{c:.9g}'); continue
                    out.append(f'@{conv(d):x}' if conv(d) else f'?{d:x}')
                elif d>=8 : out.append(f'+{d:x}' if d<0x80000000 else f'-{(-d)&0xffffffff:x}')
            elif o.type==x86.X86_OP_IMM:
                v=o.imm&0xffffffff
                if m=='call': out.append(f'call_{conv(v) or 0:x}' if conv(v) else f'call?{v:x}')
                elif m in('add','sub','and') and i.op_str.startswith('esp'): pass
                elif exe.is_data(v) or exe.is_code(v): out.append(f'&{conv(v) or 0:x}' if conv(v) else f'&?{v:x}')
                elif v>1: out.append(f'#{v:x}')
    return out
for a in sys.argv[1:]:
    x,y=a.split(':'); x=int(x,16); y=int(y,16)
    conv=lambda v:P.fn.get(v) or P.data.get(v)
    ta=toks(P.A,x,conv); tb=toks(P.B,y,lambda v:v)
    print(f'== {x:x} ~ {y:x}: {len(ta)} / {len(tb)}')
    ca,cb=collections.Counter(ta),collections.Counter(tb)
    print('  only F:',' '.join(f'{k}*{v}' if v>1 else k for k,v in (ca-cb).items()))
    print('  only 6:',' '.join(f'{k}*{v}' if v>1 else k for k,v in (cb-ca).items()))
