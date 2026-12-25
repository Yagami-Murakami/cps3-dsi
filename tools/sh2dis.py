"""Desmonta SH-2 do dump local. Uso: dis.py arquivo base inicio fim (hex)"""
import sys,capstone,struct,re
f,b,s,e=sys.argv[1],*[int(x,16) for x in sys.argv[2:5]]; d=open(f,'rb').read()
md=capstone.Cs(capstone.CS_ARCH_SH,capstone.CS_MODE_SH2|capstone.CS_MODE_BIG_ENDIAN); md.skipdata=True
for i in md.disasm(d[s-b:e-b],s):
    x=''
    m=re.match(r'0x([0-9a-f]+),',i.op_str)
    if m and i.mnemonic in('mov.l','mov.w'):
        a=int(m[1],16)-b
        x=' ; =%x'%(struct.unpack('>I',d[a:a+4])[0] if i.mnemonic=='mov.l' else struct.unpack('>H',d[a:a+2])[0])
    print('%x %s %s%s'%(i.address,i.mnemonic,i.op_str,x))
