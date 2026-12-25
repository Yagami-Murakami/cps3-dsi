"""Roteiro de uma partida a partir do ligar: roteiro.py saida.txt semente ultimo_quadro. Teclas do DS: ficha, START, escolha e golpes sorteados."""
import sys,random
out,sd,N=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]);R=random.Random(sd);L=[]
A,B,SEL,ST,DI,ES,CI,BA,RR,LL,X,Y=[1<<k for k in range(12)]
for i in range(4):L.append((760+i*30,768+i*30,SEL))
for i in range(4):L.append((920+i*40,926+i*40,ST))
f=1100
for i in range(2+R.randrange(6)):L.append((f,f+5,R.choice([CI,BA,DI,ES])));f+=16 # anda na tela de escolha
while f<N: # confirma escolhas e luta
    k=R.choice([Y,X,LL,B,A,RR]);d=R.choice([DI,DI,ES,0,BA,CI|DI]);t=R.randrange(6,26)
    if R.random()<.25: # meia-lua para a frente + soco
        for z in(BA,BA|DI,DI|k):L.append((f,f+3,z));f+=4
    else:L.append((f,f+t,d));L.append((f+t//2,f+t//2+4,k));f+=t+1
    f+=R.randrange(2,8)
open(out,'w',newline='\n').write(''.join('%d %d %x\n'%x for x in sorted(L)[:4090]));print(len(L))
