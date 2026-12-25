"""Mostra um bloco: SH-2 e ARM lado a lado. Uso: blk.py code.bin prog10.dec pc_hex"""
import sys,struct,capstone
d=open(sys.argv[1],'rb').read();P=open(sys.argv[2],'rb').read();pc=int(sys.argv[3],16)
m,sz,nb,cb,*_=struct.unpack('<8I',d[:32]);o=32+(2<<14)*4;T=[struct.unpack('<3I',d[o+i*12:o+i*12+12]) for i in range(nb)];C=d[o+nb*12:]
i=[t[0] for t in T].index(pc);n=T[i][2]>>16;s=capstone.Cs(capstone.CS_ARCH_SH,capstone.CS_MODE_SH2|capstone.CS_MODE_BIG_ENDIAN);s.skipdata=True
for x in s.disasm(P[pc-0x6000000:pc-0x6000000+n*2+2],pc):print('%x %s %s'%(x.address,x.mnemonic,x.op_str))
a=T[i][1]-cb;e=min(a+400,(T[i+1][1]-cb) if i+1<nb else a+400);r=capstone.Cs(capstone.CS_ARCH_ARM,capstone.CS_MODE_ARM);r.skipdata=True
for x in r.disasm(C[a:e],cb+a):print('   %x %s %s %s'%(x.address,x.bytes[::-1].hex(),x.mnemonic,x.op_str))
