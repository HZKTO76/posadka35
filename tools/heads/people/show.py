import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
def show(names,step=.7,save=None):
    ms=[]
    for k,n in enumerate(names):
        r=write(n,C[n]);AT,G,P=r[1],r[2],r[3];c,a,nm=AT;f=f'at_{n}.png';cv2.imwrite('/home/claude/game/site/ptex/'+f,(np.dstack([c[...,::-1],np.maximum(a,.03)])*255).astype(np.uint8));cv2.imwrite('/home/claude/game/site/ptex/n'+f,((nm[...,::-1]*.5+.5)*255).astype(np.uint8))
        o=[(k-(len(names)-1)/2)*step,0,0];i=np.concatenate(G['i']);N=np.concatenate(G['n']);U=np.concatenate(G['u']);K=np.concatenate(G['k'])&15
        for kd in np.unique(K):
            q=i[K[i[:,0]]==kd];u,inv=np.unique(q,return_inverse=True);ms.append(dict(p=P[u].round(5).reshape(-1).tolist(),n=N[u].round(4).reshape(-1).tolist(),u=U[u].round(5).reshape(-1).tolist(),i=inv.reshape(-1).tolist(),t=f,nm='n'+f,a=1,r={0:.5,2:.42,3:.5,4:.06}.get(int(kd),.85),o=o))
        print(n,len(P),len(i),AT[0].shape)
    dump(ms)
if __name__=='__main__':show(sys.argv[1].split(','),float(sys.argv[2]) if len(sys.argv)>2 else .7)
