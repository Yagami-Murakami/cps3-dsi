"""Compara dois WAV: alinha por correlacao e mede envelope e espectro. sndcmp.py a.wav b.wav"""
import sys,wave,numpy as np
def rd(p):w=wave.open(p);return np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2).astype(float),w.getframerate()
a,r=rd(sys.argv[1]);b,_=rd(sys.argv[2]);n=min(len(a),len(b));a=a[:n];b=b[:n]
def env(x,h=256):m=len(x)//h;return np.sqrt((x[:m*h].reshape(m,h)**2).mean(1))
def spec(x,w=2048,h=512):f=np.stack([x[i:i+w]*np.hanning(w) for i in range(0,len(x)-w,h)]);return np.log1p(np.abs(np.fft.rfft(f))[:,2:600]/200)
for c,nm in((0,'esq'),(1,'dir')):
    x,y=a[:,c],b[:,c];N=1<<(n*2-1).bit_length();cc=np.fft.irfft(np.conj(np.fft.rfft(x,N))*np.fft.rfft(y,N),N);M=r//10;cc=np.r_[cc[-M:],cc[:M]];L=int(np.argmax(cc))-M
    y=np.roll(y,-L)[:n-abs(L)];x=x[:n-abs(L)]
    print('%s rms %.0f / %.0f pico %d / %d | atraso %.1f ms | corr onda %.3f envelope %.3f espectro %.3f'%(nm,x.std(),y.std(),abs(x).max(),abs(y).max(),1000*L/r,np.corrcoef(x,y)[0,1],np.corrcoef(env(x),env(y))[0,1],np.corrcoef(spec(x).ravel(),spec(y).ravel())[0,1]))

if len(sys.argv)>3: # janelas de 1 s, cada uma com seu alinhamento (ate 350 ms)
    x,y=a[:,0],b[:,0];R=[];pad=r*35//100
    for i in range(pad,n-r-pad,r//2):
        p=x[i:i+r];q=y[i-pad:i+r+pad];ex=np.convolve(p**2,np.ones(256)/256,'same')**.5;best=(-2,0)
        ey=np.convolve(q**2,np.ones(256)/256,'same')**.5
        for L in range(0,2*pad,32):
            c=np.corrcoef(ex[::16],ey[L:L+r][::16])[0,1]
            if c>best[0]:best=(c,L)
        L=best[1];z=q[L:L+r];R.append((best[0],np.corrcoef(spec(p).ravel(),spec(z).ravel())[0,1],1000*(L-pad)/r))
    R=np.array(R);print('janelas %d | envelope mediana %.3f pior %.3f | espectro mediana %.3f pior %.3f | atraso %s ms'%(len(R),np.median(R[:,0]),R[:,0].min(),np.median(R[:,1]),R[:,1].min(),' '.join('%.0f'%v for v in R[:,2])))
