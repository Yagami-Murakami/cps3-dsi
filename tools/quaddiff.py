"""Que bloco o console desenhou em cada quadrado errado: quaddiff.py quadro"""
import numpy as np,sys
f=int(sys.argv[1]);L=lambda p:np.fromfile(p,'<u2').reshape(192,256)&0x7fff
H=L('data_local/hw2/t_cap%05d.bin'%f).astype(int);E=L('build/ref_teste/cap%05d.bin'%f).astype(int)
q=np.fromfile('build/dmp/dq%05d.bin'%f,np.dtype([('x0','<i2'),('y0','<i2'),('x1','<i2'),('y1','<i2'),('t','<u2'),('p','<u2'),('fl','<u2'),('z','<u2')]))
V=np.fromfile('build/dmp/dv%05d.bin'%f,'u1').astype(int).reshape(-1,16,16);P=np.fromfile('build/dmp/dp%05d.bin'%f,'<u2').astype(int)&0x7fff
def rast(k,t):
    r={n:int(q[k][n]) for n in q.dtype.names};X0,X1=r['x0']*256/384,r['x1']*256/384;Y0,Y1=r['y0']*192/224,r['y1']*192/224
    xs=np.arange(max(0,int(np.ceil(X0-.5))),min(256,int(np.ceil(X1-.5))));ys=np.arange(max(0,int(np.ceil(Y0-.5))),min(192,int(np.ceil(Y1-.5))))
    if not len(xs) or not len(ys):return None
    u=np.clip(((xs-X0)*16/(X1-X0)).astype(int),0,15);v=np.clip(((ys-Y0)*16/(Y1-Y0)).astype(int),0,15)
    if r['fl']&1:u=15-u
    if r['fl']&2:v=15-v
    T=V[t][np.ix_(v,u)];return ys,xs,T,P[(int(r['p'])*8+T)%len(P)]
own=np.full((192,256),-1);C=np.zeros((192,256),int)
for k in np.argsort(q['z'],kind='stable'):
    R=rast(k,q['t'][k])
    if R is None:continue
    ys,xs,T,c=R;m=T>0;ix=np.ix_(ys,xs)
    a=own[ix];a[m]=k;own[ix]=a;b=C[ix];b[m]=c[m];C[ix]=b
print('quadros',f,'quads',len(q),'modelo x emulador',(C==E).mean(),'console dif',(H!=E).mean())
if __name__=='__main__':
    bad={}
    for k in range(len(q)):
        m=own==k
        if m.sum()<24:continue
        e=(H[m]!=E[m]).mean()
        if e>.3:bad[k]=e
    print('quadrados errados',len(bad))
    for k in list(bad)[:40]:
        R=rast(k,q['t'][k]);ys,xs,_,_=R;vis=own[np.ix_(ys,xs)]==k;best=[]
        for t in range(len(V)):
            _,_,T,c=rast(k,t);w=vis&(T>0)
            s=(np.where(T>0,c,-1)==H[np.ix_(ys,xs)])[vis].mean();best.append((s,t))
        best.sort(reverse=True);r=q[k];print(k,'slot',r['t'],'z',r['z'],'xy',r['x0'],r['y0'],'pal',r['p'],'fl',r['fl'],'-> parece',[(t,round(s,2)) for s,t in best[:3]],'| viz',q['t'][k-1],q['t'][k+1] if k+1<len(q) else '')
