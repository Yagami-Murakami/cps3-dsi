"""Mostra os trechos de codigo mais executados. Uso: hot.py hot.bin quadros"""
import sys,numpy as np
h=np.fromfile(sys.argv[1],'<u4').astype(np.int64);nf=int(sys.argv[2])
print('total/quadro',h.sum()//nf,'enderecos distintos',(h>0).sum())
b=h[:0x870000].reshape(-1,32).sum(1);o=np.argsort(-b)[:24]
for i in o:
    a=i*32; ad=0x6000000+a*2 if a<0x800000 else (a-0x800000)*2 if a<0x860000 else 0xc0000000+(a-0x860000)*2
    print('%08x %7d/quadro %5.1f%%'%(ad,b[i]//nf,100*b[i]/h.sum()))
c=np.sort(h[h>0])[::-1];cs=np.cumsum(c)/c.sum()
print('instr. estaticas p/ 90/95/99%:',*[int(np.searchsorted(cs,q))+1 for q in(.9,.95,.99)])
