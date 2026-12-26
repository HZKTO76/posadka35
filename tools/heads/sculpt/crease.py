import numpy as np,collections
M=np.load('mesh.npz');ct=np.load('/home/claude/like/hero4.ct.npz');V=M['V'];u=M['u'];Q=u[M['Q']];inn=set(ct['inn'].tolist())
A=collections.defaultdict(set)
for f in Q:
    for a,b in zip(f,np.roll(f,-1)):A[a].add(b);A[b].add(a)
o={}
for s in 'LR':
    rim=set(ct['rim'+s+'u'])|set(ct['rim'+s+'d']);cur=list(ct['rim'+s+'u']);seen=set(rim)
    print(s,'край',np.round(V[ct['rim'+s+'u']],3).tolist()[3:10:2])
    R=[list(cur)]
    for k in range(7):
        nx=[]
        for i in R[-1]:
            c=[j for j in A[i] if j not in seen and j not in inn]
            if not c:nx.append(None);continue
            # продолжение столбца: самое верхнее
            j=max(c,key=lambda j:V[j,1]);nx.append(j)
        R.append([j if j is not None else i for i,j in zip(R[-1],nx)]);seen|=set(j for j in nx if j is not None)
        print(k+1,[tuple(np.round((V[j]-V[i])*100,1)[1:]) for i,j in list(zip(ct['rim'+s+'u'],R[-1]))[2:11]])
    o[s]=np.array(R)
np.savez('lidcols.npz',**o)
