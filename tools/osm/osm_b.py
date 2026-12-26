import json,math,numpy as np
from shapely.geometry import Polygon,LineString,box
from shapely.strtree import STRtree
exec(open('/home/claude/osm_cmp.py').read().split("H=[w for")[0])
def rect(b):
    x,z,w,h,y=b[:5]; c,s=math.cos(y),math.sin(y); return Polygon([(x+u*w/2*c+v*h/2*s, z-u*w/2*s+v*h/2*c) for u,v in((-1,-1),(1,-1),(1,1),(-1,1))])
BP=[]; 
for i,nd,g in d['W']:
    if 'building' in g and len(nd)>3 and nd[0]==nd[-1]:
        q=Polygon([P[n] for n in nd]); q=q if q.is_valid else q.buffer(0); BP.append((i,q,g))
if __name__=='__main__':
    T=STRtree([b[1] for b in BP]); used={}; no=[]; bad=[]; iou=[]
    for k,b in enumerate(C['B']):
        r=rect(b); best=(0,-1)
        for j in T.query(r):
            a=r.intersection(BP[j][1]).area
            if a>best[0]: best=(a,j)
        if best[0]<.15*r.area: no.append((k,b)); continue
        used.setdefault(best[1],[]).append((k,best[0]/r.area))
    print('прямоугольников',len(C['B']),'без здания в OSM',len(no)); print(no[:30])
    cov=[]
    for j,l in used.items():
        q=BP[j][1]; u=sum(rect(C['B'][k]).intersection(q).area for k,_ in l); cov.append((u/q.area,j,l,q.area, q.area/q.minimum_rotated_rectangle.area))
    c=np.array([x[0] for x in cov]); print('зданий OSM занято',len(used),'покрыто <0.7:',(c<.7).sum(),'<0.85',(c<.85).sum())
    x0,x1,z0,z1=-1972,1588,-1577,1335
    miss=[j for j in range(len(BP)) if j not in used and x0+8<BP[j][1].centroid.x<x1-8 and z0+8<BP[j][1].centroid.y<z1-8]
    print('пропущено зданий',len(miss),'площадь>30:',sum(BP[j][1].area>30 for j in miss)); 
    print([(int(BP[j][1].centroid.x),int(BP[j][1].centroid.y),int(BP[j][1].area),BP[j][2].get('addr:street','')) for j in miss][:60])
