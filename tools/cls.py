from rl import *; from pc import pcrel
def header(t):
    for a in lit[t]:
        r=W(a)>>12&15
        for k in range(1,30):
            w=W(a+4*k)
            if (w>>26&3)==1 and not w>>20&1 and (w>>12&15)==r and (w&0xfff)==0x80 : return True
            if (w>>26&3)==1 and w>>20&1 and (w>>12&15)==r: break
    return False
NUM={0x100000,0x4c4b40,0x40c000,0x36ee80,0x4a95c0,0x206004,0x202000,0x2c6080,0x3c7880,0x3c7080,0x2be480}-{0x2be480}
def lits():
    P=set(); D=[]
    for t in lit:
        v=W(t); k=kind(v)
        if not k or pcrel(t) or v in NUM: continue
        if k=='text' and v&0xffff<0x400 and header(t): D.append((t,'h')); continue
        fl=any((W(a)>>24&15)==13 or (W(a)>>25&7)==2 and W(a)>>22&1 for a in lit[t])
        if fl: D.append((t,'float')); continue
        if k=='text':
            if v&3==0 and (term(v) or v in FS or push(v)) or strat(v): P.add(t)
            else: D.append((t,'text'))
        else: P.add(t)
    return P,D
if __name__=='__main__':
    P,D=lits(); print(len(P),len(D),collections.Counter(d for t,d in D))
    print('float',[(hex(t),hex(W(t))) for t,d in D if d=='float'][:60])
    s={}
    for t,d in D:
        if d=='text': s.setdefault(W(t),t)
    print('text dropped',len(s),[(hex(v),hex(s[v])) for v in sorted(s)])
    s={}
    for t in P:
        if W(t)&0xfff<8 or W(t)&0xffff<0x200 or kind(W(t))!='text' and W(t)&3 or W(t) in(0x7cffff,): s.setdefault(W(t),t)
    print('low',len(s)); 
    for v in sorted(s):
        t=s[v]; a=lit[t][0]; r=W(a)>>12&15; print(hex(v),len(lit[t]),kind(v),'push' if kind(v)=='text' and push(v) else '',' ; '.join(i.mnemonic+' '+i.op_str for i in md.disasm(c[a-B:a+16-B],a)))
