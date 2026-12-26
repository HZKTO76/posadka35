import cv2,glob,numpy as np
f=sorted(glob.glob('/tmp/claude-tool-results/*/*.png'));T={}
for p in f:
    for k,s in dict(NW='s25bc3',NE='r24b10',W='3qurkj',E='hflth5',SW='4qfb80',SE='0sur5q').items():
        if s in p: T[k]=cv2.imread(p)
print({k:v.shape for k,v in T.items()})
def off(a,b,gx,gy):
    # положение b относительно a
    h,w=b.shape[:2]; 
    if gx: pat=b[250:550,3:18]; sx,sy=gx,250; 
    else: pat=b[3:36,300:1100]
    best=None
    if gx:
        r=cv2.matchTemplate(a[200:620,w-25:],b[230:590,0:12],cv2.TM_SQDIFF_NORMED);_,_,l,_=cv2.minMaxLoc(r); return (w-25+l[0],200+l[1]-230,r.min())
    r=cv2.matchTemplate(a[h-45:,260:1200],b[0:30,300:1150],cv2.TM_SQDIFF_NORMED);_,_,l,_=cv2.minMaxLoc(r); return (260+l[0]-300,h-45+l[1],r.min())
for a,b,x in(('NW','NE',1),('W','E',1),('SW','SE',1),('NW','W',0),('NE','E',0),('W','SW',0),('E','SE',0)): print(a,b,off(T[a],T[b],1447 if x else 0,0))
W,H=1448+1467,782*2+821; I=np.full((H+4,W+4,3),(233,239,242),np.uint8)
for k,(c,r) in dict(NW=(0,0),NE=(1,0),W=(0,1),E=(1,1),SW=(0,2),SE=(1,2)).items():
    y,x=round(r*782.5),round(c*1447.6); I[y:y+821,x:x+1467]=T[k]
cv2.imwrite('map.png',I); print(I.shape)
