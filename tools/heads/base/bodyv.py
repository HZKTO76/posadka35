import sys;WH_=sys.argv[1];sys.argv=['x',WH_]
import natural as N
from shot import *
import numpy as np,os
o=N.MK.C[WH_];BT={**o['mac']}
for k,v in o['tg'].items():BT[k]=BT.get(k,0)+v
F0=N.shape(BT);d=os.environ.get('DD')
if d:F0=F0+np.load(d)['d']
if os.environ.get('BODY'):
    import kbody
    sk=np.zeros(len(F0),bool);fq=N.BA['faceVerts'].reshape(-1,4);sk[np.unique(fq[(fq<13380).all(1)])]=1;W2=N.W2
    J=lambda n:(F0[N.JT[n]].mean(0))
    DB=kbody.body(F0,W2,J,sk,N.JT);F0=F0+DB
V=F0[:13380];FQ=N.BA['faceVerts'].reshape(-1,4).astype(np.int64);FQ=FQ[(FQ<13380).all(1)];tt=np.concatenate([FQ[:,[0,1,2]],FQ[:,[0,2,3]]]);u_=np.unique(tt);mp_=-np.ones(13380,int);mp_[u_]=np.arange(len(u_));TT=mp_[tt]
print('рост',V[:,1].min().round(2),V[:,1].max().round(2),{k:F0[N.JT[k]].mean(0).round(2).tolist() for k in N.JT if any(s in k for s in('spine','pelvis','root','upperleg01.L','lowerleg01.L','upperarm01.L','lowerarm01.L','wrist.L'))})
for y in np.arange(-3,6.2,.5):
    m=(np.abs(V[:,1]-y)<.15)&(N.W2[:13380][:,[k for k in range(25)]].sum(1)>0)&(np.abs(V[:,0])<3.6);print(round(y,1),V[m][:,0].max().round(2),V[m][:,2].min().round(2),V[m][:,2].max().round(2),end=' | ')
cv2.imwrite('/tmp/bv.jpg',np.hstack([clay([(V[u_],TT,(.75,.6,.52))],[(a,0,(0,.6,0),11.5)],None,W=560,H=760) for a in(0,40,90)]),[1,88])
