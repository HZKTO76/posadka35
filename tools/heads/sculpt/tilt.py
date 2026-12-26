# естественная посадка головы и лепка: наклон вперёд вокруг верхнего позвонка (подгонка была запрокинута на 6°), край челюсти, подчелюстная ямка, скулы, веки
import sys,numpy as np,scipy.sparse as sp,scipy.sparse.linalg as sl
M=np.load('/home/claude/hp/mesh.npz');u=M['u'];n=len(u);Q=M['Q'];PV=np.array([0,7.62,.34]);ss=lambda a,b,x:(lambda k:k*k*(3-2*k))(np.clip((x-a)/(b-a),0,1))
e=np.unique(np.sort(np.stack([Q,np.roll(Q,-1,1)],2).reshape(-1,2),1),axis=0);Ad=sp.coo_matrix((np.ones(len(e)*2),(np.r_[e[:,0],e[:,1]],np.r_[e[:,1],e[:,0]])),shape=(n,n)).tocsr();dg=np.asarray(Ad.sum(1)).ravel();Lp=sp.diags((dg>0).astype(float))-sp.diags(1/np.maximum(dg,1))@Ad
def Rx(t):c,s=np.cos(t),np.sin(t);return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def weight(V): # 1 у головы, 0 у основания шеи, между ними плавно по сетке
    y,z=V[:,1],V[:,2];one=(y>7.62)|((z>1.02)&(y>7.02))|((z>.55)&(y>7.34));zero=y<6.62;fx=one|zero;b=one.astype(float);fr=np.where(~fx&(dg>0))[0];w=b.copy()
    B=(Lp.T@Lp)[fr];w[fr]=sl.spsolve(B[:,fr].tocsc()+1e-9*sp.eye(len(fr)),-(B@b));return np.clip(w,0,1)
def rot(V,w,t): # поворот каждой точки на свою долю угла
    a=w*t;d=V-PV;o=d.copy();o[:,1]=d[:,1]*np.cos(a)-d[:,2]*np.sin(a);o[:,2]=d[:,1]*np.sin(a)+d[:,2]*np.cos(a);return o+PV
def nrm(V):
    t=np.concatenate([Q[:,[0,1,2]],Q[:,[0,2,3]]]);f=np.cross(V[t[:,1]]-V[t[:,0]],V[t[:,2]]-V[t[:,0]]);N=np.zeros_like(V);[np.add.at(N,t[:,i],f) for i in range(3)];return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
def smooth(X,l,mask=None):
    A=sp.eye(n)+l*Lp;lu=sl.splu(A.tocsc());return np.stack([lu.solve(X[:,k]) for k in range(3)],1)
KC,KV,HO,SU=1.3,.35,.040,.030
def sculpt(V,k=1.): # лепка в естественной посадке; 0.01 = 1 мм
    x,y,z=V.T;ax=np.abs(x);N=nrm(V);inn=np.isin(u,np.load('/tmp/bk/like_1225/hero4.ct.npz')['inn'])
    g=lambda c,r:np.exp(-(((ax-c[0])/r[0])**2+((y-c[1])/r[1])**2+((z-c[2])/r[2])**2))
    face=ss(6.72,6.92,y)*ss(8.0,7.72,y)*ss(.05,.35,z);mouth=1-g((.0,7.38,1.62),(.36,.17,.45))*1.;nose=1-g((0,7.75,1.7),(.24,.22,.4));ear=1-ss(.735,.765,ax)*ss(.95,.8,z)*ss(7.35,7.45,y)
    mk=np.clip(face*mouth*nose*ear,0,1);H=V-smooth(V,9.);d=H*(mk*.85)[:,None] # резче край челюсти и перегибы
    hol=g((.60,7.45,1.0),(.18,.20,.32));sub=g((0,6.96,1.02),(.42,.16,.26))*ss(.1,-.4,N[:,1]);zyg=g((.63,7.80,1.02),(.13,.10,.22));gon=g((.66,7.30,.62),(.10,.12,.18))
    h=(H*N).sum(1)*mk;h=np.where(h<0,h*KC,h*KV*ss(.30,.05,ax)) # вогнутое глубже, выпуклое на месте, только подбородок чуть чётче
    hn=h-hol*mk*HO+zyg*.004;d=N*hn[:,None];d[:,1]+=sub*SU
    from scipy.spatial import cKDTree as KT
    o=np.where(~inn&(dg>0))[0];kd,ki=KT(V[o]).query(V[inn],k=5);q=1/(kd+.004)**2;d[inn]=(d[o][ki]*q[...,None]).sum(1)/q.sum(1)[:,None]
    m=np.linalg.norm(d,axis=1);d=smooth(d,.6);print('лепка мм: макс %.1f'%(m.max()*104.7/1));return V+d*k
if __name__=='__main__':
    Z=np.load('s6.npz');V=Z['V'].astype(float);w=weight(V);t=np.radians(float(sys.argv[1]));W=rot(V,w,t);W=sculpt(W,float(sys.argv[2]));np.savez('/tmp/t1.npz',V=W.astype(np.float32),**{k:Z[k] for k in Z.files if k!='V'})
