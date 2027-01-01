# The program's words that hold its own addresses: places only, nothing of what is in them.
import os
EX=set(); NEW=[]
from rl import *; from cls import lits; from thumb import tl,seen; from rest import JT; import dat3
from dat2 import cstr
P,_=lits(); P=set(P); P|=JT; ths=set(seen)
P-={t for t in P if t in ths or t+2 in ths} # (code after all)
for t in lit:
    v=W(t)
    for a in lit[t]:
        if W(a)>>12==0xe51ff and W(a)&0xfff==4: P.add(t)   # ldr pc
P|={0x5a2c34,0x189694,0x18968c,0x189690,0x1219a8,0x1a09bc,0x1a6fbc,0x1ad5bc,0x16c690+4,0x16ceb0+4,0x16d6c8+4,0x16dee4+4,0x16e28c+4}
P={t for t in P if t<TE and kind(W(t))}
for a in list(range(B,0x104000,4))+list(range(0x2ff000,0x305000,4)): # pools of the runtime's Thumb part
    if a in ths or a+2 in ths and a not in tl: continue
    v=W(a)
    if a in P or a in JT: continue
    if 0x6b0900<=v<0x6b0c00 or 0x7c9000<=v<0x7ce000 or v>>8 in(0x6398,0x639a) or 0x63d900<=v<0x63de00: P.add(a)
    elif v in(0x300124,) or v&1 and v in dat3.TH|{0x1002a5,0x102c63,0x10142d,0x302cad,0x30278d,0x1024f1,0x1032bd,0x103305,0x103445,0x103339,0x10336d,0x102c49,0x1033af}: P.add(a)
P.add(0x1002f0)
for a in list(range(RO,ROE,4))+list(range(DA,DE,4)):
    if W(a)==0x10323f or (0x63d000<=a<0x63de80 or a>=0x6b0900) and W(a)&1 and (0x100000<W(a)<0x104100 or 0x2ff000<=W(a)<0x305000): EX.add(a)
Q=set(dat3.yes)|EX
Q-={0x627d98,0x63121c,0x6a4c80,0x6a93ac,0x6a9b4c,0x672e60,0x68d04c,0x68d6cc,0x68f3f0,0x68f4d8,0x68f628,0x68f62c,0x68f6f0,0x68f770,0x6a032c,0x6a1040,0x6a529c,0x6b076c}
def add(lo,hi,f=lambda v:True): 
    for a in range(lo,hi,4):
        if kind(W(a)) and f(W(a)): Q.add(a)
add(0x61f5f4,0x61f780,lambda v:0x63e900<=v<ROE); add(0x6204e0,0x620520,lambda v:0x63e900<=v<ROE); add(0x620e60,0x620e80,lambda v:0x63e900<=v<ROE)
for a in(0x6577dc,0x65785c,0x65893c,0x65917c,0x65bddc,0x680120,0x667850,0x6a1870,0x6a1874,0x6a1878,0x6926ec): Q.add(a)
add(0x674938,0x674a00,lambda v:0x674700<=v<0x674d00); add(0x67a210,0x67a360,lambda v:0x67a1e0<=v<0x67a400); add(0x681060,0x681070); add(0x687980,0x687994)
def loners():
    for a in range(0x6926d0,0x692700,4): yield a
for a in loners():
    if 0x626d00<=W(a)<0x627000: Q.add(a)
for a in range(DA,DE,4):
    v=W(a)
    if kind(v)=='data' and v&3==0 and abs(v-a)<0x400 and a!=0x68fca4: Q.add(a)
for a in list(range(RO,0x63e900,4))+list(range(0x656000,0x668000,4))+list(range(0x6b08fc,0x6b0914,4)):
    v=W(a)
    if a not in(0x61dda0,0x61e024,0x61e264,0x639814) and v not in(0x646464,0x6c14a0) and kind(v) in('ro','data','bss') and v&3==0 and not 0<=v&0xffff<0x200: Q.add(a)
Q.add(0x67f118)
for a in list(range(0x62d000,0x63e000,4))+list(range(DA,0x6a0000,4)):
    v=W(a)
    if a not in Q and kind(v)=='text' and v&3==0 and v>=0x104000 and W(v)>>28==14 and W(v-4)>>28!=14 and v&0xffff>=0x100: Q.add(a); NEW.append((hex(a),hex(v)))
Q|={0x63ca20,0x667e34,0x667e38,0x667e3c,0x66e7b0,0x6772f4,0x68644c,0x68645c,0x686464,0x6890b4,0x6890c0,0x689ba4,0x689bd8,0x6909bc,0x6a357c}
Q|={0x65d04c,0x67d578,0x6890b0,0x6890c8}
Q-={0x631224,0x6749dc,0x684d30,0x685afc,0x685b98,0x68f518,0x68f6c8}
Q-={0x627dd4,0x630bb4,0x6814c0,0x68cf48} # (numbers of 16 bits, two by two: the first made a corner of some sparks' strips come from anywhere, a flash of light)
A=sorted(P|Q)
out=bytearray(); last=B-4
for a in A:
    d=(a-last)//4; last=a
    if d<255: out.append(d)
    else:
        while d>=65535: out+=bytes([255,255,255]); d-=65535
        out+=bytes([255,d&255,d>>8])
fix=[]
def F_(name,*a): fix.extend((x,name) for x in a)
F_('LINEAR_LESS',0x13ef14,0x1de234,0x1de440); F_('LINEAR_SIZE',0x13ef18,0x1de238,0x1de444); F_('LINEAR_FROM',0x151db4,0x1de2dc,0x1de4cc); F_('LINEAR_TO',0x151dc0,0x1de2e4,0x1de4d4)
F_('LINEAR_PHYS',0x13ef20,0x151dd4,0x1de2ec,0x1de4e0,0x193344,0x193364,0x19338c,0x1933ac,0x1933d8); F_('VRAM_LESS',0x13ef28,0x13ed00); F_('VRAM_END',0x13ef34); F_('VRAM_PHYS',0x13ef40); F_('VRAM',0x1486b8)
F_('HEAP',0x105ad0,0x105a6c,0x105aa8); F_('SHARED',0x1082d8)
F_('VRAM_WORD',0x1486c0,0x1486c4,0x1486c8,0x12999c,0x1299a0)
for t in lit:
    if 0x1ff80000<=W(t)<0x1ff81100: F_('CONFIG_WORD',t)
if __name__=='__main__':
  with open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../src/table.inc'),'w') as f:
      f.write('// Places in the American program (revision 1): made by tools/mktab.py. No byte of the program is here.\n')
      f.write('static const Fix kFixes[] = {%s};\n'%', '.join('{0x%06x, %s}'%x for x in sorted(fix)))
      f.write('static const u32 kPlaces = %d;\nstatic const u8 kTable[] = {\n'%len(A))
      for i in range(0,len(out),64): f.write(','.join(map(str,out[i:i+64]))+',\n')
      f.write('};\n')
  print(len(A),collections.Counter(kind(a) for a in A),len(out),len(fix))
  print(NEW)
  print([hex(W(a)) for a in (0x16c694,0x16ceb4,0x16d6cc,0x16dee8,0x16e290)])
