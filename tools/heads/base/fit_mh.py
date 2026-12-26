# лицо по снимкам -> наша сетка: форма, позы снимков, мимика, подбородок и шея по контуру
import os,sys;WHO=os.environ['WHO'];CH=os.environ['CH'];sys.argv=['x',CH]
import natural as N
import scipy.sparse as sp
import ictfit as F
import numpy as np,json,cv2,math
from scipy.interpolate import RBFInterpolator
H_=F.HH_;OUT='/home/claude/like/'+H_.OUT;Z=np.load(F.FITF);vs=H_.VS;use,T,dat,inn=N.use,N.T,N.dat,N.inn;b0=N.b0;bar,ext=N.bar,N.ext;n=len(use)
ALL=np.arange(26719);PH=F.phi(F.B_all);N0=F.B_all+np.tensordot(Z['c'],F.ID_all(ALL),1)+PH@Z['w0'];EE=F.EX_all(ALL);en=F.EX_;xe=lambda d:np.array([d.get(k,0.) for k in en])
ev={v:Z['ex_'+v] for v in vs};g=lambda v,k:float(ev[v][en.index(k)]);RV=H_.RESTV
rest={k:.6*np.mean([g(v,k) for v in RV]) for k in en if k.startswith(('eyeBlink','eyeSquint','cheekSquint','browDown','browInner','browOuter'))}
for a in('eyeBlink','eyeSquint','cheekSquint','browDown','browOuterUp'):m=(rest[a+'_L']+rest[a+'_R'])/2;rest[a+'_L']=rest[a+'_L']*.4+m*.6;rest[a+'_R']=rest[a+'_R']*.4+m*.6
rest.update(H_.REST);print('покой',{k:round(float(v),2) for k,v in rest.items() if v>.04});RS=N0+np.tensordot(xe(rest),EE,1)
o=N.MK.C[CH];BT={**o['mac']}
for k,v in o['tg'].items():
    if 'expression' not in k:BT[k]=BT.get(k,0)+v
F0=N.shape(BT);F00=F0.copy()
if getattr(H_,'BODY',None):
    import importlib;_sk=np.zeros(len(F0),bool);_fq=N.BA['faceVerts'].reshape(-1,4);_sk[np.unique(_fq[(_fq<13380).all(1)])]=1;F0=F0+importlib.import_module(H_.BODY).body(F0,N.W2,lambda n:F0[N.JT[n]].mean(0),_sk,N.JT)
V=F0[:13380][use];Vr=V+ext(bar(RS)-V);print('сдвиг от старой формы мм',(np.linalg.norm(Vr-V,axis=1).mean()*100).round(1));q=N.close(Vr);dC=q-Vr;Vr=q
if getattr(H_,'EAR',None): # уши по снимкам: ниже и сильнее отведены
    import collections;_dx,_dy,_dz,_sc,_fl=H_.EAR;_A=collections.defaultdict(set)
    for _t in T:
        for _i in range(3):_A[_t[_i]].update((_t[(_i+1)%3],_t[(_i+2)%3]))
    for sd in(1,-1):
        es=np.where((b0[:,0]*sd>.735)&(b0[:,2]<.80)&(b0[:,1]>7.45)&(b0[:,1]<8.6))[0];core=[i for i in es if b0[i,0]*sd>.79];d_={i:0 for i in core};cu=list(core);k=0
        while cu and k<7:
            k+=1;nx=list({j for i in cu for j in _A[i] if j not in d_});[d_.__setitem__(j,k) for j in nx];cu=nx
        ei=np.array(sorted(d_));w=np.clip(1-np.array([d_[i] for i in ei])/7.5,0,1);w=(w*w*(3-2*w))[:,None];cen=Vr[core].mean(0);rt=np.array([Vr[core][:,0].min() if sd>0 else Vr[core][:,0].max(),cen[1],Vr[core][:,2].max()]);p_=Vr[ei];q_=(p_-rt)*_sc;c_,s_=math.cos(_fl*sd),math.sin(_fl*sd);q_=np.stack([q_[:,0]*c_-q_[:,2]*s_,q_[:,1],q_[:,0]*s_+q_[:,2]*c_],1);Vr=Vr.copy();Vr[ei]=p_+w*(q_+rt+np.array([_dx*sd,_dy,_dz])-p_)
    print('уши подвинуты',len(ei))
VV={v:Vr+ext(bar(N0+np.tensordot(ev[v],EE,1)+PH@Z['w_'+v])-bar(RS)) for v in vs}
dU=Vr-V;ss_=np.random.default_rng(0).permutation(n)[:900];rb=RBFInterpolator(V[ss_],dU[ss_],kernel='thin_plate_spline',smoothing=1e-3,neighbors=60);hw=N.hw;oth=np.setdiff1d(np.where(hw>.02)[0],use);D=np.zeros_like(F0);fy=np.clip((F0[oth][:,1]-6.55)/.3,0,1)[:,None];D[oth]=rb(F0[oth])*fy*np.clip(hw[oth]*1.2,0,1)[:,None];lw=np.clip((b0[:,1]-6.72)/.18,0,1)[:,None];D[use]=dU*lw
for q in'LR':
    a,b=N.IBR[q];Q=N0[a:b];A_=np.c_[2*Q,np.ones(len(Q))];so=np.linalg.lstsq(A_,(Q**2).sum(1),rcond=None)[0];cc_=so[:3];rr=math.sqrt(so[3]+cc_@cc_);print('яблоко',q,round(rr,4));_e=getattr(H_,'EYER',None);cc_,rr=(cc_-np.array([0,0,_e[1]]),min(rr,_e[0])) if _e else (cc_,rr);cm=F0[N.JE[q]].mean(0);q_=oth[np.linalg.norm(F0[oth]-cm,axis=1)<.185];D[q_]=cc_-cm+(F0[q_]-cm)*(rr/.1520-1)
W2=N.W2;tr=np.load('/home/claude/bl/tri_mh.npy') if os.path.exists('/home/claude/bl/tri_mh.npy') else None
# щёки снизу, второй подбородок, шея: плавное объединение с одной полной формой, размеры по контурам снимков
if getattr(H_,'NECK',None):
    from scipy.optimize import least_squares
    XA=F0+D;ay=np.zeros(len(F0));ay[:13380]=N.B0[:13380,1];ay[13380:]=XA[13380:,1];wn=np.clip(W2[:,[2,3,4]].sum(1)*1.6,0,1);sm=lambda a,b,x:(lambda k:k*k*(3-2*k))(np.clip((x-a)/(b-a),0,1))
    def hold(X):return 1-(sm(.55,.95,X[:,2])*sm(.62,.34,np.abs(X[:,0])+np.maximum(0,7.3-X[:,1])*.9)*sm(6.98,7.12,X[:,1]));
    MK_=wn*sm(5.75,6.35,ay)*sm(8.05,7.55,ay)*hold(XA);X0=XA[:13380];by=ay[:13380];reg=np.where((by>6.3)&(by<8.1)&(W2[:13380][:,[2,3,4]].sum(1)>.4))[0]
    def blob(X,m,p):
        aw,bd,bu,cf,cb,cy,cz,nn=p;c=np.array([0,cy,cz]);q=X-c;r=np.linalg.norm(q,axis=1);d=q/r[:,None];ax=np.stack([np.full(len(X),aw),np.where(d[:,1]>0,bu,bd),np.where(d[:,2]>0,cf,cb)],1);R=((np.abs(d)/ax)**nn).sum(1)**(-1/nn);k=.10;h=np.clip(.5+.5*(R-r)/k,0,1);r2=r*(1-h)+R*h+k*h*(1-h);return X+d*((r2-r)*m)[:,None]
    con=[]
    for v,pts,cen in H_.NECK:
        P=np.array(pts,float);t=np.gradient(P,axis=0);t/=np.linalg.norm(t,axis=1)[:,None];nr=np.stack([-t[:,1],t[:,0]],1);s=np.sign(((P-np.array(cen))*nr).sum(1));con.append((v,P,t,nr*s[:,None]))
    p0=np.array([1.28,.62,.95,1.02,.75,7.05,.45,2.3]);lo=[.9,.35,.5,.7,.5,6.7,.2,2.];hi=[1.6,1.0,1.5,1.35,1.1,7.4,.7,3.];SG=np.array([.3,.2,.3,.12,.1,.2,.12,.3])
    def res(p,full=0):
        X=blob(X0[reg],MK_[reg],p);o=[]
        for v,P,t,nr in con:
            x=F.pj(X,Z['cam_'+v],H_.P[v]['c0'])[0];px=np.linalg.norm(np.subtract(*H_.P[v]['iris']))/62;rel=x[None]-P[:,None];tg=np.abs((rel*t[:,None]).sum(2));no=(rel*nr[:,None]).sum(2)/px;no=np.where(tg<6*px,no,-1e3);m=no.max(1);o.append(np.where(m>-500,np.clip(m,-90,60),0.))
        return o if full else np.concatenate(o+[(p-p0)/SG*4.])
    print('контур до, мм',[np.round(x).astype(int).tolist() for x in res(p0*0+np.array([.3,.3,.3,.3,.3,7.05,.45,2.]),1)]);r=least_squares(res,p0,bounds=(lo,hi),diff_step=5e-3,max_nfev=40);p=r.x;print('форма',p.round(2),'контур после, мм',[np.round(x).astype(int).tolist() for x in res(p,1)]);XB=blob(XA,MK_,p);print('сдвиг макс см',(np.linalg.norm(XB-XA,axis=1).max()*10).round(1))
    # натяжка сетки на плавное объединение головы и полной формы: точки идут наружу по нормали, раскладка расправляется
    p[4]=.86;p[3]=H_.NP.get('cf',1.03);p[0]=p[0]+H_.NP.get('da',-.03);p[1]=p[1]+H_.NP.get('db',.02);from scipy.spatial import cKDTree as KT
    Fq=N.BA['faceVerts'].reshape(-1,4).astype(np.int64);Fq=Fq[(Fq<13380).all(1)];Tq=np.concatenate([Fq[:,[0,1,2]],Fq[:,[0,2,3]]]);skin=np.zeros(13380,bool);skin[np.unique(Tq)]=1
    def nrm(X):
        f=np.cross(X[Tq[:,1]]-X[Tq[:,0]],X[Tq[:,2]]-X[Tq[:,0]]);n_=np.zeros_like(X)
        for i in range(3):np.add.at(n_,Tq[:,i],f)
        return n_/np.maximum(np.linalg.norm(n_,axis=1,keepdims=True),1e-9)
    tk=Tq[(X0[Tq][:,:,1].min(1)>5.2)];n0=nrm(X0);S0=[];N0_=[]
    for w_ in([1,0,0],[0,1,0],[0,0,1],[.34,.33,.33],[.5,.5,0],[0,.5,.5],[.5,0,.5],[.6,.2,.2],[.2,.6,.2],[.2,.2,.6]):S0.append((X0[tk]*np.array(w_)[None,:,None]).sum(1));N0_.append((n0[tk]*np.array(w_)[None,:,None]).sum(1))
    S0=np.concatenate(S0);N0_=np.concatenate(N0_);kt=KT(S0);cb_=np.array([0,p[5],p[6]])
    def dbl(X):
        q=X-cb_;r=np.linalg.norm(q,axis=1)+1e-9;d=q/r[:,None];ax=np.stack([np.full(len(X),p[0]),np.where(d[:,1]>0,p[2],p[1]),np.where(d[:,2]>0,p[3],p[4])],1);return r-((np.abs(d)/ax)**p[7]).sum(1)**(-1/p[7])
    def fu(X,k=.34):
        dk,ik=kt.query(X);dh=np.where(((X-S0[ik])*N0_[ik]).sum(1)<0,-dk,dk);db=dbl(X);h=np.clip(.5+.5*(db-dh)/k,0,1);return db*(1-h)+dh*h-k*h*(1-h)
    E_=np.concatenate([Fq[:,[0,1]],Fq[:,[1,2]],Fq[:,[2,3]],Fq[:,[3,0]]]);A=sp.coo_matrix((np.ones(len(E_)),(E_[:,0],E_[:,1])),(13380,)*2);A=((A+A.T)>0).astype(float).tocsr();dg=np.maximum(np.array(A.sum(1)).ravel(),1)
    # целевая поверхность: у черт лица и ушей сама голова, ниже полное объединение; сетка ложится гармонически, без складок
    def hold_(X):
        e=np.sqrt((X[:,0]/.52)**2+((X[:,1]-7.78)/.76)**2);return np.clip(np.maximum(sm(1.62,.78,e)*sm(.45,1.05,X[:,2]),sm(7.45,8.22,X[:,1])),0,1)
    def fs(X):
        dk,ik=kt.query(X);dh=np.where(((X-S0[ik])*N0_[ik]).sum(1)<0,-dk,dk);db=dbl(X);k=.46;h=np.clip(.5+.5*(db-dh)/k,0,1);u=db*(1-h)+dh*h-k*h*(1-h);w=hold_(X);return u*(1-w)+dh*w
    ax_=np.abs(X0[:,0]);z0=X0[:,2];earv=(ax_>.80)&(z0<.75)&(X0[:,1]>7.62);ew=earv.copy()
    for _ in range(2):ew=ew|((A@ew.astype(float))>0)
    base_f=fs(X0);free=skin&(by>5.95)&(X0[:,1]<8.12)&~ew&(W2[:13380][:,[2,3,4]].sum(1)>.12)&~((np.sqrt((X0[:,0]/.46)**2+((X0[:,1]-7.78)/.70)**2)<1.)&(z0>.85));fi=np.where(free)[0]
    # внутренность рта и прочее не трогать: только связная кожа
    ed=np.unique(np.sort(E_,axis=1),axis=0);ln=np.linalg.norm(X0[ed[:,0]]-X0[ed[:,1]],axis=1);wW=1/np.maximum(ln,.012);Wm=sp.coo_matrix((wW,(ed[:,0],ed[:,1])),(13380,)*2);Wm=(Wm+Wm.T).tocsr();ds=np.maximum(np.array(Wm.sum(1)).ravel(),1e-9);Wf=sp.diags(1/ds)@Wm;X=X0.copy();rows_=Wf[fi]
    def proj(Q,n=2,mx=.08):
        for _ in range(n):
            f=fs(Q);h=.012;gr=np.stack([fs(Q+np.eye(3)[k]*h)-f for k in range(3)],1)/h;gn=np.linalg.norm(gr,axis=1,keepdims=True);Q=Q-gr/np.maximum(gn,.3)*np.clip(f,-mx,mx)[:,None]
        return Q
    # сначала плавно наружу от оси, потом расправить
    for it in range(260):
        tgt=rows_@X;X[fi]+=(tgt-X[fi])*.8
        X[fi]=proj(X[fi],1,.03 if it<60 else .08)
    X[fi]=proj(X[fi],4);near_=free.astype(float)
    for _ in range(4):near_=np.maximum(near_,(A@near_)/dg*.7)
    for it in range(14): # убрать заломы
        for s_ in(.55,-.50):X=X+(Wf@X-X)*(s_*near_*skin)[:,None]
    cz_=np.sqrt((X[:,0]/.52)**2+((X[:,1]-7.70)/.72)**2);cw=sm(.95,1.15,cz_)*sm(2.0,1.45,cz_)*sm(.55,.95,X0[:,2])*sm(6.55,6.85,X[:,1])*sm(8.0,7.7,X[:,1])*skin
    for it in range(46):X=X+(Wf@X-X)*(.5*cw)[:,None]
    fr=free.astype(float);print('свободных точек',len(fi),'невязка поверхности мм',round(float(np.abs(fs(X[fi])).max()*100),2))
    nn=nrm(X);tt_=Tq[free[Tq].any(1)];fn=np.cross(X[tt_[:,1]]-X[tt_[:,0]],X[tt_[:,2]]-X[tt_[:,0]]);h=.012;gq=X[tt_].mean(1);f0_=fs(gq);gr=np.stack([fs(gq+np.eye(3)[k]*h)-f0_ for k in range(3)],1);print('вывернутых граней',int(((fn*gr).sum(1)<0).sum()),'из',len(tt_))
    dD=X-X0;print('сдвиг макс см',round(float(np.linalg.norm(dD,axis=1).max()*10),1))
    for v,P,t,nr in con:
        px=np.linalg.norm(np.subtract(*H_.P[v]['iris']))/62;x=F.pj(X[reg],Z['cam_'+v],H_.P[v]['c0'])[0];no=((x[None]-P[:,None])*nr[:,None]).sum(2)/px;tg=np.abs(((x[None]-P[:,None])*t[:,None]).sum(2));print('контур мм',v,np.round(np.where(tg<6*px,no,-99).max(1)).astype(int).tolist())
    sk_=np.where(skin&(by>5.))[0];ho=np.where((wn[13380:]>.02))[0]+13380;kd,ki=KT(X0[sk_]).query(XA[ho],k=6);kw=1/(kd+.01)**2;dH=(dD[sk_][ki]*kw[...,None]).sum(1)/kw.sum(1)[:,None];inside=np.linalg.norm(XA[ho]-np.array([0,7.9,.9]),axis=1)<.62;dH[inside]=0
    D[:13380]+=dD;D[ho]+=dH
np.savez(OUT+'.d.npz',d=(D+F0-F00).astype(np.float32),**{'r_'+v:(lambda a:(a.__setitem__(use,(VV[v]-Vr)*lw),a)[1])(np.zeros_like(F0)).astype(np.float32) for v in vs})
E1=lambda d:ext(bar(np.tensordot(xe(d),EE,1)));CTM={}
def two(nm,f):CTM[nm+'L']=E1(f('L'));CTM[nm+'R']=E1(f('R'))
two('smile',lambda q:{'mouthSmile_'+q:1.,'cheekSquint_'+q:.35,'mouthDimple_'+q:.15});two('blink',lambda q:{'eyeBlink_'+q:1.02-rest.get('eyeBlink_'+q,0)*.8});two('wide',lambda q:{'eyeWide_'+q:1.});two('squint',lambda q:{'eyeSquint_'+q:.8,'cheekSquint_'+q:.5});two('browDn',lambda q:{'browDown_'+q:1.});two('browOut',lambda q:{'browOuterUp_'+q:1.});two('browIn',lambda q:{'browInnerUp_'+q:1.});two('browUp',lambda q:{'browOuterUp_'+q:.8,'browInnerUp_'+q:.8});two('sneer',lambda q:{'noseSneer_'+q:1.});two('nostril',lambda q:{'noseSneer_'+q:.35})
two('frown',lambda q:{'mouthFrown_'+q:1.});two('stretch',lambda q:{'mouthStretch_'+q:1.});two('upper',lambda q:{'mouthUpperUp_'+q:1.});two('lower',lambda q:{'mouthLowerDown_'+q:1.})
CTM.update(jaw=E1({'jawOpen':1.}),pucker=E1({'mouthPucker':1.}),funnel=E1({'mouthFunnel':1.}),press=E1({'mouthPress_L':1.,'mouthPress_R':1.}),shrug=E1({'mouthShrugLower':.8,'mouthShrugUpper':.6}))
np.savez_compressed(OUT+'.ct.npz',use=use,inn=use[inn],**N.RIMS,**CTM)
Vm=(F0+D)[:13380];np.savez(OUT+'.mv.npz',V=Vm,**{v:Vm+(lambda a:(a.__setitem__(use,(VV[v]-Vr)*lw),a)[1])(np.zeros((13380,3))) for v in vs})
json.dump(dict(tg={},cams={v:dict(cam=Z['cam_'+v].tolist(),c0=H_.P[v]['c0'],expr={}) for v in vs},iris={v:H_.P[v]['iris'] for v in vs},err={}),open(OUT+'.json','w'));print('готово')
# вид: снимок и лепка с той же камеры
from shot import *
FQ=N.BA['faceVerts'].reshape(-1,4).astype(np.int64);FQ=FQ[(FQ<13380).all(1)];FQ=FQ[N.B0[FQ][:,:,1].min(1)>5.];tt=np.concatenate([FQ[:,[0,1,2]],FQ[:,[0,2,3]]]);u_=np.unique(tt);mp_=-np.ones(13380,int);mp_[u_]=np.arange(len(u_));TT=mp_[tt];rows=[];hh=560
for v in vs:
    x0,y0,x1,y1=H_.BXS[v];S=setup([((Vm+(np.load(OUT+'.mv.npz')[v]-Vm))[u_],TT,(.72,.56,.47))]);photo_cam(S,Z['cam_'+v],H_.P[v]['c0'],H_.BXS[v],hh);r=go(S);p=cv2.resize(cv2.imread(f'/home/claude/like/{H_.DIR}/im_{v}.png')[y0:y1,x0:x1],(r.shape[1],hh),interpolation=cv2.INTER_AREA);rows.append(np.vstack([p,r,cv2.addWeighted(p,.5,r,.5,0)]))
cv2.imwrite('/tmp/s3.jpg',np.hstack(rows),[1,88])
cv2.imwrite('/tmp/s4.jpg',np.hstack([clay([(Vm[u_],TT,(.75,.6,.52))],[(a,0,(0,7.2,.5),3.9)],None,W=520,H=620) for a in(0,35,90)]),[1,88])
