# перенос подгонки в файлы конвейера: форма, позы снимков, камеры; яблоки, зубы и служебные точки следуют за лицом
import sys,os,json,numpy as np
from scipy.spatial import cKDTree as KT
sys.path[:0]=['/home/claude/hp'];import ann as AN
SRC=sys.argv[1];B='/tmp/bk/like_1225/';O='/home/claude/like/hero4';M=np.load('/home/claude/hp/mesh.npz');Z=np.load(SRC);u=M['u'];d0=dict(np.load(B+'hero4.d.npz'));mv=np.load(B+'hero4.mv.npz');d=d0['d'].astype(float).copy();D=Z['D'].astype(float)
sys.path.insert(0,'/home/claude/assets/people');sys.argv=['x'];import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    from make import *
o=C['hero'];BT_={**o['mac']}
for k,v in o['tg'].items():BT_[k]=BT_.get(k,0)+v
F1=shape(BT_)+d0['d'];ct=np.load(B+'hero4.ct.npz');F2=F1.copy();F2[u]+=D
np.savez('/home/claude/hp/eye.npz',L=F1[JT['eye.L____head']].mean(0),R=F1[JT['eye.R____head']].mean(0));hw=W2[:,3]+W2[:,4];oth=np.where((hw>.02)&(np.arange(len(F1))>=13380))[0];iu=np.zeros(13380,int);iu[u]=np.arange(len(u));fz=np.clip((F1[oth][:,1]-6.6)/.3,0,1)[:,None]
kd,ki=KT(F1[u]).query(F1[oth],k=40);w=np.exp(-(kd/(kd[:,:1]+.10))**2*2.);dO=(D[ki]*w[...,None]).sum(1)/w.sum(1)[:,None]*fz
for s in'LR':
    c=F1[JT[f'eye.{s}____head']].mean(0);q=oth[np.linalg.norm(F1[oth]-c,axis=1)<.185];qi=np.isin(oth,q);rim=np.r_[ct['rim'+s+'u'],ct['rim'+s+'d']];inn=np.array([i for i in ct['inn'] if np.linalg.norm(F1[i]-c)<.26]);R=np.percentile(np.linalg.norm(F1[q]-c,axis=1),92)
    # яблоко: сдвиг, при котором веки лежат на нём так же, как раньше
    a=F1[np.r_[rim,inn]];b=F2[np.r_[rim,inn]];wa=np.r_[np.ones(len(rim))*3,np.ones(len(inn))*.6];t=((b-a)*wa[:,None]).sum(0)/wa.sum()
    r0=np.linalg.norm(F1[rim]-c,axis=1);t=Z['e'+s].astype(float)*.01
    r1=np.linalg.norm(F2[rim]-(c+t),axis=1);dO[qi]=t;print('яблоко',s,'сдвиг мм',(t*100).round(2),'зазор век мм было',((r0-R)*100).round(1).min(),((r0-R)*100).round(1).max(),'стало',((r1-R)*100).min().round(1),((r1-R)*100).max().round(1),'R',R.round(4))
lip=np.r_[iu[np.load('/home/claude/hp/lips.npz')['lm']],iu[np.load('/home/claude/hp/lips.npz')['ln']]];tl=D[lip].mean(0);_cl=lip[np.abs(F1[u][lip][:,0])<.13];tl[2]=min(tl[2],np.percentile(D[_cl][:,2],12));te=(np.abs(F1[oth][:,0])<.36)&(F1[oth][:,1]>7.2)&(F1[oth][:,1]<7.85)&(F1[oth][:,2]<1.62)&(F1[oth][:,2]>.6);tl[1]-=.033;tl[2]+=.010;dO[te]=tl;print('зубы сдвиг мм',(tl*100).round(2),te.sum())
d[u]+=D;d[oth]+=dO;n=dict(d=d.astype(np.float32));V=mv['V'].copy();V[u]+=D;mvn=dict(V=V)
for v in AN.VS:r=np.zeros_like(d0['d']);r[u]=Z['v_'+v]-Z['V'];n['r_'+v]=r.astype(np.float32);q=V.copy();q[u]=Z['v_'+v];mvn[v]=q
np.savez(O+'.d.npz',**n);np.savez(O+'.mv.npz',**mvn);json.dump(dict(tg={},cams={v:dict(cam=Z['cam_'+v].tolist(),c0=AN.C0[v],expr={}) for v in AN.VS},iris={v:AN.IRIS[v] for v in AN.VS},err=json.load(open(SRC[:-4]+'.json'))),open(O+'.json','w'),ensure_ascii=False);print('записано')
