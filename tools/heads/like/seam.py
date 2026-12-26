import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
r=write('hero',C['hero']);V=r[6]
q_=W2[BT][:,:,3:5].sum(2).min(1)>.02;pv=np.unique(np.stack([BT[q_].reshape(-1),BTU[q_].reshape(-1)],1),axis=0);pv=pv[np.argsort(pv[:,0],kind='stable')];j=np.where(pv[1:,0]==pv[:-1,0])[0]
print(len(j));
for k in j[::max(1,len(j)//40)]:print(pv[k,0],V[pv[k,0]].round(2),BUV[pv[k,1]].round(3),BUV[pv[k+1,1]].round(3))
a,b,sm=scalp('young_caucasian_male2');h=np.hstack([a,b])[...,::-1];cv2.imwrite('/tmp/sk.jpg',cv2.resize((h*255).astype(np.uint8),None,fx=.45,fy=.45))
