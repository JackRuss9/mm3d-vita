from rl import *; from thumb import fun
TH={f|1 for f in fun if B<=f<0x104000 or 0x2ff000<=f<0x305000}|{0x103399,0x103339,0x10336d,0x103305,0x1032bd,0x102c49}
def cl(v): # 4 surely a function, 3 a string or a place in code, 0 none
    k=kind(v)
    if not k: return None
    if k=='text':
        if v in TH: return 'F'
        if v&3==0 and (push(v) or v in bl or W(v-4) in(0xe12fff1e,) or (W(v-4)&0xffff8000)==0xe8bd8000 or W(v-4)==0xe49df004): return 'F'
        if v&3==0 and term(v) and W(v)>>28==14: return 'e'
        if strat(v): return 's'
        if v&3==0 and term(v): return 'e'
        return 'x'
    return 'D' if v&3==0 else 'd'
if __name__=='__main__':
    for n,lo,hi in(('ro',RO,ROE),('data',DA,DE)):
        o=[(a,W(a),cl(W(a))) for a in range(lo,hi,4) if cl(W(a))]; print(n,len(range(lo,hi,4)),collections.Counter(s for a,v,s in o))
        good={a for a,v,s in o if s=='F'}
        for s in 'sexdD':
            l=[(hex(a)[2:],hex(v)[2:]) for a,v,q in o if q==s and not any((a+4*i) in good for i in range(-6,7) if i)]
            print(s,'alone',len(l),' '.join('%s:%s'%x for x in l[::max(1,len(l)//70)]))
