"""Resumo de uma sessao longa: longo.py vaga"""
import sys,struct,csv,numpy as np
k=sys.argv[1];d=open('data_local/emu%s/res/longo.bin'%k,'rb').read();n,=struct.unpack('<I',d[:4]);w=np.frombuffer(d,'<u2',n,4);h=np.frombuffer(d[4+n*2:],'<u4')
vb=w>>12;t=(w&4095)*16/1000
P={int(l.split()[0]):int(l.split()[1],16) for l in open('build/ph%s.txt'%k)}
if len(h):
    g=[int(h[i])==P.get(32*(i+1)) for i in range(len(h))];print('RAM igual ao PC em %d de %d conferencias%s'%(sum(g),len(g),'' if all(g) else ' | primeira diferenca no quadro %d'%(32*(g.index(False)+1))))
for a,b,nm in((2,480,'BIOS'),(480,n,'jogo')):
    x=vb[a:b];y=t[a:b];print('%s: %d quadros, mediana %.1f p95 %.1f max %.1f ms, em 1 VBlank %.2f%%, perdidos %d (%d VBlanks a mais)'%(nm,len(x),np.median(y),np.percentile(y,95),y.max(),100*(x<=1).mean(),(x>1).sum(),(x[x>1].astype(int)-1).sum()))
L=np.nonzero(vb[480:]>1)[0]+480
G=[]
for f in L:
    if G and f-G[-1][1]<=30:G[-1][1]=int(f);G[-1][2]+=1
    else:G.append([int(f),int(f),1])
if not len(h):
    r={int(x['frame']):x for x in csv.DictReader(open('data_local/emu%s/res/log.csv'%k))}
    for a,b,c in sorted(G,key=lambda g:-g[2])[:14]:
        q=[r[f] for f in range(a+1,b+2) if f in r];m=lambda n:np.mean([int(x[n]) for x in q]) if q else 0
        print('  %5d-%5d perdidos %3d | cpu %.1f dma %.1f sd %.1f lista %.1f vram %.1f gpu %.1f som %.1f total %.1f | quads %d blocos %d chr %d lidos %d'%(a+1,b+1,c,*[m(n+'_us')/1000 for n in('cpu','dma','sd','build','upload','submit','snd','work')],m('quads'),m('tiles_up'),m('chr_bytes'),m('sd_reads')))
