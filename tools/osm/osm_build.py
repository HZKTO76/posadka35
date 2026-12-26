# дороги и дома Харовска по векторам OpenStreetMap (ODbL) → city.json той же формы: индексы домов сохраняются
import json,math,numpy as np,collections,re
from shapely.geometry import Polygon,LineString,Point,box
from shapely.strtree import STRtree
from shapely import affinity
exec(open('/home/claude/osm_b.py').read().split("if __name__")[0])
X0,X1,Z0,Z1=-1972.4,1588.4,-1577.3,1335.0; BB=box(X0,Z0,X1,Z1)
def nm(s):
    if not s: return ''
    for a,b in(('улица','ул.'),('переулок','пер.'),('площадь','пл.'),('проспект','пр-т')): s=re.sub(r'\b'+a+r'\b',b,s)
    return s
# --- старая сеть: от неё наследуется класс улицы
old=[(LineString([C['N'][a]]+m+[C['N'][b]]),t,n,i) for i,(a,b,m,t,n) in enumerate(C['E'])]; OT=STRtree([o[0] for o in old])
def dens(ls,st=4.): L=ls.length; return [ls.interpolate(min(L,i*st)) for i in range(int(L/st)+2)]
def oldclass(ls):
    c=collections.Counter(); hit=0; P_=dens(ls)
    for p in P_:
        j=OT.nearest(p); 
        if old[j][0].distance(p)<11: c[old[j][1]]+=1; hit+=1
    return (c.most_common(1)[0][0] if hit>.5*len(P_) else None)
MAIN={'residential','tertiary','secondary','unclassified','living_street','primary'}
ways=[]
for i,nd,g in d['W']:
    h=g.get('highway')
    if h in MAIN and g.get('area')!='yes': ways.append((nd,g,1))
    elif h in('service','track') and g.get('area')!='yes': ways.append((nd,g,0))
main=[w for w in ways if w[2]]
cnt=collections.Counter()
for nd,g,_ in main:
    for k,n in enumerate(nd): cnt[n]+=2 if 0<k<len(nd)-1 else 1
# обрезка по границам карты: берём куски линий внутри
raw=[]
for nd,g,_ in main:
    cur=[nd[0]]
    for a,n in zip(nd,nd[1:]):
        cur.append(n)
        if (cnt[n]>=2 and n!=nd[-1] and cnt[n]>2) : raw.append((cur,g)); cur=[n]
    if len(cur)>1: raw.append((cur,g))
nodes=[];nid={}
def node(p,merge=5.5):
    for k,q in enumerate(nodes):
        if math.hypot(q[0]/q[2]-p[0],q[1]/q[2]-p[1])<merge: q[0]+=p[0];q[1]+=p[1];q[2]+=1; return k
    nodes.append([p[0],p[1],1]); return len(nodes)-1
E=[]
for cur,g in raw:
    pts=[tuple(P[n]) for n in cur]; ls=LineString(pts); 
    if ls.length<1: continue
    c=ls.intersection(BB); parts=[c] if c.geom_type=='LineString' else list(getattr(c,'geoms',[]))
    for q in parts:
        if q.geom_type!='LineString' or q.length<9: 
            if q.geom_type=='LineString' and q.length>0 and len(parts)==1: # короткая перемычка: склеить концы
                a=node(q.coords[0]);b=node(q.coords[-1])
                if a!=b: E.append([a,b,[],oldclass(q),nm(g.get('name')),g])
            continue
        q=q.simplify(.2); cs=list(q.coords); a=node(cs[0]); b=node(cs[-1]); E.append([a,b,[list(p) for p in cs[1:-1]],oldclass(q),nm(g.get('name')),g])
Nn=[[q[0]/q[2],q[1]/q[2]] for q in nodes]
def line(e): return LineString([Nn[e[0]]]+e[2]+[Nn[e[1]]])
for e in E:
    e[2]=[p for p in e[2] if math.hypot(p[0]-Nn[e[0]][0],p[1]-Nn[e[0]][1])>4 and math.hypot(p[0]-Nn[e[1]][0],p[1]-Nn[e[1]][1])>4]
seen=set();E2=[]
for e in E:
    L=line(e).length
    if e[0]==e[1] and L<40: continue
    k=(min(e[0],e[1]),max(e[0],e[1]),round(L/12))
    if k in seen: continue
    seen.add(k); E2.append(e)
E=E2
# узлы степени 2 на одной улице сливаются
while True:
    inc=collections.defaultdict(list)
    for k,e in enumerate(E): inc[e[0]].append(k); inc[e[1]].append(k)
    done=True
    for n,l in inc.items():
        if len(l)==2 and l[0]!=l[1]:
            a,b=E[l[0]],E[l[1]]
            if a[4]!=b[4] or a[3]!=b[3]: continue
            pa=a[2] if a[1]==n else a[2][::-1]; na=a[0] if a[1]==n else a[1]; pb=b[2] if b[0]==n else b[2][::-1]; nb=b[1] if b[0]==n else b[0]
            if na==nb: continue
            E[l[0]]=[na,nb,pa+[Nn[n]]+pb,a[3],a[4],a[5]]; E.pop(l[1]); done=False; break
    if done: break
byname=collections.defaultdict(collections.Counter)
for e in E:
    if e[3]: byname[e[4]][e[3]]+=line(e).length
for e in E:
    if not e[3]:
        h=e[5].get('highway'); s=e[5].get('surface','')
        e[3]='S' if s in('asphalt','concrete','paved') or h in('tertiary','secondary') else (byname[e[4]].most_common(1)[0][0] if byname[e[4]] and byname[e[4]].most_common(1)[0][0]!='M' else 'D')
    if not e[4]: # безымянная связка: имя ближайшей улицы
        m=line(e).interpolate(.5,normalized=True); best=min((x for x in E if x[4]),key=lambda x:line(x).distance(m)); e[4]=best[4]
# индексы: новый участок занимает номер старого, если это та же улица
slot={};
cand=[]
for k,e in enumerate(E):
    l=line(e); m=[l.interpolate(t,normalized=True) for t in(.15,.3,.5,.7,.85)]
    for j in set(OT.query(l.buffer(12)).tolist()):
        f=sum(old[j][0].distance(p)<9 for p in m)/5*l.length
        if f>0: cand.append((f+(8 if old[j][2]==e[4] else 0),k,j))
cand.sort(reverse=True); tk=set();tj=set()
for f,k,j in cand:
    if k in tk or j in tj: continue
    slot[j]=k; tk.add(k); tj.add(j)
rest=[k for k in range(len(E)) if k not in tk]; n=max(len(E),0); order=[]
for j in range(len(E)):
    if j in slot: order.append(slot[j])
    else: order.append(rest.pop() if rest else None)
left=[slot[j] for j in slot if j>=len(E)]
order=[left.pop() if o is None else o for o in order]; assert sorted(order)==list(range(len(E)))
E=[E[k] for k in order]; print('рёбер',len(E),'узлов',len(Nn),'совпало номеров',sum(1 for j in slot if j<len(E)),'длина',int(sum(line(e).length for e in E)),'было',int(sum(o[0].length for o in old)))
# --- проезды
LN=[]
for nd,g,k in ways:
    if k: continue
    ls=LineString([tuple(P[n]) for n in nd]); c=ls.intersection(BB)
    for q in ([c] if c.geom_type=='LineString' else list(getattr(c,'geoms',[]))):
        if q.geom_type!='LineString' or q.length<14: continue
        q=q.simplify(.25); m=q.interpolate(.5,normalized=True); best=min(E,key=lambda x:line(x).distance(m)); LN.append([best[4],1 if g['highway']=='track' or g.get('surface') in('ground','dirt','unpaved','gravel') else 0,3.6 if g['highway']=='track' else 4.4,[list(p) for p in q.coords],g['highway']])
print('проездов',len(LN),int(sum(LineString(l[3]).length for l in LN)))
json.dump(dict(N=Nn,E=[e[:5] for e in E],LN=LN),open('/home/claude/osm/roads.json','w'),ensure_ascii=False)
for i in(82,88,89,87,86): print(i,[round(v) for v in Nn[E[i][0]]],[round(v) for v in Nn[E[i][1]]],E[i][3],E[i][4], '| было',C['E'][i][3:], [round(v) for v in C['N'][C['E'][i][0]]],[round(v) for v in C['N'][C['E'][i][1]]])
# зазоры до домов
BT=STRtree([b[1] for b in BP]); W_=dict(M=8.4,S=6.6,D=4.8); bad=[]
for i,e in enumerate(E):
    l=line(e)
    for j in BT.query(l.buffer(W_[e[3]]/2+1)):
        g=BP[j][1].distance(l)-W_[e[3]]/2
        if g<.8: bad.append((round(g,1),i,e[3],e[4],int(BP[j][1].area),[int(v) for v in BP[j][1].centroid.coords[0]],e[5].get('highway')))
bad.sort(key=lambda b:b[0]); print('домов ближе .8 м к полотну:',len(bad),'на полотне',sum(b[0]<0 for b in bad)); [print(b) for b in bad[:70]]
