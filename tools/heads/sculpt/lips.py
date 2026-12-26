import os,sys;os.environ['WHO']='hr';sys.argv=['x','hero'];sys.path[:0]=['/home/claude/bl','/home/claude/like'];os.chdir('/home/claude/bl')
import natural as N,numpy as np
V=np.load('/home/claude/like/hero4.mv.npz')['V'];b=N.B0
for k in('tb','prn','sn','nf','ni','al','nb','no','ls','sto','li','sl','q1','q2','u1','u2','l1','l2','ch','nc','st2','gn'):j=N.SEM[k];print(k,j,b[j].round(3),V[j].round(3),j in set(N.use[N.inn]))
for s in(455,474,494,492):
    o=N.loop_(s);print(s,len(o),'ch',10405 in o,'474',474 in o,'494',494 in o,'492',492 in o);print(b[o].round(2).tolist()[:60:2])

R={}
for s,a,bb in((455,'lu','ll'),(494,'lm','ln')):
    o=N.loop_(s);x=V[o,0];i0,i1=int(np.argmin(x)),int(np.argmax(x));o=o[i0:]+o[:i0];x=V[o,0];i1=int(np.argmax(x));p=o[:i1+1];q=[o[0]]+o[i1:][::-1];p,q=(p,q) if b[p,1].mean()>b[q,1].mean() else (q,p);R[a]=np.array(p);R[bb]=np.array(q);print(a,V[p].round(2).tolist(),bb,V[q].round(2).tolist())
np.savez('/home/claude/hp/lips.npz',**R)
