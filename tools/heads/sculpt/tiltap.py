# наклон и лепка в файлах конвейера: форма, яблоки, зубы, мимика, позы снимков; камеры снимков пересчитаны так, что картинка с них прежняя
import sys,json,os,numpy as np
from scipy.spatial import cKDTree as KT
sys.path[:0]=['/home/claude/hp'];import tilt as T
TH=np.radians(float(sys.argv[1]));KS=float(sys.argv[2]);SC=float(sys.argv[3]);NK=float(sys.argv[4]);O='/home/claude/like/hero4';u=T.u;n=T.n;Z=np.load('/home/claude/hp/s6.npz');V=Z['V'].astype(float);w=T.weight(V);ss=T.ss;PV=T.PV
sys.path.insert(0,'/home/claude/assets/people');A_=sys.argv;sys.argv=['x'];import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    import make as MK
C,JT,shape=MK.C,MK.JT,MK.shape
o=C['hero'];BT_={**o['mac']}
for k,v in o['tg'].items():BT_[k]=BT_.get(k,0)+v
F0=shape(BT_);D=dict(np.load(O+'.d.npz'));F=F0+D['d'];assert abs(F[u]-V).max()<2e-3,abs(F[u]-V).max()
kd,ki=KT(V).query(F,k=6);q=1/(kd+.01)**2;q/=q.sum(1)[:,None];wa=(w[ki]*q).sum(1);wa[u]=w;far=kd[:,0]>.35;wa[far&(F[:,1]<7.)]=0
R=T.Rx(TH);b0=np.zeros((13380,3));_p=np.load('/home/claude/hp/probe.npz');b0[_p['use']]=_p['b0'];b0=b0[u];ear=(np.abs(b0[:,0])>.76)&(b0[:,2]<.82)&(b0[:,1]>7.4)&(b0[:,1]<8.62)
# голова: поворот, размер по обычному расстоянию между зрачками, ухо над плечом, как у остальных людей в игре
c_=((V[ear]-PV)@R.T*SC+PV).mean(0);tau=np.array([0,F0[u][ear].mean(0)[1]-c_[1],F0[u][ear].mean(0)[2]-c_[2]]);Sim=lambda X:(X-PV)@R.T*SC+PV+tau;print('размер',SC,'сдвиг мм',(tau*104.7).round(1))
X1=T.rot(V,np.ones(n),TH);X2=T.sculpt(X1,KS);H1=(X2-PV)*SC+PV+tau;hy,hz=H1[:,1],H1[:,2];GN=F0[u].astype(float).copy();_f=(hy>8.3)&(hz>.2)&(hz<.7);kx=np.percentile(np.abs(H1[_f][:,0]),97)/np.percentile(np.abs(GN[_f][:,0]),97);dt=H1[:,1].max()-GN[:,1].max();print('ширина черепа к обычному',kx.round(3),'верх',dt.round(3));GN[:,0]*=kx;GN[:,1]+=dt*ss(8.0,9.0,GN[:,1]);oc=ss(.62,.02,hz)*ss(7.70,8.0,hy)*.8;H1=H1*(1-oc[:,None])+GN*oc[:,None] # затылок на снимках не виден: берём обычный, под ширину его головы
# шея: обычная для этого тела, чуть плотнее; к голове подходит плавно
RF=F0[u].astype(float).copy();y,z=RF[:,1],RF[:,2];nk=ss(6.25,6.65,y)*ss(7.75,7.3,y);RF[:,0]*=1+NK*nk*(np.abs(RF[:,0])<1.1);RF[:,2]+=(z-.25)*NK*.7*nk*(z>-.5)*(z<1.0)
y0,z0=V[:,1],V[:,2];one=(y0>8.02)|((z0>1.02)&(y0>7.02))|((z0>.66)&(y0>7.32))|(ear&(y0>7.4))|((y0>7.72)&(z0>.5));zero=RF[:,1]<6.45;one&=~zero;fx=one|zero;D_=np.zeros((n,3));D_[one]=(H1-RF)[one];fr=np.where(~fx&(T.dg>0))[0]
import scipy.sparse as sp,scipy.sparse.linalg as sl
BB=(T.Lp.T@T.Lp)[fr];lu=sl.splu(BB[:,fr].tocsc()+1e-9*sp.eye(len(fr)));D_[fr]=np.stack([lu.solve(-(BB@D_[:,k])) for k in range(3)],1);W=RF+D_
eye=np.zeros(len(F),bool)
for s in'LR':eye|=np.linalg.norm(F-F[JT[f'eye.{s}____head']].mean(0),axis=1)<.185
te=(np.abs(F[:,0])<.36)&(F[:,1]>7.0)&(F[:,1]<7.85)&(F[:,2]<1.62)&(F[:,2]>.6);oth=np.ones(len(F),bool);oth[u]=False;eye&=oth;te&=oth;wa[eye|te]=1
d2,i2=KT(F0[u]).query(F0,k=6);q2=1/(d2+.01)**2;q2/=q2.sum(1)[:,None];near=(d2[:,:1]<1.2)*1.;DU=((W-F0[u])[i2]*q2[...,None]).sum(1)*near
exH=((H1-Sim(V))[ki]*q[...,None]).sum(1)*(kd[:,:1]<.25);exH[eye|te]=0;G=wa[:,None]*(Sim(F)+exH)+(1-wa[:,None])*(F0+DU);G[eye|te]=Sim(F)[eye|te];G[u]=W;G=np.where((wa[:,None]>0)|(np.abs(DU).max(1,keepdims=True)>1e-5),G,F)
def rv(d,i):a=wa[i]*TH;c,s_=np.cos(a),np.sin(a);r=d.astype(float).copy();r[:,1]=d[:,1]*c-d[:,2]*s_;r[:,2]=d[:,1]*s_+d[:,2]*c;return (r*(1+(SC-1)*wa[i])[:,None]).astype(np.float32)
al=np.arange(len(F));D['d']=(G-F0).astype(np.float32)
for k in list(D):
    if k!='d':D[k]=rv(D[k],al[:len(D[k])])
np.savez(O+'.d.npz',**D);ct=dict(np.load(O+'.ct.npz'));use=ct['use']
for k in ct:
    if k in('use','inn') or k.startswith('rim'):continue
    ct[k]=rv(ct[k],use)
np.savez_compressed(O+'.ct.npz',**ct);mv=dict(np.load(O+'.mv.npz'));nn=len(mv['V']);X0=mv['V'].copy()
for k in mv:mv[k]=(G[:nn]+(0 if k=='V' else rv(mv[k]-X0,al[:nn]))).astype(np.float32)
np.savez(O+'.mv.npz',**mv);J=json.load(open(O+'.json'));CN=np.array([0,7.9,.6]);P=T.PV
def Rc(r):c,s=np.cos(r),np.sin(r);return np.array([[c[2],-s[2],0],[s[2],c[2],0],[0,0,1]])@np.array([[1,0,0],[0,c[0],-s[0]],[0,s[0],c[0]]])@np.array([[c[1],0,s[1]],[0,1,0],[-s[1],0,c[1]]])
for v,q in J['cams'].items():
    c=np.array(q['cam'],float);R=Rc(c[:3]);M=R@T.Rx(TH).T;t=SC*(R@(P-CN)+np.array([c[3],c[4],-c[5]]))-M@(P+tau-CN);q['cam']=[np.arcsin(M[2,1]),np.arctan2(-M[2,0],M[2,2]),np.arctan2(-M[0,1],M[1,1]),t[0],t[1],-t[2],c[6]]
json.dump(J,open(O+'.json','w'),ensure_ascii=False);print('посадка записана')
