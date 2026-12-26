# Запекание киношной головы: сетка, мимика, карты кожи, зубы, язык, пряди волос
from cine import *
import time,resource
name=sys.argv[1] if len(sys.argv)>1 else 'hero';OUT='/home/claude/game/site/ppl/';T0=time.time();log=lambda *a:print(round(time.time()-T0,1),*a,flush=True)
o,V0,V,M,info=person(name);s=float(info['s']);R0=lbs2(V,W2,M);hw=W2[:,3]+W2[:,4];hero=name=='hero';TP_='/home/claude/assets/people/cine_topo.npz'
if hero:Fm=(FQ<13380).all(1)&(hw[FQ].min(1)>0)&(R0[FQ][:,:,1].min(1)>1.40);np.savez(TP_,Fm=Fm)
else:Fm=np.load(TP_)['Fm']
F=FQ[Fm];UF=UQ[Fm];male=o['mac']['_male'] if '_male' in o['mac'] else not o.get('makeup') and name not in('dream','f1');EYEC=dict(grey='#5d6c72',brown='#5a3a20',darkbrown='#38220f',green='#5c6b42',blue='#4c7090',ice='#86a0aa',bluegreen='#567676');age=dict(old=1.,middleage=.55).get(o['skin'].split('_')[0],0.)
u,inv=np.unique(F,return_inverse=True);Q=inv.reshape(-1,4);n=len(u);q1,S1=cc(Q,n);uvq=cuv(UF,BUV);B=R0[u];P1=S1@B;ey=np.array(info['eye'])*1000;EY=ey.mean(0);t1=tri(q1)
e_=np.sort(np.stack([Q,np.roll(Q,-1,1)],2).reshape(-1,2),1);k_,c_=np.unique(e_,axis=0,return_counts=True);bn=np.unique(k_[c_==1]);bn=bn[B[bn][:,1]<B[:,1].mean()-.05];CUT=float(np.median(B[bn][:,1]));CUTX=float(B[bn][:,1].max());log('сетка',n,len(P1),len(q1),'край',round(CUT,3),round(CUTX,3))
# ---- глазное яблоко
pe=Prox(CAT['eyeMesh'].split('/')[-1][:-5]);k,l=comps(pe);PE=(pe.fit(V)@M[4][0].T+M[4][1])*1000;eyes=[]
for c in(1,3):
    q=PE[l==c];z=q[q[:,2]<np.percentile(q[:,2],70)];A_=np.c_[2*z,np.ones(len(z))];sol=np.linalg.lstsq(A_,(z**2).sum(1),rcond=None)[0];c0=sol[:3];r=np.sqrt(sol[3]+(c0**2).sum());eyes.append([*c0,r,q[:,2].max()])
log('яблоко',np.round(eyes,2))
# ---- мимика: приросты на базовой сетке (мм), стороны делятся по x
X=R0[u][:,0]*1000;Y=R0[u][:,1]*1000-EY[1];Z=R0[u][:,2]*1000
def unit(nm,k_=1.):
    ix,d=target(X_+nm);D=np.zeros((len(P0),3));D[ix]=d;return (D*s*1000*k_)[u]
Lm=ss(-7,7,X)[:,None];Rm=1-Lm;top=lambda y0:ss(y0-.8,y0+.8,Y)[:,None]
ME=np.array(eyes);CT={}
def sp(a,nm,k_=1.):D=unit(nm,k_);CT[a+'L']=D*Lm;CT[a+'R']=D*Rm
for sd,e in(('left','L'),('right','R')):
    CT['blink'+e]=unit(f'eye-{sd}-closure');CT['wide'+e]=unit(f'eye-{sd}-opened-up');CT['squint'+e]=unit(f'eye-{sd}-slit');CT['browDn'+e]=unit(f'eyebrows-{sd}-down',2.2);CT['browOut'+e]=unit(f'eyebrows-{sd}-extern-up',2.4);CT['browIn'+e]=unit(f'eyebrows-{sd}-inner-up',2.6);CT['browUp'+e]=unit(f'eyebrows-{sd}-up',2.4);CT['sneer'+e]=unit(f'nose-{sd}-elevation',1.4);CT['nostril'+e]=unit(f'nose-{sd}-dilatation',1.5)
sp('smile','mouth-corner-puller');sp('frown','mouth-depression');sp('stretch','mouth-retraction');sp('upper','mouth-upward-retraction');sp('lower','mouth-depression-retraction')
CT.update(jaw=unit('mouth-open'),pucker=unit('mouth-pursing'),funnel=unit('mouth-protusion'),press=unit('mouth-compression'),shrug=unit('mouth-elevation'),evert=unit('mouth-eversion'),part=unit('mouth-parling'),teeth=unit('mouth-part-later'),platysma=unit('neck-platysma'),noseDn=unit('nose-depression'),noseIn=unit('nose-compression'))
mo=info.get('mouth');c5=lambda n_:((V[JT[n_]]@M[4][0].T+M[4][1]).mean(0)*1000);MO=(c5('oris05____tail')+c5('oris01____tail'))/2;log('рот',MO.round(1),'глаза',EY.round(1))
# щёки, челюсть вбок
def rad(cx,cy,cz,r,d):w=np.exp(-(((X-cx)**2+(Y-cy)**2+(Z-cz)**2)/r**2));return w[:,None]*np.array(d)
ym=MO[1]-EY[1];zf=Z.max();CT['puff']=rad(45,ym+6,zf-55,24,[7,0,4])+rad(-45,ym+6,zf-55,24,[-7,0,4]);jw=(unit('mouth-open')[:,1]);jw=np.clip(-jw/30,0,1)[:,None];CT['jawX']=jw*np.array([5.,0,0]);CT['jawZ']=jw*np.array([0,0,5.])
if o.get('ct'): # мимика с моделей сканов, перенесённая на нашу сетку (bl/to_mh.py)
    _c=np.load(o['ct']);_g=np.zeros((13380,3))
    for k_ in _c.files:
        if k_ in('use','inn') or k_.startswith('rim'):continue
        _g[:]=0;_g[_c['use']]=_c[k_];CT[k_]=(_g*s*1000)[u]
    log('мимика со сканов',len(_c.files)-2)
if o.get('fit') and 'r_dis' in np.load(o['fit']): # улыбка этого человека: приросты сняты с фото, а не из набора
    _f=np.load(o['fit']);_e=json.load(open(f"/home/claude/like/{o['ph']}.json"))['cams']['dis']['expr'];_t=dict(o['mac']);_v0=shape(_t)
    for k_,v_ in _e.items():_t[k_]=_t.get(k_,0)+v_
    D=((shape(_t)-_v0+_f['r_dis'])*s*1000)[u];D=D-sum(unit(k_[len(X_):],v_) for k_,v_ in o['tg'].items() if k_.startswith(X_));lo_=ss(16,2,Y)[:,None];D=D*lo_;CT['smileL']=D*Lm;CT['smileR']=D*Rm;log('улыбка с фото, мм',np.linalg.norm(D,axis=1).max().round(1))
if o.get('fit'): # веки скользят по яблоку, а не сквозь него; брови подняты умеренно
    Bm=B*1000
    for e_,c_ in (('L',max(eyes,key=lambda q:q[0])),('R',min(eyes,key=lambda q:q[0]))):
        D=CT['blink'+e_];Pn=Bm+D;v_=Pn-np.array(c_[:3]);d_=np.linalg.norm(v_,axis=1);mv_=np.linalg.norm(D,axis=1)>.25;need=(c_[3]+(.45 if o.get('ct') else 1.35)-d_).clip(0,3.)*(mv_&(v_[:,2]>4)&(d_>c_[3]-3))*(~np.isin(u,np.load(o['ct'])['inn']) if o.get('ct') else 1);CT['blink'+e_]=D+v_/d_[:,None]*need[:,None];log('веко',e_,'поправка мм',need.max().round(2),'вершин',int((need>0).sum()))
    for k_ in list(CT):
        if not o.get('ct') and (k_.startswith('browUp') or k_.startswith('browIn') or k_.startswith('browOut')):CT[k_]=CT[k_]*.5
names=list(CT);ctl=[]
for k_ in names:
    D=np.round(CT[k_]*100).astype(int);ix=np.where(np.abs(D).max(1)>=3)[0];ctl.append((ix,D[ix]))
log('управлений',len(names),'вершин',sum(len(i) for i,_ in ctl))
# ---- развёртка: база (вся голова) и лицо крупно
UC=uvq.copy();k3=np.round(UC*2**20).astype(np.int64);key=q1.reshape(-1)*(1<<42)+k3[...,0].reshape(-1)*(1<<21)+k3[...,1].reshape(-1);uq,fi,iv=np.unique(key,return_index=True,return_inverse=True);RV=q1.reshape(-1)[fi];RUV=UC.reshape(-1,2)[fi];RQ=iv.reshape(-1,4);log('вершин рендера',len(RV))
FU=(.735,1.0,.384,.649) # u0,u1,t0,t1 (t сверху)
BX=(.64,1.0,.17,.87)
# ---- затенение и выпуклость по вершинам: видимость из 96 направлений
def visib(P,t,N,nd=96,S=420):
    g=(1+5**.5)/2;acc=np.zeros(len(P));wt=np.zeros(len(P));N_=smoothN(P,t);c=P.mean(0);lib=ctypes.CDLL('/home/claude/assets/people/librast.so');PT=lambda q_,T_:q_.ctypes.data_as(ctypes.POINTER(T_))
    for i in range(nd):
        z=1-2*(i+.5)/nd;a=2*np.pi*i/g;d=np.array([np.cos(a)*np.sqrt(1-z*z),z,np.sin(a)*np.sqrt(1-z*z)]);a1=np.cross(d,[0,1,.01]);a1/=np.linalg.norm(a1);b1=np.cross(a1,d);p=P-c;x=np.stack([p@a1,p@b1],1)*1000/.8+S/2;h=p@d*1000;w=np.clip(N_@d,0,1);q_=w>.02
        o_=np.argsort(h[t].mean(1));tt=t[o_].astype(np.int32);ui=np.ascontiguousarray(x[tt].reshape(-1,2).astype(F32));at=np.ascontiguousarray(h[:,None].astype(F32));out=np.full((S,S,1),-1e4,F32);mk=np.zeros((S,S),np.uint8);lib.rast(PT(ui,ctypes.c_float),PT(tt,ctypes.c_int),len(tt),PT(at,ctypes.c_float),1,PT(out,ctypes.c_float),PT(mk,ctypes.c_ubyte),S,S)
        xi=np.clip(x.astype(int),0,S-1);vis=h>=out[xi[:,1],xi[:,0],0]-2.2;acc+=w*vis*q_;wt+=w*q_
    return acc/np.maximum(wt,1e-6)
AO=visib(P1,t1,None);log('тень',np.percentile(AO,[1,10,50,90]).round(2))
np.savez('/tmp/cine_stage1.npz',AO=AO)
# ---- карты лица
exec(open('/home/claude/assets/people/cinetex.py').read())
# ---- зубы и язык
def prox(f,comp=None):
    p=Prox(f);b=(p.fit(V)@M[4][0].T+M[4][1])*1000;ds={}
    for a,nm in(('jaw','mouth-open'),('jawf','mouth-protusion')):
        ix,d=target(X_+nm);V2=V.copy();V2[ix]+=d;ds[a]=(p.fit(V2)-p.fit(V))*s*1000
    return p,b,ds
TP,TB,TD=prox('teeth_teeth_base');TG,GB,GD=prox('tongue_tongue01')
# челюсть — жёсткий поворот вокруг сустава: ось находим по нижним зубам, верхние неподвижны
kt_,lt_=comps(TP);ypl=MO[1]-1.;cm=np.array([TB[lt_==c_][:,1].mean() for c_ in range(kt_)]);dm=np.array([TD['jaw'][lt_==c_][:,1].mean() for c_ in range(kt_)]);big=np.array([(lt_==c_).sum() for c_ in range(kt_)]);lowc=dm<-6
from scipy.optimize import least_squares
sel=np.isin(lt_,np.where(lowc&(big<big.max()))[0]);yz=TB[sel][:,1:];dd_=TD['jaw'][sel][:,1:]
def rj(p_,q_,k_=1.):th=p_[2]*k_;y_,z_=q_[:,0]-p_[0],q_[:,1]-p_[1];return np.stack([y_*np.cos(th)-z_*np.sin(th)-y_,y_*np.sin(th)+z_*np.cos(th)-z_],1)
JR=least_squares(lambda p_:(rj(p_,yz)-dd_).ravel(),[1610.,75.,.4]).x;log('челюсть: ось y,z и угол',JR.round(3),'остаток',np.abs(rj(JR,yz)-dd_).mean().round(2),'нижних частей',lowc.sum(),'из',kt_)
TLO=np.where(big[lt_]==big.max(),ss(ypl+.5,ypl-.5,TB[:,1])*1.,lowc[lt_]*1.);log('зубы: режущий край верх',TB[(TLO<.5)&(TB[:,2]>MO[2]-22)&(big[lt_]<big.max())][:,1].min().round(1),'низ',TB[(TLO>.5)&(TB[:,2]>MO[2]-22)&(big[lt_]<big.max())][:,1].max().round(1),'перед',TB[:,2].max().round(1),'язык',GB.min(0).round(1),GB.max(0).round(1),'рот',MO.round(1))
exec(open('/home/claude/assets/people/cinehair.py').read())
# ---- запись: строки целых чисел
df=lambda a:np.diff(np.asarray(a,np.int64),prepend=0).tolist()
W=W2[u];wi=np.argsort(-W,1)[:,:3];ww=np.take_along_axis(W,wi,1);ww/=ww.sum(1,keepdims=True);wq=np.round(ww*255).astype(int);wq[:,0]+=255-wq.sum(1)
L_=[]
h=dict(v=2,cut=[round(CUT,4),round(CUTX,4)],fem=int(not male),iris=o.get('irisc',EYEC.get(o['eye'],'#5d6c72')),hc=globals().get('HCE',HC_),age=age,n=n,q=len(Q),c=names,e=np.round(eyes,3).tolist(),eye=EY.round(3).tolist(),mo=MO.round(2).tolist(),jr=JR.round(4).tolist(),fu=FU,bx=BX,uvn=len(RV),hair={})
L_+= [df(np.round(B[:,i]*1e5)) for i in range(3)]+[df(Q[:,i]) for i in range(4)]+[wi.reshape(-1).tolist(),wq.reshape(-1).tolist()]
# развёртка базовых углов: индекс уникальной координаты
uu,ui_=np.unique(UF.reshape(-1),return_inverse=True);h['uv']=len(uu);L_+=[df(np.round(BUV[uu][:,0]*65535)),df(np.round(BUV[uu][:,1]*65535)),df(ui_)]
L_.append(np.round(AO*255).astype(int).tolist())
for ix,D in ctl:L_+=[df(ix),D.reshape(-1).tolist()]
TF_={'teeth':A+'textures/teeth_teeth_base.png','tongue':A+'textures/tongue_tongue01.jpg'};PT_={k_:cv2.GaussianBlur(cv2.imread(f_)[...,2::-1].astype(F32)/255,(0,0),3) for k_,f_ in TF_.items()}
for p,b,ds,nm in((TP,TB,TD,'teeth'),(TG,GB,GD,'tongue')):
    key=p.t.reshape(-1).astype(np.int64)*200000+p.tu.reshape(-1);uq,iv=np.unique(key,return_inverse=True);v=uq//200000;w=uq%200000;h[nm]=[len(v),int(iv.size)];jw_=(TLO if nm=='teeth' else ss(GB[:,2].min(),GB[:,2].max(),GB[:,2])*.7+.3)[v]
    im_=PT_[nm];wh=im_.shape;c_=im_[((1-p.uv[w][:,1])*(wh[0]-1)).astype(int).clip(0,wh[0]-1),(p.uv[w][:,0]*(wh[1]-1)).astype(int).clip(0,wh[1]-1)];L_+=[df(np.round(b[v][:,i]*100)) for i in range(3)]+[np.round(c_*255).astype(int).reshape(-1).tolist()]+[np.round(jw_*100).astype(int).tolist(),df(iv)]
for k_,(ti,bc,dr,le,cl) in HAIR.items():
    o_=np.argsort(ti,kind='stable');ti,bc,dr,le,cl=ti[o_],bc[o_],dr[o_],le[o_],cl[o_];h['hair'][k_]=len(ti);L_+=[df(ti),np.round(bc[:,0]*250).astype(int).tolist(),np.round(bc[:,1]*250).astype(int).tolist(),np.round(dr*100).astype(int).reshape(-1).tolist(),np.round(le*10).astype(int).tolist(),np.round(cl*100).astype(int).tolist()]
for k_,(PL,WL,CL) in POLY.items():h.setdefault('poly',{})[k_]=[int(PL.shape[0]),int(PL.shape[1])];L_+=[df(PL[:,0].reshape(-1)),np.diff(PL,axis=1).reshape(-1).tolist(),np.round(WL*20).astype(int).reshape(-1).tolist(),np.round(CL*100).astype(int).tolist()]
if os.environ.get('DUMP'):
    st={}
    if o.get('fit'):
        _j=f"/home/claude/like/{o['ph']}";_J=json.load(open(_j+('.cams' if os.path.exists(_j+'.cams.json') else '')+'.json'))['cams'];_f=np.load(o['fit'])
        for vw,c_ in _J.items():
            _t=dict(o['mac'])
            for k_,v_ in c_['expr'].items():_t[k_]=_t.get(k_,0)+v_
            st['v_'+vw]=lbs2(slope(shape(_t)+_f['d']+_f['r_'+vw]),W2,M)[u]
    import pickle;pickle.dump(dict(S1=S1,B=B,q1=q1,uvq=uvq,CT=CT,eyes=eyes,HAIR=HAIR,HC=HC_,t1=t1,s=M[4][0][0,0],oy=M[4][1][1],FU=FU,BX=BX,MO=MO,EY=EY,st=st,JR=JR,teeth=(TB,TP.t,TP.tu,TP.uv,TLO),tongue=(GB,TG.t,TG.tu,TG.uv),iris=o.get('irisc','#5d6c72')),open(f'/tmp/{name}.cine.pkl','wb'))
d_=lambda x:json.dumps(x,separators=(',',':'),default=float)
open(OUT+name+'_cine.json','w').write('['+',\n'.join([d_(h)]+[d_(x) for x in L_])+']');b_=open(OUT+name+'_cine.json','rb').read();log('файл',len(b_)//1024,'КБ, сжато',len(gzip.compress(b_,6))//1024)
log('пик памяти МБ',resource.getrusage(resource.RUSAGE_SELF).ru_maxrss//1024)
