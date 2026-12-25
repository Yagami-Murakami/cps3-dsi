"""Decifra BIOS e programa (SIMM1/2) para analise local. Uso: decrypt.py bios cd_dir outdir"""
import sys,numpy as np,os
K1,K2=0xA55432B4,0x0C129981
def rol(v,n): return ((v<<n)|(v>>(16-n)))&0xffff
def rx(v,x):
    r=(v+rol(v,2))&0xffff
    return rol(r,4)^(r&(v^x))
def dec(raw,base):
    w=np.frombuffer(raw,'>u4').astype(np.uint32)
    a=(np.arange(len(w),dtype=np.uint32)*4+np.uint32(base))^np.uint32(K1)
    v=(a&0xffff)^0xffff; v=rx(v,K2&0xffff); v^=(a>>16)^0xffff; v=rx(v,K2>>16); v^=(a&0xffff)^(K2&0xffff)
    return (w^(v|(v<<16))).astype('>u4').tobytes()
if __name__=='__main__':
    b,cd,o=sys.argv[1:]; os.makedirs(o,exist_ok=True)
    d=dec(open(b,'rb').read(),0); open(o+'/bios.dec','wb').write(d); print('bios vetores',d[:16].hex())
    for n,base in(('10',0x6000000),('20',0x6800000)):
        r=open(cd+'/'+n,'rb').read(); d=dec(r,base); open(o+'/prog%s.dec'%n,'wb').write(d); print(n,len(r),d[:32].hex(),d[-32:])
