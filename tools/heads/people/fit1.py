from fit import *
import json
PAIR=[('head/head-scale-horiz-%s','decr','incr'),('head/head-scale-vert-%s','decr','incr'),('head/head-scale-depth-%s','decr','incr'),('head/head-fat-%s','decr','incr'),('head/head-angle-%s','in','out'),('chin/chin-bones-%s','decr','incr'),('chin/chin-height-%s','decr','incr'),('chin/chin-jaw-drop-%s','decr','incr'),('chin/chin-prominent-%s','decr','incr'),('chin/chin-width-%s','decr','incr'),
('cheek/#-cheek-bones-%s','decr','incr'),('cheek/#-cheek-volume-%s','decr','incr'),('cheek/#-cheek-inner-%s','decr','incr'),('mouth/mouth-scale-horiz-%s','decr','incr'),('mouth/mouth-scale-vert-%s','decr','incr'),('mouth/mouth-trans-%s','down','up'),('mouth/mouth-upperlip-height-%s','decr','incr'),('mouth/mouth-lowerlip-height-%s','decr','incr'),('mouth/mouth-philtrum-volume-%s','decr','incr'),
('nose/nose-scale-horiz-%s','decr','incr'),('nose/nose-scale-vert-%s','decr','incr'),('nose/nose-scale-depth-%s','decr','incr'),('nose/nose-width2-%s','decr','incr'),('nose/nose-width3-%s','decr','incr'),('nose/nose-point-%s','down','up'),('nose/nose-base-%s','down','up'),('nose/nose-trans-%s','down','up'),('nose/nose-volume-%s','decr','incr'),('nose/nose-point-width-%s','decr','incr'),('forehead/forehead-scale-vert-%s','decr','incr'),('forehead/forehead-temple-%s','decr','incr'),('eyebrows/eyebrows-trans-%s','down','up'),('eyes/#-eye-trans-%s','in','out'),('ears/#-ear-scale-vert-%s','decr','incr'),('ears/#-ear-scale-%s','decr','incr'),('ears/#-ear-wing-%s','decr','incr'),('ears/#-ear-trans-%s','backward','forward'),('ears/#-ear-rot-%s','backward','forward')]
ONE=['head/head-oval','head/head-round','head/head-rectangular','head/head-square','head/head-triangular','head/head-invertedtriangular','head/head-diamond']
def D(n):
    d=np.zeros((13380,3))
    for m in([n.replace('#','l'),n.replace('#','r')] if '#' in n else [n]):
        i,x=target(m);k=i<13380;d[i[k]]+=x[k]
    return d
Q=[];NM=[]
for p,a,b in PAIR:Q.append((D(p%a),D(p%b)));NM.append((p,a,b))
QO=[D(o) for o in ONE]
i2=lambda x,y,z:near(np.array([x,y,z]))
def lat(y0,y1,z0,fn):q=HV[(base[HV,1]>y0)&(base[HV,1]<y1)&(base[HV,2]>z0)];return q[np.argmax(fn(base[q]))]
# вершины-ориентиры
mcL=HV[(np.abs(base[HV,1]-7.53)<.05)&(base[HV,2]>1.2)];print('уголки',sorted([(round(base[i,0],2),i,base[i,1].round(2),base[i,2].round(2)) for i in mcL if .15<base[i,0]<.32])[:12])
sx=lambda i:near(base[i]*[-1,1,1])
cor=i2(.25,7.53,1.46);wing=lat(7.68,7.86,1.35,lambda p:np.where(p[:,0]<.24,p[:,0],-1));brL=i2(.36,8.41,1.45);print('угол',base[cor].round(2),'крыло',base[wing].round(2),'бровь',base[brL].round(2))
wing=7085;eyl=i2(.31,8.22,1.42);LM=[(468,584,416,1.),(362,581,400,1.),(496,584,438,1.),(5337,584,449,.8),(317,578,386,1.),(cor,647,409,1.),(sx(cor),521,412,1.),(wing,603,346,1.2),(sx(wing),536,347,1.2),(brL,650,199,.7),(sx(brL),480,202,.7),(5211,586,500,.4),(5052,571,352,.5),(eyl,640,247,.7),(sx(eyl),491,251,.7)]
er=HV[(base[HV,0]<-.80)&(base[HV,2]<.75)&(base[HV,1]>7.5)&(base[HV,1]<8.75)];eT=er[np.argmax(base[er,1])];eB=er[np.argmin(base[er,1])];eO=er[np.argmin(base[er,0])];print('ухо',[base[i].round(2).tolist() for i in(eT,eB,eO)])
LM+=[(eT,374,203,.45),(eB,419,321,.45),(eO,367,212,.45)]
eyeL=JT['eye.L____head'];eyeR=JT['eye.R____head']
CT=np.array([(425,335),(437,380),(449,407),(462,432),(480,461),(502,482),(530,500),(560,511),(590,513),(620,506),(650,488),(678,456),(698,420),(712,382),(721,345),(727,300)],float)
nr=np.zeros_like(CT);
for k in range(len(CT)):
    a=CT[max(0,k-1)];b=CT[min(len(CT)-1,k+1)];t=b-a;t/=np.linalg.norm(t);nr[k]=[-t[1],t[0]]
TP=np.array([(392,155),(726,155),(394,120),(722,120),(406,80),(708,80),(424,40),(690,40)],float);TN=np.array([(-1,.05),(1,.05),(-1,-.12),(1,-.12),(-1,-.35),(1,-.35),(-1,-.6),(1,-.6)],float)
allc=np.concatenate([CT,TP]);alln=np.concatenate([nr,TN/np.linalg.norm(TN,axis=1,keepdims=True)])
noear=HV[~((np.abs(base[HV,0])>.78)&(base[HV,2]<.75)&(base[HV,1]>7.5)&(base[HV,1]<8.75))]
W_,H_=1296,972
def geo(w):
    V=base[:13380].copy()
    for k,(a,b) in enumerate(Q):V+=a*max(0,-w[k])+b*max(0,w[k])
    for k,a in enumerate(QO):V+=a*max(0,w[len(Q)+k])
    return V
def Rm(r):
    cx,sx_,cy,sy,cz,sz=np.cos(r[0]),np.sin(r[0]),np.cos(r[1]),np.sin(r[1]),np.cos(r[2]),np.sin(r[2]);return np.array([[cz,-sz,0],[sz,cz,0],[0,0,1]])@np.array([[1,0,0],[0,cx,-sx_],[0,sx_,cx]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]])
CN=np.array([0,7.9,.6])
def proj(V,c): # c: rx,ry,rz,tx,ty,dist,f
    p=(V-CN)@Rm(c[:3]).T+np.array([c[3],c[4],0]);z=c[5]-p[:,2];return np.stack([W_/2+c[6]*p[:,0]/z,H_/2-c[6]*p[:,1]/z],1)
nw=len(Q)+len(QO);c0=np.array([0,0,-.05,-.4,1.2,5.2,1150.])
def res(x,full=False):
    w=x[:nw];c=c0+x[nw:]*np.array([1,1,1,1,1,1,300.]);V=geo(w);ids=[l[0] for l in LM];P=proj(V[ids],c);r=[]
    for (i,u,v,k),p in zip(LM,P):r+=[(p[0]-u)*k,(p[1]-v)*k]
    # зрачки по центрам линз (слабо)
    E=np.array([base[eyeL].mean(0),base[eyeR].mean(0)]);
    A=proj(V[noear],c)
    s=A@alln.T;mx=np.log(np.exp((s-s.max(0))/1.5).sum(0))*1.5+s.max(0);tgt=(allc*alln).sum(1);r+=list((mx-1.0-tgt)*np.where(np.arange(len(tgt))<len(CT),1.,1.3))
    r=np.array(r);reg=np.concatenate([w*4.5,(x[nw:nw+3]-[.10,0,0])*45,(x[nw+5:nw+6])*3,x[nw+6:]*8]);return np.concatenate([r,reg]) if not full else (r,V,c,P,mx-1-tgt)
if __name__=='__main__':
    lw=-np.ones(len(Q));lw[0]=-.45;uo=np.ones(len(QO));uo[4]=.12;uo[5]=.3;uo[6]=.15;lb=np.concatenate([lw,np.zeros(len(QO)),[-.5,-.4,-.3,-3,-3,-1.6,-1]]);ub=np.concatenate([np.ones(len(Q))*1.0,uo,[.5,.4,.3,3,3,2.5,1]])
    x=np.clip(np.zeros(nw+7),lb+1e-6,ub-1e-6);x[len(Q):nw]=.01;s=least_squares(res,x,bounds=(lb,ub),max_nfev=60,x_scale=1.);r,V,c,P,ct=res(s.x,True);print('cost',s.cost,'поза',c.round(3));
    print('точки',[(int(l[1]),int(l[2]),p.round(0).tolist()) for l,p in zip(LM,P)]);print('контур',ct.round(1))
    tg={}
    for k,(p,a,b) in enumerate(NM):
        w=s.x[k]
        if abs(w)>.03:
            n=p%(b if w>0 else a)
            for m in([n.replace('#','l'),n.replace('#','r')] if '#' in n else [n]):tg[m]=round(abs(float(w)),3)
    for k,n in enumerate(ONE):
        if s.x[len(Q)+k]>.03:tg[n]=round(float(s.x[len(Q)+k]),3)
    # точная доводка: гладкое смещение по остаткам, симметрично
    Rr=Rm(c[:3]);C_=[];DL=[]
    def add(i,du,dv,w=1):
        p=V[i];q=(p-CN)@Rr.T+np.array([c[3],c[4],0]);z=c[5]-q[2];d=np.array([du*z/c[6],-dv*z/c[6],0])@Rr;C_.append(p);DL.append(d*w);C_.append(p*[-1,1,1]);DL.append(d*w*[-1,1,1])
    for (i,u,v,k),p in zip(LM,P):add(i,u-p[0],v-p[1])
    Ap=proj(V[noear],c);sup=Ap@alln.T
    for k in range(len(allc)):
        i=noear[np.argmax(sup[:,k])];e=(allc[k]*alln[k]).sum()-sup[:,k].max()+1;
        if k==len(CT)-1 or k==0:continue
        add(i,alln[k][0]*e,alln[k][1]*e,.9)
    C_=np.array(C_);DL=np.array(DL);phi=lambda r:np.exp(-(r/.42)**2);K=phi(np.linalg.norm(C_[:,None]-C_[None],axis=2));cf=np.linalg.solve(K+np.eye(len(K))*.35,DL);np.savez('hero_rbf.npz',C=C_,cf=cf)
    dV=phi(np.linalg.norm(V[:,None]-C_[None],axis=2))@cf;V=V+dV*(W2[:13380,4:5]);P2=proj(V[[l[0] for l in LM]],c);print('после доводки',[(int(l[1]-p[0]),int(l[2]-p[1])) for l,p in zip(LM,P2)],'макс сдвиг мм',abs(dV).max()*100)
    json.dump(dict(tg=tg,cam=c.tolist()),open('hero_fit.json','w'));print(tg)
    im=cv2.imread('/mnt/user-data/uploads/061084b1-image.jpg');A=proj(V,c);o=im.copy()
    t=BT[(W2[BT][:,:,4].min(1)>.8)];cr2=lambda a,b:a[:,0]*b[:,1]-a[:,1]*b[:,0];n_=cr2(A[t[:,1]]-A[t[:,0]],A[t[:,2]]-A[t[:,0]]);t=t[n_<0]
    for q in t:cv2.polylines(o,[np.round(A[q]*4).astype(np.int32)],True,(0,220,0),1,cv2.LINE_AA,2)
    for p_ in allc:cv2.circle(o,tuple(int(v) for v in p_),3,(0,0,255),-1)
    cv2.imwrite('/tmp/fit.jpg',np.hstack([cv2.resize(z[0:640,330:790],None,fx=1.8,fy=1.8) for z in(im,o)]))
