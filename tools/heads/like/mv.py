# подгонка головы сразу по нескольким снимкам: общая форма, свои камера и мимика у каждого
import sys;ARG=sys.argv;sys.argv=['x']
from fit2 import *
from scipy.optimize import least_squares
from concurrent.futures import ThreadPoolExecutor
ZP=7.
EW=np.array([5. if '/nose' in k else 3. if 'neck' in k or 'parling' in k or 'eversion' in k or 'pursing' in k or 'protusion' in k else 1. for k in EXN])
mirV={}
def mirror(V0):
    k=np.round(V0*[-1,1,1],3);d={tuple(p):i for i,p in enumerate(np.round(V0,3))};return np.array([d.get(tuple(p),-1) for p in k])
B0=shape(MS(.5,.5))[:13380];nB=smoothN(B0,BT);USED=np.unique(BT[HT]);MR=mirror(B0)
def mr(i):
    j=MR[i]
    if j>=0:return int(j)
    return int(USED[np.argmin(((B0[USED]-B0[i]*[-1,1,1])**2).sum(1))])
_e=[]
def _sem():
    front=[i for i in USED if B0[i,2]>1.2 and nB[i,2]>.2]
    F=lambda x,y,z:int(front[np.argmin(((B0[front]-[x,y,z])**2).sum(1))])
    s=dict(st2=494,tb=307,na=132,ex=6805,en=11488,up=6785,lo=6828,al=7085,prn=294,sn=343,ls=455,sto=474,li=492,sl=491,pg=5162,gn=5225,nf=7125,ni=7112,no=7086,nb=7141,ch=10405,nc=7142,q1=7226,q2=7177,u1=7169,u2=7171,l1=7235,l2=7233)
    nz=[i for i in USED if 7.76<B0[i,1]<7.98 and .10<B0[i,0]<.26 and B0[i,2]>1.44 and nB[i,0]>.80];s['al']=int(nz[int(np.argmax(B0[nz,0]))]);print('крыло',s['al'],B0[s['al']].round(3))
    ear=[i for i in USED if B0[i,0]>.80 and B0[i,2]<.75 and 7.5<B0[i,1]<8.75];e=B0[ear];s['et']=int(ear[np.argmax(e[:,1])]);s['eb']=int(ear[np.argmin(e[:,1])]);s['eo']=int(ear[np.argmax(e[:,0])]);return s
SEM=_sem();EAR=np.array([i for i in USED if abs(B0[i,0])>.76 and B0[i,2]<.80 and 7.45<B0[i,1]<8.8]);NOEAR=np.setdiff1d(USED,EAR);NOEAR=NOEAR[B0[NOEAR,1]>6.6]
EARL=EAR[B0[EAR,0]>0];EARR=EAR[B0[EAR,0]<0];_p=B0[NOEAR];JAW=NOEAR[(_p[:,1]>7.04+(1.45-_p[:,2])*.42)&(_p[:,1]<8.35)&(_p[:,2]>.35)];CSET=np.concatenate([NOEAR,EARL,EARR,JAW]);CGR=np.concatenate([np.zeros(len(NOEAR)),np.ones(len(EARL)),np.full(len(EARR),2),np.full(len(JAW),3)])
def sid(n):return SEM[n[:-1]] if n[-1]=='+' else mr(SEM[n[:-1]]) if n[-1]=='-' else SEM[n]
def run(views,mac,out,iters=25,ereg=5.,wreg=5.,s=.26,rbf=.12,rounds=2,cont_w=1.):
    """views: dict(q=478 точек, lw=вес, pts={имя:(u,v,w)}, con=[(u,v,nx,ny,t_дм,w)], c0=(cx,cy), f=(начало,разброс), yaw, noexp)"""
    B=shape(mac)[:13380];A=np.stack([a for a,b in Q]+[b for a,b in Q]+QO);nQ=len(Q);nO=len(QO);nE=len(EXD);E=np.stack(EXD);S7=7+nE;n=nQ+nO
    for v in views:
        v['use']=np.array([k for k in range(468) if OK[k] and k not in v.get('skip',())]);u=v['use'];v['bc']=VB[u][...,None];v['PB']=(B[VI[u]]*v['bc']).sum(1);v['PA']=(A[:,VI[u]]*v['bc'][None]).sum(2);v['PE']=(E[:,VI[u]]*v['bc'][None]).sum(2)
        v['pi']=[sid(k) for k in v['pts']];v['pt']=np.array([p for p in v['pts'].values()],float);v['XB']=B[v['pi']];v['XA']=A[:,v['pi']];v['XE']=E[:,v['pi']]
        v['CB']=B[CSET];v['CA']=A[:,CSET];v['CE']=E[:,CSET];v['cn']=np.array(v['con'],float);v['sc']=np.ptp(v['q'][:,1])/200.
        f0=v['f'][0];eye=np.hypot(*(v['q'][33,:2]-v['q'][263,:2]));d0=f0*.62/max(eye/max(np.cos(v['yaw']),.5),1);cx,cy=v['c0'];g=v['q'][1,:2];v['cam0']=np.array([0,v['yaw'],0,(g[0]-cx)*d0/f0,-(g[1]-cy)*d0/f0,d0,f0]);v['S']=np.array([1,1,1,1,1,d0*.3,f0*v['f'][1]])
    def split(x):a=x[:nQ];return np.concatenate([np.clip(-a,0,None),np.clip(a,0,None),x[nQ:n]])
    def pr(P,c,v):
        p=(P-CN_)@Rot(c[:3]).T+np.array([c[3],c[4],0]);z=c[5]-p[:,2];cx,cy=v['c0'];return np.stack([cx+c[6]*p[:,0]/z,cy-c[6]*p[:,1]/z],1),z
    RT=[30.];rob=lambda r:np.sign(r)*np.where(np.abs(r)<RT[0],np.abs(r),RT[0]+np.log1p(np.clip(np.abs(r)-RT[0],0,None))*2)
    dv0=np.zeros((13380,3))
    def vres(y,k,v,d,full=0):
        c=v['cam0']+y[:7]*v['S'];e=y[7:];u=v['use']
        P=v['PB']+np.tensordot(k,v['PA'],1)+np.tensordot(e,v['PE'],1)+(d[VI[u]]*v['bc']).sum(1);p,_=pr(P,c,v);r1=rob((p-v['q'][u,:2])/v['sc'])*v['lw']
        X=v['XB']+np.tensordot(k,v['XA'],1)+np.tensordot(e,v['XE'],1)+d[v['pi']];x,_=pr(X,c,v);r2=rob((x-v['pt'][:,:2])/v['sc'])*v['pt'][:,2:3]*3
        C=v['CB']+np.tensordot(k,v['CA'],1)+np.tensordot(e,v['CE'],1)+d[CSET];q,z=pr(C,c,v);cn=v['cn'];T=cn[:,:2];N=cn[:,2:4];t=np.stack([-N[:,1],N[:,0]],1);rel=q[None]-T[:,None];tg=np.abs((rel*t[:,None]).sum(2));no=(rel*N[:,None]).sum(2);w=9*v['sc'];w=np.where(cn[:,6]==3,14*v['sc'],w)[:,None];no=np.where((tg<w)|np.isin(cn[:,6],(1,2))[:,None],no-np.where(np.isin(cn[:,6],(1,2)),0,1)[:,None]*.35*np.clip(tg-w*.5,0,None),-1e3);no=np.where(CGR[None]==cn[:,6][:,None],no,-1e4);m=no.max(1);ii=no.argmax(1);px=c[6]/z[ii];r3=rob((m+cn[:,4]*px*1.)/v['sc'])*cn[:,5]*2*cont_w
        r=np.concatenate([r1.ravel(),r2.ravel(),r3]);
        if full:return r,p,x,ii,m+cn[:,4]*px*1.,c
        return np.concatenate([r,e*ereg*EW,y[:3]*1.,y[6:7]*3])
    nv=len(views);X=np.zeros(n+nv*S7);lbv=np.concatenate([[-1.2,-1.4,-1.2,-9,-9,-2.6,-1.6],np.zeros(nE)]);ubv=np.concatenate([[1.2,1.4,1.2,9,9,5,3],np.ones(nE)]);lbs=np.concatenate([-np.ones(nQ),np.zeros(nO)]);ubs=np.concatenate([np.ones(nQ),np.ones(nO)*.6]);d=dv0
    seg=lambda j:slice(n+j*S7,n+(j+1)*S7);lb=np.concatenate([lbs]+[lbv]*nv);ub=np.concatenate([ubs]+[ubv]*nv)
    def full(x,d):
        k=split(x);return np.concatenate([vres(x[seg(j)],k,v,d) for j,v in enumerate(views)]+[x[:n]*wreg])
    def jac(x,d):
        # разреженность по видам: свои параметры влияют только на свой вид
        k=split(x);h=1e-4;R=[vres(x[seg(j)],k,v,d) for j,v in enumerate(views)];o=np.cumsum([0]+[len(r) for r in R]);J=np.zeros((o[-1]+n,len(x)))
        for a in range(n):
            y=x.copy();hh=h if y[a]+h<ub[a] else -h;y[a]+=hh;kk=split(y)
            for j,v in enumerate(views):J[o[j]:o[j+1],a]=(vres(x[seg(j)],kk,v,d)-R[j])/hh
            J[o[-1]+a,a]=wreg
        for j,v in enumerate(views):
            y0=x[seg(j)]
            for a in range(S7):y=y0.copy();hh=h if y[a]+h<ubv[a] else -h;y[a]+=hh;J[o[j]:o[j+1],n+j*S7+a]=(vres(y,k,v,d)-R[j])/hh
        return J
    X=np.clip(X,lb+1e-6,ub-1e-6)
    X[n:]=0.
    for j,v in enumerate(views):
        k=split(X);best=None
        for rx in(-.25,.2):
            y=np.zeros(S7);y[0]=rx;y[7:]=.05
            z_=least_squares(lambda c:vres(np.concatenate([c,y[7:]]),k,v,d)[:-nE],y[:7],bounds=(lbv[:7],ubv[:7]),x_scale='jac',max_nfev=40)
            0
            if best is None or z_.cost<best.cost:best=z_
        y[:7]=np.clip(best.x,lbv[:7]+1e-6,ubv[:7]-1e-6);y[7:]=.10;X[seg(j)]=y;print(v['n'],'камера',(v['cam0']+y[:7]*v['S']).round(2),flush=True)
    X[nQ:n]=.05
    CC=None;cfT=None
    for rd_ in range(rounds):
        RT[0]=[12.,6.,6.,5.][min(rd_,3)]
        s_=least_squares(full,X,jac=jac,bounds=(lb,ub),max_nfev=iters,x_scale='jac',args=(d,));X=s_.x;k=split(X);print('круг',rd_,'cost',round(s_.cost,1),flush=True)
        Vs=B+np.tensordot(k,A,1);Vd=Vs+d;NN=smoothN(Vd,BT);rows=[];tg_=[];wt=[]
        for j,v in enumerate(views):
            y=X[seg(j)];r,p,x,ii,cm,c=vres(y,k,v,d,1);R=Rot(c[:3]);u=v['use'];Pn=(Vs[VI[u]]*v['bc']).sum(1);nn=(NN[VI[u]]*v['bc']).sum(1);_,z=pr((Vd[VI[u]]*v['bc']).sum(1),c,v);fc=np.clip((nn@R.T)[:,2],0,1);g=c[6]/z
            def add(P,z,g,eu,ev,w):rows.append((P,g*R[0],g*R[1]));tg_.append((eu,ev));wt.append(w)
            e=v['q'][u,:2]-p
            for a in range(len(u)):add(Pn[a],z[a],g[a],e[a,0]/v['sc'],e[a,1]/v['sc'],v['lw']*fc[a]*.6)
            e=v['pt'][:,:2]-x;P2=Vs[v['pi']];_,z2=pr(Vd[v['pi']],c,v)
            for a in range(len(P2)):add(P2[a],z2[a],c[6]/z2[a],e[a,0]/v['sc'],e[a,1]/v['sc'],v['pt'][a,2]*3)
            _,z3=pr(Vd[CSET[ii]],c,v)
            for a in range(len(ii)):
                if abs(cm[a])/v['sc']>9:continue
                N=v['cn'][a,2:4];add(Vs[CSET[ii[a]]],z3[a],c[6]/z3[a],-cm[a]*N[0]/v['sc'],-cm[a]*N[1]/v['sc'],v['cn'][a,5]*1.6)
            for a in range(len(rows)-len(u)-len(P2)-len(ii) if 0 else 0):pass
            v['_n']=len(rows)
        # гладкое пространственное смещение, симметричное: d(p)=Σ φ(|p-c|)·w + зеркало
        PP=np.array([r[0] for r in rows]);G1=np.array([r[1] for r in rows]);G2=np.array([r[2] for r in rows]);tt=np.array(tg_);ww=np.array(wt);st=0
        sc=np.concatenate([[views[j]['sc']]*(views[j]['_n']-(views[j-1]['_n'] if j else 0)) for j in range(nv)]);G1/=sc[:,None];G2/=-sc[:,None]
        if CC is None:
            pos=np.concatenate([PP*[np.sign(1),1,1]]);pos[:,0]=np.abs(pos[:,0]);keep=[]
            for i in np.argsort(-ww):
                if all(((pos[i]-pos[j])**2).sum()>.075**2 for j in keep):keep.append(i)
            CC=pos[keep]
        M=np.array([-1,1,1.]);ph=lambda X_,s_=s:np.exp(-((X_[:,None]-CC[None])**2).sum(2)/s_**2);F1=ph(PP);F2=ph(PP*M);m=len(CC)
        # смещение: dx=(F1-F2)wx, dy=(F1+F2)wy, dz=(F1+F2)wz
        H1=np.concatenate([(F1-F2)*G1[:,:1],(F1+F2)*G1[:,1:2],(F1+F2)*G1[:,2:3]],1);H2=np.concatenate([(F1-F2)*G2[:,:1],(F1+F2)*G2[:,1:2],(F1+F2)*G2[:,2:3]],1)
        H=np.concatenate([H1*ww[:,None],H2*ww[:,None]]);prev=0 if cfT is None else H@cfT;y_=np.concatenate([tt[:,0]*ww,tt[:,1]*ww])+prev;K=ph(CC)+1e-6*np.eye(m);Kb=np.kron(np.diag([1.,1.,ZP]),K);px=1/.0045
        lam=rbf*px**2/ 100.;cf=np.linalg.solve(H.T@H+lam*Kb+1e-6*np.eye(3*m),H.T@y_);cfT=cf;w3=cf.reshape(3,m).T
        dV=lambda Y:(lambda a,b:np.stack([(a-b)@w3[:,0],(a+b)@w3[:,1],(a+b)@w3[:,2]],1))(ph(Y),ph(Y*M));hw=W2[:13380,4:5];d=np.zeros((13380,3));d[:]=dV(Vs)*hw
        print('  сдвиг макс мм',(np.linalg.norm(d,axis=1).max()*100).round(1),'центров',m)
        for j,v in enumerate(views):r,p,x,ii,cm,c=vres(X[seg(j)],k,v,d,1);print('  ',v['n'],'точки',np.hypot(*(p-v['q'][v['use'],:2]).T).mean().round(2)/v['sc'].round(3),'ручные',np.hypot(*(x-v['pt'][:,:2]).T).round(1).tolist(),'контур',np.abs(cm).mean().round(2),'худшие',[(int(v['cn'][a,0]),int(v['cn'][a,1]),round(float(cm[a]),1)) for a in np.argsort(-np.abs(cm))[:5]],'sc',v['sc'].round(2),flush=True)
    s_=least_squares(full,X,jac=jac,bounds=(lb,ub),max_nfev=8,x_scale='jac',args=(d,)) if 0 else None
    C2=np.concatenate([CC,CC*M]);cf2=np.concatenate([w3,w3*[-1,1,1]]);np.savez(out+'.rbf.npz',C=C2,cf=cf2,s=s)
    tg={}
    for a_,(p_,a,b) in enumerate(NM):
        w=X[a_]
        if abs(w)>.02:
            nn=p_%(b if w>0 else a)
            for m_ in([nn.replace('#','l'),nn.replace('#','r')] if '#' in nn else [nn]):tg[m_]=round(abs(float(w)),3)
    for a_,nn in enumerate(ONE):
        if X[nQ+a_]>.02:tg[nn]=round(float(X[nQ+a_]),3)
    cams={};res={}
    for j,v in enumerate(views):
        y=X[seg(j)];c=v['cam0']+y[:7]*v['S'];ex={EXN[a]:round(float(y[7+a]),2) for a in range(nE) if y[7+a]>.06};cams[v['n']]=dict(cam=c.tolist(),c0=v['c0'],expr=ex);res[v['n']]=(Vs+d+np.tensordot(y[7:],E,1),c);print(v['n'],c.round(2),sorted(((b_,a_.split('/')[-1]) for a_,b_ in ex.items()),reverse=1)[:5])
    json.dump(dict(tg=tg,cams=cams),open(out+'.json','w'),ensure_ascii=False,indent=0);np.savez(out+'.mv.npz',V=Vs+d,X=X,**{k_:v_[0] for k_,v_ in res.items()});return Vs+d,res,views,pr
