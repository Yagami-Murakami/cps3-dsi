"""Extrai so os arquivos de resultado da imagem FAT do cartao. Uso: sdget.py sd.bin destino prefixo..."""
import sys,struct,os,mmap
f=open(sys.argv[1],'rb');d=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ);out=sys.argv[2];pre=tuple(sys.argv[3:])
u=lambda f,o:struct.unpack_from(f,d,o)
b=0 if d[0] in(0xEB,0xE9) else u('<I',0x1BE+8)[0]*512
bps,spc,res,nf,nr=u('<HBHBH',b+11);fs=u('<H',b+22)[0] or u('<I',b+36)[0];f32=nr==0
fat=b+res*bps;root=fat+nf*fs*bps;data=root+nr*32;cs=spc*bps
def chain(c):
    p=[]
    while 2<=c<(0x0FFFFFF8 if f32 else 0xFFF8):
        o=data+(c-2)*cs;p.append(d[o:o+cs]);c=u('<I',fat+c*4)[0]&0x0FFFFFFF if f32 else u('<H',fat+c*2)[0]
    return b''.join(p)
def walk(raw):
    l=''
    for i in range(0,len(raw),32):
        e=raw[i:i+32]
        if not e[0]:break
        if e[0]==0xE5:l='';continue
        if e[11]==15:l=(e[1:11]+e[14:26]+e[28:32]).decode('utf-16le','ignore').split('\0')[0]+l;continue
        n=(l or e[:8].decode('latin1').strip()+'.'+e[8:11].decode('latin1').strip()).lower();l=''
        c=e[26]|e[27]<<8|((e[20]|e[21]<<8)<<16 if f32 else 0)
        if e[11]&16:
            if n[0]!='.':walk(chain(c))
        elif n.startswith(pre):open(os.path.join(out,n),'wb').write(chain(c)[:struct.unpack('<I',e[28:32])[0]])
walk(chain(u('<I',b+44)[0]) if f32 else d[root:data])
