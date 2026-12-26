# лица без фото: черты персонажа те же, но форма и мимика с моделей сканов вместо угловатой сетки
import sys;NAMES=sys.argv[1].split(',');sys.argv=['x']
from rings import *
import scipy.sparse as sp,scipy.sparse.linalg as sl
from scipy.interpolate import RBFInterpolator
os.environ['NAT0']='1'
import make as MK
RG=np.load('reg2.npz');use,T,dat,IX,BC,inn=[RG[k] for k in('use','T','dat','IX','BC','inn')];n=len(use);mp=-np.ones(13380,int);mp[use]=np.arange(n)
e=np.unique(np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),axis=1),axis=0);W=sp.coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(n,n));W=(W+W.T).tocsr();dg=np.array(W.sum(1)).ravel();Lp=sp.diags(1/dg)@W-sp.eye(n);LL=(Lp.T@Lp).tocsr()
b0=B0[use];low=np.clip((6.95-b0[:,1])/.12,0,1);wd=np.where(dat,1e2*(1-low)**2,0)+1e-5+low*3e-3;fac=sl.splu((sp.diags(wd)+LL).tocsc())
ext=lambda D:np.stack([fac.solve(np.where(dat,wd*D[:,k],0)) for k in range(3)],1)
bar=lambda X:(X[IX]*BC[...,None]).sum(1)
hw=W2[:,3]+W2[:,4];FQ=BA['faceVerts'].reshape(-1,4).astype(np.int64);FQ=FQ[(FQ<13380).all(1)];HQ=FQ[(hw[FQ].min(1)>.3)&(B0[FQ][:,:,1].min(1)>6.75)];HA=adj(HQ);VF=collections.defaultdict(set)
for i_,f_ in enumerate(HQ):
    for v_ in f_:VF[int(v_)].add(i_)
def loop_(s0):
    c=sorted(HA[s0],key=lambda j:-abs(B0[j,0]-B0[s0,0])/np.linalg.norm(B0[j]-B0[s0]))[0];o=[s0,c]
    while 1:
        p,x=o[-2],o[-1];c=[y for y in HA[x] if y!=p and not (VF[y]&VF[p]&VF[x])];assert len(c)==1
        if c[0]==s0:return [int(q) for q in o]
        o.append(c[0])
RIMS={}
for sg,s0 in((1,6785),(-1,int(MR[6785]))):
    o=loop_(s0);i0=int(np.argmin(B0[o][:,0]*sg));o=o[i0:]+o[:i0];i1=int(np.argmax(B0[o][:,0]*sg));a1,b1=o[:i1+1],[o[0]]+o[i1:][::-1];U_,D_=(a1,b1) if B0[a1][:,1].mean()>B0[b1][:,1].mean() else (b1,a1);q_='L' if sg>0 else 'R';RIMS['rim'+q_+'u']=np.array(U_);RIMS['rim'+q_+'d']=np.array(D_)
# сторона губ для смыкания
def flood_side():
    up_=[i for i in loop_(455) if B0[i,1]>7.53];dn_=[i for i in loop_(492) if B0[i,1]<7.47];D_={};q=collections.deque()
    for i,k in [(i,1) for i in up_]+[(i,-1) for i in dn_]:D_[i]=k;q.append(i)
    while q:
        x=q.popleft()
        for y in HA[x]:
            if y not in D_:D_[y]=D_[x];q.append(y)
    return np.array([D_.get(int(i),0) for i in use])
sdv=flood_side();near=(np.abs(b0[:,1]-7.5)<.14)&(np.abs(b0[:,0])<.33)&(b0[:,2]>1.25);iL,iR=mp[10405],mp[int(MR[10405])]
def close(V):
    V=V.copy()
    for _ in range(3):
        U=np.where(near&(sdv>0)&(b0[:,2]>1.42))[0];Lw=np.where(near&(sdv<0)&(b0[:,2]>1.42))[0];xs=np.linspace(V[iR,0]+.02,V[iL,0]-.02,25);g=[];yc=[]
        for x in xs:
            u_=U[np.abs(V[U,0]-x)<.028];l_=Lw[np.abs(V[Lw,0]-x)<.028];ok=len(u_) and len(l_);yu=V[u_,1].min() if ok else 0;yl=V[l_,1].max() if ok else 0;g.append(min(.03,max(0,yu-yl+.006)) if ok else 0.);yc.append(yl if ok else (V[iL,1]+V[iR,1])/2)
        g=np.convolve(np.pad(g,2,'edge'),np.ones(5)/5,'valid');G_=np.interp(V[:,0],xs,g,left=0,right=0);w_=np.exp(-((V[:,1]-np.interp(V[:,0],xs,yc))/.085)**2)*(np.abs(b0[:,0])<.42)*(b0[:,2]>1.1);V[:,1]-=sdv*w_*G_*np.where(sdv>0,.45,.6)
    return V
JE={s_:JT[f'eye.{s_}____head'] for s_ in'LR'};IBR={'L':(21451,22221),'R':(23021,23791)}
ALLID=IID.reshape(100,-1)
def solve_id(V,lam,wt):
    """коэффициенты внешности и положение: V = sR(N+Σc·ID)+t на точках соответствия"""
    c=np.zeros(100);M_=np.where(dat&(wt>0))[0];w=wt[M_];Nb=bar(IN)[M_];Ib=np.einsum('kvij,vi->kvj',IID[:,IX[M_]],BC[M_])
    for it in range(12):
        X=Nb+np.tensordot(c,Ib,1);Y_=V[M_];mx=(X*w[:,None]).sum(0)/w.sum();my=(Y_*w[:,None]).sum(0)/w.sum();U,S,Vt=np.linalg.svd(((Y_-my)*w[:,None]).T@(X-mx));Dg=np.diag([1,1,np.sign(np.linalg.det(U@Vt))]);R=U@Dg@Vt;s=(S*np.diag(Dg)).sum()/(w[:,None]*(X-mx)**2).sum();t=my-s*R@mx
        A=np.einsum('kvi,ji->kvj',Ib,R)*s*100;A=(A*np.sqrt(w)[None,:,None]).reshape(100,-1);r=((Y_-(s*Nb@R.T+t))*100*np.sqrt(w)[:,None]).ravel();c=np.linalg.solve(A@A.T+lam*np.eye(100),A@r)
    res=np.linalg.norm(Y_-(s*(Nb+np.tensordot(c,Ib,1))@R.T+t),axis=1)*100;return c,s,R,t,res
E=lambda d:sum((IE[IEN.index(k)].astype(float)*v for k,v in d.items()),np.zeros((26719,3)))
REST={'vika':dict(sm=.22,bl=.06),'nadya':dict(sm=.26,bl=.02),'yana':dict(sm=.12,bl=.10),'dream':dict(sm=.10,bl=.08),'roma':dict(sm=.20,bl=.04),'dyusha':dict(sm=.26,bl=.02),'batya':dict(sm=.0,bl=.10,fr=.15),'grom':dict(sm=.0,bl=.08,fr=.25,bd=.35),'rival':dict(sm=.05,bl=.08,bd=.2),'cop':dict(sm=.0,bl=.06,bd=.15),'sasha':dict(sm=.05,bl=.06)}
if __name__=='__main__':
    pics=[]
    for nm in NAMES:
        o=MK.C[nm];tg={k:v for k,v in o['tg'].items() if 'expression' not in k};F0_=shape({**o['mac'],**tg});V=F0_[:13380][use]
        wt=np.where((b0[:,1]>7.0),1.,0)*np.where((np.abs(b0[:,0])>.74)&(b0[:,2]<.8),.15,1.)*np.where((b0[:,2]>1.1)&(b0[:,1]<8.7),2.2,.6)
        c,s,R,t,res=solve_id(V,float(o.get('nlam',45.)),wt);tr=lambda X:s*X@R.T+t;N_=IN+np.tensordot(c,IID,1);r_=REST.get(nm,dict(sm=.08,bl=.05));rs={'mouthSmile_L':r_['sm'],'mouthSmile_R':r_['sm']*.85,'eyeBlink_L':r_['bl'],'eyeBlink_R':r_['bl'],'eyeSquint_L':.08,'eyeSquint_R':.08,'mouthFrown_L':r_.get('fr',0),'mouthFrown_R':r_.get('fr',0),'browDown_L':r_.get('bd',0),'browDown_R':r_.get('bd',0)};X=tr(N_+E(rs));Rz=np.where(dat[:,None],V-bar(tr(N_)),0.);dd=np.linalg.norm(Rz,axis=1);Rz*=np.clip(.05/np.maximum(dd,1e-6),0,1)[:,None];ct_=np.where(dat&(b0[:,2]>.6)&(b0[:,1]>6.95)&(np.abs(b0[:,0])<.72))[0];from scipy.spatial import cKDTree as KT
        kt=KT(V[ct_]);dk,ik=kt.query(V,k=60);wk=np.exp(-(dk/.16)**2);sm_=(Rz[ct_[ik]]*wk[...,None]).sum(1)/np.maximum(wk.sum(1),1e-3)[:,None]*np.clip(wk.sum(1)/3,0,1)[:,None];kp=dict(batya=.8,grom=.35).get(nm,0.);Xb=bar(X)+sm_*.55*(1-kp)+Rz*kp*np.where((np.abs(b0[:,1]-8.21)<.10)&(np.abs(np.abs(b0[:,0])-.31)<.2)&(b0[:,2]>1.),.25,1.)[:,None]*np.where((np.abs(b0[:,1]-7.5)<.09)&(np.abs(b0[:,0])<.3)&(b0[:,2]>1.2),.35,1.)[:,None];Vr=V+ext(Xb-V);Vr=close(Vr)
        print(nm,'|c| СКО',round(float(np.sqrt((c**2).mean())),2),'макс',round(float(np.abs(c).max()),1),'отличие от старой формы мм: среднее',res.mean().round(2),'макс',res.max().round(1),flush=True)
        dU=Vr-V;ss_=np.random.default_rng(0).permutation(n)[:900];rb=RBFInterpolator(V[ss_],dU[ss_],kernel='thin_plate_spline',smoothing=1e-3,neighbors=60);oth=np.setdiff1d(np.where(hw>.02)[0],use);D=np.zeros_like(F0_);Bf=shape(MS(.5,.5));fy=np.clip((Bf[oth][:,1]-6.55)/.3,0,1)[:,None];D[oth]=rb(F0_[oth])*fy*np.clip(hw[oth]*1.2,0,1)[:,None];lw=np.clip((b0[:,1]-6.72)/.18,0,1)[:,None];D[use]=dU*lw
        for q in'LR':
            a,b=IBR[q];Q=tr(N_)[a:b];A_=np.c_[2*Q,np.ones(len(Q))];so=np.linalg.lstsq(A_,(Q**2).sum(1),rcond=None)[0];cc_=so[:3];rr=math.sqrt(so[3]+cc_@cc_);cm=F0_[JE[q]].mean(0);q_=oth[np.linalg.norm(F0_[oth]-cm,axis=1)<.185];D[q_]=cc_-cm+(F0_[q_]-cm)*(rr/.1520-1)
        E1=lambda d:ext(bar(s*E(d)@R.T));CTM={}
        def two(k,f):CTM[k+'L']=E1(f('L'));CTM[k+'R']=E1(f('R'))
        two('smile',lambda q:{'mouthSmile_'+q:1.,'cheekSquint_'+q:.35,'mouthDimple_'+q:.15});two('blink',lambda q:{'eyeBlink_'+q:1.02-r_['bl']*.6});two('wide',lambda q:{'eyeWide_'+q:1.});two('squint',lambda q:{'eyeSquint_'+q:.8,'cheekSquint_'+q:.5});two('browDn',lambda q:{'browDown_'+q:1.});two('browOut',lambda q:{'browOuterUp_'+q:1.});two('browIn',lambda q:{'browInnerUp_'+q:1.});two('browUp',lambda q:{'browOuterUp_'+q:.8,'browInnerUp_'+q:.8});two('sneer',lambda q:{'noseSneer_'+q:1.});two('nostril',lambda q:{'noseSneer_'+q:.35});two('frown',lambda q:{'mouthFrown_'+q:1.});two('stretch',lambda q:{'mouthStretch_'+q:1.});two('upper',lambda q:{'mouthUpperUp_'+q:1.});two('lower',lambda q:{'mouthLowerDown_'+q:1.})
        CTM.update(jaw=E1({'jawOpen':1.}),pucker=E1({'mouthPucker':1.}),funnel=E1({'mouthFunnel':1.}),press=E1({'mouthPress_L':1.,'mouthPress_R':1.}),shrug=E1({'mouthShrugLower':.8,'mouthShrugUpper':.6}))
        O=f'/home/claude/like/n_{nm}';np.savez_compressed(O+'.ct.npz',use=use,inn=use[inn],**RIMS,**CTM);np.savez(O+'.d.npz',d=D.astype(np.float32))
        pics.append(np.vstack([clay([(V,T,(.75,.6,.52))],[(18,0,(0,V[mp[SEM['prn']],1]+.05,1),1.75)],None,W=300,H=370),clay([(Vr,T,(.75,.6,.52))],[(18,0,(0,V[mp[SEM['prn']],1]+.05,1),1.75)],None,W=300,H=370)]))
    cv2.imwrite('/tmp/nat.jpg',np.hstack(pics),[1,88])
