# контуры модели поверх снимка: python3 ov.py вид x0,y0,x1,y1 масштаб шаг_сетки выход [npz]
import sys;ARGV_=list(sys.argv);sys.argv=['x'];sys.path.insert(0,'/home/claude/like')
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    from skin import *
def ov(k,box,s,st,out,name='/home/claude/like/hero4'):
    D=np.load(name+'.mv.npz');J=json.load(open(name+'.json'))['cams'];V=D[k];c=np.array(J[k]['cam']);R=Rot(c[:3]);p=(V-CN_)@R.T+np.array([c[3],c[4],0]);z=c[5]-p[:,2];cx,cy=J[k]['c0'];uv=np.stack([cx+c[6]*p[:,0]/z,cy-c[6]*p[:,1]/z],1);n=smoothN(V,BT)@R.T
    x0,y0,x1,y1=box;W,H=int((x1-x0)*s),int((y1-y0)*s);t=BT[HT];pu=(uv+.5-[x0,y0])*s;o=np.argsort(-z[t].mean(1));tt=t[o];g,m=rast(pu[tt],tt,np.concatenate([z[:,None],n],1),W,H)
    I=cv2.imread(f'/home/claude/like/hr/im_{k}.png')[y0:y1,x0:x1];P=cv2.resize(I,(W,H),interpolation=cv2.INTER_CUBIC);zz=np.where(m>0,g[...,0],9).astype(F32);e=np.abs(cv2.Laplacian(cv2.GaussianBlur(zz,(0,0),1),cv2.CV_32F,ksize=3));E=(cv2.dilate(zz,np.ones((3,3)))-cv2.erode(zz,np.ones((3,3))))>.035
    Q=P.copy();Q[E]=(0,255,0);L=(np.clip((g[...,1:4]@np.array([-.35,.55,.75])),0,1)*(m>0)*235).astype(np.uint8);L=cv2.cvtColor(L,cv2.COLOR_GRAY2BGR)
    for a in range((x0//st+1)*st,x1,st):cv2.line(P,(int((a-x0)*s),0),(int((a-x0)*s),H),(0,220,220),1);cv2.putText(P,str(a),(int((a-x0)*s)+2,11),0,.4,(0,255,0),1)
    for a in range((y0//st+1)*st,y1,st):cv2.line(P,(0,int((a-y0)*s)),(W,int((a-y0)*s)),(0,220,220),1);cv2.putText(P,str(a),(2,int((a-y0)*s)-2),0,.4,(0,255,0),1)
    cv2.imwrite(out,np.hstack([P,Q,L]),[1,88])
if __name__=='__main__':ov(ARGV_[1],[int(v) for v in ARGV_[2].split(',')],float(ARGV_[3]),int(ARGV_[4]),ARGV_[5],*(ARGV_[6:7]))
