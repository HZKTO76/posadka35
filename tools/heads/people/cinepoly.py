# пряди по карточкам причёски: направление волос берём из рисунка (тензор структуры), тянем линию по развёртке, поднимаем в 3D
it=item('hair',o['hairm'][0]);ph=Prox(it['file'].split('/')[1][:-5]);kc,lc_=comps(ph);Vh=ph.fit(V);img_,hal=rd(it['material']['diffuse'])
if o.get('hcut'):y0_=Vh[:,1].max();L_c=y0_-Vh[:,1];Vh=Vh.copy();Vh[:,1]=y0_-np.where(L_c>2.6,2.6+(L_c-2.6)*o['hcut'],L_c)
ny=V[JT['neck01____head']].mean(0)[1];wC=ss(ny+.9,ny-.9,Vh[:,1]);HP=(Vh@M[4][0].T+M[4][1])*1000-EY;NH=smoothN(HP,ph.t);S_z=1024
if hal is None:hal=np.ones(img_.shape[:2],F32)
g0=cv2.resize(img_.mean(2).astype(F32),(S_z,S_z),interpolation=cv2.INTER_AREA);al_=cv2.resize(hal.astype(F32),(S_z,S_z),interpolation=cv2.INTER_AREA);g1=g0-cv2.GaussianBlur(g0,(0,0),4);gx=cv2.Sobel(g1,cv2.CV_32F,1,0);gy=cv2.Sobel(g1,cv2.CV_32F,0,1);J=[cv2.GaussianBlur(q_*al_,(0,0),7) for q_ in(gx*gx,gx*gy,gy*gy)];ang=.5*np.arctan2(2*J[1],J[0]-J[2])+np.pi/2;dx_,dy_=np.cos(ang),np.sin(ang) # вдоль волоса
long_=o['hairm'][0] in('long01','ponytail01','braid01') or 'bob' in o['hairm'][0];K_=12 if o['hairm'][0]=='long01' else 9 if long_ else 5;NS=int(o.get('strands',7500 if long_ else 9000));mxL=dict(long01=430.,ponytail01=300.,braid01=140.).get(o['hairm'][0],210. if long_ else 42.)
tb=HP[ph.t];ar3=np.linalg.norm(np.cross(tb[:,1]-tb[:,0],tb[:,2]-tb[:,0]),axis=1)/2;UVp=ph.uv*[S_z,-S_z]+[0,S_z];tops=HP[:,1].max();crown=np.array([0,tops-14,-52.]);tie=None
if o['hairm'][0]=='ponytail01':bk=HP[(HP[:,2]<np.percentile(HP[:,2],12))];tie=np.array([0,np.percentile(HP[lc_==np.bincount(lc_).argmax()][:,1],55),HP[lc_==np.bincount(lc_).argmax()][:,2].min()+6])
cov_=np.array([al_[(np.clip(UVp[ph.tu].mean(1)[:,1].astype(int),0,S_z-1)),np.clip(UVp[ph.tu].mean(1)[:,0].astype(int),0,S_z-1)]])[0];ca=np.array([(ar3*cov_)[lc_[ph.t[:,0]]==c_].sum() for c_ in range(kc)]);PL_=[];WL_=[];CL_=[]
for c_ in np.argsort(-ca):
    n_c=int(round(NS*ca[c_]/ca.sum()))
    if n_c<6:continue
    f_=lc_[ph.t[:,0]]==c_;tu_=ph.tu[f_];t_=ph.t[f_];q_=UVp[tu_].reshape(-1,2);lo=np.floor(q_.min(0)).astype(int)-2;hi=np.ceil(q_.max(0)).astype(int)+3;lo=np.maximum(lo,0);hi=np.minimum(hi,S_z);w_,h_=(hi-lo)
    if w_<4 or h_<4:continue
    at_,mk_a=rast(UVp[tu_]-lo,t_,np.concatenate([HP,NH,wC[:,None]],1).astype(F32),int(w_),int(h_));A_=al_[lo[1]:hi[1],lo[0]:hi[0]]*(mk_a>0);DX=dx_[lo[1]:hi[1],lo[0]:hi[0]];DY=dy_[lo[1]:hi[1],lo[0]:hi[0]]
    # площадь в 3D на точку развёртки — плотность посева
    du=np.gradient(at_[...,:3],axis=1);dv=np.gradient(at_[...,:3],axis=0);dA=np.linalg.norm(np.cross(du,dv),axis=2);ok_=(A_>.30)&(cv2.erode((mk_a>0).astype(np.uint8),np.ones((3,3)))>0);pr=(np.clip(dA,0,np.percentile(dA[ok_],98) if ok_.any() else 1)*ok_).ravel()
    if pr.sum()<=0:continue
    s_=rg.choice(pr.size,n_c,p=pr/pr.sum());p0=np.stack([s_%w_,s_//w_],1).astype(float)+rg.random((n_c,2))-.5
    look_=lambda a_,p_:a_[np.clip(p_[:,1].astype(int),0,h_-1),np.clip(p_[:,0].astype(int),0,w_-1)]
    # знак: от корня к кончику
    P0_=look_(at_,p0);d0=np.stack([look_(DX,p0),look_(DY,p0)],1);T3=look_(du,p0)*d0[:,:1]+look_(dv,p0)*d0[:,1:];G_=P0_[:,:3]-crown
    if tie is not None:
        capm=P0_[:,1]>tie[1]-70;G_=np.where((capm&(P0_[:,2]>tie[2]+4))[:,None],tie-P0_[:,:3],np.array([0,-1.,-.1])*100)
    elif long_:G_=nrmz(G_)*.6+np.array([0,-1.,0])*ss(crown[1],crown[1]-60,P0_[:,1])[:,None]
    sg_=np.sign((T3*G_).sum(1));sg_[sg_==0]=1;st=1.4*S_z/1024
    def run(sgn):
        p_=p0.copy();dd=d0*sgn[:,None];liv=np.ones(n_c,bool);Lp=[P0_];acc=np.zeros(n_c);LV=[liv.copy()]
        for _ in range(420):
            nd=np.stack([look_(DX,p_),look_(DY,p_)],1);nd*=np.sign((nd*dd).sum(1,keepdims=True)+1e-9);dd=nrmz(dd*.72+nd*.28);pn=p_+dd*st;ins=(pn[:,0]>1)&(pn[:,0]<w_-2)&(pn[:,1]>1)&(pn[:,1]<h_-2);okp=ins&(look_(A_,pn)>.12);q3=look_(at_,pn);dl=np.linalg.norm(q3[:,:3]-Lp[-1][:,:3],axis=1);liv=liv&okp&(dl<16)&(acc<mxL)
            if not liv.any():break
            p_=np.where(liv[:,None],pn,p_);acc+=dl*liv;Lp.append(np.where(liv[:,None],q3,Lp[-1]));LV.append(liv.copy())
        return Lp,acc
    F_,af=run(sg_);B_,ab_b=run(-sg_);LL=np.stack(B_[::-1]+F_[1:],1);sL=np.concatenate([np.zeros((n_c,1)),np.cumsum(np.linalg.norm(np.diff(LL[...,:3],axis=1),axis=2),1)],1);tot=sL[:,-1];keep=tot>(22 if long_ else 7);LL,sL,tot=LL[keep],sL[keep],tot[keep]
    if not len(tot):continue
    cutL=np.minimum(tot,mxL*rg.uniform(.75,1.,len(tot)));st0=np.where(tot>cutL,rg.random(len(tot))*(tot-cutL),0.)*(0. if long_ else 1.);R_o=np.zeros((len(tot),K_,7))
    for j_ in range(K_):
        s1=st0+cutL*j_/(K_-1);ix_=np.array([np.searchsorted(sL[i],s1[i],side='left') for i in range(len(tot))]).clip(1,sL.shape[1]-1);r_=np.arange(len(tot));a_=sL[r_,ix_-1];b_=sL[r_,ix_];f1=np.clip((s1-a_)/np.maximum(b_-a_,1e-6),0,1)[:,None];R_o[:,j_]=LL[r_,ix_-1]*(1-f1)+LL[r_,ix_]*f1
    tt_=np.linspace(0,1,K_)[None];dep=rg.random(len(tot))**1.6;offs=(1.2-7.5*dep[:,None]*(1 if long_ else .5))+(rg.normal(size=len(tot))[:,None]*(2.4 if long_ else 1.1)+.6)*tt_**1.5;Pp=R_o[...,:3]+nrmz(R_o[...,3:6])*offs[...,None]
    # не глубже кожи головы: оттолкнуть от поверхности
    PL_.append(Pp);WL_.append(R_o[...,6]);CL_.append(np.clip(1-dep*.8+rg.normal(size=len(tot))*.08,0,1))
PLa=np.concatenate(PL_);WLa=np.concatenate(WL_);CLa=np.concatenate(CL_)
from scipy.spatial import cKDTree
hd_=P1*1000-EY;hn=smoothN(P1,t1);kt2=cKDTree(hd_);dq,iq=kt2.query(PLa.reshape(-1,3));dv_=((PLa.reshape(-1,3)-hd_[iq])*hn[iq]).sum(1);near_=dq<22;mn_=np.tile(np.linspace(.4,3.2,K_),len(PLa));push=np.where(near_&(dv_<mn_),mn_-dv_,0);PLa=(PLa.reshape(-1,3)+hn[iq]*push[:,None]).reshape(PLa.shape)
POLY['main']=(np.round(PLa*4).astype(int),WLa,CLa);log('пряди по карточкам',PLa.shape,'длина',np.percentile(np.linalg.norm(np.diff(PLa,axis=1),axis=2).sum(1),[10,50,90]).round())
