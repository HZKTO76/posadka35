# соответствие 478 точек лица и вершин MakeHuman: рисуем базовую голову с текстурой кожи и глазами, на ней же ищем точки
import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
import mediapipe as mp
from mediapipe.tasks import python as P_
from mediapipe.tasks.python import vision as V_
def det():
    o=V_.FaceLandmarkerOptions(base_options=P_.BaseOptions(model_asset_path='/tmp/face.task'),num_faces=1,min_face_detection_confidence=.2,min_face_presence_confidence=.2);return V_.FaceLandmarker.create_from_options(o)
DT=det()
def lm(I):
    r=DT.detect(mp.Image(image_format=mp.ImageFormat.SRGB,data=np.ascontiguousarray(I[...,::-1])));return None if not r.face_landmarks else np.array([[p.x*I.shape[1],p.y*I.shape[0],p.z*I.shape[1]] for p in r.face_landmarks[0]])
SKIN={};
def skin(n):
    if n not in SKIN:SKIN[n]=rd(f'skin_{n}.jpg')[0]
    return SKIN[n]
HT=(W2[BT][:,:,3:5].sum(2).min(1)>.5);HB,HBU=BT[HT],BTU[HT]
def render(V,Rm,t,f,W,H,sk='young_caucasian_male',L=(.25,.35,.9),eye=1,col=None):
    """V в единицах MakeHuman (дм), p=R(V-c)+t, проекция f/(-z)"""
    S=skin(sk);q=(V-np.array([0,7.9,.6]))@Rm.T+t;z=-q[:,2];x=np.stack([W/2+f*q[:,0]/z,H/2-f*q[:,1]/z],1);n=smoothN(q,BT)
    im=np.full((H,W,3),.45,F32)
    def ras(tri,uvx,att):
        a=x[tri];fl=((a[:,1,0]-a[:,0,0])*(a[:,2,1]-a[:,0,1])-(a[:,1,1]-a[:,0,1])*(a[:,2,0]-a[:,0,0]))<0;return tri[fl],fl
    o=np.argsort(-z[HB].mean(1));tt,tu=HB[o],HBU[o];a=x[tt];fl=((a[:,1,0]-a[:,0,0])*(a[:,2,1]-a[:,0,1])-(a[:,1,1]-a[:,0,1])*(a[:,2,0]-a[:,0,0]))<0;tt,tu=tt[fl],tu[fl]
    # по вершинам граней: uv, нормаль, глубина
    ui=x[tt].reshape(-1,2).astype(F32);k=np.arange(len(ui),dtype=np.int32).reshape(-1,3);idx=np.repeat(np.arange(len(tt)),3)
    at=np.concatenate([BUV[tu].reshape(-1,2),n[tt].reshape(-1,3),z[tt].reshape(-1,1)],1);g,mk=rast(ui[k],k,at,W,H);
    m=(mk>0) if mk.ndim==2 else mk[...,0]>0;U=g[...,:2];c=cv2.remap(S,(U[...,0]*S.shape[1]).astype(F32),((1-U[...,1])*S.shape[0]).astype(F32),cv2.INTER_LINEAR);nn=g[...,2:5];nn/=np.maximum(np.linalg.norm(nn,axis=2,keepdims=True),1e-6);l=np.array(L)/np.linalg.norm(L);sh=.35+.75*np.clip(nn@l,0,1);im[m]=(lin(c)*sh[...,None])[m];zb=np.where(m,g[...,5],1e9)
    if eye:
        for s in 'LR':
            e=V[JT[f'eye.{s}____head']].mean(0) if 0 else P0V(V,s);R0=.145;ce=(e-np.array([0,7.9,.6]))@Rm.T+t;cx,cy=W/2+f*ce[0]/-ce[2],H/2-f*ce[1]/-ce[2];r=R0*f/-ce[2];yy,xx=np.mgrid[0:H,0:W];d2=((xx-cx)/r)**2+((yy-cy)/r)**2;dz=np.sqrt(np.clip(1-d2,0,1))*R0;zz=-ce[2]-dz;vis=(d2<1)&(zz<zb+.0);fw=np.array([0,0,1.])@Rm.T;nx=(xx-cx)/r;ny=-(yy-cy)/r;nz=np.sqrt(np.clip(1-d2,0,1));cs=nx*fw[0]+ny*fw[1]+nz*fw[2];ec=np.where(cs[...,None]>.985,.01,np.where(cs[...,None]>.90,np.array([.16,.10,.06]),.62));im[vis]=(ec*(.4+.6*nz[...,None]))[vis]
    return (np.clip(im,0,1)**(1/2.2)*255).astype(np.uint8)[...,::-1].copy(),x,z,zb
def P0V(V,s):return _FULL[0][JT[f'eye.{s}____head']].mean(0)
_FULL=[None]
if __name__=='__main__':
    VF=shape(MS(.5,.5));_FULL[0]=VF;V=VF[:13380];W=H=900;f=2600.;acc={};cnt={}
    for yaw,pit in((0,0),(.12,0),(-.12,0),(0,.1),(0,-.1),(.35,0),(-.35,0),(.55,0),(-.55,0)):
        cy,sy=np.cos(yaw),np.sin(yaw);cp,sp=np.cos(pit),np.sin(pit);R=np.array([[1,0,0],[0,cp,-sp],[0,sp,cp]])@np.array([[cy,0,sy],[0,1,0],[-sy,0,cy]]);t=np.array([0,-.35,-9.])
        im,x,z,zb=render(V,R,t,f,W,H);q=lm(im);cv2.imwrite(f'/tmp/mh_{yaw}_{pit}.jpg',im)
        if q is None:print(yaw,pit,'нет лица');continue
        # точка на поверхности: треугольник под пикселем
        vis=HB;a=x[vis];fl=((a[:,1,0]-a[:,0,0])*(a[:,2,1]-a[:,0,1])-(a[:,1,1]-a[:,0,1])*(a[:,2,0]-a[:,0,0]))<0;T_=vis[fl];a=x[T_];k=0
        for i,p in enumerate(q[:,:2]):
            v0=a[:,1]-a[:,0];v1=a[:,2]-a[:,0];v2=p-a[:,0];d=v0[:,0]*v1[:,1]-v0[:,1]*v1[:,0];u=(v2[:,0]*v1[:,1]-v2[:,1]*v1[:,0])/d;w=(v0[:,0]*v2[:,1]-v0[:,1]*v2[:,0])/d;h=np.where((u>=-1e-3)&(w>=-1e-3)&(u+w<=1.001))[0]
            if not len(h):continue
            j=h[np.argmin(z[T_[h]].mean(1))];tr=T_[j];b=np.array([1-u[j]-w[j],u[j],w[j]]);nrm=np.cross(V[tr[1]]-V[tr[0]],V[tr[2]]-V[tr[0]]);nrm/=np.linalg.norm(nrm);fc=max((R@nrm)[2],0)
            if fc<.35:continue
            acc.setdefault(i,[]).append((fc,(V[tr]*b[:,None]).sum(0)))
        print(yaw,pit,'точек',len(q))
    C_=np.full((478,3),np.nan);sd_=np.full(478,9.)
    for i,l in acc.items():
        p=np.array([x[1] for x in l]);w=np.array([x[0] for x in l]);m=np.median(p,0);g=np.linalg.norm(p-m,axis=1)<.12
        if g.sum()<2:continue
        C_[i]=(p[g]*w[g,None]).sum(0)/w[g].sum();sd_[i]=np.linalg.norm(p[g]-C_[i],axis=1).mean()
    # ближайший треугольник на базовой сетке → вершины и веса
    ok=~np.isnan(C_[:,0]);VI=np.zeros((478,3),int);VB=np.zeros((478,3));T_=HB;A=V[T_];ct=A.mean(1)
    for i in np.where(ok)[0]:
        o=np.argsort(((ct-C_[i])**2).sum(1))[:40];best=None
        for j in o:
            a,b,c=A[j];e0,e1,e2=b-a,c-a,C_[i]-a;d00,d01,d11,d20,d21=e0@e0,e0@e1,e1@e1,e2@e0,e2@e1;dn=d00*d11-d01*d01;v=(d11*d20-d01*d21)/dn;w=(d00*d21-d01*d20)/dn;bb=np.clip([1-v-w,v,w],0,1);bb/=bb.sum();e=np.linalg.norm((A[j]*bb[:,None]).sum(0)-C_[i])
            if best is None or e<best[0]:best=(e,j,bb)
        VI[i]=T_[best[1]];VB[i]=best[2]
    np.savez('mhlm.npz',vi=VI,vb=VB,ok=ok,sd=sd_);print('соответствий',ok.sum(),'разброс мм',np.nanmedian(sd_[ok])*100,(sd_[ok]>.05).sum())
    im,x,z,zb=render(V,np.eye(3),np.array([0,-.35,-9.]),f,W,H);pp=(x[VI]*VB[...,None]).sum(1)
    for i in np.where(ok)[0]:cv2.circle(im,tuple(int(v) for v in pp[i]),2,(0,255,0) if sd_[i]<.05 else (0,0,255),-1)
    cv2.imwrite('/tmp/mhlm.jpg',im)
