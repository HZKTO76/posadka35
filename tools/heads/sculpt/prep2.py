# рабочая сетка (та же топология и UV) и точки разметки на сглаженной поверхности
import sys,os;sys.path[:0]=['/home/claude/assets/people'];sys.argv=['x'];os.chdir('/home/claude/assets/people')
from cine import *
Fm=np.load('/home/claude/assets/people/cine_topo.npz')['Fm'];F=FQ[Fm];UF=UQ[Fm];u,inv=np.unique(F,return_inverse=True);Q=inv.reshape(-1,4);n=len(u);q1,S1=cc(Q,n);uvq=cuv(UF,BUV);t1=tri(q1)
V=np.load('/home/claude/like/hero4.mv.npz')['V'];P1=S1@V[u];pr=np.load('/home/claude/hp/probe.npz');inn=np.load('/home/claude/like/hero4.ct.npz')['inn'];isin=np.zeros(13380);isin[inn]=1;i1=S1@isin[u];b0=np.zeros((13380,3));b0[pr['use']]=pr['b0'];
from scipy.spatial import cKDTree as KT
Tm=t1[(i1[t1].max(1)<.5)];KTc=KT(P1[Tm].mean(1))
def near(P,k=60):
    _,c=KTc.query(P,k=k);o=[]
    for p,cc_ in zip(P,c):
        best=(9e9,)
        for i in cc_:
            a,b,d_=P1[Tm[i]];E=np.stack([b-a,d_-a],1);G=E.T@E;s,t=np.linalg.solve(G+1e-13*np.eye(2),E.T@(p-a))
            if s<0 or t<0 or s+t>1:
                cand=[]
                for q0,q1_,f in((a,b,lambda t:(t,0)),(a,d_,lambda t:(0,t)),(b,d_,lambda t:(1-t,t))):
                    tt=np.clip(((p-q0)@(q1_-q0))/max(((q1_-q0)**2).sum(),1e-13),0,1);x=q0+(q1_-q0)*tt;cand.append((((x-p)**2).sum(),*f(tt)))
                _,s,t=min(cand)
            x=a+(b-a)*s+(d_-a)*t;d=((x-p)**2).sum()
            if d<best[0]:best=(d,i,s,t)
        o.append(best)
    return Tm[[b[1] for b in o]],np.array([[1-b[2]-b[3],b[2],b[3]] for b in o]),np.sqrt([b[0] for b in o])*100
O={}
for k in pr.files:
    if k.endswith('_i') and k[:2] in('p_','c_'):
        i=np.atleast_2d(pr[k]);w=np.atleast_2d(pr[k[:-1]+'w']);P=(V[i]*w[...,None]).sum(1);a,b,d=near(P);O[k],O[k[:-1]+'w']=a,b
        if d.max()>1.2:print(k,d.max().round(1))
P=(V[pr['mp_i']]*pr['mp_w'][...,None]).sum(1);a,b,d=near(P);O['mp_i'],O['mp_w'],O['mp_k']=a,b,pr['mp_k'];print('сетка лица',d.max().round(1))
import scipy.sparse as sp
C=sp.coo_matrix(S1);np.savez('/home/claude/hp/mesh.npz',u=u,q1=q1,t1=t1,uvq=uvq,Q=Q,Sr=C.row,Sc=C.col,Sv=C.data,Sshape=C.shape,V=V,inn1=i1,use=pr['use'],**O);print(n,P1.shape,len(t1))
