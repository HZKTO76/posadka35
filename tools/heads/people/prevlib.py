import sys,os,json,shutil;sys.path.insert(0,'/home/claude/assets/people')
from build import *
os.makedirs('/home/claude/game/site/ptex',exist_ok=True)
CAT=json.load(open(A+'catalog.json'))
def item(kind,i):return next(x for x in CAT[kind] if x['id']==i)
def tex(f):
    d='/home/claude/game/site/ptex/'+f
    if not os.path.exists(d):shutil.copy(A+'textures/'+f,d)
    return f
def smoothN(P,t):
    n=np.zeros_like(P);f=np.cross(P[t[:,1]]-P[t[:,0]],P[t[:,2]]-P[t[:,0]]);
    for i in range(3):np.add.at(n,t[:,i],f)
    return n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-12)
def unweld(P,t,tu,uv,N=None):
    N=smoothN(P,t) if N is None else N;k=t.reshape(-1).astype(np.int64)*100000+tu.reshape(-1);u,inv=np.unique(k,return_inverse=True);v=u//100000;w=u%100000;return P[v],N[v],uv[w],inv.reshape(-1,3),v
def mesh(P,t_,tu,uv,**k):
    p,n,u,i,_=unweld(P,t_,tu,uv);return dict(p=p.round(5).reshape(-1).tolist(),n=n.round(4).reshape(-1).tolist(),u=u.round(5).reshape(-1).tolist(),i=i.reshape(-1).tolist(),**k)
BT,BTU=tris(None,BA['faceVerts'],BA['faceUVs']);BUV=BA['uvs'].reshape(-1,2);body=(BT<13380).all(1);REG=BA['regions'];BT,BTU=BT[body],BTU[body]
def dump(ms):json.dump(ms,open('/home/claude/game/site/prev.json','w'))
