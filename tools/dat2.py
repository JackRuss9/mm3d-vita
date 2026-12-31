from rl import *; from dat import cl,TH
TH|={0x103ba9,0x102dad,0x1002a5}
for _a in range(RO,DE,4):
    if ROE<=_a<DA: continue
    _v=W(_a)
    if _v&1 and (0x100000<_v<0x104100 or 0x2ff000<=_v<0x305000) and (c[_v-B]==0xb5 or c[_v-1-B:_v+1-B]==b'\x70\x47'): TH.add(_v)
def cstr(v):
    i=v-B
    if c[i-1]!=0: return False
    n=0
    while c[i+n] and n<64:
        if not(32<=c[i+n]<127 or c[i+n] in(9,10)): return False
        n+=1
    return n>=2
def wstr(v): i=v-B; return v&1==0 and c[i:i+2]!=b'\0\0' and all(32<=c[i+2*k]<127 and c[i+2*k+1]==0 for k in range(3))
def halves(w): # looks like a pair of small numbers
    h,l=w>>16,w&0xffff; sh=min(h,65536-h); sl=min(l,65536-l); return w and not kind(w) and h and not fl(w) and (sh<0x2000 and sl<0x2000)
def fl(w): e=w>>23&255; return 0x70<=e<=0x90 and w&0x7fff==0 or w in(0x3f800000,) or 0x74<=e<=0x8c and w>>28 in(3,4,11,12)
def ctx(a,lo,hi): # evidence against, for
    bad=good=0
    for k in range(-8,9):
        b=a+4*k
        if k and lo<=b<hi:
            w=W(b)
            if kind(w): good+= (cl(w)=='F') or (kind(w)!='text' and (cstr(w) if w<DE else w&3==0) )
            elif halves(w) or(w>0xffffff and not fl(w) and w<0xff000000): bad+=1
    return good,bad
YES={};NO={}
for lo,hi in((RO,ROE),(DA,DE)):
    for a in range(lo,hi,4):
        v=W(a); s=cl(v)
        if not s: continue
        g,b=ctx(a,lo,hi); l=v&0xffff
        if s=='F' and l>=0x80 : r=2
        elif s=='F': r=1 if b<4 else -1
        elif s in'se' and v&3==0 and cstr(v): r=2
        elif s=='e': r=(1 if W(v)>>28==14 and l>=0x100 and b<3 else -1)
        elif v in TH: r=2
        elif s in 'xs': r=-2
        elif v<DE and cstr(v) and l>=0x100: r=2 if b<6 else 1
        elif s=='D': r=1 if g>=b and (l>=0x100 or g>=3) else (0 if b<5 and l>=0x40 else -1)
        else: r=0 if g>=2 and b<5 else -1
        (YES if r>0 else NO)[a]=(v,s,r,g,b)
if __name__=='__main__':
    print(len(YES),len(NO),collections.Counter((s,r) for v,s,r,g,b in list(YES.values())+list(NO.values())))
    for r0 in(1,0,-1):
        for s0 in 'FeDd':
            l=[(a,x) for a,x in sorted({**YES,**NO}.items()) if x[2]==r0 and x[1]==s0]
            if not l: continue
            # runs
            g=[]
            for a,x in l:
                if g and a-g[-1][-1][0]<=64: g[-1].append((a,x))
                else: g.append([(a,x)])
            print('==',r0,s0,len(l),'in',len(g)); print(' '.join('%x%s:%x(%d,%d)'%(q[0][0],'x%d'%len(q) if len(q)>1 else '',q[0][1][0],q[0][1][3],q[0][1][4]) for q in g[::max(1,len(g)//90)]))
