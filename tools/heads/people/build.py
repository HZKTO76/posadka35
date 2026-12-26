from mh import *
import re
BM,BA=pack('base.pack'); TM,TA=pack('targets.pack'); T=TM['targets']
P0=BA['positions'].reshape(-1,3).astype(np.float64); JT=BM['joints']; BONES=[b['name'] for b in BM['bones']]
X=lambda a:(TA[a+'lo'].astype(np.int32)|(TA[a+'hi'].astype(np.int32)<<8))
def sgn(v):v=v.copy();v[v>32767]-=65536;return v
_c={}
def target(n):
    if n not in _c: # формат 2: индексы и смещения записаны разностями
        o,c,k=T[n][:3];ix=np.cumsum(TA['idx'][o:o+c].astype(np.int64));d=np.stack([sgn((TA[a+'lo'][o:o+c].astype(np.int32)|(TA[a+'hi'][o:o+c].astype(np.int32)<<8))) for a in 'xyz'],1);d=np.cumsum(d,0);d=((d+32768)&65535)-32768;_c[n]=(ix,d*k)
    return _c[n]
def shape(tg):
    V=P0.copy()
    for n,w in tg.items():
        if w:
            ix,d=target(n);V[ix]+=d*w
    return V
def macro(sex='male',muscle=.5,weight=.5,height=.5,race='caucasian',age='young'):
    # трилинейно по мышцам и весу
    o={f'macrodetails/{race}-{sex}-{age}':1.}
    tri=lambda v:{'min':max(0,1-2*v),'average':1-abs(2*v-1),'max':max(0,2*v-1)}
    for m,a in tri(muscle).items():
        for w,b in tri(weight).items():
            if a*b>0:
                n=f'macrodetails/universal-{sex}-{age}-{m}muscle-{w}weight'
                if n in T:o[n]=a*b
                for h,c in (('minheight',max(0,1-2*height)),('maxheight',max(0,2*height-1))):
                    n=f'macrodetails/height/{sex}-{age}-{m}muscle-{w}weight-{h}'
                    if c and n in T:o[n]=a*b*c
    return o
def tris(sz,fv,fu):
    fv=np.asarray(fv).reshape(-1,4).astype(np.int64);fu=np.asarray(fu).reshape(-1,4).astype(np.int64);q=[];
    A=np.concatenate([fv[:,[0,1,2]],fv[:,[0,2,3]]]);B=np.concatenate([fu[:,[0,1,2]],fu[:,[0,2,3]]]);k=(A[:,0]!=A[:,1])&(A[:,1]!=A[:,2])&(A[:,0]!=A[:,2]);return A[k],B[k]
class Prox:
    def __init__(s,f):
        s.m,a=pack('proxies/'+f+'.pack');s.r=a['refs'].reshape(-1,3).astype(np.int64);s.w=a['weights'].reshape(-1,3).astype(np.float64);s.o=a['offsets'].reshape(-1,3).astype(np.float64);s.dele=a['deleteVerts'];s.uv=a['uvs'].reshape(-1,2);s.t,s.tu=tris(a['faceSizes'],a['faceVerts'],a['faceUVs'])
    def fit(s,V):
        sc=np.array([abs(V[int(q[0])][i]-V[int(q[1])][i])/q[2] if q else 1. for i,q in enumerate(s.m.get('scale') or [None]*3)]);return (V[s.r]*s.w[...,None]).sum(1)+s.o*sc
    def weights(s,W):
        o=np.zeros((len(s.r),W.shape[1]))
        for i in range(3):o+=W[s.r[:,i]]*np.maximum(s.w[:,i:i+1],0)
        return o/np.maximum(o.sum(1,keepdims=True),1e-9)
# веса MakeHuman -> мои кости
BN=['hips','spine','chest','neck','head','aUL','aLL','hL','fL','aUR','aLR','hR','fR','lUL','lLL','ftL','toL','lUR','lLR','ftR','toR'];I={n:i for i,n in enumerate(BN)}
OFF=[[0,.94,0],[0,.12,0],[0,.16,0],[0,.27,-.005],[0,.08,.012],[.195,.2,-.005],[0,-.29,0],[0,-.255,0],[0,-.09,0],[-.195,.2,-.005],[0,-.29,0],[0,-.255,0],[0,-.09,0],[.095,0,0],[0,-.44,0],[0,-.42,0],[0,-.045,.12],[-.095,0,0],[0,-.44,0],[0,-.42,0],[0,-.045,.12]];PAR=[-1,0,1,2,3,2,5,6,7,2,9,10,11,0,13,14,15,0,17,18,19]
REST=np.array(OFF,float)
for i,p in enumerate(PAR):
    if p>=0:REST[i]+=REST[p]
def mybone(n):
    s=n[-1] if n[-2:-1]=='.' else '';b=n.split('.')[0]
    for k,v in (('root','hips'),('pelvis','hips'),('spine05','hips'),('spine04','spine'),('spine03','spine'),('spine0','chest'),('clavicle','chest'),('shoulder','chest'),('breast','chest'),('neck','neck')):
        if b.startswith(k):return v
    for k,v in (('upperarm','aU'),('lowerarm','aL'),('wrist','h'),('metacarpal','h'),('finger1','h'),('finger','f'),('upperleg','lU'),('lowerleg','lL'),('foot','ft'),('toe','to')):
        if b.startswith(k):return v+s
    return 'head'
W0=np.zeros((len(P0),21))
_o=BA['wOff'];_mb=np.array([I[mybone(n)] for n in BONES])
for v in range(len(P0)):
    for k in range(_o[v],_o[v+1]):W0[v,_mb[BA['wBone'][k]]]+=BA['wVal'][k]
W0/=np.maximum(W0.sum(1,keepdims=True),1e-9)
j=lambda V,n:V[JT[n]].mean(0)
def rot(a,b):
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b);v=np.cross(a,b);c=a@b;K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]);return np.eye(3)+K+K@K/(1+c)
def torest(V,H=1.772):
    """аффинные преобразования костей: MakeHuman (дм, руки в стороны) -> мой покой (м, руки вниз)"""
    lo=V[:13380,1].min();hi=V[:13380,1].max();s=H/(hi-lo);G=lambda p:(p-np.array([0,lo,0]))*s
    M=[None]*21;ident=(np.eye(3)*s,np.array([0,-lo*s,0]))
    for i in range(5):M[i]=ident
    for sd in 'LR':
        z='.'+sd;q=[('aU','upperarm01'+z+'____head','lowerarm01'+z+'____head','aL'),('aL','lowerarm01'+z+'____head','wrist'+z+'____head','h'),('lU','upperleg01'+z+'____head','lowerleg01'+z+'____head','lL'),('lL','lowerleg01'+z+'____head','foot'+z+'____head','ft')]
        for b,h,t,nx in q:
            a=j(V,h);e=j(V,t);A=REST[I[b+sd]].copy();E=REST[I[nx+sd]].copy()
            if b=='aU':A=A+0;A[2]=-.005
            d=e-a;L=np.linalg.norm(d);D=E-A;R=rot(d,D);u=D/np.linalg.norm(D);k=np.linalg.norm(D)/L;S=np.eye(3)*s+(k-s)*np.outer(u,u);Q=S@R;M[I[b+sd]]=(Q,A-Q@a)
        # кисть: пальцы вниз, ладонь к бедру
        w=j(V,'wrist'+z+'____head');f3=j(V,'finger3-1'+z+'____head');f2=j(V,'finger2-1'+z+'____head');f5=j(V,'finger5-1'+z+'____head');y=(f3-w)/np.linalg.norm(f3-w);x=f2-f5;x-=y*(x@y);x/=np.linalg.norm(x);n=np.cross(x,y);B=np.stack([x,y,n],1);ty=np.array([0,-1.,0]);tx=np.array([0,0,1.]);tn=np.cross(tx,ty);C=np.stack([tx,ty,tn],1);Q=C@B.T*s;h=REST[I['h'+sd]]
        M[I['h'+sd]]=(Q,h-Q@w);M[I['f'+sd]]=(Q,h-Q@w)
        a=j(V,'foot'+z+'____head');A=REST[I['ft'+sd]];tq=j(V,'toe2-1'+z+'____head') if 'toe2-1'+z+'____head' in JT else a+[0,0,1];d=(tq-a)*[1,0,1];ang=np.arctan2(d[0],d[2]);R=np.array([[np.cos(ang),0,-np.sin(ang)],[0,1,0],[np.sin(ang),0,np.cos(ang)]]);Q=R*s;t=A-Q@a;t[1]=-lo*s;M[I['ft'+sd]]=(Q,t);M[I['to'+sd]]=(Q,t)
    return M
def lbs(P,W,M):
    o=np.zeros_like(P)
    for b in range(21):
        w=W[:,b:b+1]
        if (w>0).any():o+=w*(P@M[b][0].T+M[b][1])
    return o
