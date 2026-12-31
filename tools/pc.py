from rl import *
def pcrel(t):
    n=0
    for a in lit[t]:
        if (W(a)>>25&7)!=2: continue
        r=(W(a)>>12)&15
        for k in range(1,24):
            if a+4*k>=TE: break
            w=W(a+4*k)
            if (w&0x0fef0000)==0x008f0000 and (w&15)==r and w>>4&0xff==0: n+=1; break
            if (w&0x0fe0fff0)==0x00800000|r<<16 and 0: break
            if (w&0x0ff00ff0)==0x07900000 and (w>>16&15)==15 and (w&15)==r: n+=1;break
            if (w>>25&7)==2 and w>>20&1 and (w>>12&15)==r and (w>>16&15)==15: break
    return n
