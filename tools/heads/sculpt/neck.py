import sys,numpy as np,cv2,io,contextlib
sys.path.insert(0,'/home/claude/assets/people');A_=sys.argv;sys.argv=['x']
with contextlib.redirect_stdout(io.StringIO()):
    import make as MK
C,JT,shape=MK.C,MK.JT,MK.shape
def body(who,dfile=None):
    o=C[who];B={**o['mac']}
    for k,v in o['tg'].items():B[k]=B.get(k,0)+v
    F=shape(B)
    f=dfile or o.get('fit')
    if f:F=F+np.load(f)['d']
    return F
def J(F,n):return F[JT[n]].mean(0)
def tris():
    return MK.BT if hasattr(MK,'BT') else None
if __name__=='__main__':
    print([k for k in dir(MK) if k.isupper() and len(k)<4]);print([k for k in JT if 'neck' in k or 'head' in k and 'spine' in k or 'upperarm01.L' in k or 'clav' in k][:20])
    for w in('hero','dyusha','utug','kasper','roma'):
        F=body(w)
        print(w,{n:J(F,n+'____head').round(2).tolist() for n in('neck01','neck02','neck03','head','upperarm01.L','spine01','eye.L')},'рост',(F[:13380,1].max()-F[:13380,1].min()).round(2))
def clayimg(F,yaw,s=190,W=560,H=640,cy=7.45):
    _a=sys.argv;sys.argv=['v','s6.npz','/tmp/vv'];import view as VW;sys.argv=_a
    t=np.asarray(MK.BT);t=t[(t<13380).all(1)];VW.t1=t;P=F[:13380];N=VW.nrm(P);a=np.radians(yaw);R=np.array([[np.cos(a),0,-np.sin(a)],[0,1,0],[np.sin(a),0,np.cos(a)]]);p=P@R.T;return VW.clay(np.stack([W/2+p[:,0]*s,H/2-(p[:,1]-cy)*s],1),30-p[:,2],N@R.T,W,H)[0]
