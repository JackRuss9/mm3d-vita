import os,struct,collections
from capstone import *
c=open(os.environ.get('CODE','code.bin'),'rb').read(); md=Cs(CS_ARCH_ARM,CS_MODE_ARM); mt=Cs(CS_ARCH_ARM,CS_MODE_THUMB)
B=0x100000; TE=0x61cfb4; RO=0x61d000; ROE=0x64ad28; DA=0x64b000; DE=0x6b0b68; END=0x7ce934
N=(TE-B)//4; T=struct.unpack_from('<%dI'%N,c,0)
W=lambda a: struct.unpack_from('<I',c,a-B)[0]
lit=collections.defaultdict(list); bl=collections.Counter(); blx=collections.defaultdict(list); br=collections.Counter()
for i,w in enumerate(T):
    a=B+4*i; cd=w>>28
    if cd==15:
        if w>>25==0x7D: blx[(a+8+(((w&0xffffff)^0x800000)-0x800000)*4+(w>>24&1)*2)&0xffffffff].append(a)
        continue
    k=w>>25&7
    if k==5:
        t=a+8+(((w&0xffffff)^0x800000)-0x800000)*4
        if B<=t<TE: (bl if w>>24&1 else br)[t]+=1
        continue
    if w>>16&15!=15: continue
    if k==2 and w>>20&1 and w>>24&1: o=w&0xfff
    elif (w>>24&15)==13 and (w>>20&3)==1 and (w>>8&14)==10: o=(w&255)*4
    else: continue
    t=a+8+(o if w>>23&1 else -o)
    if B<=t<TE: lit[t].append(a)
def term(a): # does what comes before end a function (or is it a pool)?
    if a<=B: return True
    w=W(a-4)
    return w==0xe12fff1e or w&0x0fffffff==0x012fff1e and w>>28==14 or (w&0xffff8000)==0xe8bd8000 or (w&0xff000000)==0xea000000 or (a-4) in lit or w&0xfffffff0==0xe12fff10 or w==0 or w==0xe49df004 or (w&0x0ffff000)==0xe59ff000&0x0fffffff or w in(0xe320f000,0xe1a00000)
def kind(v): return 'text' if B<=v<TE else 'ro' if RO<=v<ROE else 'data' if DA<=v<DE else 'bss' if DE<=v<END+4 else None
def push(v): return W(v)>>16 in(0xe92d,0xe52d)
def strat(v):
    s=c[v-B:v-B+4]; return c[v-1-B]==0 and s[0]!=0 and all(x==0 or 9<=x<127 or x>=0x81 for x in s)
FS={t for t in bl if term(t) or bl[t]>1 or push(t)}
