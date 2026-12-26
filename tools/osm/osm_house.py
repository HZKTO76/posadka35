# дома: точные прямоугольники по контурам OSM, номера сохраняются
import json,math,numpy as np,cv2
exec(open('/home/claude/osm_b.py').read().split("if __name__")[0])
def mrr(q):
    p=np.array(q.exterior.coords[:-1]); o=p.mean(0)
    # направление — самая длинная грань, а не минимальный прямоугольник: у домов с выступами он кривит
    best=None
    for a,b in zip(p,np.roll(p,-1,0)):
        L=np.hypot(*(b-a)); 
        if L<1: continue
        an=math.atan2(b[1]-a[1],b[0]-a[0]); c,s=math.cos(-an),math.sin(-an); r=np.c_[(p[:,0]-o[0])*c-(p[:,1]-o[1])*s,(p[:,0]-o[0])*s+(p[:,1]-o[1])*c]; w=np.ptp(r[:,0]);h=np.ptp(r[:,1])
        k=w*h-L*.35
        if best is None or k<best[0]: m=(r.max(0)+r.min(0))/2; best=(k,an,w,h,m,c,s)
    _,an,w,h,m,c,s=best; x=m[0]*c+m[1]*s+o[0]; z=-m[0]*s+m[1]*c+o[1]
    return x,z,w,h,an,o,r
def norm(x,z,w,h,an):
    if w<h: w,h=h,w; an+=math.pi/2
    return [x,z,w,h,(-an)%math.pi]
def split(q,depth=0):
    """невыпуклый прямоугольный контур → несколько прямоугольников"""
    x,z,w,h,an,_,_=mrr(q)
    if q.area/(w*h)>.86 or depth>4 or q.area<40: return [norm(x,z,w,h,an)] if q.area/(w*h)>.5 or q.area>12 else []
    R=affinity.rotate(affinity.translate(q,-x,-z),-an,origin=(0,0),use_radians=True); p=np.array(R.exterior.coords); best=None
    for ax in(0,1):
        for v in sorted(set(np.round(p[:,ax],1))):
            lo,hi=(-w/2,w/2) if ax==0 else(-h/2,h/2)
            if v-lo<2.2 or hi-v<2.2: continue
            A_=box(-999,-999,v,999) if ax==0 else box(-999,-999,999,v); B_=box(v,-999,999,999) if ax==0 else box(-999,v,999,999)
            pa,pb=R.intersection(A_),R.intersection(B_)
            f=0
            for g in(pa,pb):
                for k in (g.geoms if hasattr(g,'geoms') else [g]):
                    if k.geom_type=='Polygon' and k.area>.5: b=k.bounds; f+=(b[2]-b[0])*(b[3]-b[1])
            if best is None or f<best[0]-.5: best=(f,pa,pb)
    if not best or best[0]>.97*w*h: return [norm(x,z,w,h,an)]
    out=[]
    for g in best[1:]:
        for k in (g.geoms if hasattr(g,'geoms') else [g]):
            if k.geom_type=='Polygon' and k.area>6: out+=split(affinity.translate(affinity.rotate(k,an,origin=(0,0),use_radians=True),x,z),depth+1)
    return out
from shapely import affinity
T=STRtree([b[1] for b in BP]); own={}; own2={}
for k,b in enumerate(C['B']):
    r=rect(b); l=[(r.intersection(BP[j][1]).area,j) for j in T.query(r)]; a,j=max(l); own.setdefault(j,[]).append(k)
B=[list(b) for b in C['B']]; skip=[]; add=[]; mv=[]
FZ={1638,1366,1604,1111,1293,1259,1668,1596,1384,1597,1598,1365,1367,1368,1429,1439,1440,1441,1548,1633}; PIN=[1225,1769,1809,1756]
X0,X1,Z0,Z1=-1972,1588,-1577,1335
for j,(i,q,g) in enumerate(BP):
    if q.geom_type!='Polygon': continue
    q=q.intersection(box(X0+3,Z0+3,X1-3,Z1-3)); 
    if q.geom_type!='Polygon' or q.is_empty: continue
    c=q.centroid
    if not(X0+8<c.x<X1-8 and Z0+8<c.y<Z1-8): 
        for k in own.get(j,[]): pass
        if j not in own: continue
    if j not in own and q.area<14: continue
    if any(k in FZ for k in own.get(j,[])): continue
    R=[p for p in split(q) if p[3]>=2]
    ks=list(own.get(j,[])); R.sort(key=lambda p:-p[2]*p[3])
    for k in [k for k in ks if k in PIN]:
        p=min(R,key=lambda p:math.hypot(C['B'][k][0]-p[0],C['B'][k][1]-p[1])); R.remove(p); ks.remove(k); B[k]=p
    for p in R:
        if ks:
            k=min(ks,key=lambda k:math.hypot(B[k][0]-p[0],B[k][1]-p[1])-.02*min(B[k][2]*B[k][3],p[2]*p[3])); ks.remove(k); o=C['B'][k]; mv.append(math.hypot(o[0]-p[0],o[1]-p[1])); B[k]=list(p)
        else: add.append(p)
    skip+=ks
for k in range(len(C['B'])): # тот же конец дома остаётся началом: на него смотрят вывески и ворота
    while B[k][4]-C['B'][k][4]>math.pi/2: B[k][4]-=math.pi
    while B[k][4]-C['B'][k][4]<-math.pi/2: B[k][4]+=math.pi
f=lambda b:[round(b[0],1),round(b[1],1),round(b[2],1),round(b[3],1),round(b[4],3)]
B=[f([float(v) for v in b]) for b in B]+[f([float(v) for v in b]) for b in add]; print('домов',len(C['B']),'→',len(B),'добавлено',len(add),'лишних обломков',len(skip),'средний сдвиг',np.mean(mv).round(2),'>4м',sum(m>4 for m in mv))
for k in(1638,1756,1111,1366,1293,1259,1604,1668,1809,1225,1769,1384,1596): print(k,C['B'][k],'→',B[k],'лишний' if k in skip else '')
json.dump(dict(B=B,skip=sorted(skip)),open('/home/claude/osm/houses.json','w'))
