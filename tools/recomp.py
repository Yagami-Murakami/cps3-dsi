"""Recompilador antecipado SH-2 -> ARMv5TE. Traduz o programa do proprio usuario; a saida fica so no SD dele.
Uso: recomp.py prog10.dec prog20.dec simbolos.txt saida.bin [--exact-t] perfil_dir...
Garantias: ROM e imutavel (sem invalidacao); codigo fora dela continua no interpretador; eventos so em inicio de bloco."""
import sys,struct,collections,numpy as np
a=[x for x in sys.argv[1:] if x!='--exact-t']; EXACT='--exact-t' in sys.argv
P=open(a[0],'rb').read()+open(a[1],'rb').read()+open(__import__('os').path.dirname(a[0])+'/bios.dec','rb').read()[:0x80000]; SY={l.split()[1]:int(l.split()[0],16) for l in open(a[2]) if len(l.split())==2}; OUT=a[3]
hot=sum(np.fromfile(d+'/hot.bin','<u4')[:0x840000].astype(np.int64) for d in a[4:]); site=np.zeros(0x840000,'u1')
for d in a[4:]: site|=np.fromfile(d+'/site.bin','u1')[:0x840000]
MINH=int(__import__('os').environ.get('MINH','0')) # blocos executados menos vezes que isto ficam no interpretador
ROM=0x06000000; poff=lambda p:p-ROM if p>=ROM else p+0x1000000 # deslocamento em P: programa e depois BIOS
op16=lambda p:P[poff(p)]<<8|P[poff(p)+1]; op32=lambda p:struct.unpack('>I',P[poff(p):poff(p)+4])[0]
inrom=lambda p:ROM+0x400<=p<LIM or 0x400<=p<0x80000
LIM=0x0613be80; SCHED=0x06000860; BSCHED=0xfa4
H={0:3,1:4,2:5,3:6,4:7,14:8,15:12}; RB,BUD,ST=9,10,11
DELTA=(SY['ram']-0x02000000)&0xffffffff
S=dict(SR=64,T=68,PR=72,GBR=76,VBR=80,MACH=84,MACL=88,PC=92,TMP=104)
s8=lambda v:v-256 if v&128 else v
s12=lambda v:v-4096 if v&2048 else v
s32=lambda v:v&0xffffffff
def fields(o): return o>>12,(o>>8)&15,(o>>4)&15,o&15
def isbranch(o):
    k,n,m,l=fields(o)
    if k==8 and n in(9,11): return 'cond'
    if k==8 and n in(13,15): return 'conds'
    if k==10: return 'bra'
    if k==11: return 'bsr'
    if k==0 and l==3 and m in(0,2): return 'bsrf' if m==0 else 'braf'
    if o==0x000b: return 'rts'
    if k==4 and (o&255)==0x0b: return 'jsr'
    if k==4 and (o&255)==0x2b: return 'jmp'
    if o in(0x002b,0x001b) or k==12 and n==3: return 'stop'
def srw(o): return (o>>12)==4 and (o&255) in(0x07,0x0e)
# ---- efeitos: (le, escreve, leT, escreveT)
def eff(o):
    k,n,m,l=fields(o);b=o&255;r=set();w=set();rt=wt=False
    if k==0:
        if l==2: w={n};rt=m==0
        elif l in(4,5,6): r={0,n,m}
        elif l==7: r={n,m}
        elif l==8: wt=m in(0,1)
        elif l==9:
            if m==2: w={n};rt=True
            elif m==1: wt=True
        elif l==10: w={n}
        elif l in(12,13,14): r={0,m};w={n}
        elif l==15: r={n,m};w={n,m}
    elif k==1: r={n,m}
    elif k==2:
        r={n,m}
        if l in(4,5,6,9,10,11,13): w={n}
        if l in(7,8,12): wt=True
    elif k==3:
        r={n,m}
        if l in(4,8,10,11,12,14,15): w={n}
        if l in(4,10,14): rt=True
        if l not in(5,8,12,13): wt=True
    elif k==4:
        r={n}
        if b in(0,1,4,5,0x20,0x21,0x24,0x25,0x10): w={n};wt=True
        if b in(0x24,0x25): rt=True
        if b in(0x11,0x15,0x1b): wt=True
        if b in(8,9,0x18,0x19,0x28,0x29): w={n}
        if b in(2,3,0x12,0x13,0x22,0x23): w={n};rt=b==3
        if b in(6,7,0x16,0x17,0x26,0x27): w={n};wt=b==7
        if b==0x0e: wt=True
        if l==15: r={n,m};w={n,m}
    elif k==5: r={m};w={n}
    elif k==6:
        r={m};w={n}
        if l in(4,5,6): w={n,m}
        if l==10: rt=wt=True
    elif k==7: r=w={n}
    elif k==8:
        if n in(0,1): r={0,m}
        elif n in(4,5): r={m};w={0}
        elif n==8: r={0};wt=True
    elif k in(9,13,14): w={n}
    elif k==12:
        if n<3: r={0}
        elif n in(4,5,6,7): w={0}
        elif n==8: r={0};wt=True
        elif n in(9,10,11): r=w={0}
        else: r={0};wt=n==12
    return r,w,rt,wt
# ---- descoberta de blocos
hit={int(x)*2+ROM if x<0x800000 else (int(x)-0x800000)*2 for x in np.nonzero(hot)[0]}; work=sorted(hit); seen=set(); lead=set(); calls={}
def lit_target(p,n): # literal carregado em Rn ate 8 instrucoes antes
    for q in range(p-2,max(p-18,ROM if p>=ROM else 0),-2):
        o=op16(q)
        if o>>12==13 and (o>>8&15)==n: return op32(((q+4)&~3)+(o&255)*4)
        if isbranch(o) or n in eff(o)[1]: return None
for p in work:
    if p-2 not in hit: lead.add(p)
stack=list(hit)
while stack:
    p=stack.pop()
    while p not in seen and inrom(p) and (p>=ROM or p in hit):
        seen.add(p);o=op16(p);b=isbranch(o);T=[]
        if not b:
            if srw(o): lead.add(p+2)
            p+=2;continue
        if b in('cond','conds'): T=[p+4+s8(o&255)*2,p+(4 if b=='conds' else 2)]
        elif b in('bra','bsr'): T=[p+4+s12(o&0xfff)*2]+([p+4] if b=='bsr' else [])
        elif b in('jsr','jmp'):
            t=lit_target(p,o>>8&15)
            if t and inrom(t) and not t&1: T=[t]
            if b=='jsr': T.append(p+4)
        elif b=='bsrf': T=[p+4]
        for t in T:
            if inrom(t): lead.add(t);stack.append(t)
        break
lead={p for p in lead if p in seen}; lead|={SCHED,BSCHED}&(seen|{SCHED})
XC={(4,0x0b):1,(4,0x2b):1}
def cost(o):
    k,n,m,l=fields(o);c=1
    if k==0 and l in(3,7): c+=1
    if o==0x000b: c+=1
    if k==3 and l in(5,13): c+=1
    if k==4 and (o&255) in(0x0b,0x2b): c+=1
    if l==15 and k in(0,4): c+=2
    if k==8 and n in(9,11,13,15) or k in(10,11): c+=1
    if k==4 and (o&255)==0x1b: c+=3
    if k==12 and n>=12: c+=2
    return c
blocks={}
for p in sorted(lead):
    q=p;ins=[]
    while True:
        o=op16(q);b=isbranch(o)
        if not inrom(q) or b=='stop': break
        ins.append(q)
        if b or srw(o): break
        q+=2
        if q in lead or q not in seen: break
    if ins and (MINH==0 or p in(SCHED,BSCHED) or max(int(hot[poff(x)>>1]) for x in ins)>=MINH):
        c=sum(cost(op16(x)) for x in ins);b=isbranch(op16(ins[-1]))
        if b and b!='cond': c+=cost(op16(ins[-1]+2))
        blocks[p]=(ins,c)
# ---- vida de T (conservadora: viva em saida desconhecida)
def succ(p):
    ins,_=blocks[p];q=ins[-1];o=op16(q);b=isbranch(o)
    if b=='cond': return [q+4+s8(o&255)*2,q+2]
    if b=='conds': return [q+4+s8(o&255)*2,q+4]
    if b=='bra': return [q+4+s12(o&0xfff)*2]
    if b: return [None]
    return [None] if srw(o) else [q+2]
def seq(p):
    ins,_=blocks[p];o=op16(ins[-1]);b=isbranch(o);L=[op16(x) for x in ins]
    if b and b!='cond': L=L[:-1]+[op16(ins[-1]+2)]
    return L,b
use={}
for p in blocks:
    L,b=seq(p);u=None
    if b in('conds','cond'):
        body=L[:-1]
        for o in body:
            _,_,rt,wt=eff(o)
            if rt: u=True;break
            if wt: u=False;break
        if u is None: u=True
    else:
        for o in L:
            _,_,rt,wt=eff(o)
            if rt: u=True;break
            if wt: u=False;break
    use[p]=u
liveT={p:(use[p] is True) for p in blocks};ch=True
while ch:
    ch=False
    for p in blocks:
        if use[p] is None and not liveT[p]:
            if any(t is None or t not in blocks or liveT[t] for t in succ(p)): liveT[p]=True;ch=True
def outT(p): return EXACT or any(t is None or t not in blocks or liveT[t] for t in succ(p))
# ---- montador ARM
EQ,NE,CS,CC,MI,PL,VS,VC,HI,LS,GE,LT,GT,LE,AL=range(15)
code=[];base=SY['codebuf'];fix=[];pool={};ool=[];armof={};bodyof={}
def E(w,c=AL): code.append((c<<28|w)&0xffffffff)
def imm(v):
    v&=0xffffffff
    for r in range(16):
        x=((v<<2*r)|(v>>(32-2*r)))&0xffffffff if r else v
        if x<256: return r<<8|x
AND,EOR,SUB,RSB,ADD,ADC,SBC,RSC,TST,TEQ,CMP,CMN,ORR,MOV,BIC,MVN=range(16)
LSL,LSR,ASR,ROR=range(4)
def dp(op,d,n,m,sh=0,ty=LSL,s=0,c=AL):
    if TST<=op<=CMN: s=1
    E(op<<21|s<<20|n<<16|d<<12|(sh&31)<<7|ty<<5|m,c)
def dpi(op,d,n,v,s=0,c=AL):
    if TST<=op<=CMN: s=1
    i=imm(v);assert i is not None,(op,hex(v));E(1<<25|op<<21|s<<20|n<<16|d<<12|i,c)
def mov(d,m,sh=0,ty=LSL,s=0,c=AL):
    if d!=m or sh or s: dp(MOV,d,0,m,sh,ty,s,c)
def ldst(ld,r,b,off=0,c=AL): E(1<<26|1<<24|(1<<23 if off>=0 else 0)|ld<<20|b<<16|r<<12|abs(off),c)
def lds(n,r): ldst(1,r,ST,n)
def sts(n,r): ldst(0,r,ST,n)
def const(d,v):
    v&=0xffffffff
    if imm(v) is not None: return dpi(MOV,d,0,v)
    if imm(~v) is not None: return dpi(MVN,d,0,~v)
    for r in range(0,32,2):
        x=v&(((255<<r)|(255>>(32-r)))&0xffffffff)
        if imm(x) is not None and imm(v^x) is not None: dpi(MOV,d,0,x);dpi(ORR,d,d,v^x);return
    pool.setdefault(v,[]).append(len(code));E(1<<26|1<<24|1<<23|1<<20|15<<16|d<<12)
def addi(d,n,v):
    v=v if -(1<<31)<=v<(1<<31) else v-(1<<32)
    if v==0: return mov(d,n)
    if v>0: dpi(ADD,d,n,v) if imm(v) is not None else (dpi(ADD,d,n,v&~0xff),dpi(ADD,d,d,v&0xff))
    else: v=-v;dpi(SUB,d,n,v) if imm(v) is not None else (dpi(SUB,d,n,v&~0xff),dpi(SUB,d,d,v&0xff))
def bl(sym,c=AL): fix.append((len(code),SY[sym],None));E(0x0b000000,c)
def bsym(sym,c=AL): fix.append((len(code),SY[sym],None));E(0x0a000000,c)
def bpc(t,c=AL): fix.append((len(code),None,t));E(0x0a000000,c)
def bidx(i,j): code[i]=(code[i]&0xff000000)|((j-i-2)&0xffffff)
def flush():
    for i,f in ool: bidx(i,len(code));f(i)
    ool.clear()
    for v,ix in pool.items():
        for i in ix:
            o=(len(code)-i-2)*4;assert o<4096;code[i]|=o
        code.append(v)
    pool.clear()
lastf=[0]
def spill(): j=len(code);E(0x0a000000);flush();bidx(j,len(code));lastf[0]=len(code)
def rs(n,t):
    if n==15: dpi(SUB,t,12,DELTA);return t
    if n in H: return H[n]
    lds(n*4,t);return t
def rd(n,t=1): return H[n] if n in H and n!=15 else t
def wb(n,r):
    if n==15: dpi(ADD,12,r,DELTA)
    elif n in H: mov(H[n],r)
    else: sts(n*4,r)
def setT(c): dpi(MOV,0,0,0);dpi(MOV,0,0,1,0,c);sts(S['T'],0)
def getC(): lds(S['T'],0);dp(MOV,1,0,0,1,LSR,1) # carry = T
SZ={0:'8',1:'16',2:'32'}
def ldraw(sz,d,b,off): # [b,#off] com sinal
    if sz==2: ldst(1,d,b,off)
    else: v=abs(off);E(1<<24|(1<<23 if off>=0 else 0)|1<<22|1<<20|b<<16|d<<12|(v>>4)<<8|(0xf0 if sz==1 else 0xd0)|(v&15))
def load(sz,d,base,off,pc,K): # d = destino ARM; base = reg SH; preserva so registradores mapeados
    adj=[3,2,0][sz]
    if base==15 and off>=0: return ldraw(sz,d,12,off^adj)
    if base in K:
        A=s32(K[base]+off)
        if A&0xdf000000==0x06000000 and sz!=9:
            q=A&0xffffff;v=[lambda:s8(P[q]),lambda:struct.unpack('>h',P[q:q+2])[0],lambda:struct.unpack('>i',P[q&~3:(q&~3)+4])[0]][sz]();return const(d,v)
        if A&0xfff80000==0x02000000:
            r=rs(base,0);o=(A^adj)-A+off
            dpi(ADD,0,r,DELTA)
            if abs(o)<(4096 if sz==2 else 256): return ldraw(sz,d,0,o)
            addi(0,0,o);return ldraw(sz,d,0,0)
    r=rs(base,0);sm=int(site[poff(pc)>>1])
    if sm&1:
        if off: addi(0,r,off);r=0
        dpi(EOR,0,r,0x02000000);dpi(CMP,0,0,0x80000)
        if adj: dpi(EOR,0,0,adj)
        i=len(code);E(0x0a000000,CS)
        if sz==2: E(3<<25|1<<24|1<<23|1<<20|RB<<16|d<<12|0)
        else: E(1<<24|1<<23|1<<20|RB<<16|d<<12|(0xf0 if sz==1 else 0xd0)|0)
        back=len(code);ool.append((i,lambda _i,d=d,b=back:(bl('m_rd'+SZ[sz]),mov(d,0),E(0x0a000000),bidx(len(code)-1,b))))
    else:
        if off: addi(0,r,off)
        else: mov(0,r)
        bl(('c_rd' if sm==4 else 'g_rd')+SZ[sz]);mov(d,0)
def store(sz,v,base,off,pc,K): # v = registrador ARM (nao r0)
    adj=[3,2,0][sz]
    def straw(b,o):
        if sz==2: ldst(0,v,b,o)
        elif sz==0: E(1<<26|1<<24|1<<22|(1<<23 if o>=0 else 0)|b<<16|v<<12|abs(o))
        else: x=abs(o);E(1<<24|(1<<23 if o>=0 else 0)|1<<22|b<<16|v<<12|(x>>4)<<8|0xb0|(x&15))
    if base==15 and off>=0: return straw(12,off^adj)
    if base in K:
        A=s32(K[base]+off)
        if A&0xfff80000==0x02000000:
            r=rs(base,0);o=(A^adj)-A+off;dpi(ADD,0,r,DELTA)
            if abs(o)>255: addi(0,0,o);o=0
            return straw(0,o)
    r=rs(base,0);sm=int(site[poff(pc)>>1])
    if sm&1:
        if off: addi(0,r,off);r=0
        dpi(EOR,0,r,0x02000000);dpi(CMP,0,0,0x80000)
        if adj: dpi(EOR,0,0,adj)
        i=len(code);E(0x0a000000,CS)
        if sz==1: E(1<<24|1<<23|RB<<16|v<<12|0xb0)
        else: E(3<<25|1<<24|1<<23|(1<<22 if sz==0 else 0)|RB<<16|v<<12)
        back=len(code);ool.append((i,lambda _i,b=back:(mov(1,v),bl('m_wr'+SZ[sz]),E(0x0a000000),bidx(len(code)-1,b))))
    else:
        if off: addi(0,r,off)
        else: mov(0,r)
        mov(1,v);bl('c_wr'+SZ[sz])
def cmpemit(o): # deixa T nas flags; devolve a condicao de T=1
    k,n,m,l=fields(o);b=o&255
    if k==3:
        x=rs(n,0);y=rs(m,1);dp(CMP,0,x,y,s=1);return {0:EQ,2:CS,3:GE,6:HI,7:GT}[l]
    if k==2:
        x=rs(n,0)
        if n==m: dpi(CMP,0,x,0,1)
        else: dp(TST,0,x,rs(m,1),s=1)
        return EQ
    if k==8:
        v=s8(b);x=rs(0,0)
        dpi(CMP,0,x,v,1) if v>=0 else dpi(CMN,0,x,-v,1)
        return EQ
    if k==12: dpi(TST,0,rs(0,0),b,1);return EQ
    dpi(CMP,0,rs(n,0),0,1);return {0x11:GE,0x15:GT,0x10:EQ}[b]
def iscmp(o):
    k,n,m,l=fields(o);b=o&255
    return k==3 and l in(0,2,3,6,7) or k==2 and l==8 or k==8 and n==8 or k==12 and n==8 or k==4 and b in(0x11,0x15)
fb=collections.Counter()
def one(o,pc,K,tl): # tl: T produzido aqui sera lido
    k,n,m,l=fields(o);b=o&255;hw=int(hot[poff(pc)>>1]);newk={}
    r_,w_,_,_=eff(o)
    def done():
        for x in w_: K.pop(x,None)
        K.update(newk)
    if o==9: return
    if iscmp(o):
        if tl: setT(cmpemit(o))
        return
    if k==14: const(rd(n),s8(b)) if n in H and n!=15 else (const(1,s8(b)),wb(n,1));newk={n:s32(s8(b))};return done()
    if k in(9,13):
        v=struct.unpack('>h',P[poff(pc)+4+b*2:poff(pc)+6+b*2])[0] if k==9 else op32(((pc+4)&~3)+b*4)
        d=rd(n);const(d,v)
        if d==1: wb(n,1)
        newk={n:s32(v)};return done()
    if k==12 and n==7: v=((pc+4)&~3)+b*4;const(H[0],v);newk={0:v};return done()
    if k==7:
        if n==15: addi(12,12,s8(b))
        else:
            d=rd(n);addi(d,rs(n,1),s8(b))
            if d==1: wb(n,1)
        if n in K: newk={n:s32(K[n]+s8(b))}
        return done()
    if k==6 and l==3:
        if m==15 and n==15: return
        if n==15: dpi(ADD,12,rs(m,1),DELTA)
        elif n in H: r=rs(m,H[n]);mov(H[n],r)
        else: sts(n*4,rs(m,1))
        if m in K: newk={n:K[m]}
        return done()
    # leituras
    if k==5: d=rd(n);load(2,d,m,l*4,pc,K);d==1 and wb(n,1);return done()
    if k==6 and l in(0,1,2): d=rd(n);load(l,d,m,0,pc,K);d==1 and wb(n,1);return done()
    if k==6 and l in(4,5,6):
        sz=l-4
        if m==15 and sz==2 and n!=15:
            d=rd(n);E(1<<26|1<<23|1<<20|12<<16|d<<12|4);d==1 and wb(n,1);return done() # ldr d,[sp],#4
        if m!=15:
            d=rd(n);load(sz,d,m,0,pc,K);d==1 and wb(n,1)
            if n!=m:
                r=rs(m,0);r2=rd(m,0);dpi(ADD,r2,r,1<<sz);r2==0 and wb(m,0)
                if m in K: newk={m:s32(K[m]+(1<<sz))}
            return done()
    if k==8 and n in(4,5): load(n-4,H[0],m,l<<(n-4),pc,K);return done()
    if k==0 and l in(12,13,14) or k==0 and l in(4,5,6): # indexado por R0
        sz=l&3;isl=l>=12;br=m if isl else n
        if br==15 or br in K and 0 in K and False: x=rs(br,0);dp(ADD,0,H[0],x)
        else: dp(ADD,0,H[0],rs(br,0))
        sts(S['TMP'],0) if False else None
        sm=int(site[poff(pc)>>1]);adj=[3,2,0][sz]
        if isl: d=rd(n)
        else: d=rs(m,1)
        if sm&1:
            dpi(EOR,0,0,0x02000000);dpi(CMP,0,0,0x80000)
            if adj: dpi(EOR,0,0,adj)
            i=len(code);E(0x0a000000,CS)
            if isl: E((3<<25 if sz==2 else 0)|1<<24|1<<23|1<<20|RB<<16|d<<12|[0xd0,0xf0,0][sz])
            else: E((3<<25 if sz!=1 else 0)|1<<24|1<<23|(1<<22 if sz==0 else 0)|RB<<16|d<<12|(0xb0 if sz==1 else 0))
            back=len(code)
            if isl: ool.append((i,lambda _i:(bl('m_rd'+SZ[sz]),mov(d,0),E(0x0a000000),bidx(len(code)-1,back))))
            else: ool.append((i,lambda _i:(mov(1,d),bl('m_wr'+SZ[sz]),E(0x0a000000),bidx(len(code)-1,back))))
        elif isl: bl(('c_rd' if sm==4 else 'g_rd')+SZ[sz]);mov(d,0)
        else: mov(1,d);bl('c_wr'+SZ[sz])
        if isl and d==1: wb(n,1)
        return done()
    # escritas
    if k==1: store(2,rs(m,1),n,l*4,pc,K);return done()
    if k==2 and l<3: store(l,rs(m,1),n,0,pc,K);return done()
    if k==8 and n in(0,1): store(n,H[0],m,l<<n,pc,K);return done()
    if k==2 and l in(4,5,6):
        sz=l-4
        if n==15 and sz==2: E(1<<26|1<<24|1<<21|12<<16|rs(m,1)<<12|4);return done() # str v,[sp,#-4]!
        if n!=15:
            v=rs(m,1)
            if n==m: mov(1,v);v=1
            d=rd(n,0);dpi(SUB,d,rs(n,0),1<<sz);d==0 and wb(n,0)
            nk=s32(K[n]-(1<<sz)) if n in K else None;K.pop(n,None)
            if nk is not None: K[n]=nk
            store(sz,v,n,0,pc,K);return
    # ALU
    if k==2 and l in(9,10,11): d=rd(n);dp({9:AND,10:EOR,11:ORR}[l],d,rs(n,0),rs(m,1));d==1 and wb(n,1);return done()
    if k==3 and l in(8,12):
        if n==15: dp(ADD if l==12 else SUB,12,12,rs(m,1));return done()
        d=rd(n);dp(ADD if l==12 else SUB,d,rs(n,0),rs(m,1));d==1 and wb(n,1)
        return done()
    if k==12 and n in(9,10,11): dpi({9:AND,10:EOR,11:ORR}[n],3,3,b);return done()
    if k==6 and l in(7,9,11,12,13,14,15) and n!=15:
        x=rs(m,1);d=rd(n)
        if l==7: dp(MVN,d,0,x)
        elif l==9: mov(d,x,16,ROR)
        elif l==11: dpi(RSB,d,x,0)
        elif l==12: dpi(AND,d,x,255)
        else:
            s,t={13:(16,LSR),14:(24,ASR),15:(16,ASR)}[l];mov(d,x,s,LSL);mov(d,d,s,t)
        d==1 and wb(n,1);return done()
    if k==6 and l==8 and n!=15:
        x=rs(m,1);d=rd(n);mov(0,x,16,LSR);dpi(AND,2,x,255);mov(14,x,16,LSL);mov(14,14,24,LSR);dp(ORR,2,14,2,8);dp(ORR,d,2,0,16);d==1 and wb(n,1);return done()
    if k==2 and l==13 and n!=15: d=rd(n);x=rs(n,0);y=rs(m,1);mov(2,x,16,LSR);dp(ORR,d,2,y,16);d==1 and wb(n,1);return done()
    if k==4 and b in(8,0x18,0x28,9,0x19,0x29) and n!=15:
        s,t={8:(2,LSL),0x18:(8,LSL),0x28:(16,LSL),9:(2,LSR),0x19:(8,LSR),0x29:(16,LSR)}[b];d=rd(n);mov(d,rs(n,1),s,t);d==1 and wb(n,1)
        if n in K: newk={n:s32(K[n]<<s) if t==LSL else K[n]>>s}
        return done()
    if k==4 and b in(0,1,0x20,0x21,4,5,0x24,0x25,0x10) and n!=15:
        d=rd(n)
        if b in(0x24,0x25): getC()
        x=rs(n,1)
        if b in(0,0x20): mov(d,x,1,LSL,1);c=CS
        elif b==1: mov(d,x,1,LSR,1);c=CS
        elif b==0x21: mov(d,x,1,ASR,1);c=CS
        elif b==4: mov(d,x,31,ROR);dpi(TST,0,d,1,1);c=NE
        elif b==5: mov(d,x,1,ROR,1);c=CS
        elif b==0x24: dp(ADC,d,x,x,s=1);c=CS
        elif b==0x25: dp(MOV,d,0,x,0,ROR,1);c=CS # rrx
        else: dpi(SUB,d,x,1,1);c=EQ
        d==1 and wb(n,1)
        if tl: setT(c)
        return done()
    if k==3 and l in(10,14) and n!=15:
        lds(S['T'],0)
        if l==14: dp(MOV,2,0,0,1,LSR,1)
        else: dpi(RSB,2,0,0,1)
        d=rd(n);dp(ADC if l==14 else SBC,d,rs(n,0),rs(m,1),s=1);d==1 and wb(n,1)
        if tl: setT(CS if l==14 else CC)
        return done()
    if k==6 and l==10 and n!=15:
        lds(S['T'],0);dpi(RSB,2,0,0,1);d=rd(n);dpi(RSC,d,rs(m,1),0,1);d==1 and wb(n,1)
        if tl: setT(CC)
        return done()
    if k==3 and l==4 and n!=15: mov(0,rs(n,0));mov(1,rs(m,1));bl('h_div1');wb(n,0);return done()
    if k==2 and l==7: # div0s
        x=rs(n,0);y=rs(m,1);lds(S['SR'],2);dpi(BIC,2,2,0x300);mov(14,x,31,LSR);dp(ORR,2,2,14,8);mov(0,y,31,LSR);dp(ORR,2,2,0,9);sts(S['SR'],2);dp(EOR,0,0,14);sts(S['T'],0);return
    if k==0 and l==7 or k==2 and l in(14,15) or k==3 and l in(5,13):
        x=rs(n,0);y=rs(m,1)
        if k==0: E(2<<16|y<<8|0x90|x)
        elif l==15: E(0x01600080|2<<16|y<<8|x)
        elif l==14: mov(0,x,16);mov(0,0,16,LSR);mov(1,y,16);mov(1,1,16,LSR);E(2<<16|1<<8|0x90|0)
        else: E((0x00c00090 if l==13 else 0x00800090)|14<<16|2<<12|y<<8|x);sts(S['MACH'],14)
        sts(S['MACL'],2);return
    if k==0 and l==9 and m==2: d=rd(n);lds(S['T'],d);d==1 and wb(n,1);return done()
    if k==0 and l==9 and m==1: lds(S['SR'],0);dpi(BIC,0,0,0x300);sts(S['SR'],0);dpi(MOV,0,0,0);sts(S['T'],0);return
    if k==0 and l==8: 
        if m==2: dpi(MOV,0,0,0);sts(S['MACH'],0);sts(S['MACL'],0)
        else: dpi(MOV,0,0,m);sts(S['T'],0)
        return
    if k==0 and l==10 and m<3: d=rd(n);lds([S['MACH'],S['MACL'],S['PR']][m],d);(d==1) and wb(n,1);return done()
    if k==0 and l==2 and m<3:
        d=rd(n)
        if m==0: lds(S['SR'],0);lds(S['T'],2);dp(ORR,d,0,2)
        else: lds(S['GBR'] if m==1 else S['VBR'],d)
        d==1 and wb(n,1);return done()
    SRG={0x0a:'MACH',0x1a:'MACL',0x2a:'PR',0x1e:'GBR',0x2e:'VBR'};SPL={2:'MACH',0x12:'MACL',0x22:'PR',0x13:'GBR',0x23:'VBR'};LPL={6:'MACH',0x16:'MACL',0x26:'PR',0x17:'GBR',0x27:'VBR'}
    if k==4 and b in SRG: sts(S[SRG[b]],rs(n,1));return
    if k==4 and b in SPL and n==15: lds(S[SPL[b]],1);E(1<<26|1<<24|1<<21|12<<16|1<<12|4);return done()
    if k==4 and b in LPL and n==15: E(1<<26|1<<23|1<<20|12<<16|1<<12|4);sts(S[LPL[b]],1);return done()
    if srw(o):
        if b==0x0e: mov(1,rs(n,1))
        else:
            load(2,1,n,0,pc,K)
            if n==15: dpi(ADD,12,12,4)
            else: r=rs(n,0);dpi(ADD,rd(n,0),r,4);n in H or wb(n,0)
        dpi(AND,0,1,1);sts(S['T'],0);const(2,0x3f2);dp(AND,0,1,2);sts(S['SR'],0);return done()
    fb[(k,l if k not in(8,12) else n,b if k==4 else 0)]+=hw
    const(0,o);const(1,pc);bl('h_exec');done()
# lacos de copia com versao nativa: so valem se as instrucoes forem exatamente as esperadas (soma SHA-256)
IDM={0x60d5440:(0,'70c574eb00f51d1a6a58b9f2'),
 0x60dbb48:(1,'cae5ccc1bed0b494c71bd13f'),
 0x60d541a:(2,'9485486d8aa40e5228f9b53c'),
 0x60b9c3e:(3,'1948df718c6b003138809e55'),
 0x6087712:(4,'eeb535be3aa6c0aa7db59d01'),
 0x6087796:(5,'a0b858d95e55b1850f51aad6'),
 0x6138b12:(6,'000b67d5d3f23cedcc21a8e3'),
 0x6091530:(7,'06eb06e8f3ced39411a74596')}
idh=lambda L:__import__("hashlib").sha256(repr(tuple(L)).encode()).hexdigest()[:24]
nidm=[]
def emit(p,nxt):
    ins,c=blocks[p];armof[p]=len(code)
    if p==SCHED: lds(11*4,0);dpi(CMP,0,0,0,1);E(0x0a000001,NE);bl('x_exit');code.append(p)
    if p==BSCHED: bl('x_exit');code.append(p)
    bodyof[p]=len(code);dpi(SUB,BUD,BUD,c,1);bl('x_starve',MI);K={}
    L=[op16(q) for q in ins];b=isbranch(L[-1])
    if p in IDM and idh(L)==IDM[p][1]: const(0,IDM[p][0]);const(1,c);bl('h_idm');nidm.append(p)
    live=outT(p);body=list(zip(ins,L));fused=None
    if b: body=body[:-1]
    q=ins[-1];o=L[-1];slot=(q+2,op16(q+2)) if b and b!='cond' else None
    if b in('cond','conds'):
        for i in range(len(body)-1,-1,-1):
            x=body[i][1];r,w,rt,wt=eff(x)
            if wt:
                dt=x>>12==4 and x&255==0x10
                if iscmp(x) or dt:
                    rr=r if not(x>>12 in(8,12)) else {0}
                    after=[y for _,y in body[i+1:]]+([slot[1]] if slot else [])
                    if not any((eff(y)[1]&rr) or eff(y)[2] or eff(y)[3] for y in after): fused=i
                break
            if rt: break
    # T lido depois dentro do bloco?
    def need(i):
        if i==fused: return False
        for _,y in body[i+1:]+([slot] if slot and b!='conds' else []):
            e=eff(y)
            if e[2]: return True
            if e[3]: return False
            if y>>12==0 and y&15==15 or y>>12==4 and y&15==15: return True
        return True if b in('cond','conds') else live
    for i,(pc,x) in enumerate(body):
        if len(code)-lastf[0]>650: spill()
        one(x,pc,K,need(i))
    def go(t,cc=AL):
        if t in blocks: bpc(t,cc)
        elif cc==AL: bl('x_exit');code.append(t)
        else: i=len(code);E(0x0a000000,cc);ool.append((i,lambda _i:(bl('x_exit'),code.append(t))))
    if not b:
        if srw(o): bl('x_exit');code.append(q+2);return True
        t=q+2
        if t==nxt: return False
        go(t);return True
    if b in('cond','conds'):
        t=q+4+s8(o&255)*2;f=q+(4 if slot else 2);tt=(o>>8&15) in(9,13)
        if fused is not None:
            if slot: one(slot[1],slot[0],K,False)
            cc=cmpemit(body[fused][1])
            if live: setT(cc)
        else:
            if slot:
                if eff(slot[1])[3]: lds(S['T'],0);sts(S['TMP'],0);one(slot[1],slot[0],K,live);lds(S['TMP'],0)
                else: one(slot[1],slot[0],K,False);lds(S['T'],0)
            else: lds(S['T'],0)
            dpi(CMP,0,0,0,1);cc=NE
        go(t,cc if tt else cc^1)
        if f==nxt: return False
        go(f);return True
    if b in('bra','bsr'):
        if b=='bsr': const(1,q+4);sts(S['PR'],1)
        one(slot[1],slot[0],K,live)
        t=q+4+s12(o&0xfff)*2
        if srw(slot[1]): bl('x_exit');code.append(t)
        else: go(t)
        return True
    n=o>>8&15;ct=None
    if b=='rts': src='PR'
    else:
        if b in('jsr','bsrf'): const(1,q+4);sts(S['PR'],1)
        if b in('jsr','jmp') and n in K and inrom(K[n]): ct=K[n]
        src=n
    save=ct is None and (b in('braf','bsrf') or (src=='PR' and slot[1]>>12==4 and slot[1]&255 in(0x26,0x2a)) or (src!='PR' and src in eff(slot[1])[1]) or (slot[1]>>12==0 and slot[1]&15==15))
    if save:
        if src=='PR': lds(S['PR'],0)
        elif b in('braf','bsrf'): const(1,q+4);dp(ADD,0,rs(n,0),1)
        else: mov(0,rs(n,0))
        sts(S['TMP'],0)
    one(slot[1],slot[0],K,live)
    if ct is not None and not srw(slot[1]): go(ct);return True
    if ct is not None: const(0,ct)
    elif save: lds(S['TMP'],0)
    elif src=='PR': lds(S['PR'],0)
    else: mov(0,rs(n,0))
    bsym('x_exitr' if srw(slot[1]) else 'x_ind');return True
order=sorted(blocks)
# Memorias rapidas do DSi: os blocos mais executados vao para a ITCM (sem falta de cache) e os quentes para a NWRAM do ARM9 (0x03700000, 128 KB); o resto fica na RAM principal.
# FAST=0 gera tudo na RAM principal (aparelho/carregador sem acesso a NWRAM).
FAST=__import__('os').environ.get('FAST','1')=='1'
ITB=(SY['__itcm_end']+31)&~31;ITN=0x01ff8000-ITB;NWB=0x03700000;NWN=128*1024
rank=np.zeros(0x840000)
for d in a[4:]:
    if d.rstrip('/').endswith('bt'): continue # so a carga da BIOS
    x=np.fromfile(d+'/hot.bin','<u4')[:0x840000].astype(float);rank+=x/max(x.sum(),1)
def gen(segs):
    code.clear();fix.clear();pool.clear();ool.clear();armof.clear();bodyof.clear();fb.clear();nidm.clear();lastf[0]=0;ends=[]
    for sg in segs:
        for i,p in enumerate(sg):
            nxt=sg[i+1] if i+1<len(sg) else None
            end=emit(p,nxt)
            if (end and (len(code)-lastf[0])>250) or i+1==len(sg): flush();lastf[0]=len(code)
            elif len(code)-lastf[0]>650: spill()
        ends.append(len(code))
    return ends
segs=[[],[],order];ends=gen(segs)
if FAST:
    L=sorted(order,key=lambda p:armof[p]);sz={p:((armof[L[i+1]] if i+1<len(L) else len(code))-armof[p])*4 for i,p in enumerate(L)}
    by=sorted((p for p in order if rank[poff(p)>>1]>0),key=lambda p:-rank[poff(p)>>1]);ki=kn=.97
    while True:
        it=set();nw=set();u=0
        for p in by:
            if u+sz[p]+12<=ITN*ki: it.add(p);u+=sz[p]+12
            elif u>ITN*ki-160: break
        u=0
        for p in by:
            if p in it: continue
            if u+sz[p]+4>NWN*kn: break
            nw.add(p);u+=sz[p]+4
        segs=[[p for p in order if p in it],[p for p in order if p in nw],[p for p in order if p not in it and p not in nw]];ends=gen(segs)
        a0=ends[0]*4>ITN;a1=(ends[1]-ends[0])*4>NWN
        if not a0 and not a1: break
        if a0: ki-=.02
        if a1: kn-=.02
def A(i): return ITB+i*4 if i<ends[0] else NWB+(i-ends[0])*4 if i<ends[1] else base+(i-ends[1])*4
for i,ab,t in fix:
    d=ab if ab is not None else A(armof[t]);o=(d-A(i)-8)>>2;assert -(1<<23)<=o<(1<<23);code[i]=(code[i]&0xff000000)|(o&0xffffff)
# tabela de saltos indiretos: alvos quentes primeiro
HB=14;tab=[(0,0)]*(1<<HB);miss=tot=0
ind={p for p in blocks if p not in(SCHED,BSCHED)}
for p in sorted(ind,key=lambda p:(p<ROM,-int(hot[poff(p)>>1]))):
    prev=isbranch(op16(p-4));isret=prev in('jsr','bsr','bsrf') 
    i=(p>>1)&((1<<HB)-1);w=int(hot[poff(p)>>1]) if isret else 0
    tot+=w
    if tab[i][0]==0: tab[i]=(p,A(armof[p]))
    else: miss+=w
w=struct.pack('<%dI'%len(code),*code)
with open(OUT,'wb') as f:
    f.write(struct.pack('<8I',0x4d4f4353,len(w)-ends[1]*4,len(order),SY['codebuf'],SY['st'],SY['ram'],SY['x_ind'],1<<HB))
    f.write(struct.pack('<4I',ITB,ends[0]*4,NWB,(ends[1]-ends[0])*4))
    f.write(b''.join(struct.pack('<2I',*t) for t in tab))
    f.write(b''.join(struct.pack('<3I',p,A(bodyof[p]),blocks[p][1]|len(blocks[p][0])<<16) for p in order))
    bo=sorted(range(len(order)),key=lambda i:A(bodyof[order[i]]));f.write(struct.pack('<%dH'%(len(bo)+len(bo)%2),*bo,*([0]*(len(bo)%2)))); f.write(w)
ni=sum(len(b[0]) for b in blocks.values());hh=lambda p:int(hot[poff(p)>>1])
print('blocos',len(order),'instr SH-2',ni,'codigo ARM',len(w)//1024,'KB','| por instr %.2f'%(len(code)/ni),'| executadas sem bloco:',sum(1 for p in hit if p not in seen))
print('lacos nativos:',[hex(p) for p in nidm],[(hex(p),['%04x'%op16(q) for q in blocks[p][0]],blocks[p][1]) for p in IDM if p not in nidm]);print('retornos fora da tabela: %.2f%%'%(100*miss/max(tot,1)),'| via interpretador: %.2f%%'%(100*sum(fb.values())/hot.sum()),fb.most_common(6))
q=[sum(rank[poff(p)>>1] for p in g) for g in segs];print('execucoes: ITCM %d B %.1f%% | NWRAM %d KB %.1f%% | RAM %.2f%%'%(ends[0]*4,100*q[0]/sum(q),(ends[1]-ends[0])//256,100*q[1]/sum(q),100*q[2]/sum(q)))
