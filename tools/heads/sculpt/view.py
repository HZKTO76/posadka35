# лепка с камер снимков + контуры; нейтраль в анфас, 3/4, профиль: python3 view.py файл.npz выход [виды]
import sys,numpy as np,cv2,ctypes
import ann as A
M=np.load('mesh.npz');Z=np.load(sys.argv[1]);out=sys.argv[2];vs=sys.argv[3].split(',') if len(sys.argv)>3 else A.VS;t1=M['t1'];F32=np.float32;import scipy.sparse as sp
S1=sp.csr_matrix((M['Sv'],(M['Sr'],M['Sc'])),shape=tuple(M['Sshape']));LPS=np.load('lips.npz');iu=np.zeros(13380,int);iu[M['u']]=np.arange(len(M['u']));CN=np.array([0,7.9,.6]);lib=ctypes.CDLL('/home/claude/assets/people/librast.so');PT=lambda q,k:q.ctypes.data_as(ctypes.POINTER(k))
def rast(x,z,at,W,H):
    o=np.argsort(-z[t1].mean(1));tt=np.ascontiguousarray(t1[o].astype(np.int32));ui=np.ascontiguousarray(x[tt].reshape(-1,2).astype(F32));at=np.ascontiguousarray(at.astype(F32));q=np.zeros((H,W,at.shape[1]),F32);mk=np.zeros((H,W),np.uint8);lib.rast(PT(ui,ctypes.c_float),PT(tt,ctypes.c_int),len(tt),PT(at,ctypes.c_float),at.shape[1],PT(q,ctypes.c_float),PT(mk,ctypes.c_ubyte),W,H);return q,mk
def Rot(r):
    c,s=np.cos(r),np.sin(r);return np.array([[c[2],-s[2],0],[s[2],c[2],0],[0,0,1]])@np.array([[1,0,0],[0,c[0],-s[0]],[0,s[0],c[0]]])@np.array([[c[1],0,s[1]],[0,1,0],[-s[1],0,c[1]]])
def nrm(P):
    f=np.cross(P[t1[:,1]]-P[t1[:,0]],P[t1[:,2]]-P[t1[:,0]]);N=np.zeros_like(P);[np.add.at(N,t1[:,i],f) for i in range(3)];return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
def proj(P,c,c0):R=Rot(c[:3]);p=(P-CN)@R.T+[c[3],c[4],0];z=c[5]-p[:,2];return np.stack([c0[0]+c[6]*p[:,0]/z,c0[1]-c[6]*p[:,1]/z],1),z,R
def clay(x,z,N,W,H,l=(-.45,.55,.70)):
    l=np.array(l)/np.linalg.norm(l);s=.22+.72*np.clip(N@l,0,1)+.12*np.clip(-N[:,0],0,1);q,m=rast(x,z,np.stack([s*.80,s*.86,s],1),W,H);q[m==0]=.32;return (np.clip(q,0,1)*255).astype(np.uint8),m
if __name__=='__main__':
    an=A.load();R=[];HH=600
    for v in vs:
        P=S1@Z['v_'+v];x,z,Rr=proj(P,Z['cam_'+v],A.C0[v]);a=np.concatenate([an[v]['J'][:,:2],[A.P[v][k][:2] for k in A.P[v]]]);x0,y0=(a.min(0)-[.25,.35]*np.array(A.PD[v])).clip(0);x1,y1=a.max(0)+.25*A.PD[v];s=HH/(y1-y0);W=int((x1-x0)*s);y=(x-[x0,y0]+.5)*s;L,m=clay(y,z,nrm(P)@Rr.T,W,HH);I=cv2.imread(A.D+f'im_{v}.png');I=cv2.warpAffine(I,np.float32([[s,0,-x0*s],[0,s,-y0*s]]),(W,HH),flags=cv2.INTER_CUBIC);f=lambda p:tuple(int(round((q-w+.5)*s)) for q,w in zip(p,(x0,y0)));Lo=L.copy()
        for nm in('J','N','B'):
            if nm in an[v]:[cv2.circle(Lo,f(p[:2]),2,(0,220,0),-1) for p in an[v][nm]]
        for k in set(q[0] for q in A.C[v]):
            i,w=(M['c_'+k+'_i'],M['c_'+k+'_w']) if k not in LPS.files else (iu[LPS[k]][:,None],np.ones((len(LPS[k]),1)));cv2.polylines(I,[((((x[i]*w[...,None]).sum(1)-[x0,y0]+.5)*s)*8).astype(np.int32)],False,(0,255,0),1,cv2.LINE_AA,3)
        R.append(np.vstack([I,Lo]))
    g=[]
    P=S1@Z['V'];N=nrm(P);P0=S1@M['V'][M['u']];N0=nrm(P0)
    for Pq,Nq in((P0,N0),(P,N)):
        r=[]
        for yw in(0,40,90,-40,-90):
            a=np.radians(yw);Ry=np.array([[np.cos(a),0,-np.sin(a)],[0,1,0],[np.sin(a),0,np.cos(a)]]);p=(Pq-[0,7.85,.95*abs(np.sin(a))+.1])@Ry.T;z=12-p[:,2];r.append(clay(np.stack([210+p[:,0]*3000/z,300-p[:,1]*3000/z],1),z,Nq@Ry.T,420,600)[0])
        g.append(np.hstack(r))
    cv2.imwrite(out+'_n.jpg',np.vstack(g),[1,88]);k=(len(R)+1)//2;cv2.imwrite(out+'_a.jpg',np.hstack(R[:k]),[1,86]);cv2.imwrite(out+'_b.jpg',np.hstack(R[k:]),[1,86]) if len(R)>k else 0
