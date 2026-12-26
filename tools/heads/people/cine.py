# Киношная голова: гладкая сетка (Катмулл — Кларк), мимические единицы MakeHuman, зубы, язык, пряди
import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
from scipy.sparse import coo_matrix,csr_matrix
FQ=BA['faceVerts'].reshape(-1,4).astype(np.int64);UQ=BA['faceUVs'].reshape(-1,4).astype(np.int64)
UNITS=[k[len(X_):] for k in T if k.startswith(X_)]
def person(name):
    o=C[name];tg=dict(o['mac'])
    for k,v in o['tg'].items():tg[k]=tg.get(k,0)+v
    V0=shape(tg)
    if o.get('fit'):V0=V0+np.load(o['fit'])['d']
    if o.get('rbf'):r_=np.load(o['rbf']);V0=V0+np.exp(-(np.linalg.norm(V0[:,None]-r_['C'][None],axis=2)/(float(r_['s']) if 's' in r_ else .42))**2)@r_['cf']
    V=slope(V0);M,info=torest2(V,o['H']);info['eye']=[((V[JT[f'eye.{s}____head']]@M[4][0].T+M[4][1]).mean(0)).tolist() for s in 'LR'];return o,V0,V,M,info
def cc(Q,n):
    """один шаг Катмулла — Кларка: Q — четырёхугольники (n вершин) -> новые грани и матрица точек"""
    m=len(Q);e=np.stack([Q,np.roll(Q,-1,1)],2).reshape(-1,2);es=np.sort(e,1);k,inv,cnt=np.unique(es,axis=0,return_inverse=True,return_counts=True);inv=inv.reshape(-1);E=len(k);fi=np.repeat(np.arange(m),4)
    R=[];Co=[];D=[]
    def ad(r,c,d):R.append(np.asarray(r).reshape(-1));Co.append(np.asarray(c).reshape(-1));D.append(np.broadcast_to(d,np.shape(r)).reshape(-1).astype(float))
    F=coo_matrix((np.full(4*m,.25),(np.repeat(np.arange(m),4),Q.reshape(-1))),(m,n)).tocsr()
    bnd=cnt==1;Em=coo_matrix((np.full(2*E,.5),(np.repeat(np.arange(E),2),k.reshape(-1))),(E,n)).tocsr();EF=coo_matrix((np.ones(4*m),(inv,fi)),(E,m)).tocsr();dg=lambda v:coo_matrix((v,(np.arange(len(v)),np.arange(len(v))))).tocsr()
    Ei=dg(np.where(bnd,1.,.5))@Em+dg(np.where(bnd,0.,.25))@(EF@F)
    # вершины
    VF=coo_matrix((np.ones(4*m),(Q.reshape(-1),fi)),(n,m)).tocsr();val=np.asarray(VF.sum(1)).reshape(-1);VE=coo_matrix((np.ones(2*E),(k.reshape(-1),np.repeat(np.arange(E),2))),(n,E)).tocsr();ve=np.asarray(VE.sum(1)).reshape(-1)
    bv=np.zeros(n,bool);bv[k[bnd].reshape(-1)]=1;nn=np.maximum(val,1);A=dg(1/nn)@VF@F;B=dg(1/np.maximum(ve,1))@VE@Em;I_=dg(np.ones(n));inn=dg(np.where(bv,0,1/nn))@(A+2*B)+dg(np.where(bv,0,(nn-3)/nn))
    BE=dg(bnd.astype(float));b2=VE@BE;cnt_b=np.asarray(b2.sum(1)).reshape(-1);bo=dg(np.where(bv,.75,0))+dg(np.where(bv,.25/np.maximum(cnt_b,1),0))@(b2@(2*Em)-dg(cnt_b)) if 0 else dg(np.where(bv,.5,0))+dg(np.where(bv,.5/np.maximum(cnt_b,1),0))@(b2@Em)
    Vn=inn+bo
    from scipy.sparse import vstack
    S=vstack([Vn,Ei,F]).tocsr();iv=inv.reshape(m,4);f=n+E+np.arange(m);q=np.stack([np.stack([Q[:,i],n+iv[:,i],f,n+iv[:,(i-1)%4]],1) for i in range(4)],1).reshape(-1,4);return q,S
def cuv(U,uv): # та же раскладка граней, координаты линейно
    c=uv[U];m=c.mean(1);h=(c+np.roll(c,-1,1))/2;return np.stack([np.stack([c[:,i],h[:,i],m,h[:,(i-1)%4]],1) for i in range(4)],1).reshape(-1,4,2)
def tri(q):return np.concatenate([q[:,[0,1,2]],q[:,[0,2,3]]])
def draw(P,t,col,W,H,c,mm,yaw=0,L=(.35,.45,.82),pitch=0):
    """быстрый предпросмотр: ортография, мм/пиксель"""
    a,b=np.cos(yaw),np.sin(yaw);R=np.array([[a,0,-b],[0,1,0],[b,0,a]]);cp,sp=np.cos(pitch),np.sin(pitch);R=np.array([[1,0,0],[0,cp,-sp],[0,sp,cp]])@R;p=(P-c)@R.T;n=smoothN(p,t);l=np.array(L)/np.linalg.norm(L);x=np.stack([p[:,0]*1000/mm+W/2,-p[:,1]*1000/mm+H/2],1);z=p[:,2];o=np.argsort(z[t].mean(1));tt=t[o]
    fl=((x[tt[:,1],0]-x[tt[:,0],0])*(x[tt[:,2],1]-x[tt[:,0],1])-(x[tt[:,1],1]-x[tt[:,0],1])*(x[tt[:,2],0]-x[tt[:,0],0]))<0;tt=tt[fl]
    sh=(.18+.82*np.clip(n@l,0,1))[:,None]*col;im=np.zeros((H,W,3),F32);ui=x[tt].reshape(-1,2).astype(F32);out=np.zeros((H,W,3),F32);mk=np.zeros((H,W),np.uint8)
    PT=lambda q,T_:q.ctypes.data_as(ctypes.POINTER(T_));at=np.ascontiguousarray(sh,F32);ui=np.ascontiguousarray(ui);ti=np.ascontiguousarray(tt,np.int32);L_=globals()['L'] if False else ctypes.CDLL('/home/claude/assets/people/librast.so');L_.rast(PT(ui,ctypes.c_float),PT(ti,ctypes.c_int),len(ti),PT(at,ctypes.c_float),3,PT(out,ctypes.c_float),PT(mk,ctypes.c_ubyte),W,H);out[mk==0]=.35;return (np.clip(out,0,1)**(1/2.2)*255).astype(np.uint8)[...,::-1].copy()
