import json,math,numpy as np,re
from shapely.geometry import Polygon,LineString,Point
from shapely.strtree import STRtree
from shapely.ops import nearest_points
rd=json.load(open('/home/claude/osm/roads.json')); hs=json.load(open('/home/claude/osm/houses.json')); Q=json.load(open('/home/claude/osm/real.json')); C=json.load(open('/home/claude/game/map/city.json'))
def rect(b,m=0):
    x,z,w,h,y=b[:5]; w+=m;h+=m; c,s=math.cos(y),math.sin(y); return Polygon([(x+u*w/2*c+v*h/2*s, z-u*w/2*s+v*h/2*c) for u,v in((-1,-1),(1,-1),(1,1),(-1,1))])
RS=Q['REAL']+list(Q['SITE'].values()); RR=[rect(q) for q in RS]; RT=STRtree(RR); sk=set(hs['skip'])|{1597,1598,1638,1365,1366,1367,1368,1384,1429,1439,1440,1441,1548,1604,1633}
ob=[]
for i,b in enumerate(hs['B']):
    if i in sk: continue
    r=rect(b); 
    # то же правило, что в patch(): прямоугольник под настоящим домом не рисуется
    c,s=math.cos(b[4]),math.sin(b[4]); n=0
    for j in RT.query(r.buffer(3)):
        q=RS[j]; C2,S2=math.cos(q[4]),math.sin(q[4]); n=max(n,sum(1 for a in range(-2,3) for e in range(-2,3) if (lambda X,Z:abs(X*C2-Z*S2)<q[2]/2+1.2 and abs(X*S2+Z*C2)<q[3]/2+1.2)(b[0]+a/4.4*b[2]*c+e/4.4*b[3]*s-q[0],b[1]-a/4.4*b[2]*s+e/4.4*b[3]*c-q[1])))
    if n<=1: ob.append((r,i))
ob+=[(r,'R%d'%k) for k,r in enumerate(RR)]; OB=[o[0] for o in ob]; T=STRtree(OB); W_=dict(M=8.4,S=6.6,D=4.8); GAP=.9
def dens(p,st=3.):
    o=[]
    for a,b in zip(p,p[1:]):
        L=math.dist(a,b); n=max(1,round(L/st)); o+=[[a[0]+(b[0]-a[0])*i/n,a[1]+(b[1]-a[1])*i/n] for i in range(n)]
    return o+[list(p[-1])]
def push(p,w,fix=True):
    l=LineString(p); js=[j for j in T.query(l.buffer(w/2+GAP)) if OB[j].distance(l)<w/2+GAP]
    if not js: return p,0
    q=np.array(dens(p)); o=q.copy(); near=[OB[j] for j in T.query(l.buffer(w/2+GAP+6))]
    for it in range(260):
        F=np.zeros_like(q)
        for k in range(len(q)):
            pt=Point(q[k])
            for r in near:
                d_=r.distance(pt)
                if d_<w/2+GAP+.05:
                    if d_>1e-6: a=nearest_points(r,pt)[0]; v=np.array([pt.x-a.x,pt.y-a.y])/d_
                    else: v=np.array([pt.x-r.centroid.x,pt.y-r.centroid.y]); v/=np.hypot(*v)
                    F[k]+=v*(w/2+GAP+.1-d_)*.5
        D=q-o+F; S=D.copy(); S[1:-1]=D[1:-1]*.5+(D[:-2]+D[2:])*.25
        for k in range(len(q)):
            if np.hypot(*F[k])>0: S[k]=np.maximum(np.abs(S[k]),np.abs(D[k]))*np.sign(D[k]) if True else D[k]
        if fix: S[0]=S[-1]=0
        q=o+S
        if not F[1:-1].any(): break
    m=np.hypot(*(q-o).T).max(); g=LineString(q).simplify(.12); return [list(c) for c in g.coords],m
E=rd['E']; N=[list(n) for n in rd['N']]
# узлы у самых стен тоже отходят
for k,n in enumerate(N):
    ws=[W_[e[3]] for e in E if k in e[:2]]
    if not ws: continue
    w=max(ws)
    for _ in range(40):
        pt=Point(n); mv=False
        for j in T.query(pt.buffer(w/2+GAP)):
            d_=OB[j].distance(pt)
            if d_<w/2+GAP: a=nearest_points(OB[j],pt)[0]; v=(pt.x-a.x,pt.y-a.y) if d_>1e-6 else (pt.x-OB[j].centroid.x,pt.y-OB[j].centroid.y); L=math.hypot(*v); n[0]+=v[0]/L*.2; n[1]+=v[1]/L*.2; mv=True; pt=Point(n)
        if not mv: break
res=[];mx=[]
for i,(a,b,mid,t,nm) in enumerate(E):
    w=W_[t]; p,m=push([N[a]]+mid+[N[b]],w); g=min([OB[j].distance(LineString(p)) for j in T.query(LineString(p).buffer(8))] or [9]); 
    ew=w
    if g<w/2+.7: ew=max(3.6,round(2*(g-.75),1))
    if m>0: mx.append((round(m,1),i,nm,round(g-ew/2,1),ew))
    p=[[round(v,1) for v in q] for q in p]; res.append([a,b,p[1:-1],t,nm]+([ew] if ew<w else []))
print('сдвинуто улиц',len(mx)); [print(x) for x in sorted(mx,reverse=True)[:40]]
# проезды: из OSM, плюс прежние по спутнику, если их там нет
ref=[LineString([N[e[0]]]+e[2]+[N[e[1]]]) for e in res]+[LineString(l[3]) for l in rd['LN']]
LN=[[l[0],l[1],l[2],l[3]] for l in rd['LN']]
for nm,dr,w,p in Q['LANES']:
    pts=dens(p,2.); keep=[min(r.distance(Point(q)) for r in ref)>6 for q in pts]; f=np.mean(keep); print('прежний проезд',nm,p[0],'вне карты %.0f%%'%(f*100)); 
    if f>.45: LN.append([nm,dr,w,p])
out=[]
for nm,dr,w,p in LN:
    q,m=push(p,w,False); g=min([OB[j].distance(LineString(q)) for j in T.query(LineString(q).buffer(8))] or [9])
    if g<w/2+.5: w=max(3,round(2*(g-.6),1)); 
    if g<1.9: print('!! проезд впритык',nm,p[0],p[-1],round(g,1),round(m,1)); 
    out.append([nm,dr,w,[[round(v,1) for v in c] for c in q]])
D=dict(N=[[round(v,1) for v in n] for n in N],E=res,B=hs['B'],X=sorted(hs['skip']),L=out,river=C['river'],forest=C['forest'],rail=C['rail'],stream=C['stream'],foot=C['foot'])
js='// Планировка: © участники OpenStreetMap, ODbL. Метры, x — восток, z — юг. N узлы, E улицы [a,b,точки,класс,имя,ширина], L проезды, B дома, X — номера без дома\nexport default '+json.dumps(D,ensure_ascii=False,separators=(',',':'))+';\n'
open('/home/claude/osm/city.js','w').write(js); print(len(js))
# итоговая проверка всех пар
bad=0
for e in res:
    l=LineString([D['N'][e[0]]]+e[2]+[D['N'][e[1]]]); w=e[5] if len(e)>5 else W_[e[3]]
    for j in T.query(l.buffer(w/2+.5)):
        g=OB[j].distance(l)-w/2
        if g<.45: bad+=1; print('УЗКО',e[4],ob[j][1],round(g,2))
print('осталось',bad)
