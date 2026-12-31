from rl import *; from dat import cl,TH; from dat2 import cstr,wstr; from cls import lits
TL={W(t) for t in lits()[0]}
SCR={0x640b12,0x640b13,0x64208d,0x64210c,0x64210d,0x64200d,0x7b0b12,0x646464,0x640190,0x6c14a0}
def prn(v): return all(32<=(v>>s&255)<127 for s in(0,8,16))
yes=set(); doubt=[]
for lo,hi in((RO,ROE),(DA,DE)):
    for a in range(lo,hi,4):
        v=W(a); s=cl(v); l=v&0xffff
        if not s or 0x63e900<=a<ROE: continue
        small=l<0x200 or l>=0xff00
        if v in TH: yes.add(a); continue
        if s=='F':
            if small and not push(v): continue
            if small: doubt.append((a,v,s))
            yes.add(a); continue
        if s in 'xs' or s=='e':
            if v&3==0 and cstr(v): yes.add(a)
            elif s=='e' and l>=0x100 and W(v)>>28==14:
                if a>=0x6a2000: doubt.append((a,v,s))
                yes.add(a)
            continue
        if v in SCR: continue
        st=v<DE and cstr(v)
        if st and not small: yes.add(a); continue
        if prn(v) and not v in TL: continue
        if small and v not in TL: 
            if v&3==0 and l and l<0x200: doubt.append((a,v,'?no'))
            continue
        if s=='d' and v not in TL: doubt.append((a,v,'d')); continue
        yes.add(a)
        if v not in TL: doubt.append((a,v,s))
def runs(l,gap=64):
    g=[]
    for x in l:
        if g and x[0]-g[-1][-1][0]<=gap: g[-1].append(x)
        else: g.append([x])
    return g
if __name__=='__main__':
    print(len(yes))
    for k in('F','e','?no','d'):
        l=[x for x in doubt if x[2]==k]; g=runs(l); print('==',k,len(l),len(g)); print(' '.join('%x%s:%s'%(q[0][0],'x%d'%len(q) if len(q)>1 else '',','.join('%x'%z[1] for z in q[:3])) for q in g))
    l=[x for x in doubt if x[2]=='D']; g=runs(l); print('== D',len(l),len(g)); print(' '.join('%x%s:%s'%(q[0][0],'x%d'%len(q) if len(q)>1 else '',','.join('%x'%z[1] for z in q[:3])) for q in g if len(q)<4)); print('BIG',' '.join('%xx%d:%x..%x'%(q[0][0],len(q),min(z[1] for z in q),max(z[1] for z in q)) for q in g if len(q)>=4))
