import sys,os,ctypes,json,gzip,subprocess,cv2
from prevlib import *
from comps import comps
from scipy.ndimage import distance_transform_edt
L=ctypes.CDLL('/home/claude/assets/people/librast.so');F32=np.float32
def rast(uvpx,t,a,W,H):
    a=np.ascontiguousarray(a,F32);uv=np.ascontiguousarray(uvpx.reshape(-1,2),F32);t=np.ascontiguousarray(t,np.int32);o=np.zeros((H,W,a.shape[1]),F32);m=np.zeros((H,W),np.uint8);P=lambda x,T:x.ctypes.data_as(ctypes.POINTER(T))
    L.rast(P(uv,ctypes.c_float),P(t,ctypes.c_int),len(t),P(a,ctypes.c_float),a.shape[1],P(o,ctypes.c_float),P(m,ctypes.c_ubyte),W,H)
    if (m==0).any() and m.any():
        i=distance_transform_edt(m==0,return_distances=False,return_indices=True);o=o[i[0],i[1]]
    return o,m
hexc=lambda h:np.array([int(h[i:i+2],16) for i in (1,3,5)],float)/255
lin=lambda c:np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4); srgb=lambda c:np.where(c<=.0031308,c*12.92,1.055*np.clip(c,1e-6,None)**(1/2.4)-.055)
def rd(f):
    im=cv2.imread(A+'textures/'+f,-1)
    if im.ndim==2:im=np.repeat(im[...,None],3,2)
    a=im[...,3].astype(F32)/255 if im.shape[2]==4 else None;return im[...,2::-1].astype(F32)/255,a
RNG=np.random.default_rng(5)
_o=BA['wOff']
_nz={}
def fbm(W,H,sc,sx=1,sy=1,seed=0): # шум 0..1
    k=(W,H,sc,sx,sy,seed)
    if k not in _nz:
        r=np.random.default_rng(seed);o=np.zeros((H,W),F32);t=0
        for q in range(4):
            w=max(2,int(W/(sc*sx)*2**q));h=max(2,int(H/(sc*sy)*2**q));o+=cv2.resize(r.random((min(h,H),min(w,W)),dtype=F32),(W,H),interpolation=cv2.INTER_CUBIC)*.5**q;t+=.5**q
        _nz[k]=o/t
    return _nz[k]
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def nmap(h,k): # высота(px) -> карта нормалей (v вверх)
    h=h.astype(F32)
    gx=cv2.Sobel(h,cv2.CV_32F,1,0,ksize=3)/8*k;gy=cv2.Sobel(h,cv2.CV_32F,0,1,ksize=3)/8*k;n=np.dstack([-gx,gy,np.ones_like(gx)]);n/=np.linalg.norm(n,axis=2,keepdims=True);return n
def blend(n1,n2):n=np.dstack([n1[...,:2]+n2[...,:2],n1[...,2:]*n2[...,2:]]);return n/np.linalg.norm(n,axis=2,keepdims=True)
KIND=dict(skin=0,cloth=1,leather=2,hair=3,eye=4,quilt=5,knit=6)
class Part:
    def __init__(s,P,W,t,tu,uv,img,nrm=None,alpha=None,kind='cloth',crop=None,sc=.5,bl=None):s.__dict__.update(P=P,W=W,t=t,tu=tu,uv=uv,img=img,nrm=nrm,alpha=alpha,kind=kind,crop=crop,sc=sc,bl=bl if bl is not None else np.zeros_like(P))
def used(p):
    u=np.unique(p.t);m=np.full(len(p.P),-1);m[u]=np.arange(len(u));p.P=p.P[u];p.W=p.W[u];p.bl=p.bl[u];p.t=m[p.t];return p
def subdiv(P,W,bl,t,tu,uv):
    def go(t,*A):
        e=np.concatenate([t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]]);e.sort(1);k,i=np.unique(e,axis=0,return_inverse=True);i=i.reshape(-1);n=len(A[0]);m=len(t);a,b,c=n+i[:m],n+i[m:2*m],n+i[2*m:];return np.concatenate([np.stack([t[:,0],a,c],1),np.stack([a,t[:,1],b],1),np.stack([c,b,t[:,2]],1),np.stack([a,b,c],1)]),[np.concatenate([x,(x[k[:,0]]+x[k[:,1]])/2]) for x in A]
    t2,(P,W,bl)=go(t,P,W,bl);tu2,(uv,)=go(tu,uv);return P,W,bl,t2,tu2,uv
def rot2(p,c,a):
    d=p-c;C,S=np.cos(a),np.sin(a);o=d.copy();o[:,0]=d[:,0]*C-d[:,1]*S;o[:,1]=d[:,0]*S+d[:,1]*C;return o+c
RAISE=[JT[f'{b}.{s}____head'] for b in('clavicle','shoulder01','upperarm01') for s in 'LR']
# полные веса MakeHuman для наклона плеч
WF=np.zeros((len(P0),len(BONES)),F32)
for v in range(len(P0)):
    for k in range(_o[v],_o[v+1]):WF[v,BA['wBone'][k]]+=BA['wVal'][k]
_bi={n:i for i,n in enumerate(BONES)};_par={b['name']:b['parent'] for b in BM['bones']}
def desc(n):
    o=[]
    for b in BONES:
        q=b
        while q:
            if q==n:o.append(_bi[b]);break
            q=_par.get(q)
    return o
_D={n+s:desc(n+s) for n in('clavicle','shoulder01') for s in('.L','.R')}
JV={}
for n in('clavicle','shoulder01'):
    for sd in('.L','.R'):
        m=np.zeros(len(P0),bool)
        for z in JT:
            bn=z.split('____')[0]
            if bn in _bi and _bi[bn] in _D[n+sd] and z!=n+sd+'____head':m[JT[z]]=1
        m[:13380]=0;m[JT[n+sd+'____head']]=0;JV[n+sd]=m
def slope(V,a=.10,b=.17,P=None,WP=None): # опустить плечи: ключица и дельта; P/WP — одежда, посаженная на исходное тело
    V=V.copy();P=None if P is None else P.copy()
    for s,g in(('.L',-1),('.R',1)):
        for n,q in(('clavicle',a),('shoulder01',b)):
            w=WF[:,_D[n+s]].sum(1,keepdims=True).astype(float);w[JV[n+s]]=1;c=V[JT[n+s+'____head']].mean(0);V=V*(1-w)+rot2(V,c,g*q)*w
            if P is not None:wp=WP[:,_D[n+s]].sum(1,keepdims=True);P=P*(1-wp)+rot2(P,c,g*q)*wp
    return V if P is None else P
def torest2(V,H,hip=.93):
    lo=V[:13380,1].min();hi=V[:13380,1].max();s=H/(hi-lo);hy=j(V,'upperleg01.L____head')[1];oy=hip-hy*s;M=[None]*25;idn=(np.eye(3)*s,np.array([0,oy,0]))
    for i in range(5):M[i]=idn
    info={'s':s,'oy':oy}
    for sd in 'LR':
        z='.'+sd;sg=1 if sd=='L' else -1;a=j(V,'upperarm01'+z+'____head')*s+[0,oy,0];a[2]=-.005;info['sh']=[abs(a[0]),a[1]];lua=.29;lfa=.255
        R=dict(aU=a,aL=a+[sg*.008,-lua,0],h=a+[sg*.004,-lua-lfa,.02],lU=REST[I['lU'+sd]],lL=REST[I['lL'+sd]],ft=REST[I['ft'+sd]])
        for b,h,t,nx in [('aU','upperarm01','lowerarm01','aL'),('aL','lowerarm01','wrist','h'),('lU','upperleg01','lowerleg01','lL'),('lL','lowerleg01','foot','ft')]:
            p=j(V,h+z+'____head');e=j(V,t+z+'____head');d=e-p;Ln=np.linalg.norm(d);D=R[nx]-R[b];Q=rot(d,D);u=D/np.linalg.norm(D);k=np.linalg.norm(D)/Ln;S=np.eye(3)*s+(k-s)*np.outer(u,u);Q=S@Q;M[I[b+sd]]=(Q,R[b]-Q@p)
        w=j(V,'wrist'+z+'____head');g=lambda n:j(V,n+z+'____head');y=g('finger3-1')-w;y/=np.linalg.norm(y);x=g('finger2-1')-g('finger5-1');x-=y*(x@y);x/=np.linalg.norm(x);n=np.cross(x,y);B=np.stack([x,y,n],1);ty=np.array([0,-1.,.0]);tx=np.array([-sg*.12,0,1.]);tx/=np.linalg.norm(tx);tn=np.cross(tx,ty);Q=np.stack([tx,ty,tn],1)@B.T*s;h=R['h'];M[I['h'+sd]]=(Q,h-Q@w)
        X=lambda n:Q@g(n)+h-Q@w
        for q in('f','g','t'):M[BX[q+sd]]=(Q,h-Q@w)
        info['f'+sd]=((X('finger3-1')+X('finger2-1')+X('finger4-1'))/3-h).round(4).tolist();info['g'+sd]=((X('finger3-2')+X('finger2-2')+X('finger4-2'))/3-h).round(4).tolist();info['t'+sd]=(X('finger1-2')-h).round(4).tolist()
        p=g('foot');A=R['ft'];d=(g('toe2-1')-p)*[1,0,1];an=np.arctan2(d[0],d[2]);Q=np.array([[np.cos(an),0,-np.sin(an)],[0,1,0],[np.sin(an),0,np.cos(an)]])*s;t=A-Q@p;t[1]=-lo*s;M[I['ft'+sd]]=(Q,t);M[I['to'+sd]]=(Q,t)
    return M,info
BX=dict(I);BX.update(gL=21,gR=22,tL=23,tR=24)
def mb2(n):
    b=n.split('.')[0];s=n[-1]
    if b.startswith('finger1'):return ('h' if b=='finger1-1' else 't')+s
    if b.startswith('finger'):return ('f' if b.endswith('-1') else 'g')+s
    return mybone(n)
W2=np.zeros((len(P0),25))
for i,n in enumerate(BONES):W2[:,BX[mb2(n)]]+=WF[:,i]
W2/=np.maximum(W2.sum(1,keepdims=True),1e-9)
def lbs2(P,W,M):
    o=np.zeros_like(P)
    for b in range(25):
        w=W[:,b:b+1]
        if M[b] is not None and (w>0).any():o+=w*(P@M[b][0].T+M[b][1])
    return o
def warp(P,W,M): # только линейная часть, для дельт
    o=np.zeros_like(P)
    for b in range(25):
        w=W[:,b:b+1]
        if M[b] is not None and (w>0).any():o+=w*(P@M[b][0].T)
    return o
