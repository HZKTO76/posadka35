# слияние снимков в одну карту: совмещение по рисунку кожи, общая крупная часть, мелкая от лучшего ракурса, без теней и бликов
import sys,numpy as np,cv2,time
F32=np.float32;T0=time.time();log=lambda *a:print(round(time.time()-T0),*a,flush=True)
Q=np.load('/tmp/tex_stage.npz');VS=[k[2:] for k in Q.files if k.startswith('D_')];x,y,z,face=[Q[k].astype(F32) for k in('x','y','z','face')];ax=np.abs(x);H_,W_=x.shape;PX=4.4
ss=lambda a,b,q:(lambda t:t*t*(3-2*t))(np.clip((q-a)/(b-a),0,1)).astype(F32);G=lambda q,s:cv2.GaussianBlur(q.astype(F32),(0,0),s);srgb=lambda c:np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-9)**(1/2.4)-.055);lin=lambda c:np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4);hexc=lambda h:np.array([int(h[i:i+2],16) for i in(1,3,5)])/255
def B(q,w,s,f=.25): # размытие с весом
    a=cv2.resize(q*(w[...,None] if q.ndim==3 else w),None,fx=f,fy=f,interpolation=cv2.INTER_AREA);b=cv2.resize(w,None,fx=f,fy=f,interpolation=cv2.INTER_AREA);a,b=G(a,s*f),G(b,s*f);a2,b2=G(a,s*f*3),G(b,s*f*3);k=ss(.01,.10,b);r1=a/(np.maximum(b,1e-4)[...,None] if q.ndim==3 else np.maximum(b,1e-4));r2=a2/(np.maximum(b2,1e-6)[...,None] if q.ndim==3 else np.maximum(b2,1e-6));k=k[...,None] if q.ndim==3 else k;return cv2.resize(r1*k+r2*(1-k),(W_,H_),interpolation=cv2.INTER_LINEAR)
D={v:Q['D_'+v].astype(F32) for v in VS};W={v:Q['W_'+v].astype(F32) for v in VS}
lipz=np.exp(-((ax/.30)**6))*np.exp(-(((y-7.60)/.115)**6))*(z>1.25);yl=y
# цвет: у снимков с сильными фильтрами берём только яркость рисунка, цвет от cve, ruk, mas, div
CW=dict(cve=1.,ruk=.9,mas=1.,div=.45,kus=.6,kur=0.,mur=0.,noc=0.,sun=.0,ada=0.)
LW=dict(cve=.40,kur=.10,mur=.12,ruk=.35,kus=1.,div=.8,noc=.5,mas=1.,sun=.25,ada=.05) # губы: сомкнутые снимки главнее
for v in VS:W[v]=W[v]*(1-lipz*(1-LW[v]))
# --- совмещение: поток между рисунком снимка и общим рисунком
lum={v:D[v].mean(2) for v in VS};hp=lambda v,W1:np.clip(G(lum[v],2.)-B(lum[v],W1,16.),-.5,.35)
hf={v:hp(v,(W[v]>.02).astype(F32)) for v in VS};s2=lambda q:cv2.resize(q,None,fx=.5,fy=.5,interpolation=cv2.INTER_AREA);W2={v:s2(W[v]) for v in VS};h2={v:s2(hf[v]) for v in VS};yy,xx=np.mgrid[:h2[VS[0]].shape[0],:h2[VS[0]].shape[1]].astype(F32);FL={v:np.zeros((*h2[v].shape,2),F32) for v in VS}
u8=lambda q:np.clip(128+q*300,0,255).astype(np.uint8);dis=cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_MEDIUM);dis.setFinestScale(1);dis.setVariationalRefinementAlpha(40.)
import os
for it in range(int(os.environ.get('NF','4'))):
    wr={v:(cv2.remap(h2[v],xx+FL[v][...,0],yy+FL[v][...,1],cv2.INTER_LINEAR),cv2.remap(W2[v],xx+FL[v][...,0],yy+FL[v][...,1],cv2.INTER_LINEAR)) for v in VS};mx_=[]
    for v in VS:
        o=[(wr[k][0],wr[k][1]*(3. if k in('cve','ruk') else 1.)) for k in VS if k!=v];n=sum(a*b for a,b in o)
        if v=='cve' and it==0:continue
        d=sum(b for a,b in o);R=n/np.maximum(d,1e-3);both=ss(.03,.15,np.minimum(W2[v],d));fl=dis.calc(u8(R*both),u8(cv2.remap(h2[v],xx+FL[v][...,0],yy+FL[v][...,1],cv2.INTER_LINEAR)*both),None)
        st=np.abs(R)*both;c=both*ss(.03,.12,G(np.abs(cv2.Laplacian(G(R*both,3),cv2.CV_32F))*20,6));c=np.maximum(c,both*.02);b_=G(c,22);fl=np.dstack([G(fl[...,i]*c,22)/np.maximum(b_,1e-4)*ss(.001,.02,b_) for i in(0,1)]);FL[v]=FL[v]+fl*(.8 if v!='cve' else .4);m=np.linalg.norm(FL[v],axis=2,keepdims=True);FL[v]*=(0 if v=='noc' else 1);FL[v]*=np.minimum(1,1.5*2.2/np.maximum(m,1e-3));mx_.append((v,round(float(np.percentile(m[both>.5],90))/2.2,2) if (both>.5).any() else 0))
if mx_ if 'mx_' in dir() else 0:log('сдвиги рисунка, мм (90 %)',dict(mx_))
yy,xx=np.mgrid[:H_,:W_].astype(F32)
for v in VS:
    f=cv2.resize(FL[v],(W_,H_),interpolation=cv2.INTER_LINEAR)*2;D[v]=cv2.remap(D[v],xx+f[...,0],yy+f[...,1],cv2.INTER_CUBIC);W[v]=cv2.remap(W[v],xx+f[...,0],yy+f[...,1],cv2.INTER_LINEAR)
# --- крупная часть: устойчивое среднее, посторонние тени и блики снимков отбрасываются
sg=5.*PX;Lo={v:B(D[v],np.maximum(W[v],1e-5),sg) for v in VS};WL={v:G(np.clip(W[v],0,1),sg*.7)*(W[v]>.0) for v in VS};mean=None
for it in range(7):
    n=0;d=1e-4;nc=0;dc=1e-4
    for v in VS:
        l=Lo[v];Y=l.mean(2);w=WL[v]/(1. if mean is None else (1+((Y-mean)/.13)**2*(1+.8*(Y>mean))))
        n=n+w*Y;d=d+w
        if CW[v]>0:c=l-Y[...,None];wc=w*CW[v];nc=nc+wc[...,None]*c;dc=dc+wc
    mean=n/d
    if it==0: # старт от взвешенной медианы
        S=np.stack([Lo[v].mean(2)[::2,::2] for v in VS]);w_=np.stack([WL[v][::2,::2] for v in VS]);o=np.argsort(S,0);S=np.take_along_axis(S,o,0);c=np.cumsum(np.take_along_axis(w_,o,0),0);i=(c>=c[-1:]*.5).argmax(0);mean=cv2.resize(np.take_along_axis(S,i[None],0)[0],(W_,H_),interpolation=cv2.INTER_LINEAR)
Ym=mean;Cm=nc/dc[...,None];cov=ss(.02,.18,d*1.);log('крупная часть')
# --- мелкая часть: лучший ракурс
n=np.zeros((H_,W_));Hm=None
for it in range(3):
    n=0;d=1e-6;nc=0;dc=1e-5
    for v in VS:
        h=D[v]-Lo[v];Y=h.mean(2);w=np.maximum(W[v],0)**2.4
        if Hm is not None:w=w/(1+(G(np.abs(Y-Hm),1.4*PX)/.09)**2)
        n=n+w*Y;d=d+w
        if CW[v]>0:nc=nc+(w*CW[v])[...,None]*(h-Y[...,None]);dc=dc+w*CW[v]
    Hm=n/d
Hc=nc/dc[...,None];log('мелкая часть')
np.savez('/tmp/tex_merge.npz',Ym=Ym.astype(F32),Cm=Cm.astype(F32),Hm=Hm.astype(F32),Hc=Hc.astype(F32),cov=cov.astype(F32))
view=lambda q:np.rot90((np.clip(srgb(np.exp(np.clip(q,-4,.5))*lin(hexc('#cf9d86'))),0,1)*255).astype(np.uint8)[560:2380,:,::-1],-1);A=Ym[...,None]+Cm+Hm[...,None]+Hc;A=np.where(cov[...,None]>.05,A,-3);A1=.0*Ym[...,None]+Cm*.6+Hm[...,None]+Hc;A1=np.where(cov[...,None]>.05,A1,-3);cv2.imwrite('/home/claude/hp/o/t_merge.jpg',cv2.resize(np.hstack([view(A),view(A1)]),None,fx=.72,fy=.72,interpolation=cv2.INTER_AREA),[1,92]);log('готово')
