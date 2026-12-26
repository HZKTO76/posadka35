from rings import *
FQ=BA['faceVerts'].reshape(-1,4).astype(np.int64);FQ=FQ[(FQ<13380).all(1)];hw=W2[:,3]+W2[:,4];HQ=FQ[(hw[FQ].min(1)>.3)&(B0[FQ][:,:,1].min(1)>6.75)];A=adj(HQ);VF=collections.defaultdict(set)
for i,f in enumerate(HQ):
    for v in f:VF[int(v)].add(i)
def walk(a,b,n=300):
    o=[a,b]
    while len(o)<n:
        p,x=o[-2],o[-1];c=[y for y in A[x] if y!=p and not (VF[y]&VF[p]&VF[x])]
        if len(A[x])!=4 or len(c)!=1:return o,0
        if c[0]==a:return o,1
        o.append(c[0])
    return o,0
def chain(s,ax,sg):
    # поперечный ряд от s, петли через каждую его вершину
    nb=sorted(A[s],key=lambda j:-abs(B0[j,0]-B0[s,0])/np.linalg.norm(B0[j]-B0[s]));h=nb[:2];v=nb[2:];return h,v
for s in(6785,474,494,SEM['ls'],SEM['li']):
    h,v=chain(s,0,1);print('старт',s,B0[s].round(3),'гор',h,'верт',v,[B0[j].round(3).tolist() for j in v])
    for c in v:
        col,_=walk(s,c,14);print('  ряд',[(i,(walk(i,sorted(A[i],key=lambda j:-abs(B0[j,0]-B0[i,0])/np.linalg.norm(B0[j]-B0[i]))[0])[1],len(walk(i,sorted(A[i],key=lambda j:-abs(B0[j,0]-B0[i,0])/np.linalg.norm(B0[j]-B0[i]))[0])[0])),B0[i][1:].round(3).tolist()) for i in col[:9]])
