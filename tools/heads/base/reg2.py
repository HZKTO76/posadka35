# соответствие: вершины нашей головы -> поверхность ICT (средние лица, рты приоткрыты, чтобы губы не слипались)
from rings import *
import scipy.sparse as sp,scipy.sparse.linalg as sl
from scipy.interpolate import RBFInterpolator
ju=EXD[[i for i,k in enumerate(EXN) if k.endswith('/mouth-open')][0]] if any(k.endswith('/mouth-open') for k in EXN) else None
if ju is None:
    import units
    ix,dd=target(X_+'mouth-open');ju=np.zeros((13380,3));ok=ix<13380;ju[ix[ok]]=dd[ok]
jw=IE[IEN.index('jawOpen')]
E_=lambda n:IE[IEN.index(n)]
Mo=B0+ju*.45;Io=IN+jw*.42+E_('eyeWide_L')*.0
print('ход челюсти мм: наша',np.linalg.norm(ju*.45,axis=1).max()*100,'ICT',np.linalg.norm(jw*.42,axis=1).max()*10)
l=LM68;PR=[('ex+',l[45]),('ex-',l[36]),('en+',l[42]),('en-',l[39]),('prn',l[30]),('ls',l[51]),('li',l[57]),('ch+',l[54]),('ch-',l[48]),('gn',l[8]),('sn',l[33]),('sto',l[62]),('st2',l[66])]
a=np.array([sid(k) for k,_ in PR]);b=np.array([j for _,j in PR])
# ухо: верх, мочка, задний край, самая дальняя от головы точка, козелок
def ears(V,ix,u,sd): # u: единица (1 дм)
    P=V[ix];P=P*[sd,1,1];o=[]
    for f in(P[:,1],-P[:,1],-P[:,2]):o.append(int(ix[int(np.argmax(f))]))
    return o
hu=np.array(sorted(set(BT[HT].ravel())));EMi={};EIi={}
for sd in(1,-1):
    m=hu[(B0[hu,0]*sd>.80)&(B0[hu,2]<.80)&(B0[hu,1]>7.4)&(B0[hu,1]<8.8)];ii=np.arange(11248);ii=ii[(IN[ii,0]*sd>8.02)&(IN[ii,2]<2.)&(IN[ii,1]>-2.6)&(IN[ii,1]<4.1)];print('ухо',len(m),len(ii),'наше',B0[m].min(0).round(2),B0[m].max(0).round(2),'ICT',IN[ii].min(0).round(1),IN[ii].max(0).round(1));x_,y_=ears(B0,m,1,sd),ears(IN,ii,1,sd);EMi[sd]=x_;EIi[sd]=y_;print('точки уха',B0[x_].round(2).tolist(),IN[y_].round(1).tolist())
ea=np.array(EMi[1]+EMi[-1]);eb_=np.array(EIi[1]+EIi[-1])
# подобие ICT -> наши дециметры
def sim(X,Y):
    mx,my=X.mean(0),Y.mean(0);U,S,Vt=np.linalg.svd((Y-my).T@(X-mx));D=np.diag([1,1,np.sign(np.linalg.det(U@Vt))]);R=U@D@Vt;s=(S*np.diag(D)).sum()/((X-mx)**2).sum();return s,R,my-s*R@mx
s,R,t=sim(IN[b],B0[a]);print('масштаб',s,'невязка мм',np.linalg.norm(s*IN[b]@R.T+t-B0[a],axis=1).round(3)*100)
T_=lambda P:s*P@R.T+t;Iw=T_(Io);I0=T_(IN);np.savez('sim2.npz',s=s,R=R,t=t)
_u,_ix=np.unique(np.r_[a,ea],return_index=True);_t=np.r_[b,eb_][_ix];a,b=_u,_t;rb=RBFInterpolator(Mo[a],Iw[b]-Mo[a],kernel='thin_plate_spline',smoothing=1e-5);X=Mo+rb(Mo);X0=X.copy()
use=np.array(sorted(set(BT[HT].ravel())));mp=-np.ones(13380,int);mp[use]=np.arange(len(use));T=mp[BT[HT]];n=len(use);P=X[use];b0=B0[use]
e=np.unique(np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),axis=1),axis=0);W=sp.coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(n,n));W=(W+W.T).tocsr();dg=np.array(W.sum(1)).ravel();Lp=sp.diags(1/dg)@W-sp.eye(n);LL=(Lp.T@Lp).tocsr()
nI=nrm(Iw,TF);bv=BVHTree.FromPolygons(Iw[:11248].tolist(),TF.tolist())
ear=(np.abs(b0[:,0])>.70)&(b0[:,2]<.82)&(b0[:,1]>7.4)&(b0[:,1]<8.8);neck=(b0[:,1]<6.9)
# глаз: кольца века -> кольца века ICT, параметр от внутреннего угла к наружному по верхней и нижней дуге
FQ=BA['faceVerts'].reshape(-1,4).astype(np.int64);FQ=FQ[(FQ<13380).all(1)];hw=W2[:,3]+W2[:,4];HQ=FQ[(hw[FQ].min(1)>.3)&(B0[FQ][:,:,1].min(1)>6.75)];AM=adj(HQ);AF=adj(FACE)
VF=collections.defaultdict(set)
for i_,f_ in enumerate(HQ):
    for v_ in f_:VF[int(v_)].add(i_)
def loop_(s):
    c=sorted(AM[s],key=lambda j:-abs(B0[j,0]-B0[s,0])/np.linalg.norm(B0[j]-B0[s]))[0];o=[s,c]
    while 1:
        p,x=o[-2],o[-1];c=[y for y in AM[x] if y!=p and not (VF[y]&VF[p]&VF[x])];assert len(c)==1
        if c[0]==s:return [int(q) for q in o]
        o.append(c[0])
def flood(s,wall):
    S={s};st=[s];wall=set(wall)
    while st:
        for j in AM[st.pop()]:
            if j not in S and j not in wall:S.add(j);st.append(j)
    return S
def order(A,R):
    S=set(R);o=[R[0]]
    while True:
        nx=[j for j in A[o[-1]] if j in S and j not in o]
        if not nx:break
        o.append(nx[0])
    assert len(o)==len(R),(len(o),len(R));return o
def arcs(V,o,sg):
    P=V[o];i0=int(np.argmin(P[:,0]*sg));i1=int(np.argmax(P[:,0]*sg));o=o[i0:]+o[:i0];i1=(i1-i0)%len(o);A_=o[:i1+1];B_=[o[0]]+o[i1:][::-1];U,L_=(A_,B_) if V[A_][:,1].mean()>V[B_][:,1].mean() else (B_,A_);return U,L_
def par(V,a):d=np.r_[0,np.cumsum(np.linalg.norm(np.diff(V[a],axis=0),axis=1))];return d/d[-1]
EYE={};INN=set()
mir=lambda i:int(MR[i]) if MR[i]>=0 else int(use[np.argmin(((B0[use]-B0[i]*[-1,1,1])**2).sum(1))])
for sg,s1,s2,seed in((1,6785,13352,8011),(-1,mir(6785),mir(13352),mir(8011))):
    lp=[l for l in loops(FACE) if len(l)==42 and IN[l][:,0].mean()*sg>0][0];RI=rings(AF,lp,4);INN|=flood(seed,loop_(s2))
    for s_,ki in((s1,2),(s2,1)):
        for am,ai in zip(arcs(B0,loop_(s_),sg),arcs(IN,order(AF,RI[ki]),sg)):
            um,ui=par(B0,am),par(IN,ai)
            for v_,u_ in zip(am,um):j=int(np.clip(np.searchsorted(ui,u_)-1,0,len(ai)-2));f_=(u_-ui[j])/(ui[j+1]-ui[j]);EYE[int(v_)]=(ai[j],ai[j+1],ai[j+1],1-f_,f_,0.)
INN|=flood(639,loop_(537))
# кайма губ: петли текстуры MakeHuman -> кайма на сканах (подсказка, затем прижим к поверхности)
import heapq
def geo_(a,b):
    D={a:0};pr={};h=[(0,a)]
    while h:
        d,x=heapq.heappop(h)
        if x==b:break
        if d>D[x]:continue
        for y in AF[x]:
            e_=d+np.linalg.norm(IN[x]-IN[y])
            if e_<D.get(y,1e9):D[y]=e_;pr[y]=x;heapq.heappush(h,(e_,y))
    o=[b]
    while o[-1]!=a:o.append(pr[o[-1]])
    return o[::-1]
def path_(ids):
    o=[ids[0]]
    for x,y in zip(ids[:-1],ids[1:]):o+=geo_(x,y)[1:]
    return o
LIP={};lu_,ll_=path_(l[48:55]),path_(([l[48]]+l[54:60][::-1])[:-1]+[l[54]] if 0 else [l[48],l[59],l[58],l[57],l[56],l[55],l[54]])
for s0,ip,up in((455,lu_,1),(492,ll_,0)):
    o=loop_(s0);o=order_x=sorted([v for v in o if (B0[v,1]>7.505)==bool(up)],key=lambda v:B0[v,0]);o=[v for v in o if abs(B0[v,0])<.185]
    if up is not None:
        x0,x1=B0[o[0],0],B0[o[-1],0];um=(np.array([B0[v,0] for v in o])+.275)/.55;px_=IN[ip][:,0];w0_=abs(px_[0]);ut=um*2*w0_-w0_
        for v,x in zip(o,ut):j=int(np.clip(np.searchsorted(px_,x)-1,0,len(ip)-2));f_=float(np.clip((x-px_[j])/max(px_[j+1]-px_[j],1e-6),0,1));LIP[int(v)]=(ip[j],ip[j+1],ip[j+1],1-f_,f_,0.)
print('каймы',len(LIP),[ (B0[v].round(2).tolist()) for v in list(LIP)[:3]])
print('вершин век',len(EYE),'внутри глазницы',len(INN))
inn=np.isin(use,list(INN));eyv=np.isin(use,list(EYE));nos=(((np.abs(b0[:,0])-.092)/.052)**2+((b0[:,1]-7.815)/.05)**2+((b0[:,2]-1.60)/.075)**2)<1.;free=neck|inn|nos;fix=mp[a_:=a];ok_=fix>=0
EQ=np.array([[EYE[int(i)][k] for k in range(6)] for i in use[eyv]]);tgE=(Iw[EQ[:,:3].astype(int)]*EQ[:,3:,None]).sum(1)
lpv=np.isin(use,list(LIP));LQ=np.array([[LIP[int(i)][k] for k in range(6)] for i in use[lpv]]);tgLp=(Iw[LQ[:,:3].astype(int)]*LQ[:,3:,None]).sum(1)
def closest(P,N,mind):
    # ближайшая точка с похожей нормалью: перебор нескольких соседних граней
    q=np.zeros_like(P);w=np.zeros(len(P));fi=np.full(len(P),-1)
    for i,p in enumerate(P):
        best=1e9
        for (co,no,f,d) in bv.find_nearest_range(p.tolist(),mind) if mind<.03 else [bv.find_nearest(p.tolist())]:
            if co is None:continue
            c=np.array(co);k=float(N[i]@np.array(no))
            if k<.35:continue
            d_=d*(1+1.5*(1-k))
            if d_<best:best=d_;q[i]=c;w[i]=1.;fi[i]=f
    return q,w,fi
lam=[200,60,20,8,3,1.2,.5,.2,.08,.03];Dsp=np.zeros_like(P);R0=P.copy()
for it,la in enumerate(lam):
    N=nrm(P,T);q,w,fi=closest(P,N,.2 if it<3 else .028);w=np.where(ear,w*(.0 if it<2 else .5),w)
    if it>=3: # где рядом нет подходящей грани, данных нет
        pass
    d=np.linalg.norm(q-P,axis=1);w=w*(~free)*np.exp(-(d/(.12 if it<3 else .06))**2);wl=np.zeros(n);tg=np.zeros((n,3));wl[fix[ok_]]=[30,30,12,6,3,1,0,0,0,0][it];tg[fix[ok_]]=Iw[b[ok_]]
    wl[eyv]=30;tg[eyv]=tgE;w[eyv]=0;wl[lpv]=6;tg[lpv]=tgLp;w[lpv]=0
    A=sp.diags(w+wl+1e-4)+la*LL;rh=w[:,None]*(q-R0)+wl[:,None]*(tg-R0)
    f=sl.splu(A.tocsc());Dsp=np.stack([f.solve(rh[:,k]) for k in range(3)],1);P=R0+Dsp;print(it,'медиана мм',np.median(d[(w>.1)])*100,'доля',(w>.1).sum(),(~free).sum(),flush=True)
# итог: барицентрические координаты на ICT
N=nrm(P,T);q,w,fi=closest(P,N,.028);d=np.linalg.norm(q-P,axis=1);dat=(~free)&(w>0)&(d<np.where(ear,.012,.008))|eyv;IX=np.zeros((n,3),int);BC=np.zeros((n,3))
for i in np.where(dat&~eyv)[0]:
    f=TF[fi[i]];A_=Iw[f];e1,e2,v=A_[1]-A_[0],A_[2]-A_[0],q[i]-A_[0];d11,d12,d22,p1,p2=e1@e1,e1@e2,e2@e2,v@e1,v@e2;D_=max(d11*d22-d12*d12,1e-18);b1=(p1*d22-p2*d12)/D_;b2=(p2*d11-p1*d12)/D_;IX[i]=f;BC[i]=[1-b1-b2,b1,b2]
IX[eyv]=EQ[:,:3].astype(int);BC[eyv]=EQ[:,3:]
print('привязано',dat.sum(),'свободно в лице',((~dat)&~free).sum(),[(b0[i]).round(2).tolist() for i in np.where((~dat)&~free)[0][:6]])
np.savez('reg2.npz',use=use,P=P,T=T,free=free,dat=dat,IX=IX,BC=BC,inn=inn)
X_=T_(IN);nn=dat.sum();Pn=P.copy();Pn[dat]=(X_[IX[dat]]*BC[dat][...,None]).sum(1)
wd=np.where(dat,1e3,1e-6);A=sp.diags(wd)+LL;f=sl.splu(A.tocsc());R1=T_(IN[:1])*0+b0;Dn=np.stack([f.solve(wd*(np.where(dat,Pn[:,k]-b0[:,k],0))) for k in range(3)],1);Pn=b0+Dn
a_=clay([(X_[:11248],HEADF,(.75,.6,.52))],[(60,0,(.8,8.05,.4),.8),(0,0,(.3,8.2,1.4),.62),(0,0,(0,7.55,1.5),.9),(60,0,(.1,7.8,1.4),1.2),(0,0,(0,7.9,1.),2.2)],None);b_=clay([(Pn,T,(.55,.65,.75))],[(60,0,(.8,8.05,.4),.8),(0,0,(.3,8.2,1.4),.62),(0,0,(0,7.55,1.5),.9),(60,0,(.1,7.8,1.4),1.2),(0,0,(0,7.9,1.),2.2)],None);cv2.imwrite('/tmp/r3.jpg',np.vstack([a_,b_]))
