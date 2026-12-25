"""Resumo da lista de sprites/tilemaps de um estado: listdump.py estado.sav"""
import sys,struct,collections
s=open(sys.argv[1],'rb').read();ram,spr,sb=s[:0x80000],s[0x80000:0x100000],s[0x100000:0x180000];o=0x180000;pal=s[o:o+0x40000];o+=0x40000;chr_=s[o:o+0x800000];o+=0x800800;misc=s[o:o+256]
for nm,L in(('sprbuf',sb),):
    S=lambda a:struct.unpack('>I',L[a&0x7fffc:(a&0x7fffc)+4])[0];M=lambda a:struct.unpack('>I',misc[a:a+4])[0]
    print(nm,'scroll',['%08x'%M(i*4) for i in range(8)]);
    for t in range(4):print(' tm%d'%t,['%08x'%M(0x20+t*16+k*4) for k in range(4)])
    print(' regs',['%02x:%08x'%(i,M(i)) for i in range(0x60,0xb0,4)])
    for i in range(0,0x2000,16):
        a,b,c=S(i),S(i+4),S(i+8)
        if a>>31:break
        n=(a>>16)&0x1ff;base=(a&0x7ff0)<<4;tm=0;h=0;t0=set()
        for k in range(n):
            w=[S(base+k*16+4*j) for j in range(3)]
            if (w[2]>>2)&3 and not w[2]&3:tm+=1;t0.add((w[2]>>4)&3);h+=((w[2]>>24)&127)+1
        if tm:
            t=min(t0);mb=((M(0x28+t*16)>>16)&127)*0x1000;ents=collections.Counter(S(mb+4*j)>>17 for j in range(4096));vaz=sum(v for k,v in ents.items() if not any(chr_[k*256:k*256+256]))
            print(' %04x a=%08x b=%08x c=%08x n%d TILEMAP %d faixas=%d altura=%d mapa=%05x tiles=%d vazios=%d/4096 w=%08x %08x %08x'%(i,a,b,c,n,t,tm,h,mb,len(ents),vaz,*w))
        else:print(' %04x a=%08x b=%08x c=%08x n%d'%(i,a,b,c,n))
