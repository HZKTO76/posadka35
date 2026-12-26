import os
from bake import *
X_='expression/units/caucasian/'
def scalp(n): # маска нарисованной щетины волос на коже
    a,_=rd(f'skin_{n}.jpg');f=A+f'textures/skin_{n}_bare.jpg'
    b=cv2.imread(f)
    if b is None:return a,a,np.zeros(a.shape[:2],F32)
    b=b[...,::-1].astype(F32)/255;b=cv2.resize(b,a.shape[1::-1]);d=np.abs(a-b).mean(2);m=cv2.GaussianBlur(d,(0,0),5);return a,b,ss(.03,.09,m)
def tintc(g,c,gain=1.): # серая карта * цвет в линейном
    l=g.mean(2) if g.ndim==3 else g;return np.clip(srgb(np.clip(lin(l),0,None)[...,None]*lin(hexc(c))*gain),0,1).astype(F32)
def nolog(img,box): # убрать логотип
    H,W=img.shape[:2];x0,y0,x1,y1=int(box[0]*W),int(box[1]*H),int(box[2]*W),int(box[3]*H);r=(img[y0:y1,x0:x1]*255).astype(np.uint8);med=np.median(r.reshape(-1,3),0);m=(np.abs(r.astype(int)-med).max(2)>9).astype(np.uint8);m=cv2.dilate(m,np.ones((7,7)));img=img.copy();img[y0:y1,x0:x1]=cv2.inpaint(r,m,5,cv2.INPAINT_TELEA).astype(F32)/255;return img
def garment(V,Vb,name,cols,comp=None,use=None,flat=0,infl=0,gain=1.6,keep=None,sub=0,logo=None,sc=.5,kind='cloth',cat='outfits',tex_=None,face=None,keepcol=0):
    it=item(cat,name);p=Prox(it['file'].split('/')[1][:-5]);P=p.fit(V);bl=(p.fit(Vb)-P);W=p.weights(W2);t,tu=p.t,p.tu
    if infl:P=P+smoothN(P,p.t)*(infl*(1-.9*W[:,[6,10]].sum(1)-.9*W[:,[7,11]].sum(1)).clip(0,1))[:,None] if infl<0 else P+smoothN(P,p.t)*infl
    if cat=='shoes':
        k_,l_=comps(p);cnt=np.bincount(l_);sock=np.isin(l_,np.where(cnt==np.bincount(l_[p.t[:,0]]*0+0,minlength=1)[0]*0+cnt)[0]) if False else np.zeros(len(P),bool)
        for c_ in range(k_):
            m_=l_==c_
            if (l_[p.t[:,0]]==c_).sum()==252:sock|=m_
        P=P-smoothN(P,p.t)*(.055*sock)[:,None]
    P=slope(V,P=P,WP=p.weights(WF))
    k,l=comps(p)
    if comp is not None:q=np.isin(l[t[:,0]],comp);t,tu=t[q],tu[q]
    mt=it['material'];d=mt.get(use or 'dye',mt['diffuse']);img,al=rd(mt['diffuse'] if keepcol else d);full,_=rd(mt['diffuse'])
    if img.shape[0]!=full.shape[0]:img=cv2.resize(img,full.shape[1::-1],interpolation=cv2.INTER_CUBIC)
    if al is not None and al.shape!=img.shape[:2]:al=cv2.resize(al,img.shape[1::-1])
    for b in(logo or []):img=nolog(img,b)
    if keepcol:img=np.clip(img*np.array(keepcol,F32),0,1) if not np.isscalar(keepcol) else img
    else:
        o=None
        for c in(cols if isinstance(cols,list) else [(None,cols)]):
            box,cc=c;z=tintc(img,cc,gain)
            if box is None:o=z
            else:
                H,Wd=z.shape[:2];x0,y0,x1,y1=int(box[0]*Wd),int(box[1]*H),int(box[2]*Wd),int(box[3]*H);o[y0:y1,x0:x1]=z[y0:y1,x0:x1]
        img=o
    n=None
    if 'normal' in mt:
        n,_=rd(mt['normal']);n=n*2-1
        if n.shape[:2]!=img.shape[:2]:n=cv2.resize(n,img.shape[1::-1])
    else:
        g=full.mean(2);n=nmap((g-cv2.GaussianBlur(g,(0,0),6))*255,.03)
    if flat:n=None
    uv=p.uv
    if sub:
        for _ in range(sub):P,W,bl,t,tu,uv=subdiv(P,W,bl,t,tu,uv)
    return Part(P,W,t,tu,uv,img,n,al,kind,sc=sc,bl=bl),p.dele
MS_=lambda:macro('male',.5,.52,.5)
def photomap2(o,rest,M,W,H,uvp):
    """маски волос и бороды с фото: по камере из like/<имя>.json; невидимая сторона берётся с зеркальной"""
    import json;key='_pm%d'%W
    if key in o:return o[key]
    L_='/home/claude/like/'+o['ph'];J=json.load(open(L_+'.json'))
    if 'cams' in J: # карты уже собраны в развёртке по нескольким снимкам (like/uvtex.py)
        T=np.load(L_+'.tex.npz');f=lambda k:cv2.resize(T[k].astype(F32),(W,H),interpolation=cv2.INTER_AREA);hd,_=rast(uvp[BTU],BT,W2[:13380,4:5],W,H);o_=np.dstack([np.zeros((H,W),F32),np.zeros((H,W),F32),np.clip(f('hw'),0,1),hd[...,0]]).astype(F32);S=lambda q:q;bd_=cv2.resize(np.load(L_+'.beard.npy').astype(F32),(W,H),interpolation=cv2.INTER_AREA) if o.get('beardon') and os.path.exists(L_+'.beard.npy') else np.zeros((H,W),F32)
        o['_tx']=dict(tint=f('tint'),brow=f('brow'),moles=T['moles']*[W/2048,H/2048,1],k=W/2048);o[key]=(o_,S,dict(hair=f('hair'),beard=bd_,dt=np.zeros((H,W,3),F32)));return o[key]
    c=np.array(J['cam']);PW,PH_=J['W'],J['H'];CN_=np.array([0,7.9,.6]);r=c
    cx,sx_,cy,sy,cz,sz=np.cos(r[0]),np.sin(r[0]),np.cos(r[1]),np.sin(r[1]),np.cos(r[2]),np.sin(r[2]);R=np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])@np.array([[1,0,0],[0,cx,-sx_],[0,sx_,cx]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])
    s=M[4][0][0,0];oy=M[4][1][1];Vv=(rest-[0,oy,0])/s;A=[]
    for mx in(1,-1):
        X=Vv*[mx,1,1];q=(X-CN_)@R.T+np.array([c[3],c[4],0]);z=c[5]-q[:,2];uv=np.stack([PW/2+c[6]*q[:,0]/z,PH_/2-c[6]*q[:,1]/z],1);n=smoothN(Vv,BT)*[mx,1,1];eye=np.array([-c[3],-c[4],c[5]])@R+CN_;d=eye-X;d/=np.linalg.norm(d,axis=1,keepdims=True);f=(n*d).sum(1);A.append(rast(uvp[BTU],BT,np.concatenate([uv,f[:,None],W2[:13380,4:5]],1),W,H)[0])
    a,b=A;wa=ss(-.02,.35,a[...,2])+1e-4;wb=(ss(-.02,.35,b[...,2])+1e-4)*.999;wa,wb=wa**2,wb**2;rm=lambda q,k:cv2.remap(q.astype(F32),k[...,0].astype(F32),k[...,1].astype(F32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
    S=lambda q:((rm(q,a)*(wa if q.ndim==2 else wa[...,None])+rm(q,b)*(wb if q.ndim==2 else wb[...,None]))/((wa+wb) if q.ndim==2 else (wa+wb)[...,None])).astype(F32)
    N=np.load(L_+'.maps.npz');bd=N['beard'].astype(F32)*(1 if o.get('beardon') else 0);mp=dict(hair=N['hair'].astype(F32),beard=bd,dt=np.zeros(bd.shape+(3,),F32));o_=a.copy();o_[...,2]=np.maximum(a[...,2],b[...,2]);o_[...,1]=0;o[key]=(o_,S,mp);return o[key]
def photomap(o,rest,M,W,H,uvp):
    if o.get('ph'):return photomap2(o,rest,M,W,H,uvp)
    import herotex,json,fit1_cam as FC
    if '_pm' in o:return o['_pm']
    s=M[4][0][0,0];oy=M[4][1][1];Vv=(rest-[0,oy,0])/s;c=FC.cam();n=smoothN(Vv,BT);uv=FC.proj(Vv,c);R=FC.Rm(c[:3]);eye=np.array([-c[3],-c[4],c[5]])@R+FC.CN;d=eye-Vv;d/=np.linalg.norm(d,axis=1,keepdims=True);f=(n*d).sum(1)
    a,_=rast(uvp[BTU],BT,np.concatenate([uv,f[:,None],W2[:13380,4:5]],1),W,H);mp=herotex.maps();S=lambda q:cv2.remap(q,a[...,0].astype(F32),a[...,1].astype(F32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE);o['_pm']=(a,S,mp);return o['_pm']
def body(V,Vb,dele,sk,o,M):
    dl=np.zeros(len(V),bool)
    for d in dele:dl[d]=1
    kp=~dl[BT].any(1);t,tu=BT[kp],BTU[kp];a,b,sm=scalp(sk);img=a.copy();H,W=a.shape[:2];rest=lbs2(V,W2,M)[:13380];uvp=BUV*[W,-H]+[0,H]
    if o.get('photo'):
        pa,S,mp=photomap(o,rest,M,W,H,uvp);fw=ss(.12,.32,pa[...,2])*(pa[...,3]>.6)*(pa[...,1]<230);sm0=sm.copy();sm=sm*(1-fw)+S(mp['hair'])*fw;B0=shape(MS_());er=((np.abs(B0[:13380,0])>(.75 if o.get('_tx') else .66))&(B0[:13380,2]<.74)&(B0[:13380,2]>.18)&(B0[:13380,1]>7.6)&(B0[:13380,1]<8.36)).astype(float);ea,_=rast(uvp[BTU],BT,er[:,None],W,H);
        if o.get('ph') or o.get('cards'): # по бокам и сзади держим обычную линию роста, спереди — как на фото
            xa,_=rast(uvp[BTU],BT,np.concatenate([np.abs(rest[:,:1])*1000,(rest[:,2:3]-rest[W2[:13380,4]>.9][:,2].max())*1000],1),W,H);sd_=np.maximum(ss(40,54,xa[...,0]),ss(-70,-95,xa[...,1]));sd_=sd_ if not o.get('fpaint') else np.maximum(sd_,ss(68,78,rast(uvp[BTU],BT,(rest[:,1:2]*1000-(lbs2(V,W2,M)[JT['eye.L____head']].mean(0)[1])*1000),W,H)[0][...,0]));sm=sm*(1-sd_)+np.maximum(sm,sm0)*sd_
        sm=(sm*(1-ss(.25,.75,cv2.GaussianBlur(ea[...,0],(0,0),7)))).astype(F32);sm=sm if not o.get('fpaint') else (sm*(1-ss(.04,.35,cv2.GaussianBlur(rast(uvp[BTU],BT,((np.abs(B0[:13380,0])>.700)&(B0[:13380,2]<.70)&(B0[:13380,2]>.20)&(B0[:13380,1]>7.60)&(B0[:13380,1]<8.16)).astype(float)[:,None],W,H)[0][...,0].astype(F32),(0,0),4*W/2048)))).astype(F32);o['_sm']=sm;o['_bd']=S(mp['beard']) if o.get('beardon') else None
    hd=(BUV[tu][:,:,0].mean(1)>.64)&(1-BUV[tu][:,:,1].mean(1)<.86)&(1-BUV[tu][:,:,1].mean(1)>.17)&(W2[t][:,:,3:5].sum(2).mean(1)>.2)
    att,mk=rast(uvp[BTU],BT,np.concatenate([rest,W2[:13380,4:5]],1),W,H)
    x0,y0,x1,y1=int(.64*W),int(.17*H),W,int(.87*H);P=att[y0:y1,x0:x1]*1000;ey=lbs2(V,W2,M)[JT['eye.L____head']].mean(0)*1000
    x=np.abs(P[...,0]);y=P[...,1]-ey[1];z=P[...,2]-ey[2];sk_=img[y0:y1,x0:x1];sb=b[y0:y1,x0:x1];m=sm[y0:y1,x0:x1]
    hc=hexc(o.get('scalpd',o.get('scalpc',o['hair'])));fine=fbm(sk_.shape[1],sk_.shape[0],2.4,seed=1);fine2=fbm(sk_.shape[1],sk_.shape[0],2,seed=2);big=fbm(sk_.shape[1],sk_.shape[0],90,seed=3)
    lum=sk_.mean(2,keepdims=True)/np.maximum(cv2.GaussianBlur(sk_.mean(2),(0,0),12)[...,None],.05)
    scal=np.clip(sb*(1-.86*m[...,None])+hc*.80*m[...,None]*np.clip(lum,.4,1.5)**2,0,1);m2=o.get('scalp',.9);col=sb*(1-m[...,None]*m2)+scal*m[...,None]*m2
    if o.get('beard'): # щетина: челюсть, подбородок, усы
        bc=hexc(o.get('beardc',o['hair']));mo=o['_mo'];ym=mo[1]-ey[1];yc=o['_ch'][1]-ey[1] # рот и подбородок относительно глаз
        jaw=o['_jw'];cheek=ss(ym+26+.0*x,ym-6,y-(x-26)*.55) # граница по щеке
        side=ss(24,38,x);chin=ss(ym-6,ym-20,y);front=ss(34,20,x)
        must=ss(ym+3.5,ym+6,y)*ss(ym+17,ym+12,y)*ss(28,20,x)*ss(1.,3.2,x)*.8;soul=ss(9,4,x)*ss(ym-8,ym-11,y)*ss(ym-24,ym-18,y)
        lips=np.exp(-((x/27)**4))*np.exp(-(((y-ym)/9.5)**4));D=np.clip(np.maximum(np.maximum(side*cheek,chin),np.maximum(must,soul)),0,1)*ss(yc-52,yc-16,y)*(1-lips)*ss(-62,-30,z)
        D*=.62+.5*big;amt=o['beard'];st=ss(.98-D*amt*.62,1.22-D*amt*.62,fine2*.6+fine*.6);k_=(D*amt*.46)[...,None];col=col*(1-k_)+col*bc*1.25*k_*(1+.0)+0;col=col*(1-st[...,None]*.62)+bc*.62*st[...,None]*.62;o['_D']=D
    if o.get('photo'):
        sl=np.s_[y0:y1,x0:x1];fc=ss(.10,.30,pa[...,2])[sl]*(pa[...,3][sl]>.6);dt=S(mp['dt'])[sl];mir=None;bd=S(mp['beard'])[sl]*ss(-.05,.12,pa[...,2])[sl]*(.25+.75*ss(66-ey[2],104-ey[2],z));under=ss(-.62,-.1,pa[...,2]*0-(0))[sl]*0
        yc=o['_ch'][1]-ey[1];ud=ss(yc+16,yc+2,y)*ss(yc-22,yc-6,y)*ss(-70,-30,z)*ss(.30,.02,pa[...,2][sl])*.8;D=np.clip(np.maximum(bd,ud*ss(62,40,x)),0,1);bc=hexc(o['beardc'])
        if o.get('ph') and not o.get('beardon'):D=D*0
        col=col*np.exp(np.clip(dt,-.7,.3)*o['photo']*fc[...,None])
        k_=(D*.50)[...,None];col=col*(1-k_)+bc*(.55+.5*lum)*k_;st=ss(.92-D*.62,1.12-D*.62,fine2*.6+fine*.6);col=col*(1-st[...,None]*.6*(D>.02)[...,None])+bc*.42*st[...,None]*.6*(D>.02)[...,None]
    if o.get('tone'):
        q=(x<60)&(y<30)&(y>-60)&(z>-20);c=hexc(o['tone'])/np.median(col[q],0);col=col*c;b=b*c;o['tint']=None
    if o.get('tint'):
        c=np.array(o['tint'],F32);col=col*c
    if o.get('lipc') and not o.get('lip'): # естественный цвет губ
        mo=o['_mo'];ym=mo[1]-ey[1];lp=np.exp(-((x/27)**6))*np.exp(-(((y-ym)/10)**6));red=np.clip((col[...,0]-col[...,1]*1.0-np.median((col[...,0]-col[...,1])[q])-.02)*11,0,1)*lp;red=cv2.GaussianBlur(red.astype(F32),(0,0),1.2)[...,None]*.62;col=col*(1-red)+hexc(o['lipc'])*red*(.6+.45*lum)
    if o.get('_tx'):
        T=o['_tx'];sl=np.s_[y0:y1,x0:x1];col=col*(1+(T['tint'][sl]-1)*.45);bm=np.clip(T['brow'][sl]/.26,0,1)[...,None]*.42;col=col*(1-bm)+hexc(o['brow'][1])*.9*bm
        yy_,xx_=np.mgrid[y0:y1,x0:x1]
        for mx,my,mv in T['moles']:
            i0,i1,j0,j1=int(my)-y0-7,int(my)-y0+8,int(mx)-x0-7,int(mx)-x0+8
            if i0<0 or j0<0:continue
            g_=np.exp(-((xx_[i0:i1,j0:j1]-mx)**2+(yy_[i0:i1,j0:j1]-my)**2)/(2*(.95*T['k']+.05*mv)**2))*np.clip(.05+mv*.035,0,.5);col[i0:i1,j0:j1]=col[i0:i1,j0:j1]*(1-g_[...,None]*np.array([.55,.75,.82]))
    if o.get('lip'):
        mo=o['_mo'];ym=mo[1]-ey[1];lp=np.exp(-((x/24)**4))*np.exp(-(((y-ym)/8)**4));red=np.clip((col[...,0]-col[...,1]-.12)*6,0,1)*lp;col=col*(1-red[...,None]*o['lip'][1])+hexc(o['lip'][0])*red[...,None]*o['lip'][1]*(.55+.6*lum)
    if o.get('makeup'):
        q=np.exp(-(((x-31)/15)**2))*np.exp(-(((y-2)/6.5)**2));col=col*(1-q[...,None]*.42*o['makeup'])+np.array([.07,.04,.04])*q[...,None]*.42*o['makeup']
    if o.get('skinp'):
        SK_=np.load(o['skinp']);f_=lambda k:cv2.resize(SK_[k].astype(F32),(x1-x0,y1-y0),interpolation=cv2.INTER_AREA);cvp=np.clip(f_('cov'),0,1)[...,None];m_=np.clip(m*1.6,0,1)[...,None];flat=hexc(o['tone'])*(1+(big-.5)*.10+(fine-.5)*.05)[...,None];lm_=(np.abs(x)<24)&(np.abs(y-(o['_mo'][1]-ey[1]))<16);lm_=lm_ if not o.get('fpaint') else cv2.dilate(f_('lip'),np.ones((3,3)))>.05;er_=ss(56,64,x);kf=(.85*(1-m_[...,0])*(1-lm_)*(1-.7*er_))[...,None];col=col*(1-kf)+flat*kf;col=(col*(1-cvp)+np.clip(f_('alb'),0,1)*cvp).astype(F32)
        if o.get('fpaint'): # брови и щетина краской: издалека их видно без прядей
            st_=np.clip(cv2.GaussianBlur(np.random.default_rng(7).normal(size=x.shape).astype(F32),(0,0),sigmaX=1.6,sigmaY=.6)*1.6,-1,1);k_=np.clip(cv2.GaussianBlur(f_('bk'),(0,0),.8)*(1.25+.35*st_),0,1)[...,None]*.90;col=col*(1-k_)+hexc(o['brow'][1])*.78*k_
            bd_=.72*cv2.GaussianBlur(f_('beard'),(0,0),1.2)*ss(-75,-40,z);k_=np.clip(bd_*(.62+.55*(fine-.5)+.5*(big-.5)),0,.8)[...,None];col=(col*(1-k_)+hexc(o['beardc'])*.62*k_).astype(F32)
    img=(b if o.get('tone') else b.copy())*(np.array(o['tint'],F32) if o.get('tint') else 1);img[y0:y1,x0:x1]=col
    # шов на шее: соседние куски развёртки приводятся к одному тону
    q_=W2[BT][:,:,3:5].sum(2).min(1)>.05;pv=np.unique(np.stack([BT[q_].reshape(-1),BTU[q_].reshape(-1)],1),axis=0);pv=pv[np.argsort(pv[:,0],kind='stable')];sm_=cv2.GaussianBlur(img,(0,0),5);pxu=lambda i:sm_[((1-BUV[i,1])*(H-1)).astype(int).clip(0,H-1),(BUV[i,0]*(W-1)).astype(int).clip(0,W-1)];inr=lambda i:(BUV[i,0]*W>x0+6)&((1-BUV[i,1])*H>y0+6)&((1-BUV[i,1])*H<y1-6);j_=np.where(pv[1:,0]==pv[:-1,0])[0];A_,B_=pv[j_,1],pv[j_+1,1];nk=lambda i:(BUV[i,1]>.92)&(BUV[i,0]>.22)&(BUV[i,0]<.52);ia,ib=inr(A_),inr(B_);oa,ob=nk(A_),nk(B_);x_=np.concatenate([pxu(A_[ia&ob])/np.maximum(pxu(B_[ia&ob]),.02),pxu(B_[ib&oa])/np.maximum(pxu(A_[ib&oa]),.02)])
    if len(x_)>4:
        rt=np.clip(np.median(x_,0),.6,1.6);mk_=np.ones(img.shape[:2],F32);mk_[y0:y1,x0:x1]=0;img=img*(1+(rt-1)*mk_[...,None])
    img=np.clip(img,0,1).astype(F32)
    g=img.mean(2);hp=np.clip(g-cv2.GaussianBlur(g,(0,0),4),-.03,.03);nrm=nmap((hp*26+fbm(W,H,2.6,seed=9)*.55),.30*o.get('pore',1))
    parts=[];uvc=BUV[tu].mean(1);yy=1-uvc[:,1]
    hands=(yy>.79)&(uvc[:,0]>.33)&(uvc[:,0]<.80);tors=~hd&~hands
    bl=Vb-V
    for q,s_,nm in((hd,o.get('hsc',.62),'h'),(hands,.38,'a'),(tors,.30,'b')):
        if q.sum():parts.append(Part(V[:13380],W2[:13380],t[q],tu[q],BUV,img,nrm,(1-.42*cv2.GaussianBlur(sm,(0,0),2)*o.get('scalp',.9)).astype(F32) if nm=='h' else None,'skin',sc=s_,bl=bl[:13380]))
    return parts,rest
def quilt(p,V,M,o): # стёжка пуховика по высоте в покое
    H,W=p.img.shape[:2];R=lbs2(p.P,p.W,M);a,m=rast((p.uv*[W,-H]+[0,H])[p.tu],p.t,np.concatenate([R,p.W[:,[5,6,9,10]].sum(1,keepdims=True)],1),W,H);y=a[...,1]*1000;st=o.get('step',88);w=fbm(W,H,60,seed=4)-.5;u=(y+w*10)/st;f=np.abs((u%1)-.5)*2;h=np.sqrt(np.clip(1-f**3,0,1));wr=fbm(W,H,26,1.,2.6,seed=6)-.5;seam=np.exp(-((1-f)/.05)**2);ht=h*16+wr*26*(.35+.65*(1-h))+(fbm(W,H,9,1,2,seed=8)-.5)*5
    p.nrm=blend(p.nrm*[1,1,1],nmap(cv2.GaussianBlur(ht.astype(F32),(0,0),1.6),.55));p.img=np.clip(p.img*(.60+.46*h[...,None]+wr[...,None]*.5)*(1-.5*seam[...,None]),0,1).astype(F32)
    n=smoothN(p.P,p.t);yy=R[:,1]*1000;ff=np.abs(((yy/st)%1)-.5)*2;s=M[0][0][0,0];p.P=p.P+n*((np.sqrt(np.clip(1-ff**3,0,1))*.0085-.001)/s*o.get('puff',1))[:,None];return p
def heather(p,c1,c2):
    H,W=p.img.shape[:2];f=fbm(W,H,1.6,2.4,1,seed=11);k=ss(.40,.66,f)[...,None];base=p.img.mean(2,keepdims=True);base=base/np.median(base);p.img=np.clip((hexc(c1)*(1-k)+hexc(c2)*k)*np.clip(base,.3,1.3),0,1).astype(F32);return p
def zipline(p,o):return p
def collar(o,V,M,info): # воротник-стойка: толстая резинка, спереди расходится и ложится на отворот куртки (уже в покое)
    n=120;m=18;a0=o.get('open',.62);P=[];U=[];L=0;ss_=lambda a,b,x:ss(a,b,np.asarray(x,float))
    for i in range(n+1):
        u=i/n;a=a0+(2*np.pi-2*a0)*u;f=min(a,2*np.pi-a);k=float(ss_(a0-.05,1.75,f));e=min(u,1-u)*n/3.5;cap=np.sqrt(max(0.,1-(1-min(e,1))**2))*.92+.08
        yb=1.408+.050*k;yt=yb+.030+.066*k+.0035*np.sin(a*5+1)*k;th=(.0105-.002*k)*cap;fl=float(ss_(1.5,.5,f));sx=np.sin(a);cz=np.cos(a)
        for j in range(m+1):
            q=j/m;st=q<.42 and q/.42 or (1. if q<.58 else (1-q)/.42);h=float(np.clip(st,0,1));side=.5 if q<.42 else (.5*np.cos((q-.42)/.16*np.pi) if q<.58 else -.5);top=np.sin((q-.42)/.16*np.pi)*.0045*cap if .42<q<.58 else 0
            y=yb+(yt-yb)*h+top;bow=.0045*np.sin(h*np.pi)+.012*h*(1-.4*k)+.010*fl*(1-h);rx=.0935+bow+.010*fl;rf=.079+bow+.016*fl;rb=.088+bow*.8;zc=-.010-.016*h*k+.004*fl;r_=side*th
            P.append([sx*(rx+r_),y,zc+cz*((rf if cz>0 else rb)+r_)]);U.append([u*4,q])
    t=[]
    for i in range(n):
        for j in range(m):a=i*(m+1)+j;b=a+m+1;t+=[[a,b,a+1],[b,b+1,a+1]]
    P=np.array(P);W=np.zeros((len(P),25));k=ss(1.49,1.57,P[:,1]);W[:,2]=1-.22*k;W[:,3]=.22*k;H,Wd=512,2048;x=np.arange(Wd)[None]/Wd;yy=np.arange(H)[:,None]/H;wv=(fbm(Wd,H,60,seed=5)-.5)*.0016;rb=(np.abs(np.sin((x+wv)*np.pi*104))**.7)*np.ones((H,1));kn=np.sin(yy*np.pi*2*70+np.sin((x+wv)*np.pi*208)*1.2)*.5+.5;nz=fbm(Wd,H,3,seed=13);nb=fbm(Wd,H,90,seed=21);img=(hexc(o['c'])[None,None]*(.30+.62*rb+.16*kn*rb+.30*nz+.35*(nb-.5))[...,None]*1.25).clip(0,1).astype(F32);U=np.array(U)/[4,1];return Part(P,W,np.array(t),np.array(t),U,img,nmap((rb*5+kn*rb*1.3+nz*1.6).astype(F32),.5),None,'knit',sc=.62)
def alphafix(img,al):
    a=al[...,None];w=cv2.GaussianBlur(al,(0,0),6)[...,None]+1e-4;f=cv2.GaussianBlur(img*a,(0,0),6)
    f=f.reshape(img.shape)/w;far=al<.02;o=np.where(a>.5,img,img*a*.0+np.where(w>.002,f,(img*a).sum((0,1))/max(al.sum(),1)));return np.clip(o,0,1).astype(F32)
def pack_atlas(ps,scale):
    R=[]
    for p in ps:
        H,W=p.img.shape[:2];u=p.uv[np.unique(p.tu)];lo=u.min(0);hi=u.max(0);x0,x1=max(0,int(lo[0]*W)-3),min(W,int(np.ceil(hi[0]*W))+3);y0,y1=max(0,int((1-hi[1])*H)-3),min(H,int(np.ceil((1-lo[1])*H))+3);f=p.sc*scale*(2048/max(H,W) if max(H,W)>=1024 else 1.);R.append([p,x0,y0,x1,y1,max(8,round((x1-x0)*f)),max(8,round((y1-y0)*f))])
    pad=max(2,round(6*scale));order=sorted(range(len(R)),key=lambda i:-R[i][6]);best=None
    for W in range(128,4097,64):
        x=y=h=0;pos={};bad=0
        # полки с заполнением по небу
        sky=[(0,0,W)]
        def fit(w,hh):
            b=None
            for i,(sx,sy,sw) in enumerate(sky):
                if sx+w>W:continue
                j_=i;yy=0;rem=w
                while rem>0:yy=max(yy,sky[j_][1]);rem-=sky[j_][2];j_+=1
                if b is None or yy<b[1]:b=(sx,yy)
            return b
        for i in order:
            w,hh=R[i][5]+2*pad,R[i][6]+2*pad;b=fit(w,hh)
            if b is None:bad=1;break
            pos[i]=b;bx,by=b;n=[]
            for sx,sy,sw in sky:
                if sx+sw<=bx or sx>=bx+w:n.append((sx,sy,sw))
                else:
                    if sx<bx:n.append((sx,sy,bx-sx))
                    if sx+sw>bx+w:n.append((bx+w,sy,sx+sw-bx-w))
            n.append((bx,by+hh,w));n.sort();sky=n
        if bad:continue
        H=max(s[1] for s in sky);H=(H+15)//16*16
        if max(W,H)>4096:continue
        c=W*H*(1+.15*abs(np.log(W/H)))
        if best is None or c<best[0]:best=(c,W,H,pos)
    _,W,H,pos=best;C=np.full((H,W,3),.5,F32);AL=np.ones((H,W),F32);N=np.zeros((H,W,3),F32);N[...,2]=1
    for i,(p,x0,y0,x1,y1,w,h) in enumerate(R):
        bx,by=pos[i];bx+=pad;by+=pad;im=p.img
        if p.alpha is not None and p.kind!='skin':im=alphafix(im,p.alpha)
        rs=lambda q:cv2.copyMakeBorder(cv2.resize(q[y0:y1,x0:x1],(w,h),interpolation=cv2.INTER_AREA if w<(x1-x0) else cv2.INTER_CUBIC),pad,pad,pad,pad,cv2.BORDER_REPLICATE)
        sl=np.s_[by-pad:by+h+pad,bx-pad:bx+w+pad];C[sl]=np.clip(rs(im),0,1)
        if p.alpha is not None:AL[sl]=np.clip(rs(p.alpha),0,1)
        if p.nrm is not None:q=p.nrm.astype(F32);q=q if q.shape[:2]==im.shape[:2] else cv2.resize(q,im.shape[1::-1]);N[sl]=rs(q)
        H0,W0_=im.shape[:2];p.auv=np.stack([((p.uv[:,0]*W0_-x0)/(x1-x0)*w+bx)/W,1-(((1-p.uv[:,1])*H0-y0)/(y1-y0)*h+by)/H],1)
    N/=np.maximum(np.linalg.norm(N,axis=2,keepdims=True),1e-6);return C,AL,N

# ---------- головные уборы жителей: платок с узлом и вязаный берет (сразу в позе покоя) ----------
def _hull(R,c,D,cone=.985):
    q=R-c;L=np.linalg.norm(q,axis=1);u=q/L[:,None];return np.max(np.where(D@u.T>cone,L[None],0),1)
def _grid(na,nb):
    t=[]
    for i in range(na):
        for j in range(nb-1):a=i*nb+j;b=((i+1)%na)*nb+j;t+=[[a,a+1,b],[b,a+1,b+1]]
    return t
def flower(img,x,y,r,col,sd):
    rg=np.random.RandomState(sd);a0=rg.rand()*6;H=img.shape[0]
    for i in range(3):
        a=a0+i*2.1+.5;cv2.ellipse(img,(int(x+np.cos(a)*r*1.15),int(y+np.sin(a)*r*1.15)),(int(r*.55),int(r*.2)),np.degrees(a),0,360,(.13,.26,.12),-1,cv2.LINE_AA)
    for k,m in((1.,1.),(.72,1.22),(.42,.8)):
        for i in range(7):
            a=a0+i*2*np.pi/7+k;cv2.ellipse(img,(int(x+np.cos(a)*r*.52*k),int(y+np.sin(a)*r*.52*k)),(int(r*.44*k)+1,int(r*.30*k)+1),np.degrees(a),0,360,tuple(float(min(1,v*m)) for v in col),-1,cv2.LINE_AA)
    cv2.circle(img,(int(x),int(y)),max(1,int(r*.15)),(.86,.68,.22),-1,cv2.LINE_AA)
def scarf(o,V,M):
    R=lbs2(V[:13380],W2[:13380],M);hw=W2[:13380,4];ey=np.mean([(V[JT[f'eye.{s}____head']]@M[4][0].T+M[4][1]).mean(0) for s in 'LR'],0);HD=R[(R[:,1]>1.40)&(np.abs(R[:,0])<.10)&((hw>.35)|(np.abs(R[:,0])<.072))&(R[:,2]>-.13)];F=R[(hw>.6)&(R[:,2]>0)];zc=(HD[:,2].min()+HD[:,2].max())/2-.012;c=np.array([0,ey[1]+.012,zc]);na,nb=112,44;P=np.zeros((na,nb,3));bp=np.array([0,.10,-1.]);bp/=np.linalg.norm(bp);D=np.zeros((na,nb,3));T=np.zeros((na,nb))
    ax,ay,cy=o.get('ax',.0665),o.get('ay',.0905),ey[1]-.033
    for i in range(na):
        a=i/na*2*np.pi;x=ax*np.sin(a);y=cy+ay*np.cos(a)*(1.04 if np.cos(a)<0 else .98);d=np.hypot(F[:,0]-x,F[:,1]-y);z=F[np.argsort(d)[:6],2].max();d0=np.array([x,y,z])-c;d0/=np.linalg.norm(d0);an=np.arccos(np.clip(d0@bp,-1,1))
        for j in range(nb):
            t=(j/(nb-1))**1.0*.999;T[i,j]=t;D[i,j]=(np.sin((1-t)*an)*d0+np.sin(t*an)*bp)/np.sin(an)
    r=_hull(HD,c,D.reshape(-1,3),.978).reshape(na,nb);r=np.maximum(r,.075)
    for _ in range(3):r=cv2.GaussianBlur(np.vstack([r[-8:],r,r[:8]]),(0,0),2.0,borderType=cv2.BORDER_REPLICATE)[8:-8]
    al=np.arange(na)/na*2*np.pi;kn=np.exp(-((np.abs(al-np.pi))/.75)**2)[:,None];fold=(.0022*np.sin(al*17+3*np.sin(al*2))[:,None]*np.exp(-T*2.2)+.0038*np.sin((al-np.pi)*26)[:,None]*kn*np.exp(-T*3))+.0022*np.sin(T*21+2*np.cos(al)[:,None])*(1-np.exp(-T*4))
    edge=.0045*np.exp(-(T/.035)**2);r=r+o.get('off',.0085)+fold+edge+.012*np.exp(-((T-.62)/.22)**2)*(np.cos(al)[:,None]*.5+.5)
    P=c+D*r[...,None];inn=P[:,0]-D[:,0]*.009-np.stack([np.sin(al)*-.004,np.cos(al)*-.004,0*al],1);P=np.concatenate([inn[:,None],P],1);nb+=1;U=np.zeros((na,nb,2));T2=np.concatenate([np.zeros((na,1)),T],1);rr=.485*(1-T2);U[...,0]=.5+rr*np.sin(al)[:,None];U[...,1]=.5+rr*np.cos(al)[:,None]
    P=P.reshape(-1,3);U=U.reshape(-1,2);t=_grid(na,nb);W=np.zeros((len(P),25));k=ss(1.47,1.41,P[:,1]);W[:,4]=1-k;W[:,2]=k
    # узел и концы
    PP=[P];UU=[U];TT=[np.array(t)];WW=[W];n=len(P);q0=P.reshape(na,nb,3)[na//2,2];K=q0+np.array([0,-.016,.006])
    def add(p,u,t_,w4):
        nonlocal n
        p=np.array(p);w=np.zeros((len(p),25));w[:,4]=w4;w[:,2]=1-np.array(w4);PP.append(p);UU.append(np.array(u));TT.append(np.array(t_)+n);WW.append(w);n+=len(p)
    p=[];u=[];t_=[];A,Bn=16,10
    for i in range(A):
        for j in range(Bn):
            a=i/A*2*np.pi;b=j/(Bn-1)*np.pi;w_=1+.12*np.sin(a*3+b*4);p.append(K+[np.sin(b)*np.cos(a)*.0165*w_,np.cos(b)*.0135,np.sin(b)*np.sin(a)*.0135*w_]);u.append([.5+.1*np.cos(a),.12+.05*b])
    add(p,u,_grid(A,Bn),np.full(len(p),.62))
    for s,L in((1,.115),(-1,.098)):
        p=[];u=[];t_=[];w4=[];m=14;g=9
        for i in range(m+1):
            q=i/m;y=-q*L;wd=.010+.036*np.sin(min(1,q*1.25)*np.pi/2)*(1-.72*max(0,q-.62)/.38);cx=s*(.012+.050*q);cz=.002+.028*np.sin(q*np.pi*.62)-.004*q
            for side in(0,1):
                for j in range(g):
                    h=j/(g-1)*2-1;p.append(K+[cx+h*wd,y-.006+abs(h)*.010*q,cz-h*h*.006+.0045*np.sin(h*5+q*7)*q+(.0016 if side else -.0016)*(1-h*h*.8)]);u.append([.5+s*.16+h*.10,.10+.20*q]);w4.append(.62*(1-q)*(1-q))
        G=2*g
        for i in range(m):
            for j in range(g-1):
                a=i*G+j;b=a+G;t_+=[[a,a+1,b],[b,a+1,b+1]];a+=g;b+=g;t_+=[[a,b,a+1],[b,b+1,a+1]]
        add(p,u,t_,np.array(w4))
    S=768;bg=hexc(o['c']);img=np.ones((S,S,3),F32)*bg;rg=np.random.RandomState(o.get('sd',4));PC=[hexc(x) for x in o.get('fl',['#e9dcc8','#d8737f','#e8b54a','#7f9fc9'])];pts=[]
    for R0,nn_,rd_ in((.455,30,15),(.395,20,25),(.30,13,30),(.20,8,34),(.08,4,30)):
        for i in range(nn_):
            a=i/nn_*2*np.pi+R0*9;flower(img,(.5+R0*np.sin(a))*S,(.5-R0*np.cos(a))*S,rd_*(.85+.3*rg.rand()),PC[rg.randint(len(PC))],rg.randint(9999))
    yy,xx=np.mgrid[0:S,0:S]/S-.5;rad=np.hypot(xx,yy)[...,None]
    for q_,w_ in((.478,.0035),(.425,.002)):
        k=np.exp(-((rad-q_)/w_)**2);img=img*(1-k)+PC[2]*k
    wv=.90+.12*fbm(S,S,2.2,seed=3)+.10*(fbm(S,S,70,seed=8)-.5);img=(img*wv[...,None]).clip(0,1).astype(F32);wn=(np.sin(xx*S*1.5)*np.sin(yy*S*1.5)*.8+fbm(S,S,40,seed=9)*14).astype(F32)
    return Part(np.concatenate(PP),np.concatenate(WW),np.concatenate(TT),np.concatenate(TT),np.concatenate(UU)*[1,1],img,nmap(wn,.35),None,'cloth',sc=.42)
def beret(o,V,M):
    R=lbs2(V[:13380],W2[:13380],M);hw=W2[:13380,4];ey=np.mean([(V[JT[f'eye.{s}____head']]@M[4][0].T+M[4][1]).mean(0) for s in 'LR'],0);HD=R[(hw>.6)&(R[:,1]>ey[1]-.01)];zc=(HD[:,2].min()+HD[:,2].max())/2;c=np.array([0,ey[1]+.03,zc]);na,nb=96,34;P=np.zeros((na,nb,3));U=np.zeros((na,nb,2));al=np.arange(na)/na*2*np.pi;top=HD[:,1].max()
    for j in range(nb):
        q=j/(nb-1)
        for i in range(na):
            a=al[i];fz=np.cos(a);yr=ey[1]+.050+.012*fz-.004*(1-fz*fz)
            if q<.24:h=q/.24;y=yr+.024*h;k=0
            else:h=1;k=(q-.24)/.76;y=yr+.024
            P[i,j]=[a,y,k]
    dirs=np.stack([np.sin(al),0*al,np.cos(al)],1);q_=HD[HD[:,1]>ey[1]+.045]-[0,0,zc];rad=np.array([np.quantile((q_@d),.995) for d in dirs]);rad=cv2.GaussianBlur(np.r_[rad[-9:],rad,rad[:9]][None].astype(F32),(0,0),3)[0][9:-9]
    Q=np.zeros((na,nb,3))
    for j in range(nb):
        k=P[0,j,2];y=P[:,j,1];fl=.5+.5*np.sin(al-.7) # берет набок
        if k<=0:r=rad+.0065+.0022*np.sin(j/(.24*(nb-1))*np.pi);yy=y
        else:r=(rad+.0065)*np.cos(k*np.pi/2)**.8+.030*np.sin(k**.72*np.pi)*(.6+.8*fl);yy=y+(top+.020-y)*np.sin(k*np.pi/2)**.95-.024*fl*np.sin(k*np.pi)
        r=r*(1+.012*np.sin(al*9+k*4)*np.sin(k*np.pi));Q[:,j]=np.stack([np.sin(al)*r,yy,zc+np.cos(al)*r],1);U[:,j]=np.stack([.5+.49*(1-j/(nb-1))*np.sin(al),.5+.49*(1-j/(nb-1))*np.cos(al)],1)
    Pt=Q.reshape(-1,3);W=np.zeros((len(Pt),25));W[:,4]=1;S=512;yy,xx=np.mgrid[0:S,0:S]/S-.5;rr=np.hypot(xx,yy);an=np.arctan2(xx,yy);rib=np.abs(np.sin(an*70))*(rr>.385)+(np.abs(np.sin(rr*330+np.sin(an*np.round(rr*160+4))*.9))*(rr<=.385));nz=fbm(S,S,2.5,seed=5);img=(hexc(o['c'])*(.62+.42*rib+.30*(nz-.5)+.2*(fbm(S,S,60,seed=6)-.5))[...,None]).clip(0,1).astype(F32);t=[[a,c_,b] for a,b,c_ in _grid(na,nb)]
    t=np.array(_grid(na,nb));return Part(Pt,W,t,t,U.reshape(-1,2),img,nmap((rib*3+nz*3).astype(F32),.6),None,'knit',sc=.42),ey[1]+.066

def cardtex(n=4,W=512,H=512,seed=3,dens=46,wisp=.75):
    """листы прядей: n столбцов, корень сверху, к кончику пряди редеют и сходятся"""
    rg=np.random.default_rng(seed);S_=2;a=np.zeros((H*S_,W*S_),F32);c=np.zeros((H*S_,W*S_),F32);cw=W*S_/n
    for j in range(n):
        for _ in range(dens):
            u=rg.normal(.5,.19);u=np.clip(u,.06,.94);L=np.clip(rg.normal(.86,.13),.35,1.);k=rg.normal(0,.05);b=.45+.55*rg.random();w=rg.uniform(1.8,4.2);t=np.linspace(0,1,26);x=(j+np.clip(.5+(u-.5)*(1-.45*wisp*t**1.6)+k*t**2+.012*np.sin(t*7+rg.random()*6),.03,.97))*cw;y=t*L*H*S_*.985
            for i in range(25):
                q=t[i];th=max(1,int(round(w*(1-q**2.2)+.4)));p0=(int(x[i]*8),int(y[i]*8));p1=(int(x[i+1]*8),int(y[i+1]*8));cv2.line(c,p0,p1,float(b*(.72+.42*q)),th,cv2.LINE_AA,3);cv2.line(a,p0,p1,1.,th,cv2.LINE_AA,3)
    a=cv2.resize(a,(W,H),interpolation=cv2.INTER_AREA);c=cv2.resize(c,(W,H),interpolation=cv2.INTER_AREA)/np.maximum(a,.05);return np.clip(c,0,1),np.clip(a*1.25,0,1)
def cardhair(o,rest,V,M,spec,mask,box=None,seed=5):
    """карточки прядей на голове: spec(P мм от глаз, N) -> dir, длина мм, ширина мм, подъём, вес"""
    from scipy.spatial import cKDTree
    rg=np.random.default_rng(seed);R=rest*1000;ey=lbs2(V,W2,M)[JT['eye.L____head']].mean(0)*1000;ey=np.array([0,ey[1],ey[2]]);hd=(W2[:13380,3:5].sum(1)[BT].min(1)>.5);T_=BT[hd];U_=BTU[hd];A=R[T_];fn=np.cross(A[:,1]-A[:,0],A[:,2]-A[:,0]);ar=np.linalg.norm(fn,axis=1)/2;fn/=np.maximum(ar[:,None]*2,1e-9);uc=BUV[U_];H,W=mask.shape
    def smp(uv):return mask[((1-uv[:,1])*(H-1)).astype(int).clip(0,H-1),(uv[:,0]*(W-1)).astype(int).clip(0,W-1)]
    vn=smoothN(R,BT);ct=A.mean(1)-ey;pr=spec(ct,fn);w=ar*smp(uc.mean(1))*pr['w'];N=pr['n'];ti=rg.choice(len(ar),N*5,p=w/w.sum());a,b=rg.random(N*5),rg.random(N*5);f=a+b>1;a[f],b[f]=1-a[f],1-b[f];bc=np.stack([1-a-b,a,b],1);P=(A[ti]*bc[...,None]).sum(1);uv=(uc[ti]*bc[...,None]).sum(1);m=smp(uv);k=m>.35+.3*rg.random(len(m));P,ti,bc=P[k],ti[k],bc[k]
    # разрядить: не ближе шага
    keep=[];g=pr['step'];tr={};q=np.floor(P/g).astype(int)
    for i in range(len(P)):
        c=tuple(q[i]);ok=True
        for dx in(-1,0,1):
            for dy in(-1,0,1):
                for dz in(-1,0,1):
                    for j in tr.get((c[0]+dx,c[1]+dy,c[2]+dz),[]):
                        if ((P[i]-P[j])**2).sum()<g*g:ok=False;break
        if ok:tr.setdefault(c,[]).append(i);keep.append(i)
        if len(keep)>=N:break
    P,ti,bc=P[keep],ti[keep],bc[keep];n0=(vn[T_[ti]]*bc[...,None]).sum(1);n0/=np.linalg.norm(n0,axis=1,keepdims=True);s=spec(P-ey,n0,rg);d=s['d'];d=d-n0*(d*n0).sum(1,keepdims=True);d/=np.maximum(np.linalg.norm(d,axis=1,keepdims=True),1e-6);L_=s['len'];Wd=s['wid'];lf=s['lift'];gr=s['grav'];K=s.get('seg',4)
    hv=np.where(W2[:13380,3:5].sum(1)>.3)[0];kt=cKDTree(R[hv]);C=[P-n0*1.0];D=d*(1-lf[:,None]*.75)+n0*lf[:,None];D/=np.linalg.norm(D,axis=1,keepdims=True)
    for j in range(K):
        X=C[-1]+D*(L_/K)[:,None];_,ii=kt.query(X,k=3);nn=vn[hv[ii]].mean(1);nn/=np.linalg.norm(nn,axis=1,keepdims=True);h=((X-R[hv[ii]].mean(1))*nn).sum(1);mn=s['off']*min(1,(j+1)/1.5);X=X+nn*np.clip(mn-h,0,None)[:,None];C.append(X);D=D+np.array([0,-1,0])*(gr/K)[:,None]+rg.normal(size=D.shape)*.07;D/=np.linalg.norm(D,axis=1,keepdims=True)
    C=np.stack(C,1);n_=len(P);sd=np.cross(d,n0);sd/=np.maximum(np.linalg.norm(sd,axis=1,keepdims=True),1e-6);tw=rg.normal(0,.35,n_);sd=sd*np.cos(tw)[:,None]+n0*np.sin(tw)[:,None];col=rg.integers(0,4,n_);VV=[];UU=[];TT=[];NV=[]
    for j in range(K+1):
        t=j/K;wj=Wd*(1-.35*t)*.5;_,ii=kt.query(C[:,j]);nr=vn[hv[ii]];nr=nr*.75+n0*.25
        for e in(-1,1):VV.append(C[:,j]+sd*wj[:,None]*e);UU.append(np.stack([(col+.5+e*.47)/4,np.full(n_,1-t*.985-.005)],1));NV.append(nr+sd*e*.35)
    VV=np.stack(VV,1).reshape(-1,3);UU=np.stack(UU,1).reshape(-1,2);NV=np.stack(NV,1).reshape(-1,3);NV/=np.linalg.norm(NV,axis=1,keepdims=True);m_=2*(K+1);b0=np.arange(n_)[:,None]*m_
    for j in range(K):q=2*j;TT+=[b0+[q,q+1,q+3],b0+[q,q+3,q+2]]
    T2=np.concatenate(TT).reshape(-1,3);c,al=cardtex(seed=seed,**s.get('tex',{}));img=np.clip(srgb(lin(hexc(s['c']))[None,None]*(c[...,None]**1.4)*2.1),0,1).astype(F32);Wt=np.zeros((len(VV),25));Wt[:,4]=1;p=Part(VV/1000,Wt,T2,T2,UU,img,nmap((c*al*90).astype(F32),.35),al.astype(F32),'hair',sc=s.get('sc',.45),bl=None);p.rest=1;p.nv=NV;return p
def hs_kasper(P,N,rg=None): # по фото: виски и затылок короткие, верх длиннее, зачёсан набок и вперёд
    X,Y,Z=P.T;top=ss(46,78,Y);fr=ss(5,48,Z)*ss(30,60,Y);sd=1-top;bk=ss(-60,-105,Z);J=(lambda k:np.zeros(len(X))) if rg is None else (lambda k:rg.normal(0,k,len(X)));sg=np.sign(X);J2=(lambda a,b:np.full(len(X),(a+b)/2)) if rg is None else (lambda a,b:rg.uniform(a,b,len(X)))
    d=np.stack([(.78+J(.26))*top+.42*fr+.06*sg*sd,-.95*sd-.10*fr+J(.10),(.62+J(.22))*top+.40*fr+.12*sd*(1-bk)-.75*bk*top],1)
    L=(8+2.5*J2(0,1)+5*ss(10,46,Y))*sd+top*J2(26,42)*(1-.35*bk)+fr*J2(0,16);return dict(w=np.where(Y>-62,1,0)*(1+.7*top),n=1050,step=5.0,d=d,len=L,wid=J2(9,15)*(.75+.35*top),lift=(.07*sd+top*J2(.10,.34)*(1-.4*bk)+.05*fr),grav=.25*sd+.62*top+.55*fr,off=1.2+4.2*top,c='#4a3427',sc=.42,seg=4,tex=dict(dens=44))
def bd_kasper(P,N,rg=None):
    X,Y,Z=P.T;J=(lambda k:np.zeros(len(X))) if rg is None else (lambda k:rg.normal(0,k,len(X)));sg=np.sign(X);J2=(lambda a,b:np.full(len(X),(a+b)/2)) if rg is None else (lambda a,b:rg.uniform(a,b,len(X)));mu=ss(-82,-74,Y)
    d=np.stack([sg*((.42+.40*ss(4,22,np.abs(X)))*mu-.10*(1-mu))+J(.14),-.7*mu-1.0*(1-mu),.30+J(.1)],1);L=mu*J2(8,12)+(1-mu)*J2(10,17);return dict(w=np.ones(len(X)),n=360,step=3.6,d=d,len=L,wid=J2(6,10),lift=.42-.14*mu,grav=.5*(1-mu)+.25*mu,off=1.2,c='#6a4029',sc=.30,seg=3,tex=dict(dens=30,wisp=.9))
def hs_hero(P,N,rg=None): # короткая стрижка с рваной чёлкой вперёд
    X,Y,Z=P.T;top=ss(34,64,Y);fr=ss(5,48,Z)*ss(22,50,Y);sd=1-top;bk=ss(-60,-105,Z);J=(lambda k:np.zeros(len(X))) if rg is None else (lambda k:rg.normal(0,k,len(X)));sg=np.sign(X);J2=(lambda a,b:np.full(len(X),(a+b)/2)) if rg is None else (lambda a,b:rg.uniform(a,b,len(X)))
    d=np.stack([J(.28)*top-.10*top+.06*sg*sd,-.95*sd-.15*fr+J(.1),(.9+J(.15))*top+.5*fr+.18*sd*(1-bk)],1);L=(7+J2(0,2))*sd+top*J2(15,24)+fr*J2(0,5);return dict(w=np.where(Y>-55,1,0)*(.95+.35*top),n=2300,step=3.2,d=d,len=L*(.85+.2*top),wid=J2(3.8,6.8)*(.8+.2*top),lift=(.24*sd+top*J2(.20,.48)+.05*fr),grav=.15*sd+.35*top+.5*fr,off=3.9+.4*top,c='#46301f',sc=.30,seg=3,tex=dict(dens=26,wisp=.8))
