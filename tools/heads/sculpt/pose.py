# спокойное лицо: веки и брови как в среднем на снимках, губы сомкнуты; моргание по-прежнему закрывает глаз до конца
import os,sys;SRC,OUT=sys.argv[1:3];os.environ['WHO']='hr';sys.argv=['x','hero'];sys.path[:0]=['/home/claude/bl','/home/claude/like'];os.chdir('/home/claude/bl')
import natural as N,numpy as np
from scipy.spatial import cKDTree as KT
B='/tmp/bk/like_1225/';Z=dict(np.load(SRC));M=np.load('/home/claude/hp/mesh.npz');u=M['u'];n=len(u);iu=-np.ones(13380,int);iu[u]=np.arange(n);use=N.use;V=Z['V'].astype(float);ss=lambda a,b,x:(lambda k:k*k*(3-2*k))(np.clip((x-a)/(b-a),0,1))
vs=dict(cve=1.,kur=.8,mur=1.,ruk=1.,div=.7,noc=.6);R=sum(w*(Z['v_'+v]-Z['V']) for v,w in vs.items())/sum(vs.values());L=np.load('/home/claude/hp/lips.npz');ct=dict(np.load(B+'hero4.ct.npz'));rim={s:np.r_[ct['rim'+s+'u'],ct['rim'+s+'d']] for s in'LR'}
y=V[:,1];ey=np.mean([V[iu[rim[s]]][:,1].mean() for s in'LR']);mk=(ss(ey-.42,ey-.10,y)*ss(ey+.75,ey+.45,y)*ss(.55,.9,V[:,2]))[:,None];dE=R*mk
op=lambda X,s:np.max([X[iu[i],1] for i in ct['rim'+s+'u']])-np.min([X[iu[i],1] for i in ct['rim'+s+'d']]);print('раскрытие глаз мм: было',[round(op(V,s)*104.7,1) for s in'LR'],'стало',[round(op(V+dE,s)*104.7,1) for s in'LR'],'снимки',{v:[round(op(Z['v_'+v],s)*104.7,1) for s in'LR'] for v in('cve','kur','mur','ruk','div','kus')})
W=V+dE;full=M['V'].copy().astype(float);full[u]=W;g=lambda X:(X[L['lm'],1][8:-8].mean()-X[L['ln'],1][6:-6].mean())*104.7;print('щель рта мм',round(g(full),2))
lo=np.load('/home/claude/hp/lipflag.npy')
# сомкнуть: кромки губ навстречу, поле плавно гаснет на 12 мм
for it in range(3):
    a,b=full[L['lm']],full[L['ln']];xs=np.linspace(a[0,0]+.01,a[-1,0]-.01,40);yu=np.interp(xs,a[:,0],a[:,1]);yl=np.interp(xs,b[:,0],b[:,1]);gp=np.clip(yu-yl+.006,0,None);sd=np.zeros(13380);X=full[u];mid=np.interp(X[:,0],xs,(yu+yl)/2);G=np.interp(X[:,0],xs,gp,left=0,right=0)
    # верх/низ по положению относительно щели и метке кольца
    up=np.zeros(n);up[iu[L['lm']]]=1;up[iu[L['ln']]]=-1;up[iu[L['lu']]]=1;up[iu[L['ll']]]=-1;known=np.where(up!=0)[0];d_,i_=KT(np.c_[M['V'][u][known]]).query(M['V'][u],k=1);side=up[known][i_];dist=np.abs(X[:,1]-mid);w=np.exp(-(dist/.085)**2)*ss(1.05,1.25,X[:,2]);full[u,1]-=side*w*G*np.where(side>0,.40,.62)
print('щель рта мм',round(g(full),2));V2=full[u];Z['D']=(Z['D']+(V2-V)).astype(np.float32);Z['V']=V2.astype(np.float32);np.savez(OUT,**Z)
dU=np.zeros((13380,3));dU[u]=dE
for s in'LR':
    m=(M['V'][use][:,0]*(1 if s=='L' else -1)>0)[:,None];lid=(np.linalg.norm(M['V'][use]-M['V'][rim[s]].mean(0),axis=1)<.33)[:,None];ct['blink'+s]=ct['blink'+s]-dU[use]*m*lid*.22
np.savez_compressed('/home/claude/like/hero4.ct.npz',**ct);print('записано')
