# кожа с фото: проекция каждого снимка в UV, вычитание света (сферические гармоники по нормалям), совмещение снимков, слияние по углу и резкости
import sys,os,json,ctypes,numpy as np,cv2,time
os.environ['WHO']='hr';sys.path[:0]=['/home/claude/hp','/home/claude/like']
import ann as A,scipy.sparse as sp
F32=np.float32;SRC=sys.argv[1];OUT=sys.argv[2];S=4096;r0,r1,c0_,c1=int(.17*S),int(.87*S),int(.64*S),S;H_,W_=r1-r0,c1-c0_;PXMM=4.4;T0=time.time();log=lambda *a:print(round(time.time()-T0),*a,flush=True)
M=np.load('/home/claude/hp/mesh.npz');Z=np.load(SRC);t1=M['t1'];S1=sp.csr_matrix((M['Sv'],(M['Sr'],M['Sc'])),shape=tuple(M['Sshape']));CN=np.array([0,7.9,.6]);u=M['u']
import mk_hr
src=open('/home/claude/hp/solve.py').read();i=src.index("MSK=dict(");exec(src[i:src.index("\n",i)].replace('mk_hr.MASK','mk_hr.MASK'))
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1));G=lambda q,s:cv2.GaussianBlur(q.astype(F32),(0,0),s);lin=lambda c:np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4);srgb=lambda c:np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-9)**(1/2.4)-.055)
lib=ctypes.CDLL('/home/claude/assets/people/librast.so');PT=lambda q,k:q.ctypes.data_as(ctypes.POINTER(k))
def rst(ui,tt,at,W,H,bg=0.):
    ui=np.ascontiguousarray(ui.reshape(-1,2).astype(F32));tt=np.ascontiguousarray(tt.astype(np.int32));at=np.ascontiguousarray(at.astype(F32));q=np.full((H,W,at.shape[1]),bg,F32);mk=np.zeros((H,W),np.uint8);lib.rast(PT(ui,ctypes.c_float),PT(tt,ctypes.c_int),len(tt),PT(at,ctypes.c_float),at.shape[1],PT(q,ctypes.c_float),PT(mk,ctypes.c_ubyte),W,H);return q,mk
def Rot(r):
    c,s=np.cos(r),np.sin(r);return np.array([[c[2],-s[2],0],[s[2],c[2],0],[0,0,1]])@np.array([[1,0,0],[0,c[0],-s[0]],[0,s[0],c[0]]])@np.array([[c[1],0,s[1]],[0,1,0],[-s[1],0,c[1]]])
def nrm(P):
    f=np.cross(P[t1[:,1]]-P[t1[:,0]],P[t1[:,2]]-P[t1[:,0]]);N=np.zeros_like(P);[np.add.at(N,t1[:,i],f) for i in range(3)];return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
def sh(N):x,y,z=N[...,0],N[...,1],N[...,2];return np.stack([np.ones_like(x),x,y,z,x*y,x*z,y*z,x*x-y*y,3*z*z-1],-1)
UQ=M['uvq'];uv3=np.concatenate([UQ[:,[0,1,2]],UQ[:,[0,2,3]]]);uvp=uv3*[S,-S]+[0,S]-[c0_,r0];out_=(M['inn1'][t1].max(1)<.5)&(uv3[...,0].min(1)>.62)&(uv3[...,1].min(1)>.10);UT,TT=uvp[out_],t1[out_]
P0=S1@M['V'][u];VS=['cve','ruk','kur','mur','kus','div','noc','mas','sun','ada','tig'];VW=dict(tig=.02,cve=1.,ruk=1.,kur=.35,mur=.45,kus=.75,div=.75,noc=.45,mas=.7,sun=.25,ada=.1);GR={'noc'}
at0,mk0=rst(UT,TT,np.concatenate([P0,(nrm(P0)),(S1@np.load('/home/claude/hp/lipflag.npy'))[:,None]],1),W_,H_);np.save('/tmp/lipm.npy',at0[...,6].astype(np.float16));x,y,z=at0[...,0],at0[...,1],at0[...,2];ax=np.abs(x);face=(mk0>0)*ss(6.95,7.1,y)
# --- освещение каждого снимка по каналам
V_={};LI=[];NS=[];WTS=[]
kp=ss(6.98,7.12,P0[:,1])*ss(.35,.6,P0[:,2])*(M['inn1']<.3)*(1-((np.abs(np.abs(P0[:,0])-.31)<.19)&(np.abs(P0[:,1]-8.215)<.08)&(P0[:,2]>1.)))*(1-ss(8.62,8.74,P0[:,1]))*(np.abs(P0[:,0])<.78);aP=np.abs(P0[:,0]);kp=kp*np.where(((aP<.30)&(np.abs(P0[:,1]-7.6)<.12)&(P0[:,2]>1.25))|((aP>.06)&(aP<.62)&(np.abs(P0[:,1]-8.42)<.10)&(P0[:,2]>.9))|((aP<.2)&(np.abs(P0[:,1]-7.82)<.06)&(P0[:,2]>1.4)),.1,1.)
for v in VS:
    P=S1@Z['v_'+v];c=Z['cam_'+v];R=Rot(c[:3]);p=(P-CN)@R.T+[c[3],c[4],0];zz=c[5]-p[:,2];cx,cy=A.C0[v];xy=np.stack([cx+c[6]*p[:,0]/zz,cy-c[6]*p[:,1]/zz],1);N=nrm(P)@R.T;d=np.stack([-p[:,0],-p[:,1],zz],1);d/=np.linalg.norm(d,axis=1,keepdims=True);f=(N*d).sum(1);I=cv2.imread(A.D+f'im_{v}.png');h,w=I.shape[:2];k=3 if max(h,w)<900 else 2
    o=np.argsort(-zz[t1].mean(1));zb=rst((xy[t1[o]]+.5)*k,t1[o],zz[:,None],w*k,h*k,9e9)[0][...,0];m=np.zeros((h,w),np.uint8);[cv2.fillPoly(m,[np.array(q,np.int32)],255) for q in MSK.get(v,[])];e=max(1,int(A.PD[v]/62*1.2));m=1-G(cv2.dilate(m,np.ones((2*e+1,)*2)),e)/255
    Il=I[...,::-1].astype(F32)/255;Ib=G(Il,max(.5,A.PD[v]/62));mx,mn=Ib.max(2),Ib.min(2);q1_=np.sort(Ib,2)[...,1];sat=ss(.995,.95,q1_)*ss(.03,.07,mx);V_[v]=dict(xy=xy,N=N,f=f,z=zz,I=Il,m=(m*sat).astype(F32),zb=zb,k=k,h=h,w=w)
    vis=zz<cv2.erode(zb,np.ones((3,3)))[np.clip((xy[:,1]+.5)*k,0,h*k-1).astype(int),np.clip((xy[:,0]+.5)*k,0,w*k-1).astype(int)]+.05;rm=lambda q:cv2.remap(q,xy[:,0].astype(F32)[None],xy[:,1].astype(F32)[None],cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)[0]
    LI.append(np.log(np.maximum(lin(rm(Ib)),.004)));NS.append(sh(N));WTS.append(kp*vis*rm(V_[v]['m'])*ss(.15,.55,f)*VW[v])
nV=len(P0);alb=np.zeros((nV,3));LT=[None]*len(VS)
for it in range(10):
    num=np.zeros((nV,3));den=np.full((nV,1),.02)
    for j,v in enumerate(VS):
        cs=np.zeros((9,3));w=WTS[j].copy()
        for r in range(5):
            rr=LI[j]-alb-NS[j]@cs if (r or LT[j] is not None) else np.zeros((nV,3))
            if r==0 and LT[j] is not None:rr=LI[j]-alb-NS[j]@LT[j]
            w=WTS[j]/(1+((rr**2).mean(1))/.16**2);B=NS[j];cs=np.linalg.solve(B.T@(B*w[:,None])+np.diag([1e-3]+[.4]*3+[2.]*5),B.T@(w[:,None]*(LI[j]-alb)))
        LT[j]=cs;rr=LI[j]-NS[j]@cs;ww=(WTS[j]/(1+((rr-alb)**2).mean(1)/.22**2))[:,None]
        if v in GR:a_=alb.mean(1,keepdims=True);num+=ww*(alb-a_+rr.mean(1,keepdims=True));den+=ww
        else:num+=ww*rr;den+=ww
    alb=num/den;alb-=(alb*kp[:,None]).sum(0)/kp.sum()
log('остаток света',{v:round(float((w*np.abs(l-n@c-alb).mean(1)).sum()/w.sum()),3) for v,w,l,n,c in zip(VS,WTS,LI,NS,LT)})
np.savez('/home/claude/hp/light.npz',**{v:c for v,c in zip(VS,LT)})
# --- проекция в UV
D={};WW={}
for j,v in enumerate(VS):
    q=V_[v];at,_=rst(UT,TT,np.concatenate([q['xy'],q['N'],q['f'][:,None],q['z'][:,None]],1),W_,H_);X,Y=at[...,0],at[...,1];k=q['k'];zz=cv2.remap(cv2.erode(np.minimum(q['zb'],99).astype(F32),np.ones((3,3))),(X+.5)*k-.5,(Y+.5)*k-.5,cv2.INTER_NEAREST,borderMode=cv2.BORDER_CONSTANT,borderValue=0);vis=((at[...,6]<zz+.045)&(mk0>0)).astype(np.uint8);vis=cv2.erode(vis,cv2.getStructuringElement(2,(17,17)));vis=G(vis,5)*vis
    n=at[...,2:5];n=n/np.maximum(np.linalg.norm(n,axis=2,keepdims=True),1e-6);C=cv2.remap(q['I'],X,Y,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE);L=np.log(np.maximum(lin(np.clip(C,0,1)),.003))-sh(n)@LT[j]
    if v in GR:L=np.repeat(L.mean(2,keepdims=True),3,2)
    m=cv2.remap(q['m'],X,Y,cv2.INTER_LINEAR);D[v]=np.clip(L,-3,1.2).astype(np.float16);WW[v]=(vis*m*ss(.17,.62,at[...,5])**1.4*face*VW[v]).astype(np.float16)
del V_;log('спроецировано')
def view(q):return np.rot90((np.clip(srgb(np.exp(np.clip(q,-4,.5)+np.log([.62,.36,.26]))),0,1)*255).astype(np.uint8)[560:2380,:,::-1],-1)
if os.environ.get('DBG'):
    r=[cv2.resize(view(np.where(WW[v][...,None]>.02,D[v].astype(F32),-4)),None,fx=.36,fy=.36,interpolation=cv2.INTER_AREA) for v in VS];cv2.imwrite('/home/claude/hp/o/t_views.jpg',np.vstack([np.hstack(r[:5]),np.hstack(r[5:])]),[1,88])
np.savez('/tmp/tex_stage.npz',x=x.astype(np.float16),y=y.astype(np.float16),z=z.astype(np.float16),face=face.astype(np.float16),**{'D_'+v:D[v] for v in VS},**{'W_'+v:WW[v] for v in VS});log('готово')
