"""Prepara a pasta do cartao SD a partir dos arquivos do usuario. Uso: make_sd.py dec_dir cd_dir estado.sav|bios destino
Com "bios" o jogo liga do zero, sem estado salvo (cd.bin sai dos dois setores que a BIOS confere no disco)."""
import sys,os,numpy as np
dec,cd,sav,out=sys.argv[1:]; os.makedirs(out,exist_ok=True)
sw=lambda b:np.frombuffer(b,'>u4').astype('<u4').tobytes()
rd=lambda p:open(p,'rb').read()
open(out+'/bios.bin','wb').write(sw(rd(dec+'/bios.dec')))
open(out+'/prog.bin','wb').write(sw(rd(dec+'/prog10.dec')+rd(dec+'/prog20.dec')))
g=out+'/gfx.bin'
if not os.path.exists(g) or os.path.getsize(g)!=1<<26:
    with open(g,'wb') as f:
        for n in('30','31','40','41','50','51','60','61'): f.write(rd(cd+'/'+n))
if sav=='bios':
    iso=open(cd+'/track1.iso','rb');n=os.path.getsize(cd+'/track1.iso')//2048
    with open(out+'/cd.bin','wb') as f:
        f.write(np.array([n,2],'<u4').tobytes())
        for l in(16,24): iso.seek(l*2048);f.write(np.array([l],'<u4').tobytes()+iso.read(2048))
    if os.path.exists(out+'/state.bin'): os.remove(out+'/state.bin')
    print('ok, liga pela BIOS');sys.exit()
s=rd(sav);p=0
def tk(n):
    global p; r=s[p:p+n]; p+=n; return r
ram,spr,_,pal,chr_=tk(1<<19),tk(1<<19),tk(1<<19),tk(1<<18),tk(1<<23)
cram,cdec,misc,ee,ssr,snd,fram,onc=[tk(n) for n in(0x400,0x400,0x100,0x400,0x10000,0x400,0x400,0x200)]
tk(66*2+32)
R=np.frombuffer(tk(64),'<u4'); PC,PR,SR,GBR,VBR,MACH,MACL=np.frombuffer(tk(28),'<u4')
cyc,ic=np.frombuffer(tk(16),'<i8'); irq12,irq10,dst=np.frombuffer(tk(12),'<i4'); td,ts=np.frombuffer(tk(16),'<i8')
fr,cb,fb=np.frombuffer(tk(12),'<i4'); tk(2); dt,=np.frombuffer(tk(4),'<u4')
base=int(fr)*419530
h=np.array([0x33534431,*R,PC,PR,SR,GBR,VBR,MACH,MACL,int(cyc)-base,irq12,irq10,dst,int(td)-base if td>=0 else -1,int(ts)-base if ts>=0 else -1,int(fr),cb,fb,dt],dtype=np.int64).astype('<u4')
with open(out+'/state.bin','wb') as f:
    f.write(h.tobytes().ljust(256,b'\0'))
    f.write(sw(ram)+sw(spr)+np.frombuffer(pal,'>u2').astype('<u2').tobytes()+chr_+sw(cram)+sw(cdec)+misc+ee+ssr+snd+fram+onc)
print('ok quadro',fr,'pc %x'%PC,'cyc',int(cyc)-base,'sobra',len(s)-p)
