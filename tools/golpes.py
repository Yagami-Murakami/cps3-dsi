# Resume a conferencia dos golpes: EX/super tem de gastar barra; golpe normal tem de mostrar animacao que nenhum soco/chute comum nem outro golpe usa.
import glob,re
ok=bad=0;miss=0
for c in range(1,21):
    if c==15: continue
    own={}
    for s in range(3):
        L=open('build/mv/%d-%d.txt'%(c,s)).read().splitlines()
        if not L: print('SEM RESULTADO',c,s);bad+=1
        for l in L:
            m=re.match(r'(\S+)\s+SA(\d) (.{13}) (normal|EX|super) (\S+) novas ?(.*)',l)
            if not m: print('??',l);bad+=1;continue
            f,sa,n,k,r,nv=m.groups();n=n.strip();nv=[] if 'NENHUMA' in nv else nv.split()
            if k!='normal':
                if r=='OK': ok+=1
                else: bad+=1;print('FALHOU',l)
            else:
                own[n]=(set(nv),l)
    for n,(v,l) in own.items():
        o=set().union(*[w for m2,(w,_) in own.items() if m2!=n]) if len(own)>1 else set()
        if v and v-o: ok+=1
        else: bad+=1;print('DUVIDA',l,'| proprias',sorted(v-o))
print('confirmados',ok,'pendentes',bad)
