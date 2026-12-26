# пряди: волосы, брови, ресницы, щетина (исполняется внутри cinebake.py)
rg=np.random.default_rng(11 if hero else sum(map(ord,name)));HAIR={};POLY={};A3=P1[t1]*1000;ar=np.linalg.norm(np.cross(A3[:,1]-A3[:,0],A3[:,2]-A3[:,0]),axis=1)/2;uvc=uvt.mean(1);FN=np.cross(A3[:,1]-A3[:,0],A3[:,2]-A3[:,0]);FN/=np.maximum(np.linalg.norm(FN,axis=1,keepdims=True),1e-9);ct=A3.mean(1)-EY
def samp(img_,uv,box=(0,1,0,1)):
    Hh,Ww=img_.shape[:2];xi=((uv[:,0]-box[0])/(box[1]-box[0])*Ww).astype(int);yi=(((1-uv[:,1])-box[2])/(box[3]-box[2])*Hh).astype(int);ok=(xi>=0)&(xi<Ww)&(yi>=0)&(yi<Hh);return np.where(ok,img_[yi.clip(0,Hh-1),xi.clip(0,Ww-1)],0)
def scatter(n_,w):
    p=ar*w;p=p/p.sum();ti=rg.choice(len(ar),n_,p=p);a_,b__=rg.random(n_),rg.random(n_);f_=a_+b__>1;a_[f_],b__[f_]=1-a_[f_],1-b__[f_];bc_=np.stack([a_,b__],1);T=A3[ti];P=T[:,0]+(T[:,1]-T[:,0])*a_[:,None]+(T[:,2]-T[:,0])*b__[:,None];uv_=uvt[ti][:,0]+(uvt[ti][:,1]-uvt[ti][:,0])*a_[:,None]+(uvt[ti][:,2]-uvt[ti][:,0])*b__[:,None];return ti,bc_,P-EY,uv_
nrmz=lambda q_:q_/np.maximum(np.linalg.norm(q_,axis=-1,keepdims=True),1e-9)
if hero or not o.get('hairm'):
    # --- голова
    HMs=G(HMk,8);w=samp(HMs,uvc);w=np.where(w>.05,w,0);ti,bc_,P,uv_=scatter(42000 if o.get('skinp') or hero else 27000,w);m=samp(HMs,uv_);k_=m>rg.random(len(m))*(.50 if hero else .62)+(.24 if hero else .08);ti,bc_,P,m=ti[k_],bc_[k_],P[k_],m[k_];Nn=FN[ti];X_h,Y_h,Z_h=P.T
    top=ss(48,86,Y_h);fr=ss(35,-2,-Z_h+0*Z_h) if 0 else ss(-65,0,Z_h)*ss(34,56,Y_h);side=1-top;back=ss(-60,-110,Z_h)
    cb=np.stack([-.18*np.sin(X_h/38)*top+.10*np.sign(X_h)*fr,-.95*side-.30*fr*(1-top)-.30*fr,.95*top+.70*fr+.15*side*(1-back)-.35*back*side],1);cb=cb-Nn*(cb*Nn).sum(1,keepdims=True);cb=nrmz(cb)
    lift=.34+.50*top-.12*fr;le=np.where(1,7.5+11.5*top+5.5*fr*(Y_h>30),0)*(.70+.45*rg.random(len(P)))*np.clip(.35+m*.8,0,1);le*=(1-.40*ss(-30,-75,Y_h))
    # пучки: вершины сходятся к соседям
    from scipy.spatial import cKDTree
    cen=rg.choice(len(P),2600,replace=False);tr=cKDTree(P[cen]);dd,ii=tr.query(P);jit=(rg.normal(size=(len(cen),3))*.30)[ii]+rg.normal(size=P.shape)*.13;pull=(P[cen][ii]-P)*np.clip(1-dd/9,0,1)[:,None]*.055
    d3=nrmz(cb+Nn*lift[:,None]*.75+jit+pull);HAIR['scalp']=(ti,bc_,d3,le,np.clip(.55+.35*top+rg.normal(size=len(P))*.12,0,1))
    if o.get('cards') and (not hero or o.get('skinp')): # та же укладка, что у карточек в игре
        q0=globals()[o['cards'][0][0]](P,Nn,rg);td=q0['d']-Nn*(q0['d']*Nn).sum(1,keepdims=True);_lk,_l0=(.36,.05) if hero else (1.,.10);d3=nrmz(nrmz(td)*(1-q0['lift'][:,None]*.6)+Nn*(q0['lift'][:,None]*_lk+_l0)+jit*(.42 if hero else .55)+pull*(1.6 if hero else 1.));HAIR['scalp']=(ti,bc_,d3,q0['len']*(.8+.35*rg.random(len(P)))*np.clip(.4+m*.8,0,1),np.clip(.6+.3*top+rg.normal(size=len(P))*.12,0,1))
        if hero and o.get('skinp'): # чёлка и темя: пряди сходятся в острые пучки, как на снимках; у висков и затылка короткий ёжик
            _t,_b,_d,_l,_c=HAIR['scalp'];fz_=ss(20,52,Z_h)*ss(22,42,Y_h);tp_=ss(38,68,Y_h);_l=_l*(1-.30*(1-tp_)*(1-fz_)*ss(40,5,Y_h));ncl=int(1500);wc_=.25+fz_*1.2+tp_*.7;ci=rg.choice(len(P),ncl,replace=False,p=wc_/wc_.sum());_dd,_ii=cKDTree(P[ci]*np.array([1,1.,1])).query(P);jl=rg.normal(size=(ncl,3))*np.array([.30,.16,.10])+np.array([-.10,0,0]);dc=nrmz(_d[ci]+jl*(.35+.65*(fz_+tp_).clip(0,1)[ci])[:,None]);lc=_l[ci]*(.72+.55*rg.random(ncl));kk=np.clip(.80*fz_+.62*tp_*(1-fz_)+.12,0,.86)*np.clip(1.25-_dd/11,0,1);tip=P[ci][_ii]+dc[_ii]*lc[_ii][:,None];own=P+_d*_l[:,None];vv=(tip*kk[:,None]+own*(1-kk[:,None]))-P;ln=np.linalg.norm(vv,axis=1);_dv=nrmz(vv);_ln=np.clip(ln,_l*.5,_l*1.35);_th=(5.+8.*ss(56,104,Y_h))*(1-.42*fz_*(1-ss(66,92,Y_h)))*(.50+.62*rg.random(len(P)))*np.clip(.45+m*.7,0,1);_ln=np.maximum(_ln,_th/.72);_dn=np.clip(_th*1.12/_ln,.04,.80);_tg=nrmz(_dv-Nn*(_dv*Nn).sum(1,keepdims=True));HAIR['scalp']=(_t,_b,_tg*np.sqrt(1-_dn**2)[:,None]+Nn*_dn[:,None],_ln,np.clip(_c+(rg.normal(size=ncl)*.16)[_ii],0,1))
    elif o.get('fur') and not hero:HAIR['scalp']=(ti,bc_,nrmz(cb*.55+Nn*.85+jit*.6),(3.2+2.6*top)*(.75+.4*rg.random(len(P))),np.clip(.5+.35*top+rg.normal(size=len(P))*.12,0,1))
    elif not hero:
        k_=Y_h<44;HAIR['scalp']=tuple(q_[k_] for q_ in HAIR['scalp'][:3])+(HAIR['scalp'][3][k_]*.62,HAIR['scalp'][4][k_])
else:exec(open('/home/claude/assets/people/cinepoly.py').read())
# --- брови: по плоскостям MakeHuman с учётом прозрачности
it=item('eyebrows',o['brow'][0]);p=Prox(it['file'].split('/')[1][:-5]);BPp=(p.fit(V)@M[4][0].T+M[4][1])*1000;im,al=rd(it['material']['diffuse']);tb=BPp[p.t];ab=np.linalg.norm(np.cross(tb[:,1]-tb[:,0],tb[:,2]-tb[:,0]),axis=1);n_=5200 if male else 3600;tb_=rg.choice(len(ab),n_,p=ab/ab.sum());a_,b__=rg.random(n_),rg.random(n_);f_=a_+b__>1;a_[f_],b__[f_]=1-a_[f_],1-b__[f_];Pb=tb[tb_][:,0]*(1-a_-b__)[:,None]+tb[tb_][:,1]*a_[:,None]+tb[tb_][:,2]*b__[:,None];ub=p.uv[p.tu[tb_]];uvb=ub[:,0]*(1-a_-b__)[:,None]+ub[:,1]*a_[:,None]+ub[:,2]*b__[:,None];alp=samp(cv2.GaussianBlur(al,(0,0),3),uvb);k_=alp>rg.random(n_)*.8+.10;Pb=Pb[k_];log('брови, точек',len(Pb),(Pb-EY).min(0).round(1),(Pb-EY).max(0).round(1))
if o.get('skinp'): # брови там, где они на фото
    bwm=G(np.clip(-ck('det')*1.5-.34,0,1)*np.clip(ck('brow'),0,1)*np.clip(ck('cov'),0,1),2);bwm=np.clip(ck('bk'),0,1) if 'bk' in np.load(o['skinp']) else bwm;w=samp(G(bwm,2.5),uvc,(u0,u1,t0_,t1_));_,_,Pb,ubw=scatter(1700 if hero else 2500,np.where(w>.14,w**(.8 if hero else 1.35),0));_m9=np.array([np.median(Pb[(np.abs(np.abs(Pb[:,0])-abs(a_))<4)&(np.sign(Pb[:,0])==np.sign(a_)),1]) for a_ in Pb[:,0]]) if hero else Pb[:,1];Pb=Pb[Pb[:,1]>_m9-4.6]+EY;log('брови с фото, точек',len(Pb),(Pb-EY).min(0).round(1),(Pb-EY).max(0).round(1))
face_t=np.where((ct[:,2]>-20)&(np.abs(ct[:,1]-15)<45))[0];kt=cKDTree(A3[face_t].mean(1))
def stick(Pq): # прижать к лицу: ближайший треугольник
    _,ii_=kt.query(Pq,k=6);best=np.full(len(Pq),1e9);ti_=np.zeros(len(Pq),int);bc__=np.zeros((len(Pq),2))
    for j_ in range(6):
        t_=face_t[ii_[:,j_]];T=A3[t_];e1,e2=T[:,1]-T[:,0],T[:,2]-T[:,0];q_=Pq-T[:,0];d11,d12,d22=(e1*e1).sum(1),(e1*e2).sum(1),(e2*e2).sum(1);p1,p2=(q_*e1).sum(1),(q_*e2).sum(1);dn_=d11*d22-d12**2;a1=(p1*d22-p2*d12)/dn_;b1=(p2*d11-p1*d12)/dn_;a1c,b1c=np.clip(a1,0,1),np.clip(b1,0,1);sm__=np.maximum(a1c+b1c,1);a1c/=sm__;b1c/=sm__;d_=np.linalg.norm(T[:,0]+e1*a1c[:,None]+e2*b1c[:,None]-Pq,axis=1);m_=d_<best;best=np.where(m_,d_,best);ti_=np.where(m_,t_,ti_);bc__[m_]=np.stack([a1c,b1c],1)[m_]
    return ti_,bc__
tb2,bb2=stick(Pb);Pr=Pb-EY;sg=np.sign(Pr[:,0]);ab_=np.abs(Pr[:,0]);inner=ss(24,12,ab_);_kn=.62 if o.get('skinp') else .95;d_=np.stack([sg*(1-.45*inner),.18+_kn*inner-.45*ss(34,50,ab_),np.zeros(len(Pr))],1);# верхние волоски смотрят вниз, нижние вверх
mid=np.array([np.median(Pr[(np.abs(ab_-a_)<4),1]) if (np.abs(ab_-a_)<4).any() else 0 for a_ in ab_]);d_[:,1]-=.055*(Pr[:,1]-mid)*8*.25*(1-inner);Nb=FN[tb2];d_=d_-Nb*(d_*Nb).sum(1,keepdims=True);d_=nrmz(nrmz(d_)+Nb*.26+rg.normal(size=d_.shape)*.13);HAIR['brow']=(tb2,bb2,d_,((4.6+2.6*rg.random(len(d_))) if hero else (6.2+2.6*rg.random(len(d_))))*(1-.3*ss(38,52,ab_))*(1. if male else .82),np.full(len(d_),.30))
# --- ресницы: по краю века
lm=[];ld=[];ll=[];eb=[]
for e_ in eyes:
    c_=np.array(e_[:3]);sg_=np.sign(c_[0]);dv=np.linalg.norm(P1*1000-c_,axis=1)-e_[3];nr=np.where((dv<3.0)&(P1[:,2]*1000>c_[2]+3))[0];v_=P1[nr]*1000-c_
    for upl in(1,0):
        # край века: по столбцам x — самая близкая к щели точка
        N_l=((210 if o.get('skinp') else 118) if male else 190) if upl else (64 if male else 90);xs=np.linspace(-13.6,14.6,N_l)*sg_+rg.normal(size=N_l)*.12
        for x_ in xs:
            q_=nr[(np.abs(v_[:,0]-x_)<1.3)];
            if len(q_)<2:continue
            w_=P1[q_]*1000-c_;yo=w_[:,1];mid_=EDG[int(c_[0]>0)](x_) if 'EDG' in globals() else 1.0
            cand=q_[(yo>mid_) if upl else (yo<=mid_)]
            if not len(cand):continue
            wc=P1[cand]*1000-c_;j_=np.argmax(wc[:,2]*1.0-np.abs(wc[:,1]-mid_)*.9);lm.append(P1[cand[j_]]*1000);t_=(x_*sg_+13.6)/28.2;out_=(t_-.42)*1.25
            if upl:ld.append([sg_*out_*.75+rg.normal()*.07,.38+rg.normal()*.06,1.0]);ll.append((1. if male else 1.35)*(4.6+3.4*np.sin(np.clip(t_*.9+.12,0,1)*np.pi)**.8)*(.82+.25*rg.random()))
            else:ld.append([sg_*out_*.7+rg.normal()*.08,-.62+rg.normal()*.08,.85]);ll.append((2.0+1.5*np.sin(np.clip(t_,0,1)*np.pi))*(.75+.35*rg.random()))
            eb.append(upl)
if o.get('ct'): # корни ресниц ровно по кромке века, без пучков
    _r=np.load(o['ct']);ui_={int(v):i for i,v in enumerate(u)};lm=[];ld=[];ll=[];eb=[]
    for q_,sg_ in(('L',1.),('R',-1.)):
        for upl,k_,N_l in((1,'u',230 if male else 330),(0,'d',110 if male else 170)):
            pl=np.array([P1[ui_[int(v)]]*1000 for v in _r['rim'+q_+k_]]);s_=np.r_[0,np.cumsum(np.linalg.norm(np.diff(pl,axis=0),axis=1))];s_/=s_[-1];tt=np.sort(np.clip(np.linspace(.075,.985,N_l)+rg.normal(size=N_l)*.0035,0,1))
            for t_ in tt:
                p_=np.array([np.interp(t_,s_,pl[:,c]) for c in range(3)])+rg.normal(size=3)*np.array([.05,.10,.12]);out_=(t_-.42)*1.25;lm.append(p_);cl_=np.sin(t_*46+rg.random()*.6)*.10
                if upl:ld.append([sg_*(out_*.80+cl_)+rg.normal()*.09,.34+rg.normal()*.09,1.0]);ll.append((1. if male else 1.32)*(4.4+3.2*np.sin(np.clip(t_*.9+.10,0,1)*np.pi)**.8)*(.62+.50*rg.random()))
                else:ld.append([sg_*(out_*.75+cl_)+rg.normal()*.10,-.55+rg.normal()*.10,.85]);ll.append((1.8+1.5*np.sin(np.clip(t_,0,1)*np.pi))*(.6+.5*rg.random()))
                eb.append(upl)
lm=np.array(lm);tl,bl_=stick(lm);HAIR['lash']=(tl,bl_,nrmz(np.array(ld)),np.array(ll),np.where(np.array(eb)>0,1.,.35));log('ресницы',len(lm))
# --- щетина
w=samp(G(BD,3),uvc,(u0,u1,t0_,t1_))*(ct[:,1]<-15);NB=3600 if hero and o.get('skinp') else 11000 if hero or o.get('beardon') else int(9000*min(1.,o.get('beard',0)*1.2)) if male else 0;ti,bc_,P,uv_=scatter(max(NB,40),np.where(w>(.16 if hero else .04),w,0) if NB and (w>.04).any() else np.ones_like(w)*(ct[:,1]<-60));m=samp(G(BD,2),uv_,(u0,u1,t0_,t1_));Nn=FN[ti];dw=np.stack([-.12*np.sign(P[:,0])*ss(30,0,np.abs(P[:,0])),-np.ones(len(P)),.25*np.ones(len(P))],1);dw=dw-Nn*(dw*Nn).sum(1,keepdims=True);d_=nrmz(nrmz(dw)*.9+Nn*.55+rg.normal(size=dw.shape)*.22);HAIR['beard']=(ti,bc_,d_,((1.0+2.4*np.clip(m,0,1)**1.4)*(.52 if hero and o.get('skinp') else 1. if hero else (.55+1.1*o.get('beard',.3))) if NB else .02)*(.6+.7*rg.random(len(P))),np.full(len(P),.3))
if o.get('beardon') and not hero:
    q0=bd_kasper(P,Nn,rg);td=q0['d']-Nn*(q0['d']*Nn).sum(1,keepdims=True);HAIR['beard']=(ti,bc_,nrmz(nrmz(td)*.9+Nn*(q0['lift'][:,None])+rg.normal(size=td.shape)*.16),q0['len']*(.55+.6*rg.random(len(P)))*np.clip(.3+m,0,1),np.full(len(P),.45))
if o.get('skinp') and not o.get('beardon'): # светлый пушок: виден на просвет и вблизи
    lp_=samp(G(np.clip(ck('lip'),0,1),4),uvc,(u0,u1,t0_,t1_));cy_,cx2,cz_=ct[:,1],np.abs(ct[:,0]),ct[:,2];w=ss(-4,-16,cy_)*ss(-122,-108,cy_)*ss(-62,-40,cz_)*(1-np.clip(lp_*2,0,1))*(.55+.9*ss(24,44,cx2)+.9*np.exp(-(cx2/22)**4)*np.exp(-((cy_+62)/9)**2));w=w+ss(28,44,cy_)*ss(70,56,cy_)*ss(-40,-10,cz_)*.35;ti,bc_,P,uv_=scatter(5200,np.where(w>.03,w,0));Nn=FN[ti];dw=np.stack([.55*np.sign(P[:,0])*ss(6,40,np.abs(P[:,0])),-np.ones(len(P)),-.15*np.ones(len(P))],1);dw=dw-Nn*(dw*Nn).sum(1,keepdims=True);d_=nrmz(nrmz(dw)*.9+Nn*.42+rg.normal(size=dw.shape)*.25);HAIR['beard']=(ti,bc_,d_,(.9+1.1*rg.random(len(P)))*(1+.5*ss(38,52,np.abs(P[:,0]))),np.full(len(P),.3))
log('пряди',{k:len(v[0]) for k,v in HAIR.items()})

hx=lambda c:'#%02x%02x%02x'%tuple(int(round(v)) for v in np.clip(c,0,1)*255)
def two(h_,a_,b_):c_=np.array(hexc(h_));return [hx(c_*a_),hx(c_*b_)]
HC_=dict(scalp=['#1d110a','#573924'],brow=['#1f110a','#4a2c18'],beard=['#24130c','#5e3520']) if hero else dict(scalp=two(HT_,.42,1.18),brow=two(o['brow'][1],.6,1.25),beard=two(o.get('beardc',o['hair']),.55,1.25))
if o.get('skinp'):HC_=dict(scalp=two('#261b14',.45,.95),lash=['#120d0a','#1c1511'],brow=two('#1d1511',.55,.95) if hero else two(o['brow'][1],.46,.80),beard=HC_['beard'])
if o.get('skinp'):HCE=dict(scalp=['#665140','#a68b70'],brow=['#4e3b2d','#86694f'],lash=['#1d1510','#3a2b21'],beard=['#c4a88c','#e6d3bb'])

if o.get('sth'):HCE=o['sth']
if hero and o.get('sth'):HC_=dict(o['sth'])
