import cv2,numpy as np,json
from bake import ss,hexc,F32,fbm
PH=cv2.imread('/mnt/user-data/uploads/061084b1-image.jpg')[...,::-1].astype(F32)/255
HL=np.array([(380,215),(405,214),(414,185),(421,140),(424,102),(436,86),(455,80),(480,70),(500,67),(520,67),(538,72),(552,86),(565,97),(580,87),(592,73),(612,67),(640,68),(662,70),(684,78),(700,92),(710,125),(716,165),(722,205),(745,212),(760,-60),(360,-60)],np.int32)
CTR=np.array([(415,300),(425,335),(437,380),(449,407),(462,432),(480,461),(502,482),(530,500),(560,511),(590,513),(620,506),(650,488),(678,456),(698,420),(712,382),(721,345),(730,300)],np.int32)
def maps():
    H,W=PH.shape[:2];hair=np.zeros((H,W),np.uint8);cv2.fillPoly(hair,[HL],255);hair=cv2.GaussianBlur(hair.astype(F32)/255,(0,0),2.2)
    face=np.zeros((H,W),np.uint8);cv2.fillPoly(face,[np.concatenate([CTR,[(735,205),(716,165),(710,125),(700,92),(684,78),(640,68),(592,73),(565,97),(538,72),(500,67),(455,80),(424,102),(421,140),(400,205)]]).astype(np.int32)],255)
    line=np.full((H,W),255,np.uint8);cv2.polylines(line,[CTR],False,0,1);d=cv2.distanceTransform(line,cv2.DIST_L2,5) # от линии челюсти
    yy=np.arange(H)[:,None]*np.ones((1,W));xx=np.arange(W)[None]*np.ones((H,1))
    bw=np.interp(yy,[300,380,430,470,515],[7,11,16,24,34]);beard=ss(bw,bw*.35,d)*(face>0)*ss(330,400,yy)*np.interp(yy,[330,400,460,505],[.25,.55,.85,1.])
    chin=np.exp(-(((xx-586)/34)**4))*ss(472,492,yy)*(face>0);beard=np.maximum(beard,chin*.9)
    gl=np.zeros((H,W),np.uint8);cv2.fillPoly(gl,[np.array([(385,200),(750,198),(745,240),(735,300),(700,326),(650,334),(612,322),(592,280),(578,240),(556,240),(545,280),(528,318),(490,336),(440,330),(405,290)],np.int32)],255)
    ok=cv2.erode(face,np.ones((9,9)))*(cv2.dilate(gl,np.ones((9,9)))==0)*(hair<.05);ok=cv2.GaussianBlur(ok.astype(F32)/255,(0,0),4)*(ok>0)
    # детали без освещения: логарифм минус размытый по маске
    lg=np.log(np.clip(PH,.03,.97));m=cv2.dilate((ok>.02).astype(np.uint8),np.ones((3,3))).astype(F32);bl=lambda q,s:cv2.GaussianBlur(q*m[...,None],(0,0),s)/np.maximum(cv2.GaussianBlur(m,(0,0),s)[...,None],1e-3)
    dt=cv2.GaussianBlur(lg,(0,0),.8)-bl(lg,15);dt=np.clip(dt,-.75,.35);br=PH.max(2);dt*=ok[...,None];expo=ss(.995,.90,cv2.GaussianBlur(br,(0,0),2))
    return dict(hair=hair,beard=beard.astype(F32),dt=dt.astype(F32),ok=ok,expo=expo*ok,face=(face>0).astype(F32))
if __name__=='__main__':
    M=maps();o=np.hstack([np.repeat(M['hair'][...,None],3,2),np.repeat(M['beard'][...,None],3,2),np.clip(.5+M['dt'],0,1)])[0:620,:];cv2.imwrite('/tmp/ot.jpg',cv2.resize((np.hstack([o[:,360:760],o[:,1296+360:1296+760],o[:,2592+360:2592+760]])[...,::-1]*255).astype(np.uint8),None,fx=1.3,fy=1.3))
