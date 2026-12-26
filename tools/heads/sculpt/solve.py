# Общая форма головы сразу по 11 снимкам: точки, линии, контуры лица и носа, свет по снимкам (форма из теней). Топология и UV не меняются
import sys,os,json,ctypes,math,time,numpy as np,cv2,torch
import torch.nn.functional as Fn
import ann as A
torch.set_num_threads(2);F32=np.float32;OUT=sys.argv[1] if len(sys.argv)>1 else '/home/claude/hp/s1.npz';PH=int(os.environ.get('PH','1'));IT=int(os.environ.get('IT','1400'))
M=np.load('/home/claude/hp/mesh.npz');u=M['u'];n=len(u);t1=M['t1'];nP=int(M['Sshape'][0]);V0=M['V'][u];LEP=np.load(os.environ['BASE'])['d'] if os.environ.get('BASE') else 0;INC=np.load(os.environ['INC']) if os.environ.get('INC') else None;V0=(INC['V'] if INC is not None else V0)+LEP;VS=A.VS;PD=A.PD;CN=torch.tensor([0,7.9,.6]);T=lambda a:torch.tensor(np.asarray(a),dtype=torch.float32)
S1=torch.sparse_coo_tensor(np.stack([M['Sr'],M['Sc']]),M['Sv'].astype(F32),(nP,n)).coalesce().to_sparse_csr();P0=(S1@T(V0)).numpy()
mvz=np.load('/tmp/bk/like_1225/hero4.mv.npz');J=json.load(open('/tmp/bk/like_1225/hero4.json'))['cams'];ct=np.load('/tmp/bk/like_1225/hero4.ct.npz');full=np.zeros((13380,3),F32)
def onu(d):full[:]=0;full[ct['use']]=d;return full[u].copy()
CN_=[k for k in ct.files if k not in('use','inn') and not k.startswith('rim')];B_=torch.stack([T(onu(ct[k])) for k in CN_]) # мимика
iu=np.zeros(13380,int);iu[u]=np.arange(n)
# --- сглаживание по сетке
Q=M['Q'];e=np.unique(np.sort(np.stack([Q,np.roll(Q,-1,1)],2).reshape(-1,2),1),axis=0);W=np.zeros((n,n),F32);W[e[:,0],e[:,1]]=1;W[e[:,1],e[:,0]]=1;dg=W.sum(1);L=torch.tensor(np.eye(n,dtype=F32)-W/np.maximum(dg,1)[:,None]);Lsp=L.to_sparse_csr();inv=lambda l:torch.linalg.inv(torch.eye(n)+l*L)
inn=np.isin(u,ct['use'][:0].tolist()+ct['inn'].tolist());outr=np.where(~inn)[0]
from scipy.spatial import cKDTree as _KT
_d,_j=_KT(V0[outr]).query(V0[inn],k=6);_w=1/(_d+.004)**2;_w/=_w.sum(1,keepdims=True);KI=np.zeros((n,n),F32);KI[outr,outr]=1;_r=np.where(inn)[0]
for _a in range(6):KI[_r,outr[_j[:,_a]]]+=_w[:,_a]
W[inn]=0;W[:,inn]=0;dg=W.sum(1);L=torch.tensor(np.diag((dg>0).astype(F32))-W/np.maximum(dg,1)[:,None]);Lsp=L.to_sparse_csr();KI=T(KI);M1=KI@inv(12.);M2=KI@inv(120.);print('внутренних точек',inn.sum())
b0=np.zeros((13380,3));b0[np.load('/home/claude/hp/probe.npz')['use']]=np.load('/home/claude/hp/probe.npz')['b0'];b0=b0[u];ss=lambda a,b,x:(lambda k:k*k*(3-2*k))(np.clip((x-a)/(b-a),0,1))
yv=V0[:,1];zv=V0[:,2];ax=np.abs(V0[:,0]);fz=ss(6.75,7.0,yv);FR=T(fz)[:,None] # шею снизу не двигаем
mE=T(np.clip(ss(8.02,7.66,yv)*ss(.3,.9,zv)+ss(8.12,8.2,yv)*ss(8.75,8.5,yv)*ss(.9,1.2,zv)*.6,0,1)*fz)[:,None]
_z=lambda A:torch.where(A.abs()<1e-7,torch.zeros_like(A),A);eJ=torch.tensor(np.where(mE.numpy()[:,0]>1e-3)[0]);M1=_z(M1);M2s=_z(M2[eJ][:,eJ]);del M2;ef=lambda q:torch.zeros(n,3).index_copy(0,eJ,M2s@q[eJ]);print('своё поле, точек',len(eJ))
eyel=(np.abs(ax-.31)<.24)&(np.abs(yv-8.21)<.13)&(zv>1.0)
# --- наблюдения
an=A.load();pt={};LP_=np.load('/home/claude/hp/lips.npz')
def cl(k):
    j=iu[LP_[k]];return T(np.stack([j,j,j],1)).long(),T(np.tile([1.,0,0],(len(j),1)))
pp=lambda k:(T(M['p_'+k+'_i']).long(),T(M['p_'+k+'_w']));cc=lambda k:(T(M['c_'+k+'_i']).long(),T(M['c_'+k+'_w']))
for v in VS:
    o={};ks=list(A.P[v]);o['pi']=torch.cat([pp(k)[0] for k in ks]);o['pw']=torch.cat([pp(k)[1] for k in ks]);o['pt']=T([A.P[v][k][:2] for k in ks]);o['pW']=T([A.P[v][k][2] for k in ks]);o['cv']={}
    for k in sorted(set(q[0] for q in A.C[v])):i,w=cl(k) if k in LP_.files else cc(k);o['cv'][k]=(i,w,T([q[1:3] for q in A.C[v] if q[0]==k]),T([q[3] for q in A.C[v] if q[0]==k]))
    o['J']=T(an[v]['J']);o['N']=T(np.concatenate([an[v][z_] for z_ in 'NB' if z_ in an[v]])) if ('N' in an[v] or 'B' in an[v]) else None
    o['E']={sd:T(an[v]['E'+sd]) for sd in '+-' if 'E'+sd in an[v]};o['H']=T(an[v]['H']) if 'H' in an[v] else None
    q=np.load(A.D+f'lm_{v}.npy');P=(P0[M['mp_i']]*M['mp_w'][...,None]).sum(1);o['mk']=(T(M['mp_i']).long(),T(M['mp_w']),T(q[M['mp_k'],:2]));pt[v]=o
ks_={v:list(A.P[v]) for v in VS}
isJ=(np.abs(P0[:,0])<.80)&(P0[:,1]>6.95)&(P0[:,1]<8.35)&(P0[:,2]>.15)&(M['inn1']<.3);isJ&=~((P0[:,1]<7.08)&(P0[:,2]<.95));isN=(np.abs(P0[:,0])<.26)&(P0[:,1]>7.775)&(P0[:,1]<8.32)&(P0[:,2]>1.40)&~((P0[:,1]<7.83)&(P0[:,2]<1.62)&(np.abs(P0[:,0])<.05))&(M['inn1']<.3);jI=torch.tensor(np.where(isJ)[0][::2]);nI=torch.tensor(np.where(isN)[0]);print('контурных точек',len(jI),len(nI))
_b=S1@T(b0.astype(F32));_b=_b.numpy();isE={sd:torch.tensor(np.where((_b[:,0]*(1 if sd=='+' else -1)>.755)&(_b[:,2]<.82)&(_b[:,1]>7.4)&(_b[:,1]<8.62))[0]) for sd in '+-'};_h=np.where((P0[:,1]>8.25)&((P0[:,2]<1.05)|(P0[:,1]>8.95))&~((np.abs(_b[:,0])>.755)&(_b[:,2]<.82)&(_b[:,1]<8.62)))[0][::2];hI=torch.tensor(_h);hT=T((5.+8.*ss(8.75,9.2,P0[_h,1]))*.01)[:,None];print('уши',len(isE['+']),len(isE['-']),'волосы',len(_h))
def Rot(r):
    c,s=torch.cos(r),torch.sin(r);o=torch.ones(());z=torch.zeros(());Z=torch.stack([c[2],-s[2],z,s[2],c[2],z,z,z,o]).view(3,3);X=torch.stack([o,z,z,z,c[0],-s[0],z,s[0],c[0]]).view(3,3);Y=torch.stack([c[1],z,s[1],z,o,z,-s[1],z,c[1]]).view(3,3);return Z@X@Y
def proj(X,c,c0):
    R=Rot(c[:3]);p=(X-CN)@R.T+torch.stack([c[3],c[4],torch.zeros(())]);z=c[5]-p[:,2];return torch.stack([c0[0]+c[6]*p[:,0]/z,c0[1]-c[6]*p[:,1]/z],1),z,R,p
cam0={}
for v in VS:
    if v in J:cam0[v]=np.array(J[v]['cam'],F32);continue
    from scipy.optimize import least_squares
    i,w,q=pt[v]['mk'];P=(P0[i.numpy()]*w.numpy()[...,None]).sum(1);q=q.numpy();best=None;d0=dict(mas=6.6,ada=9.,tig=6.)[v]
    for ry in(-.6,0,.6):
        f0=PD[v]*d0/.62;S=np.array([1,1,1,1,1,1.,300.]);cx=np.array(A.C0[v],float);x0=np.array([.2,ry,0,(q.mean(0)[0]-cx[0])*d0/f0,-(q.mean(0)[1]-cx[1])*d0/f0,d0,f0])
        f=lambda y:np.r_[(proj(T(P),T(y*S),cx)[0].numpy()-q).ravel()/PD[v]*100,(y[5]-d0)*20];r=least_squares(f,x0/S,diff_step=1e-3)
        if best is None or r.cost<best.cost:best=r
    cam0[v]=(best.x*S).astype(F32);print(v,'камера',cam0[v].round(2),'сетка лица, %',np.sqrt(2*best.cost/len(q)).round(2))
R0_={v:T(mvz[v][u]-mvz['V'][u]) if v in mvz.files else torch.zeros(n,3) for v in VS}
CS=T([1,1,1,10,10,10,100.])*.01 # шаг камеры
if INC is not None: # правка поверх готового решения: позы и камеры из него, ищутся только поправки
    for v in VS:R0_[v]=T(INC['v_'+v]-INC['V']);cam0[v]=INC['cam_'+v].astype(F32)
F1_=1. if INC is not None else FR
p=dict(D=torch.zeros(n,3),**{'c_'+v:torch.zeros(7) for v in VS},**{'x_'+v:torch.zeros(len(CN_)) for v in VS},**{'e_'+v:torch.zeros(n,3) for v in VS});p['eL'],p['eR']=torch.zeros(3),torch.zeros(3)
if os.environ.get('WARM'):
    _w=np.load(os.environ['WARM']);_D=T(_w['D'])*100/FR.clamp_min(.05)*(FR>.05);p['D']=(_D+12.*(L@_D))*T((~inn).astype(F32))[:,None]
    for v in VS:p['x_'+v]=T(_w['x_'+v]);cam0[v]=_w['cam_'+v].astype(F32);p['e_'+v]=T(_w['pe_'+v]) if 'pe_'+v in _w.files else p['e_'+v]
    p['eL'],p['eR']=T(_w['eL']),T(_w['eR'])
if INC is not None:p['eL'],p['eR']=T(INC['eL']),T(INC['eR'])
[t.requires_grad_() for t in p.values()]
old={v:v in J for v in VS}
def geom(v,D):
    x=p['x_'+v];x=torch.clamp(x,0,1.) if not old[v] else x*.5;return T(V0)+D+R0_[v]*F1_+torch.einsum('k,kij->ij',x,B_)*FR+ef(p['e_'+v])*mE*.01
cam=lambda v:T(cam0[v])+p['c_'+v]*CS
hub=lambda r,k=3.:torch.where(r.abs()<k,r*r,k*(2*r.abs()-k))
def bary(P,i,w):return (P[i]*w[...,None]).sum(1)
def curve_d(x,q): # расстояние поперёк линии
    a,b=x[:-1],x[1:];e_=b-a;tt=(((q[:,None]-a)*e_).sum(2)/(e_**2).sum(1).clamp_min(1e-9)).clamp(0,1);d=((a+tt[...,None]*e_-q[:,None])**2).sum(2);j=d.argmin(1);return torch.sqrt(d[torch.arange(len(q)),j]+1e-6)
def sil(x,C,px,w): # самый наружный участок сетки вдоль нормали контура
    T_,N_=C[:,:2],C[:,2:];t=torch.stack([-N_[:,1],N_[:,0]],1);rel=x[None]-T_[:,None];tg=(rel*t[:,None]).sum(2).abs();no=(rel*N_[:,None]).sum(2)
    with torch.no_grad():s=torch.where(tg<w*px,no-.45*(tg-w*.35*px).clamp_min(0),torch.full_like(no,-1e4));k=torch.topk(s,3,1);ww=torch.softmax((k.values-k.values[:,:1])/(px*.15),1)
    return (no.gather(1,k.indices)*ww).sum(1)
t1T=torch.tensor(t1).long()
def normals(P):
    a,b,c=P[t1T[:,0]],P[t1T[:,1]],P[t1T[:,2]];f=torch.linalg.cross(b-a,c-a);N=torch.zeros_like(P).index_add(0,t1T[:,0],f).index_add(0,t1T[:,1],f).index_add(0,t1T[:,2],f);return Fn.normalize(N,dim=1)
def sh(N):x,y,z=N[:,0],N[:,1],N[:,2];return torch.stack([torch.ones_like(x),x,y,z,x*y,x*z,y*z,x*x-y*y,3*z*z-1],1)
# --- снимки для света
lib=ctypes.CDLL('/home/claude/assets/people/librast.so');PT=lambda q,k:q.ctypes.data_as(ctypes.POINTER(k))
def depth(x,z,W_,H_):
    o=np.argsort(-z[t1].mean(1));tt=np.ascontiguousarray(t1[o].astype(np.int32));ui=np.ascontiguousarray(x[tt].reshape(-1,2).astype(F32));at=np.ascontiguousarray(z[:,None].astype(F32));out=np.full((H_,W_,1),99.,F32);mk=np.zeros((H_,W_),np.uint8);lib.rast(PT(ui,ctypes.c_float),PT(tt,ctypes.c_int),len(tt),PT(at,ctypes.c_float),1,PT(out,ctypes.c_float),PT(mk,ctypes.c_ubyte),W_,H_);return out[...,0]
os.environ['WHO']='hr';sys.path.insert(0,'/home/claude/like');import mk_hr
MSK=dict(mk_hr.MASK,ruk=[[(214,196),(360,196),(360,330),(236,318),(217,290),(214,240)]],mas=[[(140,362),(230,366),(290,372),(330,385),(362,402),(362,445),(140,445)]],noc=[[(0,0),(400,0),(400,142),(345,148),(250,140),(180,162),(140,185),(100,230),(0,230)]],ada=[[(0,0),(480,0),(480,250),(312,250),(268,240),(230,226),(190,232),(165,262),(150,300),(0,300)]],tig=[[(0,0),(462,0),(462,768),(0,768)]],div=[[(0,0),(450,0),(450,185),(196,185),(120,180),(70,190),(52,230),(50,290),(0,300)]])
VW=dict(cve=1.,kur=.45,mur=.8,kus=.55,ruk=.9,div=.6,noc=.5,mas=.6,ada=.12,tig=.12,sun=.1);IM={}
for v in VS:
    I=cv2.imread(A.D+f'im_{v}.png');H_,W_=I.shape[:2];s=PD[v]/62*1.0;g=cv2.GaussianBlur(I,(0,0),max(s,.5)).astype(F32)/255;m=np.zeros((H_,W_),np.uint8);[cv2.fillPoly(m,[np.array(q,np.int32)],255) for q in MSK.get(v,[])];m=1-cv2.GaussianBlur(cv2.dilate(m,np.ones((3,3))),(0,0),s).astype(F32)/255
    G=g[...,1];lin=np.where(G<=.04045,G/12.92,((G+.055)/1.055)**2.4);sat=ss(.99,.93,g[...,1])*ss(.02,.05,G);IM[v]=(T(np.log(np.maximum(lin,.003)))[None,None],m*sat,H_,W_)
smp=lambda I,x,H_,W_:Fn.grid_sample(I,torch.stack([(x[:,0]+.5)/W_*2-1,(x[:,1]+.5)/H_*2-1],1)[None,None],mode='bilinear',padding_mode='border',align_corners=False)[0,0,0]
P0t=T(P0);axP=np.abs(P0[:,0]);yP,zP=P0[:,1],P0[:,2];skin=ss(6.98,7.12,yP)*ss(.35,.6,zP)*(M['inn1']<.3)*(1-((np.abs(axP-.31)<.19)&(np.abs(yP-8.215)<.075)&(zP>1.)))*(1-ss(8.62,8.74,yP)*1.)*(axP<.78)
lipm=((axP<.30)&(np.abs(yP-7.50)<.115)&(zP>1.25));brm=((axP>.06)&(axP<.62)&(np.abs(yP-8.40)<.10)&(zP>.9));nosm=((axP<.17)&(np.abs(yP-7.79)<.06)&(zP>1.45));kph=torch.tensor((skin*np.where(lipm|brm|nosm,.25,1.)).astype(F32))
AO=None;gam=torch.ones(len(VS));lt=[None]*len(VS);alb=torch.zeros(nP);WT=[None]*len(VS)
def relight(D):
    global alb
    with torch.no_grad():
        LI=[];Ns=[]
        for j,v in enumerate(VS):
            P=S1@geom(v,D);x,z,R,pc=proj(P,cam(v),A.C0[v]);N=normals(P)@R.T;I,m,H_,W_=IM[v];d=torch.stack([-pc[:,0],-pc[:,1],z],1);f=(N*Fn.normalize(d,dim=1)).sum(1).numpy();k=2 if max(H_,W_)<900 else 1;zb=depth((x.numpy()+.5)*k,z.numpy(),W_*k,H_*k);xi=(x.numpy()+.5)*k;ix=np.clip(xi.astype(int),0,[W_*k-1,H_*k-1]);vis=z.numpy()<cv2.erode(zb,np.ones((3,3)))[ix[:,1],ix[:,0]]+.05
            mm=cv2.remap(m,x.numpy()[:,0].astype(F32)[None],x.numpy()[:,1].astype(F32)[None],cv2.INTER_LINEAR)[0];w=torch.tensor((vis*mm*ss(.15,.55,f)*VW[v]).astype(F32))*kph;LI.append(smp(I,x,H_,W_));Ns.append(N);WT[j]=w
        for r in range(4):
            num=torch.zeros(nP);den=torch.full((nP,),.02)
            for j,v in enumerate(VS):
                # свет: восемь сглаженных составляющих, устойчиво к отброшенным теням
                Bn=sh(Ns[j]);y=LI[j]-alb;w=WT[j].clone();c=torch.zeros(9) if lt[j] is None else lt[j]
                for _ in range(6):
                    if _>0 or lt[j] is not None:rr=y-Bn@c;w=WT[j]/(1+(rr/.18)**2)
                    c=torch.linalg.solve(Bn.T@(Bn*w[:,None])+torch.diag(T([1e-3]+[.4]*3+[2.]*5)),Bn.T@(w*y))
                lt[j]=c;rr=LI[j]-Bn@c;ww=WT[j]/(1+((rr-alb)/.25)**2);num+=ww*rr;den+=ww
            alb=num/den;alb=alb-(alb*kph).sum()/kph.sum()
        return [float((w*(l-sh(N)@c-alb).abs()).sum()/w.sum().clamp_min(1e-3)) for w,l,N,c in zip(WT,LI,Ns,lt)]
def loss(it,ph,full=0):
    D=(M1@p['D'])*FR*.01;L_=0;tab={};GV=[]
    for j,v in enumerate(VS):
        o=pt[v];c=cam(v);g_=geom(v,D);GV.append(g_);P=S1@g_;x,z,R,_=proj(P,c,A.C0[v]);k=100./PD[v];b=bary(x,o['pi'],o['pw']);r=(b-o['pt'])*k;wv=dict(tig=.35,ada=.8,sun=.8).get(v,1.);l=(o['pW'][:,None]*hub(r)).sum();rp=r.norm(dim=1);rc=[]
        for kk,(i,w,q,W_) in o['cv'].items():d=curve_d(bary(x,i,w),q)*k;l=l+(W_*hub(d)).sum()*(.9);rc.append((kk,d))
        s=sil(x[jI],o['J'],PD[v]/100,16.)*k;l=l+hub(s).sum()*.55;sn=None
        if o['N'] is not None:sn=sil(x[nI],o['N'],PD[v]/100,9.)*k;l=l+hub(sn).sum()*.9
        se=[]
        for sd,Ce in o['E'].items():e_=sil(x[isE[sd]],Ce,PD[v]/100,9.)*k;l=l+hub(e_).sum()*.5;se.append(e_)
        if o['H'] is not None:
            with torch.no_grad():Nh=normals(P)[hI]
            xh=proj(P[hI]+Nh*hT,c,A.C0[v])[0];sh_=sil(xh,o['H'],PD[v]/100,16.)*k;l=l+hub(sh_).sum()*.3
        i,w,q=o['mk'];l=l+hub((bary(x,i,w)-q)*k,2.).sum()*(.010 if old[v] else .03);L_=L_+l*wv
        if ph:
            N=normals(P)@R.T;rr=smp(IM[v][0],x,*IM[v][2:])-sh(N)@lt[j]-alb;L_=L_+(WT[j]*(rr/.10)**2/(1+(rr/.30)**2).detach()).sum()*ph
        cp=p['c_'+v];L_=L_+(cp[:5]**2).sum()*.02+((c[5]-cam0[v][5])/(1.0 if old[v] else 1.4))**2*4+((c[6]/c[5]-cam0[v][6]/cam0[v][5])/30)**2;xx=p['x_'+v];L_=L_+(xx**2).sum()*(10. if old[v] else 1.2);ev=ef(p['e_'+v]);L_=L_+((Lsp@ev)**2).sum()*10.+(ev**2).sum()*(.006 if v!='tig' else .03)
        if full:
            al=torch.cat([rp]+[d for _,d in rc]+[s.abs()]+([sn.abs()] if sn is not None else []));tab[v]=dict(точки=float(rp.mean()),линии=float(torch.cat([d for _,d in rc]).mean()) if rc else 0,контур=float(s.abs().mean()),нос=float(sn.abs().mean()) if sn is not None else None,всего=float(al.mean()),ухо=float(torch.cat(se).abs().mean()) if se else None,волосы=float(sh_.abs().mean()) if o['H'] is not None else None,худшая=float(al.max()),n=len(al),свой=float((ev*mE).norm(dim=1).max()),где=(ks_[v]+['л:'+k for k,d in rc for _ in d]+['контур%d'%i for i in range(len(s))]+['нос%d'%i for i in range(len(sn) if sn is not None else 0)])[int(al.argmax())])
    for _s in 'LR':
        _i,_c,_r,_ri=eyC[_s];_ce=_c+p['e'+_s]*.01;L_=L_+(p['e'+_s]**2).sum()*.3
        for _g in [T(V0)+D]+GV:
            _d=(_g[_i]-_ce).norm(dim=1)*100;L_=L_+(14.9-_d).clamp_min(0).pow(2).sum()*(6. if _g is not GV[-1] else 6.);_e=(_g[_ri]-_ce).norm(dim=1)*100;L_=L_+(_e-15.9).clamp_min(0).pow(2).sum()*2.
    d=D*100;lsd=Lsp@d;L_=L_+((lsd[eyI]-lsd[eyM]*torch.tensor([-1.,1,1]))**2).sum()*20.+((d[eyI]-d[eyM]*torch.tensor([-1.,1,1]))**2).sum()*.05+((Lsp@d)**2*WS).sum()*14.+(d**2).sum()*.0012
    return (L_,tab,D)
_ey=np.load('/home/claude/hp/eye.npz');eyC={};
for _s in 'LR':
    _c=_ey[_s];_dd=np.linalg.norm(V0-_c,axis=1);_i=np.where((_dd<.30)&(V0[:,2]>_c[2]+.02)&~inn)[0];_ri=iu[np.r_[ct['rim'+_s+'u'],ct['rim'+_s+'d']].astype(int)];eyC[_s]=(torch.tensor(_i),T(_c),None,torch.tensor(_ri))
_mr=_KT(b0).query(b0*[-1,1,1])[1];eyI=torch.tensor(np.where(eyel&~inn)[0]);eyM=torch.tensor(_mr)[eyI]
WS=T(np.where(eyel,7.,np.where((ax<.28)&(yv>7.72)&(yv<8.35)&(zv>1.35),.45,1.)))[:,None]
if __name__=='__main__':
    opt=torch.optim.Adam([dict(params=[p['D']],lr=1.6*(.35 if os.environ.get('INC') else 1)),dict(params=[p['c_'+v] for v in VS],lr=.12),dict(params=[p['x_'+v] for v in VS],lr=.012),dict(params=[p['e_'+v] for v in VS],lr=1.2),dict(params=[p['eL'],p['eR']],lr=.05)],betas=(.9,.98));t0=time.time();show=lambda tab:print('  '.join(f"{v} {t['всего']:.2f}" for v,t in tab.items()),flush=True)
    G0=int(IT*(.4 if not os.environ.get('WARM') else .3))
    for it in range(IT):
        ph=0. if (not PH or it<G0) else .018
        if ph and (it-G0)%90==0:
            with torch.no_grad():D=(M1@p['D'])*FR*.01
            r=relight(D)
            if (it-G0)%180==0:print('свет, невязка',dict(zip(VS,np.round(r,3))),flush=True)
        for g in opt.param_groups:g['lr']=g.setdefault('l0',g['lr'])*(min(1,(it+1)/40)*(.5+.5*math.cos(math.pi*it/IT))+.02)
        opt.zero_grad();l,tab,D=loss(it,ph,it%100==99 or it==IT-1 or it==0);l.backward();opt.step()
        with torch.no_grad():
            if it%10==0:
                for q_ in p.values():q_[q_.abs()<1e-9]=0.
            for v in VS:p['x_'+v].clamp_(-.6 if old[v] else 0,1.)
        if tab:print(it,round(float(l),1),f'{time.time()-t0:.0f}c','сдвиг мм макс %.1f средн %.2f'%(float(D.norm(dim=1).max()*100),float(D.norm(dim=1)[eyel|(zv>.8)].mean()*100)));show(tab)
    with torch.no_grad():
        D=(M1@p['D'])*FR*.01;np.savez(OUT,D=(T(V0)+D).numpy()-M['V'][u],V=(T(V0)+D).numpy(),eL=p['eL'].numpy(),eR=p['eR'].numpy(),**{'v_'+v:geom(v,D).numpy() for v in VS},**{'cam_'+v:cam(v).numpy() for v in VS},**{'x_'+v:p['x_'+v].numpy() for v in VS},**{'pe_'+v:p['e_'+v].numpy() for v in VS},alb=alb.numpy(),**{'lt_'+v:(lt[j].numpy() if lt[j] is not None else np.zeros(9)) for j,v in enumerate(VS)})
    json.dump(tab,open(OUT[:-4]+'.json','w'),ensure_ascii=False,indent=1)
    for v,t in tab.items():print(v,{k:round(x,2) if isinstance(x,float) else x for k,x in t.items()})
