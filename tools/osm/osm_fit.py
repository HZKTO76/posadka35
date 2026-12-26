import json,math,numpy as np,cv2
from scipy.spatial import cKDTree
d=json.load(open('/home/claude/osm/k.json')); N=d['N']; C=json.load(open('/home/claude/game/map/city.json'))
la0,lo0=59.95,40.2; R=6378137; k=math.cos(math.radians(la0))
def pr(la,lo): return ((lo-lo0)*math.pi/180*R*k, -(math.log(math.tan(math.pi/4+math.radians(la)/2))-math.log(math.tan(math.pi/4+math.radians(la0)/2)))*R*k)
P={i:pr(v[0],v[1]) for i,v in N.items()}
bl=[]
for i,nd,g in d['W']:
    if 'building' in g and len(nd)>3:
        p=np.array([P[n] for n in nd[:-1]]); a=cv2.contourArea(p.astype(np.float32)); m=cv2.moments((p-p[0]).astype(np.float32)); 
        c=p[0]+np.array([m['m10']/m['m00'],m['m01']/m['m00']]) if m['m00'] else p.mean(0); (cx,cy),(w,h),an=cv2.minAreaRect((p-p[0]).astype(np.float32)); bl.append((i,c[0],c[1],a,cx+p[0][0],cy+p[0][1],max(w,h),min(w,h)))
O=np.array([[b[4],b[5]] for b in bl]); B=np.array([b[:2] for b in C['B']]); 
# начальная догадка: перебор сдвига по гистограмме
s=1.0
T=cKDTree(B)
best=(0,-370,142)
A=np.array([[s,0,best[1]],[0,s,best[2]]])
for it in range(30):
    q=O@A[:,:2].T+A[:,2]; dd,j=T.query(q); ok=dd<([25,18,14,12,10,8,8,6][it] if it<8 else 3)
    X=np.c_[O[ok],np.ones(ok.sum())]; S,*_=np.linalg.lstsq(X,B[j[ok]],rcond=None); A=S.T
print('совпало',ok.sum(),'из',len(O),'средняя ошибка',dd[ok].mean(),'медиана',np.median(dd[ok])); print(A)
np.save('/home/claude/osm/A.npy',A)
