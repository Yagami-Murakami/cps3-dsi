# rostos.bin: 21 x (64 cores de 15 bits + 48x32 pontos de 8 bits; 0 = transparente). Uso: rostos.py lista saida
import sys,struct
from PIL import Image
# canto de cada rosto na grade -> numero do lutador no jogo
G={(324,20):2,(312,45):9,(300,70):4,(288,95):8,(276,120):10,(264,145):11,(294,4):3,(283,29):20,(271,54):18,(259,79):16,(247,104):17,(235,129):19,(223,154):6,(254,13):14,(242,38):13,(230,63):5,(218,88):7,(206,113):12,(194,138):1}
R={}
for l in open(sys.argv[1]):
    w=l.split();x,y=int(w[1]),int(w[2]);v=[int(k,16) for k in w[3:]]
    q=min(G,key=lambda g:abs(g[0]-x)+abs(g[1]-y));d=abs(q[0]-x)+abs(q[1]-y)
    if d<40 and (G[q] not in R or R[G[q]][0]>d): R[G[q]]=(d,v)
out=b'';folha=Image.new('RGB',(48*7,32*3),(20,60,110))
for c in range(21):
    d=R.get(14 if c==15 else c)
    if not d: out+=bytes(128+1536);print('sem rosto',c);continue
    im=Image.new('RGB',(48,32));im.putdata([((v>>16)&255,(v>>8)&255,v&255) for v in d[1]]);q=im.quantize(63,dither=0);p=q.getpalette()[:189];p+=[0]*(189-len(p));ix=list(q.getdata())
    pal=[0]+[p[i*3]>>3|(p[i*3+1]>>3)<<5|(p[i*3+2]>>3)<<10 for i in range(63)]
    out+=struct.pack('<64H',*pal)+bytes(ix[i]+1 if d[1][i]>>24 else 0 for i in range(1536))
    m=Image.new('L',(48,32));m.putdata([v>>24 for v in d[1]]);folha.paste(q.convert('RGB'),(c%7*48,c//7*32),m)
open(sys.argv[2],'wb').write(out);folha.resize((48*21,32*9),0).save('build/rosto2/folha.png');print(len(out),'bytes, distancias',{c:R[c][0] for c in R if R[c][0]})
