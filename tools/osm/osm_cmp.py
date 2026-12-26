import json,math,numpy as np
from scipy.spatial import cKDTree
d=json.load(open('/home/claude/osm/k.json')); C=json.load(open('/home/claude/game/map/city.json')); A=np.load('/home/claude/osm/A.npy')
la0,lo0=59.95,40.2; R=6378137; k=math.cos(math.radians(la0))
def pr(la,lo):
    p=((lo-lo0)*math.pi/180*R*k, -(math.log(math.tan(math.pi/4+math.radians(la)/2))-math.log(math.tan(math.pi/4+math.radians(la0)/2)))*R*k); return A[:,:2]@p+A[:,2]
P={i:pr(v[0],v[1]) for i,v in d['N'].items()}
H=[w for w in d['W'] if 'highway' in w[2]]
def dens(p,st=1.):
    o=[]
    for a,b in zip(p,p[1:]):
        L=np.hypot(*(np.array(b)-a)); n=max(1,int(L/st)); o+=[np.array(a)+(np.array(b)-a)*i/n for i in range(n)]
    return o+[np.array(p[-1])]
pts=[];own=[]
for wi,w in enumerate(H):
    if w[2]['highway'] in('footway','path','steps','cycleway'): continue
    for q in dens([P[n] for n in w[1]]): pts.append(q); own.append(wi)
T=cKDTree(np.array(pts)); rows=[]
for i,(a,b,mid,t,nm) in enumerate(C['E']):
    p=dens([C['N'][a]]+mid+[C['N'][b]]); dd,j=T.query(np.array(p)); names={H[own[q]][2].get('name','?') for q in j}
    rows.append((dd.max(),dd.mean(),i,t,nm,len(p),names))
m=np.array([r[1] for r in rows]); M=np.array([r[0] for r in rows]); print('рёбер',len(rows),'средний сдвиг',m.mean().round(2),'макс>3м:',(M>3).sum(),'>6:',(M>6).sum(),'>12:',(M>12).sum())
for r in sorted(rows,key=lambda r:-r[0])[:45]: print('%.1f/%.1f #%d%s %s %dм'%(r[0],r[1],r[2],r[3],r[4],r[5]),r[6])
# что есть в OSM и нет в игре
G=cKDTree(np.array([q for a,b,mid,t,nm in C['E'] for q in dens([C['N'][a]]+mid+[C['N'][b]])])); x0,x1,z0,z1=-1972,1588,-1577,1335
print('--- нет в игре')
for w in H:
    p=[q for q in dens([P[n] for n in w[1]]) if x0<q[0]<x1 and z0<q[1]<z1]
    if len(p)<8: continue
    dd,_=G.query(np.array(p)); f=(dd>12).mean()
    if f>.4: print(w[2]['highway'],w[2].get('name','-'),w[2].get('service',''),w[2].get('width',''),w[2].get('surface',''),len(p),'м, вне сети %.0f%%'%(f*100),[tuple(int(v) for v in p[0]),tuple(int(v) for v in p[-1])])
