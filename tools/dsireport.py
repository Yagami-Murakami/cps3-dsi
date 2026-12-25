"""Resumo do log do DSi + folha de capturas. Uso: dsireport.py resdir saida.png"""
import csv,sys,glob,os,numpy as np
from PIL import Image
d=sys.argv[1];r=list(csv.DictReader(open(d+'/log.csv')));r=r[2:]
print('%-10s %8s %8s %8s'%('','mediana','p95','max'))
for c in r[0]:
    if c=='frame':continue
    v=np.array([int(x[c]) for x in r]);print('%-10s %8d %8d %8d'%(c,np.median(v),np.percentile(v,95),v.max()))
w=np.array([int(x['work_us']) for x in r]);i=np.array([int(x['instr']) for x in r]);c=np.array([int(x['cpu_us']) for x in r])
v=np.array([int(x['vblanks']) for x in r]);print('quadros exibidos em 1 VBlank: %.1f%%'%(100*(v<=1).mean()))
print('FPS pelo tempo medio de trabalho %.1f | quadros dentro de 16715us: %.1f%%'%(1e6/w.mean(),100*(w<=16715).mean()))
f=sorted(glob.glob(d+'/cap*.bin'));o=Image.new('RGB',(256*min(3,len(f)),192*((len(f)+2)//3)))
for k,p in enumerate(f):
    a=np.fromfile(p,'<u2').reshape(192,256)&0x7fff;z=p.replace('cap','ss')
    if os.path.exists(z):t=np.fromfile(z,'<u2').reshape(192,256)&0x7fff;a=np.where(t==0x7c1f,a,t) # texto por cima
    o.paste(Image.fromarray(np.stack([(a>>s&31)*255//31 for s in(0,5,10)],2).astype('u1')),(k%3*256,k//3*192))
if f:o.save(sys.argv[2])
