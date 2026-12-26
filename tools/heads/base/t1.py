from base import *
print('ICT глаз левый наружный x',IN[LM68[45]],'правый',IN[LM68[36]],'нос',IN[LM68[30]],'губы',IN[LM68[51]])
for k in SEM:print(k,SEM[k],B0[SEM[k]].round(3),end=' | ')
M=B0;H=[f for f in BT[HT]] if 0 else BT[HT]
a=clay([(IN[:11248],HEADF,(.75,.6,.52))],[(0,0,(0,0,6),20),(40,0,(0,0,6),20),(88,0,(0,0,2),24)],None);b=clay([(M,BT[HT],(.75,.6,.52))],[(0,0,(0,7.9,1),2.0),(40,0,(0,7.9,1),2.0),(88,0,(0,7.9,.6),2.4)],None);cv2.imwrite('/tmp/r1.jpg',np.vstack([a,b]))
