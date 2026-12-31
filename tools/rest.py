from rl import *; from cls import lits; from thumb import seen,tl
JT=set(); bad=[]
for a in range(B,TE,4):
    w=W(a)
    if (w&0x0ffff000)==0x079ff000 and (w>>28)<15:
        r=w&15; n=None
        for k in range(1,10):
            x=W(a-4*k)
            if (x&0x0ff00000)==0x03500000 and (x>>16&15)==r: n=x&255; break
        t=a+8; m=0
        if n is not None and w>>28==9: n+=1
        while m<(n if n is not None else 300) and B<=W(t+4*m)<TE and W(t+4*m)&3==0: JT.add(t+4*m); m+=1
        if n is None or m!=n: bad.append((hex(a),n,m,hex(w)))
if __name__=='__main__':
    print('tables',len(JT),bad[:20])
    ths=set(seen); 
    rest=[a for a in range(B,TE,4) if a not in JT and a not in lit and a not in tl and a not in ths and a+2 not in ths and kind(W(a))]
    g=[]
    for a in rest:
        if g and a-g[-1][-1]<=8: g[-1].append(a)
        else: g.append([a])
    print(len(rest),len(g))
    for x in g: print(hex(x[0]),len(x),[hex(W(q)) for q in x[:5]],end='; ')
