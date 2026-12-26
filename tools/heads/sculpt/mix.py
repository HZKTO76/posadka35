# овал, скулы, челюсть, уши, темя от новой подгонки; глаза, переносица, нос, рот от прежней (там она чище)
import numpy as np,json,tilt as T
S5=dict(np.load('s5.npz'));S10=dict(np.load('s10.npz'));d=np.load('lep.npz')['d'];V=S5['V'].astype(float);x,y,z=V.T;ax=np.abs(x);ss=T.ss
c=np.exp(-((ax/.60)**6+((y-8.22)/.27)**6))*ss(.75,1.0,z);c=np.maximum(c,np.exp(-((ax/.27)**4+((y-7.85)/.30)**4))*(z>1.1));c=np.maximum(c,np.exp(-((ax/.36)**4+((y-7.50)/.17)**4))*(z>1.1));c=T.smooth(np.c_[c,c,c],2.)[:,:1]
A=(S5['V']+d).astype(float);B=S10['V'].astype(float);w=c[:,0];a0=(A*w[:,None]).sum(0)/w.sum();b0=(B*w[:,None]).sum(0)/w.sum();U,sv,Vt=np.linalg.svd(((A-a0)*w[:,None]).T@(B-b0));R=Vt.T@np.diag([1,1,np.sign(np.linalg.det(Vt.T@U.T))])@U.T;k_=sv.sum()/((A-a0)**2*w[:,None]).sum();Rg=lambda X:(X-a0)@R.T*k_+b0;print('жёстко: угол',np.degrees(np.arccos((np.trace(R)-1)/2)).round(2),'масштаб',k_.round(4),'сдвиг мм',((b0-a0)*104.7).round(2))
dl=Rg(A)-S10['V'];E=np.load('eye.npz');o={k:S10[k] for k in S10};g=dl*c;print('перенос мм: средн',(np.linalg.norm(dl,axis=1)[c[:,0]>.5].mean()*104.7).round(2))
for k in o:
    if k in('V','D'):o[k]=(S10[k]+g).astype(np.float32)
    elif k.startswith('v_'):
        a=(S5[k]-S5['V'])@R.T*k_;b=S10[k]-S10['V'];o[k]=(o_v:=S10['V']+g+a*c+b*(1-c)).astype(np.float32)
    elif k in('eL','eR'):ce=E[k[1]];o[k]=((Rg((ce+S5[k]*.01)[None])[0]-ce)*100).astype(np.float32)
np.savez('s11.npz',**o)
