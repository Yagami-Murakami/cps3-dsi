"""Le um CHD v5 de CD (cdlz/cdzl) e extrai os arquivos ISO9660. Uso: chd_extract.py in.chd outdir"""
import sys,struct,zlib,lzma,os
f=open(sys.argv[1],'rb').read(); out=sys.argv[2]; os.makedirs(out,exist_ok=True)
comp=[f[16+4*i:20+4*i] for i in range(4)]
logical,mapoff,meta,hb,ub=struct.unpack('>QQQII',f[32:64]); n=(logical+hb-1)//hb
mlen,=struct.unpack('>I',f[mapoff:mapoff+4]); first=int.from_bytes(f[mapoff+4:mapoff+10],'big')
lb,sb,pb=f[mapoff+12],f[mapoff+13],f[mapoff+14]; md=f[mapoff+16:mapoff+16+mlen]
class Bits:
    def __init__(s,d): s.v=int.from_bytes(d+b'\0'*8,'big'); s.n=(len(d)+8)*8; s.p=0
    def peek(s,k): return (s.v>>(s.n-s.p-k))&((1<<k)-1)
    def get(s,k):
        if not k: return 0
        r=s.peek(k); s.p+=k; return r
b=Bits(md)
# arvore huffman (16 codigos, max 8 bits), comprimentos em RLE
ln=[]
while len(ln)<16:
    x=b.get(4)
    if x!=1: ln.append(x)
    else:
        x=b.get(4)
        if x==1: ln.append(1)
        else: ln+= [x]*(b.get(4)+3)
codes={}; cur=0
for L in range(32,0,-1):
    nx=(cur+ln.count(L))>>1
    c=cur
    for i,l in enumerate(ln):
        if l==L: codes[(L,c)]=i; c+=1
    cur=nx
def huff():
    c=0
    for L in range(1,9):
        c=(c<<1)|b.get(1)
        if (L,c) in codes: return codes[(L,c)]
    raise SystemExit('huffman invalido')
types=[];rep=0;last=0
while len(types)<n:
    if rep: types.append(last);rep-=1;continue
    v=huff()
    if v==7: rep=2+huff(); types.append(last);rep-=0
    elif v==8: rep=2+16+(huff()<<4); rep+=huff(); types.append(last)
    else: last=v; types.append(v)
ents=[];co=first;ls=0;lp=0
for i,t in enumerate(types):
    if t<=3: L=b.get(lb);b.get(16);ents.append((t,co,L));co+=L
    elif t==4: b.get(16);ents.append((4,co,hb));co+=hb
    elif t==5: ls=b.get(sb);ents.append((5,ls,0))
    elif t==6: lp=b.get(pb);ents.append((6,lp,0))
    elif t in(9,10): ls+=(t==10);ents.append((5,ls,0))
    elif t in(11,12,13):
        lp= i*hb//ub if t==11 else lp+(hb//ub if t==13 else 0); ents.append((6,lp,0))
    else: raise SystemExit('tipo %d'%t)
fr=hb//2448; cache={}; stats={}
def hunk(i):
    if i in cache: return cache[i]
    t,o,L=ents[i]
    if t==5: r=hunk(o)
    elif t==6: raise SystemExit('parent')
    elif t==4: d=f[o:o+hb]; r=b''.join(d[k*2448:k*2448+2352] for k in range(fr))
    else:
        eb=(fr+7)//8; cl=2 if hb<65536 else 3
        base=int.from_bytes(f[o+eb:o+eb+cl],'big'); d=f[o+eb+cl:o+eb+cl+base]
        c=comp[t]; stats[c]=stats.get(c,0)+1
        if c==b'cdzl': r=zlib.decompress(d,-15)
        elif c==b'cdlz':
            r=lzma.LZMADecompressor(lzma.FORMAT_RAW,filters=[{'id':lzma.FILTER_LZMA1,'lc':3,'lp':0,'pb':2,'dict_size':1<<26}]).decompress(d,fr*2352)
        else: r=b'\0'*(fr*2352)
    if len(cache)>64: cache.clear()
    cache[i]=r; return r
def sector(l):
    s=hunk(l//fr)[(l%fr)*2352:(l%fr+1)*2352]
    return s[24:2072] if s[15]==2 else s[16:2064]
pvd=sector(16); assert pvd[1:6]==b'CD001',pvd[:8]
ext,=struct.unpack('<I',pvd[158:162]); size,=struct.unpack('<I',pvd[166:170])
def rd(e,s): return b''.join(sector(e+k) for k in range((s+2047)//2048))[:s]
d=rd(ext,size);p=0
while p<len(d):
    L=d[p]
    if not L: p=(p//2048+1)*2048; continue
    e,=struct.unpack('<I',d[p+2:p+6]); s,=struct.unpack('<I',d[p+10:p+14]); nm=d[p+33:p+33+d[p+32]]
    if d[p+32]>1 or nm[0]>1:
        nm=os.path.basename(nm.decode('ascii','replace').split(';')[0]); print(nm,s,'dir' if d[p+25]&2 else '')
        if not d[p+25]&2: open(os.path.join(out,nm),'wb').write(rd(e,s))
    p+=L
nsec=struct.unpack('<I',pvd[80:84])[0]
with open(os.path.join(out,'track1.iso'),'wb') as g:
    for k in range(nsec): g.write(sector(k))
print('setores',nsec,stats)
