import os
HC_={};HT_=(o['hairm'][1] if o.get('hairm') else o['hair']) if name!='hero' else '#3a2113';HCD=(lin(hexc(o['scalpc']))*1.3 if o.get('skinp') else lin(hexc(HT_))*(1. if name=='hero' else .45));PF=.55 if name=='hero' else 1. if male else .55
# карты лица (исполняется внутри cinebake.py): цвет, нормали, шероховатость, морщины
N=2048;u0,u1,t0_,t1_=FU;uvt=np.concatenate([uvq[:,[0,1,2]],uvq[:,[0,2,3]]]);px=np.stack([(uvt[...,0]-u0)/(u1-u0)*N,((1-uvt[...,1])-t0_)/(t1_-t0_)*N],-1)
PM=P1*1000;NN=smoothN(P1,t1);keep=((px[...,0].max(1)>0)&(px[...,0].min(1)<N)&(px[...,1].max(1)>0)&(px[...,1].min(1)<N))
at,mk=rast(px[keep],t1[keep],np.concatenate([PM-EY,NN,AO[:,None]],1),N,N);x,y,z=at[...,0],at[...,1],at[...,2];ax=np.abs(x);nz_=at[...,5];ao=at[...,6]
ym=MO[1]-EY[1];zm=MO[2]-EY[2];R_=lambda sc,sd,sx=1,sy=1:fbm(N,N,sc,sx,sy,seed=sd)
G=lambda q,s_:cv2.GaussianBlur(q.astype(F32),(0,0),s_)
gs=lambda d,w:np.exp(-(d/w)**2)
# --- основа: голая кожа MakeHuman, крупно
sk=o['skin'];b=cv2.imread(A+f'textures/skin_{sk}_bare.jpg')[...,::-1].astype(F32)/255;H0,W0=b.shape[:2];M_=np.float32([[N/((u1-u0)*W0),0,-u0*W0*N/((u1-u0)*W0)],[0,N/((t1_-t0_)*H0),-t0_*H0*N/((t1_-t0_)*H0)]]);col=np.clip(cv2.warpAffine(b,M_,(N,N),flags=cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE),0,1)
# нарисованные глаза убрать: вокруг щели закрасить
de=np.minimum(*[np.sqrt((x-(e[0]-EY[0]))**2+(y-(e[1]-EY[1]))**2+(z-(e[2]-EY[2]))**2)-e[3] for e in eyes]);slit=((de<1.6)&(z>5))|((np.hypot((ax-33.5)/20.5,(y-3.5)/9.5)<1)&(z>-10));msk=cv2.dilate((slit*255).astype(np.uint8),np.ones((25,25)));sm_=cv2.resize(col,(512,512),interpolation=cv2.INTER_AREA);mm=(cv2.resize(msk,(512,512))>0).astype(np.uint8);inp=cv2.inpaint((sm_*255).astype(np.uint8),mm,9,cv2.INPAINT_TELEA).astype(F32)/255;k_=G(msk/255.,9)[...,None];col=col*(1-k_)+cv2.resize(G(inp,3) if 0 else cv2.GaussianBlur(inp,(0,0),2),(N,N),interpolation=cv2.INTER_CUBIC)*k_
q=(ax<60)&(y<30)&(y>-60)&(z>-20)&(ax>12);tone=hexc(o['tone']) if 'tone' in o else np.clip(np.median(col[q],0)*np.array(o.get('tint',[1,1,1]))*.5+np.array(hexc('#d3a48c' if male else '#dcae98'))*.5*np.array(o.get('tint',[1,1,1])),0,1);col=col*(tone/np.median(col[q],0))
# ровнее: крупные пятна MakeHuman смягчить
lo=cv2.GaussianBlur(cv2.resize(col,(256,256),interpolation=cv2.INTER_AREA),(0,0),12);lo=cv2.resize(lo,(N,N),interpolation=cv2.INTER_CUBIC);md=np.median(lo[q],0);col=col*(md/np.maximum(lo,.05))**.55
L0=lin(np.clip(col,0,1))
red=lambda m_,k_:np.stack([1+.10*k_*m_,1-.26*k_*m_,1-.24*k_*m_],-1)
nose=gs(ax,13)*gs(y+34,20)*ss(8,16,z-10);cheek=gs(ax-40,17)*gs(y+36,17);chin=gs(x,17)*gs(y-(ym-22),11);undereye=gs(ax-31,15)*gs(y+13,6.5);crease=gs(y-(9.2-.010*(ax-31)**2),1.5)*gs(ax-32,13)*(z>0);lidz=gs(ax-33,19)*gs(y-3,11)*(z>0);fore=ss(24,38,y)
m1=R_(110,41);m2_=R_(46,42);mot=(m1-.5)*1.4+(m2_-.5)*1.1
L0*=red(nose*.85+cheek*.75+chin*.45,1.);L0*=red(mot,.55);L0*=np.stack([1-.10*undereye,1-.14*undereye,1-.06*undereye],-1);L0*=np.stack([1-.05*lidz,1-.13*lidz,1-.12*lidz],-1);L0*=np.stack([1-.16*crease,1-.24*crease,1-.24*crease],-1);L0*=np.stack([1+.02*fore,1+.01*fore,1-.07*fore],-1)
# зона бритья: чуть холоднее
sh_=ss(ym+22,ym+8,y)*ss(ym-60,ym-30,y)*ss(5,20,z+70);L0*=np.stack([1-.07*sh_,1-.02*sh_,1+.03*sh_],-1)
# губы
lip_t=np.clip((lin(np.clip(col,0,1))[...,0]-lin(np.clip(col,0,1))[...,1]*1.0),0,1);lx=(x/27.5);up=4.6*np.clip(1-lx**2,0,1)**.7*(1-.20*gs(x,3.2))+.4;dn=8.2*np.clip(1-lx**2,0,1)**.75+.3
yl=y-ym-(-.0012*x*x);lip=ss(up+1.1,up-1.1,yl)*ss(-dn-1.4,-dn+1.2,yl)*(ax<28.5)*(z>zm-22);lip=G(lip,2.2)
# --- рельеф, мм
h=np.zeros((N,N),F32);rng=np.random.default_rng(3);pxmm=.27*0+float(np.median(np.sqrt((np.gradient(x,axis=1)[q])**2+(np.gradient(y,axis=1)[q])**2+(np.gradient(z,axis=1)[q])**2)));log('мм на точку',round(pxmm,3))
pj0=.0 if o.get('ct') else .2
def pores(cell,seed,amp): # ямки со случайным центром в клетке
    g=np.random.default_rng(seed);c=int(N/cell);jx=g.random((c+2,c+2));jy=g.random((c+2,c+2));sz=g.random((c+2,c+2));yy,xx=np.mgrid[0:N,0:N].astype(F32)/cell;ix=xx.astype(int);iy=yy.astype(int);d=np.full((N,N),9.,F32);sv=np.zeros((N,N),F32)
    for a in(-1,0,1):
        for b_ in(-1,0,1):
            i=np.clip(ix+a,0,c+1);j_=np.clip(iy+b_,0,c+1);dd=(xx-(ix+a+pj0+(1-2*pj0)*jx[j_,i]))**2+(yy-(iy+b_+pj0+(1-2*pj0)*jy[j_,i]))**2;m=dd<d;d=np.where(m,dd,d);sv=np.where(m,sz[j_,i],sv)
    return np.exp(-d/(.050+.05*sv))*(.35+.65*sv)*amp
pz=np.clip(.35+.9*nose+.75*cheek+.45*fore*gs(x,45)+.5*chin,0,1.3)*(1-lip)*ss(1.5,6,de);po=pores(.95/pxmm,5,1.)*pz;po2=pores(.55/pxmm,6,1.)*(.35+.65*pz)*(1-lip)
gr=R_(1.0/pxmm*3.2,51)-.5;gr2=R_(3.2,52)-.5
h-=(.055*po+.022*po2)*PF*(1+.35*age);h+=(gr*.030*(1-lip)+gr2*.010)*PF
# тонкая сетка кожи: две косые штриховки
st1=R_(26,53,3.2,.8)-.5;st2=R_(26,54,.8,3.2)-.5;h+=(np.minimum(st1,st2))*.03*(1-lip)
# губы: вертикальные складочки
fl=R_(9,55,5.0,.55);h+=lip*(-.10*np.abs(fl-.5)*2+.02)*(.45 if o.get('ct') else 1.)
wig=lambda sd,a_:(R_(60,sd)-.5)*a_
def groove(d,w,dp,bul=.45):return -dp*np.exp(-(d/w)**2)+dp*bul*np.exp(-((np.abs(d)-w*2.1)/(w*1.3))**2)
# --- морщины по каналам: лоб, межбровье, «лапки» и складки улыбки
w1=np.zeros((N,N),F32);w2=np.zeros((N,N),F32);w3=np.zeros((N,N),F32)
for i,(y0_,d_) in enumerate([(33,.5),(41,.8),(49.5,1.),(58,.85),(66,.5)]):
    c_=y0_+2.6*np.cos(ax/26)-.0016*ax*ax+wig(60+i,3.4);br=ss(.26,.55,R_(120,70+i,1.,1.));w1+=groove(y-c_,1.0,.42*d_)*ss(58,38,ax)*(.45+.55*br)
for sg in(-1,1):
    for x0_,y1_,y2_,d_ in((6.2,8,33,.9),(11.5,10,28,.6),(2.2,14,26,.35)):
        w2+=groove(x*sg-(x0_+.10*(y-14)+wig(80+int(x0_*3)+sg,2.2)),.95,.42*d_)*ss(y1_-4,y1_+5,y)*ss(y2_+5,y2_-5,y)
w2+=groove(y-(4.5+wig(88,1.6)-.02*x*x),.9,.30)*ss(12,6,ax)
cx_=ax-47.5
for a_,L1,d_ in((.62,17,.7),(.28,20,1.),(-.05,21,1.),(-.38,18,.85),(-.72,14,.55)):
    ca,sa=np.cos(a_),np.sin(a_);tq=cx_*ca+(y-(-1))*sa;dq=-cx_*sa+(y-(-1))*ca+wig(90+int(a_*10),1.6)+.010*tq*tq*np.sign(a_+.001);w3+=groove(dq,.75,.36*d_)*ss(1,7,tq)*ss(L1+4,L1-5,tq)
for y0_,d_ in((-11.5,.6),(-15.5,.45)):w3+=groove(y-(y0_+.0075*(ax-31)**2+wig(96,1.6)),.8,.26*d_)*ss(16,22,ax)*ss(50,40,ax)
# носогубная: дуга от крыла носа к уголку рта
w3k=w3.copy();ty=np.clip((y-(-33))/((ym-6)-(-33)),-.3,1.4);xn=16.5+20*np.clip(ty,0,1.4)**1.25-3.5*np.sin(np.clip(ty,0,1)*np.pi);w3+=groove(ax-(xn+wig(98,1.6)),1.5,.62,.5)*ss(-.12,.12,ty)*ss(1.28,.95,ty);w3+=groove(ax-(xn+6.5+4*ty),1.3,.26,.4)*ss(.35,.6,ty)*ss(1.2,.9,ty)
if o.get('ct'):w3=w3k # складка улыбки есть в самой форме
# постоянные следы: слабая носогубка, складка века, пара линий на лбу
fk=0. if o.get('ct') else (1. if male else .42);h+=fk*(.22+.9*age)*w3*(ax<42)*(y<-25)+(.10*fk+.75*age)*w1+(.10*fk+.65*age)*w2+.7*age*w3*(y>-20);bag=gs(ax-31,13)*gs(y+15,4.5)*(z>0);h+=age*.5*(gs(y+13,3.)-gs(y+18.5,1.6))*gs(ax-31,14)*(z>0)
for w_ in(w1,w2,w3):w_*=(1-lip)*ss(.5,3,de)
# --- щетина: линия челюсти и подбородка, лёгкая над губой
rest=R0[:13380];uvp=BUV*[2048,-2048]+[0,2048];cr=lambda q_:cv2.warpAffine(q_.astype(F32),M_,(N,N),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
if hero or o.get('ph'):
    rest=R0[:13380];uvp=BUV*[2048,-2048]+[0,2048];pa,S_,mp=photomap(o,rest,M,2048,2048,uvp);cr=lambda q_:cv2.warpAffine(q_.astype(F32),M_,(N,N),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE);bd=cr(S_(mp['beard']).astype(F32)*ss(-.05,.12,pa[...,2]))*(.25+.75*ss(66-EY[2],104-EY[2],z+0));
    a_,b_b,sm=scalp(o['skin']);fw_=ss(.12,.32,pa[...,2])*(pa[...,3]>.6)*(pa[...,1]<230);HMk=sm*(1-fw_)+S_(mp['hair'])*fw_;B0=shape(MS_());er=((np.abs(B0[:13380,0])>(.75 if o.get('skinp') else .705 if hero else .66))&(B0[:13380,2]<.74)&(B0[:13380,2]>.18)&(B0[:13380,1]>7.6)&(B0[:13380,1]<8.36)).astype(float);ea,_=rast(uvp[BTU],BT,er[:,None],2048,2048);HMk=(HMk*(1-ss(.1,.6,cv2.GaussianBlur(ea[...,0].astype(F32),(0,0),3)))).astype(F32)
    if hero and o.get('skinp'): # виски, темя и затылок: обычная линия роста; снимок решает только спереди
        xa_,_=rast(uvp[BTU],BT,np.stack([np.abs(rest[:,0])*1000,rest[:,1]*1000-EY[1],rest[:,2]*1000-EY[2]],1),2048,2048);xh_,yh_,zh_=[xa_[...,i] for i in range(3)];sd_=np.maximum(np.maximum(ss(46,58,xh_),ss(-45,-70,zh_)),ss(68,78,yh_));HMk=HMk*(1-sd_)+np.maximum(HMk,sm)*sd_;HMk=(HMk*ss(-74,-58,yh_+.10*zh_)*(1-ss(.04,.35,cv2.GaussianBlur(rast(uvp[BTU],BT,((np.abs(B0[:13380,0])>.700)&(B0[:13380,2]<.70)&(B0[:13380,2]>.20)&(B0[:13380,1]>7.60)&(B0[:13380,1]<8.16)).astype(float)[:,None],2048,2048)[0][...,0].astype(F32),(0,0),4)))).astype(F32)
    HMk_=lambda:HMk
    yc=c5('jaw____tail')[1]+3-EY[1];ud=ss(yc+16,yc+2,y)*ss(yc-22,yc-6,y)*ss(-70,-30,z)*ss(.30,.02,cr(pa[...,2]))*.8;D=np.clip(np.maximum(G(bd,5),ud*ss(62,40,ax)),0,1)*(1-lip)*(y<-20)
    must=ss(up+1.5,up+4.5,yl)*ss(ym+19,ym+12,y)*ss(33,24,ax)*ss(1.5,4,ax)*.55+gs(x,6)*ss(-dn-2,-dn-4,yl)*ss(-dn-16,-dn-9,yl)*.5;side_=ss(44,56,ax)*ss(ym+34,ym+6,y)*ss(ym-40,ym-18,y)*ss(-62,-38,z)*.40;BD=np.clip(np.maximum(np.maximum(D*1.05,must*.6*(1-lip)),side_*.55),0,1)
    if os.path.exists(f"/home/claude/like/{o['ph']}.beard.npy"):BD=np.clip(cr(mp['beard']).astype(F32)*(1-.9*lip),0,1)
else:
    a_,b_b,sm=scalp(sk);HMk=sm.copy() if male else np.zeros_like(sm)
    if HMk.shape!=(2048,2048):HMk=cv2.resize(HMk,(2048,2048))
    B0=shape(MS_() if male else macro('female',.5,.5,.5));er=((np.abs(B0[:13380,0])>.66)&(B0[:13380,2]<.74)&(B0[:13380,2]>.18)&(B0[:13380,1]>7.6)&(B0[:13380,1]<8.36)).astype(float);ea,_=rast(uvp[BTU],BT,er[:,None],2048,2048)
    if o.get('hairm'): # кожа под причёской: где до волос меньше 14 мм наружу
        from scipy.spatial import cKDTree
        it=item('hair',o['hairm'][0]);ph=Prox(it['file'].split('/')[1][:-5]);HP=(ph.fit(V)@M[4][0].T+M[4][1])*1000;_,hal=rd(it['material']['diffuse']);tb=HP[ph.t];sa=[];rg0=np.random.default_rng(2);tk=rg0.choice(len(tb),60000,p=(lambda a:a/a.sum())(np.linalg.norm(np.cross(tb[:,1]-tb[:,0],tb[:,2]-tb[:,0]),axis=1)));u_,v_=rg0.random(60000),rg0.random(60000);f_=u_+v_>1;u_[f_],v_[f_]=1-u_[f_],1-v_[f_];SP=tb[tk][:,0]*(1-u_-v_)[:,None]+tb[tk][:,1]*u_[:,None]+tb[tk][:,2]*v_[:,None]
        ub=ph.uv[ph.tu[tk]];uv__=ub[:,0]*(1-u_-v_)[:,None]+ub[:,1]*u_[:,None]+ub[:,2]*v_[:,None]
        if hal is not None:al_=hal[((1-uv__[:,1])*(hal.shape[0]-1)).astype(int).clip(0,hal.shape[0]-1),(uv__[:,0]*(hal.shape[1]-1)).astype(int).clip(0,hal.shape[1]-1)];SP=SP[al_>.45]
        nrm0=smoothN(rest,BT);d_,_=cKDTree(SP).query(rest*1000+nrm0*6);hv=ss(15,7,d_)*(rest[:,1]*1000>EY[1]-95)*(W2[:13380,4]>.5);hv2,_=rast(uvp[BTU],BT,hv[:,None].astype(np.float32),2048,2048);HMk=np.maximum(HMk*(1 if male else 0),cv2.GaussianBlur(hv2[...,0].astype(F32),(0,0),9))
    HMk=(HMk*(1-ss(.1,.6,cv2.GaussianBlur(ea[...,0].astype(F32),(0,0),3)))).astype(F32);HMk_=lambda:HMk
    yc=c5('jaw____tail')[1]+3-EY[1];am=o.get('beard',0.) if male else 0.;big=R_(70,71)*.5+R_(160,72)*.5
    cheek_=ss(ym+26,ym-6,y-(ax-26)*.55);side=ss(24,38,ax);chn=ss(ym-6,ym-20,y);must=ss(up+1.5,up+4.5,yl)*ss(ym+19,ym+12,y)*ss(33,24,ax)*ss(1.,3.4,ax);soul=ss(9,4,ax)*ss(ym-8,ym-11,y)*ss(ym-24,ym-18,y);D=np.clip(np.maximum(np.maximum(side*cheek_,chn),np.maximum(must*.9,soul)),0,1)*ss(yc-52,yc-16,y)*(1-lip)*ss(-62,-30,z);BD=np.clip(D*(.45+.8*big)*min(1.15,am*1.25),0,1)
BD=BD*o.get('stub',1.);bc=lin(hexc(o.get('beardc',o['hair'] if not hero else '#6e4230')));dots=pores(.62/pxmm,8,1.);k_=(np.clip(BD,0,1)*(.36 if hero else .20))[...,None];L0=L0*(1-k_)+bc*.9*k_;k_=np.clip(dots*BD*1.15,0,.62)[...,None];L0=L0*(1-k_)+bc*.35*k_;h+=.02*dots*BD
# поры темнее, веснушки, родинки
L0*=(1-(.16*po+.07*po2)*PF)[...,None]*(1+.10*(gr*2))[...,None]
fr=pores(3.2/pxmm,14,1.);frm=(R_(150,15)>.52)*np.clip(nose+cheek*1.2,0,1);k_=(np.clip(fr-.55,0,1)*1.1*frm*(.35 if hero else o.get('freck',.25)))[...,None];L0=L0*(1-k_)+L0*np.array([.70,.52,.40])*k_
rm_=np.random.default_rng(sum(map(ord,name)));
if o.get('_tx'):
    T_=o['_tx'];ti=cr(T_['tint']-1);L0*=lin(np.clip((1+ti*.75)*.7,0,1))/lin(np.array([.7]));bm_=np.clip(cr(T_['brow'])/.26,0,1)[...,None]*.38;L0=L0*(1-bm_)+lin(hexc(o['brow'][1]))*.8*bm_
    for ux,uy,mv in T_['moles']:
        cx,cy=M_@np.array([ux/T_['k'],uy/T_['k'],1.])
        if not(8<cx<N-8 and 8<cy<N-8):continue
        ci,cj=int(cy),int(cx);rr=int(5/pxmm);i0,i1,j0,j1=max(ci-rr,0),ci+rr,max(cj-rr,0),cj+rr;dd=np.sqrt((x[i0:i1,j0:j1]-x[ci,cj])**2+(y[i0:i1,j0:j1]-y[ci,cj])**2+(z[i0:i1,j0:j1]-z[ci,cj])**2);k_=(gs(dd,.55+.05*mv)*np.clip(.2+mv*.055,0,.75))[...,None];L0[i0:i1,j0:j1]=L0[i0:i1,j0:j1]*(1-k_)+np.array([.10,.045,.028])*k_;h[i0:i1,j0:j1]+=.07*k_[...,0]
for mx,my,mr in(() if o.get('_tx') else ((-37,-28,.9),(24,-61,.75),(45,-9,.7),(-18,47,.65)) if hero else [(rm_.uniform(-50,50),rm_.uniform(-75,55),rm_.uniform(.5,.85)) for _ in range(3)]):
    k_=(gs(np.hypot(x-mx,y-my),mr)*(z>-10)*.75)[...,None];L0=L0*(1-k_)+np.array([.075,.032,.020])*k_;h+=.12*k_[...,0]
# губы: цвет
lpk=o.get('lip');lc=lin(hexc(lpk[0] if lpk else o.get('lipc','#b0665a' if male else '#b8645c')));k_=(lip*(.62 if not lpk else .55+.4*lpk[1]))[...,None];L0=L0*(1-k_)+lc*(.75+.5*fl)[...,None]*k_;edge=ss(.15,.5,lip)*ss(.95,.6,lip);L0*=(1-.08*edge)[...,None]
if o.get('skinp'): # кожа с фото: цвет из проекции, поры и рельеф поверх
    SK_=np.load(o['skinp']);a0,a1,b0,b1=SK_['win'];z4=2048/int(SK_['S']);M4=(np.vstack([M_,[0,0,1]])@np.array([[z4,0,b0*z4],[0,z4,a0*z4],[0,0,1]]))[:2].astype(np.float32);ck=lambda k_:cv2.warpAffine(SK_[k_].astype(F32),M4,(N,N),flags=cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
    cvp=np.clip(ck('cov'),0,1)[...,None];lip=np.clip(G(ck('lip'),1.5),0,1)*(ax<32);pf=((1-(.035*po+.03*po2)*PF)*(1+.10*(gr*2)))[...,None];L0=L0*.12+lin(hexc(o['tone']))*pf*(1+(R_(90,33)-.5)*.10)[...,None]*.88;L0=L0*(1-cvp)+lin(np.clip(ck('alb'),0,1))*pf*cvp;L0*=red(nose*.20+cheek*.30+chin*.12,1.);L0*=(1-.62*ss(.42,.14,ao)*gs(np.hypot(ax-11,(y+45)*.8),13)*(z<zm+6))[...,None];dt_=ck('det');h+=np.clip(G(dt_,1.2)-G(dt_,7),-.25,.15)*.55*cvp[...,0]*(1-lip)*ss(1.5,5,de)
if hero and o.get('skinp'): # щетина с фото: полоса по челюсти и подбородку, над губой едва заметна
    BD=np.clip(BD*(1-.45*ss(ym-34,ym-52,y)),0,1);q9=np.clip(np.maximum(BD,must*.34*(1-lip))*(.72+.75*(R_(46,77)-.5)+.5*(R_(12,78)-.5)),0,1);k_=(q9*.36)[...,None];L0=L0*(1-k_)+L0*np.array([.50,.40,.34])*k_;k_=np.clip(dots*BD*1.0,0,.50)[...,None];L0=L0*(1-k_)+bc*.34*k_
seam=gs(yl+.4,1.1)*(ax<27)*(z>zm-22);L0*=(1-.35*seam*np.array([.7,1.1,1.1])[:,None,None]).transpose(1,2,0) if 0 else np.stack([1-.28*seam,1-.42*seam,1-.42*seam],-1)
# полость рта, внутренний край век, слёзное мясцо
inn=ss(.30,.12,ao)*(z<zm-4)*(np.abs(y-ym)<20)*(ax<34);L0=L0*(1-inn[...,None])+np.array([.30,.055,.050])*inn[...,None]
wl=ss(1.25,.35,de)*(z>-6);
if o.get('skinp'):wl=np.clip(ck('inner'),0,1)*ss(4,2,de)
L0=L0*(1-wl[...,None]*.8)+np.array([.52,.20,.165])*wl[...,None]*.8;cr_=gs(ax-(EY[0]*0+18.6),3.)*gs(y+2.5,3.2)*ss(3.4,1.0,de);L0=L0*(1-cr_[...,None]*.7)+np.array([.50,.13,.10])*cr_[...,None]*.7
# подводка тенью у корней ресниц
lsh=ss(3.0,1.2,de)*ss(.2,1.0,de)*(y>-2);
if o.get('skinp'):lsh=lsh*0
mk_=float(o.get('makeup') or 0);L0*=(1-(.22+.55*mk_+(.34 if o.get('skinp') else 0))*lsh)[...,None]
if mk_:
    lidm=ss(9.5,3.,de)*ss(.6,1.6,de)*(y>-1)*(z>0)*(ax<50);k_=(lidm*mk_*.42)[...,None];L0=L0*(1-k_)+L0*np.array([.42,.30,.30])*k_;wing=ss(1.6,.3,np.abs(y-(1.0+(ax-47)*.42)))*ss(45,47,ax)*ss(55,50,ax)*(z>-5);L0*=(1-.75*mk_*wing)[...,None];bl_=gs(ax-44,14)*gs(y+26,11);k_=(bl_*mk_*.35)[...,None];L0=L0*(1-k_)+L0*np.array([1.05,.66,.66])*k_
# --- тень пор и складок в цвет
cv_=np.clip((h-G(h,3))*9,-.5,.12)
L1=L0*(1+cv_*.55)[...,None];hmF=np.clip(G(cr(HMk_()),26)*1.05,0,1);k_=(np.clip(hmF*1.1,0,1)*.88*(1-cvp[...,0]) if o.get('skinp') else hmF*(.93 if hero else .72))[...,None];L1=L1*(1-k_)+HCD*(.70 if o.get('skinp') else .8)*k_;img=np.clip(srgb(np.clip(L1,0,1)),0,1).astype(F32)
# --- нормали: реальный наклон
def nrm_(q_):
    gx=cv2.Sobel(q_.astype(F32),cv2.CV_32F,1,0,ksize=3)/8/pxmm;gy=cv2.Sobel(q_.astype(F32),cv2.CV_32F,0,1,ksize=3)/8/pxmm;n_=np.dstack([-gx,gy,np.ones_like(gx)]);return n_/np.linalg.norm(n_,axis=2,keepdims=True)
NM=nrm_(G(h,.7)*1.5)
rough=.50-.10*np.clip(nose*1.1+fore*gs(x,38)*.8+chin*.4,0,1)-.13*lip+.05*cheek+.10*np.clip(BD,0,1)-.05*lidz+(R_(38,61)-.5)*.10+.10*po;rough=rough*(1-wl)+.14*wl;rough=np.clip(rough,.1,.8)
cav=np.clip(1+cv_*1.3-.35*po,0.2,1)
edge_=np.minimum(np.minimum(np.arange(N)[None]*np.ones((N,1)),N-1-np.arange(N)[None]),np.minimum(np.arange(N)[:,None]*np.ones((1,N)),N-1-np.arange(N)[:,None]));fmask=ss(4,70,edge_)*G((mk>0).astype(F32),1.)
wq_=np.dstack([np.clip(.5+w_*.62,0,1) for w_ in(w1,w2,w3)])
sv=lambda f,im,q_:(cv2.imwrite(OUT+f,(np.clip(im,0,1)*255+.5).astype(np.uint8)[...,[2,1,0]+([3] if im.shape[2]==4 else [])],[cv2.IMWRITE_WEBP_QUALITY,q_]),os.path.getsize(OUT+f)//1024)[1]
KC=2048 if hero or o.get('skinp') else 1536;rs=lambda q_,k_:q_ if q_.shape[0]==k_ else cv2.resize(q_.astype(F32),(k_,k_),interpolation=cv2.INTER_AREA)
sz=[sv(name+'_fc.webp',rs(np.dstack([img,np.maximum(fmask,.02)]),KC),86 if hero else 82),sv(name+'_fn.webp',rs(NM*.5+.5,KC),84 if hero else 80),sv(name+'_fr.webp',cv2.resize(np.dstack([rough,cav,BD]),(1024 if hero else 640,)*2,interpolation=cv2.INTER_AREA),80),sv(name+'_fw.webp',cv2.resize(wq_,(1024,1024),interpolation=cv2.INTER_AREA),86)]
# --- вся голова без волос: шея, уши, темя (подложка)
b2=cv2.resize(b,(2048,2048));q2=slice(int(BX[2]*2048),int(BX[3]*2048)),slice(int(BX[0]*2048),2048);base_=b2[q2].copy();P0m=np.stack([R0[:13380][:,0]*1000-EY[0]*0,R0[:13380][:,1]*1000-EY[1],R0[:13380][:,2]*1000-EY[2]],1);at2,_=rast((BUV*[2048,-2048]+[0,2048])[BTU],BT,P0m,2048,2048);x2,y2_,z2=[at2[...,i][q2] for i in range(3)]
sb_=np.median(b2[int(.42*2048):int(.6*2048),int(.80*2048):int(.92*2048)].reshape(-1,3),0);base_=base_*(tone/np.median(b2.reshape(-1,3)[::50],0)*0+tone/np.median(b2[int(.42*2048):int(.6*2048),int(.80*2048):int(.92*2048)].reshape(-1,3),0));Lb=lin(np.clip(base_,0,1))
# тон подложки подтянуть к крупной карте: отношение по полосе перехода, растянуть наружу
hh_,ww_=Lb.shape[:2];ux0,ux1=(FU[0]-BX[0])/(BX[1]-BX[0])*ww_,(FU[1]-BX[0])/(BX[1]-BX[0])*ww_;ty0,ty1=(FU[2]-BX[2])/(BX[3]-BX[2])*hh_,(FU[3]-BX[2])/(BX[3]-BX[2])*hh_;MW=np.float32([[(ux1-ux0)/N,0,ux0],[0,(ty1-ty0)/N,ty0]]);fd=cv2.warpAffine(cv2.GaussianBlur(L0.astype(F32),(0,0),5),MW,(ww_,hh_),flags=cv2.INTER_LINEAR);fmk=cv2.warpAffine(fmask.astype(F32),MW,(ww_,hh_),flags=cv2.INTER_LINEAR)
bnw=(np.clip(fmk*1.02,0,1)*(1-cv2.warpAffine(np.clip(G(cr(HMk_()),26),0,1).astype(F32),MW,(ww_,hh_))))**2;rt=np.log(np.maximum(cv2.GaussianBlur(fd,(0,0),6),1e-3)/np.maximum(cv2.GaussianBlur(Lb.astype(F32),(0,0),6),1e-3));acc_=np.zeros_like(rt);wa=np.zeros((hh_,ww_,1),F32)
for s_ in(12,30,80,200):w_=cv2.GaussianBlur(bnw,(0,0),s_)[...,None];a_c=cv2.GaussianBlur(rt*bnw[...,None],(0,0),s_)/np.maximum(w_,1e-6);k_=np.clip(w_*6,0,1)*(1-wa);acc_+=a_c*k_;wa+=k_
Lb=Lb*np.exp(np.clip(acc_,-1,1));Lb=Lb*(1-fmk[...,None])+fd*fmk[...,None]
ears=G(ea[...,0][q2],3);Lb*=red(np.clip(ears,0,1)*(.16 if hero else .45),1.);k_=(np.clip(G(HMk,9)[q2]*1.15,0,1)*.80)[...,None];hc=HCD;
if o.get('skinp'):rn_=np.random.default_rng(5);st_=np.clip(sum(cv2.GaussianBlur(rn_.normal(size=Lb.shape[:2]).astype(F32),(0,0),sigmaX=q_,sigmaY=.7)*w_ for q_,w_ in((2.2,2.0),(4.5,2.6))),-2.2,2.2);hc=HCD*np.exp(st_*.16)[...,None]
Lb=Lb*(1-k_)+hc*.7*k_;hb=np.clip(srgb(np.clip(Lb,0,1)),0,1);sz.append(sv(name+'_hc.webp',hb.astype(F32),84))
# сшить тон лица с подложкой по краю маски: выровнять среднее
log('карты КБ',sz);cv2.imwrite('/tmp/fc.jpg',cv2.resize((np.hstack([img,NM*.5+.5,np.dstack([rough,cav,BD]),wq_])[...,::-1]*255).astype(np.uint8),None,fx=.4,fy=.4))
import gc
for k_ in list(globals()):
    v_=globals()[k_]
    if isinstance(v_,np.ndarray) and v_.nbytes>8e6 and k_ not in('HMk','BD','S1','AO'):del globals()[k_]
if '_pm' in o:del o['_pm']
v_=None;gc.collect()
