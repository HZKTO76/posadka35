# точки и линии разметки -> треугольники нашей сетки (по ним считаются ошибки и подгонка)
import os,sys;os.environ['WHO']='hr';sys.argv=['x','hero'];sys.path[:0]=['/home/claude/bl','/home/claude/like'];os.chdir('/home/claude/bl')
import natural as N,ictfit as F,numpy as np
from scipy.spatial import cKDTree as KT
H_=F.HH_;Z=np.load(F.FITF);use,T,b0=N.use,N.T,N.b0;PH=F.phi(F.B_all);ALL=np.arange(26719);N0=F.B_all+np.tensordot(Z['c'],F.ID_all(ALL),1)+PH@Z['w0'];en=F.EX_
g=lambda v,k:float(Z['ex_'+v][en.index(k)]);RV=H_.RESTV
rest={k:.6*np.mean([g(v,k) for v in RV]) for k in en if k.startswith(('eyeBlink','eyeSquint','cheekSquint','browDown','browInner','browOuter'))}
for a in('eyeBlink','eyeSquint','cheekSquint','browDown','browOuterUp'):m=(rest[a+'_L']+rest[a+'_R'])/2;rest[a+'_L']=rest[a+'_L']*.4+m*.6;rest[a+'_R']=rest[a+'_R']*.4+m*.6
rest.update(H_.REST);RS=N0+np.tensordot(np.array([rest.get(k,0.) for k in en]),F.EX_all(ALL),1)
V=np.load('/home/claude/like/hero4.mv.npz')['V'];T_=use[T]
def near(P,mask=None): # ближайшая точка поверхности
    A=V[T_];tk=T_ if mask is None else T_[mask];A=V[tk];o=[]
    kt=KT(A.mean(1));_,c=kt.query(P,k=40)
    for p,cc in zip(P,c):
        a,b,cx=A[cc,0],A[cc,1],A[cc,2];best=(9e9,)
        for i,(a_,b_,c_) in enumerate(zip(a,b,cx)):
            E=np.stack([b_-a_,c_-a_],1);G=E.T@E;uv=np.linalg.solve(G+1e-12*np.eye(2),E.T@(p-a_));u,v=uv
            if u<0 or v<0 or u+v>1:
                cand=[]
                for (q0,q1,f) in((a_,b_,lambda t:(t,0)),(a_,c_,lambda t:(0,t)),(b_,c_,lambda t:(1-t,t))):
                    t=np.clip(((p-q0)@(q1-q0))/max(((q1-q0)**2).sum(),1e-12),0,1);x=q0+(q1-q0)*t;cand.append((((x-p)**2).sum(),f(t)))
                u,v=min(cand)[1]
            x=a_+(b_-a_)*u+(c_-a_)*v;d=((x-p)**2).sum()
            if d<best[0]:best=(d,cc[i],u,v)
        o.append(best)
    ix=np.array([tk[b[1]] for b in o]);w=np.array([[1-b[2]-b[3],b[2],b[3]] for b in o]);return ix,w,np.sqrt([b[0] for b in o])*100
O={}
for k,v in F.FIX.items():
    i,w,d=near(RS[[v]]);O['p_'+k+'_i'],O['p_'+k+'_w']=i[0],w[0];print(k,d.round(2),end=' ')
for k,v in F.CUR.items():
    v=np.array(v);i,w,d=near(RS[v]);O['c_'+k+'_i'],O['c_'+k+'_w']=i,w;print(k,len(v),d.max().round(2),end=' ')
import mv
for sd in'+-':
    for nm in('al','prn','nf','nb','tb','na','pg','gn','sl'):
        try:j=mv.sid(nm+(sd if nm in('al',) else ''))
        except Exception as e:continue
        O['p_'+nm+(sd if nm=='al' else '')+'_i']=np.array([j,j,j]);O['p_'+nm+(sd if nm=='al' else '')+'_w']=np.array([1.,0,0])
ok=np.array([k for k in range(468) if mv.OK[k]]);O['mp_k']=ok;O['mp_i']=mv.VI[ok];O['mp_w']=mv.VB[ok]
c=N.IN;O['use']=use;O['T']=T_;O['b0']=b0
np.savez('/home/claude/hp/probe.npz',**O);print('\n',len(ok),len(T_))
