# ремень сумки Каспера: сечение рубашки косой плоскостью, натянут по выпуклой оболочке
import sys,json;sys.argv=['x','kasper']
from make import *
from scipy.spatial import ConvexHull
o=C['kasper'];tg=dict(o['mac'])
for k,v in o['tg'].items():tg[k]=tg.get(k,0)+v
V0=shape(tg)+np.load(o['fit'])['d'];V=slope(V0);M,info=torest2(V,o['H']);w=dict(o['wear'][0]);p,d=garment(V0,V0,**{'cols':w.pop('cols'),**w});R=lbs2(p.P,p.W,M);arm=p.W[:,5:13].sum(1)+p.W[:,21:25].sum(1);t=p.t[(arm[p.t].max(1)<.45)]
A=np.array([.150,1.50]);B=np.array([-.335,1.00]);dr=(B-A)/np.linalg.norm(B-A);n=np.array([-dr[1],dr[0]]);out=[]
for off in(-.024,.024):
    s=(R[:,:2]-A)@n-off;a=s[t];pts=[]
    for i,j in((0,1),(1,2),(2,0)):
        m=a[:,i]*a[:,j]<0;k=(a[m,i]/(a[m,i]-a[m,j]))[:,None];pts.append(R[t[m,i]]*(1-k)+R[t[m,j]]*k)
    P=np.concatenate(pts);q=np.stack([(P[:,:2]-A)@dr,P[:,2]],1);h=q[ConvexHull(q).vertices];c=h.mean(0);d_=np.diff(np.r_[h,h[:1]],axis=0);L=np.r_[0,np.cumsum(np.linalg.norm(d_,axis=1))];H=np.r_[h,h[:1]];i0=np.argmin(h[:,0]);
    ang=np.arctan2(H[:,1]-c[1],H[:,0]-c[0]);T=np.linspace(-np.pi,np.pi,49);o_=np.argsort(ang[:-1]);aa=np.r_[ang[:-1][o_]-2*np.pi,ang[:-1][o_],ang[:-1][o_]+2*np.pi];hh=np.r_[h[o_],h[o_],h[o_]];
    # точка оболочки по лучу
    e=[]
    for th in T:
        u=np.array([np.cos(th),np.sin(th)]);j=np.searchsorted(aa,th);p0,p1=hh[j-1],hh[j];m=np.stack([u,-(p1-p0)],1);r=np.linalg.solve(m,p0-c)[0];e.append(c+u*(r+.007+.010*np.clip((1.25-(A[1]+(c[0]+u[0]*r)*dr[1]))/.2,0,1)))
    e=np.array(e);X=A[None]+e[:,:1]*dr[None]+off*n[None];out.append(np.c_[X,e[:,1]])
S=np.stack(out,1);print(S.shape,S.min((0,1)).round(3),S.max((0,1)).round(3));json.dump((S*1000).round().astype(int).reshape(-1).tolist(),open('/tmp/strap.json','w'),separators=(',',':'))
