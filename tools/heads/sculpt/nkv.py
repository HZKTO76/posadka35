import sys;NM=sys.argv[1:];sys.path.insert(0,'/home/claude/hp');sys.argv=['x']
import neck as K,cv2,numpy as np
R=[]
for w in NM:
    w,_,f=w.partition(':');F=K.body(w,f or None);R.append(np.hstack([K.clayimg(F,y) for y in(0,90,180)]))
cv2.imwrite('/home/claude/hp/o/nk.jpg',np.vstack(R))
