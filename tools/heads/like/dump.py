import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
for n in sys.argv[1].split(','):
    if '@' in n: # имя@снимок: та же мимика, что на фото
        b,vw=n.split('@');J=json.load(open(f"/home/claude/like/{C[b]['ph']}.json"))['cams'][vw];o=dict(C[b]);o['tg']={**json.load(open(f"/home/claude/like/{C[b]['ph']}.json"))['tg'],**J['expr']};o['fitr']=vw;C[n]=o
    ps,AT,G,P,W,info,V,M,rest=write(n,C[n]);c,a,nm=AT;np.savez(f'/tmp/{n}.look.npz',P=P,n=np.concatenate(G['n']),u=np.concatenate(G['u']),k=np.concatenate(G['k'])&15,i=np.concatenate(G['i']),eye=np.array(info['eye']),s=M[4][0][0,0],oy=M[4][1][1])
    cv2.imwrite(f'/tmp/{n}.look.png',(np.dstack([c[...,::-1],a])*255).astype(np.uint8));cv2.imwrite(f'/tmp/{n}.lookn.png',((nm[...,::-1]*.5+.5)*255).astype(np.uint8));print(n,len(P),KIND)
