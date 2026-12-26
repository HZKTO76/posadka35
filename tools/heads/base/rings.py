# кольца вокруг глаз и рта: край века и линия губ в обеих топологиях
from base import *
import collections
def adj(T):
    A=collections.defaultdict(set)
    for f in T:
        for i in range(len(f)):
            a,b=int(f[i]),int(f[(i+1)%len(f)]);A[a].add(b);A[b].add(a)
    return A
def rings(A,seed,n):
    seen=set(seed);cur=set(seed);R=[sorted(seed)]
    for _ in range(n):
        nx=set(j for i in cur for j in A[i])-seen
        if not nx:break
        seen|=nx;cur=nx;R.append(sorted(nx))
    return R
def loops(F):
    """граничные петли набора граней"""
    c=collections.Counter();d={}
    for f in F:
        for i in range(len(f)):a,b=int(f[i]),int(f[(i+1)%len(f)]);c[(min(a,b),max(a,b))]+=1
    G=collections.defaultdict(list)
    for (a,b),k in c.items():
        if k==1:G[a].append(b);G[b].append(a)
    out=[];seen=set()
    for s in G:
        if s in seen:continue
        L=[s];seen.add(s);p=None;x=s
        while True:
            nx=[y for y in G[x] if y!=p and y not in seen]
            if not nx:break
            p=x;x=nx[0];seen.add(x);L.append(x)
        out.append(L)
    return out
area=lambda V,R:(lambda P:(lambda c:(lambda a:float(np.abs(np.trapezoid(P[a,1],P[a,0])) if 0 else .5*abs((P[a,0]*np.roll(P[a,1],-1)-P[a,1]*np.roll(P[a,0],-1)).sum())))(np.argsort(np.arctan2(P[:,1]-c[1],P[:,0]-c[0]))))(P.mean(0)))(V[R][:,:2])
if __name__=='__main__':
    AF=adj(FACE);LF=loops(FACE);print('ICT петли лица',[(len(l),IN[l].mean(0).round(1).tolist()) for l in LF])
    for l in LF:
        if len(l)<150:R=rings(AF,l,6);print([ (len(r),round(area(IN,r),2),IN[r][:,2].mean().round(2)) for r in R])
    sk=[f for f in BF] if 'BF' in globals() else None
    # наша сетка: квадраты кожи
    HTq=BT[HT];A=adj(HTq);L=loops(HTq);print('наши петли',[(len(l),B0[l].mean(0).round(2).tolist()) for l in L])
